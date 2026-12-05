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

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;

import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QEventLoop;
import io.qt.core.QObject;
import io.qt.core.QPoint;
import io.qt.core.QTimer;
import io.qt.core.QTimerEvent;

/**
 * Micro benchmarks of the transitions Java to native to Java and native to Java to native.
 *
 * Usage: CallBenchmarks [--warmup N] [--iterations N] [--time ms] [--filter text] [--csv file]
 */
public final class CallBenchmarks {

    /** Overrides event() without calling super: a plain callback native to Java. */
    static final class EventSink extends QObject {
        long count;
        @Override
        public boolean event(QEvent event) {
            count++;
            return true;
        }
    }

    /** Overrides event() calling super: native to Java to native. */
    static final class EventSinkSuper extends QObject {
        long count;
        @Override
        public boolean event(QEvent event) {
            count++;
            return super.event(event);
        }
    }

    /** Java event filter (invalidate-after-use path); does not stop the event. */
    static final class Filter extends QObject {
        long count;
        @Override
        public boolean eventFilter(QObject watched, QEvent event) {
            count++;
            return false;
        }
    }

    /** Receives the QTimerEvent of a zero timer and quits the event loop after {@code target} events. */
    static final class TimerSink extends QObject {
        long count, target;
        final QEventLoop loop = new QEventLoop();
        @Override
        protected void timerEvent(QTimerEvent event) {
            if (++count >= target)
                loop.quit();
        }
    }

    // two boxed values alternate: Qt sends no event if a dynamic property is set to an equal value
    private static final Integer V0 = 0, V1 = 1;

    public static void main(String[] args) throws IOException {
        int warmup = 5, iterations = 10;
        long time = 1000;
        String filter = null, csvFile = null;
        for (int i = 0; i < args.length; i++) {
            switch (args[i]) {
            case "--warmup":     warmup = Integer.parseInt(args[++i]); break;
            case "--iterations": iterations = Integer.parseInt(args[++i]); break;
            case "--time":       time = Long.parseLong(args[++i]); break;
            case "--filter":     filter = args[++i]; break;
            case "--csv":        csvFile = args[++i]; break;
            default: throw new IllegalArgumentException("Unknown argument: " + args[i]);
            }
        }
        System.out.println("java.version=" + System.getProperty("java.version")
                + "  vm=" + System.getProperty("java.vm.name"));
        QCoreApplication.initialize(new String[0]);
        try {
            Harness h = new Harness(warmup, iterations, time, filter);
            run(h);
            if (csvFile != null) {
                List<String> lines = new ArrayList<>();
                lines.add("benchmark;mean_ns;sd_ns;min_ns");
                lines.addAll(h.csv);
                Path p = Paths.get(csvFile);
                Files.write(p, lines);
                System.out.println("CSV: " + p.toAbsolutePath());
            }
        } finally {
            QCoreApplication.shutdown();
        }
    }

    static void run(Harness h) {
        // ---------- Java to native ----------
        QTimer timer = new QTimer();
        h.bench("j2n.QTimer.isActive", n -> {
            long c = 0;
            for (int i = 0; i < n; i++)
                if (timer.isActive()) c++;
            return c;
        });

        // value types: released by the garbage collector and QtJambi's cleanup thread, or by dispose()
        QPoint point = new QPoint(3, 4);
        h.bench("j2n.QPoint.transposed(valueRet)", n -> {
            long c = 0;
            for (int i = 0; i < n; i++)
                c += point.transposed().x();
            return c;
        });
        h.bench("j2n.QPoint.transposed+dispose", n -> {
            long c = 0;
            for (int i = 0; i < n; i++) {
                QPoint p = point.transposed();
                c += p.x();
                p.dispose();
            }
            return c;
        });
        h.bench("j2n.new QPoint", n -> {
            long c = 0;
            for (int i = 0; i < n; i++)
                c += new QPoint(3, i).y();
            return c;
        });
        h.bench("j2n.new QPoint+dispose", n -> {
            long c = 0;
            for (int i = 0; i < n; i++) {
                QPoint p = new QPoint(3, i);
                c += p.y();
                p.dispose();
            }
            return c;
        });

        // two object arguments (one nativeId() each), the receiver does not override event()
        QObject plain = new QObject();
        QEvent userEvent = new QEvent(QEvent.Type.User);
        h.bench("j2n.sendEvent(plainReceiver)", n -> {
            long c = 0;
            for (int i = 0; i < n; i++)
                if (QCoreApplication.sendEvent(plain, userEvent)) c++;
            return c;
        });

        // ---------- native to Java ----------
        // the event object already exists in Java: callback with an existing wrapper
        EventSink sink = new EventSink();
        h.bench("n2j.event(existingWrapper)", n -> {
            for (int i = 0; i < n; i++)
                QCoreApplication.sendEvent(sink, userEvent);
            return sink.count;
        });

        EventSinkSuper sinkSuper = new EventSinkSuper();
        h.bench("n2j.event(existingWrapper)+super", n -> {
            for (int i = 0; i < n; i++)
                QCoreApplication.sendEvent(sinkSuper, userEvent);
            return sinkSuper.count;
        });

        // the event filter path: the existing Java event, invalidated after use
        Filter filter = new Filter();
        QObject filtered = new QObject();
        filtered.installEventFilter(filter);
        h.bench("n2j.eventFilter(existingWrapper)", n -> {
            for (int i = 0; i < n; i++)
                QCoreApplication.sendEvent(filtered, userEvent);
            return filter.count;
        });

        // setProperty: Qt sends a QDynamicPropertyChangeEvent created natively, i.e. a new Java wrapper
        // invalidated at the end of the call; reference without Java callback: a plain QObject
        h.bench("baseline.setProperty(plain)", n -> {
            for (int i = 0; i < n; i++)
                plain.setProperty("p", (i & 1) == 0 ? V0 : V1);
            return n;
        });
        h.bench("n2j.event(newWrapper)", n -> {
            for (int i = 0; i < n; i++)
                sink.setProperty("p", (i & 1) == 0 ? V0 : V1);
            return sink.count;
        });
        h.bench("n2j.eventFilter(newWrapper)", n -> {
            for (int i = 0; i < n; i++)
                filtered.setProperty("p", (i & 1) == 0 ? V0 : V1);
            return filter.count;
        });

        // zero timer: one native QTimerEvent per event loop iteration, delivered to the Java timerEvent
        // (includes the event loop iteration)
        TimerSink timerSink = new TimerSink();
        timerSink.startTimer(0);
        h.bench("n2j.timerEvent(newWrapper)", n -> {
            timerSink.count = 0;
            timerSink.target = n;
            timerSink.loop.exec();
            return timerSink.count;
        });

        // Qt creates QChildEvent on the stack: new Java wrapper + QtJambiLink + invalidation.
        // Reference without callback: the same with a parent not overriding event().
        QObject child = new QObject();
        QObject plainParent = new QObject();
        h.bench("baseline.setParent(plainParent)", n -> {
            for (int i = 0; i < n; i++) {
                child.setParent(plainParent);
                child.setParent(null);
            }
            return n;
        });
        EventSink parent = new EventSink();
        h.bench("n2j.childEvent(newWrapper)x2", n -> {
            for (int i = 0; i < n; i++) {
                child.setParent(parent);   // QChildEvent ChildAdded
                child.setParent(null);     // QChildEvent ChildRemoved
            }
            return parent.count;
        });

        timer.dispose();
        plain.dispose();
        sink.dispose();
        sinkSuper.dispose();
        filtered.dispose();
        filter.dispose();
        timerSink.loop.dispose();
        timerSink.dispose();
        child.dispose();
        plainParent.dispose();
        parent.dispose();
        userEvent.dispose();
    }
}
