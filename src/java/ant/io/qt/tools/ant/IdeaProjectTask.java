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
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;

import javax.xml.parsers.DocumentBuilderFactory;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;

import io.qt.tools.ant.IdeProjectModel.ModuleInfo;

/**
 * Writes an IntelliJ IDEA project from the modules registered by {@link IdeModuleTask} (see {@link IdeProjectModel}):
 * <ul>
 * <li>{@code modules/<name>.iml} - one module per registered module with absolute paths</li>
 * <li>{@code .idea/modules.xml, misc.xml, compiler.xml, encodings.xml, libraries/*.xml}</li>
 * <li>{@code .idea/runConfigurations/*.xml} - from templates with ${property} placeholders</li>
 * </ul>
 * Components IntelliJ added to misc.xml itself (e.g. ExcludeFromValidation) are kept.
 */
public class IdeaProjectTask extends Task {

	@Override
	public void execute() throws BuildException {
		if (dir == null)
			throw new BuildException("idea-project: 'dir' is not set.");
		List<ModuleInfo> modules = IdeProjectModel.take(this, dir, "IntelliJ IDEA");
		if (modules == null)
			return;
		try {
			write(modules);
		} catch (IOException e) {
			throw new BuildException(e);
		}
	}

	private void write(List<ModuleInfo> modules) throws IOException {
		File ideaDir = new File(dir, ".idea");
		File modulesDir = new File(dir, "modules");
		mkdirs(ideaDir);
		mkdirs(modulesDir);

		Set<String> usedLibraries = new LinkedHashSet<>();
		List<String> excludeFromCompile = new ArrayList<>();
		Map<String, String> moduleTargets = new TreeMap<>();
		Set<String> writtenImls = new LinkedHashSet<>();

		for (ModuleInfo m : modules) {
			List<String> deps = new ArrayList<>();
			for (ModuleInfo dep : IdeProjectModel.dependencies(this, m, modules))
				deps.add(dep.name);
			usedLibraries.addAll(m.libraries);
			if (m.languageLevel != null)
				moduleTargets.put(m.name, bytecodeTarget(m.languageLevel));

			StringBuilder sb = new StringBuilder();
			sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
			sb.append("<module type=\"JAVA_MODULE\" version=\"4\">\n");
			sb.append("  <component name=\"NewModuleRootManager\"");
			if (m.languageLevel != null)
				sb.append(" LANGUAGE_LEVEL=\"").append(languageLevelId(m.languageLevel)).append('"');
			sb.append(" inherit-compiler-output=\"true\">\n");
			sb.append("    <exclude-output />\n");
			for (File root : m.sourceDirs) {
				if (!root.isDirectory()) {
					log("Module " + m.name + ": source folder " + root + " does not exist.", Project.MSG_VERBOSE);
					continue;
				}
				String url = url(root);
				sb.append("    <content url=\"").append(esc(url)).append("\">\n");
				if (!m.modular && new File(root, "module-info.java").isFile()) {
					// IntelliJ detects a module-info.java in a source root even if an exclude pattern hides it
					// and then compiles against the module path. Class path modules therefore get one source
					// folder per top level package folder, so module-info.java is outside of all source folders.
					File[] children = root.listFiles();
					List<File> sorted = new ArrayList<>();
					if (children != null)
						Collections.addAll(sorted, children);
					Collections.sort(sorted);
					for (File child : sorted) {
						if (child.isDirectory()) {
							if (!m.packages.isEmpty() && !m.packages.contains(child.getName()))
								continue;
							sb.append("      <sourceFolder url=\"").append(esc(url(child))).append("\" isTestSource=\"false\" packagePrefix=\"")
									.append(esc(child.getName())).append("\" />\n");
						} else if (child.getName().endsWith(".java") && !child.getName().equals("module-info.java")) {
							log("Module " + m.name + ": " + child + " is not compiled (Java file in the root of a class path module).", Project.MSG_WARN);
						}
					}
				} else {
					sb.append("      <sourceFolder url=\"").append(esc(url)).append("\" isTestSource=\"false\" />\n");
				}
				Set<String> patterns = new LinkedHashSet<>();
				patterns.add("build.xml");
				patterns.add("build.properties");
				patterns.add("pom.xml");
				if (!m.modular)
					patterns.add("module-info.java");
				for (String ex : m.excludes) {
					appendExclude(m, root, url, ex.replace('\\', '/'), patterns, sb, excludeFromCompile);
				}
				for (String p : patterns)
					sb.append("      <excludePattern pattern=\"").append(esc(p)).append("\" />\n");
				sb.append("    </content>\n");
			}
			sb.append("    <orderEntry type=\"inheritedJdk\" />\n");
			sb.append("    <orderEntry type=\"sourceFolder\" forTests=\"false\" />\n");
			for (String d : deps) {
				// exported: the module path of a module needs the transitively required modules, too
				sb.append("    <orderEntry type=\"module\" module-name=\"").append(esc(d)).append("\" exported=\"\" />\n");
			}
			for (String l : m.libraries)
				sb.append("    <orderEntry type=\"library\" name=\"").append(esc(l)).append("\" level=\"project\" />\n");
			sb.append("  </component>\n");
			sb.append("</module>\n");
			String imlName = m.name + ".iml";
			writeText(new File(modulesDir, imlName), sb.toString());
			writtenImls.add(imlName);
		}
		// remove modules of earlier runs which are no longer part of the build
		File[] oldImls = modulesDir.listFiles((d, n) -> n.endsWith(".iml"));
		if (oldImls != null) {
			for (File f : oldImls) {
				if (!writtenImls.contains(f.getName()) && f.delete())
					log("Removed obsolete module " + f.getName(), Project.MSG_INFO);
			}
		}

		// .idea/modules.xml
		StringBuilder sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<project version=\"4\">\n  <component name=\"ProjectModuleManager\">\n    <modules>\n");
		for (String iml : writtenImls) {
			String p = "$PROJECT_DIR$/modules/" + iml;
			sb.append("      <module fileurl=\"file://").append(esc(p)).append("\" filepath=\"").append(esc(p)).append("\" />\n");
		}
		sb.append("    </modules>\n  </component>\n</project>\n");
		writeText(new File(ideaDir, "modules.xml"), sb.toString());

		// .idea/misc.xml (keeps components IntelliJ added itself)
		File misc = new File(ideaDir, "misc.xml");
		String kept = keptComponents(misc, "ProjectRootManager");
		sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<project version=\"4\">\n");
		sb.append(kept);
		sb.append("  <component name=\"ProjectRootManager\" version=\"2\" languageLevel=\"").append(languageLevelId(languageLevel))
				.append("\" project-jdk-name=\"").append(esc(jdk)).append("\" project-jdk-type=\"JavaSDK\">\n");
		sb.append("    <output url=\"file://$PROJECT_DIR$/out\" />\n  </component>\n</project>\n");
		writeText(misc, sb.toString());

		// .idea/compiler.xml
		sb = new StringBuilder();
		sb.append("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<project version=\"4\">\n  <component name=\"CompilerConfiguration\">\n");
		// like the Ant build: -source/-target against the JDK in use, no --release
		sb.append("    <option name=\"USE_RELEASE_OPTION\" value=\"false\" />\n");
		if (!excludeFromCompile.isEmpty()) {
			sb.append("    <excludeFromCompile>\n");
			for (String f : excludeFromCompile)
				sb.append(f);
			sb.append("    </excludeFromCompile>\n");
		}
		sb.append("    <bytecodeTargetLevel target=\"").append(bytecodeTarget(bytecodeTarget)).append("\">\n");
		for (Map.Entry<String, String> e : moduleTargets.entrySet())
			sb.append("      <module name=\"").append(esc(e.getKey())).append("\" target=\"").append(e.getValue()).append("\" />\n");
		sb.append("    </bytecodeTargetLevel>\n  </component>\n");
		// like the Ant build: no warnings for qualified exports to modules outside the compilation and for -source/-target
		sb.append("  <component name=\"JavacSettings\">\n    <option name=\"ADDITIONAL_OPTIONS_STRING\" value=\"-Xlint:-module,-options\" />\n  </component>\n");
		sb.append("</project>\n");
		writeText(new File(ideaDir, "compiler.xml"), sb.toString());

		writeText(new File(ideaDir, "encodings.xml"), "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<project version=\"4\">\n"
				+ "  <component name=\"Encoding\" defaultCharsetForPropertiesFiles=\"UTF-8\">\n    <file url=\"PROJECT\" charset=\"UTF-8\" />\n  </component>\n</project>\n");
		if (projectName != null && !projectName.isEmpty())
			writeText(new File(ideaDir, ".name"), projectName);

		writeLibraries(new File(ideaDir, "libraries"), usedLibraries);
		int runConfigs = writeRunConfigurations(new File(ideaDir, "runConfigurations"), modules);
		log("IntelliJ IDEA project written to " + dir + ": " + writtenImls.size() + " modules, " + usedLibraries.size() + " libraries, "
				+ runConfigs + " run configurations", Project.MSG_INFO);
	}

	/**
	 * Converts an Ant exclude pattern of a source folder:
	 * name only -> exclude pattern, folder -> excluded folder, single file -> exclude pattern if the name is unique
	 * in the module, otherwise "exclude from compile".
	 */
	private void appendExclude(ModuleInfo m, File root, String rootUrl, String ex, Set<String> patterns, StringBuilder sb, List<String> excludeFromCompile) {
		while (ex.startsWith("**/"))
			ex = ex.substring(3);
		if (ex.isEmpty())
			return;
		if (ex.indexOf('/') < 0) {
			if (!ex.equals("**"))
				patterns.add(ex);
			return;
		}
		String path = ex;
		if (path.endsWith("/**"))
			path = path.substring(0, path.length() - 3);
		if (path.contains("*") || path.contains("?")) {
			log("Module " + m.name + ": exclude pattern '" + ex + "' is not supported and ignored.", Project.MSG_WARN);
			return;
		}
		File target = new File(root, path);
		if (target.isDirectory()) {
			sb.append("      <excludeFolder url=\"").append(esc(rootUrl + "/" + path)).append("\" />\n");
		} else if (target.isFile()) {
			String name = target.getName();
			int count = 0;
			for (File r : m.sourceDirs)
				count += countFiles(r, name, 2);
			if (count <= 1)
				patterns.add(name);
			else
				excludeFromCompile.add("      <file url=\"" + esc(rootUrl + "/" + path) + "\" />\n");
		}
		// patterns not matching anything in this source folder belong to another one
	}

	private static int countFiles(File dir, String name, int limit) {
		int count = 0;
		File[] children = dir.listFiles();
		if (children == null)
			return 0;
		for (File c : children) {
			if (count >= limit)
				break;
			if (c.isDirectory())
				count += countFiles(c, name, limit - count);
			else if (c.getName().equals(name))
				count++;
		}
		return count;
	}

	private void writeLibraries(File librariesDir, Set<String> libraries) throws IOException {
		mkdirs(librariesDir);
		Set<String> files = new LinkedHashSet<>();
		for (String lib : libraries)
			files.add(lib.replaceAll("[^A-Za-z0-9]", "_") + ".xml");
		// remove libraries of earlier runs which are no longer used
		File[] old = librariesDir.listFiles((d, n) -> n.endsWith(".xml") && !files.contains(n));
		if (old != null) {
			for (File f : old) {
				if (f.delete())
					log("Removed obsolete library " + f.getName(), Project.MSG_INFO);
			}
		}
		for (String lib : libraries) {
			IdeProjectModel.Library library = IdeProjectModel.library(lib, resourcesdir, antHome, "idea-project");
			List<String> classes = new ArrayList<>();
			List<String> sources = new ArrayList<>();
			String jarDirectory = null;
			if (library.jarDirectory != null) {
				// IntelliJ takes all jars of the folder
				jarDirectory = url(library.jarDirectory);
				classes.add(jarDirectory);
			} else {
				for (File jar : library.jars)
					classes.add(jarUrl(jar));
			}
			if (library.sources != null)
				sources.add(jarUrl(library.sources));
			StringBuilder sb = new StringBuilder();
			sb.append("<component name=\"libraryTable\">\n  <library name=\"").append(esc(lib)).append("\">\n    <CLASSES>\n");
			for (String c : classes)
				sb.append("      <root url=\"").append(esc(c)).append("\" />\n");
			sb.append("    </CLASSES>\n    <JAVADOC />\n    <SOURCES>\n");
			for (String s : sources)
				sb.append("      <root url=\"").append(esc(s)).append("\" />\n");
			sb.append("    </SOURCES>\n");
			if (jarDirectory != null)
				sb.append("    <jarDirectory url=\"").append(esc(jarDirectory)).append("\" recursive=\"false\" />\n");
			sb.append("  </library>\n</component>\n");
			writeText(new File(librariesDir, lib.replaceAll("[^A-Za-z0-9]", "_") + ".xml"), sb.toString());
		}
	}

	/**
	 * Copies the run configuration templates (see {@link IdeProjectModel#runConfigurations}).
	 */
	private int writeRunConfigurations(File targetDir, List<ModuleInfo> modules) throws IOException {
		if (runConfigurations == null || !runConfigurations.isDirectory())
			return 0;
		List<IdeProjectModel.RunConfiguration> templates = IdeProjectModel.runConfigurations(this, runConfigurations, platform, modules);
		mkdirs(targetDir);
		// run configurations written by earlier runs (others in the folder are the user's own and stay)
		File generatedList = new File(targetDir.getParentFile(), "qtjambi-generated-runconfigurations.txt");
		Set<String> previous = new LinkedHashSet<>();
		if (generatedList.isFile())
			previous.addAll(Files.readAllLines(generatedList.toPath(), StandardCharsets.UTF_8));
		Set<String> generated = new LinkedHashSet<>();
		int count = 0;
		for (IdeProjectModel.RunConfiguration rc : templates) {
			writeText(new File(targetDir, rc.fileName), rc.text);
			generated.add(rc.fileName);
			count++;
		}
		for (String name : previous) {
			File f = new File(targetDir, name.trim());
			if (!name.trim().isEmpty() && !generated.contains(name.trim()) && f.isFile() && f.delete())
				log("Removed obsolete run configuration " + name.trim(), Project.MSG_INFO);
		}
		writeText(generatedList, String.join("\n", generated) + "\n");
		return count;
	}

	/** XML of all top level components except the named one. */
	private String keptComponents(File file, String except) {
		if (!file.isFile())
			return "";
		try {
			DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
			Document doc = factory.newDocumentBuilder().parse(file);
			StringBuilder sb = new StringBuilder();
			NodeList children = doc.getDocumentElement().getChildNodes();
			for (int i = 0; i < children.getLength(); i++) {
				Node n = children.item(i);
				if (n instanceof Element && "component".equals(n.getNodeName()) && !except.equals(((Element) n).getAttribute("name"))) {
					javax.xml.transform.Transformer t = javax.xml.transform.TransformerFactory.newInstance().newTransformer();
					t.setOutputProperty(javax.xml.transform.OutputKeys.OMIT_XML_DECLARATION, "yes");
					java.io.StringWriter w = new java.io.StringWriter();
					t.transform(new javax.xml.transform.dom.DOMSource(n), new javax.xml.transform.stream.StreamResult(w));
					sb.append("  ").append(w.toString().trim()).append('\n');
				}
			}
			return sb.toString();
		} catch (Exception e) {
			log("Existing " + file + " could not be read and is replaced: " + e, Project.MSG_WARN);
			return "";
		}
	}

	private static String languageLevelId(String level) {
		return "JDK_" + IdeProjectModel.javaVersion(level);
	}

	private static String bytecodeTarget(String level) {
		return IdeProjectModel.javaVersion(level);
	}

	private static String url(File f) {
		return "file://" + f.getAbsolutePath().replace('\\', '/');
	}

	private static String jarUrl(File f) {
		return "jar://" + f.getAbsolutePath().replace('\\', '/') + "!/";
	}

	private File dir;
	private String jdk;
	private String languageLevel;
	private String bytecodeTarget;
	private String projectName;
	private File resourcesdir;
	private File antHome;
	private File runConfigurations;
	private String platform;

	/** Platform (windows, macos, linux): run configuration templates of this subfolder are added. */
	public void setPlatform(String platform) {
		this.platform = platform;
	}

	/** Directory of the IntelliJ IDEA project. */
	public void setDir(File dir) {
		this.dir = dir;
	}
	/** Name of the project SDK in IntelliJ. */
	public void setJdk(String jdk) {
		this.jdk = jdk;
	}
	/** Java language level of the project (source.java.version). */
	public void setLanguageLevel(String languageLevel) {
		this.languageLevel = languageLevel;
	}
	/** Bytecode target of the project (minimum.java.version). */
	public void setBytecodeTarget(String bytecodeTarget) {
		this.bytecodeTarget = bytecodeTarget;
	}
	/** Project name shown by IntelliJ. */
	public void setProjectName(String projectName) {
		this.projectName = projectName;
	}
	/** Folder with jsr305.jar, kotlin-annotations-jvm.jar and junit-platform (JUnit Platform). */
	public void setResourcesdir(File resourcesdir) {
		this.resourcesdir = resourcesdir;
	}
	/** Ant installation for the library 'ant'. */
	public void setAntHome(File antHome) {
		this.antHome = antHome;
	}
	/** Folder with run configuration templates. */
	public void setRunConfigurations(File runConfigurations) {
		this.runConfigurations = runConfigurations;
	}
}
