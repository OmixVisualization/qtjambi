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

import java.lang.management.ManagementFactory;
import java.util.Locale;

import io.qt.core.QCoreApplication;
import io.qt.gui.QGuiApplication;
import io.qt.widgets.QApplication;
import io.qt.widgets.QWidget;

/**
 * Measures the program start in a fresh JVM.
 * Usage: StartupBenchmark [core|gui|widgets] (default: core).
 * Prints one line {@code STARTUP;jvm_ms;load_ms;init_ms;total_ms}:
 * <ul>
 * <li>jvm_ms: process start until main()</li>
 * <li>load_ms: loading QtJambi and the modules up to the application class
 *     (core: QtJambiCore; gui: also QtJambiGui; widgets: also QtJambiWidgets),
 *     i.e. class initialization, libraries and JNI_OnLoad</li>
 * <li>init_ms: initialize() of the application; for widgets also creating a (hidden) QWidget</li>
 * <li>total_ms: process start until the application is ready</li>
 * </ul>
 * {@link BenchmarkRunner} runs it several times and computes the median.
 */
public final class StartupBenchmark {
    public static void main(String[] args) throws Exception {
        long tMain = System.nanoTime();
        long processStartMs = ProcessHandle.current().info().startInstant()
                .map(i -> i.toEpochMilli())
                .orElse(ManagementFactory.getRuntimeMXBean().getStartTime());
        long mainWallMs = System.currentTimeMillis();
        String module = args.length > 0 ? args[0] : "core";
        String appClass;
        switch (module) {
        case "core":    appClass = "io.qt.core.QCoreApplication"; break;
        case "gui":     appClass = "io.qt.gui.QGuiApplication"; break;
        case "widgets": appClass = "io.qt.widgets.QApplication"; break;
        default: throw new IllegalArgumentException("Unknown module: " + module);
        }

        // loads the QtJambi libraries without creating an application
        Class.forName(appClass, true, StartupBenchmark.class.getClassLoader());
        long tLoaded = System.nanoTime();

        QWidget widget = null;
        switch (module) {
        case "core":    QCoreApplication.initialize(new String[0]); break;
        case "gui":     QGuiApplication.initialize(new String[0]); break;
        case "widgets": QApplication.initialize(new String[0]); widget = new QWidget(); break;
        }
        long tInit = System.nanoTime();

        double jvm = mainWallMs - processStartMs;
        double load = (tLoaded - tMain) / 1e6;
        double init = (tInit - tLoaded) / 1e6;
        double total = jvm + (tInit - tMain) / 1e6;
        System.out.printf(Locale.ROOT, "STARTUP;%.1f;%.1f;%.1f;%.1f%n", jvm, load, init, total);
        if (widget != null)
            widget.dispose();
        QCoreApplication.shutdown();
    }
}
