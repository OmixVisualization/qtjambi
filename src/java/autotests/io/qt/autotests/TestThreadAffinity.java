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
import static org.junit.jupiter.api.Assertions.fail;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.lang.ref.WeakReference;
import java.util.Arrays;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QNoNativeResourcesException;
import io.qt.QThreadAffinityException;
import io.qt.QtArgument;
import io.qt.QtUtilities;
import io.qt.core.QCoreApplication;
import io.qt.core.QEventLoop;
import io.qt.core.QLibraryInfo;
import io.qt.core.QList;
import io.qt.core.QObject;
import io.qt.core.QPoint;
import io.qt.core.QRectF;
import io.qt.core.QThread;
import io.qt.core.QVariantAnimation;
import io.qt.core.QVersionNumber;
import io.qt.core.Qt;
import io.qt.core.Qt.CursorShape;
import io.qt.gui.*;
import io.qt.widgets.*;

public class TestThreadAffinity extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithWidgets();
    	QtUtilities.setThreadAffinityCheckEnabled(true);
    	QtUtilities.setEventThreadAffinityCheckEnabled(true);
	}
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	QtUtilities.setThreadAffinityCheckEnabled(false);
    	QtUtilities.setEventThreadAffinityCheckEnabled(false);
    	ApplicationInitializer.testDispose();
    }
	
	private Throwable throwable;
	
	private static int COUNT = 300;
	
	@Test
    public void testQCursor() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			for (int i = 0; i < COUNT; i++) {
				QCursor cursor = new QCursor(CursorShape.DragCopyCursor);
				QtUtilities.getSignalOnDispose(cursor).connect(counter::incrementAndGet);
			}
		});
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		for (int i = 0; i < 20 && counter.get()!=COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(100);
            }
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test
    public void testQFont() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			for (int i = 0; i < COUNT; i++) {
				QFont font = new QFont("Helvetica", 15, QFont.Weight.Black.value());
				QtUtilities.getSignalOnDispose(font).connect(counter::incrementAndGet);
			}
		});
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		for (int i = 0; i < 20 && counter.get()!=COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(100);
            }
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test
    public void testQStyleOptionButton() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			for (int i = 0; i < COUNT; i++) {
				QStyleOptionButton value = new QStyleOptionButton();
				QtUtilities.getSignalOnDispose(value).connect(counter::incrementAndGet);
			}
		});
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		for (int i = 0; i < 20 && counter.get()!=COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(100);
            }
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test
    public void testQFontInfo() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			for (int i = 0; i < COUNT; i++) {
				QFontInfo font = new QFontInfo(new QFont("Helvetica", 15, QFont.Weight.Black.value()));
				QtUtilities.getSignalOnDispose(font).connect(counter::incrementAndGet);
			}
		});
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		for (int i = 0; i < 20 && counter.get()!=COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(100);
            }
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test
	@Deprecated
    public void testQColormap() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			for (int i = 0; i < COUNT; i++) {
				QColormap value = new QColormap(QColormap.instance());
				QtUtilities.getSignalOnDispose(value).connect(counter::incrementAndGet);
			}
		});
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		for (int i = 0; i < 20 && counter.get()!=COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(getClass()) {
            	Thread.sleep(100);
            }
		}
        Assertions.assertEquals(COUNT, counter.get());
	}
	
	@Test
    public void testQGraphicsItem() {
    	QThread thread = new QThread();
    	thread.start();
    	QGraphicsScene scene = new QGraphicsScene();
    	QGraphicsItem parent = new QGraphicsRectItem();
    	scene.addItem(parent);
    	scene.moveToThread(thread);
		try {
    		QGraphicsObject child = new QGraphicsTextItem();
    		assertThrows(QThreadAffinityException.class, () -> child.setParentItem(parent));
			assertThrows(QThreadAffinityException.class, () -> scene.addItem(child));
			try {
    			new QGraphicsItem.Impl(parent){
					@Override
					public QRectF boundingRect() {
						return null;
					}
					@Override
					public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {}
				};
    			fail("QThreadAffinityException expected to be thrown.");
    		}catch(QThreadAffinityException e) {}
			try {
    			new QGraphicsItem(){
    				{
    					QtUtilities.initializeNativeObject(this, QtArgument.begin(QGraphicsItem.class).add(parent));
    				}
					@Override
					public QRectF boundingRect() {
						return null;
					}
					@Override
					public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {}
				};
    			fail("QThreadAffinityException expected to be thrown.");
    		}catch(QThreadAffinityException e) {}
			assertThrows(QThreadAffinityException.class, () -> new QGraphicsRectItem(parent));
		}finally {
			scene.disposeLater();
    		thread.quit();
		}
	}
	
	@Test
    public void testQObject() {
    	QThread thread = new QThread();
    	thread.start();
		QObject parent = new QObject();
		parent.moveToThread(thread);
    	try {
    		assertThrows(QThreadAffinityException.class, () -> new QObject(parent));
    		QObject child = new QObject();
    		assertThrows(QThreadAffinityException.class, () -> child.setParent(parent));
    		
    		parent.setObjectName("ThreadAffine");
    		
    		assertThrows(QThreadAffinityException.class, () -> parent.setProperty("objectName", ""));
    		assertThrows(QThreadAffinityException.class, () -> parent.setParent(null));
    		assertThrows(QThreadAffinityException.class, () -> {
    			QObject filteredObj = new QObject();
    			filteredObj.installEventFilter(parent);
    		});
    		assertThrows(QThreadAffinityException.class, () -> {
    			QObject filterObj = new QObject();
    			parent.installEventFilter(filterObj);
    		});
    		assertThrows(QThreadAffinityException.class, () -> parent.removeEventFilter(null));
			assertThrows(QThreadAffinityException.class, () -> QtUtilities.threadCheck(parent));
    	}finally {
    		parent.disposeLater();
    		thread.quit();
		}
    }
	
	@Test
    public void testQGraphicsWidget() throws Throwable{
		throwable = null;
		QComboBox comboBox = new QComboBox();
		QGraphicsProxyWidget widget = new QGraphicsProxyWidget();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			assertThrows(QThreadAffinityException.class, () -> widget.addAction(new QAction()));
			assertThrows(QThreadAffinityException.class, () -> widget.addActions(QList.of(new QAction())));
			assertThrows(QThreadAffinityException.class, () -> widget.setWidget(comboBox));
			assertThrows(QThreadAffinityException.class, () -> QtUtilities.uiThreadCheck());
		});
		thread.setUncaughtExceptionHandler((Thread t, Throwable e)->throwable = e);
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		if(throwable!=null)
			throw throwable;
	}
	
	@Test
    public void testQWidget() throws Throwable{
		throwable = null;
		QWidget widget = new QWidget();
		QDialog dialog = new QDialog();
		QMenu menu = new QMenu();
		menu.addAction("test");
		QComboBox comboBox = new QComboBox();
		comboBox.addItem("item1");
		QMenuBar menuBar = new QMenuBar();
		QErrorMessage errorMessage = new QErrorMessage();
		QWizard wizard = new QWizard();
		QEventLoop loop = new QEventLoop();
		QDialogButtonBox buttonBox = new QDialogButtonBox();
		QThread thread = QThread.create(()->{
			assertThrows(QThreadAffinityException.class, () -> comboBox.showPopup());
			assertThrows(QThreadAffinityException.class, () -> menu.addAction("test2"));
			assertThrows(QThreadAffinityException.class, () -> menu.exec());
			assertThrows(QThreadAffinityException.class, () -> menu.exec(new QPoint()));
			assertThrows(QThreadAffinityException.class, () -> QMenu.exec(Arrays.asList(new QAction()), new QPoint()));
			assertThrows(QThreadAffinityException.class, () -> widget.setVisible(true));
			assertThrows(QThreadAffinityException.class, () -> widget.show());
			assertThrows(QThreadAffinityException.class, () -> widget.showFullScreen());
			assertThrows(QThreadAffinityException.class, () -> widget.showMaximized());
			assertThrows(QThreadAffinityException.class, () -> widget.showMinimized());
			assertThrows(QThreadAffinityException.class, () -> widget.showNormal());
			assertThrows(QThreadAffinityException.class, () -> widget.setWindowState(Qt.WindowState.WindowFullScreen));
			assertThrows(QThreadAffinityException.class, () -> new QLabel());
			assertThrows(QThreadAffinityException.class, () -> comboBox.setDisabled(true));
			assertThrows(QThreadAffinityException.class, () -> comboBox.addAction(new QAction()));
			assertThrows(QThreadAffinityException.class, () -> comboBox.addActions(QList.of(new QAction())));
			assertThrows(QThreadAffinityException.class, () -> dialog.exec());
			assertThrows(QThreadAffinityException.class, () -> dialog.open());
			assertThrows(QThreadAffinityException.class, () -> dialog.setVisible(true));
			assertThrows(QThreadAffinityException.class, () -> menuBar.addAction("test"));
			assertThrows(QThreadAffinityException.class, () -> menuBar.addSeparator());
			assertThrows(QThreadAffinityException.class, () -> QMessageBox.aboutQt(null));
			assertThrows(QThreadAffinityException.class, () -> QMessageBox.about(null, "", ""));
			assertThrows(QThreadAffinityException.class, () -> QApplication.aboutQt());
			assertThrows(QThreadAffinityException.class, () -> QMessageBox.information(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QMessageBox.question(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QMessageBox.critical(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QInputDialog.getDouble(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QInputDialog.getInt(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QInputDialog.getMultiLineText(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QInputDialog.getText(null, null, null));
			assertThrows(QThreadAffinityException.class, () -> QColorDialog.getColor());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getExistingDirectory());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getExistingDirectoryUrl());
//			try{
//				QFileDialog.getOpenFileContent((String)null, null);
//				fail("QThreadAffinityException expected to be thrown.");
//			}catch(QThreadAffinityException e) {}
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getOpenFileName());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getOpenFileUrl());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getOpenFileUrls());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getOpenFileNames());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getSaveFileName());
			assertThrows(QThreadAffinityException.class, () -> QFileDialog.getSaveFileUrl());
			assertThrows(QThreadAffinityException.class, () -> QFontDialog.getFont((QWidget)null));
			assertThrows(QThreadAffinityException.class, () -> QErrorMessage.qtHandler());
			assertThrows(QThreadAffinityException.class, () -> errorMessage.showMessage("test"));
			for(QWizard.WizardButton b : QWizard.WizardButton.values()) {
				assertThrows(QThreadAffinityException.class, () -> wizard.button(b));
			}
			for(QDialogButtonBox.StandardButton b : QDialogButtonBox.StandardButton.values()) {
				assertThrows(QThreadAffinityException.class, () -> buttonBox.addButton(b));
			}
			for(QDialogButtonBox.ButtonRole r : QDialogButtonBox.ButtonRole.values()) {
				assertThrows(QThreadAffinityException.class, () -> buttonBox.addButton(r.name(), r));
			}
		});
		thread.setUncaughtExceptionHandler((Thread t, Throwable e)->throwable = e);
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		if(throwable!=null)
			throw throwable;
	}
	
	@Test
    public void testQWindow() throws Throwable{
		throwable = null;
		QWindow widget = new QWindow();
		QEventLoop loop = new QEventLoop();
		QThread thread = QThread.create(()->{
			assertThrows(QThreadAffinityException.class, () -> widget.setVisible(true));
			assertThrows(QThreadAffinityException.class, () -> widget.show());
			assertThrows(QThreadAffinityException.class, () -> widget.showFullScreen());
			assertThrows(QThreadAffinityException.class, () -> widget.showMaximized());
			assertThrows(QThreadAffinityException.class, () -> widget.showMinimized());
			assertThrows(QThreadAffinityException.class, () -> widget.showNormal());
			assertThrows(QThreadAffinityException.class, () -> widget.setWindowState(Qt.WindowState.WindowFullScreen));
		});
		thread.setUncaughtExceptionHandler((Thread t, Throwable e)->throwable = e);
		thread.finished.connect(loop::quit);
		thread.start();
		loop.exec();
		if(throwable!=null)
			throw throwable;
	}
	
	public void testFunctionCall() throws InterruptedException{
		AtomicReference<QObject> object = new AtomicReference<>();
		QThread jthread = QThread.create(()->{
			object.set(new QObject());
			try {
				synchronized(TestQThread.class) {
					TestQThread.class.wait();
				}
			} catch (InterruptedException e) {
				e.printStackTrace();
			}
		});
		try {
			jthread.start();
			while(object.get()==null) {
				Thread.sleep(50);
			}
			object.get().startTimer(90);
			fail("QThreadAffinityException expected to be thrown.");
		}catch(QThreadAffinityException e) {
		}finally {
			synchronized(TestQThread.class) {
				TestQThread.class.notifyAll();
			}
			instances.add(new WeakReference<>(jthread));
		}
	}
	
	public void testQThreadAffinityExceptionOnMoveToThread() throws InterruptedException{
		Assumptions.assumeTrue(QLibraryInfo.version().compareTo(new QVersionNumber(6,7,0))<0);
		AtomicReference<QObject> object = new AtomicReference<>();
		QThread jthread = QThread.create(()->{
			object.set(new QObject());
			try {
				synchronized(TestQThread.class) {
					TestQThread.class.wait();
				}
			} catch (InterruptedException e) {
				e.printStackTrace();
			}
		});
		try {
			jthread.start();
			while(object.get()==null) {
				Thread.sleep(50);
			}
			object.get().moveToThread(QThread.currentThread());
			Assertions.fail("QThreadAffinityException expected to be thrown");
		}catch(QThreadAffinityException e) {
		}finally {
			synchronized(TestQThread.class) {
				TestQThread.class.notifyAll();
			}
			instances.add(new WeakReference<>(jthread));
		}
	}
	
    public void run_affinity_breach()
    {
    	Assumptions.assumeTrue(QLibraryInfo.version().compareTo(new QVersionNumber(6,7,0))<0);
    	QObject object = new QObject();
    	QThread thread = new QThread();
    	assertThrows(QThreadAffinityException.class, () -> {
	    	object.moveToThread(thread);
	    	object.startTimer(90);
    	});
    }
    
    public void run_affinity_breach_parent()
    {
    	QObject object = new QObject();
    	QThread thread = new QThread();
    	assertThrows(QThreadAffinityException.class, () -> {
	    	object.moveToThread(thread);
	    	new QObject(object);
    	});
    }
    
    public void run_widget_affinity_breach()
    {
    	QThreadAffinityException[] exn = {null};
    	QThread thread = QThread.create(()->{
    		try {
				new QWidget();
			} catch (QThreadAffinityException e) {
				exn[0] = e;
			}
    	});
    	thread.start();
    	thread.join(2000);
    	assertInstanceOf(QThreadAffinityException.class, exn[0]);
    }
    
    public void run_affinity_breach_no_native() throws Exception
    {
    	QObject object = new QObject();
    	QThread thread = new QThread();
    	object.moveToThread(thread);
    	object.dispose();
    	assertThrows(QNoNativeResourcesException.class, () -> object.setObjectName("test"));
    }
    
    @Test
    public void test_thread_affinity()
    {
    	QVariantAnimation parent = new QVariantAnimation();
    	QVariantAnimation child = new QVariantAnimation();
    	parent.valueChanged.connect(child.valueChanged);
    	Object[] result = {null};
    	child.valueChanged.connect(o->result[0] = o);
    	Throwable[] t = {null};
    	QThread thread = QThread.create(()->{
    		parent.valueChanged.emit("TEST");
    		try {
				parent.setProperty("", "");
			} catch (Throwable e) {
				t[0] = e;
			}
    	});
    	thread.start();
    	thread.join(2000);
    	QCoreApplication.sendPostedEvents();
    	assertInstanceOf(QThreadAffinityException.class, t[0]);
    	assertEquals("TEST", result[0]);
    }
    
    @Test
    public void run_affinity_breach_exceptionhandling() {
    	QObject obj = new QObject();
    	QThread thread = new QThread(){
    		@Override
    		protected void run() {
    			obj.startTimer(0);
    		}
    	};
    	thread.setObjectName("run_affinity_breach_exceptionhandling");
    	Throwable[] occurred = {null};
    	thread.setUncaughtExceptionHandler((t,e)->{
    		occurred[0] = e;
		});
    	thread.start();
    	thread.join(2000);
    	Assertions.assertInstanceOf(QThreadAffinityException.class, occurred[0]);
    	occurred[0] = null;
    	thread = QThread.create(()->
			obj.startTimer(0));
    	thread.setUncaughtExceptionHandler((t,e)->{occurred[0] = e;});
    	thread.start();
    	thread.join(2000);
    	Assertions.assertInstanceOf(QThreadAffinityException.class, occurred[0]);
    	occurred[0] = null;
    	
    	thread = QThread.create(()->
			obj.startTimer(0));
    	thread.setUncaughtExceptionHandler((t,e)->{occurred[0] = e;});
    	thread.start();
    	thread.join(2000);
    	Assertions.assertInstanceOf(QThreadAffinityException.class, occurred[0]);
    	occurred[0] = null;
    }
}
