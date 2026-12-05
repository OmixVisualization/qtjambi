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

import static io.qt.autotests.generated.ContainerFactory.*;

import java.util.*;
import java.util.concurrent.atomic.*;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeEach;

import io.qt.*;
import io.qt.autotests.generated.*;
import static io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.*;
import static org.junit.jupiter.api.Assertions.*;

import io.qt.internal.*;
import io.qt.core.*;
import io.qt.gui.*;
import io.qt.widgets.*;

@QtApplication(AppType.QApplication)
public class TestInterfaces extends ApplicationInitializer {
	
	
	static class GraphicsItem implements QPaintDevice, QGraphicsItem{
		@SuppressWarnings("unused")
		private final QGraphicsItem.MemberAccess __qt_methodAccess_QGraphicsItem = QGraphicsItem.MemberAccess.of(this);
		private final QPaintDevice.MemberAccess __qt_methodAccess_QPaintDevice = QPaintDevice.MemberAccess.of(this);
		
		public GraphicsItem() {
			super();
		}
		
		@QtUninvokable
	    protected int metric(io.qt.gui.QPaintDevice.PaintDeviceMetric metric){
	        return __qt_methodAccess_QPaintDevice.metric(metric);
	    }
		
		@Override
		public QPaintEngine paintEngine() {
			return new QPaintEngine() {
				
				@Override
				public void updateState(QPaintEngineState state) {
					
				}
				
				@Override
				public Type type() {
					return Type.User;
				}
				
				@Override
				public boolean end() {
					return false;
				}
				
				@Override
				public void drawPixmap(QRectF r, QPixmap pm, QRectF sr) {
				}
				
				@Override
				public boolean begin(QPaintDevice pdev) {
					return false;
				}
			};
		}

		public final AtomicBoolean painted = new AtomicBoolean();

		@Override
		public QRectF boundingRect() {
			return new QRectF(-20, -20, 40, 40);
		}

		@Override
		public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
			painted.set(true);
		}

		@Override
		public QPainterPath shape() {
			QPainterPath path = new QPainterPath();
			path.addRect(boundingRect());
			return path;
		}
	}
	
	@BeforeEach
    public void setUp() {
	}
	
	@AfterEach
    public void tearDown() {
	}
	
	@org.junit.jupiter.api.Test
    public void testSubClassTheSubClass() {
		GraphicsItem item = new GraphicsItem(){};
		item.metric(io.qt.gui.QPaintDevice.PaintDeviceMetric.PdmDepth);
	}
	
	@org.junit.jupiter.api.Test
    public void testInterface() {
		UnitTestInitializer.assumeNoArm32Translation("Showing a QGraphicsView");
		Assumptions.assumeTrue(QGuiApplication.primaryScreen()!=null, "A screen is required to create a window.");
		AtomicInteger disposed = new AtomicInteger();
		GraphicsItem item = new GraphicsItem();
		QtUtilities.getSignalOnDispose(item).connect(disposed::incrementAndGet);
		QGraphicsScene scene = new QGraphicsScene();
		scene.addItem(item);
		QGraphicsView view = new QGraphicsView();
		view.setScene(scene);
		scene.setParent(view);
		view.show();
		scene.update();
		QEventLoop loop = new QEventLoop();
		QTimer.singleShot(1000, ()->{
			QThread.create(()->{
				item.dispose();
			}).start();
		});
		QTimer.singleShot(3000, loop::quit);
		loop.exec();
		view.hide();
		Assertions.assertTrue(item.painted.get());
		Assertions.assertEquals(1, disposed.get());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_MissingVirtualOverriding() {
		assertThrows(QMissingVirtualOverridingException.class, () -> {
			NameSpace.NameSpace2.NameSpace3.InterfaceA iface = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
				@Override
				public InterfaceA fooBar(InterfaceA arg__1) {
					return null;
				}

				@Override
				public ObjectD fooBar2(ObjectC arg__1) {
					return null;
				}
			};
			iface.publicFinal();
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_custom_inline_interface_implementation() {
		QGraphicsItem item = new QGraphicsItem(){
			@Override
			public QRectF boundingRect() {
				return shape().boundingRect();
			}

			@Override
			public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
			}
			@Override
			public QPainterPath shape() {
				QPainterPath path = new QPainterPath();
				return path;
			}
			
			{
				// should be allowed
				QGraphicsItem.MemberAccess.of(this);
			}
		};
		Assertions.assertFalse(item.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_illegal_MemberAccess_from_outside() {
		assertThrows(RuntimeException.class, () -> {
			QGraphicsItem item = new QGraphicsItem(){
				@Override
				public QRectF boundingRect() {
					return shape().boundingRect();
				}

				@Override
				public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
				}

				@Override
				public QPainterPath shape() {
					QPainterPath path = new QPainterPath();
					return path;
				}
			};
			// expected to throw exception
			QGraphicsItem.MemberAccess.of(item);
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_illegal_MemberAccess_from_Impl_class() {
		assertThrows(RuntimeException.class, () -> {
			QGraphicsItem item = new QGraphicsItem.Impl(){
				@Override
				public QRectF boundingRect() {
					return shape().boundingRect();
				}

				@Override
				public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
				}

				@Override
				public QPainterPath shape() {
					QPainterPath path = new QPainterPath();
					return path;
				}

				{
					// expected to throw exception
					QGraphicsItem.MemberAccess.of(this);
				}
			};
			Assertions.assertNotNull(item);
		});
	}
	
	private static class Incombinable extends QColor implements QAbstractUndoItem{
		@Override
		public void redo() {
		}

		@Override
		public void undo() {
		}
	}
	
	private static class InconstructibleSurfaceObject extends QEvent implements QSurface{
		InconstructibleSurfaceObject() {
			super((QPrivateConstructor)null);
			QtUtilities.initializeNativeObject(this, 
					QtArgument.begin(  QEvent.class).add(CustomTypeInconstructible.customType));
		}

		@Override
		public QSurfaceFormat format() {
			return null;
		}

		@Override
		public QSize size() {
			return null;
		}

		@Override
		public SurfaceType surfaceType() {
			return null;
		}
	}
	
	private static class InconstructibleSurfaceInterface implements QSurface{
		InconstructibleSurfaceInterface() {
			QtUtilities.initializeNativeObject(this, 
					QtArgument.begin(QSurface.class));
		}

		@Override
		public QSurfaceFormat format() {
			return null;
		}

		@Override
		public QSize size() {
			return null;
		}

		@Override
		public SurfaceType surfaceType() {
			return null;
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInconstructibleSurfaceInterface() {
		assertThrows(QInterfaceCannotBeSubclassedException.class, () -> {
			new InconstructibleSurfaceInterface();
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInconstructibleSurfaceObject() {
		assertThrows(QInterfaceCannotBeSubclassedException.class, () -> {
			new InconstructibleSurfaceObject();
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_testPrivateInterface() {
		assertThrows(QInterfaceCannotBeSubclassedException.class, () -> {
			TestPrivateInterface test = new TestPrivateInterface(){
				@Override
				public void interfaceVirtual() {
				}
			};
			test.isDisposed();
		});
	}
	
	private static class CustomTypeInconstructible extends QEvent implements TestInterface{
		static final QEvent.Type customType = QEvent.Type.resolve(QEvent.registerEventType(), "CustomTestEventType");
		CustomTypeInconstructible() {
			super(customType);
		}

		CustomTypeInconstructible(QPrivateConstructor p) {
			super(p);
		}
		
		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}

		@Override
		public String method4() {
			return "CustomTypeInconstructible::method4";
		}

		@Override
		public String method5() {
			return "CustomTypeInconstructible::method5";
		}
	}
	
	private static class CustomTypeWithArgs extends CustomTypeInconstructible{
		CustomTypeWithArgs(int s){
			super((QPrivateConstructor)null);
			switch(s) {
			case 0:
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(  QEvent.class).add(CustomTypeInconstructible.customType)
								  .begin(TestInterface.class).add("Hello World!"));
				break;
			case 1:
				QtUtilities.initializeNativeObject(this, QtArgument.begin(QEvent.class));
				break;
			case 2:
				QtUtilities.initializeNativeObject(this, QtArgument.begin(QEvent.class).add(CustomTypeInconstructible.customType).begin(TestInterface.class).add("test").add(5));
				break;
			case 3:
				QtUtilities.initializeNativeObject(this, QtArgument.begin(QEvent.class).add(CustomTypeInconstructible.customType));
				break;
			}
		}
	}
	
	private static class CustomObjectMultiInterface extends QObject implements QAbstractUndoItem, TestInterface, QFactoryInterface{

		public CustomObjectMultiInterface() {
			super();
		}

		public CustomObjectMultiInterface(boolean withArgs) {
			super((QPrivateConstructor)null);
			QtUtilities.initializeNativeObject(this, QtArgument.begin(TestInterface.class).add("test"));
		}

		@Override
		public List<String> keys() {
			return null;
		}

		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}

		@Override
		public String method4() {
			return "CustomObjectMultiInterface::method4";
		}

		@Override
		public String method5() {
			return "CustomObjectMultiInterface::method5";
		}

		@Override
		public void redo() {
		}

		@Override
		public void undo() {
		}
	}
	
	private static class CustomObjectMultiInterfaceWithArgs extends CustomObjectMultiInterface{
		public CustomObjectMultiInterfaceWithArgs() {
			super(true);
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_Incombinable() {
		try {
			new Incombinable();
		}catch(AssertionError e) {
			throw e;
		} catch (Error e) {
			Assertions.assertEquals("It is not permitted to create a derived type of io.qt.gui.QColor implementing any Qt interface.", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomTypeWithArgs() {
		CustomTypeWithArgs object = new CustomTypeWithArgs(0);
		Assertions.assertFalse(object.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomTypeWithArgs_wrongNumberOfArgs() {
		try {
			CustomTypeWithArgs object = new CustomTypeWithArgs(2);
			Assertions.assertFalse(object.isDisposed());
		}catch(AssertionError e) {
			throw e;
		}catch(IllegalArgumentException e) {
			Assertions.assertEquals("Cannot find constructor io.qt.autotests.generated.TestInterface(java.lang.String, int).", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomTypeWithArgs_noArgs() {
		try {
			CustomTypeWithArgs object = new CustomTypeWithArgs(1);
			Assertions.assertFalse(object.isDisposed());
		}catch(AssertionError e) {
			throw e;
		}catch(IllegalArgumentException e) {
			Assertions.assertEquals("Cannot find constructor io.qt.core.QEvent().", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomTypeWithArgs_nullArgs() {
		try {
			CustomTypeWithArgs object = new CustomTypeWithArgs(3);
			Assertions.assertNull(object);
		}catch(AssertionError e) {
			throw e;
		}catch(IllegalArgumentException e) {
			Assertions.assertEquals("Cannot find constructor io.qt.autotests.generated.TestInterface().", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_inline_QSurface() {
		assertThrows(QInterfaceCannotBeSubclassedException.class, () -> {
			QSurface object = new QSurface() {
				@Override
				public QSurfaceFormat format() {
					return null;
				}

				@Override
				public QSize size() {
					return null;
				}

				@Override
				public SurfaceType surfaceType() {
					return null;
				}
			};
			object.supportsOpenGL();
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomObjectMultiInterface() {
		CustomObjectMultiInterface o = new CustomObjectMultiInterface(true);
		assertFalse(o.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomObjectMultiInterface_noArgs() {
		try {
			CustomObjectMultiInterface object = new CustomObjectMultiInterface();
			Assertions.assertNull(object);
		}catch(AssertionError e) {
			throw e;
		}catch(Error e) {
			Assertions.assertEquals("Cannot initialize interface io.qt.autotests.generated.TestInterface without arguments. Please use the private constructor and QtUtilities.initializeNativeObject(object, arguments...) instead.", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomTypeInconstructible() {
		try {
			CustomTypeInconstructible object = new CustomTypeInconstructible();
			Assertions.assertNull(object);
		}catch(AssertionError e) {
			throw e;
		}catch(Error e) {
			Assertions.assertEquals("Cannot initialize interface io.qt.autotests.generated.TestInterface without arguments. Please use the private constructor and QtUtilities.initializeNativeObject(object, arguments...) instead.", e.getLocalizedMessage());
		}
	}
	
	@org.junit.jupiter.api.Test
	public void run_testInterfaceAccess_CustomObjectMultiInterface_withArgs() {
		CustomObjectMultiInterfaceWithArgs object = new CustomObjectMultiInterfaceWithArgs();
		Assertions.assertFalse(object.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void run_testIllegalInterfaceImplementation2() {
		assertThrows(RuntimeException.class, () -> {
			QGraphicsItem item = new QGraphicsItem(){
				@Override
				public QRectF boundingRect() {
					return shape().boundingRect();
				}

				@Override
				public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
				}

				@Override
				public QPainterPath shape() {
					QPainterPath path = new QPainterPath();
					return path;
				}

				@QtUninvokable
				protected void addToIndex() {
					QGraphicsItem.MemberAccess.of(this).addToIndex();
				}
			};
			Assertions.assertFalse(item.isDisposed());
		});
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA() {
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertEquals((Object)null, i.constructorParameter1());
		Assertions.assertEquals((Object)null, i.constructorParameter2());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA_constructor_int() {
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			{
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(NameSpace.NameSpace2.NameSpace3.InterfaceA.class).add(28));
			}
			
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertEquals(Integer.valueOf(28), i.constructorParameter1());
		Assertions.assertEquals((Object)null, i.constructorParameter2());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA_constructor_Collection() {
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			{
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(NameSpace.NameSpace2.NameSpace3.InterfaceA.class).add(java.util.Collections.emptyList()));
			}
			
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertInstanceOf(java.util.Collection.class, i.constructorParameter1());
		Assertions.assertEquals(0, i.constructorParameter2());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA_constructor_Collection_int() {
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			{
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(NameSpace.NameSpace2.NameSpace3.InterfaceA.class).add(java.util.Collections.emptyList()).add(28));
			}
			
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertInstanceOf(java.util.Collection.class, i.constructorParameter1());
		Assertions.assertEquals(Integer.valueOf(28), i.constructorParameter2());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA_constructor_QGraphicsItem() {
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			{
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(NameSpace.NameSpace2.NameSpace3.InterfaceA.class).add(
								new QGraphicsItem() {
									@Override
									public QRectF boundingRect() {
										return null;
									}
					
									@Override
									public void paint(QPainter painter, QStyleOptionGraphicsItem option, QWidget widget) {
									}
								}
							));
			}
			
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertInstanceOf(QGraphicsItem.class, i.constructorParameter1());
		Assertions.assertEquals((Object)null, i.constructorParameter2());
	}
	
	@org.junit.jupiter.api.Test
	public void run_test_createInterfaceA_constructor_QObject() {
		QWidget wdg = new QWidget();
		NameSpace.NameSpace2.NameSpace3.InterfaceA i = new NameSpace.NameSpace2.NameSpace3.InterfaceA() {
			{
				QtUtilities.initializeNativeObject(this, 
						QtArgument.begin(NameSpace.NameSpace2.NameSpace3.InterfaceA.class).add(wdg));
			}
			
			@Override
			public ObjectD fooBar2(ObjectC arg__1) {
				return null;
			}
			
			@Override
			public InterfaceA fooBar(InterfaceA arg__1) {
				return null;
			}
			
            @io.qt.QtUninvokable
            protected io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA protectedFooBar(io.qt.autotests.generated.NameSpace.NameSpace2.NameSpace3.InterfaceA arg__1){
            	return arg__1;
            }
		};
		Assertions.assertFalse(i.isDisposed());
		Assertions.assertEquals(wdg, i.constructorParameter1());
		Assertions.assertEquals((Object)null, i.constructorParameter2());
	}
	
	private static class FunctionalObject extends QObject implements FunctionalTest.TestFunction1{
		@Override
		public int applyAsInt(int i, boolean b) {
			return b ? i*9 : -1;
		}
		
		FunctionalObject(){
		}
	}
	
	@org.junit.jupiter.api.Test
    public void testFunctionalSameSignature() {
		FunctionalTest functionalTest = new FunctionalTest();
		Object anyTestFunction2 = functionalTest.anyTestFunction2();
		Object anyTestFunction3 = functionalTest.anyTestFunction3();
		Object anyTestFunction4 = functionalTest.anyTestFunction4();
		Object anyTestFunction5 = functionalTest.anyTestFunction5();
		Assertions.assertInstanceOf(FunctionalTest.TestFunction2.class, anyTestFunction2);
		Assertions.assertInstanceOf(FunctionalTest.TestFunction3.class, anyTestFunction3);
		Assertions.assertInstanceOf(FunctionalTest.TestFunction4.class, anyTestFunction4);
		Assertions.assertInstanceOf(FunctionalTest.TestFunction5.class, anyTestFunction5);
		QVariant variantTestFunction2 = QVariant.fromValue(anyTestFunction2);
		QVariant variantTestFunction3 = QVariant.fromValue(anyTestFunction3);
		QVariant variantTestFunction4 = QVariant.fromValue(anyTestFunction4);
		QVariant variantTestFunction5 = QVariant.fromValue(anyTestFunction5);
		Assertions.assertEquals(FunctionalTest.TestFunction2.class, variantTestFunction2.metaType().javaType());
		Assertions.assertEquals(FunctionalTest.TestFunction3.class, variantTestFunction3.metaType().javaType());
		Assertions.assertEquals(FunctionalTest.TestFunction4.class, variantTestFunction4.metaType().javaType());
		Assertions.assertEquals(FunctionalTest.TestFunction5.class, variantTestFunction5.metaType().javaType());
		Assertions.assertInstanceOf(FunctionalTest.TestFunction2.class, variantTestFunction2.value());
		Assertions.assertInstanceOf(FunctionalTest.TestFunction3.class, variantTestFunction3.value());
		Assertions.assertInstanceOf(FunctionalTest.TestFunction4.class, variantTestFunction4.value());
		Assertions.assertInstanceOf(FunctionalTest.TestFunction5.class, variantTestFunction5.value());
		functionalTest.takeTestFunction2((FunctionalTest.TestFunction2)anyTestFunction2);
		functionalTest.takeTestFunction3((FunctionalTest.TestFunction3)anyTestFunction3);
		functionalTest.takeTestFunction4((FunctionalTest.TestFunction4)anyTestFunction4);
		functionalTest.takeTestFunction5((FunctionalTest.TestFunction5)anyTestFunction5);
		QVariant.fromMetaType(new QMetaType(QMetaType.Type.Int), 5);
	}
	
	@org.junit.jupiter.api.Test
    public void test_QObject_inherit_functional() throws InterruptedException {
		AtomicInteger ai = new AtomicInteger();
		{
			FunctionalObject ft = new FunctionalObject();
			General.internalAccess.registerCleaner(ft, ai::incrementAndGet);
			ft.thread();
	    	FunctionalTest functionalTest = new FunctionalTest();
	    	assertEquals(4*9, functionalTest.convert(ft, 4, true));
	    	ApplicationInitializer.runGC();
	    	assertEquals(-1, functionalTest.convert(ft, 4, false));
	    	FunctionalTest.TestFunction1 last1 = functionalTest.last1();
	    	assertEquals(ft, last1);
	    	ApplicationInitializer.runGC();
			ft.thread();
	    	ft.dispose();
	    	assertEquals(0, functionalTest.convertWithLast1(5, true));
	    	try {
	    		functionalTest.convert(ft, 6, true);
	    		fail("QNoNativeResourcesException expected");
	    	}catch (QNoNativeResourcesException e) {
	    		assertTrue(true, "QNoNativeResourcesException expected");
			}
	    	assertEquals(0, ai.get());
	    	last1 = null;
	    	ft = null;
	    	ApplicationInitializer.runGC();
	    	Thread.sleep(20);
	    	ft = null;
		}
    	ApplicationInitializer.runGC();
    	Thread.sleep(20);
    	ApplicationInitializer.runGC();
    	Thread.sleep(20);
    	ApplicationInitializer.runGC();
    	Thread.sleep(20);
    	assertEquals(1, ai.get());
    	QApplication.processEvents();
    	QApplication.processEvents();
	}
	
	@org.junit.jupiter.api.Test
	public void test_customEasingCurve() {
		QEasingCurve ec = new QEasingCurve();
		QEasingCurve.EasingFunction lambda;
		ec.setCustomType(lambda = a -> a < 0.5 ? 0.2 : 0.8);
		assertEquals(0.2, ec.valueForProgress(0.1), 0.01);
		assertEquals(0.8, ec.valueForProgress(0.7), 0.01);
		QEasingCurve.EasingFunction f1 = ec.customType();
		assertEquals(lambda, f1);
		QEasingCurve ec2 = ec.clone();
		QEasingCurve.EasingFunction f2 = ec2.customType();
		assertEquals(lambda, f2);
		assertEquals(0.2, ec2.valueForProgress(0.1), 0.01);
		assertEquals(0.8, ec2.valueForProgress(0.7), 0.01);
		f2.dispose();
		Exception e = Assertions.assertThrows(Exception.class, () -> ec.valueForProgress(0.1));
		Assertions.assertInstanceOf(NullPointerException.class, e);
	}
	
	@org.junit.jupiter.api.Test
	public void test_manyEasingFunctions() {
		QList<QEasingCurve.EasingFunction> container = createListOfEasingFunctions();
    	Assertions.assertNotNull(container);
    	Assertions.assertEquals(1, container.size());
    	TreeMap<Integer,Double> calls = new TreeMap<>();
    	for(int i=0; i<100; ++i) {
    		int _i = i;
    		QEasingCurve.EasingFunction object = progress -> {
				calls.put(_i, progress);
				return 0;
    		};
    		container.add(object);
    	}
    	System.gc();
    	Thread.yield();
    	QCoreApplication.processEvents();
    	System.gc();
    	Thread.yield();
    	QCoreApplication.processEvents();
    	System.gc();
    	testEasingFunctions(container);
        Assertions.assertEquals(100, calls.size());
        for (int i = 0; i < calls.size(); i++) {
        	Assertions.assertEquals(i+1, calls.get(i).intValue());
		}
	}
	
	static class Implementor{
		public double applyAsDouble(double d) {
			return d * 1.2345;
		}
	}
	
	static class EasingFunctionImpl extends Implementor implements QEasingCurve.EasingFunction {
	}
	
	static interface ImplInterface{
		public default double applyAsDouble(double d) {
			return d * 1.2345;
		}
	}
	
	@org.junit.jupiter.api.Test
	public void test_customEasingCurve_multiinheritance() {
		QEasingCurve ec = new QEasingCurve();
		ec.setCustomType(new EasingFunctionImpl());
		assertEquals(0.8*1.2345, ec.valueForProgress(0.8), 0.01);
	}
	
	interface CustomInterface extends QtObjectInterface { public void call(); }
	
	@org.junit.jupiter.api.Test
	public void test_InterfaceLiveCircle2() {
		QRunnable object = ()->{};
		Assertions.assertFalse(object.isDisposed());
		object.autoDelete();
		object.dispose();
		assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}

	@org.junit.jupiter.api.Test
	public void test_InterfaceLiveCircle3() {
		QtObjectInterface object = new QtObjectInterface() {};
		assertTrue(object.isDisposed());
		object.dispose();
		assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}

	@org.junit.jupiter.api.Test
	public void test_InterfaceLiveCircle5() {
		CustomInterface object = ()->{};
		assertTrue(object.isDisposed());
		object.call();
		object.dispose();
		assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}

	@org.junit.jupiter.api.Test
	public void test_InterfaceLiveCircle6() {
		QtObject object = new QtObject() {};
		assertTrue(object.isDisposed());
		object.dispose();
		assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}
	
	static class VirtualOverrideTest extends TestAbstractClass implements TestInterface{
		
		public VirtualOverrideTest() {
			super((QPrivateConstructor)null);
			QtUtilities.initializeNativeObject(this, QtArgument.begin(TestAbstractClass.class).begin(TestInterface.class).add("QString arg"));
		}

		@Override
		public String method4() {
			return "VirtualOverrideTest::method4";
		}

		@Override
		@QtFinalOverride
		public String method2() {
			return "VirtualOverrideTest::method2";
		}
		
		@Override
		public String method3() {
			return "VirtualOverrideTest::method3";
		}

		@Override
		public boolean setReferenceCountTest1(QObject object) {
			return false;
		}
	}
	
	@org.junit.jupiter.api.Test
	public void test_VirtualOverride() {
		VirtualOverrideTest test = new VirtualOverrideTest();
		assertEquals("TestAbstractClass::method1", TestAbstractClass.callMethod1(test));
		assertEquals("VirtualOverrideTest::method2", TestAbstractClass.callMethod2(test));
		assertEquals("VirtualOverrideTest::method3", TestAbstractClass.callMethod3(test));
		assertEquals("VirtualOverrideTest::method4", TestAbstractClass.callMethod4(test));
		assertEquals("TestAbstractClass::method5", TestAbstractClass.callMethod5(test));
		assertEquals("TestInterface::method1", TestInterface.callMethod1(test));
		assertEquals("TestInterface::method2", TestInterface.callMethod2(test));
		assertEquals("VirtualOverrideTest::method3", TestInterface.callMethod3(test));
		assertEquals("VirtualOverrideTest::method4", TestInterface.callMethod4(test));
		assertEquals("TestAbstractClass::method5", TestInterface.callMethod5(test));
	}
	
	@org.junit.jupiter.api.Test
	public void test_castInterfaceFromQObject() {
		QObject object = TestAbstractClass.createInterfaceImplementingQObject();
		assertInstanceOf(QTimer.class, object);
		assertTrue(General.internalAccess.isJavaOwnership(object), "not java ownership");
		TestInterface testInterface = QMetaObject.cast(TestInterface.class, object);
		assertInstanceOf(TestInterface.class, testInterface);
		assertEquals("InterfaceImplementingObject", testInterface.method4());
		testInterface.setReferenceCountTest1(null);
		assertTrue(General.internalAccess.isSplitOwnership(testInterface), "not split ownership");
		assertSame(object,QMetaObject.cast(QObject.class, testInterface));
		assertSame(testInterface,QMetaObject.cast(TestInterface.class, object));
		testInterface.dispose();
		assertFalse(object.isDisposed());
		assertEquals("InterfaceImplementingObject", object.objectName());
		testInterface = QMetaObject.cast(TestInterface.class, object);
		assertInstanceOf(TestInterface.class, testInterface);
		assertFalse(testInterface.isDisposed());
		object.dispose();
		assertTrue(testInterface.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void test_castInterfaceToQObject() {
		TestInterface testInterface = TestAbstractClass.createQObjectInheritingInterface();
		assertInstanceOf(TestInterface.class, testInterface);
		assertEquals("InterfaceImplementingObject", testInterface.method4());
		assertTrue(General.internalAccess.isJavaOwnership(testInterface), "not java ownership");
		QObject object = QMetaObject.cast(QObject.class, testInterface);
		assertInstanceOf(QTimer.class, object);
		assertTrue(General.internalAccess.isSplitOwnership(object), "not split ownership");
		assertEquals("InterfaceImplementingObject", object.objectName());
		QScrollPrepareEvent event = new QScrollPrepareEvent(new QPointF(1,2));
		assertTrue(object.event(event));
		assertEquals(new QSizeF(20,30), event.viewportSize());
		assertEquals(new QPointF(5,5), event.contentPos());
		assertEquals(new QRectF(5,7,9,2), event.contentPosRange());
		assertSame(testInterface,QMetaObject.cast(TestInterface.class, object));
		object.dispose();
		assertFalse(testInterface.isDisposed());
		object = QMetaObject.cast(QObject.class, testInterface);
		assertInstanceOf(QTimer.class, object);
		assertFalse(object.isDisposed());
		testInterface.dispose();
		assertTrue(object.isDisposed());
	}
	
	@org.junit.jupiter.api.Test
	public void test_MultiInterfaceImpl() {
		class MultiImpl extends QtObject implements QLayoutItem, QPaintDevice, QEasingCurve.EasingFunction, QTextDocument.ResourceProvider, QSettings.ReadFunc{
			@Override
			public Object apply(QUrl arg__1){
				return null;
			}
			@Override
			public double applyAsDouble(double v) {
				return v;
			}
			
			@Override
			public boolean test(QIODevice device, Map<String, ? extends Object> map){
				return false;
			}

			@Override
			public Qt.Orientations expandingDirections() {
				return new Qt.Orientations(0);
			}

			@Override
			public QRect geometry() {
				return new QRect();
			}

			@Override
			public boolean isEmpty() {
				return false;
			}

			@Override
			public QSize maximumSize() {
				return new QSize();
			}

			@Override
			public QSize minimumSize() {
				return new QSize();
			}

			@Override
			public void setGeometry(QRect arg__1) {
			}

			@Override
			public QSize sizeHint() {
				return new QSize();
			}

			@Override
			public QPaintEngine paintEngine() {
				return null;
			}
		}
		MultiImpl object = new MultiImpl();
		Assertions.assertFalse(object.isDisposed());
		object.alignment();
		object.paintingActive();
		object.dispose();
		Assertions.assertTrue(TestUtility.tryIsObjectDisposed(object), "object not destroyed.");
	}
}
