package io.qt.autotests;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Test;

import io.qt.core.QFile;
import io.qt.core.QIODevice;
import io.qt.core.QList;
import io.qt.core.QObject;
import io.qt.core.QTimer;
import io.qt.designer.QFormBuilder;
import io.qt.widgets.QDialog;
import io.qt.widgets.QDialogButtonBox;
import io.qt.widgets.QGridLayout;
import io.qt.widgets.QToolBox;
import io.qt.widgets.QWidget;

@QtApplication(AppType.QApplication)
public class TestDesigner extends ApplicationInitializer {
    
    @Test
    public void testFormBuilder()
    {
    	QWidget widget;
    	{
    		QFormBuilder loader = new QFormBuilder();
	    	QFile device = new QFile(":io/qt/autotests/ui/dialogtest.ui");
	    	device.open(QIODevice.OpenModeFlag.ReadOnly);
	    	widget = loader.load(device);
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	Assertions.assertNotNull(widget);
    	assertNull(widget.parent());
    	assertInstanceOf(QDialog.class, widget);
    	QDialog dialog = (QDialog)widget;
    	QList<QObject> chidren = dialog.children();
    	assertEquals(3, chidren.size());
    	assertInstanceOf(QGridLayout.class, chidren.get(0));
    	assertInstanceOf(QToolBox.class, chidren.get(1));
    	assertInstanceOf(QDialogButtonBox.class, chidren.get(2));
    	assertEquals("gridLayout", chidren.get(0).objectName());
    	assertEquals("toolBox", chidren.get(1).objectName());
    	assertEquals("buttonBox", chidren.get(2).objectName());
    	QTimer.singleShot(1000, dialog::accept);
    	dialog.exec();
    }
}
