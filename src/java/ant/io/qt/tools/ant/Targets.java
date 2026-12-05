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
import java.util.Arrays;
import java.util.Collections;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;
import java.util.TreeSet;

/**
 * The names of the targets of build.xml and src/java/autotests/build.xml that the tasks interpret: the only
 * place to change when a target is renamed.
 * <p>
 * Naming scheme: targets of the command line have a description and are named &lt;action&gt;[.&lt;scope&gt;]
 * (no scope: QtJambi and tests, .library: QtJambi only, .tests: tests only). Each of them calls the internal
 * target of the same name with a leading dash by &lt;foreach-version&gt; (run → -run), once per configuration.
 * Internal targets cannot be called from the command line (ant takes -x for an option); the helpers of the
 * tests are named -tests.&lt;step&gt;.
 */
final class Targets {
	private Targets() {}

	/** Command line target generating the test report of all configurations. */
	static final String REPORT = "report";
	/** Internal target generating the test report (TestResults). */
	static final String TESTS_REPORT = "-tests.report";

	/**
	 * Command line targets running tests: run (release), run.debug, run.init (the initialization tests, which run
	 * and run.debug leave out, see TestScope) and run.all (all of them).
	 */
	private static final Set<String> TEST = set("run", "run.debug", "run.init", "run.all");
	/** Command line targets running only the debug tests. */
	private static final Set<String> DEBUG_TEST = set("run.debug");
	/** Command line target running only the initialization tests. */
	private static final Set<String> INITIALIZATION_TEST = set("run.init");
	/** Command line target running all tests. */
	private static final Set<String> ALL_TEST = set("run.all");
	/** Internal targets running tests of a configuration (called by foreach-version). */
	private static final Set<String> TEST_RUN = set("-run", "-run.debug", "-run.init", "-run.all");

	/** Command line targets that only build or run the generator: never run on an ssh host (the generator runs here). */
	static final Set<String> GENERATING = Collections.unmodifiableSet(new TreeSet<>(Arrays.asList(
			"generate", "generate.all", "generator.build", "generator.run", "generator.run.all", "generator.run.tests")));

	/** Command line targets that only build Java, javadocs or Maven artifacts: never run on an ssh host (they run here). */
	static final Set<String> JAVA = Collections.unmodifiableSet(new TreeSet<>(Arrays.asList(
			"java", "java.library", "java.plugins", "java.tests", "javadocs", "javadocs.modules",
			"maven.upload", "maven.publish", "maven.status", "maven.drop")));

	/** Command line targets uploading Maven artifacts (release builds, see CMakeTask.markReleaseBuild). */
	private static final Set<String> MAVEN = set("maven.upload");

	private static Set<String> set(String... names) {
		return Collections.unmodifiableSet(new TreeSet<>(Arrays.asList(names)));
	}

	/** Whether a target of the command line runs tests. */
	static boolean isTestTarget(String target) {
		return TEST.contains(target);
	}

	/** Whether a test target of the command line runs only the debug tests. */
	static boolean isDebugTestTarget(String target) {
		return DEBUG_TEST.contains(target);
	}

	/** Whether a test target of the command line runs only the initialization tests. */
	static boolean isInitializationTestTarget(String target) {
		return INITIALIZATION_TEST.contains(target);
	}

	/** Whether a test target of the command line runs all tests, the initialization tests included. */
	static boolean isAllTestTarget(String target) {
		return ALL_TEST.contains(target);
	}

	/** Whether an internal target (of foreach-version) runs tests. */
	static boolean isTestRunTarget(String target) {
		return TEST_RUN.contains(target);
	}

	/** Whether a target of the command line creates Maven artifacts. */
	static boolean isMavenTarget(String target) {
		return MAVEN.contains(target);
	}

	/**
	 * The generating part of foreach-version targets, run here with the native kit: the pure generator targets
	 * themselves, for -all its generator part -generate.all.
	 */
	static List<String> generationTargets(List<String> foreachTargets) {
		List<String> result = new ArrayList<>();
		for(String target : foreachTargets) {
			switch(target) {
			case "-generate":
			case "-generate.all":
			case "-generator.build":
			case "-generator.run":
			case "-generator.run.all":
			case "-generator.run.tests":
				result.add(target);
				break;
			case "-all":
				result.add("-generate.all");
				break;
			default:
				break;
			}
		}
		return result;
	}

	/**
	 * The Java part (compiling the libraries, Java plugins and tests) of foreach-version targets, run here with
	 * the native kit before the hosts build: they get the jars and build with skip-java-build. Java does not
	 * depend on the configuration, so the jars of the native configuration serve all of them.
	 * Compiling the tests runs uic (-tests.uic), which needs the native QtJambi libraries of the native
	 * configuration: with -all and -compile, which build them anyway, -native.library.ifmissing comes first,
	 * otherwise a fresh version (e.g. a first build of 6.8.x) fails with "missing module 'qtjambi-native-&lt;platform&gt;'".
	 * It builds only when the native jar is missing: this part runs serially before the clusters, which would
	 * otherwise wait for a complete native build.
	 */
	static List<String> javaBuildTargets(List<String> foreachTargets) {
		Set<String> result = new LinkedHashSet<>();
		for(String target : foreachTargets) {
			switch(target) {
			case "-all":
			case "-compile":
				result.add("-native.library.ifmissing");
				result.add("-java");
				break;
			case "-build":
			case "-compile.library":
				result.add("-java.library");
				break;
			case "-plugins":
				result.add("-java.plugins");
				break;
			case "-generate.tests":
			case "-compile.tests":
				result.add("-java.tests");
				break;
			case "-java":
			case "-java.library":
			case "-java.plugins":
			case "-java.tests":
				result.add(target);
				break;
			default:
				break;
			}
		}
		return new ArrayList<>(result);
	}

	/**
	 * Javadocs and Maven artifacts of foreach-version targets, run here with the native kit after the hosts
	 * built: the Maven bundles contain the native jars copied back from the hosts.
	 */
	static List<String> javaPostTargets(List<String> foreachTargets) {
		List<String> result = new ArrayList<>();
		for(String target : foreachTargets) {
			switch(target) {
			case "-javadocs":
			case "-javadocs.modules":
			case "-maven.upload":
				result.add(target);
				break;
			default:
				break;
			}
		}
		return result;
	}
}
