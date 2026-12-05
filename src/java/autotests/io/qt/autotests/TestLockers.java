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
import org.junit.jupiter.api.Test;

import io.qt.Nullable;
import io.qt.core.*;

public class TestLockers extends ApplicationInitializer {
	
    @Test
    public void testSemaphore() {
    	QSemaphore semaphore = new QSemaphore(1);
    	Assertions.assertEquals(1, semaphore.available());
    	Assertions.assertTrue(semaphore.tryAcquire(1));
    	Assertions.assertEquals(0, semaphore.available());
    	Assertions.assertFalse(semaphore.tryAcquire(1));
    	try(QSemaphoreReleaser releaser = new QSemaphoreReleaser(semaphore, 5)){
    		Assertions.assertEquals(0, semaphore.available());
    		Assertions.assertFalse(semaphore.tryAcquire(1));
    		Assertions.assertEquals(semaphore, releaser.semaphore());
    	}
    	Assertions.assertEquals(5, semaphore.available());
    	Assertions.assertTrue(semaphore.tryAcquire(5));
    	Assertions.assertEquals(0, semaphore.available());
    	Assertions.assertFalse(semaphore.tryAcquire(1));
    }
    
    @Test
    public void testReadWriteLock() {
    	QReadWriteLock rwlock = new QReadWriteLock();
    	if(rwlock.tryLockForRead()) {
    		rwlock.unlock();
    	}else {
    		Assertions.fail("tryLockForRead expected to be true");
    	}
    	try(QReadLocker locker = new QReadLocker(rwlock)){
    		Assertions.assertFalse(rwlock.tryLockForWrite());
    		locker.unlock();
    		if(rwlock.tryLockForWrite()) {
        		rwlock.unlock();
        	}else {
        		Assertions.fail("tryLockForWrite expected to be true");
        	}
    		locker.relock();
    		Assertions.assertFalse(rwlock.tryLockForWrite());
    		Assertions.assertEquals(rwlock, locker.readWriteLock());
    	}
    	try(QWriteLocker locker = new QWriteLocker(rwlock)){
    		Assertions.assertFalse(rwlock.tryLockForRead());
    		locker.unlock();
    		if(rwlock.tryLockForRead()) {
        		rwlock.unlock();
        	}else {
        		Assertions.fail("tryLockForRead expected to be true");
        	}
    		locker.relock();
    		Assertions.assertFalse(rwlock.tryLockForRead());
    		Assertions.assertEquals(rwlock, locker.readWriteLock());
    	}
    	if(rwlock.tryLockForWrite()) {
    		rwlock.unlock();
    	}else {
    		Assertions.fail("tryLockForWrite expected to be true");
    	}
    }
    
	@Test
    public void testMutex() {
    	QMutex mutex = new QMutex();
    	if(mutex.tryLock()) {
    		mutex.unlock();
    	}else {
    		Assertions.fail("tryLock expected to be true");
    	}
    	try(QMutexLocker locker = new QMutexLocker(mutex)){
    		Assertions.assertFalse(mutex.tryLock());
    		locker.unlock();
    		if(mutex.tryLock()) {
    			mutex.unlock();
        	}else {
        		Assertions.fail("tryLock expected to be true");
        	}
    		locker.relock();
    		Assertions.assertFalse(mutex.tryLock());
    		QMutex lockersMutex = locker.mutex();
    		Assertions.assertThrows(ClassCastException.class, () -> {
				@SuppressWarnings("unused")
				QRecursiveMutex lockersRMutex = locker.mutex();
    		});
    		Assertions.assertSame(mutex,lockersMutex);
    	}
    }
    
    @Test
    public void testRecursiveMutex() {
    	QRecursiveMutex mutex = new QRecursiveMutex();
    	if(mutex.tryLock()) {
    		mutex.unlock();
    	}else {
    		Assertions.fail("tryLock expected to be true");
    	}
    	QThread thread = new QThread();
    	QObject context = new QObject();
    	context.moveToThread(thread);
    	thread.start();
    	try(QMutexLocker locker = new QMutexLocker(mutex)){
    		Assertions.assertFalse(QMetaObject.invokeMethod(context, ()->mutex.tryLock(), Qt.ConnectionType.BlockingQueuedConnection));
    		locker.unlock();
    		if(mutex.tryLock()) {
    			mutex.unlock();
        	}else {
        		Assertions.fail("tryLock expected to be true");
        	}
    		locker.relock();
    		Assertions.assertFalse(QMetaObject.invokeMethod(context, ()->mutex.tryLock(), Qt.ConnectionType.BlockingQueuedConnection));
    		Assertions.assertThrows(ClassCastException.class, () -> {
				@SuppressWarnings("unused")
	    		QMutex lockersMutex = locker.mutex();
    		});
    		QRecursiveMutex lockersRMutex = locker.mutex();
    		Assertions.assertSame(mutex,lockersRMutex);
    	}finally {
    		thread.quit();
    	}
    }
    
    @Test
    public void testSignalBlocker() {
    	QObject object = new QObject();
    	String[] strg = new String[1];
    	object.objectNameChanged.connect(n->strg[0]=n, Qt.ConnectionType.DirectConnection);
    	object.setObjectName("Test1");
    	Assertions.assertEquals("Test1", strg[0]);
    	try(QSignalBlocker blocker = new QSignalBlocker(object)){
        	object.setObjectName("Test2");
        	Assertions.assertEquals("Test1", strg[0]);
        	blocker.unblock();
        	object.setObjectName("Test3");
        	Assertions.assertEquals("Test3", strg[0]);
        	blocker.reblock();
        	object.setObjectName("Test4");
        	Assertions.assertEquals("Test3", strg[0]);
    	}
    	object.setObjectName("Test5");
    	Assertions.assertEquals("Test5", strg[0]);
    }
    
    @Test
    public void testEventLoop() {
    	QEventLoop loop = new QEventLoop();
    	QObject obj = new QObject() {
			@Override
			public boolean event(@Nullable QEvent event) {
				try(QEventLoopLocker locker = new QEventLoopLocker(loop)){
		    		//should quit event loop
		    	}
				return super.event(event);
			}
    	};
    	QCoreApplication.postEvent(obj, new QEvent(QEvent.Type.User));
    	boolean[] fail = {false};
    	QTimer.singleShot(2000, loop, ()->{
    		loop.quit();
    		fail[0] = true;
    	});
    	loop.quit();
    	obj.dispose();
    	loop.dispose();
    	Assertions.assertFalse(fail[0], "QEventLoopLocker did not quit event loop");
    }
}
