package io.qt.tools.ant;

import java.io.File;
import java.io.FileNotFoundException;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.HashMap;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.Set;
import java.util.TreeSet;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.taskdefs.CallTarget;
import org.apache.tools.ant.taskdefs.Property;

import io.qt.tools.ant.FindCompiler.Compiler;
import io.qt.tools.ant.OSInfo.Architecture;

public class ForeachVersionTask extends Task {

	@Override
	public void execute() throws BuildException {
		if(!debugBuild && !debugBuildRequested()) {
			executeVersions();
			return;
		}
		// debug="true" (native.all, run.debug, run.all): configurations with release and debug Qt (Windows/MSVC) build
		// debug_and_release. A user property, so that antcall, clusters and ssh hosts get it; only for this call,
		// the other targets of the command line (e.g. ant native.debug all) build release.
		// debug="only" (native.debug): debug alone, configurations without debug build (all but Windows/MSVC) are skipped
		String previous = getProject().getUserProperty(Constants.QTJAMBI_DEBUG_BUILD);
		getProject().setUserProperty(Constants.QTJAMBI_DEBUG_BUILD, debugOnly ? Constants.QTJAMBI_DEBUG_BUILD_ONLY : "true");
		try {
			executeVersions();
		}finally {
			getProject().setUserProperty(Constants.QTJAMBI_DEBUG_BUILD, previous==null ? "false" : previous);
		}
	}

	private void executeVersions() throws BuildException {
		// working directories on hosts with workdir.cleanup=true are deleted when this ant run finishes
		CrossHost.cleanupAfterRun(getProject());
		// release builds (maven*) relink against changed shared libraries (CMAKE_LINK_DEPENDS_NO_SHARED=OFF);
		// a user property, passed on to clusters and ssh hosts
		CMakeTask.markReleaseBuild(getProject());
		// configurations not buildable here with an ssh host (e.g. macos on Windows): ant on that host
		OSInfo hostInfo = new OSInfo();
		PlatformSelection selection = PlatformSelection.parse(PlatformSelection.value(getProject()));
		// macos built here (on a Mac) with tests of some of its architectures only (-Dplatform=macos-x64): the test
		// targets of src/java/autotests/build.xml read the selection from qtjambi.test.archs (a user property, so
		// that antcall passes it on; RemoteAnt passes its own value to the hosts)
		if(selection!=null && getProject().getUserProperty(RemoteAnt.TEST_ARCHS_PROPERTY)==null) {
			for(Map.Entry<String,List<String>> entry : PlatformSelection.TEST_ARCHS.entrySet()) {
				List<String> archs = selection.testArchs(entry.getKey(), hostInfo.os()==OSInfo.OperationSystem.MacOS);
				if(archs!=null && selection.matches(entry.getKey(), hostInfo.os()==OSInfo.OperationSystem.MacOS) && archs.size()<entry.getValue().size())
					getProject().setUserProperty(RemoteAnt.TEST_ARCHS_PROPERTY, archs.isEmpty() ? "none" : String.join(",", archs));
			}
		}
		// clusters (cluster(<name>)): one ant process per cluster, running in parallel
		if(executeClustered(selection))
			return;
		Map<String,Ssh> remoteSpecs = RemoteAnt.remoteSpecs(getProject(), selection, hostInfo);
		// test runs of configurations with an ssh test host: ant on that host tests them (RemoteAnt.runTests)
		Map<String,Ssh> testHosts = testsOnlyRun() ? RemoteAnt.testHostSpecs(getProject(), selection, remoteSpecs.keySet()) : java.util.Collections.emptyMap();
		if(remoteSpecs.isEmpty() && testHosts.isEmpty()) {
			executeLocal();
			return;
		}
		// with ssh hosts each target of the command line (e.g. ant all run) is a phase over all configurations:
		// first all for every configuration, then run for every configuration; the hosts get only the phase's target.
		// The test report is made once at the end of the last test phase instead of after each configuration.
		String phase = commandLinePhase();
		boolean deferReport = phase!=null && Targets.isTestTarget(phase) && !Project.toBoolean(getProject().getProperty(RemoteAnt.SKIP_REPORT_PROPERTY));
		if(deferReport)
			getProject().setUserProperty(RemoteAnt.SKIP_REPORT_PROPERTY, "true");
		try {
			executePhase(selection, remoteSpecs, testHosts, hostInfo, phase);
		}finally {
			if(deferReport)
				getProject().setUserProperty(RemoteAnt.SKIP_REPORT_PROPERTY, "false");
		}
		if(deferReport && phase.equals(lastTestPhase()))
			report();
	}

	/** The target of the command line this call belongs to, null if it is none of them (e.g. called by antcall). */
	private String commandLinePhase() {
		String phase = getOwningTarget()==null ? null : getOwningTarget().getName();
		return phase!=null && invokedTargets().contains(phase) ? phase : null;
	}

	/** The targets of the command line (ant all run: all, run). */
	private List<String> invokedTargets() {
		String invoked = getProject().getProperty("ant.project.invoked-targets");
		List<String> result = new ArrayList<>();
		if(invoked!=null && !invoked.trim().isEmpty())
			result.addAll(Arrays.asList(invoked.trim().split("\\s*,\\s*")));
		return result;
	}

	/** The last test run target of the command line, null if there is none or the report target follows it. */
	private String lastTestPhase() {
		String last = null;
		for(String target : invokedTargets()) {
			if(Targets.isTestTarget(target))
				last = target;
			else if(target.equals(Targets.REPORT) && last!=null)
				last = null; // reported by the target report itself
		}
		return last;
	}

	/** The test report of all configurations (target report, see build.xml). */
	private void report() {
		try {
			CallTarget report = (CallTarget) getProject().createTask("antcall");
			report.setOwningTarget(getOwningTarget());
			report.bindToOwner(this);
			report.init();
			report.setTarget(Targets.REPORT);
			report.execute();
		} catch (BuildException e) {
			getProject().log(this, "Unable to generate the test report: " + e.getMessage(), org.apache.tools.ant.Project.MSG_WARN);
		}
	}

	private void executePhase(PlatformSelection selection, Map<String,Ssh> remoteSpecs, Map<String,Ssh> testHosts, OSInfo hostInfo, String phase) {
		// the generator always runs here with the native kit, never on an ssh host: generating targets
		// (generate, generate.all, all, ...) generate here; the host gets the output and builds with skip-generate
		List<String> generation = Targets.generationTargets(targets);
		// only pure generator targets: -all contributes its generator part -generate.all to generation,
		// but builds as well, so comparing the sizes is not enough
		boolean onlyGeneration = !generation.isEmpty() && generation.equals(targets);
		if(!generation.isEmpty() && !RemoteAnt.hasLocalWork(getProject(), selection, remoteSpecs.keySet(), hostInfo))
			runNatively(generation, "Generating", "skip-generate");
		// Java, javadocs and Maven artifacts likewise run here only, never on an ssh host (it builds with
		// skip-java-build): the jars before the first host (which gets them), javadocs and Maven after the last one
		// (the Maven bundles contain the native jars copied back from the hosts)
		List<String> javaBuild = Targets.javaBuildTargets(targets);
		List<String> javaPost = Targets.javaPostTargets(targets);
		boolean javaBuilt = false; // by a local run of this call (its first configuration builds Java)
		boolean remoteLast = false; // the last configuration of this call was built on a host
		// in the order of -Dplatform: consecutive local configurations in one local run, remote ones in between
		Set<String> handled = new HashSet<>();
		List<String> localTokens = new ArrayList<>();
		for(String token : selection.tokens()) {
			for(String spec : PlatformSelection.specsOf(token)) {
				// no-<name> tokens: excluded configurations (native: decided by the local run)
				if(!spec.equals("native") && selection.isExcluded(spec, false))
					continue;
				if(!handled.add(spec))
					continue;
				Ssh testHost = testHosts.get(spec);
				if(testHost!=null) {
					// tests only, by ant on the ssh test host; the local configurations before it run first
					if(executeLocal(localTokens, selection, hostInfo))
						remoteLast = false;
					runRemoteTests(spec, testHost, phase);
					continue;
				}
				Ssh host = remoteSpecs.get(spec);
				// Android built on an ssh host (host@android-*) is tested here: AndroidTestTask builds the test app from
				// the native jars copied back and tests here or on test.host@<spec> (the build host needs no Android SDK)
				if(host!=null && testsOnlyRun() && RemoteAnt.isTestedHere(spec))
					host = null;
				if(host==null) {
					localTokens.add(spec);
				}else {
					if(executeLocal(localTokens, selection, hostInfo)) {
						javaBuilt = true;
						remoteLast = false;
					}
					if(!onlyGeneration) { // generation only: nothing to do on the host
						if(!javaBuild.isEmpty() && !javaBuilt) {
							runNatively(javaBuild, "Building Java", RemoteAnt.SKIP_JAVA_BUILD_PROPERTY);
							javaBuilt = true;
						}
						runRemote(spec, host, phase, selection.testArchs(spec, false));
						remoteLast = true;
					}
				}
			}
		}
		if(executeLocal(localTokens, selection, hostInfo))
			remoteLast = false;
		// a cluster process leaves them to the calling process, which runs them after all clusters
		if(remoteLast && !javaPost.isEmpty() && getProject().getProperty(Clusters.CLUSTER_PROPERTY)==null)
			runNatively(javaPost, "Javadocs and Maven artifacts", null);
	}

	/** Reference: the command line targets already run by the clusters (ant all run: run together with all). */
	private static final String CLUSTERED_PHASES_REFERENCE = "qtjambi.clusters.done";

	/**
	 * With two or more clusters among the selected configurations (see {@link Clusters}): this phase and the test
	 * phases following it on the command line (ant all run: all and run) by one ant process per cluster, the
	 * clusters in parallel, the phases of a cluster one after another. Generating and the Java build run here
	 * before (the clusters get skip-generate and skip-java-build, as an ssh host), javadocs, Maven artifacts and the
	 * test report after all clusters. Each cluster logs to build_&lt;timestamp&gt;-&lt;cluster&gt;.log, its output is
	 * also shown here labeled [cluster:&lt;name&gt;].
	 * @return whether the phase was run (or had been run) by the clusters
	 */
	@SuppressWarnings("unchecked")
	private boolean executeClustered(PlatformSelection selection) {
		Project project = getProject();
		if(selection==null || project.getProperty(RemoteAnt.REMOTE_PROPERTY)!=null || project.getProperty(Clusters.CLUSTER_PROPERTY)!=null)
			return false;
		String phase = commandLinePhase();
		if(phase==null)
			return false;
		Set<String> clustered = (Set<String>)project.getReference(CLUSTERED_PHASES_REFERENCE);
		if(clustered!=null && clustered.contains(phase))
			return true;
		List<String> generation = Targets.generationTargets(targets);
		if(!generation.isEmpty() && generation.equals(targets))
			return false; // generating only: runs here anyway
		boolean testsOnly = Targets.isTestTarget(phase);
		Map<String,List<String>> clusters = Clusters.assign(project, selection, testsOnly);
		if(clusters.size()<2)
			return false;
		// the test targets following on the command line run with this phase in the same cluster process, if the
		// test clusters (test.cluster(*)) assign the configurations the same way as the build clusters
		List<String> invoked = invokedTargets();
		List<String> phases = new ArrayList<>();
		phases.add(phase);
		boolean sameTestClusters = testsOnly || clusters.equals(Clusters.assign(project, selection, true));
		for(int i=invoked.indexOf(phase)+1; sameTestClusters && i<invoked.size() && Targets.isTestTarget(invoked.get(i)); ++i)
			phases.add(invoked.get(i));
		String antHome = project.getProperty("ant.home");
		String buildFile = project.getProperty("ant.file");
		if(antHome==null || buildFile==null || !new File(antHome, "lib/ant-launcher.jar").isFile()) {
			project.log(this, "Clusters not run in parallel: ant.home/lib/ant-launcher.jar or ant.file unknown", Project.MSG_WARN);
			return false;
		}
		if(clustered==null) {
			clustered = new HashSet<>();
			project.addReference(CLUSTERED_PHASES_REFERENCE, clustered);
		}
		clustered.addAll(phases);
		for(Map.Entry<String,List<String>> cluster : clusters.entrySet())
			project.log(this, "Cluster " + cluster.getKey() + ": " + String.join(", ", cluster.getValue()), Project.MSG_INFO);
		// 1. here once, before the clusters: generator and Java (jars of libraries, plugins and tests)
		List<String> javaBuild = Targets.javaBuildTargets(targets);
		if(!generation.isEmpty())
			runNatively(generation, "Generating", "skip-generate");
		if(!javaBuild.isEmpty())
			runNatively(javaBuild, "Building Java", RemoteAnt.SKIP_JAVA_BUILD_PROPERTY);
		// 2. the clusters in parallel, their phases one after another (a failed phase ends its cluster)
		String log = project.getProperty(RemoteAnt.LOG_FILENAME_PROPERTY);
		String logBase = log!=null && log.endsWith(".log") ? log.substring(0, log.length()-4)
				: "build_" + new java.text.SimpleDateFormat("yyyy-MM-dd_HH-mm-ss").format(new java.util.Date());
		Map<String,String> failures = new java.util.concurrent.ConcurrentSkipListMap<>();
		List<Thread> threads = new ArrayList<>();
		for(Map.Entry<String,List<String>> cluster : clusters.entrySet()) {
			String name = cluster.getKey();
			List<String> tokens = new ArrayList<>(cluster.getValue());
			tokens.addAll(selection.excludeTokens());
			Task label = new Task() {};
			label.setProject(project);
			label.setOwningTarget(getOwningTarget());
			label.setTaskName("cluster:" + name);
			Thread thread = new Thread(()->{
				for(int i=0; i<phases.size(); ++i) {
					// skip-generate and skip-java-build for the phase whose generator and Java ran here
					List<String> command = clusterCommand(antHome, buildFile, String.join(",", tokens), name, logBase + "-" + name + (i==0 ? "" : "-" + phases.get(i)) + ".log",
							i==0 && !generation.isEmpty(), i==0 && !javaBuild.isEmpty(), phases.get(i));
					try {
						Exec.execute(label, command, project.getBaseDir(), project, null, null, new java.util.TreeMap<>());
					} catch (BuildException e) {
						failures.put(name, phases.get(i) + ": " + e.getMessage());
						break;
					}
				}
			}, "cluster-" + name);
			threads.add(thread);
			thread.start();
		}
		for(Thread thread : threads) {
			try {
				thread.join();
			} catch (InterruptedException e) {
				Thread.currentThread().interrupt();
				throw new BuildException("Interrupted while waiting for the clusters", e);
			}
		}
		// 3. here after all clusters: the test report, javadocs and Maven artifacts (these not after a failure)
		String lastTestPhase = lastTestPhase();
		if(lastTestPhase!=null && phases.contains(lastTestPhase) && !Project.toBoolean(project.getProperty(RemoteAnt.SKIP_REPORT_PROPERTY)))
			report();
		if(!failures.isEmpty()) {
			StringBuilder message = new StringBuilder("Failed clusters:");
			for(Map.Entry<String,String> failure : failures.entrySet())
				message.append("\n  ").append(failure.getKey()).append(" (").append(failure.getValue()).append(")");
			throw new BuildException(message.toString());
		}
		List<String> javaPost = Targets.javaPostTargets(targets);
		if(!javaPost.isEmpty())
			runNatively(javaPost, "Javadocs and Maven artifacts", null);
		return true;
	}

	/** The ant call of a cluster: this JVM's java and options, the user properties of this build. */
	private List<String> clusterCommand(String antHome, String buildFile, String target, String cluster, String logFile,
			boolean skipGenerate, boolean skipJavaBuild, String phase) {
		Project project = getProject();
		List<String> command = new ArrayList<>();
		command.add(new File(new File(System.getProperty("java.home"), "bin"), "java").getPath());
		command.addAll(java.lang.management.ManagementFactory.getRuntimeMXBean().getInputArguments());
		command.add("-classpath");
		command.add(new File(antHome, "lib/ant-launcher.jar").getPath());
		command.add("org.apache.tools.ant.launch.Launcher");
		command.add("-buildfile");
		command.add(buildFile);
		Set<String> skipped = new java.util.TreeSet<>(Arrays.asList(PlatformSelection.PROPERTY, "basedir", "qtjambi.osinfo", RemoteAnt.LOG_FILENAME_PROPERTY,
				RemoteAnt.SKIP_REPORT_PROPERTY, RemoteAnt.TEST_ARCHS_PROPERTY, Clusters.CLUSTER_PROPERTY, "skip-generate", RemoteAnt.SKIP_JAVA_BUILD_PROPERTY));
		for(Map.Entry<String,Object> entry : new java.util.TreeMap<>(project.getUserProperties()).entrySet()) {
			String name = entry.getKey();
			if(skipped.contains(name) || name.startsWith("ant.") || name.startsWith("java.") || name.startsWith("user."))
				continue;
			command.add("-D" + name + "=" + entry.getValue());
		}
		String userSkipGenerate = project.getUserProperty("skip-generate");
		String userSkipJava = project.getUserProperty(RemoteAnt.SKIP_JAVA_BUILD_PROPERTY);
		if(skipGenerate || Project.toBoolean(userSkipGenerate))
			command.add("-Dskip-generate=true");
		if(skipJavaBuild || Project.toBoolean(userSkipJava))
			command.add("-D" + RemoteAnt.SKIP_JAVA_BUILD_PROPERTY + "=true");
		command.add("-D" + PlatformSelection.PROPERTY + "=" + target);
		command.add("-D" + Clusters.CLUSTER_PROPERTY + "=" + cluster);
		// the report of all clusters is made here
		command.add("-D" + RemoteAnt.SKIP_REPORT_PROPERTY + "=true");
		command.add("-D" + RemoteAnt.LOG_FILENAME_PROPERTY + "=" + logFile);
		command.add(phase);
		return command;
	}

	/** Runs the given targets (generator, Java, javadocs, Maven) for the native configuration of this machine. */
	private void runNatively(List<String> nativeTargets, String what, String skipProperty) {
		// a cluster process (and a host) gets skip-generate and skip-java-build: generating and the Java build
		// have been done by the calling process, a native run would only initialize (or build) the native kit
		if(skipProperty!=null && Project.toBoolean(getProject().getProperty(skipProperty)))
			return;
		getProject().log(this, what + " here with the native kit (not on the ssh host): " + String.join(", ", nativeTargets), org.apache.tools.ant.Project.MSG_INFO);
		List<String> saved = targets;
		targets = new ArrayList<>(nativeTargets);
		targetOverride = "native";
		try {
			executeLocal();
		}finally {
			targets = saved;
			targetOverride = null;
		}
	}

	/**
	 * Runs the local configurations collected so far (if any can be built here) and clears the list.
	 * @return whether a local run took place
	 */
	private boolean executeLocal(List<String> localTokens, PlatformSelection selection, OSInfo hostInfo) {
		if(localTokens.isEmpty())
			return false;
		// with the exclusions of -Dplatform (no-native is decided there with the native kit)
		List<String> tokens = new ArrayList<>(localTokens);
		tokens.addAll(selection.excludeTokens());
		PlatformSelection local = PlatformSelection.parse(String.join(",", tokens));
		localTokens.clear();
		if(!RemoteAnt.hasLocalWork(getProject(), local, java.util.Collections.emptySet(), hostInfo))
			return false;
		targetOverride = local.toString();
		try {
			executeLocal();
		}finally {
			targetOverride = null;
		}
		return true;
	}

	private void runRemote(String spec, Ssh host, String phase, List<String> testArchs) {
		// the remote ant call runs the phase's target of the command line (without phase: the whole build) once,
		// even if foreach-version is called several times
		String done = RemoteAnt.REMOTE_PROPERTY + ".done." + spec + (phase==null ? "" : "." + phase);
		if(getProject().getReference(done)==null) {
			getProject().addReference(done, Boolean.TRUE);
			RemoteAnt.run(this, spec, host, phase, testArchs);
		}
	}

	private void runRemoteTests(String spec, Ssh host, String phase) {
		// once per test phase, even if foreach-version is called several times
		String done = RemoteAnt.REMOTE_PROPERTY + ".tests.done." + spec + (phase==null ? "" : "." + phase);
		if(getProject().getReference(done)==null) {
			getProject().addReference(done, Boolean.TRUE);
			RemoteAnt.runTests(this, spec, host, phase);
		}
	}

	/** Part of -Dplatform run by {@link #executeLocal()} (null: the property platform). */
	private String targetOverride;

	private void executeLocal() throws BuildException {
		Properties targetProperties = new Properties();
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(getProject());
		for (String key : Arrays.asList("java.srcdir", 
				"qtjambi.junit.threads", "qtjambi.junit.timeout", "qtjambi.generate.nullness", 
				"parallel", "qtjambi.build.module", "test",
				"test.enable.criticals", "jnicheck")) {
			String value = AntUtil.getPropertyAsString(propertyHelper, key);
			if (value != null && !value.isEmpty())
				targetProperties.setProperty(key, value);
		}
		
		String dirs = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdirs");
		String ndk = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.android.ndk");
		if(ndk==null || ndk.isEmpty())
			ndk = AntUtil.getPropertyAsString(propertyHelper, "ndk");
		// the usual environment variables (ANDROID_NDK_ROOT/ANDROID_NDK_HOME are common on macOS and Linux)
		for(String variable : new String[] {"ANDROID_NDK", "ANDROID_NDK_ROOT", "ANDROID_NDK_HOME"}) {
			if(ndk==null || ndk.isEmpty())
				ndk = System.getenv(variable);
		}
		String createAndroid = AntUtil.getPropertyAsString(propertyHelper, "android");
		String crossCompile = AntUtil.getPropertyAsString(propertyHelper, "cross");
		boolean takeDefaultQt = false;
		String qmakePath = AntUtil.getPropertyAsString(propertyHelper, "qmake");
		String conf = AntUtil.getPropertyAsString(propertyHelper, "conf");
		OSInfo osInfo = new OSInfo();
		Set<String> skippedCross = new HashSet<>();
		{
			String skippedConfs = AntUtil.getPropertyAsString(propertyHelper, "skipped.confs");
			if(skippedConfs!=null && !skippedConfs.isEmpty()) {
				skippedCross.addAll(Arrays.asList(skippedConfs.split("[\\,\\:\\;\\ \\+]")));
			}
		}
		Set<String> crossConfs = new HashSet<>();
		{
			String c = AntUtil.getPropertyAsString(propertyHelper, "confs");
			if(c!=null && !c.isEmpty()) {
				crossConfs.addAll(Arrays.asList(c.split("[\\,\\:\\;\\ \\+]")));
			}
		}
		// -Dplatform=<configurations>: replaces cross/android/abi/ios selection
		PlatformSelection targetSelection = PlatformSelection.parse(targetOverride!=null ? targetOverride : PlatformSelection.value(getProject()));
		if(qmakePath!=null && !qmakePath.isEmpty()) {
			for(String target : targets) {
				CallTarget ct = (CallTarget) getProject().createTask("antcall");
				ct.setOwningTarget(getOwningTarget());
				ct.init();
				ct.bindToOwner(this);
				ct.setInheritAll(false);
				ct.setTarget(target);
				Property param = ct.createParam();
				param.setName("qtjambi.osinfo");
				param.setValue(OSInfo.initializeNewOSInfo().id);
				if(ndk!=null && !ndk.isEmpty()) {
					param = ct.createParam();
					param.setName("qtjambi.android.ndk");
					param.setValue(ndk);
				}
				ct.execute();
			}
			return;
		}
		boolean testsOnly = !targets.isEmpty();
		for(String target : targets) {
			if(!Targets.isTestRunTarget(target))
				testsOnly = false;
		}
		boolean testsFromDeployment = false;
		if((conf==null || conf.isEmpty()) && testsOnly
				&& ("true".equalsIgnoreCase(AntUtil.getPropertyAsString(propertyHelper, "tests.from.deployment")) || !isQtInstalled(osInfo))) {
			// unit tests without Qt installation and compiler: run from the jars in <version>/distribute
			List<String> deployedConfs = deployedConfs(targetSelection, osInfo);
			if(deployedConfs.isEmpty())
				throw new BuildException("No built configuration" + (targetSelection==null ? "" : " for platform " + targetSelection) + " found in <version>/distribute/native to test.");
			conf = String.join(",", deployedConfs);
			testsFromDeployment = true;
			AntUtil.log(this, "Running tests from deployed jars: " + conf, org.apache.tools.ant.Project.MSG_INFO);
		}
		if(conf!=null && !conf.isEmpty()) {
			Properties javaProperties = platformProperties();
			List<String> confs = new ArrayList<>(Arrays.asList(conf.split("[\\,\\:\\;\\ \\+]")));
			String versions = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtversions");
			if(versions==null)
				versions = AntUtil.getPropertyAsString(propertyHelper, "qt");
			if(versions==null)
				versions = AntUtil.getPropertyAsString(propertyHelper, "QTVERSION");
			if(versions==null)
				versions = AntUtil.getPropertyAsString(propertyHelper, "QTVERSIONS");
			if(versions==null)
				versions = System.getenv("QTVERSION");
			if(versions==null)
				versions = System.getenv("QTVERSIONS");
			if(versions==null && testsFromDeployment)
				versions = String.join(",", deployedVersions());
			if(versions!=null) {
				List<String> _versions = new ArrayList<>(Arrays.asList(versions.split("[\\,\\:\\;\\ \\+]")));
				Set<String> executedTargets = new HashSet<>();
				for (String cf : confs) {
					for (String version : _versions) {
						for (String target : targets) {
							if(Targets.isTestRunTarget(target)) {
								executedTargets.add(target);
								CallTarget ct = (CallTarget) getProject().createTask("antcall");
								ct.setOwningTarget(getOwningTarget());
								ct.init();
								ct.bindToOwner(this);
								ct.setInheritAll(false);
								ct.setTarget(target);
								Property param = ct.createParam();
								param.setName("qtjambi.osinfo");
								OSInfo _osInfo = OSInfo.initializeNewOSInfo();
								param.setValue(_osInfo.id);
								boolean found = false;
								FindCompiler.Compiler compiler = null;
								if(cf.equals("macos")) {
									_osInfo.setCrossCompilation(OSInfo.OperationSystem.MacOS, _osInfo.arch());
									found = true;
									compiler = FindCompiler.Compiler.CLANG;
								}else if(cf.startsWith("android-")) {
									// the ABI of the configuration (android-arm64, android-arm, android-x64, android-x86)
									OSInfo.Architecture androidArch;
									switch(cf) {
									case "android-arm": androidArch = OSInfo.Architecture.arm; break;
									case "android-x64": androidArch = OSInfo.Architecture.x86_64; break;
									case "android-x86": androidArch = OSInfo.Architecture.x86; break;
									default: androidArch = OSInfo.Architecture.arm64; break;
									}
									_osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, androidArch);
									found = true;
									compiler = FindCompiler.Compiler.GCC;
								}else {
									for(OSInfo.OperationSystem os : OSInfo.OperationSystem.values()) {
										String osName = os.name().toLowerCase()+"-";
										if(cf.startsWith(osName)) {
											for(OSInfo.Architecture arch : OSInfo.Architecture.values()) {
												String archName = "-"+arch.name().toLowerCase();
												if(arch==OSInfo.Architecture.x86_64)
													archName = "x64";
												if(cf.endsWith(archName)) {
													found = true;
													_osInfo.setCrossCompilation(os, arch);
													switch (os) {
													case Windows:
														if(cf.contains("llvm")) {
															compiler = FindCompiler.Compiler.LLVM_MinGW_W64;
														}else if(cf.contains("mingw")) {
															compiler = FindCompiler.Compiler.MinGW_W64;
														}else {
															if(arch==OSInfo.Architecture.x86_64)
																compiler = FindCompiler.Compiler.MSVC2022_x64;
															else
																compiler = FindCompiler.Compiler.MSVC2022_arm64;
														}
														break;
													case Linux:
													case NetBSD:
													case OpenBSD:
													case Solaris:
													case FreeBSD:
														compiler = FindCompiler.Compiler.GCC;
														break;
													case MacOS:
													case IOS:
														compiler = FindCompiler.Compiler.CLANG;
														break;
													default:
														break;
													}
												}
											}
										}
									}
								}
								if(found) {
									param = ct.createParam();
									param.setName("qtjambi.test.conf");
									param.setValue(cf);
									param = ct.createParam();
									param.setName(Constants.OSNAME);
									param.setValue(cf);
									param = ct.createParam();
									param.setName("qtjambi.test.version");
									param.setValue(version);
									param = ct.createParam();
									param.setName("skip.report");
									param.setValue("true");
									if(compiler!=null) {
										param = ct.createParam();
										param.setName(Constants.COMPILER);
										param.setValue(compiler.toString());
									}
									{
										String javaHome = PlatformProperties.lookup(getProject(), javaProperties, "java.home.", cf, version);
										if(javaHome!=null && !javaHome.isEmpty()) {
											param = ct.createParam();
											param.setName("test.jvm");
											param.setValue(javaHome);
										}else {
											// test JVM from test.host/test.javahome/toolchain settings
											final String _cf = cf;
											final String _version = version;
											String launcher = TestLauncher.create(getProject(), true, prefix->lookupCrossProperty(prefix, _cf, _version), cf, version, findQtKit(cf, version), osInfo.arch());
											if(launcher!=null) {
												param = ct.createParam();
												param.setName("test.jvm");
												param.setValue(launcher);
												if(TestLauncher.isSshTestHost(prefix->lookupCrossProperty(prefix, _cf, _version))) {
													param = ct.createParam();
													param.setName(TestLauncher.REMOTE_TEST_PROPERTY);
													param.setValue("true");
												}
											}
										}
									}
									for(Object key : targetProperties.keySet()) {
										if(targetProperties.get(key)!=null) {
											param = ct.createParam();
											param.setName(key.toString());
											param.setValue(targetProperties.get(key));
										}
									}
									ct.execute();
								}
							}
						}
					}
				}
				targets.removeAll(executedTargets);
				// not with skip.report (e.g. while ForeachVersionTask defers the report to the end of the test phase)
				if(!executedTargets.isEmpty() && !"true".equals(AntUtil.getPropertyAsString(propertyHelper, "skip.report"))) {
					CallTarget ct = (CallTarget) getProject().createTask("antcall");
					ct.setOwningTarget(getOwningTarget());
					ct.init();
					ct.bindToOwner(this);
					ct.setInheritAll(false);
					ct.setTarget(Targets.TESTS_REPORT);
					Property param = ct.createParam();
					param.setName("qtjambi.osinfo");
					param.setValue(OSInfo.initializeNewOSInfo().id);
					param = ct.createParam();
					param.setName("skip.report");
					param.setValue("false");
					for(Object key : targetProperties.keySet()) {
						if(targetProperties.get(key)!=null) {
							param = ct.createParam();
							param.setName(key.toString());
							param.setValue(targetProperties.get(key));
						}
					}
					ct.execute();
				}
				if(targets.isEmpty())
					return;
			}
		}
		if(dirs==null)
			dirs = AntUtil.getPropertyAsString(propertyHelper, "qtdir");
		if(dirs==null)
			dirs = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir");
		if(dirs==null)
			dirs = AntUtil.getPropertyAsString(propertyHelper, "QTDIR");
		if(dirs==null)
			dirs = AntUtil.getPropertyAsString(propertyHelper, "QTDIRS");
		if(dirs==null)
			dirs = System.getenv("QTDIR");
		if(dirs==null)
			dirs = System.getenv("QTDIRS");
		if(dirs!=null && !dirs.isEmpty() && !"default".equals(dirs)) {
			for(String dir : dirs.split("\\"+java.io.File.pathSeparator)) {
				Properties specProperties = (Properties)targetProperties.clone();
				specProperties.setProperty("QTDIR", dir);
				specProperties.setProperty("qtjambi.qtdir", dir);
				if(ndk!=null && !ndk.isEmpty())
					specProperties.setProperty("qtjambi.android.ndk", ndk);
				for(String target : targets) {
					CallTarget ct = (CallTarget) getProject().createTask("antcall");
					ct.setOwningTarget(getOwningTarget());
					ct.init();
					ct.bindToOwner(this);
					ct.setInheritAll(false);
					ct.setTarget(target);
					Property param = ct.createParam();
					param.setName("qtjambi.osinfo");
					param.setValue(OSInfo.initializeNewOSInfo().id);
					for(Object key : specProperties.keySet()) {
						if(specProperties.get(key)!=null) {
							param = ct.createParam();
							param.setName(key.toString());
							param.setValue(specProperties.get(key));
						}
					}
					ct.execute();
				}
			}
		}else {
			String base = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtbase");
			if(base==null)
				base = AntUtil.getPropertyAsString(propertyHelper, "qtbase");
			if(base==null)
				base = AntUtil.getPropertyAsString(propertyHelper, "QTBASE");
			if(base==null)
				base = System.getenv("QTBASE");
			if(base==null) {
				takeDefaultQt = "default".equals(dirs);
				if (!takeDefaultQt) {
					if(osInfo.os()==OSInfo.OperationSystem.Windows) {
						// C:\Qt, otherwise the installation found by the Qt MaintenanceTool entry, Qt Creator or PATH
						java.io.File root = QtLocator.findWindowsQtRoot();
						base = root==null ? null : root.getAbsolutePath();
					}else if(osInfo.os()==OSInfo.OperationSystem.MacOS) {
						base = "/Library/Qt";
						if(base==null || !new java.io.File(base).isDirectory()) {
							base = "/System/Qt";
						}
						if(base==null || !new java.io.File(base).isDirectory()) {
							base = "/opt/Qt";
						}
						if(base==null || !new java.io.File(base).isDirectory()) {
							base = null;
						}
					}else if(osInfo.os().isUnixLike()) {
						base = "/opt/Qt";
						if(base==null || !new java.io.File(base).isDirectory()) {
							base = null;
						}
					}
					if(base==null || !new java.io.File(base).isDirectory()) {
						base = System.getProperty("user.home")+java.io.File.separator+"Qt";
					}
					if(base==null || !new java.io.File(base).isDirectory()) {
						base = System.getProperty("user.dir")+java.io.File.separator+".."+java.io.File.separator+"Qt";
					}
					if(base==null || !new java.io.File(base).isDirectory()) {
						base = null;
					}
					if(base==null) {
						takeDefaultQt = true;
					}
				}
			}
			if(takeDefaultQt) {
				List<java.io.File> qmakes = new ArrayList<>();
				java.io.File qmake;
				switch(osInfo.os()) {
				case Windows:
					qmake = Util.TRY_LOCATE_EXEC("qmake.exe", "", "");
					if(qmake!=null && qmake.exists()) {
						qmakes.add(qmake);
					}else {
						qmake = Util.TRY_LOCATE_EXEC("qmake.bat", "", "");
						if(qmake!=null && qmake.exists())
							qmakes.add(qmake);
					}
					break;
				default:
					if(!osInfo.os().isUnixLike()) {
						break;
					}
				case MacOS:
					List<String> paths = new ArrayList<>(Arrays.asList(System.getProperty("java.library.path", "").split("\\"+File.pathSeparator)));
					paths.add(0, "/usr/pkg");
					paths.add(0, "/usr/local/bin");
					paths.add(0, "/usr/bin");
					String _paths = String.join(File.pathSeparator, paths);
					qmake = Util.TRY_LOCATE_EXEC("qt6/bin/qmake6", _paths, "");
					if(qmake!=null && qmake.exists()) {
						qmakes.add(qmake);
					}else {
						qmake = Util.TRY_LOCATE_EXEC("qt6/bin/qmake-qt6", _paths, "");
						if(qmake!=null && qmake.exists()) {
							qmakes.add(qmake);
						}else {
							qmake = Util.TRY_LOCATE_EXEC("qt6/bin/qmake", _paths, "");
							if(qmake!=null && qmake.exists()) {
								qmakes.add(qmake);
							}else {
								qmake = Util.TRY_LOCATE_EXEC("qmake-qt6", _paths, "");
								if(qmake!=null && qmake.exists()) {
									qmakes.add(qmake);
								}else {
									qmake = Util.TRY_LOCATE_EXEC("qmake6", _paths, "");
									if(qmake!=null && qmake.exists()) {
										qmakes.add(qmake);
									}
								}
							}
						}
					}
					if(qmakes.isEmpty()) {
						qmake = Util.TRY_LOCATE_EXEC("qmake", "/usr/bin", "");
						if(qmake!=null && qmake.exists())
							qmakes.add(qmake);
					}
					break;
				}
				if(qmakes.isEmpty()) {
					// to cause an error...
					throw new BuildException("Unable to find qmake");
				}else {
					boolean containsTestReport = false;
					if(!"true".equals(AntUtil.getPropertyAsString(propertyHelper, "skip.report"))) {
						for(String target : targets) {
							if(Targets.isTestRunTarget(target)) {
								containsTestReport = true;
								break;
							}
						}
					}
					Properties lastProperties = null;
					Properties versionProperties = (Properties)targetProperties.clone();
					Set<Map<String,String>> queries = new HashSet<>();
					
					for (java.io.File file : qmakes) {
						String absolutePath;
						try {
							java.nio.file.Path path = file.toPath();
							if(Files.isSymbolicLink(path)) {
								path = path.toRealPath();
							}
							absolutePath = path.toFile().getAbsolutePath();
						} catch (Throwable e) {
							absolutePath = file.getAbsolutePath();
						}
						// Qt 6 kits: read from the kit's files (broken qmake wrappers of installed cross kits
						// would report nothing, making all such kits look alike)
						Map<String,String> query = QtKitFiles.query(QtKitFiles.kitOfQmake(absolutePath));
						if(query==null)
							query = QMakeTask.query(osInfo, this, absolutePath);
						if(queries.contains(query))
							continue;
						queries.add(query);
						Properties specProperties = (Properties)versionProperties.clone();
						specProperties.setProperty("qmake", absolutePath);
						if(containsTestReport)
							specProperties.setProperty("skip.report", "true");
						for(String target : targets) {
							if(!target.equals(Targets.TESTS_REPORT)) {
								CallTarget ct = (CallTarget) getProject().createTask("antcall");
								ct.setOwningTarget(getOwningTarget());
								ct.init();
								ct.bindToOwner(this);
								ct.setInheritAll(false);
								ct.setTarget(target);
								Property param = ct.createParam();
								param.setName("qtjambi.osinfo");
								param.setValue(OSInfo.initializeNewOSInfo().id);
								for(Object key : specProperties.keySet()) {
									if(specProperties.get(key)!=null) {
										param = ct.createParam();
										param.setName(key.toString());
										param.setValue(specProperties.get(key));
									}
								}
								try {
									ct.execute();
								}catch(InitializeBuildTask.VersionSkip s) {}
							}
						}
						lastProperties = specProperties;
					}
					if(containsTestReport && lastProperties!=null) {
						CallTarget ct = (CallTarget) getProject().createTask("antcall");
						ct.setOwningTarget(getOwningTarget());
						ct.init();
						ct.bindToOwner(this);
						ct.setInheritAll(false);
						ct.setTarget(Targets.TESTS_REPORT);
						Property param = ct.createParam();
						param.setName("qtjambi.osinfo");
						param.setValue(OSInfo.initializeNewOSInfo().id);
						lastProperties.setProperty("skip.report", "false");
						for(Object key : lastProperties.keySet()) {
							if(lastProperties.get(key)!=null) {
								param = ct.createParam();
								param.setName(key.toString());
								param.setValue(lastProperties.get(key));
							}
						}
						ct.execute();
					}
					return;
				}
			}else if(base!=null) {
				java.io.File qtBaseDir = new java.io.File(base);
				if(qtBaseDir.isDirectory()) {
					String versions = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtversions");
					if(versions==null)
						versions = AntUtil.getPropertyAsString(propertyHelper, "qt");
					if(versions==null)
						versions = AntUtil.getPropertyAsString(propertyHelper, "QTVERSION");
					if(versions==null)
						versions = AntUtil.getPropertyAsString(propertyHelper, "QTVERSIONS");
					if(versions==null)
						versions = System.getenv("QTVERSION");
					if(versions==null)
						versions = System.getenv("QTVERSIONS");
					FindCompiler.Compiler compiler = null;
					FindCompiler finder = new FindCompiler(propertyHelper, osInfo, this);
					try {
						compiler = finder.decideCompiler();
					} catch (BuildException e1) {
					}
					boolean sortVersions = false;
					if(versions==null) {
						List<String> versionStrings = new ArrayList<>();
						for(java.io.File versionDir : qtBaseDir.listFiles()) {
							if(versionDir.isDirectory()) {
								String[] _v = versionDir.getName().split("\\.");
								if(_v.length==3) {
									try {
										int[] iVersion = new int[3];
										for (int i = 0; i < _v.length && i < 3; i++) {
											iVersion[i] = Integer.parseInt(_v[i]);
										}
										String versionString = String.format("%1$s.%2$s", iVersion[0], iVersion[1]);
										if(!versionStrings.contains(versionString) && !versionString.startsWith("5."))
											versionStrings.add(versionString);
									} catch (NumberFormatException e) {}
								}
							}
						}
						if(!versionStrings.isEmpty())
							versions = String.join(",", versionStrings);
						sortVersions = true;
					}
					if(versions!=null) {
						List<String> _versions = new ArrayList<>(Arrays.asList(versions.split("[\\,\\:\\;\\ \\+]")));
						
						Properties lastProperties = null;
						boolean containsTestReport = false;
						if(!"true".equals(AntUtil.getPropertyAsString(propertyHelper, "skip.report"))) {
							for(String target : targets) {
								if(Targets.isTestRunTarget(target)) {
									containsTestReport = true;
									break;
								}
							}
						}
						Collection<int[]> sortedVersions = sortVersions ? new TreeSet<>(Arrays::compare) : new ArrayList<>();
						while(!_versions.isEmpty()) {
							try {
								String v = _versions.remove(0);
								if(!v.isEmpty()) {
									String[] _v = v.split("\\.");
									if(_v.length>=1) {
										int[] iVersion = new int[3];
										for (int i = 0; i < _v.length && i < 3; i++) {
											iVersion[i] = Integer.parseInt(_v[i]);
										}
										if(_v.length<=2) {
											if(_v.length==1) {
												for(java.io.File vdir : qtBaseDir.listFiles()) {
													if(vdir.getName().startsWith(v+".")) {
														String[] _dirV = vdir.getName().split("\\.");
														if(_dirV.length==3) {
															try {
																Integer.parseInt(_dirV[1]);
																_versions.add(0, v += "." + _dirV[1]);
															} catch (NumberFormatException e) {
															}
														}
													}
												}
												continue;
											}
											iVersion[2] = -1;
											for(java.io.File vdir : qtBaseDir.listFiles()) {
												if(vdir.getName().startsWith(v)) {
													int patchVersion = Integer.parseInt(vdir.getName().substring(v.length()+1));
													if(patchVersion>iVersion[2])
														iVersion[2] = patchVersion;
												}
											}
										}
										sortedVersions.add(iVersion);
									}
								}
							}catch(NumberFormatException e) {
							}
						}
						for(int[] iVersion : sortedVersions) {
							Properties versionProperties = (Properties)targetProperties.clone();
							java.io.File versionDir = new java.io.File(qtBaseDir, String.format("%1$s.%2$s.%3$s", iVersion[0], iVersion[1], iVersion[2]));
							if(versionDir.isDirectory()) {
								Map<java.io.File,String> crossCompileDirs = new HashMap<>();
								List<java.io.File> qtDirs = new ArrayList<>();
								String toolsBin = null;
								String toolsLib = null;
								java.io.File toolsKit = null;
								
								if(targetSelection!=null) {
									// configurations selected by -Dplatform; tools (generator) always from the native kit
									java.io.File nativeKit = nativeKit(versionDir, compiler, iVersion, osInfo);
									if(nativeKit!=null) {
										toolsBin = new java.io.File(nativeKit, "bin").getAbsolutePath();
										toolsLib = new java.io.File(nativeKit, "lib").getAbsolutePath();
										toolsKit = nativeKit;
									}
									// in the order of -Dplatform; each configuration builds and runs the generator with the
									// native kit (tools) itself, so no configuration needs to go first
									Map<String,Integer> positions = new HashMap<>();
									Map<String,java.io.File> kits = new java.util.LinkedHashMap<>();
									Set<String> nativeSpecs = new HashSet<>();
									for(String spec : PlatformSelection.SPECS.keySet()) {
										java.io.File kit = PlatformSelection.kit(versionDir, spec, osInfo, isCrossHostConfigured(spec, iVersion));
										if(kit==null)
											continue;
										boolean isNative = kit.equals(nativeKit);
										int position = targetSelection.position(spec, isNative);
										if(position==Integer.MAX_VALUE)
											continue;
										if(testsOnlyRun() && !hasDeployedBuild(spec, iVersion)) {
											// only tests: skip configurations without QtJambi build instead of failing
											AntUtil.log(this, "Skipping " + spec + " (Qt " + versionDir.getName() + "): no QtJambi build to test", org.apache.tools.ant.Project.MSG_WARN);
											continue;
										}
										positions.put(spec, position);
										kits.put(spec, kit);
										if(isNative)
											nativeSpecs.add(spec);
									}
									List<String> selectedSpecs = new ArrayList<>(kits.keySet());
									selectedSpecs.sort((a,b)->Integer.compare(positions.get(a), positions.get(b))); // stable: SPECS order within a token
									for(String spec : selectedSpecs) {
										java.io.File kit = kits.get(spec);
										qtDirs.add(kit);
										if(!nativeSpecs.contains(spec))
											crossCompileDirs.put(kit, spec.startsWith("android-") ? "android" : spec);
									}
									AntUtil.log(this, "Qt " + versionDir.getName() + " platforms (" + targetSelection + "): " + (selectedSpecs.isEmpty() ? "none" : String.join(", ", selectedSpecs)), org.apache.tools.ant.Project.MSG_INFO);
								}else {
								if(!"only".equalsIgnoreCase(createAndroid) && !"only".equalsIgnoreCase(crossCompile)) {
									switch(osInfo.crossOS()) {
									case IOS:
										qtDirs.add(new java.io.File(versionDir, "ios"));
										break;
									case MacOS:
										if(!"only".equalsIgnoreCase(AntUtil.getPropertyAsString(propertyHelper, "ios"))) {
											if(iVersion[0]<6) {
												qtDirs.add(new java.io.File(versionDir, "clang_64"));
											}else {
												qtDirs.add(new java.io.File(versionDir, "macos"));
											}
										}
										if("true".equalsIgnoreCase(AntUtil.getPropertyAsString(propertyHelper, "ios"))) {
											qtDirs.add(new java.io.File(versionDir, "ios"));
										}
										break;
									case Windows:
										if(compiler==null) {
											if(!"true".equalsIgnoreCase(crossCompile) && !"only".equalsIgnoreCase(crossCompile)) {
												// MSVC if Visual Studio is installed, otherwise LLVM-MinGW from the Qt installation
												qtDirs.add(nativeKit(versionDir, compiler, iVersion, osInfo));
											}
										}else switch(compiler) {
										case MinGW_W64:{
											java.io.File f = new java.io.File(versionDir, "mingw_64");
											qtDirs.add(f);
											if(!f.isDirectory()) {
												f = new java.io.File(versionDir, "mingw81_64");
												qtDirs.add(f);
											}
										}
											break;
										case LLVM_MinGW_W64:{
											java.io.File f = new java.io.File(versionDir, "llvm-mingw_64");
											qtDirs.add(f);
										}
											break;
										default:
											if(compiler.name().endsWith("_arm64")) {
												java.io.File f = new java.io.File(versionDir, "msvc2022_arm64");
												if(!f.exists())
													f = new java.io.File(versionDir, "msvc2019_arm64");
												qtDirs.add(f);
											}else {
												java.io.File f = new java.io.File(versionDir, "msvc2022_64");
												if(!f.exists())
													f = new java.io.File(versionDir, "msvc2019_64");
												qtDirs.add(f);
											}
											break;
										}
										break;
									default:
										if(osInfo.crossOS().isUnixLike()){
											if(osInfo.arch()==Architecture.arm64) {
												qtDirs.add(new java.io.File(versionDir, "gcc_arm64"));
											}else {
												qtDirs.add(new java.io.File(versionDir, "gcc_64"));
											}
										}
										break;
									}
								}
								
								if("true".equalsIgnoreCase(createAndroid) || "only".equalsIgnoreCase(createAndroid)
										|| "true".equalsIgnoreCase(crossCompile) || "only".equalsIgnoreCase(crossCompile) ) {
									if(!"false".equalsIgnoreCase(createAndroid)) {
										String androidAbi = AntUtil.getPropertyAsString(propertyHelper, "abi");
										if("all".equals(androidAbi)){
											for(java.io.File adir : versionDir.listFiles()) {
												if(adir.getName().toLowerCase().startsWith("android") && adir.isDirectory()) {
													qtDirs.add(adir);
													crossCompileDirs.put(adir, "android");
												}
											}
										}else if(androidAbi==null || androidAbi.isEmpty()) {
											androidAbi = "arm64_v8a,x86_64";
										}
										for(String abi : androidAbi.split(",")) {
											if("x64".equals(abi))
												abi = "x86_64";
											else if("arm64".equals(abi) || "aarch64".equals(abi))
												abi = "arm64_v8a";
											java.io.File adir = new java.io.File(versionDir, "android_"+abi);
											if(adir.isDirectory()) {
												qtDirs.add(adir);
												crossCompileDirs.put(adir, "android");
											}
										}
									}
									if("true".equalsIgnoreCase(crossCompile) || "only".equalsIgnoreCase(crossCompile)) {
										java.io.File cdir;
										switch(osInfo.os()) {
										case Windows:
											cdir = new java.io.File(versionDir, "gcc_64");
											if(cdir.isDirectory() || isCrossHostConfigured("linux-x64", iVersion)) {
												qtDirs.add(cdir);
												crossCompileDirs.put(cdir, "linux-x64");
											}
											cdir = new java.io.File(versionDir, "gcc_arm64");
											if(cdir.isDirectory() || isCrossHostConfigured("linux-arm64", iVersion)) {
												qtDirs.add(cdir);
												crossCompileDirs.put(cdir, "linux-arm64");
											}
											if(compiler!=Compiler.LLVM_MinGW_W64) {
												cdir = new java.io.File(versionDir, "llvm-mingw_64");
												if(cdir.isDirectory()) {
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "windows-llvm-mingw-x64");
												}
											}
											if(compiler!=Compiler.MinGW_W64) {
												cdir = new java.io.File(versionDir, "mingw_64");
												if(cdir.isDirectory()) {
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "windows-mingw-x64");
												}
											}
											if(compiler==null || compiler==Compiler.MinGW_W64 || compiler==Compiler.LLVM_MinGW_W64) {
												cdir = new java.io.File(versionDir, "msvc2022_arm64");
												if(cdir.isDirectory()) {
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "windows-arm64");
												}
												cdir = new java.io.File(versionDir, "msvc2022_64");
												if(cdir.isDirectory()) {
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "windows-x64");
												}
											}else {
												switch(osInfo.arch()) {
												case arm64:
													if(compiler!=Compiler.MSVC2022_x64 && compiler!=Compiler.MSVC20XX_x64) {
														cdir = new java.io.File(versionDir, "msvc2022_64");
														if(cdir.isDirectory()) {
															qtDirs.add(cdir);
															crossCompileDirs.put(cdir, "windows-x64");
														}
													}
													break;
												case x86_64:
													if(compiler!=Compiler.MSVC2022_arm64 && compiler!=Compiler.MSVC20XX_arm64) {
														cdir = new java.io.File(versionDir, "msvc2022_arm64");
														if(cdir.isDirectory()) {
															qtDirs.add(cdir);
															crossCompileDirs.put(cdir, "windows-arm64");
														}
													}
													break;
												default:
													break;
												}
											}
											break;
										default:
											if(osInfo.os().isUnixLike()){
												if(osInfo.arch()==Architecture.arm64) {
													cdir = new java.io.File(versionDir, "gcc_64");
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "linux-x64");
												}else {
													cdir = new java.io.File(versionDir, "gcc_arm64");
													qtDirs.add(cdir);
													crossCompileDirs.put(cdir, "linux-arm64");
												}
											}
											break;
										}
									}
									java.io.File qtDir = nativeKit(versionDir, compiler, iVersion, osInfo);
									if(qtDir!=null) {
										toolsBin = new java.io.File(qtDir, "bin").getAbsolutePath();
										toolsLib = new java.io.File(qtDir, "lib").getAbsolutePath();
										toolsKit = qtDir;
									}
								}
								}
								for(java.io.File qtDir : qtDirs) {
									if(qtDir!=null && (qtDir.isDirectory() || (crossCompileDirs.containsKey(qtDir) && isCrossHostConfigured(crossCompileDirs.get(qtDir), iVersion)))) {
										Properties specProperties = (Properties)versionProperties.clone();
										String dir = qtDir.getAbsolutePath();
										CrossHost crossHost = null;
										String crossSpec = crossCompileDirs.get(qtDir);
										OSInfo.OperationSystem crossOS = null;
										OSInfo.Architecture crossArch = null;
										if(crossSpec!=null) {
											if(skippedCross.contains(crossSpec))
												continue;
											// native.debug: no debug build here (also not started on its host or cluster)
											if(Constants.QTJAMBI_DEBUG_BUILD_ONLY.equals(getProject().getUserProperty(Constants.QTJAMBI_DEBUG_BUILD))
													&& !hasDebugBuild(crossSpec)) {
												log("No debug build for "+crossSpec+" (only Windows/MSVC): skipped by native.debug.");
												continue;
											}
											if(!crossConfs.isEmpty() && !crossConfs.contains(crossSpec))
												continue;
											if(toolsBin!=null && !toolsBin.isEmpty()) {
												specProperties.setProperty(Constants.TOOLS_BINDIR, toolsBin);
												switch(osInfo.os()) {
												case Windows:
													specProperties.setProperty(Constants.TOOLS_QMAKE, "qmake.exe");
													specProperties.setProperty(Constants.TOOLS_QMAKE_ABSPATH, toolsBin+"\\qmake.exe");
													break;
												default:
													specProperties.setProperty(Constants.TOOLS_QMAKE, "qmake");
													specProperties.setProperty(Constants.TOOLS_QMAKE_ABSPATH, toolsBin+"/qmake");
													break;
												}
											}
											if(toolsLib!=null && !toolsLib.isEmpty())
												specProperties.setProperty(Constants.TOOLS_LIBDIR, toolsLib);
											if(toolsKit!=null) {
												// the generator is built with the native kit: always in build/<native configuration>/generator
												String toolsOsname = PlatformSelection.specOfKit(toolsKit.getName());
												if(toolsOsname!=null)
													specProperties.setProperty(Constants.TOOLS_OSNAME, toolsOsname);
											}
											if(toolsKit!=null && osInfo.os()==OSInfo.OperationSystem.Windows) {
												// compiler environment of the host tools (generator etc.)
												String toolsSpec = Toolchain.specOfKit(toolsKit.getName());
												String toolsVersion = String.format("%1$s.%2$s", iVersion[0], iVersion[1]);
												Toolchain toolsToolchain = Toolchain.resolve(lookupCrossProperty("toolchain.", toolsSpec, toolsVersion), toolsSpec, toolsKit, osInfo.arch());
												if(toolsToolchain!=null)
													specProperties.setProperty(Toolchain.TOOLS_PROPERTY, toolsToolchain.id());
											}
											switch(crossSpec) {
											case "android":{
												if(ndk!=null && !ndk.isEmpty())
													specProperties.setProperty("qtjambi.android.ndk", ndk);
												crossOS = OSInfo.OperationSystem.Android;
												crossArch = null;
												// Vulkan: the headers of the NDK sysroot, not the Vulkan SDK of this machine (VULKAN_SDK,
												// vulkan.home); another SDK only by vulkan.home@<ABI spec>, e.g. vulkan.home@android-arm64
												String abiSpec = PlatformSelection.specOfKit(qtDir.getName());
												String androidVulkan = abiSpec==null ? null
														: lookupCrossProperty("vulkan.home.", abiSpec, String.format("%1$s.%2$s", iVersion[0], iVersion[1]));
												specProperties.setProperty(Toolchain.VULKAN_HOME_PROPERTY, androidVulkan!=null ? androidVulkan : Toolchain.NO_VULKAN_SDK);
												break;
											}
											default:{
													switch(crossSpec) {
													case "windows-x64":
														specProperties.setProperty("qtjambi.compiler", "msvc2022x64");
														crossOS = OSInfo.OperationSystem.Windows;
														crossArch = OSInfo.Architecture.x86_64;
														break;
													case "windows-arm64":
														specProperties.setProperty("qtjambi.compiler", "msvc2022arm64");
														crossOS = OSInfo.OperationSystem.Windows;
														crossArch = OSInfo.Architecture.arm64;
														break;
													case "windows-llvm-mingw-x64":
														specProperties.setProperty("qtjambi.compiler", "llvm-mingw-w64");
														crossOS = OSInfo.OperationSystem.Windows;
														crossArch = OSInfo.Architecture.x86_64;
														break;
													case "windows-mingw-x64":
														specProperties.setProperty("qtjambi.compiler", "mingw-w64");
														crossOS = OSInfo.OperationSystem.Windows;
														crossArch = OSInfo.Architecture.x86_64;
														break;
													case "linux-x64":
														crossOS = OSInfo.OperationSystem.Linux;
														crossArch = OSInfo.Architecture.x86_64;
														break;
													case "linux-arm64":
														crossOS = OSInfo.OperationSystem.Linux;
														crossArch = OSInfo.Architecture.arm64;
														break;
													case "macos":
														crossOS = OSInfo.OperationSystem.MacOS;
														crossArch = null;
														break;
													}
													String versionStrg = String.format("%1$s.%2$s", iVersion[0], iVersion[1]);
													String _qmake = lookupCrossProperty("qmake.", crossSpec, versionStrg);
													if(_qmake!=null) {
														specProperties.setProperty(Constants.QMAKE, _qmake);
														specProperties.setProperty(Constants.QMAKE_ABSPATH, _qmake);
													}
													String make = lookupCrossProperty("make.", crossSpec, versionStrg);
													if(make!=null)
														specProperties.setProperty("make.tool", make);
													String crossJavaHome = lookupCrossProperty("java.home.", crossSpec, versionStrg);
													if(crossJavaHome!=null)
														specProperties.setProperty("test.jvm", crossJavaHome);
													String fsroot = lookupCrossProperty("fsroot.", crossSpec, versionStrg);
													if(fsroot!=null)
														specProperties.setProperty("fsroot", fsroot);
													if(!specProperties.containsKey("test.jvm")) {
													// test JVM from test.host/test.javahome/toolchain settings
													final String _crossSpec = crossSpec;
													String launcher = TestLauncher.create(getProject(), runsTests(), prefix->lookupCrossProperty(prefix, _crossSpec, versionStrg), crossSpec, versionStrg, qtDir, osInfo.arch());
													if(launcher!=null) {
														specProperties.setProperty("test.jvm", launcher);
														if(TestLauncher.isSshTestHost(prefix->lookupCrossProperty(prefix, _crossSpec, versionStrg)))
															specProperties.setProperty(TestLauncher.REMOTE_TEST_PROPERTY, "true");
													}
												}
												// compiler environment of the target (Windows) and of the host tools
												Toolchain targetToolchain = Toolchain.resolve(lookupCrossProperty("toolchain.", crossSpec, versionStrg), crossSpec, qtDir, osInfo.arch());
												if(targetToolchain!=null)
													specProperties.setProperty(Toolchain.PROPERTY, targetToolchain.id());
												// Qt on a cross host: host@<spec>=<url> (e.g. wsl:Ubuntu-22.04), qtdir@<spec>=<Qt path on host> or qmake@<spec>=<qmake path on host>
													crossHost = CrossHost.parse(lookupCrossProperty("host.", crossSpec, versionStrg));
													// vulkan.home@<spec>: Vulkan SDK of the target (on the cross host: path there), wins over the environment
													// (Android: see case "android")
													String vulkanHome = lookupCrossProperty("vulkan.home.", crossSpec, versionStrg);
													if(vulkanHome!=null)
														specProperties.setProperty(crossHost!=null ? CrossHost.VULKAN_HOME : Toolchain.VULKAN_HOME_PROPERTY, vulkanHome);
														// jobs@<spec>: maximum number of parallel compile jobs (e.g. for the memory of a WSL VM)
														String jobs = lookupCrossProperty("jobs.", crossSpec, versionStrg);
														if(jobs!=null && !jobs.trim().isEmpty()) {
															if(jobs.trim().matches("[1-9][0-9]*"))
																specProperties.setProperty(Constants.BUILD_JOBS, jobs.trim());
															else
																AntUtil.log(this, "Ignoring jobs." + crossSpec + "=" + jobs + ": positive number expected", org.apache.tools.ant.Project.MSG_WARN);
														}
													if(crossHost!=null) {
														String fullVersion = String.format("%1$s.%2$s.%3$s", iVersion[0], iVersion[1], iVersion[2]);
														String hostQtdir = lookupCrossProperty("qtdir.", crossSpec, versionStrg);
														// qtkit@<spec>: kit of the qmake to run (e.g. gcc_64 when cross compiling for arm64 with a sysroot)
														String qmakeKit = lookupCrossProperty("qtkit.", crossSpec, versionStrg);
														String hostQmake = crossHost.findQMake(_qmake, hostQtdir, fullVersion, qmakeKit!=null ? qmakeKit : qtDir.getName());
														if(hostQmake==null) {
															AntUtil.log(this, "Skipping " + crossSpec + " " + fullVersion + ": no qmake found on " + crossHost.url(), org.apache.tools.ant.Project.MSG_WARN);
															continue;
														}
														specProperties.setProperty(CrossHost.PROPERTY, crossHost.url());
														String workdir = crossHost.resolveWorkdir(lookupCrossProperty("workdir.", crossSpec, versionStrg), getProject().getBaseDir());
														if(workdir!=null) {
															specProperties.setProperty(CrossHost.WORKDIR, workdir);
															specProperties.setProperty(CrossHost.SYNC, Boolean.toString(crossHost.withWorkdir(workdir, getProject().getBaseDir()).resolveSync(getProject(), crossSpec, versionStrg)));
															crossHost.registerCleanup(getProject(), crossSpec, versionStrg);
														}
														specProperties.setProperty("qtjambi.compiler", "gcc");
														specProperties.setProperty(Constants.QMAKE, "qmake");
														specProperties.setProperty(Constants.QMAKE_ABSPATH, hostQmake);
														{
															String hostPrefix = hostQmake.substring(0, Math.max(0, hostQmake.lastIndexOf('/')));
															if(hostPrefix.endsWith("/bin"))
																hostPrefix = hostPrefix.substring(0, hostPrefix.length()-4);
															// target Qt in a sysroot: qmake of the host kit with a generated qt.conf
															List<String> qmakeArgs = new ArrayList<>();
															String sysroot = lookupCrossProperty("sysroot.", crossSpec, versionStrg);
															String targetQtdir = lookupCrossProperty("target.qtdir.", crossSpec, versionStrg);
															if(sysroot!=null || targetQtdir!=null) {
																if(targetQtdir==null)
																	targetQtdir = sysroot + (hostQtdir!=null ? hostQtdir : "/opt/Qt");
																String targetPrefix = targetQtdir + "/" + fullVersion + "/" + qtDir.getName();
																String mkspec = lookupCrossProperty("target.mkspec.", crossSpec, versionStrg);
																if(mkspec==null)
																	mkspec = crossSpec.endsWith("arm64") ? "linux-aarch64-gnu-g++" : "linux-g++";
																// in the platform build directory (<qtjambi version>/build/<spec>), not in /tmp: systemd empties
																// /tmp when the host boots, e.g. when a stopped WSL distribution is started by the access writing it
																File qtconf = new File(getProject().getBaseDir(), qtJambiVersion(iVersion[0], iVersion[1]) + File.separator + "build" + File.separator + crossSpec + File.separator + "qt.conf");
																// written before each qmake call (CrossHost.qmakeArgs), so a host restart or clean in between does no harm
																specProperties.setProperty(CrossHost.QTCONF, qtconf.getAbsolutePath() + "\n" + targetQtConf(targetPrefix, hostPrefix, mkspec, hostQtdir, fullVersion));
																qmakeArgs.add("-qtconf");
																qmakeArgs.add(crossHost.toHostPath(qtconf.getAbsolutePath()));
																if(sysroot!=null) {
																	qmakeArgs.add("QMAKE_CXXFLAGS+=--sysroot=" + sysroot);
																	qmakeArgs.add("QMAKE_LFLAGS+=--sysroot=" + sysroot);
																}
																specProperties.setProperty(TARGET_PREFIX, targetPrefix);
																// for the CMake build (CMakeTask): target Qt, sysroot and mkspec on the host
																specProperties.setProperty(CMakeTask.CROSS_QT_PREFIX, targetPrefix);
																if(sysroot!=null)
																	specProperties.setProperty(CMakeTask.CROSS_SYSROOT, sysroot);
																specProperties.setProperty(CMakeTask.CROSS_MKSPEC, mkspec);
															}else {
																specProperties.setProperty(CMakeTask.CROSS_QT_PREFIX, hostPrefix);
															}
															specProperties.setProperty(CMakeTask.CROSS_HOST_PREFIX, hostPrefix);
															// cmake.toolchain@<spec>: own CMake toolchain file on the host instead of the generated one
															String cmakeToolchain = lookupCrossProperty("cmake.toolchain.", crossSpec, versionStrg);
															if(cmakeToolchain!=null)
																specProperties.setProperty(CMakeTask.CROSS_TOOLCHAIN, cmakeToolchain);
															// cmake@<spec>: cmake on the host (default <Qt installer root>/Tools/CMake/bin/cmake, else PATH)
															String hostCmake = lookupCrossProperty("cmake.", crossSpec, versionStrg);
															if(hostCmake!=null)
																specProperties.setProperty(CMakeTask.CROSS_CMAKE, hostCmake);
															// qmake.args@<spec>: further qmake arguments, separated by blanks
															String extraArgs = lookupCrossProperty("qmake.args.", crossSpec, versionStrg);
															if(extraArgs!=null)
																qmakeArgs.addAll(Arrays.asList(extraArgs.trim().split("\\s+")));
															if(!qmakeArgs.isEmpty())
																specProperties.setProperty(CrossHost.QMAKE_ARGS, String.join("\n", qmakeArgs));
														}
														String javaHome = lookupCrossProperty("host.javahome.", crossSpec, versionStrg);
														if(javaHome!=null)
															specProperties.setProperty(CrossHost.JAVA_HOME, javaHome);
														if(!specProperties.containsKey("fsroot") && crossHost.fsroot()!=null)
															specProperties.setProperty("fsroot", crossHost.fsroot());
														String prefix = hostQmake.substring(0, Math.max(0, hostQmake.lastIndexOf('/')));
														if(prefix.endsWith("/bin"))
															prefix = prefix.substring(0, prefix.length()-4);
														if(specProperties.containsKey("fsroot"))
																dir = new java.io.File(specProperties.getProperty("fsroot") + qtPrefix(prefix, specProperties).replace('/', '\\')).getPath();
													}
												}
												break;
											}
										}
										if(crossSpec==null && osInfo.os()==OSInfo.OperationSystem.Windows) {
											// native Windows build: compiler environment for target and tools
											String mainSpec = Toolchain.specOfKit(qtDir.getName());
											if(mainSpec!=null) {
												String versionStrg = String.format("%1$s.%2$s", iVersion[0], iVersion[1]);
												// vulkan.home@<spec>: Vulkan SDK of the target, wins over the environment
												String vulkanHome = lookupCrossProperty("vulkan.home.", mainSpec, versionStrg);
												if(vulkanHome!=null)
													specProperties.setProperty(Toolchain.VULKAN_HOME_PROPERTY, vulkanHome);
												Toolchain toolchain = Toolchain.resolve(lookupCrossProperty("toolchain.", mainSpec, versionStrg), mainSpec, qtDir, osInfo.arch());
												if(toolchain!=null) {
													specProperties.setProperty(Toolchain.PROPERTY, toolchain.id());
													specProperties.setProperty(Toolchain.TOOLS_PROPERTY, toolchain.id());
													if(toolchain.kind==Toolchain.Kind.llvm_mingw)
														specProperties.setProperty("qtjambi.compiler", "llvm-mingw-w64");
													else if(toolchain.kind==Toolchain.Kind.mingw)
														specProperties.setProperty("qtjambi.compiler", "mingw-w64");
												}
												String javaHome = lookupCrossProperty("java.home.", mainSpec, versionStrg);
												if(javaHome==null)
													javaHome = TestLauncher.create(getProject(), runsTests(), prefix->lookupCrossProperty(prefix, mainSpec, versionStrg), mainSpec, versionStrg, qtDir, osInfo.arch());
												if(javaHome!=null) {
													specProperties.setProperty("test.jvm", javaHome);
													if(TestLauncher.isSshTestHost(prefix->lookupCrossProperty(prefix, mainSpec, versionStrg)))
														specProperties.setProperty(TestLauncher.REMOTE_TEST_PROPERTY, "true");
												}
											}
										}
										// a kit needs qmake or, for Qt 6, the files describing it (QtKitFiles; built with CMake then)
										if(crossHost==null && QtKitFiles.query(qtDir)==null) switch(osInfo.os()) {
										case Windows:
											if(!new java.io.File(new java.io.File(qtDir, "bin"), "qmake.exe").exists()
													&& !new java.io.File(new java.io.File(qtDir, "bin"), "qmake.bat").exists()) {
												continue;
											}
											break;
										default:
											if(!new java.io.File(new java.io.File(qtDir, "bin"), "qmake").exists()) {
												continue;
											}
											break;
										}
										specProperties.setProperty("QTDIR", dir);
										specProperties.setProperty("qtjambi.qtdir", dir);
										if(containsTestReport)
											specProperties.setProperty("skip.report", "true");
										for(String target : targets) {
											if(!target.equals(Targets.TESTS_REPORT)) {
												CallTarget ct = (CallTarget) getProject().createTask("antcall");
												ct.setOwningTarget(getOwningTarget());
												ct.init();
												ct.bindToOwner(this);
												ct.setInheritAll(false);
												ct.setTarget(target);
												Property param = ct.createParam();
												param.setName("qtjambi.osinfo");
												OSInfo info = OSInfo.initializeNewOSInfo();
												param.setValue(info.id);
												if(crossOS!=null) {
													if(crossArch==null)
														crossArch = info.arch();
													info.setCrossCompilation(crossOS, crossArch);
												}
												for(Object key : specProperties.keySet()) {
													if(specProperties.get(key)!=null) {
														param = ct.createParam();
														param.setName(key.toString());
														param.setValue(specProperties.get(key));
													}
												}
												ct.execute();
											}
										}
										versionProperties.setProperty("skip-generate", "true");
										versionProperties.setProperty("skip-java-build", "true");
										lastProperties = specProperties;
									}
								}
							}
						}
						if(containsTestReport && lastProperties!=null) {
							CallTarget ct = (CallTarget) getProject().createTask("antcall");
							ct.setOwningTarget(getOwningTarget());
							ct.init();
							ct.bindToOwner(this);
							ct.setInheritAll(false);
							ct.setTarget(Targets.TESTS_REPORT);
							lastProperties.setProperty("skip.report", "false");
							Property param = ct.createParam();
							param.setName("qtjambi.osinfo");
							param.setValue(OSInfo.initializeNewOSInfo().id);
							for(Object key : lastProperties.keySet()) {
								if(lastProperties.get(key)!=null) {
									param = ct.createParam();
									param.setName(key.toString());
									param.setValue(lastProperties.get(key));
								}
							}
							ct.execute();
						}
						return;
					}
				}else {
					throw new BuildException(base+" is not a directory");
				}
			}
			for(String target : targets) {
				CallTarget ct = (CallTarget) getProject().createTask("antcall");
				ct.setOwningTarget(getOwningTarget());
				ct.init();
				ct.bindToOwner(this);
				ct.setInheritAll(false);
				ct.setTarget(target);
				Property param = ct.createParam();
				param.setName("qtjambi.osinfo");
				param.setValue(OSInfo.initializeNewOSInfo().id);
				ct.execute();
			}
		}
	}
	
	private Properties platformProperties;

	/**
	 * Build environment settings from build.properties, tests.properties and the optional platform.properties
	 * (later files override earlier ones), see {@link PlatformProperties}.
	 */
	private Properties platformProperties() {
		if(platformProperties==null)
			platformProperties = PlatformProperties.load(getProject());
		return platformProperties;
	}

	/**
	 * Looks up &lt;prefix&gt;&lt;crossSpec&gt; with platform and version selectors
	 * in the ant properties and build.properties, tests.properties, platform.properties,
	 * see {@link PlatformProperties#lookup(org.apache.tools.ant.Project, Properties, String, String, String)}.
	 */
	private String lookupCrossProperty(String prefix, String crossSpec, String versionStrg) {
		return PlatformProperties.lookup(getProject(), platformProperties(), prefix, crossSpec, versionStrg);
	}

	/** Qt kit of this machine (used for the host tools such as the generator). */
	private static File nativeKit(File versionDir, Compiler compiler, int[] iVersion, OSInfo osInfo) {
		File qtDir = null;
		switch(osInfo.os()) {
		case MacOS:
			qtDir = new File(versionDir, iVersion[0]<6 ? "clang_64" : "macos");
			break;
		case Windows:
			if(compiler==null) {
				// default: MSVC if Visual Studio is installed, otherwise LLVM-MinGW whose compiler comes with Qt (Qt/Tools)
				String arch = osInfo.arch()==Architecture.arm64 ? "arm64" : "x64";
				qtDir = new File(versionDir, "msvc2022_" + (arch.equals("arm64") ? "arm64" : "64"));
				if(!qtDir.exists())
					qtDir = new File(versionDir, qtDir.getName().replace("msvc2022", "msvc2019"));
				if(!qtDir.isDirectory() || !Toolchain.isMsvcAvailable(arch)) {
					File llvmKit = new File(versionDir, "llvm-mingw_64");
					boolean llvmUsable;
					try {
						llvmUsable = llvmKit.isDirectory() && Toolchain.resolve(null, "windows-llvm-mingw-x64", llvmKit, osInfo.arch())!=null;
					} catch (BuildException e) {
						llvmUsable = false;
					}
					if(llvmUsable)
						qtDir = llvmKit;
				}
			}else switch(compiler) {
			case MinGW_W64:
				qtDir = new File(versionDir, "mingw_64");
				if(!qtDir.isDirectory() && new File(versionDir, "mingw81_64").isDirectory())
					qtDir = new File(versionDir, "mingw81_64");
				break;
			case LLVM_MinGW_W64:
				qtDir = new File(versionDir, "llvm-mingw_64");
				break;
			default:
				qtDir = new File(versionDir, compiler.name().endsWith("_arm64") ? "msvc2022_arm64" : "msvc2022_64");
				break;
			}
			if(!qtDir.exists() && qtDir.getName().startsWith("msvc2022"))
				qtDir = new File(versionDir, qtDir.getName().replace("msvc2022", "msvc2019"));
			break;
		default:
			if(osInfo.os().isUnixLike())
				qtDir = new File(versionDir, osInfo.arch()==Architecture.arm64 ? "gcc_arm64" : "gcc_64");
			break;
		}
		return qtDir;
	}

	/** Finds the Qt kit (e.g. C:\Qt\6.12.0\mingw_64) of a build configuration for a Qt version (major.minor). */
	private File findQtKit(String spec, String versionStrg) {
		String kit;
		switch(spec) {
		case "windows-x64": kit = "msvc2022_64"; break;
		case "windows-arm64": kit = "msvc2022_arm64"; break;
		case "windows-mingw-x64": kit = "mingw_64"; break;
		case "windows-llvm-mingw-x64": kit = "llvm-mingw_64"; break;
		case "linux-x64": kit = "gcc_64"; break;
		case "linux-arm64": kit = "gcc_arm64"; break;
		default: return null;
		}
		String base = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(getProject()), "qtbase");
		if(base==null || base.isEmpty()) {
			File root = QtLocator.findWindowsQtRoot();
			base = root==null ? "C:\\Qt" : root.getAbsolutePath();
		}
		File[] versionDirs = new File(base).listFiles(f->f.isDirectory() && (f.getName().equals(versionStrg) || f.getName().startsWith(versionStrg+".")));
		if(versionDirs==null || versionDirs.length==0)
			return new File(kit);
		Arrays.sort(versionDirs, (a,b)->{
			String[] va = a.getName().split("\\."), vb = b.getName().split("\\.");
			for(int i=0; i<Math.min(va.length, vb.length); ++i) {
				try {
					int c = Integer.compare(Integer.parseInt(va[i]), Integer.parseInt(vb[i]));
					if(c!=0)
						return c;
				}catch(NumberFormatException e) {
					return va[i].compareTo(vb[i]);
				}
			}
			return Integer.compare(va.length, vb.length);
		});
		return new File(versionDirs[versionDirs.length-1], kit);
	}

	/** Internal: prefix of the target Qt when building with a generated qt.conf. */
	private static final String TARGET_PREFIX = "qtjambi.internal.target.prefix";

	/** Prefix of the Qt the build target uses: the target Qt (sysroot) or the prefix of qmake. */
	private static String qtPrefix(String qmakePrefix, Properties specProperties) {
		String target = specProperties.getProperty(TARGET_PREFIX);
		if(target!=null) {
			specProperties.remove(TARGET_PREFIX);
			return target;
		}
		return qmakePrefix;
	}

	/**
	 * QtJambi version of a Qt version (major.minor.patch, the name of the version directory) as determined by
	 * InitializeBuildTask: the patch number is releases.properties' current minus the entry of major.minor.0.
	 */
	private String qtJambiVersion(int major, int minor) {
		int patch = 0;
		File file = new File(getProject().getBaseDir(), "releases.properties");
		if(file.isFile()) {
			Properties releases = new Properties();
			try(java.io.InputStream in = new java.io.FileInputStream(file)) {
				releases.load(in);
				String start = releases.getProperty(major + "." + minor + ".0", "");
				if(!start.isEmpty())
					patch = Math.max(0, Math.max(0, Integer.parseInt(releases.getProperty("current", "0").trim())) - Integer.parseInt(start.trim()));
			} catch (java.io.IOException | NumberFormatException e) {
				patch = 0;
			}
		}
		return major + "." + minor + "." + patch;
	}

	/**
	 * qt.conf letting the host's qmake build for a target Qt (e.g. arm64 Qt in a sysroot).
	 * @param targetPrefix prefix of the target Qt
	 * @param hostPrefix prefix of the Qt whose qmake runs
	 */
	static String targetQtConf(String targetPrefix, String hostPrefix, String mkspec, String hostQtdir, String version) {
		StringBuilder sb = new StringBuilder();
		sb.append("[Paths]\n");
		sb.append("Prefix=").append(targetPrefix).append('\n');
		for(String entry : Arrays.asList("Headers=include", "Libraries=lib", "LibraryExecutables=libexec", "Binaries=bin",
				"Plugins=plugins", "QmlImports=qml", "ArchData=.", "Data=.", "Translations=translations", "Tests=tests", "Settings=etc/xdg")) {
			sb.append(entry).append('\n');
		}
		if(hostQtdir!=null) {
			sb.append("Documentation=").append(hostQtdir).append("/Docs/Qt-").append(version).append('\n');
			sb.append("Examples=").append(hostQtdir).append("/Examples/Qt-").append(version).append('\n');
		}
		sb.append("TargetSpec=").append(mkspec).append('\n');
		sb.append("HostPrefix=").append(hostPrefix).append('\n');
		sb.append("HostBinaries=bin\n");
		sb.append("HostLibraries=lib\n");
		sb.append("HostLibraryExecutables=libexec\n");
		sb.append("HostData=").append(targetPrefix).append('\n');
		return sb.toString();
	}

	/** Whether the called targets run unit tests (then missing test JDKs are downloaded). */
	private boolean runsTests() {
		for(String target : targets) {
			if(Targets.isTestRunTarget(target))
				return true;
		}
		return false;
	}

	/** Whether all called targets only run unit tests. */
	private boolean testsOnlyRun() {
		if(targets.isEmpty())
			return false;
		for(String target : targets) {
			if(!Targets.isTestRunTarget(target))
				return false;
		}
		return true;
	}

	/** Whether &lt;major.minor.*&gt;/distribute/native contains qtjambi-native-&lt;spec&gt;-*.jar for the Qt version. */
	private boolean hasDeployedBuild(String spec, int[] iVersion) {
		String prefix = iVersion[0] + "." + iVersion[1] + ".";
		for(File dir : deployedVersionDirs()) {
			if(!dir.getName().startsWith(prefix))
				continue;
			File[] jars = new File(dir, "distribute" + File.separator + "native").listFiles((d,n)->n.startsWith("qtjambi-native-" + spec + "-") && n.endsWith(".jar"));
			if(jars!=null && jars.length>0)
				return true;
		}
		return false;
	}

	/** Whether a Qt installation (Qt installer root or qmake) is available on this machine. */
	private static boolean isQtInstalled(OSInfo osInfo) {
		if(osInfo.os()==OSInfo.OperationSystem.Windows)
			return QtLocator.findWindowsQtRoot()!=null || Util.TRY_LOCATE_EXEC("qmake.exe", "", "")!=null;
		for(String dir : Arrays.asList("/opt/Qt", "/Library/Qt", System.getProperty("user.home") + "/Qt")) {
			if(new File(dir).isDirectory())
				return true;
		}
		for(String qmake : Arrays.asList("qmake6", "qmake-qt6", "qmake")) {
			File file = Util.TRY_LOCATE_EXEC(qmake, "", "");
			if(file!=null && file.exists())
				return true;
		}
		return false;
	}

	/** Build version directories (x.y.z) of this tree containing deployed jars. */
	private List<File> deployedVersionDirs() {
		List<File> result = new ArrayList<>();
		File[] dirs = getProject().getBaseDir().listFiles(f->f.isDirectory() && f.getName().matches("\\d+\\.\\d+\\.\\d+") && new File(f, "distribute" + File.separator + "native").isDirectory());
		if(dirs!=null) {
			Arrays.sort(dirs);
			result.addAll(Arrays.asList(dirs));
		}
		return result;
	}

	/** Qt versions (major.minor) with deployed jars. */
	private List<String> deployedVersions() {
		Set<String> versions = new java.util.LinkedHashSet<>();
		for(File dir : deployedVersionDirs()) {
			String[] v = dir.getName().split("\\.");
			versions.add(v[0] + "." + v[1]);
		}
		return new ArrayList<>(versions);
	}

	/**
	 * Configurations with deployed native jars (qtjambi-native-&lt;spec&gt;-*.jar) selected by -Dplatform;
	 * without -Dplatform the first deployed configuration of this machine (Windows: msvc, llvm-mingw, mingw).
	 */
	private List<String> deployedConfs(PlatformSelection selection, OSInfo osInfo) {
		Set<String> deployed = new java.util.LinkedHashSet<>();
		for(File dir : deployedVersionDirs()) {
			for(String spec : PlatformSelection.SPECS.keySet()) {
				File[] jars = new File(dir, "distribute" + File.separator + "native").listFiles((d,n)->n.startsWith("qtjambi-native-" + spec + "-") && n.endsWith(".jar"));
				if(jars!=null && jars.length>0)
					deployed.add(spec);
			}
		}
		List<String> nativeSpecs;
		switch(osInfo.os()) {
		case Windows:
			nativeSpecs = osInfo.arch()==Architecture.arm64
					? Arrays.asList("windows-arm64")
					: Arrays.asList("windows-x64", "windows-llvm-mingw-x64", "windows-mingw-x64");
			break;
		case MacOS:
			nativeSpecs = Arrays.asList("macos");
			break;
		default:
			nativeSpecs = Arrays.asList(osInfo.arch()==Architecture.arm64 ? "linux-arm64" : "linux-x64");
			break;
		}
		String nativeSpec = null;
		for(String spec : nativeSpecs) {
			if(deployed.contains(spec)) {
				nativeSpec = spec;
				break;
			}
		}
		List<String> result = new ArrayList<>();
		for(String spec : deployed) {
			boolean isNative = spec.equals(nativeSpec);
			if(selection==null ? isNative : selection.matches(spec, isNative))
				result.add(spec);
		}
		if(selection!=null) { // in the order of -Dplatform
			final String _nativeSpec = nativeSpec;
			result.sort((a,b)->Integer.compare(selection.position(a, a.equals(_nativeSpec)), selection.position(b, b.equals(_nativeSpec))));
		}
		return result;
	}

	private boolean isCrossHostConfigured(String crossSpec, int[] iVersion) {
		// a host usable on this machine (wsl: only on Windows)
		return CrossHost.parse(lookupCrossProperty("host.", crossSpec, String.format("%1$s.%2$s", iVersion[0], iVersion[1])))!=null;
	}

	private List<String> targets = new ArrayList<>();

	public void setTargets(String targets) {
		this.targets.clear();
		this.targets.addAll(Arrays.asList(targets.split("[[ ]\\,\\;]")));
	}

	private boolean debugBuild;
	private boolean debugOnly;

	/**
	 * true: configurations with release and debug Qt (Windows/MSVC) build debug_and_release; only: they build debug
	 * alone and all other configurations are skipped (native.debug); see Constants.QTJAMBI_DEBUG_BUILD.
	 */
	public void setDebug(String debug) {
		this.debugOnly = Constants.QTJAMBI_DEBUG_BUILD_ONLY.equals(debug);
		this.debugBuild = this.debugOnly || Project.toBoolean(debug);
	}

	/** Setting (-D or platform.properties) making all targets (all, build, compile, native, ...) behave as debug="true". */
	static final String BUILD_DEBUG_PROPERTY = "build.debug";

	/**
	 * build.debug=true: the targets without debug attribute build debug_and_release as well (Windows/MSVC with debug
	 * Qt), e.g. ant all; not for Maven targets, whose release builds never contain the debug build.
	 */
	private boolean debugBuildRequested() {
		if(!Project.toBoolean(PlatformProperties.lookup(getProject(), BUILD_DEBUG_PROPERTY, null, null)))
			return false;
		String invoked = getProject().getProperty("ant.project.invoked-targets");
		if(invoked!=null) {
			for(String target : invoked.split("\\s*,\\s*")) {
				if(Targets.isMavenTarget(target.trim()))
					return false;
			}
		}
		return true;
	}

	/** Configurations built with MSVC, the only ones with a debug build (Constants.QTJAMBI_DEBUG_BUILD). */
	private static boolean hasDebugBuild(String spec) {
		return "windows-x64".equals(spec) || "windows-arm64".equals(spec);
	}
}
