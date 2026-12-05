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

import static io.qt.core.QtGlobal.qHash;

import java.time.Duration;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;
import java.util.TreeSet;

import org.junit.jupiter.api.Assertions;

import io.qt.QtUtilities;
import io.qt.autotests.generated.ContainerTest;
import io.qt.core.*;

public class TestContainerAccessHash extends ApplicationInitializer {
	
    @SuppressWarnings("unlikely-arg-type")
	@org.junit.jupiter.api.Test
    public void testMultiHash_auto() {
    	QMultiHash<Integer, Integer> hash = QMultiHash.of(1, 1, 2, 2, 3, 3, 3, 4, 3, 5, 4, 4, 4, 5, 5, 5);
    	Assertions.assertEquals(8, hash.size(), "Hash size");
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
    		hash2.insert(1,100);
    	}
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
    		int count = hash2.removeAll(3);
        	Assertions.assertEquals(3, count, "removeAll(3)");
        	count = hash2.removeAll(8);
        	Assertions.assertEquals(0, count, "removeAll(8)");
    	}
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
    		int removed = hash2.removeAll(3, 3);
    		Assertions.assertEquals(1, removed, "removeAll(3,3)");
    		removed = hash2.removeAll(8,8);
    		Assertions.assertEquals(0, removed, "removeAll(8,8)");
    	}
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
    		hash2.replaceOne(3, 10);
    		Assertions.assertEquals(hash.size(), hash2.size(), "replaceOne(3, 10)");
    		Assertions.assertEquals(10, (int)hash2.value(3), "replaceOne(3, 10)");
    	}
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
    		hash2.replaceOne(6, 6);
    		Assertions.assertEquals(hash.size()+1, hash2.size(), "replaceOne(6, 6)");
    	}
    	{
    		QMultiHash<Integer, Integer> hash2 = hash.clone();
        	Integer value3 = hash2.take(3);
        	Assertions.assertEquals((Integer)5, value3, "take(3)");
        	value3 = hash2.take(8);
        	Assertions.assertNull(value3, "take(8)");
    	}
    	QList<Integer> keys = hash.uniqueKeys();
    	Assertions.assertEquals(QSet.of(1,2,3,4,5), new QSet<>(keys), "keys");
    	QMultiHash.ConstIterator<Integer, Integer> iter = hash.constFind(3);
    	Assertions.assertEquals((Integer)5, iter.value(), "find(3)");
    	iter = hash.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "find(6)");
    	boolean contains = hash.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = hash.contains(2, 2);
    	Assertions.assertTrue(contains, "!contains(2,2)");
    	contains = hash.contains(2, 5);
    	Assertions.assertFalse(contains, "contains(2,5)");
    	contains = hash.containsValue(5);
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = hash.containsValue(6);
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = hash.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = hash.containsKey(6);
    	Assertions.assertFalse(contains, "!containsKey(6)");
    	int count = hash.count(4);
    	Assertions.assertEquals(2, count, "count(4)");
    	count = hash.count(4, 5);
    	Assertions.assertEquals(1, count, "count(4,5)");
    	count = hash.count(4, 6);
    	Assertions.assertEquals(0, count, "count(4,6)");
    }
    
	@org.junit.jupiter.api.Test
    public void testHash_auto() {
    	QHash<Integer, Integer> hash = QHash.of(1, 1, 2, 2, 3, 3, 4, 4, 5, 5);
    	Assertions.assertEquals(5, hash.size(), "Hash size");
    	{
    		QHash<Integer, Integer> hash2 = hash.clone();
    		int count = hash2.removeAll(3);
        	Assertions.assertEquals(1, count, "removeAll(3)");
    	}
    	{
    		QHash<Integer, Integer> hash2 = hash.clone();
        	Integer value3 = hash2.take(3);
        	Assertions.assertEquals((Integer)3, value3, "take(3)");
    	}
    	QList<Integer> keys = hash.keys();
    	Assertions.assertEquals(new QList<>(QSet.of(1,2,3,4,5)), keys, "keys");
    	QHash.ConstIterator<Integer, Integer> iter = hash.constFind(3);
    	Assertions.assertEquals((Integer)3, iter.value(), "find(3)");
    	iter = hash.constFind(3);
    	Assertions.assertEquals((Integer)3, iter.value(), "find(3)");
    	iter = hash.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "find(3)");
    	boolean contains = hash.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = hash.containsValue(5);
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = hash.containsValue(6);
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = hash.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = hash.containsKey(6);
    	Assertions.assertFalse(contains, "containsKey(6)");
    	int count = hash.count(4);
    	Assertions.assertEquals(1, count, "count(4)");
    }
    
    @SuppressWarnings("unlikely-arg-type")
	@org.junit.jupiter.api.Test
    public void testMultiHash_template() {
    	QMultiHash<Short, QByteArray> hash = QMultiHash.of((short)1, new QByteArray("1"), (short)2, new QByteArray("2"), (short)3, new QByteArray("3"), (short)3, new QByteArray("4"), (short)3, new QByteArray("5"), (short)4, new QByteArray("4"), (short)4, new QByteArray("5"), (short)5, new QByteArray("5"));
    	Assertions.assertEquals(8, hash.size(), "Hash size");
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
    		hash2.insert((short)1,new QByteArray("100"));
    	}
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
    		int count = hash2.removeAll(3);
        	Assertions.assertEquals(3, count, "removeAll(3)");
        	count = hash2.removeAll(8);
        	Assertions.assertEquals(0, count, "removeAll(8)");
    	}
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
    		int removed = hash2.removeAll((short)3, new QByteArray("3"));
    		Assertions.assertEquals(1, removed, "removeAll(3,3)");
    		removed = hash2.removeAll((short)8,new QByteArray("8"));
    		Assertions.assertEquals(0, removed, "removeAll(8,8)");
    	}
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
    		hash2.replaceOne((short)3, new QByteArray("10"));
    		Assertions.assertEquals(hash.size(), hash2.size(), "replaceOne(3, 10)");
    		Assertions.assertEquals(new QByteArray("10"), hash2.value((short)3), "replaceOne(3, 10)");
    	}
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
    		hash2.replaceOne((short)6, new QByteArray("6"));
    		Assertions.assertEquals(hash.size()+1, hash2.size(), "replaceOne(6, 6)");
    	}
    	{
    		QMultiHash<Short, QByteArray> hash2 = hash.clone();
        	QByteArray value3 = hash2.take((short)3);
        	Assertions.assertEquals(new QByteArray("5"), value3, "take(3)");
        	value3 = hash2.take((short)8);
        	Assertions.assertEquals(new QByteArray(), value3, "take(8)");
    	}
    	QList<Short> keys = hash.uniqueKeys();
    	Assertions.assertEquals(QSet.of((short)1,(short)2,(short)3,(short)4,(short)5), new QSet<>(keys), "keys");
    	QMultiHash.ConstIterator<Short, QByteArray> iter = hash.constFind((short)3);
    	Assertions.assertEquals(new QByteArray("5"), iter.value(), "find(3)");
    	iter = hash.constFind((short)6);
    	Assertions.assertFalse(iter.isValid(), "find(6)");
    	boolean contains = hash.contains((short)2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = hash.contains((short)2, new QByteArray("2"));
    	Assertions.assertTrue(contains, "!contains(2,2)");
    	contains = hash.contains((short)2, new QByteArray("5"));
    	Assertions.assertFalse(contains, "contains(2,5)");
    	contains = hash.containsValue(new QByteArray("5"));
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = hash.containsValue(new QByteArray("6"));
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = hash.containsKey((short)2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = hash.containsKey((short)6);
    	Assertions.assertFalse(contains, "!containsKey(6)");
    	int count = hash.count((short)4);
    	Assertions.assertEquals(2, count, "count(4)");
    	count = hash.count((short)4, new QByteArray("5"));
    	Assertions.assertEquals(1, count, "count(4,5)");
    	count = hash.count((short)4, new QByteArray("6"));
    	Assertions.assertEquals(0, count, "count(4,6)");
    }
    
	@org.junit.jupiter.api.Test
    public void testHash_template() {
    	QHash<Integer, QByteArray> hash = QHash.of(1, new QByteArray("1"), 2, new QByteArray("2"), 3, new QByteArray("3"), 4, new QByteArray("4"), 5, new QByteArray("5"));
    	Assertions.assertEquals(5, hash.size(), "Hash size");
    	{
    		QHash<Integer, QByteArray> hash2 = hash.clone();
    		int count = hash2.removeAll(3);
        	Assertions.assertEquals(1, count, "removeAll(3)");
    	}
    	{
    		QHash<Integer, QByteArray> hash2 = hash.clone();
    		QByteArray value3 = hash2.take(3);
        	Assertions.assertEquals(new QByteArray("3"), value3, "take(3)");
    	}
    	QList<Integer> keys = hash.keys();
    	Assertions.assertEquals(new QList<>(QSet.of(1,2,3,4,5)), keys, "keys");
    	QHash.ConstIterator<Integer, QByteArray> iter = hash.constFind(3);
    	Assertions.assertEquals(new QByteArray("3"), iter.value(), "find(3)");
    	iter = hash.constFind(6);
    	Assertions.assertFalse(iter.isValid(), "find(3)");
    	boolean contains = hash.contains(2);
    	Assertions.assertTrue(contains, "!contains(2)");
    	contains = hash.containsValue(new QByteArray("5"));
    	Assertions.assertTrue(contains, "!containsValue(5)");
    	contains = hash.containsValue(new QByteArray("6"));
    	Assertions.assertFalse(contains, "containsValue(6)");
    	contains = hash.containsKey(2);
    	Assertions.assertTrue(contains, "!containsKey(2)");
    	contains = hash.containsKey(6);
    	Assertions.assertFalse(contains, "containsKey(6)");
    	int count = hash.count(4);
    	Assertions.assertEquals(1, count, "count(4)");
    }
    
    @SuppressWarnings("unchecked")
	@org.junit.jupiter.api.Test
    public void testQMultiHashShortDouble() {
    	QMultiHash<Short,Double> container = QMultiHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4);
    	Assertions.assertEquals(container.size(), 4);
    	Map<Short,Double> javaContainer = new TreeMap<>((s1,s2)->s1<s2?-1:1);
    	ContainerTest.copyQMultiHashShortDoubleToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
    	Object hash = ContainerTest.getQMultiHashShortDoubleHash(container);
    	Assertions.assertEquals(hash, qHash(container));
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQMultiHashShortDouble(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QMultiHash<Short,Double> list2 = new QMultiHash<>(short.class, double.class);
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QMultiHash<>(short.class, double.class);
    	ContainerTest.readQMultiHashShortDouble(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QHash<String,Object> variantContainer = ContainerTest.toQVariantHash(list2);
    	Map<String,Object> javaStringContainer = new TreeMap<>((s1, s2)->s1.compareTo(s2)<0?-1:1);
    	for(Map.Entry<Short,Double> entry : javaContainer.entrySet()) {
    		javaStringContainer.put(""+entry.getKey(), entry.getValue());
    	}
    	Assertions.assertEquals(variantContainer, javaStringContainer);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	Assertions.assertTrue(ContainerTest.associativeFind(container, (short)1));
    	
    	Assertions.assertEquals(0.0, ContainerTest.associativeValue(container, (short)2));
    	QMultiHash<Short,Double> changedContainer = (QMultiHash<Short,Double>)ContainerTest.associativeSetValue(container, (short)1, 11.1);
    	// the auto access provides no setMappedAtKey for multi hashes: setValue leaves the container unchanged
    	Assertions.assertEquals(QMultiHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4), changedContainer);
    	QPair<Object,Object> result = ContainerTest.associativeFindAndReplace(container, (short)2, 22.2);
    	Assertions.assertEquals(Double.valueOf(2.2), result.second);
    	Assertions.assertEquals(QMultiHash.of((short)1, 1.1, (short)2, 22.2, (short)3, 3.3, (short)1, 4.4), result.first);
    	changedContainer = (QMultiHash<Short,Double>)ContainerTest.associativeInsertKey(container, (short)1);
    	// insertKey adds a default value to a multi hash (like QMultiHash::insert(key, T()))
    	Assertions.assertEquals(QMultiHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4, (short)1, 0.0), changedContainer);
    	changedContainer = (QMultiHash<Short,Double>)ContainerTest.associativeInsertKey(container, (short)128);
    	Assertions.assertEquals(QMultiHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4, (short)128, 0.0), changedContainer);
    	changedContainer = (QMultiHash<Short,Double>)ContainerTest.associativeSetValue(container, (short)128, 128.128);
    	Assertions.assertEquals(QMultiHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)1, 4.4), changedContainer);
    }
    
    @SuppressWarnings("unchecked")
	@org.junit.jupiter.api.Test
    public void testQHashShortDouble() {
    	QHash<Short,Double> container = QHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3);
    	Map<Object,Object> javaContainer = new HashMap<>();
    	ContainerTest.copyQHashShortDoubleToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
    	Object hash = ContainerTest.getQHashShortDoubleHash(container);
    	Assertions.assertEquals(hash, qHash(container));
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQHashShortDouble(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QHash<Short,Double> list2 = new QHash<>(short.class, double.class);
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QHash<>(short.class, double.class);
    	ContainerTest.readQHashShortDouble(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QHash<String,Object> variantContainer = ContainerTest.toQVariantHash(list2);
    	Map<String,Object> javaStringContainer = new HashMap<>();
    	for(Map.Entry<Object,Object> entry : javaContainer.entrySet()) {
    		javaStringContainer.put(""+entry.getKey(), entry.getValue());
    	}
    	Assertions.assertEquals(variantContainer, javaStringContainer);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	Assertions.assertTrue(ContainerTest.associativeFind(container, (short)1));
    	Assertions.assertEquals(2.2, ContainerTest.associativeValue(container, (short)2));
    	QHash<Short,Double> changedContainer = (QHash<Short,Double>)ContainerTest.associativeSetValue(container, (short)1, 11.1);
    	Assertions.assertEquals(QHash.of((short)1, 11.1, (short)2, 2.2, (short)3, 3.3), changedContainer);
    	QPair<Object,Object> result = ContainerTest.associativeFindAndReplace(container, (short)2, 22.2);
    	Assertions.assertEquals(Double.valueOf(2.2), result.second);
    	Assertions.assertEquals(QHash.of((short)1, 1.1, (short)2, 22.2, (short)3, 3.3), result.first);
    	changedContainer = (QHash<Short,Double>)ContainerTest.associativeInsertKey(container, (short)1);
    	Assertions.assertEquals(QHash.of((short)1, 0.0, (short)2, 2.2, (short)3, 3.3), changedContainer);
    	changedContainer = (QHash<Short,Double>)ContainerTest.associativeInsertKey(container, (short)128);
    	Assertions.assertEquals(QHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)128, 0.0), changedContainer);
    	changedContainer = (QHash<Short,Double>)ContainerTest.associativeSetValue(container, (short)128, 128.128);
    	Assertions.assertEquals(QHash.of((short)1, 1.1, (short)2, 2.2, (short)3, 3.3, (short)128, 128.128), changedContainer);
    }

    @org.junit.jupiter.api.Test
    public void testEmptyQHashToVariantContainerNotCrashing() {
		ContainerTest.toQVariantHash(new QHash<>(String.class,String.class));
		ContainerTest.toQVariantMap(new QHash<>(String.class,String.class));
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

	private static void assertSameValues(QMultiHash<Short, QByteArray> reference, QMultiHash<Short, Integer> hash, String message) {
		Assertions.assertEquals(reference.size(), hash.size(), message+": size");
		for (Short key : reference.uniqueKeys()) {
			Assertions.assertEquals(strings(reference.values(key)), strings(hash.values(key)), message+": values("+key+")");
			Assertions.assertEquals(reference.value(key).toString(), String.valueOf(hash.value(key)), message+": value("+key+")");
		}
		Assertions.assertEquals(new TreeSet<>(reference.uniqueKeys()), new TreeSet<>(hash.uniqueKeys()), message+": keys");
	}

	private static QMultiHash<Short, Integer> autoMultiHash(int... keyValues){
		QMultiHash<Short, Integer> hash = new QMultiHash<>(Short.class, Integer.class);
		for (int i = 0; i < keyValues.length; i += 2)
			hash.insert((short)keyValues[i], keyValues[i+1]);
		return hash;
	}

	private static QMultiHash<Short, QByteArray> referenceMultiHash(int... keyValues){
		QMultiHash<Short, QByteArray> hash = new QMultiHash<>(Short.class, QByteArray.class);
		for (int i = 0; i < keyValues.length; i += 2)
			hash.insert((short)keyValues[i], new QByteArray(String.valueOf(keyValues[i+1])));
		return hash;
	}

	/**
	 * H1: remove(key,value) always erased the whole chain of the key.
	 * H4: size bookkeeping after removing single values.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashRemoveKeyValue() {
		QMultiHash<Integer, Integer> hash = QMultiHash.of(1, 1, 1, 2, 1, 3, 1, 2, 2, 2);
		Assertions.assertEquals(5, hash.size(), "size");
		Assertions.assertEquals(Arrays.asList(2, 3, 2, 1), list(hash.values(1)), "values(1)");
		{
			QMultiHash<Integer, Integer> hash2 = hash.clone();
			Assertions.assertEquals(2, hash2.removeAll(1, 2), "removeAll(1,2)");
			Assertions.assertEquals(3, hash2.size(), "size after removeAll(1,2)");
			Assertions.assertEquals(2, hash2.count(1), "count(1) after removeAll(1,2)");
			Assertions.assertEquals(Arrays.asList(3, 1), list(hash2.values(1)), "values(1) after removeAll(1,2)");
			Assertions.assertEquals(Arrays.asList(2), list(hash2.values(2)), "values(2) after removeAll(1,2)");
		}
		{
			QMultiHash<Integer, Integer> hash2 = hash.clone();
			Assertions.assertEquals(1, hash2.removeAll(1, 1), "removeAll(1,1)");
			Assertions.assertEquals(Arrays.asList(2, 3, 2), list(hash2.values(1)), "values(1) after removeAll(1,1)");
			Assertions.assertEquals(1, hash2.removeAll(1, 3), "removeAll(1,3)");
			Assertions.assertEquals(Arrays.asList(2, 2), list(hash2.values(1)), "values(1) after removeAll(1,3)");
			Assertions.assertEquals(2, hash2.removeAll(1, 2), "removeAll(1,2)");
			Assertions.assertFalse(hash2.containsKey(1), "containsKey(1) after removing all values");
			Assertions.assertEquals(1, hash2.size(), "size after removing all values of 1");
		}
		{
			QMultiHash<Integer, Integer> hash2 = hash.clone();
			Assertions.assertEquals(0, hash2.removeAll(1, 9), "removeAll(1,9)");
			Assertions.assertEquals(5, hash2.size(), "size after removeAll(1,9)");
			Assertions.assertEquals(4, hash2.removeAll(1), "removeAll(1)");
			Assertions.assertEquals(1, hash2.size(), "size after removeAll(1)");
		}
		Assertions.assertEquals(5, hash.size(), "original size");
		Assertions.assertEquals(Arrays.asList(2, 3, 2, 1), list(hash.values(1)), "original values(1)");
	}

	/**
	 * H2: take(key) removed the whole chain and returned the oldest value.
	 * Qt removes and returns the most recently inserted value only.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashTake() {
		QMultiHash<Integer, Integer> hash = QMultiHash.of(1, 1, 1, 2, 1, 3, 2, 2);
		Assertions.assertEquals(Integer.valueOf(3), hash.take(1), "take(1)");
		Assertions.assertEquals(3, hash.size(), "size after take(1)");
		Assertions.assertEquals(Arrays.asList(2, 1), list(hash.values(1)), "values(1) after take(1)");
		Assertions.assertEquals(Integer.valueOf(2), hash.take(1), "second take(1)");
		Assertions.assertEquals(Integer.valueOf(1), hash.take(1), "third take(1)");
		Assertions.assertFalse(hash.containsKey(1), "containsKey(1)");
		Assertions.assertNull(hash.take(1), "fourth take(1)");
		Assertions.assertEquals(1, hash.size(), "size after taking all values of 1");
	}

	/**
	 * H3: copySpanEntry put every copied value in front, so detach and rehash reversed the chains.
	 * Comparison with the template access.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashOrderAfterDetachAndRehash() {
		int[] data = {1, 1, 1, 2, 1, 3, 1, 4, 2, 5, 2, 6};
		QMultiHash<Short, Integer> hash = autoMultiHash(data);
		QMultiHash<Short, QByteArray> reference = referenceMultiHash(data);
		assertSameValues(reference, hash, "initial");
		Assertions.assertEquals(Arrays.asList(4, 3, 2, 1), list(hash.values((short)1)), "values(1)");
		Assertions.assertEquals(Integer.valueOf(4), hash.value((short)1), "value(1)");
		// detach
		QMultiHash<Short, Integer> hash2 = hash.clone();
		QMultiHash<Short, QByteArray> reference2 = reference.clone();
		hash2.insert((short)3, 7);
		reference2.insert((short)3, new QByteArray("7"));
		assertSameValues(reference2, hash2, "after detach");
		assertSameValues(reference, hash, "original after detach");
		// rehash
		for (int i = 10; i < 200; ++i) {
			hash2.insert((short)i, i);
			reference2.insert((short)i, new QByteArray(String.valueOf(i)));
		}
		assertSameValues(reference2, hash2, "after rehash");
		hash2.reserve(2000);
		reference2.reserve(2000);
		assertSameValues(reference2, hash2, "after reserve");
		hash2.squeeze();
		reference2.squeeze();
		assertSameValues(reference2, hash2, "after squeeze");
	}

	/**
	 * H5: find/constFind/contains/count with key and value.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashKeyValueLookup() {
		QMultiHash<Integer, Integer> hash = QMultiHash.of(1, 1, 1, 2, 2, 3, 3, 4);
		for (int key = 1; key <= 4; ++key) {
			for (int value = 0; value <= 5; ++value) {
				boolean expected = (key==1 && (value==1 || value==2)) || (key==2 && value==3) || (key==3 && value==4);
				Assertions.assertEquals(expected, hash.contains(key, value), "contains("+key+","+value+")");
				Assertions.assertEquals(expected ? 1 : 0, hash.count(key, value), "count("+key+","+value+")");
			}
		}
		Assertions.assertFalse(hash.constFind(4).isValid(), "constFind(4)");
	}

	/**
	 * H6: unite did nothing when this hash was not empty and shared QHash data as QMultiHash data when it was empty.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashUnite() {
		{
			QMultiHash<Short, Integer> hash = autoMultiHash(1, 1, 2, 2);
			QMultiHash<Short, QByteArray> reference = referenceMultiHash(1, 1, 2, 2);
			hash.unite(autoMultiHash(1, 3, 1, 4, 3, 5));
			reference.unite(referenceMultiHash(1, 3, 1, 4, 3, 5));
			assertSameValues(reference, hash, "unite of non-empty multi hashes");
			Assertions.assertEquals(5, hash.size(), "size after unite");
		}
		{
			QMultiHash<Short, Integer> hash = new QMultiHash<>(Short.class, Integer.class);
			QMultiHash<Short, Integer> other = autoMultiHash(1, 3, 1, 4, 3, 5);
			hash.unite(other);
			Assertions.assertEquals(3, hash.size(), "size after unite into empty hash");
			Assertions.assertEquals(Arrays.asList(4, 3), list(hash.values((short)1)), "values(1) after unite into empty hash");
			hash.insert((short)1, 6);
			Assertions.assertEquals(Arrays.asList(6, 4, 3), list(hash.values((short)1)), "values(1) after insert");
			Assertions.assertEquals(Arrays.asList(4, 3), list(other.values((short)1)), "values(1) of other");
		}
		{
			QHash<Short, Integer> single = new QHash<>(Short.class, Integer.class);
			single.insert((short)1, 1);
			single.insert((short)2, 2);
			QMultiHash<Short, Integer> hash = new QMultiHash<>(Short.class, Integer.class);
			hash.unite(single);
			Assertions.assertEquals(2, hash.size(), "size after unite with QHash into empty hash");
			hash.insert((short)1, 3);
			Assertions.assertEquals(Arrays.asList(3, 1), list(hash.values((short)1)), "values(1) after unite with QHash and insert");
			Assertions.assertEquals(3, hash.size(), "size after unite with QHash and insert");
			Assertions.assertEquals(2, single.size(), "size of QHash");
			Assertions.assertEquals(Integer.valueOf(1), single.value((short)1), "QHash value(1)");
			QMultiHash<Short, Integer> hash2 = autoMultiHash(1, 5);
			hash2.unite(single);
			Assertions.assertEquals(3, hash2.size(), "size after unite with QHash into non-empty hash");
			Assertions.assertEquals(Arrays.asList(1, 5), list(hash2.values((short)1)), "values(1) after unite with QHash into non-empty hash");
		}
	}

	/**
	 * swap treated the multi hash itself as a pointer to the multi hash data.
	 * unite with itself must not iterate data that is changed at the same time.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashSwapAndSelfUnite() {
		QMultiHash<Integer, Integer> hash1 = QMultiHash.of(1, 1, 1, 2);
		QMultiHash<Integer, Integer> hash2 = QMultiHash.of(3, 3);
		hash1.swap(hash2);
		Assertions.assertEquals(1, hash1.size(), "size of hash1 after swap");
		Assertions.assertEquals(2, hash2.size(), "size of hash2 after swap");
		Assertions.assertEquals(Arrays.asList(3), list(hash1.values(3)), "hash1 values(3) after swap");
		Assertions.assertEquals(Arrays.asList(2, 1), list(hash2.values(1)), "hash2 values(1) after swap");
		hash2.swap(new QMultiHash<>(Integer.class, Integer.class));
		Assertions.assertTrue(hash2.isEmpty(), "hash2 after swap with empty hash");

		QMultiHash<Short, Integer> hash = autoMultiHash(1, 1, 1, 2, 2, 3);
		QMultiHash<Short, QByteArray> reference = referenceMultiHash(1, 1, 1, 2, 2, 3);
		hash.unite(hash);
		reference.unite(reference);
		assertSameValues(reference, hash, "unite with itself");
		Assertions.assertEquals(6, hash.size(), "size after unite with itself");
	}

	/**
	 * H8: replace on an empty multi hash inserted nothing.
	 */
	@org.junit.jupiter.api.Test
    public void testMultiHashReplaceOnEmpty() {
		QMultiHash<Integer, Integer> hash = new QMultiHash<>(Integer.class, Integer.class);
		hash.replaceOne(1, 1);
		Assertions.assertEquals(1, hash.size(), "size after replaceOne(1,1)");
		Assertions.assertEquals(Integer.valueOf(1), hash.value(1), "value(1) after replaceOne(1,1)");
		hash.replaceOne(1, 2);
		Assertions.assertEquals(1, hash.size(), "size after replaceOne(1,2)");
		Assertions.assertEquals(Integer.valueOf(2), hash.value(1), "value(1) after replaceOne(1,2)");
	}

	/**
	 * H9: equal compared only the number of keys and checked values for containment.
	 * H11: equal with a Java map.
	 */
	@org.junit.jupiter.api.Test
    public void testHashEquality() {
		QMultiHash<Integer, Integer> hash1 = QMultiHash.of(1, 1, 1, 1, 2, 2);
		QMultiHash<Integer, Integer> hash2 = QMultiHash.of(1, 1, 2, 2, 2, 2);
		Assertions.assertEquals(3, hash1.size(), "size of hash1");
		Assertions.assertEquals(3, hash2.size(), "size of hash2");
		Assertions.assertNotEquals(hash1, hash2, "{1:[1,1],2:[2]} vs. {1:[1],2:[2,2]}");
		QMultiHash<Integer, Integer> hash3 = QMultiHash.of(1, 1, 2, 2);
		Assertions.assertNotEquals(hash1, hash3, "{1:[1,1],2:[2]} vs. {1:[1],2:[2]}");
		Assertions.assertEquals(hash1, QMultiHash.of(2, 2, 1, 1, 1, 1), "same content");

		QHash<Integer, Integer> hash = QHash.of(1, 10, 2, 20, 3, 30);
		Map<Integer, Integer> javaMap = new HashMap<>();
		javaMap.put(1, 10);
		javaMap.put(2, 20);
		javaMap.put(3, 30);
		Assertions.assertEquals(hash, javaMap, "QHash vs. java map");
		Assertions.assertTrue(hash.equals(javaMap), "QHash.equals(java map)");
		javaMap.put(3, 31);
		Assertions.assertFalse(hash.equals(javaMap), "QHash.equals(different java map)");
		javaMap.remove(3);
		Assertions.assertFalse(hash.equals(javaMap), "QHash.equals(smaller java map)");
		Assertions.assertEquals(hash, QHash.of(3, 30, 2, 20, 1, 10), "QHash vs. QHash");
		Assertions.assertNotEquals(hash, QHash.of(1, 10, 2, 20, 3, 31), "QHash vs. different QHash");
	}

	/**
	 * H10: reserve below the current size must not shrink the table (Qt ignores it).
	 */
	@org.junit.jupiter.api.Test
    public void testHashReserveBelowSize() {
		Assertions.assertTimeoutPreemptively(Duration.ofSeconds(60), ()->{
			QHash<Integer, Integer> hash = new QHash<>(Integer.class, Integer.class);
			for (int i = 0; i < 100; ++i)
				hash.insert(i, i);
			hash.reserve(1);
			Assertions.assertTrue(hash.capacity() >= hash.size(), "capacity() >= size() after reserve(1)");
			for (int i = 100; i < 300; ++i)
				hash.insert(i, i);
			Assertions.assertEquals(300, hash.size(), "size");
			for (int i = 0; i < 300; ++i)
				Assertions.assertEquals(Integer.valueOf(i), hash.value(i), "value("+i+")");
			Assertions.assertFalse(hash.contains(300), "contains(300)");
			QMultiHash<Integer, Integer> multiHash = new QMultiHash<>(Integer.class, Integer.class);
			for (int i = 0; i < 100; ++i)
				multiHash.insert(i, i);
			multiHash.reserve(1);
			for (int i = 0; i < 100; ++i)
				multiHash.insert(i, i+1);
			Assertions.assertEquals(200, multiHash.size(), "multi hash size");
			Assertions.assertEquals(Arrays.asList(51, 50), list(multiHash.values(50)), "multi hash values(50)");
			QSet<QPoint> set = new QSet<>(QPoint.class);
			for (int i = 0; i < 100; ++i)
				set.insert(new QPoint(i, i));
			set.reserve(1);
			for (int i = 100; i < 200; ++i)
				set.insert(new QPoint(i, i));
			Assertions.assertEquals(200, set.size(), "set size");
			Assertions.assertTrue(set.contains(new QPoint(150, 150)), "set contains (150,150)");
		});
	}

	/**
	 * H12: key(value) compared with the jobject instead of the converted value.
	 */
	@org.junit.jupiter.api.Test
    public void testHashKeyOfValue() {
		QHash<Integer, Integer> hash = QHash.of(1, 10, 2, 20, 3, 30);
		Assertions.assertEquals(Integer.valueOf(2), hash.key(20), "key(20)");
		Assertions.assertEquals(Integer.valueOf(-1), hash.key(99, -1), "key(99,-1)");
		QMultiHash<Integer, Integer> multiHash = QMultiHash.of(1, 10, 2, 20, 2, 21);
		Assertions.assertEquals(Integer.valueOf(2), multiHash.key(21), "multi hash key(21)");
		Assertions.assertEquals(Integer.valueOf(2), multiHash.key(20), "multi hash key(20)");
		Assertions.assertEquals(Integer.valueOf(-1), multiHash.key(99, -1), "multi hash key(99,-1)");
	}

	/**
	 * H13, H15: operations on empty (unallocated) containers, including the meta association
	 * and meta sequence functions used by QVariant.
	 */
	@org.junit.jupiter.api.Test
    public void testEmptyContainers() {
		QHash<Integer, Integer> hash = new QHash<>(Integer.class, Integer.class);
		Assertions.assertEquals(0, hash.keySet().size(), "keySet() of empty hash");
		Assertions.assertEquals(0, hash.values().size(), "values() of empty hash");
		// key(value) without default returns Key() like QHash::key, i.e. 0 for Integer keys
		Assertions.assertEquals(Integer.valueOf(-1), hash.key(1, -1), "key(1,-1) of empty hash");
		Assertions.assertEquals(0, ContainerTest.containerSize(hash), "containerSize of empty hash");
		Assertions.assertFalse(ContainerTest.associativeFind(hash, 1), "associativeFind of empty hash");
		ContainerTest.associativeValue(hash, 1);
		ContainerTest.toQVariantHash(hash);
		ContainerTest.toQVariantMap(hash);

		QMultiHash<Integer, Integer> multiHash = new QMultiHash<>(Integer.class, Integer.class);
		Assertions.assertEquals(0, multiHash.uniqueKeys().size(), "uniqueKeys() of empty multi hash");
		Assertions.assertEquals(0, multiHash.keys().size(), "keys() of empty multi hash");
		Assertions.assertEquals(0, multiHash.values(1).size(), "values(1) of empty multi hash");
		Integer taken = multiHash.take(1);
		Assertions.assertTrue(taken==null || taken==0, "take(1) of empty multi hash: "+taken);
		Assertions.assertEquals(0, multiHash.size(), "size after take(1) of empty multi hash");
		Assertions.assertEquals(0, multiHash.removeAll(1, 1), "removeAll(1,1) of empty multi hash");
		Assertions.assertEquals(0, ContainerTest.containerSize(multiHash), "containerSize of empty multi hash");
		Assertions.assertFalse(ContainerTest.associativeFind(multiHash, 1), "associativeFind of empty multi hash");
		ContainerTest.associativeValue(multiHash, 1);
		ContainerTest.toQVariantHash(multiHash);

		QSet<QPoint> set = new QSet<>(QPoint.class);
		QSet<QPoint> other = QSet.of(new QPoint(1, 1), new QPoint(2, 2));
		Assertions.assertFalse(set.intersects(other), "empty set intersects other");
		Assertions.assertFalse(other.intersects(set), "other intersects empty set");
		Assertions.assertFalse(set.intersects(new QSet<>(QPoint.class)), "empty set intersects empty set");
		set.intersect(other);
		Assertions.assertTrue(set.isEmpty(), "empty set after intersect");
		set.subtract(other);
		Assertions.assertTrue(set.isEmpty(), "empty set after subtract");
		QSet<QPoint> other2 = other.clone();
		other2.subtract(new QSet<>(QPoint.class));
		Assertions.assertEquals(2, other2.size(), "other after subtracting empty set");
		other2.intersect(new QSet<>(QPoint.class));
		Assertions.assertTrue(other2.isEmpty(), "other after intersecting empty set");
		set.unite(new QSet<>(QPoint.class));
		Assertions.assertTrue(set.isEmpty(), "empty set after unite with empty set");
		Assertions.assertEquals(new QSet<>(QPoint.class), set, "empty sets equal");
		Assertions.assertNotEquals(other, set, "empty set vs. other");
		Assertions.assertFalse(set.remove(new QPoint(1, 1)), "remove from empty set");
		Assertions.assertEquals(0, ContainerTest.containerSize(set), "containerSize of empty set");
		ContainerTest.toQVariantList(set);
		set.unite(other);
		Assertions.assertEquals(other, set, "empty set after unite with other");
	}

	/**
	 * H4: size after remove, take and clear of a QHash and a QMultiHash.
	 */
	@org.junit.jupiter.api.Test
    public void testHashSize() {
		QHash<Integer, Integer> hash = new QHash<>(Integer.class, Integer.class);
		for (int i = 0; i < 50; ++i)
			hash.insert(i, i);
		Assertions.assertEquals(Integer.valueOf(5), hash.take(5), "take(5)");
		Assertions.assertEquals(1, hash.removeAll(6), "removeAll(6)");
		Assertions.assertEquals(48, hash.size(), "size after take and remove");
		hash.clear();
		Assertions.assertEquals(0, hash.size(), "size after clear");
		hash.insert(1, 1);
		Assertions.assertEquals(1, hash.size(), "size after clear and insert");

		QMultiHash<Integer, Integer> multiHash = new QMultiHash<>(Integer.class, Integer.class);
		for (int i = 0; i < 50; ++i) {
			multiHash.insert(i, i);
			multiHash.insert(i, i+100);
		}
		Assertions.assertEquals(100, multiHash.size(), "multi hash size");
		Assertions.assertEquals(Integer.valueOf(105), multiHash.take(5), "multi hash take(5)");
		Assertions.assertEquals(99, multiHash.size(), "multi hash size after take(5)");
		Assertions.assertEquals(2, multiHash.removeAll(6), "multi hash removeAll(6)");
		Assertions.assertEquals(97, multiHash.size(), "multi hash size after removeAll(6)");
		Assertions.assertEquals(1, multiHash.removeAll(7, 107), "multi hash removeAll(7,107)");
		Assertions.assertEquals(96, multiHash.size(), "multi hash size after removeAll(7,107)");
		QMultiHash<Integer, Integer> multiHash2 = multiHash.clone();
		multiHash2.clear();
		Assertions.assertEquals(0, multiHash2.size(), "multi hash size after clear");
		Assertions.assertEquals(96, multiHash.size(), "original multi hash size after clear of copy");
		multiHash.clear();
		Assertions.assertEquals(0, multiHash.size(), "multi hash size after clear");
	}
}
