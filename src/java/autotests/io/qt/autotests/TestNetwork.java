package io.qt.autotests;

import io.qt.core.*;
import io.qt.network.*;

import java.util.*;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertNotSame;


public class TestNetwork extends ApplicationInitializer {
    
    @org.junit.jupiter.api.Test
    public void test_QHostAddress_Equals()
    {
        QHostAddress address1 = new QHostAddress(QHostAddress.SpecialAddress.LocalHost);
        QHostAddress address2 = new QHostAddress(QHostAddress.SpecialAddress.LocalHost);
        QHostAddress address3 = new QHostAddress(QHostAddress.SpecialAddress.Broadcast);
        QByteArray array = new QByteArray("127.0.0.1");

        assertNotSame(address1, address2);
        assertNotSame(address2, address3);
		assertEquals(address1, address2);
		assertEquals(address2, address1);
		assertEquals(address3, address3);
		assertNotEquals(address1, address3);
		assertNotEquals(address2, array);
    }

    @org.junit.jupiter.api.Test
    public void test_QHostAddress_HashCodeAndEquals()
    {
        Hashtable<QHostAddress, QByteArray> address_hash = new Hashtable<QHostAddress, QByteArray>();

        QHostAddress address1 = new QHostAddress(QHostAddress.SpecialAddress.LocalHost);
        QHostAddress address2 = new QHostAddress(QHostAddress.SpecialAddress.LocalHost);
        QHostAddress address3 = new QHostAddress(QHostAddress.SpecialAddress.Broadcast);

        QByteArray ba_address1 = new QByteArray("127.0.0.1 - 1");
        QByteArray ba_address2 = new QByteArray("127.0.0.1 - 2");
        QByteArray ba_address3 = new QByteArray("255.255.255.255");

        address_hash.put(address1, ba_address1);
        assertFalse(address_hash.containsKey(new QHostAddress(QHostAddress.SpecialAddress.Broadcast)));
        assertTrue(address_hash.containsKey(new QHostAddress(QHostAddress.SpecialAddress.LocalHost)));
        assertSame(address_hash.get(new QHostAddress(QHostAddress.SpecialAddress.LocalHost)), ba_address1);

        address_hash.put(address2, ba_address2); // overwrites the first entry of this type
        address_hash.put(address3, ba_address3);
        assertTrue(address_hash.containsKey(address1));
        assertTrue(address_hash.containsKey(new QHostAddress(QHostAddress.SpecialAddress.Broadcast)));

        QHostAddress lookup_key1 = new QHostAddress(QHostAddress.SpecialAddress.LocalHost);
        QHostAddress lookup_key2 = new QHostAddress(QHostAddress.SpecialAddress.Broadcast);

        QByteArray value = address_hash.get(lookup_key1);
        assertSame(value, ba_address2);

        value = address_hash.get(lookup_key2);
        assertSame(value, ba_address3);
    }
    
    @org.junit.jupiter.api.Test
	public void testConnectToHost() {
    	QAbstractSocket socket = new QAbstractSocket(QAbstractSocket.SocketType.TcpSocket, null);
    	try {
			socket.connectToHost("http://www.google.com", 80);
			assertTrue(socket.isValid());
    	}finally {
    		socket.close();
    	}
	}
}
