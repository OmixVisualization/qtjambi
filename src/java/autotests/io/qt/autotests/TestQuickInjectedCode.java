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

import io.qt.QtObjectInterface;
import io.qt.quick.QSGGeometry;

public class TestQuickInjectedCode extends ApplicationInitializer {
    @Test
    public void testQSGGeometry_vertexData_Point2D()
    {
    	QSGGeometry geometry = new QSGGeometry(QSGGeometry.defaultAttributes_Point2D(), 4);
    	QSGGeometry.VertexData<?> vertexData = geometry.vertexData();
    	Assertions.assertInstanceOf(QSGGeometry.Point2DVertexData.class, vertexData);
    	QtObjectInterface p1 = vertexData.get(0);
    	Assertions.assertInstanceOf(QSGGeometry.Point2D.class, p1);
    }
    
    @Test
    public void testQSGGeometry_vertexData_ColoredPoint2D()
    {
    	QSGGeometry geometry = new QSGGeometry(QSGGeometry.defaultAttributes_ColoredPoint2D(), 4);
    	QSGGeometry.VertexData<?> vertexData = geometry.vertexData();
    	Assertions.assertInstanceOf(QSGGeometry.ColoredPoint2DVertexData.class, vertexData);
    	QtObjectInterface p1 = vertexData.get(0);
    	Assertions.assertInstanceOf(QSGGeometry.ColoredPoint2D.class, p1);
    }
    
    @Test
    public void testQSGGeometry_vertexData_TexturedPoint2D()
    {
    	QSGGeometry geometry = new QSGGeometry(QSGGeometry.defaultAttributes_TexturedPoint2D(), 4);
    	QSGGeometry.VertexData<?> vertexData = geometry.vertexData();
    	Assertions.assertInstanceOf(QSGGeometry.TexturedPoint2DVertexData.class, vertexData);
    	QtObjectInterface p1 = vertexData.get(0);
    	Assertions.assertInstanceOf(QSGGeometry.TexturedPoint2D.class, p1);
    }
    
    @Test
    public void testQSGGeometry_AttributeSet() {
    	QSGGeometry.AttributeSet attributeSet = new QSGGeometry.AttributeSet(5, 
    			new QSGGeometry.Attribute(0, 0, 0, false, QSGGeometry.AttributeType.UnknownAttribute, 0), 
    			new QSGGeometry.Attribute(1, 0, 0, false, QSGGeometry.AttributeType.UnknownAttribute, 0), 
    			new QSGGeometry.Attribute(2, 0, 0, false, QSGGeometry.AttributeType.UnknownAttribute, 0), 
    			new QSGGeometry.Attribute(3, 0, 0, false, QSGGeometry.AttributeType.UnknownAttribute, 0), 
    			new QSGGeometry.Attribute(4, 0, 0, false, QSGGeometry.AttributeType.UnknownAttribute, 0));
    	QSGGeometry.Attribute[] attributes = attributeSet.attributes();
    	Assertions.assertEquals(5, attributes.length);
    	for (int i = 0; i < attributes.length; i++) {
    		Assertions.assertEquals(i, attributes[i].position());
		}
    	QSGGeometry geometry = new QSGGeometry(attributeSet, 4);
    	attributes = geometry.attributes();
    	Assertions.assertEquals(5, attributes.length);
    	for (int i = 0; i < attributes.length; i++) {
    		Assertions.assertEquals(i, attributes[i].position());
		}
    }
}
