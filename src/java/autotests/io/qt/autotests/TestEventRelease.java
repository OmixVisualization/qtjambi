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
import java.lang.reflect.Field;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.concurrent.atomic.AtomicReference;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QEventLoop;
import io.qt.core.QObject;
import io.qt.core.QThread;
import io.qt.core.QTimer;
import io.qt.internal.TestUtility;

/**
 * Checks that QEvent objects and their links are released:
 * <ul>
 * <li>events created by Qt and passed to Java ({@code event}, {@code eventFilter}, {@code childEvent}, {@code customEvent}):
 * the wrapper is invalidated when the call returns, the native event stays Qt's,</li>
 * <li>events created in Java and posted to Qt: Qt deletes them after delivery, when the receiver is deleted
 * and on {@code removePostedEvents}; the wrapper is disposed,</li>
 * <li>events created in Java and sent ({@code sendEvent}): they stay Java's and are deleted by the garbage collector.</li>
 * </ul>
 * The Qt -> Java paths are also checked in a QThread and in a Java thread adopted by Qt, and with handlers throwing
 * exceptions. Widget handlers and {@code QApplication.notify()}: {@link TestEventReleaseWidgets}.
 * In all cases the garbage collector has to collect the Java wrapper and its {@code NativeLink}.
 * In builds with debug tools, every native QtJambiLink constructed for an event has to be destroyed.
 * <p>
 * Objects are created in helper methods: the slot of a local variable declared in an ended block or loop
 * can stay live in the interpreter's frame of the test method and keep the object reachable.
 */
public class TestEventRelease extends ApplicationInitializer {

	static final int GC_ROUNDS = 20;

	/** Link counters are keyed by the Qt type name of the link (the type entry the wrapper was created for). */
	private static final String[] EVENT_TYPE_NAMES = { "QEvent", "QChildEvent", "QDynamicPropertyChangeEvent",
			"QDeferredDeleteEvent", "QTimerEvent", "QMetaCallEvent" };

	/** Records all events passed to event(), eventFilter() and childEvent(). */
	static class Recorder extends QObject {
		final List<QEvent> events = new ArrayList<>();
		final List<QEvent.Type> types = new ArrayList<>();

		void record(QEvent event) {
			events.add(event);
			types.add(event.type());
		}

		@Override
		public boolean event(QEvent event) {
			record(event);
			return super.event(event);
		}

		@Override
		public boolean eventFilter(QObject watched, QEvent event) {
			record(event);
			return false;
		}

		@Override
		protected void childEvent(io.qt.core.QChildEvent event) {
			record(event);
			super.childEvent(event);
		}
	}

	/** Records the events passed to customEvent() only. */
	static class CustomEventRecorder extends QObject {
		final List<QEvent> events = new ArrayList<>();
		final List<QEvent.Type> types = new ArrayList<>();

		@Override
		protected void customEvent(QEvent event) {
			events.add(event);
			types.add(event.type());
		}
	}

	/** Java subclass of QEvent: a shell object whose destructor informs QtJambi. */
	static class CustomEvent extends QEvent {
		CustomEvent() {
			super(QEvent.Type.User);
		}
	}

	// ---------------------------------------------------------------- helpers

	private static boolean hasCounters() {
		return TestUtility.hasDebugTools() || TestUtility.isDebugBuild();
	}

	/** Counts the native links of events constructed and destroyed during a test (builds with debug tools only). */
	static final class LinkCounters implements AutoCloseable {
		private final boolean enabled = hasCounters();
		private final String[] names;

		LinkCounters() {
			this(EVENT_TYPE_NAMES);
		}

		/** @param names the Qt type names of the counted links */
		LinkCounters(String... names) {
			this.names = names;
			if (enabled) {
				DebugTools.enableCounters();
				for (String name : names) {
					DebugTools.reset_linkConstructedCount(name);
					DebugTools.reset_linkDestroyedCount(name);
				}
			}
		}

		private String unbalanced() {
			StringBuilder result = new StringBuilder();
			for (String name : names) {
				int constructed = DebugTools.linkConstructedCount(name);
				int destroyed = DebugTools.linkDestroyedCount(name);
				if (constructed != destroyed)
					result.append(String.format(" %1$s: %2$d constructed, %3$d destroyed;", name, constructed, destroyed));
			}
			return result.toString();
		}

		/** Asserts that every constructed link has been destroyed, after at most {@link #GC_ROUNDS} collections. */
		void assertBalanced(String scenario) throws InterruptedException {
			if (!enabled)
				return;
			int constructed = 0;
			for (String name : names)
				constructed += DebugTools.linkConstructedCount(name);
			Assertions.assertTrue(constructed > 0, scenario + ": no event link counted");
			String unbalanced = unbalanced();
			for (int i = 0; i < GC_ROUNDS && !unbalanced.isEmpty(); ++i) {
				runGCAndWaitForCleanup();
				unbalanced = unbalanced();
			}
			Assertions.assertEquals("", unbalanced, scenario + ": native links of events not destroyed");
		}

		@Override
		public void close() {
			if (enabled)
				DebugTools.disableCounters();
		}
	}

	private static Field nativeLinkField;

	/** The NativeLink of a QtJambi object (private field nativeLink of io.qt.internal.NativeUtility.Object). */
	private static Object nativeLinkOf(QEvent event) {
		try {
			if (nativeLinkField == null) {
				Field field = Class.forName("io.qt.internal.NativeUtility$Object").getDeclaredField("nativeLink");
				field.setAccessible(true);
				nativeLinkField = field;
			}
			return nativeLinkField.get(event);
		} catch (ReflectiveOperationException e) {
			throw new AssertionError("Cannot access the NativeLink", e);
		}
	}

	/** Weak references to the event and to its NativeLink. */
	static void track(List<WeakReference<?>> references, QEvent event) {
		references.add(new WeakReference<>(event));
		Object nativeLink = nativeLinkOf(event);
		Assertions.assertNotNull(nativeLink, "event without NativeLink");
		references.add(new WeakReference<>(nativeLink));
	}

	static List<WeakReference<?>> track(List<? extends QEvent> events) {
		List<WeakReference<?>> result = new ArrayList<>();
		synchronized (events) {
			for (QEvent event : events)
				track(result, event);
			events.clear();
		}
		return result;
	}

	/** Runs the garbage collector until all references are cleared, returns the number of uncleared ones. */
	private static int awaitCollected(List<WeakReference<?>> references) throws InterruptedException {
		int remaining = references.size();
		for (int i = 0; i < GC_ROUNDS && remaining > 0; ++i) {
			runGCAndWaitForCleanup();
			remaining = 0;
			for (WeakReference<?> ref : references) {
				if (ref.get() != null)
					++remaining;
			}
		}
		if (remaining > 0) {
			for (int i = 0; i < references.size(); ++i) {
				Object o = references.get(i).get();
				if (o != null)
					System.err.println("not collected: #" + i + " " + o.getClass().getName()
							+ (o instanceof QEvent ? (((QEvent) o).isDisposed() ? " (disposed)" : " (valid)") : ""));
			}
		}
		return remaining;
	}

	static void assertAllDisposed(String scenario, List<? extends QEvent> events) {
		synchronized (events) {
			Assertions.assertFalse(events.isEmpty(), scenario + ": no event received");
			for (QEvent event : events)
				Assertions.assertTrue(event.isDisposed(), scenario + ": wrapper of " + event.getClass().getName() + " still valid after the call");
		}
	}

	static void assertReleased(String scenario, List<WeakReference<?>> references, LinkCounters counters) throws InterruptedException {
		Assertions.assertEquals(0, awaitCollected(references), scenario + ": events or NativeLinks not garbage collected");
		counters.assertBalanced(scenario);
	}

	// ---------------------------------------------------------------- Qt -> Java

	/**
	 * Events created by Qt on the stack (QChildEvent, QDynamicPropertyChangeEvent): event(), childEvent() and eventFilter().
	 */
	@Test
	public void testQtEventsToJava() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("event()/childEvent()/eventFilter()", qtEventsToJava(), counters);
		}
	}

	private static List<WeakReference<?>> qtEventsToJava() {
		Recorder parent = new Recorder();
		Recorder filter = new Recorder();
		parent.installEventFilter(filter);
		for (int i = 0; i < 100; ++i) {
			QObject child = new QObject(parent); // ChildAdded
			parent.setProperty("dynamic" + i, i); // DynamicPropertyChange
			child.setParent(null); // ChildRemoved
			child.dispose();
		}
		Assertions.assertTrue(parent.types.contains(QEvent.Type.ChildAdded), "ChildAdded not received");
		Assertions.assertTrue(parent.types.contains(QEvent.Type.ChildRemoved), "ChildRemoved not received");
		Assertions.assertTrue(parent.types.contains(QEvent.Type.DynamicPropertyChange), "DynamicPropertyChange not received");
		Assertions.assertTrue(filter.types.contains(QEvent.Type.DynamicPropertyChange), "DynamicPropertyChange not filtered");
		assertAllDisposed("event()/childEvent()", parent.events);
		assertAllDisposed("eventFilter()", filter.events);
		List<WeakReference<?>> references = track(parent.events);
		references.addAll(track(filter.events));
		parent.removeEventFilter(filter);
		parent.dispose();
		filter.dispose();
		return references;
	}

	/**
	 * Event created by Qt on the heap and deleted by Qt after delivery: DeferredDelete of deleteLater().
	 */
	@Test
	public void testQtPostedEventToJava() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("DeferredDelete", qtPostedEventToJava(), counters);
		}
	}

	private static List<WeakReference<?>> qtPostedEventToJava() {
		Recorder victim = new Recorder();
		victim.disposeLater();
		QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		Assertions.assertTrue(victim.isDisposed(), "object not deleted by deleteLater");
		Assertions.assertTrue(victim.types.contains(QEvent.Type.DeferredDispose), "DeferredDelete not received");
		assertAllDisposed("DeferredDelete", victim.events);
		return track(victim.events);
	}

	/**
	 * customEvent() with a native event (copy made by clone(), deleted by Qt after delivery)
	 * and with a Java event (the shell object itself).
	 */
	@Test
	public void testCustomEvent() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("customEvent()", customEvents(), counters);
		}
	}

	private static List<WeakReference<?>> customEvents() {
		CustomEventRecorder receiver = new CustomEventRecorder();
		List<WeakReference<?>> references = new ArrayList<>();
		// native event: the wrapper passed to customEvent() is invalidated after the call
		QEvent original = new QEvent(QEvent.Type.User);
		for (int i = 0; i < 100; ++i)
			QCoreApplication.postEvent(receiver, original.clone());
		original.dispose();
		QCoreApplication.sendPostedEvents(receiver, QEvent.Type.User.value());
		Assertions.assertEquals(100, receiver.events.size(), "customEvent() not called for every copy");
		assertAllDisposed("customEvent() with native event", receiver.events);
		references.addAll(track(receiver.events));
		receiver.types.clear();
		// Java event: customEvent() gets the Java object, Qt deletes it after delivery
		for (int i = 0; i < 100; ++i) {
			CustomEvent event = new CustomEvent();
			track(references, event);
			QCoreApplication.postEvent(receiver, event);
		}
		QCoreApplication.sendPostedEvents(receiver, QEvent.Type.User.value());
		Assertions.assertEquals(100, receiver.events.size(), "customEvent() not called for every Java event");
		for (QEvent event : receiver.events)
			Assertions.assertTrue(event instanceof CustomEvent, "customEvent() did not get the Java object");
		assertAllDisposed("customEvent() with Java event", receiver.events);
		receiver.events.clear();
		receiver.dispose();
		return references;
	}

	// ---------------------------------------------------------------- Java -> Qt

	/**
	 * Java event posted to Qt and deleted by Qt after delivery: the receiver gets the Java object itself,
	 * afterwards it is disposed.
	 */
	@Test
	public void testJavaPostedEventDelivered() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("postEvent, delivered", postAndDeliver(), counters);
		}
	}

	private static List<WeakReference<?>> postAndDeliver() {
		Recorder receiver = new Recorder();
		List<WeakReference<?>> references = new ArrayList<>();
		for (int i = 0; i < 100; ++i) {
			CustomEvent event = new CustomEvent();
			track(references, event);
			QCoreApplication.postEvent(receiver, event);
			Assertions.assertFalse(event.isDisposed(), "posted event disposed before delivery");
		}
		QCoreApplication.sendPostedEvents(receiver, QEvent.Type.User.value());
		int delivered = 0;
		for (int i = 0; i < receiver.events.size(); ++i) {
			if (receiver.types.get(i) == QEvent.Type.User) {
				++delivered;
				Assertions.assertTrue(receiver.events.get(i) instanceof CustomEvent, "receiver did not get the Java object");
				Assertions.assertTrue(receiver.events.get(i).isDisposed(), "posted event not deleted after delivery");
			}
		}
		Assertions.assertEquals(100, delivered);
		receiver.events.clear();
		receiver.dispose();
		return references;
	}

	/**
	 * Java events posted to Qt but not delivered: deleted with the receiver and by removePostedEvents.
	 */
	@Test
	public void testJavaPostedEventNotDelivered() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			List<WeakReference<?>> references = new ArrayList<>();
			references.addAll(postAndDisposeReceiver());
			references.addAll(postAndRemove());
			assertReleased("postEvent, not delivered", references, counters);
		}
	}

	private static List<WeakReference<?>> postAndDisposeReceiver() {
		List<WeakReference<?>> references = new ArrayList<>();
		Recorder receiver = new Recorder();
		CustomEvent event = new CustomEvent();
		track(references, event);
		QCoreApplication.postEvent(receiver, event);
		receiver.dispose();
		Assertions.assertTrue(event.isDisposed(), "posted event not deleted with its receiver");
		return references;
	}

	private static List<WeakReference<?>> postAndRemove() {
		List<WeakReference<?>> references = new ArrayList<>();
		Recorder receiver = new Recorder();
		CustomEvent event = new CustomEvent();
		track(references, event);
		QCoreApplication.postEvent(receiver, event);
		QCoreApplication.removePostedEvents(receiver);
		Assertions.assertTrue(event.isDisposed(), "posted event not deleted by removePostedEvents");
		Assertions.assertFalse(receiver.types.contains(QEvent.Type.User), "removed event delivered");
		receiver.dispose();
		return references;
	}

	/**
	 * Copy of a Java event created by Qt (clone(), owned by Java) and posted to Qt:
	 * the wrapper is invalidated by posting, Qt deletes the native copy.
	 */
	@Test
	public void testClonedEventPosted() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("postEvent of a copy", postClone(), counters);
		}
	}

	private static List<WeakReference<?>> postClone() {
		List<WeakReference<?>> references = new ArrayList<>();
		Recorder receiver = new Recorder();
		QEvent original = new QEvent(QEvent.Type.User);
		QEvent copy = original.clone();
		track(references, copy);
		QCoreApplication.postEvent(receiver, copy);
		Assertions.assertTrue(copy.isDisposed(), "wrapper of posted copy still valid");
		QCoreApplication.sendPostedEvents(receiver, QEvent.Type.User.value());
		Assertions.assertTrue(receiver.types.contains(QEvent.Type.User), "posted copy not delivered");
		assertAllDisposed("posted copy", receiver.events);
		references.addAll(track(receiver.events));
		receiver.dispose();
		original.dispose();
		return references;
	}

	/**
	 * Java event sent to Qt: it stays Java's and is deleted by the garbage collector.
	 */
	@Test
	public void testJavaSentEvent() throws InterruptedException {
		try (LinkCounters counters = new LinkCounters()) {
			assertReleased("sendEvent", sendEvents(), counters);
		}
	}

	private static List<WeakReference<?>> sendEvents() {
		Recorder receiver = new Recorder();
		List<WeakReference<?>> references = new ArrayList<>();
		for (int i = 0; i < 100; ++i) {
			CustomEvent event = new CustomEvent();
			track(references, event);
			QCoreApplication.sendEvent(receiver, event);
			Assertions.assertFalse(event.isDisposed(), "sent event disposed");
		}
		int received = 0;
		for (QEvent.Type type : receiver.types) {
			if (type == QEvent.Type.User)
				++received;
		}
		Assertions.assertEquals(100, received);
		receiver.events.clear();
		receiver.dispose();
		return references;
	}

	/**
	 * NTWS-19309: every Java event posted with postEvent left an expired entry in QtJambi's pointer table
	 * (about 100 bytes of native memory per event in QtJambi 6.8.8 to 6.8.12; the Java heap stayed flat).
	 * Repro of the report: Java events (subclass and plain QEvent) kept in a set until delivery, posted with
	 * priority -2 and delivered by sendPostedEvents(). Afterwards the pointer table must be back at its size before.
	 */
	@Test
	public void testPostedEventPointerCache() throws InterruptedException {
		final int count = 10_000;
		postWithKeepAlive(count / 10, true); // warm-up
		runGCAndWaitForCleanup();
		int before = TestUtility.pointerCacheSize();
		postWithKeepAlive(count, true);
		postWithKeepAlive(count, false);
		int after = TestUtility.pointerCacheSize();
		for (int i = 0; i < GC_ROUNDS && after > before; ++i) {
			runGCAndWaitForCleanup();
			after = TestUtility.pointerCacheSize();
		}
		Assertions.assertTrue(after - before < count / 100,
				String.format("pointer table grew by %1$d entries after posting %2$d Java events", after - before, 2 * count));
	}

	private static void postWithKeepAlive(int count, boolean subclass) {
		QEvent.Type type = QEvent.Type.User;
		java.util.Set<QEvent> inFlight = Collections.newSetFromMap(new java.util.IdentityHashMap<>());
		QObject receiver = new QObject() {
			@Override
			public boolean event(QEvent e) {
				if (e != null && e.type() == type) {
					inFlight.remove(e);
					return true;
				}
				return super.event(e);
			}
		};
		for (int i = 0; i < count; i++) {
			QEvent e = subclass ? new CustomEvent() : new QEvent(type);
			inFlight.add(e);
			QCoreApplication.postEvent(receiver, e, -2);
		}
		QCoreApplication.sendPostedEvents();
		Assertions.assertTrue(inFlight.isEmpty(), "posted events not delivered");
		receiver.dispose();
	}

	// ---------------------------------------------------------------- other threads

	/**
	 * Qt -> Java events in a QThread: stack events (event(), childEvent(), eventFilter()), native events posted to
	 * Java and delivered by an event loop of the thread (customEvent()) and DeferredDelete.
	 */
	@Test
	public void testEventsInQThread() throws Throwable {
		try (LinkCounters counters = new LinkCounters()) {
			AtomicReference<List<WeakReference<?>>> result = new AtomicReference<>();
			AtomicReference<Throwable> failure = new AtomicReference<>();
			QThread thread = QThread.create(() -> runEventsInCurrentThread(result, failure));
			thread.start();
			Assertions.assertTrue(thread.join(30000), "QThread did not finish");
			thread.dispose();
			assertReleased("QThread", threadResult(result, failure), counters);
		}
	}

	/**
	 * Same as {@link #testEventsInQThread()} in a Java thread adopted by Qt.
	 */
	@Test
	public void testEventsInJavaThread() throws Throwable {
		try (LinkCounters counters = new LinkCounters()) {
			AtomicReference<List<WeakReference<?>>> result = new AtomicReference<>();
			AtomicReference<Throwable> failure = new AtomicReference<>();
			Thread thread = new Thread(() -> runEventsInCurrentThread(result, failure));
			thread.start();
			thread.join(30000);
			Assertions.assertFalse(thread.isAlive(), "Java thread did not finish");
			assertReleased("Java thread", threadResult(result, failure), counters);
		}
	}

	private static void runEventsInCurrentThread(AtomicReference<List<WeakReference<?>>> result, AtomicReference<Throwable> failure) {
		try {
			result.set(eventsInCurrentThread());
		} catch (Throwable t) {
			failure.set(t);
		}
	}

	private static List<WeakReference<?>> threadResult(AtomicReference<List<WeakReference<?>>> result, AtomicReference<Throwable> failure) throws Throwable {
		if (failure.get() != null)
			throw failure.get();
		Assertions.assertNotNull(result.get(), "thread did not run");
		return result.get();
	}

	private static List<WeakReference<?>> eventsInCurrentThread() {
		List<WeakReference<?>> references = new ArrayList<>();
		String scenario = "thread " + Thread.currentThread().getName();
		// stack events of sendEvent
		Recorder parent = new Recorder();
		Recorder filter = new Recorder();
		parent.installEventFilter(filter);
		for (int i = 0; i < 20; ++i) {
			QObject child = new QObject(parent); // ChildAdded
			parent.setProperty("dynamic" + i, i); // DynamicPropertyChange
			child.setParent(null); // ChildRemoved
			child.dispose();
		}
		Assertions.assertTrue(parent.types.contains(QEvent.Type.DynamicPropertyChange), scenario + ": DynamicPropertyChange not received");
		assertAllDisposed(scenario + ": event()/childEvent()", parent.events);
		assertAllDisposed(scenario + ": eventFilter()", filter.events);
		references.addAll(track(parent.events));
		references.addAll(track(filter.events));
		parent.removeEventFilter(filter);
		parent.dispose();
		filter.dispose();
		// native events posted to Java, delivered by an event loop of this thread
		QEventLoop loop = new QEventLoop();
		CustomEventRecorder receiver = new CustomEventRecorder() {
			@Override
			protected void customEvent(QEvent event) {
				super.customEvent(event);
				if (events.size() == 20)
					loop.quit();
			}
		};
		QEvent original = new QEvent(QEvent.Type.User);
		for (int i = 0; i < 20; ++i)
			QCoreApplication.postEvent(receiver, original.clone());
		original.dispose();
		QTimer.singleShot(10000, loop, QEventLoop::quit);
		loop.exec();
		Assertions.assertEquals(20, receiver.events.size(), scenario + ": customEvent() not called for every posted event");
		assertAllDisposed(scenario + ": customEvent() in event loop", receiver.events);
		references.addAll(track(receiver.events));
		receiver.dispose();
		loop.dispose();
		// DeferredDelete
		Recorder victim = new Recorder();
		victim.disposeLater();
		QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		Assertions.assertTrue(victim.isDisposed(), scenario + ": object not deleted by deleteLater");
		assertAllDisposed(scenario + ": DeferredDelete", victim.events);
		references.addAll(track(victim.events));
		return references;
	}

	// ---------------------------------------------------------------- exceptions in handlers

	/** Thrown by the handlers of {@link ThrowingRecorder}. */
	static class HandlerException extends RuntimeException {
		private static final long serialVersionUID = 1L;

		HandlerException(String message) {
			super(message);
		}
	}

	/**
	 * Records the events of type User passed to event() (or to eventFilter() as event filter) and throws a
	 * {@link HandlerException} afterwards.
	 */
	static class ThrowingRecorder extends QObject {
		final List<QEvent> events = new ArrayList<>();
		private final boolean asFilter;
		private QEventLoop loop;
		private int quitAfter;

		ThrowingRecorder(boolean asFilter) {
			this.asFilter = asFilter;
		}

		/** Quits the event loop after the given number of recorded events. */
		void quitAfter(QEventLoop loop, int count) {
			this.loop = loop;
			this.quitAfter = count;
		}

		private void recordAndThrow(QEvent event, String handler) {
			events.add(event);
			if (loop != null && events.size() == quitAfter)
				QTimer.singleShot(0, loop, QEventLoop::quit);
			throw new HandlerException(handler);
		}

		@Override
		public boolean event(QEvent event) {
			if (!asFilter && event.type() == QEvent.Type.User)
				recordAndThrow(event, "event()");
			return super.event(event);
		}

		@Override
		public boolean eventFilter(QObject watched, QEvent event) {
			if (asFilter && event.type() == QEvent.Type.User)
				recordAndThrow(event, "eventFilter()");
			return false;
		}
	}

	/**
	 * Exception thrown by event() for native events delivered by sendPostedEvents():
	 * the wrappers are invalidated nevertheless.
	 */
	@Test
	public void testExceptionInEvent() throws InterruptedException {
		assertReleasedDespiteExceptions("exception in event()", false, false);
	}

	/**
	 * Exception thrown by eventFilter() for native events delivered by sendPostedEvents().
	 */
	@Test
	public void testExceptionInEventFilter() throws InterruptedException {
		assertReleasedDespiteExceptions("exception in eventFilter()", true, false);
	}

	/**
	 * Exception thrown by event() for native events delivered by an event loop.
	 */
	@Test
	public void testExceptionInEventLoop() throws InterruptedException {
		assertReleasedDespiteExceptions("exception in event() during event loop", false, true);
	}

	private static void assertReleasedDespiteExceptions(String scenario, boolean inFilter, boolean inEventLoop) throws InterruptedException {
		List<Throwable> surfaced = Collections.synchronizedList(new ArrayList<>());
		Thread.UncaughtExceptionHandler previousHandler = Thread.getDefaultUncaughtExceptionHandler();
		Thread.setDefaultUncaughtExceptionHandler((thread, throwable) -> surfaced.add(throwable));
		try (LinkCounters counters = new LinkCounters()) {
			List<WeakReference<?>> references = throwInHandler(scenario, inFilter, inEventLoop, surfaced);
			Assertions.assertFalse(surfaced.isEmpty(), scenario + ": exception neither thrown nor reported");
			for (Throwable throwable : surfaced)
				Assertions.assertTrue(containsHandlerException(throwable), scenario + ": unexpected exception " + throwable);
			assertReleased(scenario, references, counters);
		} finally {
			Thread.setDefaultUncaughtExceptionHandler(previousHandler);
		}
	}

	/** Whether the throwable, its causes or the suppressed exceptions contain a {@link HandlerException}. */
	private static boolean containsHandlerException(Throwable throwable) {
		for (Throwable t = throwable; t != null; t = t.getCause()) {
			if (t instanceof HandlerException)
				return true;
			for (Throwable suppressed : t.getSuppressed()) {
				if (containsHandlerException(suppressed))
					return true;
			}
		}
		return false;
	}

	private static List<WeakReference<?>> throwInHandler(String scenario, boolean inFilter, boolean inEventLoop, List<Throwable> surfaced) {
		final int count = 10;
		ThrowingRecorder recorder = new ThrowingRecorder(inFilter);
		QObject receiver = inFilter ? new QObject() : recorder;
		if (inFilter)
			receiver.installEventFilter(recorder);
		QEvent original = new QEvent(QEvent.Type.User);
		for (int i = 0; i < count; ++i)
			QCoreApplication.postEvent(receiver, original.clone());
		original.dispose();
		if (inEventLoop) {
			QEventLoop loop = new QEventLoop();
			recorder.quitAfter(loop, count);
			QTimer.singleShot(10000, loop, QEventLoop::quit);
			try {
				loop.exec();
			} catch (Throwable t) {
				surfaced.add(t);
			}
			loop.dispose();
		} else {
			// each call delivers at least one event: all at once when the exception is kept until the call returns,
			// otherwise Qt keeps the remaining events posted when the exception passes through
			for (int i = 0; i < count && recorder.events.size() < count; ++i) {
				try {
					QCoreApplication.sendPostedEvents(receiver, QEvent.Type.User.value());
				} catch (Throwable t) {
					surfaced.add(t);
				}
			}
		}
		QCoreApplication.removePostedEvents(receiver);
		Assertions.assertEquals(count, recorder.events.size(), scenario + ": handler not called for every posted event");
		assertAllDisposed(scenario, recorder.events);
		List<WeakReference<?>> references = track(recorder.events);
		if (inFilter) {
			receiver.removeEventFilter(recorder);
			receiver.dispose();
		}
		recorder.dispose();
		return references;
	}
}
