package io.qt.autotests;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.*;
import io.qt.designer.*;
import io.qt.quick.*;
import io.qt.quick.widgets.*;
import io.qt.widgets.*;

public class TestDesignerQuick extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
		QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.OpenGLRhi);
		ApplicationInitializer.testInitializeWithWidgets();
		QQuickWidget.staticMetaObject.hashCode();
	}
    
    @Test
    public void testQuickWidgetForm() {
    	QWidget widget;
    	{
			QFormBuilder loader = new QFormBuilder();
			for(String path : QCoreApplication.libraryPaths()) {
				loader.addPluginPath(path);
				loader.addPluginPath(path+"/designer");
			}
	    	QIODevice device = new QFile(":io/qt/autotests/ui/quicktest.ui");
	    	device.open(QIODevice.OpenModeFlag.ReadOnly);
	    	widget = loader.load(device);
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	Assertions.assertNotNull(widget, "QFormBuilder did not load widget");
    	Assertions.assertEquals(QQuickWidget.staticMetaObject, widget.metaObject());
		if(!(widget instanceof QQuickWidget)) {
			QQuickWidget quickWidget = widget.qt_metacast(QQuickWidget.class);
			Assertions.assertTrue(widget.isDisposed());
			Assertions.assertNotNull(quickWidget);
			Assertions.assertFalse(quickWidget.isDisposed());
		}
    }
    
    @Test
    public void testQuickWidget() {
    	String lib = "designer/qquickwidget";
    	if(QLibraryInfo.isDebugBuild()) {
    		if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows)) {
    			lib += "d";
    		}
    	}
    	if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android))
    		lib = "plugins/"+lib;
    	QPluginLoader pluginLoader = new QPluginLoader(lib);
    	if(!pluginLoader.load())
    		Assertions.fail(pluginLoader.errorString()+" "+lib);
    	else{
    		QObject servicePlugin = pluginLoader.instance();
    		Assertions.assertNotNull(servicePlugin);
    		QDesignerCustomWidgetInterface wdg = servicePlugin.qt_metacast(QDesignerCustomWidgetInterface.class);
    		Assertions.assertNotNull(wdg);
    		Assertions.assertEquals("QQuickWidget", wdg.name());
    		QWidget widget = wdg.createWidget(null);
    		Assertions.assertNotNull(widget, "QDesignerCustomWidgetInterface did not create widget");
    		Assertions.assertEquals(QQuickWidget.staticMetaObject, widget.metaObject());
    		if(!(widget instanceof QQuickWidget)) {
    			QQuickWidget quickWidget = widget.qt_metacast(QQuickWidget.class);
    			Assertions.assertTrue(widget.isDisposed());
    			Assertions.assertNotNull(quickWidget);
    			Assertions.assertFalse(quickWidget.isDisposed());
    			widget = wdg.createWidget(null);
    			Assertions.assertInstanceOf(QQuickWidget.class, widget);
    		}
    	}
    }
}
