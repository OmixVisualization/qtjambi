/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.autotests;

import java.lang.ref.WeakReference;
import java.util.function.IntUnaryOperator;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.QtObjectInterface;
import io.qt.core.QFunctionPointer;
import io.qt.core.QObject;

/**
 * Garbage collection of QFunctionPointer.of() step by step. On Android no function pointer created by of()
 * is collected (TestQFunctionPointer: testOfStdFunction fails, four tests skip with "not garbage collected"),
 * on the desktop platforms all are. Each test is one step, so the first failing one shows where the object is
 * kept alive: baseline plain Java object and QObject (also created on another thread), the kind of Java function,
 * invoking, dispose(), the Java function itself.
 * Every step prints a line "GC-DIAG <step>: collected=<true|false>".
 * The objects are created in separate methods, so that no local variable of the test keeps them.
 */
public class TestQFunctionPointerCollection extends ApplicationInitializer{

	@FunctionalInterface
	interface CallbackIntDiag extends QtObjectInterface{
		int invoke(int i);
	}

	/**
	 * The referent is read in a method of its own: ART's interpreter keeps every reference register of an
	 * interpreted frame as GC root, so a ref.get() in the waiting loop itself would keep the object alive.
	 */
	private static boolean isCleared(WeakReference<?> ref) {
		return ref.get()==null;
	}

	private static boolean collect(String step, WeakReference<?> ref) throws InterruptedException {
		for (int i = 0; i < 50 && !isCleared(ref); ++i) {
			ApplicationInitializer.runGCAndWaitForCleanup();
			Thread.sleep(20);
		}
		boolean collected = isCleared(ref);
		System.out.println("GC-DIAG " + step + ": collected=" + collected);
		return collected;
	}

	private static WeakReference<QObject> createQObject() {
		return new WeakReference<>(new QObject());
	}

	private static WeakReference<Object> createPlainObject() {
		return new WeakReference<>(new Object());
	}

	/** Creates the object in a thread of its own (on Android the tests run inside a native call of qtMainLoopThread). */
	private static <T> WeakReference<T> createOnOtherThread(java.util.function.Supplier<WeakReference<T>> factory) throws InterruptedException {
		@SuppressWarnings("unchecked")
		WeakReference<T>[] result = new WeakReference[1];
		Thread thread = new Thread(()->result[0] = factory.get());
		thread.start();
		thread.join();
		return result[0];
	}

	/** Baseline without QtJambi: if a plain Java object is not collected, the GC of the test is the problem. */
	@Test
	public void test0a_PlainObject() throws Throwable {
		Assertions.assertTrue(collect("0a Object", createPlainObject()), "plain Java object not collected");
	}

	@Test
	public void test0b_PlainObjectOtherThread() throws Throwable {
		Assertions.assertTrue(collect("0b Object (other thread)", createOnOtherThread(TestQFunctionPointerCollection::createPlainObject)), "plain Java object of another thread not collected");
	}

	/** If this one is collected while test1 is not, objects created on the test thread are kept by it. */
	@Test
	public void test1b_JavaOwnedQObjectOtherThread() throws Throwable {
		Assertions.assertTrue(collect("1b QObject (other thread)", createOnOtherThread(TestQFunctionPointerCollection::createQObject)), "Java owned QObject of another thread not collected");
	}

	@Test
	public void test2b_OfAnonymousClassOtherThread() throws Throwable {
		Assertions.assertTrue(collect("2b of(anonymous class) (other thread)", createOnOtherThread(TestQFunctionPointerCollection::createWithAnonymousClass)), "function pointer of another thread not collected");
	}

	private static WeakReference<QFunctionPointer> createWithAnonymousClass() {
		return new WeakReference<>(QFunctionPointer.of(CallbackIntDiag.class, new CallbackIntDiag() {
			@Override
			public int invoke(int i) {
				return i*2;
			}
		}));
	}

	private static WeakReference<QFunctionPointer> createWithLambda() {
		return new WeakReference<>(QFunctionPointer.of(CallbackIntDiag.class, i->i*3));
	}

	private static WeakReference<QFunctionPointer> createWithCapturingLambda(int factor) {
		return new WeakReference<>(QFunctionPointer.of(CallbackIntDiag.class, i->i*factor));
	}

	private static WeakReference<QFunctionPointer> createWithJavaUtilFunction() {
		return new WeakReference<>(QFunctionPointer.of(IntUnaryOperator.class, i->i*5));
	}

	private static WeakReference<QFunctionPointer> createAndInvoke() {
		QFunctionPointer fp = QFunctionPointer.of(CallbackIntDiag.class, i->i*6);
		Assertions.assertEquals(Integer.valueOf(12), fp.invoke(int.class, 2));
		return new WeakReference<>(fp);
	}

	private static WeakReference<QFunctionPointer> createAndDispose() {
		QFunctionPointer fp = QFunctionPointer.of(CallbackIntDiag.class, i->i*7);
		fp.dispose();
		return new WeakReference<>(fp);
	}

	/** [0]: the function pointer (disposed), [1]: its Java function */
	private static WeakReference<?>[] createDisposeAndTrackFunction() {
		CallbackIntDiag function = new CallbackIntDiag() {
			@Override
			public int invoke(int i) {
				return i*8;
			}
		};
		QFunctionPointer fp = QFunctionPointer.of(CallbackIntDiag.class, function);
		fp.dispose();
		return new WeakReference<?>[] {new WeakReference<>(fp), new WeakReference<>(function)};
	}

	/** [0]: the function pointer, [1]: its Java function */
	private static WeakReference<?>[] createAndTrackFunction() {
		CallbackIntDiag function = new CallbackIntDiag() {
			@Override
			public int invoke(int i) {
				return i*9;
			}
		};
		QFunctionPointer fp = QFunctionPointer.of(CallbackIntDiag.class, function);
		return new WeakReference<?>[] {new WeakReference<>(fp), new WeakReference<>(function)};
	}

	/** Baseline: a Java owned QObject; if it is not collected, the GC of the test is the problem. */
	@Test
	public void test1_JavaOwnedQObject() throws Throwable {
		Assertions.assertTrue(collect("1 QObject", createQObject()), "Java owned QObject not collected");
	}

	@Test
	public void test2_OfAnonymousClass() throws Throwable {
		Assertions.assertTrue(collect("2 of(anonymous class)", createWithAnonymousClass()), "function pointer of an anonymous class not collected");
	}

	@Test
	public void test3_OfLambda() throws Throwable {
		Assertions.assertTrue(collect("3 of(lambda)", createWithLambda()), "function pointer of a lambda not collected");
	}

	@Test
	public void test4_OfCapturingLambda() throws Throwable {
		Assertions.assertTrue(collect("4 of(capturing lambda)", createWithCapturingLambda(4)), "function pointer of a capturing lambda not collected");
	}

	@Test
	public void test5_OfJavaUtilFunction() throws Throwable {
		Assertions.assertTrue(collect("5 of(IntUnaryOperator)", createWithJavaUtilFunction()), "function pointer of an IntUnaryOperator not collected");
	}

	@Test
	public void test6_OfAfterInvoke() throws Throwable {
		Assertions.assertTrue(collect("6 of() + invoke()", createAndInvoke()), "invoked function pointer not collected");
	}

	/** If this one is collected while test2..test5 are not, the native side keeps the object until dispose(). */
	@Test
	public void test7_OfAfterDispose() throws Throwable {
		Assertions.assertTrue(collect("7 of() + dispose()", createAndDispose()), "disposed function pointer not collected");
	}

	/** Whether the Java function is kept as well: after dispose() nothing may hold it. */
	@Test
	public void test8_FunctionAfterDispose() throws Throwable {
		WeakReference<?>[] refs = createDisposeAndTrackFunction();
		boolean fpCollected = collect("8a of() + dispose(): function pointer", refs[0]);
		boolean functionCollected = collect("8b of() + dispose(): Java function", refs[1]);
		Assertions.assertTrue(fpCollected, "function pointer not collected");
		Assertions.assertTrue(functionCollected, "Java function not collected after dispose()");
	}

	/** Without dispose(): is the Java function kept even when the function pointer is collected (or vice versa)? */
	@Test
	public void test9_FunctionWithoutDispose() throws Throwable {
		WeakReference<?>[] refs = createAndTrackFunction();
		boolean fpCollected = collect("9a of(): function pointer", refs[0]);
		boolean functionCollected = collect("9b of(): Java function", refs[1]);
		Assertions.assertTrue(fpCollected, "function pointer not collected");
		Assertions.assertTrue(functionCollected, "Java function not collected");
	}
}
