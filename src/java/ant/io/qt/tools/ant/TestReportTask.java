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
import java.io.IOException;
import java.util.ArrayList;
import java.util.List;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.DirectoryScanner;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.types.FileSet;

import io.qt.tools.ant.report.TestReportGenerator;

/**
 * Writes the matrix test report (index.html with data.js) from the JUnit XML results of all configurations.
 * <pre>
 * &lt;test-report todir="${basedir}/TestResults" knownissues="${basedir}/tests.known-issues" logs="failed"&gt;
 *     &lt;fileset dir="${basedir}" includes="*&#47;test/*&#47;results/TEST-*.xml"/&gt;
 * &lt;/test-report&gt;
 * </pre>
 * The configuration of each result file is derived from its directory
 * <code>&lt;version&gt;/test/&lt;spec&gt;/results</code> (TestDirs); see {@link TestReportGenerator}.
 */
public class TestReportTask extends Task {

	private final List<FileSet> fileSets = new ArrayList<>();
	private File todir;
	private File knownissues;
	private String logs = "failed";
	private String title;

	public void addFileSet(FileSet fileSet) {
		fileSets.add(fileSet);
	}

	public void setTodir(File todir) {
		this.todir = todir;
	}

	/** Optional file with known failures ("config-glob | test-glob | message-regex | reason"). */
	public void setKnownissues(File knownissues) {
		this.knownissues = knownissues;
	}

	/** failed (default): copy the output of classes with problems; all; none. */
	public void setLogs(String logs) {
		this.logs = logs;
	}

	public void setTitle(String title) {
		this.title = title;
	}

	private boolean history;

	/** Keep the history of each configuration in &lt;version&gt;/test/history and show the changes since the previous run. */
	public void setHistory(boolean history) {
		this.history = history;
	}

	@Override
	public void execute() throws BuildException {
		if (todir == null)
			throw new BuildException("todir is required", getLocation());
		if (!"failed".equals(logs) && !"all".equals(logs) && !"none".equals(logs))
			throw new BuildException("logs must be failed, all or none", getLocation());
		TestReportGenerator generator = new TestReportGenerator();
		generator.setOutputDir(todir);
		if (knownissues != null)
			generator.setKnownIssuesFile(knownissues);
		generator.setLogMode(logs);
		generator.setHistory(history);
		if (title != null)
			generator.setTitle(title);
		generator.setLog(new TestReportGenerator.Log() {
			@Override
			public void info(String message) {
				log(message, Project.MSG_INFO);
			}
			@Override
			public void warn(String message) {
				log(message, Project.MSG_WARN);
			}
		});
		for (FileSet fileSet : fileSets) {
			DirectoryScanner scanner = fileSet.getDirectoryScanner(getProject());
			File base = scanner.getBasedir();
			for (String file : scanner.getIncludedFiles())
				generator.addInputFile(new File(base, file));
		}
		try {
			generator.generate();
		} catch (IOException e) {
			throw new BuildException(e, getLocation());
		}
	}
}
