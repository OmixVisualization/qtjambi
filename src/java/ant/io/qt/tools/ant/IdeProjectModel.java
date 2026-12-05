/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.concurrent.ConcurrentHashMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * The IDE independent model of the IDE projects ({@link IdeaProjectTask}, {@link EclipseProjectTask}):
 * the modules registered by {@link IdeModuleTask} per project directory, their dependencies and the
 * run configuration templates (src/ide/idea/runConfigurations) with the Ant properties resolved.
 */
final class IdeProjectModel {
	private IdeProjectModel() {}

	/** Module data collected from the module build files. */
	static class ModuleInfo {
		String antModule;
		String name;
		boolean modular = true;
		String languageLevel;
		final List<File> sourceDirs = new ArrayList<>();
		final List<String> dependencies = new ArrayList<>();
		final List<String> libraries = new ArrayList<>();
		final List<String> excludes = new ArrayList<>();
		/** Class path modules: top level package folders of a source root with module-info.java (empty = all). */
		final List<String> packages = new ArrayList<>();
	}

	private static final Map<String, Map<String, ModuleInfo>> REGISTRY = new ConcurrentHashMap<>();

	private static String key(File dir) {
		try {
			return dir.getCanonicalPath();
		} catch (IOException e) {
			return dir.getAbsolutePath();
		}
	}

	static void register(File dir, ModuleInfo info) {
		Map<String, ModuleInfo> modules = REGISTRY.computeIfAbsent(key(dir), k -> Collections.synchronizedMap(new TreeMap<>()));
		modules.put(info.antModule, info);
	}

	/** Forgets the modules registered for the project directory. */
	static void reset(File dir) {
		REGISTRY.remove(key(dir));
	}

	/**
	 * Takes the modules registered for the project directory (they are forgotten).
	 * @return null and a warning if nothing to write: no modules, or no module qtjambi (e.g. a version
	 *         without generated sources)
	 */
	static List<ModuleInfo> take(Task task, File dir, String ide) {
		Map<String, ModuleInfo> registered = REGISTRY.remove(key(dir));
		if (registered == null || registered.isEmpty())
			throw new BuildException(ide + ": no modules registered for " + dir);
		synchronized (registered) {
			if (!registered.containsKey("qtjambi")) {
				task.log("No " + ide + " project written to " + dir + ": module qtjambi is not available (generate the sources first).", Project.MSG_WARN);
				return null;
			}
			return new ArrayList<>(registered.values());
		}
	}

	/**
	 * The modules a module depends on: its Ant dependencies, '*' = all other modules compiled as Java modules.
	 * Unknown dependencies are reported and skipped.
	 */
	static List<ModuleInfo> dependencies(Task task, ModuleInfo m, List<ModuleInfo> modules) {
		Map<String, ModuleInfo> byAntName = new LinkedHashMap<>();
		for (ModuleInfo other : modules)
			byAntName.put(other.antModule, other);
		List<ModuleInfo> deps = new ArrayList<>();
		for (String d : m.dependencies) {
			if ("*".equals(d)) {
				for (ModuleInfo other : modules) {
					if (other != m && other.modular && !deps.contains(other))
						deps.add(other);
				}
			} else {
				ModuleInfo dep = byAntName.get(d);
				if (dep == null) {
					task.log("Module " + m.name + ": dependency " + d + " is not part of the project.", Project.MSG_WARN);
				} else if (!deps.contains(dep)) {
					deps.add(dep);
				}
			}
		}
		return deps;
	}

	private static final Pattern MODULE_DECLARATION = Pattern.compile("(?:^|[;}\\s])(?:open\\s+)?module\\s+([\\w.]+)\\s*\\{");

	/** Name of the Java module declared in a module-info.java of the source folders. */
	static String javaModuleName(List<File> sourceDirs, String fallback) {
		for (File dir : sourceDirs) {
			File moduleInfo = new File(dir, "module-info.java");
			if (moduleInfo.isFile()) {
				try {
					String text = new String(Files.readAllBytes(moduleInfo.toPath()), StandardCharsets.UTF_8);
					// comments may contain the word "module" (e.g. usage hints)
					text = text.replaceAll("(?s)/\\*.*?\\*/", " ").replaceAll("//[^\\n]*", " ");
					Matcher m = MODULE_DECLARATION.matcher(text);
					if (m.find())
						return m.group(1);
				} catch (IOException e) {
					// fall back to the Ant module name
				}
			}
		}
		return fallback;
	}

	/** A project library: jars, sources jar and (ant) the folder of the jars. */
	static class Library {
		String name;
		final List<File> jars = new ArrayList<>();
		File sources;
		/** Folder whose jars form the library (ant), or null. */
		File jarDirectory;
	}

	/**
	 * The jars of a library name: jsr305, kotlin-annotations-jvm, junit5 (the JUnit Platform of
	 * &lt;resourcesdir&gt;/junit-platform with the Jupiter engine) and any other
	 * &lt;resourcesdir&gt;/&lt;name&gt;.jar, ant: the jars of &lt;ant.home&gt;/lib.
	 */
	static Library library(String lib, File resourcesdir, File antHome, String ide) {
		Library result = new Library();
		result.name = lib;
		switch (lib) {
		case "jsr305":
		case "kotlin-annotations-jvm":
			result.jars.add(new File(resourcesdir, lib + ".jar"));
			result.sources = sourcesJar(resourcesdir, lib + "-");
			break;
		case "junit5": {
			File platformDir = new File(resourcesdir, "junit-platform");
			// without a Vintage engine downloaded before the end of JUnit 4: it fails to load without junit.jar
			File[] platformJars = platformDir.listFiles((d, n) -> n.endsWith(".jar") && !n.endsWith("-sources.jar") && !n.startsWith("junit-vintage-engine-"));
			if (platformJars == null || platformJars.length == 0)
				throw new BuildException(ide + ": no JUnit Platform jars in " + platformDir + " (target -tests.platform.download).");
			List<File> sorted = new ArrayList<>();
			Collections.addAll(sorted, platformJars);
			Collections.sort(sorted);
			result.jars.addAll(sorted);
			result.sources = sourcesJar(platformDir, "junit-jupiter-api-");
			break;
		}
		case "ant":
			if (antHome == null)
				throw new BuildException(ide + ": 'anthome' is required for the library 'ant'.");
			result.jarDirectory = new File(antHome, "lib");
			File[] jars = result.jarDirectory.listFiles((d, n) -> n.endsWith(".jar"));
			if (jars != null) {
				List<File> sorted = new ArrayList<>();
				Collections.addAll(sorted, jars);
				Collections.sort(sorted);
				result.jars.addAll(sorted);
			}
			break;
		default:
			File jar = resourcesdir == null ? null : new File(resourcesdir, lib + ".jar");
			if (jar == null || !jar.isFile())
				throw new BuildException(ide + ": unknown library '" + lib + "' (no " + lib + ".jar in " + resourcesdir + ").");
			result.jars.add(jar);
			result.sources = sourcesJar(resourcesdir, lib + "-");
			break;
		}
		return result;
	}

	private static File sourcesJar(File resourcesdir, String prefix) {
		File[] jars = resourcesdir == null ? null : resourcesdir.listFiles((d, n) -> n.startsWith(prefix) && n.endsWith("-sources.jar"));
		return jars != null && jars.length > 0 ? jars[0] : null;
	}

	/** A run configuration template with the Ant properties resolved. */
	static class RunConfiguration {
		/** File name of the template. */
		String fileName;
		/** Text of the template, paths with '/'. */
		String text;
	}

	private static final Pattern EMPTY_ENV = Pattern.compile("[ \\t]*<env name=\"\"[^>]*/>[ \\t]*\\r?\\n?");
	private static final Pattern VALUE_ATTRIBUTE = Pattern.compile("(value|path)=\"([^\"]*)\"");
	private static final Pattern MODULE_REFERENCE = Pattern.compile("<module name=\"([^\"]+)\"");
	private static final Pattern UNRESOLVED = Pattern.compile("\\$\\{[^}]+\\}");

	/** The module a run configuration refers to (IntelliJ format), or null. */
	static String moduleOf(RunConfiguration rc) {
		Matcher m = MODULE_REFERENCE.matcher(rc.text);
		return m.find() ? m.group(1) : null;
	}

	/**
	 * Reads the run configuration templates (IntelliJ format) of the folder and of its subfolder named like the
	 * platform (windows, macos, linux): ${property} placeholders are replaced by the Ant properties, all paths are
	 * written with '/', environment variables with an empty name are removed and empty arguments dropped.
	 * Templates with unresolved properties or of modules that are not part of the project are skipped.
	 */
	static List<RunConfiguration> runConfigurations(Task task, File folder, String platform, List<ModuleInfo> modules) throws IOException {
		List<RunConfiguration> result = new ArrayList<>();
		if (folder == null || !folder.isDirectory())
			return result;
		List<File> templates = new ArrayList<>();
		File[] common = folder.listFiles((d, n) -> n.endsWith(".xml"));
		if (common != null)
			Collections.addAll(templates, common);
		if (platform != null && !platform.isEmpty()) {
			File[] specific = new File(folder, platform).listFiles((d, n) -> n.endsWith(".xml"));
			if (specific != null)
				Collections.addAll(templates, specific);
		}
		Set<String> moduleNames = new LinkedHashSet<>();
		for (ModuleInfo m : modules)
			moduleNames.add(m.name);
		for (File template : templates) {
			String text = new String(Files.readAllBytes(template.toPath()), StandardCharsets.UTF_8);
			text = task.getProject().replaceProperties(text);
			Matcher u = UNRESOLVED.matcher(text);
			if (u.find()) {
				task.log("Run configuration " + template.getName() + " skipped: unresolved property " + u.group(), Project.MSG_WARN);
				continue;
			}
			// IntelliJ recognizes path variables only before '/' (see README of the run configurations)
			text = text.replace('\\', '/');
			// platform values may be empty: remove such environment variables, collapse the arguments
			text = EMPTY_ENV.matcher(text).replaceAll("");
			Matcher va = VALUE_ATTRIBUTE.matcher(text);
			StringBuffer sb = new StringBuffer();
			while (va.find()) {
				String v = va.group(2).trim().replaceAll(" {2,}", " ");
				va.appendReplacement(sb, Matcher.quoteReplacement(va.group(1) + "=\"" + v + "\""));
			}
			va.appendTail(sb);
			RunConfiguration rc = new RunConfiguration();
			rc.fileName = template.getName();
			rc.text = sb.toString();
			String module = moduleOf(rc);
			if (module != null && !moduleNames.contains(module)) {
				task.log("Run configuration " + template.getName() + " skipped: module " + module + " is not part of the project.", Project.MSG_VERBOSE);
				continue;
			}
			result.add(rc);
		}
		return result;
	}

	static String esc(String s) {
		return s.replace("&", "&amp;").replace("\"", "&quot;").replace("<", "&lt;").replace(">", "&gt;");
	}

	static void mkdirs(File d) {
		if (!d.isDirectory() && !d.mkdirs())
			throw new BuildException("Unable to create " + d);
	}

	/** Writes UTF-8 with '\n' line ends; unchanged files are not touched (the IDEs reload changed files). */
	static void writeText(File file, String text) throws IOException {
		byte[] bytes = text.getBytes(StandardCharsets.UTF_8);
		if (file.isFile()) {
			byte[] old = Files.readAllBytes(file.toPath());
			if (java.util.Arrays.equals(old, bytes))
				return;
		}
		mkdirs(file.getParentFile());
		Files.write(file.toPath(), bytes);
	}

	/** Java version without "1." prefix; empty or null is 8. */
	static String javaVersion(String level) {
		String l = level == null ? "" : level.trim();
		if (l.startsWith("1."))
			l = l.substring(2);
		return l.isEmpty() ? "11" : l;
	}
}
