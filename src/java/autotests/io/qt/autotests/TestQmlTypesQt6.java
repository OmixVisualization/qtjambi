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
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QtAsGadget;
import io.qt.QtInvokable;
import io.qt.autotests.TestQmlTypes.MyObject;
import io.qt.autotests.qmlreg.FormatRangeForeignExtendedByJavaWrapper;
import io.qt.autotests.qmlreg.FormatRangeForeignExtendedByNativeObjectWrapper;
import io.qt.autotests.qmlreg.FormatRangeForeignExtendedByQObjectWrapper;
import io.qt.autotests.qmlreg.LineEditContainerForeign;
import io.qt.autotests.qmlreg.LineEditForeignExtendedByQObjectWrapper;
import io.qt.autotests.qmlreg.PointF;
import io.qt.autotests.qmlreg.PointFForeignExtendedByJavaMirror;
import io.qt.autotests.qmlreg.PointFForeignExtendedByJavaWrapper;
import io.qt.autotests.qmlreg.PointFForeignExtendedByNativeObjectWrapper;
import io.qt.autotests.qmlreg.PointFForeignExtendedByQObjectWrapper;
import io.qt.core.QByteArray;
import io.qt.core.QLibraryInfo;
import io.qt.core.QObject;
import io.qt.core.QUrl;
import io.qt.core.QVersionNumber;
import io.qt.gui.QTextLayout;
import io.qt.qml.QQmlComponent;
import io.qt.qml.QQmlEngine;
import io.qt.qml.QQmlError;
import io.qt.qml.QtQml;
import io.qt.qml.util.QmlTypeRegistrationException;
import io.qt.quick.QQuickItem;
import io.qt.widgets.QLineEdit;

public class TestQmlTypesQt6 extends ApplicationInitializer{
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		Assumptions.assumeTrue(QLibraryInfo.version().compareTo(new QVersionNumber(6,4))>=0, "Qt version >= 6.4");
		ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(io.qt.QtUtilities.initializePackage("io.qt.quick"));
	}
	
	@Test
    public void testForeignJavaValueExtendedByJavaMirror() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypesAndRevisions("values", 1, PointFForeignExtendedByJavaMirror.class);
		QByteArray data = new QByteArray("import values 1.0\n" + 
				"import QtQuick\n" + 
				"Item {\n" + 
				"    property pointf p\n" +
				"    function test1(){\n" + 
				"        p.x = 50;\n" + 
				"        p.y = 30;\n" + 
				"    }\n" + 
				"    \n" + 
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
		Assertions.assertInstanceOf(QQuickItem.class, root);
		Object pointf = root.property("p");
		Assertions.assertInstanceOf(PointF.class, pointf);
		Assertions.assertEquals(0, ((PointF)pointf).x(), 0.000001);
		Assertions.assertEquals(0, ((PointF)pointf).y(), 0.000001);
		root.metaObject().method("test1").invoke(root);
		pointf = root.property("p");
		Assertions.assertEquals(50, ((PointF)pointf).x(), 0.000001);
		Assertions.assertEquals(30, ((PointF)pointf).y(), 0.000001);
	}
	
	@Test
    public void testForeignJavaValueExtendedByJavaWrapper() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypesAndRevisions("values", 1, PointFForeignExtendedByJavaWrapper.class);
		QByteArray data = new QByteArray("import values 1.0\n" + 
				"import QtQuick\n" + 
				"Item {\n" + 
				"    property pointf p\n" +
				"    function test1(){\n" + 
				"        p.x = 50;\n" + 
				"        p.y = 30;\n" + 
				"    }\n" + 
				"    \n" + 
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
		Assertions.assertInstanceOf(QQuickItem.class, root);
		Object pointf = root.property("p");
		Assertions.assertInstanceOf(PointF.class, pointf);
		Assertions.assertEquals(0, ((PointF)pointf).x(), 0.000001);
		Assertions.assertEquals(0, ((PointF)pointf).y(), 0.000001);
		root.metaObject().method("test1").invoke(root);
		pointf = root.property("p");
		Assertions.assertEquals(50, ((PointF)pointf).x(), 0.000001);
		Assertions.assertEquals(30, ((PointF)pointf).y(), 0.000001);
	}
	
	@Test
    public void testForeignJavaValueExtendedByNativeObjectClass() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("values", 1, PointFForeignExtendedByNativeObjectWrapper.class));
	}
	
	@Test
    public void testForeignJavaValueExtendedByQObjectClass() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("values", 1, PointFForeignExtendedByQObjectWrapper.class));
	}
	
	@Test
    public void testForeignNativeValueExtendedByNativeWrapper() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypesAndRevisions("values", 1, FormatRangeForeignExtendedByNativeObjectWrapper.class);
		QByteArray data = new QByteArray("import values 1.0\n" + 
				"import QtQuick\n" + 
				"Item {\n" + 
				"    property formatrange f\n" +
				"    function test1(){\n" + 
				"        f.length = 50;\n" + 
				"        f.start = 30;\n" + 
				"    }\n" + 
				"    \n" + 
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
		Assertions.assertInstanceOf(QQuickItem.class, root);
		Object v = root.property("f");
		Assertions.assertInstanceOf(QTextLayout.FormatRange.class, v);
		Assertions.assertEquals(0, ((QTextLayout.FormatRange)v).length());
		Assertions.assertEquals(0, ((QTextLayout.FormatRange)v).start());
		root.metaObject().method("test1").invoke(root);
		v = root.property("f");
		Assertions.assertEquals(50, ((QTextLayout.FormatRange)v).length());
		Assertions.assertEquals(30, ((QTextLayout.FormatRange)v).start());
	}
	
	@Test
    public void testForeignNativeValueExtendedByQObjectWrapper() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("values", 1, FormatRangeForeignExtendedByQObjectWrapper.class));
	}
	
	@Test
    public void testForeignNativeValueExtendedByJavaWrapper() {
		QtQml.qmlClearTypeRegistrations();
		Assertions.assertThrows(QmlTypeRegistrationException.class, () -> QtQml.qmlRegisterTypesAndRevisions("values", 1, FormatRangeForeignExtendedByJavaWrapper.class));
	}
	
	@Test
    public void testContainer() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypesAndRevisions("values", 1, LineEditContainerForeign.class);
		QtQml.qmlRegisterTypesAndRevisions("values", 1, MyObject.class);
		QtQml.qmlRegisterTypesAndRevisions("io.qt.widgets", 6, LineEditForeignExtendedByQObjectWrapper.class);
		QByteArray data = new QByteArray("import values 1.0\n" + 
				"import QtQuick\n" + 
				"import io.qt.widgets 6.0\n" + 
				"QtObject {\n" + 
				"    property MyObject object: MyObject{}\n" +
				"    function lineEditSize(){\n" +
				"        return object.lineEdits.length;\n" +
				"    }\n" +
				"    function getLineEdit(i){\n" +
				"        return object.lineEdits[i];\n" +
				"    }\n" +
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
		Assertions.assertNotNull(root);
		int size = (int)root.metaObject().method("lineEditSize").invoke(root);
		Assertions.assertEquals(4, size);
		Object result = root.metaObject().method("getLineEdit", Object.class).invoke(root, 0);
		Assertions.assertInstanceOf(QLineEdit.class, result);
	}
	
	@QtAsGadget
	static class LightweightObject{
		private String test;

		public String getTest() {
			return test;
		}

		public void setTest(String test) {
			this.test = test;
		}
		
		@QtInvokable
		public void doSomething() {
			
		}
		
		public enum TestEnum{
			A,B,C
		}
	}
	
	static class LightweightUser extends QObject{
		public boolean isLightweight(LightweightObject lo) {
			System.out.println("isLightweight("+lo+")");
			return false;
		}
	}
	
	@Test
    public void testJavaNull() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterUncreatableType(LightweightObject.class, "Test", 1, 0, "lightweightObject", "");
		LightweightUser lu = new LightweightUser();
		QtQml.qmlRegisterSingletonInstance("Test", 1, 0, "Lightweight", lu);
		
		QQmlEngine engine = new QQmlEngine();
		engine.setOutputWarningsToStandardError(true);
		engine.warnings.connect(warnings->{
			for(QQmlError warning : warnings) {
				System.out.println(warning);
			}
		});
		
		QQmlComponent component = new QQmlComponent(engine);
		component.setData("import Test 1.0\n"
				+ "import QtQuick\n"
				+ "Window{\n"
				+ "property lightweightObject lo: null\n"
//				+ "Component.onCompleted: {lo = null;}\n"
				+ "visible: Lightweight.isLightweight(lo)\n"
				+ "}", (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		component.create();
	}
}
