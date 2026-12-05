/****************************************************************************
**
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

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QThreadAffinityException;
import io.qt.QtUtilities;
import io.qt.core.QObject;
import io.qt.core.QThread;
import io.qt.qml.QJSManagedValue;
import io.qt.qml.QJSValue;
import io.qt.qml.QQmlEngine;
import io.qt.qml.QtQml;

public class TestQmlThreadAffinityQt61 extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithGui();
    	QtUtilities.setThreadAffinityCheckEnabled(true);
    	QtUtilities.setEventThreadAffinityCheckEnabled(true);
	}
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	QtUtilities.setThreadAffinityCheckEnabled(false);
    	QtUtilities.setEventThreadAffinityCheckEnabled(false);
		ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
	@Test
    public void testQJSManagedValue() throws Throwable{
		QtQml.qmlClearTypeRegistrations();
		QQmlEngine engine = new QQmlEngine();
		QObject obj = new QObject();
		try {
			QJSManagedValue mv = new QJSManagedValue(engine.newQObject(obj), engine);
			Throwable[] exn = {null};
			Runnable r = ()->{
				try {
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.toVariant());
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.jsMetaInstantiate());
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.jsMetaType());
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.call());
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.callAsConstructor());
					Assertions.assertThrows(QThreadAffinityException.class, () -> mv.callWithInstance(new QJSValue()));
					Assertions.assertThrows(QThreadAffinityException.class, () -> new QJSManagedValue(0, engine));
					Assertions.assertThrows(QThreadAffinityException.class, () -> engine.throwError(new QJSValue()));
					Assertions.assertThrows(QThreadAffinityException.class, () -> engine.fromManagedValue(mv, QObject.class));
					Assertions.assertThrows(QThreadAffinityException.class, () -> engine.toManagedValue("TEST"));
					Assertions.assertThrows(QThreadAffinityException.class, () -> new QJSValue(mv));
					Assertions.assertThrows(QThreadAffinityException.class, () -> engine.catchError());
				}catch(Throwable e){
					exn[0] = e;
				}
			};
			QThread thread1 = QThread.create(r);
			thread1.start();
			thread1.join(5000);
			if(exn[0]!=null)
				throw exn[0];
		}finally {
			engine.dispose();
		}
	}
}
