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

import io.qt.QtUtilities;
import io.qt.core.QFunctionPointer;

/**
 * Native helpers (autotests library, global.cpp) using function pointers created by
 * {@link QFunctionPointer#of(Class, Object)} from C++: as <code>std::function</code> and as stored C function pointer.
 */
final class FunctionPointerNatives {

	static {
		QtUtilities.initializePackage(io.qt.autotests.generated.General.class);
	}

	private FunctionPointerNatives() {}

	// qtjambi_cast<std::function<int(int)>>(fp)(value)
	static native int callAsStdFunction(Object functionPointer, int value);

	// qtjambi_cast<std::function<double(double)>>(fp)(value)
	static native double callAsDoubleStdFunction(Object functionPointer, double value);

	// keeps a std::function<int(int)> made of fp
	static native void storeStdFunction(Object functionPointer);

	static native int callStoredStdFunction(int value);

	static native void clearStoredStdFunction();

	// fp -> std::function<int(int)> -> Java object
	static native Object stdFunctionRoundTrip(Object functionPointer);

	// keeps the plain address int(*)(int) of fp
	static native void storeFunctionPointer(QFunctionPointer functionPointer);

	static native int callStoredFunctionPointer(int value);

	// calls the stored address count times with argument 1 on a native thread
	static native int callStoredFunctionPointerRepeatedly(int count);

	// owner of the stored address according to QtJambi's closure registry
	static native Object storedFunctionPointerOwner();

	static native void clearStoredFunctionPointer();
}
