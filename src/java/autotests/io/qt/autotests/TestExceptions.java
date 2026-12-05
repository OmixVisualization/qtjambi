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

import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import io.qt.QtUtilities;
import io.qt.autotests.generated.General;
import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QEventLoop;
import io.qt.core.QList;
import io.qt.core.QObject;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QRunnable;
import io.qt.core.QSysInfo;
import io.qt.core.QThread;
import io.qt.core.QThreadPool;
import io.qt.core.QTimer;
import io.qt.gui.QPaintDevice;
import io.qt.gui.QPaintEngine;
import io.qt.widgets.QApplication;
import io.qt.widgets.QWizard;
import io.qt.widgets.QWizardPage;

@QtApplication(AppType.QApplication)
public class TestExceptions extends ApplicationInitializer {
	
	@Test
    public void test_runnable_run() {
		Assertions.assertThrows(NegativeArraySizeException.class, () -> {
			General.run(()->{
				throw new NegativeArraySizeException();
			});
		});
		Assertions.assertThrows(NegativeArraySizeException.class, () -> {
			General.run(QThread.create(()->{
				throw new NegativeArraySizeException();
			}));
		});
	}
	
    @Test
    public void test_multi_inherited_QRunnable_QObject_Deletion() {
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
			QObject parent = new QObject();
			class MultiImpl extends QObject implements QRunnable, QPaintDevice{
			    public MultiImpl() {
					super();
				}

			    @SuppressWarnings("unused")
				public MultiImpl(QObject parent) {
					super(parent);
				}

			    @SuppressWarnings("unused")
				MultiImpl(QPrivateConstructor p) {
					super(p);
				}

				public void run() {
//			    	System.out.println("TestInterfaces.test_MultiInterfaceImpl() "+Thread.currentThread()+" / object thread "+this.thread());
			    	throw new RuntimeException("QRunnable Exception");
			    }

				@Override
				public QPaintEngine paintEngine() {
					return null;
				}
			}
			MultiImpl object = new MultiImpl();
			object.setParent(parent);
//			object.destroyed.connect(()->{
//				System.out.println("disposing QObject in thread "+Thread.currentThread());
//			});
			Assertions.assertFalse(object.isDisposed());
			object.objectName();
			object.paintingActive();
			object.autoDelete();
			QThreadPool pool = new QThreadPool();
			pool.start(object);
			pool.waitForDone();
			Assertions.assertFalse(object.isDisposed());
			QList<QObject> children = parent.children();
			Assertions.assertEquals(object, children.get(0));
			Exception e = Assertions.assertThrows(Exception.class, () -> object.paintingActive());
			Assertions.assertInstanceOf(io.qt.QNoNativeResourcesException.class, e);
			pool.dispose();
			QApplication.sendPostedEvents(null, io.qt.core.QEvent.Type.DeferredDispose.value());
			QApplication.processEvents();
			QApplication.processEvents();
			QApplication.processEvents();
			QApplication.processEvents();
			Assertions.assertTrue(object.isDisposed());
			Assertions.assertEquals(0, parent.children().size());
			Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("QRunnable Exception", map.get(thread).getMessage());
		}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
    	}
    }
    
    @Test
    public void test_multi_inherited_Runnable_QObject_Deletion() {
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
			QObject parent = new QObject();
			class MultiImpl extends QObject implements Runnable, QPaintDevice{
			    public MultiImpl() {
					super();
				}

			    @SuppressWarnings("unused")
				public MultiImpl(QObject parent) {
					super(parent);
				}

			    @SuppressWarnings("unused")
				MultiImpl(QPrivateConstructor p) {
					super(p);
				}

				public void run() {
//			    	System.out.println("TestInterfaces.test_MultiInterfaceImpl() "+Thread.currentThread()+" / object thread "+this.thread());
			    	throw new RuntimeException("Runnable Exception");
			    }

				@Override
				public QPaintEngine paintEngine() {
					return null;
				}
			}
			MultiImpl object = new MultiImpl();
			object.setParent(parent);
//			object.destroyed.connect(()->{
//				System.out.println("disposing QObject in thread "+Thread.currentThread());
//			});
			Assertions.assertFalse(object.isDisposed());
			object.objectName();
			object.paintingActive();
			QThreadPool pool = new QThreadPool();
			pool.start(object);
			pool.waitForDone();
			Assertions.assertFalse(object.isDisposed());
			QList<QObject> children = parent.children();
			Assertions.assertEquals(object, children.get(0));
			object.paintingActive();
			QApplication.sendPostedEvents(null, io.qt.core.QEvent.Type.DeferredDispose.value());
			QApplication.processEvents();
			QApplication.processEvents();
			QApplication.processEvents();
			QApplication.processEvents();
			object.paintingActive();
			Assertions.assertFalse(object.isDisposed());
			Assertions.assertEquals(1, parent.children().size());
			Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("Runnable Exception", map.get(thread).getMessage());
		}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
		}
    }
    	
    @Test
    public void testExceptionDuringEvent_threaded() {
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
			QThread t = new QThread();
			class ExnEventObject extends QObject{
				@Override
				public boolean event(QEvent event) {
					if(event.type()==QEvent.Type.WinEventAct) {
						disposeLater();
						throw new RuntimeException("QObject::event Exception");
					}
					if(event.type()==QEvent.Type.DeferredDispose) {
						t.quit();
					}
					return super.event(event);
				}
			}
			ExnEventObject o = new ExnEventObject();
			o.moveToThread(t);
			QCoreApplication.postEvent(o, new QEvent(QEvent.Type.WinEventAct));
			t.start();
			t.join(20000);
			t.dispose();
			Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("QObject::event Exception", map.get(thread).getMessage());
		}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
    	}
    }
    
    static class SimpleExnEventObject extends QObject{
		@Override
		public boolean event(QEvent event) {
			if(event.type()==QEvent.Type.WinEventAct) {
				throw new RuntimeException("SimpleExnEventObject Exception");
			}
			return super.event(event);
		}
	}
    
    @Test
    public void testExceptionDuringEvent_send() {
    	SimpleExnEventObject o = new SimpleExnEventObject();
		RuntimeException e = Assertions.assertThrows(RuntimeException.class, () -> QCoreApplication.sendEvent(o, new QEvent(QEvent.Type.WinEventAct)));
		Assertions.assertEquals("SimpleExnEventObject Exception", e.getMessage());
    }
    
    @Test
    public void testExceptionDuringEvent_posted() {
    	SimpleExnEventObject o = new SimpleExnEventObject();
		QCoreApplication.postEvent(o, new QEvent(QEvent.Type.WinEventAct));
		RuntimeException e = Assertions.assertThrows(RuntimeException.class, () -> QCoreApplication.sendPostedEvents(o));
		Assertions.assertEquals("SimpleExnEventObject Exception", e.getMessage());
    }
    
    @Test
    public void testExceptionDuringEvent_notify() {
    	SimpleExnEventObject o = new SimpleExnEventObject();
		RuntimeException e = Assertions.assertThrows(RuntimeException.class, () -> QCoreApplication.instance().notify(o, new QEvent(QEvent.Type.WinEventAct)));
		Assertions.assertEquals("SimpleExnEventObject Exception", e.getMessage());
    }
    
    @Test
    public void testExceptionDuringEvent_eventLoop() {
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
	    	QEventLoop loop = new QEventLoop();
	    	SimpleExnEventObject o = new SimpleExnEventObject(){

				@Override
				public boolean event(QEvent event) {
					if(event.type()==QEvent.Type.WinEventAct) {
				    	QTimer.singleShot(0, loop, QEventLoop::quit);
					}
					return super.event(event);
				}
	    		
	    	};
	    	QCoreApplication.postEvent(o, new QEvent(QEvent.Type.WinEventAct));
	    	loop.exec();
			Assertions.assertEquals(1, map.size());
			Thread thread = map.keySet().iterator().next();
			Assertions.assertNotNull(map.get(thread), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(thread), "Exception is not RuntimeException");
			Assertions.assertEquals("SimpleExnEventObject Exception", map.get(thread).getMessage());
		}finally {
			Thread.setDefaultUncaughtExceptionHandler(null);
		}
    }
    
    @Test
    public void testExceptionDuringEvent_threaded_handled() {
    	QtUtilities.setNoExceptionForwardingFromVirtualCallsEnabled(false);
    	QThread thread = new QThread();
    	Throwable[] thrown = {null};
    	thread.setUncaughtExceptionHandler((Thread t, Throwable e)->{
    		thrown[0] = e;
    		QThread.thread(t).exit(-1);
    	});
    	thread.moveToThread(thread);
    	SimpleExnEventObject o = new SimpleExnEventObject();
    	o.moveToThread(thread);
    	QCoreApplication.postEvent(o, new QEvent(QEvent.Type.WinEventAct));
    	thread.start();
    	Assertions.assertTrue(thread.join(15000));
		Assertions.assertNotNull(thrown[0]);
		Assertions.assertEquals("SimpleExnEventObject Exception", thrown[0].getMessage());
    }
    
    @Test
    public void testExceptionDuringEvent_eventLoop_handled() throws InterruptedException {
		AtomicInteger result = new AtomicInteger();
    	Thread thread = new Thread(()->{
//    		QThread.currentThread();
    		SimpleExnEventObject o = new SimpleExnEventObject();
	    	QCoreApplication.postEvent(o, new QEvent(QEvent.Type.WinEventAct));
	    	QEventLoop loop = new QEventLoop();
	    	QTimer.singleShot(3000, loop, QEventLoop::quit);
	    	result.set(loop.exec());
	    	loop.dispose();
    	});
    	Throwable[] thrown = {null};
    	thread.setUncaughtExceptionHandler((Thread t, Throwable e)->{
    		thrown[0] = e;
    		QThread.thread(t).exit(-1);
    	});
		thread.start();
		thread.join();
		Assertions.assertEquals(-1, result.get());
		Assertions.assertNotNull(thrown[0]);
		Assertions.assertEquals("SimpleExnEventObject Exception", thrown[0].getMessage());
    }
    
    @Test
    public void testExceptionDuringExec() {
    	// macOS arm64: the C++ exception carrying the Java exception cannot pass the modal Cocoa event loop
    	// of QDialog::exec ("libc++abi: terminating due to uncaught exception of type JavaException")
    	Assumptions.assumeFalse(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS)
    			&& "arm64".equals(QSysInfo.currentCpuArchitecture()), "Exceptions cannot pass the modal event loop on macOS arm64");
    	QWizard dialog = new QWizard();
    	dialog.addPage(new QWizardPage(){

			@Override
			public void initializePage() {
				throw new RuntimeException("Exec Exception");
			}
    	});
    	RuntimeException e = Assertions.assertThrows(RuntimeException.class, () -> dialog.exec());
    	Assertions.assertEquals("Exec Exception", e.getMessage());
    }
}
