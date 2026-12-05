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

import io.qt.gui.*;
import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QLibraryNotFoundError;
import io.qt.QtUtilities;
import io.qt.autotests.generated.General;
import io.qt.core.QObject;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.Qt;

@QtApplication(AppType.QGuiApplication)
public class TestUtilities extends ApplicationInitializer {

	@Test
	public void testLoadLibrary() {
        QtUtilities.loadQtJambiLibrary("Core");
        // Android loads missing libraries by Runtime.loadLibrary: UnsatisfiedLinkError instead of QLibraryNotFoundError
        Class<? extends Throwable> expected = QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android)
        		? UnsatisfiedLinkError.class : QLibraryNotFoundError.class;
        org.junit.jupiter.api.Assertions.assertThrows(expected, ()->QtUtilities.loadQtJambiLibrary("NotExistingLib"));
	}
    
    @Test
    public void testNullClass() {
    	Assertions.assertNull(General.internalAccess.getClass(null));
    }
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
    @Test
    public void testShortcut() {
        QObject obj = new QObject();
        QAction act = new QAction(obj);
        act.setShortcut("Ctrl+A");
        QKeySequence seq = act.shortcut();

        assertEquals(1, seq.count());
        assertEquals(new QKeyCombination(Qt.KeyboardModifier.ControlModifier.asFlags(), Qt.Key.Key_A), seq.at(0));
        assertEquals(Qt.KeyboardModifier.ControlModifier.value() | Qt.Key.Key_A.value(), seq.at(0).toCombined());
    }
}
