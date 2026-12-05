/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

package io.qt.tools.ant;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.net.HttpURLConnection;
import java.net.URL;
import java.net.URLEncoder;
import java.nio.channels.FileLock;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;
import java.util.List;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Provides a JDK required by the build. If a configured JDK directory is missing and its name is an
 * Eclipse Temurin release name (e.g. jdk-24.0.1+9, jdk8u432-b06), that release is used from
 * <code>${resourcesdir}/jdk/&lt;os&gt;-&lt;arch&gt;/&lt;release&gt;</code>; if it is not there yet, it is downloaded once
 * from the Adoptium API (<code>jdk.download.url</code> in build.properties) for the operating system and architecture of the place it runs on, verified (SHA-256)
 * and extracted there. A value <code>temurin:&lt;feature version&gt;</code> (e.g. temurin:21) selects a release
 * of that version already in the resources directory, otherwise the latest GA release is downloaded.
 * Likewise <code>microsoft:&lt;version&gt;</code> (Microsoft Build of OpenJDK, <code>jdk.microsoft.url</code>) and
 * <code>zulu:&lt;version&gt;</code> (Azul Zulu, <code>jdk.zulu.url</code>), see {@link #VENDORS} and {@link #newestJdk}.
 * Downloads are disabled by <code>-Djdk.download=false</code>.
 */
final class JdkProvider {
	/** Property to disable downloads (true by default). */
	static final String DOWNLOAD_PROPERTY = "jdk.download";
	/** Property with the URL of the Adoptium API (build.properties). */
	static final String URL_PROPERTY = "jdk.download.url";

	/** Adoptium API from jdk.download.url (build.properties, platform.properties or -D). */
	static String api(Project project) {
		String url = project==null ? null : PlatformProperties.lookup(project, URL_PROPERTY, null, null);
		if(url==null || url.trim().isEmpty())
			throw new BuildException("Downloading a JDK needs " + URL_PROPERTY + " (Adoptium API, e.g. https://api.adoptium.net/v3) in build.properties");
		url = url.trim();
		while(url.endsWith("/"))
			url = url.substring(0, url.length()-1);
		return url;
	}
	private static final Pattern RELEASE_NAME = Pattern.compile("jdk-?\\d[0-9A-Za-z.+_-]*");

	/** Place where a JDK is needed (local machine or a cross host). */
	interface Target {
		/** Adoptium operating system: windows, linux, mac */
		String os();
		/** Adoptium architecture: x64, aarch64 */
		String arch();
		/** Whether the configured JDK path (as seen from the target) exists. */
		boolean isDirectory(String path);
		/** Path of a local directory as seen from the target. */
		String targetPath(File localDir);
		/**
		 * Extracts the archive into the local directory dir, stripping the archive's top directory.
		 * @param project for log and progress output, may be null
		 */
		void extract(Project project, File archive, File dir) throws IOException;
		String describe();
	}

	private JdkProvider() {}

	private static final Set<String> knownJdks = ConcurrentHashMap.newKeySet();

	/** Directory holding provided JDKs: ${resourcesdir}/jdk */
	static File jdkDir(Project project) {
		String resources = project==null ? null : AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), "resourcesdir");
		File dir = new File(resources==null || resources.isEmpty() ? "resources" : resources);
		return new File(dir, "jdk").getAbsoluteFile();
	}

	/**
	 * JDK vendors that can be provided: &lt;vendor&gt;:&lt;feature version&gt;, e.g. temurin:21, microsoft:25, zulu:25.
	 * Order of preference for {@link #newestJdk}: not every vendor builds every version for every platform
	 * (e.g. Windows on ARM: Temurin only 21 and 23, Microsoft and Zulu also 25).
	 */
	static final List<String> VENDORS = Arrays.asList("temurin", "microsoft", "zulu");
	/** Property with the download URL template of the Microsoft Build of OpenJDK (build.properties). */
	static final String MICROSOFT_URL_PROPERTY = "jdk.microsoft.url";
	/** Property with the URL of the Azul metadata API for Zulu JDKs (build.properties). */
	static final String ZULU_URL_PROPERTY = "jdk.zulu.url";

	/**
	 * The newest JDK from maxFeature down to minFeature that exists for the target's system and architecture
	 * (provided before, or downloadable); per version Temurin first, then Microsoft, then Zulu.
	 * @return &lt;vendor&gt;:&lt;version&gt;, or null if none exists
	 */
	static String newestJdk(Project project, int maxFeature, int minFeature, Target target) {
		File platformDir = new File(jdkDir(project), target.os() + "-" + target.arch());
		for(int feature=maxFeature; feature>=minFeature; --feature) {
			String version = Integer.toString(feature);
			for(String vendor : VENDORS) {
				if(providedJdk(platformDir, vendor, version)!=null)
					return vendor + ":" + version;
			}
			if(!downloadEnabled(project))
				continue;
			for(String vendor : VENDORS) {
				try {
					if(packageOf(project, vendor, version, target)!=null)
						return vendor + ":" + version;
				} catch (IOException | RuntimeException e) {
					// not available from this vendor: the next one
				}
			}
		}
		return null;
	}

	/** The newest JDK directory of a vendor and feature version provided before in platformDir, or null. */
	private static File providedJdk(File platformDir, String vendor, String feature) {
		File[] provided = platformDir.listFiles(f->{
			if(!f.isDirectory())
				return false;
			String name = f.getName();
			switch(vendor) {
			case "microsoft": return name.equals("microsoft-jdk-" + feature) || name.startsWith("microsoft-jdk-" + feature + ".");
			case "zulu": return name.startsWith("zulu") && name.matches(".*-jdk" + Pattern.quote(feature) + "(\\..*|-.*|$)");
			default: return name.startsWith("jdk-" + feature + "+") || name.startsWith("jdk-" + feature + ".") || name.startsWith("jdk" + feature + "u");
			}
		});
		if(provided==null || provided.length==0)
			return null;
		Arrays.sort(provided);
		return provided[provided.length-1];
	}

	/** Archive type of a JDK download for the target: zip on Windows, tar.gz otherwise. */
	private static String archiveType(Target target) {
		return target.os().equals("windows") ? "zip" : "tar.gz";
	}

	/** Operating system name of the Microsoft and Zulu downloads (macos instead of Adoptium's mac). */
	private static String osName(Target target) {
		return target.os().equals("mac") ? "macos" : target.os();
	}

	private static String setting(Project project, String property, String example) {
		String value = project==null ? null : PlatformProperties.lookup(project, property, null, null);
		if(value==null || value.trim().isEmpty())
			throw new BuildException("Downloading this JDK needs " + property + " (e.g. " + example + ") in build.properties");
		return value.trim();
	}

	/**
	 * The latest package of a vendor's feature version for the target.
	 * @return {download link, sha256 or null, file name, size or -1, release (directory) name}, or null if there is none
	 */
	private static String[] packageOf(Project project, String vendor, String feature, Target target) throws IOException {
		switch(vendor) {
		case "microsoft": {
			// e.g. https://aka.ms/download-jdk/microsoft-jdk-25-windows-aarch64.zip, redirected to the current release
			String link = String.format(setting(project, MICROSOFT_URL_PROPERTY, "https://aka.ms/download-jdk/microsoft-jdk-%1$s-%2$s-%3$s.%4$s"),
					feature, osName(target), target.arch(), archiveType(target));
			HttpURLConnection connection;
			try {
				connection = connect(link);
			} catch (IOException e) {
				return null; // HTTP 404: no such version for this platform
			}
			String finalUrl = connection.getURL().toString();
			long size = connection.getContentLengthLong();
			connection.disconnect();
			String fileName = finalUrl.substring(finalUrl.lastIndexOf('/')+1);
			String checksum = null;
			try {
				String text = get(link + ".sha256sum.txt").trim();
				if(text.matches("(?s)[0-9a-fA-F]{64}.*"))
					checksum = text.substring(0, 64);
			} catch (RuntimeException e) {
				// no checksum published: the download is not verified
			}
			String release = fileName.replaceFirst("\\.(zip|tar\\.gz)$", "").replaceFirst("-" + Pattern.quote(osName(target)) + "-" + Pattern.quote(target.arch()) + "$", "");
			return new String[] {link, checksum, fileName, Long.toString(size), release};
		}
		case "zulu": {
			String api = setting(project, ZULU_URL_PROPERTY, "https://api.azul.com/metadata/v1/zulu/packages/");
			if(!api.endsWith("/"))
				api += "/";
			String json = get(api + "?java_version=" + feature + "&os=" + osName(target) + "&arch=" + target.arch()
					+ "&archive_type=" + archiveType(target) + "&java_package_type=jdk&javafx_bundled=false&crac_supported=false"
					+ (target.os().equals("linux") ? "&lib_c_type=glibc" : "") + "&latest=true&release_status=ga");
			String link = field(json, "download_url");
			String fileName = field(json, "name");
			String uuid = field(json, "package_uuid");
			if(link==null || fileName==null)
				return null;
			String checksum = null;
			long size = -1;
			if(uuid!=null) {
				String details = get(api + uuid);
				checksum = field(details, "sha256_hash");
				Matcher matcher = Pattern.compile("\"size\"\\s*:\\s*(\\d+)").matcher(details);
				if(matcher.find())
					size = Long.parseLong(matcher.group(1));
			}
			return new String[] {link, checksum, fileName, Long.toString(size), fileName.replaceFirst("\\.(zip|tar\\.gz)$", "")};
		}
		default: {
			String json = get(api(project) + "/assets/latest/" + feature + "/hotspot?architecture=" + target.arch() + "&image_type=jdk&os=" + target.os() + "&vendor=eclipse");
			String releaseName = field(json, "release_name");
			return releaseName==null ? null : new String[] {null, null, null, "-1", releaseName};
		}
		}
	}

	/**
	 * @param javaHome configured JDK (path or temurin:&lt;version&gt;)
	 * @return path (as seen from the target) of an existing JDK, or javaHome unchanged if it cannot be provided
	 */
	static String ensure(Project project, String javaHome, Target target) throws BuildException {
		if(javaHome==null || javaHome.isEmpty())
			return javaHome;
		String key = target.describe() + "|" + javaHome;
		File platformDir = new File(jdkDir(project), target.os() + "-" + target.arch());
		String releaseName;
		String[] packageInfo = null; // Microsoft and Zulu: known from the query; Temurin: by release name
		String vendor = null;
		for(String candidate : VENDORS) {
			if(javaHome.toLowerCase().startsWith(candidate + ":"))
				vendor = candidate;
		}
		if(vendor!=null) {
			String feature = javaHome.substring(vendor.length()+1).trim();
			// a release of this version provided before: no download, no network access
			File provided = providedJdk(platformDir, vendor, feature);
			if(provided!=null)
				return target.targetPath(provided);
			if(!downloadEnabled(project))
				throw new BuildException(javaHome + " is not in " + platformDir + " and " + DOWNLOAD_PROPERTY + "=false");
			try {
				packageInfo = packageOf(project, vendor, feature, target);
			} catch (IOException e) {
				throw new BuildException("Unable to query " + javaHome + " for " + target.os() + "/" + target.arch() + ": " + e.getMessage(), e);
			}
			if(packageInfo==null)
				throw new BuildException("No " + vendor + " " + feature + " JDK for " + target.os() + "/" + target.arch());
			releaseName = packageInfo[4];
			if(packageInfo[0]==null)
				packageInfo = null; // Temurin: details by release name in install
		}else {
			if(knownJdks.contains(key) || target.isDirectory(javaHome)) {
				knownJdks.add(key);
				return javaHome;
			}
			String name = javaHome.replace('\\', '/');
			while(name.endsWith("/"))
				name = name.substring(0, name.length()-1);
			releaseName = name.substring(name.lastIndexOf('/')+1);
			if(!RELEASE_NAME.matcher(releaseName).matches())
				return javaHome;
		}
		File dir = new File(platformDir, releaseName);
		if(isProvided(dir, target))
			return target.targetPath(dir);
		if(!downloadEnabled(project))
			return javaHome;
		platformDir.mkdirs();
		File lockFile = new File(platformDir, releaseName + ".lock");
		try(RandomAccessFile raf = new RandomAccessFile(lockFile, "rw"); FileLock lock = raf.getChannel().lock()){
			// another build may have provided it meanwhile
			if(!isProvided(dir, target))
				install(project, releaseName, dir, target, packageInfo);
		} catch (IOException e) {
			throw new BuildException("Unable to provide JDK " + releaseName + " in " + dir + " (" + target.describe() + "): " + e.getMessage(), e);
		}finally {
			lockFile.delete();
		}
		return target.targetPath(dir);
	}

	/**
	 * Whether the JDK of the resources directory exists where it is used: locally (also for WSL, which uses it
	 * through /mnt/&lt;drive&gt;) or in the working directory of an ssh host, which gets a copy.
	 */
	private static boolean isProvided(File dir, Target target) {
		return dir.isDirectory() || target.isDirectory(target.targetPath(dir));
	}

	static boolean downloadEnabled(Project project) {
		if(project==null)
			return true;
		String value = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), DOWNLOAD_PROPERTY);
		return !"false".equalsIgnoreCase(value);
	}

	/** @return {download link, sha256, file name} of a Temurin JDK release */
	static String[] packageInfo(Project project, String releaseName, String os, String arch) throws IOException {
		String json = get(api(project) + "/assets/release_name/eclipse/" + URLEncoder.encode(releaseName, "UTF-8")
				+ "?architecture=" + arch + "&heap_size=normal&image_type=jdk&jvm_impl=hotspot&os=" + os + "&project=jdk&vendor=eclipse");
		Matcher pkg = Pattern.compile("\"package\"\\s*:\\s*\\{([^{}]*)\\}").matcher(json);
		if(!pkg.find())
			throw new IOException("Temurin release " + releaseName + " not available for " + os + "/" + arch);
		String link = field(pkg.group(1), "link");
		String checksum = field(pkg.group(1), "checksum");
		if(link==null || checksum==null)
			throw new IOException("Incomplete release information for " + releaseName);
		Matcher size = Pattern.compile("\"size\"\\s*:\\s*(\\d+)").matcher(pkg.group(1));
		return new String[] {link, checksum, field(pkg.group(1), "name"), size.find() ? size.group(1) : "-1"};
	}

	private static void install(Project project, String releaseName, File dir, Target target, String[] knownInfo) throws IOException {
		String[] info = knownInfo!=null ? knownInfo : packageInfo(project, releaseName, target.os(), target.arch());
		String link = info[0];
		String checksum = info[1];
		String fileName = info[2];
		log(project, "Downloading JDK " + releaseName + " (" + target.os() + "/" + target.arch() + ") for " + target.describe() + ": " + link);
		File archive = new File(dir.getParentFile(), fileName!=null ? fileName : releaseName + ".download");
		boolean installed = false;
		try {
			MessageDigest digest = MessageDigest.getInstance("SHA-256");
			// progress reports while it takes longer than sync.progress.interval (stalled connections)
			try(SyncProgress progress = new SyncProgress(project, "download " + archive.getName(), 1, Long.parseLong(info[3]));
					InputStream in = progress.wrap(open(link)); OutputStream out = new FileOutputStream(archive)){
				progress.file(archive.getName());
				byte[] buffer = new byte[1<<16];
				int n;
				while((n = in.read(buffer))>0) {
					digest.update(buffer, 0, n);
					out.write(buffer, 0, n);
				}
			}
			String actual = hex(digest.digest());
			if(checksum==null)
				log(project, "No SHA-256 published for " + link + ": not verified (" + actual + ")");
			else if(!actual.equalsIgnoreCase(checksum))
				throw new IOException("SHA-256 mismatch for " + link + ": expected " + checksum + ", got " + actual);
			log(project, "Installing JDK " + releaseName + " into " + dir + " (" + target.describe() + ")");
			target.extract(project, archive, dir);
			if(!isProvided(dir, target))
				throw new IOException("JDK not found after extraction: " + target.targetPath(dir));
			installed = true;
		} catch (NoSuchAlgorithmException e) {
			throw new IOException(e);
		}finally {
			// no partial download or extraction left behind: the next run starts over
			archive.delete();
			if(!installed) {
				File part = new File(dir.getAbsoluteFile().getParentFile(), dir.getName() + ".part");
				try {
					deleteRecursively(part);
				} catch (IOException e) {
					log(project, "Unable to delete the partial JDK " + part + ": " + e.getMessage());
				}
			}
		}
	}

	private static void log(Project project, String message) {
		if(project!=null)
			project.log(message, Project.MSG_INFO);
		else
			System.out.println(message);
	}

	private static javax.net.ssl.SSLSocketFactory socketFactory;

	/**
	 * TLS trusting the JDK's certificates and, on Windows, also the Windows certificate store
	 * (needed behind TLS-inspecting proxies whose CA is only installed in Windows).
	 */
	private static synchronized javax.net.ssl.SSLSocketFactory socketFactory() {
		if(socketFactory==null) {
			try {
				List<javax.net.ssl.X509TrustManager> managers = new java.util.ArrayList<>();
				managers.add(trustManager(null));
				if(System.getProperty("os.name", "").toLowerCase().startsWith("windows")) {
					try {
						java.security.KeyStore windows = java.security.KeyStore.getInstance("Windows-ROOT");
						windows.load(null, null);
						managers.add(trustManager(windows));
					} catch (Exception e) {
					}
				}
				javax.net.ssl.X509TrustManager composite = new javax.net.ssl.X509TrustManager() {
					@Override
					public void checkClientTrusted(java.security.cert.X509Certificate[] chain, String authType) throws java.security.cert.CertificateException {
						managers.get(0).checkClientTrusted(chain, authType);
					}
					@Override
					public void checkServerTrusted(java.security.cert.X509Certificate[] chain, String authType) throws java.security.cert.CertificateException {
						java.security.cert.CertificateException failure = null;
						for(javax.net.ssl.X509TrustManager manager : managers) {
							try {
								manager.checkServerTrusted(chain, authType);
								return;
							} catch (java.security.cert.CertificateException e) {
								failure = e;
							}
						}
						throw failure;
					}
					@Override
					public java.security.cert.X509Certificate[] getAcceptedIssuers() {
						List<java.security.cert.X509Certificate> issuers = new java.util.ArrayList<>();
						for(javax.net.ssl.X509TrustManager manager : managers)
							issuers.addAll(Arrays.asList(manager.getAcceptedIssuers()));
						return issuers.toArray(new java.security.cert.X509Certificate[issuers.size()]);
					}
				};
				javax.net.ssl.SSLContext context = javax.net.ssl.SSLContext.getInstance("TLS");
				context.init(null, new javax.net.ssl.TrustManager[] {composite}, null);
				socketFactory = context.getSocketFactory();
			} catch (Exception e) {
				socketFactory = javax.net.ssl.HttpsURLConnection.getDefaultSSLSocketFactory();
			}
		}
		return socketFactory;
	}

	private static javax.net.ssl.X509TrustManager trustManager(java.security.KeyStore keyStore) throws Exception {
		javax.net.ssl.TrustManagerFactory factory = javax.net.ssl.TrustManagerFactory.getInstance(javax.net.ssl.TrustManagerFactory.getDefaultAlgorithm());
		factory.init(keyStore);
		for(javax.net.ssl.TrustManager manager : factory.getTrustManagers()) {
			if(manager instanceof javax.net.ssl.X509TrustManager)
				return (javax.net.ssl.X509TrustManager)manager;
		}
		throw new IllegalStateException("no X509TrustManager");
	}

	/** Applies the TLS trust of {@link #socketFactory()} (JDK and Windows certificates) to an HTTPS connection. */
	static void trust(java.net.URLConnection connection) {
		if(connection instanceof javax.net.ssl.HttpsURLConnection)
			((javax.net.ssl.HttpsURLConnection)connection).setSSLSocketFactory(socketFactory());
	}

	/** Opens a download (https with the Windows certificate store, redirects followed manually). */
	static InputStream open(String link) throws IOException {
		return connect(link).getInputStream();
	}

	/** Connection of a download after following redirects (HTTP 200; https with the Windows certificate store). */
	static HttpURLConnection connect(String link) throws IOException {
		for(int redirects = 0; redirects<10; ++redirects) {
			HttpURLConnection connection = (HttpURLConnection)new URL(link).openConnection();
			if(connection instanceof javax.net.ssl.HttpsURLConnection)
				((javax.net.ssl.HttpsURLConnection)connection).setSSLSocketFactory(socketFactory());
			connection.setInstanceFollowRedirects(false);
			connection.setConnectTimeout(30000);
			connection.setReadTimeout(120000);
			connection.setRequestProperty("User-Agent", "qtjambi-build");
			int code = connection.getResponseCode();
			if(code>=300 && code<400) {
				String location = connection.getHeaderField("Location");
				connection.disconnect();
				if(location==null)
					throw new IOException("Redirect without location: " + link);
				link = new URL(new URL(link), location).toString();
				continue;
			}
			if(code!=200)
				throw new IOException("HTTP " + code + " for " + link);
			return connection;
		}
		throw new IOException("Too many redirects: " + link);
	}

	private static String get(String url) {
		try(InputStream in = open(url)){
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			byte[] buffer = new byte[8192];
			int n;
			while((n = in.read(buffer))>0)
				out.write(buffer, 0, n);
			return new String(out.toByteArray(), StandardCharsets.UTF_8);
		} catch (IOException e) {
			throw new BuildException("Unable to query " + url + ": " + e.getMessage(), e);
		}
	}

	private static String field(String json, String name) {
		Matcher matcher = Pattern.compile("\"" + Pattern.quote(name) + "\"\\s*:\\s*\"([^\"]*)\"").matcher(json);
		return matcher.find() ? matcher.group(1) : null;
	}

	private static String hex(byte[] bytes) {
		StringBuilder sb = new StringBuilder();
		for(byte b : bytes)
			sb.append(String.format("%02x", b));
		return sb.toString();
	}

	/** Adoptium architecture of a build configuration or of this machine (spec==null). */
	static String arch(String spec) {
		if(spec!=null)
			return spec.endsWith("arm64") ? "aarch64" : "x64";
		String arch = System.getProperty("os.arch", "").toLowerCase();
		return arch.equals("aarch64") || arch.equals("arm64") ? "aarch64" : "x64";
	}

	/**
	 * Extracts a zip archive into dir, stripping the archive's top directory; progress reports (read part of the
	 * archive, files, current file) every sync.progress.interval.
	 */
	static void unzip(Project project, File archive, File dir) throws IOException {
		File tmp = new File(dir.getAbsoluteFile().getParentFile(), dir.getName() + ".part");
		deleteRecursively(tmp);
		try(SyncProgress progress = new SyncProgress(project, "extract " + archive.getName(), -1, archive.length());
				ZipInputStream zip = new ZipInputStream(progress.wrap(new java.io.BufferedInputStream(Files.newInputStream(archive.toPath()), 1<<16)))){
			ZipEntry entry;
			while((entry = zip.getNextEntry())!=null) {
				String name = entry.getName().replace('\\', '/');
				progress.file(name);
				int idx = name.indexOf('/');
				if(idx<0 || idx==name.length()-1)
					continue;
				File file = new File(tmp, name.substring(idx+1));
				if(!file.getCanonicalPath().startsWith(tmp.getCanonicalPath()))
					throw new IOException("Invalid archive entry: " + name);
				if(entry.isDirectory()) {
					file.mkdirs();
				}else {
					file.getParentFile().mkdirs();
					Files.copy(zip, file.toPath(), StandardCopyOption.REPLACE_EXISTING);
				}
			}
		}
		if(!tmp.renameTo(dir))
			throw new IOException("Unable to move " + tmp + " to " + dir);
	}

	private static void deleteRecursively(File file) throws IOException {
		if(Files.isSymbolicLink(file.toPath())) { // the link only, never its target
			Files.delete(file.toPath());
			return;
		}
		if(!file.exists())
			return;
		File[] children = file.listFiles();
		if(children!=null) {
			for(File child : children)
				deleteRecursively(child);
		}
		Files.delete(file.toPath());
	}

	/** JDK on this machine. */
	static Target local(String spec) {
		final String os = System.getProperty("os.name", "").toLowerCase();
		final String arch = arch(spec);
		return new Target() {
			@Override public String os() { return os.startsWith("windows") ? "windows" : os.startsWith("mac") ? "mac" : "linux"; }
			@Override public String arch() { return arch; }
			@Override public boolean isDirectory(String path) { return new File(path).isDirectory(); }
			@Override public String targetPath(File localDir) { return localDir.getAbsolutePath(); }
			@Override public String describe() { return "local " + os() + "-" + arch; }
			@Override
			public void extract(Project project, File archive, File dir) throws IOException {
				if(archive.getName().endsWith(".zip")) {
					unzip(project, archive, dir);
				}else {
					File tmp = new File(dir.getParentFile(), dir.getName() + ".part");
					deleteRecursively(tmp);
					tmp.mkdirs();
					// tar -v lists each extracted file: progress reports
					SyncProgress.runCountingLines(project, "extract " + archive.getName(),
							Arrays.asList("tar", "-xzvf", archive.getAbsolutePath(), "--strip-components=1", "-C", tmp.getAbsolutePath()));
					// macOS archives: the JDK home is <top>/Contents/Home
					File home = new File(tmp, "Contents" + File.separator + "Home");
					if(home.isDirectory()) {
						if(!home.renameTo(dir))
							throw new IOException("Unable to move " + home + " to " + dir);
						deleteRecursively(tmp);
					}else if(!tmp.renameTo(dir)) {
						throw new IOException("Unable to move " + tmp + " to " + dir);
					}
				}
			}
		};
	}

	static void run(List<String> command) throws IOException {
		try {
			Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				byte[] buffer = new byte[4096];
				int n;
				while((n = in.read(buffer))>0)
					out.write(buffer, 0, n);
			}
			if(process.waitFor()!=0)
				throw new IOException(String.join(" ", command) + " failed: " + new String(out.toByteArray(), StandardCharsets.UTF_8).trim());
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new IOException(e);
		}
	}
}
