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

import java.io.IOException;
import java.util.HashMap;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.NonNull;
import io.qt.QNoNativeResourcesException;
import io.qt.QtPrimitiveType;
import io.qt.core.QAbstractListModel;
import io.qt.core.QAbstractTableModel;
import io.qt.core.QLogging;
import io.qt.core.QMetaMethod;
import io.qt.core.QMetaObject;
import io.qt.core.QModelIndex;
import io.qt.core.QObject;
import io.qt.core.QPair;
import io.qt.core.QTimer;
import io.qt.core.QVariant;
import io.qt.core.Qt;
import io.qt.core.Qt.Orientation;
import io.qt.gui.QStandardItemModel;
import io.qt.widgets.QApplication;
import io.qt.widgets.QTableView;

public class TestItemModel extends ApplicationInitializer {
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithWidgets();
    	QLogging.qInstallMessageHandler((t, c, m)->System.out.println(m));
    }
	
    @Test
    public void testHeaderDataCalledWithRoles() throws InterruptedException, IOException {
    	UnitTestInitializer.assumeNoArm32Translation("Showing an item view");
    	Set<Integer> roles = new TreeSet<>();
    	QAbstractTableModel model = new QAbstractTableModel() {
    		boolean running = true;
			@Override
			public int rowCount(QModelIndex parent) {
				return 3;
			}
			
			@Override
			public int columnCount(QModelIndex parent) {
				return 3;
			}
			
			@Override
			public Object data(QModelIndex index, int role) {
			    //qWarning("TableModel::data({%1$s,%2$s},%3$s(%4$s))", index.row(), index.column(), roleNames().get(role).toString(), role);
				return null;
			}

			@Override
			public Object headerData(int section, Orientation orientation, int role) {
				Object result = super.headerData(section, orientation, role);
//				qWarning("TableModel::headerData(%1$s,%2$s,%3$s(%4$s)) = %5$s", section, orientation, roleNames().get(role).toString(), role, result);
				roles.add(role);
				if(running) {
					running = false;
					QMetaObject.invokeMethod(QApplication::quit, Qt.ConnectionType.QueuedConnection);
				}
				return result;
			}
			
			public final Signal3<io.qt.core.@NonNull QModelIndex, java.lang.@QtPrimitiveType@NonNull Integer, java.lang.@QtPrimitiveType@NonNull Integer> publicRowsInserted = new Signal3<>();
			{
				Assertions.assertTrue(QMetaObject.checkConnectArgs(QMetaMethod.fromSignal(publicRowsInserted), QMetaMethod.fromSignal(rowsInserted)), "checkConnectArgs(publicRowsInserted, rowsInserted) = false");
				QMetaObject.Connection conn = QObject.connect(this, QMetaMethod.fromSignal(publicRowsInserted), this, QMetaMethod.fromSignal(rowsInserted), Qt.ConnectionType.DirectConnection);
				Assertions.assertTrue(conn.isConnected(), "publicRowsInserted not connected to rowsInserted");
				Map<QModelIndex,QPair<Integer,Integer>> map = new HashMap<>();
				conn = this.rowsInserted.connect((a,b,c)->map.put(a, new QPair<>(b,c)));
				Assertions.assertTrue(conn.isConnected(), "rowsInserted not connected lambda");
				publicRowsInserted.emit(createIndex(5, 6), 8, 2);
				Assertions.assertEquals(1, map.size(), "publicRowsInserted received");
				QModelIndex idx = map.keySet().iterator().next();
				Assertions.assertEquals(createIndex(5, 6), idx, "publicRowsInserted received parent");
				Assertions.assertEquals(Integer.valueOf(8), map.get(idx).first, "publicRowsInserted received first");
				Assertions.assertEquals(Integer.valueOf(2), map.get(idx).second, "publicRowsInserted received past");
			}
		};
		QTableView view = new QTableView();
		view.setModel(model);
		view.show();
		// The timer is bound to the view: headerData() usually quits first, and a pending context-less timer
		// would quit the event loop of the next test (seen on slow, emulated systems).
		QTimer.singleShot(500, view, QApplication::quit);
		QApplication.exec();
		view.close();
		view.dispose();
		Assertions.assertTrue(roles.size()>1, "headerData called with role: "+roles);
    }
    
    @Test
    public void testSignalDefaultArgs() {
    	QAbstractListModel listModel = new QAbstractListModel() {
			@Override
			public int rowCount(@NonNull QModelIndex parent) {
				return 0;
			}
			
			@Override
			public Object data(@NonNull QModelIndex index, int role) {
				return null;
			}
		};
		listModel.dataChanged.connect((a,b,c)->{});
		listModel.dataChanged.emit(listModel.index(0, 0), listModel.index(0, 0));
    }
    
    @Test
    public void testIndexDangledModel() {
    	class Model extends QStandardItemModel {
			public QModelIndex createIndex() {
				return super.createIndex(0, 0);
			}
    	}
    	Model model = new Model();
    	QModelIndex idx = model.createIndex();
		Assertions.assertEquals(model, idx.model());
		model.dispose();
		try {
			idx.model();
		} catch (QNoNativeResourcesException e) {
			Assertions.assertEquals("Dependent object has been deleted.", e.getMessage());
		}
    }
    
    @Test
    public void testExceptionModel() {
    	UnitTestInitializer.assumeNoArm32Translation("Showing an item view");
    	Map<Thread,Throwable> map = new HashMap<>();
    	Thread.setDefaultUncaughtExceptionHandler(map::put);
    	try {
			QAbstractTableModel model = new QAbstractTableModel() {
				boolean running = true;
				@Override
				public int rowCount(QModelIndex parent) {
					return 3;
				}
				
				@Override
				public int columnCount(QModelIndex parent) {
					return 3;
				}
				
				@Override
				public Object data(QModelIndex index, int role) {
					if(index.column()==2) {
						if(running) {
							running = false;
							QMetaObject.invokeMethod(QApplication::quit, Qt.ConnectionType.QueuedConnection);
						}
						throw new RuntimeException("Table Exception");
					}
					if(role==Qt.ItemDataRole.DisplayRole)
						return String.format("[%1$s,%2$s]", index.row(), index.clone());
					else return QVariant.INVALID;
				}
			};
			QTableView view = new QTableView();
			view.setModel(model);
			view.show();
			// data() quits as soon as the exception is thrown; the long limit only matters on slow (emulated) systems.
			// Bound to the view, so the pending timer is removed with the view and cannot quit a later event loop.
			QTimer.singleShot(30000, view, QApplication::quit);
			QApplication.exec();
			view.close();
			view.dispose();
			Assertions.assertNotNull(map.get(Thread.currentThread()), "Exception is null");
			Assertions.assertInstanceOf(RuntimeException.class, map.get(Thread.currentThread()), "Exception is not RuntimeException");
			Assertions.assertEquals("Table Exception", map.get(Thread.currentThread()).getMessage());
    	}finally {
    		Thread.setDefaultUncaughtExceptionHandler(null);
    	}
    }
}
