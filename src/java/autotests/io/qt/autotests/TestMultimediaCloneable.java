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

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.autotests.generated.General;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.multimedia.*;

@QtApplication(AppType.QGuiApplication)
public class TestMultimediaCloneable extends ApplicationInitializer {

    @AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
    	ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
    
	@Test
	public void run_clone_QAudioDevice() {
		QAudioDevice org = QMediaDevices.defaultAudioInput();
		QAudioDevice clone = org.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone), "not java ownership");
		org.dispose();
		QAudioDevice clone2 = clone.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone2), "not java ownership");
		assertEquals(clone.id(), clone2.id());
	}
	
	@Test
	public void run_clone_QCameraDevice() {
		QCameraDevice org = QMediaDevices.defaultVideoInput();
		QCameraDevice clone = org.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone), "not java ownership");
		org.dispose();
		QCameraDevice clone2 = clone.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone2), "not java ownership");
		assertEquals(clone.id(), clone2.id());
	}

	@Test
	public void run_clone_QAudioFormat() {
		QAudioFormat org = new QAudioFormat();
		org.setSampleRate(40);
		QAudioFormat clone = org.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone), "not java ownership");
		org.dispose();
		QAudioFormat clone2 = clone.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone2), "not java ownership");
		assertEquals(clone.sampleRate(), 40);
		assertEquals(clone.sampleRate(), clone2.sampleRate());
	}

	@Test
	public void run_clone_QVideoFrameFormat() {
		QVideoFrameFormat org = new QVideoFrameFormat();
		org.setStreamFrameRate(20.0);
		QVideoFrameFormat clone = org.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone), "not java ownership");
		org.dispose();
		QVideoFrameFormat clone2 = clone.clone();
		assertTrue(General.internalAccess.isJavaOwnership(clone2), "not java ownership");
		assertEquals((Object)clone.streamFrameRate(), 20.);
		assertEquals((Object)clone.streamFrameRate(), clone2.streamFrameRate());
	}
}
