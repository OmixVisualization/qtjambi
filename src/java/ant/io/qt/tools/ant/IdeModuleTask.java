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
import java.util.ArrayList;
import java.util.List;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;

/**
 * Registers one module for the IDE project written by {@link IdeaProjectTask} or {@link EclipseProjectTask}
 * (see {@link IdeProjectModel}). The module build files call it in IDE mode (qtjambi-ide=true) with exactly
 * the source folders, excludes and dependencies the regular Java build uses.
 * action="reset" forgets the modules registered for the project directory.
 */
public class IdeModuleTask extends Task {

	@Override
	public void execute() throws BuildException {
		if (dir == null)
			throw new BuildException("ide-module: 'dir' is not set.");
		if ("reset".equals(action)) {
			IdeProjectModel.reset(dir);
			return;
		}
		if (!"register".equals(action))
			throw new BuildException("ide-module: unknown action '" + action + "'.");
		if (module == null || module.trim().isEmpty())
			throw new BuildException("ide-module: 'module' is not set.");
		IdeProjectModel.ModuleInfo info = new IdeProjectModel.ModuleInfo();
		info.antModule = module.trim();
		info.modular = modular;
		info.languageLevel = emptyToNull(languageLevel);
		for (String s : split(sourcedirs, ",")) {
			info.sourceDirs.add(getProject().resolveFile(s));
		}
		info.dependencies.addAll(split(dependencies, ","));
		info.libraries.addAll(split(libraries, ","));
		// Ant patterns are separated by comma or whitespace
		info.excludes.addAll(split(excludes, ",\\s"));
		info.packages.addAll(split(packages, ","));
		info.name = name != null && !name.trim().isEmpty() ? name.trim() : IdeProjectModel.javaModuleName(info.sourceDirs, info.antModule);
		IdeProjectModel.register(dir, info);
		log("IDE module " + info.name + ": " + info.sourceDirs.size() + " source folder(s), dependencies: " + info.dependencies, Project.MSG_VERBOSE);
	}

	static List<String> split(String value, String separators) {
		List<String> result = new ArrayList<>();
		if (value != null) {
			for (String s : value.split("[" + separators + "]+")) {
				s = s.trim();
				// unresolved Ant properties are no values
				if (!s.isEmpty() && !s.startsWith("${"))
					result.add(s);
			}
		}
		return result;
	}

	private static String emptyToNull(String s) {
		return s == null || s.trim().isEmpty() || s.startsWith("${") ? null : s.trim();
	}

	private File dir;
	private String action = "register";
	private String module;
	private String name;
	private String sourcedirs;
	private String dependencies;
	private String libraries;
	private String excludes;
	private String languageLevel;
	private String packages;
	private boolean modular = true;

	/** register (default) | reset */
	public void setAction(String action) {
		this.action = action;
	}
	/** Class path modules: comma separated top level package folders to compile (default: all). */
	public void setPackages(String packages) {
		this.packages = packages;
	}
	/** Directory of the IDE project. */
	public void setDir(File dir) {
		this.dir = dir;
	}
	/** Module name of the Ant build (used to resolve dependencies). */
	public void setModule(String module) {
		this.module = module;
	}
	/** IDE module/project name; default: name of the Java module (module-info.java) or 'module'. */
	public void setName(String name) {
		this.name = name;
	}
	/** Comma separated source folders. */
	public void setSourcedirs(String sourcedirs) {
		this.sourcedirs = sourcedirs;
	}
	/** Comma separated Ant module names this module depends on; '*' means all other modules. */
	public void setDependencies(String dependencies) {
		this.dependencies = dependencies;
	}
	/** Comma separated project libraries (jsr305, kotlin-annotations-jvm, junit5, ant, or &lt;resourcesdir&gt;/&lt;name&gt;.jar). */
	public void setLibraries(String libraries) {
		this.libraries = libraries;
	}
	/** Ant exclude patterns of the compilation. */
	public void setExcludes(String excludes) {
		this.excludes = excludes;
	}
	/** Java language level of this module if it differs from the project (e.g. 8). */
	public void setLanguageLevel(String languageLevel) {
		this.languageLevel = languageLevel;
	}
	/** false: compiled on the class path, module-info.java is not part of the compilation. */
	public void setModular(boolean modular) {
		this.modular = modular;
	}
}
