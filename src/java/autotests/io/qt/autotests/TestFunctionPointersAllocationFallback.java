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
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.internal.TestUtility;

/**
 * Fallback of allocated function pointers (the default) when an allocation fails.
 * Its own test class because the fallback switches the mode off for the rest of the process.
 */
public class TestFunctionPointersAllocationFallback extends ApplicationInitializer {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		// start flags: have to be set before QtJambi is loaded
		System.setProperty("io.qt.legacy-function-pointers", "false");
		System.clearProperty("io.qt.experimental.allocated-function-pointers");
		ApplicationInitializer.testInitialize();
		Assumptions.assumeTrue(TestUtility.useAllocatedFunctionPointers(), "Allocated function pointers are not available on this platform");
	}

	@Test
	public void testAllocationFallback() {
		// 20 after the failure: 4 compiled functions, the rest from Generic2Function
		String error = TestUtility.checkFunctionPointerAllocationFallback(20, 0x60000000L);
		Assertions.assertNull(error, error);
		Assertions.assertFalse(TestUtility.useAllocatedFunctionPointers(), "allocated function pointers are still active");
	}
}
