package io.qt.autotests;

import java.io.Serializable;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QtObjectInterface;
import io.qt.core.*;
import io.qt.internal.TestUtility;
import io.qt.dbus.*;
import io.qt.autotests.generated.MetaObjectQtMetaCast;

public class TestDBusInterfaces extends ApplicationInitializer {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		assumeNotAndroid("QtDBus");
		ApplicationInitializer.testInitialize();
	}

	static class ContextualObject extends QObject implements QDBusContext{
	}
	
	@Test
	public void test_QObjectSubClass() {
		ContextualObject object = new ContextualObject();
		Assertions.assertFalse(object.isDisposed());
		object.isWidgetType();
		object.calledFromDBus();
		Assertions.assertThrows(IllegalStateException.class, () -> object.connection());
		Assertions.assertTrue(object.inherits("QDBusContext"));
		long ptr = MetaObjectQtMetaCast.do_qt_metacast(object, "QDBusContext");
		Assertions.assertTrue(ptr!=0 && ptr!=-1);
		object.dispose();
		Assertions.assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}
	
	@Test
	public void test_AnonymousImpl() {
		QDBusContext object = new QDBusContext() {};
		Assertions.assertFalse(object.isDisposed());
		object.calledFromDBus();
		object.dispose();
		Assertions.assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}

	@Test
	public void test_MultiInterfaceLambda() {
		QtObjectInterface object = (QRunnable & QDBusContext & Serializable) ()->{};
		Assertions.assertFalse(object.isDisposed());
		((QRunnable)object).run();
		((QDBusContext)object).calledFromDBus();
		object.dispose();
		Assertions.assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}
}
