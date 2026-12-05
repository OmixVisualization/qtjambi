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

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QPoint;
import io.qt.core.Qt;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QPointingDevice;
import io.qt.gui.QWindow;
import io.qt.test.QTest;

/**
 * The QtGui dependent parts of QtTest (QTest functions with QtGui types, QTest.QTouchEventSequence)
 * are located in QtJambiTestGui (part of qtjambi-test-native) which is extracted and loaded at first use.
 */
public class TestInitializationTestGui extends UnitTestInitializer {
	static {
		NativeLibraryLog.install();
	}

    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.test"));
    	NativeLibraryLog.assertExtracted("QtJambiTest");
    	NativeLibraryLog.assertNotLoaded("QtJambiTestGui");
    	QGuiApplication.initialize(new String[0]);
    	try {
	    	QWindow window = new QWindow();
	    	window.resize(100, 100);
	    	window.show();
	    	// QTest function with QtGui types: native binding in QtJambiTestGui
	    	QTest.keyClick(window, Qt.Key.Key_A);
	    	NativeLibraryLog.assertExtracted("QtJambiTestGui");
	    	// nested class of QTest located in QtJambiTestGui
	    	QPointingDevice device = QTest.createTouchDevice();
	    	Assertions.assertNotNull(device);
	    	QTest.QTouchEventSequence sequence = QTest.touchEvent(window, device);
	    	sequence.press(0, new QPoint(10, 10)).commit();
	    	sequence.release(0, new QPoint(10, 10)).commit();
	    	window.close();
	    	window.dispose();
	    	NativeLibraryLog.assertNotLoaded("QtJambiTestWidgets");
	    	NativeLibraryLog.assertNotLoaded("QtJambiWidgets");
	    	NativeLibraryLog.assertNotLoaded(NativeLibraryLog.qtLibrary("Widgets"));
    	}finally {
    		QGuiApplication.shutdown();
    	}
    }
}
