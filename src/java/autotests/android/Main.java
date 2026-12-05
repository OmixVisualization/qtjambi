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

package io.qt.autotests;

import java.io.File;
import java.lang.reflect.Method;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/**
 * Start-up class of the QtJambi autotest app for Android (app package io.qt.autotests).
 * QtJambi calls Main.main of the application's top level package.
 *
 * Each class runs on the JUnit Platform (io.qt.tools.testlauncher.ForkMain in the app, called by reflection),
 * the execution events go to &lt;files&gt;/results/events.jsonl; AndroidTestTask writes the JUnit XML from them
 * as qtjambi-test does on the desktop.
 *
 * The test classes to run are taken from the application arguments or from the file "tests.txt"
 * in the app's files directory (one class name per line).
 * Arguments of the form -Dkey=value set system properties before the first test class runs
 * (the counterpart of the jvmargs of the desktop runs). Properties QtJambi reads at startup take effect
 * because the tests create the QCoreApplication, whose pre-routine reads them again on Android.
 * At the end the marker file &lt;files&gt;/results/finished is written.
 */
public class Main {

    public static void main(String[] args) {
        File filesDir = filesDir();
        File resultDir = new File(filesDir, "results");
        resultDir.mkdirs();
        File finished = new File(resultDir, "finished");
        finished.delete();
        try {
            List<String> classes = testClasses(args, filesDir);
            System.out.println("QtJambiAutotests: running " + classes);
            Method platform = platformRunner();
            for (String className : classes) {
                // the app runs one class per start: one events file
                Object code = platform.invoke(null, new File(resultDir, "events.jsonl"), Collections.singletonList(className));
                System.out.println("QtJambiAutotests: " + className + " exit code " + code);
            }
        } catch (Throwable t) {
            t.printStackTrace();
        } finally {
            try {
                Files.write(finished.toPath(), "done".getBytes(StandardCharsets.UTF_8));
            } catch (Throwable t) {
                t.printStackTrace();
            }
            System.out.println("QtJambiAutotests: finished");
            System.exit(0);
        }
    }

    private static File filesDir() {
        // Qt's Android activity gives the app's private files directory
        for (String getter : new String[] { "activity", "getContext", "service" }) {
            try {
                Object context = Class.forName("org.qtproject.qt.android.QtNative").getMethod(getter).invoke(null);
                if (context != null) {
                    File dir = (File) context.getClass().getMethod("getFilesDir").invoke(context);
                    if (dir != null)
                        return dir;
                }
            } catch (Throwable t) {
            }
        }
        return new File("/data/data/io.qt.autotests/files");
    }

    private static List<String> testClasses(String[] args, File filesDir) throws Exception {
        List<String> result = new ArrayList<>();
        if (args != null) {
            for (String a : args) {
                for (String s : a.split("[,\\s]+")) {
                    if (s.isEmpty())
                        continue;
                    if (s.startsWith("-D")) {
                        int eq = s.indexOf('=');
                        if (eq > 2)
                            System.setProperty(s.substring(2, eq), s.substring(eq + 1));
                        else if (s.length() > 2)
                            System.setProperty(s.substring(2), "true");
                        continue;
                    }
                    result.add(qualify(s));
                }
            }
        }
        File list = new File(filesDir, "tests.txt");
        if (result.isEmpty() && list.canRead()) {
            for (String l : Files.readAllLines(list.toPath(), StandardCharsets.UTF_8)) {
                l = l.trim();
                if (!l.isEmpty() && !l.startsWith("#"))
                    result.add(qualify(l));
            }
        }
        return result;
    }

    private static String qualify(String name) {
        return name.contains(".") ? name : "io.qt.autotests." + name;
    }

    /** ForkMain.run(File, List) of the JUnit Platform test launcher in the app. */
    private static Method platformRunner() throws ReflectiveOperationException {
        return Class.forName("io.qt.tools.testlauncher.ForkMain").getMethod("run", File.class, List.class);
    }
}
