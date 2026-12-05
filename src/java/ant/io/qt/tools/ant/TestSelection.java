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

import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.Project;

/**
 * The test classes of a configuration selected by -Dtest. Besides a plain selection for all configurations
 * (-Dtest=Meta*,Connections) the selection can differ per configuration:
 * <ul>
 * <li>within -Dtest: groups &lt;tokens&gt;:&lt;classes&gt; separated by ';', a group without tokens applies to
 *     all configurations not named otherwise, e.g.
 *     -Dtest="android-*:QThread,Qml;windows-x64,linux-x64:Meta*;Connections". Tokens as of -Dplatform
 *     (configuration, group, shortcut, pattern). The first group naming the configuration wins. Without a group
 *     for a configuration and without a group without tokens, that configuration runs no tests.</li>
 * <li>keys test@&lt;patterns&gt;[&lt;versions&gt;] (as -D or in platform.properties, see build.properties), e.g.
 *     -Dtest@android-*=QThread; they win over -Dtest.</li>
 * </ul>
 * The classes are name patterns without the prefix Test (with run.init without the prefix TestInitialization),
 * separated by comma or blank.
 */
final class TestSelection {
	private TestSelection() {}

	/** Include pattern of the test sources matching no test (a configuration not named by -Dtest). */
	static final String NO_TESTS = "-no-test-selected-";

	private static final Pattern GROUP = Pattern.compile("^\\s*([A-Za-z0-9*?,\\-]+)\\s*:(.*)$");

	/** The plain value of -Dtest (also TEST as property or environment variable), null if none. */
	static String raw(Project project) {
		String value = project.getProperty("test");
		if(value==null || value.trim().isEmpty())
			value = project.getProperty("TEST");
		if(value==null || value.trim().isEmpty())
			value = System.getenv("TEST");
		return value==null || value.trim().isEmpty() ? null : value.trim();
	}

	/**
	 * The test classes selected for a configuration: null for all tests (nothing selected),
	 * {@link #NO_TESTS} if the selection names other configurations only.
	 * @param spec the configuration (e.g. android-arm64, macos), null if unknown
	 */
	static String resolve(Project project, String spec) {
		if(spec!=null) {
			String keyed = PlatformProperties.lookup(project, "test.", spec, null);
			if(keyed!=null)
				return keyed.trim().isEmpty() ? null : keyed.trim();
		}
		String raw = raw(project);
		if(raw==null || raw.indexOf(':')<0)
			return raw;
		String fallback = null;
		boolean hasFallback = false;
		for(String group : raw.split(";")) {
			if(group.trim().isEmpty())
				continue;
			Matcher m = GROUP.matcher(group);
			if(m.matches()) {
				if(spec!=null) {
					for(String token : m.group(1).split(",")) {
						if(!token.isEmpty() && PlatformSelection.selects(token, spec))
							return classes(m.group(2));
					}
				}
			}else if(!hasFallback) {
				hasFallback = true;
				fallback = classes(group);
			}
		}
		return hasFallback ? fallback : NO_TESTS;
	}

	/** Whether a configuration runs a part of the tests only (its earlier results are kept). */
	static boolean isPartial(Project project, String spec) {
		return resolve(project, spec)!=null;
	}

	private static String classes(String value) {
		value = value.trim();
		return value.isEmpty() ? null : value;
	}
}
