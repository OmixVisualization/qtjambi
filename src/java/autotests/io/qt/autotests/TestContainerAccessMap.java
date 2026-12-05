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

import java.util.*;
import org.junit.jupiter.api.Assertions;

import io.qt.QtUtilities;
import io.qt.autotests.generated.ContainerTest;
import io.qt.core.*;

public class TestContainerAccessMap extends ApplicationInitializer {
	
    @SuppressWarnings("unlikely-arg-type")
	@org.junit.jupiter.api.Test
    public void testMultiMap_auto() {
    	QMultiMap<Integer, Integer> map = QMultiMap.of(1, 1, 2, 2, 3, 3, 3, 4, 3, 5, 4, 4, 4, 5, 5, 5);
    	Assertions.assertEquals(8, map.size(), "map size");
    	{
    		QMultiMap<Integer, Integer> map2 = map.clone();
    		int count = map2.removeAll(3);
        	Assertions.assertEquals(3, count, "removeAll(3)");
    	}
    	{
    		QMultiMap<Integer, Integer> map2 = map.clone();
    		int removed = map2.removeAll(3, 3);
    		Assertions.assertEquals(1, removed, "removeAll(3,3)");
    	}
    	{
    		QMultiMap<Integer, Integer> map2 = map.clone();
    		map2.replaceOne(3, 10);
    		Assertions.assertEquals(map.size(), map2.size(), "replaceOne(3, 10)");
    		Assertions.assertEquals(10, (int)map2.value(3), "replaceOne(3, 10)");
    	}
    	{
    		QMultiMap<Integer, Integer> map2 = map.clone();
    		map2.replaceOne(6, 6);
    		Assertions.assertEquals(map.size()+1, map2.size(), "replaceOne(3, 10)");
    	}
    	{
    		QMultiMap<Integer, Integer> map2 = map.clone();
        	Integer value3 = map2.take(3);
        	Assertions.assertEquals((Integer)5, value3, "take(3)");
    	}
    	QList<Integer> keys = map.keys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,3,3,4,4,5), keys, "keys");
    	QList<Integer> uniqueKeys = map.uniqueKeys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,4,5), uniqueKeys, "uniqueKeys");
    	QMultiMap.ConstIterator<Integer, Integer> iter = map.constFind(3);
    	Assertions.assertEquals((Integer)5, iter.value(), "constFind(3)");
    	iter = map.constLowerBound(3);
    	Assertions.assertEquals((Integer)5, iter.value(), "constLowerBound(3)");
    	iter = map.constUpperBound(3);
    	Assertions.assertEquals((Integer)5, iter.value(), "constUpperBound(3)");
    	iter = map.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "constFind(6)");
    	boolean contains = map.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = map.contains(2, 2);
    	Assertions.assertTrue(contains, "!contains(2,2)");
    	contains = map.contains(2, 5);
    	Assertions.assertFalse(contains, "contains(2,5)");
    	contains = map.containsValue(5);
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = map.containsValue(6);
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = map.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = map.containsKey(6);
    	Assertions.assertFalse(contains, "!containsKey(6)");
    	int count = map.count(4);
    	Assertions.assertEquals(2, count, "count(4)");
    	count = map.count(4, 5);
    	Assertions.assertEquals(1, count, "count(4,5)");
    	count = map.count(4, 6);
    	Assertions.assertEquals(0, count, "count(4,6)");
    }
    
	/**
	 * Single-key lookups of a QMultiMap must use the most recently inserted element of the key, also with
	 * libc++ 22 where std::multimap::find returns another one (Qt < 6.12), and removing from a shared map
	 * must keep the order of the elements with equal keys.
	 */
	private static <V> void checkMultiMapOrder(java.util.function.IntFunction<V> v, String access) {
		QMultiMap<Integer, V> map = QMultiMap.of(1, v.apply(1), 3, v.apply(3), 3, v.apply(4), 3, v.apply(5), 5, v.apply(5));
		List<V> expected3 = Arrays.asList(v.apply(5), v.apply(4), v.apply(3));
		Assertions.assertEquals(expected3, map.values(3), access+": values(3)");
		Assertions.assertEquals(v.apply(5), map.value(3), access+": value(3)");
		Assertions.assertEquals(v.apply(5), map.constFind(3).value(), access+": constFind(3)");
		{
			QMultiMap<Integer, V> map2 = map.clone();
			Assertions.assertEquals(v.apply(5), map2.find(3).value(), access+": find(3)");
		}
		{
			QMultiMap<Integer, V> map2 = map.clone();
			Assertions.assertEquals(v.apply(5), map2.take(3), access+": take(3)");
			Assertions.assertEquals(Arrays.asList(v.apply(4), v.apply(3)), map2.values(3), access+": values(3) after take(3)");
		}
		{
			// unshared map: since Qt 6.12, QMultiMap::replace on shared data drops the found element
			// while detaching and inserts the new value behind the other values of the key
			QMultiMap<Integer, V> map2 = QMultiMap.of(1, v.apply(1), 3, v.apply(3), 3, v.apply(4), 3, v.apply(5), 5, v.apply(5));
			map2.replaceOne(3, v.apply(10));
			Assertions.assertEquals(Arrays.asList(v.apply(10), v.apply(4), v.apply(3)), map2.values(3), access+": values(3) after replaceOne(3, 10)");
		}
		{
			// map2 shares its data with map: removing copies the remaining elements
			QMultiMap<Integer, V> map2 = map.clone();
			Assertions.assertEquals(1, map2.removeAll(5), access+": removeAll(5) on shared map");
			Assertions.assertEquals(expected3, map2.values(3), access+": values(3) after removeAll(5) on shared map");
		}
		{
			QMultiMap<Integer, V> map2 = map.clone();
			Assertions.assertEquals(1, map2.removeAll(3, v.apply(4)), access+": removeAll(3, 4) on shared map");
			Assertions.assertEquals(Arrays.asList(v.apply(5), v.apply(3)), map2.values(3), access+": values(3) after removeAll(3, 4) on shared map");
		}
		{
			// unshared map, the key is the last one: the search must stop at the end of the map
			QMultiMap<Integer, V> map2 = QMultiMap.of(1, v.apply(1), 5, v.apply(5));
			Assertions.assertEquals(0, map2.removeAll(5, v.apply(6)), access+": removeAll(5, 6) on last key");
			Assertions.assertEquals(1, map2.removeAll(5, v.apply(5)), access+": removeAll(5, 5) on last key");
			Assertions.assertEquals(1, map2.size(), access+": size after removeAll(5, 5)");
		}
		{
			QMultiMap<Integer, V> map2 = QMultiMap.of(3, v.apply(3), 3, v.apply(4), 3, v.apply(5));
			Assertions.assertEquals(1, map2.removeAll(3, v.apply(3)), access+": removeAll(3, 3) on unshared map");
			Assertions.assertEquals(Arrays.asList(v.apply(5), v.apply(4)), map2.values(3), access+": values(3) after removeAll(3, 3) on unshared map");
		}
	}

	// The access of a QMultiMap created in Java comes from createMultiMapAccess (containeraccess_multimap.cpp):
	// QMultiMap<int,QString> has a template QMultiMapAccess, QMultiMap<int,int> has none and gets AutoMultiMapAccess.
	@org.junit.jupiter.api.Test
	public void testMultiMapOrder_auto() {
		checkMultiMapOrder(Integer::valueOf, "QMultiMap<Integer,Integer>");
	}

	@org.junit.jupiter.api.Test
	public void testMultiMapOrder_template() {
		checkMultiMapOrder(String::valueOf, "QMultiMap<Integer,String>");
	}

	@org.junit.jupiter.api.Test
    public void testMap_auto() {
    	QMap<Integer, Long> map = QMap.of(1, 1l, 2, 2l, 3, 3l, 4, 4l, 5, 5l);
    	Assertions.assertEquals(5, map.size(), "map size");
    	{
    		QMap<Integer, Long> map2 = map.clone();
    		int count = map2.removeAll(3);
        	Assertions.assertEquals(1, count, "removeAll(3)");
    	}
    	{
    		QMap<Integer, Long> map2 = map.clone();
    		Long value3 = map2.take(3);
        	Assertions.assertEquals((Long)3l, value3, "take(3)");
    	}
    	QList<Integer> keys = map.keys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,4,5), keys, "keys");
    	QMap.ConstIterator<Integer, Long> iter = map.constFind(3);
    	Assertions.assertEquals((Long)3l, iter.value(), "constFind(3)");
    	iter = map.constLowerBound(3);
    	Assertions.assertEquals((Long)3l, iter.value(), "constLowerBound(3)");
    	iter = map.constUpperBound(3);
    	Assertions.assertEquals((Long)4l, iter.value(), "constUpperBound(3)");
    	iter = map.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "constFind(6)");
    	boolean contains = map.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = map.containsValue(5l);
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = map.containsValue(6l);
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = map.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = map.containsKey(6);
    	Assertions.assertFalse(contains, "containsKey(6)");
    	int count = map.count(4);
    	Assertions.assertEquals(1, count, "count(4)");
    }
	
	@SuppressWarnings("unlikely-arg-type")
	@org.junit.jupiter.api.Test
    public void testMultiMap_template() {
    	QMultiMap<Integer, String> map = QMultiMap.of(1, "1", 2, "2", 3, "3", 3, "4", 3, "5", 4, "4", 4, "5", 5, "5");
    	Assertions.assertEquals(8, map.size(), "map size");
    	{
    		QMultiMap<Integer, String> map2 = map.clone();
    		int count = map2.removeAll(3);
        	Assertions.assertEquals(3, count, "removeAll(3)");
    	}
    	{
    		QMultiMap<Integer, String> map2 = map.clone();
    		int removed = map2.removeAll(3, "3");
    		Assertions.assertEquals(1, removed, "removeAll(3,3)");
    	}
    	{
    		QMultiMap<Integer, String> map2 = map.clone();
    		map2.replaceOne(1, "10");
    		Assertions.assertEquals(map.size(), map2.size(), "replaceOne(1, 10)");
    		Assertions.assertEquals("10", map2.value(1), "replaceOne(1, 10)");
    	}
    	{
    		QMultiMap<Integer, String> map2 = map.clone();
    		map2.replaceOne(6, "6");
    		Assertions.assertEquals(map.size()+1, map2.size(), "replaceOne(6, 6)");
    	}
    	{
    		QMultiMap<Integer, String> map2 = map.clone();
    		String value3 = map2.take(3);
        	Assertions.assertEquals("5", value3, "take(3)");
    	}
    	QList<Integer> keys = map.keys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,3,3,4,4,5), keys, "keys");
    	QList<Integer> uniqueKeys = map.uniqueKeys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,4,5), uniqueKeys, "uniqueKeys");
    	QMultiMap.ConstIterator<Integer, String> iter = map.constFind(3);
    	Assertions.assertEquals("5", iter.value(), "constFind(3)");
    	iter = map.constLowerBound(3);
    	Assertions.assertEquals("5", iter.value(), "constLowerBound(3)");
    	iter = map.constUpperBound(3);
    	Assertions.assertEquals("5", iter.value(), "constUpperBound(3)");
    	iter = map.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "constFind(6)");
    	boolean contains = map.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = map.contains(2, "2");
    	Assertions.assertTrue(contains, "!contains(2,2)");
    	contains = map.contains(2, "5");
    	Assertions.assertFalse(contains, "contains(2,5)");
    	contains = map.containsValue("5");
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = map.containsValue("6");
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = map.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = map.containsKey(6);
    	Assertions.assertFalse(contains, "!containsKey(6)");
    	int count = map.count(4);
    	Assertions.assertEquals(2, count, "count(4)");
    	count = map.count(4, "5");
    	Assertions.assertEquals(1, count, "count(4,5)");
    	count = map.count(4, "6");
    	Assertions.assertEquals(0, count, "count(4,6)");
    }
    
	@org.junit.jupiter.api.Test
    public void testMap_template() {
    	QMap<Integer, Integer> map = QMap.of(1, 1, 2, 2, 3, 3, 4, 4, 5, 5);
    	Assertions.assertEquals(5, map.size(), "map size");
    	{
    		QMap<Integer, Integer> map2 = map.clone();
    		int count = map2.removeAll(3);
        	Assertions.assertEquals(1, count, "removeAll(3)");
    	}
    	{
    		QMap<Integer, Integer> map2 = map.clone();
        	Integer value3 = map2.take(3);
        	Assertions.assertEquals((Integer)3, value3, "take(3)");
    	}
    	QList<Integer> keys = map.keys();
    	Assertions.assertEquals(Arrays.asList(1,2,3,4,5), keys, "keys");
    	QMap.ConstIterator<Integer, Integer> iter = map.constFind(3);
    	Assertions.assertEquals((Integer)3, iter.value(), "constFind(3)");
    	iter = map.constLowerBound(3);
    	Assertions.assertEquals((Integer)3, iter.value(), "constLowerBound(3)");
    	iter = map.constUpperBound(3);
    	Assertions.assertEquals((Integer)4, iter.value(), "constUpperBound(3)");
    	iter = map.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "constFind(6)");
    	boolean contains = map.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = map.containsValue(5);
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = map.containsValue(6);
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = map.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = map.containsKey(6);
    	Assertions.assertFalse(contains, "containsKey(6)");
    	int count = map.count(4);
    	Assertions.assertEquals(1, count, "count(4)");
    }
    
    @SuppressWarnings("unchecked")
	@org.junit.jupiter.api.Test
    public void testQMapShortDouble() {
    	QMap<Short,Double> container = QMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3);
    	Map<Short,Double> javaContainer = new HashMap<>();
    	ContainerTest.copyQMapShortDoubleToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQMapShortDouble(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QMap<Short,Double> list2 = new QMap<>(short.class, double.class);
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QMap<>(short.class, double.class);
    	ContainerTest.readQMapShortDouble(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QMap<String,Object> variantContainer = ContainerTest.toQVariantMap(list2);
    	Map<String,Object> javaStringContainer = new HashMap<>();
    	for(Map.Entry<Short,Double> entry : javaContainer.entrySet()) {
    		javaStringContainer.put(""+entry.getKey(), entry.getValue());
    	}
    	Assertions.assertEquals(variantContainer, javaStringContainer);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	
    	Assertions.assertEquals(2.2, ContainerTest.associativeValue(container, (short)2));
    	QMap<Short,Double> changedContainer = (QMap<Short,Double>)ContainerTest.associativeSetValue(container, (short)1, 11.1);
    	Assertions.assertEquals(QMap.of((short)1, 11.1, (short)2, 2.2, (short)3, 3.3), changedContainer);
    	QPair<Object,Object> result = ContainerTest.associativeFindAndReplace(container, (short)2, 22.2);
    	Assertions.assertEquals(Double.valueOf(2.2), result.second);
    	Assertions.assertEquals(QMap.of((short)1, 1.1, (short)2, 22.2, (short)3, 3.3), result.first);
    	changedContainer = (QMap<Short,Double>)ContainerTest.associativeInsertKey(container, (short)1);
    	Assertions.assertEquals(QMap.of((short)1, 0.0, (short)2, 2.2, (short)3, 3.3), changedContainer);
    	changedContainer = (QMap<Short,Double>)ContainerTest.associativeInsertKey(container, (short)128);
    	Assertions.assertEquals(QMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)128, 0.0), changedContainer);
    	changedContainer = (QMap<Short,Double>)ContainerTest.associativeSetValue(container, (short)128, 128.128);
    	Assertions.assertEquals(QMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)128, 128.128), changedContainer);
    }
    
    @SuppressWarnings("unchecked")
	@org.junit.jupiter.api.Test
    public void testQMultiMapShortDouble() {
    	QMultiMap<Short,Double> container = QMultiMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4);
    	Map<Short,Double> javaContainer = new TreeMap<>((s1,s2)->s1<s2?-1:1);
    	ContainerTest.copyQMultiMapShortDoubleToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
//    	long hash = ContainerTest.getQMultiMapShortDoubleHash(container);
//    	Assert.assertEquals(hash, qHash(container));
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQMultiMapShortDouble(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QMultiMap<Short,Double> list2 = new QMultiMap<>(short.class, double.class);
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QMultiMap<>(short.class, double.class);
    	ContainerTest.readQMultiMapShortDouble(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);

    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QMap<String,Object> variantContainer = ContainerTest.toQVariantMap(list2);
    	Map<String,Object> javaStringContainer = new TreeMap<>((s1, s2)->s1.compareTo(s2)<0?-1:1);
    	for(Map.Entry<Short,Double> entry : javaContainer.entrySet()) {
    		javaStringContainer.put(""+entry.getKey(), entry.getValue());
    	}
    	Assertions.assertEquals(variantContainer, javaStringContainer);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	
    	Assertions.assertEquals(0.0, ContainerTest.associativeValue(container, (short)2));
		QMultiMap<Short,Double> changedContainer = (QMultiMap<Short,Double>)ContainerTest.associativeSetValue(container, (short)1, 11.1);
    	Assertions.assertEquals(QMultiMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4), changedContainer);
    	QPair<Object,Object> result = ContainerTest.associativeFindAndReplace(container, (short)2, 22.2);
    	Assertions.assertEquals(Double.valueOf(2.2), result.second);
    	Assertions.assertEquals(QMultiMap.of((short)1, 1.1, (short)2, 22.2, (short)3, 3.3, (short)1, 4.4), result.first);
    	changedContainer = (QMultiMap<Short,Double>)ContainerTest.associativeInsertKey(container, (short)1);
    	Assertions.assertEquals(QMultiMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4, (short)1, 0.0), changedContainer);
    	changedContainer = (QMultiMap<Short,Double>)ContainerTest.associativeInsertKey(container, (short)128);
    	Assertions.assertEquals(QMultiMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4, (short)128, 0.0), changedContainer);
    	changedContainer = (QMultiMap<Short,Double>)ContainerTest.associativeSetValue(container, (short)128, 128.128);
    	Assertions.assertEquals(QMultiMap.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4), changedContainer);
    }
    
    @org.junit.jupiter.api.Test
    public void testEmptyQMapToVariantContainerNotCrashing() {
		ContainerTest.toQVariantHash(new QMap<>(String.class,String.class));
		ContainerTest.toQVariantMap(new QMap<>(String.class,String.class));
    }

    
    // Regression tests for the auto access (no template access for the used types)

	private static List<Integer> list(Collection<Integer> c){
		return new ArrayList<>(c);
	}

	private static List<String> strings(Collection<?> c){
		List<String> result = new ArrayList<>();
		for(Object o : c)
			result.add(String.valueOf(o));
		return result;
	}

	/**
	 * M1: erase(first,last) cleared the whole map on libc++/libstdc++ whenever first was begin().
	 */
	@org.junit.jupiter.api.Test
    public void testMapRemoveSmallestKey() {
		QMap<Integer, Long> map = QMap.of(1, 10L, 2, 20L, 3, 30L);
		{
			QMap<Integer, Long> map2 = map.clone();
			Assertions.assertEquals(Long.valueOf(10), map2.remove(1), "remove(1)");
			Assertions.assertEquals(2, map2.size(), "size after remove(1)");
			Assertions.assertEquals(Arrays.asList(2, 3), new ArrayList<>(map2.keySet()), "keys after remove(1)");
			Assertions.assertEquals(Long.valueOf(20), map2.value(2), "value(2) after remove(1)");
		}
		{
			QMap<Integer, Long> map2 = map.clone();
			Assertions.assertEquals(Long.valueOf(10), map2.take(1), "take(1)");
			Assertions.assertEquals(2, map2.size(), "size after take(1)");
			Assertions.assertEquals(Arrays.asList(2, 3), new ArrayList<>(map2.keySet()), "keys after take(1)");
		}
		{
			QMap<Integer, Long> map2 = map.clone();
			map2.detach();
			Assertions.assertEquals(1, map2.removeAll(1), "removeAll(1)");
			Assertions.assertEquals(Arrays.asList(2, 3), new ArrayList<>(map2.keySet()), "keys after removeAll(1)");
		}
		Assertions.assertEquals(3, map.size(), "original size");
	}

	/**
	 * M1 for multi maps: removing all values of the smallest key must keep the other keys.
	 * M5: eqrange (libstdc++) stopped the backward scan at the root instead of the leftmost node.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiMapRemoveSmallestKey() {
		QMultiMap<Integer, Integer> map = new QMultiMap<>(Integer.class, Integer.class);
		// many equal smallest keys so that the equal range spans the root of the tree
		for (int i = 0; i < 8; ++i)
			map.insert(1, i);
		for (int i = 2; i < 10; ++i)
			map.insert(i, i);
		Assertions.assertEquals(16, map.size(), "size");
		Assertions.assertEquals(8, map.count(1), "count(1)");
		Assertions.assertEquals(Arrays.asList(7, 6, 5, 4, 3, 2, 1, 0), list(map.values(1)), "values(1)");
		{
			QMultiMap<Integer, Integer> map2 = map.clone();
			Assertions.assertEquals(8, map2.removeAll(1), "removeAll(1)");
			Assertions.assertEquals(8, map2.size(), "size after removeAll(1)");
			Assertions.assertEquals(Arrays.asList(2, 3, 4, 5, 6, 7, 8, 9), list(map2.uniqueKeys()), "keys after removeAll(1)");
		}
		{
			QMultiMap<Integer, Integer> map2 = map.clone();
			Assertions.assertEquals(Arrays.asList(7, 6, 5, 4, 3, 2, 1, 0), list(map2.remove(1)), "remove(1)");
			Assertions.assertEquals(8, map2.size(), "size after remove(1)");
		}
		{
			QMultiMap<Integer, Integer> map2 = map.clone();
			Assertions.assertEquals(Integer.valueOf(7), map2.take(1), "take(1)");
			Assertions.assertEquals(15, map2.size(), "size after take(1)");
			Assertions.assertEquals(Arrays.asList(6, 5, 4, 3, 2, 1, 0), list(map2.values(1)), "values(1) after take(1)");
		}
		Assertions.assertEquals(16, map.size(), "original size");
	}

	/**
	 * M2: the libc++ branch decremented the size twice per erased node.
	 */
	@org.junit.jupiter.api.Test
    public void testMapSizeAfterRemove() {
		QMap<Integer, Long> map = new QMap<>(Integer.class, Long.class);
		for (int i = 0; i < 20; ++i)
			map.insert(i, (long)i);
		Assertions.assertEquals(20, map.size(), "size");
		for (int i = 0; i < 20; i += 2) {
			Assertions.assertEquals(Long.valueOf(i), map.take(i), "take("+i+")");
		}
		Assertions.assertEquals(10, map.size(), "size after take");
		int count = 0;
		for (Integer key : map.keySet()) {
			Assertions.assertEquals(1, key % 2, "remaining key");
			++count;
		}
		Assertions.assertEquals(10, count, "iterated keys");
		QMultiMap<Integer, Integer> multiMap = QMultiMap.of(1, 1, 2, 2, 2, 3, 3, 3);
		Assertions.assertEquals(2, multiMap.removeAll(2), "removeAll(2)");
		Assertions.assertEquals(2, multiMap.size(), "multi map size after removeAll(2)");
		Assertions.assertEquals(1, multiMap.removeAll(3, 3), "removeAll(3,3)");
		Assertions.assertEquals(1, multiMap.size(), "multi map size after removeAll(3,3)");
	}

	/**
	 * M3: insertOrAssign(key, env, jobject) constructed the value from the jobject handle
	 * on libc++/libstdc++ when the key already existed.
	 */
	@org.junit.jupiter.api.Test
    public void testMapInsertExistingKey() {
		QMap<Integer, Long> map = QMap.of(1, 10L, 2, 20L, 3, 30L);
		map.insert(2, 200L);
		Assertions.assertEquals(3, map.size(), "size after insert(2,200)");
		Assertions.assertEquals(Long.valueOf(200), map.value(2), "value(2) after insert(2,200)");
		map.put(3, 300L);
		Assertions.assertEquals(Long.valueOf(300), map.value(3), "value(3) after put(3,300)");
		QMap<Integer, Long> map2 = map.clone();
		map2.insert(1, 100L);
		Assertions.assertEquals(Long.valueOf(100), map2.value(1), "value(1) after insert(1,100) on shared map");
		Assertions.assertEquals(Long.valueOf(10), map.value(1), "value(1) of original");
	}

	/**
	 * M6: contains(k,v), count(k,v) read the key of the end node when k was the largest key.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiMapLastKeyValueLookup() {
		QMultiMap<Integer, Integer> map = QMultiMap.of(1, 1, 3, 3, 5, 5, 5, 6);
		Assertions.assertTrue(map.contains(5, 5), "contains(5,5)");
		Assertions.assertTrue(map.contains(5, 6), "contains(5,6)");
		Assertions.assertFalse(map.contains(5, 7), "contains(5,7)");
		Assertions.assertFalse(map.contains(6, 6), "contains(6,6)");
		Assertions.assertEquals(1, map.count(5, 5), "count(5,5)");
		Assertions.assertEquals(0, map.count(5, 7), "count(5,7)");
		Assertions.assertEquals(0, map.count(6, 6), "count(6,6)");
		Assertions.assertEquals(0, map.removeAll(5, 7), "removeAll(5,7)");
		Assertions.assertEquals(4, map.size(), "size");
	}

	/**
	 * M7: unite copied forwards while inserting in front of equal keys, reversing the order of other.
	 * The template access (QMultiMap&lt;Integer,String&gt;) calls QMultiMap::unite and serves as reference.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiMapUniteOrder() {
		QMultiMap<Integer, Integer> map = QMultiMap.of(1, 1, 2, 2, 2, 3);
		QMultiMap<Integer, Integer> other = QMultiMap.of(2, 4, 2, 5, 2, 6, 3, 7);
		QMultiMap<Integer, String> reference = QMultiMap.of(1, "1", 2, "2", 2, "3");
		QMultiMap<Integer, String> referenceOther = QMultiMap.of(2, "4", 2, "5", 2, "6", 3, "7");
		map.unite(other);
		reference.unite(referenceOther);
		Assertions.assertEquals(reference.size(), map.size(), "size after unite");
		for (Integer key : reference.uniqueKeys()) {
			Assertions.assertEquals(strings(reference.values(key)), strings(map.values(key)), "values("+key+") after unite");
			Assertions.assertEquals(reference.value(key), String.valueOf(map.value(key)), "value("+key+") after unite");
		}
		List<String> referenceIteration = new ArrayList<>();
		for (String value : reference.values().stream().flatMap(List::stream).toArray(String[]::new))
			referenceIteration.add(value);
		List<String> iteration = new ArrayList<>();
		for (Object value : map.values().stream().flatMap(List::stream).toArray())
			iteration.add(String.valueOf(value));
		Assertions.assertEquals(referenceIteration, iteration, "values() after unite");
	}

	/**
	 * M9: last()/lastKey() decremented end() of an allocated but empty map.
	 */
	@org.junit.jupiter.api.Test
    public void testMapLastOfEmptyMap() {
		QMap<Integer, Long> map = QMap.of(1, 10L, 2, 20L);
		Assertions.assertEquals(Integer.valueOf(2), map.lastKey(), "lastKey()");
		Assertions.assertEquals(Long.valueOf(20), map.last(), "last()");
		map.take(1);
		map.take(2);
		Assertions.assertTrue(map.isEmpty(), "isEmpty() after take");
		assertEmptyLast(() -> map.lastKey(), "lastKey() after take");
		assertEmptyLast(() -> map.last(), "last() after take");
		QMultiMap<Integer, Integer> multiMap = QMultiMap.of(1, 1, 2, 2);
		multiMap.clear();
		multiMap.insert(1, 1);
		multiMap.removeAll(1);
		Assertions.assertTrue(multiMap.isEmpty(), "isEmpty() after removeAll");
		assertEmptyLast(() -> multiMap.lastKey(), "multi map lastKey() after removeAll");
		assertEmptyLast(() -> multiMap.last(), "multi map last() after removeAll");
	}

	private static void assertEmptyLast(java.util.function.Supplier<?> supplier, String message) {
		try {
			Assertions.assertNull(supplier.get(), message);
		}catch(NoSuchElementException e) {
			// acceptable for an empty container
		}
	}

	/**
	 * Removing every key one after another in different orders keeps the tree consistent
	 * (covers M1, M2 and the rebalancing in erase).
	 */
	@org.junit.jupiter.api.Test
    public void testMapRemoveAllKeysOneByOne() {
		final int n = 64;
		for (int order = 0; order < 3; ++order) {
			QMap<Integer, Long> map = new QMap<>(Integer.class, Long.class);
			for (int i = 0; i < n; ++i)
				map.insert(i, (long)i);
			TreeSet<Integer> expected = new TreeSet<>();
			for (int i = 0; i < n; ++i)
				expected.add(i);
			for (int i = 0; i < n; ++i) {
				int key;
				switch(order) {
				case 0: key = i; break;
				case 1: key = n - 1 - i; break;
				default: key = (i * 37) % n; break;
				}
				Assertions.assertEquals(Long.valueOf(key), map.take(key), "take("+key+") order "+order);
				expected.remove(key);
				Assertions.assertEquals(expected.size(), map.size(), "size after take("+key+") order "+order);
				Assertions.assertEquals(new ArrayList<>(expected), new ArrayList<>(map.keySet()), "keys after take("+key+") order "+order);
			}
		}
	}
}
