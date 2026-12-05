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

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Files;
import java.util.Collections;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

public class TestDeployer extends UnitTestInitializer {
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		assumeNotAndroid("TestDeployer");
	}
	
    @Test
    public void test() throws InterruptedException, IOException {
    	ApplicationInitializer.testDeployerApp("Deployment");
    }

    /**
     * The deployer replaces the icon resource of the Windows launcher executable (--ico).
     * The generated application must still start and must contain the images of the icon file.
     */
    @Test
    public void testApplicationIcon() throws InterruptedException, IOException {
    	Assumptions.assumeTrue(io.qt.core.QOperatingSystemVersion.current().isAnyOfType(io.qt.core.QOperatingSystemVersion.OSType.Windows), "windows only");
    	byte[] image = createIconImage();
    	byte[] ico = createIcoFile(image);
    	File icoFile = File.createTempFile("qtjambi-test-icon", ".ico");
    	try {
    		Files.write(icoFile.toPath(), ico);
    		ApplicationInitializer.testDeployerApp("Deployment",
    				Collections.singletonList("--ico="+icoFile.getAbsolutePath()),
    				targetDir -> {
    					File exe = new File(targetDir, "Deployment.exe");
    					try {
    						byte[] exeData = Files.readAllBytes(exe.toPath());
    						Assertions.assertTrue(indexOf(exeData, image)>=0, "icon image not found in "+exe);
    					} catch (IOException e) {
    						throw new AssertionError(e);
    					}
    				});
    	}finally {
    		icoFile.delete();
    	}
    }

    /** 16x16 32bpp DIB (BITMAPINFOHEADER, pixels, AND mask) with a pattern that does not occur in the launcher. */
    private static byte[] createIconImage() {
    	ByteBuffer b = ByteBuffer.allocate(40 + 16*16*4 + 16*4).order(ByteOrder.LITTLE_ENDIAN);
    	b.putInt(40).putInt(16).putInt(32).putShort((short)1).putShort((short)32).putInt(0).putInt(16*16*4).putInt(0).putInt(0).putInt(0).putInt(0);
    	long seed = System.nanoTime();
    	for (int i = 0; i < 16*16; i++) {
    		seed = seed * 6364136223846793005L + 1442695040888963407L;
    		b.putInt((int)(seed >>> 32) | 0xff000000);
    	}
    	return b.array();
    }

    private static byte[] createIcoFile(byte[] image) {
    	ByteBuffer b = ByteBuffer.allocate(6 + 16 + image.length).order(ByteOrder.LITTLE_ENDIAN);
    	b.putShort((short)0).putShort((short)1).putShort((short)1);
    	b.put((byte)16).put((byte)16).put((byte)0).put((byte)0).putShort((short)1).putShort((short)32).putInt(image.length).putInt(6 + 16);
    	b.put(image);
    	return b.array();
    }

    private static int indexOf(byte[] data, byte[] pattern) {
    	outer: for (int i = 0; i + pattern.length <= data.length; i++) {
    		for (int j = 0; j < pattern.length; j++) {
    			if(data[i+j]!=pattern[j])
    				continue outer;
    		}
    		return i;
    	}
    	return -1;
    }
}
