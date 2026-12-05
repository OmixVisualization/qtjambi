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

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QTimer;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QIcon;
import io.qt.gui.rhi.QRhi;
import io.qt.gui.rhi.QRhiNullInitParams;

public class TestInitializationGuiRhiQt66 extends UnitTestInitializer {
    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.gui.rhi"));
    	QGuiApplication.initialize(new String[0]);
    	QGuiApplication.setWindowIcon(new QIcon(":io/qt/autotests/icon.png"));
    	{
	    	QRhiNullInitParams params = new QRhiNullInitParams();
	    	QRhi.probe(QRhi.Implementation.Null, params);
	    	QTimer.singleShot(500, QGuiApplication.instance(), QGuiApplication::quit);
	    	QGuiApplication.exec();
    	}
    	QGuiApplication.shutdown();
    }
}
