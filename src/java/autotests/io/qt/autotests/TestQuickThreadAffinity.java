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

import static org.junit.jupiter.api.Assertions.assertThrows;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QThreadAffinityException;
import io.qt.QtUtilities;
import io.qt.core.QEventLoop;
import io.qt.core.QThread;
import io.qt.gui.QSurfaceFormat;
import io.qt.quick.QQuickItem;
import io.qt.quick.QQuickView;

public class TestQuickThreadAffinity extends ApplicationInitializer{
	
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
    	ApplicationInitializer.testDispose();
    }
	
	private Throwable throwable;
	
	@Test
    public void testQQuick() throws Throwable{
		throwable = null;
		QQuickItem item = new QQuickItem();
		QQuickView component = new QQuickView();
		component.setObjectName("testQuickView");
	    QSurfaceFormat format = component.format();
	    format.setSamples(8);
	    component.setFormat(format);
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			assertThrows(QThreadAffinityException.class, () -> new QQuickItem(item));
			assertThrows(QThreadAffinityException.class, () -> {
				QQuickItem item2 = new QQuickItem();
				item2.setParentItem(item);
			});
			assertThrows(QThreadAffinityException.class, () -> component.setSource("qrc:/io/qt/autotests/qml/RectangleMethodAndSignal.qml"));
		});
		thread.setUncaughtExceptionHandler((Thread t, Throwable e)->throwable = e);
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		if(throwable!=null)
			throw throwable;
	}
}
