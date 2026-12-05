package io.qt.autotests;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;

import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.core.QCoreApplication;
import io.qt.core.QDir;
import io.qt.core.QFile;
import io.qt.core.QIODevice;
import io.qt.core.QList;
import io.qt.core.QObject;
import io.qt.core.QRect;
import io.qt.core.QTimer;
import io.qt.core.Qt;
import io.qt.gui.QKeySequence;
import io.qt.widgets.QDialog;
import io.qt.widgets.QDialogButtonBox;
import io.qt.widgets.QGridLayout;
import io.qt.widgets.QToolBox;
import io.qt.widgets.QWidget;
import io.qt.widgets.tools.QUiLoader;

public class TestUiTools extends ApplicationInitializer {
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QCoreApplication.setAttribute(Qt.ApplicationAttribute.AA_ShareOpenGLContexts);
		ApplicationInitializer.testInitializeWithWidgets();
	}
    
    @Test
    public void test()
    {
    	String errorString = null;
    	QWidget widget;
    	{
	    	QUiLoader loader = new QUiLoader();
	    	QFile device = new QFile(":io/qt/autotests/ui/dialogtest.ui");
	    	device.open(QIODevice.OpenModeFlag.ReadOnly);
	    	widget = loader.load(device);
	    	errorString = loader.errorString();
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	assertInstanceOf(QDialog.class, widget, (widget==null ? "widget is null: "+errorString : "widget is "+widget.getClass().getName()));
    	assertNull(widget.parent());
    	QDialog dialog = (QDialog)widget;
    	QList<QObject> chidren = dialog.children();
    	assertEquals(4, chidren.size());
    	assertInstanceOf(QGridLayout.class, chidren.get(1));
    	assertInstanceOf(QToolBox.class, chidren.get(2));
    	assertInstanceOf(QDialogButtonBox.class, chidren.get(3));
    	assertEquals("QFormInternal::TranslationWatcher", chidren.get(0).metaObject().className());
    	assertEquals("gridLayout", chidren.get(1).objectName());
    	assertEquals("toolBox", chidren.get(2).objectName());
    	assertEquals("buttonBox", chidren.get(3).objectName());
    	QTimer.singleShot(1000, dialog::accept);
    	dialog.exec();
    }
    
    @Test
    public void testCustomWidgetPlugin()
    {
    	String errorString = null;
    	QWidget widget;
    	{
	    	QUiLoader loader = new QUiLoader();
    		loader.addPluginPath(QDir.fromNativeSeparators(System.getProperty("testPlujginPath", ""))+"/designer");
	    	for(String path : QCoreApplication.libraryPaths()) {
				loader.addPluginPath(path);
			}
	    	QFile device = new QFile(":io/qt/autotests/ui/customwidgettest.ui");
	    	Assertions.assertTrue(device.open(QIODevice.OpenModeFlag.ReadOnly));
	    	widget = loader.load(device);
	    	errorString = loader.errorString();
	    	device.close();
    	}
    	ApplicationInitializer.runGC();
    	Assertions.assertInstanceOf(QWidget.class, widget, (widget==null ? "widget is null: "+errorString : "widget is "+widget.getClass().getName()));
    	Assertions.assertEquals("io::qt::designer::customwidgets::CustomWidget", widget.metaObject().className());
    	Assertions.assertEquals(new QRect(3, 6, 12, 24), widget.property("customRect"));
    	Assertions.assertEquals("This is custom text", widget.property("customText"));
    	Assertions.assertEquals(QKeySequence.fromString("CTRL+S"), widget.property("customKeySequence"));
    	Assertions.assertEquals(Qt.ArrowType.RightArrow, widget.property("customArrowType"));
    }
}
