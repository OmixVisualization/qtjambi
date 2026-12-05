package io.qt.autotests;

import static io.qt.core.QtGlobal.qHash;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.function.IntFunction;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.autotests.generated.ContainerTest;
import io.qt.core.QByteArray;
import io.qt.core.QDataStream;
import io.qt.core.QIODevice;
import io.qt.core.QList;
import io.qt.core.QMetaType;
import io.qt.core.QObject;
import io.qt.core.QPair;
import io.qt.core.QPoint;
import io.qt.core.QSet;
import io.qt.core.QSize;
import io.qt.core.QUrl;

public class TestContainerAccessList extends ApplicationInitializer {
	
	static class SubObject extends QObject{
	}
    
	@Test
    public void testQListRemoveRange() {
		{
			QList<QObject> objectList = new QList<>(QObject.class);
			QObject o = new QObject();
			o.setObjectName("A");
			objectList.add(o);
			o = new QObject();
			o.setObjectName("B");
			objectList.add(o);
			Assertions.assertEquals("A", objectList.takeAt(0).objectName());
			Assertions.assertEquals("B", objectList.at(0).objectName());
		}
		{
			QList<SubObject> objectList = new QList<>(SubObject.class);
			SubObject o = new SubObject();
			o.setObjectName("A");
			objectList.add(o);
			o = new SubObject();
			o.setObjectName("B");
			objectList.add(o);
			Assertions.assertEquals("A", objectList.takeAt(0).objectName());
			Assertions.assertEquals("B", objectList.at(0).objectName());
		}
		{
			QList<QSize> list = QList.of(
					new QSize(0,0),
					new QSize(1,1),
					new QSize(2,2),
					new QSize(3,3),
					new QSize(4,4),
					new QSize(5,5),
					new QSize(6,6),
					new QSize(7,7),
					new QSize(8,8),
					new QSize(9,9)
					);
			QList<QSize> list2 = list.clone();
			list2.remove(2, 3);
			Assertions.assertEquals(QList.of(
					new QSize(0,0),
					new QSize(1,1),
					new QSize(5,5),
					new QSize(6,6),
					new QSize(7,7),
					new QSize(8,8),
					new QSize(9,9)
				), list2);
			list2 = list.clone();
			list2.remove(6, 2);
			Assertions.assertEquals(QList.of(
					new QSize(0,0),
					new QSize(1,1),
					new QSize(2,2),
					new QSize(3,3),
					new QSize(4,4),
					new QSize(5,5),
					new QSize(8,8),
					new QSize(9,9)
				), list2);
		}
	}
	
	@SuppressWarnings("unchecked")
	@Test
    public void testQListFloatDoublePair() {
    	QList<QPair<Float,Double>> container = QList.of(new QPair<>(1.0f, 1.1), new QPair<>(2.0f, 2.2), new QPair<>(3.0f, 3.3));
    	List<QPair<Float,Double>> javaContainer = new ArrayList<>();
    	ContainerTest.copyQListFDToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
    	Object hash = ContainerTest.getQListFDHash(container);
    	Assertions.assertEquals(hash, qHash(container));
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQListFD(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QList<QPair<Float,Double>> list2 = new QList<>(QMetaType.fromType(QPair.class, new QMetaType(QMetaType.Type.Float), new QMetaType(QMetaType.Type.Double)));
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QList<>(QMetaType.fromType(QPair.class, new QMetaType(QMetaType.Type.Float), new QMetaType(QMetaType.Type.Double)));
    	ContainerTest.readQListFD(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QList<Object> variantList = ContainerTest.toQVariantList(list2);
    	Assertions.assertEquals(variantList, container);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	QList<QPair<Float,Double>> changedContainer = (QList<QPair<Float,Double>>)ContainerTest.sequentialAppend(container, new QPair<>(4.0f, 4.4));
    	Assertions.assertEquals(QList.of(new QPair<>(1.0f, 1.1), new QPair<>(2.0f, 2.2), new QPair<>(3.0f, 3.3), new QPair<>(4.0f, 4.4)), changedContainer);
    	changedContainer = (QList<QPair<Float,Double>>)ContainerTest.sequentialPrepend(container, new QPair<>(4.0f, 4.4));
    	Assertions.assertEquals(QList.of(new QPair<>(4.0f, 4.4), new QPair<>(1.0f, 1.1), new QPair<>(2.0f, 2.2), new QPair<>(3.0f, 3.3)), changedContainer);
    	changedContainer = (QList<QPair<Float,Double>>)ContainerTest.sequentialRemoveFirst(container);
    	Assertions.assertEquals(QList.of(new QPair<>(2.0f, 2.2), new QPair<>(3.0f, 3.3)), changedContainer);
    	changedContainer = (QList<QPair<Float,Double>>)ContainerTest.sequentialRemoveLast(container);
    	Assertions.assertEquals(QList.of(new QPair<>(1.0f, 1.1), new QPair<>(2.0f, 2.2)), changedContainer);
    	Assertions.assertEquals(new QPair<>(2.0f, 2.2), ContainerTest.sequentialAt(container, 1));
    	changedContainer = (QList<QPair<Float,Double>>)ContainerTest.sequentialSetAt(container, 1, new QPair<>(6.0f, 6.6));
    	Assertions.assertEquals(QList.of(new QPair<>(1.0f, 1.1), new QPair<>(6.0f, 6.6), new QPair<>(3.0f, 3.3)), changedContainer);
    }
    
    @SuppressWarnings("unchecked")
	@Test
    public void testQSetQPoint() {
    	QSet<QPoint> container = QSet.of(new QPoint(1, 1), new QPoint(2, 2), new QPoint(3, 3));
    	Set<QPoint> javaContainer = new HashSet<>();
    	ContainerTest.copyQSetQPointToJavaList(container, javaContainer);
    	Assertions.assertEquals(container, javaContainer);
    	Object hash = ContainerTest.getQSetQPointHash(container);
    	Assertions.assertEquals(hash, qHash(container));
    	QByteArray array = new QByteArray();
    	QDataStream s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	ContainerTest.writeQSetQPoint(s, container);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	QSet<QPoint> list2 = new QSet<>(QPoint.class);
    	list2.readFrom(s);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	array = new QByteArray();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.WriteOnly);
    	container.writeTo(s);
    	s.dispose();
    	s = new QDataStream(array, QIODevice.OpenModeFlag.ReadOnly);
    	list2 = new QSet<>(QPoint.class);
    	ContainerTest.readQSetQPoint(s, list2);
    	s.dispose();
    	Assertions.assertEquals(container, list2);
    	
    	javaContainer.clear();
    	ContainerTest.copyFromIterable(list2, javaContainer);
    	Assertions.assertEquals(list2, javaContainer);
    	QList<Object> variantList = ContainerTest.toQVariantList(list2);
    	Assertions.assertEquals(variantList, container);
    	Assertions.assertEquals(container.size(), ContainerTest.containerSize(container));
    	
    	QSet<QPoint> changedContainer = (QSet<QPoint>)ContainerTest.sequentialAppend(container, new QPoint(4, 4));
    	Assertions.assertEquals(QSet.of(new QPoint(1, 1), new QPoint(2, 2), new QPoint(3, 3), new QPoint(4, 4)), changedContainer);
    	// H19: adding a value to the shared copy inside the variant must not change the original set
    	Assertions.assertEquals(3, container.size());
    	changedContainer = (QSet<QPoint>)ContainerTest.sequentialPrepend(container, new QPoint(4, 4));
    	Assertions.assertEquals(QSet.of(new QPoint(4, 4), new QPoint(1, 1), new QPoint(2, 2), new QPoint(3, 3)), changedContainer);
    	changedContainer = (QSet<QPoint>)ContainerTest.sequentialRemoveFirst(container);
    	Assertions.assertEquals(2, changedContainer.size());
    	changedContainer = (QSet<QPoint>)ContainerTest.sequentialRemoveLast(container);
    	Assertions.assertEquals(2, changedContainer.size());
    	Assertions.assertEquals(3, container.size());
		Assertions.assertNotEquals(new QPoint(0, 0), ContainerTest.sequentialAt(container, 1));
    	changedContainer = (QSet<QPoint>)ContainerTest.sequentialSetAt(container, 1, new QPoint(6, 6)); // this is not possible for sets!
    	Assertions.assertFalse(changedContainer.contains(new QPoint(6, 6)));
    }
    
    @Test
    public void testEmptyQSetToVariantListNotCrashing() {
		ContainerTest.toQVariantList(new QSet<>(String.class));
    }
    @Test
    public void testEmptyQListToVariantListNotCrashing() {
		ContainerTest.toQVariantList(new QList<>(String.class));
    }

    
    // Regression tests for the auto access (no template access for the used types)

	private static QSize size(int i) {
		return new QSize(i, i);
	}

	private static QUrl url(int i) {
		return new QUrl("https://www.qtjambi.io/" + i);
	}

	private static <T> QList<T> createList(Class<T> type, IntFunction<T> element, int... indexes) {
		QList<T> list = new QList<>(type);
		for (int i : indexes)
			list.append(element.apply(i));
		return list;
	}

	private static <T> List<T> expected(IntFunction<T> element, int... indexes) {
		List<T> list = new ArrayList<>();
		for (int i : indexes)
			list.add(element.apply(i));
		return list;
	}

	private static <T> void assertList(List<T> expected, QList<T> list, String message) {
		Assertions.assertEquals(expected.size(), list.size(), message+": size");
		Assertions.assertEquals(expected, new ArrayList<>(list), message);
	}

	/**
	 * L1: resize destroyed one element too many when shrinking and underflowed for newSize 0.
	 */
	private static <T> void testResize(Class<T> type, IntFunction<T> element, T defaultValue) {
		{
			QList<T> list = createList(type, element, 1, 2, 3, 4, 5);
			list.resize(3);
			assertList(expected(element, 1, 2, 3), list, "resize(3)");
			list.resize(0);
			assertList(Collections.emptyList(), list, "resize(0)");
			list.append(element.apply(6));
			assertList(expected(element, 6), list, "append after resize(0)");
			list.resize(3);
			assertList(Arrays.asList(element.apply(6), defaultValue, defaultValue), list, "resize(3) after resize(0)");
		}
		{
			QList<T> list = createList(type, element, 1, 2, 3, 4, 5);
			QList<T> list2 = list.clone();
			list2.resize(2);
			assertList(expected(element, 1, 2), list2, "resize(2) of shared list");
			assertList(expected(element, 1, 2, 3, 4, 5), list, "original after resize(2) of shared list");
			QList<T> list3 = list.clone();
			list3.resize(0);
			assertList(Collections.emptyList(), list3, "resize(0) of shared list");
			QList<T> list4 = list.clone();
			list4.resize(7);
			assertList(Arrays.asList(element.apply(1), element.apply(2), element.apply(3), element.apply(4), element.apply(5), defaultValue, defaultValue), list4, "resize(7) of shared list");
			assertList(expected(element, 1, 2, 3, 4, 5), list, "original after resizing shared lists");
		}
		{
			QList<T> list = createList(type, element, 1, 2, 3);
			list.removeFirst();
			list.resize(1);
			assertList(expected(element, 2), list, "resize(1) after removeFirst");
			list.resize(0);
			assertList(Collections.emptyList(), list, "resize(0) after removeFirst");
		}
	}

	@org.junit.jupiter.api.Test
    public void testResize_QSize() {
		testResize(QSize.class, TestContainerAccessList::size, new QSize());
	}

	@org.junit.jupiter.api.Test
    public void testResize_QUrl() {
		testResize(QUrl.class, TestContainerAccessList::url, new QUrl());
	}

	/**
	 * L2: move only handled from &lt; to.
	 */
	private static <T> void testMove(Class<T> type, IntFunction<T> element) {
		QList<T> list = createList(type, element, 1, 2, 3, 4);
		{
			QList<T> list2 = list.clone();
			list2.move(0, 3);
			assertList(expected(element, 2, 3, 4, 1), list2, "move(0,3)");
		}
		{
			QList<T> list2 = list.clone();
			list2.move(3, 0);
			assertList(expected(element, 4, 1, 2, 3), list2, "move(3,0)");
		}
		{
			QList<T> list2 = list.clone();
			list2.move(2, 1);
			assertList(expected(element, 1, 3, 2, 4), list2, "move(2,1)");
		}
		{
			QList<T> list2 = list.clone();
			list2.move(1, 2);
			assertList(expected(element, 1, 3, 2, 4), list2, "move(1,2)");
		}
		{
			QList<T> list2 = list.clone();
			list2.move(1, 1);
			assertList(expected(element, 1, 2, 3, 4), list2, "move(1,1)");
		}
		assertList(expected(element, 1, 2, 3, 4), list, "original after move");
	}

	@org.junit.jupiter.api.Test
    public void testMove_QSize() {
		testMove(QSize.class, TestContainerAccessList::size);
	}

	@org.junit.jupiter.api.Test
    public void testMove_QUrl() {
		testMove(QUrl.class, TestContainerAccessList::url);
	}

	/**
	 * L3: appendList created a hole of p2-&gt;size-1 elements.
	 * L11: appending a list's own content.
	 */
	private static <T> void testAppendList(Class<T> type, IntFunction<T> element) {
		{
			QList<T> list = createList(type, element, 1, 2);
			list.append(createList(type, element, 3, 4, 5));
			assertList(expected(element, 1, 2, 3, 4, 5), list, "append(QList)");
			list.append(new QList<>(type));
			assertList(expected(element, 1, 2, 3, 4, 5), list, "append(empty QList)");
			list.append(createList(type, element, 6));
			assertList(expected(element, 1, 2, 3, 4, 5, 6), list, "append(QList of one)");
			list.append(list.clone());
			assertList(expected(element, 1, 2, 3, 4, 5, 6, 1, 2, 3, 4, 5, 6), list, "append(copy of itself)");
		}
		{
			QList<T> list = createList(type, element, 1, 2, 3);
			list.append(list);
			assertList(expected(element, 1, 2, 3, 1, 2, 3), list, "append(itself)");
			list.squeeze();
			list.append(list);
			assertList(expected(element, 1, 2, 3, 1, 2, 3, 1, 2, 3, 1, 2, 3), list, "append(itself) after squeeze");
		}
		{
			QList<T> list = new QList<>(type);
			list.append(new QList<>(type));
			assertList(Collections.emptyList(), list, "empty append(empty QList)");
			list.append(createList(type, element, 1, 2));
			assertList(expected(element, 1, 2), list, "empty append(QList)");
		}
		{
			QList<T> list = createList(type, element, 1, 2);
			QList<T> list2 = list.clone();
			list2.append(createList(type, element, 3));
			assertList(expected(element, 1, 2, 3), list2, "append(QList) to shared list");
			assertList(expected(element, 1, 2), list, "original after append(QList) to shared list");
		}
		{
			QList<T> list = createList(type, element, 1, 2);
			list.append(Arrays.asList(element.apply(3), element.apply(4)));
			assertList(expected(element, 1, 2, 3, 4), list, "append(java list)");
		}
		{
			QList<T> list = createList(type, element, 1, 2);
			list.squeeze();
			list.append(list.at(0));
			list.append(list.at(1));
			assertList(expected(element, 1, 2, 1, 2), list, "append(at(i))");
		}
	}

	@org.junit.jupiter.api.Test
    public void testAppendList_QSize() {
		testAppendList(QSize.class, TestContainerAccessList::size);
	}

	@org.junit.jupiter.api.Test
    public void testAppendList_QUrl() {
		testAppendList(QUrl.class, TestContainerAccessList::url);
	}

	/**
	 * L4: fill constructed detachCapacity(newSize) elements when it had to detach or grow.
	 */
	private static <T> void testFill(Class<T> type, IntFunction<T> element) {
		{
			QList<T> list = createList(type, element, 1, 2, 3);
			QList<T> list2 = list.clone();
			list2.fill(element.apply(9));
			assertList(expected(element, 9, 9, 9), list2, "fill on shared list");
			assertList(expected(element, 1, 2, 3), list, "original after fill on shared list");
			QList<T> list3 = list.clone();
			list3.fill(element.apply(8), 5);
			assertList(expected(element, 8, 8, 8, 8, 8), list3, "fill(8,5) on shared list");
			QList<T> list4 = list.clone();
			list4.fill(element.apply(7), 1);
			assertList(expected(element, 7), list4, "fill(7,1) on shared list");
			assertList(expected(element, 1, 2, 3), list, "original after fill on shared lists");
		}
		{
			QList<T> list = createList(type, element, 1, 2, 3);
			list.squeeze();
			list.fill(element.apply(6), 10);
			assertList(expected(element, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6), list, "fill(6,10) beyond capacity");
			list.fill(element.apply(5), 2);
			assertList(expected(element, 5, 5), list, "fill(5,2)");
			list.fill(element.apply(4), 0);
			assertList(Collections.emptyList(), list, "fill(4,0)");
		}
		{
			QList<T> list = new QList<>(type);
			list.fill(element.apply(3), 3);
			assertList(expected(element, 3, 3, 3), list, "fill(3,3) on empty list");
		}
	}

	@org.junit.jupiter.api.Test
    public void testFill_QSize() {
		testFill(QSize.class, TestContainerAccessList::size);
	}

	@org.junit.jupiter.api.Test
    public void testFill_QUrl() {
		testFill(QUrl.class, TestContainerAccessList::url);
	}

	/**
	 * L5: clear of a shared and an unshared list, followed by further use.
	 */
	private static <T> void testClear(Class<T> type, IntFunction<T> element) {
		for (int round = 0; round < 100; ++round) {
			QList<T> list = createList(type, element, 1, 2, 3);
			QList<T> list2 = list.clone();
			list2.clear();
			assertList(Collections.emptyList(), list2, "clear of shared list");
			assertList(expected(element, 1, 2, 3), list, "original after clear of shared list");
			list2.append(element.apply(4));
			assertList(expected(element, 4), list2, "append after clear of shared list");
			list.clear();
			assertList(Collections.emptyList(), list, "clear of unshared list");
			list.append(element.apply(5));
			assertList(expected(element, 5), list, "append after clear of unshared list");
		}
	}

	@org.junit.jupiter.api.Test
    public void testClear_QSize() {
		testClear(QSize.class, TestContainerAccessList::size);
	}

	@org.junit.jupiter.api.Test
    public void testClear_QUrl() {
		testClear(QUrl.class, TestContainerAccessList::url);
	}

	/**
	 * L6: createHole moves elements to insert in the front and in the middle.
	 */
	private static <T> void testInsert(Class<T> type, IntFunction<T> element) {
		QList<T> list = createList(type, element, 1, 2, 3);
		list.insert(0, element.apply(0));
		assertList(expected(element, 0, 1, 2, 3), list, "insert(0)");
		list.insert(2, element.apply(9));
		assertList(expected(element, 0, 1, 9, 2, 3), list, "insert(2)");
		list.insert(list.size(), element.apply(8));
		assertList(expected(element, 0, 1, 9, 2, 3, 8), list, "insert(size)");
		list.removeAt(2);
		assertList(expected(element, 0, 1, 2, 3, 8), list, "removeAt(2)");
		list.prepend(element.apply(7));
		assertList(expected(element, 7, 0, 1, 2, 3, 8), list, "prepend");
		QList<T> list2 = list.clone();
		list2.insert(1, element.apply(6));
		assertList(expected(element, 7, 6, 0, 1, 2, 3, 8), list2, "insert(1) on shared list");
		assertList(expected(element, 7, 0, 1, 2, 3, 8), list, "original after insert on shared list");
	}

	@org.junit.jupiter.api.Test
    public void testInsert_QSize() {
		testInsert(QSize.class, TestContainerAccessList::size);
	}

	@org.junit.jupiter.api.Test
    public void testInsert_QUrl() {
		testInsert(QUrl.class, TestContainerAccessList::url);
	}
}
