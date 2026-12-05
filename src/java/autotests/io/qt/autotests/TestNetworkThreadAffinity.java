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

import static org.junit.jupiter.api.Assertions.assertThrows;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QThreadAffinityException;
import io.qt.QtUtilities;
import io.qt.core.QBuffer;
import io.qt.core.QByteArray;
import io.qt.core.QThread;
import io.qt.core.QUrl;
import io.qt.network.QHttpMultiPart;
import io.qt.network.QNetworkAccessManager;
import io.qt.network.QNetworkRequest;

public class TestNetworkThreadAffinity extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithGui();
    	QtUtilities.setThreadAffinityCheckEnabled(true);
    	QtUtilities.setEventThreadAffinityCheckEnabled(true);
    }
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	QtUtilities.setThreadAffinityCheckEnabled(false);
    	QtUtilities.setEventThreadAffinityCheckEnabled(false);
		ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
	@Test
    public void test() throws Throwable{
		QNetworkAccessManager acc = new QNetworkAccessManager();
		QThread networkThread = new QThread();
		networkThread.start();
		acc.moveToThread(networkThread);
		QNetworkRequest request = new QNetworkRequest(new QUrl("http://www.qtjambi.io"));
		QBuffer buffer = new QBuffer();
		QHttpMultiPart multi = new QHttpMultiPart();
		try{
			assertThrows(QThreadAffinityException.class, () -> acc.get(request));
			assertThrows(QThreadAffinityException.class, () -> acc.head(request));
			assertThrows(QThreadAffinityException.class, () -> acc.sendCustomRequest(request, new QByteArray(), new QByteArray()));
			assertThrows(QThreadAffinityException.class, () -> acc.sendCustomRequest(request, new QByteArray(), buffer));
			assertThrows(QThreadAffinityException.class, () -> acc.sendCustomRequest(request, new QByteArray(), multi));
			assertThrows(QThreadAffinityException.class, () -> acc.post(request, new QByteArray()));
			assertThrows(QThreadAffinityException.class, () -> acc.put(request, new QByteArray()));
			assertThrows(QThreadAffinityException.class, () -> acc.post(request, buffer));
			assertThrows(QThreadAffinityException.class, () -> acc.put(request, buffer));
			assertThrows(QThreadAffinityException.class, () -> acc.post(request, multi));
			assertThrows(QThreadAffinityException.class, () -> acc.put(request, multi));
			assertThrows(QThreadAffinityException.class, () -> acc.cookieJar());
			assertThrows(QThreadAffinityException.class, () -> acc.connectToHost(""));
			assertThrows(QThreadAffinityException.class, () -> acc.connectToHostEncrypted(""));
			assertThrows(QThreadAffinityException.class, () -> acc.deleteResource(request));
			assertThrows(QThreadAffinityException.class, () -> acc.setCache(null));
		}finally {
			acc.disposeLater();
			networkThread.quit();
		}
	}
}
