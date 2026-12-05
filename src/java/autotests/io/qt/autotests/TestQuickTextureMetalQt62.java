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
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.QEventLoop;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QSize;
import io.qt.core.QTimer;
import io.qt.core.Qt;
import io.qt.gui.QColor;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QPixmap;
import io.qt.gui.QSurface;
import io.qt.quick.QQuickRenderTarget;
import io.qt.quick.QQuickWindow;
import io.qt.quick.QSGNode;
import io.qt.quick.QSGRendererInterface;
import io.qt.quick.QSGTexture;
import io.qt.quick.nativeinterface.QSGMetalTexture;

public class TestQuickTextureMetalQt62 extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		Assumptions.assumeTrue(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS, QOperatingSystemVersion.OSType.IOS), "Mac only");
		Assumptions.assumeTrue(false, "nativeInterface<QSGMetalTexture>() actually never works in Qt.");
		ApplicationInitializer.testInitializeWithGui();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
		io.qt.QtUtilities.loadQtLibrary("OpenGL");
	}
	
	@Test
    public void testMetalTecture() {
		QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.Metal);
		QQuickWindow window = new QQuickWindow();
		Assumptions.assumeTrue(window.surfaceType()==QSurface.SurfaceType.MetalSurface);
		try {
			QEventLoop loop = new QEventLoop();
			QSGTexture[] texture = {null};
			TestQuick.TestItem item = new TestQuick.TestItem() {
				@Override
				protected QSGNode updatePaintNode(QSGNode arg__1, UpdatePaintNodeData arg__2) {
					QPixmap pixmap = new QPixmap(100, 100);
					pixmap.fill(new QColor(Qt.GlobalColor.magenta));
					texture[0] = window.createTextureFromImage(pixmap.toImage());
					return arg__1;
				}
			};
			item.setParentItem(window.contentItem());
			window.contentItem().setEnabled(true);
			window.show();
			window.sceneGraphInitialized.connect(loop::quit);
		    QTimer.singleShot(20000, loop::quit);
		    loop.exec();
		    item.isDisposed();
			Assertions.assertNotNull(texture[0]);
			QSGMetalTexture openglTexture = texture[0].nativeInterface(QSGMetalTexture.class);
			Assertions.assertNotNull(openglTexture);
			QQuickRenderTarget target = QQuickRenderTarget.fromMetalTexture(openglTexture.nativeTexture(), new QSize(100, 100));
			Assertions.assertNotNull(target);
		}finally {
		    window.close();
			window.dispose();
		}
	}
}
