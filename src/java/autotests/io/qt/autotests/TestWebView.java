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

import static io.qt.QtUtilities.loadQtLibrary;
import static org.junit.jupiter.api.Assumptions.assumeTrue;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.QtEnumerator;
import io.qt.QtUtilities.LibraryRequirementMode;
import io.qt.autotests.generated.General;
import io.qt.core.QCoreApplication;
import io.qt.core.QLibraryInfo;
import io.qt.core.QMetaObject;
import io.qt.core.QObject;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QTimer;
import io.qt.core.QUrl;
import io.qt.core.QVersionNumber;
import io.qt.core.Qt;
import io.qt.gui.QGuiApplication;
import io.qt.qml.QQmlApplicationEngine;
import io.qt.qml.QQmlComponent;
import io.qt.quick.QQuickItem;
import io.qt.quick.QQuickWindow;
import io.qt.webview.QtWebView;
import io.qt.widgets.QApplication;

public class TestWebView extends ApplicationInitializer {
    @BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
        if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS)
    			&& "x86_64".equals(System.getProperty("os.arch").toLowerCase())
    			&& QLibraryInfo.version().compareTo(new QVersionNumber(6,5,4))>=0) {
			Assertions.assertNotEquals("10.16", General.stringSysctlByName("kern.osproductversion"), "env SYSTEM_VERSION_COMPAT=0 required to run WebEngine on macOS x86_64");
    	}
        Assumptions.assumeFalse(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows) && !QLibraryInfo.build().contains("MSVC"), "QtWebEngine is not available for MinGW");
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_UseSoftwareOpenGL);
    	General.canVulkan();// making sure it initializes
		QtWebView.initialize();
		if(QLibraryInfo.version().compareTo(new QVersionNumber(6,7,0))>=0)
			loadQtLibrary("WebViewQuick", LibraryRequirementMode.Mandatory);
		// a hanging initialization ends the process; generous, since a debug build or a busy machine (parallel test
		// JVMs) needs many seconds. Killed hard: std::terminate() could hang in the cleanup of a debug process.
		Thread timeoutThread = new Thread(()->{
			try {
				synchronized(TestWebView.class) {
					TestWebView.class.wait(60000);
				}
				System.err.println("TestWebView does not initialize. Forced termination...");
				System.err.flush();
				General.c_kill();
			} catch (InterruptedException e) {
			}
		});
		timeoutThread.setDaemon(true);
		timeoutThread.start();
        ApplicationInitializer.testInitializeWithGui();
        timeoutThread.interrupt();
        assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
    }

    @Test
    public void test() {
    	QQmlApplicationEngine engine = new QQmlApplicationEngine();
		QQmlComponent component = new QQmlComponent(engine);
	    component.setData(
	                  "import QtQuick 2.5;"
	                + "import QtQuick.Controls 2.0;"
	                + "import QtQuick.Layouts 1.1;"
	                + "import QtWebView 1.1;"
	                + "ApplicationWindow {"
	                + "visible: true;"
	                + "WebView {"
	                + "anchors.fill: parent;"
	                + "url: \"http://www.qtjambi.io\";"
	                + "}"
	                + "}",
	                new QUrl());
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QQuickWindow window = component.create(QQuickWindow.class);
	    Assertions.assertNotNull(window);
	    try {
		    QQuickItem rootItem = window.contentItem();
		    QQuickItem applicationWindow = rootItem.findChild(QQuickItem.class, "ApplicationWindow");
		    QQuickItem webview = applicationWindow.childItems().first();
		    Assertions.assertNotNull(webview);
		    QMetaObject.AbstractPrivateSignal1<QObject> signal = QMetaObject.findSignal(webview, "loadingChanged", QObject.class);
		    Assertions.assertNotNull(signal);
		    Object[] status = {null, null};
		    signal.connect(request -> {
		    	status[0] = request.property("errorString");
		    	status[1] = request.property("status");
			    QTimer.singleShot(3000, QApplication::exit);
//	    		QApplication.exit();
		    });
		    QTimer.singleShot(30000, QApplication::exit);
		    QApplication.exec();
		    Assertions.assertInstanceOf(String.class, status[0], status[0]==null ? "no website loaded" : status[0].getClass().getName());
		    Assertions.assertInstanceOf(QtEnumerator.class, status[1], status[1]==null ? "null" : status[1].getClass().getName());
	    }finally {
	    	window.dispose();
	    	engine.dispose();
	    }
    }
}
