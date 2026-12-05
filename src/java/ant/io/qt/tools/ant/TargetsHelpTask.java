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

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import org.apache.tools.ant.Project;
import org.apache.tools.ant.Target;
import org.apache.tools.ant.Task;

/**
 * Lists the command line targets (those with a description) of the running project, grouped by the naming
 * scheme of build.xml: in-process instead of a second ant with -projecthelp.
 */
public class TargetsHelpTask extends Task {

	@Override
	public void execute() {
		// group -> target name -> description, the groups in the order of their first listing below
		Map<String,Map<String,String>> groups = new LinkedHashMap<>();
		for(String group : new String[] {"Complete build", "Generator", "Java", "Native", "Tests", "IDE projects", "Maven", "Clean", "Other"})
			groups.put(group, new TreeMap<>());
		int width = 0;
		for(Target target : getProject().getTargets().values()) {
			String name = target.getName();
			String description = target.getDescription();
			// internal targets (-x) and those of imported files (<project>.<target>) have no description
			if(description==null || description.trim().isEmpty() || name.startsWith("-"))
				continue;
			groups.get(groupOf(name)).put(name, description.trim().replaceAll("\\s+", " "));
			width = Math.max(width, name.length());
		}
		List<String> lines = new ArrayList<>();
		for(Map.Entry<String,Map<String,String>> group : groups.entrySet()) {
			if(group.getValue().isEmpty())
				continue;
			if(!lines.isEmpty())
				lines.add("");
			lines.add(group.getKey() + ":");
			for(Map.Entry<String,String> target : group.getValue().entrySet())
				lines.add(String.format("  %1$-" + width + "s  %2$s", target.getKey(), target.getValue()));
		}
		String defaultTarget = getProject().getDefaultTarget();
		if(defaultTarget!=null) {
			lines.add("");
			lines.add("Default target: " + defaultTarget);
		}
		for(String line : lines)
			log(line, Project.MSG_INFO);
	}

	/** The group of a command line target by its name, see the naming scheme in build.xml. */
	private static String groupOf(String name) {
		if(name.equals("all") || name.equals("build") || name.equals("compile") || name.startsWith("compile."))
			return "Complete build";
		if(name.startsWith("generate") || name.startsWith("generator."))
			return "Generator";
		if(name.equals("java") || name.startsWith("java.") || name.startsWith("javadocs") || name.equals("plugins") || name.startsWith("plugins."))
			return "Java";
		if(name.equals("native") || name.startsWith("native."))
			return "Native";
		if(name.equals("run") || name.startsWith("run.") || name.equals("report") || name.equals("benchmarks"))
			return "Tests";
		if(name.equals("idea") || name.equals("eclipse") || name.equals("qtcreator") || name.equals("cmake-project"))
			return "IDE projects";
		if(name.startsWith("maven."))
			return "Maven";
		if(name.equals("clean") || name.startsWith("clean."))
			return "Clean";
		return "Other";
	}
}
