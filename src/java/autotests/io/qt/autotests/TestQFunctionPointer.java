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

import java.lang.ref.WeakReference;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QNativePointer;
import io.qt.QUnsuccessfulInvocationException;
import io.qt.QtMetaType;
import io.qt.QtObjectInterface;
import io.qt.QtReferenceType;
import io.qt.autotests.generated.FunctionalTest;
import io.qt.autotests.generated.General;
import io.qt.core.QDir;
import io.qt.core.QEasingCurve;
import io.qt.core.QFunctionPointer;
import io.qt.core.QGenericArgument;
import io.qt.core.QLineF;
import io.qt.core.QList;
import io.qt.core.QMap;
import io.qt.core.QMetaType;
import io.qt.core.QObject;
import io.qt.core.QPoint;
import io.qt.core.QPointF;
import io.qt.core.QRect;
import io.qt.core.QRectF;
import io.qt.core.QSize;
import io.qt.core.QStringList;
import io.qt.core.Qt;
import io.qt.internal.TestUtility;
import io.qt.gui.QColor;
import io.qt.gui.QFont;

public class TestQFunctionPointer extends ApplicationInitializer{
	
	
	@Test
    public void testFunctionExtraction() {
		List<QEasingCurve.EasingFunction> list = new ArrayList<>();
		
		QEasingCurve c = new QEasingCurve();
		for (int i = 0; i < 5; ++i) {
			int _i = i;
			QEasingCurve.EasingFunction f = d->d/(_i+1);
			c.setCustomType(f);
			Assertions.assertEquals(0.2/(_i+1), c.valueForProgress(0.2), 0.001);
			list.add(f);
		}
		c.dispose();
		
		for (int i = list.size()-1; i >= 0; --i) {
			list.get(i).dispose();
		}
		list.clear();
	}
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
//		System.out.println("                            char.class.hashCode(): "+char.class.hashCode());
//		System.out.println("              System.identityHashCode(char.class): "+System.identityHashCode(char.class));
//		System.out.println("              QMessageLogContext.class.hashCode(): "+QMessageLogContext.class.hashCode());
//		System.out.println("System.identityHashCode(QMessageLogContext.class): "+System.identityHashCode(QMessageLogContext.class));
		ApplicationInitializer.testDispose();
	}
	
	@FunctionalInterface
	interface Fun30 extends QtObjectInterface{
		@QtMetaType(type=QMetaType.Type.QVariantList)
		QList<Object> invoke(String s, QObject o, long j, short i16, double d, @QtReferenceType(isConst=true) QColor color, @QtReferenceType(isConst=true) QStringList list, QRectF rect, QFont font);
	}
	
	@FunctionalInterface
	interface UnknownFunction1 extends QtObjectInterface{
		void invoke(int i);
	}
	
	@FunctionalInterface
	interface Fun53 extends QtObjectInterface{
		void invoke(UnknownFunction1 fun);
		default void defaultMethod(){
			System.out.println("defaultMethod()");
		}
	}
	
	@FunctionalInterface
	interface UnknownFunction2 extends QtObjectInterface{
		long invoke(double d, int i, @QtReferenceType(isConst=true) QColor color, Qt.Alignment a);
	}
	
	@FunctionalInterface
	interface Fun54 extends QtObjectInterface{
		long invoke(UnknownFunction2 fun);
	}
	
	@FunctionalInterface
	interface UnknownFunction3 extends QtObjectInterface{
		UnknownFunction1 invoke(UnknownFunction2 fun2);
	}
	
	@FunctionalInterface
	interface Fun55 extends QtObjectInterface{
		UnknownFunction1 invoke(UnknownFunction3 fun);
	}
	
	@FunctionalInterface
	interface PrintF extends QtObjectInterface{
		void printf(byte[] format, Object...values);
		
		default void printf(String format, Object...values) {
			printf((format+'\0').getBytes(), values);
		}
	}
	
	@SuppressWarnings("deprecation")
	@Test
    public void testSingleParamFunctions() throws Throwable {
    	QObject obj = new QObject();
    	obj.setObjectName("QObject Test");
    	QFunctionPointer fp = FunctionalTest.getFunction(0);
    	fp.invoke();
    	assertArguments("Hello World!");
    	fp = FunctionalTest.getFunction(1);
    	fp.invoke(12345);
    	assertArguments(12345L);
    	fp = FunctionalTest.getFunction(2);
    	fp.invoke(false);
    	assertArguments(false);
    	fp.invoke(true);
    	assertArguments(true);
    	fp = FunctionalTest.getFunction(3);
    	fp.invoke(2.5);
    	assertArguments(2.5);
    	fp = FunctionalTest.getFunction(4);
    	fp.invoke(3.5f);
    	assertArguments(3.5f);
    	fp = FunctionalTest.getFunction(5);
    	fp.invoke('F');
    	assertArguments("F");
    	fp = FunctionalTest.getFunction(6);
    	fp.invoke("String Test");
    	assertArguments("String Test");
    	fp = FunctionalTest.getFunction(7);
    	fp.invoke(QGenericArgument.of("String& Test").asConstRef());
    	assertArguments("String& Test");
    	fp = FunctionalTest.getFunction(8);
    	fp.invoke(obj);
    	assertArguments("QObject Test");
    	fp = FunctionalTest.getFunction(9);
    	fp.invoke((Object)null);
    	assertArguments("null");
    	fp = FunctionalTest.getFunction(10);
    	fp.invoke(QGenericArgument.defaultOf(new QMetaType(QMetaType.type("JNIEnv*"))));
    	// a JNIEnv* parameter always receives the JNI environment of the calling thread
    	assertJNIEnvArgument(FunctionalTest.lastArguments(), 0);
    	fp = FunctionalTest.getFunction(46);
    	fp.invoke(QMap.of("Rect1", new QRect(6,6,2,1)));
    	assertArguments(1L, new QRect(6,6,2,1));
    	{
    		Map<String,QRect> arg = new TreeMap<>();
    		arg.put("Rect1", new QRect(6,6,2,1));
    		fp.invoke(QGenericArgument.of(arg).as(QMetaType.fromType(QMap.class, QMetaType.fromType(String.class), QMetaType.fromType(QRect.class))));
    		assertArguments(1L, new QRect(6,6,2,1));
    	}
    	fp = FunctionalTest.getFunction(47);
    	fp.invoke(QGenericArgument.of(QMap.of("Rect1", new QRect(6,6,2,1))).asConstRef());
    	assertArguments(1L, new QRect(6,6,2,1));
	}

	// compares the arguments recorded by the last void test function
	private static void assertArguments(Object... expected) {
		Assertions.assertEquals(Arrays.asList(expected), new ArrayList<>(FunctionalTest.lastArguments()));
	}

	// the recorded JNIEnv* argument (as Long) is the non-null JNI environment
	private static void assertJNIEnvArgument(List<Object> arguments, int index) {
		Assertions.assertTrue(arguments.size()>index, "too few arguments: "+arguments);
		Assertions.assertInstanceOf(Long.class, arguments.get(index), "JNIEnv* expected: "+arguments.get(index));
		Assertions.assertNotEquals(0L, arguments.get(index));
	}

	// printf follows LC_NUMERIC of the C runtime (e.g. decimal comma with a German locale)
	private static String withDecimalPoint(Object text) {
		return String.valueOf(text).replaceAll("(\\d),(\\d)", "$1.$2");
	}

	@Test
    public void testReferenceAndValueParamFunctions() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(38);
		fp.invoke(QGenericArgument.of(QDir.current()).asConstRef());
		assertArguments(QDir.current().path());
		fp = FunctionalTest.getFunction(39);
		fp.invoke(QGenericArgument.of(new QColor(Qt.GlobalColor.blue)).asConstRef());
		assertArguments(new QColor(Qt.GlobalColor.blue).name(QColor.NameFormat.HexArgb));
		fp = FunctionalTest.getFunction(40);
		QColor color = new QColor(Qt.GlobalColor.red);
		fp.invoke(QGenericArgument.of(color).asRef());
		assertArguments(new QColor(Qt.GlobalColor.red).name(QColor.NameFormat.HexArgb));
		Assertions.assertEquals(new QColor(Qt.GlobalColor.darkMagenta), color);
		fp = FunctionalTest.getFunction(41);
		fp.invoke(QGenericArgument.of(new QRect(1,2,3,4)).asConstRef());
		assertArguments(new QRect(1,2,3,4));
		fp = FunctionalTest.getFunction(42);
		fp.invoke(new QRect(5,6,7,8));
		assertArguments(new QRect(5,6,7,8));
		fp = FunctionalTest.getFunction(43);
		fp.invoke(QDir.current());
		assertArguments(QDir.current().path());
	}

	@Test
    public void testManyArgumentsFunctions() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(56);
		Assertions.assertEquals(1.5*1 + 2.5*2 + 3.5*3 + 4.5*4 + 5.5*5 + 6.5*6 + 7.5*7 + 8.5*8 + 9.5*9 + 10.5*10,
				fp.invoke(double.class, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5, 10.5), 1e-9);
		fp = FunctionalTest.getFunction(57);
		Assertions.assertEquals(Long.valueOf(1L*1 + 2000000000000L*2 + 3L*3 + 4000000000000L*4 + 5L*5 + 6000000000000L*6 + 7L*7 + 8000000000000L*8 + 9L*9),
				fp.invoke(long.class, 1, 2000000000000L, 3, 4000000000000L, 5, 6000000000000L, 7, 8000000000000L, 9));
		fp = FunctionalTest.getFunction(58);
		Assertions.assertEquals(mixedSum(1, 1.5, 2, 2.5f, 3L, 3.5, (short)4, 4.5f, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5),
				fp.invoke(double.class, 1, 1.5, 2, 2.5f, 3L, 3.5, (short)4, 4.5f, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5), 1e-9);
		fp = FunctionalTest.getFunction(37);
		fp.invoke('A', 1, 2, 3L /*long long: 64 bit on 32-bit ABIs too*/, Qt.GlobalColor.blue, Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignLeading));
		assertArguments(65L, 1L, 2L, 3L, (long)Qt.GlobalColor.blue.value(), (long)Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignLeading).value());
	}

	static double mixedSum(int a1, double a2, int a3, float a4, long a5, double a6, short a7, float a8, int a9, double a10,
			int a11, double a12, int a13, double a14, int a15, double a16, int a17, double a18, int a19, double a20) {
		return a1*1 + a2*2 + a3*3 + a4*4.0 + a5*5.0 + a6*6 + a7*7 + a8*8.0 + a9*9 + a10*10
				+ a11*11 + a12*12 + a13*13 + a14*14 + a15*15 + a16*16 + a17*17 + a18*18 + a19*19 + a20*20;
	}

	@Test
    public void testStructFunctions() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(59);
		Assertions.assertEquals(new QPointF(1.25, -2.5), fp.invoke(QPointF.class, 1.25, -2.5));
		fp = FunctionalTest.getFunction(60);
		Assertions.assertEquals(new QRectF(2,4,3,4), fp.invoke(QRectF.class, new QRectF(1,2,3,4)));
		fp = FunctionalTest.getFunction(61);
		Assertions.assertEquals(new QPoint(-6,8), fp.invoke(QPoint.class, new QPoint(-3,4)));
		fp = FunctionalTest.getFunction(62);
		Assertions.assertEquals(new QSize(11,22), fp.invoke(QSize.class, new QSize(1,2), new QSize(10,20)));
		fp = FunctionalTest.getFunction(63);
		Assertions.assertEquals(new QRect(1+6,2+15,3,4), fp.invoke(QRect.class, 1, 2, 3, 4, 5, 6, new QRect(1,2,3,4)));
		fp = FunctionalTest.getFunction(64);
		Assertions.assertEquals(new QRectF(0.5+10,1.5+26,3,4), fp.invoke(QRectF.class, 1., 2., 3., 4., 5., 6., 7., 8., new QRectF(0.5,1.5,3,4)));
		fp = FunctionalTest.getFunction(65);
		Assertions.assertEquals(new QLineF(1,2,3,4), fp.invoke(QLineF.class, new QPointF(1,2), new QPointF(3,4)));
		fp = FunctionalTest.getFunction(66);
		{
			@SuppressWarnings("unchecked")
			QMap<String,QRect> result = fp.invoke(QGenericArgument.returning(QMap.class, QMetaType.fromType(String.class), QMetaType.fromType(QRect.class)), QMap.of("Rect1", new QRect(6,6,2,1)));
			Assertions.assertEquals(2, result.size());
			Assertions.assertEquals(new QRect(6,6,2,1), result.get("Rect1"));
			Assertions.assertEquals(new QRect(1,2,3,4), result.get("Added"));
		}
		fp = FunctionalTest.getFunction(67);
		Assertions.assertEquals("abc42def", fp.invoke(String.class, "abc", 42, QGenericArgument.of("def").asConstRef()));
	}
	
	@SuppressWarnings("deprecation")
	@Test
    public void testMultipleParamsFunctions() throws Throwable {
    	QObject obj = new QObject();
    	obj.setObjectName("QObject Test");
		QFunctionPointer fp = FunctionalTest.getFunction(11);
    	fp.invoke((byte)7, 12345);
    	assertArguments(7L, 12345L);
    	fp = FunctionalTest.getFunction(12);
    	fp.invoke((byte)0, true);
    	assertArguments(0L, true);
    	fp = FunctionalTest.getFunction(13);
    	fp.invoke(-3, Math.PI);
    	assertArguments(-3L, Math.PI);
    	fp = FunctionalTest.getFunction(14);
    	fp.invoke(25L, (float)Math.PI);
    	assertArguments(25L, (float)Math.PI);
    	fp = FunctionalTest.getFunction(15);
    	fp.invoke((byte)0, 'P');
    	assertArguments(0L, "P");
    	fp = FunctionalTest.getFunction(16);
    	fp.invoke((byte)0, "String Test 2");
    	assertArguments(0L, "String Test 2");
    	fp = FunctionalTest.getFunction(17);
    	fp.invoke((byte)0, QGenericArgument.of("String& Test 2").asConstRef());
    	assertArguments(0L, "String& Test 2");
    	fp = FunctionalTest.getFunction(18);
    	obj.setObjectName("QObject Test 2");
    	fp.invoke((byte)0, obj);
    	assertArguments(0L, "QObject Test 2");
    	fp = FunctionalTest.getFunction(19);
    	fp.invoke((byte)0, null);
    	assertArguments(0L, "null");
    	fp = FunctionalTest.getFunction(20);
    	fp.invoke((byte)0, QGenericArgument.defaultOf(new QMetaType(QMetaType.type("JNIEnv*"))));
    	{
    		List<Object> arguments = new ArrayList<>(FunctionalTest.lastArguments());
    		Assertions.assertEquals(0L, arguments.get(0));
    		assertJNIEnvArgument(arguments, 1);
    	}
    	fp = FunctionalTest.getFunction(37);
    	fp.invoke('A', 1, 2, 3L /*long long: 64 bit on 32-bit ABIs too*/, Qt.GlobalColor.blue, Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignLeading));
    	assertArguments(65L, 1L, 2L, 3L, (long)Qt.GlobalColor.blue.value(), (long)Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignLeading).value());
    	ApplicationInitializer.runGC();
	}
	
	@Test
    public void testReturningFunctions_int() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(21);
    	Assertions.assertEquals((Object)12345, fp.invoke(int.class, 12345));
	}
	
	@Test
    public void testReturningFunctions_boolean() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(22);
    	Assertions.assertEquals((Object)false, fp.invoke(boolean.class, false));
	}
	
	@Test
    public void testReturningFunctions_double() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(23);
    	Assertions.assertEquals((Object)7.5, fp.invoke(double.class, 7.5));
	}
	
	@Test
    public void testReturningFunctions_float() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(24);
    	Assertions.assertEquals((Object)9.5f, fp.invoke(float.class, 9.5f));
	}
	
	@Test
    public void testReturningFunctions_char() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(35);
    	try {
			QMetaType.Type char16 = QMetaType.Type.valueOf("Char16");
			Assertions.assertEquals((Object)'Z', fp.invoke(QGenericArgument.returning(new QMetaType(char16)), 'Z'));
			fp = FunctionalTest.getFunction(36);
			Assertions.assertEquals((Object)'Q', fp.invoke(QGenericArgument.returning(new QMetaType(char16)), 'Q'));
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			e.printStackTrace();
		}
	}
	
	@Test
    public void testReturningFunctions_QChar() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(25);
    	Assertions.assertEquals((Object)'W', fp.invoke(char.class, 'W'));    	
	}
	
	@Test
    public void testReturningFunctions_flags() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(45);
    	Assertions.assertEquals(Qt.AlignmentFlag.AlignVCenter.combined(Qt.AlignmentFlag.AlignJustify), fp.invoke(Qt.Alignment.class));
    	fp = FunctionalTest.getFunction(32);
    	Assertions.assertEquals(Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignBottom), fp.invoke(Qt.Alignment.class, Qt.AlignmentFlag.AlignTop.combined(Qt.AlignmentFlag.AlignBottom)));
	}
	
	@Test
    public void testReturningFunctions_enum() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(31);
    	Assertions.assertEquals(Qt.AlignmentFlag.AlignBottom, fp.invoke(Qt.AlignmentFlag.class, Qt.AlignmentFlag.AlignBottom));
	}
	
	@Test
    public void testReturningFunctions_functionpointer() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(52);
    	{
    		QFunctionPointer arg = FunctionalTest.getFunction(0);
    		QFunctionPointer result = fp.invoke(QFunctionPointer.class, arg);
    		result.invoke();
    		QNativePointer argNP = QNativePointer.fromObject(arg);
    		QNativePointer resultNP = QNativePointer.fromObject(result);
    		Assertions.assertEquals(argNP.pointerValue().pointer(), resultNP.pointerValue().pointer());
    	}
	}
	
	@Test
    public void testReturningFunctions_pointer() throws Throwable {
		QObject obj = new QObject();
    	obj.setObjectName("QObject Test");
    	QFunctionPointer fp;
    	fp = FunctionalTest.getFunction(28);
    	Assertions.assertEquals(obj, fp.invoke(QObject.class, obj));
	}
	
	@Test
    public void testStructReturningFunctions() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(34);
    	Object variant = new Object();
    	Assertions.assertEquals(variant, fp.invoke(QGenericArgument.<Object>returning(new QMetaType(QMetaType.Type.QVariant)), QGenericArgument.of(variant).as(new QMetaType(QMetaType.Type.QVariant)).asConstRef()));
		QObject obj = new QObject();
    	obj.setObjectName("QObject Test");
    	fp = FunctionalTest.getFunction(26);
    	Assertions.assertEquals("String Test 3", fp.invoke(String.class, "String Test 3"));
    	fp = FunctionalTest.getFunction(27);
    	Assertions.assertEquals("String& Test 3", fp.invoke(String.class, QGenericArgument.of("String& Test 3").asConstRef()));
    	fp = FunctionalTest.getFunction(29);
    	Assertions.assertEquals(new QColor(Qt.GlobalColor.darkBlue), fp.invoke(QColor.class));
    	fp = FunctionalTest.getFunction(44);
    	Assertions.assertEquals(new QRect(8,2,4,9), fp.invoke(QRect.class));
    	fp = FunctionalTest.getFunction(33);
    	Assertions.assertEquals(QDir.current(), fp.invoke(QDir.class, QGenericArgument.of(QDir.current()).asConstRef()));
		fp = FunctionalTest.getFunction(30);
    	{
    		QFont font = new QFont("Arial", 15);
	    	@SuppressWarnings("rawtypes")
			QList result = fp.invoke(QGenericArgument.returning(QList.class, new QMetaType(QMetaType.Type.QVariant)),
	    			"MultiString",
	    			obj,
	    			90000L,
	    			(short)897,
	    			6.666,
	    			QGenericArgument.of(new QColor(Qt.GlobalColor.blue)).asConstRef(),
	    			QGenericArgument.of(Arrays.asList("A", "B", "C")).as(new QMetaType(QMetaType.Type.QStringList)).asConstRef(),
	    			new QRectF(5,5,2,2),
	    			font
	    			);
	    	Assertions.assertEquals(9, result.size());
	    	Assertions.assertEquals("MultiString", result.get(0));
	    	Assertions.assertEquals(obj, result.get(1));
			Assertions.assertEquals(90000L, result.get(2));
			Assertions.assertEquals((short)897, result.get(3));
			Assertions.assertEquals(6.666, result.get(4));
			Assertions.assertEquals(new QColor(Qt.GlobalColor.blue), result.get(5));
			Assertions.assertEquals(new QStringList("A", "B", "C"), result.get(6));
			Assertions.assertEquals(new QRectF(5,5,2,2), result.get(7));
			Assertions.assertEquals(font, result.get(8));
    	}
	}
	
	@Test
    public void testArrayFunctions() throws Throwable {
		QFunctionPointer fp;
		{
        	fp = FunctionalTest.getFunction(48);
        	String arg[] = {"Argument"};
        	fp.invoke((Object)arg);
        	assertArguments("Argument");
        	Assertions.assertEquals("Test", arg[0]);
    	}
    	{
        	fp = FunctionalTest.getFunction(49);
        	int arg[] = {9,8,7,6,5,4,3,2,1};
        	fp.invoke(arg, arg.length);
        	for (int i = 0; i < arg.length; i++) {
        		Assertions.assertEquals(i, arg[i]);
			}
    	}
    	{
        	fp = FunctionalTest.getFunction(50);
        	QRectF arg[] = {new QRectF(5,5,5,5), new QRectF(5,5,5,5)};
        	fp.invoke(arg, arg.length);
        	for (int i = 0; i < arg.length; i++) {
        		Assertions.assertEquals(new QRectF(0,0,i+1,i*2+1), arg[i]);
			}
    	}
	}
	
	@Test
    public void testVariadicFunction() throws Throwable {
    	QFunctionPointer fp = FunctionalTest.getFunction(51);
    	fp.invoke(("print text: %s, integer: %d, double: %f ...\n\0").getBytes(), QGenericArgument.of("string\0".getBytes()).asVariadic(), 555, 9.8163);
    	{
    		List<Object> arguments = new ArrayList<>(FunctionalTest.lastArguments());
    		Assertions.assertEquals(1, arguments.size());
    		Assertions.assertEquals("print text: string, integer: 555, double: 9.816300 ...\n", withDecimalPoint(arguments.get(0)));
    	}
	}

	@Test
    public void testVariadicPromotion() throws Throwable {
		// float -> double, short and char -> int
    	QFunctionPointer fp = FunctionalTest.getFunction(68);
    	Assertions.assertEquals("1.500000|-7|65|123456789012|x",
    			withDecimalPoint(fp.invoke(String.class, ("%f|%d|%d|%lld|%s\0").getBytes(), QGenericArgument.of(1.5f).asVariadic(), (short)-7, (byte)65, 123456789012L, "x\0".getBytes())));
	}

	@FunctionalInterface
	interface CallbackDoubleFloat extends QtObjectInterface{
		double invoke(double d, float f);
	}

	@FunctionalInterface
	interface Fun69 extends QtObjectInterface{
		double invoke(CallbackDoubleFloat function);
	}

	@FunctionalInterface
	interface CallbackFloat extends QtObjectInterface{
		float invoke(float f);
	}

	@FunctionalInterface
	interface Fun70 extends QtObjectInterface{
		float invoke(CallbackFloat function);
	}

	@FunctionalInterface
	interface CallbackRectF extends QtObjectInterface{
		QRectF invoke(QRectF r);
	}

	@FunctionalInterface
	interface Fun71 extends QtObjectInterface{
		QRectF invoke(CallbackRectF function);
	}

	@FunctionalInterface
	interface CallbackPointF extends QtObjectInterface{
		QPointF invoke(QPointF p, QPoint q);
	}

	@FunctionalInterface
	interface Fun72 extends QtObjectInterface{
		QPointF invoke(CallbackPointF function);
	}

	@FunctionalInterface
	interface CallbackString extends QtObjectInterface{
		String invoke(String a, @QtReferenceType(isConst=true) String b);
	}

	@FunctionalInterface
	interface Fun73 extends QtObjectInterface{
		String invoke(CallbackString function);
	}

	@FunctionalInterface
	interface CallbackMap extends QtObjectInterface{
		QMap<String,QRect> invoke(QMap<String,QRect> map);
	}

	@FunctionalInterface
	interface Fun74 extends QtObjectInterface{
		QMap<String,QRect> invoke(CallbackMap function);
	}

	@FunctionalInterface
	interface CallbackMixed extends QtObjectInterface{
		double invoke(int a1, double a2, int a3, float a4, long a5, double a6, short a7, float a8, int a9, double a10,
				int a11, double a12, int a13, double a14, int a15, double a16, int a17, double a18, int a19, double a20);
	}

	@FunctionalInterface
	interface Fun75 extends QtObjectInterface{
		double invoke(CallbackMixed function);
	}

	@FunctionalInterface
	interface CallbackIntegers extends QtObjectInterface{
		long invoke(int a1, long a2, int a3, long a4, int a5, long a6, int a7, long a8, int a9);
	}

	@FunctionalInterface
	interface Fun76 extends QtObjectInterface{
		long invoke(CallbackIntegers function);
	}

	@FunctionalInterface
	interface CallbackInt extends QtObjectInterface{
		int invoke(int i);
	}

	@FunctionalInterface
	interface Fun77 extends QtObjectInterface{
		long invoke(CallbackInt function, int threadCount);
	}

	@FunctionalInterface
	interface Fun78 extends QtObjectInterface{
		int invoke(CallbackInt function);
	}

	@FunctionalInterface
	interface RunnableFunction extends QtObjectInterface{
		void invoke();
	}

	@FunctionalInterface
	interface Fun79 extends QtObjectInterface{
		long invoke(RunnableFunction function);
	}

	@Test
    public void testCallbackFloatingPoint() throws Throwable {
		Fun69 fun69 = FunctionalTest.getFunction(69).cast(Fun69.class);
		double[] received = {0, 0};
		Assertions.assertEquals(1.25*2.5+0.125, fun69.invoke((d,f)->{
			received[0] = d;
			received[1] = f;
			return d*f+0.125;
		}), 1e-9);
		Assertions.assertEquals(1.25, received[0], 0);
		Assertions.assertEquals(2.5, received[1], 0);
		Fun70 fun70 = FunctionalTest.getFunction(70).cast(Fun70.class);
		Assertions.assertEquals(3.5f*2, fun70.invoke(f->f*2), 0);
	}

	@Test
    public void testCallbackStructs() throws Throwable {
		// value type parameters of functional interfaces need type annotations (not on Android)
		Assumptions.assumeTrue(General.internalAccess.useAnnotatedType(), "type annotations required");
		Fun71 fun71 = FunctionalTest.getFunction(71).cast(Fun71.class);
		QRectF[] receivedRect = {null};
		Assertions.assertEquals(new QRectF(10,20,30,40), fun71.invoke(r->{
			receivedRect[0] = r.clone();
			return new QRectF(10,20,30,40);
		}));
		Assertions.assertEquals(new QRectF(1,2,3,4), receivedRect[0]);
		Fun72 fun72 = FunctionalTest.getFunction(72).cast(Fun72.class);
		Assertions.assertEquals(new QPointF(0.5+3, 1.5+4), fun72.invoke((p,q)->new QPointF(p.x()+q.x(), p.y()+q.y())));
		Fun73 fun73 = FunctionalTest.getFunction(73).cast(Fun73.class);
		Assertions.assertEquals("abc+def", fun73.invoke((a,b)->a+"+"+b));
		Fun74 fun74 = FunctionalTest.getFunction(74).cast(Fun74.class);
		QMap<String,QRect> result = fun74.invoke(map->{
			Assertions.assertEquals(1, map.size());
			Assertions.assertEquals(new QRect(6,6,2,1), map.get("Rect1"));
			QMap<String,QRect> copy = map.clone();
			copy.insert("Callback", new QRect(9,8,7,6));
			return copy;
		});
		Assertions.assertEquals(2, result.size());
		Assertions.assertEquals(new QRect(6,6,2,1), result.get("Rect1"));
		Assertions.assertEquals(new QRect(9,8,7,6), result.get("Callback"));
	}

	@Test
    public void testCallbackManyArguments() throws Throwable {
		Fun75 fun75 = FunctionalTest.getFunction(75).cast(Fun75.class);
		Assertions.assertEquals(mixedSum(1, 1.5, 2, 2.5f, 3L, 3.5, (short)4, 4.5f, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5),
				fun75.invoke(TestQFunctionPointer::mixedSum), 1e-9);
		Fun76 fun76 = FunctionalTest.getFunction(76).cast(Fun76.class);
		Assertions.assertEquals(1L*1 + 2000000000000L*2 + 3L*3 + 4000000000000L*4 + 5L*5 + 6000000000000L*6 + 7L*7 + 8000000000000L*8 + 9L*9,
				fun76.invoke((a1,a2,a3,a4,a5,a6,a7,a8,a9)->a1*1L + a2*2 + a3*3L + a4*4 + a5*5L + a6*6 + a7*7L + a8*8 + a9*9L));
	}

	@Test
    public void testCallbackFromNativeThreads() throws Throwable {
		Fun77 fun77 = FunctionalTest.getFunction(77).cast(Fun77.class);
		Assertions.assertEquals(2*(1+2+3+4+5+6+7+8), fun77.invoke(i->i*2, 8));
	}

	@Test
    public void testCallbackException() throws Throwable {
		Fun78 fun78 = FunctionalTest.getFunction(78).cast(Fun78.class);
		// the exception does not cross the native frames: reported, the caller gets the default value
		Assertions.assertEquals(0, fun78.invoke(i->{ throw new RuntimeException("expected exception in callback"); }));
		Assertions.assertEquals(6, fun78.invoke(i->i+1));
	}

	@Test
    public void testManyCallbacks() throws Throwable {
		Fun78 fun78 = FunctionalTest.getFunction(78).cast(Fun78.class);
		for (int round = 0; round < 3; ++round) {
			for (int i = 0; i < 300; ++i) {
				int k = i;
				Assertions.assertEquals(5+k, fun78.invoke(x->x+k));
			}
			// released closures are reused in the next round
			ApplicationInitializer.runGC();
		}
		CallbackInt callback = x->x*3;
		Assertions.assertEquals(15, fun78.invoke(callback));
		callback.dispose();
		Assertions.assertEquals(20, fun78.invoke(x->x*4));
	}
	
//	@Test
    public void testVariadicFunctionCast() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(51);
		PrintF printf = fp.cast(PrintF.class);
		printf.printf("print text: %s, integer: %d, double: %f ...\n", "string\0".getBytes(), 555, 9.8163);
	}
    	
	@Test
    public void testFunctionPointerCast() throws Throwable {
		QFunctionPointer fp = FunctionalTest.getFunction(53);
    	{
    		Fun53 fun53 = fp.cast(Fun53.class);
    		fun53.hashCode();
    		fun53.defaultMethod();
    		int[] result = {0};
    		fun53.invoke(i->{
    			result[0] = i;
			});
    		Assertions.assertEquals(987654321, result[0]);
    	}
    	
    	fp = FunctionalTest.getFunction(54);
    	try{
    		Fun54 fun54 = fp.cast(Fun54.class);
    		fun54.hashCode();
    		int[] iresult = {0};
    		double[] dresult = {0};
    		QColor[] cresult = {null};
    		Qt.Alignment[] aresult = {null};
    		long l = fun54.invoke((d,i,c,a)->{
    			iresult[0] = i;
    			dresult[0] = d;
    			cresult[0] = c;
    			aresult[0] = a;
    			return (long)21;
			});
    		Assertions.assertEquals(21l, l);
    		Assertions.assertEquals(10, iresult[0]);
    		Assertions.assertEquals(0.0001, 9.12345, dresult[0]);
    		Assertions.assertEquals(new QColor(Qt.GlobalColor.blue), cresult[0]);
    		Assertions.assertEquals(Qt.AlignmentFlag.AlignLeft.combined(Qt.AlignmentFlag.AlignTop), aresult[0]);
    	}catch(AssertionError e) {
    		throw e;
    	}catch(QUnsuccessfulInvocationException e) {
    		if(General.internalAccess.useAnnotatedType() || !String.format("Type %1$s not supported without pointer or reference arithmetic.", QColor.class.getName()).equals(e.getMessage())) {
    			throw e;
    		}
    	}
    	// UnknownFunction2 has a const reference parameter (@QtReferenceType): needs type annotations (not on Android)
    	Assumptions.assumeTrue(General.internalAccess.useAnnotatedType(), "type annotations required");
    	fp = FunctionalTest.getFunction(55);
    	{
    		Fun55 fun55 = fp.cast(Fun55.class);
    		int[] uf1Arg = {0};
    		UnknownFunction1 uf1 = i->{
    			uf1Arg[0] = i;
    		};
    		long[] uf2Result = {0};
    		UnknownFunction3 uf3 = uf2->{ 
    			uf2Result[0] = uf2.invoke(6.5, 2, new QColor(Qt.GlobalColor.darkGray), Qt.AlignmentFlag.AlignTrailing.asFlags());
    			return uf1; 
    		};
    		UnknownFunction1 result = fun55.invoke(uf3);
    		Assertions.assertEquals(uf1, result);
    		Assertions.assertEquals(uf1Arg[0], 0);
    		Assertions.assertEquals((long)((2 + new QColor(Qt.GlobalColor.darkGray).rgba() + Qt.AlignmentFlag.AlignTrailing.value())*6.5), uf2Result[0]);
    		result.invoke(5);
    		Assertions.assertEquals(uf1Arg[0], 5);
    	}
    }
	
	@Test
    public void testStructReturningFunctionPointerCast() throws Throwable {
    	QObject obj = new QObject();
    	obj.setObjectName("QObject Test");
    	
		QFunctionPointer fp = FunctionalTest.getFunction(30);
    	{
    		QFont font = new QFont("Arial", 15);
    		// const reference parameters (@QtReferenceType) need type annotations (not on Android)
		Assumptions.assumeTrue(General.internalAccess.useAnnotatedType(), "type annotations required");
    		Fun30 fun30 = fp.cast(Fun30.class);
    		fun30.getClass();
    		fun30.hashCode();
    		fun30.toString();
    		fun30.equals(null);
    		fun30.equals(fun30);
    		fun30.equals((Object)fp);
    		fun30.equals((Object)obj);
    		QList<Object> result = fun30.invoke(
	    			"MultiString",
	    			obj,
	    			90000L,
	    			(short)897,
	    			6.666,
	    			new QColor(Qt.GlobalColor.blue),
	    			new QStringList("A", "B", "C"),
	    			new QRectF(5,5,2,2),
	    			font
				);
	    	Assertions.assertEquals(9, result.size());
	    	Assertions.assertEquals("MultiString", result.get(0));
	    	Assertions.assertEquals(obj, result.get(1));
			Assertions.assertEquals(90000L, result.get(2));
			Assertions.assertEquals((short)897, result.get(3));
			Assertions.assertEquals(6.666, result.get(4));
			Assertions.assertEquals(new QColor(Qt.GlobalColor.blue), result.get(5));
			Assertions.assertEquals(new QStringList("A", "B", "C"), result.get(6));
			Assertions.assertEquals(new QRectF(5,5,2,2), result.get(7));
			Assertions.assertEquals(font, result.get(8));
    	}
	}

	@FunctionalInterface
	interface OtherCallbackInt extends QtObjectInterface{
		int call(int i);
	}

	// waits until the garbage collector cleared ref
	/**
	 * The referent is read in a method of its own: ART's interpreter keeps every reference register of an
	 * interpreted frame as GC root, so a ref.get() in the waiting loop itself would keep the object alive.
	 */
	private static boolean isCleared(WeakReference<?> ref) {
		return ref.get()==null;
	}

	private static boolean collect(WeakReference<?> ref) throws InterruptedException {
		for (int i = 0; i < 50 && !isCleared(ref); ++i) {
			ApplicationInitializer.runGC();
			Thread.sleep(20);
		}
		return isCleared(ref);
	}

	// waits until the stored function pointer has been retired by the cleanup of its owner (warning + default value 0)
	private static boolean storedFunctionPointerRetired() throws InterruptedException {
		for (int i = 0; i < 50; ++i) {
			if(FunctionPointerNatives.callStoredFunctionPointer(5)==0)
				return true;
			ApplicationInitializer.runGCAndWaitForCleanup();
		}
		return false;
	}

	@Test
    public void testOfInvoke() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*3);
		Assertions.assertNotEquals(0L, fp.address());
		Assertions.assertNotNull(fp.returnType());
		Assertions.assertEquals(1, fp.argumentTypes().length);
		Assertions.assertEquals(Integer.valueOf(21), fp.invoke(int.class, 7));
		// converted according to the signature: long argument to int, int result to long
		Assertions.assertEquals(Long.valueOf(21), fp.invoke(long.class, 7L));
		Assertions.assertEquals(Integer.valueOf(9), fp.invoke(int.class, 3.9));
		// QGenericArgument as wrapper
		Assertions.assertEquals(Integer.valueOf(6), fp.invoke(int.class, QGenericArgument.of(2)));
		// passed to native code expecting int(*)(int)
		Assertions.assertEquals(Integer.valueOf(15), FunctionalTest.getFunction(78).invoke(int.class, fp));
		// java.util.function interfaces
		QFunctionPointer minus = QFunctionPointer.of(java.util.function.IntBinaryOperator.class, (a,b)->a-b);
		Assertions.assertEquals(Integer.valueOf(7), minus.invoke(int.class, 10, 3));
	}

	@Test
    public void testOfIsThunk() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*3);
		// a thunk of the pool, unless the test switch (TestQFunctionPointerWithoutThunkPool) selects stubs of their own
		boolean expectThunk = !Boolean.getBoolean("io.qt.experimental.closures-without-thunk-pool")
				&& TestUtility.functionPointerThunksSupported();
		Assertions.assertEquals(expectThunk, TestUtility.isFunctionPointerThunk(fp.address()), "closure is a thunk of the pool");
		// either way it is callable from C++
		Assertions.assertEquals(Integer.valueOf(15), FunctionalTest.getFunction(78).invoke(int.class, fp));
		// an exported C++ function is no thunk
		Assertions.assertFalse(TestUtility.isFunctionPointerThunk(FunctionalTest.getFunction(78).address()));
	}

	@Test
    public void testOfFloatingPointCalledFromNative() throws Throwable {
		double[] received = {0, 0};
		QFunctionPointer fp = QFunctionPointer.of(CallbackDoubleFloat.class, (d,f)->{
			received[0] = d;
			received[1] = f;
			return d*f+0.125;
		});
		// fun69 calls it with (1.25, 2.5f): double and float arguments in floating point registers
		double result = FunctionalTest.getFunction(69).invoke(double.class, fp);
		Assertions.assertEquals(1.25*2.5+0.125, result, 1e-9);
		Assertions.assertEquals(1.25, received[0], 0);
		Assertions.assertEquals(2.5, received[1], 0);
		// float result, fun70 calls it with 3.5f
		QFunctionPointer floats = QFunctionPointer.of(CallbackFloat.class, f->f*2);
		float floatResult = FunctionalTest.getFunction(70).invoke(float.class, floats);
		Assertions.assertEquals(3.5f*2, floatResult, 0);
		// integers and floating point values mixed, partly on the stack (fun75)
		QFunctionPointer mixed = QFunctionPointer.of(CallbackMixed.class, TestQFunctionPointer::mixedSum);
		double mixedResult = FunctionalTest.getFunction(75).invoke(double.class, mixed);
		Assertions.assertEquals(mixedSum(1, 1.5, 2, 2.5f, 3L, 3.5, (short)4, 4.5f, 5, 5.5, 6, 6.5, 7, 7.5, 8, 8.5, 9, 9.5, 10, 10.5),
				mixedResult, 1e-9);
		// called through std::function<double(double)>
		QFunctionPointer unary = QFunctionPointer.of(java.util.function.DoubleUnaryOperator.class, d->d*1.5);
		Assertions.assertEquals(3.75, FunctionPointerNatives.callAsDoubleStdFunction(unary, 2.5), 1e-9);
	}

	@Test
    public void testOfTypeChecks() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i);
		Assertions.assertThrows(IllegalArgumentException.class, () -> fp.invoke(int.class, 1, 2));
		Assertions.assertThrows(IllegalArgumentException.class, () -> fp.invoke(int.class, "1"));
		Assertions.assertThrows(IllegalArgumentException.class, () -> fp.invoke(int.class, (Object)null));
		Assertions.assertThrows(IllegalArgumentException.class, () -> fp.invoke(int.class, QGenericArgument.of(1).asVariadic()));
		Assertions.assertThrows(IllegalArgumentException.class, () -> fp.invoke(int.class, QGenericArgument.of(1).asRef()));
		Assertions.assertThrows(NullPointerException.class, () -> QFunctionPointer.of(CallbackInt.class, null));
		Assertions.assertThrows(IllegalArgumentException.class, () -> QFunctionPointer.of(Object.class, new Object()));
	}

	@Test
    public void testOfValueTypes() throws Throwable {
		Assumptions.assumeTrue(General.internalAccess.useAnnotatedType(), "type annotations required");
		QFunctionPointer fp = QFunctionPointer.of(CallbackRectF.class, r->r.translated(1, 1));
		Assertions.assertEquals(new QRectF(2,3,3,4), fp.invoke(QRectF.class, new QRectF(1,2,3,4)));
		// fun71 calls the callback with QRectF(1,2,3,4)
		Assertions.assertEquals(new QRectF(2,3,3,4), FunctionalTest.getFunction(71).cast(Fun71.class).invoke(fp.cast(CallbackRectF.class)));
		QFunctionPointer strings = QFunctionPointer.of(CallbackString.class, (a,b)->a+b);
		Assertions.assertEquals("abcdef", FunctionalTest.getFunction(73).cast(Fun73.class).invoke(strings.cast(CallbackString.class)));
		Assertions.assertEquals("xy", strings.invoke(String.class, "x", "y"));
	}

	@Test
    public void testOfCast() throws Throwable {
		CallbackInt implementation = i->i+1;
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, implementation);
		// the interface it was created with: the implementation itself
		Assertions.assertSame(implementation, fp.cast(CallbackInt.class));
		// another interface with the same signature: a proxy keeping fp alive
		OtherCallbackInt other = fp.cast(OtherCallbackInt.class);
		Assertions.assertEquals(5, other.call(4));
		try {
			fp.cast(CallbackDoubleFloat.class);
			Assertions.fail("IllegalArgumentException expected (incompatible signature)");
		}catch(IllegalArgumentException e) {}
		// the proxy holds a copy sharing the closure: the original is free for garbage collection and dispose()
		WeakReference<QFunctionPointer> ref = new WeakReference<>(fp);
		fp = null;
		implementation = null;
		Assumptions.assumeTrue(collect(ref), "function pointer not garbage collected");
		ApplicationInitializer.runGCAndWaitForCleanup();
		Assertions.assertEquals(7, other.call(6));
		QFunctionPointer fp2 = QFunctionPointer.of(CallbackInt.class, i->i+2);
		OtherCallbackInt other2 = fp2.cast(OtherCallbackInt.class);
		fp2.dispose();
		Assertions.assertEquals(8, other2.call(6));
	}

	@Test
    public void testOfReturnedAddressIsOwner() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(RunnableFunction.class, ()->{});
		// fun52 calls and returns the function pointer
		QFunctionPointer result = FunctionalTest.getFunction(52).invoke(QFunctionPointer.class, fp);
		Assertions.assertSame(fp, result);
		FunctionPointerNatives.storeFunctionPointer(fp);
		try {
			Assertions.assertSame(fp, FunctionPointerNatives.storedFunctionPointerOwner());
		}finally {
			FunctionPointerNatives.clearStoredFunctionPointer();
		}
	}

	// separate method: no reference to the function pointer remains on the test's stack
	private static WeakReference<QFunctionPointer> storeFunctionPointer(boolean cppOwnership) {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*2);
		if(cppOwnership)
			General.internalAccess.setCppOwnership(fp);
		FunctionPointerNatives.storeFunctionPointer(fp);
		return new WeakReference<>(fp);
	}

	@Test
    public void testOfJavaOwnership() throws Throwable {
		WeakReference<QFunctionPointer> ref = storeFunctionPointer(false);
		try {
			Assertions.assertEquals(10, FunctionPointerNatives.callStoredFunctionPointer(5));
			Assumptions.assumeTrue(collect(ref), "function pointer not garbage collected");
			// retired: warning and default value
			Assertions.assertTrue(storedFunctionPointerRetired(), "function pointer not retired after garbage collection");
		}finally {
			FunctionPointerNatives.clearStoredFunctionPointer();
		}
	}

	@Test
    public void testOfCppOwnership() throws Throwable {
		WeakReference<QFunctionPointer> ref = storeFunctionPointer(true);
		try {
			Assertions.assertFalse(collect(ref), "C++ owned function pointer must not be garbage collected");
			Assertions.assertEquals(10, FunctionPointerNatives.callStoredFunctionPointer(5));
			QFunctionPointer fp = (QFunctionPointer)FunctionPointerNatives.storedFunctionPointerOwner();
			Assertions.assertSame(ref.get(), fp);
			fp.dispose();
			Assertions.assertTrue(fp.isDisposed());
			Assertions.assertEquals(0, FunctionPointerNatives.callStoredFunctionPointer(5));
		}finally {
			FunctionPointerNatives.clearStoredFunctionPointer();
		}
	}

	@Test
    public void testOfDisposeWhileCalled() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->{
			try {
				Thread.sleep(1);
			} catch (InterruptedException e) {
			}
			return i;
		});
		FunctionPointerNatives.storeFunctionPointer(fp);
		try {
			int[] sum = {-1};
			Thread thread = new Thread(()->{
				sum[0] = FunctionPointerNatives.callStoredFunctionPointerRepeatedly(200);
			});
			thread.start();
			Thread.sleep(30);
			fp.dispose();
			thread.join();
			// calls before dispose returned 1, calls after it the default value 0
			Assertions.assertTrue(sum[0]>=0 && sum[0]<=200, "sum="+sum[0]);
			Assertions.assertEquals(0, FunctionPointerNatives.callStoredFunctionPointer(5));
		}finally {
			FunctionPointerNatives.clearStoredFunctionPointer();
		}
	}

	// separate method: no reference to the function pointer remains on the test's stack
	private static WeakReference<QFunctionPointer> storeStdFunction() {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*5);
		FunctionPointerNatives.storeStdFunction(fp);
		return new WeakReference<>(fp);
	}

	@Test
    public void testOfStdFunction() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*5);
		Assertions.assertEquals(15, FunctionPointerNatives.callAsStdFunction(fp, 3));
		// std::function back to Java: the owner
		Assertions.assertSame(fp, FunctionPointerNatives.stdFunctionRoundTrip(fp));
		// a cast proxy works as well
		Assertions.assertEquals(20, FunctionPointerNatives.callAsStdFunction(fp.cast(OtherCallbackInt.class), 4));
		Assertions.assertThrows(IllegalArgumentException.class, () -> FunctionPointerNatives.callAsDoubleStdFunction(fp, 1.0));
		// the std::function keeps the function pointer alive
		WeakReference<QFunctionPointer> ref = storeStdFunction();
		try {
			Assertions.assertFalse(collect(ref), "std::function has to keep the function pointer alive");
			Assertions.assertEquals(10, FunctionPointerNatives.callStoredStdFunction(2));
		}finally {
			FunctionPointerNatives.clearStoredStdFunction();
		}
		Assertions.assertTrue(collect(ref), "function pointer not collected after the std::function has been destroyed");
		// dispose() while a std::function exists: warning and default value
		FunctionPointerNatives.storeStdFunction(fp);
		try {
			fp.dispose();
			Assertions.assertEquals(0, FunctionPointerNatives.callStoredStdFunction(2));
		}finally {
			FunctionPointerNatives.clearStoredStdFunction();
		}
	}

	@Test
    public void testOfStdFunctionCppOwnership() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*5);
		General.internalAccess.setCppOwnership(fp);
		WeakReference<QFunctionPointer> ref = new WeakReference<>(fp);
		FunctionPointerNatives.storeStdFunction(fp);
		FunctionPointerNatives.clearStoredStdFunction();
		fp = null;
		// destroying the last std::function does not change the ownership
		Assertions.assertFalse(collect(ref), "C++ owned function pointer must not be garbage collected");
		fp = ref.get();
		Assertions.assertEquals(Integer.valueOf(5), fp.invoke(int.class, 1));
		fp.dispose();
	}

	@Test
    public void testOfClone() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(CallbackInt.class, i->i*4);
		QFunctionPointer copy = fp.clone();
		Assertions.assertNotSame(fp, copy);
		Assertions.assertEquals(fp.address(), copy.address());
		// the copy shares the signature
		Assertions.assertNotNull(copy.argumentTypes());
		Assertions.assertEquals(Integer.valueOf(12), copy.invoke(int.class, 3L));
		// disposing a copy leaves the original intact
		QFunctionPointer copy2 = fp.clone();
		copy2.dispose();
		Assertions.assertEquals(Integer.valueOf(8), fp.invoke(int.class, 2));
		// the copy shares the closure: it stays active after disposing the original
		fp.dispose();
		Assertions.assertEquals(Integer.valueOf(20), copy.invoke(int.class, 5));
		// ...also when the original is garbage collected
		QFunctionPointer fp3 = QFunctionPointer.of(CallbackInt.class, i->i*6);
		QFunctionPointer copy3 = fp3.clone();
		WeakReference<QFunctionPointer> ref = new WeakReference<>(fp3);
		fp3 = null;
		Assumptions.assumeTrue(collect(ref), "function pointer not garbage collected");
		ApplicationInitializer.runGCAndWaitForCleanup();
		Assertions.assertEquals(Integer.valueOf(12), copy3.invoke(int.class, 2));
		// disposing the last owner retires the closure: warning and default value
		FunctionPointerNatives.storeFunctionPointer(copy);
		try {
			Assertions.assertEquals(20, FunctionPointerNatives.callStoredFunctionPointer(5));
			copy.dispose();
			Assertions.assertEquals(0, FunctionPointerNatives.callStoredFunctionPointer(5));
		}finally {
			FunctionPointerNatives.clearStoredFunctionPointer();
		}
		// untyped native function pointer: plain copy of the address
		QFunctionPointer nativeFp = FunctionalTest.getFunction(78);
		QFunctionPointer nativeCopy = nativeFp.clone();
		Assertions.assertEquals(nativeFp.address(), nativeCopy.address());
		Assertions.assertNull(nativeCopy.argumentTypes());
	}

	@FunctionalInterface
	interface ObjectToString extends QtObjectInterface{
		String call(QObject object);
	}

	@Test
    public void testOfGeneratedFunctionPointerType() throws Throwable {
		QFunctionPointer fp = QFunctionPointer.of(ObjectToString.class, o->"of:"+o.objectName());
		// FunctionalTest::TestFunction4 is QString(*)(QObject*): the cast proxy is converted into the closure address
		FunctionalTest.TestFunction4 function = fp.cast(FunctionalTest.TestFunction4.class);
		FunctionalTest functionalTest = new FunctionalTest();
		Assertions.assertEquals("of:TestFunction4", functionalTest.takeTestFunction4(function));
		// the proxy shares the closure: it keeps working after the original has been collected
		WeakReference<QFunctionPointer> ref = new WeakReference<>(fp);
		fp = null;
		Assumptions.assumeTrue(collect(ref), "function pointer not garbage collected");
		ApplicationInitializer.runGCAndWaitForCleanup();
		Assertions.assertEquals("of:TestFunction4", functionalTest.takeTestFunction4(function));
	}
}
