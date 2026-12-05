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

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.Test;

import io.qt.core.QRect;
import io.qt.core.QSize;
import io.qt.core.Qt;
import io.qt.gui.QAction;
import io.qt.widgets.QBoxLayout;
import io.qt.widgets.QFormLayout;
import io.qt.widgets.QGridLayout;
import io.qt.widgets.QLabel;
import io.qt.widgets.QLayout;
import io.qt.widgets.QLayoutItem;
import io.qt.widgets.QPushButton;
import io.qt.widgets.QSizePolicy;
import io.qt.widgets.QSpacerItem;
import io.qt.widgets.QStackedLayout;
import io.qt.widgets.QToolBar;
import io.qt.widgets.QVBoxLayout;
import io.qt.widgets.QWidget;
import io.qt.widgets.QWidgetItem;

/**
 * Lifetime and ownership of layout items, systematically by layout kind and item origin.
 *
 * Layout kinds:
 * <ul>
 * <li>L1: layout implemented in Java (subclass of QLayout, C++ object is QLayout_shell)</li>
 * <li>L2: Java subclass of a known layout (e.g. QBoxLayout_shell)</li>
 * <li>L3: known native layout (QBoxLayout, QGridLayout, QFormLayout, QStackedLayout)</li>
 * <li>L4: unknown native layout implementation, represented by QLayout's concrete wrapper (e.g. QToolBarLayout)</li>
 * </ul>
 * Item origins:
 * <ul>
 * <li>created in Java (QWidgetItem, QSpacerItem, Java implementation of QLayoutItem): the item is a shell
 *     and its wrapper is notified when the native object is deleted</li>
 * <li>created in C++ (QWidgetItemV2 by addWidget, QSpacerItem by addSpacing/addStretch, QToolBarItem):
 *     no shell, the wrapper is not notified when the native object is deleted</li>
 * <li>layouts as items (QObject): the wrapper is notified by object destruction</li>
 * </ul>
 * Problem cases P1 to P6 refer to the overview of layout item ownership.
 * The assertions describe the intended behavior: a wrapper stays valid as long as its native item exists
 * and is disposed as soon as the native item is deleted. Items are checked by isDisposed() before using them
 * in order to fail by assertion instead of crashing.
 */
@QtApplication(AppType.QApplication)
public class TestLayoutItemOwnership extends ApplicationInitializer {

	/**
	 * L1: custom layout keeping its items in a Java list, like the flow layout example.
	 */
	static class ItemListLayout extends QLayout {
		private final List<QLayoutItem> items = new ArrayList<>();

		@Override
		public void addItem(QLayoutItem item) {
			items.add(item);
		}

		@Override
		public int count() {
			return items.size();
		}

		@Override
		public QLayoutItem itemAt(int index) {
			return index>=0 && index<items.size() ? items.get(index) : null;
		}

		@Override
		public QLayoutItem takeAt(int index) {
			return index>=0 && index<items.size() ? items.remove(index) : null;
		}

		@Override
		public QSize sizeHint() {
			return new QSize(100, 30);
		}

		void addLayoutItem(QLayout layout) {
			addChildLayout(layout);
			addItem(layout);
		}
	}

	/**
	 * L2: Java subclass of QBoxLayout overriding the item functions and passing everything to the native implementation.
	 */
	static class PassThroughBoxLayout extends QBoxLayout {
		int addItemCalls;
		int itemAtCalls;
		int takeAtCalls;

		PassThroughBoxLayout() {
			super(QBoxLayout.Direction.TopToBottom);
		}

		@Override
		public void addItem(QLayoutItem item) {
			++addItemCalls;
			super.addItem(item);
		}

		@Override
		public QLayoutItem itemAt(int index) {
			++itemAtCalls;
			return super.itemAt(index);
		}

		@Override
		public QLayoutItem takeAt(int index) {
			++takeAtCalls;
			return super.takeAt(index);
		}
	}

	/**
	 * L2 (P6): Java subclass of QBoxLayout keeping its items itself without calling the native implementation.
	 */
	static class OwnItemsBoxLayout extends QBoxLayout {
		private final List<QLayoutItem> items = new ArrayList<>();

		OwnItemsBoxLayout() {
			super(QBoxLayout.Direction.TopToBottom);
		}

		@Override
		public void addItem(QLayoutItem item) {
			items.add(item);
		}

		@Override
		public int count() {
			return items.size();
		}

		@Override
		public QLayoutItem itemAt(int index) {
			return index>=0 && index<items.size() ? items.get(index) : null;
		}

		@Override
		public QLayoutItem takeAt(int index) {
			return index>=0 && index<items.size() ? items.remove(index) : null;
		}
	}

	/**
	 * Layout item implemented in Java.
	 */
	static class JavaLayoutItem extends QLayoutItem.Impl {
		private QRect geometry = new QRect();

		@Override
		public Qt.Orientations expandingDirections() {
			return new Qt.Orientations(0);
		}

		@Override
		public QRect geometry() {
			return geometry.clone();
		}

		@Override
		public boolean isEmpty() {
			return false;
		}

		@Override
		public QSize maximumSize() {
			return new QSize(100, 100);
		}

		@Override
		public QSize minimumSize() {
			return new QSize(10, 10);
		}

		@Override
		public void setGeometry(QRect rect) {
			geometry = rect.clone();
		}

		@Override
		public QSize sizeHint() {
			return new QSize(20, 20);
		}
	}

	private static void assertValidItem(String context, QLayoutItem item) {
		assertNotNull(item, context+": item is null");
		assertFalse(item.isDisposed(), context+": layout item has been invalidated although its native object exists");
	}

	private static void assertValidItem(String context, QLayoutItem item, QWidget expectedWidget) {
		assertValidItem(context, item);
		assertEquals(expectedWidget, item.widget(), context+": wrong widget");
	}

	private static void assertDisposedItem(String context, QLayoutItem item) {
		assertNotNull(item, context+": item is null");
		assertTrue(item.isDisposed(), context+": layout item has not been disposed although its native object has been deleted");
	}

	private static QLayoutItem findItem(QLayout layout, QWidget widget) {
		for (int i = 0; i < layout.count(); i++) {
			QLayoutItem item = layout.itemAt(i);
			if(item!=null && !item.isDisposed() && item.widget()==widget)
				return item;
		}
		return null;
	}

	// ---------------------------------------------------------------------------------------------
	// L1: layout implemented in Java
	// ---------------------------------------------------------------------------------------------

	/**
	 * P1: QLayout::addWidget creates a QWidgetItemV2 in C++ and passes it to the Java implementation of addItem.
	 */
	@Test
	public void testL1_P1_addWidgetItemStaysValid() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1", panel);
			ItemListLayout layout = new ItemListLayout();
			layout.addWidget(button);
			assertEquals(1, layout.count());
			assertValidItem("P1/L1 after addWidget", layout.itemAt(0), button);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P2: C++ calls itemAt of the Java implementation (QWidget::setLayout, QLayout::activate).
	 */
	@Test
	public void testL1_P2_itemAtFromCppKeepsItemValid() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			ItemListLayout layout = new ItemListLayout();
			layout.addWidget(button1);
			layout.addWidget(button2);
			QLayoutItem item1 = layout.itemAt(0);
			QLayoutItem item2 = layout.itemAt(1);
			assertValidItem("P2/L1 before setLayout", item1, button1);
			assertValidItem("P2/L1 before setLayout", item2, button2);
			panel.setLayout(layout);
			assertEquals(panel, button1.parentWidget());
			assertEquals(panel, button2.parentWidget());
			assertValidItem("P2/L1 after setLayout", item1, button1);
			assertValidItem("P2/L1 after setLayout", item2, button2);
			layout.activate();
			assertValidItem("P2/L1 after activate", item1, button1);
			assertValidItem("P2/L1 after activate", item2, button2);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * Items created in Java (shells) added to the Java layout survive access from C++.
	 */
	@Test
	public void testL1_javaItemsSurviveCppAccess() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			ItemListLayout layout = new ItemListLayout();
			QWidgetItem widgetItem = new QWidgetItem(button);
			QSpacerItem spacerItem = new QSpacerItem(10, 10);
			JavaLayoutItem javaItem = new JavaLayoutItem();
			layout.addItem(widgetItem);
			layout.addItem(spacerItem);
			layout.addItem(javaItem);
			panel.setLayout(layout);
			layout.activate();
			assertValidItem("L1 QWidgetItem after activate", widgetItem, button);
			assertValidItem("L1 QSpacerItem after activate", spacerItem);
			assertValidItem("L1 Java item after activate", javaItem);
			assertEquals(3, layout.count());
		}finally {
			panel.dispose();
		}
	}

	/**
	 * QLayout::removeWidget takes the item by takeAt (shell) and deletes it in C++.
	 */
	@Test
	public void testL1_removeWidgetDisposesItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			QPushButton button3 = new QPushButton("3");
			ItemListLayout layout = new ItemListLayout();
			layout.addWidget(button1);
			layout.addWidget(button2);
			QWidgetItem javaItem = new QWidgetItem(button3);
			layout.addItem(javaItem);
			QLayoutItem item1 = layout.itemAt(0);
			QLayoutItem item2 = layout.itemAt(1);
			assertValidItem("L1 before removeWidget", item1, button1);
			assertValidItem("L1 before removeWidget", item2, button2);
			panel.setLayout(layout);
			assertValidItem("L1 before removeWidget", item2, button2);
			layout.removeWidget(button2);
			assertDisposedItem("L1 C++ item after removeWidget", item2);
			assertEquals(2, layout.count());
			assertValidItem("L1 remaining item", item1, button1);
			layout.removeWidget(button3);
			assertDisposedItem("L1 Java item after removeWidget", javaItem);
			assertEquals(1, layout.count());
		}finally {
			panel.dispose();
		}
	}

	/**
	 * Deleting a widget removes and deletes its item (QLayout::widgetEvent → removeWidgetRecursively → takeAt).
	 */
	@Test
	public void testL1_widgetDeletionDisposesItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			ItemListLayout layout = new ItemListLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			layout.addWidget(button2);
			QLayoutItem item2 = layout.itemAt(1);
			assertValidItem("L1 before widget deletion", item2, button2);
			button2.dispose();
			assertEquals(1, layout.count());
			assertDisposedItem("L1 after widget deletion", item2);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P3: QLayout's destructor does not delete the items of a Java layout.
	 * Nevertheless, the items have to be disposed together with the layout.
	 */
	@Test
	public void testL1_P3_layoutDeletionDisposesItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			ItemListLayout layout = new ItemListLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			QWidgetItem widgetItem = new QWidgetItem(button2);
			QSpacerItem spacerItem = new QSpacerItem(10, 10);
			JavaLayoutItem javaItem = new JavaLayoutItem();
			layout.addItem(widgetItem);
			layout.addItem(spacerItem);
			layout.addItem(javaItem);
			QLayoutItem cppItem = layout.itemAt(0);
			assertValidItem("P3/L1 after addWidget", cppItem, button1);
			// the layout is already installed: addWidget reparents the widget
			assertEquals(panel, button1.parentWidget());
			layout.activate();
			assertValidItem("P3/L1 after activate", cppItem, button1);
			assertValidItem("P3/L1 QWidgetItem after activate", widgetItem, button2);
			layout.dispose();
			assertDisposedItem("P3/L1 C++ item after layout deletion", cppItem);
			assertDisposedItem("P3/L1 QWidgetItem after layout deletion", widgetItem);
			assertDisposedItem("P3/L1 QSpacerItem after layout deletion", spacerItem);
			assertDisposedItem("P3/L1 Java item after layout deletion", javaItem);
			assertFalse(button1.isDisposed());
			assertFalse(button2.isDisposed());
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P3: deleting the widget deletes the layout, its items have to be disposed with it.
	 */
	@Test
	public void testL1_P3_widgetDeletionDisposesLayoutItems() {
		QWidget panel = new QWidget();
		QPushButton button1 = new QPushButton("1");
		QPushButton button2 = new QPushButton("2");
		ItemListLayout layout = new ItemListLayout();
		panel.setLayout(layout);
		layout.addWidget(button1);
		QWidgetItem widgetItem = new QWidgetItem(button2);
		layout.addItem(widgetItem);
		QLayoutItem cppItem = layout.itemAt(0);
		assertValidItem("P3/L1 before widget deletion", cppItem, button1);
		panel.dispose();
		assertTrue(layout.isDisposed());
		assertDisposedItem("P3/L1 C++ item after widget deletion", cppItem);
		assertDisposedItem("P3/L1 QWidgetItem after widget deletion", widgetItem);
	}

	/**
	 * QLayout::removeItem takes the item by takeAt (shell) and hands it to the caller without deleting it.
	 */
	@Test
	public void testL1_removeItemReturnsUsableItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			ItemListLayout layout = new ItemListLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem);
			QLayoutItem cppItem = layout.itemAt(0);
			assertValidItem("L1 before removeItem", cppItem, button1);
			layout.removeItem(cppItem);
			assertEquals(1, layout.count());
			assertValidItem("L1 C++ item after removeItem", cppItem, button1);
			layout.removeItem(javaItem);
			assertEquals(0, layout.count());
			assertValidItem("L1 Java item after removeItem", javaItem, button2);
			layout.dispose();
			assertValidItem("L1 C++ item removed before layout deletion", cppItem, button1);
			assertValidItem("L1 Java item removed before layout deletion", javaItem, button2);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * QLayout::replaceWidget needs QLayoutPrivate::replaceAt, which is not available for Java layouts:
	 * nothing is replaced and the existing item remains valid.
	 */
	@Test
	public void testL1_replaceWidgetLeavesItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			ItemListLayout layout = new ItemListLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			QLayoutItem item = layout.itemAt(0);
			assertValidItem("L1 before replaceWidget", item, button1);
			assertNull(layout.replaceWidget(button1, button2));
			assertEquals(1, layout.count());
			assertValidItem("L1 after replaceWidget", item, button1);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * A child layout as item: deleting the child layout removes it from the Java layout (~QLayout → removeItem → takeAt).
	 */
	@Test
	public void testL1_childLayoutDeletionRemovesItem() {
		QWidget panel = new QWidget();
		try {
			ItemListLayout layout = new ItemListLayout();
			panel.setLayout(layout);
			QVBoxLayout child = new QVBoxLayout();
			layout.addLayoutItem(child);
			assertEquals(1, layout.count());
			assertEquals(child, layout.itemAt(0));
			assertEquals(child, layout.itemAt(0).layout());
			child.dispose();
			assertEquals(0, layout.count());
			assertFalse(layout.isDisposed());
		}finally {
			panel.dispose();
		}
	}

	// ---------------------------------------------------------------------------------------------
	// L2: Java subclass of a known layout
	// ---------------------------------------------------------------------------------------------

	/**
	 * Note: QBoxLayout::addWidget and the add functions of the other known layouts store C++ items internally
	 * without calling the virtual addItem. C++ items reach Java by the overridden itemAt only.
	 */
	@Test
	public void testL2_passThroughItemsValid() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			PassThroughBoxLayout layout = new PassThroughBoxLayout();
			layout.addWidget(button1);
			layout.addSpacing(10);
			layout.addStretch(1);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem);
			assertEquals(4, layout.count());
			panel.setLayout(layout);
			layout.activate();
			assertTrue(layout.itemAtCalls>0, "itemAt has not been called from C++");
			assertValidItem("L2 C++ widget item", layout.itemAt(0), button1);
			assertValidItem("L2 C++ spacing item", layout.itemAt(1));
			assertNotNull(layout.itemAt(1).spacerItem());
			assertValidItem("L2 C++ stretch item", layout.itemAt(2));
			assertNotNull(layout.itemAt(2).spacerItem());
			assertValidItem("L2 Java item", javaItem, button2);
			assertEquals(javaItem, layout.itemAt(3));
		}finally {
			panel.dispose();
		}
	}

	@Test
	public void testL2_passThroughRemoveWidgetDisposesItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			PassThroughBoxLayout layout = new PassThroughBoxLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem);
			QLayoutItem cppItem = layout.itemAt(0);
			assertValidItem("L2 before removeWidget", cppItem, button1);
			layout.removeWidget(button1);
			assertTrue(layout.takeAtCalls>0, "takeAt has not been called from C++");
			assertDisposedItem("L2 C++ item after removeWidget", cppItem);
			layout.removeWidget(button2);
			assertDisposedItem("L2 Java item after removeWidget", javaItem);
			assertEquals(0, layout.count());
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P4 for L2: QBoxLayout's destructor deletes all items.
	 */
	@Test
	public void testL2_P4_passThroughLayoutDeletionDisposesItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			PassThroughBoxLayout layout = new PassThroughBoxLayout();
			panel.setLayout(layout);
			layout.addWidget(button1);
			layout.addSpacing(10);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem);
			QLayoutItem cppItem = layout.itemAt(0);
			QLayoutItem cppSpacer = layout.itemAt(1);
			assertValidItem("P4/L2 before layout deletion", cppItem, button1);
			assertValidItem("P4/L2 before layout deletion", cppSpacer);
			layout.dispose();
			assertDisposedItem("P4/L2 C++ widget item after layout deletion", cppItem);
			assertDisposedItem("P4/L2 C++ spacer item after layout deletion", cppSpacer);
			assertDisposedItem("P4/L2 Java item after layout deletion", javaItem);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P6: a Java subclass of QBoxLayout keeps the items itself. Such items are only added by Java code,
	 * since QBoxLayout does not call the virtual addItem with C++ items.
	 */
	@Test
	public void testL2_P6_ownItemsWithoutSuper() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			// C++ item taken from another layout
			QVBoxLayout other = new QVBoxLayout();
			other.addWidget(button1);
			QLayoutItem cppItem = other.takeAt(0);
			assertValidItem("P6/L2 C++ item after takeAt", cppItem, button1);
			other.dispose();
			assertValidItem("P6/L2 C++ item after deletion of the source layout", cppItem, button1);
			OwnItemsBoxLayout layout = new OwnItemsBoxLayout();
			layout.addItem(cppItem);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem);
			panel.setLayout(layout);
			layout.activate();
			assertValidItem("P6/L2 C++ item after activate", cppItem, button1);
			assertValidItem("P6/L2 Java item after activate", javaItem, button2);
			assertEquals(panel, button1.parentWidget());
			assertEquals(panel, button2.parentWidget());
			layout.dispose();
			assertDisposedItem("P6/L2 C++ item after layout deletion", cppItem);
			assertDisposedItem("P6/L2 Java item after layout deletion", javaItem);
		}finally {
			panel.dispose();
		}
	}

	// ---------------------------------------------------------------------------------------------
	// L3: known native layout
	// ---------------------------------------------------------------------------------------------

	/**
	 * P4: the C++ item fetched by itemAt is deleted by removeWidget.
	 */
	@Test
	public void testL3_P4_removeWidgetDisposesFetchedItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			QLayoutItem item = layout.itemAt(0);
			assertValidItem("P4/L3 before removeWidget", item, button);
			layout.removeWidget(button);
			assertDisposedItem("P4/L3 after removeWidget", item);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P4: the C++ item fetched by itemAt is deleted when the widget is deleted.
	 */
	@Test
	public void testL3_P4_widgetDeletionDisposesFetchedItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			QLayoutItem item = layout.itemAt(0);
			assertValidItem("P4/L3 before widget deletion", item, button);
			button.dispose();
			assertEquals(0, layout.count());
			assertDisposedItem("P4/L3 after widget deletion", item);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P4: the C++ items fetched by itemAt are deleted with the layout.
	 */
	@Test
	public void testL3_P4_layoutDeletionDisposesFetchedItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			layout.addSpacing(10);
			layout.addStretch(1);
			QLayoutItem widgetItem = layout.itemAt(0);
			QLayoutItem spacingItem = layout.itemAt(1);
			QLayoutItem stretchItem = layout.itemAt(2);
			assertValidItem("P4/L3 widget item", widgetItem, button);
			assertValidItem("P4/L3 spacing item", spacingItem);
			assertValidItem("P4/L3 stretch item", stretchItem);
			layout.dispose();
			assertDisposedItem("P4/L3 widget item after layout deletion", widgetItem);
			assertDisposedItem("P4/L3 spacing item after layout deletion", spacingItem);
			assertDisposedItem("P4/L3 stretch item after layout deletion", stretchItem);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * Diagnosis: does every native itemAt call return the same Java object for the same C++ item?
	 * If not, disposing a single wrapper does not reach the wrappers fetched before (P4).
	 */
	@Test
	public void testL3_cppItemWrapperIdentity() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			layout.addSpacing(10);
			QLayoutItem widgetItem1 = layout.itemAt(0);
			QLayoutItem widgetItem2 = layout.itemAt(0);
			assertValidItem("L3 widget item, first call", widgetItem1, button);
			assertValidItem("L3 widget item, second call", widgetItem2, button);
			assertSame(widgetItem1, widgetItem2, "L3: itemAt returns different wrappers for the same C++ widget item");
			QLayoutItem spacerItem1 = layout.itemAt(1);
			QLayoutItem spacerItem2 = layout.itemAt(1);
			assertValidItem("L3 spacer item, first call", spacerItem1);
			assertValidItem("L3 spacer item, second call", spacerItem2);
			assertSame(spacerItem1, spacerItem2, "L3: itemAt returns different wrappers for the same C++ spacer item");
			assertSame(spacerItem1.spacerItem(), spacerItem2.spacerItem(), "L3: spacerItem returns different wrappers for the same C++ spacer item");
		}finally {
			panel.dispose();
		}
	}

	/**
	 * Diagnosis: same as above with the overridden itemAt of a Java subclass, called from Java and from C++ (removeWidget).
	 */
	@Test
	public void testL2_cppItemWrapperIdentity() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			List<QLayoutItem> takenItems = new ArrayList<>();
			PassThroughBoxLayout layout = new PassThroughBoxLayout() {
				@Override
				public QLayoutItem takeAt(int index) {
					QLayoutItem item = super.takeAt(index);
					takenItems.add(item);
					return item;
				}
			};
			panel.setLayout(layout);
			layout.addWidget(button);
			QLayoutItem item1 = layout.itemAt(0);
			QLayoutItem item2 = layout.itemAt(0);
			assertValidItem("L2 first call", item1, button);
			assertValidItem("L2 second call", item2, button);
			assertSame(item1, item2, "L2: itemAt returns different wrappers for the same C++ widget item");
			layout.removeWidget(button);
			assertEquals(1, takenItems.size(), "takeAt has not been called from C++");
			assertSame(item1, takenItems.get(0), "L2: takeAt returns a different wrapper than itemAt for the same C++ widget item");
		}finally {
			panel.dispose();
		}
	}

	/**
	 * Items created in Java (shells) are deleted by the native layout and notice it.
	 */
	@Test
	public void testL3_javaItemsDisposedWithLayout() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			QWidgetItem widgetItem = new QWidgetItem(button);
			QSpacerItem spacerItem = new QSpacerItem(10, 10, QSizePolicy.Policy.Minimum, QSizePolicy.Policy.Expanding);
			JavaLayoutItem javaItem = new JavaLayoutItem();
			layout.addItem(widgetItem);
			layout.addSpacerItem(spacerItem);
			layout.insertItem(0, javaItem);
			layout.activate();
			assertEquals(3, layout.count());
			assertEquals(javaItem, layout.itemAt(0));
			assertEquals(widgetItem, layout.itemAt(1));
			assertEquals(spacerItem, layout.itemAt(2));
			assertValidItem("L3 QWidgetItem", widgetItem, button);
			assertValidItem("L3 QSpacerItem", spacerItem);
			assertValidItem("L3 Java item", javaItem);
			layout.dispose();
			assertDisposedItem("L3 QWidgetItem after layout deletion", widgetItem);
			assertDisposedItem("L3 QSpacerItem after layout deletion", spacerItem);
			assertDisposedItem("L3 Java item after layout deletion", javaItem);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * takeAt hands the item to Java: it survives the layout.
	 */
	@Test
	public void testL3_takeAtTransfersToJava() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			QLayoutItem item = layout.takeAt(0);
			assertValidItem("L3 after takeAt", item, button);
			assertEquals(0, layout.count());
			layout.dispose();
			assertValidItem("L3 taken item after layout deletion", item, button);
			item.dispose();
			assertTrue(item.isDisposed());
		}finally {
			panel.dispose();
		}
	}

	/**
	 * removeItem hands the item to the caller: it survives the layout.
	 */
	@Test
	public void testL3_removeItemTransfersToJava() {
		QWidget panel = new QWidget();
		try {
			QPushButton button = new QPushButton("1");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button);
			QLayoutItem item = layout.itemAt(0);
			assertValidItem("L3 before removeItem", item, button);
			layout.removeItem(item);
			assertEquals(0, layout.count());
			assertValidItem("L3 after removeItem", item, button);
			layout.dispose();
			assertValidItem("L3 removed item after layout deletion", item, button);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * replaceWidget hands the old item to the caller, the new item is created in C++ and belongs to the layout.
	 */
	@Test
	public void testL3_replaceWidgetTransfersOldItem() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			QVBoxLayout layout = new QVBoxLayout(panel);
			layout.addWidget(button1);
			QLayoutItem oldItem = layout.replaceWidget(button1, button2);
			assertValidItem("L3 replaced item", oldItem, button1);
			QLayoutItem newItem = layout.itemAt(0);
			assertValidItem("L3 replacing item", newItem, button2);
			layout.dispose();
			assertValidItem("L3 replaced item after layout deletion", oldItem, button1);
			assertDisposedItem("L3 replacing item after layout deletion", newItem);
		}finally {
			panel.dispose();
		}
	}

	@Test
	public void testL3_gridLayoutItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			QGridLayout layout = new QGridLayout(panel);
			layout.addWidget(button1, 0, 0);
			QWidgetItem javaItem = new QWidgetItem(button2);
			layout.addItem(javaItem, 1, 0);
			QLayoutItem cppItem = layout.itemAtPosition(0, 0);
			assertValidItem("L3 grid itemAtPosition", cppItem, button1);
			assertEquals(javaItem, layout.itemAtPosition(1, 0));
			layout.removeWidget(button1);
			assertDisposedItem("P4/L3 grid item after removeWidget", cppItem);
			layout.dispose();
			assertDisposedItem("L3 grid Java item after layout deletion", javaItem);
		}finally {
			panel.dispose();
		}
	}

	@Test
	public void testL3_formLayoutItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton field = new QPushButton("field");
			QLabel label = new QLabel("label");
			QFormLayout layout = new QFormLayout(panel);
			layout.addRow("text", field);
			QLayoutItem fieldItem = layout.itemAt(0, QFormLayout.ItemRole.FieldRole);
			QLayoutItem labelItem = layout.itemAt(0, QFormLayout.ItemRole.LabelRole);
			assertValidItem("L3 form field item", fieldItem, field);
			assertValidItem("L3 form label item", labelItem);
			QWidgetItem javaItem = new QWidgetItem(label);
			layout.setItem(1, QFormLayout.ItemRole.LabelRole, javaItem);
			assertEquals(javaItem, layout.itemAt(1, QFormLayout.ItemRole.LabelRole));
			// removeRow deletes items and widgets
			layout.removeRow(0);
			assertDisposedItem("P4/L3 form field item after removeRow", fieldItem);
			assertDisposedItem("P4/L3 form label item after removeRow", labelItem);
			assertTrue(field.isDisposed());
			layout.dispose();
			assertDisposedItem("L3 form Java item after layout deletion", javaItem);
		}finally {
			panel.dispose();
		}
	}

	/**
	 * P5: takeRow hands the items to the caller.
	 */
	@Test
	public void testL3_P5_formTakeRowTransfersToCaller() {
		QWidget panel = new QWidget();
		try {
			QPushButton field = new QPushButton("field");
			QLabel label = new QLabel("label");
			QFormLayout layout = new QFormLayout(panel);
			layout.addRow(label, field);
			QFormLayout.TakeRowResult result = layout.takeRow(0);
			assertEquals(0, layout.rowCount());
			assertValidItem("P5/L3 label item after takeRow", result.labelItem(), label);
			assertValidItem("P5/L3 field item after takeRow", result.fieldItem(), field);
			QLayoutItem labelItem = result.labelItem();
			QLayoutItem fieldItem = result.fieldItem();
			layout.dispose();
			assertValidItem("P5/L3 label item after layout deletion", labelItem, label);
			assertValidItem("P5/L3 field item after layout deletion", fieldItem, field);
			labelItem.dispose();
			fieldItem.dispose();
		}finally {
			panel.dispose();
		}
	}

	@Test
	public void testL3_stackedLayoutItems() {
		QWidget panel = new QWidget();
		try {
			QPushButton button1 = new QPushButton("1");
			QPushButton button2 = new QPushButton("2");
			QStackedLayout layout = new QStackedLayout(panel);
			layout.addWidget(button1);
			layout.addWidget(button2);
			QLayoutItem item1 = layout.itemAt(0);
			QLayoutItem item2 = layout.itemAt(1);
			assertValidItem("L3 stacked item", item1, button1);
			assertValidItem("L3 stacked item", item2, button2);
			layout.removeWidget(button2);
			assertDisposedItem("P4/L3 stacked item after removeWidget", item2);
			layout.dispose();
			assertDisposedItem("P4/L3 stacked item after layout deletion", item1);
		}finally {
			panel.dispose();
		}
	}

	// ---------------------------------------------------------------------------------------------
	// L4: unknown native layout implementation (QToolBarLayout)
	// ---------------------------------------------------------------------------------------------

	private static QLayout toolBarLayout(QToolBar toolBar) {
		QLayout layout = toolBar.layout();
		assertNotNull(layout);
		assertFalse(layout instanceof QBoxLayout);
		assertFalse(layout instanceof QGridLayout);
		assertFalse(layout instanceof QFormLayout);
		assertFalse(layout instanceof QStackedLayout);
		assertEquals(QLayout.class, layout.getClass().getSuperclass(), "QToolBar's layout is expected to be represented by QLayout's concrete wrapper");
		return layout;
	}

	@Test
	public void testL4_itemsOfUnknownLayout() {
		QToolBar toolBar = new QToolBar();
		try {
			QPushButton button = new QPushButton("1");
			toolBar.addWidget(button);
			QLayout layout = toolBarLayout(toolBar);
			QLayoutItem item = findItem(layout, button);
			assertValidItem("L4 item of unknown C++ class", item, button);
			toolBar.adjustSize();
			assertValidItem("L4 item after adjustSize", item, button);
		}finally {
			toolBar.dispose();
		}
	}

	/**
	 * Diagnosis: does every native itemAt call of the concrete wrapper return the same Java object for the same C++ item?
	 */
	@Test
	public void testL4_cppItemWrapperIdentity() {
		QToolBar toolBar = new QToolBar();
		try {
			QPushButton button = new QPushButton("1");
			toolBar.addWidget(button);
			QLayout layout = toolBarLayout(toolBar);
			QLayoutItem item1 = findItem(layout, button);
			QLayoutItem item2 = findItem(layout, button);
			assertValidItem("L4 first call", item1, button);
			assertValidItem("L4 second call", item2, button);
			assertSame(item1, item2, "L4: itemAt returns different wrappers for the same C++ item");
		}finally {
			toolBar.dispose();
		}
	}

	/**
	 * P4: the C++ item fetched by itemAt is deleted when the action is removed.
	 */
	@Test
	public void testL4_P4_removeActionDisposesFetchedItem() {
		QToolBar toolBar = new QToolBar();
		try {
			QPushButton button = new QPushButton("1");
			QAction action = toolBar.addWidget(button);
			QLayout layout = toolBarLayout(toolBar);
			QLayoutItem item = findItem(layout, button);
			assertValidItem("P4/L4 before removeAction", item, button);
			toolBar.removeAction(action);
			assertNull(findItem(layout, button));
			assertDisposedItem("P4/L4 after removeAction", item);
		}finally {
			toolBar.dispose();
		}
	}

	/**
	 * P4: the C++ item fetched by itemAt is deleted with the layout.
	 */
	@Test
	public void testL4_P4_layoutDeletionDisposesFetchedItem() {
		QToolBar toolBar = new QToolBar();
		QPushButton button = new QPushButton("1");
		toolBar.addWidget(button);
		QLayout layout = toolBarLayout(toolBar);
		QLayoutItem item = findItem(layout, button);
		assertValidItem("P4/L4 before deletion", item, button);
		toolBar.dispose();
		assertTrue(layout.isDisposed());
		assertDisposedItem("P4/L4 after deletion", item);
	}

	/**
	 * takeAt of the concrete wrapper hands the item to Java: it survives the layout.
	 */
	@Test
	public void testL4_takeAtTransfersToJava() {
		QToolBar toolBar = new QToolBar();
		QPushButton button = new QPushButton("1");
		toolBar.addWidget(button);
		QLayout layout = toolBarLayout(toolBar);
		int index = -1;
		for (int i = 0; i < layout.count(); i++) {
			QLayoutItem item = layout.itemAt(i);
			if(item!=null && !item.isDisposed() && item.widget()==button) {
				index = i;
				break;
			}
		}
		assertTrue(index>=0);
		QLayoutItem item = layout.takeAt(index);
		assertValidItem("L4 after takeAt", item, button);
		toolBar.dispose();
		assertValidItem("L4 taken item after layout deletion", item);
		item.dispose();
	}
}
