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

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/**
 * Minimal measuring harness without external dependencies (no JMH).
 * Each measurement: warm-up rounds, then measuring rounds of fixed duration; result in ns/op.
 */
final class Harness {

    interface Op {
        /** Runs the operation {@code n} times and returns a value that must not be optimized away. */
        long run(int n);
    }

    static volatile long sink;

    final int warmupRounds;
    final int measureRounds;
    final long roundMillis;
    final String filter;
    final List<String> csv = new ArrayList<>();

    Harness(int warmupRounds, int measureRounds, long roundMillis, String filter) {
        this.warmupRounds = warmupRounds;
        this.measureRounds = measureRounds;
        this.roundMillis = roundMillis;
        this.filter = filter;
    }

    void bench(String name, Op op) {
        if (filter != null && !name.contains(filter))
            return;
        settle();
        // batch size such that one batch takes about 1 ms
        int batch = 1;
        while (true) {
            long t0 = System.nanoTime();
            sink += op.run(batch);
            long dt = System.nanoTime() - t0;
            if (dt > 1_000_000 || batch >= (1 << 24))
                break;
            batch <<= 1;
        }
        for (int i = 0; i < warmupRounds; i++)
            round(op, batch);
        double[] results = new double[measureRounds];
        for (int i = 0; i < measureRounds; i++)
            results[i] = round(op, batch);
        double mean = 0;
        for (double r : results) mean += r;
        mean /= results.length;
        double var = 0;
        for (double r : results) var += (r - mean) * (r - mean);
        double sd = results.length > 1 ? Math.sqrt(var / (results.length - 1)) : 0;
        double min = Double.MAX_VALUE;
        for (double r : results) min = Math.min(min, r);
        System.out.printf(Locale.ROOT, "%-34s %10.2f ns/op  +- %7.2f  (min %8.2f, %dx%d ms)%n",
                name, mean, sd, min, measureRounds, roundMillis);
        csv.add(String.format(Locale.ROOT, "%s;%.3f;%.3f;%.3f", name, mean, sd, min));
    }

    /**
     * Decouples the benchmarks: collects the garbage of the previous benchmark and waits until
     * QtJambi's cleanup thread has disposed it. Otherwise the cleanup runs concurrently with the
     * next benchmark and competes for the same locks (e.g. millions of QPoint from
     * QPoint.transposed doubled the time of childEvent(newWrapper) for about 15 s).
     * Same idleness check as ApplicationInitializer.runGCAndWaitForCleanup in the autotests,
     * but with a longer timeout.
     */
    private static void settle() {
        long deadline = System.nanoTime() + 60_000_000_000L;
        Thread referenceHandler = findThread("Reference Handler");
        Thread cleanup = findThread("QtJambiCleanupThread");
        for (int gc = 0; gc < 2; gc++) {
            System.gc();
            int idleChecks = 0;
            // require several consecutive idle checks: the cleanup thread briefly waits between references
            while (idleChecks < 5 && System.nanoTime() < deadline) {
                boolean referenceHandlerIdle = referenceHandler == null || !referenceHandler.isAlive()
                        || hasFrame(referenceHandler, "java.lang.ref.Reference", "waitForReferencePendingList");
                boolean cleanupIdle = cleanup == null || !cleanup.isAlive()
                        || ((cleanup.getState() == Thread.State.WAITING || cleanup.getState() == Thread.State.TIMED_WAITING)
                            && hasFrame(cleanup, "java.lang.ref.ReferenceQueue", "remove"));
                idleChecks = referenceHandlerIdle && cleanupIdle ? idleChecks + 1 : 0;
                try {
                    Thread.sleep(10);
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                    return;
                }
            }
        }
    }

    private static Thread findThread(String name) {
        for (Thread t : Thread.getAllStackTraces().keySet()) {
            if (name.equals(t.getName()))
                return t;
        }
        return null;
    }

    private static boolean hasFrame(Thread thread, String className, String methodPrefix) {
        for (StackTraceElement e : thread.getStackTrace()) {
            if (className.equals(e.getClassName()) && e.getMethodName().startsWith(methodPrefix))
                return true;
        }
        return false;
    }

    private double round(Op op, int batch) {
        long ops = 0;
        long end = System.nanoTime() + roundMillis * 1_000_000L;
        long t0 = System.nanoTime();
        long now;
        do {
            sink += op.run(batch);
            ops += batch;
            now = System.nanoTime();
        } while (now < end);
        return (double) (now - t0) / ops;
    }
}
