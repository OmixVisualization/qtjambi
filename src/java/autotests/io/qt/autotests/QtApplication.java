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

import java.lang.annotation.Documented;
import java.lang.annotation.ElementType;
import java.lang.annotation.Inherited;
import java.lang.annotation.Retention;
import java.lang.annotation.RetentionPolicy;
import java.lang.annotation.Target;

/**
 * The application a test class extending {@link ApplicationInitializer} runs with, e.g.
 * {@code @QtApplication(AppType.QApplication)}. Without this annotation: {@link AppType#QCoreApplication};
 * {@link AppType#None}: no application (direct subclasses of {@link UnitTestInitializer} have none anyway).
 * <p>
 * Read by ApplicationInitializer's {@code @BeforeAll} method before the first test of a class, which then calls
 * {@link ApplicationInitializer#testInitialize(AppType)}, and by its {@code @AfterAll} method after the last one
 * ({@link ApplicationInitializer#testDispose()}). Inherited by subclasses. Not read if the test class (or a superclass
 * below {@link ApplicationInitializer}) declares its own static {@code initializeTestApplication(TestInfo)} or
 * {@code disposeTestApplication(TestInfo)}, which then replaces it.
 */
@Documented
@Inherited
@Retention(RetentionPolicy.RUNTIME)
@Target(ElementType.TYPE)
public @interface QtApplication {
	AppType value() default AppType.QCoreApplication;
}