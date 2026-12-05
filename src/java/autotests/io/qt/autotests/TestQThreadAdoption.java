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

import java.util.Set;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import io.qt.QNoNativeResourcesException;
import io.qt.autotests.generated.General;
import io.qt.autotests.generated.SignalReceiver;
import io.qt.autotests.generated.ThreadFactory;
import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QEventLoop;
import io.qt.core.QLibraryInfo;
import io.qt.core.QObject;
import io.qt.core.QSemaphore;
import io.qt.core.QThread;
import io.qt.core.QTimer;
import io.qt.core.QVersionNumber;
import io.qt.core.Qt;
import io.qt.internal.TestUtility;

public class TestQThreadAdoption extends ApplicationInitializer{

	/** MinGW x64 with Qt 6.12 or later: adopted QThreads of ended std::threads are not finished (Qt 6.8 passes). */
	private static boolean isMinGWx64AdoptedThreadLeak() {
		return "windows-mingw-x64".equals(TestUtility.osArchName())
				&& QLibraryInfo.version().compareTo(new QVersionNumber(6, 12, 0))>=0;
	}
	
	private static class Stopper extends QObject{
		public final Signal0 stop = new Signal0();
	}
	
	private static void initializeThread(AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership, AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver destroyedReceiver, SignalReceiver finished, boolean isAdopted) {
		QThread currentQThread = QThread.currentThread();
		Thread currentThread = Thread.currentThread();
		qthreads.set(currentQThread);
		jthreads.set(currentThread);
		if(General.internalAccess.isJavaOwnership(currentQThread))
			ownership.set(1);
		else if(General.internalAccess.isCppOwnership(currentQThread))
			ownership.set(2);
		else if(General.internalAccess.isSplitOwnership(currentQThread))
			ownership.set(3);
		currentQThread.destroyed.connect(destroyedReceiver, "receiveSignal()", Qt.ConnectionType.DirectConnection);
		currentQThread.finished.connect(finished, "receiveSignal()", Qt.ConnectionType.DirectConnection);
		currentQThread.javaThread();
		@SuppressWarnings("unused")
		Object cleanable = General.internalAccess.registerCleaner(currentQThread, gcQtThreadObjectsCounter::incrementAndGet);
		cleanable = General.internalAccess.registerCleaner(currentThread, gcJavaThreadObjectsCounter::incrementAndGet);
		cleanable = null;
		running.incrementAndGet();
		currentQThread = null;
		currentThread = null;
	}
	
	@Test
	public void testNativeCreatedNativeStartedQLoopThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		// Runs in its own method: on Android (ART) the interpreter treats all registers of a frame as GC roots,
		// so thread objects referenced in this frame would stay reachable until the test method returns.
		testNativeCreatedNativeStartedQLoopThreadThreadPhase(running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, finishedReceiver, destroyedReceiver, qthreads, jthreads, ownership);
		QEventLoop loop = new QEventLoop();
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object NativeCreatedNativeStartedQLoopThread not GC-removed");
		Assertions.assertTrue(destroyedReceiver.received(), "QWorkerThread has not been deleted");
		Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object NativeCreatedNativeStartedQLoopThread  not GC-removed");
	}
	
	private void testNativeCreatedNativeStartedQLoopThreadThreadPhase(AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver finishedReceiver, SignalReceiver destroyedReceiver, AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership) throws InterruptedException {
		Stopper stopper = new Stopper();
		// QThread 0 is natively started looping Qt thread adopted by Java
		QThread thread;
		QSemaphore semaphore = new QSemaphore();
		{
			thread = ThreadFactory.startQLoopThread();
			Assertions.assertTrue(General.internalAccess.isSplitOwnership(thread), "QThread NativeCreatedNativeStartedQLoopThread has not split ownership");
			thread.setObjectName("thread-NativeCreatedNativeStartedQLoopThread");
			QObject obj = new QObject();
			obj.destroyed.connect(()->{
				initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
				QTimer.singleShot(1, semaphore::release);
			}, Qt.ConnectionType.DirectConnection);
			obj.moveToThread(thread);
			obj.disposeLater();
			stopper.stop.connect(thread::quit, Qt.ConnectionType.DirectConnection);
		}
		
		int i=0;
		semaphore.acquire();
		Assertions.assertEquals(1, running.get());
		Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
		{
			Assertions.assertNotNull(jthreads.get());
			Assertions.assertTrue(runningThreads.contains(jthreads.get()));
			Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
			Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread NativeCreatedNativeStartedQLoopThread is not associated to Qt thread");
			Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread NativeCreatedNativeStartedQLoopThread is not associated to Java thread");
		}
		Assertions.assertEquals(thread, qthreads.get());
		thread = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedNativeStartedQLoopThread is null");
			Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread NativeCreatedNativeStartedQLoopThread has wrong thread-affinity");
			Assertions.assertFalse(qthreads.get().isDisposed(), "QThread NativeCreatedNativeStartedQLoopThread is disposed");
			Assertions.assertTrue(qthreads.get().isAlive(), "QThread NativeCreatedNativeStartedQLoopThread not alive");
			Assertions.assertTrue(qthreads.get().isRunning(), "QThread NativeCreatedNativeStartedQLoopThread not running");
			Assertions.assertFalse(qthreads.get().isFinished(), "QThread NativeCreatedNativeStartedQLoopThread is finished");
			Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
			Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread NativeCreatedNativeStartedQLoopThread has Cpp ownership");
			Assertions.assertEquals(3, ownership.get(), "running QThread NativeCreatedNativeStartedQLoopThread has not split ownership");
		}
		stopper.stop.emit();
		stopper.stop.disconnect();
		finishedReceiver.waitForReleased(2000);
		
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		{
			try {
				if(qthreads.get().isRunning()) {
					i = 0;
					while(i<20 && qthreads.get().isRunning()) {
						Thread.yield();
						Thread.sleep(150);
						runGC();
						++i;
					}
				}
			}catch(Throwable t){}
		}
		runningThreads = Thread.getAllStackTraces().keySet();
		{
			try {
				if("windows-mingw-x64".equals(TestUtility.osArchName()))
					Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread NativeCreatedNativeStartedQLoopThread state==RUNNABLE");
				else
					Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread NativeCreatedNativeStartedQLoopThread state");
			} catch (AssertionError e) {
				StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
				if(stackTraces!=null) {
					AssertionError error = new AssertionError("Thread stack");
					error.setStackTrace(stackTraces);
					e.addSuppressed(error);
					throw e;
				}else {
					runningThreads = Thread.getAllStackTraces().keySet();
				}
			}
			Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQLoopThread is still running");
			if(!qthreads.get().isDisposed()) {
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQLoopThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread NativeCreatedNativeStartedQLoopThread is not associated to Java thread");
			}else {
				Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQLoopThread is still associated to Qt thread");
			}
			jthreads.set(null);
		}
		runningThreads = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedNativeStartedQLoopThread is null");
			Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread NativeCreatedNativeStartedQLoopThread still alive");
			Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread NativeCreatedNativeStartedQLoopThread still running");
			Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread NativeCreatedNativeStartedQLoopThread not finished");
			switch(ownership.get()) {
			case 1:
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQLoopThread not Java ownership");
				break;
			case 2:
				Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQLoopThread not Cpp ownership");
				break;
			case 3:
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQLoopThread not split ownership");
				break;
			}
			qthreads.set(null);
		}
	}
	
	@Test
	public void testNativeCreatedNativeStartedQWorkerThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicReference<Throwable> throwable = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		Stopper stopper = new Stopper();
		try {
			// QThread 1 is natively started Qt thread adopted by Java
			QSemaphore semaphore = new QSemaphore();
			QThread thread;
			{
				thread = ThreadFactory.startQWorkerThread(()->{
					try {
						initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
						QEventLoop loop = new QEventLoop();
						QTimer.singleShot(1, semaphore::release);
						stopper.stop.connect(loop::quit, Qt.ConnectionType.DirectConnection);
						loop.exec();
						loop.dispose();
					}catch(Throwable t) {
						throwable.set(t);
					}					
				});
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(thread), "QThread NativeCreatedNativeStartedQWorkerThread has not split ownership");
				thread.setObjectName("thread-NativeCreatedNativeStartedQWorkerThread");
			}
			
			int i=0;
			semaphore.acquire();
			Assertions.assertEquals(1, running.get());
			Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
			{
				Assertions.assertNotNull(jthreads.get());
				Assertions.assertTrue(runningThreads.contains(jthreads.get()));
				Assertions.assertNull(throwable.get());
				throwable.set(null);
				Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread NativeCreatedNativeStartedQWorkerThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread NativeCreatedNativeStartedQWorkerThread is not associated to Java thread");
			}
			Assertions.assertEquals(thread, qthreads.get());
			thread = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedNativeStartedQWorkerThread is null");
				Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread NativeCreatedNativeStartedQWorkerThread has wrong thread-affinity");
				Assertions.assertFalse(qthreads.get().isDisposed(), "QThread NativeCreatedNativeStartedQWorkerThread is disposed");
				Assertions.assertTrue(qthreads.get().isAlive(), "QThread NativeCreatedNativeStartedQWorkerThread not alive");
				Assertions.assertTrue(qthreads.get().isRunning(), "QThread NativeCreatedNativeStartedQWorkerThread not running");
				Assertions.assertFalse(qthreads.get().isFinished(), "QThread NativeCreatedNativeStartedQWorkerThread is finished");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
				Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread NativeCreatedNativeStartedQWorkerThread has Cpp ownership");
				Assertions.assertEquals(3, ownership.get(), "running QThread NativeCreatedNativeStartedQWorkerThread has not split ownership");
			}
			stopper.stop.emit();
			stopper.stop.disconnect();
			finishedReceiver.waitForReleased(2000);
			
			i = 0;
			while(i<20) {
				Thread.yield();
				Thread.sleep(150);
				runGC();
				++i;
			}
			{
				try {
					if(qthreads.get().isRunning()) {
						i = 0;
						while(i<20 && qthreads.get().isRunning()) {
							Thread.yield();
							Thread.sleep(150);
							runGC();
							++i;
						}
					}
				}catch(Throwable t){}
			}
			runningThreads = Thread.getAllStackTraces().keySet();
			{
				try {
					if("windows-mingw-x64".equals(TestUtility.osArchName()))
						Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread NativeCreatedNativeStartedQWorkerThread state==RUNNABLE");
					else
						Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread NativeCreatedNativeStartedQWorkerThread state");
				} catch (AssertionError e) {
					StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
					if(stackTraces!=null) {
						AssertionError error = new AssertionError("Thread stack");
						error.setStackTrace(stackTraces);
						e.addSuppressed(error);
						throw e;
					}else {
						runningThreads = Thread.getAllStackTraces().keySet();
					}
				}
				Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQWorkerThread is still running");
				if(!qthreads.get().isDisposed()) {
					Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQWorkerThread is not associated to Qt thread");
					Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread NativeCreatedNativeStartedQWorkerThread is not associated to Java thread");
				}else {
					Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedNativeStartedQWorkerThread is still associated to Qt thread");
				}
				jthreads.set(null);
			}
			runningThreads = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedNativeStartedQWorkerThread is null");
				Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread still alive");
				Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread still running");
				Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread not finished");
				switch(ownership.get()) {
				case 1:
					Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread not Java ownership");
					break;
				case 2:
					Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread not Cpp ownership");
					break;
				case 3:
					Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread NativeCreatedNativeStartedQWorkerThread not split ownership");
					break;
				}
				qthreads.set(null);
			}
			QEventLoop loop = new QEventLoop();
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object NativeCreatedNativeStartedQWorkerThread not GC-removed");
			Assertions.assertTrue(destroyedReceiver.received(), "NativeCreatedNativeStartedQWorkerThread has not been deleted");
			Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object NativeCreatedNativeStartedQWorkerThread  not GC-removed");
		}catch(Error | RuntimeException e) {
			Throwable t = throwable.get();
			if(t!=null) {
				e.addSuppressed(t);
			}
			throw e;
		}
	}
	
	@Test
	public void testStdWorkerThread() throws InterruptedException {
		// MinGW x64 (not llvm-mingw) with Qt 6.12 (Qt 6.8 passes): Qt does not finish the QThread adopted for a native thread when the thread ends
		// ("post-mortem QThread still alive"), the thread_local cleanup of QtCore is not run for it
		Assumptions.assumeFalse(isMinGWx64AdoptedThreadLeak(), "Qt 6.12 does not finish adopted QThreads of ended native threads on MinGW");
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicReference<Throwable> throwable = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		Stopper stopper = new Stopper();
		try {
			// QThread 2 is natively started C++ thread adopted by Qt and by Java
			QThread thread;
			QSemaphore semaphore = new QSemaphore();
			{
				thread = ThreadFactory.startNativeWorkerThread(()->{
					try {
						initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, true);
						QEventLoop loop = new QEventLoop();
						QTimer.singleShot(1, semaphore::release);
						stopper.stop.connect(loop::quit, Qt.ConnectionType.DirectConnection);
						loop.exec();
						loop.dispose();
					}catch(Throwable t) {
						throwable.set(t);
					}
				});
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(thread), "QThread StdWorkerThread has not split ownership");
				thread.setObjectName("thread-StdWorkerThread");
			}
			
			int i=0;
			semaphore.acquire();
			Assertions.assertEquals(1, running.get());
			Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
			Assertions.assertEquals(thread, qthreads.get());
			{
				Assertions.assertNotNull(jthreads.get());
				Assertions.assertTrue(runningThreads.contains(jthreads.get()));
				Assertions.assertNull(throwable.get());
				throwable.set(null);
				Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread StdWorkerThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread StdWorkerThread is not associated to Java thread");
			}
			thread = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread StdWorkerThread is null");
				Assertions.assertEquals(qthreads.get(), qthreads.get().thread(), "QThread StdWorkerThread has wrong thread-affinity");
				Assertions.assertFalse(qthreads.get().isDisposed(), "QThread StdWorkerThread is disposed");
				Assertions.assertTrue(qthreads.get().isAlive(), "QThread StdWorkerThread not alive");
				Assertions.assertTrue(qthreads.get().isRunning(), "QThread StdWorkerThread not running");
				Assertions.assertFalse(qthreads.get().isFinished(), "QThread StdWorkerThread is finished");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
				Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread StdWorkerThread has Cpp ownership");
				Assertions.assertEquals(3, ownership.get(), "running QThread StdWorkerThread has not split ownership");
			}
			stopper.stop.emit();
			stopper.stop.disconnect();
			finishedReceiver.waitForReleased(2000);
			
			i = 0;
			while(i<20) {
				Thread.yield();
				Thread.sleep(150);
				runGC();
				++i;
			}
			{
				try {
					if(qthreads.get().isRunning()) {
						i = 0;
						while(i<20 && qthreads.get().isRunning()) {
							Thread.yield();
							Thread.sleep(150);
							runGC();
							++i;
						}
					}
				}catch(Throwable t){}
			}
			runningThreads = Thread.getAllStackTraces().keySet();
			i = 0;
			while(i<20) {
				Thread.yield();
				Thread.sleep(150);
				runGC();
				++i;
			}
			{
				try {
					if("windows-mingw-x64".equals(TestUtility.osArchName()))
						Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread StdWorkerThread state==RUNNABLE");
					else
						Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread StdWorkerThread state");
				} catch (AssertionError e) {
					StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
					if(stackTraces!=null) {
						AssertionError error = new AssertionError("Thread stack");
						error.setStackTrace(stackTraces);
						e.addSuppressed(error);
						throw e;
					}else {
						runningThreads = Thread.getAllStackTraces().keySet();
					}
				}
				Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread StdWorkerThread is still running");
				if(!qthreads.get().isDisposed()) {
					Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread StdWorkerThread is not associated to Qt thread");
					Assertions.assertTrue(jthreads.get()==qthreads.get().javaThread() || qthreads.get().javaThread()==null, "post-mortem Qt thread StdWorkerThread is not associated to Java thread");
				}else {
					Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread StdWorkerThread is still associated to Qt thread");
				}
				jthreads.set(null);
			}
			runningThreads = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread StdWorkerThread is null");
				try {
					// threads2 and thread3 might already be deleted or
					// are deleted in parallel to this test
					Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread StdWorkerThread still alive");
					Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread StdWorkerThread still running");
					Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread StdWorkerThread not finished");
					switch(ownership.get()) {
					case 1:
						Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread StdWorkerThread not Java ownership");
						break;
					case 2:
						Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread StdWorkerThread not Cpp ownership");
						break;
					case 3:
						Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread StdWorkerThread not split ownership");
						break;
					}
				}catch(QNoNativeResourcesException e){
				}
				qthreads.set(null);
			}
			QEventLoop loop = new QEventLoop();
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object StdWorkerThread not GC-removed");
			Assertions.assertTrue(destroyedReceiver.received(), "StdWorkerThread has not been deleted natively");
			Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object StdWorkerThread  not GC-removed");
		}catch(Error | RuntimeException e) {
			Throwable t = throwable.get();
			if(t!=null) {
				e.addSuppressed(t);
			}
			throw e;
		}
	}
	
	@Test
	public void testStdLoopThread() throws InterruptedException {
		// MinGW x64: see testStdWorkerThread
		Assumptions.assumeFalse(isMinGWx64AdoptedThreadLeak(), "Qt 6.12 does not finish adopted QThreads of ended native threads on MinGW");
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		// Runs in its own method: on Android (ART) the interpreter treats all registers of a frame as GC roots,
		// so thread objects referenced in this frame would stay reachable until the test method returns.
		testStdLoopThreadThreadPhase(running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, finishedReceiver, destroyedReceiver, qthreads, jthreads, ownership);
		QEventLoop loop = new QEventLoop();
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object StdLoopThread not GC-removed");
		Assertions.assertTrue(destroyedReceiver.received(), "StdLoopThread has not been deleted natively");
		Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object StdLoopThread  not GC-removed");
	}
	
	private void testStdLoopThreadThreadPhase(AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver finishedReceiver, SignalReceiver destroyedReceiver, AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership) throws InterruptedException {
		Stopper stopper = new Stopper();
		// QThread 2 is natively started C++ thread adopted by Qt and by Java
		QThread thread;
		QSemaphore semaphore = new QSemaphore();
		{
			thread = ThreadFactory.startNativeLoopThread();
			Assertions.assertTrue(General.internalAccess.isSplitOwnership(thread), "QThread StdLoopThread has not split ownership");
			thread.setObjectName("thread-StdLoopThread");
			QObject obj = new QObject();
			obj.destroyed.connect(()->{
				initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
				QTimer.singleShot(1, semaphore::release);
			}, Qt.ConnectionType.DirectConnection);
			obj.moveToThread(thread);
			obj.disposeLater();
			stopper.stop.connect(thread::quit, Qt.ConnectionType.DirectConnection);
		}
		
		int i=0;
		semaphore.acquire();
		Assertions.assertEquals(1, running.get());
		Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
		{
			Assertions.assertNotNull(jthreads.get());
			Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread StdLoopThread is not associated to Qt thread");
		}
		Assertions.assertEquals(thread, qthreads.get());
		thread = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread StdLoopThread is null");
			Assertions.assertEquals(qthreads.get(), qthreads.get().thread(), "QThread StdLoopThread has wrong thread-affinity");
			Assertions.assertFalse(qthreads.get().isDisposed(), "QThread StdLoopThread is disposed");
			Assertions.assertTrue(qthreads.get().isAlive(), "QThread StdLoopThread not alive");
			Assertions.assertTrue(qthreads.get().isRunning(), "QThread StdLoopThread not running");
			Assertions.assertFalse(qthreads.get().isFinished(), "QThread StdLoopThread is finished");
			Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread StdLoopThread has Cpp ownership");
			Assertions.assertEquals(3, ownership.get(), "running QThread StdLoopThread has not split ownership");
		}
		stopper.stop.emit();
		stopper.stop.disconnect();
		finishedReceiver.waitForReleased(2000);
		
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		{
			try {
				if(qthreads.get().isRunning()) {
					i = 0;
					while(i<20 && qthreads.get().isRunning()) {
						Thread.yield();
						Thread.sleep(150);
						runGC();
						++i;
					}
				}
			}catch(Throwable t){}
		}
		runningThreads = Thread.getAllStackTraces().keySet();
		{
			try {
				if("windows-mingw-x64".equals(TestUtility.osArchName()))
					Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread StdLoopThread state==RUNNABLE");
				else
					Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread StdLoopThread state");
			} catch (AssertionError e) {
				StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
				if(stackTraces!=null) {
					AssertionError error = new AssertionError("Thread stack");
					error.setStackTrace(stackTraces);
					e.addSuppressed(error);
					throw e;
				}else {
					runningThreads = Thread.getAllStackTraces().keySet();
				}
			}
			Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread StdLoopThread is still running");
			if(!qthreads.get().isDisposed()) {
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread StdLoopThread is not associated to Qt thread");
				Assertions.assertTrue(jthreads.get()==qthreads.get().javaThread() || qthreads.get().javaThread()==null, "post-mortem Qt thread StdLoopThread is not associated to Java thread");
			}else {
				Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread StdLoopThread is still associated to Qt thread");
			}
			jthreads.set(null);
		}
		runningThreads = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread StdLoopThread is null");
			try {
				// threads2 and thread3 might already be deleted or
				// are deleted in parallel to this test
				Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread StdLoopThread still alive");
				Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread StdLoopThread still running");
				Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread StdLoopThread not finished");
				switch(ownership.get()) {
				case 1:
					Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread StdLoopThread not Java ownership");
					break;
				case 2:
					Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread StdLoopThread not Cpp ownership");
					break;
				case 3:
					Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread StdLoopThread not split ownership");
					break;
				}
			}catch(QNoNativeResourcesException e){
			}
			qthreads.set(null);
		}
	}
	
	@Test
	public void testJavaThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		// Runs in its own method: on Android (ART) the interpreter treats all registers of a frame as GC roots,
		// so thread objects referenced in this frame would stay reachable until the test method returns.
		testJavaThreadThreadPhase(running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, finishedReceiver, destroyedReceiver, qthreads, jthreads, ownership);
		QEventLoop loop = new QEventLoop();
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object JavaThread not GC-removed");
		Assertions.assertTrue(destroyedReceiver.received(), "JavaThread has not been deleted natively");
		Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object JavaThread  not GC-removed");
	}
	
	private void testJavaThreadThreadPhase(AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver finishedReceiver, SignalReceiver destroyedReceiver, AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership) throws InterruptedException {
		Stopper stopper = new Stopper();
		// QThread 3 is Java thread adopted by Qt
		Thread thread;
		QSemaphore semaphore = new QSemaphore();
		{
			thread = new Thread(()->{
				initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
				QEventLoop loop = new QEventLoop();
				QTimer.singleShot(1, semaphore::release);
				stopper.stop.connect(loop::quit, Qt.ConnectionType.DirectConnection);
				loop.exec();
				loop.dispose();
			});
			thread.setName("thread-JavaThread");
			thread.start();
		}
		
		int i=0;
		semaphore.acquire();
		Assertions.assertEquals(1, running.get());
		Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
		Assertions.assertNotNull(jthreads.get());
		Assertions.assertTrue(runningThreads.contains(jthreads.get()));
		Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
		Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread JavaThread is not associated to Qt thread");
		Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread JavaThread is not associated to Java thread");
		Assertions.assertEquals(thread, jthreads.get());
		thread = null;
		Assertions.assertNotNull(qthreads.get(), "QThread JavaThread is null");
		Assertions.assertEquals(qthreads.get(), qthreads.get().thread(), "QThread JavaThread has wrong thread-affinity");
		Assertions.assertFalse(qthreads.get().isDisposed(), "QThread JavaThread is disposed");
		Assertions.assertTrue(qthreads.get().isAlive(), "QThread JavaThread not alive");
		Assertions.assertTrue(qthreads.get().isRunning(), "QThread JavaThread not running");
		Assertions.assertFalse(qthreads.get().isFinished(), "QThread JavaThread is finished");
		Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
		Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread JavaThread has Cpp ownership");
		Assertions.assertEquals(3, ownership.get(), "running QThread JavaThread has not split ownership");
		
		stopper.stop.emit();
		stopper.stop.disconnect();
		finishedReceiver.waitForReleased(2000);
		
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		try {
			if(qthreads.get().isRunning()) {
				i = 0;
				while(i<20 && qthreads.get().isRunning()) {
					Thread.yield();
					Thread.sleep(150);
					runGC();
					++i;
				}
			}
		}catch(Throwable t){}
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		runningThreads = Thread.getAllStackTraces().keySet();
		{
			try {
				if("windows-mingw-x64".equals(TestUtility.osArchName()))
					Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread JavaThread state==RUNNABLE");
				else
					Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread JavaThread state");
			} catch (AssertionError e) {
				StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
				if(stackTraces!=null) {
					AssertionError error = new AssertionError("Thread stack");
					error.setStackTrace(stackTraces);
					e.addSuppressed(error);
					throw e;
				}else {
					runningThreads = Thread.getAllStackTraces().keySet();
				}
			}
			Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread JavaThread is still running");
			QThread reverse = QThread.thread(jthreads.get());
			if(reverse!=null) {
				Assertions.assertSame(qthreads.get(),reverse, "post-mortem Java thread JavaThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread JavaThread is not associated to Java thread");
			}
			jthreads.set(null);
		}
		runningThreads = null;
		Assertions.assertNotNull(qthreads.get(), "QThread JavaThread is null");
		try {
			// threads2 and thread3 might already be deleted or
			// are deleted in parallel to this test
			Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread JavaThread still alive");
			Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread JavaThread still running");
			Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread JavaThread not finished");
			switch(ownership.get()) {
			case 1:
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread JavaThread not Java ownership");
				break;
			case 2:
				Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread JavaThread not Cpp ownership");
				break;
			case 3:
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread JavaThread not split ownership");
				break;
			}
		}catch(QNoNativeResourcesException e){
		}
		qthreads.set(null);
	}
	
	@Test
	public void testJavaCreatedJavaStartedQWorkerThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicReference<Throwable> throwable = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		Stopper stopper = new Stopper();
		try {
			// QThread 4 is Java-started Qt thread adopted by Java
			QSemaphore semaphore = new QSemaphore();
			QThread thread;
			{
				thread = QThread.create(()->{
					try {
						initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
						QEventLoop loop = new QEventLoop();
						stopper.stop.connect(loop::quit, Qt.ConnectionType.DirectConnection);
						QTimer.singleShot(1, semaphore::release);
						loop.exec();
						loop.dispose();
					}catch(Throwable t) {
						throwable.set(t);
					}
				});
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread JavaCreatedJavaStartedQWorkerThread has not java ownership");
				thread.setName("thread-JavaCreatedJavaStartedQWorkerThread");
				thread.start();
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread JavaCreatedJavaStartedQWorkerThread has not java ownership");
			}
			int i=0;
			semaphore.acquire();
			Assertions.assertEquals(1, running.get());
			Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
			Assertions.assertNotNull(jthreads.get());
			Assertions.assertTrue(runningThreads.contains(jthreads.get()));
			Assertions.assertNull(throwable.get());
			throwable.set(null);
			Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
			Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread JavaCreatedJavaStartedQWorkerThread is not associated to Qt thread");
			Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread JavaCreatedJavaStartedQWorkerThread is not associated to Java thread");
			Assertions.assertEquals(thread, qthreads.get());
			thread = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread JavaCreatedJavaStartedQWorkerThread is null");
				Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread JavaCreatedJavaStartedQWorkerThread has wrong thread-affinity");
				Assertions.assertFalse(qthreads.get().isDisposed(), "QThread JavaCreatedJavaStartedQWorkerThread is disposed");
				Assertions.assertTrue(qthreads.get().isAlive(), "QThread JavaCreatedJavaStartedQWorkerThread not alive");
				Assertions.assertTrue(qthreads.get().isRunning(), "QThread JavaCreatedJavaStartedQWorkerThread not running");
				Assertions.assertFalse(qthreads.get().isFinished(), "QThread JavaCreatedJavaStartedQWorkerThread is finished");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
				Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread JavaCreatedJavaStartedQWorkerThread has Cpp ownership");
				Assertions.assertEquals(1, ownership.get(), "running QThread JavaCreatedJavaStartedQWorkerThread has not Java ownership");
			}
			
			stopper.stop.emit();
			stopper.stop.disconnect();
			finishedReceiver.waitForReleased(2000);
			
			i = 0;
			while(i<20) {
				Thread.yield();
				Thread.sleep(150);
				runGC();
				++i;
			}
			{
				try {
					if(qthreads.get().isRunning()) {
						i = 0;
						while(i<20 && qthreads.get().isRunning()) {
							Thread.yield();
							Thread.sleep(150);
							runGC();
							++i;
						}
					}
				}catch(Throwable t){}
			}
			runningThreads = Thread.getAllStackTraces().keySet();
			{
				try {
					if("windows-mingw-x64".equals(TestUtility.osArchName()))
						Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread JavaCreatedJavaStartedQWorkerThread state==RUNNABLE");
					else
						Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread JavaCreatedJavaStartedQWorkerThread state");
				} catch (AssertionError e) {
					StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
					if(stackTraces!=null) {
						AssertionError error = new AssertionError("Thread stack");
						error.setStackTrace(stackTraces);
						e.addSuppressed(error);
						e.printStackTrace();
						throw e;
					}else {
						runningThreads = Thread.getAllStackTraces().keySet();
					}
				}
				Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQWorkerThread is still running");
				if(!qthreads.get().isDisposed()) {
					Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQWorkerThread is not associated to Qt thread");
					Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread JavaCreatedJavaStartedQWorkerThread is not associated to Java thread");
				}else {
					Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQWorkerThread is still associated to Qt thread");
				}
				jthreads.set(null);
			}
			runningThreads = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread JavaCreatedJavaStartedQWorkerThread is null");
				Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread still alive");
				Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread still running");
				Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread not finished");
				switch(ownership.get()) {
				case 1:
					Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread not Java ownership");
					break;
				case 2:
					Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread not Cpp ownership");
					break;
				case 3:
					Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQWorkerThread not split ownership");
					break;
				}
				qthreads.set(null);
			}
			QEventLoop loop = new QEventLoop();
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object JavaCreatedJavaStartedQWorkerThread not GC-removed");
			Assertions.assertTrue(destroyedReceiver.received(), "JavaCreatedJavaStartedQWorkerThread has not been deleted natively");
			Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object JavaCreatedJavaStartedQWorkerThread  not GC-removed");
		}catch(Error | RuntimeException e) {
			Throwable t = throwable.get();
			if(t!=null) {
				e.addSuppressed(t);
			}
			throw e;
		}
	}
	
	@Test
	public void testJavaCreatedJavaStartedQLoopThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		// Runs in its own method: on Android (ART) the interpreter treats all registers of a frame as GC roots,
		// so thread objects referenced in this frame would stay reachable until the test method returns.
		testJavaCreatedJavaStartedQLoopThreadThreadPhase(running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, finishedReceiver, destroyedReceiver, qthreads, jthreads, ownership);
		QEventLoop loop = new QEventLoop();
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object JavaCreatedJavaStartedQLoopThread not GC-removed");
		Assertions.assertTrue(destroyedReceiver.received(), "JavaCreatedJavaStartedQLoopThread has not been deleted natively");
		Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object JavaCreatedJavaStartedQLoopThread  not GC-removed");
	}
	
	private void testJavaCreatedJavaStartedQLoopThreadThreadPhase(AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver finishedReceiver, SignalReceiver destroyedReceiver, AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership) throws InterruptedException {
		Stopper stopper = new Stopper();
		// QThread 5 is Java-started looping Qt thread adopted by Java
		QThread thread;
		QSemaphore semaphore = new QSemaphore();
		{
			thread = new QThread();
			thread.setObjectName("thread-JavaCreatedJavaStartedQLoopThread");
			{
				QObject obj = new QObject();
				obj.destroyed.connect(()->{
					initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
					QTimer.singleShot(1, semaphore::release);
				});
				obj.moveToThread(thread);
				obj.disposeLater();
			}
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread JavaCreatedJavaStartedQLoopThread has not java ownership");
			thread.start();
			stopper.stop.connect(thread::quit, Qt.ConnectionType.DirectConnection);
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread JavaCreatedJavaStartedQLoopThread has not java ownership");
		}
		int i=0;
		semaphore.acquire();
		Assertions.assertEquals(1, running.get());
		Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
		Assertions.assertNotNull(jthreads.get());
		Assertions.assertTrue(runningThreads.contains(jthreads.get()));
		Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
		Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread JavaCreatedJavaStartedQLoopThread is not associated to Qt thread");
		Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread JavaCreatedJavaStartedQLoopThread is not associated to Java thread");
		Assertions.assertEquals(thread, qthreads.get());
		thread = null;
		Assertions.assertNotNull(qthreads.get(), "QThread JavaCreatedJavaStartedQLoopThread is null");
		Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread JavaCreatedJavaStartedQLoopThread has wrong thread-affinity");
		Assertions.assertFalse(qthreads.get().isDisposed(), "QThread JavaCreatedJavaStartedQLoopThread is disposed");
		Assertions.assertTrue(qthreads.get().isAlive(), "QThread JavaCreatedJavaStartedQLoopThread not alive");
		Assertions.assertTrue(qthreads.get().isRunning(), "QThread JavaCreatedJavaStartedQLoopThread not running");
		Assertions.assertFalse(qthreads.get().isFinished(), "QThread JavaCreatedJavaStartedQLoopThread is finished");
		Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
		Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread JavaCreatedJavaStartedQLoopThread has Cpp ownership");
		Assertions.assertEquals(1, ownership.get(), "running QThread JavaCreatedJavaStartedQLoopThread has not Java ownership");

		stopper.stop.emit();
		stopper.stop.disconnect();
		finishedReceiver.waitForReleased(2000);
		
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		{
			try {
				if(qthreads.get().isRunning()) {
					i = 0;
					while(i<20 && qthreads.get().isRunning()) {
						Thread.yield();
						Thread.sleep(150);
						runGC();
						++i;
					}
				}
			}catch(Throwable t){}
		}
		runningThreads = Thread.getAllStackTraces().keySet();
		{
			try {
				if("windows-mingw-x64".equals(TestUtility.osArchName()))
					Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread JavaCreatedJavaStartedQLoopThread state==RUNNABLE");
				else
					Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread JavaCreatedJavaStartedQLoopThread state");
			} catch (AssertionError e) {
				StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
				if(stackTraces!=null) {
					AssertionError error = new AssertionError("Thread stack");
					error.setStackTrace(stackTraces);
					e.addSuppressed(error);
					throw e;
				}else {
					runningThreads = Thread.getAllStackTraces().keySet();
				}
			}
			Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQLoopThread is still running");
			if(!qthreads.get().isDisposed()) {
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQLoopThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread JavaCreatedJavaStartedQLoopThread is not associated to Java thread");
			}else {
				Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread JavaCreatedJavaStartedQLoopThread is still associated to Qt thread");
			}
			jthreads.set(null);
		}
		runningThreads = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread JavaCreatedJavaStartedQLoopThread is null");
			Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread JavaCreatedJavaStartedQLoopThread still alive");
			Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread JavaCreatedJavaStartedQLoopThread still running");
			Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread JavaCreatedJavaStartedQLoopThread not finished");
			switch(ownership.get()) {
			case 1:
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQLoopThread not Java ownership");
				break;
			case 2:
				Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQLoopThread not Cpp ownership");
				break;
			case 3:
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread JavaCreatedJavaStartedQLoopThread not split ownership");
				break;
			}
			qthreads.set(null);
		}
	}
	
	@Test
	public void testNativeCreatedJavaStartedQLoopThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		// Runs in its own method: on Android (ART) the interpreter treats all registers of a frame as GC roots,
		// so thread objects referenced in this frame would stay reachable until the test method returns.
		testNativeCreatedJavaStartedQLoopThreadThreadPhase(running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, finishedReceiver, destroyedReceiver, qthreads, jthreads, ownership);
		QEventLoop loop = new QEventLoop();
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		{
			QTimer timer = new QTimer();
			long t1 = System.currentTimeMillis();
			timer.timeout.connect(()->{
				Thread.yield();
				Thread.sleep(250);
				runGC();
				QCoreApplication.processEvents();
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
				if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
					loop.quit();
				}
			});
			timer.setInterval(300);
			timer.start();
			loop.exec();
			timer.dispose();
		}
		Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object NativeCreatedJavaStartedQLoopThread not GC-removed");
		Assertions.assertTrue(destroyedReceiver.received(), "NativeCreatedJavaStartedQLoopThread has not been deleted natively");
		Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object NativeCreatedJavaStartedQLoopThread  not GC-removed");
	}
	
	private void testNativeCreatedJavaStartedQLoopThreadThreadPhase(AtomicInteger running, AtomicInteger gcQtThreadObjectsCounter, AtomicInteger gcJavaThreadObjectsCounter, SignalReceiver finishedReceiver, SignalReceiver destroyedReceiver, AtomicReference<QThread> qthreads, AtomicReference<Thread> jthreads, AtomicInteger ownership) throws InterruptedException {
		Stopper stopper = new Stopper();
		// QThread 6 is natively created looping Qt thread adopted by Java
		QThread thread;
		QSemaphore semaphore = new QSemaphore();
		{
			thread = ThreadFactory.createQLoopThread();
			thread.setObjectName("thread-NativeCreatedJavaStartedQLoopThread");
			{
				QObject obj = new QObject();
				obj.destroyed.connect(()->{
					QTimer.singleShot(1, semaphore::release);
					initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
				});
				obj.moveToThread(thread);
				obj.disposeLater();
			}
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread NativeCreatedJavaStartedQLoopThread has not java ownership");
			thread.start();
			stopper.stop.connect(thread::quit, Qt.ConnectionType.DirectConnection);
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread NativeCreatedJavaStartedQLoopThread has not java ownership");
		}
		int i=0;
		semaphore.acquire();
		Assertions.assertEquals(1, running.get());
		Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
		{
			Assertions.assertNotNull(jthreads.get());
			Assertions.assertTrue(runningThreads.contains(jthreads.get()));
			Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
			Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread NativeCreatedJavaStartedQLoopThread is not associated to Qt thread");
			Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread NativeCreatedJavaStartedQLoopThread is not associated to Java thread");
		}
		Assertions.assertEquals(thread, qthreads.get());
		thread = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedJavaStartedQLoopThread is null");
			Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread NativeCreatedJavaStartedQLoopThread has wrong thread-affinity");
			Assertions.assertFalse(qthreads.get().isDisposed(), "QThread NativeCreatedJavaStartedQLoopThread is disposed");
			Assertions.assertTrue(qthreads.get().isAlive(), "QThread NativeCreatedJavaStartedQLoopThread not alive");
			Assertions.assertTrue(qthreads.get().isRunning(), "QThread NativeCreatedJavaStartedQLoopThread not running");
			Assertions.assertFalse(qthreads.get().isFinished(), "QThread NativeCreatedJavaStartedQLoopThread is finished");
			Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
			Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread NativeCreatedJavaStartedQLoopThread has Cpp ownership");
			Assertions.assertEquals(1, ownership.get(), "running QThread NativeCreatedJavaStartedQLoopThread has not Java ownership");
		}
		
		stopper.stop.emit();
		stopper.stop.disconnect();
		finishedReceiver.waitForReleased(2000);
		
		i = 0;
		while(i<20) {
			Thread.yield();
			Thread.sleep(150);
			runGC();
			++i;
		}
		{
			try {
				if(qthreads.get().isRunning()) {
					i = 0;
					while(i<20 && qthreads.get().isRunning()) {
						Thread.yield();
						Thread.sleep(150);
						runGC();
						++i;
					}
				}
			}catch(Throwable t){}
		}
		runningThreads = Thread.getAllStackTraces().keySet();
		{
			try {
				if("windows-mingw-x64".equals(TestUtility.osArchName()))
					Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread NativeCreatedJavaStartedQLoopThread state==RUNNABLE");
				else
					Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread NativeCreatedJavaStartedQLoopThread state");
			} catch (AssertionError e) {
				StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
				if(stackTraces!=null) {
					AssertionError error = new AssertionError("Thread stack");
					error.setStackTrace(stackTraces);
					e.addSuppressed(error);
					throw e;
				}else {
					runningThreads = Thread.getAllStackTraces().keySet();
				}
			}
			Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQLoopThread is still running");
			if(!qthreads.get().isDisposed()) {
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQLoopThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread NativeCreatedJavaStartedQLoopThread is not associated to Java thread");
			}else {
				Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQLoopThread is still associated to Qt thread");
			}
			jthreads.set(null);
		}
		runningThreads = null;
		{
			Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedJavaStartedQLoopThread is null");
			Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread NativeCreatedJavaStartedQLoopThread still alive");
			Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread NativeCreatedJavaStartedQLoopThread still running");
			Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread NativeCreatedJavaStartedQLoopThread not finished");
			switch(ownership.get()) {
			case 1:
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQLoopThread not Java ownership");
				break;
			case 2:
				Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQLoopThread not Cpp ownership");
				break;
			case 3:
				Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQLoopThread not split ownership");
				break;
			}
			qthreads.set(null);
		}
	}
	
	@Test
	public void testNativeCreatedJavaStartedQWorkerThread() throws InterruptedException {
		AtomicInteger running = new AtomicInteger(0);
		AtomicInteger gcQtThreadObjectsCounter = new AtomicInteger(0);
		AtomicInteger gcJavaThreadObjectsCounter = new AtomicInteger(0);
		SignalReceiver finishedReceiver = new SignalReceiver();
		SignalReceiver destroyedReceiver = new SignalReceiver();
		AtomicReference<QThread> qthreads = new AtomicReference<>();
		AtomicReference<Thread> jthreads = new AtomicReference<>();
		AtomicReference<Throwable> throwable = new AtomicReference<>();
		AtomicInteger ownership = new AtomicInteger();
		Stopper stopper = new Stopper();
		try {
			// QThread 7 is natively created Qt thread adopted by Java
			QSemaphore semaphore = new QSemaphore();
			QThread thread;
			{
				thread = ThreadFactory.createQWorkerThread(()->{
					try {
						initializeThread(qthreads, jthreads, ownership, running, gcQtThreadObjectsCounter, gcJavaThreadObjectsCounter, destroyedReceiver, finishedReceiver, false);
						QEventLoop loop = new QEventLoop();
						QTimer.singleShot(1, semaphore::release);
						stopper.stop.connect(loop::quit, Qt.ConnectionType.DirectConnection);
						loop.exec();
						loop.dispose();
					}catch(Throwable t) {
						throwable.set(t);
					}					
				});
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread NativeCreatedJavaStartedQWorkerThread has not java ownership");
				thread.setObjectName("thread-NativeCreatedJavaStartedQWorkerThread");
				thread.start();
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(thread), "QThread NativeCreatedJavaStartedQWorkerThread has not java ownership");
			}
			int i=0;
			semaphore.acquire();
			Assertions.assertEquals(1, running.get());
			Set<Thread> runningThreads = Thread.getAllStackTraces().keySet();
			{
				Assertions.assertNotNull(jthreads.get());
				Assertions.assertTrue(runningThreads.contains(jthreads.get()));
				Assertions.assertNull(throwable.get());
				throwable.set(null);
				Assertions.assertEquals(Thread.State.RUNNABLE, jthreads.get().getState());
				Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "Java thread NativeCreatedJavaStartedQWorkerThread is not associated to Qt thread");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "Qt thread NativeCreatedJavaStartedQWorkerThread is not associated to Java thread");
			}
			Assertions.assertEquals(thread, qthreads.get());
			thread = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedJavaStartedQWorkerThread is null");
				Assertions.assertEquals(QThread.currentThread(), qthreads.get().thread(), "QThread NativeCreatedJavaStartedQWorkerThread has wrong thread-affinity");
				Assertions.assertFalse(qthreads.get().isDisposed(), "QThread NativeCreatedJavaStartedQWorkerThread is disposed");
				Assertions.assertTrue(qthreads.get().isAlive(), "QThread NativeCreatedJavaStartedQWorkerThread not alive");
				Assertions.assertTrue(qthreads.get().isRunning(), "QThread NativeCreatedJavaStartedQWorkerThread not running");
				Assertions.assertFalse(qthreads.get().isFinished(), "QThread NativeCreatedJavaStartedQWorkerThread is finished");
				Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread());
				Assertions.assertFalse(General.internalAccess.isCppOwnership(qthreads.get()), "QThread NativeCreatedJavaStartedQWorkerThread has Cpp ownership");
				Assertions.assertEquals(1, ownership.get(), "running QThread NativeCreatedJavaStartedQWorkerThread has not Java ownership");
			}
			
			stopper.stop.emit();
			stopper.stop.disconnect();
			finishedReceiver.waitForReleased(2000);
			
			i = 0;
			while(i<20) {
				Thread.yield();
				Thread.sleep(150);
				runGC();
				++i;
			}
			{
				try {
					if(qthreads.get().isRunning()) {
						i = 0;
						while(i<20 && qthreads.get().isRunning()) {
							Thread.yield();
							Thread.sleep(150);
							runGC();
							++i;
						}
					}
				}catch(Throwable t){}
			}
			runningThreads = Thread.getAllStackTraces().keySet();
			{
				try {
					if("windows-mingw-x64".equals(TestUtility.osArchName()))
						Assertions.assertNotSame(Thread.State.RUNNABLE,jthreads.get().getState(), "post-mortem Java thread NativeCreatedJavaStartedQWorkerThread state==RUNNABLE");
					else
						Assertions.assertEquals(Thread.State.TERMINATED, jthreads.get().getState(), "post-mortem Java thread NativeCreatedJavaStartedQWorkerThread state");
				} catch (AssertionError e) {
					StackTraceElement[] stackTraces = Thread.getAllStackTraces().get(jthreads.get());
					if(stackTraces!=null) {
						AssertionError error = new AssertionError("Thread stack");
						error.setStackTrace(stackTraces);
						e.addSuppressed(error);
						throw e;
					}else {
						runningThreads = Thread.getAllStackTraces().keySet();
					}
				}
				Assertions.assertFalse(runningThreads.contains(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQWorkerThread is still running");
				if(!qthreads.get().isDisposed()) {
					Assertions.assertEquals(qthreads.get(), QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQWorkerThread is not associated to Qt thread");
					Assertions.assertEquals(jthreads.get(), qthreads.get().javaThread(), "post-mortem Qt thread NativeCreatedJavaStartedQWorkerThread is not associated to Java thread");
				}else {
					Assertions.assertNull(QThread.thread(jthreads.get()), "post-mortem Java thread NativeCreatedJavaStartedQWorkerThread is still associated to Qt thread");
				}
				jthreads.set(null);
			}
			runningThreads = null;
			{
				Assertions.assertNotNull(qthreads.get(), "QThread NativeCreatedJavaStartedQWorkerThread is null");
				Assertions.assertFalse(qthreads.get().isAlive(), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread still alive");
				Assertions.assertFalse(qthreads.get().isRunning(), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread still running");
				Assertions.assertTrue(qthreads.get().isFinished(), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread not finished");
				switch(ownership.get()) {
				case 1:
					Assertions.assertTrue(General.internalAccess.isJavaOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread not Java ownership");
					break;
				case 2:
					Assertions.assertTrue(General.internalAccess.isCppOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread not Cpp ownership");
					break;
				case 3:
					Assertions.assertTrue(General.internalAccess.isSplitOwnership(qthreads.get()), "post-mortem QThread NativeCreatedJavaStartedQWorkerThread not split ownership");
					break;
				}
				qthreads.set(null);
			}
			QEventLoop loop = new QEventLoop();
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(finishedReceiver.received() || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcQtThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			{
				QTimer timer = new QTimer();
				long t1 = System.currentTimeMillis();
				timer.timeout.connect(()->{
					Thread.yield();
					Thread.sleep(250);
					runGC();
					QCoreApplication.processEvents();
					QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
					if(gcJavaThreadObjectsCounter.get()==1 || System.currentTimeMillis()-t1>15000) {
						loop.quit();
					}
				});
				timer.setInterval(300);
				timer.start();
				loop.exec();
				timer.dispose();
			}
			Assertions.assertEquals(1, gcJavaThreadObjectsCounter.get(), "Java thread object NativeCreatedJavaStartedQWorkerThread not GC-removed");
			Assertions.assertTrue(destroyedReceiver.received(), "NativeCreatedJavaStartedQWorkerThread has not been deleted natively");
			Assertions.assertEquals(1, gcQtThreadObjectsCounter.get(), "QThread object NativeCreatedJavaStartedQWorkerThread  not GC-removed");
		}catch(Error | RuntimeException e) {
			Throwable t = throwable.get();
			if(t!=null) {
				e.addSuppressed(t);
			}
			throw e;
		}			
	}
}
