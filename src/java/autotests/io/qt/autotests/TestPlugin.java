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

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import io.qt.*;
import io.qt.autotests.generated.General;
import io.qt.core.*;
import io.qt.core.QOperatingSystemVersion.OSType;
import io.qt.core.internal.*;
import io.qt.gui.*;
import io.qt.widgets.*;

@QtApplication(AppType.QApplication)
public class TestPlugin extends ApplicationInitializer {
	
	public interface GraphicsPluginFactory extends io.qt.QtObjectInterface{
		public QGraphicsObject create(QGraphicsItem parent);
	}
	
	@QtPluginMetaData(json="{\"Keys\": [ \"InterfacePlugin\" ] }")
	static class GraphicsPlugin extends QObject implements GraphicsPluginFactory{
		@Override
		public QGraphicsObject create(QGraphicsItem parent) {
			return new QGraphicsWidget(parent);
		}
	}
	
	@Test
    public void testGenericPlugin() {
		Assumptions.assumeFalse(QOperatingSystemVersion.current().isAnyOfType(OSType.Android), "Qt does not provide the generic plugin TuioTouch for Android");
		Assumptions.assumeTrue(QtUtilities.initializePackage("io.qt.network"), "QtNetwork unavailable");
		QFactoryLoader loader = new QFactoryLoader(QGenericPlugin.class, "/generic");
		QObject plugin = loader.loadPlugin(QGenericPlugin::create, "TuioTouch", "");
		try {
			Assertions.assertNotNull(plugin);
			Assertions.assertEquals("QTuioHandler", plugin.metaObject().className());
		}finally {
	        plugin.dispose();
	        loader.dispose();
		}
	}
    
    @Test
    public void testStylePlugin() {
    	Assumptions.assumeTrue(QOperatingSystemVersion.current().isAnyOfType(OSType.Windows, OSType.MacOS), "windows or macos");
		QFactoryLoader loader = new QFactoryLoader(QStylePlugin.class, "/styles");
		try {
			Assertions.assertFalse(loader.keyMap().isEmpty());
	        Assertions.assertFalse(loader.keyMap().get(0).isEmpty());
			QStyle plugin = loader.loadPlugin(QStylePlugin::create, loader.keyMap().get(0).get(0), loader.keyMap().get(0).get(0));
			//Assert.assertEquals("QTuioHandler", plugin.metaObject().className());
			try{
				Assertions.assertNotNull(plugin);
			}finally {
				plugin.dispose();
			}
		}finally {
			loader.dispose();
		}
	}
    
    @Test
    public void testImageFormatsPlugin() {
		QFactoryLoader loader = new QFactoryLoader(QImageIOPlugin.class, "/imageformats");
		QImageIOHandler plugin = loader.loadPlugin((QMetaObject.Method2<QImageIOPlugin,QIODevice,QImageIOHandler>)QImageIOPlugin::create, "jpeg", null);
		try {
//			System.out.println(loader.keyMap());
			Assertions.assertNotNull(plugin);
			//Assert.assertEquals("QTuioHandler", plugin.metaObject().className());
		}finally {
			plugin.dispose();
			loader.dispose();
		}
	}
	
	//@Test
    public void testIconEnginePlugin() {
		QFactoryLoader loader = new QFactoryLoader(QIconEnginePlugin.class, "/iconengines");
		QIconEngine plugin = loader.loadPlugin((QMetaObject.Method2<QIconEnginePlugin,String,QIconEngine>)QIconEnginePlugin::create, "svg", ":io/qt/autotests/svg-cards.svg");
		try{
//			System.out.println(loader.keyMap());
			Assertions.assertNotNull(plugin);
		}finally {
			plugin.dispose();
			loader.dispose();
		}
	}
	
    @Test
    public void testCustomPlugin() {
		QFactoryLoader.registerFactory(GraphicsPluginFactory.class);
		QPluginLoader.qRegisterStaticPluginFunction(GraphicsPlugin.class);
		QFactoryLoader loader = new QFactoryLoader(GraphicsPluginFactory.class, "/static");
		try {
			Assertions.assertEquals(0, loader.indexOf("InterfacePlugin"));
			QGraphicsItem parent = new QGraphicsWidget();
			QGraphicsObject plugin = loader.loadPlugin(GraphicsPluginFactory::create, "InterfacePlugin", parent);
			try {
				Assertions.assertInstanceOf(QGraphicsWidget.class, plugin, "InterfacePlugin not a QGraphicsWidget: "+(plugin==null ? "null" : plugin.getClass()));
				plugin.dispose();
				plugin = loader.loadPlugin(QGraphicsObject.class, "InterfacePlugin", parent);
				Assertions.assertInstanceOf(QGraphicsWidget.class, plugin);
			}finally {
				plugin.dispose();
				parent.dispose();
			}
		}finally {
			System.out.println("TestPlugin.testCustomPlugin()");
			loader.dispose();
		}
    }
    
    @Test
    public void testLoadPluginLibrary() {
		Assumptions.assumeTrue(QOperatingSystemVersion.current().isAnyOfType(OSType.MacOS), "macos only");
		for(String path : QCoreApplication.libraryPaths()) {
			QFileInfo file = new QFileInfo(path+"/designer/libcustomwidgets.dylib");
			if(file.exists()) {
				assertCodeSignatureValid(file.absoluteFilePath());
				QLibrary library = new QLibrary(file.absoluteFilePath());
				try {
					boolean loaded = library.load();
					Assertions.assertTrue(loaded, library.errorString());
				}finally {
					library.dispose();
				}
			}
		}
	}
    
    /**
     * The deployer creates plugins by patching the prebuilt QtJambiPlugin library and updates the code signature.
     * A broken signature would get the test process killed by the kernel when loading the library,
     * thus, it is verified with codesign beforehand to get a proper failure message.
     * An unsigned slice (e.g. x86_64 of the template library) is accepted.
     */
    private static void assertCodeSignatureValid(String path) {
    	if(!new QFileInfo("/usr/bin/codesign").isExecutable())
    		return;
    	String arch;
    	switch(System.getProperty("os.arch").toLowerCase()) {
    	case "arm64":
    	case "aarch64": arch = "arm64"; break;
    	case "x86_64":
    	case "amd64":
    	case "x64": arch = "x86_64"; break;
    	default: return;
    	}
    	QProcess process = new QProcess();
    	try {
    		process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels);
    		process.start("/usr/bin/codesign", new QStringList("--verify", "--arch", arch, path));
    		Assertions.assertTrue(process.waitForFinished(30000), "codesign did not finish");
    		String output = process.readAll().toString();
    		Assertions.assertTrue(process.exitCode()==0 || output.contains("not signed at all"),
    				"Invalid code signature of " + path + " (" + arch + "): " + output);
    	}finally {
    		process.dispose();
    	}
    }

    @Test
    public void testMacOSUtilsPlugins() {
    	Assumptions.assumeTrue(QOperatingSystemVersion.current().isAnyOfType(OSType.MacOS), "macos only");
    	QFactoryLoader fl = new QFactoryLoader(QGenericPlugin.class);
    	try {
	    	QObject macOSUtils = fl.loadPlugin(QGenericPlugin::create, "NSWindowUtils", "");
			Assertions.assertNotNull(macOSUtils);
			try {
				Assertions.assertTrue(General.internalAccess.isJavaOwnership(macOSUtils));
		    	QMetaMethod isOnActiveSpace = macOSUtils.metaObject().method("isOnActiveSpace", QWindow.class);
				Assertions.assertTrue(isOnActiveSpace.isValid());
				QWindow window = new QWindow();
				window.show();
				Object[] result = {null};
				QTimer.singleShot(100, ()->{
					try {
						result[0] = isOnActiveSpace.invoke(macOSUtils, window);
					}catch(Throwable t) {
						result[0] = t;
					}finally {
						QApplication.quit();
					}
				});
				QApplication.exec();
				window.dispose();
				Assertions.assertEquals(Boolean.TRUE, result[0], "Window is not on current space");
			}finally {
				macOSUtils.dispose();
			}
		}finally {
			fl.dispose();
		}
    }
}
