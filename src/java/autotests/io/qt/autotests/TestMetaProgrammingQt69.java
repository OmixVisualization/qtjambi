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
import java.util.List;
import java.util.OptionalLong;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.QLongFlags;
import io.qt.QtLongEnumerator;
import io.qt.QtLongFlagEnumerator;
import io.qt.QtPropertyReader;
import io.qt.QtPropertyWriter;
import io.qt.autotests.generated.FlagsAndEnumTest;
import io.qt.core.QMetaEnum;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QMetaObject.AbstractPrivateSignal1;
import io.qt.core.QMetaType;
import io.qt.core.QObject;
import io.qt.core.QVariant;

public class TestMetaProgrammingQt69 extends ApplicationInitializer {
	
	@Test
    public void testUnknownEnums64_MethodsSignalsProperties() {
    	QObject hiddenType = FlagsAndEnumTest.createHiddenObject(null);
    	List<QMetaType.GenericLongEnumerator> hiddenClassEnums = new ArrayList<>();
    	List<QMetaType.GenericLongFlags> hiddenFlags = new ArrayList<>();
    	{
	    	AbstractPrivateSignal1<QMetaType.GenericLongEnumerator> sig = QMetaObject.findSignal(hiddenType, "hiddenEnum64Changed", QMetaType.GenericLongEnumerator.class);
	    	Assertions.assertNotNull(sig);
	    	sig.connect(hiddenClassEnums::add);
	    }
    	{
	    	AbstractPrivateSignal1<QMetaType.GenericLongFlags> sig = QMetaObject.findSignal(hiddenType, "hiddenFlags64Changed", QMetaType.GenericLongFlags.class);
	    	Assertions.assertNotNull(sig);
	    	sig.connect(hiddenFlags::add);
    	}
    	QMetaMethod method = hiddenType.metaObject().method("setHiddenEnum64", QMetaType.GenericLongEnumerator.class);
    	Assertions.assertTrue(method!=null && method.isValid());
    	method.invoke(hiddenType, QVariant.convert(5, method.parameterType(0)));
    	method.invoke(hiddenType, QVariant.convert(9, method.parameterType(0)));
    	Assertions.assertEquals(2, hiddenClassEnums.size());
    	Assertions.assertEquals(5, hiddenClassEnums.get(0).value());
    	Assertions.assertEquals(9, hiddenClassEnums.get(1).value());
    	
    	method = hiddenType.metaObject().method("setHiddenFlags64", QMetaType.GenericLongFlags.class);
    	Assertions.assertTrue(method!=null && method.isValid());
    	method.invoke(hiddenType, 6);
    	method.invoke(hiddenType, 2);
    	Assertions.assertEquals(2, hiddenFlags.size());
    	Assertions.assertEquals(6, hiddenFlags.get(0).value());
    	Assertions.assertEquals(2, hiddenFlags.get(1).value());
    	
    	method = hiddenType.metaObject().method("hiddenEnum64");
    	Assertions.assertTrue(method!=null && method.isValid());
    	Assertions.assertEquals(9, ((QMetaType.GenericLongEnumerator)method.invoke(hiddenType)).value());

    	method = hiddenType.metaObject().method("hiddenFlags64");
    	Assertions.assertTrue(method!=null && method.isValid());
    	Assertions.assertEquals(2, ((QMetaType.GenericLongFlags)method.invoke(hiddenType)).value());
    	
    	Assertions.assertNotNull(hiddenType.metaObject().property("hiddenEnum64"));
    	Assertions.assertNotNull(hiddenType.metaObject().property("hiddenFlags64"));
    	Assertions.assertEquals(9, ((QMetaType.GenericLongEnumerator)hiddenType.property("hiddenEnum64")).value());
    	Assertions.assertEquals(2, ((QMetaType.GenericLongFlags)hiddenType.property("hiddenFlags64")).value());

    	hiddenType.setProperty("hiddenEnum64", 89);
    	Assertions.assertEquals(3, hiddenClassEnums.size());
    	Assertions.assertEquals(5, hiddenClassEnums.get(0).value());
    	Assertions.assertEquals(9, hiddenClassEnums.get(1).value());
    	Assertions.assertEquals(89, hiddenClassEnums.get(2).value());
    	
    	hiddenType.setProperty("hiddenFlags64", 79);
    	Assertions.assertEquals(3, hiddenFlags.size());
    	Assertions.assertEquals(6, hiddenFlags.get(0).value());
    	Assertions.assertEquals(2, hiddenFlags.get(1).value());
    	Assertions.assertEquals(79, hiddenFlags.get(2).value());
    }

	private static class LongEnumObject extends QObject {
		public enum LongEnum implements QtLongEnumerator {
			Small(5),
			Large(0x1_2345_6789L),
			Negative(-0x7_0000_0001L);

			private final long value;

			private LongEnum(long value) {
				this.value = value;
			}

			@Override
			public long value() {
				return value;
			}
		}

		public enum LongFlag implements QtLongFlagEnumerator {
			Low(0x1L),
			High(0x1_0000_0000L);

			private final long value;

			private LongFlag(long value) {
				this.value = value;
			}

			@Override
			public long value() {
				return value;
			}
		}

		public static final class LongFlags extends QLongFlags<LongFlag> {
			public LongFlags(long value) {
				super(value);
			}
		}

		@SuppressWarnings("unused")
		private LongEnum longEnum = LongEnum.Small;

		@QtPropertyReader
		public LongEnum longEnum() {
			return longEnum;
		}

		@QtPropertyWriter
		public void setLongEnum(LongEnum longEnum) {
			this.longEnum = longEnum;
		}
	}

	@Test
    public void test64BitEnumMetaData() {
		LongEnumObject object = new LongEnumObject();
		QMetaObject mo = object.metaObject();
		int index = mo.indexOfEnumerator("LongEnum");
		Assertions.assertTrue(index>=0);
		QMetaEnum metaEnum = mo.enumerator(index);
		Assertions.assertTrue(metaEnum.isValid());
		Assertions.assertTrue(metaEnum.is64Bit());
		Assertions.assertFalse(metaEnum.isFlag());
		Assertions.assertTrue(metaEnum.isScoped());
		Assertions.assertEquals(3, metaEnum.keyCount());
		Assertions.assertEquals(OptionalLong.of(5), metaEnum.value64(0));
		Assertions.assertEquals(OptionalLong.of(0x1_2345_6789L), metaEnum.value64(1));
		Assertions.assertEquals(OptionalLong.of(-0x7_0000_0001L), metaEnum.value64(2));
		Assertions.assertEquals(OptionalLong.of(0x1_2345_6789L), metaEnum.keyToValue64("Large"));
		Assertions.assertEquals("Large", metaEnum.valueToKey(0x1_2345_6789L));
		Assertions.assertEquals("Negative", metaEnum.valueToKey(-0x7_0000_0001L));
		Assertions.assertEquals(LongEnumObject.LongEnum.Large, metaEnum.resolve(0x1_2345_6789L));

		index = mo.indexOfEnumerator("LongFlags");
		Assertions.assertTrue(index>=0);
		QMetaEnum metaFlags = mo.enumerator(index);
		Assertions.assertTrue(metaFlags.isValid());
		Assertions.assertTrue(metaFlags.is64Bit());
		Assertions.assertTrue(metaFlags.isFlag());
		Assertions.assertTrue(metaFlags.isScoped());
		Assertions.assertEquals(OptionalLong.of(0x1_0000_0001L), metaFlags.keysToValue64("Low|High"));
		Assertions.assertEquals("Low|High", metaFlags.valueToKeys(0x1_0000_0001L).toString());

		Assertions.assertTrue(object.setProperty("longEnum", LongEnumObject.LongEnum.Negative));
		Assertions.assertEquals(LongEnumObject.LongEnum.Negative, object.property("longEnum"));
	}
}
