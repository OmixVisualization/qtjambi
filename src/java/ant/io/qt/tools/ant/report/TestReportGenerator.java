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

package io.qt.tools.ant.report;

import java.io.BufferedInputStream;
import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.Date;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.TreeSet;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.regex.PatternSyntaxException;

import javax.xml.stream.XMLInputFactory;
import javax.xml.stream.XMLStreamConstants;
import javax.xml.stream.XMLStreamException;
import javax.xml.stream.XMLStreamReader;

/**
 * Reads the JUnit XML results of all test configurations and writes a single-page HTML report
 * (index.html, report.css, report.js, data.js, logs/) that shows the results as a matrix of
 * test x configuration.
 * <p>
 * A configuration is derived from the result directory <code>&lt;version&gt;/test/&lt;spec&gt;/results</code> with
 * spec = osname[-arch][-debug] (io.qt.tools.ant.TestDirs), or of the former layout
 * <code>&lt;version&gt;/test/&lt;osname&gt;/junitxml-&lt;kind&gt;[&lt;arch&gt;|&lt;jdk&gt;]</code>; its key is &lt;version&gt;/&lt;spec&gt;.
 * The configuration suffix that the legacy formatter appends to the suite name
 * (e.g. <code>"  (6·12·1, release, windows-x64)"</code>) is removed.
 * <p>
 * Has no dependency on Ant, so it can also run standalone via {@link #main(String[])}.
 */
public final class TestReportGenerator {

	/** Minimal logging interface, implemented by the ant task or by stdout. */
	public interface Log {
		void info(String message);
		void warn(String message);
	}

	// status letters used in data.js; known failures use the lower case letter
	static final char PASS = 'P', FAIL = 'F', ERROR = 'E', SKIP = 'S', CRASH = 'C', TIMEOUT = 'T', NOTRUN = 'N', ABSENT = '-';

	private static final Pattern SUITE_SUFFIX = Pattern.compile("[\\s\\u00a0]+\\([^()]*\\)\\s*$");
	private static final Pattern RESULT_DIR = Pattern.compile("junitxml-(release|debug)(.*)");
	private static final Pattern DIGITS = Pattern.compile("\\d+");
	/** Separator of message regex and reason in tests.known-issues: '|' with whitespace on both sides. */
	private static final Pattern REASON_SEPARATOR = Pattern.compile("\\s\\|\\s");
	// favicon.ico: copy of www/favicon.ico
	private static final String[] RESOURCES = {"index.html", "report.css", "report.js", "favicon.ico"};
	/** Testcase names that do not denote a test method but a problem of the whole class. */
	private static final String[] CLASS_LEVEL_NAMES = {"unknown", "BeforeFirstTest", "initializationError", "classMethod", ""};
	private static final int MAX_LOG_SLICE = 16000;
	private static final int MAX_STACK = 24000;

	private final List<File> inputFiles = new ArrayList<>();
	private File outputDir;
	private File knownIssuesFile;
	private String logMode = "failed";
	private String title = "QtJambi Test Results";
	private Log log = new Log() {
		@Override public void info(String message) { System.out.println(message); }
		@Override public void warn(String message) { System.err.println(message); }
	};

	public void addInputFile(File file) { inputFiles.add(file); }
	public void setOutputDir(File outputDir) { this.outputDir = outputDir; }
	public void setKnownIssuesFile(File knownIssuesFile) { this.knownIssuesFile = knownIssuesFile; }
	/** failed (default): logs of classes with problems only; all; none. */
	public void setLogMode(String logMode) { this.logMode = logMode; }
	public void setTitle(String title) { this.title = title; }
	public void setLog(Log log) { this.log = log; }
	private boolean history;
	/**
	 * Keeps a snapshot of each configuration's results in &lt;version&gt;/test/history/&lt;osname&gt;_&lt;kind&gt;/
	 * (one per run, named after its newest result) and compares with the earlier ones: changes since the previous
	 * run and the course of each problem.
	 */
	public void setHistory(boolean history) { this.history = history; }
	/** Number of earlier runs shown per test. */
	static final int HISTORY_DEPTH = 10;

	// ---------------------------------------------------------------- model

	static final class Config {
		String key, version, osname, family, kind, arch = "", jdk = "", host = "", timestamp = "", newest = "";
		String qtVersion = "", javaVersion = "", toolchain = "", launcher = "";
		boolean qtInferred;
		int index;
		double duration;
		long wallSeconds = -1;
		int crashedJvms;
		final int[] counts = new int[128];
		File resultDir, historyDir;
		/** Earlier runs, oldest first (at most HISTORY_DEPTH). */
		final List<Snapshot> history = new ArrayList<>();
	}

	/** Results of one earlier run of a configuration: classes and the tests that were not passed or skipped. */
	static final class Snapshot {
		String time = "";
		final java.util.Set<String> classes = new java.util.HashSet<>();
		/** "class#method" (class level: "class#") -> status letter */
		final Map<String, Character> problems = new HashMap<>();

		char status(String className, String key) {
			Character status = problems.get(key);
			if (status != null)
				return status;
			return classes.contains(className) ? PASS : ABSENT;
		}
	}

	static final class MethodResult {
		final String name;
		char status = PASS;
		double time;
		String type, message, stack, logSlice, known;
		MethodResult(String name) { this.name = name; }
	}

	static final class ClassResult {
		final String className;
		final Config config;
		double time;
		final Map<String, MethodResult> methods = new LinkedHashMap<>();
		MethodResult classIssue; // crash, timeout or failure outside of a test method
		String out = "", err = "";
		String logPath;
		ClassResult(String className, Config config) { this.className = className; this.config = config; }
	}

	static final class KnownIssue {
		final String configGlob, testGlob, reason;
		final Pattern configPattern, testPattern, messagePattern;
		final int line;
		int hits;
		KnownIssue(int line, String configGlob, String testGlob, String messageRegex, String reason) {
			this.line = line;
			this.configGlob = configGlob;
			this.testGlob = testGlob;
			this.reason = reason;
			this.configPattern = glob(configGlob);
			this.testPattern = glob(testGlob);
			this.messagePattern = messageRegex.isEmpty() ? null : Pattern.compile(messageRegex, Pattern.DOTALL);
		}
		boolean matches(String config, String test, String text) {
			return configPattern.matcher(config).matches()
					&& testPattern.matcher(test).matches()
					&& (messagePattern == null || messagePattern.matcher(text).find());
		}
		private static Pattern glob(String glob) {
			StringBuilder regex = new StringBuilder();
			for (char c : glob.toCharArray()) {
				switch (c) {
				case '*': regex.append(".*"); break;
				case '?': regex.append('.'); break;
				default: regex.append(Pattern.quote(String.valueOf(c)));
				}
			}
			return Pattern.compile(regex.toString());
		}
	}

	private final Map<String, Config> configs = new LinkedHashMap<>();
	/** className -> configKey -> result */
	private final Map<String, Map<String, ClassResult>> classes = new TreeMap<>();
	private final List<KnownIssue> knownIssues = new ArrayList<>();

	// ---------------------------------------------------------------- entry points

	public static void main(String[] args) throws Exception {
		if (args.length < 2) {
			System.err.println("usage: TestReportGenerator <output dir> <qtjambi root dir> [known-issues file] [failed|all|none] [history]");
			System.exit(1);
		}
		TestReportGenerator generator = new TestReportGenerator();
		generator.setOutputDir(new File(args[0]));
		File root = new File(args[1]);
		File[] versions = root.listFiles();
		if (versions != null) {
			for (File version : versions) {
				File[] osnames = new File(version, "test").listFiles();
				if (osnames == null)
					continue;
				for (File osname : osnames) {
					File[] resultDirs = osname.listFiles();
					if (resultDirs == null)
						continue;
					for (File resultDir : resultDirs) {
						// test/<spec>/results, former layout test/<osname>/junitxml-<kind>[<arch>]
						if (!resultDir.getName().equals("results") && !resultDir.getName().startsWith("junitxml-"))
							continue;
						File[] xmls = resultDir.listFiles();
						if (xmls == null)
							continue;
						for (File xml : xmls) {
							if (xml.getName().startsWith("TEST-") && xml.getName().endsWith(".xml"))
								generator.addInputFile(xml);
						}
					}
				}
			}
		}
		if (args.length > 2 && !args[2].isEmpty())
			generator.setKnownIssuesFile(new File(args[2]));
		if (args.length > 3)
			generator.setLogMode(args[3]);
		if (args.length > 4)
			generator.setHistory("history".equals(args[4]));
		generator.generate();
	}

	public void generate() throws IOException {
		if (outputDir == null)
			throw new IllegalStateException("output directory not set");
		long start = System.currentTimeMillis();
		readKnownIssues();
		Collections.sort(inputFiles);
		XMLInputFactory factory = XMLInputFactory.newInstance();
		factory.setProperty(XMLInputFactory.SUPPORT_DTD, false);
		factory.setProperty(XMLInputFactory.IS_SUPPORTING_EXTERNAL_ENTITIES, false);
		factory.setProperty(XMLInputFactory.IS_COALESCING, true);
		int unreadable = 0;
		for (File file : inputFiles) {
			try {
				readResultFile(factory, file);
			} catch (XMLStreamException | RuntimeException e) {
				++unreadable;
				log.warn("Cannot read " + file + ": " + e.getMessage());
			}
		}
		inferMissingQtVersions();
		for (Config config : configs.values())
			readRunFiles(config);
		List<Config> orderedConfigs = orderConfigs();
		for (Map<String, ClassResult> perConfig : classes.values()) {
			for (ClassResult result : perConfig.values()) {
				attributeClassIssue(result);
				applyKnownIssues(result);
			}
		}
		if (history) {
			for (Config config : orderedConfigs)
				updateHistory(config);
		}
		outputDir.mkdirs();
		writeLogs();
		countResults();
		for (String resource : RESOURCES)
			copyResource(resource);
		writeData(orderedConfigs);
		log.info(String.format("Test report: %1$d result files (%2$d unreadable), %3$d configurations, %4$d test classes -> %5$s (%6$.1f s)",
				inputFiles.size(), unreadable, configs.size(), classes.size(),
				new File(outputDir, "index.html").getAbsolutePath(), (System.currentTimeMillis() - start) / 1000.0));
	}

	// ---------------------------------------------------------------- reading

	private void readKnownIssues() throws IOException {
		if (knownIssuesFile == null || !knownIssuesFile.isFile())
			return;
		try (BufferedReader reader = new BufferedReader(new InputStreamReader(new FileInputStream(knownIssuesFile), StandardCharsets.UTF_8))) {
			String line;
			int lineNumber = 0;
			while ((line = reader.readLine()) != null) {
				++lineNumber;
				if (lineNumber == 1 && line.startsWith("﻿"))
					line = line.substring(1); // byte order mark
				String trimmed = line.trim();
				if (trimmed.isEmpty() || trimmed.startsWith("#"))
					continue;
				// the globs contain no '|'; the message regex may (alternation), so regex and reason
				// are separated by the last '|' with whitespace on both sides
				String[] columns = trimmed.split("\\s*\\|\\s*", 3);
				if (columns.length < 3) {
					log.warn(knownIssuesFile + ":" + lineNumber + ": expected 'config-glob | test-glob | message-regex | reason'");
					continue;
				}
				String regex = columns[2];
				String reason = "";
				Matcher separator = REASON_SEPARATOR.matcher(regex);
				int separatorStart = -1, separatorEnd = -1;
				while (separator.find()) {
					separatorStart = separator.start();
					separatorEnd = separator.end();
				}
				if (separatorStart >= 0) {
					reason = regex.substring(separatorEnd).trim();
					regex = regex.substring(0, separatorStart).trim();
				} else if (regex.equals("|") || regex.startsWith("| ")) {
					// empty regex followed by the reason
					reason = regex.substring(1).trim();
					regex = "";
				}
				try {
					knownIssues.add(new KnownIssue(lineNumber, columns[0], columns[1], regex, reason));
				} catch (PatternSyntaxException e) {
					log.warn(knownIssuesFile + ":" + lineNumber + ": " + e.getMessage());
				}
			}
		}
	}

	private Config configFor(File file) {
		File resultDir = file.getAbsoluteFile().getParentFile();
		File osDir = resultDir.getParentFile();
		File testDir = osDir == null ? null : osDir.getParentFile();
		File versionDir = testDir == null ? null : testDir.getParentFile();
		Matcher matcher = RESULT_DIR.matcher(resultDir.getName());
		String version = versionDir != null && testDir != null && "test".equals(testDir.getName()) ? versionDir.getName() : "";
		String osname = osDir != null ? osDir.getName() : "";
		String kind = "", rest = "", key, historyName;
		if ("results".equals(resultDir.getName())) {
			// test/<spec>/results with spec = osname[-arch][-debug] (TestDirs; macOS is tested per architecture)
			String spec = osname;
			kind = spec.endsWith("-debug") ? "debug" : "release";
			if (spec.endsWith("-debug"))
				osname = spec.substring(0, spec.length() - "-debug".length());
			for (String arch : new String[] {"arm64", "x64"}) {
				if (osname.equals("macos-" + arch)) {
					osname = "macos";
					rest = arch;
				}
			}
			key = version + "/" + spec;
			historyName = spec;
		} else {
			// former layout test/<osname>/junitxml-<kind>[<arch>|<jdk>]
			if (matcher.matches()) {
				kind = matcher.group(1);
				rest = matcher.group(2);
			} else {
				kind = resultDir.getName();
			}
			key = version + "/" + osname + (rest.isEmpty() || DIGITS.matcher(rest).matches() ? "" : "-" + rest) + ("debug".equals(kind) ? "-debug" : "");
			historyName = osname + "_" + kind + rest;
		}
		Config config = configs.get(key);
		if (config == null) {
			config = new Config();
			config.key = key;
			config.resultDir = resultDir;
			if (testDir != null && "test".equals(testDir.getName()))
				config.historyDir = new File(testDir, "history" + File.separator + safeName(historyName));
			config.version = version;
			config.osname = osname;
			config.kind = kind;
			if (!rest.isEmpty()) {
				if (DIGITS.matcher(rest).matches())
					config.jdk = rest;
				else
					config.arch = rest;
			}
			int dash = osname.indexOf('-');
			config.family = dash > 0 ? osname.substring(0, dash) : osname;
			if (osname.contains("llvm-mingw"))
				config.toolchain = "llvm-mingw";
			else if (osname.contains("mingw"))
				config.toolchain = "mingw";
			configs.put(key, config);
		}
		return config;
	}

	private static String stripSuffix(String name) {
		return name == null ? "" : SUITE_SUFFIX.matcher(name).replaceFirst("");
	}

	private void readResultFile(XMLInputFactory factory, File file) throws IOException, XMLStreamException {
		Config config = configFor(file);
		try (InputStream stream = new BufferedInputStream(new FileInputStream(file))) {
			XMLStreamReader reader = factory.createXMLStreamReader(stream);
			try {
				ClassResult result = null;
				MethodResult current = null;
				boolean currentIsClassLevel = false;
				String textTarget = null;
				StringBuilder text = new StringBuilder();
				while (reader.hasNext()) {
					int event = reader.next();
					if (event == XMLStreamConstants.START_ELEMENT) {
						String element = reader.getLocalName();
						switch (element) {
						case "testsuite": {
							String className = stripSuffix(reader.getAttributeValue(null, "name"));
							result = new ClassResult(className, config);
							result.time = parseDouble(reader.getAttributeValue(null, "time"));
							config.duration += result.time;
							String host = reader.getAttributeValue(null, "hostname");
							if (host != null && config.host.isEmpty())
								config.host = host;
							String timestamp = reader.getAttributeValue(null, "timestamp");
							if (timestamp != null && (config.timestamp.isEmpty() || timestamp.compareTo(config.timestamp) < 0))
								config.timestamp = timestamp;
							if (timestamp != null && timestamp.compareTo(config.newest) > 0)
								config.newest = timestamp;
							Map<String, ClassResult> perConfig = classes.get(className);
							if (perConfig == null)
								classes.put(className, perConfig = new HashMap<>());
							perConfig.put(config.key, result);
							break;
						}
						case "property":
							readProperty(config, reader.getAttributeValue(null, "name"), reader.getAttributeValue(null, "value"));
							break;
						case "testcase": {
							if (result == null)
								break;
							String name = reader.getAttributeValue(null, "name");
							if (name == null)
								name = "";
							String className = stripSuffix(reader.getAttributeValue(null, "classname"));
							currentIsClassLevel = isClassLevelName(name) || (!className.isEmpty() && !className.equals(result.className));
							current = new MethodResult(name);
							current.time = parseDouble(reader.getAttributeValue(null, "time"));
							if (!currentIsClassLevel) {
								MethodResult previous = result.methods.get(name);
								// keep the worse result if a method appears twice
								if (previous == null || rank(previous.status) <= rank(PASS))
									result.methods.put(name, current);
							}
							break;
						}
						case "failure":
						case "error":
						case "skipped":
							if (current != null) {
								char status = element.equals("failure") ? FAIL : element.equals("error") ? ERROR : SKIP;
								current.type = reader.getAttributeValue(null, "type");
								current.message = reader.getAttributeValue(null, "message");
								if (status == SKIP && current.message != null && current.message.startsWith("not run: ")) {
									// qtjambi-test: a test not reached because its JVM or class failed before
									status = NOTRUN;
								} else if (status != SKIP) {
									String message = current.message == null ? "" : current.message;
									if (message.contains("exited abnormally") || message.contains("crashed"))
										status = CRASH;
									else if (message.startsWith("Timeout") || message.contains("timed out"))
										status = TIMEOUT;
								}
								current.status = status;
								textTarget = "stack";
								text.setLength(0);
							}
							break;
						case "system-out":
						case "system-err":
							textTarget = element;
							text.setLength(0);
							break;
						default:
							break;
						}
					} else if (event == XMLStreamConstants.CHARACTERS || event == XMLStreamConstants.CDATA) {
						if (textTarget != null)
							text.append(reader.getText());
					} else if (event == XMLStreamConstants.END_ELEMENT) {
						String element = reader.getLocalName();
						switch (element) {
						case "failure":
						case "error":
						case "skipped":
							if (current != null && text.length() > 0)
								current.stack = truncate(text.toString().trim(), MAX_STACK);
							textTarget = null;
							break;
						case "testcase":
							if (current != null && currentIsClassLevel && result != null && rank(current.status) > rank(PASS)) {
								if (result.classIssue == null || rank(current.status) > rank(result.classIssue.status))
									result.classIssue = current;
							}
							current = null;
							currentIsClassLevel = false;
							break;
						case "system-out":
							if (result != null)
								result.out = text.toString();
							textTarget = null;
							break;
						case "system-err":
							if (result != null)
								result.err = text.toString();
							textTarget = null;
							break;
						default:
							break;
						}
					}
				}
			} finally {
				reader.close();
			}
		}
	}

	private static boolean isClassLevelName(String name) {
		for (String n : CLASS_LEVEL_NAMES) {
			if (n.equals(name))
				return true;
		}
		return false;
	}

	/** Takes over the few ant properties that describe the configuration; everything else is ignored. */
	private static void readProperty(Config config, String name, String value) {
		if (name == null || value == null || value.isEmpty())
			return;
		switch (name) {
		case "qtjambi.qtversion.bundle": // full Qt version the tests ran with
		case "qt.version":
			// qt.version is sometimes only major.minor; keep the most precise value
			if (value.length() > config.qtVersion.length())
				config.qtVersion = value;
			break;
		case "java.version":
			if (config.javaVersion.isEmpty())
				config.javaVersion = value;
			break;
		case "qtjambi.compiler":
			if (config.toolchain.isEmpty())
				config.toolchain = value;
			break;
		case "test.launcher":
			// results of qtjambi-test and of the Android test app on the JUnit Platform (which writes no run-*.json)
			config.launcher = value;
			break;
		default:
			break;
		}
	}

	// ---------------------------------------------------------------- evaluation

	static int rank(char status) {
		switch (status) {
		case CRASH: return 9;
		case TIMEOUT: return 8;
		case ERROR: return 7;
		case FAIL: return 6;
		case 'c': case 't': case 'e': case 'f': return 4;
		case NOTRUN: return 3;
		case PASS: return 2;
		case SKIP: return 1;
		default: return 0;
		}
	}

	/**
	 * A crash or timeout is reported by ant as a pseudo testcase. The test that was running is the
	 * last one with a "Start test Class.method" line in the output.
	 */
	private void attributeClassIssue(ClassResult result) {
		MethodResult issue = result.classIssue;
		if (issue == null || (issue.status != CRASH && issue.status != TIMEOUT))
			return;
		String simpleName = result.className.substring(result.className.lastIndexOf('.') + 1);
		String marker = "Start test " + simpleName + ".";
		String lastStarted = null;
		for (String stream : new String[] {result.out, result.err}) {
			int index = stream.lastIndexOf(marker);
			if (index >= 0) {
				int end = index + marker.length();
				while (end < stream.length() && Character.isJavaIdentifierPart(stream.charAt(end)))
					++end;
				lastStarted = stream.substring(index + marker.length(), end);
				break;
			}
		}
		if (lastStarted != null && !lastStarted.isEmpty()) {
			MethodResult method = result.methods.get(lastStarted);
			if (method == null || rank(method.status) < rank(issue.status)) {
				MethodResult crashed = new MethodResult(lastStarted);
				crashed.status = issue.status;
				crashed.type = issue.type;
				crashed.message = issue.message + " (last test started in the class)";
				crashed.stack = issue.stack;
				crashed.time = issue.time;
				result.methods.put(lastStarted, crashed);
			}
		}
	}

	private void applyKnownIssues(ClassResult result) {
		if (knownIssues.isEmpty())
			return;
		List<MethodResult> candidates = new ArrayList<>(result.methods.values());
		if (result.classIssue != null)
			candidates.add(result.classIssue);
		for (MethodResult method : candidates) {
			if (rank(method.status) < rank(FAIL))
				continue;
			boolean classLevel = method == result.classIssue;
			String test = classLevel ? result.className : result.className + "." + method.name;
			String text = (method.type == null ? "" : method.type) + "\n" + (method.message == null ? "" : method.message) + "\n"
					+ (method.stack == null ? "" : method.stack) + "\n"
					+ (method.status == CRASH || method.status == TIMEOUT || classLevel ? result.out + "\n" + result.err : methodLog(result, method.name));
			for (KnownIssue known : knownIssues) {
				if (known.matches(result.config.key, test, text)) {
					known.hits++;
					method.known = known.reason.isEmpty() ? "known (line " + known.line + ")" : known.reason;
					method.status = Character.toLowerCase(method.status);
					break;
				}
			}
		}
	}

	static final String MARKER_START = "##qtjambi[start] ", MARKER_END = "##qtjambi[end] ";

	/**
	 * The part of the class output belonging to the test method: between the start and end markers of the test
	 * launcher (qtjambi-test), otherwise from the "Start test Class.method" line of the tests to the next one.
	 */
	private static String methodLog(ClassResult result, String method) {
		String sliced = markerSlice(result.out, method);
		if (sliced == null)
			sliced = startTestSlice(result, method);
		if (sliced.length() > MAX_LOG_SLICE) {
			int head = MAX_LOG_SLICE / 4;
			return sliced.substring(0, head) + "\n[... " + (sliced.length() - MAX_LOG_SLICE) + " characters omitted ...]\n"
					+ sliced.substring(sliced.length() - (MAX_LOG_SLICE - head));
		}
		return sliced;
	}

	/** Output between "##qtjambi[start] &lt;id&gt;" and "##qtjambi[end] &lt;id&gt;" of the method, or null without markers. */
	private static String markerSlice(String out, String method) {
		// unique ids: Vintage .../[test:method(Class)], Jupiter .../[method:method(...)]
		String[] tokens = {"[test:" + method + "(", "[method:" + method + "("};
		int index = out.indexOf(MARKER_START);
		while (index >= 0) {
			int lineEnd = out.indexOf('\n', index);
			if (lineEnd < 0)
				lineEnd = out.length();
			String id = out.substring(index + MARKER_START.length(), lineEnd).trim();
			for (String token : tokens) {
				if (id.contains(token)) {
					int end = out.indexOf(MARKER_END + id, lineEnd);
					if (end < 0) {
						end = out.length(); // crashed in this test
					} else {
						int endLine = out.indexOf('\n', end);
						end = endLine < 0 ? out.length() : endLine;
					}
					return out.substring(index, end);
				}
			}
			index = out.indexOf(MARKER_START, lineEnd);
		}
		return null;
	}

	private static String startTestSlice(ClassResult result, String method) {
		String simpleName = result.className.substring(result.className.lastIndexOf('.') + 1);
		String marker = "Start test " + simpleName + "." + method;
		StringBuilder slice = new StringBuilder();
		for (String stream : new String[] {result.out, result.err}) {
			int start = indexOfLine(stream, marker);
			if (start < 0)
				continue;
			int end = stream.indexOf("Start test " + simpleName + ".", start + marker.length());
			if (end < 0)
				end = stream.length();
			if (slice.length() > 0)
				slice.append("\n===== stderr =====\n");
			slice.append(stream, start, end);
		}
		return slice.toString();
	}

	/** Finds the marker followed by the end of the identifier, so that "test" does not match "testFoo". */
	private static int indexOfLine(String stream, String marker) {
		int index = stream.indexOf(marker);
		while (index >= 0) {
			int end = index + marker.length();
			if (end >= stream.length() || !Character.isJavaIdentifierPart(stream.charAt(end)))
				return index;
			index = stream.indexOf(marker, end);
		}
		return -1;
	}

	private static boolean hasProblem(ClassResult result) {
		if (result.classIssue != null)
			return true;
		for (MethodResult method : result.methods.values()) {
			if (rank(method.status) > rank(PASS))
				return true;
		}
		return false;
	}

	private void countResults() {
		for (Map<String, ClassResult> perConfig : classes.values()) {
			for (ClassResult result : perConfig.values()) {
				for (MethodResult method : result.methods.values())
					result.config.counts[method.status]++;
				if (result.classIssue != null && result.methods.isEmpty())
					result.config.counts[result.classIssue.status]++;
			}
		}
	}

	private static final Pattern RUN_LAUNCHER = Pattern.compile("\"launcher\"\\s*:\\s*\"([^\"]*)\"");
	private static final Pattern RUN_DURATION = Pattern.compile("\"durationSeconds\"\\s*:\\s*(\\d+)");
	private static final Pattern RUN_CRASHED = Pattern.compile("\"crashedJvms\"\\s*:\\s*(\\d+)");

	/** run-&lt;label&gt;.json of qtjambi-test (JUnit Platform runs): launcher, wall-clock time, crashed JVMs. */
	private void readRunFiles(Config config) {
		File[] files = config.resultDir == null ? null : config.resultDir.listFiles((dir, name) -> name.startsWith("run-") && name.endsWith(".json"));
		if (files == null)
			return;
		for (File file : files) {
			try {
				String text = new String(java.nio.file.Files.readAllBytes(file.toPath()), StandardCharsets.UTF_8);
				Matcher m = RUN_LAUNCHER.matcher(text);
				if (m.find())
					config.launcher = m.group(1);
				m = RUN_DURATION.matcher(text);
				if (m.find())
					config.wallSeconds = Math.max(0, config.wallSeconds) + Long.parseLong(m.group(1));
				m = RUN_CRASHED.matcher(text);
				if (m.find())
					config.crashedJvms += Integer.parseInt(m.group(1));
			} catch (IOException | RuntimeException e) {
				log.warn("Cannot read " + file + ": " + e.getMessage());
			}
		}
	}

	// ---------------------------------------------------------------- history

	private static String historyKey(String className, String method) {
		return className + "#" + (method == null ? "" : method);
	}

	/**
	 * Writes the snapshot of the current results of the configuration (unless it exists) and reads the earlier
	 * snapshots. The snapshot is named after the newest result, so a report of the same results adds nothing.
	 */
	private void updateHistory(Config config) {
		if (config.historyDir == null || config.newest.isEmpty())
			return;
		String current = config.newest.replace(':', '-');
		File currentFile = new File(config.historyDir, current + ".txt");
		try {
			if (!currentFile.isFile()) {
				config.historyDir.mkdirs();
				StringBuilder text = new StringBuilder("time ").append(config.newest).append('\n');
				for (Map.Entry<String, Map<String, ClassResult>> entry : classes.entrySet()) {
					ClassResult result = entry.getValue().get(config.key);
					if (result == null)
						continue;
					text.append("class ").append(entry.getKey()).append('\n');
					if (result.classIssue != null && rank(result.classIssue.status) > rank(PASS))
						text.append("problem ").append(result.classIssue.status).append(' ').append(historyKey(entry.getKey(), null)).append('\n');
					for (MethodResult method : result.methods.values()) {
						if (rank(method.status) > rank(PASS))
							text.append("problem ").append(method.status).append(' ').append(historyKey(entry.getKey(), method.name)).append('\n');
					}
				}
				java.nio.file.Files.write(currentFile.toPath(), text.toString().getBytes(StandardCharsets.UTF_8));
			}
			File[] files = config.historyDir.listFiles((dir, name) -> name.endsWith(".txt") && name.compareTo(current + ".txt") < 0);
			if (files == null)
				return;
			java.util.Arrays.sort(files);
			for (int i = Math.max(0, files.length - HISTORY_DEPTH); i < files.length; i++)
				config.history.add(readSnapshot(files[i]));
		} catch (IOException | RuntimeException e) {
			log.warn("Test history of " + config.key + ": " + e);
		}
	}

	private static Snapshot readSnapshot(File file) throws IOException {
		Snapshot snapshot = new Snapshot();
		for (String line : java.nio.file.Files.readAllLines(file.toPath(), StandardCharsets.UTF_8)) {
			if (line.startsWith("time "))
				snapshot.time = line.substring(5).trim();
			else if (line.startsWith("class "))
				snapshot.classes.add(line.substring(6).trim());
			else if (line.startsWith("problem ") && line.length() > 10)
				snapshot.problems.put(line.substring(10).trim(), line.charAt(8));
		}
		return snapshot;
	}

	/**
	 * Result files without ant properties (Android) carry no Qt version. They get the Qt version of the
	 * other configurations of the same QtJambi version if that one is unambiguous.
	 */
	private void inferMissingQtVersions() {
		Map<String, String> qtByVersion = new HashMap<>();
		for (Config config : configs.values()) {
			if (config.qtVersion.isEmpty())
				continue;
			String known = qtByVersion.get(config.version);
			if (known == null)
				qtByVersion.put(config.version, config.qtVersion);
			else if (!known.isEmpty() && !known.equals(config.qtVersion))
				qtByVersion.put(config.version, ""); // ambiguous
		}
		for (Config config : configs.values()) {
			if (config.qtVersion.isEmpty()) {
				String qt = qtByVersion.get(config.version);
				if (qt != null && !qt.isEmpty()) {
					config.qtVersion = qt;
					config.qtInferred = true;
				}
			}
		}
	}

	private List<Config> orderConfigs() {
		final List<String> families = java.util.Arrays.asList("windows", "linux", "macos", "android", "ios");
		List<Config> ordered = new ArrayList<>(configs.values());
		Collections.sort(ordered, new Comparator<Config>() {
			@Override
			public int compare(Config a, Config b) {
				int c = compareVersions(b.version, a.version);
				if (c != 0) return c;
				int fa = families.indexOf(a.family), fb = families.indexOf(b.family);
				if (fa < 0) fa = families.size();
				if (fb < 0) fb = families.size();
				if (fa != fb) return Integer.compare(fa, fb);
				c = a.osname.compareTo(b.osname);
				if (c != 0) return c;
				c = a.arch.compareTo(b.arch);
				if (c != 0) return c;
				c = b.kind.compareTo(a.kind); // release before debug
				if (c != 0) return c;
				return a.jdk.compareTo(b.jdk);
			}
		});
		for (int i = 0; i < ordered.size(); i++)
			ordered.get(i).index = i;
		return ordered;
	}

	private static int compareVersions(String a, String b) {
		String[] pa = a.split("\\."), pb = b.split("\\.");
		for (int i = 0; i < Math.max(pa.length, pb.length); i++) {
			String sa = i < pa.length ? pa[i] : "", sb = i < pb.length ? pb[i] : "";
			if (DIGITS.matcher(sa).matches() && DIGITS.matcher(sb).matches()) {
				int c = Long.compare(Long.parseLong(sa), Long.parseLong(sb));
				if (c != 0) return c;
			} else {
				int c = sa.compareTo(sb);
				if (c != 0) return c;
			}
		}
		return 0;
	}

	// ---------------------------------------------------------------- output

	private void writeLogs() throws IOException {
		if ("none".equals(logMode))
			return;
		boolean all = "all".equals(logMode);
		for (Map<String, ClassResult> perConfig : classes.values()) {
			for (ClassResult result : perConfig.values()) {
				if (!all && !hasProblem(result))
					continue;
				if (result.out.isEmpty() && result.err.isEmpty())
					continue;
				String relative = "logs/" + safeName(result.config.key) + "/" + result.className + ".txt";
				File file = new File(outputDir, relative);
				file.getParentFile().mkdirs();
				try (Writer writer = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.UTF_8)) {
					writer.write(result.out);
					if (!result.err.isEmpty()) {
						writer.write("\n===== stderr =====\n");
						writer.write(result.err);
					}
				}
				result.logPath = relative;
			}
		}
	}

	private static String safeName(String key) {
		return key.replaceAll("[^A-Za-z0-9._-]+", "_");
	}

	private void copyResource(String name) throws IOException {
		try (InputStream in = TestReportGenerator.class.getResourceAsStream(name)) {
			if (in == null)
				throw new IOException("Missing report resource " + name);
			try (OutputStream out = new FileOutputStream(new File(outputDir, name))) {
				byte[] buffer = new byte[8192];
				int n;
				while ((n = in.read(buffer)) > 0)
					out.write(buffer, 0, n);
			}
		}
	}

	private void writeData(List<Config> orderedConfigs) throws IOException {
		StringTable strings = new StringTable();
		Map<String, int[]> changeCounts = changeCounts();
		File file = new File(outputDir, "data.js");
		try (Writer writer = new OutputStreamWriter(new FileOutputStream(file), StandardCharsets.UTF_8)) {
			JsonWriter json = new JsonWriter(writer);
			writer.write("window.QTJ_REPORT = ");
			json.beginObject();
			json.name("title").value(title);
			json.name("generated").value(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss").format(new Date()));
			json.name("configs").beginArray();
			for (Config config : orderedConfigs) {
				json.beginObject();
				json.name("id").value(config.key);
				json.name("version").value(config.version);
				json.name("os").value(config.osname);
				json.name("family").value(config.family);
				json.name("kind").value(config.kind);
				json.name("arch").value(config.arch);
				json.name("jdk").value(config.jdk);
				json.name("toolchain").value(config.toolchain);
				json.name("host").value(config.host);
				json.name("timestamp").value(config.timestamp);
				// newest result: run and run.init replace their parts at different times
				json.name("newest").value(config.newest);
				json.name("qt").value(config.qtVersion);
				if (config.qtInferred)
					json.name("qtInferred").value(1);
				json.name("duration").value(Math.round(config.duration));
				if (!config.launcher.isEmpty())
					json.name("launcher").value(config.launcher);
				if (config.wallSeconds >= 0)
					json.name("wall").value(config.wallSeconds);
				if (config.crashedJvms > 0)
					json.name("crashedJvms").value(config.crashedJvms);
				// earlier runs (history) and the changes since the latest of them
				json.name("history").beginArray();
				for (Snapshot snapshot : config.history)
					json.value(snapshot.time);
				json.endArray();
				int[] changes = changeCounts.get(config.key);
				if (changes != null) {
					json.name("newProblems").value(changes[0]);
					json.name("fixed").value(changes[1]);
				}
				json.name("counts").beginObject();
				for (char status : "PFESCTNfect".toCharArray()) {
					if (config.counts[status] > 0)
						json.name(String.valueOf(status)).value(config.counts[status]);
				}
				json.endObject();
				json.endObject();
			}
			json.endArray();

			json.name("classes").beginArray();
			for (Map.Entry<String, Map<String, ClassResult>> entry : classes.entrySet()) {
				Map<String, ClassResult> perConfig = entry.getValue();
				ClassResult[] byIndex = new ClassResult[orderedConfigs.size()];
				TreeSet<String> methodNames = new TreeSet<>();
				for (ClassResult result : perConfig.values()) {
					byIndex[result.config.index] = result;
					methodNames.addAll(result.methods.keySet());
				}
				json.beginObject();
				json.name("n").value(entry.getKey());
				// suite durations per configuration (null if the class did not run there)
				json.name("t").beginArray();
				for (ClassResult result : byIndex) {
					if (result == null) json.nullValue();
					else json.value(Math.round(result.time * 10) / 10.0);
				}
				json.endArray();
				// class level issue per configuration
				StringBuilder classStatus = new StringBuilder();
				for (ClassResult result : byIndex)
					classStatus.append(result == null ? ABSENT : result.classIssue == null ? '.' : result.classIssue.status);
				json.name("c").value(classStatus.toString());
				json.name("l").beginArray();
				for (ClassResult result : byIndex) {
					if (result == null || result.logPath == null) json.nullValue();
					else json.value(result.logPath);
				}
				json.endArray();
				json.name("m").beginArray();
				for (String method : methodNames) {
					StringBuilder statuses = new StringBuilder();
					for (ClassResult result : byIndex) {
						if (result == null) {
							statuses.append(ABSENT);
							continue;
						}
						MethodResult m = result.methods.get(method);
						if (m != null)
							statuses.append(m.status);
						else if (result.classIssue != null)
							statuses.append(NOTRUN);
						else
							statuses.append(ABSENT);
					}
					json.beginArray().value(method).value(statuses.toString()).endArray();
				}
				json.endArray();
				// details of everything that is not a plain pass
				json.name("d").beginObject();
				int methodIndex = 0;
				for (String method : methodNames) {
					for (ClassResult result : byIndex) {
						if (result == null)
							continue;
						MethodResult m = result.methods.get(method);
						if (m == null || m.status == PASS)
							continue;
						json.name(methodIndex + ":" + result.config.index);
						writeDetail(json, strings, m, m.status == SKIP ? null : methodLog(result, method));
					}
					++methodIndex;
				}
				for (ClassResult result : byIndex) {
					if (result == null || result.classIssue == null)
						continue;
					json.name("-1:" + result.config.index);
					writeDetail(json, strings, result.classIssue, null);
				}
				json.endObject();
				if (history) {
					// history ("mi:cfg" -> status per earlier run, oldest first) of tests with a problem now or before,
					// and changes since the previous run ("mi:cfg" -> n new problem, f fixed)
					StringBuilder changesJson = new StringBuilder();
					json.name("h").beginObject();
					List<String> keys = new ArrayList<>(methodNames);
					for (int mi = -1; mi < keys.size(); mi++) {
						String method = mi < 0 ? null : keys.get(mi);
						for (Config config : orderedConfigs) {
							if (config.history.isEmpty())
								continue;
							ClassResult result = byIndex[config.index];
							char now = currentStatus(result, method);
							String key = historyKey(entry.getKey(), method);
							StringBuilder line = new StringBuilder();
							boolean problem = rank(now) > rank(PASS);
							for (Snapshot snapshot : config.history) {
								char before = snapshot.status(entry.getKey(), key);
								if (mi < 0 && before == PASS)
									before = '.';
								line.append(before);
								problem |= rank(before) > rank(PASS);
							}
							if (problem)
								json.name(mi + ":" + config.index).value(line.toString());
							char change = change(line.charAt(line.length() - 1), now);
							if (change != 0)
								changesJson.append(mi).append(':').append(config.index).append('=').append(change).append(',');
						}
					}
					json.endObject();
					json.name("x").value(changesJson.toString());
				}
				json.endObject();
			}
			json.endArray();

			json.name("known").beginArray();
			for (KnownIssue known : knownIssues) {
				json.beginObject();
				json.name("line").value(known.line);
				json.name("config").value(known.configGlob);
				json.name("test").value(known.testGlob);
				json.name("regex").value(known.messagePattern == null ? "" : known.messagePattern.pattern());
				json.name("reason").value(known.reason);
				json.name("hits").value(known.hits);
				json.endObject();
			}
			json.endArray();

			json.name("strings").beginArray();
			for (String s : strings.values)
				json.value(s);
			json.endArray();
			json.endObject();
			writer.write(";\n");
		}
	}

	/** Status of a test method (method null: of the class itself, '.' without class level issue) in the current results. */
	private static char currentStatus(ClassResult result, String method) {
		if (result == null)
			return ABSENT;
		if (method == null)
			return result.classIssue == null ? '.' : result.classIssue.status;
		MethodResult m = result.methods.get(method);
		if (m != null)
			return m.status;
		return result.classIssue != null ? NOTRUN : ABSENT;
	}

	/** 'n': a problem now that was none in the previous run; 'f': a problem then that passes now; 0 otherwise. */
	static char change(char before, char now) {
		boolean problemBefore = rank(before) >= rank(FAIL), problemNow = rank(now) >= rank(FAIL);
		if (problemNow && !problemBefore)
			return 'n';
		if (problemBefore && (now == PASS || now == SKIP || now == '.'))
			return 'f';
		return 0;
	}

	/** Number of new problems and of fixed tests since the previous run, per configuration key. */
	private Map<String, int[]> changeCounts() {
		Map<String, int[]> counts = new HashMap<>();
		if (!history)
			return counts;
		for (Map.Entry<String, Map<String, ClassResult>> entry : classes.entrySet()) {
			TreeSet<String> methodNames = new TreeSet<>();
			for (ClassResult result : entry.getValue().values())
				methodNames.addAll(result.methods.keySet());
			List<String> keys = new ArrayList<>(methodNames);
			keys.add(0, null);
			for (Config config : configs.values()) {
				if (config.history.isEmpty())
					continue;
				Snapshot previous = config.history.get(config.history.size() - 1);
				ClassResult result = entry.getValue().get(config.key);
				for (String method : keys) {
					char before = previous.status(entry.getKey(), historyKey(entry.getKey(), method));
					if (method == null && before == PASS)
						before = '.';
					char change = change(before, currentStatus(result, method));
					if (change == 0)
						continue;
					int[] c = counts.get(config.key);
					if (c == null)
						counts.put(config.key, c = new int[2]);
					c[change == 'n' ? 0 : 1]++;
				}
			}
		}
		return counts;
	}

	private static void writeDetail(JsonWriter json, StringTable strings, MethodResult m, String logSlice) throws IOException {
		json.beginObject();
		json.name("s").value(String.valueOf(m.status));
		if (m.time > 0)
			json.name("t").value(m.time);
		if (m.type != null)
			json.name("y").value(strings.index(m.type));
		if (m.message != null)
			json.name("msg").value(strings.index(m.message));
		if (m.stack != null && !m.stack.isEmpty() && !m.stack.equals(m.message))
			json.name("st").value(m.stack);
		if (m.known != null)
			json.name("k").value(strings.index(m.known));
		if (logSlice != null && !logSlice.isEmpty())
			json.name("log").value(logSlice);
		json.endObject();
	}

	private static String truncate(String s, int max) {
		return s.length() <= max ? s : s.substring(0, max) + "\n[... truncated ...]";
	}

	private static double parseDouble(String value) {
		if (value == null)
			return 0;
		try {
			return Double.parseDouble(value.replace(',', '.'));
		} catch (NumberFormatException e) {
			return 0;
		}
	}

	// ---------------------------------------------------------------- helpers

	/** Deduplicates repeated messages (skip reasons, exception types). */
	private static final class StringTable {
		final List<String> values = new ArrayList<>();
		final Map<String, Integer> indexes = new HashMap<>();
		int index(String s) {
			Integer i = indexes.get(s);
			if (i == null) {
				i = values.size();
				values.add(s);
				indexes.put(s, i);
			}
			return i;
		}
	}

	/** Minimal streaming JSON writer; no external dependency. */
	static final class JsonWriter {
		private final Writer out;
		private boolean needComma;
		JsonWriter(Writer out) { this.out = out; }
		private void separator() throws IOException {
			if (needComma)
				out.write(',');
		}
		JsonWriter beginObject() throws IOException { separator(); out.write('{'); needComma = false; return this; }
		JsonWriter endObject() throws IOException { out.write('}'); needComma = true; return this; }
		JsonWriter beginArray() throws IOException { separator(); out.write('['); needComma = false; return this; }
		JsonWriter endArray() throws IOException { out.write(']'); needComma = true; return this; }
		JsonWriter name(String name) throws IOException { separator(); string(name); out.write(':'); needComma = false; return this; }
		JsonWriter value(String value) throws IOException {
			if (value == null) return nullValue();
			separator(); string(value); needComma = true; return this;
		}
		JsonWriter value(long value) throws IOException { separator(); out.write(Long.toString(value)); needComma = true; return this; }
		JsonWriter value(double value) throws IOException {
			separator();
			out.write(Double.isNaN(value) || Double.isInfinite(value) ? "0" : Double.toString(value));
			needComma = true;
			return this;
		}
		JsonWriter nullValue() throws IOException { separator(); out.write("null"); needComma = true; return this; }
		private void string(String s) throws IOException {
			out.write('"');
			for (int i = 0; i < s.length(); i++) {
				char c = s.charAt(i);
				switch (c) {
				case '"': out.write("\\\""); break;
				case '\\': out.write("\\\\"); break;
				case '\n': out.write("\\n"); break;
				case '\r': out.write("\\r"); break;
				case '\t': out.write("\\t"); break;
				case '<': out.write("\\u003c"); break; // keeps "</script>" out of data.js
				default:
					if (c < 0x20 || c == 0x2028 || c == 0x2029)
						out.write(String.format("\\u%04x", (int) c));
					else
						out.write(c);
				}
			}
			out.write('"');
		}
	}
}
