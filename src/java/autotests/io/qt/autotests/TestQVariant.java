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

import static org.junit.jupiter.api.Assertions.*;

import java.lang.reflect.*;
import java.util.*;
import java.util.concurrent.atomic.*;
import java.util.function.*;

import org.junit.jupiter.api.Assertions;

import io.qt.*;
import io.qt.autotests.generated.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

@QtApplication(AppType.QApplication)
public class TestQVariant extends ApplicationInitializer {
	
	private static boolean convertToQList = QLibraryInfo.version().compareTo(new QVersionNumber(6, 1, 0)) >= 0;
    
    @org.junit.jupiter.api.Test
    public void testQVariant_IntList() {
    	Object variant = Variants.getIntList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	assertEquals(QList.of(1, 2, 3, 4), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_IntSet() {
    	Object variant = Variants.getIntSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	assertEquals(QSet.of(1, 2, 3, 4), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_IntQueue() {
    	Object variant = Variants.getIntQueue();
    	assertNotNull(variant);
    	assertInstanceOf(QQueue.class, variant, variant.getClass().getName());
    	assertEquals(QQueue.of(1, 2, 3, 4), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_IntStack() {
    	Object variant = Variants.getIntStack();
    	assertNotNull(variant);
    	assertInstanceOf(QStack.class, variant, variant.getClass().getName());
    	assertEquals(QStack.of(1, 2, 3, 4), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_StringList() {
    	Object variant = Variants.getStringList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	assertEquals(new QStringList("S1", "S2", "S3", "S4"), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_StringSet() {
    	Object variant = Variants.getStringSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	assertEquals(QSet.of("S1", "S2", "S3", "S4"), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_StringQueue() {
    	Object variant = Variants.getStringQueue();
    	assertNotNull(variant);
    	assertInstanceOf(QQueue.class, variant, variant.getClass().getName());
    	assertEquals(QQueue.of("S1", "S2", "S3", "S4"), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_StringStack() {
    	Object variant = Variants.getStringStack();
    	assertNotNull(variant);
    	assertInstanceOf(QStack.class, variant, variant.getClass().getName());
    	assertEquals(QStack.of("S1", "S2", "S3", "S4"), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumList() {
    	Object variant = Variants.getUnknownEnumList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Collection<?>)variant).size());
    	int i = 101;
    	for(Object e : (Collection<?>)variant) {
    		assertInstanceOf(QtEnumerator.class, e);
    		assertEquals(i++, ((QtEnumerator)e).value());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumSet() {
    	Object variant = Variants.getUnknownEnumSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Collection<?>)variant).size());
    	QSet<Integer> values = new QSet<>(int.class);
    	for(Object e : (Collection<?>)variant) {
    		assertInstanceOf(QtEnumerator.class, e);
    		values.add(((QtEnumerator)e).value());
    	}
    	assertEquals(QSet.of(101, 102, 103, 104), values);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumQueue() {
    	Object variant = Variants.getUnknownEnumQueue();
    	assertNotNull(variant);
    	assertInstanceOf(QQueue.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Collection<?>)variant).size());
    	int i = 101;
    	for(Object e : (Collection<?>)variant) {
    		assertInstanceOf(QtEnumerator.class, e);
    		assertEquals(i++, ((QtEnumerator)e).value());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumStack() {
    	Object variant = Variants.getUnknownEnumStack();
    	assertNotNull(variant);
    	assertInstanceOf(QStack.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Collection<?>)variant).size());
    	int i = 101;
    	for(Object e : (Collection<?>)variant) {
    		assertInstanceOf(QtEnumerator.class, e);
    		assertEquals(i++, ((QtEnumerator)e).value());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_DirList() {
    	Object variant = Variants.getDirList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	assertEquals(QList.of(new QDir("/"), new QDir("/home")), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_DirSet() {
    	Object variant = Variants.getDirSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	assertEquals(new HashSet<>(Arrays.asList(new QDir("/"), new QDir("/home"))), variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_DirQueue() {
    	Object variant = Variants.getDirQueue();
    	assertNotNull(variant);
    	assertInstanceOf(Queue.class, variant, variant.getClass().getName());
    	assertEquals(Arrays.asList(new QDir("/"), new QDir("/home")), new ArrayList<>((Queue<?>)variant));
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_DirStack() {
    	Object variant = Variants.getDirStack();
    	assertNotNull(variant);
    	assertInstanceOf(QStack.class, variant, variant.getClass().getName());
    	assertEquals(Arrays.asList(new QDir("/"), new QDir("/home")), new ArrayList<>((QStack<?>)variant));
    }
    
	@org.junit.jupiter.api.Test
    public void testQVariant_ColorHash() {
    	Object variant = Variants.getColorHash();
    	assertNotNull(variant);
    	assertInstanceOf(QHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?,?> entry : ((Map<?,?>)variant).entrySet()) {
        	assertInstanceOf(QColor.class, entry.getKey());
        	assertInstanceOf(String.class, entry.getValue());
    	}
    	assertEquals(3, ((Map<?,?>)variant).size());
    	assertEquals("red", ((Map<?,?>)variant).get(new QColor(Qt.GlobalColor.red)));
    	assertEquals("green", ((Map<?,?>)variant).get(new QColor(Qt.GlobalColor.green)));
    	assertEquals("blue", ((Map<?,?>)variant).get(new QColor(Qt.GlobalColor.blue)));
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_IntMap() {
    	Object variant = Variants.getIntMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMap.class, variant, variant.getClass().getName());
    	for(QPair<?,?> entry : (QMap<?,?>)variant) {
        	assertInstanceOf(Integer.class, entry.first);
        	assertInstanceOf(String.class, entry.second);
    	}
    	assertEquals(3, ((Map<?,?>)variant).size());
    	assertEquals("Seven", ((Map<?,?>)variant).get(7));
    	assertEquals("Eleven", ((Map<?,?>)variant).get(11));
    	assertEquals("Forty-two", ((Map<?,?>)variant).get(42));
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumMap() {
    	Object variant = Variants.getUnknownEnumMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?,?> entry : ((Map<?,?>)variant).entrySet()) {
        	assertInstanceOf(QtEnumerator.class, entry.getKey());
        	assertEquals(entry.getValue(), ( (QtEnumerator)entry.getKey() ).value()-100);
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumHash() {
    	Object variant = Variants.getUnknownEnumHash();
    	assertNotNull(variant);
    	assertInstanceOf(QHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?,?> entry : ((Map<?,?>)variant).entrySet()) {
        	assertInstanceOf(QtEnumerator.class, entry.getKey());
        	assertEquals(entry.getValue(), ( (QtEnumerator)entry.getKey() ).value()-100);
    	}
    }
    
    static final Consumer<Collection<?>> variantConsumer = collection -> {
    	assertEquals(4, collection.size());
		int i=1;
		for (Object object : collection) {
    		assertInstanceOf(QObject.class, object);
			QObject qo = (QObject)object;
    		assertEquals("VariantTestObject", qo.metaObject().className());
    		assertEquals("VariantTestObject"+i, qo.objectName());
    		++i;
		}
	};
    
    @org.junit.jupiter.api.Test
    public void testQVariant_DirHash() {
    	Object variant = Variants.getDirHash();
    	assertNotNull(variant);
    	assertInstanceOf(QHash.class, variant, variant.getClass().getName());
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectList() {
    	Object variant = Variants.getTestObjectList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	variantConsumer.accept((List<?>)variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectSet() {
    	Object variant = Variants.getTestObjectSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Collection<?>)variant).size());
    	for(Object o : (Collection<?>)variant) {
    		assertInstanceOf(QObject.class, o);
    		QObject qobject = (QObject)o;
    		assertEquals("VariantTestObject", qobject.metaObject().className());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_QObjectSet() {
    	Object variant = Variants.getQObjectSet();
    	assertNotNull(variant);
    	assertInstanceOf(QSet.class, variant, variant.getClass().getName());
    	Set<?> set = (Set<?>)variant;
    	set.size();
    	HashSet<?> eqSet = new HashSet<>(Arrays.asList(QCoreApplication.instance(), QThread.currentThread(), QAbstractEventDispatcher.instance()));
    	set.equals(eqSet);
    	java.util.Iterator<?> iter = set.iterator();
    	if(iter.hasNext()) {
    		iter.next();
    	}
    	assertEquals(eqSet, variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectLinkedQueue() {
    	Object variant = Variants.getTestObjectQueue();
    	assertNotNull(variant);
    	assertInstanceOf(QQueue.class, variant, variant.getClass().getName());
    	variantConsumer.accept((Queue<?>)variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectStack() {
    	Object variant = Variants.getTestObjectStack();
    	assertNotNull(variant);
    	assertInstanceOf(QStack.class, variant, variant.getClass().getName());
    	variantConsumer.accept((QStack<?>)variant);
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectMap() {
    	Object variant = Variants.getTestObjectMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMap.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Map<?,?>)variant).size());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QObject.class, entry.getKey());
    		assertInstanceOf(Integer.class, entry.getValue());
   			assertEquals("VariantTestObject", ((QObject)entry.getKey()).metaObject().className());
    		String objectName = ((QObject)entry.getKey()).objectName();
    		if(((Integer)entry.getValue())==100) {
    			assertTrue(objectName.startsWith("VariantTestObject"));
    		}else {
    			assertEquals(String.format("VariantTestObject%1$s", entry.getValue()), objectName);
    		}
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectHash() {
    	Object variant = Variants.getTestObjectHash();
    	assertNotNull(variant);
    	assertInstanceOf(QHash.class, variant, variant.getClass().getName());
    	assertEquals(4, ((Map<?,?>)variant).size());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QObject.class, entry.getKey());
    		assertInstanceOf(Integer.class, entry.getValue());
    		String objectName = ((QObject)entry.getKey()).objectName();
   			assertEquals("VariantTestObject", ((QObject)entry.getKey()).metaObject().className());
   			assertEquals(String.format("VariantTestObject%1$s", entry.getValue()), objectName);
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownValueList() {
    	Object variant = Variants.getUnknownValueList();
    	assertNotNull(variant);
    	assertInstanceOf(QList.class, variant, variant.getClass().getName());
    	assertEquals(1, ((Collection<?>)variant).size());
    	for(Object o : (Collection<?>)variant) {
    		assertInstanceOf(QMetaType.GenericValue.class, o);
    		assertEquals("UnknownValue", ((QMetaType.GenericTypeInterface)o).metaType().name().toString());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownValueHash() {
    	Object variant = Variants.getUnknownValueHash();
    	assertNotNull(variant);
    	assertInstanceOf(Map.class, variant, variant.getClass().getName());
    	assertEquals(1, ((Map<?,?>)variant).size());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QMetaType.GenericValue.class, entry.getKey());
    		assertEquals("UnknownValue", ((QMetaType.GenericTypeInterface)entry.getKey()).metaType().name().toString());
    		assertEquals(1, entry.getValue());
    	}
    }
    
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownValueMap() {
    	Object variant = Variants.getUnknownValueMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMap.class, variant, variant.getClass().getName());
    	assertEquals(1, ((Map<?,?>)variant).size());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QMetaType.GenericValue.class, entry.getKey());
    		assertEquals("UnknownValue", ((QMetaType.GenericTypeInterface)entry.getKey()).metaType().name().toString());
    		assertEquals(1, entry.getValue());
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_StringMultiMap() {
    	Object variant = Variants.getStringMultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	assertEquals(8, ((QMultiMap<?,?>)variant).size());
    	for(Map.Entry<?, ?> entry : ((QMultiMap<?,?>)variant).entrySet()) {
    		assertInstanceOf(String.class, entry.getKey(), ""+entry.getKey());
    		assertTrue(entry.getKey().toString().startsWith("TEST"), ""+entry.getKey());
    		assertInstanceOf(List.class, entry.getValue(), ""+entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size(), "size of "+entry.getKey());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
			}
    		assertEquals(list.get(0), 200 + (Integer)list.get(1));
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_TestObjectMultiMap() {
    	Object variant = Variants.getTestObjectMultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QObject.class, entry.getKey());
    		assertEquals("VariantTestObject", ((QObject)entry.getKey()).metaObject().className());
    		assertTrue(((QObject)entry.getKey()).objectName().startsWith("VariantTestObject"));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size(), "value size for "+entry.getKey());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
			}
    		assertEquals(list.get(0), 200 + (Integer)list.get(1));
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_Int16MultiMap() {
    	Object variant = Variants.getInt16MultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(Short.class, entry.getKey());
    		assertTrue(Short.valueOf((short)3).equals(entry.getKey()) || Short.valueOf((short)7).equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertTrue(Long.valueOf(1).equals(object)
    					|| Long.valueOf(2).equals(object)
    					|| Long.valueOf(501).equals(object)
    					|| Long.valueOf(502).equals(object),
    					   "unexpeced value: "+object
					);
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_StringMultiHash() {
    	Object variant = Variants.getStringMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(String.class, entry.getKey());
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
			}
    		assertEquals(list.get(0), 200 + (Integer)list.get(1));
    		assertEquals(entry.getKey(), String.format("TEST%1$s", list.get(1)));
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_String64MultiHash() {
    	Object variant = Variants.getString64MultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(String.class, entry.getKey());
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Long.class, object);
			}
    		assertEquals(list.get(0), 200 + (Long)list.get(1));
    		assertEquals(entry.getKey(), String.format("TEST%1$s", list.get(1)));
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_String16MultiHash() {
    	Object variant = Variants.getString16MultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(String.class, entry.getKey());
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Short.class, object);
			}
    		assertEquals(list.get(0), (short)(200 + (Short)list.get(1)));
    		assertEquals(entry.getKey(), String.format("TEST%1$s", list.get(1)));
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_String8MultiHash() {
    	Object variant = Variants.getString8MultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(String.class, entry.getKey());
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Byte.class, object);
			}
    		assertEquals(list.get(0), (byte)(20 + (Byte)list.get(1)));
    		assertEquals(entry.getKey(), String.format("TEST%1$s", list.get(1)));
    	}
    }
    	
	@org.junit.jupiter.api.Test
    public void testQVariant_TestObjectMultiHash() {
    	Object variant = Variants.getTestObjectMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QObject.class, entry.getKey());
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
			}
    		assertEquals(list.get(0), 200 + (Integer)list.get(1));
    		assertEquals(String.format("VariantTestObject%1$s", list.get(1)), ((QObject)entry.getKey()).objectName());
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumMultiHash() {
    	Object variant = Variants.getUnknownEnumMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QtEnumerator.class, entry.getKey());
			assertTrue(Integer.valueOf(101).equals(((QtEnumerator)entry.getKey()).value()) 
					|| Integer.valueOf(102).equals(((QtEnumerator)entry.getKey()).value()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
    			assertTrue(Integer.valueOf(1).equals(object) 
    					|| Integer.valueOf(2).equals(object) 
    					|| Integer.valueOf(501).equals(object) 
    					|| Integer.valueOf(502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_ColorMultiHash() {
    	Object variant = Variants.getColorMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QColor.class, entry.getKey());
			assertTrue(new QColor(Qt.GlobalColor.red).equals(entry.getKey()) 
					|| new QColor(Qt.GlobalColor.green).equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(String.class, object);
    			assertTrue("A".equals(object) 
    					|| "B".equals(object) 
    					|| "C".equals(object) 
    					|| "D".equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_ColorMultiMap() {
    	Object variant = Variants.getColorMultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QColor.class, entry.getKey());
			assertTrue(new QColor(Qt.GlobalColor.red).equals(entry.getKey()) 
					|| new QColor(Qt.GlobalColor.green).equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		//assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Short.class, object);
    			assertTrue(Short.valueOf((short)1).equals(object) 
    					|| Short.valueOf((short)2).equals(object) 
    					|| Short.valueOf((short)501).equals(object) 
    					|| Short.valueOf((short)502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_Int64MultiHash() {
    	Object variant = Variants.getInt64MultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(Long.class, entry.getKey());
			assertTrue(Long.valueOf(3).equals(entry.getKey()) 
					|| Long.valueOf(7).equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Long.class, object);
    			assertTrue(Long.valueOf(1).equals(object) 
    					|| Long.valueOf(2).equals(object) 
    					|| Long.valueOf(501).equals(object) 
    					|| Long.valueOf(502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_Int16MultiHash() {
    	Object variant = Variants.getInt16MultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(Short.class, entry.getKey());
			assertTrue(Short.valueOf((short)3).equals(entry.getKey()) 
					|| Short.valueOf((short)7).equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Long.class, object);
    			assertTrue(Long.valueOf(1).equals(object) 
    					|| Long.valueOf(2).equals(object) 
    					|| Long.valueOf(501).equals(object) 
    					|| Long.valueOf(502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_CharMultiHash() {
    	Object variant = Variants.getCharMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(Byte.class, entry.getKey());
			assertTrue(Byte.valueOf((byte)'a').equals(entry.getKey()) 
					|| Byte.valueOf((byte)'b').equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Short.class, object);
    			assertTrue(Short.valueOf((short)1).equals(object) 
    					|| Short.valueOf((short)2).equals(object) 
    					|| Short.valueOf((short)501).equals(object) 
    					|| Short.valueOf((short)502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_UnknownEnumMultiMap() {
    	Object variant = Variants.getUnknownEnumMultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(QtEnumerator.class, entry.getKey());
			assertTrue(Integer.valueOf(101).equals(((QtEnumerator)entry.getKey()).value()) 
					|| Integer.valueOf(102).equals(((QtEnumerator)entry.getKey()).value()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Integer.class, object);
    			assertTrue(Integer.valueOf(1).equals(object) 
    					|| Integer.valueOf(2).equals(object) 
    					|| Integer.valueOf(501).equals(object) 
    					|| Integer.valueOf(502).equals(object));
			}
    	}
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_RectFMultiHash() {
    	Object variant = Variants.getRectFMultiHash();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiHash.class, variant, variant.getClass().getName());
    }
    	
    @org.junit.jupiter.api.Test
    public void testQVariant_CharMultiMap() {
    	Object variant = Variants.getCharMultiMap();
    	assertNotNull(variant);
    	assertInstanceOf(QMultiMap.class, variant, variant.getClass().getName());
    	for(Map.Entry<?, ?> entry : ((Map<?,?>)variant).entrySet()) {
    		assertInstanceOf(Byte.class, entry.getKey());
			assertTrue(Byte.valueOf((byte)'a').equals(entry.getKey()) 
					|| Byte.valueOf((byte)'b').equals(entry.getKey()));
    		assertInstanceOf(List.class, entry.getValue());
    		List<?> list = (List<?>)entry.getValue();
    		assertEquals(2, list.size());
    		for (Object object : list) {
    			assertInstanceOf(Short.class, object);
    			assertTrue(Short.valueOf((short)1).equals(object) 
    					|| Short.valueOf((short)2).equals(object) 
    					|| Short.valueOf((short)501).equals(object) 
    					|| Short.valueOf((short)502).equals(object));
			}
    	}
	}
    
    @org.junit.jupiter.api.Test
    public void run_QVariantString() {
        Object variant = "this is my string";
        String expectedString = "this is my string";
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("this is my string");
        int expectedInt = 0;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime(expectedDate, expectedTime);
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofChar('t', 'h', 'i', 's', ' ', 'i', 's', ' ', 'm', 'y', ' ', 's', 't', 'r', 'i', 'n', 'g');

        testQVariant("Normal string", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray, false, expectedChar,
                false, expectedDate, true, expectedTime, true, expectedDateTime, true, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantByteArray() {
        Object variant = new QByteArray("this is my string");
        String expectedString = "this is my string";
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("this is my string");
        int expectedInt = 0;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime();
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofByte((byte)'t', (byte)'h', (byte)'i', (byte)'s', (byte)' ', (byte)'i', (byte)'s', (byte)' ', (byte)'m', (byte)'y', (byte)' ', (byte)'s', (byte)'t', (byte)'r', (byte)'i', (byte)'n', (byte)'g');

        testQVariant("QByteArray", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray,
                false, expectedChar, false, expectedDate, false, expectedTime, false, expectedDateTime, false, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantObject() {
        Object variant = new QObject();
        String expectedString = variant.toString();
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("");
        int expectedInt = 0;
        boolean expectedBool = false;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime(expectedDate, expectedTime);
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<Object> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();

        testQVariant("java.lang.Object", variant, expectedDouble, false, expectedString, true, expectedByteArray, false, expectedInt, false, expectedBool, false,
                expectedBitArray, false, expectedChar, false, expectedDate, false, expectedTime, false, expectedDateTime, false, expectedPoint, false, expectedPointF, false, expectedRect, false,
                expectedRectF, false, expectedSize, false, expectedSizeF, false, expectedList, false, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantStringDouble() {
        Object variant = "123.456";
        String expectedString = "123.456";
        double expectedDouble = 123.456;
        QByteArray expectedByteArray = new QByteArray("123.456");
        int expectedInt = 0;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime();
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofChar('1', '2', '3', '.', '4', '5', '6');

        testQVariant("String double", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray,
                false, expectedChar, false, expectedDate, true, expectedTime, true, expectedDateTime, true, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantByteArrayDouble() {
        Object variant = new QByteArray("456.789");;
        String expectedString = "456.789";
        double expectedDouble = 456.789;
        QByteArray expectedByteArray = new QByteArray("456.789");
        int expectedInt = 0;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime(expectedDate, expectedTime);
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofByte((byte)'4', (byte)'5', (byte)'6', (byte)'.', (byte)'7', (byte)'8', (byte)'9');

        testQVariant("Byte array double", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true,
                expectedBitArray, false, expectedChar, false, expectedDate, false, expectedTime, false, expectedDateTime, false, expectedPoint, false, expectedPointF, false, expectedRect, false,
                expectedRectF, false, expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantStringInteger() {
        Object variant = "321";
        String expectedString = "321";
        double expectedDouble = 321.0;
        QByteArray expectedByteArray = new QByteArray("321");
        int expectedInt = 321;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime(expectedDate, expectedTime);
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofChar('3', '2', '1');

        testQVariant("String integer", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray,
                false, expectedChar, false, expectedDate, true, expectedTime, true, expectedDateTime, true, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantStringBooleanFalse() {
        Object variant = "FaLsE";
        String expectedString = "FaLsE";
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("FaLsE");
        int expectedInt = 0;
        boolean expectedBool = false;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime();
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofChar('F', 'a', 'L', 's', 'E');

        testQVariant("String boolean", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray,
                false, expectedChar, false, expectedDate, true, expectedTime, true, expectedDateTime, true, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantBooleanTrue() {
        Object variant = "tRUe";;
        String expectedString = "tRUe";;
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("tRUe");
        int expectedInt = 0;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime();
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<?> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();
        if(convertToQList)
        	expectedList = QList.ofChar('t', 'R', 'U', 'e');

        testQVariant("String boolean (true)", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true,
                expectedBitArray, false, expectedChar, false, expectedDate, true, expectedTime, true, expectedDateTime, true, expectedPoint, false, expectedPointF, false, expectedRect, false,
                expectedRectF, false, expectedSize, false, expectedSizeF, false, expectedList, convertToQList, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantDouble() {
        Object variant = 123.567;
        String expectedString = "123.567";
        double expectedDouble = 123.567;
        QByteArray expectedByteArray = new QByteArray("123.567");
        int expectedInt = 123;
        boolean expectedBool = true;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime(expectedDate, expectedTime);
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<Object> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();

        testQVariant("Double", variant, expectedDouble, true, expectedString, true, expectedByteArray, true, expectedInt, true, expectedBool, true, expectedBitArray, false,
                expectedChar, false, expectedDate, false, expectedTime, false, expectedDateTime, false, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, false, expectedMap, false);
    }

    @org.junit.jupiter.api.Test
    public void run_QVariantNull() {
        Object variant = null;
        String expectedString = "";
        double expectedDouble = 0.0;
        QByteArray expectedByteArray = new QByteArray("");
        int expectedInt = 0;
        boolean expectedBool = false;
        QBitArray expectedBitArray = new QBitArray();
        char expectedChar = 0;
        QDate expectedDate = new QDate();
        QTime expectedTime = new QTime();
        QDateTime expectedDateTime = new QDateTime();
        QPoint expectedPoint = new QPoint();
        QPointF expectedPointF = new QPointF();
        QRect expectedRect = new QRect();
        QRectF expectedRectF = new QRectF();
        QSize expectedSize = new QSize();
        QSizeF expectedSizeF = new QSizeF();
        List<Object> expectedList = QList.createVariantList();
        Map<String, Object> expectedMap = QMap.createVariantMap();

        testQVariant("Null", variant, expectedDouble, false, expectedString, true, expectedByteArray, true, expectedInt, false, expectedBool, false, expectedBitArray, false,
                expectedChar, false, expectedDate, false, expectedTime, false, expectedDateTime, false, expectedPoint, false, expectedPointF, false, expectedRect, false, expectedRectF, false,
                expectedSize, false, expectedSizeF, false, expectedList, false, expectedMap, false);

    }

    public void testQVariant(String name, Object object, double expectedDouble, boolean canConvertDouble, String expectedString, boolean canConvertString, QByteArray expectedByteArray,
            boolean canConvertByteArray, int expectedInt, boolean canConvertInt, boolean expectedBool, boolean canConvertBool, QBitArray expectedBitArray, boolean canConvertBitArray,
            char expectedChar, boolean canConvertChar, QDate expectedDate, boolean canConvertDate, QTime expectedTime, boolean canConvertTime, QDateTime expectedDateTime,
            boolean canConvertDateTime, QPoint expectedPoint, boolean canConvertPoint, QPointF expectedPointF, boolean canConvertPointF, QRect expectedRect, boolean canConvertRect,
            QRectF expectedRectF, boolean canConvertRectF, QSize expectedSize, boolean canConvertSize, QSizeF expectedSizeF, boolean canConvertSizeF,
            List<?> expectedList, boolean canConvertList, Map<?, ?> expectedMap, boolean canConvertMap) {

        assertEquals(canConvertString, QVariant.canConvertToString(object), "Can convert String");
        assertEquals(canConvertByteArray, QVariant.canConvertToByteArray(object), "Can convert ByteArray");
        assertEquals(canConvertBitArray, QVariant.canConvertToBitArray(object), "Can convert BitArray");
        assertEquals(canConvertChar, QVariant.canConvertToChar(object), "Can convert Char");
        assertEquals(canConvertDate, QVariant.canConvertToDate(object), "Can convert Date");
        assertEquals(canConvertTime, QVariant.canConvertToTime(object), "Can convert Time");
        assertEquals(canConvertDateTime, QVariant.canConvertToDateTime(object), "Can convert DateTime");
        assertEquals(canConvertPoint, QVariant.canConvertToPoint(object), "Can convert Point");
        assertEquals(canConvertPointF, QVariant.canConvertToPointF(object), "Can convert PointF");
        assertEquals(canConvertRect, QVariant.canConvertToRect(object), "Can convert Rect");
        assertEquals(canConvertRectF, QVariant.canConvertToRectF(object), "Can convert RectF");
        assertEquals(canConvertSize, QVariant.canConvertToSize(object), "Can convert Size");
        assertEquals(canConvertSizeF, QVariant.canConvertToSizeF(object), "Can convert SizeF");
        assertEquals(canConvertList, QVariant.canConvertToList(object), "Can convert List");
        assertEquals(canConvertMap, QVariant.canConvertToMap(object), "Can convert Map");
        assertEquals(canConvertDouble, QVariant.canConvertToDouble(object), "Can convert Double");
        assertEquals(canConvertInt, QVariant.canConvertToInt(object), "Can convert Int");
        assertEquals(canConvertBool, QVariant.canConvertToBoolean(object), "Can convert Bool");

        assertEquals(expectedString, QVariant.toString(object));
        assertEquals(expectedDouble, QVariant.toDouble(object), 0.0);
        assertEquals(expectedInt, QVariant.toInt(object));
        assertEquals(expectedBool, QVariant.toBoolean(object));
        assertEquals(expectedBitArray, QVariant.toBitArray(object));
        assertEquals(expectedChar, QVariant.toChar(object));
        assertEquals(expectedDate, QVariant.toDate(object));
        assertEquals(expectedTime, QVariant.toTime(object));
        assertEquals(expectedDateTime, QVariant.toDateTime(object));
        assertEquals(expectedPoint.x(), QVariant.toPoint(object).x());
        assertEquals(expectedPoint.y(), QVariant.toPoint(object).y());
        assertEquals(expectedPointF.x(), QVariant.toPointF(object).x(), 0.0);
        assertEquals(expectedPointF.y(), QVariant.toPointF(object).y(), 0.0);
        assertEquals(expectedRect.left(), QVariant.toRect(object).left());
        assertEquals(expectedRect.top(), QVariant.toRect(object).top());
        assertEquals(expectedRect.right(), QVariant.toRect(object).right());
        assertEquals(expectedRect.bottom(), QVariant.toRect(object).bottom());
        assertEquals(expectedRectF.left(), QVariant.toRectF(object).left(), 0.0);
        assertEquals(expectedRectF.top(), QVariant.toRectF(object).top(), 0.0);
        assertEquals(expectedRectF.bottom(), QVariant.toRectF(object).bottom(), 0.0);
        assertEquals(expectedRectF.right(), QVariant.toRectF(object).right(), 0.0);
        assertEquals(expectedSize.width(), QVariant.toSize(object).width());
        assertEquals(expectedSize.height(), QVariant.toSize(object).height());
        assertEquals(expectedSizeF.width(), QVariant.toSizeF(object).width(), 0.0);
        assertEquals(expectedSizeF.height(), QVariant.toSizeF(object).height(), 0.0);
        assertEquals(expectedList, QVariant.toList(object));
        assertEquals(expectedMap, QVariant.toMap(object));
        {
            QByteArray ba = QVariant.toByteArray(object);
            assertEquals(expectedByteArray.size(), ba.size());
            for (int i = 0; i < ba.size(); ++i) {
                assertEquals(expectedByteArray.at(i), ba.at(i));
            }
        }
    }

    @org.junit.jupiter.api.Test
    public void run_QByteArray_toString() {
        byte data[] = {'a', 'e', 'r', 'y', 'n'};

        // Normal construction
        assertEquals(new QByteArray(data).toString(), "aeryn");

        // String construction
        assertEquals(new QByteArray("aeryn").toString(), "aeryn");

        // Using int, char constructor
        assertEquals(new QByteArray(5, (byte) 'a').toString(), "aaaaa");
    }

    private class DataPrimitive {
        public Object value;
        public String methodName;

        public DataPrimitive(Object value, String methodName) {
            this.value = value;
            this.methodName = methodName;
        }
    }

    @org.junit.jupiter.api.Test
    public void run_primitives() {
        DataPrimitive[] data = { new DataPrimitive(Long.valueOf(3), "currentQInt64"),
                new DataPrimitive(Long.valueOf(4), "currentQUInt64"), 
                new DataPrimitive(Integer.valueOf(5), "currentQInt32"),
                new DataPrimitive(Integer.valueOf(6), "currentQUInt32"),
                new DataPrimitive(Short.valueOf((short) 7), "currentQInt16"),
                new DataPrimitive(Short.valueOf((short) 8), "currentQUInt16"),
                new DataPrimitive(Byte.valueOf((byte) 9), "currentQInt8"),
                new DataPrimitive(Byte.valueOf((byte) 10), "currentQUInt8"),
                new DataPrimitive(Float.valueOf(11), "currentFloat"),
                new DataPrimitive(Double.valueOf(12), "currentDouble"),
                new DataPrimitive(Character.valueOf('\u2211'), "currentQChar") };

        for (int i = 0; i < data.length; i++) {
            Object value = data[i].value;
            String methodName = data[i].methodName;
            Variants v = new Variants();
            Object returned = v.pushThrough(value);
            assertTrue(v.isValid());
            Object nativlySet = null;

            try {
                Method method = Variants.class.getMethod(methodName);
                nativlySet = method.invoke(v);
            } catch (Exception e) {
                System.err.println("Failed to call: " + methodName);
                e.printStackTrace();
            }
            assertEquals(value, nativlySet, methodName);
            assertEquals(value, returned, methodName);
        }
    }

    @org.junit.jupiter.api.Test
    public void run_primitives2() {
        Variants v = new Variants();

        int value = 1;

        long the_long = ++value;
        v.pushThrough(the_long);
        assertEquals(v.currentQInt64(), the_long);

        long the_ulong = ++value;
        v.pushThrough(the_ulong);
        assertEquals(v.currentQUInt64(), the_ulong);

        int the_int = ++value;
        v.pushThrough(the_int);
        assertEquals(v.currentQInt32(), the_int);

        int the_uint = ++value;
        v.pushThrough(the_uint);
        assertEquals(v.currentQUInt32(), the_uint);

        char the_short = (char) ++value;
        v.pushThrough(the_short);

        assertEquals(v.currentQInt16(), the_short);

        char the_ushort = (char) ++value;
        v.pushThrough(the_ushort);
        assertEquals(v.currentQUInt16(), the_ushort);

        byte the_byte = (byte) ++value;
        v.pushThrough(the_byte);
        assertEquals(v.currentQInt8(), the_byte);

        byte the_ubyte = (byte) ++value;
        v.pushThrough(the_ubyte);
        assertEquals(v.currentQUInt8(), the_ubyte);
    }

    @org.junit.jupiter.api.Test
    public void run_JObjectWrapper_test() {
        Variants v = new Variants();

        v.pushThrough(new Object() {
            @Override
            public String toString() {
                return "abcd";
            }
        });
        assertEquals("abcd", v.currentToString());
    }
	
	@org.junit.jupiter.api.Test
    public void run_boolean_test() {
        Variants v = new Variants();
		v.pushThrough(true);
        assertTrue(v.currentToBoolean());
		v.pushThrough(false);
        assertFalse(v.currentToBoolean());
		v.pushThrough(1);
        assertTrue(v.currentToBoolean());
		v.pushThrough(0);
        assertFalse(v.currentToBoolean());
		v.pushThrough("true");
        assertTrue(v.currentToBoolean());
		v.pushThrough("false");
        assertFalse(v.currentToBoolean());
		v.pushThrough(new Object());
        assertFalse(v.currentToBoolean());
    }
	
	@org.junit.jupiter.api.Test
    public void run_double_test() {
        Variants v = new Variants();
		v.pushThrough(1.1);
        assertEquals(1.1, v.currentToDouble(), 0.000001);
		v.pushThrough(1);
        assertEquals(1.0, v.currentToDouble(), 0.000001);
		v.pushThrough(4l);
        assertEquals(4.0, v.currentToDouble(), 0.000001);
		v.pushThrough("9");
        assertEquals(9, v.currentToDouble(), 0.000001);
		v.pushThrough("54.7");
        assertEquals(54.7, v.currentToDouble(), 0.000001);
		v.pushThrough(new Object());
		assertEquals(0.0, v.currentToDouble(), 0.000001);
    }
	
	@org.junit.jupiter.api.Test
    public void run_int_test() {
        Variants v = new Variants();
		v.pushThrough(1);
        assertEquals(1, v.currentToInt());
		v.pushThrough(4l);
        assertEquals(4, v.currentToInt());
		v.pushThrough("9");
        assertEquals(9, v.currentToInt());
		v.pushThrough(54.3);
        assertEquals(54, v.currentToInt());
		v.pushThrough(54.7);
        assertEquals(55, v.currentToInt());
		v.pushThrough(new Object());
		assertEquals(0, v.currentToInt());
    }

    @org.junit.jupiter.api.Test
    public void run_QEnumerator_test() {
        Variants v = new Variants();
        Object pushedObject = v.pushThrough(Qt.ArrowType.UpArrow);
        assertEquals(Qt.ArrowType.UpArrow, pushedObject);
        assertEquals(Qt.ArrowType.UpArrow.value(), v.currentToInt());
        assertEquals(Qt.ArrowType.UpArrow.toString(), v.currentToString());
    }

    @org.junit.jupiter.api.Test
    public void run_QFlags_test() {
		Variants v = new Variants();
		Qt.GestureFlags flags = new Qt.GestureFlags(Qt.GestureFlag.IgnoredGesturesPropagateToParent, Qt.GestureFlag.ReceivePartialGestures);
        Object pushedObject = v.pushThrough(flags);
        assertEquals(flags, pushedObject);
        assertEquals(flags.value(), v.currentToInt());
//        assertEquals(flags.toString(), v.currentToString());
    }
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_DockWidgetArea(){
		Object value = Variants.getDockWidgetArea();
		assertNotNull(value);
		assertEquals(Qt.DockWidgetArea.class, value.getClass());
		assertEquals(Qt.DockWidgetArea.BottomDockWidgetArea, value);
	}
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_DockWidgetAreas(){
		Object value = Variants.getDockWidgetAreas();
		assertNotNull(value);
		assertEquals(Qt.DockWidgetAreas.class, value.getClass());
		assertEquals(new Qt.DockWidgetAreas(Qt.DockWidgetArea.LeftDockWidgetArea, Qt.DockWidgetArea.BottomDockWidgetArea), value);
	}
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_PageSize(){
		Object value = Variants.getPageSize();
		assertNotNull(value);
		assertEquals(QPageSize.class, value.getClass());
		assertEquals(new QSize(20,20), ((QPageSize)value).sizePoints());
	}
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_SharedPointerOfWidget(){
		Object value = Variants.getSharedPointerOfWidget();
		assertNotNull(value);
		assertEquals(QLabel.class, value.getClass());
		assertEquals("TEST_TEXT", ((QLabel)value).text());
	}
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_SpinBox(){
		Object value = Variants.getSpinBox();
		assertNotNull(value);
		assertEquals(QSpinBox.class, value.getClass());
		((QSpinBox)value).dispose();
	}
	
	@org.junit.jupiter.api.Test
    public void test_QVariant_DirPair(){
		Object value = Variants.getDirPair();
		assertNotNull(value);
		assertEquals(QPair.class, value.getClass());
		QPair<?,?> pair = (QPair<?,?>)value;
		assertNotNull(pair.first);
		assertNotNull(pair.second);
		assertEquals(QDir.class, pair.first.getClass());
		assertEquals(String.class, pair.second.getClass());
		assertEquals(new QDir("/"), pair.first);
		assertEquals("ROOT", pair.second);
	}


    private boolean itemChangeCalled = false;
    @org.junit.jupiter.api.Test
    public void run_interfaces_passed_as_QVariant() {
    	Object[] result = {null};
        QGraphicsPixmapItem it = new QGraphicsPixmapItem() {

            @QtUninvokable
            public Object itemChange(QGraphicsItem.GraphicsItemChange change, Object value) {
            	if(change == QGraphicsItem.GraphicsItemChange.ItemChildAddedChange) {
            		result[0] = value;
            	}
                itemChangeCalled = change == QGraphicsItem.GraphicsItemChange.ItemChildRemovedChange
                                          && value instanceof QGraphicsPixmapItem;
                return super.itemChange(change, value);
            }
        };

        itemChangeCalled = false;
        // Note that ChildAddedChange will send an incomplete Object to itemChange. This is documented
        // to happen in C++ as well, since the change event is posted from the child's constructor.
        QGraphicsPixmapItem it2 = new QGraphicsPixmapItem(it);
        it2.setParentItem(null);
        assertTrue(itemChangeCalled);
        assertEquals(it2, result[0], "not able to find correct java object during native constructor call");
    }
    
    @org.junit.jupiter.api.Test
    public void testGraphicsItemParentItem() {
    	QGraphicsItem parent = new QGraphicsWidget();
    	QGraphicsObject child = new QGraphicsObject() {
			@Override
			public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
			}
			
			@Override
			public QRectF boundingRect() {
				return new QRectF();
			}

			@Override
			protected Object itemChange(GraphicsItemChange change, Object value) {
				return super.itemChange(change, value);
			}
		};
		child.setParentItem(parent);
		assertEquals(parent, child.parentItem());
		parent = new QGraphicsItem() {
			@Override
			public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
			}
			
			@Override
			public QRectF boundingRect() {
				return new QRectF();
			}
		};
		child.setParentItem(parent);
		assertEquals(parent, child.parentItem());
    }
    
    @org.junit.jupiter.api.Test
	public void testGraphicsItemConstruction() {
		AtomicReference<Object> itemChange = new AtomicReference<>();
		class GraphicsWidget extends QGraphicsWidget{
			GraphicsWidget(@Nullable QGraphicsItem parent) {
				super(parent);
			}
			@Override
			protected Object itemChange(@NonNull GraphicsItemChange change, Object value) {
				switch(change) {
				case ItemChildAddedChange:
					itemChange.set(value);
					break;
				default:
					break;
				}
				// Error in typemanager.cpp: 8316
				// code needs to detect whether in initialization
				return super.itemChange(change, value);
			}
		}
		GraphicsWidget w = new GraphicsWidget(null);
		GraphicsWidget child = new GraphicsWidget(w);
		Assertions.assertEquals(child, itemChange.get());
	}
    
    @org.junit.jupiter.api.Test 
    public void testRuntimeMetaTypes() {
    	QObject object = Variants.createInternalObject(null);
    	try {
    		Class<?> qvecClass = QList.class;
	    	Map<String,Object> sentArguments = new TreeMap<>();
	    	sentArguments.put("test1", Arrays.asList(new QPair<>("file1", new QFileInfo(QDir.currentPath())), new QPair<>("file2", new QFileInfo(QDir.rootPath()))));
	    	sentArguments.put("test2", new QPair<>("file", Arrays.asList(new QFileInfo(QDir.rootPath()))));
	    	sentArguments.put("test3", Arrays.asList("STRG", 9, 4.5, new Object(), new QObject()));
	    	sentArguments.put("test5", new HashSet<>(Arrays.asList(new QPoint(1,2), new QPoint(3,4))));
	    	sentArguments.put("test6", new HashSet<>(Arrays.asList(object, QApplication.instance())));
	    	sentArguments.put("test7", new HashSet<>(Arrays.asList(new QComboBox(), new QComboBox(), new QComboBox(), new QComboBox())));
	    	sentArguments.put("test8", Arrays.asList(2,4,6,8));
	    	sentArguments.put("test9", Arrays.asList(Arrays.asList(2,4,6,8), Arrays.asList(3,5,7,9)));
	    	sentArguments.put("test10", mapOf("file1", new QFileInfo(QDir.rootPath())));
	    	sentArguments.put("test11", Arrays.asList(Arrays.asList(2,4,6,8), Arrays.asList(3,5,7,9)));
	    	sentArguments.put("test12", mapOf((byte)5, Arrays.asList(2,4,6,8), (byte)9, Arrays.asList(3,5,7,9)));
	    	sentArguments.put("test13", mapOf((byte)5, Arrays.asList(2,4,6,8), (byte)9, Arrays.asList(3,5,7,9)));
	    	sentArguments.put("test14", mapOf(new QUrl.FormattingOptions(QUrl.FormattingOption.DecodeReserved), Arrays.asList(Arrays.asList(2,4,6,8), Arrays.asList(3,5,7,9))));
	    	sentArguments.put("test15", new ArrayDeque<>(Arrays.asList(Arrays.asList(2,4,6,8), Arrays.asList(3,5,7,9))));
	    	sentArguments.put("test16", Arrays.asList(new QPair<>("object1", QApplication.instance()), new QPair<>("object2", object)));
	    	sentArguments.put("test17", Arrays.asList(new QGraphicsItemGroup(), new QGraphicsSimpleTextItem()));
	    	sentArguments.put("test18", mapOf(new QUrl.FormattingOptions(QUrl.FormattingOption.DecodeReserved), Arrays.asList(Arrays.asList(2,4,6,8), Arrays.asList(3,5,7,9))));
	
	        Map<String,Object> receivedArguments = new TreeMap<>();
	    	for(QMetaMethod m : object.metaObject().methods()) {
//	    		System.out.println(m.cppMethodSignature() + " = " + m.methodSignature());
	    		if(m.methodType()==QMetaMethod.MethodType.Signal && m.parameterTypes().size()==1) {
	    			QMetaObject.AbstractPrivateSignal1<?> signal = (QMetaObject.AbstractPrivateSignal1<?>)m.toSignal(object);
	    			String name = m.name().toString();
	    			signal.connect(p->receivedArguments.put(name, p));
	    		}
	    		if(m.name().startsWith("_") && sentArguments.containsKey(m.name().toString().substring(1))) {
	    			m.invoke(object, sentArguments.get(m.name().toString().substring(1)));
	    		}
	    	}
	    	if(sentArguments.containsKey("test1")) {
	    		assertEquals(sentArguments.get("test1"), receivedArguments.get("test1"));
	    	}
	    	
	    	if(sentArguments.containsKey("test2")) {
		    	assertNotNull(receivedArguments.get("test2"));
		    	assertEquals(QPair.class, receivedArguments.get("test2").getClass());
		    	assertEquals(((QPair<?,?>)sentArguments.get("test2")).first, ((QPair<?,?>)receivedArguments.get("test2")).first);
		    	assertEquals(QQueue.class, ((QPair<?,?>)receivedArguments.get("test2")).second.getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)((QPair<?,?>)sentArguments.get("test2")).second).toArray(), ((Collection<?>)((QPair<?,?>)receivedArguments.get("test2")).second).toArray()));
	    	}
	    	
	    	if(sentArguments.containsKey("test3")) {
		    	assertNotNull(receivedArguments.get("test3"));
		    	assertEquals(QQueue.class, receivedArguments.get("test3").getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)sentArguments.get("test3")).toArray(), ((Collection<?>)receivedArguments.get("test3")).toArray()));
	    	}
	    	assertEquals(sentArguments.get("test5"), receivedArguments.get("test5"));
	    	assertEquals(sentArguments.get("test6"), receivedArguments.get("test6"));
	    	assertEquals(sentArguments.get("test7"), receivedArguments.get("test7"));
	    	if(sentArguments.containsKey("test8")) {
		    	assertNotNull(receivedArguments.get("test8"));
		    	assertEquals(QStack.class, receivedArguments.get("test8").getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)sentArguments.get("test8")).toArray(), ((Collection<?>)receivedArguments.get("test8")).toArray()));
	    	}
	    	if(sentArguments.containsKey("test9")) {
		    	assertNotNull(receivedArguments.get("test9"));
		    	assertEquals(QList.class, receivedArguments.get("test9").getClass());
		    	assertEquals(((List<?>)sentArguments.get("test9")).size(), ((List<?>)receivedArguments.get("test9")).size());
		    	assertEquals(QStack.class, ((List<?>)receivedArguments.get("test9")).get(0).getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentArguments.get("test9")).get(0)).toArray(), ((Collection<?>)((List<?>)receivedArguments.get("test9")).get(0)).toArray()));
		    	assertEquals(QStack.class, ((List<?>)receivedArguments.get("test9")).get(1).getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentArguments.get("test9")).get(1)).toArray(), ((Collection<?>)((List<?>)receivedArguments.get("test9")).get(1)).toArray()));
	    	}
	    	if(sentArguments.containsKey("test10")) {
	    		assertEquals(sentArguments.get("test10"), receivedArguments.get("test10"));
	    	}
	    	if(sentArguments.containsKey("test11")) {
		    	assertNotNull(receivedArguments.get("test11"));
		    	assertEquals(qvecClass, receivedArguments.get("test11").getClass());
		    	assertEquals(((List<?>)sentArguments.get("test11")).size(), ((List<?>)receivedArguments.get("test11")).size());
		    	assertEquals(QStack.class, ((List<?>)receivedArguments.get("test11")).get(0).getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentArguments.get("test11")).get(0)).toArray(), ((Collection<?>)((List<?>)receivedArguments.get("test11")).get(0)).toArray()));
		    	assertEquals(QStack.class, ((List<?>)receivedArguments.get("test11")).get(1).getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentArguments.get("test11")).get(1)).toArray(), ((Collection<?>)((List<?>)receivedArguments.get("test11")).get(1)).toArray()));
	    	}
	    	if(sentArguments.containsKey("test12")) {
	    		Object received = receivedArguments.get("test12");
		    	assertNotNull(received);
		    	assertEquals(QMap.class, received.getClass());
		    	assertEquals(((Map<?,?>)sentArguments.get("test12")).size(), ((Map<?,?>)received).size());
		    	for(Object key : ((Map<?,?>)sentArguments.get("test12")).keySet()) {
			    	assertTrue(((Map<?,?>)received).containsKey(key));
			    	Object value = ((Map<?,?>)received).get(key);
			    	assertNotNull(value);
			    	assertEquals(QStack.class, value.getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((Map<?,?>)sentArguments.get("test12")).get(key)).toArray(), ((Collection<?>)((Map<?,?>)received).get(key)).toArray()));
		    	}
	    	}
	    	if(sentArguments.containsKey("test13")) {
	    		Object received = receivedArguments.get("test13");
		    	assertNotNull(received);
		    	assertEquals(QHash.class, received.getClass());
		    	assertEquals(((Map<?,?>)sentArguments.get("test13")).size(), ((Map<?,?>)received).size());
		    	for(Object key : ((Map<?,?>)sentArguments.get("test13")).keySet()) {
			    	assertTrue(((Map<?,?>)received).containsKey(key));
			    	Object value = ((Map<?,?>)received).get(key);
			    	assertNotNull(value);
			    	assertEquals(QStack.class, value.getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((Map<?,?>)sentArguments.get("test13")).get(key)).toArray(), ((Collection<?>)((Map<?,?>)received).get(key)).toArray()));
		    	}
	    	}
	    	if(sentArguments.containsKey("test14")) {
	    		Object received = receivedArguments.get("test14");
	    		assertNotNull(received);
		    	assertEquals(QMultiHash.class, received.getClass());
		    	assertEquals(((Map<?,?>)sentArguments.get("test14")).size(), ((QMultiHash<?,?>)received).entrySet().size());
		    	for(Object key : ((Map<?,?>)sentArguments.get("test14")).keySet()) {
		    		assertInstanceOf(QUrl.FormattingOptions.class, key);
			    	assertTrue(((Map<?,?>)received).containsKey(key));
			    	Object sentValue = ((Map<?,?>)sentArguments.get("test14")).get(key);
			    	Object receivedValue = ((Map<?,?>)received).get(key);
			    	assertInstanceOf(Collection.class, receivedValue);
			    	assertNotNull(((List<?>)receivedValue).get(0));
			    	assertNotNull(((List<?>)receivedValue).get(1));
			    	assertEquals(QStack.class, ((List<?>)receivedValue).get(0).getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentValue).get(0)).toArray(), ((Collection<?>)((List<?>)receivedValue).get(0)).toArray()));
			    	assertEquals(QStack.class, ((List<?>)receivedValue).get(1).getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentValue).get(1)).toArray(), ((Collection<?>)((List<?>)receivedValue).get(1)).toArray()));
		    	}
	    	}
	    	if(sentArguments.containsKey("test15")) {
	    		Object received = receivedArguments.get("test15");
		    	assertNotNull(received);
		    	assertEquals(QStack.class, received.getClass());
		    	Deque<?> sent = (Deque<?>)sentArguments.get("test15");
		    	QStack<?> rstack = (QStack<?>)received;
		    	assertEquals(sent.size(), rstack.size());
		    	assertEquals(QQueue.class, rstack.getFirst().getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)sent.getFirst()).toArray(), ((Collection<?>)rstack.getFirst()).toArray()));
		    	rstack.removeLast();
		    	sent.removeLast();
		    	assertEquals(QQueue.class, rstack.getFirst().getClass());
		    	assertTrue(Arrays.equals(((Collection<?>)sent.getFirst()).toArray(), ((Collection<?>)rstack.getFirst()).toArray()));
	    	}
	    	
	    	if(sentArguments.containsKey("test16")) {
	    		assertEquals(sentArguments.get("test16"), receivedArguments.get("test16"));
	    	}
	    	if(sentArguments.containsKey("test17")) {
	    		Object received = receivedArguments.get("test17");
	    		assertNotNull(received);
		    	assertEquals(QStack.class, received.getClass());
		    	QStack<?> stack = (QStack<?>)received;
	    		assertEquals(sentArguments.get("test17"), stack);
	    	}
	    	if(sentArguments.containsKey("test18")) {
	    		Object received = receivedArguments.get("test18");
	    		assertNotNull(received);
		    	assertEquals(QMultiMap.class, received.getClass());
		    	assertEquals(((Map<?,?>)sentArguments.get("test18")).size(), ((QMultiMap<?,?>)received).entrySet().size());
		    	for(Object key : ((Map<?,?>)sentArguments.get("test18")).keySet()) {
		    		assertInstanceOf(QUrl.FormattingOptions.class, key);
			    	assertTrue(((Map<?,?>)received).containsKey(key));
			    	Object sentValue = ((Map<?,?>)sentArguments.get("test18")).get(key);
			    	Object receivedValue = ((Map<?,?>)received).get(key);
			    	assertInstanceOf(Collection.class, receivedValue);
			    	assertNotNull(((List<?>)receivedValue).get(0));
			    	assertNotNull(((List<?>)receivedValue).get(1));
			    	assertEquals(QQueue.class, ((List<?>)receivedValue).get(0).getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentValue).get(0)).toArray(), ((Collection<?>)((List<?>)receivedValue).get(0)).toArray()));
			    	assertEquals(QQueue.class, ((List<?>)receivedValue).get(1).getClass());
			    	assertTrue(Arrays.equals(((Collection<?>)((List<?>)sentValue).get(1)).toArray(), ((Collection<?>)((List<?>)receivedValue).get(1)).toArray()));
		    	}
	    	}
    	}finally {
    		object.dispose();
    	}
    }
    
    @org.junit.jupiter.api.Test 
    public void testVariantGC() throws Exception {
    	QObject carrier = new QObject();
    	{
    		AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QObject prop = new QObject();
	    		prop.destroyed.connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
	    	carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QColor prop = new QColor(0xff23ab){};
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(prop, Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QEvent prop = new QEvent(QEvent.Type.ActionAdded);
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QEvent prop = new QEvent(QEvent.Type.ActionAdded){};
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		class Prop extends QObject implements QRunnable, QPaintDevice{
					@Override
					public QPaintEngine paintEngine() {
						return null;
					}

					@Override
					public void run() {
					}
	    		}
	    		Prop prop = new Prop();
	    		prop.destroyed.connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		class Prop extends QEvent implements QRunnable, QPaintDevice{
					public Prop() {
						super(QEvent.Type.User);
					}

					@Override
					public QPaintEngine paintEngine() {
						return null;
					}

					@Override
					public void run() {
					}
	    		}
	    		Prop prop = new Prop();
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QRunnable prop = ()->{};
	    		prop.isDisposed();
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QPaintDevice prop = ()->null;
	    		prop.isDisposed();
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
        	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		class Prop extends QtObject implements QRunnable, QPaintDevice{
					public Prop() {
						super();
					}

					@Override
					public QPaintEngine paintEngine() {
						return null;
					}

					@Override
					public void run() {
					}
	    		}
	    		Prop prop = new Prop();
	    		QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		carrier.setProperty("customProperty", prop);
	    		assertTrue(Variants.propertyType(carrier, "customProperty").name().toString().startsWith("JObjectWrapper"));
	    		assertEquals(new QColor(), Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchRunnableProperty(carrier, "customProperty"));
	    	}
	    	for (int i = 0; i < 5; i++) {
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertFalse(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    	{
	    	AtomicBoolean destroyed = new AtomicBoolean(false);
	    	{
	    		QColor prop = new QColor(0xff23ad);
	    		QMetaObject.Connection connection = QtUtilities.getSignalOnDispose(prop).connect(()->destroyed.set(true));
	    		assertTrue(connection.isConnected(), "not connected");
	    		carrier.setProperty("customProperty", prop);
	    		assertEquals(QMetaType.fromType(QColor.class), Variants.propertyType(carrier, "customProperty"));
	    		assertEquals(prop, Variants.fetchColorProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchObjectProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchEventProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchPaintDeviceProperty(carrier, "customProperty"));
	    		assertNull(Variants.fetchRunnableProperty(carrier, "customProperty"));
	    		prop = null;
	    	}
	    	for (int i = 0; i < 25; i++) {
	    		if(destroyed.get())
	    			break;
	        	ApplicationInitializer.runGC();
	        	synchronized (carrier) {
	        		Thread.yield();
					Thread.sleep(100);
				}
				QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose);			
			}
	    	assertTrue(destroyed.get());
			carrier.setProperty("customProperty", null);
    	}
    }
    
    static <K, V> Map<K, V> mapOf(K k1, V v1) {
    	Map<K,V> map = new HashMap<>();
    	map.put(k1, v1);
    	return map;
    }
    
    static <K, V> Map<K, V> mapOf(K k1, V v1, K k2, V v2) {
    	Map<K,V> map = new HashMap<>();
    	map.put(k2, v2);
    	return map;
    }
    
    @org.junit.jupiter.api.Test
    public void testConvertInterface() {
    	QGraphicsObject object = new QGraphicsWidget();
    	QMetaType.fromType(QGraphicsObject.class);
    	QGraphicsItem item = io.qt.autotests.generated.Variants.convertInterface(object);
    	assertSame(item,object);
    }
    
    @org.junit.jupiter.api.Test
    public void testConvertJavaObject() {
    	QObject qobject = new QWidget();
    	QObject result = Variants.convertJavaObject(qobject);
    	assertSame(result,qobject);
    }
    
    
    interface VariantConstructor{
    	QVariant create(io.qt.core.QMetaType.Type type);
    	QVariant create(io.qt.core.QMetaType.Type type, java.lang.Object copy);
    	QVariant create(io.qt.core.QMetaType type);
    	QVariant create(io.qt.core.QMetaType type, java.lang.Object copy);
    }
    
    private static VariantConstructor variantConstructor;
    private static VariantConstructor variantConstructor() {
    	if(variantConstructor==null) {
    		variantConstructor = new VariantConstructorImpl();
    	}
    	return variantConstructor;
    }
    
    public static QVariant createVariant(io.qt.core.QMetaType.Type type){
    	return variantConstructor().create(type);
    }
    public static QVariant createVariant(io.qt.core.QMetaType.Type type, java.lang.Object copy){
    	return variantConstructor().create(type, copy);
    }
    public static QVariant createVariant(io.qt.core.QMetaType type){
    	return variantConstructor().create(type);
    }
    public static QVariant createVariant(io.qt.core.QMetaType type, java.lang.Object copy){
    	return variantConstructor().create(type, copy);
    }
    
    @org.junit.jupiter.api.Test
    public void testNull() {
    	QVariant variant = QVariant.fromValue(null);
    	assertTrue(variant.isValid());
    	assertEquals(variant.metaType(), QMetaType.Type.Nullptr);
    	assertNull(variant.value(Object.class));
    	Object nll = variant.value();
    	assertNull(nll);
    	
    	variant = QVariant.fromValue(QVariant.NULL);
    	assertTrue(variant.isValid());
    	assertEquals(variant.metaType(), QMetaType.Type.Nullptr);
    	assertNull(variant.value(Object.class));
    	nll = variant.value();
    	assertNull(nll);
    	variant = QVariant.fromValue(QVariant.typedNullable(null, QWidget.class));
    	assertTrue(variant.isValid());
    	assertEquals(QMetaType.fromType(QWidget.class), variant.metaType());
    	assertNull(variant.value(Object.class));
    	nll = variant.value();
    	assertNull(nll);
    }
	
	public static class VariantConstructorImpl implements VariantConstructor{
		public QVariant create(io.qt.core.QMetaType type) {
    		return new QVariant(type);
    	}
    	public QVariant create(io.qt.core.QMetaType type, java.lang.Object copy) {
    		return new QVariant(type, copy);
    	}
    	public QVariant create(io.qt.core.QMetaType.Type type) {
    		return new QVariant(type);
    	}
    	public QVariant create(io.qt.core.QMetaType.Type type, java.lang.Object copy) {
    		return new QVariant(type, copy);
    	}
    }
}
