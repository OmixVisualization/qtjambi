package io.qt.autotests;

import static io.qt.autotests.generated.ContainerFactory.*;
import java.util.TreeMap;
import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Assertions;

import io.qt.*;
import io.qt.autotests.generated.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

public class TestReferenceCountingQList extends ApplicationInitializer {
	
	public static final int COUNT = 10;
	
	@org.junit.jupiter.api.Test
    public void test_new_QList_QObject() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	{
	    	QList<QObject> container = new QList<>(QObject.class);
	    	for(int i=0; i<COUNT; ++i) {
	    		QObject object = new QObject();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
	    }
        for (int i = 0; i < 50 && counter.get()<COUNT+1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+1, counter.get());
    }
	
	@org.junit.jupiter.api.Test
    public void test_derived_QList_QObject() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	QList<QObject> clone;
    	{
	    	QList<QObject> container = new QList_QObject();
	    	for(int i=0; i<COUNT; ++i) {
	    		QObject object = new QObject();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        clone = container.clone();
	        General.internalAccess.registerCleaner(clone, counter::incrementAndGet);
	        container = null;
	    }
        for (int i = 0; i < 50 && counter.get()<1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(1, counter.get());
        // use clone here: otherwise it may be collected early (Android ART collects unused locals)
        Assertions.assertFalse(clone.isDisposed());
        clone = null;
        for (int i = 0; i < 50 && counter.get()<COUNT+2; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+2, counter.get());
//        System.out.println(clone.at(0));
    }
	
	@org.junit.jupiter.api.Test
    public void test_derived_prefilled_QList_QObject() throws InterruptedException {
		QObject[] nativeObjectHolder = {null};
    	try {
	    	AtomicInteger counter = new AtomicInteger();
	    	// The clone lives only in this helper: on Android (ART) a reference left in a register of this frame
	    	// would keep it reachable (d8 removes "clone = null" as dead store).
	    	test_derived_prefilled_QList_QObjectClonePhase(counter, nativeObjectHolder);
	        for (int i = 0; i < 50 && counter.get()<COUNT+2; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(COUNT+2, counter.get());
    	}finally {
    		if(nativeObjectHolder[0]!=null)
    			nativeObjectHolder[0].dispose();
    	}
    }

    private void test_derived_prefilled_QList_QObjectClonePhase(AtomicInteger counter, QObject[] nativeObjectHolder) throws InterruptedException {
    	QList<QObject> clone;
    	{
	    	QList<QObject> container = ContainerTest.asListOfObjects(null);
	    	Assertions.assertEquals(1, container.size());
	    	nativeObjectHolder[0] = container.first();
	    	General.internalAccess.registerCleaner(nativeObjectHolder[0], counter::incrementAndGet);
	    	Assertions.assertTrue(General.internalAccess.isSplitOwnership(nativeObjectHolder[0]));
	    	for(int i=0; i<COUNT; ++i) {
	    		QObject object = new QObject();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        clone = container.clone();
	        container.dispose();
	        General.internalAccess.registerCleaner(clone, counter::incrementAndGet);
	        container = null;
	    }
    	for (int i = 0; i < 50 && counter.get()<1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(1, counter.get());
        // use clone here: otherwise it may be collected early (Android ART collects unused locals)
        Assertions.assertFalse(clone.isDisposed());
    }
    
    @org.junit.jupiter.api.Test
    public void test_new_QList_QRunnable() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	QList<QRunnable> clone;
    	{
	    	QList<QRunnable> container = new QList<>(QRunnable.class);
	    	for(int i=0; i<COUNT; ++i) {
	    		QRunnable object = new QRunnable() { @Override public void run() {} };
	    		container.add(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        clone = container.clone();
	        General.internalAccess.registerCleaner(clone, counter::incrementAndGet);
	        container = null;
    	}
    	for (int i = 0; i < 50 && counter.get()<1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(1, counter.get());
        // use clone here: otherwise it may be collected early (Android ART collects unused locals)
        Assertions.assertFalse(clone.isDisposed());
        clone = null;
        for (int i = 0; i < 50 && counter.get()<COUNT+2; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+2, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_new_QList_QGraphicsItem() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	{
	    	QList<QGraphicsItem> container = new QList<>(QGraphicsItem.class);
	    	for(int i=0; i<COUNT; ++i) {
	    		QGraphicsItem object = new QGraphicsPathItem();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<COUNT+1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+1, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_cpp_QList_QObject() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	{
	    	QList<QObject> container = createListOfObjects();
	    	for(int i=0; i<100; ++i) {
	    		QObject object = new QObject();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
	    }
        for (int i = 0; i < 50 && counter.get()<101; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(101, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_cpp_QList_QRunnable() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	{
	    	QList<QRunnable> container = createListOfRunnables();
	    	for(int i=0; i<100; ++i) {
	    		QRunnable object = new QRunnable() { @Override public void run() {} };
	    		container.add(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<101; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(101, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_cpp_QList_QEasingCurve_EasingFunction() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	TreeMap<Integer,Double> calls = new TreeMap<>();
    	{
	    	QList<QEasingCurve.EasingFunction> container = createListOfEasingFunctions();
	    	Assertions.assertNotNull(container);
	    	for(int i=0; i<100; ++i) {
	    		int _i = i;
	    		QEasingCurve.EasingFunction object = progress -> {
					calls.put(_i, progress);
					return 0;
	    		};
	    		container.add(object);
//	    		General.internalAccess.setJavaOwnership(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	    	testEasingFunctions(container);
	        Assertions.assertEquals(100, calls.size());
	        for (int i = 0; i < calls.size(); i++) {
	        	Assertions.assertEquals(i+1, calls.get(i).intValue());
			}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<101; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(101, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_java_QList_QEasingCurve_EasingFunction() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	TreeMap<Integer,Double> calls = new TreeMap<>();
    	{
	    	QList<QEasingCurve.EasingFunction> container = new QList<>(QEasingCurve.EasingFunction.class);
	    	Assertions.assertNotNull(container);
	    	for(int i=0; i<100; ++i) {
	    		int _i = i;
	    		QEasingCurve.EasingFunction object = progress -> {
					calls.put(_i, progress);
					return 0;
	    		};
	    		container.add(object);
//	    		General.internalAccess.setJavaOwnership(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	    	testEasingFunctions(container);
	        Assertions.assertEquals(100, calls.size());
	        for (int i = 0; i < calls.size(); i++) {
	        	Assertions.assertEquals(i, calls.get(i).intValue());
			}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<101; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(101, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_cpp_QList_TestStdFunction() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	TreeMap<Integer,Integer> calls = new TreeMap<>();
    	{
	    	QList<TestStdFunction> container = createListOfStdFunctions();
	    	Assertions.assertNotNull(container);
	    	for(int i=0; i<100; ++i) {
	    		int _i = i;
	    		TestStdFunction object = (int arg__1, boolean arg__2, double arg__3) ->
					calls.put(_i, arg__1);
	    		container.add(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	    	testStdFunctions(container);
	        Assertions.assertEquals(100, calls.size());
	        for (int i = 0; i < calls.size(); i++) {
	        	Assertions.assertEquals(i+1, calls.get(i).intValue());
			}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<101; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(101, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_java_QList_TestStdFunction() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	TreeMap<Integer,Integer> calls = new TreeMap<>();
    	int count = 100;
    	{
	    	QList<TestStdFunction> container = new QList<>(TestStdFunction.class);
	    	Assertions.assertNotNull(container);
	    	for(int i=0; i<count; ++i) {
	    		int _i = i;
	    		TestStdFunction object = (int arg__1, boolean arg__2, double arg__3) ->
					calls.put(_i, arg__1);
	    		container.add(object);
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		object = null;
	    	}
	    	testStdFunctions(container);
	        Assertions.assertEquals(count, calls.size());
	        for (int i = 0; i < calls.size(); i++) {
	        	Assertions.assertEquals(i, calls.get(i).intValue());
			}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
    	}
        for (int i = 0; i < 50 && counter.get()<count+1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(count+1, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_owner_QItemSelection() throws InterruptedException {
    	QStandardItemModel model = new QStandardItemModel();
    	model.insertColumns(0, 10);
    	model.insertRows(0, 10);
		QItemSelection selection = new QItemSelection();
		selection.select(model.index(2, 2), model.index(4, 4));
		selection.select(model.index(1, 2), model.index(1, 4));
		Assertions.assertEquals(2, selection.size());
		Assertions.assertEquals(model, General.internalAccess.owner(selection));
		selection = null;
    }
    
    @org.junit.jupiter.api.Test
    public void test_owner_QList_TextCursor() throws InterruptedException {
    	QTextDocument owner = new QTextDocument();
		QList<QTextCursor> list = QList.of(new QTextCursor(owner));
		Assertions.assertEquals(1, list.size());
		Assertions.assertEquals(owner, General.internalAccess.owner(list));
		list = null;
    }
    
    @org.junit.jupiter.api.Test
    public void test_QList_assign() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	QList<QWidgetItem> container = new QList<>(QWidgetItem.class);
    	for (int i = 0; i < COUNT; i++) {
    		QWidgetItem item = new QWidgetItem(null);
    		QtUtilities.getSignalOnDispose(item).connect(counter::incrementAndGet);
    		container.add(item);
		}
    	for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
    	{
    		QWidgetItem item = new QWidgetItem(null);
    		QtUtilities.getSignalOnDispose(item).connect(counter::incrementAndGet);
    		container.assign(QList.of(item));
    	}
    	for (int i = 0; i < 50 && counter.get()<COUNT; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT, counter.get());
        container.swap(new QList<>(QWidgetItem.class));
    	for (int i = 0; i < 80 && counter.get()<COUNT+1; i++) {
            ApplicationInitializer.runGC();
            Thread.yield();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+1, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void testQList_mid() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	QList<QWidgetItem> list = new QList<>(QWidgetItem.class);
    	for (int i = 0; i < COUNT; i++) {
    		QWidgetItem item = new QWidgetItem(null);
    		QtUtilities.getSignalOnDispose(item).connect(counter::incrementAndGet);
    		list.add(item);
		}
		QList<QWidgetItem> mid = list.mid(2, 1);
		Assertions.assertEquals(1, mid.size());
    	for (int i = 0; i < 20 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(0, counter.get());
        list.isDisposed();
        list = null;
        // wait for all COUNT-1 cleanups asserted below (a fixed 2 ended the wait too early on slow systems)
        for (int i = 0; i < 50 && counter.get()<COUNT-1; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT-1, counter.get());
        @SuppressWarnings("unused")
		QWidgetItem first = mid.takeFirst();
        first = null;
        for (int i = 0; i < 60 && counter.get()<COUNT; i++) {
            ApplicationInitializer.runGC();
            Thread.yield();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT, counter.get());
    }
    
    @org.junit.jupiter.api.Test
    public void test_QList_QObject_as_QVariant() throws InterruptedException {
    	AtomicInteger counter = new AtomicInteger();
    	{
        	QObject variantHolder = new QObject();
	    	QList<QObject> container = new QList<>(QObject.class);
	    	for(int i=0; i<COUNT; ++i) {
	    		QObject object = new QObject();
	    		General.internalAccess.registerCleaner(object, counter::incrementAndGet);
	    		container.add(object);
	    		object = null;
	    	}
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25+i*10);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        variantHolder.setProperty("dynamicVariant", container);
	        Assertions.assertTrue(Variants.compare(variantHolder, "dynamicVariant", container));
	        General.internalAccess.registerCleaner(container, counter::incrementAndGet);
	        container = null;
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25+i*10);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(0, counter.get());
	        QtUtilities.getSignalOnDispose(variantHolder).connect(counter::incrementAndGet);
	        variantHolder = null;
	    }
        for (int i = 0; i < 50 && counter.get()<COUNT+2; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(COUNT+2, counter.get());
    }
}
