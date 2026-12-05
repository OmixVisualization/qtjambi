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

import static org.junit.jupiter.api.Assumptions.assumeTrue;

import java.util.*;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.autotests.generated.General;
import io.qt.core.*;
import io.qt.core.QMetaObject.AbstractPrivateSignal1;
import io.qt.gui.*;
import io.qt.qml.*;
import io.qt.webengine.core.*;
import io.qt.webengine.quick.*;
import io.qt.widgets.*;

public class TestWebEngineQuick extends ApplicationInitializer {
	
    @BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	assumeNotAndroid("QtWebEngine");
    	if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS)
    			&& "x86_64".equals(System.getProperty("os.arch").toLowerCase())
    			&& QLibraryInfo.version().compareTo(new QVersionNumber(6,5,4))>=0) {
			Assertions.assertNotEquals("10.16", General.stringSysctlByName("kern.osproductversion"), "env SYSTEM_VERSION_COMPAT=0 required to run WebEngine on macOS x86_64");
    	}
//    	QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.OpenGLRhi);
    	QtUtilities.initializePackage("io.qt.webengine.quick");
        QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
    	boolean found = false;
    	try {
			Class<?> cls = Class.forName("io.qt.webengine.quick.QtWebEngineQuick");
			if (cls != null)
				found = true;
		} catch (ClassNotFoundException e) {
		}
    	assumeTrue(found, "QWebEngineView not available.");
        QtWebEngineQuick.initialize();
        ApplicationInitializer.testInitializeWithGui();
//    	QLogging.qInstallLoggingMessageHandler(QtMsgType.QtWarningMsg);
    	assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
    	assumeTrue(QOpenGLContext.globalShareContext()!=null, "global share context not available.");
    	QWebEngineProfile.defaultProfile().settings().setAttribute(QWebEngineSettings.WebAttribute.PluginsEnabled, true);
        QWebEngineProfile.defaultProfile().settings().setAttribute(QWebEngineSettings.WebAttribute.DnsPrefetchEnabled, true);
        QWebEngineProfile.defaultProfile().setPersistentCookiesPolicy(QWebEngineProfile.PersistentCookiesPolicy.AllowPersistentCookies);
        QtUtilities.initializePackage("io.qt.quick");
        QtUtilities.loadQtLibrary("QuickControls2");
    }
    
    @org.junit.jupiter.api.Test
    public void testWebEngineView() {
    	QQmlApplicationEngine engine = new QQmlApplicationEngine();
    	engine.loadData("import QtQuick;"
    			+ "import QtQuick.Window;"
    			+ "import QtWebEngine;"
    			+ "Window{"
    			+ "visible: true;"
    			+ "WebEngineView{"
    			+ "url: \"chrome://qt/\";" // internal page, no internet access required
    			+ "property bool received: false;"
    			+ "function doRunJavaScript(code,consumer){"
    			+ "received = true;"
    			+ "runJavaScript(code, value => {consumer.accept(value);});"
    			+ "}"
    			+ "}"
    			+ "}");
        QList<QObject> rootObjects = engine.rootObjects();
        Assertions.assertNotNull(rootObjects.get(0));
        dump(rootObjects, 0);
        QObject webEngineView = rootObjects.get(0).children().get(1);
//        webEngineView.metaObject().methods().forEach(m->System.out.println(m.cppMethodSignature()));
        QMetaMethod mtd = webEngineView.metaObject().method("doRunJavaScript", Object.class, Object.class);
        Assertions.assertTrue(mtd!=null && mtd.isValid());
        QMetaMethod javaScriptConsoleMessageMtd = webEngineView.metaObject().method("javaScriptConsoleMessage(JavaScriptConsoleMessageLevel,QString,int,QString)");
        if(javaScriptConsoleMessageMtd==null || !javaScriptConsoleMessageMtd.isValid()) {
        	javaScriptConsoleMessageMtd = webEngineView.metaObject().method("javaScriptConsoleMessage(QQuickWebEngineView::JavaScriptConsoleMessageLevel,QString,int,QString)");
        }
        Assertions.assertTrue(javaScriptConsoleMessageMtd!=null && javaScriptConsoleMessageMtd.isValid(), "javaScriptConsoleMessage method does not exist");
        QMetaObject.AbstractPrivateSignal4<?,?,?,?> javaScriptConsoleMessage = (QMetaObject.AbstractPrivateSignal4<?,?,?,?>)javaScriptConsoleMessageMtd.toSignal(webEngineView);
        Assertions.assertNotNull(javaScriptConsoleMessage, "javaScriptConsoleMessage signal is null");
        javaScriptConsoleMessage.connect((a,b,c,d)->{
        	System.out.println(a+" "+b+" "+c+" "+d);
        });
        QJSValue received[] = {null};
        QObject consumer = new QObject() {
			@QtInvokable
			public void accept(QJSValue value) {
				received[0] = value;
				QApplication.quit();
			}
        };
        QObject settings = (QObject)webEngineView.property("settings");
        QObject userScripts = (QObject)webEngineView.property("userScripts");
        QWebEngineSettings _settings = QtWebEngineQuick.toWebEngineSettings(settings);
        QWebEngineScriptCollection _userScripts = QtWebEngineQuick.toWebEngineScriptCollection(userScripts);
        Assertions.assertNotNull(_settings);
        Assertions.assertNotNull(_userScripts);
        Assertions.assertTrue(General.internalAccess.isSplitOwnership(_settings));
        Assertions.assertTrue(General.internalAccess.isSplitOwnership(_userScripts));
        boolean value = QVariant.toBoolean(settings.property("autoLoadImages"));
        _settings.setAttribute(QWebEngineSettings.WebAttribute.AutoLoadImages, !value);
        Assertions.assertEquals(!value, settings.property("autoLoadImages"));
        settings.setProperty("autoLoadImages", value);
        Assertions.assertEquals(value, _settings.testAttribute(QWebEngineSettings.WebAttribute.AutoLoadImages));
        Assertions.assertEquals(0, _userScripts.count());
        _userScripts.insert(new QWebEngineScript());
        Assertions.assertEquals(1, _userScripts.count());
        userScripts.metaObject().method("insert", QWebEngineScript.class).invoke(userScripts, new QWebEngineScript());
        Assertions.assertEquals(2, _userScripts.count());
        _settings.dispose();
        Assertions.assertFalse(settings.isDisposed());
        settings.property("autoLoadImages");// should not crash
    	QTimer.singleShot(20000, QApplication::quit);
    	QTimer.singleShot(1000, ()->{
            mtd.invoke(webEngineView, "window", consumer);
    	});
    	QApplication.exec();
        Assertions.assertTrue(General.internalAccess.isJavaOwnership(consumer));
        Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(consumer));
    	Assertions.assertEquals(Boolean.TRUE, webEngineView.property("received"));
    	Assertions.assertNotNull(received[0]);
        engine.dispose();
        Assertions.assertFalse(consumer.isDisposed());
        Assertions.assertTrue(webEngineView.isDisposed());
        Assertions.assertTrue(userScripts.isDisposed());
        Assertions.assertTrue(_userScripts.isDisposed());
        Assertions.assertTrue(settings.isDisposed());
    }
	
    @org.junit.jupiter.api.Test
    public void testUnknownType() {
    	Set<String> metaObjects = new TreeSet<>();
//    	QLogging.qInstallLoggingMessageHandler(QtMsgType.QtWarningMsg);
    	QGuiApplication app = QGuiApplication.instance();
    	QObject filter = new QObject(app){
    		@Override
    		public boolean eventFilter(QObject obj, QEvent evt) {
    			String className = obj.metaObject().className();
    			if("QGuiApplication".equals(className)) {
    				if(obj!=app)
    					System.err.println("new instance of QGuiApplication: "+System.identityHashCode(obj));
    			}
    			if(!metaObjects.contains(className)) {
    				metaObjects.add(className);
//		    		System.out.println(className+" -> "+obj.getClass().getName());
    			}
    			return false;
    		}
    	};
    	QGuiApplication.instance().installEventFilter(filter);
        QQmlApplicationEngine engine = new QQmlApplicationEngine();
    	try {
	    	engine.loadData(new QByteArray(
	    			"import QtQuick\n" + 
	    			"import QtQuick.Controls\n" + 
	    			"import QtWebEngine\n" + 
	    			"\n" + 
	    			"ApplicationWindow {\n" + 
	    			"    visible: true\n" + 
	    			"    width: 500\n" + 
	    			"    height: 400\n" + 
	    			"    WebEngineView {\n" + 
	    			"        id: webView\n" + 
	    			"        anchors.fill: parent\n" + 
	    			"        url: \"chrome://qt/\"\n" + // internal page, no internet access required
	    			"    }\n" + 
	    			"}"
	    			));
	        QList<QObject> rootObjects = engine.rootObjects();
	        Assertions.assertFalse(rootObjects.isEmpty());
	        Assertions.assertNotNull(rootObjects.get(0));
	    	QTimer.singleShot(2000, QApplication::quit);
	    	QApplication.exec();
	    	Assertions.assertTrue(metaObjects.contains("QtWebEngineCore::RenderWidgetHostViewQtDelegateItem"));
    	}finally {
    		QGuiApplication.instance().removeEventFilter(filter);
//    		engine.destroyed.connect(o->System.out.println("destroyed: "+o.getClass()));
	    	engine.dispose();
    	}
//    	System.err.hashCode();
    }
	
	@org.junit.jupiter.api.Test
	public void testWebEngineRelaunch() {
		QQmlApplicationEngine engine = new QQmlApplicationEngine();
    	engine.loadData("import QtQuick;"
    			+ "import QtQuick.Window;"
    			+ "import QtWebEngine;"
    			+ "Window{"
    			+ "visible: true;"
    			+ "width: 500;"
    			+ "height: 400;" 
    			+ "WebEngineView{"
    			+ "anchors.fill: parent;"
    			// internal pages, no internet access required
    			+ "onRenderProcessTerminated: (status,exitCode)=>{ url = ''; Qt.callLater(() => { url = 'chrome://accessibility/'; }); };"
    			+ "url: \"chrome://qt/\";"
    			+ "}"
    			+ "}");
    	QList<QObject> rootObjects = engine.rootObjects();
        Assertions.assertNotNull(rootObjects.get(0));
        QObject webEngineView = rootObjects.get(0).children().get(1);
		AbstractPrivateSignal1<QWebEngineLoadingInfo> loadingChanged = QMetaObject.findSignal(webEngineView, "loadingChanged", QWebEngineLoadingInfo.class);
		QWebEngineLoadingInfo[] error = {null};
		loadingChanged.connect(info->{
			switch(info.status()) {
			case LoadFailedStatus:
				if(error[0]==null)
					error[0] = info;
				QApplication.quit();
				break;
			case LoadStartedStatus:
				break;
			case LoadStoppedStatus:
				if(error[0]==null)
					error[0] = info;
				QApplication.quit();
				break;
			case LoadSucceededStatus:
				if(info.url().equals(new QUrl("chrome://qt/"))) {
					// chrome://crash/cfg (Control Flow Guard) only exists on Windows
					String crashUrl = QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows) ? "chrome://crash/cfg" : "chrome://crash";
					QMetaObject.invokeMethod(()->{webEngineView.setProperty("url", crashUrl);}, Qt.ConnectionType.QueuedConnection);
				}else if(info.url().equals(new QUrl("chrome://accessibility/"))) {
					QApplication.quit();
				}
				break;
			default:
				break;
			}
		});
        QApplication.exec();
        if(error[0]!=null)
        	Assertions.fail("URL: "+error[0].url()+", status: "+error[0].status()+", errorCode: "+error[0].errorCode()+", errorDomain: "+error[0].errorDomain()+", errorString: "+error[0].errorString());
        Assertions.assertEquals(new QUrl("chrome://accessibility/"), webEngineView.property("url"));
	}

    private static void dump(QList<QObject> objects, int nestedLevel) {
    	StringBuilder suffix = new StringBuilder();
    	for (int i = 0; i < nestedLevel; i++) {
    		suffix.append("    ");
		}
    	for (QObject obj : objects) {
//    		System.out.println(suffix + "| " + obj.getClass().getName() + ": " + obj);
    		obj.metaObject().methods().forEach(mtd -> {
    			if(mtd.methodType()==QMetaMethod.MethodType.Signal) {
    				mtd.toSignal(obj); // must not crash for nonconstructible metatypes
    			}
    		});
    		dump(obj.children(), nestedLevel+1);
		}
    }
}
