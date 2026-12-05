package io.qt.autotests;

import static org.junit.jupiter.api.Assertions.assertEquals;

import java.util.Arrays;

import io.qt.concurrent.QtConcurrent;

import org.junit.jupiter.api.Test;
import io.qt.core.*;

public class TestConcurrentQt66 extends ApplicationInitializer {
    
    @Test
    public void testFutureUnwrap() {
//    	QSemaphore semaphore = new QSemaphore();
    	QStringList list = new QStringList("A", "B", "C");
		QFuture<QFuture<QFuture<String>>> results = QtConcurrent.mapped(list, s->
//			semaphore.acquire();
			QtFuture.makeReadyRangeFuture(Arrays.asList(QtFuture.makeReadyValueFuture(s), QtFuture.makeReadyValueFuture(s))));
    	QFuture<String> unwrapped = results.unwrap(String.class);
//    	semaphore.release(list.size());
    	assertEquals(6, unwrapped.results().size());
    }
}
