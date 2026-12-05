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

import java.io.File;
import java.io.IOException;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.Test;

import io.qt.autotests.generated.General;
import io.qt.core.QFileInfo;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QStandardPaths;
import io.qt.core.internal.QFactoryLoader;
import io.qt.sql.QSqlDatabase;
import io.qt.sql.QSqlDriver;
import io.qt.sql.QSqlDriverPlugin;
import io.qt.sql.QSqlError;
import io.qt.sql.QSqlQuery;

public class TestSql extends ApplicationInitializer {
	
    @Test
    public void testDefaultConnection() {
    	String defaultConnection = QSqlDatabase.defaultConnection();
    	Assertions.assertEquals("qt_sql_default_connection", defaultConnection);
    }
	
    @Test
    public void testSqlDriverPlugin() {
		QFactoryLoader loader = new QFactoryLoader(QSqlDriverPlugin.class, "/sqldrivers");
		System.out.println(loader.keyMap());
		QSqlDriver plugin = loader.loadPlugin(QSqlDriverPlugin::create, "QSQLITE");
		Assertions.assertNotNull(plugin, "unable to load plugin QSQLITE.");
		Assertions.assertEquals("QSQLiteDriver", plugin.metaObject().className());
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(plugin), "not java ownership");
		plugin.dispose();
	}
    
    @Test
    public void testSqlDriverPlugin_Jdbc() {
		QFactoryLoader loader = new QFactoryLoader(QSqlDriverPlugin.class, "/sqldrivers");
		System.out.println(loader.keyMap());
		QSqlDriver plugin = loader.loadPlugin(QSqlDriverPlugin::create, "QJDBC");
		Assertions.assertNotNull(plugin, "unable to load plugin QJDBC.");
		Assertions.assertEquals("io::qt::sql::jdbc::QJdbcSqlDriver", plugin.metaObject().className());
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(plugin), "not java ownership");
		plugin.dispose();
	}
    
    @Test
    public void testJdbc() throws IOException {
    	Assumptions.assumeFalse(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android), "sqlite-jdbc has no native library for Android");
    	QSqlDatabase db = QSqlDatabase.addDatabase("QJDBC");
    	QFileInfo file = new QFileInfo(QStandardPaths.writableLocation(QStandardPaths.StandardLocation.TempLocation)+"/test.sqlite");
    	if(file.exists())
    		new File(file.absoluteFilePath()).delete();
    	try {
	    	Assertions.assertFalse(file.exists());
	    	db.setDatabaseName("jdbc:sqlite:"+file.absoluteFilePath());
	    	boolean isOpen = db.open();
	    	QSqlError lastError = db.lastError();
	    	Assertions.assertTrue(isOpen, lastError.driverText() + " " + lastError.databaseText());
	    	try {
		    	Assertions.assertTrue(file.exists());
		    	QSqlQuery query = new QSqlQuery(db);
		    	query.prepare("CREATE TABLE qtjambitest (\n"
		                + "	id integer PRIMARY KEY,\n"
		                + "	test text NOT NULL\n"
		                + ");");
		    	boolean sucs = query.exec();
		    	Assertions.assertTrue(sucs, query.lastError().toString());
	    	}finally {
	    		db.close();
	    	}
    	}finally {
//    		System.out.println(QDir.toNativeSeparators(file.absoluteFilePath()));
    		new File(file.absoluteFilePath()).delete();
    	}
    }
}
