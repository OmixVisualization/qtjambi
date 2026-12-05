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
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.List;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QtPrimitiveType;
import io.qt.core.QObject;
import io.qt.test.QSignalSpy;
import io.qt.widgets.QCheckBox;

@QtApplication(AppType.QApplication)
public class TestQTest extends ApplicationInitializer {
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
    @Test
    public void testSignalSpy1() {
    	QCheckBox box = new QCheckBox();
    	QSignalSpy signalSpy = new QSignalSpy(box.clicked);
    	assertEquals(0, signalSpy.count());
    	box.click();
    	assertEquals(1, signalSpy.count());
    	List<Object> arguments = signalSpy.takeFirst();
    	assertEquals(true, arguments.get(0));
    	box.dispose();
    	assertFalse(signalSpy.isDisposed());
    	signalSpy.dispose();
    	assertTrue(signalSpy.isDisposed());
    }
    
    @Test
    public void testSignalSpy2() {
    	class Sender extends QObject{
    		final Signal2<@QtPrimitiveType Integer, String> sig = new Signal2<>();
    	}
    	Sender object = new Sender();
    	QSignalSpy signalSpy = new QSignalSpy(object.sig);
    	assertEquals(0, signalSpy.size());
    	for(int i=0; i<5; ++i) {
    		object.sig.emit(i, ""+i);
    	}
    	assertEquals(5, signalSpy.size());
    	for(int i=0; i<5; ++i) {
	    	List<Object> arguments = signalSpy.at(i);
	    	assertEquals(2, arguments.size());
	    	assertEquals(i, arguments.get(0));
	    	assertEquals(""+i, arguments.get(1));
    	}
    	assertFalse(signalSpy.isDisposed());
    	signalSpy.dispose();
    	assertTrue(signalSpy.isDisposed());
    }
}
