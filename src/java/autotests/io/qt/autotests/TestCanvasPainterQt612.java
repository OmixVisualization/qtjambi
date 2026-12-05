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

import static io.qt.autotests.TestCanvasPainter.*;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.*;
import io.qt.gui.*;

/**
 * Tests the context based grabCanvas variant introduced in Qt 6.12.
 */
public class TestCanvasPainterQt612 extends ApplicationInitializer{
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.testInitializeWithWidgets();
    	assumeCanvasPainterSupported();
    }

	/**
	 * Receiver used as context of a method reference callback.
	 */
	static class Receiver extends QObject{
		int calls;
		QImage grabbed;
		void onGrabbed(QImage image) {
			++calls;
			grabbed = image;
		}
	}

	/**
	 * Grabbing outside of a frame with an alive context invokes the callback before grabCanvas returns.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasWithContext() {
		GrabWidget widget = showGrabWidget();
		QObject context = new QObject();
		try {
			int[] calls = {0};
			QImage[] grabbed = {null};
			widget.grabCanvas(widget.canvas, context, image -> {
				++calls[0];
				grabbed[0] = image;
			});
			Assertions.assertEquals(1, calls[0]);
			assertRedCanvasImage(grabbed[0]);
		}finally {
			context.dispose();
			widget.dispose();
		}
	}

	/**
	 * Grabbing during paint() with an alive context invokes the callback when the readback is completed.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasWithContextInPaint() {
		GrabWidget widget = showGrabWidget();
		QObject context = new QObject();
		try {
			int[] calls = {0};
			QImage[] grabbed = {null};
			widget.onPaint = w -> w.grabCanvas(w.canvas, context, image -> {
				++calls[0];
				grabbed[0] = image;
			});
			Assertions.assertTrue(waitUntil(widget, ()->calls[0]>0, 5000), "callback not invoked");
			Assertions.assertEquals(1, calls[0]);
			assertRedCanvasImage(grabbed[0]);
		}finally {
			context.dispose();
			widget.dispose();
		}
	}

	/**
	 * Destroying the context before the readback completed cancels the grab.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasContextDestroyed() {
		GrabWidget widget = showGrabWidget();
		try {
			int[] calls = {0};
			boolean[] requested = {false};
			widget.onPaint = w -> {
				QObject context = new QObject();
				w.grabCanvas(w.canvas, context, image -> ++calls[0]);
				// The readback cannot complete before the current frame is submitted.
				context.dispose();
				requested[0] = true;
			};
			Assertions.assertTrue(waitUntil(widget, ()->requested[0], 5000), "grab not requested");
			int paintCount = widget.paintCount;
			// Render further frames to give a not cancelled readback the chance to complete.
			waitUntil(widget, ()->widget.paintCount>=paintCount+5, 2000);
			Assertions.assertEquals(0, calls[0]);
		}finally {
			widget.dispose();
		}
	}

	/**
	 * A method reference callback uses its receiver as context:
	 * disposing the receiver before the readback completed cancels the grab.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasMethodReferenceContextDestroyed() {
		GrabWidget widget = showGrabWidget();
		try {
			Receiver[] receiver = {null};
			widget.onPaint = w -> {
				Receiver r = new Receiver();
				receiver[0] = r;
				w.grabCanvas(w.canvas, r::onGrabbed);
				r.dispose();
			};
			Assertions.assertTrue(waitUntil(widget, ()->receiver[0]!=null, 5000), "grab not requested");
			int paintCount = widget.paintCount;
			waitUntil(widget, ()->widget.paintCount>=paintCount+5, 2000);
			Assertions.assertEquals(0, receiver[0].calls);
		}finally {
			widget.dispose();
		}
	}

	/**
	 * A method reference callback with alive receiver is invoked.
	 */
	@org.junit.jupiter.api.Test
	public void testGrabCanvasMethodReference() {
		GrabWidget widget = showGrabWidget();
		Receiver receiver = new Receiver();
		try {
			widget.grabCanvas(widget.canvas, receiver::onGrabbed);
			Assertions.assertEquals(1, receiver.calls);
			assertRedCanvasImage(receiver.grabbed);
		}finally {
			receiver.dispose();
			widget.dispose();
		}
	}
}
