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

package io.qt.benchmarks;

import java.io.BufferedReader;
import java.io.File;
import java.io.IOException;
import java.io.InputStreamReader;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/**
 * Runs the benchmarks in separate JVMs, started by the ant target {@code benchmarks} (no QtJambi needed here).
 * <ul>
 * <li>calls: {@link CallBenchmarks} once per configuration</li>
 * <li>startup: {@link StartupBenchmark} several times per configuration and module, alternating between the
 *     configurations (A, B, A, B, ...) so a drift over time does not distort one of them; median, min and max</li>
 * </ul>
 * A configuration is a QtJambi build: the current one (--current) and others to compare with (--compare
 * name=&lt;version directory&gt;, e.g. D:\QtJambi6.12.0\6.12.0, containing distribute and build\&lt;osname&gt;\&lt;kind&gt;).
 * With --aot each configuration is also measured with an AOT cache trained per module (Java 25 and higher).
 * The results are written as CSV to --out.
 */
public final class BenchmarkRunner {

    static final class Config {
        final String name;
        final List<String> jvmArgs;
        final File aotDir;
        Config(String name, List<String> jvmArgs, File aotDir) {
            this.name = name;
            this.jvmArgs = jvmArgs;
            this.aotDir = aotDir;
        }
    }

    private String java = "java", osname, kind = "release", qtLibs, mode = "all", label = "", filter;
    private File out, benchJar;
    private int runs = 10, warmup = 5, iterations = 10;
    private long time = 1000;
    private boolean aot;
    private final List<String> modules = new ArrayList<>(Arrays.asList("core"));
    private final List<String> extraJvmArgs = new ArrayList<>();
    private final Map<String,File> trees = new LinkedHashMap<>();
    private String currentJar, currentLibs;

    public static void main(String[] args) throws Exception {
        BenchmarkRunner runner = new BenchmarkRunner();
        runner.parse(args);
        System.exit(runner.run());
    }

    private void parse(String[] args) {
        for (int i = 0; i < args.length; i++) {
            String value = i + 1 < args.length ? args[i + 1] : null;
            switch (args[i]) {
            case "--java":       java = value; ++i; break;
            case "--osname":     osname = value; ++i; break;
            case "--kind":       kind = value; ++i; break;
            case "--qt-libs":    qtLibs = value; ++i; break;
            case "--bench-jar":  benchJar = new File(value); ++i; break;
            case "--current":    // <qtjambi jar><path separator><QtJambi library directory>
                int idx = value.lastIndexOf(File.pathSeparatorChar);
                currentJar = value.substring(0, idx);
                currentLibs = value.substring(idx + 1);
                ++i;
                break;
            case "--compare":    addCompare(value); ++i; break;
            case "--out":        out = new File(value); ++i; break;
            case "--mode":       mode = value; ++i; break;
            case "--modules":    modules.clear(); modules.addAll(split(value)); ++i; break;
            case "--runs":       runs = Integer.parseInt(value); ++i; break;
            case "--warmup":     warmup = Integer.parseInt(value); ++i; break;
            case "--iterations": iterations = Integer.parseInt(value); ++i; break;
            case "--time":       time = Long.parseLong(value); ++i; break;
            case "--filter":     filter = value.isEmpty() ? null : value; ++i; break;
            case "--label":      label = value; ++i; break;
            case "--aot":        aot = Boolean.parseBoolean(value); ++i; break;
            case "--jvmargs":    extraJvmArgs.addAll(splitBlanks(value)); ++i; break;
            default: throw new IllegalArgumentException("Unknown argument: " + args[i]);
            }
        }
        if (osname == null || qtLibs == null || benchJar == null || currentJar == null || out == null)
            throw new IllegalArgumentException("--osname, --qt-libs, --bench-jar, --current and --out are required");
        if (!Arrays.asList("all", "calls", "startup").contains(mode))
            throw new IllegalArgumentException("--mode: all, calls or startup expected, not " + mode);
    }

    /** name=&lt;version directory&gt;, several separated by commas */
    private void addCompare(String value) {
        for (String entry : split(value)) {
            int idx = entry.indexOf('=');
            if (idx <= 0)
                throw new IllegalArgumentException("--compare: name=<version directory> expected, not " + entry);
            trees.put(entry.substring(0, idx), new File(entry.substring(idx + 1)));
        }
    }

    private static List<String> split(String value) {
        List<String> result = new ArrayList<>();
        for (String s : value.split(","))
            if (!s.trim().isEmpty())
                result.add(s.trim());
        return result;
    }

    private static List<String> splitBlanks(String value) {
        List<String> result = new ArrayList<>();
        for (String s : value.trim().split("\\s+"))
            if (!s.isEmpty())
                result.add(s);
        return result;
    }

    private boolean windows() {
        return osname.startsWith("windows");
    }

    private Config config(String name, String qtjambiJar, String qtjambiLibs) {
        List<String> args = new ArrayList<>();
        args.add("-Dio.qt.library-path-override=" + qtLibs + File.pathSeparator + qtjambiLibs);
        args.add("-Dio.qt.debug=" + kind);
        args.add("-Dio.qt.no-deployment-spec=true");
        args.add("--enable-native-access=ALL-UNNAMED");
        args.addAll(extraJvmArgs);
        // as jar: AOT and CDS caches do not accept directories in the class path
        args.add("-cp");
        args.add(qtjambiJar + File.pathSeparator + benchJar.getAbsolutePath());
        return new Config(name, args, new File(benchJar.getParentFile(), "aot" + File.separator + name));
    }

    private List<Config> configs() {
        List<Config> result = new ArrayList<>();
        result.add(config("current", currentJar, currentLibs));
        for (Map.Entry<String,File> tree : trees.entrySet()) {
            File dir = tree.getValue();
            String version = dir.getName();
            File jar = new File(new File(dir, "distribute"), "qtjambi-" + version + ".jar");
            File libs = new File(new File(new File(new File(dir, "build"), osname), kind), windows() ? "bin" : "lib");
            if (!jar.isFile() || !libs.isDirectory())
                throw new IllegalArgumentException("--compare " + tree.getKey() + ": " + jar + " or " + libs + " not found");
            result.add(config(tree.getKey(), jar.getAbsolutePath(), libs.getAbsolutePath()));
        }
        return result;
    }

    private int run() throws IOException, InterruptedException {
        out.mkdirs();
        String tag = new SimpleDateFormat("yyyyMMdd-HHmmss").format(new Date()) + "-" + kind + (label.isEmpty() ? "" : "-" + label);
        List<Config> configs = configs();
        if (mode.equals("all") || mode.equals("calls")) {
            for (Config config : configs) {
                File csv = new File(out, "calls-" + tag + "-" + config.name + ".csv");
                List<String> cmd = new ArrayList<>(config.jvmArgs);
                cmd.add(CallBenchmarks.class.getName());
                cmd.addAll(Arrays.asList("--warmup", "" + warmup, "--iterations", "" + iterations, "--time", "" + time, "--csv", csv.getAbsolutePath()));
                if (filter != null)
                    cmd.addAll(Arrays.asList("--filter", filter));
                System.out.println("== calls: " + config.name);
                if (exec(cmd, true) == null)
                    return 1;
            }
        }
        if (mode.equals("all") || mode.equals("startup"))
            return startup(configs, tag);
        return 0;
    }

    private int startup(List<Config> configs, String tag) throws IOException, InterruptedException {
        List<String> rows = new ArrayList<>();
        rows.add("module;config;run;jvm_ms;load_ms;init_ms;total_ms");
        List<String> summary = new ArrayList<>();
        for (String module : modules) {
            // configurations of this module, with AOT also <name>+aot
            Map<String,List<String>> runList = new LinkedHashMap<>();
            for (Config config : configs) {
                runList.put(config.name, config.jvmArgs);
                if (aot) {
                    config.aotDir.mkdirs();
                    File cache = new File(config.aotDir, "startup-" + module + ".aot");
                    cache.delete();
                    List<String> train = new ArrayList<>(config.jvmArgs);
                    train.add("-XX:AOTCacheOutput=" + cache.getAbsolutePath());
                    train.add(StartupBenchmark.class.getName());
                    train.add(module);
                    if (exec(train, false) == null || !cache.isFile()) {
                        System.err.println("AOT training failed: " + config.name + "/" + module);
                        return 1;
                    }
                    List<String> withCache = new ArrayList<>(config.jvmArgs);
                    withCache.add("-XX:AOTCache=" + cache.getAbsolutePath());
                    withCache.add("-Xlog:aot=error,cds=error");
                    runList.put(config.name + "+aot", withCache);
                }
            }
            Map<String,List<double[]>> results = new LinkedHashMap<>();
            for (int i = 1; i <= runs; i++) {
                for (Map.Entry<String,List<String>> entry : runList.entrySet()) {
                    List<String> cmd = new ArrayList<>(entry.getValue());
                    cmd.add(StartupBenchmark.class.getName());
                    cmd.add(module);
                    List<String> output = exec(cmd, false);
                    String line = null;
                    if (output != null)
                        for (String l : output)
                            if (l.startsWith("STARTUP;"))
                                line = l;
                    if (line == null) {
                        System.err.println("Startup run failed: " + entry.getKey() + "/" + module);
                        if (output != null)
                            output.forEach(System.err::println);
                        return 1;
                    }
                    String[] f = line.split(";");
                    double[] v = { Double.parseDouble(f[1]), Double.parseDouble(f[2]), Double.parseDouble(f[3]), Double.parseDouble(f[4]) };
                    results.computeIfAbsent(entry.getKey(), k -> new ArrayList<>()).add(v);
                    rows.add(String.format(Locale.ROOT, "%s;%s;%d;%.1f;%.1f;%.1f;%.1f", module, entry.getKey(), i, v[0], v[1], v[2], v[3]));
                }
            }
            for (Map.Entry<String,List<double[]>> entry : results.entrySet()) {
                List<double[]> r = entry.getValue();
                summary.add(String.format(Locale.ROOT, "%-8s %-16s JVM %7.1f | load %7.1f (%.0f-%.0f) | init %7.1f | total %7.1f ms",
                        module, entry.getKey(), median(r, 0), median(r, 1), min(r, 1), max(r, 1), median(r, 2), median(r, 3)));
            }
        }
        File csv = new File(out, "startup-" + tag + ".csv");
        Files.write(csv.toPath(), rows, StandardCharsets.UTF_8);
        System.out.println("Startup (" + runs + " runs, median):");
        summary.forEach(System.out::println);
        System.out.println("CSV: " + csv.getAbsolutePath());
        return 0;
    }

    private static double median(List<double[]> rows, int column) {
        double[] v = rows.stream().mapToDouble(r -> r[column]).sorted().toArray();
        int n = v.length;
        return n % 2 == 1 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2;
    }

    private static double min(List<double[]> rows, int column) {
        return rows.stream().mapToDouble(r -> r[column]).min().orElse(0);
    }

    private static double max(List<double[]> rows, int column) {
        return rows.stream().mapToDouble(r -> r[column]).max().orElse(0);
    }

    /** Runs a JVM with the arguments; returns its output (null on failure), echoed if requested. */
    private List<String> exec(List<String> args, boolean echo) throws IOException, InterruptedException {
        List<String> cmd = new ArrayList<>();
        cmd.add(java);
        cmd.addAll(args);
        Process process = new ProcessBuilder(cmd).redirectErrorStream(true).start();
        List<String> output = new ArrayList<>();
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(process.getInputStream(), StandardCharsets.UTF_8))) {
            String line;
            while ((line = reader.readLine()) != null) {
                output.add(line);
                if (echo)
                    System.out.println(line);
            }
        }
        int exit = process.waitFor();
        if (exit != 0) {
            if (!echo)
                output.forEach(System.err::println);
            System.err.println("Exit code " + exit + ": " + String.join(" ", cmd));
            return null;
        }
        return output;
    }
}
