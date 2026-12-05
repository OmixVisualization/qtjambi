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
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.widgets.*;

public class TestDanglingPointers3 extends ApplicationInitializer{
	
	static {
//		System.setProperty("io.qt.enable-dangling-pointer-check", "true");
	}
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		Assumptions.assumeTrue(Boolean.getBoolean("io.qt.enable-dangling-pointer-check") || "true".equalsIgnoreCase(System.getenv("ENABLE_DANGLING_POINTER_CHECK")) || "1".equalsIgnoreCase(System.getenv("ENABLE_DANGLING_POINTER_CHECK")), "Use -Dio.qt.enable-dangling-pointer-check=true or env ENABLE_DANGLING_POINTER_CHECK=true");
//		Assume.assumeTrue("Can only run successfully on x86_64", "x86_64".equals(io.qt.core.QSysInfo.currentCpuArchitecture()));
		ApplicationInitializer.testInitializeWithWidgets();
		QtUtilities.setDanglingPointerCheckEnabled(true);
    }
	
	@AfterAll
	public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		QtUtilities.setDanglingPointerCheckEnabled(Boolean.getBoolean("io.qt.enable-dangling-pointer-check"));
		ApplicationInitializer.testDispose();
    }
	
    @org.junit.jupiter.api.Test
    public void testLayoutItem() {
    	QWidget parent = new QWidget();
    	QHBoxLayout layout = new QHBoxLayout(parent);
    	layout.addWidget(new QWidget(parent));
    	layout.addWidget(new QWidget(parent));
    	layout.addWidget(new QWidget(parent));
		QLayoutItem item0 = layout.itemAt(0);
//		QLayoutItem item1 = layout.itemAt(1);
//		QLayoutItem item2 = layout.itemAt(2);
		parent.dispose();
		Assertions.assertFalse(item0.isDisposed());
    	QDanglingPointerException e = Assertions.assertThrows(QDanglingPointerException.class, () -> item0.expandingDirections());
    	Assertions.assertTrue(e.getMessage().startsWith("Object of type io.qt.widgets.QWidgetItem points to dangling pointer"), e.getMessage());
    }
}
