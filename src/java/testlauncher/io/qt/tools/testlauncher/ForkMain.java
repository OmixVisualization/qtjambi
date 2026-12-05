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

package io.qt.tools.testlauncher;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.io.PrintWriter;
import java.io.StringWriter;
import java.io.Writer;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

import org.junit.platform.engine.DiscoverySelector;
import org.junit.platform.engine.TestExecutionResult;
import org.junit.platform.engine.TestSource;
import org.junit.platform.engine.discovery.DiscoverySelectors;
import org.junit.platform.engine.reporting.ReportEntry;
import org.junit.platform.engine.support.descriptor.ClassSource;
import org.junit.platform.engine.support.descriptor.MethodSource;
import org.junit.platform.launcher.Launcher;
import org.junit.platform.launcher.LauncherDiscoveryRequest;
import org.junit.platform.launcher.TestExecutionListener;
import org.junit.platform.launcher.TestIdentifier;
import org.junit.platform.launcher.TestPlan;
import org.junit.platform.launcher.core.LauncherDiscoveryRequestBuilder;
import org.junit.platform.launcher.core.LauncherFactory;

/**
 * Main class of a test JVM started by the ant task qtjambi-test (io.qt.tools.ant.QtJambiTestTask):
 * runs the given test classes with the JUnit Platform (JUnit Jupiter) in the main thread
 * and writes every execution event as one JSON line to the events file, flushed at once, so that the controller
 * can tell which test was running if the JVM crashes or is killed by the timeout.
 * <p>
 * Usage: <code>ForkMain --events &lt;file&gt; &lt;class&gt;...</code>
 * <p>
 * Exit code: 0 all tests passed or were skipped, 1 test failures, 2 the launcher itself failed.
 * Start and end of each test are also marked on stdout (<code>##qtjambi[start] &lt;id&gt;</code>), so that the
 * process output can be split per test.
 */
public final class ForkMain {

	public static final String MARKER_START = "##qtjambi[start] ";
	public static final String MARKER_END = "##qtjambi[end] ";

	private ForkMain() {
	}

	public static void main(String[] args) {
		File eventsFile = null;
		List<String> classes = new ArrayList<>();
		for (int i = 0; i < args.length; i++) {
			if ("--events".equals(args[i]) && i + 1 < args.length)
				eventsFile = new File(args[++i]);
			else
				classes.add(args[i]);
		}
		if (eventsFile == null || classes.isEmpty()) {
			System.err.println("usage: ForkMain --events <file> <class>...");
			System.exit(2);
		}
		int exitCode = run(eventsFile, classes);
		System.out.flush();
		System.err.flush();
		// end the JVM even if non-daemon threads (e.g. of Qt) are left
		System.exit(exitCode);
	}

	/**
	 * Runs the test classes in the calling thread and writes the events; also used by the Android test app
	 * (src/java/autotests/android/Main.java), which ends its process itself.
	 * @return 0 all tests passed or were skipped, 1 test failures, 2 the launcher itself failed
	 */
	public static int run(File eventsFile, List<String> classes) {
		int exitCode;
		try (EventWriter events = new EventWriter(eventsFile)) {
			events.line("{\"event\":\"jvm\",\"pid\":" + pid()
					+ ",\"thread\":" + json(Thread.currentThread().getName())
					+ ",\"javaVersion\":" + json(System.getProperty("java.version"))
					+ ",\"javaVendor\":" + json(System.getProperty("java.vendor"))
					+ ",\"osArch\":" + json(System.getProperty("os.arch")) + "}");
			List<DiscoverySelector> selectors = new ArrayList<>();
			for (String c : classes)
				selectors.add(DiscoverySelectors.selectClass(c));
			LauncherDiscoveryRequest request = LauncherDiscoveryRequestBuilder.request()
					.selectors(selectors)
					// reproducible order of the test methods
					.configurationParameter("junit.jupiter.testmethod.order.default", "org.junit.jupiter.api.MethodOrderer$MethodName")
					.build();
			Launcher launcher = LauncherFactory.create();
			// runs in this (main) thread: Qt's GUI thread, -XstartOnFirstThread on macOS
			launcher.execute(request, events);
			exitCode = events.failures > 0 ? 1 : 0;
		} catch (Throwable t) {
			System.err.println("test launcher failed:");
			t.printStackTrace();
			exitCode = 2;
		}
		return exitCode;
	}

	/** Process id; ProcessHandle via reflection because Android (API 28) does not have it. */
	private static long pid() {
		try {
			Class<?> handle = Class.forName("java.lang.ProcessHandle");
			Object current = handle.getMethod("current").invoke(null);
			return (Long) handle.getMethod("pid").invoke(current);
		} catch (Throwable t) {
			try {
				return (Integer) Class.forName("android.os.Process").getMethod("myPid").invoke(null);
			} catch (Throwable t2) {
				return -1;
			}
		}
	}

	/** Writes the execution events as JSON lines (see the class comment of ForkMain). */
	static final class EventWriter implements TestExecutionListener, AutoCloseable {
		private final Writer out;
		int failures;

		EventWriter(File file) throws IOException {
			File dir = file.getAbsoluteFile().getParentFile();
			if (dir != null)
				dir.mkdirs();
			out = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.UTF_8);
		}

		synchronized void line(String json) {
			try {
				out.write(json);
				out.write('\n');
				out.flush();
			} catch (IOException e) {
				System.err.println("cannot write test event: " + e);
			}
		}

		@Override
		public void testPlanExecutionStarted(TestPlan testPlan) {
			// all tests the plan will run, so that tests not reached because of a crash can be reported
			StringBuilder line = new StringBuilder("{\"event\":\"plan\",\"tests\":[");
			boolean first = true;
			for (TestIdentifier root : testPlan.getRoots()) {
				for (TestIdentifier id : testPlan.getDescendants(root)) {
					if (!id.isTest())
						continue;
					if (!first)
						line.append(',');
					first = false;
					line.append('{').append(identity(id));
					id.getParentId().ifPresent(parent -> line.append(",\"parent\":").append(json(parent)));
					line.append('}');
				}
			}
			line(line.append("]}").toString());
		}

		@Override
		public void testPlanExecutionFinished(TestPlan testPlan) {
			line("{\"event\":\"planFinished\"}");
		}

		@Override
		public void executionStarted(TestIdentifier id) {
			if (id.isTest())
				mark(MARKER_START + id.getUniqueId());
			line("{\"event\":\"started\"," + identity(id) + ",\"time\":" + System.currentTimeMillis() + "}");
		}

		@Override
		public void executionSkipped(TestIdentifier id, String reason) {
			line("{\"event\":\"skipped\"," + identity(id) + ",\"reason\":" + json(reason) + "}");
		}

		@Override
		public void executionFinished(TestIdentifier id, TestExecutionResult result) {
			if (id.isTest())
				mark(MARKER_END + id.getUniqueId() + " " + result.getStatus());
			if (result.getStatus() == TestExecutionResult.Status.FAILED)
				failures++;
			StringBuilder line = new StringBuilder("{\"event\":\"finished\",").append(identity(id))
					.append(",\"time\":").append(System.currentTimeMillis())
					.append(",\"status\":").append(json(result.getStatus().name()));
			Optional<Throwable> throwable = result.getThrowable();
			if (throwable.isPresent()) {
				Throwable t = throwable.get();
				StringWriter stack = new StringWriter();
				t.printStackTrace(new PrintWriter(stack));
				// assertion errors are failures, other exceptions errors (as in Ant's JUnit XML)
				line.append(",\"assertion\":").append(t instanceof AssertionError)
					.append(",\"exception\":").append(json(t.getClass().getName()))
					.append(",\"message\":").append(json(t.getMessage()))
					.append(",\"stack\":").append(json(stack.toString()));
			}
			line(line.append('}').toString());
		}

		@Override
		public void reportingEntryPublished(TestIdentifier id, ReportEntry entry) {
			line("{\"event\":\"report\"," + identity(id) + ",\"entry\":" + json(entry.getKeyValuePairs().toString()) + "}");
		}

		/** On stdout only: qtjambi-test merges stdout and stderr into one log. */
		private static void mark(String marker) {
			System.err.flush();
			System.out.println(marker);
			System.out.flush();
		}

		/** Unique id, kind, and class/method of the test source (legacy JUnit XML names). */
		private static String identity(TestIdentifier id) {
			StringBuilder s = new StringBuilder("\"id\":").append(json(id.getUniqueId()))
					.append(",\"kind\":").append(json(id.isTest() ? "test" : "container"));
			TestSource source = id.getSource().orElse(null);
			if (source instanceof MethodSource) {
				MethodSource method = (MethodSource) source;
				s.append(",\"class\":").append(json(method.getClassName()))
				 .append(",\"method\":").append(json(method.getMethodName()));
			} else if (source instanceof ClassSource) {
				s.append(",\"class\":").append(json(((ClassSource) source).getClassName()));
			}
			if (!(source instanceof MethodSource))
				s.append(",\"name\":").append(json(id.getDisplayName()));
			return s.toString();
		}

		@Override
		public void close() throws IOException {
			out.close();
		}
	}

	static String json(String s) {
		if (s == null)
			return "null";
		StringBuilder b = new StringBuilder(s.length() + 2).append('"');
		for (int i = 0; i < s.length(); i++) {
			char c = s.charAt(i);
			switch (c) {
			case '"': b.append("\\\""); break;
			case '\\': b.append("\\\\"); break;
			case '\n': b.append("\\n"); break;
			case '\r': b.append("\\r"); break;
			case '\t': b.append("\\t"); break;
			default:
				if (c < 0x20 || c == 0x2028 || c == 0x2029)
					b.append(String.format("\\u%04x", (int) c));
				else
					b.append(c);
			}
		}
		return b.append('"').toString();
	}
}
