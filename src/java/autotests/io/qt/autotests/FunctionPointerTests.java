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

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicIntegerArray;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QBitArray;
import io.qt.core.QByteArray;
import io.qt.core.QDate;
import io.qt.core.QDateTime;
import io.qt.core.QEasingCurve;
import io.qt.core.QLine;
import io.qt.core.QLineF;
import io.qt.core.QLocale;
import io.qt.core.QMargins;
import io.qt.core.QMarginsF;
import io.qt.core.QPoint;
import io.qt.core.QPointF;
import io.qt.core.QRect;
import io.qt.core.QRectF;
import io.qt.core.QSize;
import io.qt.core.QSizeF;
import io.qt.core.QTime;
import io.qt.core.QUrl;
import io.qt.core.QUuid;
import io.qt.core.QVariantAnimation;
import io.qt.internal.TestUtility;

/**
 * Native function pointers (qtjambi_function_pointer) with 4 compiled functions each,
 * so the tests overflow into the function pointer libraries in the compiled mode.
 * Subclasses select the mode before QtJambi is loaded:
 * {@link TestFunctionPointersAllocated} and {@link TestFunctionPointersCompiled}.
 */
public abstract class FunctionPointerTests extends ApplicationInitializer {

	static final int SIGNATURE_INTPTR = 0;      // qintptr(void*,qintptr) -> Generic2Function
	static final int SIGNATURE_DOUBLE = 1;      // double(void*,double) -> no library
	static final int SIGNATURE_INTERPOLATOR = 2;// QVariant(const void*,const void*,qreal) -> VariantInterpolatorFunction
	static final int SIGNATURE_INT64 = 3;       // qint64(int,qint64,int) -> Generic3Function on 64 bit, no library on 32 bit

	// more than the 4 compiled functions and more than the 128 functions of one library
	static final int MANY = 300;
	static final int ROUNDS = 3;

	// disjoint hash ranges per test, below 2^31 for 32-bit size_t
	static final long HASH_INTPTR = 0x10000000L;
	static final long HASH_DOUBLE = 0x20000000L;
	static final long HASH_INTERPOLATOR = 0x30000000L;
	static final long HASH_THREADS = 0x40000000L;
	static final long HASH_INT64 = 0x50000000L;

	static void check(int signature, int count, int rounds, long hashBase) {
		String error = TestUtility.checkFunctionPointers(signature, count, rounds, hashBase);
		Assertions.assertNull(error, error);
	}

	@Test
	public void testIntPtrSignature() {
		check(SIGNATURE_INTPTR, MANY, ROUNDS, HASH_INTPTR);
	}

	@Test
	public void testInterpolatorSignature() {
		check(SIGNATURE_INTERPOLATOR, MANY, ROUNDS, HASH_INTERPOLATOR);
	}

	@Test
	public void testFloatingPointSignatureWithinCompiledFunctions() {
		check(SIGNATURE_DOUBLE, 4, ROUNDS, HASH_DOUBLE);
	}

	@Test
	public void testInt64SignatureWithinCompiledFunctions() {
		check(SIGNATURE_INT64, 4, ROUNDS, HASH_INT64);
	}

	static boolean is32Bit() {
		return TestUtility.functionPointerSlotSize() < 8;
	}

	// one counter per registered interpolator
	static final AtomicIntegerArray interpolatorCalls = new AtomicIntegerArray(32);

	// Returns the end value already at progress < 0.5: differs from Qt's built-in
	// interpolators and from the start value Qt uses without interpolator.
	static <T> T pick(int index, T from, T to, double progress) {
		interpolatorCalls.incrementAndGet(index);
		return progress < 0.5 ? to : from;
	}

	/**
	 * QVariantAnimation.registerAnimationInterpolator creates the native interpolators with
	 * qtjambi_function_pointer<14, QVariant(const void*, const void*, qreal)>, one per meta type.
	 * 20 types exceed the 14 compiled functions: in the compiled mode the remaining ones come
	 * from VariantInterpolatorFunction, in the allocated mode all of them are thunks.
	 * Explicitly typed lambdas let QtJambi determine the meta type of each interpolator.
	 */
	@Test
	public void testRegisterAnimationInterpolator() {
		Object[][] values = {
			{new QPoint(1, 2), new QPoint(30, 40)},
			{new QPointF(1.5, 2.5), new QPointF(30.5, 40.5)},
			{new QSize(1, 2), new QSize(30, 40)},
			{new QSizeF(1.5, 2.5), new QSizeF(30.5, 40.5)},
			{new QRect(0, 0, 1, 2), new QRect(10, 10, 30, 40)},
			{new QRectF(0, 0, 1.5, 2.5), new QRectF(10, 10, 30.5, 40.5)},
			{new QLine(0, 0, 1, 2), new QLine(10, 10, 30, 40)},
			{new QLineF(0, 0, 1.5, 2.5), new QLineF(10, 10, 30.5, 40.5)},
			{new QMargins(1, 2, 3, 4), new QMargins(10, 20, 30, 40)},
			{new QMarginsF(1.5, 2.5, 3.5, 4.5), new QMarginsF(10.5, 20.5, 30.5, 40.5)},
			{"from", "to"},
			{new QByteArray("from"), new QByteArray("to")},
			{new QDate(2020, 1, 1), new QDate(2030, 12, 31)},
			{new QTime(1, 2, 3), new QTime(21, 22, 23)},
			{new QDateTime(new QDate(2020, 1, 1), new QTime(1, 2, 3)), new QDateTime(new QDate(2030, 12, 31), new QTime(21, 22, 23))},
			{new QUrl("https://from.example"), new QUrl("https://to.example")},
			{QUuid.createUuid(), QUuid.createUuid()},
			{new QBitArray(3), new QBitArray(7)},
			{new QEasingCurve(QEasingCurve.Type.InQuad), new QEasingCurve(QEasingCurve.Type.OutBounce)},
			{new QLocale(QLocale.Language.German), new QLocale(QLocale.Language.English)},
		};
		QVariantAnimation.registerAnimationInterpolator(QPoint.class, (QPoint f, QPoint t, double p) -> pick(0, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QPointF.class, (QPointF f, QPointF t, double p) -> pick(1, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QSize.class, (QSize f, QSize t, double p) -> pick(2, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QSizeF.class, (QSizeF f, QSizeF t, double p) -> pick(3, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QRect.class, (QRect f, QRect t, double p) -> pick(4, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QRectF.class, (QRectF f, QRectF t, double p) -> pick(5, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QLine.class, (QLine f, QLine t, double p) -> pick(6, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QLineF.class, (QLineF f, QLineF t, double p) -> pick(7, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QMargins.class, (QMargins f, QMargins t, double p) -> pick(8, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QMarginsF.class, (QMarginsF f, QMarginsF t, double p) -> pick(9, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(String.class, (String f, String t, double p) -> pick(10, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QByteArray.class, (QByteArray f, QByteArray t, double p) -> pick(11, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QDate.class, (QDate f, QDate t, double p) -> pick(12, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QTime.class, (QTime f, QTime t, double p) -> pick(13, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QDateTime.class, (QDateTime f, QDateTime t, double p) -> pick(14, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QUrl.class, (QUrl f, QUrl t, double p) -> pick(15, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QUuid.class, (QUuid f, QUuid t, double p) -> pick(16, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QBitArray.class, (QBitArray f, QBitArray t, double p) -> pick(17, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QEasingCurve.class, (QEasingCurve f, QEasingCurve t, double p) -> pick(18, f, t, p));
		QVariantAnimation.registerAnimationInterpolator(QLocale.class, (QLocale f, QLocale t, double p) -> pick(19, f, t, p));

		// evaluate after all registrations: each function pointer has to keep its own interpolator
		for (int i = 0; i < values.length; ++i) {
			QVariantAnimation animation = new QVariantAnimation();
			try {
				animation.setDuration(1000);
				animation.setStartValue(values[i][0]);
				animation.setEndValue(values[i][1]);
				animation.setCurrentTime(250);
				Object current = animation.currentValue();
				Assertions.assertEquals(values[i][1], current, "interpolator #" + i + " for " + values[i][1].getClass().getSimpleName());
				Assertions.assertTrue(interpolatorCalls.get(i) > 0, "interpolator #" + i + " for " + values[i][1].getClass().getSimpleName() + " not called");
			} finally {
				animation.dispose();
			}
		}
	}

	/**
	 * Registering again for the same meta type has to replace the interpolator:
	 * the native function pointer for the meta type stays, its callable changes.
	 */
	@Test
	public void testReplaceAnimationInterpolator() {
		QVariantAnimation.registerAnimationInterpolator(QVariantAnimation.IntInterpolator.interpolate());
		QVariantAnimation animation = new QVariantAnimation();
		try {
			animation.setDuration(1000);
			animation.setStartValue(0);
			animation.setEndValue(100);
			animation.setCurrentTime(250);
			Assertions.assertEquals(25, animation.currentValue());
			QVariantAnimation.registerAnimationInterpolator((int from, int to, double progress) -> -1);
			animation.setCurrentTime(500);
			Assertions.assertEquals(-1, animation.currentValue());
			QVariantAnimation.registerAnimationInterpolator((int from, int to, double progress) -> -2);
			animation.setCurrentTime(750);
			Assertions.assertEquals(-2, animation.currentValue());
		} finally {
			animation.dispose();
		}
		// generic interpolators of the same meta type
		QVariantAnimation.registerAnimationInterpolator(QSize.class, (QSize f, QSize t, double p) -> new QSize(1, 1));
		QVariantAnimation.registerAnimationInterpolator(QSize.class, (QSize f, QSize t, double p) -> new QSize(2, 2));
		animation = new QVariantAnimation();
		try {
			animation.setDuration(1000);
			animation.setStartValue(new QSize(0, 0));
			animation.setEndValue(new QSize(10, 10));
			animation.setCurrentTime(250);
			Assertions.assertEquals(new QSize(2, 2), animation.currentValue());
		} finally {
			animation.dispose();
		}
	}

	@Test
	public void testConcurrentCreation() throws InterruptedException {
		final int threadCount = 8;
		List<String> errors = Collections.synchronizedList(new ArrayList<>());
		List<Thread> threads = new ArrayList<>();
		for (int t = 0; t < threadCount; ++t) {
			final long hashBase = HASH_THREADS + t * 0x100000L;
			Thread thread = new Thread(() -> {
				try {
					for (int signature : new int[] {SIGNATURE_INTPTR, SIGNATURE_INTERPOLATOR}) {
						String error = TestUtility.checkFunctionPointers(signature, 100, 5, hashBase + signature * 0x10000L);
						if (error != null)
							errors.add(error);
					}
				} catch (Throwable e) {
					errors.add(String.valueOf(e));
				}
			}, "FunctionPointerTest-" + t);
			threads.add(thread);
			thread.start();
		}
		for (Thread thread : threads) {
			thread.join(120000);
			Assertions.assertFalse(thread.isAlive(), thread.getName() + " does not terminate");
		}
		Assertions.assertTrue(errors.isEmpty(), String.valueOf(errors));
	}
}
