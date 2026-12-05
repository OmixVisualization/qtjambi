/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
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
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.autotests;

import static org.junit.jupiter.api.Assertions.assertEquals;

import java.util.*;
import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

public class TestReferenceCountingQLayout extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
    }
	
	private static final int COUNT = 20;
	
	@org.junit.jupiter.api.Test public void testStackedLayoutAddAndRemoveWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QStackedLayout layout = new QStackedLayout();
        // Adding and removing runs in its own method: on Android (ART) the list would stay reachable through a register
        // of this frame (d8 removes "widgets = null" as dead store) and keep all widgets alive.
        addAndRemoveWidgets(layout, counter);
        for (int i = 0; i < 50 && counter.get()<COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	private void addAndRemoveWidgets(QStackedLayout layout, AtomicInteger counter) throws InterruptedException {
        List<QWidget> widgets = new ArrayList<>();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
        	w.setVisible(false);
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.addWidget(w);
            QApplication.processEvents();
            widgets.add(w);
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT, layout.count());
        for (int i=0; i<COUNT; ++i) {
            layout.removeWidget(widgets.get(i));
            QApplication.processEvents();
        }
	}
	
	@org.junit.jupiter.api.Test public void testStackedLayoutAddWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QStackedLayout layout = new QStackedLayout();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.addWidget(w);
            QApplication.processEvents();
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT, layout.count());
	}
	
	@org.junit.jupiter.api.Test public void testGridLayoutAddWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QGridLayout layout = new QGridLayout();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.addWidget(w, 0, i, 1, 1);
            QApplication.processEvents();
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT, layout.count());
	}
	
	@org.junit.jupiter.api.Test public void testFormLayoutAddWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QFormLayout layout = new QFormLayout();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.addRow("widget" + i, w);
            QApplication.processEvents();
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT*2, layout.count());
	}
	
	@org.junit.jupiter.api.Test public void testBoxLayoutAddWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QHBoxLayout layout = new QHBoxLayout();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.addWidget(w, i);
            QApplication.processEvents();
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT, layout.count());
	}
	
	@org.junit.jupiter.api.Test public void testStackedLayoutAddStackedWidget() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QStackedLayout layout = new QStackedLayout();
        for (int i=0; i<COUNT; ++i) {
        	QWidget w = new QWidget();
            QtUtilities.getSignalOnDispose(w).connect(counter::incrementAndGet);
            layout.stackWidget(w);
            QApplication.processEvents();
            w = null;
        }
        for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        assertEquals(COUNT, layout.count());
	}
	
	@org.junit.jupiter.api.Test 
	public void testStackedLayoutAddWidgetTwice() {
		QStackedLayout layout = new QStackedLayout();
    	QWidget w = new QWidget();
        layout.addWidget(w);
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addWidget(w));
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.insertWidget(1, w));
	}
	
	@org.junit.jupiter.api.Test 
	public void testFormLayoutAddWidgetTwice() {
		QFormLayout layout = new QFormLayout();
    	QWidget w = new QWidget();
        layout.addWidget(w);
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addRow(w));
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.insertRow(1, w));
	}
	
	@org.junit.jupiter.api.Test 
	public void testGridLayoutAddWidgetTwice() {
		QGridLayout layout = new QGridLayout();
    	QWidget w = new QWidget();
        layout.addWidget(w);
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addWidget(w, 1, 2));
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addWidget(w, 2, 3, 4, 5));
	}
	
	@org.junit.jupiter.api.Test 
	public void testBoxLayoutAddWidgetTwice() {
		QHBoxLayout layout = new QHBoxLayout();
    	QWidget w = new QWidget();
        layout.addWidget(w, 2);
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addWidget(w, 2));
        Assertions.assertThrows(IllegalArgumentException.class, () -> layout.addWidget(w));
	}
}
