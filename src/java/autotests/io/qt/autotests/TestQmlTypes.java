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
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.autotests.qmlreg.*;
import io.qt.core.*;
import io.qt.qml.*;
import io.qt.qml.util.*;
import io.qt.widgets.*;

public class TestQmlTypes extends ApplicationInitializer{
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(io.qt.QtUtilities.initializePackage("io.qt.quick"));
	}

	@org.junit.jupiter.api.Test
    public void run_testQmlTypes() {
		QtQml.qmlClearTypeRegistrations();
		QmlTypes.registerPackage("io.qt.autotests.qmltypes");
		QByteArray data = new QByteArray("import io.qt.autotests.qmltypes 5.0; Car {}");
		QQmlEngine qmlengine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(qmlengine);
		component.setData(data, (QUrl)null);
		QObject car = component.create();
		Assertions.assertFalse(component.isError(), component.errorString());
		Assertions.assertNotNull(car, "car is null");
		QMetaObject carType = car.metaObject();
		Assertions.assertTrue(carType.className().startsWith("Car_QMLTYPE_"));
		QMetaProperty engineProp = carType.property("engine");
		Assertions.assertNotNull(engineProp, "engine property not available");
		QMetaProperty wheelsProp = carType.property("wheels");
		Assertions.assertNotNull(wheelsProp, "wheels property not available");
		Assertions.assertEquals("io::qt::autotests::qmltypes::Engine*", engineProp.typeName());
		Assertions.assertTrue(wheelsProp.typeName().startsWith("QQmlListProperty<Wheel_QMLTYPE_") && wheelsProp.typeName().endsWith(">"));
		Assertions.assertEquals(io.qt.autotests.qmltypes.Engine.class, engineProp.classType());
		Assertions.assertEquals(io.qt.qml.QQmlListProperty.class, wheelsProp.classType());
		Object engine = car.property("engine");
		Object wheels = car.property("wheels");
		Assertions.assertNotNull(engine, "engine is null");
		Assertions.assertNotNull(wheels, "wheels is null");
		Assertions.assertInstanceOf(io.qt.autotests.qmltypes.Engine.class, engine, "engine has wrong type: "+engine.getClass().getName());
		Assertions.assertEquals(150, ((io.qt.autotests.qmltypes.Engine)engine).getPerformance());
		Assertions.assertInstanceOf(io.qt.qml.QQmlListProperty.class, wheels, "wheels has wrong type: "+wheels.getClass().getName());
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
	}
	
	@org.junit.jupiter.api.Test
    public void testForeignQObjectExtendedByQObject() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypesAndRevisions("io.qt.widgets", 6, LineEditForeignExtendedByQObjectWrapper.class);
		QByteArray data = new QByteArray("import io.qt.widgets 6.0\n" + 
				"QLineEdit {\n" + 
				"    leftMargin: 20\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		engine.setOutputWarningsToStandardError(true);
		engine.warnings.connect(warnings->{
			for(QQmlError warning : warnings) {
				System.out.println(warning);
			}
		});
		
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(QLineEdit.class, root);
		QLineEdit lineEdit = (QLineEdit)root;
		Assertions.assertEquals(20, lineEdit.textMargins().left());
	}
	
	@org.junit.jupiter.api.Test
    public void testForeignQObjectExtendedByNativeObject() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("io.qt.widgets", 6, LineEditForeignExtendedByNativeObjectWrapper.class));
	}
	
	@org.junit.jupiter.api.Test
    public void testForeignQObjectExtendedByJavaWrapper() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("io.qt.widgets", 6, LineEditForeignExtendedByJavaWrapper.class));
	}
	
	@QmlElement
	static class MyObject extends QObject{
		MyObject(QtConstructInPlace constructor) {
			super((QPrivateConstructor)null);
			constructor.initialize(this);
			lineEdits.add(new QLineEdit());
			lineEdits.add(null);
			lineEdits.add(null);
			lineEdits.add(null);
		}

		private QList<QLineEdit> lineEdits = new QList<>(QLineEdit.class);

		public QList<QLineEdit> lineEdits() {
			return lineEdits;
		}

		public void setLineEdits(QList<QLineEdit> lineEdits) {
			this.lineEdits = lineEdits;
		}
	}
}
