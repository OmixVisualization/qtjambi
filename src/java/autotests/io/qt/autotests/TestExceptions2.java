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
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertNotNull;

import java.util.HashMap;
import java.util.Map;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.NonNull;
import io.qt.QtPropertyReader;
import io.qt.QtPropertyWriter;
import io.qt.QtUtilities;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QObject;
import io.qt.core.QThread;
import io.qt.core.QTimer;
import io.qt.core.Qt;
import io.qt.widgets.QDialog;

@QtApplication(AppType.QApplication)
public class TestExceptions2 extends ApplicationInitializer {
	
    @Test
    public void testExceptionThroughSignalThreaded() {
    	Throwable[] throwable = {null, null};
    	QObject sender = new QObject();
    	boolean[] threadStarted = {false};
    	boolean[] threadFinished = {false};
    	QThread senderThread = QThread.create(()->{
    		threadStarted[0] = true;
    		try {
    			sender.setObjectName("TEST");
    		}catch(Throwable t) {
    			throwable[0] = t;
    		}finally {
    			sender.dispose();
    			threadFinished[0] = true;
    		}
    	});
    	sender.moveToThread(senderThread);
    	QDialog receiver = new QDialog(){
    		@SuppressWarnings("unused")
			public void test(String val) {
    			RuntimeException e;
    			throwable[1] = e = new RuntimeException("Slot Exception");
    			QTimer.singleShot(1000, this::accept);
    			throw e;
    		}
    		@SuppressWarnings("unused")
			public void startThread() {
    			senderThread.start();
    		}
    	};
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
	    	QMetaObject.Connection connection = sender.objectNameChanged.connect(receiver, "test(String)");
	    	assertTrue(connection.isConnected(), "Connection not initialized.");
	    	QMetaObject.invokeMethod(receiver, "startThread()", Qt.ConnectionType.QueuedConnection);
    		assertFalse(threadFinished[0], "Thread finished");
    		int code = 0;
	    	try {
	    		code = receiver.exec();
			} catch (Throwable e) {
				e.printStackTrace();
		    	Assertions.fail("An exception has been unexpectedly transferred to QEventLoop::exec().");
			}
	    	assertTrue(threadStarted[0], "Thread not started");
	    	assertTrue(threadFinished[0], "Thread not finished");
	    	assertNull(throwable[0], "An unexpected exception has been thrown in sender's thread.");
	    	assertNotNull(throwable[1], "An exception was expected to be thrown in slot.");
	    	assertEquals(QDialog.DialogCode.Accepted.value(), code, "Dialog exit with unexpected result.");
	    	Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("Slot Exception", map.get(thread).getMessage());
    	}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
    		receiver.dispose();
    	}
    }
    
    @Test
    public void testInhibitedException() {
    	QtUtilities.setNoExceptionForwardingFromVirtualCallsEnabled(true);
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
    		QObject object = new QObject() {
				@Override
				protected void connectNotify(@NonNull QMetaMethod signal) {
					throw new RuntimeException("Connection Exception");
				}
    		};
    		object.objectNameChanged.connect(name->{});
	    	Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("Connection Exception", map.get(thread).getMessage());
    	}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
        	QtUtilities.setNoExceptionForwardingFromVirtualCallsEnabled(false);
    	}
    	QtUtilities.setNoExceptionForwardingFromMetaCallsEnabled(true);
    	map.clear();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
    		QObject object = new QObject() {
				@QtPropertyReader
				public int number() {
					throw new RuntimeException("Property Getter Exception");
				}
				@QtPropertyWriter
				public void setNumber(int number) {
					throw new RuntimeException("Property Setter Exception");
				}
    		};
    		Object result = object.property("number");
    		assertEquals(0, result, "Number expected to be 0.");
	    	Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("Property Getter Exception", map.get(thread).getMessage());
    		object.setProperty("number", 5);
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("Property Setter Exception", map.get(thread).getMessage());
    	}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
        	QtUtilities.setNoExceptionForwardingFromMetaCallsEnabled(false);
    	}
    }
}
