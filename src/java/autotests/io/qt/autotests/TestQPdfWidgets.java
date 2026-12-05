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

import io.qt.core.QTimer;
import io.qt.pdf.QPdfDocument;
import io.qt.pdf.QPdfSelection;
import io.qt.pdf.widgets.QPdfView;
import io.qt.widgets.QApplication;
import io.qt.autotests.generated.General;

@QtApplication(AppType.QApplication)
public class TestQPdfWidgets extends ApplicationInitializer {
	
    @Test
    public void test() {
    	UnitTestInitializer.assumeNoArm32Translation("Showing a QPdfView");
    	QPdfDocument document = new QPdfDocument();
    	Enum<?> error = document.load(":io/qt/autotests/test.pdf");
    	Assertions.assertTrue(error.name().equals("NoError") || error.name().equals("None"));
    	Assertions.assertEquals(QPdfDocument.Status.Ready, document.status());
        QPdfSelection allText = document.getSelectionAtIndex(0, 9, 7);
        Assertions.assertTrue(General.internalAccess.isJavaOwnership(allText), "Ownership of QPdfSelection is not Java");
        Assertions.assertTrue(General.internalAccess.isJavaOwnership(allText.clone()), "Ownership of QPdfSelection's Clone is not Java");
        Assertions.assertEquals("QtJambi", allText.text(), "Text expected from selection");
    	QPdfView view = new QPdfView();
    	view.setDocument(document);
    	view.show();
    	QTimer.singleShot(1000, QApplication::quit);
    	QApplication.exec();
    }
}
