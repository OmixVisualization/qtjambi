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
import org.junit.jupiter.api.TestInfo;

import io.qt.core.*;
import io.qt.gui.*;
import io.qt.*;
import io.qt.qml.*;
import io.qt.quick.*;
import io.qt.quick.QSGGeometry.VertexData;

public class TestQuick extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.testInitializeWithGui();
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
		io.qt.QtUtilities.loadQtLibrary("OpenGL");
	}
	
	static boolean updatePaintNode_begone;
	static boolean updatePaintNode_item_disposed;
	static boolean painted;
	static boolean updatePaintNode_ended;
	static QEventLoop loop;
	
	public static class SGMaterial extends QSGMaterial{
		private static final QSGMaterialType TYPE = new QSGMaterialType();
		
		@Override
		public QSGMaterialShader createShader(QSGRendererInterface.RenderMode r) {
			return new QSGMaterialShader() {
				{
					setShaderFileName(QSGMaterialShader.Stage.FragmentStage, ":/qt-project.org/scenegraph/shaders_ng/visualization.frag.qsb");
					setShaderFileName(QSGMaterialShader.Stage.VertexStage, ":/qt-project.org/scenegraph/shaders_ng/visualization.vert.qsb");
				}
			};
		}

		@Override
		public QSGMaterialType type() {
			return TYPE;
		}
	}
	
	public static class TestItem extends QQuickItem{
		public TestItem(QQuickItem parent) {
			super(parent);
			setFlag(QQuickItem.Flag.ItemHasContents, true);
		}

		@NativeAccess
		private TestItem(QtConstructInPlace constructor) {
			super((QPrivateConstructor)null);
			constructor.initialize(this);
			setFlag(QQuickItem.Flag.ItemHasContents, true);
		}

		public TestItem() {
			super();
			setFlag(QQuickItem.Flag.ItemHasContents, true);
		}
		
		@Override
		protected QSGNode updatePaintNode(QSGNode arg__1, UpdatePaintNodeData arg__2) {
			updatePaintNode_begone = true;
			QSGNode testNode = new QSGNode();
			super.updatePaintNode(testNode, arg__2);
			updatePaintNode_item_disposed = testNode.isDisposed();
			updatePaintNode_ended = true;
			QSGGeometryNode geometryNode = new QSGGeometryNode();
			geometryNode.setFlag(QSGNode.Flag.OwnsGeometry);
			geometryNode.setFlag(QSGNode.Flag.OwnsMaterial);
			geometryNode.setMaterial(new SGMaterial());
			geometryNode.setGeometry(new QSGGeometry(QSGGeometry.defaultAttributes_Point2D(), 4));
			VertexData<?> vertexData = geometryNode.geometry().vertexData();
			if(vertexData instanceof QSGGeometry.Point2DVertexData) {
				QSGGeometry.Point2DVertexData points = (QSGGeometry.Point2DVertexData)vertexData;
				points.set(0, new QSGGeometry.Point2D(0, 0));
				points.set(1, new QSGGeometry.Point2D(0, 1));
				points.set(2, new QSGGeometry.Point2D(1, 0));
				points.set(3, new QSGGeometry.Point2D(1, 1));
			}
			geometryNode.markDirty(QSGNode.DirtyStateBit.DirtyGeometry);
			if(loop!=null)
				QMetaObject.invokeMethod(loop, QEventLoop::quit, Qt.ConnectionType.QueuedConnection);
			return geometryNode;
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testQuickView()
    {
		loop = new QEventLoop();
		try {
			updatePaintNode_begone = false;
			updatePaintNode_ended = false;
			updatePaintNode_item_disposed = false;
			QtQml.qmlClearTypeRegistrations();
			QtQml.qmlRegisterType(TestItem.class, "io.qt.test", 1, 0, "TestItem");
			QQuickView component = new QQuickView();
			try {
				component.setObjectName("testQuickView");
			    QSurfaceFormat format = component.format();
			    format.setSamples(8);
			    component.setFormat(format);
				component.setSource("qrc:/io/qt/autotests/qml/TestItem.qml");
				String error = "";
				for(QQmlError err : component.errors()) {
					error += err.description() + "\n";
				}
				Assertions.assertEquals(QQuickView.Status.Ready, component.status(), error);
				Assertions.assertInstanceOf(TestItem.class, component.rootObject());
			    component.show();
			    QTimer.singleShot(5000, loop, QEventLoop::quit);
			    loop.exec();
			    component.close();
			}finally {
				component.dispose();
			}
		    Assertions.assertTrue(updatePaintNode_begone, "updatePaintNode not begone");
		    Assertions.assertTrue(updatePaintNode_ended, "updatePaintNode not ended");
		    Assertions.assertTrue(updatePaintNode_item_disposed, "updatePaintNode item not disposed");
		}finally {
			loop = null;
			QtQml.qmlClearTypeRegistrations();
		}
    }
	
	@org.junit.jupiter.api.Test
    public void testQuickWindow()
    {
		loop = new QEventLoop();
		try {
			updatePaintNode_begone = false;
			updatePaintNode_ended = false;
			updatePaintNode_item_disposed = false;
			QtQml.qmlClearTypeRegistrations();
		    QTimer timer = new QTimer();
		    timer.setInterval(5000);
		    timer.setSingleShot(true);
		    timer.timeout.connect(loop, QEventLoop::quit);
		    QQuickWindow component = new QQuickWindow();
		    try {
			    component.setObjectName("testQuickWindow");
			    QSurfaceFormat format = component.format();
			    format.setSamples(8);
			    component.setFormat(format);
			    TestItem test = new TestItem();
			    test.setParentItem(component.contentItem());
			    component.contentItem().setEnabled(true);
			    component.sceneGraphInitialized.connect(()->component.setRenderTarget(QQuickRenderTarget.fromOpenGLTexture(0, new QSize(200, 200))), Qt.ConnectionType.DirectConnection);
			    component.sceneGraphInitialized.connect(timer, QTimer::start);
			    component.show();
			    QTimer.singleShot(20000, loop, QEventLoop::quit);
			    loop.exec();
			    test.isDisposed();
			    timer.timeout.disconnect();
			    component.close();
			    timer.stop();
			    timer.dispose();
		    }finally {
				component.dispose();
			}
		    Assertions.assertTrue(updatePaintNode_begone, "updatePaintNode not begone");
		    Assertions.assertTrue(updatePaintNode_ended, "updatePaintNode not ended");
		    Assertions.assertTrue(updatePaintNode_item_disposed, "updatePaintNode item not disposed");
		}finally{
			loop = null;
		}
    }
}
