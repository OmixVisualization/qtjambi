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
import java.util.Collection;

/**
 * Which tests a test run covers. The initialization tests (TestInitialization*, extraction of the native jars)
 * run only with run.init and run.all; run and run.debug run all other tests. A full run (no -Dtest) replaces only
 * the results of its own part, so the results of the other part stay in the same result directory.
 * <p>
 * The internal targets set the ant property {@value #PROPERTY} (-run, -run.debug: exclude, -run.init: only,
 * -run.all: include), read by src/java/autotests/build.xml.
 */
enum TestScope {
	/** run, run.debug: all tests but the initialization tests */
	MAIN("exclude"),
	/** run.init: only the initialization tests */
	INITIALIZATION("only"),
	/** run.all: all tests */
	ALL("include");

	static final String PROPERTY = "test.initialization";

	final String value;

	TestScope(String value) {
		this.value = value;
	}

	/** The scope of the test targets of the command line (run, run.debug, run.init, run.all). */
	static TestScope of(Collection<String> targets) {
		boolean init = false, main = false;
		for (String target : targets) {
			if (Targets.isAllTestTarget(target))
				return ALL;
			if (Targets.isInitializationTestTarget(target))
				init = true;
			else if (Targets.isTestTarget(target))
				main = true;
		}
		return init ? (main ? ALL : INITIALIZATION) : MAIN;
	}

	/** Whether a file of a result directory (or of its events directory) is a result of the initialization tests. */
	static boolean isInitializationResult(String fileName) {
		return fileName.contains("TestInitialization") || fileName.equals("run-initialization.json");
	}

	/** Whether a result file belongs to this scope, i.e. is replaced by a full run of it. */
	boolean covers(String fileName) {
		switch (this) {
		case ALL: return true;
		case INITIALIZATION: return isInitializationResult(fileName);
		default: return !isInitializationResult(fileName);
		}
	}

	/** Deletes the results of this scope in a result directory (test/&lt;spec&gt;/results, TestDirs), the others stay. */
	void clearResults(File resultDir) {
		File[] files = resultDir.listFiles();
		if (files == null)
			return;
		for (File file : files) {
			if (file.isDirectory()) {
				clearResults(file);
				String[] left = file.list();
				if (left != null && left.length == 0)
					file.delete();
			} else if (covers(file.getName())) {
				file.delete();
			}
		}
		String[] left = resultDir.list();
		if (this == ALL || (left != null && left.length == 0))
			resultDir.delete();
	}

	/** POSIX shell command deleting the results of this scope in a result directory on a host (others stay). */
	String posixClearCommand(String resultDir) {
		String dir = Ssh.quote(resultDir);
		switch (this) {
		case ALL:
			return "rm -rf " + dir;
		case INITIALIZATION:
			return "find " + dir + " -type f \\( -name '*TestInitialization*' -o -name 'run-initialization.json' \\) -delete 2>/dev/null; true";
		default:
			return "find " + dir + " -type f ! -name '*TestInitialization*' ! -name 'run-initialization.json' -delete 2>/dev/null; true";
		}
	}

	/** The PowerShell variant of {@link #posixClearCommand(String)} for a Windows host. */
	String powerShellClearCommand(String resultDir) {
		String dir = "Get-Item -LiteralPath " + Ssh.psQuote(resultDir) + " -ErrorAction SilentlyContinue";
		String isInit = "($_.Name -like '*TestInitialization*' -or $_.Name -eq 'run-initialization.json')";
		switch (this) {
		case ALL:
			return dir + " | Remove-Item -Recurse -Force -ErrorAction SilentlyContinue";
		case INITIALIZATION:
			return dir + " | Get-ChildItem -Recurse -File | Where-Object { " + isInit + " } | Remove-Item -Force -ErrorAction SilentlyContinue";
		default:
			return dir + " | Get-ChildItem -Recurse -File | Where-Object { -not " + isInit + " } | Remove-Item -Force -ErrorAction SilentlyContinue";
		}
	}
}
