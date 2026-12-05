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
import org.junit.jupiter.api.Test;

import io.qt.core.QModelIndex;
import io.qt.sql.QSqlRelationalDelegate;
import io.qt.widgets.QApplication;
import io.qt.widgets.QStyleOptionViewItem;
import io.qt.widgets.QStyledItemDelegate;
import io.qt.widgets.QWidget;

/**
 * QSqlRelationalDelegate belongs to qtjambi.sql but its native bindings are located in
 * QtJambiSqlWidgets (part of qtjambi-sql-native) which is extracted and loaded at first use.
 */
public class TestInitializationSqlWidgets extends UnitTestInitializer {
	static {
		NativeLibraryLog.install();
	}

    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.sql"));
    	NativeLibraryLog.assertExtracted("QtJambiSql");
    	NativeLibraryLog.assertNotLoaded("QtJambiSqlWidgets");
    	QApplication.initialize(new String[0]);
    	try {
	    	QWidget parent = new QWidget();
	    	QSqlRelationalDelegate delegate = new QSqlRelationalDelegate(parent);
	    	NativeLibraryLog.assertExtracted("QtJambiSqlWidgets");
	    	Assertions.assertInstanceOf(QStyledItemDelegate.class, delegate);
	    	// native call into QtJambiSqlWidgets: no relational model, an invalid index has no editor
	    	Assertions.assertNull(delegate.createEditor(parent, new QStyleOptionViewItem(), new QModelIndex()));
	    	parent.dispose();
	    	Assertions.assertTrue(delegate.isDisposed());
    	}finally {
    		QApplication.shutdown();
    	}
    }
}
