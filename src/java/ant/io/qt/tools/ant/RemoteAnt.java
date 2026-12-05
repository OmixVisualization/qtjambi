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
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Hashtable;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.TreeSet;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.taskdefs.CallTarget;

/**
 * Builds and tests configurations that cannot be built on this machine (e.g. macos on Windows) with ant on
 * an ssh host (host@&lt;spec&gt;=ssh:...): the sources (src, build files) and this ant installation are mirrored
 * into the host's working directory (workdir@&lt;spec&gt;), the same ant call runs there with -Dplatform=&lt;spec&gt;,
 * and only the results are copied back: native jars (&lt;version&gt;/distribute/native/*-native-&lt;spec&gt;-*.jar),
 * debuginfo jars (&lt;version&gt;/distribute/debuginfo/*-debuginfo-&lt;spec&gt;-*.jar, not with pull.debuginfo@&lt;spec&gt;=false) and test results
 * (&lt;version&gt;/test/&lt;spec&gt;), plus the host's build log (buildlogs/build_&lt;timestamp&gt;-&lt;spec&gt;.log,
 * named after this build's log). The host builds natively with its Java build, but never runs the generator:
 * that runs here with the native kit (ForeachVersionTask), the host gets the output and builds with skip-generate.
 * <p>An architecture of a universal configuration with a test host of its own (test.host@macos-x64) is not tested
 * by the build host: after it, ant on the test host runs only the tests, from the jars of &lt;version&gt;/distribute
 * (tests.from.deployment), and its test results are copied back next to those of the build host.
 * <p>Likewise any configuration built here (or on a cross host driven from here) whose test host is an ssh host
 * (test.host@&lt;spec&gt;, default host@&lt;spec&gt;) is tested by one ant call on that host, see {@link #runTests};
 * test.remoteant@&lt;spec&gt;=false keeps the former way of a launcher per test JVM (CrossHostLauncher).
 */
final class RemoteAnt {
	/** Set on the remote ant call: no further delegation. */
	static final String REMOTE_PROPERTY = "qtjambi.remote";
	/** Name of the build log in buildlogs (set by target -log in build.xml). */
	static final String LOG_FILENAME_PROPERTY = "build.log.filename";
	/** Property suppressing the test report after a test run (src/java/autotests/build.xml). */
	static final String SKIP_REPORT_PROPERTY = "skip.report";
	/** Property skipping Java, javadocs and Maven artifacts (build.xml). */
	static final String SKIP_JAVA_BUILD_PROPERTY = "skip-java-build";

	private RemoteAnt() {}

	/** Whether this machine can build the configuration itself. */
	static boolean locallyBuildable(String spec, OSInfo osInfo) {
		switch(PlatformSelection.group(spec)) {
		case "windows": return osInfo.os()==OSInfo.OperationSystem.Windows;
		case "macos":
		case "ios": return osInfo.os()==OSInfo.OperationSystem.MacOS;
		case "linux": return osInfo.os()!=OSInfo.OperationSystem.MacOS && osInfo.os()!=OSInfo.OperationSystem.Windows;
		default: return true; // android: local NDK
		}
	}

	/**
	 * Whether the tests of a configuration built by ant on an ssh host run here instead of on that host: Android.
	 * Its build host needs no Android SDK; the test app is built here from the native jars copied back, and
	 * AndroidTestTask tests on a device or emulator here or on test.host@&lt;spec&gt;, as for a local build.
	 */
	static boolean isTestedHere(String spec) {
		return "android".equals(PlatformSelection.group(spec));
	}

	/** Configurations of the selection built by ant on an ssh host. */
	static Map<String,Ssh> remoteSpecs(Project project, PlatformSelection selection, OSInfo osInfo) {
		Map<String,Ssh> result = new TreeMap<>();
		if(selection==null || "true".equalsIgnoreCase(project.getProperty(REMOTE_PROPERTY)))
			return result;
		for(String spec : PlatformSelection.SPECS.keySet()) {
			if(!selection.matches(spec, false))
				continue;
			CrossHost host = CrossHost.parse(PlatformProperties.lookup(project, "host.", spec, null));
			// Windows configurations with an ssh host (e.g. host@windows-mingw-x64=ssh:...) are built by ant on that
			// host even when this machine could build them: builds driven from here over ssh (CrossHost: qmake,
			// make) need a POSIX host. Likewise Android (host@android-arm64=ssh:...): the host (Windows, macOS or
			// Linux) needs the Qt for Android kit and its host kit (qtdir@<spec>), the NDK of its OS is provided there
			// (build.xml, -init.configuration), no Android SDK; the tests run here (see isTestedHere)
			String group = PlatformSelection.group(spec);
			if(host instanceof Ssh && (!locallyBuildable(spec, osInfo) || "windows".equals(group) || "android".equals(group)))
				result.put(spec, (Ssh)host);
		}
		return result;
	}

	/**
	 * Whether the selection contains configurations to build locally besides the remote ones: buildable on this
	 * machine itself or driven from here on a cross host that is not an ssh host running ant (e.g. linux on wsl).
	 */
	static boolean hasLocalWork(Project project, PlatformSelection selection, Set<String> remoteSpecs, OSInfo osInfo) {
		if(selection==null || selection.hasToken("native"))
			return true;
		for(String spec : PlatformSelection.SPECS.keySet()) {
			if(remoteSpecs.contains(spec) || !selection.matches(spec, false))
				continue;
			if(locallyBuildable(spec, osInfo))
				return true;
			// e.g. host@linux-arm64=wsl:...: built from here (a selection of only such configurations was skipped)
			CrossHost host = CrossHost.parse(PlatformProperties.lookup(project, "host.", spec, null));
			if(host!=null && !(host instanceof Ssh))
				return true;
		}
		return false;
	}

	/**
	 * Architectures of a universal configuration whose tests run (src/java/autotests/build.xml, -tests.run.release and
	 * -tests.run.debug: a test JVM per architecture), separated by commas; default all.
	 */
	static final String TEST_ARCHS_PROPERTY = "qtjambi.test.archs";
	/** Tests without Qt installation and compiler from the jars of &lt;version&gt;/distribute (ForeachVersionTask). */
	static final String TESTS_FROM_DEPLOYMENT_PROPERTY = "tests.from.deployment";

	/**
	 * Separate test host of an architecture of a universal configuration: test.host@&lt;spec&gt;-&lt;arch&gt;
	 * (e.g. test.host@macos-x64=ssh:intel-mac), null if the architecture is tested on the build host.
	 */
	static Ssh archTestHost(Project project, String spec, String arch) {
		CrossHost host = CrossHost.parse(PlatformProperties.lookup(project, "test.host.", spec + "-" + arch, null));
		if(host!=null && !(host instanceof Ssh))
			throw new BuildException("test.host@" + spec + "-" + arch + " must be an ssh: host, not " + host.url());
		return (Ssh)host;
	}

	/** Prefix of test.remoteant@&lt;spec&gt;=false: the tests of an ssh test host run per test JVM by CrossHostLauncher. */
	static final String REMOTE_ANT_TESTS_PREFIX = "test.remoteant.";

	/**
	 * Configurations of the selection not built by ant on an ssh host (built here or on a cross host driven from
	 * here) whose test host is an ssh host (test.host@&lt;spec&gt;, default host@&lt;spec&gt;): their tests run by
	 * ant on that host, from the jars of &lt;version&gt;/distribute (see {@link #runTests}), unless
	 * test.remoteant@&lt;spec&gt;=false. Not for Android (AndroidTestTask drives its test host itself) and universal
	 * configurations (their build host tests, see test.host@&lt;spec&gt;-&lt;arch&gt;).
	 */
	static Map<String,Ssh> testHostSpecs(Project project, PlatformSelection selection, Set<String> remoteSpecs) {
		Map<String,Ssh> result = new TreeMap<>();
		if(selection==null || "true".equalsIgnoreCase(project.getProperty(REMOTE_PROPERTY)))
			return result;
		for(String spec : PlatformSelection.SPECS.keySet()) {
			if(remoteSpecs.contains(spec) || !selection.matches(spec, false) || PlatformSelection.group(spec).equals("android")
					|| PlatformSelection.TEST_ARCHS.containsKey(spec))
				continue;
			String remoteAnt = PlatformProperties.lookup(project, REMOTE_ANT_TESTS_PREFIX, spec, null);
			if(remoteAnt!=null && "false".equalsIgnoreCase(remoteAnt.trim()))
				continue;
			String url = PlatformProperties.lookup(project, "test.host.", spec, null);
			if(url==null)
				url = PlatformProperties.lookup(project, "host.", spec, null);
			CrossHost host = CrossHost.parse(url);
			if(host instanceof Ssh)
				result.put(spec, (Ssh)host);
		}
		return result;
	}

	/**
	 * Runs the test targets of this build (phase, or the invoked targets) for the configuration by ant on its ssh
	 * test host: one ant call there, with the release tests from the jars of &lt;version&gt;/distribute (Java jars
	 * and the native jars of the configuration), its test JVMs forked there; the test results come back to
	 * &lt;version&gt;/test/&lt;spec&gt;. On a Windows host that ant runs in the interactive session of the user
	 * (test.interactive@&lt;spec&gt;, default true).
	 */
	static void runTests(Task task, String spec, Ssh host, String phase) {
		Project project = task.getProject();
		List<String> testTargets = new ArrayList<>();
		String invoked = phase!=null ? phase : project.getProperty("ant.project.invoked-targets");
		if(invoked!=null) {
			for(String target : invoked.trim().split("\\s*,\\s*")) {
				// the debug build is not deployed to an ssh test host (see -tests.run.debug in autotests/build.xml)
				if(Targets.isDebugTestTarget(target))
					project.log("Skipping " + target + " of " + spec + ": debug tests are not run on the ssh test host " + host.url(), Project.MSG_WARN);
				else if(Targets.isTestTarget(target))
					testTargets.add(target);
			}
		}
		if(testTargets.isEmpty()) {
			project.log("No test target to run on " + host.url() + " for " + spec);
			return;
		}
		// a failing test host does not end this build (see run)
		BuildException failure = testsOn(task, spec, spec, host, testTargets, null);
		if(failure!=null)
			project.log(failure.getMessage(), Project.MSG_WARN);
		if(!Project.toBoolean(project.getProperty(SKIP_REPORT_PROPERTY))) {
			try {
				CallTarget report = new CallTarget();
				report.bindToOwner(task);
				report.init();
				report.setTarget(Targets.REPORT);
				report.execute();
			} catch (BuildException e) {
				project.log("Unable to generate the test report: " + e.getMessage(), Project.MSG_WARN);
			}
		}
	}

	/**
	 * Tests only on a test host ({@link #runOn} with testsOnly), also its failures before or after the ant call
	 * (connection, transfer) as result.
	 * @return the failure, null if the tests ran there
	 */
	private static BuildException testsOn(Task task, String spec, String key, Ssh host, List<String> testTargets, List<String> testArchs) {
		try {
			return runOn(task, spec, key, host, testTargets, testArchs, true);
		} catch (BuildException e) {
			return new BuildException("Testing " + key + " on " + host.url() + " failed: " + e.getMessage(), e);
		}
	}

	/** Runs the ant call of this build on the host for the configuration and copies the results back. */
	static void run(Task task, String spec, Ssh host) {
		run(task, spec, host, null, null);
	}

	/**
	 * @param phase the target of the command line to run on the host (ant all run: first all, then run, see
	 *        ForeachVersionTask), null for all of them at once
	 * @param testArchs for a universal configuration (macos) the architectures to test (selected by -Dplatform, see
	 *        {@link PlatformSelection#testArchs}), null otherwise. The build host builds universally and tests the
	 *        architectures without a test host of their own (test.host@&lt;spec&gt;-&lt;arch&gt;); the others are
	 *        tested afterwards by ant on their test host from the jars built (and copied back here) by the build host.
	 */
	static void run(Task task, String spec, Ssh host, String phase, List<String> testArchs) {
		Project project = task.getProject();
		// the invoked targets without the generating ones (the generator runs here, see ForeachVersionTask)
		List<String> remoteTargets = new ArrayList<>();
		String invoked = phase!=null ? phase : project.getProperty("ant.project.invoked-targets");
		if(invoked!=null && !invoked.trim().isEmpty()) {
			for(String target : invoked.trim().split("\\s*,\\s*")) {
				// the test report is always generated here (step 6 and the local target report), as the generator,
				// Java, javadocs and Maven artifacts (see ForeachVersionTask)
				if(Targets.GENERATING.contains(target) || Targets.JAVA.contains(target) || target.equals(Targets.REPORT))
					continue;
				// Android: the tests run here (ForeachVersionTask runs a test phase of it locally)
				if(isTestedHere(spec) && Targets.isTestTarget(target)) {
					project.log("Not testing " + spec + " on its build host " + host.url() + ": " + target + " runs here (ant " + target + ")", Project.MSG_WARN);
					continue;
				}
				remoteTargets.add(target);
			}
			if(remoteTargets.isEmpty()) {
				project.log("Nothing to do on " + host.url() + " for " + spec + ": generating, Java, javadocs, Maven, the test report"
						+ (isTestedHere(spec) ? " and the tests" : "") + " run here");
				return;
			}
		}
		List<String> testTargets = new ArrayList<>();
		for(String target : remoteTargets) {
			if(Targets.isTestTarget(target))
				testTargets.add(target);
		}
		// universal configuration: architectures tested on the build host and those with a test host of their own
		List<String> archsHere = null;
		Map<String,Ssh> archHosts = new java.util.LinkedHashMap<>();
		if(testArchs!=null) {
			archsHere = new ArrayList<>();
			for(String arch : testArchs) {
				Ssh testHost = testTargets.isEmpty() ? null : archTestHost(project, spec, arch);
				if(testHost==null || testHost.url().equals(host.url()))
					archsHere.add(arch);
				else
					archHosts.put(arch, testHost);
			}
		}
		List<String> hostTargets = new ArrayList<>(remoteTargets);
		if(archsHere!=null && archsHere.isEmpty() && !testTargets.isEmpty()) {
			// no architecture to test on the build host (e.g. -Dplatform=macos-x64 run with test.host@macos-x64)
			hostTargets.removeAll(testTargets);
			if(hostTargets.isEmpty())
				project.log("No tests of " + spec + " on " + host.url() + ": " + String.join(", ", archHosts.keySet()) + " tested on "
						+ (archHosts.isEmpty() ? "no host (all architectures excluded by -Dplatform)" : "test.host@" + spec + "-<arch>"));
		}
		BuildException failure = null;
		boolean tested = false;
		boolean built = false;
		if(!hostTargets.isEmpty() || remoteTargets.isEmpty()) {
			failure = runOn(task, spec, spec, host, hostTargets, archsHere, false);
			for(String target : hostTargets) {
				tested |= Targets.isTestTarget(target);
				built |= !Targets.isTestTarget(target);
			}
		}
		// architectures tested on another machine: tests only, from the jars built by the build host
		// (not after a failed build in the same call: the jars would be those of an earlier build)
		if(failure!=null && built && !archHosts.isEmpty()) {
			project.log("Not testing " + String.join(", ", archHosts.keySet()) + " of " + spec + " on its test host: the build on " + host.url() + " failed", Project.MSG_WARN);
			archHosts.clear();
		}
		// the debug build is not deployed to a test host: only the release tests there
		List<String> archTestTargets = new ArrayList<>();
		for(String target : testTargets) {
			if(!Targets.isDebugTestTarget(target))
				archTestTargets.add(target);
		}
		if(archTestTargets.isEmpty() && !archHosts.isEmpty()) {
			project.log("Not testing " + String.join(", ", archHosts.keySet()) + " of " + spec + " on its test host: debug tests are not run there", Project.MSG_WARN);
			archHosts.clear();
		}
		for(Map.Entry<String,Ssh> entry : archHosts.entrySet()) {
			// a test host failing (unreachable, transfer broken off, ant failed there) does not end this build: the
			// other configurations and the report go on, its results are missing there
			BuildException testFailure = testsOn(task, spec, spec + "-" + entry.getKey(), entry.getValue(), archTestTargets, Arrays.asList(entry.getKey()));
			tested = true;
			if(testFailure!=null)
				project.log(testFailure.getMessage(), Project.MSG_WARN);
		}
		// 6. the test report of a test run (run, run.debug, run.all) here, as after a local test run
		if(tested && !Project.toBoolean(project.getProperty(SKIP_REPORT_PROPERTY))) {
			try {
				CallTarget report = new CallTarget();
				report.bindToOwner(task);
				report.init();
				report.setTarget(Targets.REPORT);
				report.execute();
			} catch (BuildException e) {
				project.log("Unable to generate the test report: " + e.getMessage(), Project.MSG_WARN);
			}
		}
		if(failure!=null)
			throw failure;
	}

	/**
	 * Mirrors the inputs to the host, runs ant there and copies the results back.
	 * @param key configuration key of the host's settings: the configuration, for a separate test host of an
	 *        architecture &lt;spec&gt;-&lt;arch&gt; (test.workdir, test.javahome, workdir.sync with this suffix)
	 * @param testArchs architectures to test (universal configuration), null: all
	 * @param testsOnly the host only tests: it gets the Java and native jars of the configuration instead of the
	 *        generator output and runs the tests from them (tests.from.deployment), without Qt and compiler
	 * @return the failure of the ant call on the host (results are copied back anyway), null if it succeeded
	 */
	private static BuildException runOn(Task task, String spec, String key, Ssh host, List<String> remoteTargets, List<String> testArchs, boolean testsOnly) {
		Project project = task.getProject();
		File base = project.getBaseDir();
		// <workdir@<spec> or for a test host test.workdir@<spec>-<arch>, default: home on the host>/<name of this tree>-<id>
		String workdir = host.resolveWorkdir(PlatformProperties.lookup(project, testsOnly ? "test.workdir." : "workdir.", key, null), base);
		host.withWorkdir(workdir, base);
		host.registerCleanup(project, key, null);
		Boolean syncSetting = testsOnly ? CrossHost.syncSetting(project, key, null) : null;
		// a test host's working directory is only a mirror for the tests: always updated (unless workdir.sync says
		// otherwise), also if it is not empty (e.g. filled before by the test launchers, without build files)
		boolean sync = syncSetting!=null ? syncSetting : testsOnly || host.resolveSync(project, spec, null);
		project.log((testsOnly ? "Testing " + key + " (" + spec + ")" : "Building " + spec) + " with ant on " + host.url() + " in " + workdir
				+ (sync ? "" : " (working directory not updated)"));
		// 1. sources and build files
		if(sync) {
			host.push(project, new File(base, "src"), Arrays.asList(".svn", ".git"));
			for(String name : new String[] {"build.xml", "build.properties", "tests.properties", "releases.properties"}) {
				File file = new File(base, name);
				if(file.isFile()) {
					try {
						host.writeFile(workdir + "/" + name, new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8));
					} catch (IOException e) {
						throw new BuildException(e);
					}
				}
			}
		}
		// 1b. the generator output (<version>/generate): the generator always runs here with the native kit,
		// never on the host (which builds with skip-generate), so the host always gets the current output
		// (changed files only), also without workdir.sync.
		// A test host only runs the tests from the jars and needs no generator output.
		File[] versions = base.listFiles(f -> f.isDirectory() && f.getName().matches("\\d+\\.\\d+\\.\\d+"));
		if(versions!=null && !testsOnly) {
			for(File version : versions) {
				File generate = new File(version, "generate");
				if(generate.isDirectory())
					host.push(project, generate, Arrays.asList("logs"));
			}
		}
		// 1c. the Java jars built here (<version>/distribute/*.jar, changed files only): the host builds with
		// skip-java-build and needs them for bundling and testing; its native jars stay. A test host also gets
		// the native jars of the configuration (built by the build host and copied back here), the debuginfo jars
		// only with -Dio.qt.provide-debuginfo=true.
		boolean debuginfo = testsOnly && Project.toBoolean(project.getProperty("io.qt.provide-debuginfo"));
		if(versions!=null) {
			for(File version : versions) {
				File distribute = new File(version, "distribute");
				if(distribute.isDirectory()) {
					host.pushJars(project, distribute);
					// 1d. the plugin jars built here (<version>/build/common/plugins, e.g. qsqljdbc.jar): they are not
					// part of distribute, but the host creates the native plugin bundles of its configuration from them
					File plugins = new File(version, "build" + File.separator + "common" + File.separator + "plugins");
					if(!testsOnly && plugins.isDirectory())
						host.pushFiltered(project, plugins, host.toHostPath(plugins.getAbsolutePath()), Arrays.asList("*.jar"));
					if(testsOnly) {
						List<String> kinds = debuginfo ? Arrays.asList("native", "debuginfo") : Arrays.asList("native");
						for(String kind : kinds) {
							File dir = new File(distribute, kind);
							if(dir.isDirectory())
								host.pushFiltered(project, dir, host.toHostPath(dir.getAbsolutePath()), Arrays.asList("*-" + kind + "-" + spec + "-*.jar"));
						}
						// the test plugins and QML test modules of the configuration (build/<spec>/release/plugins and qml,
						// io.qt.pluginpath and io.qt.qml-imports of the tests): not part of distribute, the host does not
						// build them; mirrored, so the host never tests with plugins of an earlier build
						File release = new File(version, "build" + File.separator + spec + File.separator + "release");
						for(String name : Arrays.asList("plugins", "qml")) {
							File dir = new File(release, name);
							if(dir.isDirectory())
								host.push(project, dir, Arrays.asList(".svn", ".git"));
						}
					}
				}
			}
		}
		// 2. this ant installation (without sync only if missing on the host)
		String antHome = project.getProperty("ant.home");
		if(antHome==null || !new File(antHome, "lib" + File.separator + "ant.jar").isFile())
			throw new BuildException("ant.home not found: " + antHome);
		String remoteAnt = workdir + "/resources/apache-ant";
		// without sync only if missing or incompletely transferred before
		host.pushComplete(project, Util.makeCanonical(new File(antHome)), remoteAnt, sync);
		// 2a. the test jars of resources (JDBC driver, the JUnit Platform, downloaded here by -tests.download): the host
		// finds them and downloads nothing, so it may be offline
		File resources = new File(base, "resources");
		if(new File(resources, "sqlite-jdbc.jar").isFile())
			host.pushFiltered(project, resources, host.toHostPath(resources.getAbsolutePath()), Arrays.asList("sqlite-jdbc.jar"));
		File platformJars = new File(resources, "junit-platform");
		if(platformJars.isDirectory())
			host.pushFiltered(project, platformJars, host.toHostPath(platformJars.getAbsolutePath()), Arrays.asList("*.jar"));
		// 2b. a test host: a full test run (no -Dtest) starts without the results of earlier runs there (e.g. of the test
		// launchers or of an ant that failed before testing), which would otherwise come back as this run's results;
		// only those of the run's part (TestScope: run/run.debug without, run.init only the initialization tests)
		TestScope scope = TestScope.of(remoteTargets);
		if(testsOnly && versions!=null) {
			if(!TestSelection.isPartial(project, spec)) {
				for(File version : versions) {
					String testRoot = workdir + "/" + version.getName() + "/test";
					// per tested configuration (TestDirs: <spec>[-<arch>][-debug], with testArchs only theirs): the
					// working and temporary directories of the test JVMs and the results of the run's part
					StringBuilder posix = new StringBuilder("true");
					StringBuilder ps = new StringBuilder("$null");
					for(String testSpec : TestDirs.specs(spec, testArchs)) {
						String configDir = testRoot + "/" + testSpec;
						posix.append("; rm -rf ").append(Ssh.quote(configDir + "/" + TestDirs.WORK)).append(' ').append(Ssh.quote(configDir + "/" + TestDirs.TMP));
						ps.append("; Get-ChildItem -LiteralPath ").append(Ssh.psQuote(configDir)).append(" -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -eq '")
						  .append(TestDirs.WORK).append("' -or $_.Name -eq '").append(TestDirs.TMP).append("' } | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue");
						String resultDir = configDir + "/" + TestDirs.RESULTS;
						posix.append("; ").append(scope.posixClearCommand(resultDir));
						ps.append("; ").append(scope.powerShellClearCommand(resultDir));
					}
					host.run(posix.toString(), ps.toString(), false);
				}
			}
		}
		// 3. the same ant call for this configuration; first ends an ant of an interrupted earlier run for it in this
		// working directory (a broken ssh connection does not end it, it would build and test concurrently)
		host.endProcesses(remoteAnt, "-D" + PlatformSelection.PROPERTY + "=" + spec);
		List<String> command = new ArrayList<>();
		command.add(remoteAnt + (host.isWindowsHost() ? "/bin/ant.bat" : "/bin/ant"));
		command.add("-D" + PlatformSelection.PROPERTY + "=" + spec);
		command.add("-D" + REMOTE_PROPERTY + "=true");
		// the host never builds or runs the generator: it uses the output copied from here
		command.add("-Dskip-generate=true");
		// the test report (TestResults) is generated here from the pulled test results, not on the host
		command.add("-D" + SKIP_REPORT_PROPERTY + "=true");
		// Java, javadocs and Maven artifacts are built here with the native kit (ForeachVersionTask)
		command.add("-D" + SKIP_JAVA_BUILD_PROPERTY + "=true");
		String qtdir = testsOnly ? null : PlatformProperties.lookup(project, "qtdir.", spec, null);
		if(qtdir!=null)
			command.add("-Dqtbase=" + qtdir);
		if(testsOnly) {
			// release tests from the jars of distribute, as on an ssh test host of TestLauncher: no Qt, no compiler
			command.add("-D" + TESTS_FROM_DEPLOYMENT_PROPERTY + "=true");
			command.add("-D" + TestLauncher.REMOTE_TEST_PROPERTY + "=true");
		}
		if(testArchs!=null)
			command.add("-D" + TEST_ARCHS_PROPERTY + "=" + String.join(",", testArchs));
		// the host choices of this build concern this machine's platform.properties, which is not mirrored
		Set<String> skipped = new TreeSet<>(Arrays.asList(PlatformSelection.PROPERTY, "basedir", "qtbase", REMOTE_PROPERTY, LOG_FILENAME_PROPERTY, "skip-generate", SKIP_REPORT_PROPERTY, SKIP_JAVA_BUILD_PROPERTY, TEST_ARCHS_PROPERTY, Clusters.CLUSTER_PROPERTY, PlatformProperties.RESOLVED_HOSTS_PROPERTY));
		// the build host tests further architectures itself (no test.host@<spec>-<arch>), e.g. x64 on an arm64 Mac
		// by Rosetta: a JDK of that architecture there (test.javahome@<spec>-<arch>, an installed one or a provided one)
		if(!testsOnly && testArchs!=null) {
			boolean testRun = false;
			for(String target : remoteTargets)
				testRun |= Targets.isTestTarget(target);
			String hostArch = testRun ? host.jdkTarget(null).arch() : null;
			for(String arch : testArchs) {
				if(hostArch==null || (arch.equals("arm64") ? hostArch.equals("aarch64") : hostArch.equals("x64")))
					continue; // the host's own JDK (java.home.target)
				String property = arch.equals("arm64") ? Constants.JAVA_ARM64_HOME_TARGET : Constants.JAVA_X64_HOME_TARGET;
				command.add("-D" + property + "=" + testJavaHome(project, spec + "-" + arch, host));
				skipped.add(property);
			}
		}
		if(testsOnly) {
			skipped.add(TESTS_FROM_DEPLOYMENT_PROPERTY);
			skipped.add(TestLauncher.REMOTE_TEST_PROPERTY);
		}
		// the host's log is named after this build's log (build_<timestamp>-<key>.log) and copied next to it
		String localLog = project.getProperty(LOG_FILENAME_PROPERTY);
		String remoteLog = (localLog!=null && localLog.endsWith(".log")
				? localLog.substring(0, localLog.length()-4)
				: "build_" + new java.text.SimpleDateFormat("yyyy-MM-dd_HH-mm-ss").format(new java.util.Date())) + "-" + key + ".log";
		command.add("-D" + LOG_FILENAME_PROPERTY + "=" + remoteLog);
		// vulkan.home@<spec>: Vulkan SDK on the host, replaces a local vulkan.home
		String vulkanHome = testsOnly ? null : PlatformProperties.lookup(project, "vulkan.home.", spec, null);
		boolean android = "android".equals(PlatformSelection.group(spec));
		if(vulkanHome!=null) {
			// Android reads it per ABI (ForeachVersionTask), otherwise the headers of the NDK sysroot
			command.add(android ? "-D" + PlatformProperties.key("vulkan.home.", spec) + "=" + vulkanHome : "-Dvulkan.home=" + vulkanHome);
			skipped.add("vulkan.home");
		}
		if(android) {
			// the NDK of this machine is no path on the host: ndk@<spec> is the NDK there, otherwise the host provides
			// the NDK of the Qt kit for its OS (build.xml, -init.configuration: resources/android/<os>/android-ndk-<version>)
			skipped.add("qtjambi.android.ndk");
			skipped.add("ndk");
			String hostNdk = testsOnly ? null : PlatformProperties.lookup(project, "ndk.", spec, null);
			if(hostNdk!=null)
				command.add("-Dqtjambi.android.ndk=" + hostNdk.trim());
		}
		// debuginfo.level[@<spec>] resolved here for the configuration (platform.properties is not mirrored)
		String debugInfoLevel = testsOnly ? null : Constants.debugInfoLevel(project, spec);
		if(debugInfoLevel!=null && !debugInfoLevel.isEmpty()) {
			command.add("-D" + Constants.DEBUGINFO_LEVEL + "=" + debugInfoLevel);
			skipped.add(Constants.DEBUGINFO_LEVEL);
		}
		// test.jobs@<spec> resolved here for the configuration (platform.properties is not mirrored):
		// number of parallel test JVMs on the host, replaces qtjambi.junit.threads
		String testJobs = QtJambiTestTask.testJobs(project, spec);
		if(testJobs!=null) {
			command.add("-D" + QtJambiTestTask.THREADS_PROPERTY + "=" + testJobs);
			skipped.add(QtJambiTestTask.THREADS_PROPERTY);
		}
		// -Dtest resolved here for the configuration (TestSelection; platform.properties is not mirrored)
		{
			String selectedTests = TestSelection.resolve(project, spec);
			skipped.add("test");
			skipped.add("TEST");
			if(selectedTests!=null)
				command.add("-Dtest=" + selectedTests);
		}
		Hashtable<String,Object> userProperties = project.getUserProperties();
		// download URLs of this build.properties (the host's working directory may hold an older one) and
		// the module selection of this machine (platform.properties is not mirrored), so that the host builds
		// the same modules as the copied generator output contains
		for(String name : new String[] {JdkProvider.URL_PROPERTY, JdkProvider.MICROSOFT_URL_PROPERTY, JdkProvider.ZULU_URL_PROPERTY, AndroidSdk.REPOSITORY_PROPERTY, VulkanHeaders.VERSION_PROPERTY,
				VulkanHeaders.URL_PROPERTY, VulkanHeaders.SHA256_PROPERTY, "qtjambi.skipped.modules"}) {
			String value = PlatformProperties.lookup(project, name, null, null);
			if(value!=null && !userProperties.containsKey(name))
				command.add("-D" + name + "=" + value.trim());
		}
		for(Map.Entry<String,Object> entry : new TreeMap<>(userProperties).entrySet()) {
			String name = entry.getKey();
			if(skipped.contains(name) || name.startsWith("test@") || name.startsWith("ant.") || name.startsWith("java.") || name.startsWith("user.") || name.equals("qtjambi.osinfo"))
				continue;
			command.add("-D" + name + "=" + entry.getValue());
		}
		command.addAll(remoteTargets);
		Map<String,String> env = new TreeMap<>();
		String javaHome;
		if(testsOnly) {
			javaHome = testJavaHome(project, key, host);
		}else {
			javaHome = PlatformProperties.lookup(project, "host.javahome.", spec, null);
			if(javaHome!=null) // a missing Temurin JDK (release name or temurin:<n>) is copied into the working directory
				javaHome = JdkProvider.ensure(project, javaHome, host.jdkTarget(spec));
			else
				javaHome = host.javaHomeTarget(null);
		}
		if(javaHome!=null)
			env.put("JAVA_HOME", javaHome);
		env.put("ANT_HOME", remoteAnt);
		BuildException failure = null;
		try {
			// the host's output is labeled [<spec>@<host>] instead of the name of this task
			Task label = new Task() {};
			label.setProject(project);
			label.setOwningTarget(task.getOwningTarget());
			label.setTaskName(key + "@" + host.url().replaceFirst("^ssh:", ""));
			// tests on a Windows host (test host or build host running test targets): the whole ant (and the test JVMs
			// it forks) as one scheduled task in the interactive session of the user (windows, graphics driver; session 0
			// of sshd has no desktop, widgets and Qt Quick windows get no paint events there), unless test.interactive.<key>=false
			boolean runsTests = testsOnly;
			for(String target : remoteTargets)
				runsTests |= Targets.isTestTarget(target);
			String interactive = runsTests ? PlatformProperties.lookup(project, "test.interactive.", key, null) : null;
			List<String> hostCommand = runsTests && host.isWindowsHost() && (interactive==null || !"false".equalsIgnoreCase(interactive.trim()))
					? host.interactiveCommand(base, env, command)
					: host.command(base, env, command);
			Exec.execute(label, hostCommand, null, project, null, null, new TreeMap<>());
		} catch (BuildException e) {
			failure = e;
		}
		// 4. the host's build log (<workdir>/buildlogs, see target -log), also after a failure
		File logDir = new File(base, "buildlogs");
		try {
			host.pullFiltered(project, logDir, Arrays.asList(remoteLog));
			File pulled = new File(logDir, remoteLog);
			if(pulled.isFile())
				project.log("Log of ant on " + host.url() + ": " + pulled);
		} catch (BuildException e) {
			project.log("Unable to copy the log of ant on " + host.url() + ": " + e.getMessage(), Project.MSG_WARN);
		}
		// 5. results, nothing else: native jars, debuginfo jars and test results of the configuration
		// the version directories of the working directory (POSIX shell or PowerShell on a Windows host)
		String versionList = host.run("cd " + Ssh.quote(workdir) + " && ls -d [0-9]*.[0-9]*.[0-9]* 2>/dev/null",
				"Get-ChildItem -LiteralPath " + Ssh.psQuote(workdir) + " -Directory | Where-Object { $_.Name -match '^\\d+\\.\\d+\\.\\d+$' } | ForEach-Object { $_.Name }",
				false);
		boolean fullTestRun = false;
		{
			if(!TestSelection.isPartial(project, spec)) {
				for(String target : remoteTargets)
					fullTestRun |= Targets.isTestTarget(target);
			}
		}
		for(String line : versionList.split("\\r?\\n")) {
			String version = line.trim();
			if(!version.matches("\\d+\\.\\d+\\.\\d+"))
				continue;
			File distribute = new File(base, version + File.separator + "distribute");
			// a test host only tests: the jars it got from here stay as they are
			if(!testsOnly) {
				host.pullFiltered(project, new File(distribute, "native"), Arrays.asList("*-native-" + spec + "-*.jar"));
				// Android: also the ABI independent jars of the native build (QML and plugin modules, *-native-android-common-*
				// with their sources and javadoc jars), needed by the test app and the Maven artifacts built here
				if("android".equals(PlatformSelection.group(spec))) {
					host.pullFiltered(project, new File(distribute, "native"), Arrays.asList("*-native-android-common-*.jar"));
					for(String kind : new String[] {"sources", "javadocs"}) {
						File dir = new File(distribute, kind);
						if(host.hostDirectoryExists(host.toHostPath(dir.getAbsolutePath())))
							host.pullFiltered(project, dir, Arrays.asList("*-native-android-common-*.jar"));
					}
				}
				// pull.debuginfo@<spec>=false: the debuginfo jars stay on the host (large, only needed for publishing
				// or debugging here); the tests of the configuration run on the host anyway
				String pullDebuginfo = PlatformProperties.lookup(project, "pull.debuginfo.", spec, version.substring(0, version.lastIndexOf('.')));
				if(pullDebuginfo==null || !"false".equalsIgnoreCase(pullDebuginfo.trim()))
					host.pullFiltered(project, new File(distribute, "debuginfo"), Arrays.asList("*-debuginfo-" + spec + "-*.jar"));
			}
			File testRoot = new File(base, version + File.separator + "test");
			// the result directories of the configurations tested here (TestDirs: <spec>[-<arch>][-debug]/results;
			// with architectures tested on several hosts only those of this one, the others come from the other host)
			List<File> resultDirs = new ArrayList<>();
			for(String testSpec : TestDirs.specs(spec, testArchs))
				resultDirs.add(new File(new File(testRoot, testSpec), TestDirs.RESULTS));
			// a test run without -Dtest starts with empty result directories on the host: mirror them, otherwise
			// reports of earlier runs stay here (e.g. of test classes the configuration no longer builds).
			// Only the results of the run's part are replaced (TestScope): run keeps those of run.init and vice versa.
			if(fullTestRun) {
				for(File resultDir : resultDirs) {
					if(!resultDir.isDirectory())
						continue;
					if(scope!=TestScope.ALL) {
						scope.clearResults(resultDir);
						continue;
					}
					try {
						deleteRecursively(resultDir);
					} catch (IOException e) {
						project.log("Unable to delete " + resultDir + ": " + e.getMessage(), Project.MSG_WARN);
					}
				}
			}
			// the result directories (TestDirs: <spec>[-<arch>][-debug]/results) and from the working directories next to
			// them the crash logs of the test JVMs (hs_err_pid*.log, replay_pid*.log), if the host has them; not tmp with
			// the extracted deployment (hundreds of MB)
			for(File resultDir : resultDirs) {
				try {
					host.pull(project, resultDir, null);
					host.pullFiltered(project, new File(resultDir.getParentFile(), TestDirs.WORK), TestDirs.CRASH_LOGS);
				} catch (BuildException e) {
					project.log("No results " + resultDir.getParentFile().getName() + " on " + host.url() + ": " + e.getMessage(), Project.MSG_VERBOSE);
				}
			}
		}
		return failure==null ? null : new BuildException("ant on " + host.url() + " failed for " + key + ": " + failure.getMessage(), failure);
	}

	/**
	 * JDK of the tests of an architecture (key &lt;spec&gt;-&lt;arch&gt;) on a host: on its separate test host it
	 * also runs ant, on the build host it is java.&lt;arch&gt;.home.target. test.javahome.&lt;key&gt; or
	 * host.javahome.&lt;key&gt; (a missing Temurin JDK is provided), otherwise the JDK found there if it has the
	 * architecture (an x64 JDK on an arm64 Mac runs by Rosetta and tests x64), an installed JDK of the architecture
	 * (macOS: java_home -a), otherwise the newest JDK up to this JVM's version for it is copied to the host.
	 */
	private static String testJavaHome(Project project, String key, Ssh host) {
		JdkProvider.Target target = host.jdkTarget(key);
		String javaHome = PlatformProperties.lookup(project, "test.javahome.", key, null);
		if(javaHome==null)
			javaHome = PlatformProperties.lookup(project, "host.javahome.", key, null);
		if(javaHome!=null)
			return JdkProvider.ensure(project, javaHome, target);
		javaHome = host.javaHomeTarget(null);
		String arch = javaHome==null ? null : host.javaArch(javaHome);
		boolean arm64 = key.endsWith("arm64");
		if(arch!=null && (arm64 ? (arch.equals("aarch64") || arch.equals("arm64")) : (arch.equals("amd64") || arch.equals("x86_64"))))
			return javaHome;
		// macOS: an installed JDK of the architecture (java_home -a, e.g. an x64 JDK besides the arm64 one)
		if(!host.isWindowsHost()) {
			String[] lines = host.run("/usr/libexec/java_home -a " + (arm64 ? "arm64" : "x86_64") + " 2>/dev/null || true", false).trim().split("\\r?\\n");
			String installed = lines[lines.length-1].trim();
			if(installed.startsWith("/")) {
				String installedArch = host.javaArch(installed);
				if(installedArch!=null && (arm64 ? (installedArch.equals("aarch64") || installedArch.equals("arm64")) : (installedArch.equals("amd64") || installedArch.equals("x86_64"))))
					return installed;
			}
		}
		int maxFeature = TestLauncher.feature(System.getProperty("java.specification.version"), 21);
		int minFeature = TestLauncher.feature(project.getProperty("minimum.java.version"), 8);
		String jdk = JdkProvider.newestJdk(project, maxFeature, minFeature, target);
		if(jdk==null)
			throw new BuildException("JDK " + (javaHome==null ? "(none)" : javaHome + " (" + arch + ")") + " on " + host.url() + " does not fit " + key
					+ " and there is no JDK " + minFeature + " to " + maxFeature + " for " + target.os() + "/" + target.arch() + ": specify test.javahome." + key);
		project.log("JDK " + (javaHome==null ? "(none)" : javaHome + " (" + arch + ")") + " on " + host.url() + " does not fit " + key + ": providing " + jdk
				+ " (specify test.javahome." + key + " to choose one)");
		return JdkProvider.ensure(project, jdk, target);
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
