/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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

import static io.qt.QtUtilities.loadUtilityLibrary;

import java.util.*;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.QtUtilities.LibraryRequirementMode;
import io.qt.autotests.generated.*;
import io.qt.core.*;
import io.qt.location.*;
import io.qt.location.QGeoServiceProviderFactory.*;
import io.qt.positioning.*;

public class TestLocation extends ApplicationInitializer {
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QtUtilities.initializePackage(io.qt.location.QPlace.class);
		try{
            loadUtilityLibrary("plugins_geoservices_qtgeoservices_itemsoverlay", LibraryRequirementMode.Mandatory, "android");
        }catch(Throwable t){t.printStackTrace();}
		try{
            loadUtilityLibrary("plugins_geoservices_qtgeoservices_osm", LibraryRequirementMode.Mandatory, "android");
        }catch(Throwable t){t.printStackTrace();}
    	ApplicationInitializer.testInitializeWithWidgets();
	}
	
	@SuppressWarnings("deprecation")
	@org.junit.jupiter.api.Test
    public void testLibraries()
    {
		int found = 0;
		String errorString = "";
		QPluginLoader pluginLoader = null;
		String libDir = "geoservices";
		if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android))
			libDir = "plugins/geoservices";
		pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_itemsoverlay");
		if(!pluginLoader.isLoaded() && !pluginLoader.load()) {
			pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_itemsoverlayd");
    	}
		if(!pluginLoader.isLoaded() && !pluginLoader.load()) {
			pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_itemsoverlay_debug");
    	}
		if(pluginLoader.isLoaded() || pluginLoader.load()){
			QObject servicePlugin = pluginLoader.instance();
			Assertions.assertNotNull(servicePlugin);
			Assertions.assertTrue(servicePlugin.inherits(QGeoServiceProviderFactory.class));
			QGeoServiceProviderFactory factory = servicePlugin.qt_metacast(QGeoServiceProviderFactory.class);

			Result<QGeoRoutingManagerEngine> createRoutingManagerEngine = factory.createRoutingManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createRoutingManagerEngine);
			Assertions.assertNull(createRoutingManagerEngine.engine());
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createRoutingManagerEngine.error());
			Assertions.assertNull(createRoutingManagerEngine.errorString());
			
			Result<QPlaceManagerEngine> createPlaceManagerEngine = factory.createPlaceManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createPlaceManagerEngine);
			Assertions.assertNull(createPlaceManagerEngine.engine());
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createPlaceManagerEngine.error());
			Assertions.assertNull(createPlaceManagerEngine.errorString());
			
			Result<QGeoCodingManagerEngine> createGeocodingManagerEngine = factory.createGeocodingManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createGeocodingManagerEngine);
			Assertions.assertNull(createGeocodingManagerEngine.engine());
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createGeocodingManagerEngine.error());
			Assertions.assertNull(createGeocodingManagerEngine.errorString());

			QGeoServiceProviderFactory factory2 = servicePlugin.qt_metacast(QGeoServiceProviderFactory.class);
			
			Assertions.assertSame(factory2,factory);

			factory.dispose();
			servicePlugin.objectName(); // must not be deleted
			Assertions.assertFalse(servicePlugin.isDisposed());

			QGeoServiceProviderFactory factory3 = servicePlugin.qt_metacast(QGeoServiceProviderFactory.class);
			Assertions.assertNotSame(factory3,factory);
			Assertions.assertNotSame(factory3,factory2);
			++found;
		}else {
			errorString += pluginLoader.errorString()+" (geoservices/qtgeoservices_itemsoverlay) ";
		}

		
		pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_osm");
		if(!pluginLoader.isLoaded() && !pluginLoader.load()) {
    		pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_osmd");
    	}
		if(!pluginLoader.isLoaded() && !pluginLoader.load()) {
    		pluginLoader = new QPluginLoader(libDir+"/qtgeoservices_osm_debug");
    	}
		if(pluginLoader.isLoaded() || pluginLoader.load()){
			QObject servicePlugin = pluginLoader.instance();
			Assertions.assertNotNull(servicePlugin);
			Assertions.assertTrue(servicePlugin.inherits(QGeoServiceProviderFactory.class));
			QGeoServiceProviderFactory factory = servicePlugin.qt_metacast(QGeoServiceProviderFactory.class);

			Result<QGeoRoutingManagerEngine> createRoutingManagerEngine = factory.createRoutingManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createRoutingManagerEngine);
			Assertions.assertNotNull(createRoutingManagerEngine.engine());
			Assertions.assertNull(createRoutingManagerEngine.engine().parent());
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(createRoutingManagerEngine.engine()));
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createRoutingManagerEngine.error());
			Assertions.assertNull(createRoutingManagerEngine.errorString());
			Assertions.assertEquals("", createRoutingManagerEngine.engine().managerName());
			Assertions.assertEquals("QGeoRoutingManagerEngineOsm", createRoutingManagerEngine.engine().metaObject().className());
			
			Result<QPlaceManagerEngine> createPlaceManagerEngine = factory.createPlaceManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createPlaceManagerEngine);
			Assertions.assertNotNull(createPlaceManagerEngine.engine());
			Assertions.assertNull(createPlaceManagerEngine.engine().parent());
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(createPlaceManagerEngine.engine()));
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createPlaceManagerEngine.error());
			Assertions.assertNull(createPlaceManagerEngine.errorString());
			Assertions.assertEquals("", createPlaceManagerEngine.engine().managerName());
			Assertions.assertEquals("QPlaceManagerEngineOsm", createPlaceManagerEngine.engine().metaObject().className());
			
			Result<QGeoCodingManagerEngine> createGeocodingManagerEngine = factory.createGeocodingManagerEngine(Collections.emptyMap());
			Assertions.assertNotNull(createGeocodingManagerEngine);
			Assertions.assertNotNull(createGeocodingManagerEngine.engine());
			Assertions.assertNull(createGeocodingManagerEngine.engine().parent());
			Assertions.assertTrue(General.internalAccess.isJavaOwnership(createGeocodingManagerEngine.engine()));
			Assertions.assertEquals(QGeoServiceProvider.Error.NoError, createGeocodingManagerEngine.error());
			Assertions.assertNull(createGeocodingManagerEngine.errorString());
			Assertions.assertEquals("", createGeocodingManagerEngine.engine().managerName());
			Assertions.assertEquals("QGeoCodingManagerEngineOsm", createGeocodingManagerEngine.engine().metaObject().className());
			servicePlugin.isDisposed();
			++found;
		}else {
			errorString += pluginLoader.errorString()+" (geoservices/qtgeoservices_osm) ";
		}

		{
			Assertions.assertTrue(found>0, errorString);
    	}
    }
	
	@org.junit.jupiter.api.Test
    public void testLocation() {
		System.out.println(QGeoServiceProvider.availableServiceProviders());
		for(String mng : QGeoServiceProvider.availableServiceProviders()) {
			QGeoServiceProvider provider = new QGeoServiceProvider(mng);
			QPlaceManager manager = provider.placeManager();
			if(manager!=null) {
				QPlaceSearchRequest searchRequest = new QPlaceSearchRequest();
				searchRequest.setSearchTerm("hospital");
				searchRequest.setSearchArea(new QGeoCircle(new QGeoCoordinate(12.34, 56.78)));
				QPlaceSearchReply searchReply = manager.search(searchRequest);
				searchReply.finished.connect(() -> {
				    switch(searchReply.error()) {
				    case NoError:
				        for (QPlaceSearchResult result : searchReply.results()) {
				            if (result.type() == QPlaceSearchResult.SearchResultType.PlaceResult) {
				                QPlaceResult placeResult = new QPlaceResult(result);
				                System.out.println("Name: " + placeResult.place().name());
				                System.out.println("Coordinate " + placeResult.place().location().coordinate().toString());
				                System.out.println("Street: " + placeResult.place().location().address().street());
				                System.out.println("Distance: " + placeResult.distance());
				            }
				        }
				        break;
			        default:
				    	System.out.println(searchReply.error()+": "+searchReply.errorString());
				        break;
				    }
				    QCoreApplication.quit();
				});
				QTimer.singleShot(5000, QCoreApplication::quit);
				QCoreApplication.exec();
				Assertions.assertFalse(searchReply.isDisposed(), "search reply deleted while its provider is alive");
				searchReply.abort();
				searchReply.dispose();
			}else {
				System.out.println("No such manager: "+mng);
			}
			// The provider owns engine, manager and their replies: unused after placeManager() it may be garbage
			// collected during exec() (e.g. on Android), deleting the reply. Disposing it here keeps it alive until then.
			provider.dispose();
		}
	}
}
