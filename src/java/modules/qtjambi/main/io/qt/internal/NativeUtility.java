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
package io.qt.internal;

import java.io.File;
import java.lang.ref.Reference;
import java.lang.ref.ReferenceQueue;
import java.lang.ref.WeakReference;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.BiFunction;
import java.util.function.Function;
import java.util.function.Supplier;
import java.util.logging.Level;

import io.qt.InternalAccess.Cleanable;
import io.qt.NativeAccess;
import io.qt.QNoNativeResourcesException;
import io.qt.QtObjectInterface;
import io.qt.QtUninvokable;
import io.qt.QtUtilities;
import io.qt.QtUtilities.LibraryRequirementMode;
import io.qt.core.QMetaObject;
import io.qt.core.QObject;

/**
 * @hidden
 */
public abstract class NativeUtility {
	private static final java.util.logging.Logger CLEANUP_LOGGER = java.util.logging.Logger.getLogger("io.qt.cleanup");
	private static final Map<String, java.lang.Object> initializedPackages = new HashMap<>(Collections.singletonMap("io.qt.internal", Boolean.TRUE));
	private static final Map<Integer, NativeLink> interfaceLinks = Collections.synchronizedMap(new HashMap<>());
	private static final Map<Long, java.lang.Object> globalReferences = Collections.synchronizedMap(new HashMap<>());
	private static final Map<Long, WeakReference<java.lang.Object>> weakGlobalReferences = Collections.synchronizedMap(new HashMap<>());
	private static final Map<Long, QMetaObject.DisposedSignal> disposedSignals = Collections.synchronizedMap(new HashMap<>());
	private static final Thread cleanupThread = new Thread(QueuedCleaner::cleanup, "QtJambiCleanupThread");
	private static Function<java.lang.Object, QMetaObject.DisposedSignal> disposedSignalFactory;
	static {
		cleanupThread.setDaemon(true);
		try {
			Integer priority = Integer.getInteger("io.qt.cleanup-thread-priority");
			if(priority!=null) {
				if(priority>=Thread.MIN_PRIORITY && priority<=Thread.MAX_PRIORITY)
					cleanupThread.setPriority(priority);
			}
		} catch (Exception e) {
			e.printStackTrace();
		}
		QtJambi_LibraryUtilities.initialize();
		cleanupThread.start();
	}
	
	protected NativeUtility() {
		throw new RuntimeException();
	}
	
	protected static boolean initializePackage(ClassLoader classLoader, String packagePath) {
		synchronized (initializedPackages) {
			java.lang.Object obj = initializedPackages.get(packagePath);
			if (obj instanceof Boolean) {
				return (Boolean)obj;
			}else if (obj instanceof Error) {
				throw (Error)obj;
			}else if (obj instanceof RuntimeException) {
				throw (RuntimeException)obj;
			}
		}
//		Class<?> cls;
		try {
			try {
				try {
//					cls = 
					Class.forName(packagePath + ".QtJambi_LibraryUtilities");
				} catch (ClassNotFoundException e) {
					if(classLoader!=null && classLoader!=QtUtilities.class.getClassLoader()) {
//						cls = 
						Class.forName(packagePath + ".QtJambi_LibraryUtilities", true, classLoader);
					}else {
						throw e;
					}
				}
				synchronized (initializedPackages) {
					initializedPackages.put(packagePath, Boolean.TRUE);
				}
				return true;
			} catch (NoClassDefFoundError t) {
				if (t.getCause() instanceof Error && t.getCause() != t)
					throw (Error) t.getCause();
				else if (t.getCause() instanceof RuntimeException)
					throw (RuntimeException) t.getCause();
				throw t;
			} catch (ExceptionInInitializerError t) {
				if (t.getCause() instanceof Error && t.getCause() != t)
					throw (Error) t.getCause();
				else if (t.getCause() instanceof RuntimeException)
					throw (RuntimeException) t.getCause();
				throw t;
			} catch (ClassNotFoundException e1) {
				synchronized (initializedPackages) {
					initializedPackages.put(packagePath, Boolean.FALSE);
				}
				return false;
			}
			/*
			try {
				Method initialize = cls.getDeclaredMethod("initialize");
				QtJambi_LibraryUtilities.internal.invokeMethod(initialize, null);
				synchronized (initializedPackages) {
					initializedPackages.put(packagePath, Boolean.TRUE);
				}
				return true;
			} catch (NoSuchMethodException | NoSuchMethodError t) {
				return true;
			} catch (NoClassDefFoundError t) {
				if (t.getCause() instanceof Error && t.getCause() != t)
					throw (Error) t.getCause();
				else if (t.getCause() instanceof RuntimeException)
					throw (RuntimeException) t.getCause();
				throw t;
			} catch (RuntimeException | Error t) {
				throw t;
			} catch (Throwable t) {
				java.util.logging.Logger.getLogger("io.qt.internal").log(java.util.logging.Level.WARNING,
						"initializePackage", t);
				throw new RuntimeException(t);
			}*/
		} catch (RuntimeException | Error t) {
			synchronized (initializedPackages) {
				initializedPackages.put(packagePath, t);
			}
			throw t;
		}
	}
	
	@NativeAccess
	private static void pushGlobalReference(long id, java.lang.Object object) {
		globalReferences.put(id, object);
	}
	
	@NativeAccess
	private static java.lang.Object getGlobalReference(long id) {
		return globalReferences.get(id);
	}
	
	@NativeAccess
	private static void releaseGlobalReference(long id) {
		globalReferences.remove(id);
	}
	
	@NativeAccess
	private static void pushWeakGlobalReference(long id, java.lang.Object object) {
		weakGlobalReferences.put(id, new WeakReference<>(object));
	}
	
	@NativeAccess
	private static java.lang.Object getWeakGlobalReference(long id) {
		WeakReference<java.lang.Object> weak = weakGlobalReferences.get(id);
		if(weak!=null)
			return weak.get();
		return null;
	}
	
	@NativeAccess
	private static void releaseWeakGlobalReference(long id) {
		weakGlobalReferences.remove(id);
	}

	@NativeAccess
	@QtUninvokable
	private static void terminateCleanupThread() throws Throwable {
		switch (cleanupThread.getState()) {
		case TERMINATED:
			break;
		default:
			cleanupThread.interrupt();
			cleanupThread.join();
			break;
		}
	}
	
	private static abstract class QueuedCleaner<Ref> extends WeakReference<Ref> implements Cleanable {
		private static final ReferenceQueue<java.lang.Object> referenceQueue = new ReferenceQueue<>();
		
		QueuedCleaner(Ref object) {
			super(object, referenceQueue);
		}
		
		static void cleanup() {
			while (true) {
				if(Thread.interrupted())
					break;
				try {
					Reference<?> ref = referenceQueue.remove();
					try {
						if(Thread.interrupted())
							break;
						if (ref instanceof Cleanable) {
							((Cleanable) ref).clean();
							if(Thread.interrupted())
								break;
						}
					} finally {
						ref = null;
					}
				} catch (InterruptedException e) {
					break;
				} catch (Throwable e) {
					e.printStackTrace();
				}
				if(Thread.interrupted())
					break;
			}
		}
	}
	
	private static final class Factories{
		static final Function<ObjectInterface, NativeLink> new_NativeLink;
		static final Function<ObjectInterface, PureInterfaceNativeLink> new_PureInterfaceNativeLink;
		static final Function<ObjectInterface, ReferenceCountingNativeLink> new_ReferenceCountingNativeLink;
		static final BiFunction<ObjectInterface, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>>, MemberAccessReferenceCountingNativeLink> new_MemberAccessReferenceCountingNativeLink;
		static final BiFunction<ObjectInterface, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>>, MemberAccessPureInterfaceNativeLink> new_MemberAccessPureInterfaceNativeLink;
		static {
			if(Boolean.getBoolean("io.qt.enable-cleanup-logs")) {
				new_NativeLink = LoggingNativeLink::new;
				new_ReferenceCountingNativeLink = ReferenceCountingLoggingNativeLink::new;
				new_MemberAccessPureInterfaceNativeLink = MemberAccessPureInterfaceLoggingNativeLink::new;
				new_PureInterfaceNativeLink = PureInterfaceLoggingNativeLink::new;
				new_MemberAccessReferenceCountingNativeLink = MemberAccessReferenceCountingLoggingNativeLink::new;
			}else {
				new_NativeLink = NativeLink::new;
				new_ReferenceCountingNativeLink = ReferenceCountingNativeLink::new;
				new_MemberAccessPureInterfaceNativeLink = MemberAccessPureInterfaceNativeLink::new;
				new_PureInterfaceNativeLink = PureInterfaceNativeLink::new;
				new_MemberAccessReferenceCountingNativeLink = MemberAccessReferenceCountingNativeLink::new;
			}
		}		
	}

	private static class NativeLink extends QueuedCleaner<ObjectInterface> {

		private NativeLink(ObjectInterface object) {
			super(object);
		}

		/**
		 * volatile: read without lock in {@link #nativeId()} and {@link #isDisposed()}.
		 * Writes to 0 (detach, reset, and the native side within {@link #clean()}) remain synchronized.
		 * The lock never protected against dangling pointers anyway: an id read before a concurrent
		 * dispose/delete is used unprotected during the whole native call.
		 */
		private volatile long native__id = 0;
		/**
		 * volatile: read without lock in {@link #get()}.
		 * Writes (detach, reset, clean, takeOwnership, releaseOwnership) remain synchronized.
		 */
		private volatile ObjectInterface referent__strong;

		@NativeAccess
		private final void detach(long native__id, boolean hasDisposedSignal) {
			synchronized (this) {
				if (this.native__id == native__id) {
					this.native__id = 0;
					this.referent__strong = null;
				}else {
					return;
				}
			}
			if (hasDisposedSignal)
				emitDisposed(native__id);
			// clean() has nothing to do with native__id 0. enqueue() would wake the cleanup thread
			// for each dispose (measured: 0.5-1 us in the caller, 0.75-1.2 us in the cleanup thread).
			if (needsCleanupAfterDetach()) {
				enqueue();
			} else {
				releaseAfterDetach();
				clear();
			}
		}

		/**
		 * Releases in {@link #detach(long, boolean)} what {@link #clean()} would release,
		 * because the link is not passed to the cleanup thread.
		 */
		void releaseAfterDetach() {
		}

		/**
		 * Detach of a wrapper created for an argument that is invalidated after use.
		 * After detach, {@link #clean()} has nothing to do (native__id is 0), so the link
		 * is not passed to the cleanup thread unless a subclass needs it.
		 * Clearing the referent prevents a later enqueue by the garbage collector.
		 */
		@NativeAccess
		private final void detachBorrowed(long native__id, boolean hasDisposedSignal) {
			synchronized (this) {
				if (this.native__id == native__id) {
					this.native__id = 0;
					this.referent__strong = null;
				}else {
					return;
				}
			}
			if (hasDisposedSignal)
				emitDisposed(native__id);
			if (needsCleanupAfterDetach())
				enqueue();
			else
				clear();
		}
		@NativeAccess
		private static void detachBorrowedForID(long native__id, boolean hasDisposedSignal) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink)
				((NativeLink)object).detachBorrowed(native__id, hasDisposedSignal);
		}

		/**
		 * Whether {@link #clean()} has to run after detach although native__id is 0.
		 */
		boolean needsCleanupAfterDetach() {
			return false;
		}

		private static void emitDisposed(long native__id) {
			QMetaObject.DisposedSignal disposed = takeSignalOnDispose(native__id);
			if (disposed != null) {
				try {
					disposed.emitSignal();
				} catch (Throwable e) {
					CLEANUP_LOGGER.log(Level.WARNING, "Exception occurred during DisposedSignal emit.", e);
				}
				disposed.disconnect();
			}
		}
		@NativeAccess
		private static void detachForID(long native__id, boolean hasDisposedSignal) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink)
				((NativeLink)object).detach(native__id, hasDisposedSignal);
		}

		@Override
		public synchronized void clean() {
			if (native__id != 0) {
				// The native side relies on this: it marks the Java object as released and,
				// without disposed signal, sets native__id = 0 itself instead of calling
				// releaseOwnership/detach/reset. After the garbage collector cleared the referent
				// referent__strong is null anyway (it would have kept the referent reachable),
				// but a link enqueued by detach and re-linked afterwards may still have it set.
				if (referent__strong != null)
					referent__strong = null;
				clean(native__id);
			}
		}
		
		@Override
		public void dismiss() {
		}

		@NativeAccess
		private final void reset(long native__id, boolean hasDisposedSignal) {
			synchronized (this) {
				if (this.native__id == native__id) {
					this.native__id = 0;
					this.referent__strong = null;
				}else {
					return;
				}
			}
			if (hasDisposedSignal) {
				QMetaObject.DisposedSignal disposed = takeSignalOnDispose(native__id);
				if (disposed != null)
					disposed.disconnect();
			}
		}
		@NativeAccess
		private static void resetForID(long native__id, boolean hasDisposedSignal) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink)
				((NativeLink)object).reset(native__id, hasDisposedSignal);
		}

		private static native void clean(long native__id);
		private static native void setHasDisposedSignal(long native__id);

		synchronized void dispose() {
			if (native__id != 0) {
				dispose(native__id);
			}
		}

		final boolean isDisposed() {
			return native__id == 0;
		}

		private static native void dispose(long native__id);

		private static native String qtTypeName(long native__id);

		io.qt.MemberAccess<?> getMemberAccess(Class<? extends ObjectInterface> interfaceClass) {
			throw new RuntimeException("Requesting member access of non-interface object is not permitted.");
		}

		void initialize(NativeUtility.Object obj) {
		}

		@Override
		public final String toString() {
			ObjectInterface o = super.get();
			if (o != null) {
				return AccessUtility.instance.getClass(o).getName() + "@" + Integer.toHexString(System.identityHashCode(o));
			} else {
				String qtTypeName = null;
				synchronized(this) {
					if (native__id != 0) {
						qtTypeName = qtTypeName(native__id);
					}
				}
				if (qtTypeName != null)
					return qtTypeName + "[disposed]";
				return super.toString();
			}
		}

		@Override
		public int hashCode() {
			return Long.hashCode(native__id);
		}

		@Override
		public boolean equals(java.lang.Object obj) {
			if (this == obj)
				return true;
			if (obj instanceof NativeLink)
				return equals((NativeLink) obj);
			return false;
		}
		
		boolean equals(NativeLink other) {
			return native__id == other.native__id;
		}

		@NativeAccess
		public final long nativeId() {
			return native__id;
		}
		
		private final synchronized void assignNativeId(long ptr) {
			assignNativeId(native__id, ptr);
		}
		
		private static native void assignNativeId(long native__id, long ptr);

		@Override
		@NativeAccess
		public final ObjectInterface get() {
			// read the field exactly once: a concurrent releaseOwnership/detach must not
			// turn a non-null check into a null result.
			// While referent__strong is set the referent is strongly reachable,
			// so super.get() cannot have been cleared by the GC.
			ObjectInterface strong = referent__strong;
			return strong==null ? super.get() : strong;
		}
		@NativeAccess
		private static ObjectInterface getForID(long native__id) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink) {
				return ((NativeLink)object).get();
			}
			return null;
		}
		
		final ObjectInterface weak() {
			return super.get();
		}

		@NativeAccess
		private final synchronized void releaseOwnership() {
			this.referent__strong = null;
		}
		@NativeAccess
		private static boolean releaseOwnershipForID(long native__id) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink) {
				((NativeLink)object).releaseOwnership();
				return true;
			}
			return false;
		}
		
		@NativeAccess
		private final synchronized void takeOwnership() {
			// detach/reset clear native__id and referent__strong in the same synchronized block,
			// but enqueue() clears the weak referent only afterwards.
			// Without this check a takeOwnership in between would restore the strong reference.
			if (native__id != 0)
				this.referent__strong = super.get();
		}
		@NativeAccess
		private static boolean takeOwnershipForID(long native__id) {
			java.lang.Object object = getGlobalReference(native__id);
			if(object instanceof NativeLink) {
				((NativeLink)object).takeOwnership();
				return true;
			}
			return false;
		}
		
		@NativeAccess
		private final void initialize(long nativeId){
			if(native__id==0)
				this.native__id = nativeId;
		}
	}
	
	private static class LoggingNativeLink extends NativeLink {
		
		private final Class<?> cls;
		private final int hashCode;
		private LoggingNativeLink(ObjectInterface object) {
			super(object);
			cls = AccessUtility.instance.getClass(object);
			hashCode = System.identityHashCode(object);
		}
		
		@Override
		public synchronized void clean() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin cleanup of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.clean();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Cleanup of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
		
		@Override
		synchronized void dispose() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin dispose of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.dispose();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Dispose of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
	}
	
	static interface ReferenceCountingInterface{
		public void setReferenceCount(Class<? extends ObjectInterface> declaringClass, String fieldName,
				java.lang.Object newValue);
		public java.lang.Object getReferenceCount(Class<? extends ObjectInterface> declaringClass, String fieldName);
		public java.lang.Object getReferenceCountCollection(Class<? extends ObjectInterface> declaringClass, String fieldName,
				Supplier<java.lang.Object> collectionSupplier);
	}
	
	private static class ReferenceCountingNativeLink extends NativeLink implements ReferenceCountingInterface {
		private ReferenceCountingNativeLink(ObjectInterface object) {
			super(object);
		}
		
		private Map<Class<?>, Map<String, java.lang.Object>> referenceCounts;

		@Override
		public void setReferenceCount(Class<? extends ObjectInterface> declaringClass, String fieldName,
				java.lang.Object newValue) {
			if (referenceCounts == null) {
				referenceCounts = Collections.synchronizedMap(new HashMap<>());
			}
			Map<String, java.lang.Object> referenceCountsVariables = referenceCounts.computeIfAbsent(declaringClass,
					c -> Collections.synchronizedMap(new HashMap<>()));
			referenceCountsVariables.put(fieldName, newValue);
		}
		
		@Override
		public java.lang.Object getReferenceCount(Class<? extends ObjectInterface> declaringClass, String fieldName) {
			if (referenceCounts != null) {
				Map<String, java.lang.Object> referenceCountsVariables = referenceCounts.get(declaringClass);
				if(referenceCountsVariables!=null)
					return referenceCountsVariables.get(fieldName);
			}return null;
		}

		@Override
		public java.lang.Object getReferenceCountCollection(Class<? extends ObjectInterface> declaringClass, String fieldName,
				Supplier<java.lang.Object> collectionSupplier) {
			if (referenceCounts == null) {
				if (collectionSupplier != null) {
					referenceCounts = Collections.synchronizedMap(new HashMap<>());
					Map<String, java.lang.Object> referenceCountsVariables = referenceCounts.computeIfAbsent(declaringClass,
							c -> Collections.synchronizedMap(new HashMap<>()));
					java.lang.Object result = collectionSupplier.get();
					referenceCountsVariables.put(fieldName, result);
					return result;
				} else {
					return null;
				}
			} else {
				if (collectionSupplier != null) {
					return referenceCounts
							.computeIfAbsent(declaringClass, c -> Collections.synchronizedMap(new HashMap<>()))
							.computeIfAbsent(fieldName, _fieldName -> collectionSupplier.get());
				} else {
					return referenceCounts
							.computeIfAbsent(declaringClass, c -> Collections.synchronizedMap(new HashMap<>()))
							.get(fieldName);
				}
			}
		}

		@Override
		public synchronized void clean() {
			referenceCounts = null;
			super.clean();
		}

		@Override
		synchronized void releaseAfterDetach() {
			referenceCounts = null;
		}

		void initialize(NativeUtility.Object obj) {
			initializeNativeObject(obj, this);
		}
	}
	
	private static class ReferenceCountingLoggingNativeLink extends ReferenceCountingNativeLink {
		private final Class<?> cls;
		private final int hashCode;
		private ReferenceCountingLoggingNativeLink(ObjectInterface object) {
			super(object);
			cls = AccessUtility.instance.getClass(object);
			hashCode = System.identityHashCode(object);
		}
		
		@Override
		public synchronized void clean() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin cleanup of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.clean();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Cleanup of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
		
		@Override
		synchronized void dispose() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin dispose of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.dispose();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Dispose of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
	}

	private static class MemberAccessReferenceCountingNativeLink extends ReferenceCountingNativeLink {

		private final Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses;

		private MemberAccessReferenceCountingNativeLink(ObjectInterface object, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses) {
			super(object);
			this.memberAccesses = memberAccesses;
		}

		io.qt.MemberAccess<?> getMemberAccess(Class<? extends ObjectInterface> interfaceClass) {
			return memberAccesses.get(interfaceClass);
		}
	}
	
	private static final class MemberAccessReferenceCountingLoggingNativeLink extends MemberAccessReferenceCountingNativeLink {
		private final Class<?> cls;
		private final int hashCode;
		private MemberAccessReferenceCountingLoggingNativeLink(ObjectInterface object, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses) {
			super(object, memberAccesses);
			cls = AccessUtility.instance.getClass(object);
			hashCode = System.identityHashCode(object);
		}
		
		@Override
		public synchronized void clean() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin cleanup of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.clean();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Cleanup of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
		
		@Override
		synchronized void dispose() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin dispose of 0x%1$s@%2$s...", Integer.toHexString(hashCode), cls.getName()));
				super.dispose();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Dispose of 0x%1$s@%2$s finished.", Integer.toHexString(hashCode), cls.getName()));
			}
		}
	}

	private static class MemberAccessPureInterfaceNativeLink extends MemberAccessReferenceCountingNativeLink {
		final int ownerHashCode;

		private MemberAccessPureInterfaceNativeLink(ObjectInterface object, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses) {
			super(object, memberAccesses);
			ownerHashCode = System.identityHashCode(object);
			interfaceLinks.put(ownerHashCode, this);
		}

		@Override
		boolean needsCleanupAfterDetach() {
			return true; // clean() removes the entry in interfaceLinks
		}

		@Override
		public synchronized void clean() {
			super.clean();
			interfaceLinks.remove(ownerHashCode);
		}
		
		@Override
		synchronized void dispose() {
			super.dispose();
			interfaceLinks.remove(ownerHashCode);
		}
	}
	
	private static class MemberAccessPureInterfaceLoggingNativeLink extends MemberAccessPureInterfaceNativeLink {
		private final Class<?> cls;
		private MemberAccessPureInterfaceLoggingNativeLink(ObjectInterface object, Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses) {
			super(object, memberAccesses);
			cls = AccessUtility.instance.getClass(object);
		}
		
		@Override
		public synchronized void clean() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin cleanup of 0x%1$s@%2$s...", Integer.toHexString(ownerHashCode), cls.getName()));
				super.clean();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Cleanup of 0x%1$s@%2$s finished.", Integer.toHexString(ownerHashCode), cls.getName()));
			}
		}
		
		@Override
		synchronized void dispose() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin dispose of 0x%1$s@%2$s...", Integer.toHexString(ownerHashCode), cls.getName()));
				super.dispose();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Dispose of 0x%1$s@%2$s finished.", Integer.toHexString(ownerHashCode), cls.getName()));
			}
		}
	}
	
	private static class PureInterfaceNativeLink extends ReferenceCountingNativeLink {
		final int ownerHashCode;

		private PureInterfaceNativeLink(ObjectInterface object) {
			super(object);
			ownerHashCode = System.identityHashCode(object);
			interfaceLinks.put(ownerHashCode, this);
		}

		@Override
		boolean needsCleanupAfterDetach() {
			return true; // clean() removes the entry in interfaceLinks
		}

		@Override
		public synchronized void clean() {
			super.clean();
			interfaceLinks.remove(ownerHashCode);
		}
		
		@Override
		synchronized void dispose() {
			super.dispose();
			interfaceLinks.remove(ownerHashCode);
		}
	}
	
	private static class PureInterfaceLoggingNativeLink extends PureInterfaceNativeLink {
		private final Class<?> cls;
		private PureInterfaceLoggingNativeLink(ObjectInterface object) {
			super(object);
			cls = AccessUtility.instance.getClass(object);
		}
		
		@Override
		public synchronized void clean() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin cleanup of 0x%1$s@%2$s...", Integer.toHexString(ownerHashCode), cls.getName()));
				super.clean();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Cleanup of 0x%1$s@%2$s finished.", Integer.toHexString(ownerHashCode), cls.getName()));
			}
		}
		
		@Override
		synchronized void dispose() {
			if (nativeId() != 0) {
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Begin dispose of 0x%1$s@%2$s...", Integer.toHexString(ownerHashCode), cls.getName()));
				super.dispose();
				NativeUtility.CLEANUP_LOGGER.log(Level.FINE, ()->String.format("Dispose of 0x%1$s@%2$s finished.", Integer.toHexString(ownerHashCode), cls.getName()));
			}
		}
	}
	
	static java.lang.Object monitor(Object obj) {
		return obj.nativeLink;
	}
	
	static ReferenceCountingInterface findReferenceCounter(ObjectInterface iface, boolean forceCreation) {
		NativeLink link = findInterfaceLink(iface, forceCreation);
		if(link instanceof ReferenceCountingInterface)
			return (ReferenceCountingInterface)link;
		return null;
	}
	
	static ReferenceCountingInterface findReferenceCounter(Object obj, boolean forceCreation) {
		if(obj.nativeLink instanceof ReferenceCountingInterface)
			return (ReferenceCountingInterface)obj.nativeLink;
		return null;
	}
	
	static <Q extends QtObjectInterface,M extends io.qt.MemberAccess<Q>> M findMemberAccess(Q ifc, Class<Q> interfaceClass, Class<M> accessClass) {
		NativeLink link = NativeUtility.findInterfaceLink(ifc, true);
		return accessClass.cast(link.getMemberAccess(interfaceClass));
	}
	
	static boolean tryIsObjectDisposed(ObjectInterface object) {
		NativeLink lnk = NativeUtility.findInterfaceLink(object, false);
		return lnk == null || lnk.isDisposed();
	}
	
	static boolean tryIsObjectDisposed(Object object) {
		return object.nativeLink.isDisposed();
	}

	private static NativeLink findInterfaceLink(ObjectInterface iface, boolean forceCreation) {
		return findInterfaceLink(iface, forceCreation, forceCreation);
	}
	
	@NativeAccess
	private static NativeLink findInterfaceLink(ObjectInterface iface, boolean forceCreation, boolean initialize) {
		if (iface instanceof NativeUtility.Object) {
			return ((NativeUtility.Object) iface).nativeLink;
		} else if (iface!=null){
			NativeLink link = interfaceLinks.get(System.identityHashCode(iface));
			if (link == null && forceCreation) {
				link = createNativeLink(iface);
				if (link == null) {
					link = Factories.new_PureInterfaceNativeLink.apply(iface);
				}else if (initialize) {
					initializeNativeObject(iface, link);
				}
			}
			return link;
		}else return null;
	}
	
	@NativeAccess
	private static void findAndAssignInterfaceLink(ObjectInterface iface, boolean forceCreation, boolean initialize, long ptr) {
		NativeLink nl = findInterfaceLink(iface, forceCreation, initialize);
		if(nl!=null)
			nl.assignNativeId(ptr);
	}

	/**
	 * Emitted either as the native resources that belong to the object are being
	 * cleaned up or directly before the object is finalized. Connect to this signal
	 * to do clean up when the object is destroyed. The signal will never be emitted
	 * more than once per object, and the object is guaranteed to be unusable after
	 * this signal has returned.
	 */
	protected static QMetaObject.DisposedSignal getSignalOnDispose(ObjectInterface object, boolean forceCreation) {
		return getSignalOnDispose(findInterfaceLink(object, forceCreation), forceCreation);
	}
	
	protected static QMetaObject.DisposedSignal getSignalOnDispose(Object object, boolean forceCreation) {
		return getSignalOnDispose(object==null ? null : object.nativeLink, forceCreation);
	}

	private static QMetaObject.DisposedSignal getSignalOnDispose(NativeLink nativeLink, boolean forceCreation) {
		if (nativeLink != null) {
			long native__id = nativeLink.nativeId();
			if(native__id!=0) {
				if (forceCreation) {
					NativeLink.setHasDisposedSignal(native__id);
					try {
						return disposedSignals.computeIfAbsent(native__id, id -> {
							Class<?> declaringClass;
							if(nativeLink instanceof LoggingNativeLink) {
								declaringClass = ((LoggingNativeLink) nativeLink).cls;
							}else {
								ObjectInterface object = nativeLink.weak();
								declaringClass = AccessUtility.instance.getClass(object);
								object = null;
							}
							if(disposedSignalFactory==null)
								disposedSignalFactory = SignalUtility.<QMetaObject.DisposedSignal>getSignalFactory(QMetaObject.DisposedSignal.class);
							return disposedSignalFactory.apply(declaringClass);
						});
					} catch (NullPointerException e) {
						e.printStackTrace();
					}
				} else
					return disposedSignals.get(native__id);
			}
		}
		return null;
	}

	private static QMetaObject.DisposedSignal takeSignalOnDispose(long native__id) {
		return disposedSignals.remove(native__id);
	}

	/**
	 * Per-class slot for the interface infos (an unmodifiable map or null).
	 */
	private static final class InterfaceInfosSlot {
		volatile boolean resolved;
		Map<Class<? extends ObjectInterface>, Function<ObjectInterface,io.qt.MemberAccess<?>>> interfaceInfos;
	}

	/**
	 * Interface infos depend on the object's class only.
	 * The native lookup costs several JNI upcalls and a global read lock, so it is done once per class.
	 * The lookup runs outside of ClassValue.computeValue: ClassValue would wrap exceptions
	 * of the lookup (e.g. QInterfaceCannotBeSubclassedException from the implementation check) in an Error.
	 * A failed lookup leaves the slot unresolved, so later wrappers of that class throw again.
	 * Concurrent first lookups may both call native code; both get the same map.
	 * ClassValue does not keep the class alive.
	 * Android has ClassValue only from API 34 (Android 14) on: below, a synchronized WeakHashMap (weak keys,
	 * so the classes are not kept alive either). ClassValue is only referenced by ClassValueSlots, which is
	 * loaded only if java.lang.ClassValue exists.
	 */
	private static final InterfaceInfosSlots interfaceInfosByClass = InterfaceInfosSlots.create();

	/** Per-class slots: ClassValue where available, otherwise a weak map. */
	private interface InterfaceInfosSlots {
		InterfaceInfosSlot get(Class<?> type);

		static InterfaceInfosSlots create() {
			try {
				Class.forName("java.lang.ClassValue");
				return new ClassValueSlots();
			} catch (Throwable t) {
				return new WeakMapSlots();
			}
		}
	}

	private static final class ClassValueSlots implements InterfaceInfosSlots {
		private final ClassValue<InterfaceInfosSlot> value = new ClassValue<InterfaceInfosSlot>() {
			@Override
			protected InterfaceInfosSlot computeValue(Class<?> type) {
				return new InterfaceInfosSlot();
			}
		};
		@Override
		public InterfaceInfosSlot get(Class<?> type) {
			return value.get(type);
		}
	}

	private static final class WeakMapSlots implements InterfaceInfosSlots {
		private final Map<Class<?>, InterfaceInfosSlot> slots = java.util.Collections.synchronizedMap(new java.util.WeakHashMap<>());
		@Override
		public InterfaceInfosSlot get(Class<?> type) {
			return slots.computeIfAbsent(type, t->new InterfaceInfosSlot());
		}
	}

	private static Map<Class<? extends ObjectInterface>, Function<ObjectInterface,io.qt.MemberAccess<?>>> getInterfaceInfos(ObjectInterface object){
		if(object==null)
			return null;
		Class<?> cls = object.getClass();
		InterfaceInfosSlot slot = interfaceInfosByClass.get(cls);
		if(!slot.resolved) {
			slot.interfaceInfos = getClassInterfaceInfos(cls);
			slot.resolved = true; // volatile write publishes interfaceInfos
		}
		return slot.interfaceInfos;
	}

	private static Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> findMemberAccesses(ObjectInterface object){
		Map<Class<? extends ObjectInterface>, Function<ObjectInterface,io.qt.MemberAccess<?>>> interfaceInfos = getInterfaceInfos(object);
		Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses;
		if (interfaceInfos != null) {
			memberAccesses = new HashMap<>();
			for (Map.Entry<Class<? extends ObjectInterface>, Function<ObjectInterface,io.qt.MemberAccess<?>>> entry : interfaceInfos.entrySet()) {
				Function<ObjectInterface,io.qt.MemberAccess<?>> factory = entry.getValue();
				if (factory != null) {
					try {
						io.qt.MemberAccess<?> memberAccess = factory.apply(object);
						if(memberAccess!=null)
							memberAccesses.put(entry.getKey(), memberAccess);
					} catch (Throwable e) {
						e.printStackTrace();
					}
				}
			}
		}else {
			memberAccesses = null;
		}
		return memberAccesses;
	}

	private static NativeLink createNativeLink(NativeUtility.Object object) {
		Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses = findMemberAccesses(object);
		if (memberAccesses != null) {
			if(memberAccesses.isEmpty())
				return Factories.new_ReferenceCountingNativeLink.apply(object);
			else
				return Factories.new_MemberAccessReferenceCountingNativeLink.apply(object, Collections.unmodifiableMap(memberAccesses));
		} else {
			return Factories.new_NativeLink.apply(object);
		}
	}

	private static NativeLink createNativeLink(ObjectInterface iface) {
		Map<Class<? extends ObjectInterface>, io.qt.MemberAccess<?>> memberAccesses = findMemberAccesses(iface);
		if (memberAccesses != null) {
			if(memberAccesses.isEmpty())
				return Factories.new_PureInterfaceNativeLink.apply(iface);
			else
				return Factories.new_MemberAccessPureInterfaceNativeLink.apply(iface, Collections.unmodifiableMap(memberAccesses));
		} else {
			return null;
		}
	}
    
	protected static void initializeNativeObject(Class<?> declaringClass, ObjectInterface object, Map<Class<?>, List<Map.Entry<java.lang.Object,java.lang.Object>>> arguments) throws IllegalArgumentException {
		initializeNativeObject(declaringClass, object, NativeUtility.findInterfaceLink(object, true, false), arguments);
	}

	private native static void initializeNativeObject(Class<?> callingClass, ObjectInterface object, NativeLink link, Map<Class<?>, List<Map.Entry<java.lang.Object,java.lang.Object>>> arguments) throws IllegalArgumentException;
	
	private static void initializeNativeObject(ObjectInterface object, NativeLink link) throws IllegalArgumentException {
		Class<?> cls = AccessUtility.instance.getClass(object);
		QtUtilities.initializePackage(cls);
		initializeNativeObject(cls, object, link, Collections.emptyMap());
	}
	
	/**
	 * @hidden
	 */
	protected interface ObjectInterface{
		public default void dispose() {
			NativeLink lnk = findInterfaceLink(this, false);
			if (lnk != null) {
				lnk.dispose();
			}
		}
		public default boolean isDisposed() {
			NativeLink lnk = findInterfaceLink(this, true);
			return lnk == null || lnk.isDisposed();
		}
	}
	
	/**
	 * @hidden
	 */
	protected static abstract class Object implements ObjectInterface
	{
	    static {
	    	QtJambi_LibraryUtilities.initialize();
	    }

	    protected Object(){
	    	nativeLink = createNativeLink(this);
			nativeLink.initialize(this);
	    }
	    
	    protected Object(java.lang.Object privateConstructor){
	    	nativeLink = createNativeLink(this);
	    }
	    
		@Override
	    public void dispose() {
	    	nativeLink.dispose();
	    }
	    
	    @QtUninvokable
		@Override
	    public boolean isDisposed() {
	    	return nativeLink.isDisposed();
	    }
	    
	    @Override
	    public boolean equals(java.lang.Object other) {
	    	if (other instanceof NativeUtility.Object)
				return nativeLink.equals(((NativeUtility.Object) other).nativeLink);
			else
				return super.equals(other);
	    }

	    private final @NativeAccess NativeLink nativeLink;
	    
	    @NativeAccess
		private void assignNativeLink(long ptr) {
	    	nativeLink.assignNativeId(ptr);
	    }
	}

	private static class AssociativeReference extends QueuedCleaner<java.lang.Object> {
		
		private static final List<AssociativeReference> associativeReferences = new ArrayList<>();
		
		private java.lang.Object association;

		AssociativeReference(java.lang.Object reference, java.lang.Object association) {
			super(reference);
			this.association = association;
			if(association!=null) {
				synchronized(associativeReferences) {
					associativeReferences.add(this);
				}
				if(reference instanceof ObjectInterface) {
					QMetaObject.DisposedSignal disposed = getSignalOnDispose((ObjectInterface)reference, true);
					if (disposed != null) {
						if(LibraryUtility.operatingSystem==LibraryUtility.OperatingSystem.Android) {
							WeakReference<AssociativeReference> weakThis = new WeakReference<>(this);
							disposed.connect(()->{
								AssociativeReference _this = weakThis.get();
								if(_this!=null)
									_this.enqueue();
							});
						}else {
							disposed.connect(this::enqueue);
						}
					}
				}
				if(association instanceof ObjectInterface) {
					QMetaObject.DisposedSignal disposed = getSignalOnDispose((ObjectInterface)association, true);
					if (disposed != null) {
						if(LibraryUtility.operatingSystem==LibraryUtility.OperatingSystem.Android) {
							WeakReference<AssociativeReference> weakThis = new WeakReference<>(this);
							disposed.connect(()->{
								AssociativeReference _this = weakThis.get();
								if(_this!=null)
									_this.enqueue();
							});
						}else {
							disposed.connect(this, AssociativeReference::enqueue);
						}
					}
				}
			}
		}

		@Override
		public void clean() {
			if(this.association!=null) {
				this.association = null;
				synchronized(associativeReferences) {
					associativeReferences.remove(this);
				}
			}
		}
		
		@Override
		public boolean enqueue() {
			clean();
			return super.enqueue();
		}
		
		@Override
		public void dismiss() {
			enqueue();
		}

		java.lang.Object association() {
			return association;
		}
		
		static List<AssociativeReference> findAll(java.lang.Object reference) {
			List<AssociativeReference> result = new ArrayList<>();
			synchronized(associativeReferences) {
				for (AssociativeReference ref : associativeReferences) {
					if(ref.get() == reference) {
						result.add(ref);
					}
				}
			}
			return result;
		}
		
		static AssociativeReference findAllByHashCode(int hashCode) {
			synchronized(associativeReferences) {
				for (AssociativeReference ref : associativeReferences) {
					if(System.identityHashCode(ref) == hashCode) {
						return ref;
					}
				}
			}
			return null;
		}
	}

	@NativeAccess
	private static int createAssociation(java.lang.Object o1, java.lang.Object o2) {
		return System.identityHashCode(new AssociativeReference(o1, o2));
	}

	@NativeAccess
	private static boolean deleteAssociation(java.lang.Object o1) {
		boolean result = false;
		for(AssociativeReference matchingReference : AssociativeReference.findAll(o1)) {
			if (matchingReference != null) {
				matchingReference.enqueue();
				result = true;
			}
		}
		return result;
	}
	
	@NativeAccess
	private static java.lang.Object deleteAssociationByHashCode(int hashCode) {
		java.lang.Object result = null;
		AssociativeReference matchingReference = AssociativeReference.findAllByHashCode(hashCode);
		if (matchingReference != null) {
			result = matchingReference.association;
			matchingReference.enqueue();
		}
		return result;
	}
	
	@NativeAccess
	static java.lang.Object findAssociation(java.lang.Object o1) {
		List<AssociativeReference> matchingReferences = AssociativeReference.findAll(o1);
		return matchingReferences.isEmpty() ? null : matchingReferences.get(0).association();
	}

	static class FinalizerReference<Ref> extends QueuedCleaner<Ref> {
		private final AtomicReference<Runnable> runnableRef = new AtomicReference<Runnable>();
	
		FinalizerReference(Ref referent) {
			super(referent);
		}
		
		FinalizerReference(Ref referent, Runnable runnable) {
			super(referent);
			runnableRef.set(runnable);
		}
	
		@Override
		public void clean() {
			Runnable runnable = runnableRef.getAndSet(null);
			if(runnable!=null)
				runnable.run();
		}
		
		void setFinally(Runnable runnable) {
			runnableRef.set(runnable);
		}
		
		@Override
		public boolean enqueue() {
			runnableRef.set(null);
			return super.enqueue();
		}
		
		@Override
		public void dismiss() {
			enqueue();
		}
	}
	
	private static class CleaningReference extends FinalizerReference<java.lang.Object> {
		private static final List<CleaningReference> cleaningReferences = new ArrayList<>();
		
		CleaningReference(java.lang.Object referent, Runnable runnable) {
			super(referent, runnable);
			synchronized (cleaningReferences) {
				cleaningReferences.add(this);
			}
		}
		
		@Override
		public void clean() {
			super.clean();
			synchronized (cleaningReferences) {
				cleaningReferences.remove(this);
			}
		}
		
		@Override
		public boolean enqueue() {
			synchronized (cleaningReferences) {
				cleaningReferences.remove(this);
			}
			return super.enqueue();
		}
	}

	static Cleanable registerCleaner(java.lang.Object object, Runnable action) {
		return new CleaningReference(object, action);
	}

	/**
	 * Keeps keepAlive reachable as long as object is reachable. Used for direct buffers without attachment field
	 * (Android): the buffer keeps a copy of the container whose data it accesses.
	 */
	@NativeAccess
	private static void keepAliveWhileReachable(java.lang.Object object, java.lang.Object keepAlive) {
		registerCleaner(object, new KeepAlive(keepAlive));
	}

	private static final class KeepAlive implements Runnable {
		private java.lang.Object object;

		KeepAlive(java.lang.Object object) {
			this.object = object;
		}

		@Override
		public void run() {
			// the referent is gone: the kept object becomes collectable
			object = null;
		}
	}

	protected static void loadQtJambiLibrary(Class<?> callerClass, String library) {
		LibraryUtility.loadQtJambiLibrary(callerClass, library);
	}
	
	protected static void loadJambiLibrary(Class<?> callerClass, String library) {
		LibraryUtility.loadJambiLibrary(callerClass, library);
	}

	protected static boolean isAvailableQtLibrary(Class<?> callerClass, String library) {
		return LibraryUtility.isAvailableQtLibrary(callerClass, library);
	}

	protected static boolean isAvailableLibrary(String library, String version) {
		return LibraryUtility.isAvailableLibrary(library, version);
	}

	protected static void loadQtLibrary(Class<?> callerClass, String library, LibraryRequirementMode libraryRequirementMode, String...platforms) {
		LibraryUtility.loadQtLibrary(callerClass, library, libraryRequirementMode, platforms);
	}

	protected static void loadUtilityLibrary(String library, String version, LibraryRequirementMode libraryRequirementMode, String...platforms) {
		LibraryUtility.loadUtilityLibrary(library, version, libraryRequirementMode, platforms);
	}

	protected static void loadLibrary(String lib) {
		LibraryUtility.loadLibrary(lib);
	}
	
	protected static void useAsGadget(Class<?> clazz) {
		MetaObjectUtility.useAsGadget(clazz);
    }
    
	protected static void usePackageContentAsGadgets(String _package) {
    	MetaObjectUtility.usePackageContentAsGadgets(_package);
    }
	
	protected static File jambiDeploymentDir() {
		return LibraryUtility.jambiDeploymentDir();
	}

	protected static int majorVersion() {
		return QtJambi_LibraryUtilities.qtMajorVersion;
	}
	
	protected static int minorVersion() {
		return QtJambi_LibraryUtilities.qtMinorVersion;
	}
	
	protected static int qtjambiPatchVersion() {
		return QtJambi_LibraryUtilities.qtJambiPatch;
	}

	static boolean isSplitOwnership(Object object) {
		return isSplitOwnership(nativeId(object));
	}
	
	static boolean isCppOwnership(Object object) {
		return isCppOwnership(nativeId(object));
	}
	
	static boolean isJavaOwnership(Object object) {
		return isJavaOwnership(nativeId(object));
	}
	
	static boolean isSplitOwnership(ObjectInterface object) {
		return isSplitOwnership(nativeId(object));
	}
	
	static boolean isCppOwnership(ObjectInterface object) {
		return isCppOwnership(nativeId(object));
	}
	
	static boolean isJavaOwnership(ObjectInterface object) {
		return isJavaOwnership(nativeId(object));
	}
	
	static void setCppOwnership(ObjectInterface object) {
		setCppOwnership(nativeId(object));
	}
	
	static void setCppOwnership(Object object) {
		setCppOwnership(nativeId(object));
	}
	
	static void setJavaOwnership(ObjectInterface object) {
		setJavaOwnership(nativeId(object));
	}
	
	static void setJavaOwnership(Object object) {
		setJavaOwnership(nativeId(object));
	}
	
	static void setDefaultOwnership(ObjectInterface object) {
		setDefaultOwnership(nativeId(object));
	}
	
	static void setDefaultOwnership(Object object) {
		setDefaultOwnership(nativeId(object));
	}
	
	static void invalidateObject(ObjectInterface object) {
		invalidateObject(nativeId(object));
	}
	
	static void invalidateObject(Object object) {
		invalidateObject(nativeId(object));
	}
	
	static boolean hasOwnerFunction(Object object) {
		return hasOwnerFunction(nativeId(object));
	}
	
	static boolean hasOwnerFunction(ObjectInterface object) {
		return hasOwnerFunction(nativeId(object));
	}
	
	static QObject owner(Object object) {
		return owner(nativeId(object));
	}
	
	static QObject owner(ObjectInterface object) {
		return owner(nativeId(object));
	}
	
	static long nativeId(ObjectInterface object) {
		NativeLink nativeLink = NativeUtility.findInterfaceLink(object, true);
		if (nativeLink != null) {
			return nativeLink.nativeId();
		}
		return 0;
	}
	
	static long nativeId(Object obj) {
		if (obj != null)
			return obj.nativeLink.nativeId();
		return 0;
	}

	static long checkedNativeId(Object object) {
		if(object==null)
			return 0;
		try {
			long nid = nativeId(object);
			if (nid == 0) {
				QNoNativeResourcesException e = new QNoNativeResourcesException(
						"Function call on incomplete object of type: " + AccessUtility.instance.getClass(object).getName());
				StackTraceElement[] st = e.getStackTrace();
				st = Arrays.copyOfRange(st, 1, st.length);
				e.setStackTrace(st);
				throw e;
			}
			return nid;
		} catch (NullPointerException e) {
			StackTraceElement[] st = e.getStackTrace();
			st = Arrays.copyOfRange(st, 1, st.length);
			e.setStackTrace(st);
			throw e;
		}
	}

	static long checkedNativeId(ObjectInterface object) {
		if(object==null)
			return 0;
		long nid = nativeId(object);
		if (nid == 0) {
			QNoNativeResourcesException e = new QNoNativeResourcesException(
					"Function call on incomplete object of type: " + AccessUtility.instance.getClass(object).getName());
			StackTraceElement[] st = e.getStackTrace();
			st = Arrays.copyOfRange(st, 1, st.length);
			e.setStackTrace(st);
			throw e;
		}
		return nid;
	}
	
	private native static java.nio.ByteBuffer mutableByteArrayData(long nid);
	
	private native static java.nio.CharBuffer mutableStringData(long nid);
	
	private native static java.nio.ByteBuffer mutableDataB(Object iter, long nid);
	
	private native static java.nio.ShortBuffer mutableDataS(Object iter, long nid);
	
	private native static java.nio.IntBuffer mutableDataI(Object iter, long nid);
	
	private native static java.nio.LongBuffer mutableDataJ(Object iter, long nid);
	
	private native static java.nio.CharBuffer mutableDataC(Object iter, long nid);
	
	private native static java.nio.FloatBuffer mutableDataF(Object iter, long nid);
	
	private native static java.nio.DoubleBuffer mutableDataD(Object iter, long nid);
	
	private native static void truncateBuffer(long nid, java.nio.Buffer buffer);
	
	static void truncateBuffer(ObjectInterface owner, java.nio.Buffer buffer){
		truncateBuffer(checkedNativeId(owner), buffer);
	}
	
	static void truncateBuffer(Object owner, java.nio.Buffer buffer){
		truncateBuffer(checkedNativeId(owner), buffer);
	}
	
	static java.nio.ByteBuffer mutableData(io.qt.core.QByteArray byteArray){
		return mutableByteArrayData(checkedNativeId(byteArray));
	}
	
	static java.nio.CharBuffer mutableData(io.qt.core.QString string){
		return mutableStringData(checkedNativeId(string));
	}
	
	static <C extends Object & Iterable<Character>> java.nio.CharBuffer mutableDataC(C list){
		return mutableDataC(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Byte>> java.nio.ByteBuffer mutableDataB(C list){
		return mutableDataB(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Short>> java.nio.ShortBuffer mutableDataS(C list){
		return mutableDataS(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Integer>> java.nio.IntBuffer mutableDataI(C list){
		return mutableDataI(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Long>> java.nio.LongBuffer mutableDataJ(C list){
		return mutableDataJ(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Float>> java.nio.FloatBuffer mutableDataF(C list){
		return mutableDataF(list, checkedNativeId(list));
	}
    
	static <C extends Object & Iterable<Double>> java.nio.DoubleBuffer mutableDataD(C list){
		return mutableDataD(list, checkedNativeId(list));
	}

	static void registerDependentObject(ObjectInterface dependentObject, ObjectInterface owner) {
		registerDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void registerDependentObject(Object dependentObject, ObjectInterface owner) {
		registerDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void registerDependentObject(ObjectInterface dependentObject, Object owner) {
		registerDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void registerDependentObject(Object dependentObject, Object owner) {
		registerDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void unregisterDependentObject(ObjectInterface dependentObject, ObjectInterface owner) {
		unregisterDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void unregisterDependentObject(Object dependentObject, ObjectInterface owner) {
		unregisterDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void unregisterDependentObject(ObjectInterface dependentObject, Object owner) {
		unregisterDependentObject(nativeId(dependentObject), nativeId(owner));
	}

	static void unregisterDependentObject(Object dependentObject, Object owner) {
		unregisterDependentObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void registerConDestroyedObject(ObjectInterface dependentObject, ObjectInterface owner) {
		registerConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void unregisterConDestroyedObject(ObjectInterface dependentObject, ObjectInterface owner) {
		unregisterConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void registerConDestroyedObject(ObjectInterface dependentObject, Object owner) {
		registerConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void unregisterConDestroyedObject(ObjectInterface dependentObject, Object owner) {
		unregisterConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void registerConDestroyedObject(Object dependentObject, ObjectInterface owner) {
		registerConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void unregisterConDestroyedObject(Object dependentObject, ObjectInterface owner) {
		unregisterConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void registerConDestroyedObject(Object dependentObject, Object owner) {
		registerConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	static void unregisterConDestroyedObject(Object dependentObject, Object owner) {
		unregisterConDestroyedObject(nativeId(dependentObject), nativeId(owner));
	}
	
	private static native void setCppOwnership(long native__id);

	private static native void setDefaultOwnership(long native__id);

	private static native void setJavaOwnership(long native__id);
	
	private static native boolean isCppOwnership(long native__id);

	private static native boolean isSplitOwnership(long native__id);

	static native boolean isJavaOwnership(long native__id);

	private static native void invalidateObject(long native__id);
	
	private static native QObject owner(long native__id);

	private static native boolean hasOwnerFunction(long native__id);

	private native static void registerDependentObject(long dependentObject, long owner);

	private native static void unregisterDependentObject(long dependentObject, long owner);
	
	private native static void registerConDestroyedObject(long dependentObject, long owner);

	private native static void unregisterConDestroyedObject(long dependentObject, long owner);
	
	private native static Map<Class<? extends ObjectInterface>, Function<ObjectInterface,io.qt.MemberAccess<?>>> getClassInterfaceInfos(Class<?> cls);
}
