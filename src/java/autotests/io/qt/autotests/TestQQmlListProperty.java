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

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertNotNull;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QtUtilities;
import io.qt.core.QMetaObject;
import io.qt.core.QObject;
import io.qt.core.QUrl;
import io.qt.core.Qt;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QMatrix4x4;
import io.qt.qml.QQmlComponent;
import io.qt.qml.QQmlComponent.Status;
import io.qt.qml.QQmlEngine;
import io.qt.qml.QQmlListProperty;
import io.qt.quick.QQuickItem;
import io.qt.quick.QQuickTransform;

@QtApplication(AppType.QGuiApplication)
public class TestQQmlListProperty extends ApplicationInitializer {
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		QMetaObject.invokeMethod(QGuiApplication.instance(), QGuiApplication::quit, Qt.ConnectionType.QueuedConnection);
		QGuiApplication.exec();
    	ApplicationInitializer.testDispose();
    }

	private QQmlEngine engine;
	private QQmlComponent component;
	private QQuickItem object;
	private Status status;
	private String errorString;
	
	@BeforeEach
	public void setUp() {
		// this is necessary to properly load QtQuick library:
		QtUtilities.initializePackage("io.qt.quick");
		QtUtilities.initializePackage("io.qt.network");
		engine = new QQmlEngine();
	    component = new QQmlComponent(engine);
	    component.setData(
	                "import QtQuick 2.5\n"+
	                "Text { text: \"Hello world!\"\n"+
	                "transform: [Rotation { origin.x: 25; origin.y: 25; angle: 45},\n"+
	                "Scale { origin.x: 25; origin.y: 25; xScale: 3}] }",
	                new QUrl());
	    status = component.status();
	    errorString = component.errorString();
	    object = QQmlComponent.Status.Ready==component.status() ? component.create(QQuickItem.class) : null;
	}

	@AfterEach
	public void tearDown() {
		engine = null;
		component = null;
//		if(object!=null)
//			object.dispose();
		object = null;
	}

	@Test
	public void testTransform1() {
		assertEquals(Status.Ready, status, errorString);
		assertInstanceOf(QQuickItem.class, object, "object instanceof QQuickItem");
		QQmlListProperty<QQuickTransform> transformList = object.transform();
		assertNotNull(transformList, "transformList==null");
		assertTrue(transformList.canCount(), "canCount");
		assertTrue(transformList.canAt(), "canAt");
		assertTrue(transformList.canAppend(), "canAppend");
		assertTrue(transformList.canClear(), "canClear");
		assertEquals(2, transformList.count(), "count");		
	}
	
	@Test
	public void testTransform2() {
		assertEquals(Status.Ready, status, errorString);
		assertInstanceOf(QQuickItem.class, object, "object instanceof QQuickItem");
		QQmlListProperty<QQuickTransform> transformList = object.transform();
		QQuickTransform transform = transformList.at(0);
		QMatrix4x4 matrix = new QMatrix4x4();
		transform.applyTo(matrix);
		QObject parent = transform.parent();
		while(parent!=null) {
			System.out.println(parent);
			parent = parent.parent();
		}
		assertEquals(0.707107, matrix.value(0, 0),		0.001, "[0,0]");
		assertEquals(-0.707107, matrix.value(0, 1),	0.001, "[0,1]");
		assertEquals(0, matrix.value(0, 2), 			0.001, "[0,2]");
		assertEquals(25, matrix.value(0, 3),			0.001, "[0,3]");
		assertEquals(0.707107, matrix.value(1, 0), 	0.001, "[1,0]");
		assertEquals(0.707107, matrix.value(1, 1), 	0.001, "[1,1]");
		assertEquals(0, matrix.value(1, 2),		 	0.001, "[1,2]");
		assertEquals(-10.3553, matrix.value(1, 3), 	0.001, "[1,3]");
		assertEquals(0, matrix.value(2, 0),		 	0.001, "[2,0]");
		assertEquals(0, matrix.value(2, 1),		 	0.001, "[2,1]");
		assertEquals(1, matrix.value(2, 2),		 	0.001, "[2,2]");
		assertEquals(0, matrix.value(2, 3),		 	0.001, "[2,3]");
		assertEquals(0, matrix.value(3, 0),		 	0.001, "[3,0]");
		assertEquals(0, matrix.value(3, 1),		 	0.001, "[3,1]");
		assertEquals(0, matrix.value(3, 2),		 	0.001, "[3,2]");
		assertEquals(1, matrix.value(3, 3),		 	0.001, "[3,3]");
	}
		
	@Test
	public void testTransform3() {
		assertEquals(Status.Ready, status, errorString);
		assertInstanceOf(QQuickItem.class, object, "object instanceof QQuickItem");
		QQmlListProperty<QQuickTransform> transformList = object.transform();
		QQuickTransform transform = transformList.at(1);
		QMatrix4x4 matrix = new QMatrix4x4();
		transform.applyTo(matrix);
		assertEquals(3, matrix.value(0, 0),			0.001, "[0,0]");
		assertEquals(0, matrix.value(0, 1),			0.001, "[0,1]");
		assertEquals(0, matrix.value(0, 2), 			0.001, "[0,2]");
		assertEquals(-50, matrix.value(0, 3),			0.001, "[0,3]");
		assertEquals(0, matrix.value(1, 0),		 	0.001, "[1,0]");
		assertEquals(1, matrix.value(1, 1),		 	0.001, "[1,1]");
		assertEquals(0, matrix.value(1, 2),		 	0.001, "[1,2]");
		assertEquals(0, matrix.value(1, 3),		 	0.001, "[1,3]");
		assertEquals(0, matrix.value(2, 0),		 	0.001, "[2,0]");
		assertEquals(0, matrix.value(2, 1),		 	0.001, "[2,1]");
		assertEquals(1, matrix.value(2, 2),		 	0.001, "[2,2]");
		assertEquals(0, matrix.value(2, 3),		 	0.001, "[2,3]");
		assertEquals(0, matrix.value(3, 0),		 	0.001, "[3,0]");
		assertEquals(0, matrix.value(3, 1),		 	0.001, "[3,1]");
		assertEquals(0, matrix.value(3, 2),		 	0.001, "[3,2]");
		assertEquals(1, matrix.value(3, 3),		 	0.001, "[3,3]");
	}
		
	@Test
	public void testTransform4() {
		assertEquals(Status.Ready, status, errorString);
		assertInstanceOf(QQuickItem.class, object, "object instanceof QQuickItem");
		QQmlListProperty<QQuickTransform> transformList = object.transform();
		component.setData(
                "import QtQuick 2.5\n" +
                "Rotation { origin.x: 0; origin.y: 0; angle: 180}",
                new QUrl());
		assertEquals(Status.Ready, component.status(), component.errorString().trim());
		QObject transformObject = component.create();
		assertInstanceOf(QQuickTransform.class, transformObject, "object instanceof QQuickTransform");
		transformList.append((QQuickTransform)transformObject);
		assertEquals(3, transformList.count(), "count");
		QQuickTransform transform = transformList.at(2);
		QMatrix4x4 matrix = new QMatrix4x4();
		transform.applyTo(matrix);
		assertEquals(-1, matrix.value(0, 0),			0.001, "[0,0]");
		assertEquals(0, matrix.value(0, 1),			0.001, "[0,1]");
		assertEquals(0, matrix.value(0, 2), 			0.001, "[0,2]");
		assertEquals(0, matrix.value(0, 3),			0.001, "[0,3]");
		assertEquals(0, matrix.value(1, 0),		 	0.001, "[1,0]");
		assertEquals(-1, matrix.value(1, 1),		 	0.001, "[1,1]");
		assertEquals(0, matrix.value(1, 2),		 	0.001, "[1,2]");
		assertEquals(0, matrix.value(1, 3),		 	0.001, "[1,3]");
		assertEquals(0, matrix.value(2, 0),		 	0.001, "[2,0]");
		assertEquals(0, matrix.value(2, 1),		 	0.001, "[2,1]");
		assertEquals(1, matrix.value(2, 2),		 	0.001, "[2,2]");
		assertEquals(0, matrix.value(2, 3),		 	0.001, "[2,3]");
		assertEquals(0, matrix.value(3, 0),		 	0.001, "[3,0]");
		assertEquals(0, matrix.value(3, 1),		 	0.001, "[3,1]");
		assertEquals(0, matrix.value(3, 2),		 	0.001, "[3,2]");
		assertEquals(1, matrix.value(3, 3),		 	0.001, "[3,3]");
	}
		
	@Test
	public void testTransform5() {
		assertEquals(Status.Ready, status, errorString);
		assertInstanceOf(QQuickItem.class, object, "object instanceof QQuickItem");
		QQmlListProperty<QQuickTransform> transformList = object.transform();
		transformList.clear();
		assertEquals(0, transformList.count(), "count");
	}
}
