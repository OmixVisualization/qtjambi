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

import io.qt.core.QCoreApplication;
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
import io.qt.quick.nativeinterface.QSGD3D12Texture;

public class TestQuickTextureD3DQt66 extends ApplicationInitializer {

	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		Assumptions.assumeTrue(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows), "Windows only");
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
		ApplicationInitializer.testInitializeWithGui();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen() != null, "A screen is required to create a window.");
		io.qt.QtUtilities.loadQtLibrary("OpenGL");
	}

	@Test
	public void testD3DTecture() {
		QQuickWindow.setGraphicsApi(QSGRendererInterface.GraphicsApi.Direct3D12);
		QQuickWindow window = new QQuickWindow();
		Assumptions.assumeTrue(window.surfaceType() == QSurface.SurfaceType.Direct3DSurface);
		try {
			QEventLoop loop = new QEventLoop();
			QSGTexture[] texture = { null };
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
			// without a connection to sceneGraphError, Qt ends the process (qFatal) if the scene graph cannot be
			// initialized, e.g. with a Qt built without Direct3D 12 support (MinGW x64 Qt 6.8)
			String[] sceneGraphError = { null };
			window.sceneGraphError.connect((error, message)->{
				sceneGraphError[0] = message;
				loop.quit();
			});
			window.show();
			window.sceneGraphInitialized.connect(loop::quit);
			QTimer.singleShot(20000, loop::quit);
			loop.exec();
			Assumptions.assumeTrue(sceneGraphError[0]==null, "Direct3D 12 scene graph not available: "+sceneGraphError[0]);
			item.isDisposed();
			Assertions.assertNotNull(texture[0]);
			QSGD3D12Texture openglTexture = texture[0].nativeInterface(QSGD3D12Texture.class);
			Assertions.assertNotNull(openglTexture);
			QQuickRenderTarget target = QQuickRenderTarget.fromD3D12Texture(openglTexture.nativeTexture(), 0, 0,
					new QSize(100, 100));
			Assertions.assertNotNull(target);
		} finally {
			window.close();
			window.dispose();
		}
	}
}
