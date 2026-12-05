/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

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
import io.qt.internal.TestUtility;
import io.qt.multimedia.widgets.QVideoWidget;
import io.qt.widgets.QWidget;

public class TestDesignerMultimediaWidgets extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
		ApplicationInitializer.testInitializeWithWidgets();
	}
	
    @Test
    public void testMultimediaWidget() {
    	String errorString = null;
    	QWidget widget;
    	{
			QFormBuilder loader = new QFormBuilder();
			for(String path : QCoreApplication.libraryPaths()) {
				loader.addPluginPath(path);
				loader.addPluginPath(path+"/designer");
			}
	    	QIODevice device = new QFile(":io/qt/autotests/ui/multimediatest.ui");
	    	device.open(QIODevice.OpenModeFlag.ReadOnly);
	    	widget = loader.load(device);
	    	errorString = loader.errorString();
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	Assertions.assertInstanceOf(QVideoWidget.class, widget, errorString);
    	Assertions.assertEquals(QVideoWidget.staticMetaObject, widget.metaObject());
    }
    
    @Test
    public void testMultimediaWidgets() {
    	String lib = "designer/multimediawidgets";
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
    		Assertions.assertEquals(1, customWidgets.size());
    		QDesignerCustomWidgetInterface wdg = customWidgets.get(0);
    		Assertions.assertEquals("QVideoWidget", wdg.name());
    		QWidget widget = wdg.createWidget(null);
        	Assertions.assertInstanceOf(QVideoWidget.class, widget);
    		Assertions.assertEquals(QVideoWidget.staticMetaObject, widget.metaObject());
    	}
    }
}
