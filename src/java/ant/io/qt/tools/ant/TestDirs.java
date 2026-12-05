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
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;

/**
 * Layout of the tests: one directory per tested configuration, &lt;version&gt;/test/&lt;spec&gt;, with
 * results (JUnit XML, events, run-*.json), work (working directory of the test JVMs) and tmp (their java.io.tmpdir
 * base). The spec is the osname, on a Mac with the tested architecture (macos-arm64, macos-x64, a universal build is
 * tested per architecture), for debug tests with the suffix -debug (windows-x64-debug). The same names are built
 * by -tests.junit in src/java/autotests/build.xml (property test.spec) and used for the history of the test report.
 */
final class TestDirs {
	private TestDirs() {}

	/** Name of the result directory of a test configuration. */
	static final String RESULTS = "results";
	/** Working and temporary directory of the test JVMs of a test configuration. */
	static final String WORK = "work", TMP = "tmp";
	/** Crash logs a JVM writes into its working directory (copied back from test hosts). */
	static final List<String> CRASH_LOGS = Collections.unmodifiableList(Arrays.asList("hs_err_pid*.log", "replay_pid*.log"));
	/** Suffix of the debug test configurations. */
	static final String DEBUG_SUFFIX = "-debug";
	/** Architectures of the separately tested universal macOS build. */
	static final List<String> MAC_ARCHS = Collections.unmodifiableList(Arrays.asList("arm64", "x64"));

	/** The test configuration: osname[-arch][-debug]. */
	static String spec(String osname, String arch, String kind) {
		StringBuilder spec = new StringBuilder(osname);
		if (arch != null && !arch.isEmpty())
			spec.append('-').append(arch);
		if ("debug".equals(kind))
			spec.append(DEBUG_SUFFIX);
		return spec.toString();
	}

	/** &lt;testdir&gt;/&lt;spec&gt;/results */
	static File resultDir(File testdir, String osname, String arch, String kind) {
		return new File(new File(testdir, spec(osname, arch, kind)), RESULTS);
	}

	/**
	 * All test configurations of an osname (release and debug), for the universal macOS build per architecture
	 * (archs: those tested, null: all).
	 */
	static List<String> specs(String osname, List<String> archs) {
		List<String> result = new ArrayList<>();
		List<String> variants = new ArrayList<>();
		if (osname.startsWith("macos"))
			variants.addAll(archs != null ? archs : MAC_ARCHS);
		else
			variants.add("");
		for (String arch : variants) {
			result.add(spec(osname, arch, "release"));
			result.add(spec(osname, arch, "debug"));
		}
		return result;
	}
}
