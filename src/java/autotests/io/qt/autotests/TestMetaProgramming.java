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
import static org.junit.jupiter.api.Assertions.assertNotNull;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.HashMap;
import java.util.LinkedList;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.concurrent.atomic.AtomicBoolean;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QUnsuccessfulInvocationException;
import io.qt.QtExtensibleEnum;
import io.qt.QtInvokable;
import io.qt.QtPropertyDesignable;
import io.qt.QtPropertyMember;
import io.qt.QtPropertyNotify;
import io.qt.QtPropertyReader;
import io.qt.QtPropertyRequired;
import io.qt.QtPropertyResetter;
import io.qt.QtPropertyUser;
import io.qt.QtPropertyWriter;
import io.qt.QtShortEnumerator;
import io.qt.autotests.generated.FlagsAndEnumTest;
import io.qt.autotests.generated.FunctionManager;
import io.qt.autotests.generated.General;
import io.qt.autotests.generated.UnMoccedObject;
import io.qt.core.QCoreApplication;
import io.qt.core.QEasingCurve;
import io.qt.core.QEvent;
import io.qt.core.QFileInfo;
import io.qt.core.QInstanceMemberSignals;
import io.qt.core.QLibraryInfo;
import io.qt.core.QList;
import io.qt.core.QMetaEnum;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QMetaObject.AbstractPrivateSignal1;
import io.qt.core.QMetaProperty;
import io.qt.core.QMetaType;
import io.qt.core.QMetaType.GenericFlags;
import io.qt.core.QModelIndex;
import io.qt.core.QObject;
import io.qt.core.QRunnable;
import io.qt.core.QSet;
import io.qt.core.QThread;
import io.qt.core.QUrl;
import io.qt.core.QVariant;
import io.qt.core.Qt;
import io.qt.gui.QColor;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QStandardItemModel;
import io.qt.widgets.QAbstractButton;
import io.qt.widgets.QAbstractSpinBox;
import io.qt.widgets.QApplication;
import io.qt.widgets.QCheckBox;
import io.qt.widgets.QComboBox;
import io.qt.widgets.QDoubleSpinBox;
import io.qt.widgets.QPushButton;
import io.qt.widgets.QSpinBox;
import io.qt.widgets.QWidget;

public class TestMetaProgramming extends ApplicationInitializer {
	
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithWidgets();
    }
	
	@Test
    public void testInvokeConstructorDefaultArg() throws NoSuchMethodException {
		QMetaMethod defaultArgConstructor = QObject.staticMetaObject.constructor();
		Assertions.assertNotNull(defaultArgConstructor);
		Object result = QObject.staticMetaObject.newInstance();
		Assertions.assertInstanceOf(QObject.class, result);
		Assertions.assertTrue(General.internalAccess.isJavaOwnership((QObject)result));
	}
	
    @Test
    public void testUserPropertyInQt() {
        QAbstractButton b = new QCheckBox();

        QMetaProperty property = b.metaObject().userProperty();
        assertEquals("checked", property.name());
		assertTrue(property.isUser());
    }
    
    @Test
    public void testSignalAsMetaMethod() {
    	QPushButton button = new QPushButton();
    	assertEquals(button.pressed, QMetaMethod.fromSignal(button.pressed).toSignal(button));
    }
    
    @Test
    public void testExtraSignal() {
    	QObject object = UnMoccedObject.create(6);
    	Map<String,QMetaObject.AbstractSignal> signals = new HashMap<>();
    	for(QMetaMethod method : object.metaObject().methods()) {
    		switch(method.methodType()) {
    		case Signal:
    			QMetaObject.AbstractSignal sgn = method.toSignal(object);
    			System.out.println(method.cppMethodSignature()+" (attributes: " + method.attributes() + ") = "+(sgn==null ? "null" : sgn.getClass().getName()));
    			String signalName = ""+method.name();
    			if(signals.containsKey(signalName)) {
    				Assertions.assertEquals(signals.get(signalName), sgn, "not the same signal instances for "+signalName);
    			}else {
    				signals.put(signalName, sgn);
    			}
    			break;
    			default: break;
			}
    	}
    	Assertions.assertInstanceOf(QInstanceMemberSignals.Signal2Default2.class, signals.get("clonedSignal"));
    	Assertions.assertInstanceOf(QInstanceMemberSignals.Signal2Default1.class, signals.get("clonedSignal2"));
    	Assertions.assertInstanceOf(QInstanceMemberSignals.Signal3Default1.class, signals.get("clonedSignal3"));
    }
    
    @Test
    public void testUnknownEnums_MethodsSignalsProperties() {
//    	QAbstractItemView.staticMetaObject.enumerators().forEach(enm -> { System.out.println(( enm.isFlag() ? "flags: " : "enum:  " ) + " " + enm.name() + " " + Arrays.toString(enm.entries())); } );
    	QObject hiddenType = FlagsAndEnumTest.createHiddenObject(null);
//    	hiddenType.metaObject().enumerators().forEach(enm -> { System.out.println(enm.name() + " " + Arrays.toString(enm.entries())); } );
//    	hiddenType.metaObject().methods().forEach(mt -> { System.out.println(mt.methodType() + ": " + mt.returnClassType() + " " + mt.enclosingMetaObject().className() + "::" + mt.methodSignature() + "   " + mt.cppMethodSignature() ); } );
//    	System.out.println();
    	List<QMetaType.GenericEnumerator> hiddenClassEnums = new ArrayList<>();
    	List<QMetaType.GenericFlags> hiddenFlags = new ArrayList<>();
    	{
	    	AbstractPrivateSignal1<QMetaType.GenericEnumerator> sig = QMetaObject.findSignal(hiddenType, "hiddenEnumChanged", QMetaType.GenericEnumerator.class);
	    	Assertions.assertNotNull(sig);
	    	sig.connect(hiddenClassEnums::add);
	    }
    	{
	    	AbstractPrivateSignal1<GenericFlags> sig = QMetaObject.findSignal(hiddenType, "hiddenFlagsChanged", QMetaType.GenericFlags.class);
	    	Assertions.assertNotNull(sig);
	    	sig.connect(hiddenFlags::add);
    	}
    	QMetaMethod method = hiddenType.metaObject().method("setHiddenEnum", QMetaType.GenericEnumerator.class);
    	Assertions.assertTrue(method!=null && method.isValid());
    	method.invoke(hiddenType, QVariant.convert(5, method.parameterType(0)));
    	method.invoke(hiddenType, QVariant.convert(9, method.parameterType(0)));
    	Assertions.assertEquals(2, hiddenClassEnums.size());
    	Assertions.assertEquals(5, hiddenClassEnums.get(0).value());
    	Assertions.assertEquals(9, hiddenClassEnums.get(1).value());
    	
    	method = hiddenType.metaObject().method("setHiddenFlags", QMetaType.GenericFlags.class);
    	Assertions.assertTrue(method!=null && method.isValid());
    	method.invoke(hiddenType, 6);
    	method.invoke(hiddenType, 2);
    	Assertions.assertEquals(2, hiddenFlags.size());
    	Assertions.assertEquals(6, hiddenFlags.get(0).value());
    	Assertions.assertEquals(2, hiddenFlags.get(1).value());
    	
    	method = hiddenType.metaObject().method("hiddenEnum");
    	Assertions.assertTrue(method!=null && method.isValid());
    	Assertions.assertEquals(9, ((QMetaType.GenericEnumerator)method.invoke(hiddenType)).value());

    	method = hiddenType.metaObject().method("hiddenFlags");
    	Assertions.assertTrue(method!=null && method.isValid());
    	Assertions.assertEquals(2, ((QMetaType.GenericFlags)method.invoke(hiddenType)).value());
    	
    	Assertions.assertNotNull(hiddenType.metaObject().property("hiddenEnum"));
    	Assertions.assertNotNull(hiddenType.metaObject().property("hiddenFlags"));
    	Assertions.assertEquals(9, ((QMetaType.GenericEnumerator)hiddenType.property("hiddenEnum")).value());
    	Assertions.assertEquals(2, ((QMetaType.GenericFlags)hiddenType.property("hiddenFlags")).value());

    	hiddenType.setProperty("hiddenEnum", 89);
    	Assertions.assertEquals(3, hiddenClassEnums.size());
    	Assertions.assertEquals(5, hiddenClassEnums.get(0).value());
    	Assertions.assertEquals(9, hiddenClassEnums.get(1).value());
    	Assertions.assertEquals(89, hiddenClassEnums.get(2).value());
    	
    	hiddenType.setProperty("hiddenFlags", 79);
    	Assertions.assertEquals(3, hiddenFlags.size());
    	Assertions.assertEquals(6, hiddenFlags.get(0).value());
    	Assertions.assertEquals(2, hiddenFlags.get(1).value());
    	Assertions.assertEquals(79, hiddenFlags.get(2).value());
    }
	
	static class InvocationTest extends QObject{
		public final Signal1<QObject> qobjectChanged = new Signal1<>();
		public final Signal1<Object> variantChanged = new Signal1<>();
		public final Signal1<java.util.Date> javaDateChanged = new Signal1<>();
		public final Signal1<QRunnable> runnableChanged = new Signal1<>();
		public final Signal1<QWidget> widgetChanged = new Signal1<>();
		public final Signal1<QComboBox> comboBoxChanged = new Signal1<>();
		public final Signal1<QEasingCurve.EasingFunction> functionalChanged = new Signal1<>();
		public final Signal1<String> textChanged = new Signal1<>();
		public final Signal1<QColor> colorChanged = new Signal1<>();
		public final Signal1<Integer> iChanged = new Signal1<>();
		public final Signal1<Double> dChanged = new Signal1<>();
		public final Signal1<Float> fChanged = new Signal1<>();
		public final Signal1<List<QFileInfo>> listChanged = new Signal1<>();
		public final Signal1<Set<QAbstractSpinBox>> setChanged = new Signal1<>();
		
		@QtPropertyMember
		QObject qobject;
		
		@QtPropertyMember
		Object variant;
		
		@QtPropertyMember
		java.util.Date javaDate;
		
		@QtPropertyMember
		QRunnable runnable;
		
		@QtPropertyMember
		QWidget widget;
		
		@QtPropertyMember
		QComboBox comboBox;
		
		@QtPropertyMember
		QEasingCurve.EasingFunction functional;
		
		@QtPropertyMember
		String text;
		
		@QtPropertyMember
		QColor color;
		
		@QtPropertyMember
		int i;
		
		@QtPropertyMember
		double d;
		
		@QtPropertyMember
		float f;
		
		@QtPropertyMember
		QList<QFileInfo> list;
		
		@QtPropertyMember
		QSet<QAbstractSpinBox> set;
		
		private final AtomicBoolean invoked = new AtomicBoolean(false);
		private QThread invokingThread = null;
		private Object parameter;
		
		@QtInvokable
        public final void invokableSlot0() {
        	invokingThread = QThread.currentThread();
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final String invokableMethod3(double d, float f, int i) {
        	invokingThread = QThread.currentThread();
        	this.invoked.set(true);
        	return "TEST"+i;
        }
		
		@QtInvokable
        public final void test(QObject v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(Object v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(java.util.Date v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QRunnable v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QWidget v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QComboBox v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QEasingCurve.EasingFunction v) {
        	this.parameter = v;
        	v.applyAsDouble(1);
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(String v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QColor v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(int v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(double v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(float v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QList<QFileInfo> v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(QSet<QAbstractSpinBox> v) {
        	this.parameter = v;
        	this.invoked.set(true);
        }
		
		@QtInvokable
        public final void test(FunctionManager.StringConsumer v) {
        	this.parameter = v;
        	v.accept("TEST");
        	this.invoked.set(true);
        }
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Queued() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
    	Assertions.assertNotNull(invokableSlot);
		invokableSlot.invoke(b, Qt.ConnectionType.QueuedConnection);
		Assertions.assertFalse(b.invoked.get());
		QCoreApplication.sendPostedEvents(b);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Direct() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
    	Assertions.assertNotNull(invokableSlot);
		invokableSlot.invoke(b, Qt.ConnectionType.DirectConnection);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Auto() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
    	Assertions.assertNotNull(invokableSlot);
		invokableSlot.invoke(b, Qt.ConnectionType.AutoConnection);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_BlockingQueued_threaded() {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
	    	Assertions.assertNotNull(invokableSlot);
			invokableSlot.invoke(b, Qt.ConnectionType.BlockingQueuedConnection);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Queued_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
	    	Assertions.assertNotNull(invokableSlot);
			invokableSlot.invoke(b, Qt.ConnectionType.QueuedConnection);
			while(!b.invoked.get())
				Thread.sleep(5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Direct_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
	    	Assertions.assertNotNull(invokableSlot);
			invokableSlot.invoke(b, Qt.ConnectionType.DirectConnection);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_Auto_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
	    	Assertions.assertNotNull(invokableSlot);
			invokableSlot.invoke(b, Qt.ConnectionType.AutoConnection);
			while(!b.invoked.get())
				Thread.sleep(5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Slot0_BlockingQueued() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableSlot = b.metaObject().method("invokableSlot0");
    	Assertions.assertNotNull(invokableSlot);
		QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> invokableSlot.invoke(b, Qt.ConnectionType.BlockingQueuedConnection), "Expected to throw a QUnsuccessfulInvocationException.");
		Assertions.assertEquals("Blocking-queued invocation on object whose thread is the current thread is not allowed.", e.getMessage());
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Queued() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
    	QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.QueuedConnection);
		Assertions.assertFalse(b.invoked.get());
		QCoreApplication.sendPostedEvents(b);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Direct() {
		InvocationTest b = new InvocationTest();
		QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.DirectConnection);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Auto() {
		InvocationTest b = new InvocationTest();
		QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.AutoConnection);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_BlockingQueued_threaded() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.BlockingQueuedConnection);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Queued_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.QueuedConnection);
			while(!b.invoked.get())
				Thread.sleep(5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Direct_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.DirectConnection);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_Auto_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.AutoConnection);
			while(!b.invoked.get())
				Thread.sleep(5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Slot0_BlockingQueued() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> QMetaObject.invokeMethod(b::invokableSlot0, Qt.ConnectionType.BlockingQueuedConnection), "Expected to throw a QUnsuccessfulInvocationException.");
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Queued() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
    	Assertions.assertNotNull(invokableMethod);
    	QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> invokableMethod.invoke(b, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7), "Expected to throw a QUnsuccessfulInvocationException.");
    	Assertions.assertEquals("Unable to invoke method with return value in queued connections.", e.getMessage());
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Direct() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
    	Assertions.assertNotNull(invokableMethod);
    	Object result = invokableMethod.invoke(b, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Auto() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
    	Assertions.assertNotNull(invokableMethod);
    	Object result = invokableMethod.invoke(b, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_BlockingQueued_threaded() {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
	    	Assertions.assertNotNull(invokableMethod);
	    	Object result = invokableMethod.invoke(b, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
			Assertions.assertEquals("TEST7", result);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Queued_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
	    	Assertions.assertNotNull(invokableMethod);
	    	invokableMethod.invoke(b, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Unable to invoke method with return value in queued connections.", e.getMessage());
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Direct_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
	    	Assertions.assertNotNull(invokableMethod);
	    	Object result = invokableMethod.invoke(b, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
			Assertions.assertEquals("TEST7", result);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_Auto_threaded() throws InterruptedException {
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
	    	Assertions.assertNotNull(invokableMethod);
	    	invokableMethod.invoke(b, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Unable to invoke method with return value in queued connections (auto connection with different threads).", e.getMessage());
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaMethod_invoke_Method3_BlockingQueued() {
		InvocationTest b = new InvocationTest();
		QMetaMethod invokableMethod = b.metaObject().method("invokableMethod3", double.class, float.class, int.class);
    	Assertions.assertNotNull(invokableMethod);
		QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> invokableMethod.invoke(b, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7), "Expected to throw a QUnsuccessfulInvocationException.");
		Assertions.assertEquals("Blocking-queued invocation on object whose thread is the current thread is not allowed.", e.getMessage());
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Queued() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7), "Expected to throw a QUnsuccessfulInvocationException.");
		Assertions.assertEquals("Unable to invoke method with return value in queued connections.", e.getMessage());
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Direct() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		String result = QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Auto() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		String result = QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
		Assertions.assertTrue(b.invoked.get());
		Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_BlockingQueued_threaded() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			String result = QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(thread, b.invokingThread);
			Assertions.assertEquals("TEST7", result);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Queued_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Unable to invoke method with return value in queued connections.", e.getMessage());
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Direct_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			String result = QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(QThread.currentThread(), b.invokingThread);
			Assertions.assertEquals("TEST7", result);
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_Auto_threaded() throws InterruptedException {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QThread thread = new QThread();
		try {
			b.moveToThread(thread);
			thread.start();
			QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Unable to invoke method with return value in queued connections (auto connection with different threads).", e.getMessage());
		}finally {
			thread.quit();
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Method3_BlockingQueued() {
		Assumptions.assumeTrue(hasSerializableLambdas);
		InvocationTest b = new InvocationTest();
		QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> QMetaObject.invokeMethod(b::invokableMethod3, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7), "Expected to throw a QUnsuccessfulInvocationException.");
		Assertions.assertEquals("Blocking-queued invocation on object whose thread is the current thread is not allowed.", e.getMessage());
	}
	
	@Test
    public void testQMetaObject_invokeMethod_ReturningLambda_Direct() {
		String result = QMetaObject.invokeMethod((d,f,i)->{ return "TEST"+i; }, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_ReturningLambda_Auto() {
		String result = QMetaObject.invokeMethod((d,f,i)->{ return "TEST"+i; }, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
		Assertions.assertEquals("TEST7", result);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Lambda_Queued() {
		boolean[] invoked = {false};
		QMetaObject.invokeMethod((d,f,i)->{invoked[0] = true;}, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7);
		QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		Assertions.assertTrue(invoked[0]);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Lambda_BlockingQueued() {
		QUnsuccessfulInvocationException e = Assertions.assertThrows(QUnsuccessfulInvocationException.class, () -> QMetaObject.invokeMethod((d,f,i)->{}, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7), "Expected to throw a QUnsuccessfulInvocationException.");
		Assertions.assertEquals("Blocking-queued invocation of method on not allowed without thread affinity.", e.getMessage());
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Lambda_Direct() {
		QMetaObject.invokeMethod((d,f,i)->{}, Qt.ConnectionType.DirectConnection, 2.0, 4f, 7);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_Lambda_Auto() {
		QMetaObject.invokeMethod((d,f,i)->{}, Qt.ConnectionType.AutoConnection, 2.0, 4f, 7);
	}
	
	@Test
    public void testQMetaObject_invokeMethod_ReturningLambda_Queued() {
		try {
			QMetaObject.invokeMethod((d,f,i)->{ return "TEST"+i; }, Qt.ConnectionType.QueuedConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Unable to invoke method with return value in queued connections.", e.getMessage());
		}
	}
	
	@Test
    public void testQMetaObject_invokeMethod_ReturningLambda_BlockingQueued() {
		try {
			QMetaObject.invokeMethod((d,f,i)->{ return "TEST"+i; }, Qt.ConnectionType.BlockingQueuedConnection, 2.0, 4f, 7);
			Assertions.fail("Expected to throw a QUnsuccessfulInvocationException.");
		} catch (QUnsuccessfulInvocationException e) {
			Assertions.assertEquals("Blocking-queued invocation of method on not allowed without thread affinity.", e.getMessage());
		}
	}
    
	private static class ConvertibleProperties extends QObject {
		
		@QtExtensibleEnum
		public enum ConvertibleEnum implements QtShortEnumerator{
			None((short)0),
			E1((short)1),
			E2((short)2),
			E3((short)3),
			E4((short)4),
			E5((short)5);
			
			private final short value;

			private ConvertibleEnum(short value) {
				this.value = value;
			}

			@Override
			public short value() {
				return value;
			}
		}
		
		private final QStandardItemModel model;
		private QModelIndex index;
		private QMetaMethod mtd;
		private List<Integer> intList = Arrays.asList(1,5,8,2,4);
		private QUrl.FormattingOptions formattingOptions = new QUrl.FormattingOptions(QUrl.UrlFormattingOption.RemoveFilename, QUrl.ComponentFormattingOption.EncodeUnicode);
		private ConvertibleEnum convertibleEnum = ConvertibleEnum.None;
		private QMetaObject.Connection connection;

		public ConvertibleProperties() {
			super();
			model = new QStandardItemModel(this);
			model.setRowCount(300);
			model.setColumnCount(300);
			connection = model.dataChanged.connect(d->{});
		}
		
        @QtPropertyReader
        public final QModelIndex currentIndex() { return model.index(2, 2); }
        
        @QtInvokable
        public final void setIndex(QModelIndex index) {
        	this.index = index;
        }

        @QtPropertyReader
        public final QMetaMethod metaMethod() {
        	return QObject.staticMetaObject.methods().get(0); 
    	}
        
        @QtInvokable
        public final void setMtd(QMetaMethod mtd) {
        	this.mtd = mtd;
        }

        @QtPropertyReader
		public List<Integer> intList() {
			return intList;
		}

        @QtPropertyWriter
		public void setIntList(List<Integer> intList) {
			this.intList = intList;
		}

        @QtPropertyReader
		public QUrl.FormattingOptions formattingOptions() {
			return formattingOptions;
		}

        @QtPropertyWriter
		public void setFormattingOptions(QUrl.FormattingOptions formattingOptions) {
			this.formattingOptions = formattingOptions;
		}

        @QtPropertyReader
		public ConvertibleEnum convertibleEnum() {
			return convertibleEnum;
		}

        @QtPropertyWriter
		public void setConvertibleEnum(ConvertibleEnum convertibleEnum) {
			this.convertibleEnum = convertibleEnum;
		}

        @QtPropertyReader
		public QMetaObject.Connection connection() {
			return connection;
		}

        @QtPropertyWriter
		public void setConnection(QMetaObject.Connection connection) {
			this.connection = connection;
		}
	}
	
    @Test
    public void testConvertibleProperties() {
    	ConvertibleProperties b = new ConvertibleProperties();
    	QMetaMethod metaMethod;
    	QMetaProperty metaProperty;
    	Object result;
    	{
        	metaMethod = b.metaObject().method("metaMethod");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
    		metaProperty = b.metaObject().property("metaMethod");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(QMetaMethod.class, result);
    	}
    	{
        	metaMethod = b.metaObject().method("currentIndex");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
    		metaProperty = b.metaObject().property("currentIndex");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(QModelIndex.class, result);
    		QModelIndex idx = (QModelIndex)result;
    		Assertions.assertEquals(2, idx.row());
    		Assertions.assertEquals(2, idx.column());
    	}
    	{
        	metaMethod = b.metaObject().method("formattingOptions");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
        	metaMethod = b.metaObject().method("setFormattingOptions", QUrl.FormattingOptions.class);
        	Assertions.assertNotNull(metaMethod);
        	metaMethod.invoke(b, new QUrl.FormattingOptions(QUrl.UrlFormattingOption.PreferLocalFile));
        	Assertions.assertEquals(new QUrl.FormattingOptions(QUrl.UrlFormattingOption.PreferLocalFile), b.formattingOptions);
    	}
    	{
    		metaProperty = b.metaObject().property("formattingOptions");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(QUrl.FormattingOptions.class, result);
        	Assertions.assertEquals(new QUrl.FormattingOptions(QUrl.UrlFormattingOption.PreferLocalFile), result);
        	metaProperty.write(b, new QUrl.FormattingOptions(QUrl.UrlFormattingOption.RemoveFilename, QUrl.ComponentFormattingOption.EncodeUnicode));
        	Assertions.assertEquals(new QUrl.FormattingOptions(QUrl.UrlFormattingOption.RemoveFilename, QUrl.ComponentFormattingOption.EncodeUnicode), b.formattingOptions);
    	}
    	{
        	metaMethod = b.metaObject().method("intList");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
    		metaProperty = b.metaObject().property("intList");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(List.class, result);
        	Assertions.assertEquals(result, Arrays.asList(1,5,8,2,4));
    	}
    	{
        	metaMethod = b.metaObject().method("setIntList", List.class);
        	Assertions.assertNotNull(metaMethod);
        	metaMethod.invoke(b, new ArrayList<>());
        	Assertions.assertEquals(QList.class, General.internalAccess.getClass(b.intList));
    	}
    	{
    		metaProperty = b.metaObject().property("intList");
        	Assertions.assertNotNull(metaProperty);
        	metaProperty.write(b, new LinkedList<>());
    		Assertions.assertTrue(List.class.isAssignableFrom(General.internalAccess.getClass(b.intList)));
    	}
    	{
        	metaMethod = b.metaObject().method("setIndex", QModelIndex.class);
        	Assertions.assertNotNull(metaMethod);
        	metaMethod.invoke(b, b.model.index(234, 97));
    		Assertions.assertEquals(234, b.index.row());
    		Assertions.assertEquals(97, b.index.column());
    	}
    	{
        	metaMethod = b.metaObject().method("setMtd", QMetaMethod.class);
        	Assertions.assertNotNull(metaMethod);
        	QMetaMethod mtd = QGuiApplication.staticMetaObject.methods().get(5);
        	metaMethod.invoke(b, mtd);
    		Assertions.assertEquals(mtd, b.mtd);
    	}
    	{
    		List<QMetaEnum> enumerators = b.metaObject().enumerators();
    		Assertions.assertEquals(1, enumerators.size());
    		Assertions.assertEquals("ConvertibleEnum", enumerators.get(0).name());
    		Assertions.assertTrue(enumerators.get(0).isScoped());
    		Assertions.assertEquals(ConvertibleProperties.ConvertibleEnum.E5, enumerators.get(0).resolve(ConvertibleProperties.ConvertibleEnum.E5.value()));
    		QtShortEnumerator entry = (QtShortEnumerator)enumerators.get(0).resolve(12345);
    		Assertions.assertEquals(12345, entry.value());
    	}
    	{
        	metaMethod = b.metaObject().method("setConvertibleEnum", ConvertibleProperties.ConvertibleEnum.class);
        	Assertions.assertNotNull(metaMethod);
        	metaMethod.invoke(b, ConvertibleProperties.ConvertibleEnum.E4);
        	Assertions.assertEquals(ConvertibleProperties.ConvertibleEnum.E4, b.convertibleEnum);
    	}
    	{
        	metaMethod = b.metaObject().method("convertibleEnum");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
        	metaProperty = b.metaObject().property("convertibleEnum");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(ConvertibleProperties.ConvertibleEnum.class, result);
        	Assertions.assertEquals(result, ConvertibleProperties.ConvertibleEnum.E4);
    	}
    	{
        	metaMethod = b.metaObject().method("connection");
        	Assertions.assertNotNull(metaMethod);
        	Assertions.assertTrue(metaMethod.isValid());
    	}
    	{
        	metaProperty = b.metaObject().property("connection");
        	Assertions.assertNotNull(metaProperty);
        	result = metaProperty.read(b);
        	Assertions.assertInstanceOf(QMetaObject.Connection.class, result);
        	QMetaObject.Connection con = (QMetaObject.Connection)result;
        	Assertions.assertEquals(b.model, con.sender());
        	con = b.model.itemChanged.connect(i->{});
        	metaProperty.write(b, con);
        	Assertions.assertEquals(b.connection, con);
    	}
    }
    
    @Test
    public void testQMetaMethod_invoke_IllegalArguments() {
		InvocationTest b = new InvocationTest();
		b.metaObject().methods().forEach(m->{if("test".equals(m.name().toString()) || m.methodType()==QMetaMethod.MethodType.Signal)System.out.println(m.methodSignature()+" - "+m.cppMethodSignature());});
		b.metaObject().properties().forEach(p->System.out.println(p.typeName()+" "+p.name()+" ==> "+p.notifySignal().cppMethodSignature()));
		QMetaMethod invokableMethod;
		
		{
			invokableMethod = b.metaObject().method("test", double.class);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2.5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(Double.valueOf(2.5), b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(Double.valueOf(2), b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: double", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: double", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			invokableMethod = b.metaObject().method("test", float.class);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2.5f);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(Float.valueOf(2.5f), b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(Float.valueOf(2), b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				invokableMethod.invoke(b, "2");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: float", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: float", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			invokableMethod = b.metaObject().method("test", int.class);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(Integer.valueOf(2), b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				invokableMethod.invoke(b, 2.0);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: int", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: int", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: int", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			Object value = new QColor(Qt.GlobalColor.darkBlue);
			try {
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: int", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			invokableMethod = b.metaObject().method("test", Object.class);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2.5);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(2.5, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, 2);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(2, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			invokableMethod.invoke(b, "2.0");
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals("2.0", b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new Object();
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
		}
		
		{
			Class<?> parameter = QObject.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new QWidget();
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			value = QCoreApplication.instance();
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = QWidget.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new QWidget();
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = QComboBox.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new QComboBox();
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = QRunnable.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = (QRunnable)()->{};
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			value = new QRunnable() {
				@Override
				public void run() {
				}
			};
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter;
			Object value;
			parameter = FunctionManager.StringConsumer.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			value = (FunctionManager.StringConsumer)s->System.out.println(s);
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			parameter = QEasingCurve.EasingFunction.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			value = (QEasingCurve.EasingFunction)d->d;
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			value = new QEasingCurve.EasingFunction() {
				@Override
				public double applyAsDouble(double progress) {
					return 0;
				}
			};
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = String.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = "test";
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QColor(Qt.GlobalColor.darkBlue);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = QColor.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new QColor(Qt.GlobalColor.darkBlue);
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = QList.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = QList.of(new QFileInfo());
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = QList.of(Qt.GlobalColor.darkGreen);
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown when invoking "+invokableMethod.cppMethodSignature()+" with argument "+QMetaType.fromObject(value).name());
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong collection content given: io.qt.core.Qt.GlobalColor, expected: io.qt.core.QFileInfo", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		{
			Class<?> parameter = QSet.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
	    	Assertions.assertEquals("test(QSet<QAbstractSpinBox*>)", invokableMethod.cppMethodSignature().toString());
			b.invoked.set(false);
			b.parameter = null;
			Object value = QSet.of(new QSpinBox(), new QDoubleSpinBox());
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = QSet.of(new QWidget());
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong collection content given: io.qt.widgets.QWidget, expected: io.qt.widgets.QAbstractSpinBox", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: java.util.Collection", e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
		
		{
			Class<?> parameter = java.util.Date.class;
			invokableMethod = b.metaObject().method("test", parameter);
	    	Assertions.assertNotNull(invokableMethod);
			b.invoked.set(false);
			b.parameter = null;
			Object value = new java.util.Date(5);
			invokableMethod.invoke(b, value);
			Assertions.assertTrue(b.invoked.get());
			Assertions.assertEquals(value, b.parameter);
			b.invoked.set(false);
			b.parameter = null;
			try {
				value = new QWidget();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				value = QCoreApplication.instance();
				invokableMethod.invoke(b, value);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: "+value.getClass().getName()+", expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2.5);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Double, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, 2);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Integer, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, "2.0");
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.String, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, new Object());
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: java.lang.Object, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QRunnable)()->{});
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QRunnable, expected: "+parameter.getName().replace('$', '.'), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
			try {
				invokableMethod.invoke(b, (QEasingCurve.EasingFunction)d->d);
				Assertions.fail("IllegalArgumentException expected to be thrown.");
			} catch (IllegalArgumentException e) {
				Assertions.assertEquals("Wrong argument given: io.qt.core.QEasingCurve.EasingFunction, expected: "+parameter.getName(), e.getMessage());
			}
			Assertions.assertFalse(b.invoked.get());
			Assertions.assertNull(b.parameter);
		}
	}
    
    static class JavaProperties{
    	private String string;
    	private QObject object;
    	private JavaProperties other;
    	@QtPropertyReader
		public String getString() {
			return string;
		}
    	@QtPropertyWriter
		public void setString(String string) {
			this.string = string;
		}
    	@QtPropertyReader
		public QObject getObject() {
			return object;
		}
    	@QtPropertyWriter
		public void setObject(QObject object) {
			this.object = object;
		}
    	@QtPropertyReader
		public JavaProperties getOther() {
			return other;
		}
    	@QtPropertyWriter
		public void setOther(JavaProperties other) {
			this.other = other;
		}
    }
    
    @Test
    public void testPropertiesReadWriteOnGadget() {
    	JavaProperties javaProperties = new JavaProperties();
    	QMetaObject metaObject = QMetaObject.forType(JavaProperties.class);
//    	metaObject.properties().forEach(p->System.out.println(p.typeName()+" "+p.name()));
    	QMetaProperty objectProperty = metaObject.property("object");
    	QMetaProperty otherProperty = metaObject.property("other");
    	QMetaProperty stringProperty = metaObject.property("string");
    	QObject object = new QObject();
    	objectProperty.writeOnGadget(javaProperties, object);
    	Assertions.assertEquals(object, javaProperties.getObject());
    	Assertions.assertEquals(object, objectProperty.readOnGadget(javaProperties));
    	String string = "TEST";
    	stringProperty.writeOnGadget(javaProperties, string);
    	Assertions.assertEquals(string, javaProperties.getString());
    	Assertions.assertEquals(string, stringProperty.readOnGadget(javaProperties));
    	JavaProperties other = new JavaProperties();
    	otherProperty.writeOnGadget(javaProperties, other);
    	Assertions.assertEquals(other, javaProperties.getOther());
    	Assertions.assertEquals(other, otherProperty.readOnGadget(javaProperties));
    	Assertions.assertThrows(IllegalArgumentException.class, () -> otherProperty.writeOnGadget(javaProperties, object));
    }
	
	private static class FullOfPropertiesSuper extends QObject {

		public FullOfPropertiesSuper() {
			super();
		}
		
        @QtPropertyReader()
        public final int readOnlyProperty() { return 0; }

        @QtPropertyWriter(enabled=false)
        public final void setReadOnlyProperty(int i) { }
	}
	
    private static class FullOfProperties extends FullOfPropertiesSuper {
    	@QtInvokable
    	public FullOfProperties(String test) {
			super();
		}
    	
    	@SuppressWarnings("unused")
		public final QProperty<String> bindableProperty = new QProperty<>();
    	public final Signal0 bindableChanged = new Signal0();
    	
		@QtPropertyNotify(name="ordinaryProperty")
    	public final Signal1<Integer> ordinaryPropertyChanged = new Signal1<>();
        private FullOfProperties() {
        }

        @SuppressWarnings("unused")
        public final int ordinaryProperty() { 
        	return 8; 
    	}
        @SuppressWarnings("unused")
        public final void setOrdinaryProperty(int i) { 
        }

        @QtPropertyReader(name="annotatedProperty")
        public final int fooBar() { return 0; }

        @QtPropertyWriter(name="annotatedProperty")
        public final void fooBarSetIt(int i) { }

        @QtPropertyReader()
        public final int ordinaryReadOnlyProperty() { return 0; }

        @QtPropertyDesignable("false")
        public final int ordinaryNonDesignableProperty() { return 0; }

        @SuppressWarnings("unused")
        public final void setOrdinaryNonDesignableProperty(int i) { }

        @QtPropertyDesignable("false")
        @QtPropertyReader(name="annotatedNonDesignableProperty")
        public final int fooBarXyz() { return 0; }
        @QtPropertyWriter()
        public final void setAnnotatedNonDesignableProperty(int i) { }

        @SuppressWarnings("unused")
        public final boolean hasBooleanProperty() { return false; }
        @SuppressWarnings("unused")
        public final void setBooleanProperty(boolean b) { }

        @SuppressWarnings("unused")
        public final boolean isOtherBooleanProperty() { return false; }
        @SuppressWarnings("unused")
        public final void setOtherBooleanProperty(boolean b) { }

        @QtPropertyReader
        public final int resettableProperty() { return 0; }

        @QtPropertyWriter
        public final void setResettableProperty(int i) { }

        @QtPropertyResetter(name="resettableProperty")
        public final void resetResettableProperty() { }

        @SuppressWarnings("unused")
		public final void setTestDesignableProperty(int i) { 
        }
        
        @QtPropertyRequired
        public final int requiredProperty() { 
        	return 0; 
    	}
        @SuppressWarnings("unused")
		public final void setRequiredProperty(int i) { 
        }

        @QtPropertyReader
        @QtPropertyUser
        public final int annotatedUserProperty() { return 0; }

        @QtPropertyWriter
        public final void setAnnotatedUserProperty(int i) {}

        @QtPropertyUser
        public final int myUserProperty() { return 0; }
        @SuppressWarnings("unused")
        public final void setMyUserProperty(int i) {}
    }

    private static class ExpectedValues {
        private boolean writable;
        private boolean resettable;
        private boolean designable;
        private boolean user;
        private boolean required;
        private boolean bindable;
        private boolean hasNotifySignal;
        private String name;

        private ExpectedValues(String name, boolean writable, boolean resettable, boolean designable, boolean user, boolean required, boolean bindable, boolean hasNotifySignal) {
            this.name = name;
            this.writable = writable;
            this.resettable = resettable;
            this.designable = designable;
            this.user = user;
            this.required = required;
            this.bindable = bindable;
            this.hasNotifySignal = hasNotifySignal;
        }
    }

    @Test
    public void testMetaProperties() {
        ExpectedValues expectedValues[] = {
                new ExpectedValues("bindable", true, false, true, false, false, true, true),
                new ExpectedValues("requiredProperty", true, false, true, false, true, false, false),
                new ExpectedValues("ordinaryProperty", true, false, true, false, false, false, true),
                new ExpectedValues("annotatedProperty", true, false, true, false, false, false, false),
                new ExpectedValues("ordinaryReadOnlyProperty", false, false, true, false, false, false, false),
                new ExpectedValues("readOnlyProperty", false, false, true, false, false, false, false),
                new ExpectedValues("ordinaryNonDesignableProperty", true, false, false, false, false, false, false),
                new ExpectedValues("annotatedNonDesignableProperty", true, false, false, false, false, false, false),
                new ExpectedValues("booleanProperty", true, false, true, false, false, false, false),
                new ExpectedValues("otherBooleanProperty", true, false, true, false, false, false, false),
                new ExpectedValues("resettableProperty", true, true, true, false, false, false, false),
                new ExpectedValues("objectName", true, false, true, false, false, QLibraryInfo.version().minorVersion()>=2, true),
                new ExpectedValues("myUserProperty", true, false, true, true, false, false, false),
                new ExpectedValues("annotatedUserProperty", true, false, true, true, false, false, false)
        };

        FullOfProperties fop = new FullOfProperties();
        for (ExpectedValues e : expectedValues) {
//            java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "Current property: " + e.name);
            QMetaProperty property = fop.metaObject().property(e.name);
            assertNotNull(property);
            assertEquals(e.writable, property.isWritable(), "property '"+property.name()+"' writable");
            assertEquals(e.resettable, property.isResettable(), "property '"+property.name()+"' resettable");
            assertEquals(e.designable, property.isDesignable(), "property '"+property.name()+"' designable");
            assertEquals(e.user, property.isUser(), "property '"+property.name()+"' user");
            assertEquals(e.required, property.isRequired(), "property '"+property.name()+"' required");
            assertEquals(e.hasNotifySignal, property.hasNotifySignal(), "property '"+property.name()+"' hasNotifySignal");
            assertEquals(e.bindable, property.isBindable(), "property '"+property.name()+"' bindable");
            if(property.hasNotifySignal()) {
            	switch(property.name()) {
            	case "ordinaryProperty":
            		assertEquals(fop.ordinaryPropertyChanged, property.notifySignal(fop), property.name()); break;
            	case "objectName":
            		assertEquals(fop.objectNameChanged, property.notifySignal(fop), property.name()); break;
            	case "bindable":
            		assertEquals(fop.bindableChanged, property.notifySignal(fop), property.name()); break;
            	}
            }
        }
        List<QMetaProperty> properties = fop.metaObject().properties();
        assertEquals(expectedValues.length, properties.size());
    }
    
	@SuppressWarnings("unused")
    private static class PropertyContainer extends QObject {
    	private String test;

//		public String test() {
//			return test;
//		}
		
//		public QBindable<String> bindableTest() {
//			return new QBindable<>(this, "test", String.class);
//		}

		public void setTest(String test) {
			this.test = test;
		}
		
		public final Signal0 testChanged = new Signal0();
    }
    
    @Test
    public void testProperties() {
    	QMetaObject metaObject = QMetaObject.forType(PropertyContainer.class);
    	metaObject.properties().forEach(p->System.out.println(p.typeName()+" "+p.name()+": Readable="+p.isReadable()+", Writable="+p.isWritable()+", Bindable="+p.isBindable()+", Notify="+p.notifySignal()));
    }
}
