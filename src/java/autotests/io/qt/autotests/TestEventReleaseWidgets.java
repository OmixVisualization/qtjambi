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
import java.util.Collections;
import java.util.List;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.autotests.TestEventRelease.LinkCounters;
import io.qt.autotests.TestEventRelease.Recorder;
import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QObject;
import io.qt.core.QResource;
import io.qt.core.Qt;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QHideEvent;
import io.qt.gui.QIcon;
import io.qt.gui.QKeyEvent;
import io.qt.gui.QMouseEvent;
import io.qt.gui.QMoveEvent;
import io.qt.gui.QPaintEvent;
import io.qt.gui.QResizeEvent;
import io.qt.gui.QShowEvent;
import io.qt.test.QTest;
import io.qt.widgets.QApplication;
import io.qt.widgets.QWidget;

/**
 * Checks that the events passed to the event handlers of widgets ({@code mousePressEvent}, {@code keyPressEvent},
 * {@code paintEvent}, ...), to an event filter of a widget and to an overridden {@code QApplication.notify()}
 * are released: the wrapper is invalidated when the call returns and collected by the garbage collector together
 * with its {@code NativeLink}; in builds with debug tools every native link of these events has to be destroyed.
 * The events are created by Qt (QTest and the widget implementation) and delivered through
 * {@code QApplication::notify()}. See {@link TestEventRelease} for the QtCore paths.
 * <p>
 * The test class creates its own application: a QApplication subclass overriding {@code notify()}.
 */
public class TestEventReleaseWidgets extends ApplicationInitializer {

	/** Link counters are keyed by the Qt type name of the link (the type entry the wrapper was created for). */
	private static final String[] WIDGET_EVENT_TYPE_NAMES = { "QEvent", "QInputEvent", "QPointerEvent",
			"QSinglePointEvent", "QMouseEvent", "QKeyEvent", "QResizeEvent", "QMoveEvent", "QShowEvent", "QHideEvent",
			"QPaintEvent", "QEnterEvent", "QHoverEvent", "QFocusEvent", "QChildEvent", "QDynamicPropertyChangeEvent",
			"QTimerEvent", "QMetaCallEvent", "QWindowStateChangeEvent", "QInputMethodQueryEvent", "QShortcutEvent",
			"QCloseEvent", "QStatusTipEvent", "QToolTipEvent", "QContextMenuEvent", "QUpdateLaterEvent",
			"QPlatformSurfaceEvent", "QExposeEvent" };

	private static final int ROUNDS = 20;

	/** Records the events passed to notify() for one receiver. */
	static final class NotifyApplication extends QApplication {
		volatile QObject target;
		final List<QEvent> events = Collections.synchronizedList(new ArrayList<>());
		final List<QEvent.Type> types = Collections.synchronizedList(new ArrayList<>());

		NotifyApplication(String[] args) {
			super(args);
		}

		@Override
		public boolean notify(QObject receiver, QEvent event) {
			if (receiver != null && receiver == target && event != null) {
				events.add(event);
				types.add(event.type());
			}
			return super.notify(receiver, event);
		}
	}

	/** Records the events passed to the event handlers of QWidget. */
	static final class WidgetRecorder extends QWidget {
		final List<QEvent> events = new ArrayList<>();
		final List<QEvent.Type> types = new ArrayList<>();

		private void record(QEvent event) {
			events.add(event);
			types.add(event.type());
		}

		@Override
		protected void mousePressEvent(QMouseEvent event) {
			record(event);
			super.mousePressEvent(event);
		}

		@Override
		protected void mouseReleaseEvent(QMouseEvent event) {
			record(event);
			super.mouseReleaseEvent(event);
		}

		@Override
		protected void keyPressEvent(QKeyEvent event) {
			record(event);
			super.keyPressEvent(event);
		}

		@Override
		protected void keyReleaseEvent(QKeyEvent event) {
			record(event);
			super.keyReleaseEvent(event);
		}

		@Override
		protected void resizeEvent(QResizeEvent event) {
			record(event);
			super.resizeEvent(event);
		}

		@Override
		protected void moveEvent(QMoveEvent event) {
			record(event);
			super.moveEvent(event);
		}

		@Override
		protected void showEvent(QShowEvent event) {
			record(event);
			super.showEvent(event);
		}

		@Override
		protected void hideEvent(QHideEvent event) {
			record(event);
			super.hideEvent(event);
		}

		@Override
		protected void paintEvent(QPaintEvent event) {
			record(event);
			super.paintEvent(event);
		}
	}

	@BeforeAll
	static void initializeTestApplication(TestInfo testInfo) throws Exception {
		if (QCoreApplication.instance() == null) {
			QResource.addClassPath(".");
			QCoreApplication.setApplicationName("QtJambiUnitTest");
			QCoreApplication.initialize(new String[0], NotifyApplication::new);
			QGuiApplication.setWindowIcon(new QIcon(":io/qt/autotests/icon.png"));
		}
	}

	@AfterAll
	static void disposeTestApplication(TestInfo testInfo) throws Exception {
		testDispose();
	}

	/**
	 * Event handlers of a widget and an event filter installed on it: mouse and key events sent by QTest,
	 * show/hide/resize/move events of the widget implementation, paint events of repaint().
	 */
	@Test
	public void testWidgetHandlers() throws InterruptedException {
		Assumptions.assumeTrue(QCoreApplication.instance() instanceof QApplication, "no QApplication");
		try (LinkCounters counters = new LinkCounters(WIDGET_EVENT_TYPE_NAMES)) {
			TestEventRelease.assertReleased("widget event handlers", widgetHandlers(), counters);
		}
	}

	private static List<WeakReference<?>> widgetHandlers() {
		WidgetRecorder widget = new WidgetRecorder();
		Recorder filter = new Recorder();
		widget.installEventFilter(filter);
		boolean exposed = triggerWidgetEvents(widget);
		Assertions.assertTrue(widget.types.contains(QEvent.Type.MouseButtonPress), "mousePressEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.MouseButtonRelease), "mouseReleaseEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.KeyPress), "keyPressEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.KeyRelease), "keyReleaseEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.Show), "showEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.Hide), "hideEvent() not called");
		Assertions.assertTrue(widget.types.contains(QEvent.Type.Resize), "resizeEvent() not called");
		if (exposed)
			Assertions.assertTrue(widget.types.contains(QEvent.Type.Paint), "paintEvent() not called");
		Assertions.assertTrue(filter.types.contains(QEvent.Type.MouseButtonPress), "mouse event not filtered");
		Assertions.assertTrue(filter.types.contains(QEvent.Type.KeyPress), "key event not filtered");
		TestEventRelease.assertAllDisposed("widget event handlers", widget.events);
		TestEventRelease.assertAllDisposed("event filter of widget", filter.events);
		List<WeakReference<?>> references = TestEventRelease.track(widget.events);
		references.addAll(TestEventRelease.track(filter.events));
		widget.removeEventFilter(filter);
		widget.dispose();
		filter.dispose();
		return references;
	}

	/**
	 * Overridden QApplication.notify(): it gets the events before the widget, including those QTest sends with
	 * QApplication::notify() directly.
	 */
	@Test
	public void testNotify() throws InterruptedException {
		Assumptions.assumeTrue(QCoreApplication.instance() instanceof NotifyApplication,
				"application not created by this test class");
		try (LinkCounters counters = new LinkCounters(WIDGET_EVENT_TYPE_NAMES)) {
			TestEventRelease.assertReleased("QApplication.notify()", notifyEvents((NotifyApplication) QCoreApplication.instance()), counters);
		}
	}

	private static List<WeakReference<?>> notifyEvents(NotifyApplication application) {
		WidgetRecorder widget = new WidgetRecorder();
		application.target = widget;
		try {
			triggerWidgetEvents(widget);
		} finally {
			application.target = null;
		}
		Assertions.assertTrue(application.types.contains(QEvent.Type.MouseButtonPress), "notify() did not get mouse events");
		Assertions.assertTrue(application.types.contains(QEvent.Type.KeyPress), "notify() did not get key events");
		Assertions.assertTrue(application.types.contains(QEvent.Type.Show), "notify() did not get show events");
		TestEventRelease.assertAllDisposed("QApplication.notify()", application.events);
		TestEventRelease.assertAllDisposed("widget event handlers below notify()", widget.events);
		List<WeakReference<?>> references = TestEventRelease.track(application.events);
		application.types.clear();
		references.addAll(TestEventRelease.track(widget.events));
		widget.dispose();
		return references;
	}

	/** Shows the widget and lets Qt deliver mouse, key, resize, move, show, hide and paint events to it. */
	private static boolean triggerWidgetEvents(QWidget widget) {
		widget.resize(200, 100);
		widget.show(); // pending Resize/Move, Show
		boolean exposed = QTest.qWaitForWindowExposed(widget);
		for (int i = 0; i < ROUNDS; ++i) {
			QTest.mouseClick(widget, Qt.MouseButton.LeftButton);
			QTest.keyClick(widget, Qt.Key.Key_A);
			widget.resize(200 + i, 100);
			if (exposed)
				widget.repaint();
			QCoreApplication.processEvents();
		}
		widget.hide();
		widget.show();
		QCoreApplication.processEvents();
		widget.hide();
		QCoreApplication.processEvents();
		return exposed;
	}
}
