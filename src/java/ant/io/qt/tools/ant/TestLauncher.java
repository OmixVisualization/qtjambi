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
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.Charset;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Properties;
import java.util.function.Function;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;

/**
 * Creates the executable used as JVM for the unit tests of a build configuration (replaces java-*.bat wrappers).
 * <p>Configuration (platform.properties, keys &lt;name&gt;@&lt;spec&gt; with platform and version selectors, see PlatformProperties):
 * <ul>
 * <li><code>test.host</code> - cross host running the tests (default: host)</li>
 * <li><code>test.javahome</code> - JDK running the tests (on the test host); default on the build host: host.javahome,
 *     otherwise the JDK of javac on the host's PATH</li>
 * <li><code>test.qtdir</code> - Qt on the test host (installer root, &lt;version&gt;/&lt;kit&gt; is appended from QT_VERSION);
 *     sets QML2_IMPORT_PATH, QT_PLUGIN_PATH and QTWEBENGINEPROCESS_PATH</li>
 * <li><code>test.env</code> - additional environment variables on the test host, separated by blanks (${VAR} is replaced by the local environment)</li>
 * </ul>
 * For Windows MinGW configurations the toolchain's runtime directory is put on PATH.
 */
final class TestLauncher {
	private TestLauncher() {}

	/**
	 * Ant property set for a configuration tested on an ssh host: the tests run there as release tests from the
	 * deployment (the jars of distribute), since the host needs neither Qt nor a compiler then (src/java/autotests/build.xml).
	 */
	static final String REMOTE_TEST_PROPERTY = "qtjambi.test.remote";

	/** Java feature version of a version text (1.8 → 8, 25 → 25), or the default. */
	static int feature(String version, int defaultValue) {
		if(version==null || version.trim().isEmpty())
			return defaultValue;
		String[] parts = version.trim().split("\\.");
		try {
			int first = Integer.parseInt(parts[0]);
			return first==1 && parts.length>1 ? Integer.parseInt(parts[1]) : first;
		} catch (NumberFormatException e) {
			return defaultValue;
		}
	}

	/** Whether the tests of a configuration run on an ssh host (test.host, otherwise host). */
	static boolean isSshTestHost(Function<String,String> lookup) {
		String hostUrl = lookup.apply("test.host.");
		if(hostUrl==null)
			hostUrl = lookup.apply("host.");
		return hostUrl!=null && hostUrl.trim().startsWith("ssh:");
	}

	/**
	 * @param lookup returns the value of &lt;prefix&gt;&lt;spec&gt;[-&lt;version&gt;] or null
	 * @return path to the test JVM executable or null to use the default
	 */
	static String create(Project project, boolean provideJdk, Function<String,String> lookup, String spec, String versionStrg, File qtKitDir, OSInfo.Architecture hostArch) throws BuildException {
		if(spec!=null && spec.startsWith("android"))
			return null; // no test JVM: AndroidTestTask runs the tests on a device (test.host: on another machine)
		String hostUrl = lookup.apply("test.host.");
		String buildHostUrl = lookup.apply("host.");
		// the tests run on the build host: no test.host or the same as host
		boolean onBuildHost = hostUrl==null || (buildHostUrl!=null && hostUrl.trim().equals(buildHostUrl.trim()));
		// working directory of the test host: test.workdir, or workdir if the tests run on the build host
		String workdir = lookup.apply("test.workdir.");
		if(hostUrl==null) {
			hostUrl = buildHostUrl;
			if(workdir==null)
				workdir = lookup.apply("workdir.");
		}
		CrossHost host = CrossHost.parse(hostUrl); // null if not usable here (wsl: on Windows only)
		// an ssh test host is only contacted when tests run: a build without test run needs no launcher
		if(host instanceof Ssh && !provideJdk)
			return null;
		if(host!=null)
			workdir = host.resolveWorkdir(workdir, project!=null ? project.getBaseDir() : new File(".")); // ssh: default ~/<name of this tree>-<id>
		String javaHome = lookup.apply("test.javahome.");
		// without test.javahome the tests on the build host run with the JDK of the build (host.javahome), not with
		// whatever javac the host has on its PATH (e.g. the distribution's OpenJDK in WSL)
		if(javaHome==null && host!=null && onBuildHost)
			javaHome = lookup.apply("host.javahome.");
		// a configured JDK (test.javahome, or host.javahome on the build host) is used as it is
		boolean configuredJdk = javaHome!=null;
		if(javaHome!=null && provideJdk) {
			// ssh: a missing JDK is copied into the host's working directory
			if(host instanceof Ssh && workdir!=null && project!=null)
				host.withWorkdir(workdir, project.getBaseDir());
			// download the test JDK if it is missing
			javaHome = JdkProvider.ensure(project, javaHome, host!=null ? host.jdkTarget(spec) : JdkProvider.local(spec));
		}
		File dir = new File(System.getProperty("java.io.tmpdir"), "qtjambi-launchers");
		dir.mkdirs();
		String baseName = "java-" + spec + (versionStrg==null ? "" : "-" + versionStrg);
		File launcher = new File(dir, baseName + ".bat");
		String localJava = new File(System.getProperty("java.home"), "bin\\java.exe").getAbsolutePath();
		try {
			if(host!=null) {
				if(javaHome==null)
					javaHome = host.javaHomeTarget(null);
				// ssh host without test.javahome: the JDK found there must have the architecture of the configuration
				// (Windows on ARM also runs x64 JDKs, with which QtJambi would load windows-x64 libraries); otherwise
				// a Temurin JDK of this JVM's version and the configuration's architecture is copied to the host
				if(host instanceof Ssh && provideJdk && !configuredJdk) {
					String arch = javaHome==null ? null : ((Ssh)host).javaArch(javaHome);
					boolean arm64 = spec.endsWith("arm64");
					boolean matches = arch!=null && (arm64 ? (arch.equals("aarch64") || arch.equals("arm64")) : (arch.equals("amd64") || arch.equals("x86_64")));
					if(!matches) {
						if(project!=null && workdir!=null)
							host.withWorkdir(workdir, project.getBaseDir());
						// the newest JDK up to this JVM's version that exists for the host (not every vendor builds every
						// version for every platform, e.g. Windows on ARM: Temurin 21 and 23, Microsoft and Zulu also 25),
						// per version Temurin, Microsoft, Zulu; at least the minimum Java version of QtJambi
						JdkProvider.Target target = host.jdkTarget(spec);
						int maxFeature = feature(System.getProperty("java.specification.version"), 21);
						int minFeature = feature(project==null ? null : project.getProperty("minimum.java.version"), 8);
						String jdk = JdkProvider.newestJdk(project, maxFeature, minFeature, target);
						if(jdk==null)
							throw new BuildException("JDK " + (javaHome==null ? "(none)" : javaHome + " (" + arch + ")") + " on " + host.url() + " does not fit " + spec
									+ " and there is no JDK " + minFeature + " to " + maxFeature + " (Temurin, Microsoft, Zulu) for " + target.os() + "/" + target.arch()
									+ ": specify test.javahome." + spec);
						if(project!=null)
							project.log("JDK " + (javaHome==null ? "(none)" : javaHome + " (" + arch + ")") + " on " + host.url() + " does not fit " + spec
									+ ": providing " + jdk + " (the newest JDK up to " + maxFeature + " for " + target.os() + "/" + target.arch()
									+ "; specify test.javahome." + spec + " to choose one)");
						javaHome = JdkProvider.ensure(project, jdk, target);
					}
				}
				if(javaHome==null)
					throw new BuildException("No JDK found on " + host.url() + " for testing " + spec + ". Specify test.javahome." + spec);
				Properties config = new Properties();
				config.setProperty("host", host.url());
				// the system of an ssh host, determined once here instead of by each of the parallel launchers
				if(host instanceof Ssh)
					config.setProperty("windows", Boolean.toString(((Ssh)host).isWindowsHost()));
				// Windows ssh host: tests in the interactive session of the logged-on user (default), false: session 0
				String interactive = lookup.apply("test.interactive.");
				if(interactive!=null)
					config.setProperty("interactive", interactive.trim());
				config.setProperty("javahome", javaHome);
				config.setProperty("spec", spec);
				if(workdir!=null) {
					config.setProperty("workdir", workdir);
					// the test inputs (jars of distribute, test class path) are results of this build: always copied to the host
					// (changed files only), unless workdir.sync=false; the rule "only an empty working directory is filled"
					// applies to the clone of the source tree, not to them (the working directory may hold a provided JDK)
					Boolean syncSetting = project==null ? null : CrossHost.syncSetting(project, spec, versionStrg);
					if(project!=null)
						host.withWorkdir(workdir, project.getBaseDir());
					boolean sync = project!=null && (syncSetting==null || syncSetting);
					if(project!=null)
						host.registerCleanup(project, spec, versionStrg);
					config.setProperty("sync", Boolean.toString(sync));
					config.setProperty("localroot", (project!=null ? project.getBaseDir() : new File(".")).getAbsolutePath());
					// identifies this ant run: inputs are synchronized once per run
					config.setProperty("session", Long.toString(System.currentTimeMillis()));
				}
				String qtdir = lookup.apply("test.qtdir.");
				if(qtdir!=null) {
					config.setProperty("qtdir", qtdir);
					config.setProperty("kit", qtKitDir!=null ? qtKitDir.getName() : (spec.endsWith("arm64") ? "gcc_arm64" : "gcc_64"));
				}
				String env = lookup.apply("test.env.");
				if(env!=null)
					config.setProperty("env", env);
				File configFile = new File(dir, baseName + ".properties");
				try(FileOutputStream fos = new FileOutputStream(configFile)){
					config.store(fos, "Test launcher configuration for " + spec);
				}
				File classes = new File(TestLauncher.class.getProtectionDomain().getCodeSource().getLocation().toURI());
				File antJar = new File(BuildException.class.getProtectionDomain().getCodeSource().getLocation().toURI());
				writeBatch(launcher,
						"\"" + localJava + "\" -cp \"" + classes.getAbsolutePath() + File.pathSeparator + antJar.getAbsolutePath() + "\" " + CrossHostLauncher.class.getName() + " \"" + configFile.getAbsolutePath() + "\" %*");
				return launcher.getAbsolutePath();
			}
			if(!spec.startsWith("windows-")) {
				// tests on a Unix-like machine
				String env = lookup.apply("test.env.");
				String qtdir = lookup.apply("test.qtdir.");
				if(javaHome==null && env==null && qtdir==null)
					return null;
				String java = javaHome==null ? new File(System.getProperty("java.home"), "bin/java").getAbsolutePath() : new File(javaHome, "bin/java").getAbsolutePath();
				if(env==null && qtdir==null)
					return java;
				List<String> lines = new ArrayList<>();
				lines.add("#!/bin/sh");
				if(javaHome!=null)
					lines.add("export JAVA_HOME='" + javaHome + "'");
				if(qtdir!=null) {
					String kit = qtKitDir!=null ? qtKitDir.getName() : (spec.endsWith("arm64") ? "gcc_arm64" : "gcc_64");
					String dirExpr = qtdir + "/${QT_VERSION}/" + kit;
					lines.add("export QML2_IMPORT_PATH=\"" + dirExpr + "/qml\"");
					lines.add("export QT_PLUGIN_PATH=\"" + dirExpr + "/plugins\"");
					lines.add("export QTWEBENGINEPROCESS_PATH=\"" + dirExpr + "/libexec/QtWebEngineProcess\"");
				}
				if(env!=null) {
					for(String entry : env.trim().split("\\s+")) {
						int idx = entry.indexOf('=');
						if(idx>0)
							lines.add("export " + entry.substring(0, idx) + "=\"" + entry.substring(idx+1) + "\"");
					}
				}
				lines.add("exec '" + java + "' \"$@\"");
				File script = new File(dir, baseName + ".sh");
				Files.write(script.toPath(), lines, StandardCharsets.UTF_8);
				script.setExecutable(true);
				return script.getAbsolutePath();
			}
			String runtimePath;
			try {
				Toolchain toolchain = Toolchain.resolve(lookup.apply("toolchain."), spec, qtKitDir, hostArch);
				runtimePath = toolchain==null ? null : toolchain.runtimePath();
			} catch (BuildException e) {
				// no compiler installed (e.g. tests from deployed jars): run without toolchain runtime on PATH
				if(project!=null)
					project.log("No toolchain runtime for testing " + spec + ": " + e.getMessage(), Project.MSG_WARN);
				runtimePath = null;
			}
			if(runtimePath==null && javaHome==null)
				return null;
			String java = javaHome==null ? localJava : new File(javaHome, "bin\\java.exe").getAbsolutePath();
			if(runtimePath==null)
				return java;
			writeBatch(launcher,
					"set \"PATH=" + runtimePath + ";%PATH%\"",
					"\"" + java + "\" %*");
			return launcher.getAbsolutePath();
		} catch (IOException | java.net.URISyntaxException e) {
			throw new BuildException("Unable to create test launcher " + launcher, e);
		}
	}

	private static void writeBatch(File file, String... lines) throws IOException {
		List<String> content = new ArrayList<>();
		content.add("@echo off");
		content.addAll(Arrays.asList(lines));
		Files.write(file.toPath(), content, Charset.defaultCharset());
	}

	private static final Pattern VARIABLE = Pattern.compile("\\$\\{([^}]+)\\}");

	/** Replaces ${VAR} by the value of the local environment variable VAR. */
	static String substitute(String value) {
		Matcher matcher = VARIABLE.matcher(value);
		StringBuffer sb = new StringBuffer();
		while(matcher.find()) {
			String replacement = System.getenv(matcher.group(1));
			matcher.appendReplacement(sb, Matcher.quoteReplacement(replacement==null ? "" : replacement));
		}
		matcher.appendTail(sb);
		return sb.toString();
	}

	/** Reads the launcher configuration and builds the host environment. */
	static Map<String,String> environment(Properties config) {
		Map<String,String> env = new LinkedHashMap<>();
		String javaHome = config.getProperty("javahome");
		if(javaHome!=null)
			env.put("JAVA_HOME", javaHome);
		String qtRoot = config.getProperty("qtdir");
		if(qtRoot!=null) {
			String qtVersion = System.getenv("QT_VERSION");
			String qtdir = qtVersion==null || qtVersion.isEmpty() ? qtRoot : qtRoot + "/" + qtVersion + "/" + config.getProperty("kit");
			env.put("QML2_IMPORT_PATH", qtdir + "/qml");
			env.put("QT_PLUGIN_PATH", qtdir + "/plugins");
			env.put("QTWEBENGINEPROCESS_PATH", qtdir + "/libexec/QtWebEngineProcess");
		}
		String extra = config.getProperty("env", "").trim();
		if(!extra.isEmpty()) {
			for(String entry : extra.split("\\s+")) {
				int idx = entry.indexOf('=');
				if(idx>0)
					env.put(entry.substring(0, idx), substitute(entry.substring(idx+1)));
			}
		}
		return env;
	}

	static Properties load(File file) throws IOException {
		Properties config = new Properties();
		try(FileInputStream fis = new FileInputStream(file)){
			config.load(fis);
		}
		return config;
	}
}
