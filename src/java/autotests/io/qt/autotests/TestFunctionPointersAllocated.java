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

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.internal.TestUtility;

/**
 * Function pointers as allocated thunks (the default), independent of the test run's
 * io.qt.legacy-function-pointers. Every function pointer has to be a thunk; checked by TestUtility.checkFunctionPointers.
 */
public class TestFunctionPointersAllocated extends FunctionPointerTests {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		// start flags: have to be set before QtJambi is loaded
		System.setProperty("io.qt.legacy-function-pointers", "false");
		System.clearProperty("io.qt.experimental.allocated-function-pointers");
		ApplicationInitializer.testInitialize();
		// false if the platform does not support thunks or the first allocation failed (see warning in the log)
		Assumptions.assumeTrue(TestUtility.useAllocatedFunctionPointers(), "Allocated function pointers are not available on this platform");
	}

	@Test
	public void testFloatingPointSignature() {
		// no function pointer library exists for this signature: only thunks can provide more than 4
		check(SIGNATURE_DOUBLE, MANY, ROUNDS, HASH_DOUBLE + 0x1000000L);
	}

	@Test
	public void testInt64Signature() {
		// on 32-bit platforms only thunks can provide more than 4
		check(SIGNATURE_INT64, MANY, ROUNDS, HASH_INT64 + 0x1000000L);
	}
}
