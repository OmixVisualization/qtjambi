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
import java.io.RandomAccessFile;
import java.nio.channels.FileLock;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Properties;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * Runs java on a cross host (used as test JVM by the generated test launcher):
 * <code>CrossHostLauncher &lt;config.properties&gt; &lt;java arguments&gt;</code>.
 * Local paths in the arguments are converted to the host's paths.
 */
public final class CrossHostLauncher {
	private CrossHostLauncher() {}

	/**
	 * Process builder for an ssh or wsl command: output and errors go to the launcher's, the input is the null
	 * device. Inheriting the console as input would let ssh.exe and wsl.exe switch the console to virtual terminal
	 * input. They restore the previous mode only when they end normally, so parallel or forcibly ended commands
	 * leave the console of the ant build in that mode (arrow keys then print escape sequences like ^[[C).
	 */
	private static ProcessBuilder hostProcess(List<String> command) {
		return new ProcessBuilder(command)
				.redirectInput(ProcessBuilder.Redirect.from(new File(File.separatorChar=='\\' ? "NUL" : "/dev/null")))
				.redirectOutput(ProcessBuilder.Redirect.INHERIT)
				.redirectError(ProcessBuilder.Redirect.INHERIT);
	}

	public static void main(String[] args) throws Exception {
		if(args.length<1) {
			System.err.println("usage: CrossHostLauncher <config.properties> <java arguments>");
			System.exit(2);
		}
		watchStarters();
		File configFile = new File(args[0]);
		Properties config = TestLauncher.load(configFile);
		CrossHost host = CrossHost.parse(config.getProperty("host"));
		if(config.getProperty("windows")!=null)
			Ssh.knownSystem(host.url(), Boolean.parseBoolean(config.getProperty("windows")));
		List<String> javaArgs = Arrays.asList(args).subList(1, args.length);
		if(host instanceof Ssh)
			javaArgs = deploymentArguments(javaArgs, config);
		File versionDir = null;
		File cwd = new File(".").getAbsoluteFile();
		if(config.getProperty("workdir")!=null) {
			File localRoot = new File(config.getProperty("localroot"));
			host.withWorkdir(config.getProperty("workdir"), localRoot);
			versionDir = versionDir(localRoot, javaArgs);
			if(!"false".equals(config.getProperty("sync")))
				pushInputsOnce(host, configFile, config, versionDir, providesDebuginfo(javaArgs));
			if(host instanceof Ssh && versionDir!=null) {
				javaArgs = stageClasspath(host, configFile, versionDir, javaArgs);
				pushArgumentDirectories(host, configFile, config, javaArgs);
			}
			host.mkdirs(cwd);
			if(host instanceof Ssh && versionDir!=null)
				javaArgs = provideDeployment(host, configFile, config, javaArgs, cwd);
		}
		// files of Ant's JUnit runner on an ssh host (on wsl the file system is shared): the properties file to
		// the host, the directories of formatter output and crash file there, the crash file back afterwards;
		// likewise the events file of the JUnit Platform test launcher
		List<String> crashFiles = new ArrayList<>();
		// events file of the JUnit Platform test launcher (qtjambi-test: ForkMain --events <file>): its directory
		// on the host, the file back afterwards
		List<File> eventsFiles = new ArrayList<>();
		if(host instanceof Ssh) {
			for(int i = 0; i + 1 < javaArgs.size(); ++i) {
				if("--events".equals(javaArgs.get(i))) {
					File events = new File(javaArgs.get(i + 1)).getAbsoluteFile();
					host.mkdirs(events.getParentFile());
					eventsFiles.add(events);
				}
			}
			for(String arg : javaArgs) {
				if(arg.startsWith("propsfile=")) {
					File props = new File(arg.substring("propsfile=".length()));
					// writeFile creates the directory, which also receives the crash file (Ant's temporary directory)
					if(props.isFile())
						host.writeFile(host.toHostPath(props.getAbsolutePath()), new String(Files.readAllBytes(props.toPath()), StandardCharsets.ISO_8859_1));
				}else if(arg.startsWith("crashfile=")) {
					crashFiles.add(new File(arg.substring("crashfile=".length())).getAbsolutePath());
				}else if(arg.startsWith("formatter=") && arg.indexOf(',')>0) {
					host.mkdirs(new File(arg.substring(arg.indexOf(',')+1)).getAbsoluteFile().getParentFile());
				}
			}
		}
		List<String> command = new ArrayList<>();
		if(host instanceof Wsl) {
			// WSL collects core dumps of crashing processes (core_pattern |/wsl-capture-crash) in %TEMP%\wsl-crashes,
			// e.g. of a QtWebEngine render process crashed on purpose (256 GB of address space): the crashed process
			// lives until the dump is written and the dumps fill the Windows drive. For a pipe the kernel ignores
			// RLIMIT_CORE 0 but skips the dump with 1, which also suppresses core files otherwise.
			// prlimit instead of a shell: Wsl.command converts ';' of the arguments into ':'.
			command.add("prlimit");
			command.add("--core=1");
		}
		command.add(config.getProperty("javahome") + "/bin/java");
		command.addAll(javaArgs);
		// Windows ssh host: the test JVM in the interactive session of the user (windows, graphics driver), unless
		// test.interactive@<spec>=false; session 0 of the ssh service has no desktop
		boolean interactive = host instanceof Ssh && Boolean.parseBoolean(config.getProperty("windows")) && !"false".equalsIgnoreCase(config.getProperty("interactive"));
		String taskId = interactive ? Ssh.newTaskId() : null;
		// interactive: marker file the command creates on the host first; missing after STARTUP_SECONDS means
		// the ssh connection hangs before the command ran
		String startedFile = interactive ? ((Ssh)host).taskStartedFile(taskId) : null;
		List<String> hostCommand = interactive
				? ((Ssh)host).interactiveCommand(cwd, TestLauncher.environment(config), command, taskId)
				: host.command(cwd, TestLauncher.environment(config), command);
		// exit code 255: ssh could not connect (e.g. sshd refuses parallel connections beyond MaxStartups): retried
		int exitCode = 255;
		for(int attempt=1; attempt<=5 && exitCode==255; ++attempt) {
			if(attempt>1) {
				System.err.println("[test] connection to " + host.url() + " failed, attempt " + attempt + " of 5");
				Thread.sleep(2000L * attempt);
			}
			Process process = hostProcess(hostCommand).start();
			running = process;
			if(startedFile!=null && !process.waitFor(STARTUP_SECONDS, java.util.concurrent.TimeUnit.SECONDS) && !hasStarted((Ssh)host, startedFile)) {
				System.err.println("[test] the command did not start on " + host.url() + " within " + STARTUP_SECONDS + " seconds (hanging ssh connection): ending it");
				process.destroyForcibly();
				process.waitFor();
				exitCode = 255;
				continue;
			}
			exitCode = process.waitFor();
		}
		// the crash file tells Ant whether the runner terminated successfully ("crashed" otherwise)
		for(String crashFile : crashFiles) {
			String content = ((Ssh)host).readFile(host.toHostPath(crashFile));
			if(content!=null)
				Files.write(new File(crashFile).toPath(), content.trim().getBytes(StandardCharsets.UTF_8));
		}
		if(host instanceof Ssh) {
			// only this test's reports (formatter files): many launchers run in parallel, pulling the whole
			// results directory each would collide on the same files
			for(String arg : javaArgs) {
				if(arg.startsWith("formatter=") && arg.indexOf(',')>0) {
					File report = new File(arg.substring(arg.indexOf(',')+1)).getAbsoluteFile();
					((Ssh)host).pullFiltered(null, report.getParentFile(), Arrays.asList(report.getName()));
				}
			}
			for(File events : eventsFiles)
				((Ssh)host).pullFiltered(null, events.getParentFile(), Arrays.asList(events.getName()));
			// crash logs of the test JVM in its working directory (hs_err_pid*.log); only after a failed run
			if(exitCode!=0 && exitCode!=1)
				((Ssh)host).pullFiltered(null, cwd, TestDirs.CRASH_LOGS);
		}else if(versionDir!=null) {
			// test results back: the result directories of the test configurations (TestDirs:
			// <spec>[-<arch>][-debug]/results, with the events files of the JUnit Platform test launcher) and their
			// working directories (crash logs hs_err_pid*.log of the test JVMs), not tmp (the extracted deployment)
			String spec = config.getProperty("spec");
			File testRoot = new File(versionDir, "test");
			for(String testSpec : TestDirs.specs(spec, null)) {
				try {
					host.pull(null, new File(new File(testRoot, testSpec), TestDirs.RESULTS), null);
					host.pull(null, new File(new File(testRoot, testSpec), TestDirs.WORK), null);
				} catch (RuntimeException e) {
					// this test configuration did not run on the host
				}
			}
		}
		System.exit(exitCode);
	}

	/**
	 * On an ssh host the tests run from the deployment: Qt and QtJambi come from the native jars of distribute
	 * (extracted by QtJambi), so the host needs neither Qt nor a compiler. Removed are the arguments pointing to
	 * this machine's Qt and build tree (library path override, plugin and QML paths of the build tree, no
	 * deployment spec). With test.qtdir@&lt;spec&gt; Qt comes from that installation on the host instead.
	 */
	private static List<String> deploymentArguments(List<String> javaArgs, Properties config) {
		// the initialization tests (own java.io.tmpdir .../initialization) extract everything from the jars themselves:
		// their empty io.qt.library-path-override stays, no Qt of test.qtdir
		for(String arg : javaArgs) {
			if(arg.startsWith("-Djava.io.tmpdir=") && arg.replace('\\', '/').endsWith("/initialization"))
				return javaArgs;
		}
		List<String> result = new ArrayList<>();
		for(String arg : javaArgs) {
			// (io.qt.pluginpath and io.qt.qml-imports stay: the test plugins and QML modules of the build tree are
			// copied to the host, see pushArgumentDirectories)
			if(arg.startsWith("-Dio.qt.library-path-override=")
					|| arg.startsWith("-Dio.qt.no-deployment-spec="))
				continue;
			result.add(arg);
		}
		String qtRoot = config.getProperty("qtdir");
		if(qtRoot!=null) {
			String qtVersion = System.getenv("QT_VERSION");
			String qtdir = qtVersion==null || qtVersion.isEmpty() ? qtRoot : qtRoot + "/" + qtVersion + "/" + config.getProperty("kit");
			boolean windows = Boolean.parseBoolean(config.getProperty("windows"));
			result.add(0, "-Dio.qt.library-path-override=" + qtdir + (windows ? "/bin" : "/lib"));
		}
		return result;
	}

	/**
	 * Class path files that are not mirrored to an ssh host (the JUnit Platform, the test launcher, sqlite-jdbc, ...:
	 * everything outside &lt;version&gt;/distribute) are
	 * copied to &lt;version&gt;/test/classpath, which is mirrored, and the arguments point there. Copied and
	 * transferred only if the set of files changed (under the lock of the inputs, by one launcher).
	 */
	private static List<String> stageClasspath(CrossHost host, File configFile, File versionDir, List<String> javaArgs) throws Exception {
		File staging = new File(versionDir, "test" + File.separator + "classpath");
		java.nio.file.Path distribute = new File(versionDir, "distribute").toPath().toAbsolutePath().normalize();
		java.util.Map<File,File> staged = new java.util.LinkedHashMap<>();
		java.util.function.Function<String,String> mapPath = path->{
			File file = new File(path);
			java.nio.file.Path normalized = file.toPath().toAbsolutePath().normalize();
			if(!file.isFile() || normalized.startsWith(distribute))
				return path;
			File target = staged.computeIfAbsent(file, f->new File(staging, (f.getAbsoluteFile().getParentFile()!=null ? f.getAbsoluteFile().getParentFile().getName() + "-" : "") + f.getName()));
			return target.getAbsolutePath();
		};
		List<String> result = new ArrayList<>();
		for(int i=0; i<javaArgs.size(); ++i) {
			String arg = javaArgs.get(i);
			if((arg.equals("-classpath") || arg.equals("-cp")) && i+1<javaArgs.size()) {
				result.add(arg);
				StringBuilder classpath = new StringBuilder();
				for(String element : javaArgs.get(++i).split(Pattern.quote(File.pathSeparator))) {
					if(classpath.length()>0)
						classpath.append(File.pathSeparator);
					classpath.append(element.isEmpty() ? element : mapPath.apply(element));
				}
				result.add(classpath.toString());
			}else if(arg.startsWith("-Dqtjambi.deployer.test.jdbc=")) {
				result.add("-Dqtjambi.deployer.test.jdbc=" + mapPath.apply(arg.substring(arg.indexOf('=')+1)));
			}else {
				result.add(arg);
			}
		}
		if(staged.isEmpty())
			return result;
		// per ant run (session), like the inputs: the host's working directory may have been emptied meanwhile
		StringBuilder signature = new StringBuilder(TestLauncher.load(configFile).getProperty("session", "")).append('\n');
		for(java.util.Map.Entry<File,File> entry : staged.entrySet())
			signature.append(entry.getValue().getName()).append('|').append(entry.getKey().length()).append('|').append(entry.getKey().lastModified()).append('\n');
		File stamp = new File(configFile.getParentFile(), configFile.getName() + ".classpath");
		try(RandomAccessFile raf = new RandomAccessFile(new File(configFile.getParentFile(), configFile.getName() + ".lock"), "rw");
				FileLock lock = raf.getChannel().lock()){
			if(stamp.isFile() && signature.toString().equals(new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.UTF_8)))
				return result;
			staging.mkdirs();
			for(java.util.Map.Entry<File,File> entry : staged.entrySet())
				Files.copy(entry.getKey().toPath(), entry.getValue().toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING, java.nio.file.StandardCopyOption.COPY_ATTRIBUTES);
			System.out.println("[test] synchronizing the test class path to " + host.url());
			host.push(null, staging, null);
			Files.write(stamp.toPath(), signature.toString().getBytes(StandardCharsets.UTF_8));
		}
		return result;
	}

	/**
	 * Release tests from the deployment as in src/java/autotests/build.xml without Qt: io.qt.internal.LibraryExtractor
	 * extracts all deployments of the class path (QtJambi, its modules, Qt, the native test library) on the host
	 * into &lt;Ant's temporary directory&gt;/QtJambi, once per ant run and test kind (by one launcher, under the lock),
	 * and the tests use it (io.qt.deploymentdir, kept). Not for the initialization tests (own java.io.tmpdir
	 * .../initialization): they check exactly this extraction themselves.
	 */
	private static List<String> provideDeployment(CrossHost host, File configFile, Properties config, List<String> javaArgs, File cwd) throws Exception {
		String classpath = null;
		File tmpDir = null;
		for(int i=0; i<javaArgs.size(); ++i) {
			String arg = javaArgs.get(i);
			if((arg.equals("-classpath") || arg.equals("-cp")) && i+1<javaArgs.size())
				classpath = javaArgs.get(i+1);
			else if(arg.startsWith("propsfile="))
				tmpDir = new File(arg.substring("propsfile=".length())).getAbsoluteFile().getParentFile();
			else if(arg.startsWith("-Djava.io.tmpdir=") && arg.replace('\\', '/').endsWith("/initialization"))
				return javaArgs;
		}
		if(classpath==null || tmpDir==null)
			return javaArgs;
		File deploymentDir = new File(tmpDir, "QtJambi");
		String session = config.getProperty("session", "");
		// with debuginfo a separate extraction: a deployment without the debug info does not serve such a test JVM
		File stamp = new File(configFile.getParentFile(), configFile.getName() + ".deployment-" + tmpDir.getName() + (providesDebuginfo(javaArgs) ? "-debuginfo" : ""));
		try(RandomAccessFile raf = new RandomAccessFile(new File(configFile.getParentFile(), configFile.getName() + ".lock"), "rw");
				FileLock lock = raf.getChannel().lock()){
			if(!stamp.isFile() || !session.equals(new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.UTF_8).trim())) {
				System.out.println("[test] extracting the deployments on " + host.url());
				List<String> command = new ArrayList<>();
				command.add(config.getProperty("javahome") + "/bin/java");
				for(String arg : javaArgs) {
					if(arg.startsWith("-Dio.qt.library-path-override=") || arg.startsWith("-Dqtjambi.osname=") || arg.startsWith("--enable-native-access")
							|| arg.startsWith(PROVIDE_DEBUGINFO + "="))
						command.add(arg);
				}
				command.add("-Dio.qt.deploymentdir=" + deploymentDir.getAbsolutePath());
				command.add("-classpath");
				command.add(classpath);
				command.add("io.qt.internal.LibraryExtractor");
				int exit = hostProcess(host.command(cwd, TestLauncher.environment(config), command)).start().waitFor();
				if(exit!=0)
					System.err.println("[test] extracting the deployments on " + host.url() + " failed (exit code " + exit + ")");
				else
					Files.write(stamp.toPath(), session.getBytes(StandardCharsets.UTF_8));
			}
		}
		List<String> result = new ArrayList<>();
		for(String arg : javaArgs) {
			if(!arg.startsWith("-Dio.qt.deploymentdir=") && !arg.startsWith("-Dio.qt.keep-temp-deployment="))
				result.add(arg);
		}
		result.add(0, "-Dio.qt.keep-temp-deployment=true");
		result.add(0, "-Dio.qt.deploymentdir=" + deploymentDir.getAbsolutePath());
		return result;
	}

	/**
	 * The test plugins and QML modules of the build tree (directories of io.qt.pluginpath and io.qt.qml-imports,
	 * e.g. build/&lt;spec&gt;/release/plugins and qml) to the host, once per ant run (under the lock): the tests load
	 * them from there (QtJambi itself comes from the deployment).
	 */
	private static void pushArgumentDirectories(CrossHost host, File configFile, Properties config, List<String> javaArgs) throws Exception {
		java.util.Set<File> dirs = new java.util.LinkedHashSet<>();
		for(String arg : javaArgs) {
			if(arg.startsWith("-Dio.qt.pluginpath=") || arg.startsWith("-Dio.qt.qml-imports=")) {
				for(String path : arg.substring(arg.indexOf('=')+1).split(Pattern.quote(File.pathSeparator))) {
					File dir = new File(path);
					if(!path.isEmpty() && dir.isDirectory())
						dirs.add(dir.getAbsoluteFile());
				}
			}
		}
		if(dirs.isEmpty())
			return;
		StringBuilder signature = new StringBuilder(config.getProperty("session", "")).append('\n');
		for(File dir : dirs)
			signature.append(dir.getPath()).append('\n');
		File stamp = new File(configFile.getParentFile(), configFile.getName() + ".directories");
		try(RandomAccessFile raf = new RandomAccessFile(new File(configFile.getParentFile(), configFile.getName() + ".lock"), "rw");
				FileLock lock = raf.getChannel().lock()){
			if(stamp.isFile() && signature.toString().equals(new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.UTF_8)))
				return;
			for(File dir : dirs) {
				System.out.println("[test] synchronizing " + dir + " to " + host.url());
				host.push(null, dir, null);
			}
			Files.write(stamp.toPath(), signature.toString().getBytes(StandardCharsets.UTF_8));
		}
	}

	/** The ssh (or wsl) process of the test run, ended with this launcher. */
	private static volatile Process running;

	/**
	 * Seconds after which an interactive command on a Windows ssh host must have created its marker file. The
	 * client's ConnectTimeout does not cover every hang before the session (e.g. a stalled key exchange), and
	 * ServerAliveInterval only watches established sessions; such a connection would wait forever.
	 */
	private static final int STARTUP_SECONDS = 120;

	/** Whether the marker file exists on the host; true if that cannot be determined (the command is not ended then). */
	private static boolean hasStarted(Ssh host, String startedFile) {
		try {
			// an explicit answer: output without it (e.g. the check's own connection failed) means unknown
			String text = host.run("[ -f " + Ssh.quote(startedFile) + " ] && echo '<<yes' || echo '<<no'",
					"if(Test-Path -LiteralPath " + Ssh.psQuote(startedFile) + "){ '<<yes' } else { '<<no' }", false);
			return !text.contains("<<no") || text.contains("<<yes");
		} catch (RuntimeException e) {
			System.err.println("[test] cannot check the start of the command on " + host.url() + ": " + e.getMessage());
			return true;
		}
	}

	/**
	 * Ends this launcher (and its ssh process) as soon as one of the processes that started it is gone: the shell
	 * of the launcher script and the test runner of ant above it. Windows does not end child processes with an
	 * interrupted ant, so the launchers would otherwise keep waiting for the input lock and then still synchronize
	 * and test, mixing old and new runs.
	 */
	private static void watchStarters() {
		try {
			ProcessHandle handle = ProcessHandle.current();
			for(int i=0; i<2; ++i) {
				ProcessHandle parent = handle.parent().orElse(null);
				if(parent==null)
					break;
				parent.onExit().thenRun(()->{
					System.err.println("[test] the test run that started this launcher is gone: ending");
					Process process = running;
					if(process!=null)
						process.destroyForcibly();
					Runtime.getRuntime().halt(130);
				});
				handle = parent;
			}
		} catch (RuntimeException e) {
			// no process handles: not watched
		}
	}

	/** The build version directory (&lt;root&gt;/&lt;x.y.z&gt;) referenced by the java arguments (class path etc.). */
	private static File versionDir(File localRoot, List<String> javaArgs) {
		Pattern pattern = Pattern.compile("(?i)" + Pattern.quote(localRoot.getAbsolutePath().replace('\\', '/')) + "/(\\d+\\.\\d+\\.\\d+)/");
		for(String arg : javaArgs) {
			Matcher matcher = pattern.matcher(arg.replace('\\', '/'));
			if(matcher.find())
				return new File(localRoot, matcher.group(1));
		}
		return null;
	}

	/** System property of the test JVM that makes QtJambi extract the debuginfo jars along with the native jars. */
	private static final String PROVIDE_DEBUGINFO = "-Dio.qt.provide-debuginfo";

	/** Whether the test JVM gets io.qt.provide-debuginfo=true (Boolean.getBoolean semantics). */
	private static boolean providesDebuginfo(List<String> javaArgs) {
		boolean result = false;
		for(String arg : javaArgs) {
			if(arg.startsWith(PROVIDE_DEBUGINFO + "="))
				result = "true".equalsIgnoreCase(arg.substring(PROVIDE_DEBUGINFO.length()+1).trim()); // the last one wins
		}
		return result;
	}

	/**
	 * Mirrors the test inputs into the host's working directory once per ant run (session):
	 * the jars of &lt;version&gt;/distribute for this configuration. The debuginfo jars only if the test JVM extracts
	 * them (io.qt.provide-debuginfo=true); a later test JVM of the session that needs them pushes again.
	 */
	private static void pushInputsOnce(CrossHost host, File configFile, Properties config, File versionDir, boolean debuginfo) throws Exception {
		if(versionDir==null)
			return;
		File stamp = new File(configFile.getParentFile(), configFile.getName() + ".pushed");
		String session = config.getProperty("session", "");
		String withDebuginfo = session + "\ndebuginfo";
		try(RandomAccessFile raf = new RandomAccessFile(new File(configFile.getParentFile(), configFile.getName() + ".lock"), "rw");
				FileLock lock = raf.getChannel().lock()){
			String pushed = stamp.isFile() ? new String(Files.readAllBytes(stamp.toPath()), StandardCharsets.UTF_8).trim() : "";
			// a push with debuginfo serves both kinds of test JVMs
			if(pushed.equals(withDebuginfo) || (!debuginfo && pushed.equals(session)))
				return;
			// first push of this ant run: no test JVM of this run is running yet (they start after the push), so Java
			// processes from the working directory are left over from earlier runs (not for the debuginfo re-push)
			if(host instanceof Ssh && !pushed.equals(session)) {
				String report = ((Ssh)host).stopStaleJavaProcesses();
				if(report!=null)
					System.out.println("[test] " + report);
			}
			List<String> excludes = new ArrayList<>(Arrays.asList("javadocs/", "sources/"));
			if(!debuginfo)
				excludes.add("debuginfo/");
			String spec = config.getProperty("spec");
			for(String other : PlatformSelection.SPECS.keySet()) {
				if(!other.equals(spec))
					excludes.add("*-" + other + "-*");
			}
			System.out.println("[test] synchronizing test inputs to " + host.url());
			// only the jars: build/common (java, java-src) is an intermediate state of the Java build, the tests use the jars
			host.push(null, new File(versionDir, "distribute"), excludes);
			Files.write(stamp.toPath(), (debuginfo ? withDebuginfo : session).getBytes(StandardCharsets.UTF_8));
		}
	}
}
