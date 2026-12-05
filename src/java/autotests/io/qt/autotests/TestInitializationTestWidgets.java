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
import io.qt.gui.QPointingDevice;
import io.qt.test.QTest;
import io.qt.test.QTestEventList;
import io.qt.widgets.QApplication;
import io.qt.widgets.QLineEdit;

/**
 * The QtWidgets dependent parts of QtTest (QTest functions with QtWidgets types, QTest.QTouchEventWidgetSequence,
 * QTestEvent types) are located in QtJambiTestWidgets (part of qtjambi-test-native) which is extracted and loaded at first use.
 */
public class TestInitializationTestWidgets extends UnitTestInitializer {
	static {
		NativeLibraryLog.install();
	}

    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.test"));
    	NativeLibraryLog.assertExtracted("QtJambiTest");
    	NativeLibraryLog.assertNotLoaded("QtJambiTestWidgets");
    	QApplication.initialize(new String[0]);
    	try {
	    	QLineEdit lineEdit = new QLineEdit();
	    	lineEdit.show();
	    	// QTest function with QtWidgets types: native binding in QtJambiTestWidgets
	    	QTest.keyClick(lineEdit, Qt.Key.Key_A);
	    	NativeLibraryLog.assertExtracted("QtJambiTestWidgets");
	    	Assertions.assertEquals("a", lineEdit.text());
	    	// QTestEvent types located in QtJambiTestWidgets
	    	QTestEventList events = new QTestEventList();
	    	events.addKeyClick(Qt.Key.Key_B);
	    	events.simulate(lineEdit);
	    	Assertions.assertEquals("ab", lineEdit.text());
	    	// hand written native implementation located in QtJambiTestWidgets
	    	QPointingDevice device = QTest.createTouchDevice();
	    	Assertions.assertNotNull(device);
	    	QTest.QTouchEventWidgetSequence sequence = QTest.touchEvent(lineEdit, device);
	    	Assertions.assertNotNull(sequence);
	    	sequence.press(0, new QPoint(5, 5), lineEdit).commit();
	    	sequence.release(0, new QPoint(5, 5), lineEdit).commit();
	    	lineEdit.close();
	    	lineEdit.dispose();
    	}finally {
    		QApplication.shutdown();
    	}
    }
}
