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

import java.io.File;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.QByteArray;
import io.qt.core.QCoreApplication;
import io.qt.core.QMetaObject;
import io.qt.core.QMetaProperty;
import io.qt.core.QObject;
import io.qt.core.QUrl;
import io.qt.qml.QQmlComponent;
import io.qt.qml.QQmlEngine;
import io.qt.qml.QtQml;

public class TestQmlPlugin extends ApplicationInitializer{
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.testInitializeWithGui();
		Assumptions.assumeTrue(io.qt.QtUtilities.initializePackage("io.qt.quick"));
	}
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
	@Test
    public void run_testQmlPlugin() {
		QByteArray data = new QByteArray("import io.qt.test.car 2.0; Car {}");
		QQmlEngine qmlengine = new QQmlEngine();
		String imports = System.getProperty("io.qt.qml-imports", "");
		if(!imports.isEmpty()) {
			for(String i : imports.split(File.pathSeparator))
				qmlengine.addImportPath(i);
		}
		for(String path : QCoreApplication.libraryPaths()) {
			qmlengine.addImportPath(path);
		}
		QQmlComponent component = new QQmlComponent(qmlengine);
		component.setData(data, (QUrl)null);
		QObject car = component.create();
		Assertions.assertFalse(component.isError(), component.errorString());
		Assertions.assertNotNull(car, "car is null");
		QMetaObject carType = car.metaObject();
		QMetaProperty engineProp = carType.property("engine");
		Assertions.assertNotNull(engineProp, "engine property not available");
		QMetaProperty wheelsProp = carType.property("wheels");
		Assertions.assertNotNull(wheelsProp, "wheels property not available");
		Object engine = car.property("engine");
		Object wheels = car.property("wheels");
		Assertions.assertNotNull(engine, "engine is null");
		Assertions.assertNotNull(wheels, "wheels is null");
		Assertions.assertEquals("io.qt.test.car.Engine", engine.getClass().getName());
		Assertions.assertEquals(150, ((QObject)engine).property("performance"));
		Assertions.assertInstanceOf(io.qt.qml.QQmlListProperty.class, wheels, "wheels has wrong type");
		io.qt.qml.QQmlListProperty<?> wheelsList = (io.qt.qml.QQmlListProperty<?>)wheels;
		Assertions.assertEquals(4, wheelsList.count());
		for (int i = 0; i < wheelsList.count(); i++) {
			QObject wheel = (QObject)wheelsList.at(i);
			Assertions.assertEquals(52., wheel.property("radius"));
		}
		car.setProperty("wheelRadius", 53);
		for (int i = 0; i < wheelsList.count(); i++) {
			QObject wheel = (QObject)wheelsList.at(i);
			Assertions.assertEquals(53., wheel.property("radius"));
		}
		QtQml.qmlClearTypeRegistrations();
	}
	
	@Test
    public void run_testQmlPlugin2() {
		QByteArray data = new QByteArray("import io.qt.test.car 2.0; import io.qt.test.garage 2.0; Garage{Car{}}");
		QQmlEngine qmlengine = new QQmlEngine();
		String imports = System.getProperty("io.qt.qml-imports", "");
		if(!imports.isEmpty()) {
			for(String i : imports.split(File.pathSeparator))
				qmlengine.addImportPath(i);
		}
		for(String path : QCoreApplication.libraryPaths()) {
			qmlengine.addImportPath(path);
		}
		QQmlComponent component = new QQmlComponent(qmlengine);
		component.setData(data, (QUrl)null);
		QObject garage = component.create();
		Assertions.assertFalse(component.isError(), component.errorString());
		Assertions.assertNotNull(garage, "garage is null");
		Assertions.assertEquals("io.qt.test.garage.Garage", garage.getClass().getName());
		QMetaObject garageType = garage.metaObject();
		QMetaProperty contentProp = garageType.property("content");
		Assertions.assertNotNull(contentProp, "content property not available");
		Object content = garage.property("content");
		Assertions.assertInstanceOf(QObject.class, content, "content is null");
		QObject car = (QObject)content;
		QMetaObject carType = car.metaObject();
		QMetaProperty engineProp = carType.property("engine");
		Assertions.assertNotNull(engineProp, "engine property not available");
		QMetaProperty wheelsProp = carType.property("wheels");
		Assertions.assertNotNull(wheelsProp, "wheels property not available");
		Object engine = car.property("engine");
		Object wheels = car.property("wheels");
		Assertions.assertNotNull(engine, "engine is null");
		Assertions.assertNotNull(wheels, "wheels is null");
		Assertions.assertEquals("io.qt.test.car.Engine", engine.getClass().getName());
		Assertions.assertEquals(150, ((QObject)engine).property("performance"));
		Assertions.assertInstanceOf(io.qt.qml.QQmlListProperty.class, wheels, "wheels has wrong type");
		io.qt.qml.QQmlListProperty<?> wheelsList = (io.qt.qml.QQmlListProperty<?>)wheels;
		Assertions.assertEquals(4, wheelsList.count());
		for (int i = 0; i < wheelsList.count(); i++) {
			QObject wheel = (QObject)wheelsList.at(i);
			Assertions.assertEquals(52., wheel.property("radius"));
		}
		car.setProperty("wheelRadius", 53);
		for (int i = 0; i < wheelsList.count(); i++) {
			QObject wheel = (QObject)wheelsList.at(i);
			Assertions.assertEquals(53., wheel.property("radius"));
		}
		QtQml.qmlClearTypeRegistrations();
	}
}
