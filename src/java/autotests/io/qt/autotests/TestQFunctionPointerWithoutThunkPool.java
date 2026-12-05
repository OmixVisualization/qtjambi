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

import io.qt.autotests.generated.FunctionalTest;

/**
 * Runs all tests of {@link TestQFunctionPointer} with closures using stubs of their own
 * instead of thunks of the thunk pool (test switch io.qt.experimental.closures-without-thunk-pool),
 * i.e. the fallback path of platforms without thunk pool or with exhausted pool.
 */
public class TestQFunctionPointerWithoutThunkPool extends TestQFunctionPointer {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		// read when the first closure is created
		System.setProperty("io.qt.experimental.closures-without-thunk-pool", "true");
		ApplicationInitializer.testInitialize();
	}

	@Test
	public void testClosuresUseStubsOfTheirOwn() {
		Fun79 fun79 = FunctionalTest.getFunction(79).cast(Fun79.class);
		for (int i = 0; i < 5; ++i) {
			RunnableFunction function = ()->{};
			long address = fun79.invoke(function);
			Assertions.assertNotEquals(0L, address);
			// a stub of its own starts at the beginning of its own allocation (page aligned),
			// thunks of the pool are not
			Assertions.assertEquals(0L, address % 4096, "closure is not a stub of its own: 0x"+Long.toHexString(address));
		}
	}
}
