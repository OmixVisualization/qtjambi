/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of QtJambi.
**
** $BEGIN_LICENSE$
**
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#ifndef JAVANATIVEMETHODS_H
#define JAVANATIVEMETHODS_H

#include <QString>

class MetaClassList;

/**
 * Determines the JNI names of the native Java methods from the meta model.
 *
 * The JVM looks up a native method first by its short JNI name (Java_<class>_<method>)
 * and only then by its long name with the mangled argument signature.
 * A short name may only be used when the Java class declares no other native method of that name,
 * otherwise all overloads would be bound to the same function.
 *
 * The decision is made conservatively per Java source file (top-level class):
 * the native methods of all classes and functionals written into the file are counted,
 * together with the helper natives the Java generator may add (hashCode, toString, clone_native, ...)
 * and all native declarations found in injected typesystem code.
 * A short name is used only if the method name occurs exactly once.
 *
 * assignJniNames() runs once after building the meta model and before code generation.
 * It stores the result in MetaFunction and MetaFunctional (see jniMethodName()),
 * so the C++ generator does not depend on the Java generator any more.
 */
namespace JavaNativeMethods {

/// Counts the native methods of all Java files and assigns the JNI method names to all functions and functionals.
/// Must be called single-threaded before the generators run.
void assignJniNames(const MetaClassList& classes);

/// True if the Java source file of the given class declares exactly one native method of this name.
/// className may be a nested class name (e.g. "QFoo$ConcreteWrapper"); the top-level class determines the file.
bool isUniqueNativeMethod(const QString& package, const QString& className, const QString& methodName);

/// Escapes a Java identifier for the use in a JNI symbol name.
QString escapeJniName(QString name);

}

#endif // JAVANATIVEMETHODS_H
