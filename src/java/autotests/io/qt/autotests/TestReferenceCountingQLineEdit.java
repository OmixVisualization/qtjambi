package io.qt.autotests;


import java.util.concurrent.atomic.AtomicInteger;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.autotests.generated.General;
import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.gui.QGuiApplication;
import io.qt.widgets.QCompleter;
import io.qt.widgets.QLineEdit;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;

public class TestReferenceCountingQLineEdit extends ApplicationInitializer {
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
        ApplicationInitializer.testInitializeWithWidgets();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
    }
	
	public static final int COUNT = 10;
	
	@Test 
	public final void testQLineEditSetCompleter() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		{
	        QLineEdit lineEdit = new QLineEdit();
	
	        {
	            QCompleter completer = new QCompleter();
	            General.internalAccess.registerCleaner(completer, counter::incrementAndGet);
	            lineEdit.setCompleter(completer);
	            completer = null;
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
	        assertNotNull(lineEdit.completer());
	        lineEdit = null;
		}
		for (int i = 0; i < 50 && counter.get()==0; i++) {
            ApplicationInitializer.runGC();
            synchronized(ApplicationInitializer.class) {
            	Thread.sleep(25+i*10);
            }
            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
            QCoreApplication.processEvents();
		}
        Assertions.assertEquals(1, counter.get());
    }
	
	@Test
	public final void testQLineEditSetCompleterNull() throws InterruptedException {
		AtomicInteger counter = new AtomicInteger();
		{
	        QLineEdit lineEdit = new QLineEdit();
	        {
	        	QCompleter completer = new QCompleter();
	        	General.internalAccess.registerCleaner(completer, counter::incrementAndGet);
	        	lineEdit.setCompleter(completer);
	        	lineEdit.setCompleter(null);
	            completer = null;
	        }
	        for (int i = 0; i < 20 && counter.get()==0; i++) {
	            ApplicationInitializer.runGC();
	            synchronized(ApplicationInitializer.class) {
	            	Thread.sleep(25+i*10);
	            }
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	            QCoreApplication.processEvents();
			}
	        Assertions.assertEquals(1, counter.get());
	        assertNull(lineEdit.completer());
		}
	}
}
