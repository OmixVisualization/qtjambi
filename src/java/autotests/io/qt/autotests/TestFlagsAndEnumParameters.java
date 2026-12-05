/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** instance file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
** GNU Lesser General Public License Usage
** instance file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of instance file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
** 
** GNU General Public License Usage
** Alternatively, instance file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of instance file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
** $END_LICENSE$
**
** instance file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/
package io.qt.autotests;

import static org.junit.jupiter.api.Assertions.assertArrayEquals;
import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.assertNotNull;

import java.lang.ref.WeakReference;
import java.util.List;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QFlags;
import io.qt.QtFlagEnumerator;
import io.qt.autotests.generated.EnumNamespace;
import io.qt.autotests.generated.FlagsAndEnumTest;
import io.qt.autotests.generated.GlobalEnumTest;
import io.qt.autotests.generated.TheExtensibleGlobalLongEnumClass;
import io.qt.autotests.generated.TheGlobalCharEnumStruct;
import io.qt.autotests.generated.TheGlobalEnum;
import io.qt.autotests.generated.TheGlobalEnumClass;
import io.qt.autotests.generated.TheGlobalFlag;
import io.qt.autotests.generated.TheGlobalFlags;
import io.qt.autotests.generated.TheGlobalIntegerEnum;
import io.qt.autotests.generated.TheGlobalLongEnumStruct;
import io.qt.autotests.generated.TheGlobalLongIntegerEnumClass;
import io.qt.autotests.generated.TheGlobalShortEnum;
import io.qt.autotests.generated.TheGlobalShortEnumClass;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject.Connection;
import io.qt.core.Qt;

public class TestFlagsAndEnumParameters extends ApplicationInitializer{
	
	public static class FlagsAndEnumParameters extends FlagsAndEnumTest{
		public final Signal1<TestEnum> testSignal6 = new Signal1<TestEnum>();
		public final Signal1<TestEnum2> testSignal7 = new Signal1<TestEnum2>();
		public final Signal1<MyFlags> testSignal8 = new Signal1<MyFlags>();
		
		public FlagsAndEnumParameters() {
			ApplicationInitializer.instances.add(new WeakReference<>(this));
		}
		
		private io.qt.core.Qt.WidgetAttribute[] buffer;
		private final FlagsAndEnumTest flagsAndEnumTest = new FlagsAndEnumTest(){
			{
				ApplicationInitializer.instances.add(new WeakReference<>(this));
			}
		    @io.qt.QtPropertyWriter(enabled=false)
			public void setAttributes(io.qt.core.Qt.WidgetAttribute ... attributes){
				buffer = attributes;
				super.setAttributes(attributes);
			}
		};
		
		public void processResult(int result) {
			this.result = result;
		}
		
		private int result;
	}
	
    
    private static FlagsAndEnumParameters instance;
    
    @BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitialize();
    	instance = new FlagsAndEnumParameters();
    }
    
    @AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	instance = null;
    	ApplicationInitializer.testDispose();
    }
	
	@Test
	public void testGlobalEnums(){
		assertEquals(TheGlobalEnum.Two, GlobalEnumTest.getGlobalEnum());
		assertEquals(TheGlobalShortEnum.Seven, GlobalEnumTest.getGlobalShortEnum());
		assertEquals(TheGlobalFlag.Flag3, GlobalEnumTest.getGlobalFlag());
		assertEquals(new TheGlobalFlags(TheGlobalFlag.Flag2, TheGlobalFlag.Flag3), GlobalEnumTest.getGlobalFlags());
		assertEquals(TheGlobalIntegerEnum.B, GlobalEnumTest.getGlobalIntegerEnum());
		assertEquals(TheGlobalShortEnumClass.Entry3, GlobalEnumTest.getGlobalShortEnumClass());
		assertEquals(TheGlobalCharEnumStruct.Entry2, GlobalEnumTest.getGlobalCharEnumStruct());
		assertEquals(TheGlobalLongEnumStruct.Entry2, GlobalEnumTest.getGlobalLongEnumStruct());
		assertEquals(TheExtensibleGlobalLongEnumClass.Entry3, GlobalEnumTest.getExtensibleGlobalLongEnumClass());
		assertEquals(TheGlobalLongIntegerEnumClass.Entry3, GlobalEnumTest.getGlobalLongIntegerEnumClass());
		assertEquals(9900000000000L, GlobalEnumTest.getExtendedExtensibleGlobalLongEnumClass().value());
		assertEquals(TheGlobalEnumClass.Entry2, GlobalEnumTest.getGlobalEnumClass());
		assertEquals(EnumNamespace.NSFlag.Flag2, GlobalEnumTest.getNSFlag());
		assertEquals(new EnumNamespace.NSFlags(EnumNamespace.NSFlag.Flag2, EnumNamespace.NSFlag.Flag4), GlobalEnumTest.getNSFlags());
		assertEquals(EnumNamespace.NSEnumClass.Entry4, GlobalEnumTest.getNSEnumClass());
		assertEquals(EnumNamespace.NSClassFlag.Flag2, GlobalEnumTest.getNSClassFlag());
		assertEquals(new EnumNamespace.NSClassFlags(EnumNamespace.NSClassFlag.Flag2, EnumNamespace.NSClassFlag.Flag1, EnumNamespace.NSClassFlag.Flag3), GlobalEnumTest.getNSClassFlags());
		assertTrue(GlobalEnumTest.testGlobalEnum());
		assertTrue(GlobalEnumTest.testGlobalShortEnum());
		assertTrue(GlobalEnumTest.testGlobalFlag());
		assertTrue(GlobalEnumTest.testGlobalFlags());
		assertTrue(GlobalEnumTest.testGlobalIntegerEnum());
		assertTrue(GlobalEnumTest.testGlobalEnumClass());
		assertTrue(GlobalEnumTest.testGlobalCharEnumStruct());
		assertTrue(GlobalEnumTest.testGlobalLongEnumStruct());
		assertTrue(GlobalEnumTest.testGlobalShortEnumClass());
		assertTrue(GlobalEnumTest.testGlobalLongIntegerEnumClass());
		assertTrue(GlobalEnumTest.testExtensibleGlobalLongEnumClass());
		assertTrue(GlobalEnumTest.testNSFlag());
		assertTrue(GlobalEnumTest.testNSFlags());
		assertTrue(GlobalEnumTest.testNSEnumClass());
		assertTrue(GlobalEnumTest.testNSClassFlag());
		assertTrue(GlobalEnumTest.testNSClassFlags());
	}
	
	@Test
	public void testEmitNativeSignal1() throws Throwable{
		try{
			instance.result = 0;
			QMetaMethod method = instance.metaObject().method("testSignal1", Qt.AlignmentFlag.class);
			assertNotNull(method);
			method.invoke(instance, Qt.AlignmentFlag.AlignJustify);
			assertEquals(Qt.AlignmentFlag.AlignJustify, Qt.AlignmentFlag.resolve(instance.result));
		}catch(io.qt.QNoSuchEnumValueException e){
			Assertions.fail("No Such Enum Value: Qt.AlignmentFlag " +instance.result+"\n"+e.getMessage());
		}
	}
	
	@Test
	public void testEmitSignal1() throws Throwable{
		try{
			instance.result = 0;
			instance.testSignal1.emit(Qt.AlignmentFlag.AlignJustify);
			assertEquals(Qt.AlignmentFlag.AlignJustify, Qt.AlignmentFlag.resolve(instance.result));
		}catch(io.qt.QNoSuchEnumValueException e){
			Assertions.fail("No Such Enum Value: Qt.AlignmentFlag " +instance.result+"\n"+e.getMessage());
		}
	}
	
	@Test
	public void testEmitNativeSignal2() throws Throwable{
		try{			
			instance.result = 0;
			QMetaMethod method = instance.metaObject().method("testSignal2", Qt.Orientation.class);
			assertNotNull(method);
			method.invoke(instance, Qt.Orientation.Horizontal);
			assertEquals(Qt.Orientation.Horizontal, Qt.Orientation.resolve(instance.result));
		}catch(io.qt.QNoSuchEnumValueException e){
			Assertions.fail("No Such Enum Value: Qt.AlignmentFlag " +instance.result+"\n"+e.getMessage());
		}
	}
	
	@Test
	public void testEmitSignal2() throws Throwable{
		try{			
			instance.result = 0;
			instance.testSignal2.emit(Qt.Orientation.Horizontal);
			assertEquals(Qt.Orientation.Horizontal, Qt.Orientation.resolve(instance.result));
		}catch(io.qt.QNoSuchEnumValueException e){
			Assertions.fail("No Such Enum Value: Qt.AlignmentFlag " +instance.result+"\n"+e.getMessage());
		}
	}
	
	@Test
	public void testEmitNativeSignal3() throws Throwable{
		instance.result = 0;
		QMetaMethod method = instance.metaObject().method("testSignal3", Qt.Alignment.class);
		assertNotNull(method);
		Qt.Alignment a = new Qt.Alignment(Qt.AlignmentFlag.AlignTop, Qt.AlignmentFlag.AlignJustify);
		method.invoke(instance, a);
		assertEquals(a, new Qt.Alignment(instance.result));
	}
	
	@Test
	public void testEmitSignal3() throws Throwable{
		instance.result = 0;
		Qt.Alignment a = new Qt.Alignment(Qt.AlignmentFlag.AlignTop, Qt.AlignmentFlag.AlignJustify);
		instance.testSignal3.emit(a);
		assertEquals(a, new Qt.Alignment(instance.result));
	}
	
	@Test
	public void testCustomEnumSignals() throws Throwable{
		// must not crash internally inside MetaObjectTools.emitNativeSignal()
		instance.testSignal6.emit(TestEnum.ENTRY1);
		instance.testSignal7.emit(TestEnum2.ENTRY2);
		instance.testSignal8.emit(new MyFlags(TestEnum2.ENTRY3, TestEnum2.ENTRY2));
	}
	
	@Test
	public void testInitializerList1(){
		Qt.WidgetAttribute[] attributes = {
			Qt.WidgetAttribute.WA_TranslucentBackground,
			Qt.WidgetAttribute.WA_X11NetWmWindowTypeDesktop,
			Qt.WidgetAttribute.WA_OpaquePaintEvent
		};
		instance.result = 0;
		Qt.WidgetAttribute[][] receivedAttributes = {null};
		Connection connection = instance.testSignal4.connect(attr->{
			receivedAttributes[0] = attr;
		});
		assertNotNull(connection);
		instance.testSignal4.emit(attributes);
		assertEquals(Qt.WidgetAttribute.WA_TranslucentBackground.value() +
						Qt.WidgetAttribute.WA_X11NetWmWindowTypeDesktop.value() +
						Qt.WidgetAttribute.WA_OpaquePaintEvent.value(),
						instance.result, "testSignal4 result");
		instance.result = 0;
		assertArrayEquals(attributes, instance.getAttributes().toArray(new Qt.WidgetAttribute[3]), "getAttributes() after emmitting instance.testSignal4");
		assertArrayEquals(attributes, receivedAttributes[0], "receivedAttributes after emmitting instance.testSignal4");
	}
	
	@Test
	public void testInitializerList3(){
		instance.setAttributes(Qt.WidgetAttribute.WA_DeleteOnClose, Qt.WidgetAttribute.WA_PaintOnScreen);
		assertArrayEquals(new Qt.WidgetAttribute[]{Qt.WidgetAttribute.WA_DeleteOnClose, Qt.WidgetAttribute.WA_PaintOnScreen}, instance.getAttributes().toArray(new Qt.WidgetAttribute[2]), "getAttributes() after setAttributes(...)");
	}
	
	@Test
	public void testInitializerList4(){
		Qt.WidgetAttribute[] attributes = {
			Qt.WidgetAttribute.WA_CustomWhatsThis,
			Qt.WidgetAttribute.WA_DontShowOnScreen,
			Qt.WidgetAttribute.WA_KeyboardFocusChange
		};
		instance.buffer = null;
		instance.flagsAndEnumTest.testSignal4.emit(attributes);
		assertArrayEquals(attributes, instance.buffer, "buffer after emmitting instance.testSignal4 in overriding class");
		assertArrayEquals(attributes, instance.flagsAndEnumTest.getAttributes().toArray(new Qt.WidgetAttribute[3]), "getAttributes() after emmitting instance.testSignal4 in overriding class");
	}
	
	@Test
	public void testInitializerList5(){
		Qt.WidgetAttribute[] attributes = {
			Qt.WidgetAttribute.WA_CustomWhatsThis,
			Qt.WidgetAttribute.WA_DontShowOnScreen,
			Qt.WidgetAttribute.WA_OpaquePaintEvent,
			Qt.WidgetAttribute.WA_TransparentForMouseEvents
		};
		instance.buffer = null;
		instance.flagsAndEnumTest.setAttributes(attributes);
		assertArrayEquals(attributes, instance.buffer, "buffer after setAttributes(...) in overriding class");
		assertArrayEquals(attributes, instance.flagsAndEnumTest.getAttributes().toArray(new Qt.WidgetAttribute[3]), "getAttributes() after setAttributes(...) in overriding class");
	}
	
	@Test
	public void testIntInitializerList1(){
		int[] numbers = {
			9752,3971,657941,3
		};
		instance.result = 0;
		int[][] receivedNumbers = {null};
		Connection connection = instance.testSignal5.connect(n->{
			receivedNumbers[0] = n;
		});
		assertNotNull(connection);
		instance.testSignal5.emit(numbers);
		int sum = 0;
		for (int i = 0; i < numbers.length; i++) {
			sum += numbers[i];
		}
		assertEquals(sum, instance.result, "testSignal5 result");
		instance.result = 0;
		List<Integer> ints = instance.getInts();
		int[] _ints = new int[ints.size()];
		for (int i = 0; i < _ints.length; i++) {
			_ints[i] = ints.get(i);
		}
		assertArrayEquals(numbers, _ints, "getInts() after emmitting instance.testSignal5");
		assertArrayEquals(numbers, receivedNumbers[0], "receivedNumbers after emmitting instance.testSignal5");
	}
	
	public enum AutoFlag implements QtFlagEnumerator{
		A,B,C,D,E,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Z,
		A1,B1,C1,D1,E1,G1,H1,I1,J1
	}
	
	private static class AutoFlags extends QFlags<AutoFlag>{
		int value() {
			return super.toInt();
		}
	}
	
	@Test
	public void testAutoFlag(){
		assertEquals(0x0200000, AutoFlag.X.value());
		assertEquals(0x02000, AutoFlag.P.value());
		@SuppressWarnings("unchecked")
		QFlags<AutoFlag> flags = (QFlags<AutoFlag>)AutoFlag.P.asFlags();
		assertEquals(AutoFlags.class, flags.getClass());
		assertTrue(flags.testFlag(AutoFlag.P));
		assertEquals(AutoFlag.P.value(), ((AutoFlags)flags).value());
	}
	
	public enum AutoLongFlag implements io.qt.QtLongFlagEnumerator{
		N,
		B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14,B15,
		B16,B17,B18,B19,B20,B21,B22,B23,B24,B25,B26,B27,B28,B29,B30,B31,
		B32,B33,B34,B35,B36,B37,B38,B39,B40,B41,B42,B43,B44,B45,B46,B47,
		B48,B49,B50,B51,B52,B53,B54,B55,B56,B57,B58,B59,B60,B61,B62,B63
	}

	public enum AutoLongEnum implements io.qt.QtLongFlagEnumerator{
		N,
		B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14,B15,
		B16,B17,B18,B19,B20,B21,B22,B23,B24,B25,B26,B27,B28,B29,B30,B31,
		B32,B33,B34,B35,B36,B37,B38,B39,B40,B41,B42,B43,B44,B45,B46,B47,
		B48,B49,B50,B51,B52,B53,B54,B55,B56,B57,B58,B59,B60,B61,B62,B63,
		TooMany
	}

	@Test
	public void testAutoLongFlag(){
		assertEquals(0L, AutoLongFlag.N.value());
		assertEquals(0x1L, AutoLongFlag.B0.value());
		assertEquals(0x8000_0000L, AutoLongFlag.B31.value());
		assertEquals(0x1_0000_0000L, AutoLongFlag.B32.value());
		assertEquals(Long.MIN_VALUE, AutoLongFlag.B63.value());
		// more constants than bits: values are the ordinals
		assertEquals(32L, AutoLongEnum.B31.value());
		assertEquals(65L, AutoLongEnum.TooMany.value());
	}

	public enum AutoShortFlag implements io.qt.QtShortFlagEnumerator{
		N,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14,B15
	}

	public enum AutoShortEnum implements io.qt.QtShortFlagEnumerator{
		N,B0,B1,B2,B3,B4,B5,B6,B7,B8,B9,B10,B11,B12,B13,B14,B15,TooMany
	}

	public enum AutoByteFlag implements io.qt.QtByteFlagEnumerator{
		N,B0,B1,B2,B3,B4,B5,B6,B7
	}

	public enum AutoByteEnum implements io.qt.QtByteFlagEnumerator{
		N,B0,B1,B2,B3,B4,B5,B6,B7,TooMany
	}

	@Test
	public void testAutoShortAndByteFlag(){
		assertEquals((short)0, AutoShortFlag.N.value());
		assertEquals((short)0x1, AutoShortFlag.B0.value());
		assertEquals(Short.MIN_VALUE, AutoShortFlag.B15.value());
		// more constants than bits: values are the ordinals
		assertEquals((short)16, AutoShortEnum.B15.value());
		assertEquals((short)17, AutoShortEnum.TooMany.value());

		assertEquals((byte)0, AutoByteFlag.N.value());
		assertEquals((byte)0x1, AutoByteFlag.B0.value());
		assertEquals(Byte.MIN_VALUE, AutoByteFlag.B7.value());
		assertEquals((byte)8, AutoByteEnum.B7.value());
		assertEquals((byte)9, AutoByteEnum.TooMany.value());
	}

	public enum TestEnum{
		ENTRY1, ENTRY2, ENTRY3
	}
	
	public enum TestEnum2 implements QtFlagEnumerator{
		ENTRY1, ENTRY2, ENTRY3;

		@Override
		public int value() {
			return ordinal();
		}
		
		public static TestEnum2 resolve(int i){
			return TestEnum2.values()[i];
		}

		@Override
		public MyFlags asFlags() {
			return new MyFlags(value());
		}
	}
	
	public static class MyFlags extends QFlags<TestEnum2>{

		public MyFlags(TestEnum2... args) {
			super(0);
			set(args);
		}
		
		public MyFlags() {
			super(0);
		}

		public MyFlags(int value) {
			super(value);
		}

		@Override
		public MyFlags clone() {
			return new MyFlags(value());
		}

		@Override
		public MyFlags combined(TestEnum2 flag) {
			return new MyFlags(value() | flag.value());
		}

		@Override
		public TestEnum2[] flags() {
			return flags(TestEnum2.values());
		}

        public final int value(){
            return toInt();
        }

        public final void setValue(int value){
            super.setValue(value);
        }
	}
}
