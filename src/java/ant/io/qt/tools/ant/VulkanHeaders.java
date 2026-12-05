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

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.nio.channels.FileLock;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.util.Map;
import java.util.concurrent.ConcurrentHashMap;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * Vulkan headers for builds without a Vulkan SDK and without system headers (/usr/include/vulkan, on a cross host
 * also in its sysroot). QtJambi only needs the headers that Qt's
 * qvulkaninstance.h includes (vulkan/ and vk_video/), no Vulkan library: they are taken from the Khronos
 * Vulkan-Headers archive (vulkan.headers.url with vulkan.headers.version, build.properties), downloaded once
 * into <code>${resourcesdir}/vulkan/&lt;version&gt;/include</code> and verified against vulkan.headers.sha256
 * if given. Downloads are disabled by <code>-Dvulkan.download=false</code>.
 */
final class VulkanHeaders {
	static final String VERSION_PROPERTY = "vulkan.headers.version";
	static final String URL_PROPERTY = "vulkan.headers.url";
	static final String SHA256_PROPERTY = "vulkan.headers.sha256";
	static final String DOWNLOAD_PROPERTY = "vulkan.download";

	private VulkanHeaders() {}

	/** Results per version directory: the headers' directory or "" if they cannot be provided. */
	private static final Map<String,String> provided = new ConcurrentHashMap<>();

	/**
	 * Order: headers of vulkan.headers.version downloaded before, a download of vulkan.headers.version, the headers
	 * of an Android NDK (copied once; without version, with vulkan.download=false or if the download failed).
	 * @return the directory containing include/vulkan (to be used as VULKAN_HOME), or null if neither a download
	 *         nor an NDK with Vulkan headers is available
	 */
	static String ensure(Project project) {
		if(project==null)
			return null;
		String version = PlatformProperties.lookup(project, VERSION_PROPERTY, null, null);
		version = version==null ? "" : version.trim();
		File dir = version.isEmpty() ? null : new File(resourcesDir(project), "vulkan" + File.separator + version).getAbsoluteFile();
		String result = provided.computeIfAbsent(dir==null ? "" : dir.getPath(), key->{
			// 1. headers downloaded before
			if(dir!=null && isComplete(dir))
				return dir.getPath();
			// 2. download
			if(dir!=null && !"false".equalsIgnoreCase(project.getProperty(DOWNLOAD_PROPERTY))) {
				try {
					install(project, dir);
					return dir.getPath();
				} catch (IOException | BuildException e) {
					project.log("Vulkan headers " + dir.getName() + " not available: " + e.getMessage(), Project.MSG_WARN);
				}
			}
			// 3. the headers of an Android NDK (without download or if it failed)
			String ndkHeaders = fromNdk(project);
			return ndkHeaders!=null ? ndkHeaders : "";
		});
		return result.isEmpty() ? null : result;
	}

	/** Header file whose presence means Vulkan headers are installed in an include directory. */
	static final String PROBE = "vulkan/vulkan_core.h";

	/** Include directories of the system searched by the compiler without VULKAN_HOME (Linux, macOS with Homebrew). */
	static final String[] SYSTEM_INCLUDE_DIRS = {"/usr/include", "/usr/local/include", "/opt/homebrew/include"};

	/** Whether this machine has Vulkan headers in a system include directory (always false on Windows). */
	static boolean systemHeadersPresent() {
		if(System.getProperty("os.name", "").toLowerCase().startsWith("windows"))
			return false;
		for(String dir : SYSTEM_INCLUDE_DIRS) {
			if(new File(dir, PROBE).isFile())
				return true;
		}
		return false;
	}

	private static File resourcesDir(Project project) {
		String resources = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), "resourcesdir");
		return resources==null || resources.isEmpty() ? new File(project.getBaseDir(), "resources") : new File(resources);
	}

	private static boolean isComplete(File dir) {
		return isIncludeDir(new File(dir, "include"));
	}

	/**
	 * Whether an include directory has vulkan/vulkan_core.h with all headers it includes by "..."
	 * (vk_platform.h, newer versions also vk_video/*.h).
	 */
	private static boolean isIncludeDir(File include) {
		File vulkanDir = new File(include, "vulkan");
		File core = new File(vulkanDir, "vulkan_core.h");
		if(!core.isFile())
			return false;
		try {
			java.util.regex.Matcher m = java.util.regex.Pattern.compile("(?m)^\\s*#\\s*include\\s+\"([^\"]+)\"")
					.matcher(new String(Files.readAllBytes(core.toPath()), java.nio.charset.StandardCharsets.UTF_8));
			while(m.find()) {
				String header = m.group(1);
				if(!new File(vulkanDir, header).isFile() && !new File(include, header).isFile())
					return false;
			}
		} catch (IOException e) {
			return false;
		}
		return true;
	}

	/**
	 * Vulkan headers of an Android NDK: the NDK's sysroot (toolchains/llvm/prebuilt/&lt;host&gt;/sysroot/usr/include)
	 * cannot be used as include directory of other targets (Android libc headers), so its vulkan/ and vk_video/ are
	 * copied once into ${resourcesdir}/vulkan/ndk-&lt;NDK directory&gt;/include.
	 * NDKs: qtjambi.android.ndk, ndk, ANDROID_NDK, ANDROID_NDK_ROOT, ANDROID_NDK_HOME,
	 * ${resourcesdir}/android/&lt;os&gt;/android-ndk-*, &lt;Android SDK&gt;/ndk/* and ndk-bundle.
	 * @return the directory containing include/vulkan, or null if there is no NDK with Vulkan headers
	 */
	private static String fromNdk(Project project) {
		for(File ndk : ndks(project)) {
			File[] prebuilt = new File(ndk, "toolchains" + File.separator + "llvm" + File.separator + "prebuilt").listFiles(File::isDirectory);
			if(prebuilt==null)
				continue;
			for(File host : prebuilt) {
				File include = new File(host, "sysroot" + File.separator + "usr" + File.separator + "include");
				if(!isIncludeDir(include))
					continue;
				File dir = new File(resourcesDir(project), "vulkan" + File.separator + "ndk-" + ndk.getName()).getAbsoluteFile();
				if(isComplete(dir))
					return dir.getPath();
				File part = new File(dir.getParentFile(), dir.getName() + ".part");
				try {
					deleteRecursively(part);
					for(String sub : new String[] {"vulkan", "vk_video"}) {
						File source = new File(include, sub);
						if(source.isDirectory())
							copyDirectory(source, new File(part, "include" + File.separator + sub));
					}
					deleteRecursively(dir);
					Files.move(part.toPath(), dir.toPath(), StandardCopyOption.ATOMIC_MOVE);
					project.log("Vulkan headers of the Android NDK " + ndk + " provided in " + dir, Project.MSG_INFO);
					return dir.getPath();
				} catch (IOException e) {
					project.log("Unable to copy the Vulkan headers of " + ndk + ": " + e.getMessage(), Project.MSG_WARN);
					// no partial copy left behind
					deletePartial(project, part);
				}
			}
		}
		return null;
	}

	/** Android NDK directories that may exist on this machine (most specific first). */
	private static java.util.List<File> ndks(Project project) {
		java.util.List<File> result = new java.util.ArrayList<>();
		java.util.Set<String> seen = new java.util.HashSet<>();
		java.util.function.Consumer<File> add = f->{
			if(f!=null && f.isDirectory() && seen.add(f.getAbsolutePath()))
				result.add(f.getAbsoluteFile());
		};
		java.util.function.Consumer<File> addVersions = dir->{
			File[] versions = dir.listFiles(File::isDirectory);
			if(versions!=null) {
				java.util.Arrays.sort(versions, (a,b)->AndroidSdk.compareVersions(b.getName(), a.getName())); // newest first
				for(File v : versions)
					add.accept(v);
			}
		};
		for(String property : new String[] {"qtjambi.android.ndk", "ndk"}) {
			String value = project.getProperty(property);
			if(value!=null && !value.isEmpty())
				add.accept(new File(value));
		}
		for(String variable : new String[] {"ANDROID_NDK", "ANDROID_NDK_ROOT", "ANDROID_NDK_HOME"}) {
			String value = System.getenv(variable);
			if(value!=null && !value.isEmpty())
				add.accept(new File(value));
		}
		File android = new File(resourcesDir(project), "android");
		for(String os : new String[] {"windows", "linux", "mac"}) {
			File[] dirs = new File(android, os).listFiles(f->f.isDirectory() && f.getName().startsWith("android-ndk-"));
			if(dirs!=null) {
				java.util.Arrays.sort(dirs, (a,b)->b.getName().compareTo(a.getName()));
				for(File d : dirs)
					add.accept(d);
			}
		}
		java.util.List<String> sdks = new java.util.ArrayList<>();
		String configured = PlatformProperties.lookup(project, "android.sdk", null, null);
		if(configured!=null)
			sdks.add(configured.trim());
		sdks.add(System.getenv("ANDROID_HOME"));
		sdks.add(System.getenv("ANDROID_SDK_ROOT"));
		if(System.getenv("LOCALAPPDATA")!=null)
			sdks.add(System.getenv("LOCALAPPDATA") + File.separator + "Android" + File.separator + "Sdk");
		sdks.add(System.getProperty("user.home") + File.separator + "Android" + File.separator + "Sdk");
		sdks.add(System.getProperty("user.home") + File.separator + "Library" + File.separator + "Android" + File.separator + "sdk");
		sdks.add(new File(android, "sdk").getAbsolutePath());
		for(String sdk : sdks) {
			if(sdk==null || sdk.isEmpty())
				continue;
			addVersions.accept(new File(sdk, "ndk"));
			add.accept(new File(sdk, "ndk-bundle"));
		}
		return result;
	}

	private static void copyDirectory(File source, File target) throws IOException {
		target.mkdirs();
		File[] children = source.listFiles();
		if(children==null)
			return;
		for(File child : children) {
			File dest = new File(target, child.getName());
			if(child.isDirectory())
				copyDirectory(child, dest);
			else
				Files.copy(child.toPath(), dest.toPath(), StandardCopyOption.REPLACE_EXISTING);
		}
	}

	/** Downloads the archive and extracts its include directory into dir (via dir.part, under a lock). */
	private static void install(Project project, File dir) throws IOException {
		String version = dir.getName();
		String pattern = PlatformProperties.lookup(project, URL_PROPERTY, null, null);
		if(pattern==null || pattern.trim().isEmpty())
			throw new BuildException("Downloading the Vulkan headers needs " + URL_PROPERTY
					+ " (e.g. https://github.com/KhronosGroup/Vulkan-Headers/archive/refs/tags/v%1$s.zip) in build.properties");
		String url = String.format(pattern.trim(), version);
		String sha256 = PlatformProperties.lookup(project, SHA256_PROPERTY, null, null);
		File parent = dir.getParentFile();
		parent.mkdirs();
		File lockFile = new File(parent, version + ".lock");
		try(RandomAccessFile raf = new RandomAccessFile(lockFile, "rw"); FileLock lock = raf.getChannel().lock()){
			// another build may have provided them meanwhile
			if(isComplete(dir))
				return;
			project.log("Downloading Vulkan headers " + version + ": " + url, Project.MSG_INFO);
			File zip = new File(parent, version + ".download.zip");
			File part = new File(parent, version + ".part");
			boolean installed = false;
			try {
				MessageDigest digest = MessageDigest.getInstance("SHA-256");
				// progress reports while it takes longer than sync.progress.interval (stalled connections);
				// GitHub generates the archive on the fly, so its size is unknown
				try(SyncProgress progress = new SyncProgress(project, "download Vulkan headers " + version, 1, -1);
						InputStream in = progress.wrap(JdkProvider.open(url)); OutputStream out = Files.newOutputStream(zip.toPath())){
					progress.file(zip.getName());
					byte[] buffer = new byte[1<<16];
					int n;
					while((n = in.read(buffer))>0) {
						digest.update(buffer, 0, n);
						out.write(buffer, 0, n);
					}
				}
				StringBuilder hex = new StringBuilder();
				for(byte b : digest.digest())
					hex.append(String.format("%02x", b));
				if(sha256!=null && !sha256.trim().isEmpty() && !hex.toString().equalsIgnoreCase(sha256.trim()))
					throw new IOException("SHA-256 mismatch for " + url + ": " + hex);
				if(sha256==null || sha256.trim().isEmpty())
					project.log("Vulkan headers " + version + ": SHA-256 " + hex + " (set " + SHA256_PROPERTY + " to verify downloads)", Project.MSG_VERBOSE);
				deleteRecursively(part);
				int files = extractInclude(zip, part);
				if(files==0 || !isComplete(part))
					throw new IOException("No include/vulkan/vulkan_core.h in " + url);
				deleteRecursively(dir);
				Files.move(part.toPath(), dir.toPath(), StandardCopyOption.ATOMIC_MOVE);
				installed = true;
				project.log("Vulkan headers " + version + " provided in " + dir + " (" + files + " files)", Project.MSG_INFO);
			} catch (java.security.NoSuchAlgorithmException e) {
				throw new IOException(e);
			} finally {
				// no partial download or extraction left behind: the next run starts over
				zip.delete();
				if(!installed)
					deletePartial(project, part);
			}
		} finally {
			lockFile.delete();
		}
	}

	/** Extracts &lt;top&gt;/include/** of the archive into target/include; returns the number of files. */
	private static int extractInclude(File zip, File target) throws IOException {
		int count = 0;
		String root = target.getCanonicalPath() + File.separator;
		try(ZipInputStream in = new ZipInputStream(Files.newInputStream(zip.toPath()))){
			ZipEntry entry;
			while((entry = in.getNextEntry())!=null) {
				String name = entry.getName();
				int idx = name.indexOf('/');
				if(idx<0)
					continue;
				name = name.substring(idx+1); // without the top directory, e.g. Vulkan-Headers-1.4.363/
				if(!name.startsWith("include/") || entry.isDirectory())
					continue;
				File file = new File(target, name.replace('/', File.separatorChar));
				if(!file.getCanonicalPath().startsWith(root))
					throw new IOException("Invalid archive entry: " + entry.getName());
				file.getParentFile().mkdirs();
				Files.copy(in, file.toPath(), StandardCopyOption.REPLACE_EXISTING);
				++count;
			}
		}
		return count;
	}

	/** Deletes a partial download or copy; a failure is only logged. */
	private static void deletePartial(Project project, File part) {
		try {
			deleteRecursively(part);
		} catch (IOException e) {
			project.log("Unable to delete the partial Vulkan headers " + part + ": " + e.getMessage(), Project.MSG_WARN);
		}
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
		if(!file.delete())
			throw new IOException("Unable to delete " + file);
	}
}
