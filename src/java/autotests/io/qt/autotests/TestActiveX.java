/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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

import io.qt.QNativePointer;
import io.qt.QtClassInfo;
import io.qt.QtInvokable;
import io.qt.QtPropertyReader;
import io.qt.activex.QAxObject;
import io.qt.activex.QAxScriptEngine;
import io.qt.activex.QAxSelect;
import io.qt.activex.QAxWidget;
import io.qt.core.QCoreApplication;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QMetaType;
import io.qt.core.QTimer;

public class TestActiveX extends ApplicationInitializer {
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	assumeNotAndroid("ActiveX");
    	ApplicationInitializer.testInitializeWithWidgets();
    	try {
			QAxWidget.staticMetaObject.hashCode();
		} catch (Error e) {
			if(e.getMessage().startsWith("Cannot mix incompatible Qt library."))
				throw new org.opentest4j.TestAbortedException(e.getMessage(), e);
			else throw e;
		}
    }
	
	private static class AxWidgetSubclass1 extends QAxWidget{
		@SuppressWarnings("unused")
		public void implicitlyInvokable() {}
	}
	
	private static class AxWidgetSubclass2 extends QAxWidget{
		@SuppressWarnings("unused")
		public final Signal0 testSignal = new Signal0();
	}
	
	private static class AxWidgetSubclass3 extends QAxWidget{
		@QtInvokable
		public void explicitlyInvokable() {}
	}
	
	private static class AxWidgetSubclass4 extends QAxWidget{
		@QtPropertyReader
		public int number() {return 0;}
	}
	
	@QtClassInfo(key="key", value="value")
	private static class AxWidgetSubclass5 extends QAxWidget{
	}
	
	@Test
    public void testSubclassing() {
		Assertions.assertEquals(QMetaObject.forType(QAxWidget.class), QAxWidget.staticMetaObject);
		Assertions.assertEquals(QMetaObject.forType(QAxObject.class), QAxObject.staticMetaObject);
		Assertions.assertEquals(QMetaObject.forType(QAxScriptEngine.class), QAxScriptEngine.staticMetaObject);
		Assertions.assertEquals(QMetaObject.forType(AxWidgetSubclass1.class), QAxWidget.staticMetaObject);
		new AxWidgetSubclass1();
		UnsupportedOperationException e1 = Assertions.assertThrows(UnsupportedOperationException.class, () -> QMetaObject.forType(AxWidgetSubclass2.class));
		Assertions.assertEquals("Cannot define signals in class io.qt.autotests.TestActiveX.AxWidgetSubclass2 because it extends type with dynamic meta object.", e1.getMessage());
		UnsupportedOperationException e2 = Assertions.assertThrows(UnsupportedOperationException.class, () -> new AxWidgetSubclass2());
		Assertions.assertEquals("Cannot define signals in class io.qt.autotests.TestActiveX.AxWidgetSubclass2 because it extends type with dynamic meta object.", e2.getMessage());
		UnsupportedOperationException e3 = Assertions.assertThrows(UnsupportedOperationException.class, () -> QMetaObject.forType(AxWidgetSubclass3.class));
		Assertions.assertEquals("Cannot define properties and invokable methods in class io.qt.autotests.TestActiveX.AxWidgetSubclass3 because it extends type with dynamic meta object.", e3.getMessage());
		UnsupportedOperationException e4 = Assertions.assertThrows(UnsupportedOperationException.class, () -> new AxWidgetSubclass3());
		Assertions.assertEquals("Cannot define properties and invokable methods in class io.qt.autotests.TestActiveX.AxWidgetSubclass3 because it extends type with dynamic meta object.", e4.getMessage());
		UnsupportedOperationException e5 = Assertions.assertThrows(UnsupportedOperationException.class, () -> QMetaObject.forType(AxWidgetSubclass4.class));
		Assertions.assertEquals("Cannot define properties and invokable methods in class io.qt.autotests.TestActiveX.AxWidgetSubclass4 because it extends type with dynamic meta object.", e5.getMessage());
		UnsupportedOperationException e6 = Assertions.assertThrows(UnsupportedOperationException.class, () -> new AxWidgetSubclass4());
		Assertions.assertEquals("Cannot define properties and invokable methods in class io.qt.autotests.TestActiveX.AxWidgetSubclass4 because it extends type with dynamic meta object.", e6.getMessage());
		UnsupportedOperationException e7 = Assertions.assertThrows(UnsupportedOperationException.class, () -> QMetaObject.forType(AxWidgetSubclass5.class));
		Assertions.assertEquals("Cannot add @QtClassInfo to class io.qt.autotests.TestActiveX.AxWidgetSubclass5 because it extends type with dynamic meta object.", e7.getMessage());
		UnsupportedOperationException e = Assertions.assertThrows(UnsupportedOperationException.class, () -> new AxWidgetSubclass5());
		Assertions.assertEquals("Cannot add @QtClassInfo to class io.qt.autotests.TestActiveX.AxWidgetSubclass5 because it extends type with dynamic meta object.", e.getMessage());
	}
	
	@Test
    public void testSelect() {
		QAxSelect select = new QAxSelect();
		QTimer.singleShot(100, select::reject);
		select.exec();
	}
	
    @Test
    public void test() {
    	QAxWidget widget = new QAxWidget();
    	widget.setControl("{6bf52a52-394a-11d3-b153-00c04f79faa6}");
    	QMetaMethod msignal = widget.metaObject().method("PlaylistChange(IDispatch*,WMPPlaylistChangeEventType)");
    	Assertions.assertNotNull(msignal);
    	QMetaObject.AbstractSignal signal = msignal.toSignal(widget);
    	Assertions.assertInstanceOf(QMetaObject.AbstractPrivateSignal2.class, signal);
    	QMetaType.GenericObject[] playlistChangeArgs1 = {null};
    	QNativePointer[] playlistChangeArgs2 = {null};
    	((QMetaObject.AbstractPrivateSignal2<?,?>)signal).connect((a,b)->{
    		playlistChangeArgs1[0] = (QMetaType.GenericObject)a;
    		playlistChangeArgs2[0] = (QNativePointer)b;
        	Assertions.assertFalse(playlistChangeArgs1[0].isDisposed());
        	Assertions.assertFalse(playlistChangeArgs2[0].isNull());
    	});
    	msignal = widget.metaObject().method("PlayStateChange(int)");
    	Assertions.assertNotNull(msignal);
    	signal = msignal.toSignal(widget);
    	Assertions.assertInstanceOf(QMetaObject.AbstractPrivateSignal1.class, signal);
    	((QMetaObject.AbstractPrivateSignal1<?>)signal).connect((a)->{
    		Assertions.assertInstanceOf(Integer.class, a);
		});
    	msignal = widget.metaObject().method("CurrentItemChange(IDispatch*)");
    	Assertions.assertNotNull(msignal);
    	signal = msignal.toSignal(widget);
    	Assertions.assertInstanceOf(QMetaObject.AbstractPrivateSignal1.class, signal);
    	QMetaType.GenericObject[] currentItemChangeArgs1 = {null};
    	((QMetaObject.AbstractPrivateSignal1<?>)signal).connect((a)->{
    		currentItemChangeArgs1[0] = (QMetaType.GenericObject)a;
        	Assertions.assertFalse(currentItemChangeArgs1[0].isDisposed());
		});
    	QMetaMethod mtd = widget.metaObject().method("SetURL", String.class);
    	mtd.invoke(widget, "https://cdn2.hubspot.net/hubfs/149513/_website/QtV2/herovideo-0.4-smaller_1_shorter.mp4");
    	widget.show();
    	QTimer.singleShot(1500, QCoreApplication::quit);
    	QCoreApplication.exec();
    	if(playlistChangeArgs1[0]!=null)
    		Assertions.assertTrue(playlistChangeArgs1[0].isDisposed());
    	if(playlistChangeArgs2[0]!=null)
    		Assertions.assertTrue(playlistChangeArgs2[0].isNull());
    	if(currentItemChangeArgs1[0]!=null)
    		Assertions.assertTrue(currentItemChangeArgs1[0].isDisposed());
    }
}
