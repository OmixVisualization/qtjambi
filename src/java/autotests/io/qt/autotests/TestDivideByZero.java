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

import static org.junit.jupiter.api.Assertions.assertThrows;

import io.qt.core.*;

import org.junit.jupiter.api.Test;
import io.qt.gui.*;

public class TestDivideByZero extends ApplicationInitializer{
	@Test
	public void testDivQSize() {
		assertThrows(ArithmeticException.class, () -> {
			QSize value = new QSize(1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQSizeF() {
		assertThrows(ArithmeticException.class, () -> {
			QSizeF value = new QSizeF(1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQPoint() {
		assertThrows(ArithmeticException.class, () -> {
			QPoint value = new QPoint(1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQPointF() {
		assertThrows(ArithmeticException.class, () -> {
			QPointF value = new QPointF(1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMargins() {
		assertThrows(ArithmeticException.class, () -> {
			QMargins value = new QMargins(1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMarginsF() {
		assertThrows(ArithmeticException.class, () -> {
			QMarginsF value = new QMarginsF(1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQVector4D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector4D value = new QVector4D(1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQVector3D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector3D value = new QVector3D(1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQVector2D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector2D value = new QVector2D(1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDiv2QVector4D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector4D value = new QVector4D(1, 1, 1, 1);
			value.div(null);
		});
	}
	@Test
	public void testDiv2QVector3D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector3D value = new QVector3D(1, 1, 1);
			value.div(null);
		});
	}
	@Test
	public void testDiv2QVector2D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector2D value = new QVector2D(1, 1);
			value.div(null);
		});
	}
	@Test
	public void testDivQTransform() {
		assertThrows(ArithmeticException.class, () -> {
			QTransform value = new QTransform(1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQQuaternion() {
		assertThrows(ArithmeticException.class, () -> {
			QQuaternion value = new QQuaternion(1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix4x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x4 value = new QMatrix4x4(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix4x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x3 value = new QMatrix4x3(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix4x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x2 value = new QMatrix4x2(1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix3x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x2 value = new QMatrix3x2(1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix3x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x3 value = new QMatrix3x3(1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix3x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x4 value = new QMatrix3x4(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix2x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x2 value = new QMatrix2x2(1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix2x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x3 value = new QMatrix2x3(1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	@Test
	public void testDivQMatrix2x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x4 value = new QMatrix2x4(1, 1, 1, 1, 1, 1, 1, 1);
			value.div(0);
		});
	}
	
	@Test
	public void testDivideQSize() {
		assertThrows(ArithmeticException.class, () -> {
			QSize value = new QSize(1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQSizeF() {
		assertThrows(ArithmeticException.class, () -> {
			QSizeF value = new QSizeF(1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQPoint() {
		assertThrows(ArithmeticException.class, () -> {
			QPoint value = new QPoint(1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQPointF() {
		assertThrows(ArithmeticException.class, () -> {
			QPointF value = new QPointF(1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMargins() {
		assertThrows(ArithmeticException.class, () -> {
			QMargins value = new QMargins(1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMarginsF() {
		assertThrows(ArithmeticException.class, () -> {
			QMarginsF value = new QMarginsF(1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQVector4D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector4D value = new QVector4D(1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQVector3D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector3D value = new QVector3D(1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQVector2D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector2D value = new QVector2D(1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivide2QVector4D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector4D value = new QVector4D(1, 1, 1, 1);
			value.divide(null);
		});
	}
	@Test
	public void testDivide2QVector3D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector3D value = new QVector3D(1, 1, 1);
			value.divide(null);
		});
	}
	@Test
	public void testDivide2QVector2D() {
		assertThrows(ArithmeticException.class, () -> {
			QVector2D value = new QVector2D(1, 1);
			value.divide(null);
		});
	}
	@Test
	public void testDivideQTransform() {
		assertThrows(ArithmeticException.class, () -> {
			QTransform value = new QTransform(1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQQuaternion() {
		assertThrows(ArithmeticException.class, () -> {
			QQuaternion value = new QQuaternion(1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix4x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x4 value = new QMatrix4x4(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix4x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x3 value = new QMatrix4x3(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix4x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix4x2 value = new QMatrix4x2(1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix3x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x2 value = new QMatrix3x2(1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix3x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x3 value = new QMatrix3x3(1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix3x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix3x4 value = new QMatrix3x4(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix2x2() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x2 value = new QMatrix2x2(1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix2x3() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x3 value = new QMatrix2x3(1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
	@Test
	public void testDivideQMatrix2x4() {
		assertThrows(ArithmeticException.class, () -> {
			QMatrix2x4 value = new QMatrix2x4(1, 1, 1, 1, 1, 1, 1, 1);
			value.divide(0);
		});
	}
}
