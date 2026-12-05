/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.tools.ant;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.lang.reflect.Modifier;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLClassLoader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * Detached ASCII-armored OpenPGP signatures (.asc) of the Maven artifacts, maven.sign.with:
 * <ul>
 * <li>bouncycastle (default): in this JVM with the Bouncy Castle OpenPGP library, no gpg installation needed.
 *     The jars (maven.bouncycastle.artifacts of maven.bouncycastle.version) are downloaded once from
 *     maven.bouncycastle.url, checked against the published SHA-1 checksums and cached in maven.bouncycastle.dir
 *     (default ${resourcesdir}/bouncycastle). The key is an exported secret key (gpg --export-secret-keys --armor)
 *     in maven.sign.key.file, chosen by maven.sign.key (key id or part of a user id, default: the first signing key);
 *     the passphrase comes from maven.sign.passphrase.env / .command, else it is asked on the console,</li>
 * <li>gpg: the gpg executable maven.gpg.executable with maven.gpg.args, the key of its key ring chosen by
 *     maven.sign.key; the passphrase from maven.sign.passphrase.* (loopback), else gpg-agent asks.</li>
 * </ul>
 * Passphrases are never logged.
 */
abstract class MavenSigner {

	/** Writes <file>.asc. Thread-safe. */
	abstract void sign(File file);

	/** Signs the first file alone (an agent may ask for the passphrase once), the others in parallel. */
	final void signAll(List<File> files) {
		if(files.isEmpty())
			return;
		sign(files.get(0));
		if(files.size()==1)
			return;
		java.util.concurrent.ExecutorService executor = java.util.concurrent.Executors.newFixedThreadPool(
				Math.max(1, Math.min(files.size()-1, Runtime.getRuntime().availableProcessors())));
		try {
			List<java.util.concurrent.Future<?>> results = new ArrayList<>();
			for(File file : files.subList(1, files.size()))
				results.add(executor.submit(() -> sign(file)));
			for(java.util.concurrent.Future<?> result : results)
				result.get();
		} catch (java.util.concurrent.ExecutionException e) {
			if(e.getCause() instanceof BuildException)
				throw (BuildException)e.getCause();
			throw new BuildException(e.getCause());
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException("interrupted", e);
		}finally {
			executor.shutdown();
		}
	}

	static MavenSigner create(Task task, MavenSettings settings) {
		String with = settings.get("maven.sign.with", "bouncycastle").toLowerCase();
		switch(with) {
		case "bouncycastle":
			return new BouncyCastle(task, settings);
		case "gpg":
			return new Gpg(settings);
		default:
			throw new BuildException("maven.sign.with: "+with+" (bouncycastle or gpg)");
		}
	}

	// ---------------------------------------------------------------------------------------------------------
	// gpg

	private static final class Gpg extends MavenSigner{
		private final List<String> command = new ArrayList<>();
		private final String passphrase;

		Gpg(MavenSettings settings) {
			command.add(settings.get("maven.gpg.executable", "gpg"));
			command.addAll(MavenSettings.split(settings.get("maven.gpg.args", "--armor --detach-sign --yes")));
			String key = settings.get("maven.sign.key");
			if(key!=null) {
				command.add("--local-user");
				command.add(key);
			}
			passphrase = settings.signPassphrase(false);
			if(passphrase!=null) {
				// unattended: the passphrase on stdin instead of pinentry
				command.add("--batch");
				command.add("--pinentry-mode");
				command.add("loopback");
				command.add("--passphrase-fd");
				command.add("0");
			}
		}

		@Override
		void sign(File file) {
			List<String> args = new ArrayList<>(command);
			args.add("--output");
			args.add(file.getName()+".asc");
			args.add(file.getName());
			int exit;
			try {
				Process process = new ProcessBuilder(args).directory(file.getParentFile())
						.redirectOutput(ProcessBuilder.Redirect.INHERIT)
						.redirectError(ProcessBuilder.Redirect.INHERIT)
						.start();
				try(OutputStream in = process.getOutputStream()){
					if(passphrase!=null)
						in.write((passphrase+"\n").getBytes(StandardCharsets.UTF_8));
				}
				exit = process.waitFor();
			} catch (IOException e) {
				throw new BuildException("gpg could not be run for "+file+": "+e.getMessage(), e);
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				throw new BuildException("interrupted", e);
			}
			if(exit!=0)
				throw new BuildException("gpg failed with exit code "+exit+" for "+file
						+" (is the signing key in the key ring? maven.sign.key, maven.sign.passphrase.*)");
		}
	}

	// ---------------------------------------------------------------------------------------------------------
	// Bouncy Castle (by reflection: the library is loaded at run time)

	private static final Map<String,ClassLoader> loaders = new HashMap<>();

	private static final class BouncyCastle extends MavenSigner{
		private static final int BINARY_DOCUMENT = 0x00; // PGPSignature.BINARY_DOCUMENT
		private static final int SHA256 = 8;             // HashAlgorithmTags.SHA256

		private final ClassLoader loader;
		private final Object provider;
		private final Object privateKey;
		private final int keyAlgorithm;
		private final Object publicKey;

		BouncyCastle(Task task, MavenSettings settings) {
			loader = classLoader(task, settings);
			String keyFile = settings.get("maven.sign.key.file");
			if(keyFile==null)
				throw new BuildException("maven.sign.key.file is not set (exported secret key: gpg --export-secret-keys --armor <key id>)");
			File file = settings.expandHome(keyFile);
			if(!file.isFile())
				throw new BuildException("maven.sign.key.file: "+file+" does not exist");
			try {
				provider = newInstance("org.bouncycastle.jce.provider.BouncyCastleProvider");
				Object secretKey;
				try(InputStream in = new FileInputStream(file)){
					Object decoder = invokeStatic("org.bouncycastle.openpgp.PGPUtil", "getDecoderStream", in);
					Object collection = newInstance("org.bouncycastle.openpgp.PGPSecretKeyRingCollection", decoder,
							newInstance("org.bouncycastle.openpgp.operator.jcajce.JcaKeyFingerprintCalculator"));
					secretKey = selectKey(collection, settings.get("maven.sign.key"), file);
				}
				publicKey = invoke(secretKey, "getPublicKey");
				keyAlgorithm = ((Number)invoke(publicKey, "getAlgorithm")).intValue();
				String passphrase = settings.signPassphrase(true);
				Object decryptorBuilder = invoke(newInstance("org.bouncycastle.openpgp.operator.jcajce.JcePBESecretKeyDecryptorBuilder"), "setProvider", provider);
				Object decryptor = invoke(decryptorBuilder, "build", (Object)(passphrase==null ? new char[0] : passphrase.toCharArray()));
				try {
					privateKey = invoke(secretKey, "extractPrivateKey", decryptor);
				}catch(BuildException e) {
					throw new BuildException("Unable to unlock the key of "+file+" (wrong passphrase? maven.sign.passphrase.*)", e);
				}
				task.log("Signing with key "+String.format("%016X", ((Number)invoke(secretKey, "getKeyID")).longValue())+" of "+file+" (Bouncy Castle)", Project.MSG_INFO);
			} catch (IOException e) {
				throw new BuildException("Unable to read "+file+": "+e.getMessage(), e);
			}
		}

		/** The key matching maven.sign.key (hex key id suffix or part of a user id), else the first usable signing key; master keys first. */
		private Object selectKey(Object collection, String selector, File file) {
			String hex = selector==null ? null : selector.replaceFirst("^0[xX]", "").toUpperCase();
			List<Object> candidates = new ArrayList<>();
			for(Iterator<?> rings = (Iterator<?>)invoke(collection, "getKeyRings"); rings.hasNext();) {
				Object ring = rings.next();
				List<Object> keys = new ArrayList<>();
				for(Iterator<?> it = (Iterator<?>)invoke(ring, "getSecretKeys"); it.hasNext();)
					keys.add(it.next());
				if(keys.isEmpty())
					continue;
				boolean ringMatches = selector==null;
				if(!ringMatches) {
					for(Iterator<?> ids = (Iterator<?>)invoke(keys.get(0), "getUserIDs"); ids.hasNext();) {
						if(ids.next().toString().toLowerCase().contains(selector.toLowerCase()))
							ringMatches = true;
					}
				}
				for(Object key : keys) {
					if(!(Boolean)invoke(key, "isSigningKey") || (Boolean)invoke(key, "isPrivateKeyEmpty"))
						continue;
					String id = String.format("%016X", ((Number)invoke(key, "getKeyID")).longValue());
					if(ringMatches || (hex!=null && hex.length()>=8 && id.endsWith(hex)))
						candidates.add(key);
				}
			}
			if(candidates.isEmpty())
				throw new BuildException("No signing key"+(selector==null ? "" : " matching maven.sign.key="+selector)+" in "+file);
			return candidates.get(0);
		}

		@Override
		void sign(File file) {
			File target = new File(file.getPath()+".asc");
			try {
				Object signerBuilder = invoke(newInstance("org.bouncycastle.openpgp.operator.jcajce.JcaPGPContentSignerBuilder", keyAlgorithm, SHA256), "setProvider", provider);
				Object generator;
				try {
					// newer versions: generator with the public key
					generator = newInstance("org.bouncycastle.openpgp.PGPSignatureGenerator", signerBuilder, publicKey);
				}catch(BuildException e) {
					generator = newInstance("org.bouncycastle.openpgp.PGPSignatureGenerator", signerBuilder);
				}
				invoke(generator, "init", BINARY_DOCUMENT, privateKey);
				try(InputStream in = new FileInputStream(file)){
					byte[] chunk = new byte[65536];
					int n;
					while((n = in.read(chunk))>0)
						invoke(generator, "update", chunk, 0, n);
				}
				Object signature = invoke(generator, "generate");
				ByteArrayOutputStream buffer = new ByteArrayOutputStream();
				Object armored = newInstance("org.bouncycastle.bcpg.ArmoredOutputStream", buffer);
				invoke(signature, "encode", armored);
				((OutputStream)armored).close();
				try(OutputStream out = new FileOutputStream(target)){
					out.write(buffer.toByteArray());
				}
			} catch (IOException e) {
				throw new BuildException("Signing "+file+" failed: "+e.getMessage(), e);
			}
		}

		// reflection helpers: the first public method/constructor whose parameters accept the arguments

		private Class<?> type(String name) {
			try {
				return Class.forName(name, true, loader);
			} catch (ClassNotFoundException e) {
				throw new BuildException("Bouncy Castle class "+name+" not found (maven.bouncycastle.artifacts / .version)", e);
			}
		}

		private Object newInstance(String className, Object... args) {
			for(Constructor<?> constructor : type(className).getConstructors()) {
				if(accepts(constructor.getParameterTypes(), args))
					return construct(constructor, args);
			}
			throw new BuildException("No constructor "+className+" for "+args.length+" arguments");
		}

		private Object construct(Constructor<?> constructor, Object[] args) {
			try {
				return constructor.newInstance(args);
			} catch (InvocationTargetException e) {
				throw new BuildException(constructor.getDeclaringClass().getSimpleName()+": "+e.getCause(), e.getCause());
			} catch (ReflectiveOperationException e) {
				throw new BuildException(e);
			}
		}

		private Object invokeStatic(String className, String name, Object... args) {
			return call(type(className), null, name, args);
		}

		private Object invoke(Object target, String name, Object... args) {
			return call(target.getClass(), target, name, args);
		}

		private static Object call(Class<?> type, Object target, String name, Object[] args) {
			for(Method method : type.getMethods()) {
				if(method.getName().equals(name) && (target!=null || Modifier.isStatic(method.getModifiers()))
						&& accepts(method.getParameterTypes(), args)) {
					try {
						return method.invoke(target, args);
					} catch (InvocationTargetException e) {
						throw new BuildException(name+": "+e.getCause(), e.getCause());
					} catch (ReflectiveOperationException e) {
						throw new BuildException(e);
					}
				}
			}
			throw new BuildException("No method "+type.getName()+"."+name+" for "+args.length+" arguments");
		}

		private static boolean accepts(Class<?>[] parameters, Object[] args) {
			if(parameters.length!=args.length)
				return false;
			for(int i=0; i<parameters.length; ++i) {
				Class<?> parameter = wrap(parameters[i]);
				if(args[i]!=null && !parameter.isInstance(args[i]))
					return false;
			}
			return true;
		}

		private static Class<?> wrap(Class<?> type) {
			if(!type.isPrimitive())
				return type;
			if(type==int.class) return Integer.class;
			if(type==long.class) return Long.class;
			if(type==boolean.class) return Boolean.class;
			if(type==char.class) return Character.class;
			if(type==byte.class) return Byte.class;
			if(type==short.class) return Short.class;
			if(type==float.class) return Float.class;
			return Double.class;
		}
	}

	/** The class loader of the Bouncy Castle jars, downloaded and checked on first use. */
	private static ClassLoader classLoader(Task task, MavenSettings settings) {
		String version = settings.get("maven.bouncycastle.version", "1.80");
		List<String> artifacts = MavenSettings.split(settings.get("maven.bouncycastle.artifacts", "bcprov-jdk18on,bcutil-jdk18on,bcpg-jdk18on"));
		String baseUrl = MavenRepository.trimSlash(settings.get("maven.bouncycastle.url", "https://repo1.maven.org/maven2/org/bouncycastle"));
		String dirName = settings.get("maven.bouncycastle.dir");
		if(dirName==null) {
			String resources = task.getProject().getProperty("resourcesdir");
			dirName = resources!=null ? new File(resources, "bouncycastle").getPath() : new File(new File(System.getProperty("user.home"), ".qtjambi"), "bouncycastle").getPath();
		}
		File dir = settings.expandHome(dirName);
		String key = dir.getAbsolutePath()+"|"+version+"|"+artifacts;
		synchronized(loaders) {
			ClassLoader loader = loaders.get(key);
			if(loader!=null)
				return loader;
			List<URL> urls = new ArrayList<>();
			for(String artifact : artifacts) {
				File jar = new File(dir, artifact+"-"+version+".jar");
				if(!jar.isFile())
					download(task, baseUrl+"/"+artifact+"/"+version+"/"+artifact+"-"+version+".jar", jar);
				try {
					urls.add(jar.toURI().toURL());
				} catch (java.net.MalformedURLException e) {
					throw new BuildException(e);
				}
			}
			loader = new URLClassLoader(urls.toArray(new URL[urls.size()]), MavenSigner.class.getClassLoader());
			loaders.put(key, loader);
			return loader;
		}
	}

	/** Downloads a jar and its .sha1 file, keeps the jar only if the checksum matches. */
	private static void download(Task task, String url, File target) {
		task.log("Downloading "+url, Project.MSG_INFO);
		target.getParentFile().mkdirs();
		File temp = new File(target.getPath()+".part");
		try {
			byte[] jar = fetch(url);
			String expected = new String(fetch(url+".sha1"), StandardCharsets.US_ASCII).trim().split("\\s+")[0].toLowerCase();
			MessageDigest digest = MessageDigest.getInstance("SHA-1");
			StringBuilder actual = new StringBuilder();
			for(byte b : digest.digest(jar))
				actual.append(String.format("%02x", b & 0xff));
			if(!actual.toString().equals(expected))
				throw new BuildException("Checksum mismatch for "+url+": expected "+expected+", got "+actual);
			Files.write(temp.toPath(), jar);
			Files.move(temp.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
		} catch (IOException | java.security.NoSuchAlgorithmException e) {
			temp.delete();
			throw new BuildException("Download of "+url+" failed: "+e.getMessage(), e);
		}
	}

	private static byte[] fetch(String url) throws IOException {
		HttpURLConnection connection = (HttpURLConnection)new URL(url).openConnection();
		try {
			connection.setConnectTimeout(60000);
			connection.setReadTimeout(300000);
			int status = connection.getResponseCode();
			if(status!=200)
				throw new IOException("HTTP "+status);
			try(InputStream in = connection.getInputStream()){
				ByteArrayOutputStream buffer = new ByteArrayOutputStream();
				byte[] chunk = new byte[65536];
				int n;
				while((n = in.read(chunk))>0)
					buffer.write(chunk, 0, n);
				return buffer.toByteArray();
			}
		}finally {
			connection.disconnect();
		}
	}
}
