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
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.List;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * &lt;maven-stage module="..." description="..." dependencies="..." libraries="..." externaldependencies="..."/&gt;:
 * puts the selected artifacts of a module (its jar with sources and javadoc, its native and debuginfo jars)
 * with their POM files into the Maven layout of the staging directory (property maven.staging.dir),
 * module="parent" the parent POM listing the staged Java artifacts; with selectedproperty="..." it stages nothing and
 * only sets that property if the module's Java artifact would be staged. maven-upload signs and uploads the staging
 * directory and deletes it afterwards. Nothing happens without maven.properties (see MavenSettings).
 */
public class MavenStageTask extends Task {
	private String module;
	private String description;
	private String dependencies;
	private String libraries;
	private String deploymentDirectory;
	private String stagingDirectory;
	private String moduleInfo;
	private String externalDependencies;
	private String selectedProperty;

	@Override
	public void execute() throws BuildException {
		MavenSettings settings = MavenSettings.load(getProject());
		if(settings==null)
			return;
		MavenPom.checkMetadata(settings);
		File deployment = new File(deploymentDirectory!=null ? deploymentDirectory : getProject().getProperty("deploymentdir"));
		String staging = stagingDirectory!=null ? stagingDirectory : getProject().getProperty("maven.staging.dir");
		if(staging==null)
			throw new BuildException("maven.staging.dir is not set");
		File group = new File(new File(staging), settings.namespacePath());
		String version = getProject().getProperty("qtjambi.jar.version");
		if("parent".equals(module)) {
			String parent = settings.parentArtifactId();
			if(parent==null || !settings.isSelected(parent))
				return;
			List<String> modules = new ArrayList<>();
			String[] staged = group.list();
			if(staged!=null) {
				java.util.Arrays.sort(staged);
				for(String artifactId : staged) {
					if(!artifactId.equals(parent) && MavenSettings.kind(artifactId)==MavenSettings.Kind.JAVA)
						modules.add(artifactId);
				}
			}
			MavenPom.writeParent(settings, pomFile(group, parent, settings), parent, modules);
			AntUtil.log(this, "Staged "+parent+" "+settings.version(), Project.MSG_INFO);
			return;
		}
		String artifactId = module.replace('.', '-');
		File jar = new File(deployment, artifactId+"-"+version+".jar");
		if(selectedProperty!=null) {
			// query only: is the Java artifact of this module staged (e.g. its javadoc needed)?
			if(jar.isFile() && settings.isSelected(artifactId))
				getProject().setNewProperty(selectedProperty, "true");
			return;
		}
		String name = moduleName(artifactId);
		// the Java artifact
		if(jar.isFile() && settings.isSelected(artifactId)) {
			File dir = versionDir(group, artifactId, settings);
			stage(jar, new File(dir, artifactId+"-"+settings.version()+".jar"));
			stageOptional(new File(new File(deployment, "sources"), artifactId+"-"+version+"-sources.jar"), new File(dir, artifactId+"-"+settings.version()+"-sources.jar"));
			stageOptional(new File(new File(deployment, "javadocs"), artifactId+"-"+version+"-javadoc.jar"), new File(dir, artifactId+"-"+settings.version()+"-javadoc.jar"));
			MavenPom.writeModule(settings, pomFile(group, artifactId, settings), artifactId, name, description(name), dependencies(artifactId), optionalDependencies(), externalDependencies());
			AntUtil.log(this, "Staged "+artifactId+" "+settings.version(), Project.MSG_INFO);
		}
		// native and debuginfo artifacts
		stagePlatformArtifacts(settings, group, deployment, new File(deployment, "native"), artifactId+"-native-", version, name);
		stagePlatformArtifacts(settings, group, deployment, new File(deployment, "debuginfo"), artifactId+"-debuginfo-", version, name);
	}

	private void stagePlatformArtifacts(MavenSettings settings, File group, File deployment, File dir, String prefix, String version, String name) {
		String[] files = dir.list();
		if(files==null)
			return;
		String suffix = "-"+version+".jar";
		for(String file : files) {
			if(!file.startsWith(prefix) || !file.endsWith(suffix))
				continue;
			String artifactId = file.substring(0, file.length()-suffix.length());
			// debug builds are not published
			if(artifactId.endsWith("-debug") || !settings.isSelected(artifactId))
				continue;
			File target = versionDir(group, artifactId, settings);
			stage(new File(dir, file), new File(target, artifactId+"-"+settings.version()+".jar"));
			stageOptional(new File(new File(deployment, "sources"), artifactId+"-"+version+"-sources.jar"), new File(target, artifactId+"-"+settings.version()+"-sources.jar"));
			stageOptional(new File(new File(deployment, "javadocs"), artifactId+"-"+version+"-javadoc.jar"), new File(target, artifactId+"-"+settings.version()+"-javadoc.jar"));
			MavenPom.writePlatform(settings, pomFile(group, artifactId, settings), artifactId, name);
			AntUtil.log(this, "Staged "+artifactId+" "+settings.version(), Project.MSG_INFO);
		}
	}

	private static File versionDir(File group, String artifactId, MavenSettings settings) {
		return new File(new File(group, artifactId), settings.version());
	}

	private static File pomFile(File group, String artifactId, MavenSettings settings) {
		return new File(versionDir(group, artifactId, settings), artifactId+"-"+settings.version()+".pom");
	}

	/** Hard link if possible (same file system), else copy. */
	private static void stage(File source, File target) {
		try {
			target.getParentFile().mkdirs();
			Files.deleteIfExists(target.toPath());
			try {
				Files.createLink(target.toPath(), source.toPath());
			}catch(IOException | UnsupportedOperationException e) {
				Files.copy(source.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
			}
		} catch (IOException e) {
			throw new BuildException("Unable to stage "+source+": "+e.getMessage(), e);
		}
	}

	private static void stageOptional(File source, File target) {
		if(source.isFile())
			stage(source, target);
	}

	/** module-name, else the first library (QtJambiXyz: QtJambi Xyz), else ${project.groupId}:${project.artifactId}. */
	private String moduleName(String artifactId) {
		String name = getProject().getProperty("module-name");
		if(name!=null && !name.isEmpty())
			return name;
		if(libraries!=null) {
			for(String library : libraries.split(",")) {
				library = library.trim();
				if(!library.isEmpty())
					return library.startsWith("QtJambi") ? library.replace("QtJambi", "QtJambi ") : library;
			}
		}
		return "${project.groupId}:${project.artifactId}";
	}

	/** The description attribute without quotes and paragraph tags, else derived from the name. */
	private String description(String name) {
		String text = description==null ? "" : description.trim();
		if(text.startsWith("\"") && text.endsWith("\"") && text.length()>=2)
			text = text.substring(1, text.length()-1);
		if(text.startsWith("<p>")) {
			text = text.substring(3);
			int idx = text.indexOf("</p>");
			if(idx>=0)
				text = text.substring(0, idx);
		}
		if(text.trim().isEmpty() || text.startsWith("${"))
			text = name.startsWith("QtJambi ") ? name.replace("QtJambi ", "Java bindings for Qt ") : name;
		return text.trim();
	}

	private List<String> dependencies(String artifactId) {
		List<String> result = new ArrayList<>();
		if(dependencies!=null && !dependencies.startsWith("${")) {
			for(String dependency : dependencies.split(",")) {
				dependency = dependency.trim().replace('.', '-');
				if(!dependency.isEmpty() && !dependency.equals(artifactId) && !result.contains(dependency))
					result.add(dependency);
			}
		}
		return result;
	}

	private static final java.util.regex.Pattern REQUIRES_STATIC = java.util.regex.Pattern.compile("\\brequires\\s+static\\s+(?:transitive\\s+)?([\\w.]+)\\s*;");

	/**
	 * The optional dependencies: the modules required static by the module-info.java of attribute moduleinfo
	 * (generator output); without it all dependencies are required, like the plain requires of module-info.java.
	 */
	private java.util.Set<String> optionalDependencies() {
		java.util.Set<String> result = new java.util.TreeSet<>();
		if(moduleInfo==null || moduleInfo.startsWith("${") || !new File(moduleInfo).isFile())
			return result;
		try {
			String content = new String(Files.readAllBytes(new File(moduleInfo).toPath()), java.nio.charset.StandardCharsets.UTF_8);
			// without comments
			content = content.replaceAll("(?s)/\\*.*?\\*/", "").replaceAll("//[^\\n]*", "");
			java.util.regex.Matcher matcher = REQUIRES_STATIC.matcher(content);
			while(matcher.find())
				result.add(matcher.group(1).replace('.', '-'));
		} catch (IOException e) {
			throw new BuildException("Unable to read "+moduleInfo+": "+e.getMessage(), e);
		}
		return result;
	}

	/**
	 * Maven artifacts besides QtJambi modules (attribute externaldependencies):
	 * groupId:artifactId:version[:optional], comma separated; each as {groupId, artifactId, version, "true" if optional}.
	 */
	private List<String[]> externalDependencies() {
		List<String[]> result = new ArrayList<>();
		if(externalDependencies==null || externalDependencies.startsWith("${"))
			return result;
		for(String dependency : externalDependencies.split(",")) {
			dependency = dependency.trim();
			if(dependency.isEmpty())
				continue;
			String[] parts = dependency.split(":");
			if(parts.length<3 || parts.length>4 || (parts.length==4 && !parts[3].equals("optional")))
				throw new BuildException("Invalid Maven dependency \""+dependency+"\": expected groupId:artifactId:version[:optional]");
			result.add(new String[] {parts[0], parts[1], parts[2], Boolean.toString(parts.length==4)});
		}
		return result;
	}

	public void setExternalDependencies(String externalDependencies) {
		this.externalDependencies = externalDependencies;
	}

	/** Stages nothing, only sets this property if the Java artifact of the module would be staged. */
	public void setSelectedProperty(String selectedProperty) {
		this.selectedProperty = selectedProperty;
	}

	public void setModuleInfo(String moduleInfo) {
		this.moduleInfo = moduleInfo;
	}

	public void setModule(String module) {
		this.module = module;
	}

	public void setDescription(String description) {
		this.description = description;
	}

	public void setDependencies(String dependencies) {
		this.dependencies = dependencies;
	}

	public void setLibraries(String libraries) {
		this.libraries = libraries;
	}

	public void setDeploymentDirectory(String deploymentDirectory) {
		this.deploymentDirectory = deploymentDirectory;
	}

	public void setStagingDirectory(String stagingDirectory) {
		this.stagingDirectory = stagingDirectory;
	}
}
