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

import static io.qt.tools.ant.IdeProjectModel.esc;
import static io.qt.tools.ant.IdeProjectModel.mkdirs;
import static io.qt.tools.ant.IdeProjectModel.writeText;

import java.io.File;
import java.io.IOException;
import java.io.StringReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import javax.xml.parsers.DocumentBuilderFactory;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NodeList;
import org.xml.sax.InputSource;

import io.qt.tools.ant.IdeProjectModel.ModuleInfo;

/**
 * Writes Eclipse projects from the modules registered by {@link IdeModuleTask} (see {@link IdeProjectModel}),
 * one project per module in {@code <dir>/<name>}, to be imported into a workspace
 * (File, Import, Existing Projects into Workspace):
 * <ul>
 * <li>{@code .project} - Java project, the source folders as linked folders with absolute paths</li>
 * <li>{@code .classpath} - source folders with the exclusions of the Ant build, project dependencies
 *     (on the module path for modular projects), libraries, JRE of an execution environment</li>
 * <li>{@code .settings/org.eclipse.jdt.core.prefs} - source, compliance and target like the Ant build
 *     (-source/-target, no --release); {@code .settings/org.eclipse.core.resources.prefs} - UTF-8</li>
 * <li>{@code *.launch} - from the IntelliJ run configuration templates (Application, JUnit)</li>
 * </ul>
 * Projects and launch configurations of earlier runs which are no longer part of the build are removed.
 */
public class EclipseProjectTask extends Task {

	private static final String GENERATED_LIST = "qtjambi-generated-eclipse.txt";

	@Override
	public void execute() throws BuildException {
		if (dir == null)
			throw new BuildException("eclipse-project: 'dir' is not set.");
		List<ModuleInfo> modules = IdeProjectModel.take(this, dir, "Eclipse");
		if (modules == null)
			return;
		try {
			write(modules);
		} catch (IOException e) {
			throw new BuildException(e);
		}
	}

	private void write(List<ModuleInfo> modules) throws IOException {
		mkdirs(dir);
		Set<String> generated = new LinkedHashSet<>();
		Map<String, ModuleInfo> byName = new LinkedHashMap<>();
		for (ModuleInfo m : modules) {
			byName.put(m.name, m);
			File projectDir = new File(dir, m.name);
			Map<String, File> links = linkNames(m);
			writeText(new File(projectDir, ".project"), projectFile(m, links));
			writeText(new File(projectDir, ".classpath"), classpathFile(m, links, modules));
			writeText(new File(projectDir, ".settings/org.eclipse.jdt.core.prefs"), jdtPrefs(m));
			writeText(new File(projectDir, ".settings/org.eclipse.core.resources.prefs"),
					"eclipse.preferences.version=1\nencoding/<project>=UTF-8\n");
			generated.add(m.name + "/");
		}
		List<Launch> launches = new ArrayList<>();
		if (runConfigurations != null && runConfigurations.isDirectory()) {
			for (IdeProjectModel.RunConfiguration rc : IdeProjectModel.runConfigurations(this, runConfigurations, platform, modules)) {
				Launch launch = parse(rc, byName);
				if (launch == null)
					continue;
				String file = launch.module.name + "/" + rc.fileName.replaceAll("\\.xml$", "") + ".launch";
				writeText(new File(dir, file), launchFile(launch));
				generated.add(file);
				launches.add(launch);
			}
		}
		removeObsolete(generated);
		writeText(new File(dir, GENERATED_LIST), String.join("\n", generated) + "\n");
		if (vscode)
			writeVSCode(launches);
		log("Eclipse projects written to " + dir + ": " + modules.size() + " projects, " + launches.size() + " launch configurations"
				+ (vscode ? " (also as VS Code launch configurations in .vscode)" : ""), Project.MSG_INFO);
	}

	/** A run configuration template (IntelliJ format) read for the launch configurations. */
	private static class Launch {
		String name;
		boolean junit;
		ModuleInfo module;
		final Map<String, String> options = new LinkedHashMap<>();
		/** Environment as given by the template (IntelliJ: replaces the variables). */
		final Map<String, String> env = new LinkedHashMap<>();
	}

	/**
	 * VS Code (Java extensions, which import the Eclipse projects of the folder): .vscode/launch.json with the
	 * applications, .vscode/settings.json with the test configuration ("java.test.config") of the JUnit templates.
	 * Files without the generated marker are the user's own and stay untouched.
	 */
	private void writeVSCode(List<Launch> launches) throws IOException {
		File vscodeDir = new File(dir, ".vscode");
		StringBuilder launch = new StringBuilder();
		launch.append(VSCODE_MARKER).append("\n{\n  \"version\": \"0.2.0\",\n  \"configurations\": [\n");
		List<String> entries = new ArrayList<>();
		List<String> tests = new ArrayList<>();
		for (Launch l : launches) {
			String projectDir = "${workspaceFolder}/" + l.module.name;
			StringBuilder e = new StringBuilder();
			e.append("{\"name\": ").append(json(l.name));
			if (l.junit) {
				// the test runner runs the tests of the project; one JVM for all like Eclipse
				e.append(", \"workingDirectory\": ").append(json(projectDir));
			} else {
				e.append(", \"type\": \"java\", \"request\": \"launch\"");
				e.append(", \"mainClass\": ").append(json((l.module.modular ? l.module.name + "/" : "") + l.options.getOrDefault("MAIN_CLASS_NAME", "")));
				e.append(", \"projectName\": ").append(json(l.module.name));
				e.append(", \"cwd\": ").append(json(projectDir));
				e.append(", \"shortenCommandLine\": \"argfile\"");
				String args = vscodeMacros(l.options.getOrDefault("PROGRAM_PARAMETERS", ""), projectDir);
				if (!args.isEmpty())
					e.append(", \"args\": ").append(json(args));
			}
			String vmArgs = vscodeMacros(l.options.getOrDefault("VM_PARAMETERS", ""), projectDir);
			if (!vmArgs.isEmpty())
				e.append(", \"vmArgs\": ").append(json(vmArgs));
			if (!l.env.isEmpty()) {
				e.append(", \"env\": {");
				boolean first = true;
				for (Map.Entry<String, String> v : l.env.entrySet()) {
					String value = vscodeMacros(v.getValue(), projectDir);
					if (v.getKey().equals("PATH"))
						value = value + File.pathSeparator + "${env:PATH}";
					e.append(first ? "" : ", ").append(json(v.getKey())).append(": ").append(json(value));
					first = false;
				}
				e.append('}');
			}
			e.append('}');
			(l.junit ? tests : entries).add(e.toString());
		}
		appendJsonList(launch, entries);
		launch.append("  ]\n}\n");
		writeVSCodeFile(new File(vscodeDir, "launch.json"), launch.toString());
		StringBuilder settings = new StringBuilder();
		settings.append(VSCODE_MARKER).append("\n{\n  \"java.import.gradle.enabled\": false,\n  \"java.import.maven.enabled\": false,\n");
		settings.append("  \"java.test.config\": [\n");
		appendJsonList(settings, tests);
		settings.append("  ]\n}\n");
		writeVSCodeFile(new File(vscodeDir, "settings.json"), settings.toString());
	}

	/** IntelliJ path macros in VS Code terms: $MODULE_DIR$ is the project folder, $PROJECT_DIR$ the workspace folder. */
	private static String vscodeMacros(String value, String projectDir) {
		return value.replace("$MODULE_DIR$", projectDir).replace("$PROJECT_DIR$", "${workspaceFolder}");
	}

	private static final String VSCODE_MARKER = "// generated by ant eclipse from the QtJambi run configuration templates; regenerate instead of editing";

	private void writeVSCodeFile(File file, String text) throws IOException {
		if (file.isFile() && !new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8).startsWith(VSCODE_MARKER)) {
			log("VS Code: " + file + " not written, it is not a generated one.", Project.MSG_WARN);
			return;
		}
		writeText(file, text);
	}

	private static void appendJsonList(StringBuilder sb, List<String> items) {
		for (int i = 0; i < items.size(); i++)
			sb.append("    ").append(items.get(i)).append(i + 1 < items.size() ? ",\n" : "\n");
	}

	private static String json(String s) {
		StringBuilder sb = new StringBuilder("\"");
		for (char c : s.toCharArray()) {
			switch (c) {
			case '"': sb.append("\\\""); break;
			case '\\': sb.append("\\\\"); break;
			case '\n': sb.append("\\n"); break;
			case '\r': sb.append("\\r"); break;
			case '\t': sb.append("\\t"); break;
			default:
				if (c < 0x20)
					sb.append(String.format("\\u%04x", (int) c));
				else
					sb.append(c);
			}
		}
		return sb.append('"').toString();
	}

	/** Linked folder names of the source folders: the folder name, made unique by its parent folders. */
	private Map<String, File> linkNames(ModuleInfo m) {
		Map<String, File> result = new LinkedHashMap<>();
		for (File root : m.sourceDirs) {
			if (!root.isDirectory()) {
				log("Project " + m.name + ": source folder " + root + " does not exist.", Project.MSG_VERBOSE);
				continue;
			}
			String name = root.getName();
			File parent = root.getParentFile();
			while (result.containsKey(name) && parent != null) {
				name = parent.getName() + "-" + name;
				parent = parent.getParentFile();
			}
			for (int i = 2; result.containsKey(name); i++)
				name = root.getName() + "-" + i;
			result.put(name, root);
		}
		return result;
	}

	private String projectFile(ModuleInfo m, Map<String, File> links) {
		StringBuilder sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<projectDescription>\n");
		sb.append("\t<name>").append(esc(m.name)).append("</name>\n");
		sb.append("\t<comment>generated by ant eclipse from the QtJambi build files</comment>\n");
		sb.append("\t<projects>\n\t</projects>\n");
		sb.append("\t<buildSpec>\n\t\t<buildCommand>\n\t\t\t<name>org.eclipse.jdt.core.javabuilder</name>\n\t\t\t<arguments>\n\t\t\t</arguments>\n\t\t</buildCommand>\n\t</buildSpec>\n");
		sb.append("\t<natures>\n\t\t<nature>org.eclipse.jdt.core.javanature</nature>\n\t</natures>\n");
		sb.append("\t<linkedResources>\n");
		for (Map.Entry<String, File> link : links.entrySet()) {
			sb.append("\t\t<link>\n\t\t\t<name>").append(esc(link.getKey())).append("</name>\n\t\t\t<type>2</type>\n\t\t\t<location>")
					.append(esc(path(link.getValue()))).append("</location>\n\t\t</link>\n");
		}
		sb.append("\t</linkedResources>\n</projectDescription>\n");
		return sb.toString();
	}

	private String classpathFile(ModuleInfo m, Map<String, File> links, List<ModuleInfo> modules) {
		StringBuilder sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<classpath>\n");
		// Eclipse understands the Ant patterns of the build (relative to the source folder)
		Set<String> exclusions = new LinkedHashSet<>();
		exclusions.add("build.xml");
		exclusions.add("build.properties");
		exclusions.add("pom.xml");
		if (!m.modular)
			exclusions.add("module-info.java");
		for (String ex : m.excludes) {
			ex = ex.replace('\\', '/');
			if (ex.endsWith("/"))
				ex += "**";
			exclusions.add(ex);
		}
		String excluding = String.join("|", exclusions);
		for (Map.Entry<String, File> link : links.entrySet()) {
			sb.append("\t<classpathentry kind=\"src\" path=\"").append(esc(link.getKey())).append('"');
			// class path modules: only the given top level package folders of a source root with module-info.java
			// (e.g. io of src/java/autotests, not its android folder)
			if (!m.modular && !m.packages.isEmpty() && new File(link.getValue(), "module-info.java").isFile()) {
				List<String> including = new ArrayList<>();
				for (String p : m.packages)
					including.add(p + "/**");
				sb.append(" including=\"").append(esc(String.join("|", including))).append('"');
			}
			sb.append(" excluding=\"").append(esc(excluding)).append("\"/>\n");
		}
		sb.append("\t<classpathentry kind=\"con\" path=\"org.eclipse.jdt.launching.JRE_CONTAINER");
		if (jre != null && !jre.isEmpty())
			sb.append("/org.eclipse.jdt.internal.debug.ui.launcher.StandardVMType/").append(esc(jre));
		sb.append('"').append(m.modular ? ">\n\t\t<attributes>\n\t\t\t<attribute name=\"module\" value=\"true\"/>\n\t\t</attributes>\n\t</classpathentry>\n" : "/>\n");
		for (ModuleInfo dep : IdeProjectModel.dependencies(this, m, modules)) {
			// exported: the module path of a module needs the transitively required modules, too
			sb.append("\t<classpathentry combineaccessrules=\"false\" exported=\"true\" kind=\"src\" path=\"/").append(esc(dep.name)).append('"');
			if (m.modular && dep.modular)
				sb.append(">\n\t\t<attributes>\n\t\t\t<attribute name=\"module\" value=\"true\"/>\n\t\t</attributes>\n\t</classpathentry>\n");
			else
				sb.append("/>\n");
		}
		for (String lib : m.libraries) {
			IdeProjectModel.Library library = IdeProjectModel.library(lib, resourcesdir, antHome, "eclipse-project");
			for (File jar : library.jars) {
				sb.append("\t<classpathentry kind=\"lib\" path=\"").append(esc(path(jar))).append('"');
				if (library.sources != null && library.jars.indexOf(jar) == 0)
					sb.append(" sourcepath=\"").append(esc(path(library.sources))).append('"');
				sb.append("/>\n");
			}
		}
		sb.append("\t<classpathentry kind=\"output\" path=\"bin\"/>\n</classpath>\n");
		return sb.toString();
	}

	private String jdtPrefs(ModuleInfo m) {
		String source = eclipseVersion(m.languageLevel != null ? m.languageLevel : languageLevel);
		String target = eclipseVersion(m.languageLevel != null ? m.languageLevel : bytecodeTarget);
		StringBuilder sb = new StringBuilder();
		sb.append("eclipse.preferences.version=1\n");
		sb.append("org.eclipse.jdt.core.compiler.codegen.targetPlatform=").append(target).append('\n');
		sb.append("org.eclipse.jdt.core.compiler.compliance=").append(source).append('\n');
		sb.append("org.eclipse.jdt.core.compiler.source=").append(source).append('\n');
		// like the Ant build: -source/-target against the JDK in use, no --release
		sb.append("org.eclipse.jdt.core.compiler.release=disabled\n");
		sb.append("org.eclipse.jdt.core.compiler.problem.assertIdentifier=error\n");
		sb.append("org.eclipse.jdt.core.compiler.problem.enumIdentifier=error\n");
		return sb.toString();
	}

	/**
	 * Reads an IntelliJ run configuration (Application or JUnit); null for other types or a module that is not
	 * part of the project.
	 */
	private Launch parse(IdeProjectModel.RunConfiguration rc, Map<String, ModuleInfo> byName) {
		Element configuration;
		try {
			Document doc = DocumentBuilderFactory.newInstance().newDocumentBuilder().parse(new InputSource(new StringReader(rc.text)));
			NodeList configurations = doc.getElementsByTagName("configuration");
			if (configurations.getLength() == 0)
				return null;
			configuration = (Element) configurations.item(0);
		} catch (Exception e) {
			log("Run configuration " + rc.fileName + " skipped: " + e, Project.MSG_WARN);
			return null;
		}
		String type = configuration.getAttribute("type");
		Launch launch = new Launch();
		launch.junit = "JUnit".equals(type);
		if (!launch.junit && !"Application".equals(type)) {
			log("Run configuration " + rc.fileName + " skipped: type " + type + " has no Eclipse counterpart.", Project.MSG_VERBOSE);
			return null;
		}
		String module = IdeProjectModel.moduleOf(rc);
		launch.module = module == null ? null : byName.get(module);
		if (launch.module == null)
			return null;
		launch.name = configuration.getAttribute("name");
		if (launch.name.isEmpty())
			launch.name = rc.fileName.replaceAll("\\.xml$", "");
		NodeList optionNodes = configuration.getElementsByTagName("option");
		for (int i = 0; i < optionNodes.getLength(); i++) {
			Element option = (Element) optionNodes.item(i);
			if (option.getParentNode() == configuration && option.hasAttribute("value"))
				launch.options.put(option.getAttribute("name"), option.getAttribute("value"));
		}
		NodeList envNodes = configuration.getElementsByTagName("env");
		for (int i = 0; i < envNodes.getLength(); i++) {
			Element e = (Element) envNodes.item(i);
			launch.env.put(e.getAttribute("name"), e.getAttribute("value"));
		}
		return launch;
	}

	/** The Eclipse launch configuration of a run configuration. */
	private String launchFile(Launch launch) {
		boolean junit = launch.junit;
		ModuleInfo m = launch.module;
		Map<String, String> options = new LinkedHashMap<>();
		for (Map.Entry<String, String> o : launch.options.entrySet())
			options.put(o.getKey(), macros(o.getValue()));
		Map<String, String> env = new LinkedHashMap<>();
		for (Map.Entry<String, String> e : launch.env.entrySet()) {
			String value = macros(e.getValue());
			// keep the system's PATH (always defined; ${env_var:...} of an undefined variable may fail the launch)
			if (e.getKey().equals("PATH"))
				value = value + File.pathSeparator + "${env_var:PATH}";
			env.put(e.getKey(), value);
		}
		StringBuilder sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\"?>\n");
		sb.append("<launchConfiguration type=\"").append(junit ? "org.eclipse.jdt.junit.launchconfig" : "org.eclipse.jdt.launching.localJavaApplication").append("\">\n");
		sb.append("    <booleanAttribute key=\"org.eclipse.debug.core.appendEnvironmentVariables\" value=\"true\"/>\n");
		if (!env.isEmpty()) {
			sb.append("    <mapAttribute key=\"org.eclipse.debug.core.environmentVariables\">\n");
			for (Map.Entry<String, String> e : env.entrySet())
				sb.append("        <mapEntry key=\"").append(esc(e.getKey())).append("\" value=\"").append(esc(e.getValue())).append("\"/>\n");
			sb.append("    </mapAttribute>\n");
		}
		sb.append("    <listAttribute key=\"org.eclipse.debug.core.MAPPED_RESOURCE_PATHS\">\n        <listEntry value=\"/").append(esc(m.name)).append("\"/>\n    </listAttribute>\n");
		sb.append("    <listAttribute key=\"org.eclipse.debug.core.MAPPED_RESOURCE_TYPES\">\n        <listEntry value=\"4\"/>\n    </listAttribute>\n");
		if (junit) {
			// Eclipse runs all tests of the container in one JVM (IntelliJ: one JVM per class)
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.junit.CONTAINER\" value=\"=").append(esc(m.name)).append("\"/>\n");
			sb.append("    <booleanAttribute key=\"org.eclipse.jdt.junit.KEEPRUNNING_ATTR\" value=\"false\"/>\n");
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.junit.TEST_KIND\" value=\"org.eclipse.jdt.junit.loader.junit5\"/>\n");
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.MAIN_TYPE\" value=\"\"/>\n");
		} else {
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.MAIN_TYPE\" value=\"").append(esc(options.getOrDefault("MAIN_CLASS_NAME", ""))).append("\"/>\n");
			if (m.modular)
				sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.MODULE_NAME\" value=\"").append(esc(m.name)).append("\"/>\n");
		}
		// shortened command line like IntelliJ's ARGS_FILE (long module and class paths on Windows)
		sb.append("    <booleanAttribute key=\"org.eclipse.jdt.launching.ATTR_ATTR_USE_ARGFILE\" value=\"true\"/>\n");
		String arguments = options.getOrDefault(junit ? "PARAMETERS" : "PROGRAM_PARAMETERS", "");
		if (!arguments.isEmpty())
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.PROGRAM_ARGUMENTS\" value=\"").append(esc(arguments)).append("\"/>\n");
		sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.PROJECT_ATTR\" value=\"").append(esc(m.name)).append("\"/>\n");
		String vmArguments = options.getOrDefault("VM_PARAMETERS", "");
		if (!vmArguments.isEmpty())
			sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.VM_ARGUMENTS\" value=\"").append(esc(vmArguments)).append("\"/>\n");
		String workingDirectory = options.getOrDefault("WORKING_DIRECTORY", "${project_loc}");
		sb.append("    <stringAttribute key=\"org.eclipse.jdt.launching.WORKING_DIRECTORY\" value=\"").append(esc(workingDirectory)).append("\"/>\n");
		sb.append("</launchConfiguration>\n");
		return sb.toString();
	}

	/** IntelliJ path macros in Eclipse terms: $MODULE_DIR$ is the project, $PROJECT_DIR$ the folder of the projects. */
	private String macros(String value) {
		return value.replace("$MODULE_DIR$", "${project_loc}").replace("$PROJECT_DIR$", path(dir));
	}

	/** Removes the projects and launch configurations of an earlier run which are no longer generated. */
	private void removeObsolete(Set<String> generated) throws IOException {
		File list = new File(dir, GENERATED_LIST);
		if (!list.isFile())
			return;
		for (String entry : Files.readAllLines(list.toPath(), StandardCharsets.UTF_8)) {
			entry = entry.trim();
			if (entry.isEmpty() || generated.contains(entry))
				continue;
			File f = new File(dir, entry);
			if (entry.endsWith("/")) {
				// a project of an earlier run: only its generated files and its output folder
				boolean removed = false;
				for (String name : new String[] {".project", ".classpath", ".settings/org.eclipse.jdt.core.prefs", ".settings/org.eclipse.core.resources.prefs"})
					removed |= new File(f, name).delete();
				deleteTree(new File(f, "bin"));
				new File(f, ".settings").delete();
				File[] rest = f.listFiles();
				if (rest == null || rest.length == 0)
					f.delete();
				if (removed)
					log("Removed obsolete project " + entry, Project.MSG_INFO);
			} else if (f.isFile() && f.delete()) {
				log("Removed obsolete launch configuration " + entry, Project.MSG_INFO);
			}
		}
	}

	private static void deleteTree(File f) {
		File[] children = f.listFiles();
		if (children != null) {
			for (File c : children)
				deleteTree(c);
		}
		f.delete();
	}

	/** Java version as Eclipse writes it: the feature number. */
	private static String eclipseVersion(String level) {
		return IdeProjectModel.javaVersion(level);
	}

	private static String path(File f) {
		return f.getAbsolutePath().replace('\\', '/');
	}

	private File dir;
	private boolean vscode = true;
	private String jre;
	private String languageLevel;
	private String bytecodeTarget;
	private File resourcesdir;
	private File antHome;
	private File runConfigurations;
	private String platform;

	/** Directory of the Eclipse projects (one subfolder per project). */
	public void setDir(File dir) {
		this.dir = dir;
	}
	/** false: no .vscode/launch.json and .vscode/settings.json for VS Code. */
	public void setVscode(boolean vscode) {
		this.vscode = vscode;
	}
	/** Execution environment of the JRE (e.g. JavaSE-25); empty: the workspace default JRE. */
	public void setJre(String jre) {
		this.jre = jre;
	}
	/** Java source level of the projects (source.java.version). */
	public void setLanguageLevel(String languageLevel) {
		this.languageLevel = languageLevel;
	}
	/** Bytecode target of the projects (minimum.java.version). */
	public void setBytecodeTarget(String bytecodeTarget) {
		this.bytecodeTarget = bytecodeTarget;
	}
	/** Folder with jsr305.jar, kotlin-annotations-jvm.jar and junit-platform (JUnit Platform). */
	public void setResourcesdir(File resourcesdir) {
		this.resourcesdir = resourcesdir;
	}
	/** Ant installation for the library 'ant'. */
	public void setAntHome(File antHome) {
		this.antHome = antHome;
	}
	/** Folder with the run configuration templates (IntelliJ format). */
	public void setRunConfigurations(File runConfigurations) {
		this.runConfigurations = runConfigurations;
	}
	/** Platform (windows, macos, linux): run configuration templates of this subfolder are added. */
	public void setPlatform(String platform) {
		this.platform = platform;
	}
}
