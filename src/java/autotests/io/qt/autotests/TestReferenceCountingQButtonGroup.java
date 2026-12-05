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
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.assertNotNull;

import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.autotests.generated.General;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

public class TestReferenceCountingQButtonGroup extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
        ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
    }
	
	private static final int COUNT = 20;
	
	static void uncalled(){
		QGuiApplication.platformName();
	}
	
	@Test public void testButtonsNull() {
        QButtonGroup g = new QButtonGroup();
        Assertions.assertThrows(NullPointerException.class, () -> g.addButton((QPushButton)null));
        Assertions.assertThrows(NullPointerException.class, () -> g.removeButton(null));
	}
	
	@Test public void testAddButtonTwice() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QButtonGroup g = new QButtonGroup();
        for (int i=0; i<COUNT; ++i) {
            QPushButton act = new QPushButton("button" + i, null);
            General.internalAccess.registerCleaner(act, counter::incrementAndGet);
            g.addButton(act);
            g.addButton(act);
            QApplication.processEvents();
            act = null;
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
        QList<QAbstractButton> buttons = g.buttons();
        assertEquals(COUNT, buttons.size());
        for (int i=0; i<COUNT; ++i) {
        	QAbstractButton button = buttons.removeFirst();
            assertNotNull(button);
            assertEquals("button" + i, button.text());
            g.removeButton(button);
            assertTrue(General.internalAccess.isJavaOwnership(button), "QPushButton does not have java ownership");
            button = null;
            QApplication.processEvents();
        }
        buttons = null;
        for (int i = 0; i < 120 && counter.get()<COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        assertEquals(0, g.buttons().size());
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test public void testAddAndRemoveButton() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QButtonGroup g = new QButtonGroup();
        for (int i=0; i<COUNT; ++i) {
            QPushButton act = new QPushButton("button" + i, null);
            General.internalAccess.registerCleaner(act, counter::incrementAndGet);
            g.addButton(act);
            QApplication.processEvents();
            act = null;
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
        QList<QAbstractButton> buttons = g.buttons();
        assertEquals(COUNT, buttons.size());
        for (int i=0; i<COUNT; ++i) {
        	QAbstractButton button = buttons.removeFirst();
            assertNotNull(button);
            assertEquals("button" + i, button.text());
            g.removeButton(button);
            assertTrue(General.internalAccess.isJavaOwnership(button), "QPushButton does not have java ownership");
            button = null;
            QApplication.processEvents();
        }
        buttons = null;
        for (int i = 0; i < 120 && counter.get()<COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        assertEquals(0, g.buttons().size());
        Assertions.assertEquals(COUNT, counter.get());
	}
}
