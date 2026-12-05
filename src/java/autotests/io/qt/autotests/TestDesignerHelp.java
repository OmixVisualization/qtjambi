package io.qt.autotests;

import java.util.List;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.QCoreApplication;
import io.qt.core.QFile;
import io.qt.core.QIODevice;
import io.qt.core.QObject;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QPluginLoader;
import io.qt.core.Qt;
import io.qt.designer.QDesignerCustomWidgetCollectionInterface;
import io.qt.designer.QDesignerCustomWidgetInterface;
import io.qt.designer.QFormBuilder;
import io.qt.help.QHelpSearchQueryWidget;
import io.qt.internal.TestUtility;
import io.qt.widgets.QWidget;

public class TestDesignerHelp extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
		ApplicationInitializer.testInitializeWithWidgets();
	}
	
    @Test
    public void testHelpWidget() {
    	String errorString = null;
    	QWidget widget;
    	{
			QFormBuilder loader = new QFormBuilder();
			for(String path : QCoreApplication.libraryPaths()) {
				loader.addPluginPath(path);
				loader.addPluginPath(path+"/designer");
			}
	    	QIODevice device = new QFile(":io/qt/autotests/ui/helptest.ui");
	    	device.open(QIODevice.OpenModeFlag.ReadOnly);
	    	widget = loader.load(device);
	    	errorString = loader.errorString();
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	Assertions.assertInstanceOf(QHelpSearchQueryWidget.class, widget, errorString);
    	Assertions.assertEquals(QHelpSearchQueryWidget.staticMetaObject, widget.metaObject());
    }
    
    @Test
    public void testHelpWidgets() {
    	String lib = "designer/helpwidgets";
    	if(TestUtility.isDebugBuild()) {
    		if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows)) {
    			lib += "d";
    		}
    	}
    	if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android))
    		lib = "plugins/"+lib;
    	QPluginLoader pluginLoader = new QPluginLoader(lib);
    	if(!pluginLoader.load())
    		Assertions.fail(pluginLoader.errorString()+" "+lib+" in "+QCoreApplication.libraryPaths());
    	else{
    		QObject servicePlugin = pluginLoader.instance();
    		Assertions.assertNotNull(servicePlugin);
    		QDesignerCustomWidgetCollectionInterface collection = servicePlugin.qt_metacast(QDesignerCustomWidgetCollectionInterface.class);
    		Assertions.assertNotNull(collection);
    		List<QDesignerCustomWidgetInterface> customWidgets = collection.customWidgets();
    		Assertions.assertEquals(2, customWidgets.size());
    		QDesignerCustomWidgetInterface wdg = customWidgets.get(0);
    		Assertions.assertEquals("QHelpSearchQueryWidget", wdg.name());
    		QWidget widget = wdg.createWidget(null);
    		Assertions.assertInstanceOf(QHelpSearchQueryWidget.class, widget);
    		Assertions.assertEquals(QHelpSearchQueryWidget.staticMetaObject, widget.metaObject());
    	}
    }
}
