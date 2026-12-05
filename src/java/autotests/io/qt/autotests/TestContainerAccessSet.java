package io.qt.autotests;

import static io.qt.core.QtGlobal.qHash;

import java.util.ArrayList;
import java.util.List;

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

public class TestContainerAccessSet extends ApplicationInitializer {
	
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
    
    @Test
    public void testEmptyQListToVariantListNotCrashing() {
		ContainerTest.toQVariantList(new QList<>(String.class));
    }
    
	/**
	 * H14: intersect removed elements from shared data while iterating.
	 */
	@org.junit.jupiter.api.Test
    public void testSetIntersectShared() {
		QSet<QPoint> set = new QSet<>(QPoint.class);
		for (int i = 0; i < 20; ++i)
			set.insert(new QPoint(i, i));
		QSet<QPoint> set2 = set.clone();
		set2.intersect(QSet.of(new QPoint(3, 3), new QPoint(7, 7), new QPoint(30, 30)));
		Assertions.assertEquals(QSet.of(new QPoint(3, 3), new QPoint(7, 7)), set2, "intersect on shared set");
		Assertions.assertEquals(20, set.size(), "size of original set");
		for (int i = 0; i < 20; ++i)
			Assertions.assertTrue(set.contains(new QPoint(i, i)), "original contains ("+i+","+i+")");
		QSet<QPoint> set3 = set.clone();
		set3.subtract(QSet.of(new QPoint(3, 3), new QPoint(7, 7)));
		Assertions.assertEquals(18, set3.size(), "subtract on shared set");
		Assertions.assertEquals(20, set.size(), "size of original set after subtract");
		set.intersect(set);
		Assertions.assertEquals(20, set.size(), "intersect with itself");
		Assertions.assertTrue(set.intersects(set2), "intersects");
		Assertions.assertFalse(set2.intersects(QSet.of(new QPoint(4, 4))), "intersects without common element");
	}

	/**
	 * The iterator functions of the meta sequence of auto QSets were registered without hash,
	 * so every further QSet type used the iterator (and element type) of the first one.
	 */
	@org.junit.jupiter.api.Test
    public void testSetMetaSequenceOfSeveralTypes() {
		QSet<QUrl> urls = QSet.of(new QUrl("https://www.qtjambi.io/1"), new QUrl("https://www.qtjambi.io/2"));
		QSet<QPoint> points = QSet.of(new QPoint(1, 1), new QPoint(2, 2), new QPoint(3, 3));
		Assertions.assertEquals(urls, new java.util.HashSet<>(ContainerTest.toQVariantList(urls)), "QSet<QUrl> as variant list");
		Assertions.assertEquals(points, new java.util.HashSet<>(ContainerTest.toQVariantList(points)), "QSet<QPoint> as variant list");
		java.util.Set<Object> copied = new java.util.HashSet<>();
		ContainerTest.copyFromIterable(points, copied);
		Assertions.assertEquals(points, copied, "QSet<QPoint> copied from iterable");
		copied.clear();
		ContainerTest.copyFromIterable(urls, copied);
		Assertions.assertEquals(urls, copied, "QSet<QUrl> copied from iterable");
	}
}