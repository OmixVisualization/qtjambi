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

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.*;
import io.qt.gui.*;
import io.qt.qml.*;
import io.qt.quick.widgets.*;
import io.qt.widgets.*;
import io.qt.autotests.TestQuick.*;
import static io.qt.autotests.TestQuick.*;

public class TestQuickWidgets extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
	}
    
	@org.junit.jupiter.api.Test
    public void testQuickWidget()
    {
		loop = new QEventLoop();
		try {
			updatePaintNode_begone = false;
			updatePaintNode_ended = false;
			updatePaintNode_item_disposed = false;
			QtQml.qmlClearTypeRegistrations();
			QtQml.qmlRegisterType(TestItem.class, "io.qt.test", 1, 0, "TestItem");
		    QMainWindow mainWindow = new QMainWindow();
		    try {
			    mainWindow.setWindowTitle("testQuickWidget");
				QQuickWidget component = new QQuickWidget(mainWindow);
				component.setObjectName("testQuickWidget");
				mainWindow.setCentralWidget(component);
			    QSurfaceFormat format = component.format();
			    format.setSamples(8);
			    component.setFormat(format);
				component.setSource(QUrl.fromLocalFile(":io/qt/autotests/qml/TestItem.qml"));
				String error = "";
				for(QQmlError err : component.errors()) {
					error += err.description() + "\n";
				}
				Assertions.assertEquals(QQuickWidget.Status.Ready, component.status(), error);
				Assertions.assertInstanceOf(TestItem.class, component.rootObject());
				mainWindow.show();
				QTimer.singleShot(5000, loop, QEventLoop::quit);
				loop.exec();
			    mainWindow.close();
		    }finally {
		    	mainWindow.dispose();
		    }
		    Assertions.assertTrue(updatePaintNode_begone, "updatePaintNode not begone");
		    Assertions.assertTrue(updatePaintNode_ended, "updatePaintNode not ended");
		    Assertions.assertTrue(updatePaintNode_item_disposed, "updatePaintNode item not disposed");
		}finally{
			loop = null;
			QtQml.qmlClearTypeRegistrations();
		}
    }

	@org.junit.jupiter.api.Test
    public void testExceptionInInterface_QuickWidget() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestQml.TestObjectExn2.class, "io.qt.test", 1, 0, "TestObject");
		QQuickWidget component = new QQuickWidget();
		try {
			component.setSource("qrc:/io/qt/autotests/qml/TestExn.qml");
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Error e) {
			Assertions.assertEquals("Cannot initialize interface io.qt.autotests.generated.TestInterface without arguments. Please use the private constructor and QtUtilities.initializeNativeObject(object, arguments...) instead.", e.getMessage());
		} catch (Throwable e) {
			Assertions.assertEquals(Error.class, e.getClass(), e.getMessage());
		} finally {
			component.dispose();
			QtQml.qmlClearTypeRegistrations();
		}
	}
}
