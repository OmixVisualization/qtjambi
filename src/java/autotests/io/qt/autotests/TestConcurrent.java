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

import java.util.*;
import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.autotests.generated.*;
import io.qt.concurrent.*;
import io.qt.core.*;

import static org.junit.jupiter.api.Assertions.*;

public class TestConcurrent extends ApplicationInitializer {

    static final int COUNT = 100;

    static class MutableString {
        public String value;

        public MutableString(String value) { this.value = value; }

        @Override
        public boolean equals(Object other) {
            if (other instanceof MutableString)
                return ((MutableString)other).value.equals(value);
            else if (other instanceof String)
                return value.equals((String) other);
            else
                return super.equals(value);
        }
    }

    @Test
    public void testMap() {
        List<MutableString> strings = new ArrayList<>();

        for (int i=0; i<COUNT; ++i)
            strings.add(new MutableString("" + i));

        QFuture<Void> future = QtConcurrent.map(strings, object -> { object.value += " foobar"; } );

        future.waitForFinished();
        assertEquals(COUNT, strings.size());
        for (int i=0; i<COUNT; ++i)
            assertEquals(i + " foobar", strings.get(i).value);
    }

    @Test
    public void testBlockingMap() {
        List<MutableString> strings = new ArrayList<>();

        for (int i=0; i<COUNT; ++i)
            strings.add(new MutableString("" + i));

        QtConcurrent.blockingMap(strings, object -> { object.value += " foobar"; } );

        assertEquals(COUNT, strings.size());
        for (int i=0; i<COUNT; ++i)
            assertEquals(i + " foobar", strings.get(i).value);
    }

    @Test
    public void testMapped() {
        List<String> strings = new ArrayList<>();
        for (int i=0; i<COUNT; ++i)
            strings.add("" + (i*i));

        QFuture<Integer> future = QtConcurrent.mapped(strings, Integer::parseInt);

        future.waitForFinished();
        List<Integer> results = future.results();
        assertEquals(COUNT, strings.size());
        assertEquals(COUNT, results.size());

        for (int i=0; i<results.size(); ++i)
            assertEquals(i*i, (int) results.get(i));
    }

    @Test
    public void testBlockingMapped() {
        List<String> strings = new ArrayList<>();
        for (int i=0; i<COUNT; ++i)
            strings.add("" + (i*i));

        List<Integer> results = QtConcurrent.blockingMapped(strings, Integer::parseInt);

        assertEquals(COUNT, strings.size());
        assertEquals(COUNT, results.size());
        for (int i=0; i<results.size(); ++i)
            assertEquals(i*i, (int) results.get(i));
    }

    @Test
    public void testMappedReduced() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT; ++i)
            ints.add(i);

        QFuture<String> future = QtConcurrent.mappedReduced(
        		ints, 
        		i->i*i,
        		(String r, Integer n) -> {
        			Integer i = (r==null || r.isEmpty() ? 0 : Integer.parseInt(r)) + n;
		            return i.toString();
		        }
        );
        assertEquals(COUNT, ints.size());

        int n=0;
        for (int i=0; i<COUNT;++i)
            n += i*i;

        future.waitForFinished();
        assertEquals(1, future.resultCount());
        String result = future.result();
        assertEquals(n, Integer.parseInt(result));
    }

    @Test
    public void testBlockingMappedReduced() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT; ++i)
            ints.add(i);

        String result = QtConcurrent.blockingMappedReduced(ints,
        		i->i*i,
        		(String r, Integer n) -> {
                    Integer i = (r==null || r.isEmpty() ? 0 : Integer.parseInt(r)) + n;
                    return i.toString();
                }
        );
        assertEquals(COUNT, ints.size());

        int n=0;
        for (int i=0; i<COUNT;++i)
            n += i*i;

        assertEquals(n, Integer.parseInt(result));
    }

    @Test
    public void testFiltered() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        QFuture<Integer> future = QtConcurrent.filtered(ints, 
        		i->i >= COUNT
    		);

        future.waitForFinished();
        assertEquals(COUNT*2, ints.size());
        assertEquals(COUNT, future.resultCount());

        List<Integer> lst = future.results();
        for (int i=0; i<lst.size(); ++i)
            assertEquals(i+COUNT, (int) lst.get(i));
    }
    
    @Test
    public void testMap_iterators() {
    	Set<QSize> result = Collections.synchronizedSet(new HashSet<>());
    	{
	    	QList<QSize> list = new QList<>(QSize.class);
	    	for (int i = 0; i < COUNT; i++) {
	    		list.add(new QSize(i,i*2));
			}
			QFuture<Void> future = QtConcurrent.map(list.constBegin(), list.constEnd(), result::add);
			future.waitForFinished();
			assertEquals(new HashSet<>(list), result);
    	}
    	{
    		result.clear();
	    	QSet<QSize> set = new QSet<>(QSize.class);
	    	for (int i = 0; i < COUNT; i++) {
	    		set.add(new QSize(i*2,i));
			}
			QFuture<Void> future = QtConcurrent.map(set.constBegin(), set.constEnd(), result::add);
			future.waitForFinished();
			assertEquals(new HashSet<>(set), result);
    	}
    }

    @Test
    public void testBlockingFiltered() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        List<Integer> lst = QtConcurrent.blockingFiltered(ints, i->i >= COUNT);

        assertEquals(COUNT*2, ints.size());
        assertEquals(COUNT, lst.size());
        for (int i=0; i<lst.size(); ++i)
            assertEquals(i+COUNT, (int) lst.get(i));
    }
    
    @Test
    public void testBlockingFiltered_iterators() {
    	QList<Integer> ints = new QList<>(int.class);
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        List<Integer> lst = QtConcurrent.blockingFiltered(ints.constBegin(), ints.constEnd(), i->i >= COUNT);

        assertEquals(COUNT*2, ints.size());
        assertEquals(COUNT, lst.size());
        for (int i=0; i<lst.size(); ++i)
            assertEquals(i+COUNT, (int) lst.get(i));
    }
    
    @Test
    public void testBlockingFilter() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        QtConcurrent.blockingFilter(ints, i->i >= COUNT);

        assertEquals(COUNT, ints.size());
        for (int i=0; i<ints.size(); ++i)
            assertEquals(i+COUNT, (int) ints.get(i));
    }
    
    @Test
    public void testFilter() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        QFuture<Void> future = QtConcurrent.filter(ints, i->i >= COUNT);
        future.waitForFinished();

        assertEquals(COUNT, ints.size());
        for (int i=0; i<ints.size(); ++i)
            assertEquals(i+COUNT, (int) ints.get(i));
    }


    static class MutableInteger {
        public int value;

        public MutableInteger(int value) { this.value = value; }
    }

    @Test
    public void testFilteredReduced() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        QFuture<Integer> future = QtConcurrent.filteredReduced(ints,
        		i->i >= COUNT,
        		(r, intermediate)->{
        			if(intermediate==null)
        				intermediate = 0;
        			if(r==null)
        				r = 0;
        			return r + intermediate;
        		}
        );

        future.waitForFinished();
        assertEquals(COUNT*2, ints.size());
        assertEquals(1, future.resultCount());

        int n=0;
        for (int i=COUNT; i<COUNT*2; ++i)
            n += i;

        assertNotNull(future.result());
        assertEquals(n, future.result().intValue());

    }

    @Test
    public void testBlockingFilteredReduced() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        Integer result = QtConcurrent.blockingFilteredReduced(ints,
        		i->i >= COUNT,
        		(r, intermediate)->{
        			if(intermediate==null)
        				intermediate = 0;
        			if(r==null)
        				r = 0;
        			return r + intermediate;
    			}
        );
        assertEquals(COUNT*2, ints.size());

        int n=0;
        for (int i=COUNT; i<COUNT*2; ++i)
            n += i;

        assertNotNull(result);
        assertEquals(n, result.intValue());
    }
    
    @Test
    public void testBlockingFilteredReduced_iterators() {
    	QList<Integer> ints = new QList<>(int.class);
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        Integer result = QtConcurrent.blockingFilteredReduced(ints.constBegin(), ints.constEnd(),
        		i->i >= COUNT,
        		(r, intermediate)->{
        			if(intermediate==null)
        				intermediate = 0;
        			if(r==null)
        				r = 0;
        			return r + intermediate;
    			}
        );
        assertEquals(COUNT*2, ints.size());

        int n=0;
        for (int i=COUNT; i<COUNT*2; ++i)
            n += i;

        assertNotNull(result);
        assertEquals(n, result.intValue());
    }

    private void method(MutableInteger i) {
        i.value += 123;
    }

    private Integer method2(Integer i) {
        return i + 1234;
    }

    @Test
    public void testRunVoid() {
        MutableInteger i = new MutableInteger(321);
        QFuture<Void> v = QtConcurrent.run(()->this.method(i));

        v.waitForFinished();
        assertEquals(444, i.value);
    }

    @Test
    public void testRun() {
        QFuture<Integer> future = QtConcurrent.run(()->this.method2(4321));

        future.waitForFinished();
        assertEquals(5555, (int) future.result());
    }

    private int method3(int a, byte b, short c, float d) {
        return (int) (a + b + c + d);
    }

    @Test
    public void testRunWithPrimitiveTypes() {
        // FIXME: -Xcheck:jni this causes a JVM crash, due to incorrect types
        // I guess because they are all treated as Integer.TYPE which is a mismatch for the method.
        // [junit] FATAL ERROR in native method: Wrong object class or methodID passed to JNI call
        // [junit]     at io.qt.core.QtConcurrent.runPrivate(Native Method)
        // [junit]     at io.qt.core.QtConcurrent.run(QtConcurrent.java:276)
        // [junit]     at io.qt.autotests.TestConcurrent.testRunWithPrimitiveTypes(TestConcurrent.java:400)
        ///QFuture<Integer> future = QtConcurrent.run(this, m, 1, 2, 3, 4);
        // so to fix we use:
        QFuture<Integer> future = QtConcurrent.run(()->this.method3(1, (byte)2, (short)3, 4f));
        // However we should implement and write a test case to make InvalidArgumentException occur.

        future.waitForFinished();
        assertEquals(10, (int) future.result());
    }

    private void method4(MutableInteger a, int b, int c) {
        a.value = b + c;
    }

    @Test
    public void testRunVoidWithPrimitiveTypes() {
        MutableInteger i = new MutableInteger(0);
        QFuture<Void> future = QtConcurrent.run(()->this.method4(i, 123, 321));

        future.waitForFinished();
        assertEquals(444, i.value);
    }

    @Test
    public void testResultAt_mapped() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        {
            QFuture<Integer> result = QtConcurrent.mapped(ints, i->i+1);

            result.waitForFinished();
            assertEquals(COUNT*2, ints.size());
            assertEquals(COUNT*2, result.resultCount());
            for (int i=0; i<result.resultCount(); ++i)
                assertEquals(i+1, (int) result.resultAt(i));
        }
    }

    @Test
    public void testResultAt_filtered() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);
        {
            QFuture<Integer> future = QtConcurrent.filtered(ints, i->i >= COUNT );

            future.waitForFinished();
            assertEquals(COUNT*2, ints.size());
            assertEquals(COUNT, future.resultCount());
            for (int i=0; i<future.resultCount(); ++i)
                assertEquals(i+COUNT, (int) future.resultAt(i));
        }

    }
    
    @Test
    public void testFutureSynchronizer() {
    	List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);
    	QFutureSynchronizer<Integer> synchronizer = new QFutureSynchronizer<>();
        synchronizer.addFuture(QtConcurrent.mapped(ints, i->i+1));
        synchronizer.addFuture(QtConcurrent.filtered(ints, i->i >= COUNT));
    	List<QFuture<Integer>> futures = synchronizer.futures();
    	assertEquals(2, futures.size());
    	synchronizer.waitForFinished();
    	{
    		QFuture<Integer> future = futures.get(0);
    		assertEquals(COUNT*2, future.resultCount());
            for (int i=0; i<future.resultCount(); ++i)
                assertEquals(i+1, (int) future.resultAt(i));
    	}
    	{
    		QFuture<Integer> future = futures.get(1);
    		assertEquals(COUNT, future.resultCount());
            for (int i=0; i<future.resultCount(); ++i)
                assertEquals(i+COUNT, (int) future.resultAt(i));
    	}
    }
    
    @Test
    public void testJavaQFuture() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
    	QtConcurrent.run(()->{
    		try{
	    		QThread.msleep(200);
	    		promise.reportResult("testJavaQFuture1");
	    		promise.reportResult("testJavaQFuture_nested");
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	List<String> result = FutureHandler.returnInTheFuture(promise.future());
    	Assertions.assertEquals(2, result.size());
    	Assertions.assertEquals("testJavaQFuture1", result.get(0));
    	Assertions.assertEquals("testJavaQFuture_nested", result.get(1));
    }
    
    @Test
    public void testJavaQFuture_nested() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
    	QtConcurrent.run(()->{
    		try{
	    		QThread.msleep(200);
	    		promise.reportResult("testJavaQFuture1");
	    		promise.reportResult("testJavaQFuture_nested");
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	List<String> result = FutureHandler.returnInTheFuture(FutureHandler.forward(promise.future()));
    	Assertions.assertEquals(2, result.size());
    	Assertions.assertEquals("testJavaQFuture1", result.get(0));
    	Assertions.assertEquals("testJavaQFuture_nested", result.get(1));
    }
    
    @Test
    public void testExceptionJavaQFuture() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
    	QtConcurrent.run(()->{
    		try {
	    		QThread.msleep(200);
	    		throw new UnsupportedOperationException();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	Assertions.assertThrows(UnsupportedOperationException.class, () -> FutureHandler.throwInTheFuture(promise.future()));
    }
    
    @Test
    public void testExceptionJavaQFuture_nested() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
    	QtConcurrent.run(()->{
    		try {
	    		QThread.msleep(200);
	    		throw new MissingFormatArgumentException("");
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	Assertions.assertThrows(MissingFormatArgumentException.class, () -> FutureHandler.throwInTheFuture(FutureHandler.forward(promise.future())));
    }
    
    @Test
    public void testCanceledJavaQFuture() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		boolean[] isCanceled = {false};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(!promise.isCanceled() && (i++<30))
        			QThread.msleep(200);
        		isCanceled[0] = promise.isCanceled();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.cancelInTheFuture(promise.future());
    	Assertions.assertTrue(isCanceled[0], "FutureHandler.cancelInTheFuture() did not cancel.");
    }
    
    @Test
    public void testCanceledJavaQFuture_nested() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		boolean[] isCanceled = {false};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(!promise.isCanceled() && (i++<30))
        			QThread.msleep(200);
        		isCanceled[0] = promise.isCanceled();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.cancelInTheFuture(FutureHandler.forward(promise.future()));
    	Assertions.assertTrue(isCanceled[0], "FutureHandler.cancelInTheFuture() after forwarding did not cancel.");
    }private static QThreadPool pool = new QThreadPool();
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		if(pool.activeThreadCount()>0) {
			System.out.println("Waiting for threads to finish...");
			pool.waitForDone();
		}
		pool.dispose();
		pool = null;
		ApplicationInitializer.testDispose();
    }
	
	@Test
    public void testBlockingMappedWithThreadPool() {
        List<String> strings = new ArrayList<String>();
        for (int i=0; i<COUNT; ++i)
            strings.add("" + (i*i));

        List<Integer> results = QtConcurrent.blockingMapped(pool, strings, Integer::parseInt);

        assertEquals(COUNT, strings.size());
        assertEquals(COUNT, results.size());
        for (int i=0; i<results.size(); ++i)
            assertEquals(i*i, (int) results.get(i));
    }
	
	@Test
    public void testRunWithoutPromiseWithThreadPool() {
		int[] result = {0};
		QFuture<Void> future = QtConcurrent.run(pool, number->{
			QThread.msleep(200);
			result[0] = Integer.parseInt(number);
		}, "12340");
		future.waitForFinished();
        assertEquals(12340, result[0]);
	}
	
	@Test
    public void testRunWithPromiseWithThreadPool() {
		QFuture<Integer> future = QtConcurrent.run(pool, (QPromise<Integer> promise, String number)->{
			QThread.msleep(200);
			promise.addResult(Integer.parseInt(number));
			promise.addResult(Integer.parseInt(number.substring(1)));
			promise.addResult(Integer.parseInt(number.substring(2)));
			promise.addResult(Integer.parseInt(number.substring(3)));
		}, "12341");
		future.waitForFinished();
        assertEquals(4, future.resultCount());
        assertEquals(12341, (int) future.resultAt(0));
        assertEquals(2341, (int) future.resultAt(1));
        assertEquals(341, (int) future.resultAt(2));
        assertEquals(41, (int) future.resultAt(3));
        assertThrows(IndexOutOfBoundsException.class, () -> future.resultAt(4));
	}
	
	@Test
    public void testTaskWithThreadPool() {
		var task = QtConcurrent.task((String number)->{
			QThread.msleep(200);
			return Integer.parseInt(number);
		}).withArguments("12342").onThreadPool(pool);
		QFuture<Integer> future = task.spawn();
        assertEquals(12342, (int) future.result());
	}
	
	@Test
    public void testTaskWithPromiseWithThreadPool() {
		var task = QtConcurrent.task((QPromise<Integer> promise, String number)->{
			QThread.msleep(200);
			promise.addResult(Integer.parseInt(number));
		}).withArguments("12343").onThreadPool(pool);
		QFuture<Integer> future = task.spawn();
        assertEquals(12343, (int) future.result());
	}
	
	/**
	 * Promise runnables with 2 to 9 arguments (QtFuture.RunnableWithPromise2...9), called by the native code
	 * (their run methods are looked up with their JNI signatures).
	 * Block bodies: an expression lambda calling addResult would be value-compatible and select QtFuture.CallableN.
	 */
	@Test
    public void testRunWithPromiseAndArguments() {
		assertEquals(3, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b)->{ p.addResult(a+b); }, 1, 2).result());
		assertEquals(6, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c)->{ p.addResult(a+b+c); }, 1, 2, 3).result());
		assertEquals(10, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d)->{ p.addResult(a+b+c+d); }, 1, 2, 3, 4).result());
		assertEquals(15, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e)->{ p.addResult(a+b+c+d+e); }, 1, 2, 3, 4, 5).result());
		assertEquals(21, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f)->{ p.addResult(a+b+c+d+e+f); }, 1, 2, 3, 4, 5, 6).result());
		assertEquals(28, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g)->{ p.addResult(a+b+c+d+e+f+g); }, 1, 2, 3, 4, 5, 6, 7).result());
		assertEquals(36, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h)->{ p.addResult(a+b+c+d+e+f+g+h); }, 1, 2, 3, 4, 5, 6, 7, 8).result());
		assertEquals(45, (int) QtConcurrent.run((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h, Integer i)->{ p.addResult(a+b+c+d+e+f+g+h+i); }, 1, 2, 3, 4, 5, 6, 7, 8, 9).result());
	}

	@Test
    public void testRunWithPromiseAndArgumentsWithThreadPool() {
		assertEquals(3, (int) QtConcurrent.run(pool, (QPromise<Integer> p, Integer a, Integer b)->{ p.addResult(a+b); }, 1, 2).result());
		assertEquals(45, (int) QtConcurrent.run(pool, (QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h, Integer i)->{ p.addResult(a+b+c+d+e+f+g+h+i); }, 1, 2, 3, 4, 5, 6, 7, 8, 9).result());
	}

	@Test
    public void testTaskWithPromiseAndArguments() {
		assertEquals(3, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b)->{ p.addResult(a+b); }).withArguments(1, 2).spawn().result());
		assertEquals(6, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c)->{ p.addResult(a+b+c); }).withArguments(1, 2, 3).spawn().result());
		assertEquals(10, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d)->{ p.addResult(a+b+c+d); }).withArguments(1, 2, 3, 4).spawn().result());
		assertEquals(15, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e)->{ p.addResult(a+b+c+d+e); }).withArguments(1, 2, 3, 4, 5).spawn().result());
		assertEquals(21, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f)->{ p.addResult(a+b+c+d+e+f); }).withArguments(1, 2, 3, 4, 5, 6).spawn().result());
		assertEquals(28, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g)->{ p.addResult(a+b+c+d+e+f+g); }).withArguments(1, 2, 3, 4, 5, 6, 7).spawn().result());
		assertEquals(36, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h)->{ p.addResult(a+b+c+d+e+f+g+h); }).withArguments(1, 2, 3, 4, 5, 6, 7, 8).spawn().result());
		assertEquals(45, (int) QtConcurrent.task((QPromise<Integer> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h, Integer i)->{ p.addResult(a+b+c+d+e+f+g+h+i); }).withArguments(1, 2, 3, 4, 5, 6, 7, 8, 9).spawn().result());
	}

	/** Void promise runnables (QtFuture.RunnableWithVoidPromise2...9). */
	@Test
    public void testRunWithVoidPromiseAndArguments() {
		int[] result = {0};
		QtConcurrent.run((QPromise<Void> p, Integer a, Integer b)->{ result[0] = a+b; }, 1, 2).waitForFinished();
		assertEquals(3, result[0]);
		QtConcurrent.run((QPromise<Void> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h, Integer i)->{ result[0] = a+b+c+d+e+f+g+h+i; }, 1, 2, 3, 4, 5, 6, 7, 8, 9).waitForFinished();
		assertEquals(45, result[0]);
		QtConcurrent.task((QPromise<Void> p, Integer a, Integer b, Integer c, Integer d, Integer e, Integer f, Integer g, Integer h, Integer i)->{ result[0] = -(a+b+c+d+e+f+g+h+i); }).withArguments(1, 2, 3, 4, 5, 6, 7, 8, 9).spawn().waitForFinished();
		assertEquals(-45, result[0]);
	}

	@Test
    public void testRunWithoutPromise() {
		int[] result = {0};
		QFuture<Void> future = QtConcurrent.run(number->{
			QThread.msleep(200);
			result[0] = Integer.parseInt(number);
		}, "12344");
		future.waitForFinished();
        assertEquals(12344, result[0]);
	}
	
	@Test
    public void testRunWithPromise() {
		QFuture<Integer> future = QtConcurrent.run((QPromise<Integer> promise, String number)->{
			QThread.msleep(200);
			promise.addResult(Integer.parseInt(number));
			promise.addResult(Integer.parseInt(number.substring(1)));
			promise.addResult(Integer.parseInt(number.substring(2)));
			promise.addResult(Integer.parseInt(number.substring(3)));
		}, "12345");
		future.waitForFinished();
        assertEquals(4, future.resultCount());
        assertEquals(12345, (int) future.result());
        assertEquals(2345, (int) future.resultAt(1));
        assertEquals(345, (int) future.resultAt(2));
        assertEquals(45, (int) future.resultAt(3));
        assertThrows(IndexOutOfBoundsException.class, () -> future.resultAt(4));
	}
	
	@Test
    public void testTask() {
		var task = QtConcurrent.task((String number)->{
			QThread.msleep(200);
			return Integer.parseInt(number);
		}).withArguments("12346");
		QFuture<Integer> future = task.spawn();
        assertEquals(12346, (int) future.result());
	}
	
	@Test
    public void testTaskWithPromise() {
		var task = QtConcurrent.task((QPromise<Integer> promise, String number)->{
			QThread.msleep(200);
			promise.addResult(Integer.parseInt(number));
			promise.addResult(Integer.parseInt(number.substring(1)));
			promise.addResult(Integer.parseInt(number.substring(2)));
			promise.addResult(Integer.parseInt(number.substring(3)));
		}).withArguments("12347");
		QFuture<Integer> future = task.spawn();
		future.waitForFinished();
        assertEquals(4, future.resultCount());
        assertEquals(12347, (int) future.result());
        assertEquals(2347, (int) future.resultAt(1));
        assertEquals(347, (int) future.resultAt(2));
        assertEquals(47, (int) future.resultAt(3));
        assertThrows(IndexOutOfBoundsException.class, () -> future.resultAt(4));
	}
	
	@Test
    public void testNativePromiseToNativeCast() {
		QFuture<String> future = QtConcurrent.run(pool, (QPromise<String> promise)->{
			QThread.msleep(500);
			promise.addResult("Z");
			FutureHandler.fillString(promise);
			promise.addResult("E");
		});
		future.waitForFinished();
        assertEquals(6, future.resultCount());
        assertEquals("Z", future.result());
        assertEquals("A", future.resultAt(1));
        assertEquals("B", future.resultAt(2));
        assertEquals("C", future.resultAt(3));
        assertEquals("D", future.resultAt(4));
        assertEquals("E", future.resultAt(5));
	}
	
	@Test
    public void testJavaPromiseToNativeCast() {
		QPromise<String> promise = new QPromise<String>();
		QFuture<String> future = promise.future();
		promise.start();
		QtConcurrent.run(pool, ()->{
			try {
				QThread.msleep(500);
				promise.addResult("Z");
				FutureHandler.fillString(promise);
				promise.addResult("E");
			}finally {
				promise.finish();
			}
		});
		future.waitForFinished();
        assertEquals(6, future.resultCount());
        assertEquals("Z", future.result());
        assertEquals("A", future.resultAt(1));
        assertEquals("B", future.resultAt(2));
        assertEquals("C", future.resultAt(3));
        assertEquals("D", future.resultAt(4));
        assertEquals("E", future.resultAt(5));
	}
	
	@Test
	@SuppressWarnings({ "unchecked", "rawtypes" })
    public void testPromiseToNativeCast_mismatching_type() {
		{
			QPromise promise = QPromise.createVoidPromise();
			QFuture future = promise.future();
			promise.start();
			QtConcurrent.run(pool, ()->{
				try {
					QThread.msleep(500);
					promise.addResult("Z");
				}catch(Throwable t) {
					promise.setException(t);
				}finally {
					promise.finish();
				}
			});
			QNoImplementationException e = assertThrows(QNoImplementationException.class, () -> future.waitForFinished());
			Assertions.assertEquals("addResult(T,int) not available for QPromise<void>.", e.getMessage());
		}
		
		{
			QPromise promise = QPromise.createVoidPromise();
			QFuture future = promise.future();
			promise.start();
			QtConcurrent.run(pool, ()->{
				try {
					QThread.msleep(500);
					FutureHandler.fillString(promise);
				}catch(Throwable t) {
					promise.setException(t);
				}finally {
					promise.finish();
				}
			});
			IllegalArgumentException e = assertThrows(IllegalArgumentException.class, () -> future.waitForFinished());
			Assertions.assertEquals("Cannot cast QPromise<void> to QPromise<QString>.", e.getMessage());
		}
		
		{
			QFutureInterface iface = FutureHandler.interfaceInt(); 
			QPromise promise = new QPromise(iface);
			QFuture future = promise.future();
			promise.start();
			QtConcurrent.run(pool, ()->{
				try {
					QThread.msleep(500);
					FutureHandler.fillString(promise);
				}catch(Throwable t) {
					promise.setException(t);
				}finally {
					promise.finish();
				}
			});
			IllegalArgumentException e = assertThrows(IllegalArgumentException.class, () -> future.waitForFinished());
			Assertions.assertEquals("Cannot cast QPromise<int> to QPromise<QString>.", e.getMessage());
		}
		
		{
			QFuture<Void> future = QtConcurrent.run(pool, (QPromise<Void> promise)->{
				try {
					QThread.msleep(500);
					((QPromise)promise).addResult("X");
				}catch(Throwable t) {
					promise.setException(t);
				}
			});
			QNoImplementationException e = assertThrows(QNoImplementationException.class, () -> future.waitForFinished());
			Assertions.assertEquals("addResult(T,int) not available for QPromise<void>.", e.getMessage());
		}
		
		{
			QFuture<Void> future = QtConcurrent.run(pool, (QPromise<Void> promise)->{
				try {
					QThread.msleep(500);
					FutureHandler.fillObject((QPromise)promise);
				}catch(Throwable t) {
					promise.setException(t);
				}
			});
			IllegalArgumentException e = assertThrows(IllegalArgumentException.class, () -> future.waitForFinished());
			Assertions.assertEquals("Cannot cast QPromise<void> to QPromise<QObject*>.", e.getMessage());
		}
		
		{
			QFuture<Void> future = QtConcurrent.run(pool, (QPromise<Void> promise)->{
				try {
					QThread.msleep(500);
					FutureHandler.fillInt((QPromise)promise);
				}catch(Throwable t) {
					promise.setException(t);
				}
			});
			IllegalArgumentException e = assertThrows(IllegalArgumentException.class, () -> future.waitForFinished());
			Assertions.assertEquals("Cannot cast QPromise<void> to QPromise<int>.", e.getMessage());
		}
		
		{
			QFuture<Void> future = QtConcurrent.run(pool, (QPromise<Void> promise)->{
				try {
					QThread.msleep(500);
					FutureHandler.fillVariant((QPromise)promise);
				}catch(Throwable t) {
					promise.setException(t);
				}
			});
			IllegalArgumentException e = assertThrows(IllegalArgumentException.class, () -> future.waitForFinished());
			Assertions.assertEquals("Cannot cast QPromise<void> to QPromise<QVariant>.", e.getMessage());
		}
	}
	
	@Test
    public void testJavaQFutureWithPromise() {
    	List<String> result = FutureHandler.returnInTheFuture(QtConcurrent.run((QPromise<String> promise)->{
    		QThread.msleep(200);
    		promise.addResult("testJavaQFuture1");
    		promise.addResult("testJavaQFuture2");
    	}));
    	Assertions.assertEquals(2, result.size());
    	Assertions.assertEquals("testJavaQFuture1", result.get(0));
    	Assertions.assertEquals("testJavaQFuture2", result.get(1));
    }
    
    @Test
    public void testSequentialJavaQFutureWithPromise() throws Throwable {
    	Throwable[] throwable = {null};
    	QThread thread = QThread.create(()->FutureHandler.returnSequentialInTheFuture(QtConcurrent.run((QPromise<String> promise)->{
    		try {
				promise.setProgressValueAndText(1, "sending: testSequentialJavaQFuture1");
				QThread.msleep(200);
				promise.suspendIfRequested();
				promise.addResult("testSequentialJavaQFuture1");
				promise.setProgressValueAndText(2, "sending: testSequentialJavaQFuture2");
				QThread.msleep(20);
				promise.suspendIfRequested();
				promise.addResult("testSequentialJavaQFuture2");
				promise.setProgressValueAndText(3, "sending: testSequentialJavaQFuture3");
				QThread.msleep(20);
				promise.suspendIfRequested();
				promise.addResult("testSequentialJavaQFuture3");
				promise.setProgressValueAndText(4, "sending: testSequentialJavaQFuture4");
				QThread.msleep(20);
				promise.suspendIfRequested();
				promise.addResult("testSequentialJavaQFuture4");
				promise.setProgressValueAndText(5, "sending: testSequentialJavaQFuture5");
				QThread.msleep(20);
				promise.suspendIfRequested();
				promise.addResult("testSequentialJavaQFuture5");
			} catch (Throwable e) {
				throwable[0] = e;
			}
    	})));
    	thread.start();
    	thread.join(120000);
    	try {
	    	Assertions.assertFalse(thread.isRunning(), "FutureHandler.returnSequentialInTheFuture does not return.");
	    	if(throwable[0]!=null)
	    		throw throwable[0];
    	}finally {
    		thread.interrupt();
    	}
    }
    
    @Test
    public void testExceptionJavaQFutureWithPromise() {
    	Assertions.assertThrows(RuntimeException.class, () -> {
	    	FutureHandler.throwInTheFuture(QtConcurrent.run((QPromise<String> promise)->{
	    		QThread.msleep(200);
	    		throw new RuntimeException();
	    	}));
    	});
    }
    
    @Test
    public void testSuspendingJavaQFuture() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		boolean[] isSuspending = {false};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(!promise.isSuspending() && (i++<30))
        			QThread.msleep(200);
        		isSuspending[0] = promise.isSuspending();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.suspendInTheFuture(promise.future());
    	Assertions.assertTrue(isSuspending[0]);
    }
    
	@Test
    public void testResumeJavaQFuture() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		promise.setSuspended(true);
		boolean[] isSuspended = {true};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(promise.isSuspended() && (i++<30))
        			QThread.msleep(200);
        		isSuspended[0] = promise.isSuspended();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.resumeInTheFuture(promise.future());
    	Assertions.assertFalse(isSuspended[0]);
    }
    
	@Test
    public void testSuspendingJavaQFuture_nested() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		boolean[] isSuspending = {false};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(!promise.isSuspending() && (i++<30))
        			QThread.msleep(200);
        		isSuspending[0] = promise.isSuspending();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.suspendInTheFuture(FutureHandler.forward(promise.future()));
    	Assertions.assertTrue(isSuspending[0]);
    }
    
	@Test
    public void testResumeJavaQFuture_nested() {
    	QFutureInterface<String> promise = new QFutureInterface<>();
		promise.reportStarted();
		promise.setSuspended(true);
		boolean[] isSuspended = {true};
    	QtConcurrent.run(()->{
    		try {
    			int i=0;
        		while(promise.isSuspended() && (i++<30))
        			QThread.msleep(200);
        		isSuspended[0] = promise.isSuspended();
    		}catch(Throwable e) {
    			promise.reportException(e);
    		}finally {
    			promise.reportFinished();
    		}
    	});
    	FutureHandler.resumeInTheFuture(FutureHandler.forward(promise.future()));
    	Assertions.assertFalse(isSuspended[0]);
    }
    
    @Test
    public void testStartFilteredReduced() {
        List<Integer> ints = new ArrayList<>();
        for (int i=0; i<COUNT*2; ++i)
            ints.add(i);

        QtConcurrent.ThreadEngineStarter<Integer> starter = QtConcurrent.startFilteredReduced(
        		QThreadPool.globalInstance(),
        		ints,
        		i->i >= COUNT,
        		(r, intermediate)->{
        			if(intermediate==null)
        				intermediate = 0;
        			if(r==null)
        				r = 0;
        			return r + intermediate;
        		}
        );

        QFuture<Integer> future = starter.startAsynchronously();
        future.waitForFinished();
        assertEquals(COUNT*2, ints.size());
        assertEquals(1, future.resultCount());

        int n=0;
        for (int i=COUNT; i<COUNT*2; ++i)
            n += i;

        assertNotNull(future.result());
        assertEquals(n, future.result().intValue());
    }
}
