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

import static io.qt.core.QtGlobal.*;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.TestInfo;

import io.qt.canvaspainter.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

public class TestCanvasPainter extends ApplicationInitializer{
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithWidgets();
    	assumeCanvasPainterSupported();
    }

	/**
	 * QCanvasPainter ships its shaders for GLSL ES 300 and newer only.
	 * On OpenGL ES 2 (e.g. 32 bit Android emulator images) building the graphics pipelines fails
	 * and Qt crashes in QRhiCommandBuffer::setGraphicsPipeline. Skip the tests in this case.
	 */
	static void assumeCanvasPainterSupported() {
		if(QOpenGLContext.openGLModuleType()==QOpenGLContext.OpenGLModuleType.LibGLES) {
			QSurfaceFormat format = new QSurfaceFormat();
			format.setVersion(3, 0);
			QOpenGLContext context = new QOpenGLContext();
			try {
				context.setFormat(format);
				boolean created = context.create();
				Assumptions.assumeTrue(created && context.format().majorVersion()>=3, "QCanvasPainter requires OpenGL ES 3.0 or newer.");
			}finally {
				context.dispose();
			}
		}
	}

	@BeforeEach
	public void setUp() throws Exception {
		
	}
	
	@AfterEach
	public void tearDown() throws Exception {
		
	}
	
	static class CanvasWidget extends QCanvasPainterWidget{
		public CanvasWidget(){
		    setFillColor(Qt.GlobalColor.white);
		}
		public void initializeResources(QCanvasPainter p) {
		    var flags = QCanvasPainter.ImageFlag.Repeat.combined(QCanvasPainter.ImageFlag.GenerateMipmaps);
		    m_image.assign(p.addImage(new QImage(":/io/qt/autotests/qt-translucent.png"), flags));
		}
		public void paint(QCanvasPainter p) {
		    float size = qMin(width(), height());
		    float centerX = width() / 2;
		    float centerY = height() / 2;
		    // Paint the background circle
		    QCanvasRadialGradient gradient1 = new QCanvasRadialGradient(centerX, centerY - size * 0.1f, 0, size * 0.6f);
		    gradient1.setStartColor(new QColor(0x909090));
		    gradient1.setEndColor(new QColor(0x404040));
		    p.beginPath();
		    p.circle(new QPointF(centerX, centerY), size * 0.46f);
		    p.setFillStyle(gradient1);
		    p.fill();
		    p.setStrokeStyle(new QColor(0x202020));
		    p.setLineWidth(size * 0.02f);
		    p.stroke();
		    
		    // Hello text
		    p.setTextAlign(QCanvasPainter.TextAlign.Center);
		    p.setTextBaseline(QCanvasPainter.TextBaseline.Middle);
		    QFont font1 = new QFont();
		    font1.setWeight(QFont.Weight.Bold);
		    font1.setItalic(true);
		    font1.setPixelSize(qRound(size * 0.08f));
		    p.setFont(font1);
		    p.setFillStyle(new QColor(0xB0D040));
		    p.fillText("HELLO", centerX, centerY - size * 0.18f);

		    // QCanvasPainter text
		    QFont font2 = new QFont();
		    font2.setWeight(QFont.Weight.Thin);
		    font2.setPixelSize(qRound(size * 0.11f));
		    p.setFont(font2);
		    p.fillText("Qt Canvas Painter", centerX, centerY - size * 0.08f);

		    // Paint heart
		    QCanvasImagePattern pattern = new QCanvasImagePattern(m_image, centerX, centerY, size * 0.08f, size * 0.05f);
		    p.setFillStyle(pattern);
		    
		    p.setLineCap(QCanvasPainter.LineCap.Round);
		    p.setStrokeStyle(new QColor(0xB0D040));
		    p.beginPath();
		    p.moveTo(centerX, centerY + size * 0.3f);
		    p.bezierCurveTo(centerX - size * 0.25f, centerY + size * 0.1f,
		                     centerX - size * 0.05f, centerY + size * 0.05f,
		                     centerX, centerY + size * 0.15f);
		    p.bezierCurveTo(centerX + size * 0.05f, centerY + size * 0.05f,
		                     centerX + size * 0.25f, centerY + size * 0.1f,
		                     centerX, centerY + size * 0.3f);
		    p.stroke();
		    p.fill();
		}
		public void graphicsResourcesInvalidated() {
			m_image.assign(null);
		}

		private final QCanvasImage m_image = new QCanvasImage();
	};
	
	static class MainWindow extends QMainWindow
	{
		public MainWindow(){
		    mdi = new QMdiArea();
		    setCentralWidget(mdi);

		    createCanvasWidget();

		    QMenu fileMenu = menuBar().addMenu(tr("&File"));
		    fileMenu.addAction(tr("&New widget"),
		                        new QKeySequence(QKeySequence.StandardKey.New),
		                        this, MainWindow::createCanvasWidget);
		    fileMenu.addAction(tr("E&xit"),
		    					new QKeySequence(QKeySequence.StandardKey.Quit),
		    					QCoreApplication::quit);
		}

		private void createCanvasWidget(){
		    CanvasWidget canvasWidget = new CanvasWidget();
		    mdi.addSubWindow(canvasWidget).resize(500, 500);
		    canvasWidget.show();
		}

		private final QMdiArea mdi;
	};

	
	@org.junit.jupiter.api.Test
	public void test() {
		MainWindow mainWindow = new MainWindow();
	    mainWindow.resize(1280, 720);
	    mainWindow.show();
	    QTimer.singleShot(500, QCoreApplication.instance(), QCoreApplication::quit);
	    QCoreApplication.exec();
	}

	/**
	 * Widget painting a red offscreen canvas in prePaint() and
	 * executing an optional action once in the next paint().
	 */
	static class GrabWidget extends QCanvasPainterWidget{
		static final QSize CANVAS_SIZE = new QSize(64, 48);
		QCanvasOffscreenCanvas canvas;
		boolean canvasPainted;
		int paintCount;
		java.util.function.Consumer<GrabWidget> onPaint;

		@Override
		protected void prePaint(QCanvasPainter p) {
			if(canvas==null || canvas.isNull()) {
				canvas = p.createCanvas(CANVAS_SIZE);
				beginCanvasPainting(canvas);
				p.setFillStyle(new QColor(Qt.GlobalColor.red));
				p.fillRect(0, 0, CANVAS_SIZE.width(), CANVAS_SIZE.height());
				endCanvasPainting();
				canvasPainted = true;
			}
		}

		@Override
		protected void paint(QCanvasPainter p) {
			++paintCount;
			java.util.function.Consumer<GrabWidget> action = onPaint;
			if(action!=null) {
				onPaint = null;
				action.accept(this);
			}
		}

		@Override
		protected void graphicsResourcesInvalidated() {
			canvas = null;
			canvasPainted = false;
		}
	}

	/**
	 * Processes events and repaints the widget until the condition is met or the timeout elapsed.
	 */
	static boolean waitUntil(QWidget widget, java.util.function.BooleanSupplier condition, int timeoutMs) {
		QElapsedTimer timer = new QElapsedTimer();
		timer.start();
		while(!condition.getAsBoolean() && timer.elapsed()<timeoutMs) {
			if(widget!=null)
				widget.update();
			QCoreApplication.processEvents();
			QThread.msleep(10);
		}
		return condition.getAsBoolean();
	}

	static GrabWidget showGrabWidget() {
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
		GrabWidget widget = new GrabWidget();
		widget.resize(200, 150);
		widget.show();
		if(!waitUntil(widget, ()->widget.canvasPainted && widget.paintCount>0, 5000)) {
			widget.dispose();
			Assumptions.assumeTrue(false, "QCanvasPainterWidget has not been rendered.");
		}
		return widget;
	}

	static void assertRedCanvasImage(QImage image) {
		Assertions.assertNotNull(image);
		Assertions.assertFalse(image.isNull());
		Assertions.assertEquals(GrabWidget.CANVAS_SIZE, image.size());
		QColor color = image.pixelColor(GrabWidget.CANVAS_SIZE.width()/2, GrabWidget.CANVAS_SIZE.height()/2);
		Assertions.assertTrue(color.red()>=250 && color.green()<=5 && color.blue()<=5, "unexpected color "+color.name());
	}

	/**
	 * Grabbing outside of a frame invokes the callback before grabCanvas returns.
	 * The image has to remain valid after the callback returned.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasOutsideFrame() {
		GrabWidget widget = showGrabWidget();
		try {
			int[] calls = {0};
			QImage[] grabbed = {null};
			widget.grabCanvas(widget.canvas, image -> {
				++calls[0];
				grabbed[0] = image;
			});
			Assertions.assertEquals(1, calls[0]);
			assertRedCanvasImage(grabbed[0]);
		}finally {
			widget.dispose();
		}
	}

	/**
	 * Grabbing during paint() invokes the callback when the readback is completed.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasInPaint() {
		GrabWidget widget = showGrabWidget();
		try {
			int[] calls = {0};
			QImage[] grabbed = {null};
			boolean[] requested = {false};
			widget.onPaint = w -> {
				requested[0] = true;
				w.grabCanvas(w.canvas, image -> {
					++calls[0];
					grabbed[0] = image;
				});
			};
			Assertions.assertTrue(waitUntil(widget, ()->calls[0]>0, 5000), "callback not invoked");
			Assertions.assertTrue(requested[0]);
			Assertions.assertEquals(1, calls[0]);
			assertRedCanvasImage(grabbed[0]);
		}finally {
			widget.dispose();
		}
	}

	@org.junit.jupiter.api.Test
	public void testGrabCanvasNullCallback() {
		QCanvasPainterWidget widget = new QCanvasPainterWidget();
		try {
			widget.grabCanvas(new QCanvasOffscreenCanvas(), (QCanvasPainterWidget.GrabCallback)null);
			Assertions.fail("NullPointerException expected");
		}catch(NullPointerException e) {
		}finally {
			widget.dispose();
		}
	}
}
