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

import java.io.BufferedReader;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.net.InetAddress;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicInteger;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.Task;
import org.apache.tools.ant.types.Commandline;
import org.apache.tools.ant.types.Environment;
import org.apache.tools.ant.types.Path;
import org.apache.tools.ant.types.Resource;
import org.apache.tools.ant.types.resources.Union;

/**
 * Runs test classes with the JUnit Platform, one JVM per class (task qtjambi-test). Each JVM runs io.qt.tools.testlauncher.ForkMain (src/java/testlauncher), which
 * writes the execution events of the class as JSON lines. From these and the process output this task writes the
 * JUnit XML result in the format of Ant's XML formatter (TEST-&lt;class&gt;.xml, plain class names, the configuration
 * as properties). A JVM that crashes or exceeds the timeout is reported on the test that was running.
 * <pre>
 * &lt;qtjambi-test jvm="..." dir="..." todir="..." threads="4" timeout="600000" label="main"&gt;
 *     &lt;classpath&gt;...&lt;/classpath&gt;   (with qtjambi-testlauncher.jar and the JUnit Platform jars)
 *     &lt;jvmarg value="..."/&gt;
 *     &lt;env key="..." value="..."/&gt;
 *     &lt;config name="version" value="6.12.1"/&gt;   (written to the XML properties and run-&lt;label&gt;.json)
 *     &lt;tests&gt;resources named io/qt/.../TestX.java or .class&lt;/tests&gt;
 * &lt;/qtjambi-test&gt;
 * </pre>
 */
public class QtJambiTestTask extends Task {

	static final String MAIN_CLASS = "io.qt.tools.testlauncher.ForkMain";
	static final String CRASH_MESSAGE = "Forked Java VM exited abnormally. Please note the time in the report does not reflect the time until the VM exit.";
	static final String TIMEOUT_MESSAGE = "Timeout occurred. Please note the time in the report does not reflect the time until the timeout.";
	static final String NOT_RUN_PREFIX = "not run: ";
	/** Number of parallel test JVMs of all configurations (default: the number of processors, 1 with -Dparallel=false). */
	static final String THREADS_PROPERTY = "qtjambi.junit.threads";
	/** Prefix of test.jobs@&lt;spec&gt;: number of parallel test JVMs (Android: emulators) of one configuration. */
	static final String JOBS_PREFIX = "test.jobs.";

	/**
	 * test.jobs@&lt;spec&gt; (platform.properties, tests.properties or -D), null if not set.
	 * It wins over {@value #THREADS_PROPERTY}.
	 */
	static String testJobs(Project project, String spec) {
		if(spec==null || spec.isEmpty())
			return null;
		String value = PlatformProperties.lookup(project, JOBS_PREFIX, spec, null);
		if(value==null || value.trim().isEmpty())
			return null;
		try {
			return Integer.toString(Math.max(1, Integer.parseInt(value.trim())));
		} catch (NumberFormatException e) {
			throw new BuildException(PlatformProperties.key(JOBS_PREFIX, spec) + " must be a number: " + value);
		}
	}

	private String jvm = "java";
	private File dir;
	private File todir;
	private int threads = 1;
	private long timeout;
	private boolean showOutput;
	private String label = "main";
	private Path classpath;
	private final Commandline vmArgs = new Commandline();
	private final Environment env = new Environment();
	private final Union tests = new Union();
	private final List<ConfigProperty> config = new ArrayList<>();

	public void setJvm(String jvm) { this.jvm = jvm; }
	public void setDir(File dir) { this.dir = dir; }
	public void setTodir(File todir) { this.todir = todir; }
	public void setThreads(int threads) { this.threads = Math.max(1, threads); }
	/** Timeout per test class (JVM) in milliseconds; 0: none. */
	public void setTimeout(long timeout) { this.timeout = timeout; }
	/** Also log the output of the test JVMs (it is always in the XML result). */
	public void setShowOutput(boolean showOutput) { this.showOutput = showOutput; }
	/** Name of this run in run-&lt;label&gt;.json (e.g. main, initialization). */
	public void setLabel(String label) { this.label = label; }

	public Path createClasspath() {
		if (classpath == null)
			classpath = new Path(getProject());
		return classpath.createPath();
	}

	public Commandline.Argument createJvmarg() { return vmArgs.createArgument(); }
	public void addEnv(Environment.Variable variable) { env.addVariable(variable); }
	public Union createTests() { return tests; }

	public static class ConfigProperty {
		String name, value;
		public void setName(String name) { this.name = name; }
		public void setValue(String value) { this.value = value; }
	}

	public void addConfig(ConfigProperty property) { config.add(property); }

	// ---------------------------------------------------------------- execution

	/** Result of one test (or of the class itself, method == null) in the legacy XML terms. */
	static final class Outcome {
		final String method;
		String kind = "pass"; // pass, failure, error, skipped
		String type, message, stack;
		double time;
		Outcome(String method) { this.method = method; }
	}

	private final AtomicInteger[] totals = {new AtomicInteger(), new AtomicInteger(), new AtomicInteger(), new AtomicInteger(), new AtomicInteger()};
	private static final int T_TESTS = 0, T_FAILURES = 1, T_ERRORS = 2, T_SKIPPED = 3, T_CRASHED = 4;

	@Override
	public void execute() throws BuildException {
		if (todir == null)
			throw new BuildException("todir is required", getLocation());
		if (classpath == null)
			throw new BuildException("classpath is required", getLocation());
		List<String> classNames = new ArrayList<>();
		for (Resource resource : tests) {
			String name = resource.getName().replace('\\', '/');
			if (name.endsWith(".java"))
				name = name.substring(0, name.length() - 5);
			else if (name.endsWith(".class"))
				name = name.substring(0, name.length() - 6);
			else
				continue;
			classNames.add(name.replace('/', '.'));
		}
		if (classNames.isEmpty()) {
			// e.g. -Dtest selecting only initialization tests: keep the results of the previous run
			log("No test classes selected", Project.MSG_VERBOSE);
			return;
		}
		todir.mkdirs();
		{
			String testJobs = testJobs(getProject(), getProject().getProperty("qtjambi.osname"));
			if(testJobs!=null)
				threads = Integer.parseInt(testJobs);
		}
		long start = System.currentTimeMillis();
		log("Running " + classNames.size() + " test classes with the JUnit Platform (" + threads + " parallel JVMs)", Project.MSG_INFO);
		ExecutorService executor = Executors.newFixedThreadPool(Math.min(threads, Math.max(1, classNames.size())));
		try {
			List<Future<?>> futures = new ArrayList<>();
			for (String className : classNames) {
				futures.add(executor.submit(() -> {
					try {
						runClass(className);
					} catch (IOException | RuntimeException e) {
						log("Test " + className + " could not be run: " + e, Project.MSG_ERR);
					}
					return null;
				}));
			}
			for (Future<?> future : futures) {
				try {
					future.get();
				} catch (java.util.concurrent.ExecutionException e) {
					log(e.getCause().toString(), Project.MSG_ERR);
				}
			}
		} catch (InterruptedException e) {
			Thread.currentThread().interrupt();
			throw new BuildException("interrupted", e, getLocation());
		} finally {
			executor.shutdownNow();
		}
		long end = System.currentTimeMillis();
		log(String.format(java.util.Locale.ROOT, "Tests run: %1$d, Failures: %2$d, Errors: %3$d, Skipped: %4$d, crashed or timed out JVMs: %5$d, Time elapsed: %6$.1f sec",
				totals[T_TESTS].get(), totals[T_FAILURES].get(), totals[T_ERRORS].get(), totals[T_SKIPPED].get(), totals[T_CRASHED].get(), (end - start) / 1000.0),
				Project.MSG_INFO);
		writeRunFile(classNames.size(), start, end);
	}

	private void runClass(String className) throws IOException {
		File eventsFile = new File(todir, "events" + File.separator + className + ".jsonl");
		File logFile = new File(todir, "logs" + File.separator + className + ".log");
		eventsFile.getParentFile().mkdirs();
		logFile.getParentFile().mkdirs();
		Files.deleteIfExists(eventsFile.toPath());
		List<String> command = new ArrayList<>();
		command.add(jvm);
		for (String arg : vmArgs.getArguments()) {
			if (!arg.isEmpty())
				command.add(arg);
		}
		command.add("-cp");
		command.add(classpath.toString());
		command.add(MAIN_CLASS);
		command.add("--events");
		command.add(eventsFile.getAbsolutePath());
		command.add(className);
		ProcessBuilder builder = new ProcessBuilder(command);
		if (dir != null)
			builder.directory(dir);
		builder.redirectErrorStream(true);
		builder.redirectInput(ProcessBuilder.Redirect.INHERIT); // test.attach waits for input
		Map<String, String> environment = builder.environment();
		for (Environment.Variable variable : env.getVariablesVector()) {
			if (variable.getKey() != null && variable.getValue() != null)
				environment.put(variable.getKey(), variable.getValue());
		}
		log("Running " + className, Project.MSG_INFO);
		long start = System.currentTimeMillis();
		Process process = builder.start();
		Thread pump = pumpOutput(process.getInputStream(), logFile, className);
		boolean timedOut = false;
		int exitCode;
		try {
			if (timeout > 0) {
				if (!process.waitFor(timeout, TimeUnit.MILLISECONDS)) {
					timedOut = true;
					destroyTree(process);
					process.waitFor(30, TimeUnit.SECONDS);
				}
			} else {
				process.waitFor();
			}
			pump.join(30000);
		} catch (InterruptedException e) {
			destroyTree(process);
			Thread.currentThread().interrupt();
			throw new IOException("interrupted", e);
		}
		exitCode = process.isAlive() ? -1 : process.exitValue();
		long end = System.currentTimeMillis();
		String output = new String(Files.readAllBytes(logFile.toPath()), StandardCharsets.UTF_8);
		Evaluation evaluation = evaluate(className, readEvents(eventsFile), exitCode, timedOut, output);
		if (!timedOut)
			attachCrashLog(evaluation, dir != null ? dir : new File("."));
		writeXml(className, evaluation, start, end, output);
		Files.deleteIfExists(logFile.toPath()); // the output is in the XML result
		File logDir = logFile.getParentFile();
		String[] left = logDir.list();
		if (left != null && left.length == 0)
			logDir.delete();
		summarize(className, evaluation, end - start, exitCode, timedOut);
	}

	/** Lines of a crash log taken into the report: header, problematic frame and the stacks of the crashing thread. */
	static final int CRASH_LOG_LINES = 120;

	/**
	 * A crashed test JVM writes hs_err_pid&lt;pid&gt;.log into its working directory (for a JVM on another host copied
	 * back by CrossHostLauncher, or there by RemoteAnt): its beginning (summary, problematic frame, native and Java
	 * frames of the crashing thread) goes to the crash report of the test, the problematic frame to its message.
	 */
	static void attachCrashLog(Evaluation evaluation, File workDir) {
		Outcome crash = evaluation.crashOutcome;
		if (crash == null || evaluation.pid <= 0)
			return;
		File log = new File(workDir, "hs_err_pid" + evaluation.pid + ".log");
		if (!log.isFile())
			return;
		List<String> lines;
		try {
			lines = Files.readAllLines(log.toPath(), StandardCharsets.ISO_8859_1);
		} catch (IOException e) {
			return;
		}
		String frame = null;
		for (int i = 0; i < lines.size() - 1 && frame == null; i++) {
			if (lines.get(i).startsWith("# Problematic frame:"))
				frame = lines.get(i + 1).replaceFirst("^#\\s*", "").trim();
		}
		if (frame != null && !frame.isEmpty())
			crash.message += " Problematic frame: " + frame;
		StringBuilder excerpt = new StringBuilder();
		for (int i = 0; i < Math.min(CRASH_LOG_LINES, lines.size()); i++)
			excerpt.append(lines.get(i)).append('\n');
		if (lines.size() > CRASH_LOG_LINES)
			excerpt.append("[... ").append(lines.size() - CRASH_LOG_LINES).append(" more lines in ").append(log.getAbsolutePath()).append(" ...]\n");
		crash.stack = crash.message + "\n===== " + log.getName() + " =====\n" + excerpt + "===== end of the test output =====\n"
				+ crash.stack.substring(crash.stack.indexOf('\n') + 1);
	}

	/** Copies the process output to the log file (and to the ant log with showoutput). */
	private Thread pumpOutput(InputStream in, File logFile, String className) {
		Thread thread = new Thread(() -> {
			try (BufferedReader reader = new BufferedReader(new InputStreamReader(in, StandardCharsets.UTF_8));
				 Writer out = new OutputStreamWriter(new FileOutputStream(logFile), StandardCharsets.UTF_8)) {
				String line;
				while ((line = reader.readLine()) != null) {
					out.write(line);
					out.write('\n');
					if (showOutput)
						log(line, Project.MSG_INFO);
				}
			} catch (IOException e) {
				log("output of " + className + ": " + e, Project.MSG_WARN);
			}
		}, "output " + className);
		thread.setDaemon(true);
		thread.start();
		return thread;
	}

	/** Ends the process and its child processes. */
	private static void destroyTree(Process process) {
		try {
			process.descendants().forEach(ProcessHandle::destroyForcibly);
		} catch (RuntimeException e) {
			// no process handles: only the process itself
		}
		process.destroyForcibly();
	}

	// ---------------------------------------------------------------- evaluation of the events

	static final class Evaluation {
		final Map<String, Outcome> outcomes = new LinkedHashMap<>(); // by unique id of the test
		Outcome classOutcome; // problem of the class itself (container failed, crash before a test, launcher error)
		boolean planFinished;
		String javaVersion, javaVendor;
		/** Process id of the test JVM (on its host), -1 if unknown. */
		long pid = -1;
		/** The outcome a crash or timeout was reported on. */
		Outcome crashOutcome;
		int tests, failures, errors, skipped;
		boolean crashed;
	}

	/** First line of the fatal error report of HotSpot (hs_err), printed to the output of the crashing JVM. */
	static final String FATAL_ERROR_MARKER = "# A fatal error has been detected by the Java Runtime Environment";

	/**
	 * Whether the output contains the JVM's fatal error report: null if not, otherwise the test method started last
	 * before it ("##qtjambi[start] ...[method:name()]" of ForkMain), "" if none.
	 */
	static String fatalErrorDuring(String output) {
		if (output == null)
			return null;
		int index = output.indexOf(FATAL_ERROR_MARKER);
		if (index < 0)
			return null;
		int start = output.lastIndexOf("##qtjambi[start]", index);
		if (start < 0)
			return "";
		int lineEnd = output.indexOf('\n', start);
		String line = lineEnd < 0 || lineEnd > index ? output.substring(start, index) : output.substring(start, lineEnd);
		java.util.regex.Matcher matcher = java.util.regex.Pattern.compile("\\[method:([^\\]]*)\\]").matcher(line);
		return matcher.find() ? matcher.group(1) : "";
	}

	static Evaluation evaluate(String className, List<Map<String, Object>> events, int exitCode, boolean timedOut, String output) {
		return evaluate(className, events, exitCode, timedOut, output, CRASH_MESSAGE, TIMEOUT_MESSAGE);
	}

	/**
	 * Evaluates the events of one test class (also used by AndroidTestTask with its own crash and timeout messages).
	 * @param exitCode exit code of the test process, -1 if unknown
	 */
	@SuppressWarnings("unchecked")
	static Evaluation evaluate(String className, List<Map<String, Object>> events, int exitCode, boolean timedOut, String output,
			String crashMessage, String timeoutMessage) {
		Evaluation evaluation = new Evaluation();
		Map<String, String> methodById = new HashMap<>();
		Map<String, String> parentById = new HashMap<>();
		Map<String, Long> startTimes = new HashMap<>();
		Map<String, String> containerSkips = new HashMap<>(); // container id -> reason (skipped or aborted)
		Map<String, Map<String, Object>> containerFailures = new LinkedHashMap<>();
		List<String> started = new ArrayList<>();
		for (Map<String, Object> event : events) {
			String type = (String) event.get("event");
			String id = (String) event.get("id");
			boolean test = "test".equals(event.get("kind"));
			if ("jvm".equals(type)) {
				evaluation.javaVersion = (String) event.get("javaVersion");
				evaluation.javaVendor = (String) event.get("javaVendor");
				evaluation.pid = number(event.get("pid"));
			} else if ("plan".equals(type)) {
				for (Object o : (List<Object>) event.get("tests")) {
					Map<String, Object> t = (Map<String, Object>) o;
					String testId = (String) t.get("id");
					methodById.put(testId, methodName(t));
					if (t.get("parent") != null)
						parentById.put(testId, (String) t.get("parent"));
					evaluation.outcomes.put(testId, null);
				}
			} else if ("planFinished".equals(type)) {
				evaluation.planFinished = true;
			} else if ("started".equals(type)) {
				if (test) {
					started.add(id);
					startTimes.put(id, number(event.get("time")));
					methodById.putIfAbsent(id, methodName(event));
				}
			} else if ("skipped".equals(type)) {
				if (test) {
					Outcome outcome = new Outcome(methodById.containsKey(id) ? methodById.get(id) : methodName(event));
					outcome.kind = "skipped";
					outcome.message = (String) event.get("reason");
					evaluation.outcomes.put(id, outcome);
				} else {
					containerSkips.put(id, (String) event.get("reason"));
				}
			} else if ("finished".equals(type)) {
				String status = (String) event.get("status");
				if (test) {
					Outcome outcome = new Outcome(methodById.containsKey(id) ? methodById.get(id) : methodName(event));
					Long begin = startTimes.get(id);
					if (begin != null)
						outcome.time = (number(event.get("time")) - begin) / 1000.0;
					applyStatus(outcome, status, event);
					evaluation.outcomes.put(id, outcome);
				} else if ("FAILED".equals(status)) {
					containerFailures.put(id, event);
				} else if ("ABORTED".equals(status)) {
					containerSkips.put(id, (String) event.get("message"));
				}
			}
		}
		// the test running when the JVM crashed or was killed
		String running = null;
		for (int i = started.size() - 1; i >= 0; i--) {
			Outcome outcome = evaluation.outcomes.get(started.get(i));
			if (outcome == null) {
				running = started.get(i);
				break;
			}
		}
		// A thread left running by a test (e.g. without join) may crash the JVM while later tests run or after the last
		// one: the plan finishes and the exit code may be 0 or 1 like a regular run, only the JVM's fatal error report
		// in the output shows the crash.
		String fatalErrorDuring = fatalErrorDuring(output);
		boolean fatalError = fatalErrorDuring != null;
		// A native abort after the last test (e.g. qFatal while Qt cleans up at process exit) writes no fatal error
		// report: only the exit code shows it. 0 and 1 are the regular results of ForkMain, 2 a launcher failure,
		// -1 means unknown (AndroidTestTask passes no exit code).
		boolean abortedAfterPlan = evaluation.planFinished && exitCode != -1 && (exitCode < 0 || exitCode > 2);
		// exit code 2: ForkMain caught a failure of the launcher itself (reported below), not a crash of the JVM
		boolean abnormal = timedOut || (!evaluation.planFinished && exitCode != 2) || fatalError || abortedAfterPlan;
		if (abnormal) {
			evaluation.crashed = true;
			Outcome crash = new Outcome(running == null ? "unknown" : methodById.get(running));
			crash.kind = "error";
			crash.type = "junit.framework.AssertionFailedError";
			crash.message = timedOut ? timeoutMessage : crashMessage + (exitCode >= 0 ? " Exit code: " + exitCode + "." : "");
			if (!timedOut && running == null && fatalError)
				crash.message += " The JVM reported a fatal error " + (fatalErrorDuring.isEmpty() ? "after its last test"
						: "while " + fatalErrorDuring + " was running") + "; the crashing thread may have been started by an earlier test.";
			else if (!timedOut && running == null && abortedAfterPlan)
				crash.message += " The JVM ended abnormally after all tests had finished (e.g. a native abort while shutting down).";
			crash.stack = crash.message + "\n" + tail(output, 60);
			evaluation.crashOutcome = crash;
			if (running != null)
				evaluation.outcomes.put(running, crash);
			else
				evaluation.classOutcome = crash;
		} else if (exitCode == 2) {
			Outcome failure = new Outcome("unknown");
			failure.kind = "error";
			failure.type = "LauncherError";
			failure.message = "the test launcher failed (exit code 2)";
			failure.stack = tail(output, 60);
			evaluation.classOutcome = failure;
		}
		// no test at all: the class was not discovered (e.g. the engine for its tests is missing), not an empty success
		if (!abnormal && evaluation.classOutcome == null && evaluation.outcomes.isEmpty() && containerFailures.isEmpty() && containerSkips.isEmpty()) {
			Outcome none = new Outcome("initializationError");
			none.kind = "error";
			none.type = "NoTestsFound";
			none.message = "No tests found in " + className + ": no test engine discovered the class";
			none.stack = none.message;
			evaluation.classOutcome = none;
		}
		// failures of containers (class initialization, @BeforeAll/@BeforeClass, engine)
		for (Map<String, Object> event : containerFailures.values()) {
			if (evaluation.classOutcome != null)
				break;
			Outcome failure = new Outcome("initializationError");
			applyStatus(failure, "FAILED", event);
			evaluation.classOutcome = failure;
		}
		// tests without result: skipped with their class, or not reached
		for (Map.Entry<String, Outcome> entry : evaluation.outcomes.entrySet()) {
			if (entry.getValue() != null)
				continue;
			Outcome outcome = new Outcome(methodById.get(entry.getKey()));
			outcome.kind = "skipped";
			String reason = null;
			for (String parent = parentById.get(entry.getKey()); parent != null && reason == null; parent = parentById.get(parent))
				reason = containerSkips.get(parent);
			if (reason == null) {
				for (String id : containerSkips.keySet()) {
					if (entry.getKey().startsWith(id)) {
						reason = containerSkips.get(id);
						break;
					}
				}
			}
			outcome.message = reason != null ? reason
					: NOT_RUN_PREFIX + (abnormal ? "the test JVM ended before" : evaluation.classOutcome != null ? "the class failed before" : "no result");
			entry.setValue(outcome);
		}
		for (Outcome outcome : evaluation.outcomes.values()) {
			evaluation.tests++;
			switch (outcome.kind) {
			case "failure": evaluation.failures++; break;
			case "error": evaluation.errors++; break;
			case "skipped": evaluation.skipped++; break;
			default: break;
			}
		}
		if (evaluation.classOutcome != null) {
			evaluation.tests++;
			if ("failure".equals(evaluation.classOutcome.kind))
				evaluation.failures++;
			else
				evaluation.errors++;
		}
		return evaluation;
	}

	private static void applyStatus(Outcome outcome, String status, Map<String, Object> event) {
		if ("SUCCESSFUL".equals(status))
			return;
		outcome.type = (String) event.get("exception");
		outcome.message = (String) event.get("message");
		outcome.stack = (String) event.get("stack");
		if ("ABORTED".equals(status))
			outcome.kind = "skipped";
		else
			outcome.kind = Boolean.TRUE.equals(event.get("assertion")) ? "failure" : "error";
	}

	private static String methodName(Map<String, Object> event) {
		Object method = event.get("method");
		if (method != null)
			return (String) method;
		Object name = event.get("name");
		return name != null ? (String) name : String.valueOf(event.get("id"));
	}

	private static long number(Object o) {
		return o instanceof Number ? ((Number) o).longValue() : 0;
	}

	private static String tail(String output, int lines) {
		int index = output.length();
		for (int i = 0; i < lines && index > 0; i++) {
			index = output.lastIndexOf('\n', index - 2);
			if (index < 0) {
				index = 0;
				break;
			}
		}
		return output.substring(index).trim();
	}

	static List<Map<String, Object>> readEvents(File file) throws IOException {
		if (!file.isFile())
			return new ArrayList<>();
		return parseEvents(new String(Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8));
	}

	/** The events of an events file's content (lines cut off by a crash are skipped). */
	static List<Map<String, Object>> parseEvents(String content) {
		List<Map<String, Object>> events = new ArrayList<>();
		for (String line : content.split("\r?\n")) {
			if (line.trim().isEmpty())
				continue;
			try {
				Object value = new Json(line).value();
				if (value instanceof Map) {
					@SuppressWarnings("unchecked")
					Map<String, Object> map = (Map<String, Object>) value;
					events.add(map);
				}
			} catch (RuntimeException e) {
				// a line cut off by a crash
			}
		}
		return events;
	}

	// ---------------------------------------------------------------- output

	private void writeXml(String className, Evaluation evaluation, long start, long end, String output) throws IOException {
		String host;
		try {
			host = InetAddress.getLocalHost().getHostName();
		} catch (IOException e) {
			host = "localhost";
		}
		Map<String, String> properties = new LinkedHashMap<>();
		for (ConfigProperty property : config) {
			if (property.name != null && property.value != null)
				properties.put(property.name, property.value);
		}
		writeXml(new File(todir, "TEST-" + className + ".xml"), className, evaluation, start, end, output, host, properties);
	}

	/** Writes the JUnit XML result of one class in the format of Ant's XML formatter (also used by AndroidTestTask). */
	static void writeXml(File file, String className, Evaluation evaluation, long start, long end, String output,
			String host, Map<String, String> properties) throws IOException {
		StringBuilder xml = new StringBuilder("<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n");
		xml.append("<testsuite errors=\"").append(evaluation.errors).append("\" failures=\"").append(evaluation.failures)
		   .append("\" hostname=\"").append(escape(host)).append("\" name=\"").append(escape(className))
		   .append("\" skipped=\"").append(evaluation.skipped).append("\" tests=\"").append(evaluation.tests)
		   .append("\" time=\"").append(String.format(java.util.Locale.ROOT, "%.3f", (end - start) / 1000.0))
		   .append("\" timestamp=\"").append(utc(start)).append("\">\n");
		xml.append("  <properties>\n");
		for (Map.Entry<String, String> property : properties.entrySet())
			xml.append("    <property name=\"").append(escape(property.getKey())).append("\" value=\"").append(escape(property.getValue())).append("\" />\n");
		if (evaluation.javaVersion != null)
			xml.append("    <property name=\"java.version\" value=\"").append(escape(evaluation.javaVersion)).append("\" />\n");
		if (evaluation.javaVendor != null)
			xml.append("    <property name=\"java.vendor\" value=\"").append(escape(evaluation.javaVendor)).append("\" />\n");
		xml.append("    <property name=\"test.launcher\" value=\"platform\" />\n");
		xml.append("  </properties>\n");
		if (evaluation.classOutcome != null)
			appendTestcase(xml, className, evaluation.classOutcome);
		for (Outcome outcome : evaluation.outcomes.values())
			appendTestcase(xml, className, outcome);
		xml.append("  <system-out>").append(cdata(output)).append("</system-out>\n");
		xml.append("  <system-err><![CDATA[]]></system-err>\n");
		xml.append("</testsuite>\n");
		File dir = file.getAbsoluteFile().getParentFile();
		if (dir != null)
			dir.mkdirs();
		try (Writer writer = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.UTF_8)) {
			writer.write(xml.toString());
		}
	}

	/** Timestamp in UTC without zone, as Ant's XML formatter writes it. */
	static String utc(long millis) {
		SimpleDateFormat format = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss");
		format.setTimeZone(java.util.TimeZone.getTimeZone("UTC"));
		return format.format(new Date(millis));
	}

	private static void appendTestcase(StringBuilder xml, String className, Outcome outcome) {
		xml.append("  <testcase classname=\"").append(escape(className)).append("\" name=\"").append(escape(outcome.method))
		   .append("\" time=\"").append(String.format(java.util.Locale.ROOT, "%.3f", outcome.time)).append('"');
		switch (outcome.kind) {
		case "pass":
			xml.append(" />\n");
			return;
		case "skipped":
			xml.append(">\n    <skipped");
			if (outcome.message != null)
				xml.append(" message=\"").append(escape(outcome.message)).append('"');
			xml.append(" />\n  </testcase>\n");
			return;
		default:
			xml.append(">\n    <").append(outcome.kind);
			if (outcome.message != null)
				xml.append(" message=\"").append(escape(outcome.message)).append('"');
			if (outcome.type != null)
				xml.append(" type=\"").append(escape(outcome.type)).append('"');
			xml.append('>').append(escape(outcome.stack == null ? "" : outcome.stack)).append("</").append(outcome.kind).append(">\n  </testcase>\n");
		}
	}

	private void summarize(String className, Evaluation evaluation, long millis, int exitCode, boolean timedOut) {
		totals[T_TESTS].addAndGet(evaluation.tests);
		totals[T_FAILURES].addAndGet(evaluation.failures);
		totals[T_ERRORS].addAndGet(evaluation.errors);
		totals[T_SKIPPED].addAndGet(evaluation.skipped);
		if (evaluation.crashed)
			totals[T_CRASHED].incrementAndGet();
		String line = String.format(java.util.Locale.ROOT, "Tests run: %1$d, Failures: %2$d, Errors: %3$d, Skipped: %4$d, Time elapsed: %5$.3f sec %6$s",
				evaluation.tests, evaluation.failures, evaluation.errors, evaluation.skipped, millis / 1000.0, className);
		log(line, evaluation.failures + evaluation.errors > 0 ? Project.MSG_WARN : Project.MSG_INFO);
		if (timedOut)
			log("Test " + className + " timed out after " + timeout + " ms", Project.MSG_WARN);
		else if (evaluation.crashed)
			log("Test " + className + " crashed (exit code " + exitCode + ")", Project.MSG_WARN);
		else if (evaluation.planFinished && exitCode != 0 && exitCode != 1)
			log("Test JVM of " + className + " ended with exit code " + exitCode + " after all tests had finished", Project.MSG_WARN);
		if (evaluation.failures + evaluation.errors > 0)
			log("Test " + className + " FAILED", Project.MSG_WARN);
	}

	/** run-&lt;label&gt;.json: configuration and totals of this run, read by the test report. */
	private void writeRunFile(int classes, long start, long end) {
		StringBuilder json = new StringBuilder("{\n  \"launcher\": \"platform\",\n  \"label\": ").append(Json.quote(label))
				.append(",\n  \"startUtc\": ").append(Json.quote(utc(start)))
				.append(",\n  \"durationSeconds\": ").append((end - start) / 1000)
				.append(",\n  \"classes\": ").append(classes)
				.append(",\n  \"tests\": ").append(totals[T_TESTS].get())
				.append(",\n  \"failures\": ").append(totals[T_FAILURES].get())
				.append(",\n  \"errors\": ").append(totals[T_ERRORS].get())
				.append(",\n  \"skipped\": ").append(totals[T_SKIPPED].get())
				.append(",\n  \"crashedJvms\": ").append(totals[T_CRASHED].get())
				.append(",\n  \"config\": {");
		boolean first = true;
		for (ConfigProperty property : config) {
			if (property.name == null || property.value == null)
				continue;
			json.append(first ? "\n    " : ",\n    ").append(Json.quote(property.name)).append(": ").append(Json.quote(property.value));
			first = false;
		}
		json.append("\n  }\n}\n");
		File file = new File(todir, "run-" + label + ".json");
		try (OutputStream out = new FileOutputStream(file)) {
			out.write(json.toString().getBytes(StandardCharsets.UTF_8));
		} catch (IOException e) {
			log("cannot write " + file + ": " + e, Project.MSG_WARN);
		}
	}

	private static String escape(String text) {
		StringBuilder s = new StringBuilder(text.length());
		for (int i = 0; i < text.length(); i++) {
			char c = text.charAt(i);
			switch (c) {
			case '&': s.append("&amp;"); break;
			case '<': s.append("&lt;"); break;
			case '>': s.append("&gt;"); break;
			case '"': s.append("&quot;"); break;
			case '\n': s.append("&#10;"); break;
			case '\r': s.append("&#13;"); break;
			case '\t': s.append("&#9;"); break;
			default:
				if (c < 0x20 || c == 0xFFFE || c == 0xFFFF)
					s.append('?'); // not allowed in XML 1.0
				else
					s.append(c);
			}
		}
		return s.toString();
	}

	private static String cdata(String text) {
		StringBuilder s = new StringBuilder(text.length());
		for (int i = 0; i < text.length(); i++) {
			char c = text.charAt(i);
			if ((c < 0x20 && c != '\n' && c != '\r' && c != '\t') || c == 0xFFFE || c == 0xFFFF)
				s.append('?'); // not allowed in XML 1.0
			else
				s.append(c);
		}
		// "]]>" inside the text ends the section: split it into two sections
		return "<![CDATA[" + s.toString().replace("]]>", "]]]]><![CDATA[>") + "]]>";
	}

	/** Minimal JSON reader for the event lines (objects, arrays, strings, numbers, booleans, null). */
	static final class Json {
		private final String s;
		private int i;

		Json(String s) { this.s = s; }

		Object value() {
			skip();
			char c = s.charAt(i);
			switch (c) {
			case '{': return object();
			case '[': return array();
			case '"': return string();
			case 't': i += 4; return Boolean.TRUE;
			case 'f': i += 5; return Boolean.FALSE;
			case 'n': i += 4; return null;
			default: return number();
			}
		}

		private Map<String, Object> object() {
			Map<String, Object> map = new LinkedHashMap<>();
			i++;
			skip();
			if (s.charAt(i) == '}') { i++; return map; }
			while (true) {
				skip();
				String key = string();
				skip();
				i++; // ':'
				map.put(key, value());
				skip();
				if (s.charAt(i++) == '}')
					return map;
			}
		}

		private List<Object> array() {
			List<Object> list = new ArrayList<>();
			i++;
			skip();
			if (s.charAt(i) == ']') { i++; return list; }
			while (true) {
				list.add(value());
				skip();
				if (s.charAt(i++) == ']')
					return list;
			}
		}

		private String string() {
			StringBuilder b = new StringBuilder();
			i++; // opening quote
			while (true) {
				char c = s.charAt(i++);
				if (c == '"')
					return b.toString();
				if (c != '\\') {
					b.append(c);
					continue;
				}
				char e = s.charAt(i++);
				switch (e) {
				case 'n': b.append('\n'); break;
				case 'r': b.append('\r'); break;
				case 't': b.append('\t'); break;
				case 'b': b.append('\b'); break;
				case 'f': b.append('\f'); break;
				case 'u': b.append((char) Integer.parseInt(s.substring(i, i + 4), 16)); i += 4; break;
				default: b.append(e);
				}
			}
		}

		private Number number() {
			int start = i;
			while (i < s.length() && "+-0123456789.eE".indexOf(s.charAt(i)) >= 0)
				i++;
			String n = s.substring(start, i);
			if (n.isEmpty())
				throw new IllegalArgumentException("unexpected character at " + start);
			if (n.contains(".") || n.contains("e") || n.contains("E"))
				return Double.valueOf(n);
			return Long.valueOf(n);
		}

		private void skip() {
			while (i < s.length() && Character.isWhitespace(s.charAt(i)))
				i++;
		}

		static String quote(String value) {
			StringBuilder b = new StringBuilder("\"");
			for (int k = 0; k < value.length(); k++) {
				char c = value.charAt(k);
				switch (c) {
				case '"': b.append("\\\""); break;
				case '\\': b.append("\\\\"); break;
				case '\n': b.append("\\n"); break;
				case '\r': b.append("\\r"); break;
				case '\t': b.append("\\t"); break;
				default:
					if (c < 0x20) b.append(String.format("\\u%04x", (int) c));
					else b.append(c);
				}
			}
			return b.append('"').toString();
		}
	}
}
