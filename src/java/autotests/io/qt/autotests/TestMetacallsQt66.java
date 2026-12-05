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

import io.qt.*;
import io.qt.autotests.TestMetaObject.*;
import io.qt.autotests.generated.*;
import io.qt.core.*;

public class TestMetacallsQt66 extends ApplicationInitializer {
	
	public static class MultiInheritanceObject extends QObject implements TestInterface
	{
		public static final @NonNull QMetaObject staticMetaObject = QMetaObject.forType(MultiInheritanceObject.class);
		@NativeAccess
		private MultiInheritanceObject(QtConstructInPlace dc) {
			super((QPrivateConstructor)null);
			if(dc.matches(QObject.class, String.class)) {
				dc.begin(QObject.class).addIndex(0).begin(TestInterface.class).addIndex(1).initialize(this);
				stringArgument = dc.argumentAt(1, String.class);
			}
			else if(dc.matches(QObject.class)) {
				dc.begin(QObject.class).addIndex(0).begin(TestInterface.class).add("Default").initialize(this);
				stringArgument = "Default";
			}
			else if(dc.matches(String.class)) {
				dc.begin(TestInterface.class).addIndex(0).initialize(this);
				stringArgument = dc.argumentAt(0, String.class);
			}
			else {
				dc.begin(TestInterface.class).add("Default").initialize(this);
				stringArgument = "Default";
			}
		}
		
		@QtInvokable
		public MultiInheritanceObject(QObject parent, String arg) {
			QtUtilities.initializeNativeObject(this, QtArgument.begin(QObject.class).add(parent).begin(TestInterface.class).add(arg));
		}
		
		@QtInvokable
		public MultiInheritanceObject(QObject parent) {
			QtUtilities.initializeNativeObject(this, QtArgument.begin(QObject.class).add(parent).begin(TestInterface.class).add("Default"));
		}
		
		@QtInvokable
		public MultiInheritanceObject(String arg) {
			QtUtilities.initializeNativeObject(this, QtArgument.begin(TestInterface.class).add(arg));
		}
		
		@QtInvokable
		public MultiInheritanceObject() {
			QtUtilities.initializeNativeObject(this, QtArgument.begin(TestInterface.class).add("Default"));
		}

		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}

		@Override
		public String method4() {
			return "TestObjectExn2::method4";
		}

		@Override
		public String method5() {
			return "TestObjectExn2::method5";
		}
		
		String stringArgument;
	};
	
	@Test
    public void test_instantiateInPlace_QObject() throws NoSuchMethodException {
		QMetaMethod constructor = SubQObject.staticMetaObject.constructor(int.class, boolean.class, String.class);
		Assertions.assertTrue(constructor.isValid());
		Object result = PropertyAndMethodCallTest.instantiateInPlace(constructor, 1, true, "Test1");
		Assertions.assertInstanceOf(SubQObject.class, result);
		SubQObject subQObject = (SubQObject)result;
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(subQObject));
		Assertions.assertEquals("Test1", subQObject.s());
		Assertions.assertEquals(1, subQObject.i());
		subQObject.dispose();
		constructor = SubQObject.staticMetaObject.constructor(int.class, boolean.class);
		Assertions.assertTrue(constructor.isValid());
		result = PropertyAndMethodCallTest.instantiateInPlace(constructor, 2, true);
		Assertions.assertInstanceOf(SubQObject.class, result);
		subQObject = (SubQObject)result;
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(subQObject));
		Assertions.assertEquals("", subQObject.s());
		Assertions.assertEquals(2, subQObject.i());
		subQObject.dispose();
		constructor = SubQObject.staticMetaObject.constructor(QObject.class, int.class, boolean.class, String.class);
		Assertions.assertTrue(constructor.isValid());
		QObject parent = new QObject();
		try {
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, parent, 1, true, "Test1");
			Assertions.assertInstanceOf(SubQObject.class, result);
			subQObject = (SubQObject)result;
			Assertions.assertEquals(parent, subQObject.parent());
			Assertions.assertFalse(General.internalAccess.isJavaOwnership(subQObject));
			Assertions.assertEquals("Test1", subQObject.s());
			Assertions.assertEquals(1, subQObject.i());
			constructor = SubQObject.staticMetaObject.constructor(QObject.class, int.class, boolean.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, parent, 2, true);
			Assertions.assertInstanceOf(SubQObject.class, result);
			subQObject = (SubQObject)result;
			Assertions.assertEquals(parent, subQObject.parent());
			Assertions.assertFalse(General.internalAccess.isJavaOwnership(subQObject));
			Assertions.assertEquals("", subQObject.s());
			Assertions.assertEquals(2, subQObject.i());
			Assertions.assertEquals(parent, subQObject.parent());
			constructor = SubQObject2.staticMetaObject.constructor(boolean.class, int.class, String.class, double.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, true, 1, "Test1", 2.2);
			Assertions.assertInstanceOf(SubQObject2.class, result);
			SubQObject2 subQObject2 = (SubQObject2)result;
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(subQObject2));
			Assertions.assertEquals("Test1", subQObject2.s());
			Assertions.assertEquals(1, subQObject2.i());
			Assertions.assertEquals(0.1, 2.2, subQObject2.d());
			subQObject2.dispose();
			constructor = SubQObject2.staticMetaObject.constructor(boolean.class, int.class, double.class, QObject.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, false, 3, 5.5, parent);
			Assertions.assertInstanceOf(SubQObject2.class, result);
			subQObject2 = (SubQObject2)result;
			Assertions.assertEquals(parent, subQObject2.parent());
			Assertions.assertFalse(General.internalAccess.isJavaOwnership(subQObject2));
			Assertions.assertEquals("", subQObject2.s());
			Assertions.assertEquals(3, subQObject2.i());
			Assertions.assertEquals(0.1, 5.5, subQObject2.d());
			
			constructor = MultiInheritanceObject.staticMetaObject.constructor(String.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, "Test1");
			Assertions.assertInstanceOf(MultiInheritanceObject.class, result);
			MultiInheritanceObject miObject = (MultiInheritanceObject)result;
			Assertions.assertNull(miObject.parent());
			Assertions.assertEquals("Test1", miObject.stringArgument);
			
			constructor = MultiInheritanceObject.staticMetaObject.constructor(QObject.class, String.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, parent, "Test1");
			Assertions.assertInstanceOf(MultiInheritanceObject.class, result);
			miObject = (MultiInheritanceObject)result;
			Assertions.assertEquals(parent, miObject.parent());
			Assertions.assertEquals("Test1", miObject.stringArgument);
			
			constructor = MultiInheritanceObject.staticMetaObject.constructor(QObject.class);
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor, parent);
			Assertions.assertInstanceOf(MultiInheritanceObject.class, result);
			miObject = (MultiInheritanceObject)result;
			Assertions.assertEquals(parent, miObject.parent());
			Assertions.assertEquals("Default", miObject.stringArgument);
			
			constructor = MultiInheritanceObject.staticMetaObject.constructor();
			Assertions.assertTrue(constructor.isValid());
			result = PropertyAndMethodCallTest.instantiateInPlace(constructor);
			Assertions.assertInstanceOf(MultiInheritanceObject.class, result);
			miObject = (MultiInheritanceObject)result;
			Assertions.assertNull(miObject.parent());
			Assertions.assertEquals("Default", miObject.stringArgument);
		}finally {
			parent.dispose();
		}
    }
	
	@Test
    public void test_QtObject() {
		QMetaMethod constructor = SubQtObject.staticMetaObject.constructor(int.class, boolean.class);
		Assertions.assertTrue(constructor.isValid());
		Object result = PropertyAndMethodCallTest.instantiateInPlace(constructor, 1, false); 
		Assertions.assertInstanceOf(SubQtObject.class, result);
		Assertions.assertTrue(General.internalAccess.isJavaOwnership((QtObject)result));
    }
	
	@Test
    public void test_NonQtType() {
		QMetaMethod constructor = NonQtType.staticMetaObject.constructor(int.class, String.class);
		Assertions.assertTrue(constructor.isValid());
		Object result = PropertyAndMethodCallTest.instantiateInPlace(constructor, 5, "Test5"); 
		Assertions.assertInstanceOf(NonQtType.class, result);
		NonQtType nonQtType = (NonQtType)result;
		Assertions.assertEquals("Test5", nonQtType.getText());
		Assertions.assertEquals(5, nonQtType.getIntegerNumber());
    }
}
