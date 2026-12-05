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
import org.junit.jupiter.api.Test;

/**
 * The core part of QtTest: the native library QtJambiTest must not depend on QtGui or QtWidgets.
 * The QtGui/QtWidgets dependent parts are located in QtJambiTestGui and QtJambiTestWidgets,
 * see TestInitializationTestGui and TestInitializationTestWidgets.
 */
public class TestInitializationTest extends UnitTestInitializer {
	static {
		NativeLibraryLog.install();
	}

    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.test"));
    	io.qt.core.QCoreApplication.initialize(new String[0]);
    	try {
	    	io.qt.core.QTimer timer = new io.qt.core.QTimer();
	    	timer.setSingleShot(true);
	    	io.qt.test.QSignalSpy spy = new io.qt.test.QSignalSpy(timer.timeout);
	    	timer.start(10);
	    	Assertions.assertTrue(io.qt.test.QTest.qWaitFor(()->spy.size()>0, 5000));
	    	timer.dispose();
	    	NativeLibraryLog.assertExtracted("QtJambiTest");
	    	NativeLibraryLog.assertNotLoaded("QtJambiTestGui");
	    	NativeLibraryLog.assertNotLoaded("QtJambiTestWidgets");
	    	NativeLibraryLog.assertNotLoaded("QtJambiGui");
	    	NativeLibraryLog.assertNotLoaded("QtJambiWidgets");
	    	NativeLibraryLog.assertNotLoaded(NativeLibraryLog.qtLibrary("Gui"));
	    	NativeLibraryLog.assertNotLoaded(NativeLibraryLog.qtLibrary("Widgets"));
    	}finally {
    		io.qt.core.QCoreApplication.shutdown();
    	}
    }
}
