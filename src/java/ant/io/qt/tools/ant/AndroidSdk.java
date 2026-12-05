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
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;

/**
 * Sets up the Android SDK and emulator needed for the Android unit tests, from scratch if necessary:
 * <ol>
 * <li>Android SDK command-line tools (downloaded from <code>android.repository</code> of build.properties,
 *     SHA-1 checked) if sdkmanager is missing</li>
 * <li>SDK packages: platform-tools, build-tools, platform, emulator and the system image for the emulator.
 *     Installing requires the SDK licenses to be accepted: <code>android.sdk.licenses=accept</code></li>
 * <li>An emulator (AVD) if none exists for the configuration</li>
 * </ol>
 * Settings (platform.properties or ant properties):
 * <ul>
 * <li><code>android.sdk</code> - SDK directory (created if missing; default for a new SDK: resources/android/sdk)</li>
 * <li><code>android.sdk.setup</code> - <code>false</code> disables installing anything</li>
 * <li><code>android.sdk.licenses</code> - <code>accept</code> accepts the Android SDK licenses for installing packages</li>
 * <li><code>android.buildtools</code> (default 35.0.0), <code>android.platform</code> (default android-34),
 *     <code>android.systemimage</code> (default system-images;android-34;google_apis;&lt;x86_64|arm64-v8a&gt; by host)</li>
 * </ul>
 */
final class AndroidSdk {
	/** Property with the URL of Google's SDK repository (build.properties; also used for the NDK download). */
	static final String REPOSITORY_PROPERTY = "android.repository";

	/** SDK repository from android.repository (build.properties, platform.properties or -D), ending with '/'. */
	private String repository() {
		String url = setting(REPOSITORY_PROPERTY, "");
		if(url.isEmpty())
			throw new BuildException("Downloading the Android command-line tools needs " + REPOSITORY_PROPERTY
					+ " (e.g. https://dl.google.com/android/repository) in build.properties");
		return url.endsWith("/") ? url : url + "/";
	}
	static final boolean WINDOWS = System.getProperty("os.name", "").toLowerCase().startsWith("windows");
	private static final boolean MAC = System.getProperty("os.name", "").toLowerCase().startsWith("mac");

	private final Project project;
	final File dir;

	private AndroidSdk(Project project, File dir) {
		this.project = project;
		this.dir = dir;
	}

	static String exe(String name, boolean script) {
		return WINDOWS ? name + (script ? ".bat" : ".exe") : name;
	}

	private String setting(String key, String defaultValue) {
		String value = PlatformProperties.lookup(project, key, null, null);
		return value==null ? defaultValue : value.trim();
	}

	/** ABI of system images runnable on this machine (x86_64 images run arm64 apps by translation). */
	static String hostImageAbi() {
		String arch = System.getProperty("os.arch", "").toLowerCase();
		return arch.equals("aarch64") || arch.equals("arm64") ? "arm64-v8a" : "x86_64";
	}

	String buildToolsVersion() { return setting("android.buildtools", "35.0.0"); }
	String platform() { return setting("android.platform", "android-34"); }
	String systemImage() { return setting("android.systemimage", "system-images;" + platform() + ";google_apis;" + hostImageAbi()); }

	/** Default system image for 32 bit ARM apps on an x86_64 machine: Android 11 x86 images translate armeabi-v7a. */
	static final String ARM32_TRANSLATING_IMAGE = "system-images;android-30;google_apis;x86";

	/**
	 * System image of the emulator for an app ABI: android.systemimage@&lt;osname&gt;, otherwise by machine:
	 * <ul>
	 * <li>x86_64 machine: armeabi-v7a on the translating {@link #ARM32_TRANSLATING_IMAGE} (newer images translate
	 *     arm64 only), everything else on {@link #systemImage()} (x86_64 image: x86 natively, arm64 translated)</li>
	 * <li>arm64 machine: arm64-v8a only (no x86 emulation; Apple Silicon runs no 32 bit ARM code at all)</li>
	 * </ul>
	 * @return the image or null if no emulator on this machine runs the ABI
	 */
	String systemImage(String osname, String abi) {
		String configured = PlatformProperties.lookup(project, "android.systemimage.", osname, null);
		if(configured!=null)
			return configured.trim();
		if(hostImageAbi().equals("x86_64"))
			return abi.equals("armeabi-v7a") ? ARM32_TRANSLATING_IMAGE : systemImage();
		return abi.equals("arm64-v8a") ? systemImage() : null;
	}

	/** Installs a system image if missing (unless android.sdk.setup=false). */
	void ensureSystemImage(String image) {
		if(new File(dir, image.replace(';', File.separatorChar) + File.separator + "system.img").isFile())
			return;
		if("false".equalsIgnoreCase(setting("android.sdk.setup", "true")))
			throw new BuildException("Android SDK " + dir + " lacks " + image + " and android.sdk.setup=false");
		install(Arrays.asList(image), true, false);
	}

	/**
	 * Finds the SDK (android.sdk, ANDROID_HOME, ANDROID_SDK_ROOT, default locations) and installs what the tests
	 * need, unless android.sdk.setup=false.
	 * @param withEmulator whether the emulator and its system image are needed
	 * @param withBuild whether build-tools and platform are needed (not to install a prebuilt app)
	 */
	static AndroidSdk ensure(Project project, boolean withEmulator, boolean withBuild) {
		AndroidSdk sdk = new AndroidSdk(project, locate(project).getAbsoluteFile());
		List<String> missing = sdk.missingPackages(withEmulator, withBuild);
		if(!missing.isEmpty()) {
			if("false".equalsIgnoreCase(sdk.setting("android.sdk.setup", "true")))
				throw new BuildException("Android SDK " + sdk.dir + " lacks " + missing + " and android.sdk.setup=false");
			sdk.install(missing, withEmulator, withBuild);
		}
		if(withEmulator)
			sdk.checkAcceleration();
		return sdk;
	}

	/**
	 * The SDK directory: android.sdk, otherwise the first of ANDROID_HOME, ANDROID_SDK_ROOT and the default locations
	 * containing platform-tools, otherwise resources/android/sdk (where a new SDK is set up).
	 */
	private static File locate(Project project) {
		String configured = PlatformProperties.lookup(project, "android.sdk", null, null);
		if(configured!=null) {
			configured = configured.trim();
			if(configured.equals("~") || configured.startsWith("~/"))
				configured = System.getProperty("user.home") + configured.substring(1);
			return new File(configured);
		}
		List<String> candidates = new ArrayList<>();
		candidates.add(System.getenv("ANDROID_HOME"));
		candidates.add(System.getenv("ANDROID_SDK_ROOT"));
		if(System.getenv("LOCALAPPDATA")!=null)
			candidates.add(System.getenv("LOCALAPPDATA") + "\\Android\\Sdk");
		candidates.add(System.getProperty("user.home") + "/Android/Sdk");
		candidates.add(System.getProperty("user.home") + "/Library/Android/sdk");
		candidates.add(new File(project.getBaseDir(), "resources" + File.separator + "android" + File.separator + "sdk").getAbsolutePath());
		for(String candidate : candidates) {
			if(candidate!=null && new File(candidate, "platform-tools").isDirectory())
				return new File(candidate);
		}
		return new File(candidates.get(candidates.size()-1));
	}

	/**
	 * The platform of an existing SDK to compile against (android.jar), without installing anything:
	 * android.platform if present there, otherwise the newest platform with android.jar (as Qt chooses the
	 * compile SDK). Null without an SDK platform.
	 */
	static File findPlatformDir(Project project) {
		AndroidSdk sdk = new AndroidSdk(project, locate(project).getAbsoluteFile());
		File configured = new File(sdk.dir, "platforms" + File.separator + sdk.platform());
		if(new File(configured, "android.jar").isFile())
			return configured;
		File[] dirs = new File(sdk.dir, "platforms").listFiles(f->new File(f, "android.jar").isFile());
		if(dirs==null || dirs.length==0)
			return null;
		Arrays.sort(dirs, (a,b)->comparePlatforms(a.getName(), b.getName()));
		return dirs[dirs.length-1];
	}

	/** Orders platform directories like android-33, android-33-ext5, android-34 by API level, then extension. */
	static int comparePlatforms(String a, String b) {
		int[] pa = platformLevel(a), pb = platformLevel(b);
		if(pa[0]!=pb[0])
			return Integer.compare(pa[0], pb[0]);
		if(pa[1]!=pb[1])
			return Integer.compare(pa[1], pb[1]);
		return a.compareTo(b);
	}

	private static int[] platformLevel(String name) {
		java.util.regex.Matcher m = java.util.regex.Pattern.compile("android-(\\d+)(?:-ext(\\d+))?").matcher(name);
		if(m.find())
			return new int[] {Integer.parseInt(m.group(1)), m.group(2)==null ? 0 : Integer.parseInt(m.group(2))};
		return new int[] {-1, 0};
	}

	private List<String> missingPackages(boolean withEmulator, boolean withBuild) {
		List<String> missing = new ArrayList<>();
		if(!new File(dir, "platform-tools" + File.separator + exe("adb", false)).isFile())
			missing.add("platform-tools");
		if(withBuild) {
			if(!new File(dir, "build-tools" + File.separator + buildToolsVersion() + File.separator + exe("d8", true)).isFile()
					&& latestBuildTools()==null)
				missing.add("build-tools;" + buildToolsVersion());
			if(!new File(dir, "platforms" + File.separator + platform() + File.separator + "android.jar").isFile())
				missing.add("platforms;" + platform());
		}
		if(withEmulator) {
			if(!new File(dir, "emulator" + File.separator + exe("emulator", false)).isFile())
				missing.add("emulator");
			if(!new File(dir, systemImage().replace(';', File.separatorChar) + File.separator + "system.img").isFile())
				missing.add(systemImage());
		}
		return missing;
	}

	/** build-tools directory with the highest version containing d8. */
	File latestBuildTools() {
		File[] dirs = new File(dir, "build-tools").listFiles(f->new File(f, exe("d8", true)).isFile());
		if(dirs==null || dirs.length==0)
			return null;
		Arrays.sort(dirs, (a,b)->compareVersions(a.getName(), b.getName()));
		return dirs[dirs.length-1];
	}

	static int compareVersions(String a, String b) {
		String[] va = a.replaceAll("[^0-9.]", "").split("\\."), vb = b.replaceAll("[^0-9.]", "").split("\\.");
		for(int i=0; i<Math.max(va.length, vb.length); ++i) {
			int x = i<va.length && !va[i].isEmpty() ? Integer.parseInt(va[i]) : 0;
			int y = i<vb.length && !vb[i].isEmpty() ? Integer.parseInt(vb[i]) : 0;
			if(x!=y)
				return Integer.compare(x, y);
		}
		return a.compareTo(b);
	}

	File sdkmanager() {
		return new File(dir, "cmdline-tools" + File.separator + "latest" + File.separator + "bin" + File.separator + exe("sdkmanager", true));
	}

	File avdmanager() {
		return new File(dir, "cmdline-tools" + File.separator + "latest" + File.separator + "bin" + File.separator + exe("avdmanager", true));
	}

	private void requireLicenses(String what) {
		if(!"accept".equalsIgnoreCase(setting("android.sdk.licenses", ""))) {
			throw new BuildException(what + " requires accepting the Android SDK licenses (https://developer.android.com/studio/terms;"
					+ " with existing command-line tools also: sdkmanager --licenses)."
					+ " After reviewing them set android.sdk.licenses=accept in platform.properties.");
		}
	}

	private void install(List<String> packages, boolean withEmulator, boolean withBuild) {
		requireLicenses("Installing the Android SDK packages " + packages + " into " + dir);
		if(!sdkmanager().isFile())
			installCommandLineTools();
		project.log("Accepting the Android SDK licenses (android.sdk.licenses=accept)");
		// answer every license question with yes
		StringBuilder yes = new StringBuilder();
		for(int i=0; i<50; ++i)
			yes.append("y\n");
		run(yes.toString(), sdkmanager().getAbsolutePath(), "--sdk_root=" + dir.getAbsolutePath(), "--licenses");
		project.log("Installing Android SDK packages " + packages + " into " + dir);
		List<String> command = new ArrayList<>(Arrays.asList(sdkmanager().getAbsolutePath(), "--sdk_root=" + dir.getAbsolutePath(), "--install"));
		command.addAll(packages);
		runWithProgress("sdkmanager", yes.toString(), command.toArray(new String[command.size()]));
		List<String> stillMissing = new ArrayList<>(packages);
		stillMissing.retainAll(missingPackages(withEmulator, withBuild));
		if(!stillMissing.isEmpty())
			throw new BuildException("Android SDK packages not installed: " + stillMissing);
	}

	/** @return {url, sha1, size or -1} of the latest command-line tools for this OS from Google's SDK repository */
	String[] commandLineToolsArchive() {
		String hostOs = WINDOWS ? "windows" : MAC ? "macosx" : "linux";
		String repository = repository();
		String xml = text(repository + "repository2-3.xml");
		Matcher pkg = Pattern.compile("<remotePackage path=\"cmdline-tools;latest\">(.*?)</remotePackage>", Pattern.DOTALL).matcher(xml);
		if(!pkg.find())
			throw new BuildException("cmdline-tools not found in " + repository + "repository2-3.xml");
		Matcher archive = Pattern.compile("<archive>(.*?)</archive>", Pattern.DOTALL).matcher(pkg.group(1));
		while(archive.find()) {
			String a = archive.group(1);
			if(a.contains("<host-os>" + hostOs + "</host-os>")) {
				Matcher u = Pattern.compile("<url>([^<]+)</url>").matcher(a);
				Matcher c = Pattern.compile("<checksum[^>]*>([0-9a-fA-F]+)</checksum>").matcher(a);
				Matcher s = Pattern.compile("<size>(\\d+)</size>").matcher(a);
				if(u.find() && c.find())
					return new String[] {repository + u.group(1).trim(), c.group(1), s.find() ? s.group(1) : "-1"};
			}
		}
		throw new BuildException("No Android command-line tools for " + hostOs);
	}

	/** Downloads the latest command-line tools (sdkmanager, avdmanager) into cmdline-tools/latest. */
	private void installCommandLineTools() {
		requireLicenses("Downloading the Android command-line tools into " + dir);
		String[] archiveInfo = commandLineToolsArchive();
		String url = archiveInfo[0], sha1 = archiveInfo[1];
		project.log("Downloading Android command-line tools: " + url);
		File zip = new File(dir, "cmdline-tools.download.zip");
		File part = null;
		try {
			dir.mkdirs();
			MessageDigest digest = MessageDigest.getInstance("SHA-1");
			// progress reports while it takes longer than sync.progress.interval (stalled connections)
			try(SyncProgress progress = new SyncProgress(project, "download " + zip.getName(), 1, Long.parseLong(archiveInfo[2]));
					InputStream in = progress.wrap(open(url)); OutputStream out = Files.newOutputStream(zip.toPath())){
				progress.file(new File(url).getName());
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
			if(!hex.toString().equalsIgnoreCase(sha1))
				throw new BuildException("SHA-1 mismatch for " + url);
			// the archive contains cmdline-tools/...; sdkmanager expects cmdline-tools/latest/...
			// extracted into latest.part and renamed when complete, so that a failure leaves no partial tools
			File latest = new File(dir, "cmdline-tools" + File.separator + "latest");
			File target = new File(latest.getParentFile(), "latest.part");
			part = target;
			deleteRecursively(target);
			try(SyncProgress progress = new SyncProgress(project, "extract " + zip.getName(), -1, zip.length());
					ZipInputStream in = new ZipInputStream(progress.wrap(new java.io.BufferedInputStream(Files.newInputStream(zip.toPath()), 1<<16)))){
				ZipEntry entry;
				while((entry = in.getNextEntry())!=null) {
					String name = entry.getName();
					progress.file(name);
					int idx = name.indexOf('/');
					if(idx<0 || idx==name.length()-1)
						continue;
					File file = new File(target, name.substring(idx+1));
					if(!file.getCanonicalPath().startsWith(target.getCanonicalPath()))
						throw new IOException("Invalid archive entry: " + name);
					if(entry.isDirectory()) {
						file.mkdirs();
					}else {
						file.getParentFile().mkdirs();
						Files.copy(in, file.toPath(), StandardCopyOption.REPLACE_EXISTING);
						if(!WINDOWS && name.contains("/bin/"))
							file.setExecutable(true);
					}
				}
			}
			deleteRecursively(latest);
			Files.move(target.toPath(), latest.toPath(), StandardCopyOption.ATOMIC_MOVE);
			part = null;
		} catch (IOException | java.security.NoSuchAlgorithmException e) {
			throw new BuildException("Unable to install the Android command-line tools: " + e.getMessage(), e);
		}finally {
			// no partial download or extraction left behind: the next run starts over
			zip.delete();
			if(part!=null) {
				try {
					deleteRecursively(part);
				} catch (IOException e) {
					project.log("Unable to delete the partial Android command-line tools " + part + ": " + e.getMessage(), Project.MSG_WARN);
				}
			}
		}
	}

	/** Deletes a file or directory tree; a symbolic link is deleted itself, never its target. */
	private static void deleteRecursively(File file) throws IOException {
		if(Files.isSymbolicLink(file.toPath())) {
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

	/** Fails with a hint if the emulator cannot use hardware acceleration. */
	private void checkAcceleration() {
		String output = runOutput(new File(dir, "emulator" + File.separator + exe("emulator", false)).getAbsolutePath(), "-accel-check");
		// "accel:\n0\n..." is success (macOS reports e.g. "Hypervisor.Framework OS X Version 14.5" without further text)
		if(!output.contains("is installed and usable") && !output.trim().matches("(?s)accel:\\s*0\\s.*")) {
			throw new BuildException("The Android emulator has no hardware acceleration:\n" + output.trim()
					+ (WINDOWS ? "\nEnable the Windows feature \"Windows Hypervisor Platform\" (requires a restart)." : ""));
		}
	}

	/** AVD home: ANDROID_AVD_HOME or ~/.android/avd */
	static File avdHome() {
		String avdHome = System.getenv("ANDROID_AVD_HOME");
		return new File(avdHome!=null ? avdHome : System.getProperty("user.home") + File.separator + ".android" + File.separator + "avd");
	}

	/** ABI of an existing AVD, or null if it does not exist. */
	static String avdAbi(String name) {
		Properties config = new Properties();
		try(FileInputStream fis = new FileInputStream(new File(avdHome(), name + ".avd" + File.separator + "config.ini"))){
			config.load(fis);
		} catch (IOException e) {
			return null;
		}
		return config.getProperty("abi.type");
	}

	/**
	 * System image package of an existing AVD (image.sysdir.1, e.g. system-images;android-30;google_apis;x86),
	 * or null if unknown. The AVD may have been created with another SDK that had this image.
	 */
	static String avdImage(String name) {
		// read as plain lines, not as Properties: on Windows the value has backslashes
		// (system-images\android-30\google_apis\x86\), which Properties would take as escapes and drop
		String sysdir = null;
		try {
			for(String line : java.nio.file.Files.readAllLines(new File(avdHome(), name + ".avd" + File.separator + "config.ini").toPath(), java.nio.charset.StandardCharsets.UTF_8)) {
				int eq = line.indexOf('=');
				if(eq>0 && line.substring(0, eq).trim().equals("image.sysdir.1"))
					sysdir = line.substring(eq+1);
			}
		} catch (IOException e) {
			return null;
		}
		if(sysdir==null || sysdir.trim().isEmpty())
			return null;
		String image = sysdir.trim().replace('\\', '/');
		while(image.endsWith("/"))
			image = image.substring(0, image.length()-1);
		return image.startsWith("system-images/") ? image.replace('/', ';') : null;
	}

	/**
	 * Creates an emulator (Pixel 6 with 4 GB RAM and 10 GB data) with the system image of this SDK.
	 */
	void createAvd(String name) {
		createAvd(name, systemImage());
	}

	/** Creates an emulator (Pixel 6 with 4 GB RAM and 10 GB data) with the given system image. */
	void createAvd(String name, String image) {
		if(!avdmanager().isFile())
			installCommandLineTools();
		project.log("Creating Android emulator " + name + " (" + image + ")");
		run("no\n", avdmanager().getAbsolutePath(), "create", "avd", "--name", name, "--package", image, "--device", "pixel_6", "--force");
		File config = new File(avdHome(), name + ".avd" + File.separator + "config.ini");
		try {
			String text = new String(Files.readAllBytes(config.toPath()), StandardCharsets.UTF_8);
			text = setIni(text, "hw.ramSize", "4096M");
			text = setIni(text, "disk.dataPartition.size", "10G");
			text = setIni(text, "hw.keyboard", "yes");
			Files.write(config.toPath(), text.getBytes(StandardCharsets.UTF_8));
		} catch (IOException e) {
			throw new BuildException("Unable to configure emulator " + name + ": " + e.getMessage(), e);
		}
	}

	private static String setIni(String text, String key, String value) {
		Matcher matcher = Pattern.compile("(?m)^" + Pattern.quote(key) + "\\s*=.*$").matcher(text);
		if(matcher.find())
			return matcher.replaceFirst(Matcher.quoteReplacement(key + "=" + value));
		return text + (text.endsWith("\n") ? "" : "\n") + key + "=" + value + "\n";
	}

	private Map<String,String> toolEnvironment() {
		Map<String,String> env = new TreeMap<>();
		// sdkmanager/avdmanager run on the JVM running ant; avdmanager does not know new JDK versions
		env.put("JAVA_HOME", System.getProperty("java.home"));
		env.put("SKIP_JDK_VERSION_CHECK", "1");
		env.put("ANDROID_HOME", dir.getAbsolutePath());
		env.put("ANDROID_SDK_ROOT", dir.getAbsolutePath());
		return env;
	}

	private void run(String input, String... command) {
		runWithProgress(null, input, command);
	}

	/**
	 * Runs a tool; with a label its progress lines ("[====   ] 45% Downloading x.zip...") are reported every
	 * sync.progress.interval, so that a long package download can be told apart from a hanging one.
	 */
	private void runWithProgress(String label, String input, String... command) {
		String output;
		if(label!=null) {
			try(SyncProgress progress = new SyncProgress(project, label, -1, -1)){
				progress.status("starting");
				output = runProcess(input, true, progress, command);
			}
		}else {
			output = runProcess(input, true, null, command);
		}
		// without the download progress lines ("...zip [....] 1% (80.0 KB/7.8 MB) ETA: 9s")
		StringBuilder log = new StringBuilder();
		for(String line : output.split("\\r?\\n|\\r")) {
			if(!line.trim().isEmpty() && !line.contains(" ETA:"))
				log.append(line).append('\n');
		}
		project.log(log.toString().trim(), Project.MSG_VERBOSE);
	}

	private String runOutput(String... command) {
		return runProcess(null, false, null, command);
	}

	private String runProcess(String input, boolean failOnError, SyncProgress progress, String... command) {
		if(WINDOWS && command[0].toLowerCase().endsWith(".bat")) {
			// cmd splits batch arguments at ';' too: quote package names like build-tools;35.0.0
			command = command.clone();
			for(int i=1; i<command.length; ++i) {
				if(command[i].indexOf(';')>=0 && !command[i].startsWith("\""))
					command[i] = "\"" + command[i] + "\"";
			}
		}
		try {
			ProcessBuilder builder = new ProcessBuilder(command).redirectErrorStream(true);
			builder.environment().putAll(toolEnvironment());
			Process process = builder.start();
			try(OutputStream stdin = process.getOutputStream()){
				if(input!=null)
					stdin.write(input.getBytes(StandardCharsets.UTF_8));
			} catch (IOException e) {
				// the tool may close its input early
			}
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			StringBuilder line = new StringBuilder();
			try(InputStream in = process.getInputStream()){
				byte[] buffer = new byte[8192];
				int n;
				while((n = in.read(buffer))>0) {
					out.write(buffer, 0, n);
					if(progress!=null) {
						// the latest progress line ("[=====   ] 45% Downloading x.zip...", "... 12% (1 MB/9 MB) ETA: 9s")
						for(int i=0; i<n; ++i) {
							char c = (char)(buffer[i] & 0xff);
							if(c=='\r' || c=='\n') {
								String text = line.toString().trim();
								line.setLength(0);
								if(text.contains("%"))
									progress.status(text);
							}else if(line.length()<500) {
								line.append(c);
							}
						}
					}
				}
			}
			int exit = process.waitFor();
			String text = new String(out.toByteArray(), StandardCharsets.UTF_8);
			if(failOnError && exit!=0)
				throw new BuildException(new File(command[0]).getName() + " failed (" + exit + "):\n" + text);
			return text;
		} catch (IOException e) {
			throw new BuildException(new File(command[0]).getName() + " failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	private static InputStream open(String link) throws IOException {
		HttpURLConnection connection = (HttpURLConnection)new URL(link).openConnection();
		connection.setConnectTimeout(30000);
		connection.setReadTimeout(120000);
		connection.setRequestProperty("User-Agent", "qtjambi-build");
		JdkProvider.trust(connection);
		if(connection.getResponseCode()!=200)
			throw new IOException("HTTP " + connection.getResponseCode() + " for " + link);
		return connection.getInputStream();
	}

	private static String text(String url) {
		try(InputStream in = open(url)){
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			byte[] buffer = new byte[1<<16];
			int n;
			while((n = in.read(buffer))>0)
				out.write(buffer, 0, n);
			return new String(out.toByteArray(), StandardCharsets.UTF_8);
		} catch (IOException e) {
			throw new BuildException("Unable to read " + url + ": " + e.getMessage(), e);
		}
	}
}
