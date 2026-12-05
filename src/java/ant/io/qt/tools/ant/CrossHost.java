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
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

/**
 * A host running the Qt tools (qmake) of a cross compilation target, addressed by URL:
 * <ul>
 * <li><code>wsl:&lt;distribution&gt;</code> (or <code>wsl://&lt;distribution&gt;</code>) - Windows Subsystem for Linux</li>
 * <li><code>ssh:[user@]host[:port]</code> - reserved, not supported yet</li>
 * </ul>
 */
abstract class CrossHost {
	/** URL of the host running qmake, passed on to the build targets. */
	static final String PROPERTY = "qtjambi.crosshost";
	/** JDK on the host used as JAVA_HOME_TARGET. Auto-detected when empty. */
	static final String JAVA_HOME = "qtjambi.crosshost.javahome";
	/** Working directory on the host: a clone of this source tree (optional for WSL, which uses /mnt/&lt;drive&gt;). */
	static final String WORKDIR = "qtjambi.crosshost.workdir";

	/** Whether the working directory on the host is updated from here (workdir.sync=false: it is kept as it is). */
	static final String SYNC = "qtjambi.crosshost.sync";

	/**
	 * workdir.sync@&lt;spec&gt;[-&lt;version&gt;] or workdir.sync: true updates the host's working directory from this
	 * source tree, false never; null (not set) means automatically, i.e. only an empty or missing working directory
	 * is filled (cloned). Results are copied back either way.
	 */
	static Boolean syncSetting(Project project, String spec, String versionStrg) {
		String value = spec==null ? null : PlatformProperties.lookup(project, "workdir.sync.", spec, versionStrg);
		if(value==null)
			value = PlatformProperties.lookup(project, "workdir.sync", null, null);
		return value==null || value.trim().isEmpty() ? null : Boolean.valueOf(!"false".equalsIgnoreCase(value.trim()));
	}

	private static final Map<String,Boolean> automaticSync = new java.util.concurrent.ConcurrentHashMap<>();

	/**
	 * workdir.cleanup@&lt;spec&gt;[-&lt;version&gt;] or workdir.cleanup: true deletes the host's working directory
	 * after the ant run (also after a failed one); default false (kept for the next run).
	 */
	static boolean cleanupSetting(Project project, String spec, String versionStrg) {
		String value = spec==null ? null : PlatformProperties.lookup(project, "workdir.cleanup.", spec, versionStrg);
		if(value==null)
			value = PlatformProperties.lookup(project, "workdir.cleanup", null, null);
		return value!=null && "true".equalsIgnoreCase(value.trim());
	}

	/** Working directories to delete after the ant run, by url|workdir. */
	private static final Map<String,CrossHost> pendingCleanup = new java.util.LinkedHashMap<>();
	private static boolean cleanupHookInstalled;

	/**
	 * Marks this host's working directory for deletion after the ant run if workdir.cleanup is set for the
	 * configuration. Only directories named by {@link #workdirName(File)} for this source tree are deleted.
	 */
	void registerCleanup(Project project, String spec, String versionStrg) {
		if(sharesFileSystem() || !cleanupSetting(project, spec, versionStrg))
			return;
		if(!workdir.endsWith("/" + workdirName(localRoot))) {
			project.log("workdir.cleanup: " + url() + ":" + workdir + " is not the working directory of this source tree ("
					+ workdirName(localRoot) + "); not deleted", Project.MSG_WARN);
			return;
		}
		synchronized(pendingCleanup) {
			if(pendingCleanup.putIfAbsent(url() + "|" + workdir, this)==null)
				project.log("Working directory " + url() + ":" + workdir + " will be deleted after this ant run (workdir.cleanup)", Project.MSG_INFO);
			if(!cleanupHookInstalled) {
				cleanupHookInstalled = true;
				// fallback if the run is not finished by cleanupAfterRun (e.g. targets called without foreach-version)
				Runtime.getRuntime().addShutdownHook(new Thread(()->cleanupNow(null), "qtjambi-workdir-cleanup"));
			}
		}
	}

	/**
	 * Deletes the registered working directories when the ant run of the given (main) project finishes.
	 * Sub projects (antcall) inherit the listener, the deletion happens once at the end of the main build.
	 */
	static void cleanupAfterRun(Project mainProject) {
		if(mainProject.getReference("qtjambi.workdir.cleanup.listener")!=null)
			return;
		org.apache.tools.ant.BuildListener listener = new org.apache.tools.ant.BuildListener() {
			@Override public void buildFinished(org.apache.tools.ant.BuildEvent event) {
				if(event.getProject()==mainProject)
					cleanupNow(mainProject);
			}
			@Override public void buildStarted(org.apache.tools.ant.BuildEvent event) {}
			@Override public void targetStarted(org.apache.tools.ant.BuildEvent event) {}
			@Override public void targetFinished(org.apache.tools.ant.BuildEvent event) {}
			@Override public void taskStarted(org.apache.tools.ant.BuildEvent event) {}
			@Override public void taskFinished(org.apache.tools.ant.BuildEvent event) {}
			@Override public void messageLogged(org.apache.tools.ant.BuildEvent event) {}
		};
		mainProject.addReference("qtjambi.workdir.cleanup.listener", listener);
		mainProject.addBuildListener(listener);
	}

	private static void cleanupNow(Project project) {
		List<CrossHost> hosts;
		synchronized(pendingCleanup) {
			hosts = new java.util.ArrayList<>(pendingCleanup.values());
			pendingCleanup.clear();
		}
		for(CrossHost host : hosts) {
			String message = "Deleting working directory " + host.url() + ":" + host.workdir + " (workdir.cleanup)";
			if(project!=null)
				project.log(message, Project.MSG_INFO);
			else
				System.out.println(message);
			try {
				host.deleteWorkdir();
			}catch(RuntimeException e) {
				String failure = "Unable to delete " + host.url() + ":" + host.workdir + ": " + e.getMessage();
				if(project!=null)
					project.log(failure, Project.MSG_WARN);
				else
					System.err.println(failure);
			}
		}
	}

	/** Deletes the working directory on the host (rm -rf). */
	abstract void deleteWorkdir() throws BuildException;

	/**
	 * Whether the working directory is updated from here: as configured by workdir.sync, otherwise only if it is
	 * empty or missing. The automatic decision is taken once per working directory and build (before anything is copied).
	 */
	boolean resolveSync(Project project, String spec, String versionStrg) {
		Boolean setting = syncSetting(project, spec, versionStrg);
		if(setting!=null)
			return setting;
		if(workdir==null)
			return false;
		return automaticSync.computeIfAbsent(url() + "|" + workdir, key->{
			boolean empty = isWorkdirEmpty();
			if(project!=null)
				project.log("Working directory " + url() + ":" + workdir + (empty ? " is empty: filling it from this source tree"
						: " is not empty: not updated (workdir.sync=true updates it)"), Project.MSG_INFO);
			return empty;
		});
	}

	/** Whether the working directory on the host is missing or empty. */
	abstract boolean isWorkdirEmpty();

	/** Whether the working directory on the host is updated from here. */
	protected boolean sync = true;

	CrossHost withSync(boolean sync) {
		this.sync = sync;
		return this;
	}

	/** Working directory on the host corresponding to {@link #localRoot}, or null if the file system is shared. */
	protected String workdir;
	/** Local root directory (the project's base directory) mapped to {@link #workdir}. */
	protected File localRoot;

	/** Uses a working directory on the host as counterpart of the local root directory. */
	CrossHost withWorkdir(String workdir, File localRoot) {
		if(workdir!=null && !workdir.isEmpty()) {
			while(workdir.length()>1 && workdir.endsWith("/"))
				workdir = workdir.substring(0, workdir.length()-1);
			this.workdir = workdir;
			this.localRoot = localRoot.getAbsoluteFile();
		}
		return this;
	}

	/**
	 * The working directory of the local source tree on the host: &lt;base&gt;/{@link #workdirName(File)}.
	 * @param configured base directory on the host (workdir@&lt;spec&gt;, may be null): hosts that need a working
	 *        directory resolve relative paths and provide a default base; others share the file system without it
	 * @param localRoot the local source tree (the project's base directory)
	 * A missing directory is created when filled.
	 */
	String resolveWorkdir(String configured, File localRoot) {
		if(configured!=null)
			configured = configured.trim();
		return configured==null || configured.isEmpty() ? null : join(configured, workdirName(localRoot));
	}

	static String join(String base, String name) {
		while(base.length()>1 && base.endsWith("/"))
			base = base.substring(0, base.length()-1);
		return base + "/" + name;
	}

	/**
	 * Name of the working directory of a local source tree on a host: the name of the local directory plus a
	 * short id (8 hex digits of SHA-256 over this machine's name and the canonical local path), e.g.
	 * QtJambi_cmake-1a2b3c4d. Each source tree (clone) gets its own working directory, also when several machines
	 * use the same host, and the same tree finds its directory again without any stored state.
	 */
	static String workdirName(File localRoot) {
		File root = Util.makeCanonical(localRoot.getAbsolutePath());
		String path = root.getAbsolutePath();
		boolean windows = System.getProperty("os.name", "").toLowerCase().startsWith("windows");
		if(windows)
			path = path.toLowerCase();
		String machine = System.getenv(windows ? "COMPUTERNAME" : "HOSTNAME");
		if(machine==null || machine.isEmpty()) {
			try {
				machine = java.net.InetAddress.getLocalHost().getHostName();
			} catch (java.io.IOException e) {
				machine = "";
			}
		}
		String id;
		try {
			byte[] hash = java.security.MessageDigest.getInstance("SHA-256")
					.digest((machine.toLowerCase() + "|" + path).getBytes(java.nio.charset.StandardCharsets.UTF_8));
			StringBuilder hex = new StringBuilder();
			for(int i=0; i<4; ++i)
				hex.append(String.format("%02x", hash[i] & 0xff));
			id = hex.toString();
		} catch (java.security.NoSuchAlgorithmException e) {
			throw new BuildException(e);
		}
		String name = root.getName().isEmpty() ? "QtJambi" : root.getName().replaceAll("[^A-Za-z0-9._-]", "_");
		return name + "-" + id;
	}

	/** Whether the host sees the local files directly (no working directory to synchronize). */
	boolean sharesFileSystem() {
		return workdir==null;
	}

	/**
	 * Mirrors a local directory into the working directory on the host (no-op if the file system is shared).
	 * @param excludes rsync exclude patterns
	 */
	abstract void push(Project project, File localDir, List<String> excludes) throws BuildException;

	/**
	 * Copies a directory from the working directory on the host back to the local directory (no-op if shared).
	 * @param excludes rsync exclude patterns
	 */
	abstract void pull(Project project, File localDir, List<String> excludes) throws BuildException;

	/** Creates the counterpart of a local directory in the working directory on the host (no-op if shared). */
	abstract void mkdirs(File localDir) throws BuildException;

	/** Writes a text file on the host (e.g. a generated qt.conf). */
	abstract void writeFile(String hostPath, String content) throws BuildException;

	/** Additional qmake arguments of the current build target (e.g. -qtconf and sysroot flags). */
	static final String QMAKE_ARGS = "qtjambi.qmake.args";

	/** Generated qt.conf of the current build target: its local path (in the platform build directory), a line break, then its content. */
	static final String QTCONF = "qtjambi.qmake.qtconf";

	/**
	 * @return the additional qmake arguments (one per line in property qtjambi.qmake.args); a generated qt.conf
	 *         ({@link #QTCONF}) is (re)written first, since a clean may have deleted the build directory
	 */
	static List<String> qmakeArgs(Project project) {
		PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
		String qtconf = AntUtil.getPropertyAsString(propertyHelper, QTCONF);
		if(qtconf!=null) {
			int separator = qtconf.indexOf('\n');
			CrossHost host = separator>0 ? of(project) : null;
			if(host!=null) {
				File file = new File(qtconf.substring(0, separator));
				String content = qtconf.substring(separator+1);
				if(host.sharesFileSystem()) {
					try {
						java.nio.file.Files.createDirectories(file.getAbsoluteFile().getParentFile().toPath());
						// LF line endings for the host
						java.nio.file.Files.write(file.toPath(), content.replace("\r\n", "\n").getBytes(java.nio.charset.StandardCharsets.UTF_8));
					} catch (java.io.IOException e) {
						throw new BuildException("Unable to write " + file + ": " + e.getMessage(), e);
					}
				}else {
					host.writeFile(host.toHostPath(file.getAbsolutePath()), content);
				}
			}
		}
		String value = AntUtil.getPropertyAsString(propertyHelper, QMAKE_ARGS);
		List<String> args = new java.util.ArrayList<>();
		if(value!=null) {
			for(String arg : value.split("\\r?\\n")) {
				if(!arg.isEmpty())
					args.add(arg);
			}
		}
		return args;
	}

	/** Build outputs not copied back from the host (intermediate files). */
	static final List<String> BUILD_INTERMEDIATES = java.util.Arrays.asList("*.o", "*.obj", "Makefile*", ".qmake.stash", "moc_*", "*.moc", "qrc_*.cpp", "*.d");

	/** Copies the results of the platform build directory (libraries, plugins, ...) back from the host. */
	void pullBuildResults(Project project) throws BuildException {
		if(sharesFileSystem())
			return;
		String dir = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), "platformBuildDir");
		if(dir!=null && !dir.isEmpty())
			pull(project, new File(dir), BUILD_INTERMEDIATES);
	}

	/**
	 * Mirrors the sources (src) and generator output into the host's working directory,
	 * once per build target execution.
	 */
	void pushBuildInputs(Project project) throws BuildException {
		if(sharesFileSystem() || !sync || project.getReference(WORKDIR + ".pushed")!=null)
			return;
		PropertyHelper props = PropertyHelper.getPropertyHelper(project);
		push(project, new File(localRoot, "src"), java.util.Arrays.asList(".svn", ".git"));
		for(String property : java.util.Arrays.asList("qtjambi.generator.outputdir", "test.generator.outputdir", "commonBuildDir")) {
			String dir = AntUtil.getPropertyAsString(props, property);
			if(dir!=null && !dir.isEmpty())
				push(project, new File(dir), java.util.Collections.emptyList());
		}
		project.addReference(WORKDIR + ".pushed", Boolean.TRUE);
	}

	/**
	 * @return the host, or null if the URL is empty or the host is not usable on this machine
	 *         (WSL hosts are used on Windows only; elsewhere the configuration is built natively)
	 */
	static CrossHost parse(String url) throws BuildException {
		if(url==null || url.isEmpty())
			return null;
		int idx = url.indexOf(':');
		if(idx<=0)
			throw new BuildException("Invalid cross host URL (expected <scheme>:<address>, e.g. wsl:Ubuntu-22.04): " + url);
		String scheme = url.substring(0, idx).toLowerCase();
		String address = url.substring(idx+1);
		if(address.startsWith("//"))
			address = address.substring(2);
		while(address.endsWith("/"))
			address = address.substring(0, address.length()-1);
		if(address.isEmpty())
			throw new BuildException("Cross host URL without address: " + url);
		switch(scheme) {
		case "wsl":
			if(!System.getProperty("os.name", "").toLowerCase().startsWith("windows"))
				return null;
			return new Wsl(address);
		case "ssh":
			return new Ssh(address);
		default:
			throw new BuildException("Unknown cross host scheme '" + scheme + "': " + url);
		}
	}

	/** The host configured for the current build target, or null for local execution. */
	static CrossHost of(Project project) {
		PropertyHelper props = PropertyHelper.getPropertyHelper(project);
		CrossHost host = parse(AntUtil.getPropertyAsString(props, PROPERTY));
		if(host!=null) {
			host.withWorkdir(AntUtil.getPropertyAsString(props, WORKDIR), project.getBaseDir());
			host.withSync(!"false".equalsIgnoreCase(AntUtil.getPropertyAsString(props, SYNC)));
		}
		return host;
	}

	/** URL of this host, e.g. wsl:Ubuntu-22.04 */
	abstract String url();

	/** Windows path to the root of the host's file system (used to map qmake -query paths), or null. */
	abstract String fsroot();

	/**
	 * Wraps a command (first element is the executable on the host) to run on the host.
	 * Local paths in the arguments and in the environment values are converted to the host's paths.
	 * @param directory local working directory, may be null
	 * @param environment environment variables to set on the host, may be null
	 */
	abstract List<String> command(File directory, Map<String,String> environment, List<String> command);

	/** JDK on the host used as JAVA_HOME_TARGET for qmake/make, or null if none found. */
	abstract String javaHomeTarget(Project project);

	/** Vulkan SDK on the host (vulkan.home@&lt;spec&gt;), set by ForeachVersionTask. */
	static final String VULKAN_HOME = "qtjambi.crosshost.vulkan.home";

	/** Environment for build commands (qmake, make, cmake) on the host. */
	Map<String,String> buildEnvironment(Project project) {
		Map<String,String> env = new TreeMap<>();
		String javaHome = javaHomeTarget(project);
		if(javaHome!=null)
			env.put("JAVA_HOME_TARGET", javaHome);
		// VULKAN_HOME for configure.pri / the CMake build, VULKAN_SDK for Qt's Vulkan detection
		String vulkan = project==null ? null : AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), VULKAN_HOME);
		if(vulkan==null || vulkan.isEmpty())
			vulkan = providedVulkanHeaders(project);
		if(vulkan!=null && !vulkan.isEmpty()) {
			env.put("VULKAN_HOME", vulkan);
			env.put("VULKAN_SDK", vulkan);
		}
		return env;
	}

	/** Vulkan headers provided for a host (and sysroot): host path, or "" if the host has its own. */
	private static final Map<String,String> providedVulkan = new java.util.concurrent.ConcurrentHashMap<>();

	/**
	 * Without vulkan.home@&lt;spec&gt;: if the host has no Vulkan headers (in the sysroot of the target if any,
	 * otherwise in /usr/include or /usr/local/include), the Khronos headers of {@link VulkanHeaders} are
	 * provided here, copied into the working directory of the host (not needed for WSL on /mnt) and their
	 * path on the host is returned; null if the host has its own headers or they cannot be provided.
	 */
	private String providedVulkanHeaders(Project project) {
		if(project==null)
			return null;
		String sysroot = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), CMakeTask.CROSS_SYSROOT);
		String key = url() + "|" + workdir + "|" + (sysroot==null ? "" : sysroot);
		String result = providedVulkan.computeIfAbsent(key, k->{
			List<String> dirs = new java.util.ArrayList<>();
			if(sysroot!=null && !sysroot.isEmpty()) {
				dirs.add(sysroot + "/usr/include");
			}else {
				dirs.add("/usr/include");
				dirs.add("/usr/local/include");
			}
			for(String dir : dirs) {
				if(hostFileExists(dir + "/" + VulkanHeaders.PROBE))
					return "";
			}
			String local = VulkanHeaders.ensure(project);
			if(local==null)
				return "";
			File localDir = new File(local);
			if(!sharesFileSystem()) {
				if(!localDir.getAbsolutePath().toLowerCase().startsWith(localRoot.getAbsolutePath().toLowerCase())) {
					project.log("Vulkan headers " + localDir + " are outside of " + localRoot + ": not available on " + url(), Project.MSG_WARN);
					return "";
				}
				try {
					push(project, localDir, java.util.Collections.emptyList());
				} catch (BuildException e) {
					// no partial copy left behind on the host: the next run transfers them again
					String partial = toHostPath(localDir.getAbsolutePath());
					project.log("Unable to copy the Vulkan headers to " + url() + ":" + partial + ": " + e.getMessage(), Project.MSG_WARN);
					try {
						deleteOnHost(partial);
					} catch (BuildException e2) {
						project.log("Unable to delete the partial Vulkan headers " + url() + ":" + partial + ": " + e2.getMessage(), Project.MSG_WARN);
					}
					return "";
				}
			}
			String hostPath = toHostPath(localDir.getAbsolutePath());
			project.log("No Vulkan headers on " + url() + (sysroot==null || sysroot.isEmpty() ? "" : " in " + sysroot) + ": using " + hostPath, Project.MSG_INFO);
			return hostPath;
		});
		return result.isEmpty() ? null : result;
	}

	/** Whether a file exists on the host (host path). */
	abstract boolean hostFileExists(String hostPath);

	/**
	 * Whether the host answers a trivial command within the given time (used to choose among alternative hosts,
	 * see {@link PlatformProperties}); never prompts.
	 */
	abstract boolean isReachable(int timeoutSeconds);

	/** Exit code of a command whose output is discarded, -1 if it did not end in time or could not be started. */
	static int runQuietly(List<String> command, int timeoutSeconds) {
		File nul = new File(System.getProperty("os.name", "").toLowerCase().startsWith("windows") ? "NUL" : "/dev/null");
		try {
			Process process = new ProcessBuilder(command).redirectErrorStream(true).redirectOutput(ProcessBuilder.Redirect.to(nul)).start();
			process.getOutputStream().close();
			if(!process.waitFor(timeoutSeconds, java.util.concurrent.TimeUnit.SECONDS)) {
				process.destroyForcibly();
				return -1;
			}
			return process.exitValue();
		} catch (java.io.IOException e) {
			return -1;
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			return -1;
		}
	}

	/** Deletes a file or directory tree on the host (host path; symbolic links themselves, not their targets). */
	abstract void deleteOnHost(String hostPath) throws BuildException;

	/** Converts a local path (or a text containing local paths) to the host's path form. */
	abstract String toHostPath(String text);

	/**
	 * Place on the host to install a missing JDK.
	 * @param spec build configuration determining the architecture, or null for the host's own architecture
	 */
	abstract JdkProvider.Target jdkTarget(String spec);

	/**
	 * Determines the path of qmake on the host.
	 * @param qmake explicitly given path to qmake (system Qt), may be null
	 * @param qtPath directory containing Qt: either the Qt prefix (with bin/qmake)
	 *        or the installer root (e.g. /opt/Qt) containing &lt;version&gt;/&lt;kit&gt;/bin/qmake, may be null
	 * @param version full Qt version (e.g. 6.12.0)
	 * @param kit Qt kit directory name (e.g. gcc_64)
	 * @return path to qmake on the host or null if not found
	 */
	abstract String findQMake(String qmake, String qtPath, String version, String kit);

	@Override
	public String toString() {
		return url();
	}
}
