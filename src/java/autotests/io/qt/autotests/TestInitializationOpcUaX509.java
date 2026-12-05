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

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.QNoImplementationException;
import io.qt.opcua.QOpcUaX509DistinguishedName;

/**
 * The GDS client and X509 classes belong to qtjambi.opcua but their native bindings are located in
 * QtJambiOpcUaX509 (part of qtjambi-opcua-native) which is extracted and loaded at first use.
 * QtOpcUa provides these classes only with feature gds; without it every native call
 * throws QNoImplementationException.
 */
public class TestInitializationOpcUaX509 extends UnitTestInitializer {
	static {
		NativeLibraryLog.install();
	}

    @Test
    public void initialize() {
    	Assertions.assertTrue(io.qt.QtUtilities.initializePackage("io.qt.opcua"));
    	NativeLibraryLog.assertExtracted("QtJambiOpcUa");
    	NativeLibraryLog.assertNotLoaded("QtJambiOpcUaX509");
    	try {
	    	QOpcUaX509DistinguishedName name = new QOpcUaX509DistinguishedName();
	    	NativeLibraryLog.assertExtracted("QtJambiOpcUaX509");
	    	name.setEntry(QOpcUaX509DistinguishedName.Type.CommonName, "QtJambi");
	    	Assertions.assertEquals("QtJambi", name.entry(QOpcUaX509DistinguishedName.Type.CommonName));
    	}catch(QNoImplementationException e) {
    		// QtOpcUa without feature gds: the library is loaded nevertheless
    		NativeLibraryLog.assertExtracted("QtJambiOpcUaX509");
    	}
    }
}
