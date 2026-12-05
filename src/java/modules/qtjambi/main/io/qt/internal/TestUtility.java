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

package io.qt.internal;

import java.io.*;

import io.qt.*;
import io.qt.core.*;
import io.qt.internal.QtMocConstants.*;

/**
 * @hidden
 */
public abstract class TestUtility {
	static {
		QtJambi_LibraryUtilities.initialize();
	}

	private TestUtility() {
		throw new RuntimeException();
	}

	/**
	 * Testing method...
	 */
	public static boolean tryIsObjectDisposed(QtObjectInterface object) {
		return NativeUtility.tryIsObjectDisposed(object);
	}

	/**
	 * Testing method...
	 */
	public static boolean tryIsObjectDisposed(QtObject object) {
		return NativeUtility.tryIsObjectDisposed(object);
	}

	private native static boolean isSharedPointer(long nativeId);

	public static boolean isSharedPointer(QtObjectInterface object) {
		return isSharedPointer(NativeUtility.checkedNativeId(object));
	}
	
	public static boolean canRequiredProperty;
	static{
		boolean _canRequired = false;
		try{
	        _canRequired = PropertyFlags.valueOf("Required")!=null;
	    }catch(Throwable t){}
		canRequiredProperty = _canRequired;
	}
    
    public static native boolean hasDeleteLaterEvents();

    public static native boolean hasDebugTools();
    
    public static native int objectCount();

    /**
     * Number of entries in QtJambi's table of native pointers (expired entries included), also in release builds.
     */
    public static native int pointerCacheSize();

    public static native void flushOut();
    
    public static native void flushErr();

    /**
     * Testing method: {@code true} if function pointers are allocated thunks
     * (the default; {@code false} with {@code io.qt.legacy-function-pointers=true}, on platforms without thunks
     * or after a failed allocation).
     */
    public static native boolean useAllocatedFunctionPointers();

    /**
     * Testing method: creates {@code count} native function pointers of the given signature
     * (0: {@code qintptr(void*,qintptr)}, 1: {@code double(void*,double)},
     * 2: {@code QVariant(const void*,const void*,qreal)}, 3: {@code qint64(int,qint64,int)}) with the hashes {@code hashBase+i},
     * calls and disposes them, {@code rounds} times.
     * @return error description or {@code null}
     */
    public static native String checkFunctionPointers(int signature, int count, int rounds, long hashBase);

    /**
     * Testing method: size of {@code qintptr} in bytes (4 on 32-bit platforms).
     */
    public static native int functionPointerSlotSize();

    /**
     * Testing method: true if function pointers can be allocated as thunks on this platform
     * (also used for signatures without function pointer library while allocated function pointers are disabled).
     */
    public static native boolean functionPointerThunksSupported();

    /**
     * Testing method: true if {@code address} is a thunk of the thunk pool that is handed out,
     * e.g. a closure of {@code QFunctionPointer.of()} or an allocated function pointer.
     */
    public static native boolean isFunctionPointerThunk(long address);

    /**
     * Testing method: creates {@code count} allocated function pointers, then lets every allocation fail
     * and creates {@code count} more. Allocated function pointers have to switch off for the rest of the
     * process, the existing thunks keep working, the new ones come from the compiled functions and libraries.
     * @return error description or {@code null}
     */
    public static native String checkFunctionPointerAllocationFallback(int count, long hashBase);

	public static boolean isDebugBuild() {
		return LibraryUtility.configuration() == LibraryBundle.Configuration.Debug;
	}
	
	public static String processName() {
		return RetroHelper.processName();
	}
	
	public static boolean isMinGWBuilt() {
		return LibraryUtility.isMinGWBuilt();
	}
	
	public static File qtLibraryPath() {
		return LibraryUtility.qtLibraryPath();
	}
	
	public static File qtJambiLibraryPath() {
		return LibraryUtility.qtJambiLibraryPath();
	}
	
	public static String osArchName() {
		return LibraryUtility.osArchName();
	}
	
	public static QMetaMethod signal(QMetaObject.Connection connection) {
		return SignalUtility.signal(connection);
	}
}
