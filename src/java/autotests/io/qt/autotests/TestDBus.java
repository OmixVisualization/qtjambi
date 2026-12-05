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

import java.util.List;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.QList;
import io.qt.core.QMetaObject;
import io.qt.core.QScope;
import io.qt.dbus.QDBusConnection;
import io.qt.dbus.QDBusInterface;
import io.qt.dbus.QDBusMessage;
import io.qt.dbus.QDBusPendingCall;
import io.qt.dbus.QDBusPendingReply;
import io.qt.dbus.QDBusReply;

public class TestDBus extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		assumeNotAndroid("QtDBus");
		// the application has to exist before the session bus is requested (see QtDBusPong)
		ApplicationInitializer.testInitialize();
    	Assumptions.assumeTrue(QDBusConnection.sessionBus().isConnected(), "QDBus session bus is not connected.");
	}
	
	private static class DBusInterfaceSubclass1 extends QDBusInterface{
		public DBusInterfaceSubclass1() {
			super("org.freedesktop.DBus", "/org/freedesktop/DBus",
						"org.freedesktop.DBus", QDBusConnection.sessionBus());
		}
	}
	
	private static class DBusInterfaceSubclass2 extends QDBusInterface{
		@SuppressWarnings("unused")
		public final Signal0 testSignal = new Signal0();
		public DBusInterfaceSubclass2() {
			super("org.freedesktop.DBus", "/org/freedesktop/DBus",
						"org.freedesktop.DBus", QDBusConnection.sessionBus());
		}
	}
	
	@Test
    public void testSubclassing() {
		Assertions.assertEquals(QDBusInterface.staticMetaObject, QMetaObject.forType(QDBusInterface.class));
		Assertions.assertEquals(QDBusInterface.staticMetaObject, QMetaObject.forType(DBusInterfaceSubclass1.class));
		DBusInterfaceSubclass1 sc = new DBusInterfaceSubclass1();
		try {
			Assertions.assertThrows(UnsupportedOperationException.class, () -> QMetaObject.forType(DBusInterfaceSubclass2.class));
			Assertions.assertThrows(UnsupportedOperationException.class, () -> new DBusInterfaceSubclass2());
		}finally {
			sc.dispose();
		}
	}
	
    @Test
    public void test_call_QDBusPendingReply() {
    	try(QScope scope = new QScope()){
		    QDBusInterface dbus_iface = scope.capture(new QDBusInterface("org.freedesktop.DBus", "/org/freedesktop/DBus",
		                              						"org.freedesktop.DBus", QDBusConnection.sessionBus()));
		    QDBusMessage msg = scope.capture(dbus_iface.call("ListNames"));
            Assertions.assertNotNull(msg);
            Assertions.assertFalse(msg.arguments().isEmpty());
		    Assertions.assertTrue(msg.errorMessage().isEmpty(), msg.errorMessage());
		    QDBusPendingReply<List<String>> preply = scope.capture(QDBusPendingReply.newStringListInstance(msg));
		    Assertions.assertFalse(preply.isError(), preply.error().message());
            Assertions.assertInstanceOf(QList.class, preply.value());
    	}
    }
    
    @Test
    public void test_asyncCall_QDBusPendingReply() {
    	try(QScope scope = new QScope()){
		    QDBusInterface dbus_iface = scope.capture(new QDBusInterface("org.freedesktop.DBus", "/org/freedesktop/DBus",
		                              						"org.freedesktop.DBus", QDBusConnection.sessionBus()));
		    QDBusPendingCall msg = scope.capture(dbus_iface.asyncCall("ListNames"));
            Assertions.assertNotNull(msg);
			QDBusPendingReply<List<String>> preply = scope.capture(QDBusPendingReply.newStringListInstance(msg));
		    Assertions.assertFalse(preply.isError(), preply.error().message());
            Assertions.assertInstanceOf(QList.class, preply.value());
    	}
    }
    
    
    @Test
    public void test_QDBusReply() {
    	try(QScope scope = new QScope()){
			QDBusReply<List<String>> reply = scope.capture(QDBusConnection.sessionBus().connectionInterface().registeredServiceNames());
			Assertions.assertNotNull(reply);
		    Assertions.assertFalse(reply.error().isValid(), reply.error().message());
		    Assertions.assertInstanceOf(QList.class, reply.value());
    	}
    }
}
