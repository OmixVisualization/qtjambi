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
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.lang.ref.*;
import java.util.*;
import java.util.concurrent.atomic.*;
import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.TestInfo;

import io.qt.*;
import io.qt.autotests.TestMetaObject.SubQObject;
import io.qt.autotests.TestMetaObject.SubQObject2;
import io.qt.autotests.generated.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.qml.*;
import io.qt.quick.*;
import io.qt.widgets.*;

public class TestQml extends ApplicationInitializer{
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		RandomNumberGenerator.instance = null;
		ApplicationInitializer.testDispose();
	}
	
	public static class TestException extends RuntimeException{private static final long serialVersionUID = 0L;}
	
	public static class TestChild extends QObject
	{
		@NativeAccess
	    @SuppressWarnings("removal")
		@Deprecated(forRemoval = true)
		private TestChild(QDeclarativeConstructor dc) throws IllegalAccessException {
			super(dc);
		}

		@NativeAccess
		private TestChild(QObject parent) {
			super(parent);
		}
	}
	
	@QtClassInfo(key="DefaultProperty", value="testChildren")
	public static class TestObject extends QObject
	{
		@NativeAccess
	    @SuppressWarnings("removal")
		@Deprecated(forRemoval = true)
		private TestObject(QDeclarativeConstructor dc) throws IllegalAccessException {
			super(dc);
		}

		@Override
		public boolean event(QEvent event) {
			return super.event(event);
		}

		@QtPropertyNotify(name="userName")
		public final Signal0 userNameChanged = new Signal0();
	    
	    public TestObject() {
	    	super();
	    }

	    public TestObject(QObject parent) {
	    	super(parent);
	    }

	    @QtPropertyReader(name="userName")
	    public String userName() {return m_userName;}
	    @QtPropertyWriter(name="userName")
	    void setUserName(String userName) { 
	    	if(Objects.equals(m_userName, userName)) 
	    		return; 
	    	m_userName = userName; 
	    	userNameChanged.emit();
	    	userNameChanged.emit();
	    }

	    @QtPropertyReader(name="userName2")
	    public String userName2() {return m_userName2;}
	    @QtPropertyWriter(name="userName2")
	    void setUserName2(String userName2) { 
	    	if(Objects.equals(m_userName2, userName2)) 
	    		return; 
	    	m_userName2 = userName2;
    	}

	    private String m_userName = "";
	    private String m_userName2 = "not set";
	    private final List<TestChild> _testChildren = new ArrayList<>();
	    private final QList<QQuickItem> _testItems = new QList<>(QQuickItem.class);

	    @QtPropertyReader(name="testChildren")	    
		public QQmlListProperty<TestChild> testChildren() {
	    	return new QQmlListProperty<>(TestChild.class, this, 
	    			(o, e)->o._testChildren.add(e),
	    			o->o._testChildren.size(),
	    			(o,i)->o._testChildren.get((int)i),
	    			o->o._testChildren.clear(),
	    			(o,i,e)->o._testChildren.set((int)i, e),
	    			o->o._testChildren.remove(o._testChildren.size()-1));
		}
	    
	    @QtPropertyReader(name="testItems")	    
		public QQmlListProperty<QQuickItem> testItems() {
			return new QQmlListProperty<>(this, _testItems);
		}
	};
	
	public static class TestObjectExn extends QObject
	{
		@NativeAccess
		private TestObjectExn(QtConstructInPlace dc) {
			super((QPrivateConstructor)null);
			dc.initialize(this);
			throw new TestException();
		}
	};
	
	public static class TestObjectExn2 extends QQuickItem implements TestInterface, QQmlParserStatus, QQmlPropertyValueSource
	{
		@NativeAccess
		private TestObjectExn2(QPrivateConstructor dc) {
			super((QPrivateConstructor)null);
		}

		@Override
		public void classBegin() {
		}

		@Override
		public void componentComplete() {
		}

		@Override
		public void setTarget(QQmlProperty arg__1) {
		}
		
		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}

		@Override
		public String method4() {
			return "TestObjectExn2::method4";
		}

		@Override
		public String method5() {
			return "TestObjectExn2::method5";
		}
	};

	public static class TestObjectExn3 extends QObject
	{
		@NativeAccess
		private TestObjectExn3(QPrivateConstructor dc) {
			super(dc);
		}
	    @QtPropertyReader(name="exn")
	    public String exn() {
	    	throw new TestException();
	    }
	    @QtPropertyWriter(name="exn")
	    void setExn(String e) {
	    	throw new TestException();
	    }
	}

	public static class TestObjectExtension extends QObject{
		public TestObjectExtension(QObject parent) {
			super(parent);
		}
		
		private QColor testColor;
		
		@QtPropertyWriter(name="testColor")
	    public void setTestColor(QColor testColor) {
			this.testColor = testColor;
		}

		@QtPropertyReader(name="testColor")
	    public QColor testColor() {return testColor;}
	}
	
	public static class TestMultiInheritanceObject extends QQuickItem implements TestInterface, QQmlParserStatus, QQmlPropertyValueSource
	{
		static QQuickItem defaultParent;
		
		@NativeAccess
		private TestMultiInheritanceObject(QtConstructInPlace dc) {
			super((QPrivateConstructor)null);
			if(dc.matches(String.class))
				dc.begin(QQuickItem.class).add(defaultParent).begin(TestInterface.class).addIndex(0).initialize(this);
			else
				dc.begin(QQuickItem.class).add(defaultParent).begin(TestInterface.class).add("Default").initialize(this);
		}
		
		@QtInvokable
		public TestMultiInheritanceObject(String arg) {
			
		}

		@Override
		public void classBegin() {
		}

		@Override
		public void componentComplete() {
		}

		@Override
		public void setTarget(QQmlProperty arg__1) {
		}
		
		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}

		@Override
		public String method4() {
			return "TestObjectExn2::method4";
		}

		@Override
		public String method5() {
			return "TestObjectExn2::method5";
		}
	};
	
	@BeforeAll
	public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		QtUtilities.initializePackage("io.qt.network");
		QtUtilities.initializePackage("io.qt.widgets");
		QtUtilities.initializePackage("io.qt.quick");
		if(io.qt.QtUtilities.isAvailableQtLibrary("QuickShapes"))
			QtUtilities.loadQtLibrary("QuickShapes");
		if(io.qt.QtUtilities.isAvailableQtLibrary("QuickTemplates2"))
			QtUtilities.loadQtLibrary("QuickTemplates2");
		if(io.qt.QtUtilities.isAvailableQtLibrary("QuickControls2"))
			QtUtilities.loadQtLibrary("QuickControls2");
		if(io.qt.QtUtilities.isAvailableQtLibrary("QuickParticles"))
			QtUtilities.loadQtLibrary("QuickParticles");
		ApplicationInitializer.testInitializeWithWidgets();
	}

	@BeforeEach
    public void setUp() {
	}
	
	@AfterEach
    public void tearDown() {
		ApplicationInitializer.runGC();
	}
	
	@org.junit.jupiter.api.Test
    public void run_test() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		int id = QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: backend\n" + 
				"    objectName: \"backend\"\n" +
				"    onUserNameChanged: userName2 = userName\n" +
				"    testChildren: [TestChild{objectName: \"child1\"}, TestChild{objectName: \"child2\"}]\n" +
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(TestObject.class, root);
		TestObject backEnd = (TestObject)root;
//		backEnd.event(new QEvent(QEvent.Type.User));
		Assertions.assertEquals("backend", backEnd.objectName());
		backEnd.setUserName("test");
		Assertions.assertEquals("test", backEnd.userName());
		Assertions.assertEquals("test", backEnd.userName2());
		Assertions.assertEquals(2, backEnd._testChildren.size());
		Assertions.assertEquals("child1", backEnd._testChildren.get(0).objectName());
		Assertions.assertEquals("child1", backEnd.testChildren().at(0).objectName());
		Assertions.assertEquals("child2", backEnd._testChildren.get(1).objectName());
		Assertions.assertEquals("child2", backEnd.testChildren().at(1).objectName());
		Assertions.assertEquals(id, QtQml.qmlTypeId("io.qt.test", 1, 0, "TestObject"));
	}
	
	@org.junit.jupiter.api.Test
    public void run_testIncubated() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		int id = QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: backend\n" + 
				"    objectName: \"backend\"\n" +
				"    onUserNameChanged: userName2 = userName\n" +
				"    testChildren: [TestChild{objectName: \"child1\"}, TestChild{objectName: \"child2\"}]\n" +
				"}");
		QQmlEngine engine = new QQmlEngine();
		class PeriodicIncubationController extends QObject implements QQmlIncubationController {
			private final int timer;
			public PeriodicIncubationController() {
				timer = startTimer(16);
			}
			public void stop() {
				killTimer(timer);
				disposeLater();
			}
			protected void timerEvent(QTimerEvent e){
				incubateFor(5);
			}
		};
		PeriodicIncubationController control = new PeriodicIncubationController();
		engine.setIncubationController(control);
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QEventLoop loop = new QEventLoop();
		QQmlIncubator incubator = new QQmlIncubator(QQmlIncubator.IncubationMode.Asynchronous) {
			@Override
			protected void statusChanged(@NonNull Status status) {
				switch(status) {
				case Loading:
					break;
				case Null:
					break;
				case Error:
				case Ready:
					loop.quit();
					break;
				default:
					break;
				}
			}
		};
		component.create(incubator);
		if(incubator.isLoading())
			loop.exec();
		engine.setIncubationController(null);
		control.stop();
		QObject root = incubator.object();
		Assertions.assertInstanceOf(TestObject.class, root);
		TestObject backEnd = (TestObject)root;
//		backEnd.event(new QEvent(QEvent.Type.User));
		Assertions.assertEquals("backend", backEnd.objectName());
		backEnd.setUserName("test");
		Assertions.assertEquals("test", backEnd.userName());
		Assertions.assertEquals("test", backEnd.userName2());
		Assertions.assertEquals(2, backEnd._testChildren.size());
		Assertions.assertEquals("child1", backEnd._testChildren.get(0).objectName());
		Assertions.assertEquals("child1", backEnd.testChildren().at(0).objectName());
		Assertions.assertEquals("child2", backEnd._testChildren.get(1).objectName());
		Assertions.assertEquals("child2", backEnd.testChildren().at(1).objectName());
		Assertions.assertEquals(id, QtQml.qmlTypeId("io.qt.test", 1, 0, "TestObject"));
	}
	
	@org.junit.jupiter.api.Test
    public void testObjectOwnership() {
		QJSEngine engine = new QJSEngine();
		QObject testObject = new QObject();
		QObject scriptValueObject = new QObject();
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(testObject));
        Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(testObject));
		QJSValue jsValue = engine.newQObject(testObject);
        Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaScriptOwnership, QJSEngine.objectOwnership(testObject));
		Assertions.assertTrue(General.internalAccess.isCppOwnership(testObject));
        Assertions.assertTrue(jsValue.isQObject());
        Assertions.assertEquals(testObject, jsValue.toQObject());
        jsValue = engine.toScriptValue(scriptValueObject);
        Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(scriptValueObject));
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(scriptValueObject));
        Assertions.assertTrue(jsValue.isQObject());
        Assertions.assertEquals(scriptValueObject, jsValue.toQObject());
        engine.dispose();
        Assertions.assertTrue(testObject.isDisposed());
        Assertions.assertFalse(scriptValueObject.isDisposed());
        engine = new QJSEngine();
        testObject = new QObject();
        QJSEngine.setObjectOwnership(testObject, QJSEngine.ObjectOwnership.JavaOwnership);
        jsValue = engine.newQObject(testObject);
        Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(testObject));
        Assertions.assertTrue(General.internalAccess.isJavaOwnership(testObject));
        engine.dispose();
        Assertions.assertFalse(testObject.isDisposed());
	}
	
	public static class JavaObject extends QObject{
    	public static final @NonNull QMetaObject staticMetaObject = QMetaObject.forType(JavaObject.class);
    	@QtInvokable
		public JavaObject() {
			super();
			QJSEngine.setObjectOwnership(this, QJSEngine.ObjectOwnership.JavaOwnership);
		}
    	@QtInvokable
    	public SubQObject createSubQObject(int i, boolean b, String s) {
    		return new SubQObject(i, b, s);
    	}
    	@QtInvokable
    	public SubQObject returnNull() {
    		return null;
    	}
	}
	
	@org.junit.jupiter.api.Test
    public void testObjectConstruction() {
		QJSEngine engine = new QJSEngine();
		engine.globalObject().setProperty("SubQObject", engine.newQMetaObject(SubQObject.staticMetaObject));
		engine.globalObject().setProperty("SubQObject2", engine.newQMetaObject(SubQObject2.staticMetaObject));
		engine.globalObject().setProperty("JavaObject", engine.newQMetaObject(JavaObject.staticMetaObject));
		QJSValue result = engine.evaluate("subObject = new SubQObject(1,false,'test')");
		Assertions.assertTrue(result.isQObject());
		Assertions.assertInstanceOf(SubQObject.class, result.toQObject());
		SubQObject so = (SubQObject)result.toQObject();
		Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaScriptOwnership, QJSEngine.objectOwnership(so));
		Assertions.assertTrue(General.internalAccess.isCppOwnership(so));
		result = engine.evaluate("new SubQObject2(2,false,'test2', 2., subObject)");
		Assertions.assertTrue(result.isQObject());
		Assertions.assertInstanceOf(SubQObject2.class, result.toQObject());
		SubQObject2 so1 = (SubQObject2)result.toQObject();
		Assertions.assertEquals(so, result.toQObject().parent());
		result = engine.evaluate("javaObject = new JavaObject()");
		Assertions.assertTrue(result.isQObject());
		Assertions.assertInstanceOf(JavaObject.class, result.toQObject());
		JavaObject jo = (JavaObject)result.toQObject();
		Assertions.assertNull(jo.parent());
		Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(jo));
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(jo));
		result = engine.evaluate("javaObject.createSubQObject(2,false,'script-created')");
		Assertions.assertTrue(result.isQObject());
		Assertions.assertInstanceOf(SubQObject.class, result.toQObject());
		SubQObject so2 = (SubQObject)result.toQObject();
		Assertions.assertNull(so2.parent());
		Assertions.assertEquals("script-created", so2.s());
		Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaScriptOwnership, QJSEngine.objectOwnership(so2));
		Assertions.assertTrue(General.internalAccess.isCppOwnership(so2));
		result = engine.evaluate("javaObject.returnNull()");
		Assertions.assertTrue(result.isNull());
		result = engine.evaluate("javaObject.createSubQObject(1,false,'for java')");
		Assertions.assertTrue(result.isQObject());
		Assertions.assertInstanceOf(SubQObject.class, result.toQObject());
		SubQObject so3 = (SubQObject)result.toQObject();
		Assertions.assertNull(so3.parent());
		Assertions.assertEquals("for java", so3.s());
		Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaScriptOwnership, QJSEngine.objectOwnership(so3));
		Assertions.assertTrue(General.internalAccess.isCppOwnership(so3));
		QJSEngine.setObjectOwnership(so3, QJSEngine.ObjectOwnership.JavaOwnership);
		Assertions.assertEquals(QJSEngine.ObjectOwnership.JavaOwnership, QJSEngine.objectOwnership(so3));
		Assertions.assertTrue(General.internalAccess.isJavaOwnership(so3));
		engine.dispose();
		Assertions.assertTrue(so2.isDisposed());
		Assertions.assertFalse(jo.isDisposed());
		Assertions.assertTrue(so1.isDisposed());
		Assertions.assertTrue(so.isDisposed());
		Assertions.assertFalse(so3.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInConstructor_QmlComponent() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create();
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInConstructor_QQmlIncubationController_incubateWhile() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlIncubator incubator = new QQmlIncubator(QQmlIncubator.IncubationMode.Asynchronous);
		QQmlEngine engine = new QQmlEngine();
		QQmlIncubationController incubationController = new QQmlIncubationController.Impl();
		engine.setIncubationController(incubationController);
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create(incubator);
			QQmlIncubationController.WhileFlag flag = new QQmlIncubationController.WhileFlag();
			incubationController.incubateWhile(flag);
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInConstructor_QQmlIncubationController_incubateFor() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlIncubator incubator = new QQmlIncubator(QQmlIncubator.IncubationMode.Asynchronous);
		QQmlEngine engine = new QQmlEngine();
		QQmlIncubationController incubationController = new QQmlIncubationController.Impl();
		engine.setIncubationController(incubationController);
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create(incubator);
			incubationController.incubateFor(10);
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInConstructor_QQmlIncubator_forceCompletion() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlIncubator incubator = new QQmlIncubator(QQmlIncubator.IncubationMode.Asynchronous);
		QQmlEngine engine = new QQmlEngine();
		QQmlIncubationController incubationController = new QQmlIncubationController.Impl();
		engine.setIncubationController(incubationController);
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create(incubator);
			incubator.forceCompletion();
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInConstructor_QmlApplicationEngine() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlApplicationEngine engine = new QQmlApplicationEngine();
		try {
			engine.loadData(data);
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInBinding_QmlComponent() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn3.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" +
				"    exn: 'x'\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create();
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Throwable e) {
			Assertions.assertEquals(TestException.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInInterface_QmlComponent() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn2.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		try {
			component.create();
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Error e) {
			assertEquals("Cannot initialize interface io.qt.autotests.generated.TestInterface without arguments. Please use the private constructor and QtUtilities.initializeNativeObject(object, arguments...) instead.", e.getMessage());
		} catch (Throwable e) {
			Assertions.assertEquals(Error.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testExceptionInInterface_QuickView() {
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestObjectExn2.class, "io.qt.test", 1, 0, "TestObject");
		QQuickView component = new QQuickView();
		try {
			component.setSource("qrc:/io/qt/autotests/qml/TestExn.qml");
			Assertions.fail("Error expected to be thrown");
		} catch (AssertionError e) {
			throw e;
		} catch (Error e) {
			assertEquals("Cannot initialize interface io.qt.autotests.generated.TestInterface without arguments. Please use the private constructor and QtUtilities.initializeNativeObject(object, arguments...) instead.", e.getMessage());
		} catch (Throwable e) {
			Assertions.assertEquals(Error.class, e.getClass(), e.getMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testMultiInheritance_QuickView() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestMultiInheritanceObject.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: test\n" + 
				"}");
		QQuickItem parent = new QQuickItem();
		TestMultiInheritanceObject.defaultParent = parent;
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject object = component.create();
		Assertions.assertInstanceOf(TestMultiInheritanceObject.class, object);
		Assertions.assertEquals(parent, object.parent());
		parent.dispose();
	}
	
	@org.junit.jupiter.api.Test
    public void run_testDefaultProperty() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterExtendedType(TestObject.class, TestObjectExtension.class, "io.qt.test", 1, 0, "TestObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    TestChild{objectName: \"child1\"}\n" + 
				"	 TestChild{objectName: \"child2\"}\n" + 
				"    id: backend\n" + 
				"    objectName: \"backend\"\n" +
				"    onUserNameChanged: userName2 = userName\n" +
				"	 testColor: \"blue\"\n" +
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(TestObject.class, root);
		TestObject backEnd = (TestObject)root;
		Assertions.assertEquals(2, backEnd._testChildren.size());
		Assertions.assertEquals("child1", backEnd._testChildren.get(0).objectName());
		Assertions.assertEquals("child1", backEnd.testChildren().at(0).objectName());
		Assertions.assertEquals("child2", backEnd._testChildren.get(1).objectName());
		Assertions.assertEquals("child2", backEnd.testChildren().at(1).objectName());
		Assertions.assertInstanceOf(TestObjectExtension.class, backEnd.children().at(0));
		TestObjectExtension ext = (TestObjectExtension)backEnd.children().at(0);
		Assertions.assertEquals(new QColor(Qt.GlobalColor.blue), ext.testColor());
		Assertions.assertEquals("backend", backEnd.objectName());
		backEnd.setUserName("test");
		Assertions.assertEquals("test", backEnd.userName());
		Assertions.assertEquals("test", backEnd.userName2());
	}
	
	@org.junit.jupiter.api.Test
    public void run_testUnmatchingListAssignment() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QQmlEngine engine = new QQmlEngine();
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: backend\n" + 
				"    testChildren: [Item{}]\n" +
				"}");
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Error, component.status());
		Assertions.assertTrue(component.errorString().trim().contains("Cannot assign object ") && component.errorString().trim().contains("list property \"testChildren\""), component.errorString());
	}
	
	@org.junit.jupiter.api.Test
    public void run_testUnmatchingListAssignment2() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QQmlEngine engine = new QQmlEngine();
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"TestObject {\n" + 
				"    id: backend\n" + 
				"    testItems: [TestChild{}]\n" +
				"}");
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Error, component.status());
		Assertions.assertTrue(component.errorString().trim().contains("Cannot assign object ") && component.errorString().trim().contains("list property \"testItems\""), component.errorString());
	}
	
	@org.junit.jupiter.api.Test
    public void run_testExposingProperties() {
		QtQml.qmlClearTypeRegistrations();
		class Msg extends QObject
		{
		    @QtPropertyWriter(name="author")
		    public void setAuthor(String a) {
		        if (!Objects.equals(author,a)) {
		            author = a;
		            authorChanged.emit();
		        }
		    }
		    @QtPropertyReader(name="author")
		    String author(){
		        return author;
		    }
		    @QtPropertyNotify(name="author")
		    public final Signal0 authorChanged = new Signal0();
		    private String author = "test";
		}
		
		Msg msg = new Msg();
		Assertions.assertEquals(msg.authorChanged, msg.metaObject().property("author").notifySignal(msg));
		QQmlEngine engine = new QQmlEngine();
		engine.rootContext().setContextProperty("msg", msg);
		QByteArray data = new QByteArray("import QtQuick 2.0\n" + 
				"Text {\n" + 
				"    text: msg.author\n" + 
				"}");
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(QQuickItem.class, root);
		QQuickItem textItem = (QQuickItem)root;
		Assertions.assertEquals("test", textItem.property("text"));
		msg.setAuthor("author");
		Assertions.assertEquals("author", textItem.property("text"));
	}
	
	static class MessageBody extends QObject
	{
		MessageBody(QPrivateConstructor dc) {
			super(dc);
		}
		@QtPropertyWriter(name="text")
	    public void setText(String a) {
	        if (!Objects.equals(text,a)) {
	        	text = a;
	            textChanged.emit();
	        }
	    }
	    @QtPropertyReader(name="text")
	    String text(){
	        return text;
	    }
	    @QtPropertyNotify(name="text")
	    public final Signal0 textChanged = new Signal0();
	    private String text = "test";
	}
	
	static class MessageAuthor extends QObject
	{
		MessageAuthor(QPrivateConstructor dc) {
			super(dc);
		}
		private MessageAuthor(QObject parent) {
			super(parent);
		}
		@QtPropertyWriter(name="name")
	    public void setName(String a) {
	        if (!Objects.equals(name,a)) {
	        	name = a;
	        	nameChanged.emit();
	        }
	    }
		@QtPropertyWriter(name="email")
	    public void setEmail(String a) {
	        if (!Objects.equals(email,a)) {
	        	email = a;
	        	emailChanged.emit();
	        }
	    }
	    @QtPropertyReader(name="name")
	    public String name(){
	        return name;
	    }
	    @QtPropertyReader(name="email")
	    public String email(){
	        return email;
	    }
	    @QtPropertyNotify(name="name")
	    public final Signal0 nameChanged = new Signal0();
	    @QtPropertyNotify(name="email")
	    public final Signal0 emailChanged = new Signal0();
	    private String name = "";
	    private String email = "";
	}
	
	static class Message extends QObject
	{
	    private Message(QtConstructInPlace dc) {
			super((QPrivateConstructor)null);
			dc.initialize(this);
			author = new MessageAuthor(this);
		}
		@QtPropertyWriter(name="body")
	    public void setBody(MessageBody a) {
	        if (!Objects.equals(body,a)) {
	            body = a;
	            bodyChanged.emit();
	        }
	    }
	    @QtPropertyReader(name="body")
	    public MessageBody body(){
	        return body;
	    }
	    @QtPropertyReader(name="author")
		public MessageAuthor author() {
			return author;
		}
	    @QtPropertyNotify(name="body")
	    public final Signal0 bodyChanged = new Signal0();
	    private MessageBody body;
	    private MessageAuthor author;
	}
	
	static class MessageBoard extends QObject
	{
		public final Signal1<String> signalOnChanged = new Signal1<>();
		
		{
			signalOnChanged.connect(s->receivedText = s);
		}
		
		@QtPropertyReader(name="messages")
	    public QQmlListProperty<Message> messages() {
	    	return new QQmlListProperty<>(this, m_messages);
	    }

	    QList<Message> m_messages = new QList<>(Message.class);
		
		boolean hasReceived;
		String receivedText;
		
		public void slotOnChanged() {
			hasReceived = true;
		}
	}
	
	static class Singleton extends QObject{

		public Singleton() {
			super();
		}
		
		@QtPropertyReader(name="text")
	    public String text() {
	    	return "Hello, world!";
	    }
		
		@QtPropertyNotify(name="text")
		public final Signal1<String> textChanged = new Signal1<>();
	}
	
	@org.junit.jupiter.api.Test
    public void run_testPropertieswithObjectTypes() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterUncreatableType(MessageAuthor.class, "io.qt.test", 1, 0, "MessageAuthor", "");
		QtQml.qmlRegisterType(MessageBody.class, "io.qt.test", 1, 0, "MessageBody");
		QtQml.qmlRegisterType(Message.class, "io.qt.test", 1, 0, "Message");
		AtomicBoolean singletonCreated = new AtomicBoolean();
		QtQml.ObjectCallback objectCallback;
		int singletonId = QtQml.qmlRegisterSingletonType(Singleton.class, "io.qt.test", 1, 0, "TextSource", objectCallback = (QQmlEngine qmlEngine, QJSEngine jsEngine)->{
			singletonCreated.set(true);
			return new Singleton();
		});
		QtQml.ValueCallback valueCallback;
		QtQml.qmlRegisterSingletonType("io.qt.test", 1, 0, "AuthorSource", valueCallback = (QQmlEngine qmlEngine, QJSEngine jsEngine)->{
			QJSValue example = jsEngine.newObject();
		    example.setProperty("email", new QJSValue("alexandra@mail.com"));
		    example.setProperty("name", new QJSValue("Alexandra"));
			return example;
		});
		
		MessageBoard messageBoard = new MessageBoard();
		
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"Message {\n" + 
				"    body: MessageBody {\n" + 
				"        text: TextSource.text\n" + 
				"        onTextChanged: {messageBoard.slotOnChanged(); messageBoard.signalOnChanged(text); }\n" +
				"    }\n" + 
				"    author.name: AuthorSource.name\n" + 
				"    author.email: AuthorSource.email\n" +  
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		engine.rootContext().setContextProperty("messageBoard", messageBoard);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(Message.class, root);
		Message message = (Message)root;
		Assertions.assertInstanceOf(MessageBody.class, message.body());
		Assertions.assertEquals("Hello, world!", message.body().text());
		messageBoard.hasReceived = false;
		messageBoard.receivedText = null;
		message.body().setText("newBody");
		Assertions.assertTrue(messageBoard.hasReceived);
		Assertions.assertEquals("newBody", messageBoard.receivedText);
		Assertions.assertInstanceOf(MessageAuthor.class, new QQmlProperty(message, "author").read());
		Assertions.assertEquals("Alexandra", message.author().name());
		Assertions.assertEquals("alexandra@mail.com", message.author().email());
		Assertions.assertTrue(singletonCreated.get());
		objectCallback.dispose();
		valueCallback.dispose();
		QObject singleton = engine.singletonInstance(QObject.class, singletonId);
		Assertions.assertNotNull(singleton);
		singleton = engine.singletonInstance(QQuickItem.class, singletonId);
		Assertions.assertNull(singleton);
		singleton = engine.singletonInstance(Singleton.class, singletonId);
		Assertions.assertNotNull(singleton);
	}
	
	@org.junit.jupiter.api.Test
    public void run_testSingletonInstance() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterUncreatableType(MessageAuthor.class, "io.qt.test", 1, 0, "MessageAuthor", "");
		QtQml.qmlRegisterType(MessageBody.class, "io.qt.test", 1, 0, "MessageBody");
		QtQml.qmlRegisterType(Message.class, "io.qt.test", 1, 0, "Message");
		Singleton s = new Singleton();
		QtQml.qmlRegisterSingletonInstance("io.qt.test", 1, 0, "TextSource", s);
		QtQml.ValueCallback valueCallback;
		QtQml.qmlRegisterSingletonType("io.qt.test", 1, 0, "AuthorSource", valueCallback = (QQmlEngine qmlEngine, QJSEngine jsEngine)->{
			QJSValue example = jsEngine.newObject();
		    example.setProperty("email", new QJSValue("alexandra@mail.com"));
		    example.setProperty("name", new QJSValue("Alexandra"));
			return example;
		});
		
		MessageBoard messageBoard = new MessageBoard();
		
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"Message {\n" + 
				"    body: MessageBody {\n" + 
				"        text: TextSource.text\n" + 
				"        onTextChanged: {messageBoard.slotOnChanged(); messageBoard.signalOnChanged(text); }\n" +
				"    }\n" + 
				"    author.name: AuthorSource.name\n" + 
				"    author.email: AuthorSource.email\n" +  
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		engine.rootContext().setContextProperty("messageBoard", messageBoard);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(Message.class, root);
		Message message = (Message)root;
		Assertions.assertInstanceOf(MessageBody.class, message.body());
		Assertions.assertEquals("Hello, world!", message.body().text());
		messageBoard.hasReceived = false;
		messageBoard.receivedText = null;
		message.body().setText("newBody");
		Assertions.assertTrue(messageBoard.hasReceived);
		Assertions.assertEquals("newBody", messageBoard.receivedText);
		Assertions.assertInstanceOf(MessageAuthor.class, new QQmlProperty(message, "author").read());
		Assertions.assertEquals("Alexandra", message.author().name());
		Assertions.assertEquals("alexandra@mail.com", message.author().email());
		valueCallback.dispose();
		engine.dispose();
	}
	
	@org.junit.jupiter.api.Test
    public void run_testJavaSignalQMLConnection() {
		QtQml.qmlClearTypeRegistrations();
		class SingletonObject extends QObject{
			public final Signal1<String> textChanged = new Signal1<>();
		}
		SingletonObject singleton = new SingletonObject();
		boolean[] disposed = {false};
		QtUtilities.getSignalOnDispose(singleton).connect(()->{
			disposed[0] = true;
		});
		WeakReference<QObject> weakSingleton = new WeakReference<>(singleton);
		QtQml.qmlRegisterSingletonInstance("signal.test", 1, 0, "Singleton", singleton);
		QByteArray data = new QByteArray("import QtQuick 2.0\n" + 
				"import signal.test 1.0\n" + 
				"Item {\n" + 
				"    property string receivedText\n" + 
				"    Connections {\n" + 
				"        target: Singleton\n" + 
				"        function onTextChanged(text) {receivedText = text;}\n" +
				"    }\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertEquals("", root.property("receivedText"));
		singleton.textChanged.emit("TEST");
		Assertions.assertEquals("TEST", root.property("receivedText"));
		singleton = null;
		for (int i = 0; i < 30; i++) {
			ApplicationInitializer.runGC();
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			Assertions.assertNotNull(weakSingleton.get());
		}
		Assertions.assertFalse(disposed[0]);
		component.dispose();
		engine.dispose();
		QtQml.qmlClearTypeRegistrations();
		for (int i = 0; i < 30; i++) {
			ApplicationInitializer.runGC();
			QApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		}
		Assertions.assertNull(weakSingleton.get());
		Assertions.assertTrue(disposed[0]);
	}
	
	@org.junit.jupiter.api.Test
    public void run_testClearTypeRegistrations() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QtQml.qmlClearTypeRegistrations();
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"TestObject {\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Error, component.status());
		Assertions.assertTrue(component.errorString().contains("module \"io.qt.test\" is not installed"), component.errorString());
	}
	
	@org.junit.jupiter.api.Test
    public void run_testRegisterTypeNotAvailable() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterTypeNotAvailable("io.qt.test", 1, 0, "TestObject", "not available");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"TestObject {\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Error, component.status());
		Assertions.assertEquals(1, component.errors().size(), "No Errors");
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		engine = new QQmlEngine();
		component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(TestObject.class, root);
	}
	
	static class AttachTest extends QObject{

		AttachTest(QPrivateConstructor dc) {
			super(dc);
		}
		
		@NativeAccess
		private static AttachedType qmlAttachedProperties(QObject object){
			return new AttachedType(object);
		}
	}
	
	public static class AttachedType extends QObject{

		public AttachedType(QObject parent) {
			super(parent);
		}
		
		private int attached;

	    @QtPropertyReader(name="attached")
		public int getAttached() {
			return attached;
		}

	    @QtPropertyWriter(name="attached")
		public void setAttached(int attached) {
			this.attached = attached;
		}
	}
	
	@org.junit.jupiter.api.Test
    public void run_testProvidingAttachedProperties() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(TestObject.class, "io.qt.test", 1, 0, "TestObject");
		QtQml.qmlRegisterType(AttachTest.class, "io.qt.test", 1, 0, "AttachTest");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"TestObject {\n" + 
				"    AttachTest.attached: 5\n" +
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(TestObject.class, root);
		QObject attached = QtQml.qmlAttachedPropertiesObject(AttachTest.class, root);
		Assertions.assertInstanceOf(AttachedType.class, attached);
		Assertions.assertEquals(5, ((AttachedType)attached).attached);
	}
	
	@org.junit.jupiter.api.Test
    public void run_testRegisterUncreatableClass() {
		class Uncreatable extends QObject{}
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterUncreatableType(Uncreatable.class, "io.qt.test", 1, 0, "Uncreatable", "not creatable");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"Uncreatable {\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Error, component.status());
		Assertions.assertEquals(1, component.errors().size(), "No Errors");
	}
	
	static class RandomNumberGenerator extends QObject implements QQmlPropertyValueSource
	{
		static RandomNumberGenerator instance;
	    RandomNumberGenerator(QtConstructInPlace dc)
				throws IllegalAccessException {
			super((QPrivateConstructor)null);
			dc.initialize(this);
			instance = this;
		}

		@QtPropertyNotify(name="maxValue")
	    public final Signal0 maxValueChanged = new Signal0();
	    
		public RandomNumberGenerator(QObject parent){
			super(parent);
	    }
		
	    @QtPropertyReader(name="maxValue")
	    public int maxValue() {return m_maxValue;}
	    @QtPropertyWriter(name="maxValue")
	    public void setMaxValue(int maxValue) { if(Objects.equals(this.m_maxValue, maxValue)){ this.m_maxValue = maxValue; maxValueChanged.emit(); } }

	    public void setTarget(QQmlProperty prop) {
	    	m_targetProperty = prop; updateProperty();
    	}

	    void updateProperty() {
	        m_targetProperty.write(lastNumber = random.nextInt(m_maxValue));
	    }

	    private Random random = new Random();
	    private QQmlProperty m_targetProperty = new QQmlProperty();
//	    private io.qt.core.QTimer m_timer = new io.qt.core.QTimer(); {
//			m_timer.timeout.connect(this::updateProperty);
//	        m_timer.start(500);
//		}
	    
	    private int m_maxValue = 100;
	    private int lastNumber;
	};
	
	static class PropertyValueSourceTest extends QObject{
		
		PropertyValueSourceTest(QPrivateConstructor dc) {
			super(dc);
		}
		
		private int number = -1;
		
		@QtPropertyWriter(name="number")
	    public void setNumber(int number) {
			this.number = number;
		}

		@QtPropertyReader(name="number")
	    public int number() {return number;}
	}
	
	@org.junit.jupiter.api.Test
    public void run_testPropertyValueSource() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(RandomNumberGenerator.class, "io.qt.test", 1, 0, "RandomNumberGenerator");
		QtQml.qmlRegisterType(TestChild.class, "io.qt.test", 1, 0, "TestChild");
		QtQml.qmlRegisterType(PropertyValueSourceTest.class, "io.qt.test", 1, 0, "PropertyValueSourceTest");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"PropertyValueSourceTest {\n" + 
				"    RandomNumberGenerator on number { maxValue: 300 }\n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject root = component.create();
		Assertions.assertInstanceOf(PropertyValueSourceTest.class, root);
		PropertyValueSourceTest source = (PropertyValueSourceTest)root;
		Assertions.assertNotNull(RandomNumberGenerator.instance);
		Assertions.assertTrue(source.number>=0);
		Assertions.assertTrue(source.number<300);
		Assertions.assertEquals(RandomNumberGenerator.instance.lastNumber, source.number);
//		Assert.assertEquals(new QColor(Qt.GlobalColor.blue), ext.testColor());
	}
	
	@org.junit.jupiter.api.Test
    public void run_testQmlSignal() throws Exception {
		QtQml.qmlClearTypeRegistrations();
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.loadUrl("qrc:/io/qt/autotests/qml/RectangleMethodAndSignal.qml");
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QQuickItem item = component.create(QQuickItem.class);
//		item.metaObject().methods().forEach(m->System.out.println(m.methodSignature() + " = " + m.cppMethodSignature()));
		QMetaMethod method = item.metaObject().method("testRectangleSignal", QQuickItem.class);
		Object[] signalResult = {null};
		((QMetaObject.AbstractPrivateSignal1<?>)method.toSignal(item)).connect(r -> signalResult[0] = r);
		QQuickItem prop = new QQuickItem();
		signalResult[0] = null;
		assertThrows(IllegalArgumentException.class, () -> method.invoke(item, prop));
		assertTrue(true);
		assertNull(signalResult[0]);
		assertFalse(item.setProperty("rectangleProperty", prop));
		QQuickItem rectangleProperty = (QQuickItem)item.property("rectangleProperty");
		assertNotNull(rectangleProperty);
		signalResult[0] = null;
		method.invoke(item, rectangleProperty);
		assertEquals(rectangleProperty, signalResult[0]);
		
		prop.dispose();
		assertThrows(QNoNativeResourcesException.class, () -> item.setProperty("rectangleProperty", prop));
		assertTrue(true);
		signalResult[0] = null;
		assertThrows(QNoNativeResourcesException.class, () -> method.invoke(item, prop));
		assertTrue(true);
		assertNull(signalResult[0]);
		
		assertEquals(0, item.property("testProperty"));
		QQmlProperty property = new QQmlProperty(item, "testProperty");
		AtomicBoolean propertySignalFired = new AtomicBoolean();
		AtomicBoolean slotInvoked = new AtomicBoolean();
		class MyObject extends QObject{
			final Signal0 propertySignal = new Signal0();
			{
				propertySignal.connect(()->propertySignalFired.set(true));
			}
			@SuppressWarnings("unused")
			void slot() {
				slotInvoked.set(true);
			}
		}
		MyObject receiver = new MyObject();
		Assertions.assertTrue(property.connectNotifySignal(receiver, "propertySignal()"), "connectNotifySignal to propertySignal()");
		Assertions.assertTrue(property.connectNotifySignal(receiver, "slot()"), "connectNotifySignal to slot()");
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testIntSignal", int.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testBoolSignal", boolean.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testRealSignal", double.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testPointSignal", QPointF.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testVarSignal", Object.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testVar2Signal", Object.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testRectangleSignal", QQuickItem.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testStringSignal", String.class));
		Assertions.assertNotNull(QMetaObject.findSignal(item, "testPropertyChanged"));
		AtomicReference<Integer> testIntSignalResult = new AtomicReference<>();
		AtomicReference<Boolean> testBoolSignalResult = new AtomicReference<>();
		AtomicReference<Double> testDoubleSignalResult = new AtomicReference<>();
		AtomicReference<QPointF> testPointSignalResult = new AtomicReference<>();
		AtomicReference<Object> testVarSignalResult = new AtomicReference<>();
		AtomicReference<String> testStringSignalResult = new AtomicReference<>();
		AtomicBoolean testPropertyChangedFired = new AtomicBoolean();
		QMetaObject.findSignal(item, "testIntSignal", int.class).connect(testIntSignalResult::set);
		QMetaObject.findSignal(item, "testBoolSignal", boolean.class).connect(testBoolSignalResult::set);
		QMetaObject.findSignal(item, "testRealSignal", double.class).connect(testDoubleSignalResult::set);
		QMetaObject.findSignal(item, "testPointSignal", QPointF.class).connect(testPointSignalResult::set);
		QMetaObject.findSignal(item, "testVarSignal", Object.class).connect(testVarSignalResult::set);
		QMetaObject.findSignal(item, "testStringSignal", String.class).connect(testStringSignalResult::set);
		QMetaObject.findSignal(item, "testPropertyChanged").connect(()->testPropertyChangedFired.set(true));
		Assertions.assertInstanceOf(QQmlListProperty.class, item.property("children"));
		property.write(50);
		Assertions.assertTrue(propertySignalFired.get(), "propertySignalFired");
		Assertions.assertTrue(slotInvoked.get(), "slotInvoked");
		Assertions.assertEquals(Integer.valueOf(50), testIntSignalResult.get(), "testIntSignal");
		Assertions.assertEquals(50>0, testBoolSignalResult.get(), "testBoolSignal");
		Assertions.assertEquals(Double.valueOf(50), testDoubleSignalResult.get(), "testDoubleSignal");
		Assertions.assertEquals(new QPointF(50, 50), testPointSignalResult.get(), "testPointSignal");
		Assertions.assertEquals("string 50", testStringSignalResult.get(), "testStringSignal");
		Assertions.assertTrue(testPropertyChangedFired.get(), "testPropertyChangedFired");
		Assertions.assertEquals(new QRectF(0, 0, 50, 50), testVarSignalResult.get(), "testVarSignal");

		Assertions.assertNotNull(QMetaObject.findSignal(item, "testFunctionCall", Object.class));
		AtomicReference<Object> testFunctionCallFired = new AtomicReference<>();
		QMetaObject.findSignal(item, "testFunctionCall", Object.class).connect(testFunctionCallFired::set);
		QMetaMethod testFunction = item.metaObject().method("testFunction", Object.class);
		Assertions.assertNotNull(testFunction, "testFunction exists");
		testFunction.invoke(item, 5);
		Assertions.assertEquals(5, testFunctionCallFired.get(), "testFunctionCall");
		testFunction.invoke(item, 5.5);
		Assertions.assertEquals(5.5, testFunctionCallFired.get(), "testFunctionCall");
		testFunction.invoke(item, new QColor(Qt.GlobalColor.darkBlue));
		Assertions.assertEquals(new QColor(Qt.GlobalColor.darkBlue), testFunctionCallFired.get(), "testFunctionCall");
		Runnable r = ()->{};
		testFunction.invoke(item, r);
		Assertions.assertEquals(r, testFunctionCallFired.get(), "testFunctionCall");
		property.isDisposed();
	}
	
	@org.junit.jupiter.api.Test
    public void run_testUnknownEnums() {
		QtQml.qmlClearTypeRegistrations();
		QByteArray data = new QByteArray("import QtQuick 2.11\n" + 
				"TextInput {\n" + 
				"    \n" + 
				"    \n" + 
				"    \n" + 
				"}");
		QQmlEngine engine = new QQmlEngine();
		QQmlComponent component = new QQmlComponent(engine);
		component.setData(data, (QUrl)null);
		Assertions.assertEquals(QQmlComponent.Status.Ready, component.status(), component.errorString().trim());
		Assertions.assertEquals(0, component.errors().size(), component.errorString().trim());
		QObject item = component.create();
		QMetaObject.AbstractPrivateSignal1<io.qt.core.QMetaType.GenericEnumerator> signal = QMetaObject.findSignal(item, "mouseSelectionModeChanged", io.qt.core.QMetaType.GenericEnumerator.class);
		Assertions.assertNotNull(signal);
		List<Object> list = new ArrayList<>();
		signal.connect(i->{
			list.add(i.value());
		});
		item.setProperty("mouseSelectionMode", 1);
		item.setProperty("mouseSelectionMode", 0);
		Assertions.assertEquals(Arrays.asList(1, 0), list);
	}
	
	public static class MultiInterfaceObject extends QObject implements QRunnable, QGraphicsItem
	{
		@NativeAccess
		private MultiInterfaceObject(QPrivateConstructor dc) {
			super(dc);
		}

		@Override
		public QRectF boundingRect() {
			return null;
		}

		@Override
		public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
		}

		@Override
		public void run() {
		}
	};
	
//	@Test
    public void run_testMultiInterfaceDeletion() {
		QtQml.qmlClearTypeRegistrations();
		QtQml.qmlRegisterType(MultiInterfaceObject.class, "io.qt.test", 1, 0, "MultiInterfaceObject");
		QByteArray data = new QByteArray("import io.qt.test 1.0\n" + 
				"import QtQuick 2.0\n" + 
				"MultiInterfaceObject {\n" + 
				"    id: test\n" + 
				"}");
		QQmlComponent component = new QQmlComponent(new QQmlEngine());
		component.setData(data, (QUrl)null);
		MultiInterfaceObject root = component.create(MultiInterfaceObject.class);
		QThread thread = new QThread();
		thread.start();
		QGraphicsScene scene = new QGraphicsScene();
		scene.addItem(root);
		root.moveToThread(thread);
		QThreadPool pool = new QThreadPool();
		pool.start(root);
		QApplication.exec();
	}
	
	@org.junit.jupiter.api.Test
    public void testQVariantMethod() {
		QtQml.qmlClearTypeRegistrations();
		QByteArray data = new QByteArray("import QtQuick 2.15\n" + 
				"Item {\n" + 
				"    property variant data\n" + 
				"    function test(s){data = s; return s;}\n" + 
				"}");
		QQmlApplicationEngine engine = new QQmlApplicationEngine();
		engine.loadData(data);
		QObject object = engine.rootObjects().first();
		Object result = QMetaObject.invokeMethod(object, "test(java.lang.Object)", "TEST1");
		assertEquals("TEST1", object.property("data"));
		assertEquals("TEST1", result);
		result = QMetaObject.invokeMethod(object, "test(Object)", "TEST2");
		assertEquals("TEST2", object.property("data"));
		assertEquals("TEST2", result);
		result = QMetaObject.invokeMethod(object, "test(QVariant)", "TEST3");
		assertEquals("TEST3", object.property("data"));
		assertEquals("TEST3", result);
		result = QMetaObject.invokeMethod(object, "test", "TEST4");
		assertEquals("TEST4", object.property("data"));
		assertEquals("TEST4", result);
		result = QMetaObject.invokeMethod(object, "test", (Object)null);
		assertNull(object.property("data"));
		assertNull(result);
		result = QMetaObject.invokeMethod(object, "test", 123);
		assertEquals(123, object.property("data"));
		assertEquals(123, result);
	}
	
//	@Test
    public void testQmlSignals() {
		QtQml.qmlClearTypeRegistrations();
		QByteArray data = new QByteArray("import QtQuick 2.15\n" + 
				"Item {\n" + 
				"    signal test(enumeration o)\n" + 
				"    function callTest(o){test(o);}\n" + 
				"}");
		QQmlApplicationEngine engine = new QQmlApplicationEngine();
		engine.warnings.connect(list->list.forEach(System.out::println));
		engine.loadData(data);
		@SuppressWarnings("unused")
		QObject object = engine.rootObjects().first();
	}
    
    @org.junit.jupiter.api.Test
    public void testSetContextProperty() throws InterruptedException {
    	QQmlEngine engine = new QQmlEngine();
    	AtomicBoolean deleted2 = new AtomicBoolean();
    	engine.rootContext().setContextProperty("context", new QObject() {
    		{
    			destroyed.connect(()->deleted2.set(true));
    		}
    	});
    	for (int i = 0; i < 20; i++) {
			ApplicationInitializer.runGC();
			QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			QCoreApplication.processEvents();
			Thread.yield();
			Thread.sleep(100);
		}
    	Assertions.assertFalse(deleted2.get(), "ContextProperty deleted");
    	engine.dispose();
    }
    
    @org.junit.jupiter.api.Test
    public void testSetContextObject() throws InterruptedException {
    	QQmlEngine engine = new QQmlEngine();
    	AtomicBoolean deleted1 = new AtomicBoolean();
    	engine.rootContext().setContextObject(new QObject() {
    		{
    			destroyed.connect(()->deleted1.set(true));
    		}
    	});
    	for (int i = 0; i < 20; i++) {
			ApplicationInitializer.runGC();
			QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			QCoreApplication.processEvents();
			Thread.yield();
			Thread.sleep(100);
		}
    	Assertions.assertFalse(deleted1.get(), "ContextObject deleted");
    	engine.dispose();
    }
}
