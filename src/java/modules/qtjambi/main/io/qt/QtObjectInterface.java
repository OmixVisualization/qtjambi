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
package io.qt;

/**
 * The super interface of all native interface types provided by QtJambi.
 * <p>
 * The ownership of the native counterpart decides what happens when garbage collection deletes the Java object:
 * <ul>
 * <li><b>Java ownership</b> (objects constructed in Java): the native counterpart is created during the Java
 * constructor call and deleted together with the Java object.</li>
 * <li><b>Split ownership</b> (objects created in C++ and passed to Java without ownership transfer, e.g.
 * a {@code QObject} without parent): only the link between Java and native object is removed,
 * the native object remains.</li>
 * <li><b>C++ ownership</b> (e.g. a {@code QObject} with parent or an event passed to
 * {@code QCoreApplication.postEvent}): the native object is deleted by C++.
 * Objects constructed in Java are kept alive meanwhile.</li>
 * </ul>
 * Call {@link #dispose()} to delete the native counterpart explicitly and disconnect the Java object from it.
 * To check if the Java object is alive use {@link #isDisposed()}.
 */
public interface QtObjectInterface extends Utility.ObjectInterface {
    /**
     * Explicitly deletes the native object and removes the native resources held by the
     * object. Note that though this method does not guarantee that
     * the object will be garbage collected, it is not safe to
     * reference the object after it has been disposed.
     * <p>
     * The native object is deleted regardless of its ownership: Java, split and C++ ownership.
     * Do not dispose objects whose deletion is up to C++, e.g. an event while Qt delivers it after
     * {@code QCoreApplication.postEvent}: Qt deletes it again after delivery (double free).
     * If the native object is held by a shared pointer, only the reference of the Java object is released
     * and the native object is deleted with its last shared pointer.
     */
	@io.qt.QtDeclaredFinal
	public default void dispose() {
		Utility.ObjectInterface.super.dispose();
	}
	
    /**
     * Is java object connected to native object?
     * @return true if disposed
     */
	@io.qt.QtDeclaredFinal
	public default boolean isDisposed() {
		return Utility.ObjectInterface.super.isDisposed();
	}
}
