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
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;

import java.lang.ref.WeakReference;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Test;

import io.qt.QtObject;
import io.qt.autotests.generated.General;
import io.qt.autotests.generated.SmartPointerTest;
import io.qt.core.QEvent;
import io.qt.core.QIODevice;
import io.qt.core.QMetaType;
import io.qt.core.QMetaObject.Connection;
import io.qt.core.QObject;
import io.qt.core.QSharedPointer;
import io.qt.core.QTemporaryFile;
import io.qt.core.QVariant;
import io.qt.core.QWeakPointer;
import io.qt.internal.TestUtility;
import io.qt.widgets.QApplication;
import io.qt.widgets.QGraphicsItem;
import io.qt.widgets.QGraphicsTextItem;
import io.qt.widgets.QGridLayout;
import io.qt.widgets.QLayout;
import io.qt.widgets.QLayoutItem;
import io.qt.widgets.QSpacerItem;
import io.qt.widgets.QWidget;
import io.qt.widgets.QWidgetItem;

@QtApplication(AppType.QApplication)
public class TestSmartPointerQShared extends ApplicationInitializer {

	
	@Test
	public void testSharedObject10() {
		SmartPointerTest object = new SmartPointerTest();
		QObject sharedObject = object.createSharedObject1();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals("SharedObject1", sharedObject.objectName());
		assertEquals("", object.deletedSharedObjectName());
		sharedObject.dispose();
		assertEquals("SharedObject1", object.deletedSharedObjectName());
	}
	
	@Test
	public void testSharedObject11() {
		SmartPointerTest object = new SmartPointerTest();
		QObject sharedObject = object.createSharedObject1();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals("SharedObject1", sharedObject.objectName());
		assertEquals("", object.deletedSharedObjectName());
		WeakReference<QObject> weak = new WeakReference<QObject>(sharedObject);
		sharedObject = null;
		int count = 0;
		while(weak.get()!=null && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		// until the deferred deletion is done, at most 10 seconds (slow or busy machines), with GC and short pauses
		long deadline = System.currentTimeMillis() + 10000;
		while(object.deletedSharedObjectName().isEmpty() && System.currentTimeMillis()<deadline){
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			if(object.deletedSharedObjectName().isEmpty()) {
				ApplicationInitializer.runGC();
				try {
					Thread.sleep(20);
				} catch (InterruptedException e) {
				}
			}
		}
		assertNull(weak.get());
		QApplication.processEvents();
		QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		assertEquals("SharedObject1", object.deletedSharedObjectName());
	}
	
	@Test
	public void testSharedObject20() {
		SmartPointerTest object = new SmartPointerTest();
		QGraphicsItem sharedObject = object.createSharedObject2();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QGraphicsTextItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		((QGraphicsTextItem)sharedObject).dispose();
		assertEquals("SharedObject2", object.deletedSharedObjectName());
	}

	@Test
	public void testSharedObject21() {
		SmartPointerTest object = new SmartPointerTest();
		QGraphicsItem sharedObject = object.createSharedObject2();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QGraphicsTextItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		General.internalAccess.setJavaOwnership(sharedObject);
		WeakReference<QGraphicsItem> weak = new WeakReference<QGraphicsItem>(sharedObject);
		sharedObject = null;
		int count = 0;
		while(weak.get()!=null && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		// until the deferred deletion is done, at most 10 seconds (slow or busy machines), with GC and short pauses
		long deadline = System.currentTimeMillis() + 10000;
		while(object.deletedSharedObjectName().isEmpty() && System.currentTimeMillis()<deadline){
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			if(object.deletedSharedObjectName().isEmpty()) {
				ApplicationInitializer.runGC();
				try {
					Thread.sleep(20);
				} catch (InterruptedException e) {
				}
			}
		}
		// the message tells whether the Java wrapper was not collected or the native object not deleted
		assertEquals("SharedObject2", object.deletedSharedObjectName(), "Java wrapper collected: " + (weak.get()==null));
	}
	
	@Test
	public void testSharedObject30() {
		SmartPointerTest object = new SmartPointerTest();
		QEvent sharedObject = object.createSharedObject3();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QEvent.Type.User, sharedObject.type());
		assertEquals("", object.deletedSharedObjectName());
		sharedObject.dispose();
		assertEquals("SharedEvent", object.deletedSharedObjectName());
	}

	@Test
	public void testSharedObject31() {
		SmartPointerTest object = new SmartPointerTest();
		QEvent sharedObject = object.createSharedObject3();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		General.internalAccess.setJavaOwnership(sharedObject);
		sharedObject = null;
		int count = 0;
		while(object.deletedSharedObjectName().isEmpty() && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		assertEquals("SharedEvent", object.deletedSharedObjectName());
	}
	
	@Test
	public void testSharedObject40() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject4();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QGridLayout.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		((QLayout)sharedObject).dispose();
		assertEquals("SharedObject4", object.deletedSharedObjectName());
	}

	@Test
	public void testSharedObject41() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject4();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QGridLayout.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		General.internalAccess.setJavaOwnership(sharedObject);
		WeakReference<QLayoutItem> weak = new WeakReference<QLayoutItem>(sharedObject);
		sharedObject = null;
		int count = 0;
		while(weak.get()!=null && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		// until the deferred deletion is done, at most 10 seconds (slow or busy machines), with GC and short pauses
		long deadline = System.currentTimeMillis() + 10000;
		while(object.deletedSharedObjectName().isEmpty() && System.currentTimeMillis()<deadline){
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			if(object.deletedSharedObjectName().isEmpty()) {
				ApplicationInitializer.runGC();
				try {
					Thread.sleep(20);
				} catch (InterruptedException e) {
				}
			}
		}
		// the message tells whether the Java wrapper was not collected or the native object not deleted
		assertEquals("SharedObject4", object.deletedSharedObjectName(), "Java wrapper collected: " + (weak.get()==null));
	}
	
	@Test
	public void testSharedObject50() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject5();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QSpacerItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		((QSpacerItem)sharedObject).dispose();
		assertEquals("SpacerItem", object.deletedSharedObjectName());
	}

	@Test
	public void testSharedObject51() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject5();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QSpacerItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		General.internalAccess.setJavaOwnership(sharedObject);
		sharedObject = null;
		int count = 0;
		while(object.deletedSharedObjectName().isEmpty() && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		assertEquals("SpacerItem", object.deletedSharedObjectName());
	}
	
	@Test
	public void testSharedObject60() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject6();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QWidgetItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		QWidget widget = ((QWidgetItem)sharedObject).widget();
		boolean[] disposed = {false};
		widget.destroyed.connect(()->disposed[0]=true);
		((QWidgetItem)sharedObject).dispose();
		assertTrue(sharedObject.isDisposed());
		assertNotNull(widget);
		assertEquals("WidgetItem", object.deletedSharedObjectName());
		object.resetSharedObjectName();
		widget.dispose();
		assertTrue(widget.isDisposed());
		assertTrue(disposed[0]);
		assertEquals("Widget", object.deletedSharedObjectName());
	}

	@Test
	public void testSharedObject61() {
		SmartPointerTest object = new SmartPointerTest();
		QLayoutItem sharedObject = object.createSharedObject6();
		assertNotNull(sharedObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(QWidgetItem.class, General.internalAccess.getClass(sharedObject));
		assertEquals("", object.deletedSharedObjectName());
		QWidget widget = ((QWidgetItem)sharedObject).widget();
		General.internalAccess.setJavaOwnership(sharedObject);
		sharedObject = null;
		int count = 0;
		while(object.deletedSharedObjectName().isEmpty() && count++<50){
			ApplicationInitializer.runGC();
			Thread.yield();
			synchronized(object){
				try {
					object.wait(50);
				} catch (InterruptedException e) {
				}
			}
		}
		assertEquals("WidgetItem", object.deletedSharedObjectName());
		object.resetSharedObjectName();
		General.internalAccess.setJavaOwnership(widget);
		AtomicBoolean disposed = new AtomicBoolean(false);
		widget.destroyed.connect(()->disposed.set(true));
		widget = null;
		for (int i = 0; i < 50 && !disposed.get(); ++i) {
			ApplicationInitializer.runGC();
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			QApplication.processEvents();
			try {
				Thread.yield();
				Thread.sleep(5);
			} catch (InterruptedException e) {}
		}
		assertTrue(disposed.get(), "Widget in QSharedPointer is not disposed");
	}
	
	static class QAtomicInteger extends QObject{
		AtomicInteger integer = new AtomicInteger();

		public String toString() {
			return integer.toString();
		}

		public final int get() {
			return integer.get();
		}

		public final int incrementAndGet() {
			return integer.incrementAndGet();
		}
	}
	
	@Test
	public void testSharedObject70() {
		SmartPointerTest object = new SmartPointerTest();
		AtomicInteger disposed = new AtomicInteger();
		AtomicInteger jAoutToClose = new AtomicInteger();
		QAtomicInteger qAboutToClose = new QAtomicInteger();
		QTemporaryFile ioDevice = object.createSharedObject7();
		assertNotNull(ioDevice);
		assertTrue(TestUtility.isSharedPointer(ioDevice));
		
		@SuppressWarnings("unused")
		Connection c1 = ioDevice.aboutToClose.connect(jAoutToClose::incrementAndGet);
		@SuppressWarnings("unused")
		Connection c2 = ioDevice.aboutToClose.connect(qAboutToClose::incrementAndGet);
		@SuppressWarnings("unused")
		Connection c3 = ioDevice.destroyed.connect(disposed::incrementAndGet);
		
		ioDevice.open(QIODevice.OpenModeFlag.ReadOnly);
		ioDevice.dispose();
		assertEquals(1, disposed.get(), "disposed signal received");
		assertEquals(1, qAboutToClose.get(), "QObject received aboutToClose");
		assertEquals(1, jAoutToClose.get(), "java object received aboutToClose");
	}
	
	@Test
	public void testSharedObject80() {
		SmartPointerTest object = new SmartPointerTest();
		List<String> sharedObject = object.createSharedObject8();
		assertInstanceOf(QtObject.class, sharedObject);
		assertTrue(TestUtility.isSharedPointer((QtObject)sharedObject));
		assertEquals(1, sharedObject.size());
	}
	
	@Test
	public void testObjectToSharedPointer() {
		QObject newObject = new QObject();
		QObject sharedObject = SmartPointerTest.asSharedPointer(newObject);
		assertTrue(TestUtility.isSharedPointer(sharedObject));
		assertEquals(newObject, sharedObject);
		assertTrue(TestUtility.isSharedPointer(newObject));
	}
	
	@Test
	public void testMetaType_QSharedPointer() {
		QMetaType smartType = QMetaType.fromType(QSharedPointer.class, QMetaType.fromType(SmartPointerTest.class));
		assertTrue(smartType.isValid());
		SmartPointerTest object = new SmartPointerTest();
		QVariant variant = new QVariant(smartType, object);
		assertEquals(object, variant.value());
		assertTrue(TestUtility.isSharedPointer(object));
	}
	
	@Test
	public void testMetaType_QWeakPointer() {
		QMetaType smartType = QMetaType.fromType(QWeakPointer.class, QMetaType.fromType(SmartPointerTest.class));
		assertTrue(smartType.isValid());
		SmartPointerTest object = new SmartPointerTest();
		QVariant variant = new QVariant(smartType, object);
		assertEquals(object, variant.value());
		assertTrue(TestUtility.isSharedPointer(object));
	}
}
