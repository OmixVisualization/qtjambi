/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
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
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.tools.ant;

import java.io.File;
import java.io.FileOutputStream;
import java.util.List;

import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;

import org.apache.tools.ant.BuildException;
import org.w3c.dom.Document;
import org.w3c.dom.Element;

/**
 * Writes the POM files of the Maven artifacts (used by maven-stage). Coordinates and project metadata
 * (namespace, url, licenses, scm, developers, parent) come from maven.properties, see MavenSettings.
 */
final class MavenPom {
	private final MavenSettings settings;
	private final Document doc;
	private final Element project;

	private MavenPom(MavenSettings settings) {
		this.settings = settings;
		try {
			DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
			factory.setValidating(false);
			doc = factory.newDocumentBuilder().getDOMImplementation().createDocument("http://maven.apache.org/POM/4.0.0", "project", null);
		} catch (Exception e) {
			throw new BuildException(e);
		}
		project = doc.getDocumentElement();
		project.setAttribute("xmlns:xsi", "http://www.w3.org/2001/XMLSchema-instance");
		project.setAttribute("xsi:schemaLocation", "http://maven.apache.org/POM/4.0.0 https://maven.apache.org/xsd/maven-4.0.0.xsd");
		add(project, "modelVersion", "4.0.0");
	}

	/** Checks the metadata Maven Central requires for releases (snapshots are not checked). */
	static void checkMetadata(MavenSettings settings) {
		if(settings.isSnapshot())
			return;
		StringBuilder missing = new StringBuilder();
		if(settings.get("maven.pom.url")==null)
			missing.append(" maven.pom.url");
		if(settings.licenses().isEmpty())
			missing.append(" maven.pom.license(<id>).name/url");
		if(settings.developers().isEmpty())
			missing.append(" maven.pom.developer(<id>).id/name/email");
		if(settings.get("maven.pom.scm.url")==null)
			missing.append(" maven.pom.scm.url");
		if(missing.length()>0)
			throw new BuildException("POM metadata required by Maven Central missing in "+settings.file()+":"+missing);
	}

	/** POM of the parent (packaging pom) listing the given modules. */
	static void writeParent(MavenSettings settings, File file, String artifactId, List<String> modules) {
		MavenPom pom = new MavenPom(settings);
		pom.coordinates(artifactId, settings.get("maven.parent.name", "${project.groupId}:${project.artifactId}"),
				settings.get("maven.parent.description", artifactId), "pom");
		if(!modules.isEmpty()) {
			Element element = pom.doc.createElement("modules");
			for(String module : modules)
				add(element, "module", module);
			pom.project.appendChild(element);
		}
		pom.write(file);
	}

	/**
	 * POM of a Java artifact. The name is module-name, else derived from the first native library
	 * (QtJambiXyz: QtJambi Xyz); dependencies are artifactIds of the same namespace and version,
	 * those of optionalDependencies (requires static in module-info.java) are optional;
	 * externalDependencies are other artifacts: {groupId, artifactId, version, "true" if optional}.
	 */
	static void writeModule(MavenSettings settings, File file, String artifactId, String name, String description, List<String> dependencies, java.util.Set<String> optionalDependencies, List<String[]> externalDependencies) {
		MavenPom pom = new MavenPom(settings);
		pom.coordinates(artifactId, name, description, "jar");
		if(!dependencies.isEmpty() || !externalDependencies.isEmpty()) {
			Element element = pom.doc.createElement("dependencies");
			for(String dependency : dependencies) {
				Element dependencyElement = pom.doc.createElement("dependency");
				add(dependencyElement, "groupId", settings.namespace());
				add(dependencyElement, "artifactId", dependency);
				add(dependencyElement, "version", settings.version());
				if(optionalDependencies.contains(dependency))
					add(dependencyElement, "optional", "true");
				element.appendChild(dependencyElement);
			}
			for(String[] dependency : externalDependencies) {
				Element dependencyElement = pom.doc.createElement("dependency");
				add(dependencyElement, "groupId", dependency[0]);
				add(dependencyElement, "artifactId", dependency[1]);
				add(dependencyElement, "version", dependency[2]);
				if(Boolean.parseBoolean(dependency[3]))
					add(dependencyElement, "optional", "true");
				element.appendChild(dependencyElement);
			}
			pom.project.appendChild(element);
		}
		pom.parent();
		pom.write(file);
	}

	/** POM of a native or debuginfo artifact. */
	static void writePlatform(MavenSettings settings, File file, String artifactId, String moduleName) {
		boolean debuginfo = MavenSettings.kind(artifactId)==MavenSettings.Kind.DEBUGINFO;
		String platform = MavenSettings.platform(artifactId);
		String what = debuginfo ? "debuginfo" : "components";
		String description = (debuginfo ? "Native debuginfo for " : "Native components for ") + platformName(platform, !debuginfo);
		MavenPom pom = new MavenPom(settings);
		pom.coordinates(artifactId, moduleName+" native "+what+" for "+platformName(platform, !debuginfo), description, "jar");
		pom.parent();
		pom.write(file);
	}

	/** e.g. windows-x64: Windows x64 (MSVC), android-arm64: Android arm64-v8a, macos: macOS */
	static String platformName(String platform, boolean withToolchain) {
		String arch = "";
		if(platform.endsWith("-x64"))
			arch = "x64";
		else if(platform.endsWith("-x86"))
			arch = "x86";
		else if(platform.endsWith("-arm64"))
			arch = "arm64";
		else if(platform.endsWith("-arm"))
			arch = "arm";
		if(platform.equals("macos"))
			return "macOS";
		if(platform.startsWith("android")) {
			switch(arch) {
			case "x64": return "Android x86_64";
			case "x86": return "Android x86";
			case "arm64": return "Android arm64-v8a";
			case "arm": return "Android armeabi-v7a";
			default: return "Android";
			}
		}
		if(platform.startsWith("windows")) {
			String toolchain = !withToolchain ? "" : platform.startsWith("windows-mingw") ? " (MinGW)" : platform.startsWith("windows-llvm") ? " (LLVM MinGW)" : " (MSVC)";
			return arch.isEmpty() ? "Windows" : "Windows "+arch+toolchain;
		}
		if(platform.startsWith("linux"))
			return arch.isEmpty() ? "Linux" : "Linux "+arch;
		return platform;
	}

	private void coordinates(String artifactId, String name, String description, String packaging) {
		add(project, "groupId", settings.namespace());
		add(project, "artifactId", artifactId);
		add(project, "name", name);
		add(project, "version", settings.version());
		add(project, "description", description);
		String url = settings.get("maven.pom.url");
		if(url!=null)
			add(project, "url", url);
		add(project, "packaging", packaging);
		List<String[]> licenses = settings.licenses();
		if(!licenses.isEmpty()) {
			Element element = doc.createElement("licenses");
			for(String[] license : licenses) {
				Element licenseElement = doc.createElement("license");
				addIfSet(licenseElement, "name", license[0]);
				addIfSet(licenseElement, "url", license[1]);
				addIfSet(licenseElement, "distribution", license[2]);
				element.appendChild(licenseElement);
			}
			project.appendChild(element);
		}
		if(settings.get("maven.pom.scm.url")!=null || settings.get("maven.pom.scm.connection")!=null) {
			Element element = doc.createElement("scm");
			addIfSet(element, "connection", settings.get("maven.pom.scm.connection"));
			addIfSet(element, "developerConnection", settings.get("maven.pom.scm.developerConnection"));
			addIfSet(element, "url", settings.get("maven.pom.scm.url"));
			project.appendChild(element);
		}
		List<String[]> developers = settings.developers();
		if(!developers.isEmpty()) {
			Element element = doc.createElement("developers");
			for(String[] developer : developers) {
				Element developerElement = doc.createElement("developer");
				addIfSet(developerElement, "id", developer[0]);
				addIfSet(developerElement, "name", developer[1]);
				addIfSet(developerElement, "email", developer[2]);
				addIfSet(developerElement, "organization", developer[3]);
				addIfSet(developerElement, "url", developer[4]);
				element.appendChild(developerElement);
			}
			project.appendChild(element);
		}
	}

	private void parent() {
		String parent = settings.parentArtifactId();
		if(parent==null)
			return;
		Element element = doc.createElement("parent");
		add(element, "groupId", settings.namespace());
		add(element, "artifactId", parent);
		add(element, "version", settings.version());
		project.appendChild(element);
	}

	private void write(File file) {
		try {
			Transformer transformer = TransformerFactory.newInstance().newTransformer();
			transformer.setOutputProperty(OutputKeys.INDENT, "yes");
			transformer.setOutputProperty(OutputKeys.ENCODING, "UTF-8");
			transformer.setOutputProperty("{http://xml.apache.org/xslt}indent-amount", "2");
			file.getParentFile().mkdirs();
			try(FileOutputStream fos = new FileOutputStream(file)){
				transformer.transform(new DOMSource(doc), new StreamResult(fos));
			}
		} catch (Exception e) {
			throw new BuildException("Unable to write "+file+": "+e.getMessage(), e);
		}
	}

	private static void add(Element parent, String name, String text) {
		Element element = parent.getOwnerDocument().createElement(name);
		element.setTextContent(text);
		parent.appendChild(element);
	}

	private static void addIfSet(Element parent, String name, String text) {
		if(text!=null && !text.isEmpty())
			add(parent, name, text);
	}
}
