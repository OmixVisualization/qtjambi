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

import io.qt.core.QByteArray;

import org.junit.jupiter.api.Test;
import io.qt.core.QString;

public class TestFunctionalQt61 extends ApplicationInitializer{
	
//	@BeforeClass
//	public static void testInitialize() throws Exception {
//		testInitializeWithWidgets();
//    }
	
	@Test
    public void testQStringPredicate() {
		QString value = new QString("ABCDEFEDCBA");
		value.removeIf(c->c=='E');
		assertEquals(new QString("ABCDFDCBA"), value);
	}
	
	@Test
    public void testQByteArrayPredicate() {
		QByteArray value = new QByteArray("ABCDEFEDCBA");
		value.removeIf(b->b=='E');
		assertEquals(new QByteArray("ABCDFDCBA"), value);
	}
	
	@Test
    public void test() {
	}
}
