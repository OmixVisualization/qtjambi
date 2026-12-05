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
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.internal.TestUtility;

/**
 * Legacy compiled function pointers and function pointer libraries
 * (io.qt.legacy-function-pointers=true), independent of the test run's setting.
 */
public class TestFunctionPointersCompiled extends FunctionPointerTests {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		// start flag: has to be set before QtJambi is loaded
		System.setProperty("io.qt.legacy-function-pointers", "true");
		ApplicationInitializer.testInitialize();
		Assertions.assertFalse(TestUtility.useAllocatedFunctionPointers(), "allocated function pointers are active");
	}

	// Signature without function pointer library beyond the compiled functions:
	// thunks where supported, otherwise an error instead of corrupted values
	// (Generic*Function would pass floating point values in the wrong registers).
	static void checkWithoutLibrary(int signature, String signatureName, long hashBase) {
		if (TestUtility.functionPointerThunksSupported()) {
			check(signature, MANY, ROUNDS, hashBase);
			Assertions.assertFalse(TestUtility.useAllocatedFunctionPointers(), "fallback thunks must not enable allocated function pointers");
			return;
		}
		try {
			String error = TestUtility.checkFunctionPointers(signature, MANY, 1, hashBase);
			Assertions.fail(error != null ? error : "function pointer library for " + signatureName + " is not expected to exist");
		} catch (RuntimeException e) {
			Assertions.assertTrue(e.getMessage() != null && e.getMessage().contains("Unable to find function pointer library"), e.getMessage());
		}
	}

	@Test
	public void testFloatingPointSignatureOverflow() {
		checkWithoutLibrary(SIGNATURE_DOUBLE, "double(void*,double)", HASH_DOUBLE + 0x1000000L);
	}

	@Test
	public void testInt64SignatureOverflow() {
		if (!is32Bit()) {
			// qint64 fits into qintptr: Generic3Function
			check(SIGNATURE_INT64, MANY, ROUNDS, HASH_INT64 + 0x1000000L);
			return;
		}
		// on 32-bit platforms Generic*Function would split the 64-bit argument
		checkWithoutLibrary(SIGNATURE_INT64, "qint64(int,qint64,int)", HASH_INT64 + 0x1000000L);
	}
}
