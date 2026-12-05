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
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Date;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipOutputStream;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * Runs the QtJambi unit tests on Android (device or emulator).
 * <p>
 * Builds a test app (APK) from the deployed jars with the deployer of this build (qtjambi-deployer-&lt;version&gt;.jar,
 * <code>application --platform=android-...</code>, loaded without Qt; it uses d8, aapt2 and apksigner of the
 * Android SDK) and starts it once per test class, like one JVM per test class on the desktop. Each class is run on the
 * JUnit Platform (ForkMain), whose execution events are turned into the report here as by qtjambi-test; the JUnit XML reports go to
 * <code>&lt;testdir&gt;/&lt;osname&gt;[-debug]/results</code> (TestDirs). A crash or timeout is reported as error.
 * <p>
 * Settings (platform.properties or ant properties):
 * <ul>
 * <li><code>android.sdk</code> - Android SDK (default: ANDROID_HOME, ANDROID_SDK_ROOT, %LOCALAPPDATA%\Android\Sdk, ~/Android/Sdk)</li>
 * <li><code>test.device@&lt;osname&gt;</code> - serial of the device to test on (default: a connected device with the ABI)</li>
 * <li><code>test.avd@&lt;osname&gt;</code> - emulator (AVD) started if no device is connected (default: an AVD with the ABI)</li>
 * <li><code>test.timeout@&lt;osname&gt;</code> - seconds per test class (default: 900)</li>
 * <li><code>test.host@&lt;osname&gt;=ssh:...</code> - device or emulator on another machine (e.g. an arm64 Mac running
 *     arm64 system images natively): the app is built here, ant runs the device part on the host in
 *     <code>test.workdir@&lt;osname&gt;</code> (base directory, default ~; the working directory is &lt;base&gt;/&lt;name of this tree&gt;-&lt;id&gt;) with the SDK <code>test.android.sdk@&lt;osname&gt;</code>
 *     (default: found or set up there), the reports come back. The android.* and test.* settings above are passed on.</li>
 * </ul>
 */
public class AndroidTestTask extends Task {
	private static final String PACKAGE = "io.qt.autotests";
	private static final String ACTIVITY = PACKAGE + "/org.qtproject.qt.android.bindings.QtActivity";
	private static final boolean WINDOWS = System.getProperty("os.name", "").toLowerCase().startsWith("windows");

	private String osname;
	private String kind = "release";
	private String version;
	private File deploymentdir;
	private File testdir;
	private File builddir;
	private File templatedir;
	private String classes;

	public void setOsname(String osname) { this.osname = osname; }
	public void setKind(String kind) { this.kind = kind; }
	public void setVersion(String version) { this.version = version; }
	public void setDeploymentdir(File deploymentdir) { this.deploymentdir = deploymentdir; }
	public void setTestdir(File testdir) { this.testdir = testdir; }
	public void setBuilddir(File builddir) { this.builddir = builddir; }
	public void setTemplatedir(File templatedir) { this.templatedir = templatedir; }
	/** Test classes (file paths of the test sources or class names), separated by path separator, comma or line break. */
	public void setClasses(String classes) { this.classes = classes; }
	private String overridejars;
	/** Jars whose classes take precedence over the deployed jars (e.g. locally recompiled classes), separated by path separator or comma. */
	public void setOverridejars(String overridejars) { this.overridejars = overridejars; }
	private File apk;
	/** Prebuilt test app: only the device part runs (used on a test host). */
	public void setApk(File apk) { this.apk = apk; }

	private AndroidSdk androidSdk;
	private File sdk;
	private File buildTools;
	private File androidJar;
	private String abi;
	/** Serial of the device adb talks to, per thread (several emulators are used in parallel, see test.jobs). */
	private final ThreadLocal<String> serial = new ThreadLocal<>();
	private String serial() { return serial.get(); }
	private void serial(String value) { serial.set(value); }
	/** Whether the emulators run read-only: what is installed on them is discarded at exit (see selectDevices). */
	private boolean readOnlyEmulators;

	@Override
	public void execute() throws BuildException {
		// -Dtest naming other configurations only: no emulator, no app
		if(TestSelection.NO_TESTS.equals(TestSelection.resolve(getProject(), osname))) {
			AntUtil.log(this, osname + ": no tests selected by -Dtest", Project.MSG_INFO);
			return;
		}
		abi = abiOf(osname);
		boolean prebuilt = apk!=null;
		CrossHost testHost = "true".equalsIgnoreCase(getProject().getProperty(RemoteAnt.REMOTE_PROPERTY))
				? null : CrossHost.parse(PlatformProperties.lookup(getProject(), "test.host.", osname, null));
		if(testHost!=null && !(testHost instanceof Ssh))
			throw new BuildException("test.host@" + osname + " must be an ssh: host, not " + testHost.url());
		// SDK found or set up (command-line tools, build-tools, platform); emulator parts only when needed
		androidSdk = AndroidSdk.ensure(getProject(), false, !prebuilt);
		sdk = androidSdk.dir;
		File apk = this.apk;
		if(!prebuilt) {
			buildTools = androidSdk.latestBuildTools();
			File platform = new File(sdk, "platforms" + File.separator + androidSdk.platform());
			if(!new File(platform, "android.jar").isFile())
				platform = AndroidSdk.findPlatformDir(getProject()); // newest platform by API level and extension
			if(buildTools==null || platform==null)
				throw new BuildException("Android SDK " + sdk + " needs build-tools and a platform");
			androidJar = new File(platform, "android.jar");
			apk = buildApk();
		}else if(!apk.isFile()) {
			throw new BuildException("Test app not found: " + apk);
		}
		if(testHost!=null) {
			runOnHost((Ssh)testHost, apk);
			return;
		}
		List<String> devices = new ArrayList<>();
		boolean startedEmulators;
		try {
			startedEmulators = selectDevices(devices);
		} catch (AbiNotRunnable e) {
			AntUtil.log(this, osname + " not tested: " + e.getMessage(), Project.MSG_WARN);
			return;
		}
		try {
			installAll(apk, devices);
			runTests(devices);
		} catch (AbiNotRunnable e) {
			AntUtil.log(this, osname + " not tested: " + e.getMessage(), Project.MSG_WARN);
		}finally {
			boolean stop = startedEmulators && !"true".equalsIgnoreCase(getProject().getProperty("test.android.keepemulator"));
			for(String device : devices) {
				serial(device);
				adb(true, "shell", "am", "force-stop", PACKAGE);
				if(stop) {
					AntUtil.log(this, "stopping emulator " + device);
					// emu kill ends the emulator at once: without sync, files written shortly before (e.g. the native
					// libraries extracted by the installation) can remain zero-filled in the AVD's data
					adb(true, "shell", "sync");
					adb(true, "emu", "kill");
				}
			}
			serial(null);
			// started instances that never became visible to adb (not booted in time) are not stopped by emu kill
			if(stop) {
				// emu kill returns before the emulator has exited: give the instances time to shut down
				long deadline = System.currentTimeMillis() + 20000;
				for(Process emulator : emulatorProcesses) {
					try {
						long rest = deadline - System.currentTimeMillis();
						if(rest>0)
							emulator.waitFor(rest, java.util.concurrent.TimeUnit.MILLISECONDS);
					} catch (InterruptedException e) {
						Thread.currentThread().interrupt();
						break;
					}
				}
				for(Process emulator : emulatorProcesses) {
					if(emulator.isAlive()) {
						AntUtil.log(this, "stopping an emulator not connected to adb");
						destroyDescendants(emulator);
						emulator.destroy();
					}
				}
			}
			emulatorProcesses.clear();
		}
	}

	/** Emulator processes started by {@link #selectDevices(List)}. */
	private final List<Process> emulatorProcesses = new ArrayList<>();

	/** Ends the child processes of a process (the emulator launcher starts qemu-system-*). */
	private static void destroyDescendants(Process process) {
		try {
			process.descendants().forEach(ProcessHandle::destroy);
		} catch (RuntimeException e) {
			// no process handles
		}
	}

	/**
	 * Number of emulators testing in parallel: test.jobs@&lt;osname&gt; (default 1), at most one per test
	 * class (e.g. -Dtest with two classes starts two emulators, not more).
	 */
	private int parallelEmulators() {
		String value = QtJambiTestTask.testJobs(getProject(), osname);
		int parallel = value==null ? 1 : Integer.parseInt(value);
		if(parallel>1)
			parallel = Math.max(1, Math.min(parallel, testClasses().size()));
		return parallel;
	}

	/** Installs the app on all devices at the same time; the first failure is thrown. */
	private void installAll(File apk, List<String> devices) {
		if(devices.size()==1) {
			serial(devices.get(0));
			install(apk);
			return;
		}
		List<Thread> threads = new ArrayList<>();
		List<RuntimeException> failures = java.util.Collections.synchronizedList(new ArrayList<>());
		for(String device : devices) {
			Thread thread = new Thread(()->{
				serial(device);
				try {
					install(apk);
				} catch (RuntimeException e) {
					failures.add(e);
				}
			}, "install " + device);
			thread.start();
			threads.add(thread);
		}
		for(Thread thread : threads) {
			try {
				thread.join();
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				throw new BuildException(e);
			}
		}
		if(!failures.isEmpty())
			throw failures.get(0);
	}

	// ------------------------------------------------------------------ SDK

	static String abiOf(String osname) {
		switch(osname==null ? "" : osname) {
		case "android-x64": return "x86_64";
		case "android-arm64": return "arm64-v8a";
		case "android-x86": return "x86";
		case "android-arm": return "armeabi-v7a";
		default: throw new BuildException("Not an Android configuration: " + osname);
		}
	}

	private static String exe(String name, boolean script) {
		return WINDOWS ? name + (script ? ".bat" : ".exe") : name;
	}

	// ------------------------------------------------------------------ APK

	private File buildApk() {
		File out = new File(builddir, "autotests-apk-platform");
		File apk = new File(out, "qtjambi-autotests-" + osname + "-" + kind + ".apk");
		// inputs: QtJambi jars, Qt's Android Java classes, the JDBC driver, the JUnit Platform with the test launcher
		// of -tests.check.platform
		List<File> javaJars = new ArrayList<>();
		javaJars.addAll(files(deploymentdir, n->n.startsWith("qtjambi") && n.endsWith("-" + version + ".jar")));
		javaJars.addAll(files(new File(deploymentdir, "native"), n->n.contains("-native-android-common-") && n.endsWith(".jar")));
		File resources = new File(getProject().getBaseDir(), "resources");
		File jdbcJar = new File(resources, "sqlite-jdbc.jar");
		if(jdbcJar.isFile())
			javaJars.add(jdbcJar);
		File launcherJar = new File(resources, "qtjambi-testlauncher.jar");
		// without a Vintage engine downloaded before the end of JUnit 4: it fails to load without junit.jar
		List<File> platformJars = files(new File(resources, "junit-platform"), n->n.endsWith(".jar") && !n.startsWith("junit-vintage-engine-"));
		if(!launcherJar.isFile() || platformJars.isEmpty())
			throw new BuildException("JUnit Platform or test launcher missing in " + resources + " (target -tests.check.platform)");
		javaJars.add(launcherJar);
		javaJars.addAll(platformJars);
		// override jars first: the first occurrence of a class or native library wins
		List<File> overrides = new ArrayList<>();
		if(overridejars!=null && !overridejars.trim().isEmpty()) {
			for(String jar : overridejars.split("[" + Pattern.quote(File.pathSeparator) + ",]+")) {
				if(!jar.trim().isEmpty() && !jar.contains("${"))
					overrides.add(new File(jar.trim()));
			}
			javaJars.addAll(0, overrides);
		}
		List<File> nativeJars = nativeJars();
		if(!nativeJars.isEmpty())
			nativeJars.addAll(0, overrides);
		if(nativeJars.isEmpty())
			throw new BuildException("No native jars for " + osname + " in " + new File(deploymentdir, "native"));
		// the app is built by the deployer of this build (application --platform=android-...), which tests it, too
		// (a deployment whose deployer was built before it could build Android apps: its sources of this tree instead,
		// they need neither Qt nor the other deployer classes)
		File deployerJar = new File(deploymentdir, "qtjambi-deployer-" + version + ".jar");
		List<File> deployerSources = new ArrayList<>();
		if(!containsEntry(deployerJar, DEPLOYER_CLASS.replace('.', '/') + ".class")) {
			File sourceDir = new File(getProject().getBaseDir(), "src/java/modules/qtjambi.deployer/io/qt/qtjambi/deployer".replace('/', File.separatorChar));
			for(String name : new String[] {"AndroidAppGenerator.java", "ElfDependencies.java"}) {
				File source = new File(sourceDir, name);
				if(!source.isFile())
					throw new BuildException("Neither " + deployerJar + " nor " + source + " can build the Android test app");
				deployerSources.add(source);
			}
		}
		File mainSource = new File(templatedir, "Main.java");
		// rebuild only if an input changed
		StringBuilder signature = new StringBuilder("sdk=" + buildTools + "|" + androidJar + "\n");
		List<File> inputs = new ArrayList<>(javaJars);
		inputs.addAll(nativeJars);
		if(deployerSources.isEmpty())
			inputs.add(deployerJar);
		inputs.addAll(deployerSources);
		inputs.add(mainSource);
		for(File input : inputs)
			signature.append(input.getAbsolutePath()).append('|').append(input.length()).append('|').append(input.lastModified()).append('\n');
		File signatureFile = new File(out, "inputs.txt");
		try {
			if(apk.isFile() && signatureFile.isFile() && new String(Files.readAllBytes(signatureFile.toPath()), StandardCharsets.UTF_8).equals(signature.toString())) {
				AntUtil.log(this, "Test app is up to date: " + apk);
				return apk;
			}
			AntUtil.log(this, "Building test app " + apk.getName() + " with " + (deployerSources.isEmpty() ? deployerJar.getName()
					: "the deployer sources (" + deployerJar.getName() + " cannot build Android apps)") + " (" + javaJars.size() + " Java jars, " + nativeJars.size() + " native jars)");
			deleteRecursively(out);
			File deployer = deployerJar;
			if(!deployerSources.isEmpty()) {
				deployer = new File(out, "deployer-classes");
				deployer.mkdirs();
				javac(deployer, new ArrayList<>(), deployerSources.toArray(new File[deployerSources.size()]));
			}
			File classesDir = new File(out, "classes");
			classesDir.mkdirs();
			// start-up class (Main finds the test launcher by reflection)
			javac(classesDir, new ArrayList<>(), mainSource);
			File runnerJar = new File(out, "runner.jar");
			jarDirectory(classesDir, runnerJar);
			// class path: the first occurrence of a class or native library wins; Qt bundles separately: the
			// deployer packs all of them (--qt-modules=all), Qt's Android classes and QML imports included
			List<String> classPath = new ArrayList<>();
			List<String> qtBundles = new ArrayList<>();
			classPath.add(runnerJar.getAbsolutePath());
			for(File jar : javaJars) {
				if(jar.getName().startsWith("qt-") && jar.getName().contains("-native-android-"))
					qtBundles.add(jar.getAbsolutePath());
				else
					classPath.add(jar.getAbsolutePath());
			}
			for(File jar : nativeJars) {
				if(jar.getName().startsWith("qt-") && !overrides.contains(jar))
					qtBundles.add(jar.getAbsolutePath());
				else if(!classPath.contains(jar.getAbsolutePath()))
					classPath.add(jar.getAbsolutePath());
			}
			File keystore = keystore();
			List<String> arguments = new ArrayList<>(Arrays.asList(
					"--platform=" + osname,
					"--application=" + apk.getName().substring(0, apk.getName().length()-4),
					"--main-class=" + PACKAGE + ".Main",
					"--dir=" + out.getAbsolutePath(),
					"--configuration=" + ("debug".equals(kind) ? "debug" : "release"),
					"--class-path=" + String.join(File.pathSeparator, classPath),
					"--qt-bundles=" + String.join(File.pathSeparator, qtBundles),
					"--qt-modules=all",
					"--android-package=" + PACKAGE,
					"--android-label=QtJambi Autotests",
					"--android-version-name=" + version,
					"--android-min-sdk=28",
					"--android-target-sdk=34",
					"--android-permission=INTERNET,ACCESS_NETWORK_STATE",
					// debuggable for run-as (reading the results)
					"--android-debuggable",
					// TestJDK* need a newer Java than Android (compiled by desktop configurations into the shared autotests jar)
					"--android-exclude=io/qt/autotests/TestJDK*",
					"--android-sdk=" + sdk.getAbsolutePath(),
					"--android-build-tools=" + buildTools.getName(),
					"--android-platform=" + androidJar.getParentFile().getName(),
					"--android-keystore=" + keystore.getAbsolutePath(),
					"--android-key-alias=androiddebugkey",
					"--android-ks-pass=pass:android",
					"--android-key-pass=pass:android"));
			// the deployer reports nothing while d8 and the packing run (minutes for all jars): elapsed time every sync.progress.interval
			try(SyncProgress progress = new SyncProgress(getProject(), "deployer", -1, -1).silent()){
				progress.status("building " + apk.getName());
				runDeployer(deployer, arguments);
			}
			if(!apk.isFile())
				throw new BuildException("The deployer did not create " + apk);
			Files.write(signatureFile.toPath(), signature.toString().getBytes(StandardCharsets.UTF_8));
			AntUtil.log(this, "Test app: " + apk + " (" + apk.length()/(1024*1024) + " MB)");
			return apk;
		} catch (IOException e) {
			throw new BuildException("Unable to build the Android test app: " + e.getMessage(), e);
		}
	}

	private static final String DEPLOYER_CLASS = "io.qt.qtjambi.deployer.AndroidAppGenerator";

	private static boolean containsEntry(File jar, String name) {
		if(!jar.isFile())
			return false;
		try(ZipFile zip = new ZipFile(jar)){
			return zip.getEntry(name)!=null;
		} catch (IOException e) {
			return false;
		}
	}

	/**
	 * Calls AndroidAppGenerator.build of the deployer (jar or class directory) in a class loader of its own:
	 * the Android part of the deployer needs neither Qt nor QtJambi on this machine.
	 */
	private static void runDeployer(File deployerJar, List<String> arguments) {
		// the platform classes only
		ClassLoader parent = ClassLoader.getPlatformClassLoader();
		try(java.net.URLClassLoader loader = new java.net.URLClassLoader(new java.net.URL[] {deployerJar.toURI().toURL()}, parent)){
			Class<?> generator = Class.forName(DEPLOYER_CLASS, true, loader);
			generator.getMethod("build", List.class).invoke(null, arguments);
		} catch (java.lang.reflect.InvocationTargetException e) {
			Throwable cause = e.getCause();
			throw new BuildException("Deployer failed to build the Android test app: " + cause, cause);
		} catch (ReflectiveOperationException e) {
			throw new BuildException("Deployer " + deployerJar.getName() + " has no Android app builder: " + e, e);
		} catch (IOException e) {
			throw new BuildException(e);
		}
	}

	/** Native jars of the configuration; for debug runs the debug variants take precedence. */
	private List<File> nativeJars() {
		List<File> jars = files(new File(deploymentdir, "native"), n->n.contains("-native-" + osname + "-") && n.endsWith(".jar"));
		List<File> debug = new ArrayList<>(), release = new ArrayList<>();
		for(File jar : jars)
			(jar.getName().contains("-debug-") ? debug : release).add(jar);
		if(!"debug".equals(kind))
			return release;
		debug.addAll(release);
		return debug;
	}

	private static List<File> files(File dir, java.util.function.Predicate<String> filter) {
		File[] files = dir.listFiles(f->f.isFile() && filter.test(f.getName()));
		List<File> result = new ArrayList<>();
		if(files!=null) {
			Arrays.sort(files);
			result.addAll(Arrays.asList(files));
		}
		return result;
	}

	private void javac(File destDir, List<File> classpath, File... sources) throws IOException {
		List<String> cp = new ArrayList<>();
		for(File f : classpath)
			cp.add(f.getAbsolutePath());
		List<String> args = new ArrayList<>(Arrays.asList("--release", "11", "-nowarn", "-encoding", "UTF-8", "-d", destDir.getAbsolutePath(), "-cp", String.join(File.pathSeparator, cp)));
		for(File source : sources)
			args.add(source.getAbsolutePath());
		javax.tools.JavaCompiler compiler = javax.tools.ToolProvider.getSystemJavaCompiler();
		if(compiler!=null) {
			ByteArrayOutputStream err = new ByteArrayOutputStream();
			if(compiler.run(null, null, err, args.toArray(new String[args.size()]))!=0)
				throw new BuildException("javac failed: " + err.toString());
		}else {
			List<String> command = new ArrayList<>();
			command.add(new File(System.getProperty("java.home"), "bin" + File.separator + exe("javac", false)).getAbsolutePath());
			command.addAll(args);
			run(null, command.toArray(new String[command.size()]));
		}
	}

	private static void jarDirectory(File dir, File jar) throws IOException {
		try(ZipOutputStream out = new ZipOutputStream(Files.newOutputStream(jar.toPath()))){
			addDirectory(out, dir, "");
		}
	}

	private static void addDirectory(ZipOutputStream out, File dir, String prefix) throws IOException {
		File[] children = dir.listFiles();
		if(children==null)
			return;
		for(File child : children) {
			if(child.isDirectory()) {
				addDirectory(out, child, prefix + child.getName() + "/");
			}else {
				out.putNextEntry(new ZipEntry(prefix + child.getName()));
				Files.copy(child.toPath(), out);
				out.closeEntry();
			}
		}
	}

	/** Signing key of the test app; kept in the resources directory so that updates install over the old app. */
	private File keystore() {
		File keystore = new File(getProject().getBaseDir(), "resources" + File.separator + "android" + File.separator + "qtjambi-autotests.keystore");
		if(!keystore.isFile()) {
			keystore.getParentFile().mkdirs();
			run(null, new File(System.getProperty("java.home"), "bin" + File.separator + exe("keytool", false)).getAbsolutePath(),
					"-genkeypair", "-keystore", keystore.getAbsolutePath(), "-storepass", "android", "-keypass", "android",
					"-alias", "androiddebugkey", "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000", "-dname", "CN=Android Debug,O=Android,C=US");
		}
		return keystore;
	}

	// ------------------------------------------------------------------ test host

	/** Settings passed on to the ant run on the test host (exact keys; per configuration: key + osname). */
	private static final String[] HOST_SETTINGS = {AndroidSdk.REPOSITORY_PROPERTY, "android.sdk.licenses", "android.sdk.setup", "android.buildtools", "android.platform",
			"android.systemimage", "test.android.keepemulator"};
	private static final String[] HOST_SPEC_SETTINGS = {"test.device.", "test.avd.", "test.timeout.", "android.systemimage.", QtJambiTestTask.JOBS_PREFIX};

	/**
	 * Test classes whose tests need Android's hidden APIs (e.g. Enum.sharedConstantsCache, Thread.blocker): for them
	 * the device allows the access (global setting hidden_api_policy=1, read at the start of the app process) and
	 * the app gets the system property test.hiddenapi=true. All other classes run with the device's former policy,
	 * as in apps of users, where these tests are skipped.
	 */
	private static final Set<String> HIDDEN_API_CLASSES = new HashSet<>(Arrays.asList(
			"TestEnumeration",  // Enum.valueOf with resolved enum values (Enum.sharedConstantsCache)
			"TestQThread"       // interruptor of Java threads (Thread.blocker)
	));

	private static boolean needsHiddenApi(String testClass) {
		return HIDDEN_API_CLASSES.contains(testClass.substring(testClass.lastIndexOf('.')+1));
	}

	/**
	 * Runs the device part on an ssh host: copies the app, this ant and its QtJambi tasks into the host's working
	 * directory, runs &lt;android-test apk=...&gt; there with ant and copies the reports back.
	 */
	private void runOnHost(Ssh host, File apk) {
		Project project = getProject();
		File base = project.getBaseDir().getAbsoluteFile();
		for(File dir : new File[] {apk, builddir, testdir}) {
			if(!dir.getAbsolutePath().toLowerCase().startsWith(base.getAbsolutePath().toLowerCase()))
				throw new BuildException(dir + " is outside of " + base + ": not available on the test host");
		}
		String workdir = host.resolveWorkdir(PlatformProperties.lookup(project, "test.workdir.", osname, version), base);
		host.withWorkdir(workdir, base);
		host.registerCleanup(project, osname, version);
		AntUtil.log(this, "Testing " + osname + " on " + host.url() + " in " + workdir);
		// 1. the app (only if changed)
		host.pushFiltered(project, apk.getParentFile(), host.toHostPath(apk.getParentFile().getAbsolutePath()), Collections.singletonList(apk.getName()));
		// 2. this ant and its QtJambi tasks
		String antHome = project.getProperty("ant.home");
		if(antHome==null || !new File(antHome, "lib" + File.separator + "ant.jar").isFile())
			throw new BuildException("ant.home not found: " + antHome);
		String remoteAnt = workdir + "/resources/apache-ant";
		// only if missing or incompletely transferred before
		host.pushComplete(project, Util.makeCanonical(new File(antHome)), remoteAnt, false);
		File taskClasses;
		try {
			taskClasses = new File(AndroidTestTask.class.getProtectionDomain().getCodeSource().getLocation().toURI());
		} catch (Exception e) {
			throw new BuildException("Location of the QtJambi ant tasks unknown: " + e.getMessage(), e);
		}
		if(!taskClasses.isDirectory())
			throw new BuildException("QtJambi ant tasks are not in a directory: " + taskClasses);
		String remoteTasks = workdir + "/resources/android-test/ant";
		host.pushTo(project, taskClasses, remoteTasks, null);
		// 3. build file running the device part
		StringBuilder classNames = new StringBuilder();
		for(String testClass : testClasses())
			classNames.append(classNames.length()==0 ? "" : ",").append(testClass);
		String buildFile = workdir + "/resources/android-test/" + osname + "-" + kind + ".xml";
		host.writeFile(buildFile, "<?xml version=\"1.0\"?>\n"
				+ "<project name=\"android-test\" default=\"test\" basedir=\"" + xml(workdir) + "\">\n"
				+ "	<taskdef resource=\"io/qt/tools/ant/ant-qtjambi.xml\" classpath=\"" + xml(remoteTasks) + "\"/>\n"
				+ "	<target name=\"test\">\n"
				+ "		<android-test osname=\"" + xml(osname) + "\" kind=\"" + xml(kind) + "\" version=\"" + xml(version) + "\"\n"
				+ "			apk=\"" + xml(host.toHostPath(apk.getAbsolutePath())) + "\" testdir=\"" + xml(host.toHostPath(testdir.getAbsolutePath())) + "\"\n"
				+ "			builddir=\"" + xml(host.toHostPath(builddir.getAbsolutePath())) + "\" classes=\"" + xml(classNames.toString()) + "\"/>\n"
				+ "	</target>\n"
				+ "</project>\n");
		// 4. ant on the host; first ends an ant of an interrupted earlier run with this build file (it would share and
		// finally stop the emulator of this run)
		host.endProcesses(buildFile);
		List<String> command = new ArrayList<>(Arrays.asList(remoteAnt + (host.isWindowsHost() ? "/bin/ant.bat" : "/bin/ant"), "-f", buildFile, "-D" + RemoteAnt.REMOTE_PROPERTY + "=true"));
		String hostSdk = PlatformProperties.lookup(project, "test.android.sdk.", osname, version);
		if(hostSdk!=null)
			command.add("-Dandroid.sdk=" + hostSdk);
		for(String key : HOST_SETTINGS) {
			String value = PlatformProperties.lookup(project, key, null, null);
			if(value!=null)
				command.add("-D" + key + "=" + value.trim());
		}
		for(String prefix : HOST_SPEC_SETTINGS) {
			String value = PlatformProperties.lookup(project, prefix, osname, version);
			if(value!=null)
				command.add("-D" + PlatformProperties.key(prefix, osname) + "=" + value.trim());
		}
		for(String key : APP_PROPERTIES) {
			String value = project.getProperty(key);
			if(value!=null)
				command.add("-D" + key + "=" + value.trim());
		}
		// the Qt version for the reports written there (the host has neither the Qt kit nor the jars)
		String qtVersion = qtVersion();
		if(qtVersion!=null)
			command.add("-D" + Constants.QT_BUNDLE_VERSION + "=" + qtVersion);
		Map<String,String> env = new TreeMap<>();
		String javaHome = PlatformProperties.lookup(project, "test.javahome.", osname, version);
		if(javaHome!=null) // a missing Temurin JDK (release name or temurin:<n>) is copied into the working directory
			javaHome = JdkProvider.ensure(project, javaHome, host.jdkTarget(null));
		else
			javaHome = host.javaHomeTarget(null);
		if(javaHome==null)
			throw new BuildException("No JDK found on " + host.url() + ". Specify test.javahome." + osname);
		env.put("JAVA_HOME", javaHome);
		env.put("ANT_HOME", remoteAnt);
		BuildException failure = null;
		try {
			Exec.execute(this, host.command(base, env, command), null, project, null, null, new TreeMap<>());
		} catch (BuildException e) {
			failure = e;
		}
		// 5. reports and emulator log
		File resultDir = TestDirs.resultDir(testdir, osname, null, kind);
		if(isFullRun())
			clearReports(resultDir);
		host.pull(project, resultDir, null);
		host.pullFiltered(project, builddir, Collections.singletonList("emulator.log"));
		if(failure!=null)
			throw new BuildException("Android tests on " + host.url() + " failed: " + failure.getMessage(), failure);
	}

	private static String xml(String text) {
		return escape(text);
	}

	// ------------------------------------------------------------------ device

	/**
	 * Selects the devices to test on: test.device@&lt;osname&gt;, a connected device with the ABI,
	 * or emulators started from test.avd@&lt;osname&gt; or an AVD with the ABI: test.jobs@&lt;osname&gt;
	 * instances of it (from 2 on read-only: each runs on a temporary copy of the AVD's data).
	 * @return whether emulators were started
	 */
	private boolean selectDevices(List<String> devices) {
		readOnlyEmulators = false;
		String configured = PlatformProperties.lookup(getProject(), "test.device.", osname, null);
		if(configured!=null) {
			if(!supportsAbi(configured))
				throw new AbiNotRunnable("device " + configured + " does not run " + abi + " apps");
			devices.add(configured);
			return false;
		}
		// a running emulator (e.g. of an interrupted run) is not reused for parallel emulators: own instances start
		boolean parallel = parallelEmulators()>1;
		for(String device : connectedDevices()) {
			if(parallel && device.startsWith("emulator-"))
				continue;
			if(supportsAbi(device)) {
				devices.add(device);
				AntUtil.log(this, "Testing on device " + device);
				return false;
			}
		}
		// emulator: install emulator and system image if missing, create the AVD if missing
		AndroidSdk.ensure(getProject(), true, apk==null);
		String avd = PlatformProperties.lookup(getProject(), "test.avd.", osname, null);
		if(avd==null)
			avd = findAvd();
		if(avd==null) {
			// a new AVD with a system image running the ABI of the app
			String image = androidSdk.systemImage(osname, abi);
			if(image==null)
				throw new AbiNotRunnable("no Android emulator on this " + AndroidSdk.hostImageAbi() + " machine runs " + abi + " apps; "
						+ "test it on a device (test.device." + osname + ") or another machine (test.host." + osname + ")");
			String[] parts = image.split(";");
			avd = image.equals(androidSdk.systemImage())
					? "qtjambi_" + androidSdk.platform().replace("android-", "api") + "_" + (AndroidSdk.hostImageAbi().equals("x86_64") ? "x64" : "arm64")
					: "qtjambi_" + (parts.length>1 ? parts[1].replace("android-", "api") : "image") + "_" + (parts.length>3 ? parts[3].replace("-", "_") : "abi") + "_for_" + abi.replace("-", "_");
			if(AndroidSdk.avdAbi(avd)==null) {
				androidSdk.ensureSystemImage(image);
				androidSdk.createAvd(avd, image);
			}
		}else if(AndroidSdk.avdAbi(avd)==null) {
			androidSdk.createAvd(avd);
		}
		// an existing AVD may stem from another SDK: its system image has to be in this one (the emulator
		// otherwise exits at once with "Cannot find AVD system path")
		String avdImage = AndroidSdk.avdImage(avd);
		if(avdImage!=null)
			androidSdk.ensureSystemImage(avdImage);
		int count = parallelEmulators();
		readOnlyEmulators = count>1;
		Set<String> before = new HashSet<>(connectedDevices());
		AntUtil.log(this, "Starting " + (count==1 ? "emulator " + avd : count + " emulators " + avd + " (read-only instances)"));
		List<Process> emulators = new ArrayList<>();
		List<File> emulatorLogs = new ArrayList<>();
		Set<Integer> usedPorts = new HashSet<>();
		for(int i=0; i<count; ++i) {
			List<String> command = new ArrayList<>(Arrays.asList(new File(sdk, "emulator" + File.separator + exe("emulator", false)).getAbsolutePath(),
					"-avd", avd, "-no-window", "-no-audio", "-no-snapshot", "-gpu", "swiftshader_indirect"));
			// several instances of one AVD: read-only, each on a temporary copy of the data (discarded at exit)
			if(count>1) {
				command.add("-read-only");
				// instances started at the same time otherwise race for the console/adb port pair: only one of them
				// gets 5554/5555, the others run without being visible to adb
				int port = freeEmulatorPort(before, usedPorts);
				if(port>0) {
					usedPorts.add(port);
					command.add("-port");
					command.add(String.valueOf(port));
				}
			}
			try {
				File emulatorLog = new File(builddir, count==1 ? "emulator.log" : "emulator-" + (i+1) + ".log");
				emulatorLogs.add(emulatorLog);
				emulators.add(new ProcessBuilder(command)
						.redirectOutput(ProcessBuilder.Redirect.to(emulatorLog))
						.redirectErrorStream(true).start());
				emulatorProcesses.add(emulators.get(emulators.size()-1));
			} catch (IOException e) {
				throw new BuildException("Unable to start emulator " + avd + ": " + e.getMessage(), e);
			}
			// Instances started at the same moment race in their start-up (WHPX, netsim): some of them hang
			// for good before opening their console port. The next one starts when this one has its port.
			if(i+1<count && command.contains("-port"))
				awaitConsolePort(emulators.get(emulators.size()-1), Integer.parseInt(command.get(command.indexOf("-port")+1)));
		}
		long deadline = System.currentTimeMillis() + 300_000;
		Set<String> booted = new java.util.LinkedHashSet<>();
		// progress reports while waiting (sync.progress.interval)
		try(SyncProgress progress = new SyncProgress(getProject(), "emulator " + avd, -1, -1).silent()){
			progress.status("starting (at most 5 min)");
			while(System.currentTimeMillis()<deadline && booted.size()<count) {
				sleep(3000);
				// all emulator processes ended before booting (e.g. FATAL in the log): no use waiting 5 minutes
				boolean anyAlive = false;
				for(Process emulator : emulators)
					anyAlive |= emulator.isAlive();
				if(!anyAlive && booted.isEmpty()) {
					String reason = "";
					try {
						for(String line : Files.readAllLines(emulatorLogs.get(0).toPath(), StandardCharsets.UTF_8)) {
							if(line.startsWith("FATAL") || line.startsWith("ERROR"))
								reason += (reason.isEmpty() ? ": " : "; ") + line.replaceFirst("^\\w+\\s*\\|\\s*", "").trim();
						}
					} catch (IOException e) {
					}
					throw new BuildException("Emulator " + avd + " exited without booting" + reason + " (see " + emulatorLogs.get(0) + ")");
				}
				boolean booting = false;
				for(String device : connectedDevices()) {
					if(!before.contains(device) && !booted.contains(device)) {
						serial(device);
						if(!adbText(true, "shell", "getprop", "sys.boot_completed").trim().equals("1")) {
							booting = true;
							progress.status("booting " + device + " (" + booted.size() + " of " + count + " ready)");
						}else {
							AntUtil.log(this, "Emulator " + avd + " ready: " + device);
							String abis = abiList(device);
							serial(device);
							if(!Arrays.asList(abis.split(",")).contains(abi)) {
								booted.add(device);
								for(String started : booted) {
									serial(started);
									adb(true, "emu", "kill");
								}
								serial(null);
								throw new AbiNotRunnable("emulator " + avd + " (" + device + ") runs \"" + abis + "\", not " + abi + " apps; choose another AVD (test.avd."
										+ osname + ") or system image (android.systemimage." + osname + ")");
							}
							booted.add(device);
						}
					}
				}
				if(!booting && !booted.isEmpty() && booted.size()<count)
					progress.status(booted.size() + " of " + count + " ready, waiting for " + (count-booted.size()) + " more");
			}
		}
		serial(null);
		devices.addAll(booted);
		if(booted.isEmpty())
			throw new BuildException("Emulator " + avd + " did not boot within 5 minutes");
		if(booted.size()<count)
			AntUtil.log(this, "Only " + booted.size() + " of " + count + " emulators booted within 5 minutes: testing on " + booted, Project.MSG_WARN);
		return true;
	}

	/**
	 * First even console port of the emulator range (5554..5682) whose pair (console, adb = port+1) is neither used by
	 * a connected emulator nor reserved for another instance of this run and can be bound on localhost; 0 if none.
	 */
	private static int freeEmulatorPort(Set<String> connected, Set<Integer> reserved) {
		for(int port=5554; port<=5682; port+=2) {
			if(reserved.contains(port) || connected.contains("emulator-" + port))
				continue;
			if(isFreePort(port) && isFreePort(port+1))
				return port;
		}
		return 0;
	}

	/** Waits (at most 60 s) until a started emulator has bound its console port or has exited. */
	private static void awaitConsolePort(Process emulator, int port) {
		long deadline = System.currentTimeMillis() + 60_000;
		while(System.currentTimeMillis()<deadline && emulator.isAlive() && isFreePort(port)) {
			try {
				Thread.sleep(500);
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				return;
			}
		}
	}

	private static boolean isFreePort(int port) {
		try(java.net.ServerSocket socket = new java.net.ServerSocket()) {
			socket.setReuseAddress(false);
			socket.bind(new java.net.InetSocketAddress(java.net.InetAddress.getLoopbackAddress(), port));
			return true;
		} catch (IOException e) {
			return false;
		}
	}

	private List<String> connectedDevices() {
		List<String> devices = new ArrayList<>();
		String saved = serial();
		serial(null);
		try {
			for(String line : adbText(true, "devices").split("\\r?\\n")) {
				String[] parts = line.trim().split("\\s+");
				if(parts.length==2 && parts[1].equals("device"))
					devices.add(parts[0]);
			}
		}finally {
			serial(saved);
		}
		return devices;
	}

	private boolean supportsAbi(String device) {
		return Arrays.asList(abiList(device).split(",")).contains(abi);
	}

	/**
	 * ro.product.cpu.abilist of the device. Read again a few times if it does not name the ABI of the app:
	 * shortly after sys.boot_completed an adb call may fail or answer empty, which would reject a fitting emulator.
	 */
	private String abiList(String device) {
		String saved = serial();
		serial(device);
		try {
			String abis = "";
			for(int attempt = 0; attempt < 5; ++attempt) {
				if(attempt>0)
					sleep(1000);
				abis = adbText(true, "shell", "getprop", "ro.product.cpu.abilist").trim();
				if(Arrays.asList(abis.split(",")).contains(abi))
					break;
			}
			return abis;
		}finally {
			serial(saved);
		}
	}

	/**
	 * An AVD (~/.android/avd) running the ABI: same ABI, or for arm64 an x86_64 image on an x86_64 machine
	 * (Android 11+ images run arm64 apps by translation).
	 */
	private String findAvd() {
		File[] avds = AndroidSdk.avdHome().listFiles((d,n)->n.endsWith(".avd"));
		if(avds==null)
			return null;
		Arrays.sort(avds);
		List<String> abis = new ArrayList<>(Arrays.asList(abi));
		if(abi.equals("arm64-v8a") && AndroidSdk.hostImageAbi().equals("x86_64"))
			abis.add("x86_64");
		for(String candidateAbi : abis) {
			for(File avd : avds) {
				String name = avd.getName().substring(0, avd.getName().length()-4);
				if(candidateAbi.equals(AndroidSdk.avdAbi(name)))
					return name;
			}
		}
		return null;
	}

	/** The device or emulator cannot run the ABI of the app: the configuration is not tested, without failing the build. */
	private static final class AbiNotRunnable extends BuildException {
		private static final long serialVersionUID = 1L;
		AbiNotRunnable(String message) { super(message); }
	}

	/** Path of the installed base.apk of the test app on the current device, null if unknown. */
	private String installedApkPath() {
		for(String line : adbText(true, "shell", "pm", "path", PACKAGE).split("\\r?\\n")) {
			line = line.trim();
			if(line.startsWith("package:") && line.endsWith("/base.apk"))
				return line.substring("package:".length());
		}
		return null;
	}

	/** Size of the installed base.apk of the test app on the current device, -1 if unknown. */
	private long installedApkSize(String apkPath) {
		if(apkPath==null)
			return -1;
		String size = adbText(true, "shell", "stat", "-c", "%s", apkPath).trim();
		try {
			return Long.parseLong(size);
		}catch(NumberFormatException e) {
			return -1;
		}
	}

	/**
	 * Whether all native libraries extracted by the installation start with the ELF magic. An emulator that was
	 * ended right after installing can keep zero-filled libraries in its data although base.apk is complete.
	 */
	private boolean installedLibrariesValid(String apkPath) {
		if(apkPath==null)
			return false;
		String libDir = apkPath.substring(0, apkPath.length()-"base.apk".length()) + "lib";
		String output = adbText(true, "shell", "for f in " + libDir + "/*/*.so; do [ -e \"$f\" ] || continue; "
				+ "[ \"$(od -An -tx1 -N4 \"$f\" | tr -d ' \\n')\" = 7f454c46 ] || echo \"invalid: $f\"; done; echo checked");
		if(!output.contains("checked"))
			return false;
		if(output.contains("invalid: ")) {
			AntUtil.log(this, "Installed test app on " + serial() + " has damaged native libraries: installing again");
			return false;
		}
		return true;
	}

	private void install(File apk) {
		String adbSerial = serial();
		File marker = new File(apk.getParentFile(), "installed-" + adbSerial.replaceAll("[^A-Za-z0-9._-]", "_") + ".txt");
		String stamp = apk.length() + "|" + apk.lastModified();
		boolean installed = adbText(true, "shell", "pm", "list", "packages", PACKAGE).contains("package:" + PACKAGE);
		try {
			// the marker alone is not enough: the serial (emulator-5554, ...) belongs to whichever emulator runs now,
			// configurations share AVDs (android-arm and android-x86 both use the API 30 x86 image) and read-only
			// instances boot with the data of the AVD. Pm keeps the APK as it is, so its size tells the installed one;
			// the extracted native libraries are checked as well.
			if(installed && marker.isFile() && new String(Files.readAllBytes(marker.toPath()), StandardCharsets.UTF_8).equals(stamp)) {
				String apkPath = installedApkPath();
				if(installedApkSize(apkPath)==apk.length() && installedLibrariesValid(apkPath))
					return;
			}
			// an older version is uninstalled first: replacing (install -r) needs the space of both versions at once,
			// which the large test app (more than 1 GB) exceeds on an emulator; its data is not needed
			if(installed) {
				AntUtil.log(this, "Uninstalling the previous test app from " + adbSerial);
				adbOutput("uninstall", PACKAGE);
			}
			AntUtil.log(this, "Installing " + apk.getName() + " on " + adbSerial);
			String output = adbOutput("install", "-r", "-g", apk.getAbsolutePath());
			if(output.contains("INSTALL_FAILED_UPDATE_INCOMPATIBLE") || output.contains("signatures do not match")) {
				// installed with a different key: replace
				AntUtil.log(this, "Replacing the test app signed with a different key");
				adbOutput("uninstall", PACKAGE);
				output = adbOutput("install", "-r", "-g", apk.getAbsolutePath());
			}
			if(output.contains("INSTALL_FAILED_INSUFFICIENT_STORAGE")) {
				// remains of earlier installations and caches: free them and try once more
				AntUtil.log(this, "Not enough storage on " + adbSerial + ": freeing caches and trying again");
				adbOutput("uninstall", PACKAGE);
				adbText(true, "shell", "pm", "trim-caches", "999G");
				output = adbOutput("install", "-r", "-g", apk.getAbsolutePath());
				if(output.contains("INSTALL_FAILED_INSUFFICIENT_STORAGE"))
					throw new BuildException("Installing the test app failed, not enough storage on " + adbSerial + " (" + apk.length()/(1024*1024)
							+ " MB app): wipe the emulator's data (emulator -avd <name> -wipe-data) or enlarge disk.dataPartition.size in its config.ini. " + output);
			}
			if(output.contains("INSTALL_FAILED_NO_MATCHING_ABIS"))
				throw new AbiNotRunnable(adbSerial + " does not run " + abi + " apps (INSTALL_FAILED_NO_MATCHING_ABIS)");
			if(!output.contains("Success"))
				throw new BuildException("Installing the test app failed: " + output);
			// a read-only instance discards the installation at exit: a marker would claim an installation that is gone
			if(readOnlyEmulators)
				Files.deleteIfExists(marker.toPath());
			else
				Files.write(marker.toPath(), stamp.getBytes(StandardCharsets.UTF_8));
		} catch (IOException e) {
			throw new BuildException(e);
		}
	}

	// ------------------------------------------------------------------ test run

	/**
	 * Runs the test classes on the devices: one worker per device takes the next class of a common queue.
	 * A worker whose device is gone (e.g. a crashed emulator) puts its class back and stops.
	 */
	private void runTests(List<String> devices) {
		List<String> testClasses = testClasses();
		int timeout = 900;
		String timeoutValue = PlatformProperties.lookup(getProject(), "test.timeout.", osname, null);
		if(timeoutValue!=null)
			timeout = Integer.parseInt(timeoutValue.trim());
		File resultDir = TestDirs.resultDir(testdir, osname, null, kind);
		if(isFullRun())
			clearReports(resultDir);
		resultDir.mkdirs();
		File runLog = new File(resultDir, "run.log");
		SimpleDateFormat time = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss");
		appendLog(runLog, time.format(new Date()) + " START " + testClasses.size() + " classes on " + String.join(", ", devices));
		int[] totals = new int[4];
		java.util.concurrent.ConcurrentLinkedDeque<String> queue = new java.util.concurrent.ConcurrentLinkedDeque<>(testClasses);
		final int classTimeout = timeout;
		runQueues(devices, queue, classTimeout, resultDir, runLog, time, totals);
		if(!queue.isEmpty())
			AntUtil.log(this, queue.size() + " test classes not run: no device left (" + String.join(", ", queue) + ")", Project.MSG_WARN);
		String line = time.format(new Date()) + " FINISHED tests=" + totals[0] + " failures=" + totals[1] + " errors=" + totals[2] + " skipped=" + totals[3];
		AntUtil.log(this, line);
		appendLog(runLog, line);
	}

	/** One worker per device takes the next class of the queue. */
	private void runQueues(List<String> devices, java.util.concurrent.ConcurrentLinkedDeque<String> queue, int classTimeout, File resultDir, File runLog, SimpleDateFormat time, int[] totals) {
		if(devices.size()==1) {
			serial(devices.get(0));
			runQueue(queue, classTimeout, resultDir, runLog, time, totals);
		}else {
			List<Thread> workers = new ArrayList<>();
			for(String device : devices) {
				Thread worker = new Thread(()->{
					serial(device);
					runQueue(queue, classTimeout, resultDir, runLog, time, totals);
				}, "tests on " + device);
				worker.start();
				workers.add(worker);
			}
			for(Thread worker : workers) {
				try {
					worker.join();
				} catch (InterruptedException e) {
					Thread.currentThread().interrupt();
					throw new BuildException(e);
				}
			}
		}
	}

	/**
	 * System properties of the test app, counterpart of the jvmargs of the desktop junit task:
	 * name and default value (null: only passed if set).
	 */
	private static final String[] APP_PROPERTIES = {
			"io.qt.legacy-function-pointers", // true: legacy compiled function pointers and libraries
			"io.qt.experimental.allocated-function-pointers", // former switch, false = legacy
			"test.enable.criticals", // true: run the tests disabled as critical
	};
	private static final String[] APP_PROPERTY_DEFAULTS = {
			null, // allocated function pointers are the default
			null,
			null,
	};

	/**
	 * The application arguments of one app start: -Dkey=value for the app properties, then the test class.
	 * Separated by commas: adb shell joins its arguments into one command line, so a space would split
	 * the argument (Main splits at commas and white space).
	 */
	private String applicationArguments(String testClass) {
		StringBuilder args = new StringBuilder();
		for(int i = 0; i < APP_PROPERTIES.length; ++i) {
			String value = getProject().getProperty(APP_PROPERTIES[i]);
			if(value==null)
				value = APP_PROPERTY_DEFAULTS[i];
			if(value!=null && !value.trim().isEmpty() && value.trim().matches("[\\w.:/+-]*"))
				args.append("-D").append(APP_PROPERTIES[i]).append('=').append(value.trim()).append(',');
		}
		if(needsHiddenApi(testClass))
			args.append("-Dtest.hiddenapi=true,");
		return args.append(testClass).toString();
	}

	/**
	 * Hidden API policy of this thread's device before the run ("null": not set), null while the device has its
	 * former policy; see {@link #HIDDEN_API_CLASSES}.
	 */
	private final ThreadLocal<String> formerHiddenApiPolicy = new ThreadLocal<>();

	/** Allows or restores the access to hidden APIs on this thread's device before the start of a test class. */
	private void hiddenApiPolicy(String testClass) {
		boolean allowed = formerHiddenApiPolicy.get()!=null;
		if(needsHiddenApi(testClass) && !allowed) {
			String former = adbText(true, "shell", "settings", "get", "global", "hidden_api_policy").trim();
			adb(true, "shell", "settings", "put", "global", "hidden_api_policy", "1");
			formerHiddenApiPolicy.set(former.isEmpty() ? "null" : former);
		}else if(!needsHiddenApi(testClass) && allowed) {
			restoreHiddenApiPolicy();
		}
	}

	private void restoreHiddenApiPolicy() {
		String former = formerHiddenApiPolicy.get();
		if(former==null)
			return;
		if(former.matches("-?\\d+"))
			adb(true, "shell", "settings", "put", "global", "hidden_api_policy", former);
		else
			adb(true, "shell", "settings", "delete", "global", "hidden_api_policy");
		formerHiddenApiPolicy.remove();
	}

	/** Takes test classes from the queue and runs them on this thread's device until the queue is empty or the device is gone. */
	private void runQueue(java.util.concurrent.ConcurrentLinkedDeque<String> queue, int timeout, File resultDir, File runLog, SimpleDateFormat time, int[] totals) {
		try {
			runClasses(queue, timeout, resultDir, runLog, time, totals);
		}finally {
			restoreHiddenApiPolicy();
		}
	}

	private void runClasses(java.util.concurrent.ConcurrentLinkedDeque<String> queue, int timeout, File resultDir, File runLog, SimpleDateFormat time, int[] totals) {
		String testClass;
		while((testClass = queue.poll())!=null) {
			if(!adbText(true, "get-state").trim().equals("device")) {
				queue.addFirst(testClass);
				AntUtil.log(this, "Device " + serial() + " is gone: its worker stops", Project.MSG_WARN);
				return;
			}
			adb(true, "shell", "am", "force-stop", PACKAGE);
			// hidden_api_policy is read at the start of the app process
			hiddenApiPolicy(testClass);
			adb(true, "shell", "run-as", PACKAGE, "rm", "-rf", "files/results");
			// the buffers of the report: plain -c leaves the crash buffer, so a report would show the crashes of earlier
			// classes; "-b all" fails without root at the security buffer and then clears nothing
			adb(true, "logcat", "-b", "main,system,crash", "-c");
			long start = System.currentTimeMillis();
			// the answer of am start (status, launch state, errors) goes into the report of a timeout or crash
			String launch = adbOutput("shell", "am", "start", "-W", "-n", ACTIVITY, "--es", "applicationArguments", applicationArguments(testClass));
			String state = "timeout";
			// progress reports while the class runs (sync.progress.interval)
			try(SyncProgress progress = new SyncProgress(getProject(), "test " + testClass, -1, -1).silent()){
				progress.status("running (timeout " + timeout + " s)");
				while(System.currentTimeMillis()-start < timeout*1000L) {
					sleep(2000);
					if(adbText(true, "shell", "run-as", PACKAGE, "ls", "files/results/finished").trim().endsWith("finished")) {
						state = "ok";
						break;
					}
					if(System.currentTimeMillis()-start > 15000 && adbText(true, "shell", "pidof", PACKAGE).trim().isEmpty()) {
						// the app may have finished and exited between the check above and pidof
						state = adbText(true, "shell", "run-as", PACKAGE, "ls", "files/results/finished").trim().endsWith("finished") ? "ok" : "crashed";
						break;
					}
					// a Java crash of the app: Android keeps the process (crash dialog) for about 5 minutes
					String fatal = adbText(true, "logcat", "-d", "-s", "AndroidRuntime:E");
					if(fatal.contains("FATAL EXCEPTION") && fatal.contains("Process: " + PACKAGE)) {
						state = "crashed";
						break;
					}
				}
			}
			if(state.equals("ok")) {
				// the app exits after writing the marker: an abort while shutting down (e.g. qFatal while Qt cleans up at
				// process exit) only shows in the crash buffer, which platformReport reads once the process has ended
				long exitStart = System.currentTimeMillis();
				while(System.currentTimeMillis()-exitStart < 10000 && !adbText(true, "shell", "pidof", PACKAGE).trim().isEmpty())
					sleep(500);
			}
			long seconds = (System.currentTimeMillis()-start)/1000;
			String className = testClass.contains(".") ? testClass : "io.qt.autotests." + testClass;
			// crash or timeout: platformReport attributes them to the running test from the execution events
			byte[] report = platformReport(className, state, timeout, start, launch);
			String content = new String(report, StandardCharsets.UTF_8);
			try {
				Files.write(new File(resultDir, "TEST-" + className + ".xml").toPath(), report);
			} catch (IOException e) {
				throw new BuildException(e);
			}
			StringBuilder summary = new StringBuilder();
			int problems = 0;
			Matcher head = Pattern.compile("<testsuite [^>]*>").matcher(content);
			if(head.find()) {
				String[] counters = {"tests", "failures", "errors", "skipped"};
				for(int i=0; i<counters.length; ++i) {
					Matcher m = Pattern.compile(" " + counters[i] + "=\"(\\d+)\"").matcher(head.group());
					if(m.find()) {
						summary.append(' ').append(counters[i]).append('=').append(m.group(1));
						int value = Integer.parseInt(m.group(1));
						if(i==1 || i==2)
							problems += value;
						synchronized(totals) {
							totals[i] += value;
						}
					}
				}
			}
			// "ok" only says that the class ran to its end: with failures or errors it is reported as failed
			if(state.equals("ok") && problems>0)
				state = "failed";
			String line;
			synchronized(time) {
				line = time.format(new Date()) + " " + testClass + " " + state + " " + seconds + "s" + summary + " (" + serial() + ")";
			}
			AntUtil.log(this, line);
			appendLog(runLog, line);
		}
	}

	/**
	 * JUnit XML of one class run on the JUnit Platform: from the execution events of the app (files/results/events.jsonl)
	 * and the app's log (logcat of its process, after a crash also the crash buffer), evaluated as by qtjambi-test.
	 */
	private byte[] platformReport(String className, String state, int timeout, long start, String launch) {
		String eventsText = new String(adbBytes("exec-out", "run-as", PACKAGE, "cat", "files/results/events.jsonl"), StandardCharsets.UTF_8);
		List<Map<String,Object>> events = QtJambiTestTask.parseEvents(eventsText);
		String pid = null;
		for(Map<String,Object> event : events) {
			if("jvm".equals(event.get("event")) && event.get("pid") instanceof Number && ((Number)event.get("pid")).longValue()>0)
				pid = String.valueOf(((Number)event.get("pid")).longValue());
		}
		// no execution event (the app hangs before the JUnit Platform runs): the process that is still running
		String runningPid = null;
		if(state.equals("timeout")) {
			String pidof = adbText(true, "shell", "pidof", PACKAGE).trim();
			if(pidof.matches("\\d+"))
				runningPid = pidof;
			if(pid==null)
				pid = runningPid;
		}
		// the log of the app's process (the buffers were cleared before the start)
		String output = pid!=null
				? adbText(true, "logcat", "-d", "-b", "main,system", "--pid=" + pid)
				: adbText(true, "logcat", "-d", "-b", "main,system", "-t", "500");
		// exit code for evaluate: unknown (-1) unless the app crashed after its last test, then 128+signal like a shell
		int exitCode = -1;
		String crash = null;
		if(state.equals("ok") && pid!=null) {
			crash = adbText(true, "logcat", "-d", "-b", "crash");
			int signal = fatalSignal(crash, pid);
			if(signal>0)
				exitCode = 128 + signal;
		}
		if(!state.equals("ok") || exitCode!=-1) {
			if(launch!=null && !launch.trim().isEmpty())
				output = output + "\n===== am start =====\n" + launch.trim();
			if(state.equals("timeout")) {
				if(runningPid==null)
					output = output + "\n===== app process =====\nnot running";
				else
					output = output + "\n===== app process " + runningPid + " =====\n" + hangInfo(runningPid);
			}
			if(crash==null)
				crash = adbText(true, "logcat", "-d", "-b", "crash");
			if(!crash.trim().isEmpty())
				output = output + "\n===== crash buffer =====\n" + crash;
			String tombstone = tombstone(pid);
			if(!tombstone.trim().isEmpty())
				output = output + "\n===== tombstone =====\n" + tombstone;
		}
		QtJambiTestTask.Evaluation evaluation = QtJambiTestTask.evaluate(className, events, exitCode, state.equals("timeout"), output,
				"App process exited abnormally.", "Timeout after " + timeout + " s");
		Map<String,String> properties = new java.util.LinkedHashMap<>();
		properties.put("qtjambi.version", version);
		properties.put("qtjambi.osname", osname);
		properties.put("test.os", osname);
		properties.put("kind", kind);
		String qtVersion = qtVersion();
		if(qtVersion!=null)
			properties.put("qtjambi.qtversion.bundle", qtVersion);
		properties.put("test.device", String.valueOf(serial()));
		try {
			File tmp = File.createTempFile("TEST-", ".xml");
			try {
				QtJambiTestTask.writeXml(tmp, className, evaluation, start, System.currentTimeMillis(), output, String.valueOf(serial()), properties);
				return Files.readAllBytes(tmp.toPath());
			} finally {
				tmp.delete();
			}
		} catch (IOException e) {
			throw new BuildException("Unable to write the report of " + className + ": " + e.getMessage(), e);
		}
	}

	/**
	 * Signal that ended the app process pid according to the crash buffer, 0 if none: a native crash or abort
	 * ("Fatal signal 6 (SIGABRT) ... pid 4495 (io.qt.autotests)", also qFatal), or a Java exception that killed the
	 * process ("FATAL EXCEPTION ... PID: 4495", the runtime kills it with SIGKILL).
	 */
	static int fatalSignal(String crash, String pid) {
		if(crash==null || pid==null)
			return 0;
		Matcher signal = Pattern.compile("Fatal signal (\\d+) \\([A-Z0-9]+\\).* pid " + Pattern.quote(pid) + " ").matcher(crash);
		if(signal.find())
			return Integer.parseInt(signal.group(1));
		if(crash.contains("FATAL EXCEPTION") && Pattern.compile("PID: " + Pattern.quote(pid) + "\\b").matcher(crash).find())
			return 9;
		return 0;
	}

	/**
	 * State of the hanging app process at the timeout: its threads with their wait channels, the Java stacks and the
	 * native backtraces. debuggerd is tried as the app's user (run-as, the test app is debuggable) and with su
	 * (userdebug images); a source that is not available on the image contributes nothing.
	 */
	private String hangInfo(String pid) {
		StringBuilder info = new StringBuilder();
		String threads = adbText(true, "shell", "ps", "-T", "-p", pid, "-o", "TID,S,WCHAN,CMD").trim();
		info.append(threads.isEmpty() ? "(no thread list)" : threads);
		String[][] sources = {
				{"java stacks", "-j"},
				{"native backtraces", "-b"},
		};
		for(String[] source : sources) {
			String stacks = adbText(true, "shell", "run-as", PACKAGE, "debuggerd", source[1], pid);
			if(!stacks.contains("----- pid"))
				stacks = adbText(true, "shell", "su", "0", "debuggerd", source[1], pid);
			info.append("\n----- ").append(source[0]).append(" -----\n")
				.append(stacks.contains("----- pid") ? stacks.trim() : "(not available: debuggerd " + source[1] + " needs a debuggable app or su)");
		}
		return info.toString();
	}

	/**
	 * Tombstone of the crashed app process, empty if there is none or it is not readable (needs su: userdebug
	 * images). Unlike the crash buffer it contains the memory map: with ARM translation (armeabi-v7a on an x86
	 * image) the backtrace ends in libndk_translation, and only the map locates the guest code.
	 */
	private String tombstone(String pid) {
		if(pid==null)
			return "";
		String list = adbText(true, "shell", "su", "0", "ls", "-t", "/data/tombstones");
		for(String name : list.split("\\s+")) {
			if(!name.startsWith("tombstone_") || name.endsWith(".pb"))
				continue;
			String text = adbText(true, "shell", "su", "0", "cat", "/data/tombstones/" + name);
			if(text.contains("pid: " + pid + ","))
				return text;
		}
		return "";
	}

	/**
	 * Qt version of the tested app: qtjambi.qtversion.bundle of the configuration (passed on to a test host),
	 * otherwise from the deployed Qt library jars (qt-lib-core-native-&lt;osname&gt;-&lt;Qt version&gt;.jar); null if unknown.
	 */
	private String qtVersion() {
		String bundle = getProject().getProperty(Constants.QT_BUNDLE_VERSION);
		if(bundle!=null && bundle.matches("\\d+\\.\\d+\\.\\d+.*"))
			return bundle;
		if(deploymentdir!=null) {
			// the highest version: jars of an earlier Qt patch release may still lie there
			String prefix = "qt-lib-core-native-" + osname + "-";
			String result = null;
			int[] best = null;
			for(File jar : files(new File(deploymentdir, "native"), n->n.startsWith(prefix) && n.endsWith(".jar"))) {
				String version = jar.getName().substring(prefix.length(), jar.getName().length() - ".jar".length());
				if(!version.matches("\\d+\\.\\d+\\.\\d+"))
					continue;
				String[] p = version.split("\\.");
				int[] v = {Integer.parseInt(p[0]), Integer.parseInt(p[1]), Integer.parseInt(p[2])};
				if(best==null || v[0]>best[0] || (v[0]==best[0] && (v[1]>best[1] || (v[1]==best[1] && v[2]>best[2])))) {
					best = v;
					result = version;
				}
			}
			if(result!=null)
				return result;
		}
		return bundle;
	}

	/** Classes given as test source paths (io/qt/autotests/TestX.java) or class names; default: all Test* classes of the autotests jar. */
	private List<String> testClasses() {
		List<String> result = new ArrayList<>();
		if(classes!=null) {
			for(String entry : classes.split("[" + Pattern.quote(File.pathSeparator) + ",\\r\\n]+")) {
				entry = entry.trim();
				if(entry.isEmpty())
					continue;
				if(entry.endsWith(".java"))
					entry = entry.substring(0, entry.length()-5).replace('\\', '.').replace('/', '.');
				result.add(entry);
			}
		}
		if(result.isEmpty()) {
			File jar = new File(deploymentdir, "qtjambi-autotests-" + version + ".jar");
			try(ZipFile zip = new ZipFile(jar)){
				for(ZipEntry entry : Collections.list(zip.entries())) {
					String name = entry.getName();
					if(name.startsWith("io/qt/autotests/Test") && name.endsWith(".class") && !name.contains("$") && name.indexOf('/', 16)<0)
						result.add(name.substring(0, name.length()-6).replace('/', '.'));
				}
			} catch (IOException e) {
				throw new BuildException("Unable to list the test classes of " + jar, e);
			}
			Collections.sort(result);
		}
		result.removeIf(name->{
			String simpleName = name.substring(name.lastIndexOf('.')+1);
			for(String prefix : NOT_ON_ANDROID) {
				if(simpleName.startsWith(prefix))
					return true;
			}
			return false;
		});
		return result;
	}

	/**
	 * Test classes (name prefixes) that never test anything on Android: they skip themselves there without any
	 * condition, so each would only cost an app start. Classes skipped depending on settings or the device
	 * (performance and dangling pointer tests, memory management in release builds, SSL, Vulkan) stay.
	 */
	private static final String[] NOT_ON_ANDROID = {
			"TestInitialization",      // extraction of the native jars of a desktop deployment (Android installs the libraries)
			"TestDeployer",            // TestDeployer, TestDeployerSql: the desktop deployer
			"TestClipboard",           // "Cannot run on Android."
			"TestFileEngineClass",     // "Cannot test on Android"
			"TestSharedMemory",        // "Cannot run on macOS, iOS, watchOS or Android."
			"TestWebChannelOnEngine",  // "Cannot run on Android" (WebEngine)
			"TestWebSockets",          // "Cannot run on Android" (WebEngine)
			"TestQuickTextureD3D",     // Windows only
			"TestQuickTextureMetal",   // macOS and iOS only
	};

	private static String escape(String text) {
		StringBuilder sb = new StringBuilder();
		for(char c : text.toCharArray()) {
			switch(c) {
			case '<': sb.append("&lt;"); break;
			case '>': sb.append("&gt;"); break;
			case '&': sb.append("&amp;"); break;
			case '"': sb.append("&quot;"); break;
			default:
				if(c<0x20 && c!='\n' && c!='\r' && c!='\t')
					continue; // not allowed in XML
				sb.append(c);
			}
		}
		return sb.toString();
	}

	private static synchronized void appendLog(File file, String line) {
		try {
			Files.write(file.toPath(), (line + System.lineSeparator()).getBytes(StandardCharsets.UTF_8),
					java.nio.file.StandardOpenOption.CREATE, java.nio.file.StandardOpenOption.APPEND);
		} catch (IOException e) {
		}
	}

	// ------------------------------------------------------------------ processes

	private List<String> adbCommand(String... args) {
		List<String> command = new ArrayList<>();
		command.add(new File(sdk, "platform-tools" + File.separator + exe("adb", false)).getAbsolutePath());
		String adbSerial = serial();
		if(adbSerial!=null) {
			command.add("-s");
			command.add(adbSerial);
		}
		command.addAll(Arrays.asList(args));
		return command;
	}

	private void adb(boolean ignoreErrors, String... args) {
		adbText(ignoreErrors, args);
	}

	private String adbText(boolean ignoreErrors, String... args) {
		return new String(adbBytes(args), StandardCharsets.UTF_8);
	}

	/**
	 * Time limit of an adb call: adb waits forever for a device that is gone (e.g. logcat of a stopped emulator),
	 * which would also defeat the test timeout. install may take long for a large app.
	 */
	private static long adbTimeoutMillis(String... args) {
		return args.length>0 && args[0].equals("install") ? 15*60_000L : 2*60_000L;
	}

	/** Ends a process after the time limit (its streams close, so reading it ends); null if there is none. */
	private static Thread watchdog(Process process, long millis) {
		Thread thread = new Thread(()->{
			try {
				if(!process.waitFor(millis, java.util.concurrent.TimeUnit.MILLISECONDS))
					process.destroyForcibly();
			} catch (InterruptedException e) {
			}
		}, "adb watchdog");
		thread.setDaemon(true);
		thread.start();
		return thread;
	}

	/** Runs adb and returns stdout and stderr (empty output after the time limit). */
	private String adbOutput(String... args) {
		try {
			Process process = new ProcessBuilder(adbCommand(args)).redirectErrorStream(true).start();
			Thread watchdog = watchdog(process, adbTimeoutMillis(args));
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				copy(in, out);
			}catch(IOException e) {
				// stream closed by the watchdog
			}
			process.waitFor();
			watchdog.interrupt();
			return new String(out.toByteArray(), StandardCharsets.UTF_8);
		} catch (IOException e) {
			throw new BuildException("adb failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	/** Runs adb and returns stdout (stderr is discarded; empty output after the time limit). */
	private byte[] adbBytes(String... args) {
		try {
			Process process = new ProcessBuilder(adbCommand(args)).redirectError(ProcessBuilder.Redirect.to(new File(WINDOWS ? "NUL" : "/dev/null"))).start();
			Thread watchdog = watchdog(process, adbTimeoutMillis(args));
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				copy(in, out);
			}catch(IOException e) {
				// stream closed by the watchdog
			}
			process.waitFor();
			watchdog.interrupt();
			return out.toByteArray();
		} catch (IOException e) {
			throw new BuildException("adb failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	/** Runs a tool and fails with its output if it does not succeed. */
	private void run(Map<String,String> env, String... command) {
		AntUtil.log(this, String.join(" ", command), Project.MSG_VERBOSE);
		try {
			ProcessBuilder builder = new ProcessBuilder(command).redirectErrorStream(true);
			if(env!=null)
				builder.environment().putAll(env);
			Process process = builder.start();
			process.getOutputStream().close();
			ByteArrayOutputStream out = new ByteArrayOutputStream();
			try(InputStream in = process.getInputStream()){
				copy(in, out);
			}
			if(process.waitFor()!=0)
				throw new BuildException(new File(command[0]).getName() + " failed:\n" + out.toString());
			if(out.size()>0)
				AntUtil.log(this, out.toString().trim(), Project.MSG_VERBOSE);
		} catch (IOException e) {
			throw new BuildException(new File(command[0]).getName() + " failed: " + e.getMessage(), e);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	private static void copy(InputStream in, OutputStream out) throws IOException {
		byte[] buffer = new byte[1<<16];
		int n;
		while((n = in.read(buffer))>0)
			out.write(buffer, 0, n);
	}

	private static void sleep(long millis) {
		try {
			Thread.sleep(millis);
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException(e);
		}
	}

	/** A run without -Dtest tests all classes: reports of earlier runs are removed, so that none of a class no longer run stays. */
	private boolean isFullRun() {
		return !TestSelection.isPartial(getProject(), osname);
	}

	/** Deletes the test reports (TEST-*.xml) of the result directory; run.log keeps the history. */
	private void clearReports(File resultDir) {
		File[] reports = resultDir.listFiles((dir, name)->name.startsWith("TEST-") && name.endsWith(".xml"));
		if(reports!=null) {
			for(File report : reports) {
				if(!report.delete())
					AntUtil.log(this, "Unable to delete " + report, Project.MSG_WARN);
			}
		}
	}

	private static void deleteRecursively(File file) throws IOException {
		if(!file.exists())
			return;
		File[] children = file.listFiles();
		if(children!=null) {
			for(File child : children)
				deleteRecursively(child);
		}
		Files.delete(file.toPath());
	}
}
