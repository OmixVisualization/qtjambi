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

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;

import org.junit.jupiter.api.Test;

import io.qt.autotests.generated.MainWindow;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

@QtApplication(AppType.QApplication)
public class TestUIC extends ApplicationInitializer {
	
    @Test
    public void test() {
    	MainWindow mainWindow = new MainWindow();
    	assertInstanceOf(QMdiArea.class, mainWindow.centralWidget());
    	QMdiArea mdi = (QMdiArea)mainWindow.centralWidget();
    	QList<QMdiSubWindow> subWindowList = mdi.subWindowList();
    	assertEquals(1, subWindowList.size());
    	assertInstanceOf(QGraphicsView.class, subWindowList.get(0).findChild("graphicsView"));
    	assertInstanceOf(QAction.class, mainWindow.findChild("action"));
    	assertEquals("\u00DC\u00DF\u00E9\u0223\u0414\u05D0\u2211", mainWindow.findChild(QAction.class, "action").text());
    }
}
