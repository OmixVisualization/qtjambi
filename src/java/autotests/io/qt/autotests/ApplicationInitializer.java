/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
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
import java.lang.ref.WeakReference;
import java.lang.reflect.Method;
import java.nio.file.Files;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;
import java.util.UUID;
import java.util.function.Consumer;
import java.util.logging.Level;
import java.util.logging.Logger;
import java.util.prefs.Preferences;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.TestInfo;

import io.qt.Nullable;
import io.qt.QNoNativeResourcesException;
import io.qt.QtObjectInterface;
import io.qt.QtUtilities;
import io.qt.autotests.generated.General;
import io.qt.core.QCoreApplication;
import io.qt.core.QEvent;
import io.qt.core.QIODevice;
import io.qt.core.QLibraryInfo;
import io.qt.core.QMetaObject;
import io.qt.core.QObject;
import io.qt.core.QOperatingSystemVersion;
import io.qt.core.QProcess;
import io.qt.core.QProcessEnvironment;
import io.qt.core.QResource;
import io.qt.core.QStringList;
import io.qt.core.QThread;
import io.qt.core.QTimer;
import io.qt.core.QVersionNumber;
import io.qt.core.Qt;
import io.qt.gui.QGuiApplication;
import io.qt.gui.QIcon;
import io.qt.gui.QShowEvent;
import io.qt.gui.QWindow;
import io.qt.internal.TestUtility;
import io.qt.widgets.QApplication;
import io.qt.widgets.QDialog;

/**
 * Base class of the tests running with a Qt application. Lifecycle (JUnit Jupiter runs the {@code @BeforeAll}
 * methods of superclasses first and their {@code @AfterAll} methods last):
 * <ol>
 * <li>{@link UnitTestInitializer#prepareTestClass(TestInfo)}: attach/delay, name of the test class;</li>
 * <li>{@link #initializeTestApplication(TestInfo)}: the application of {@link QtApplication} (default
 *     QCoreApplication);</li>
 * <li>the {@code @BeforeAll} methods of the test class, each test with {@link #startTest(TestInfo)} before it,
 *     the {@code @AfterAll} methods of the test class;</li>
 * <li>{@link #disposeTestApplication(TestInfo)}: {@link #testDispose()}.</li>
 * </ol>
 * A test class (or a superclass below ApplicationInitializer) replaces 2. or 4. by declaring a static
 * {@code @BeforeAll initializeTestApplication(TestInfo)} or {@code @AfterAll disposeTestApplication(TestInfo)}
 * of its own (e.g. to set something up before the application exists). JUnit Jupiter runs a static
 * {@code @BeforeAll}/{@code @AfterAll} method of a superclass even if a subclass declares a static method with the
 * same signature; the methods of this class therefore check that themselves and then do nothing.
 */
public abstract class ApplicationInitializer extends UnitTestInitializer{

	private static String testClassName = "";
	private static volatile String testMethodName;

	/**
	 * Whether the JVM supports the serialization of lambda expressions and method references, which QtJambi uses to
	 * find out their target (e.g. connect(receiver::slot), QMetaMethod.fromMethod(QObject::disposeLater),
	 * QBindable.fromProperty(object::getter), typed lambdas as slots). Not supported on Android (d8 desugars lambdas
	 * without writeReplace). Set by {@link #testInitialize(AppType)}, i.e. with the application of the test class.
	 */
	protected static boolean hasSerializableLambdas;

	@BeforeAll
	static void initializeTestApplication(TestInfo testInfo) throws Exception {
		Class<?> testClass = testInfo.getTestClass().orElseThrow(IllegalStateException::new);
		// nothing here may load QtJambi before the test class's own initializeTestApplication: it can set start flags
		// read when QtJambi is loaded (e.g. io.qt.legacy-function-pointers in TestFunctionPointersCompiled)
		if(!hidesStatic(testClass, "initializeTestApplication", BeforeAll.class))
			testInitialize(applicationType(testClass));
	}

	@AfterAll
	static void disposeTestApplication(TestInfo testInfo) throws Exception {
		Class<?> testClass = testInfo.getTestClass().orElseThrow(IllegalStateException::new);
		if(applicationType(testClass)!=AppType.None && !hidesStatic(testClass, "disposeTestApplication", AfterAll.class))
			testDispose();
	}

	/** The application of the test class: {@link QtApplication}, without it QCoreApplication. */
	private static AppType applicationType(Class<?> testClass) {
		QtApplication application = testClass.getAnnotation(QtApplication.class);
		return application==null ? AppType.QCoreApplication : application.value();
	}

	/**
	 * Whether the test class or one of its superclasses below ApplicationInitializer declares a static name(TestInfo)
	 * with the lifecycle annotation, which JUnit Jupiter runs instead. Without the annotation Jupiter would not call
	 * it and the test class would silently run without its setup: an error.
	 */
	private static boolean hidesStatic(Class<?> testClass, String name, Class<? extends java.lang.annotation.Annotation> lifecycleAnnotation) {
		for(Class<?> cls = testClass; cls!=null && cls!=ApplicationInitializer.class; cls = cls.getSuperclass()) {
			Method method;
			try {
				method = cls.getDeclaredMethod(name, TestInfo.class);
			} catch (NoSuchMethodException e) {
				continue;
			}
			if(!java.lang.reflect.Modifier.isStatic(method.getModifiers()))
				continue;
			if(org.junit.platform.commons.support.AnnotationSupport.isAnnotated(method, lifecycleAnnotation))
				return true;
			throw new IllegalStateException(cls.getName()+"."+name+"(TestInfo) must be annotated with @"
					+lifecycleAnnotation.getSimpleName()+", otherwise JUnit Jupiter does not run it.");
		}
		return false;
	}

	/**
	 * Before each test: logs "Start test &lt;class&gt;.&lt;method&gt;" and registers the running test method for
	 * {@link #testMethodName()}.
	 */
	@BeforeEach
	void startTest(TestInfo testInfo) {
		String className = testInfo.getTestClass().map(Class::getSimpleName).orElse("");
		testMethodName = testInfo.getTestMethod().map(Method::getName).orElse(testInfo.getDisplayName());
		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.INFO, "Start test "+className+"."+testMethodName);
	}

	protected static final List<WeakReference<QtObjectInterface>> instances = Collections.synchronizedList(new ArrayList<>());

    // not annotated: called by initializeTestApplication/disposeTestApplication of this class or of a test class
	public static void testInitialize() throws Exception {
    	testInitialize(AppType.QCoreApplication);
    }

    public static void testInitializeWithGui() throws Exception {
    	testInitialize(AppType.QGuiApplication);
    }

    public static void testInitializeWithWidgets() throws Exception {
    	testInitialize(AppType.QApplication);
    }
    
    /**
     * The Chromium sandbox of QtWebEngine aborts under qemu-user emulation
     * (sandbox/linux/services/thread_helpers.cc: Check failed), so web pages never render.
     * QtWebEngine reads QTWEBENGINE_DISABLE_SANDBOX when its context is created,
     * hence it is sufficient to set it before the first WebEngine initialization.
     */
    static void disableWebEngineSandboxIfEmulated() {
    	if(System.getenv("QEMU_LD_PREFIX")!=null
    			&& System.getenv("QTWEBENGINE_DISABLE_SANDBOX")==null
    			&& System.getProperty("os.name", "").toLowerCase().startsWith("linux")) {
    		QtUtilities.putenv("QTWEBENGINE_DISABLE_SANDBOX", "1");
    	}
    }

    /**
     * Creates the application of the type unless there is one (the application of {@link QtApplication},
     * called by {@link #initializeTestApplication(TestInfo)}); {@link AppType#None}: none.
     */
    static void testInitialize(AppType type) throws Exception {
    	if(type==AppType.None)
    		return;
    	// here (not in initializeTestApplication) since it loads QtJambi
    	hasSerializableLambdas = General.internalAccess.serializeLambdaExpression((QMetaObject.Slot0)ApplicationInitializer::testInitializeWithWidgets) != null;
        try {
			if(QCoreApplication.instance()==null) {
				java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.INFO, "testInitialize({0}): BEGIN", testClassName);
				disableWebEngineSandboxIfEmulated();
				QResource.addClassPath(".");
				QCoreApplication.setApplicationName("QtJambiUnitTest");
				switch(type){
				case QCoreApplication:
					QCoreApplication.initialize(new String[0]);
					break;
				case QGuiApplication:
					QGuiApplication.initialize(new String[0]);
					QGuiApplication.setWindowIcon(new QIcon(":io/qt/autotests/icon.png"));
					break;
				default:
					QApplication.initialize(new String[0]);
					QGuiApplication.setWindowIcon(new QIcon(":io/qt/autotests/icon.png"));
					break;
				}
		        QThread.currentThread().setObjectName("main");
			    java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.INFO, "testInitialize({0}): DONE", testClassName);
			    if(type==AppType.QApplication
			    		&& QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS)
			    		&& QLibraryInfo.version().equals(new QVersionNumber(6,5,3))
			    		) {
			    	QDialog dialog = new QDialog(){
						@Override
						protected void showEvent(@Nullable QShowEvent arg__1) {
							super.showEvent(arg__1);
					    	QMetaObject.invokeMethod(this::reject, Qt.ConnectionType.QueuedConnection);
						}
			    	};
			    	dialog.exec();
			    	dialog.dispose();
			    }
			}
		} catch (Throwable e) {
			e.printStackTrace();
			throw e;
		}
    }

    /**
     * Workaround for Qt 6.5 on macOS: before disposing the application,
     * shows a window and runs the event loop briefly.
     */
    static void macOSQt65EventLoopWorkaround() {
    	if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.MacOS)
    			&& QLibraryInfo.version().majorVersion()==6
    			&& QLibraryInfo.version().minorVersion()==5) {
	    	QWindow window = new QWindow();
	    	window.show();
	    	QTimer.singleShot(200, QGuiApplication.instance(), QGuiApplication::quit);
	    	QGuiApplication.exec();
	    	window.close();
	    	window.disposeLater();
	    	window = null;
    	}
    }

    public static void testDispose() throws Exception {
    	try {
	        java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.INFO, "testDispose({0}): BEGIN", testClassName);
    		Object currentThread = QThread.currentThread();
    		while(!instances.isEmpty()) {
    			WeakReference<QtObjectInterface> weak = instances.remove(0);
    			QtObjectInterface o = weak.get();
    			if(o!=null && General.internalAccess.isCppOwnership(o) && !o.isDisposed()) {
    				try {
	    				if(o instanceof QObject && ((QObject) o).thread()!=currentThread) {
	    					((QObject) o).disposeLater();
	    				}else {
	    					o.dispose();
	    				}
    				}catch(QNoNativeResourcesException e) {}
    			}
    		}
	        runGC();
	        boolean noShutdown = Boolean.getBoolean("io.qt.autotests.no-app-shutdown");
	
	        // We are attempting to reach a point here where memory should be reclaimed
	        // except for anything linked to QApplication.
	
	        QCoreApplication app = QCoreApplication.instance();
	        try {
	            java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): QCoreApplication-only  app={1}", new Object[]{testClassName, app});
	        } catch(QNoNativeResourcesException e) {
	            java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): QCoreApplication-only  io.qt.QNoNativeResourcesException: {1}", new Object[]{testClassName, e.getMessage()});
	        }
	
	        System.err.flush();
	        System.out.flush();
	
	        if(app != null) {
	        	QCoreApplication.quit();
	            try {
	        		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 1 PRE", testClassName);
	                QCoreApplication.processEvents();	// NPE
	        		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 1 POST", testClassName);
	            } catch(Throwable t) {
	                t.printStackTrace();
	            }
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): sendPostedEvents(DeferredDelete) PRE", testClassName);
	            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): sendPostedEvents(DeferredDelete) POST", testClassName);
	        }
	        app = QCoreApplication.instance();
	        if(app != null) {
				java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): garbage PRE", testClassName);
		        for (int i = 0; i < 4; i++) {
		        	runGCAndWaitForCleanup();
		            QCoreApplication.processEvents();
		            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
		        	runGC();
				}
		        while(TestUtility.hasDeleteLaterEvents()) {
		            QCoreApplication.processEvents();
		            QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());	        	
		        }
				java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): garbage POST", testClassName);
		        
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 2 PRE", testClassName);
	            QCoreApplication.processEvents();
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 2 POST", testClassName);
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 3 PRE", testClassName);
	            QCoreApplication.processEvents(/*QEventLoop.ProcessEventsFlag.DeferredDeletion*/);
	    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): processEvents() 3 POST", testClassName);
	    		if(!noShutdown) {
		    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): QCoreApplication.dispose() PRE", testClassName);
		            app.dispose();
		    		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): QCoreApplication.dispose() POST", testClassName);
		            try {
		            	if(app.isDisposed())
		            		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): done  app={1}@{2}", new Object[]{testClassName, app.getClass(), app.hashCode()});
		            	else
		            		java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): not done  app={1}", new Object[]{testClassName, app});
		            } catch(QNoNativeResourcesException e) {
		                java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): done  io.qt.QNoNativeResourcesException: app={1}", new Object[]{testClassName, e.getMessage()});
		            }
		            app = null;		// kill hard-reference
		            if(!QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android)) {
			            Thread timeoutThread = new Thread(()->{
							try {
								synchronized(ApplicationInitializer.class) {
									ApplicationInitializer.class.wait(15000);
								}
								System.err.println("Test process does not terminate.");
								Runtime.getRuntime().halt(-1);
							} catch (InterruptedException e) {
							}
						});
						timeoutThread.setDaemon(true);
						timeoutThread.start();
		            }
	    		}
	        }
			java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): garbage PRE", testClassName);
	        runGC();
	        QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	        runGCAndWaitForCleanup();
	        QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
			java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): garbage POST", testClassName);
	
	        // We are attempting to reach a point here where memory should be reclaimed
	        // including that which was linked to QCoreApplication
	
			if(!noShutdown) {
		        java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): shutdown PRE", testClassName);
		        QCoreApplication.shutdown();
		        java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): shutdown POST", testClassName);
			}
	        
	        runGCAndWaitForCleanup();
	        QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());

	        TestUtility.flushOut();  // fflush(stdout)
	        TestUtility.flushErr();  // fflush(stderr)
	        int objectCount = TestUtility.objectCount();  // QtJambiLink::QtJambiLink_dump()
	        TestUtility.flushErr();  // fflush(stderr)
	        java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): end objectCount={1}", new Object[]{testClassName, objectCount});
	
	        if(objectCount == 0)
	            return;  // optimization due to class loading causing some references to be set
	
	        runGC();
	        QCoreApplication.sendPostedEvents(null, QEvent.Type.DeferredDispose.value());
	        QCoreApplication.processEvents();
	        runGCAndWaitForCleanup();
	
	        TestUtility.flushOut();  // fflush(stdout)
	        TestUtility.flushErr();  // fflush(stderr)
	        objectCount = TestUtility.objectCount();  // QtJambiLink::QtJambiLink_dump()
	        TestUtility.flushErr();  // fflush(stderr)
	        java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.FINE, "testDispose({0}): end objectCount={1}", new Object[]{testClassName, objectCount});
    	}finally {
            java.util.logging.Logger.getLogger("io.qt.autotests").log(java.util.logging.Level.INFO, "testDispose({0}): DONE", testClassName);
    	}
    }
    
	static void testDeployerApp(String applicationName, String...modules) throws InterruptedException, IOException {
		testDeployerApp(applicationName, Collections.emptyList(), null, modules);
	}

	/**
	 * @param deployerArguments additional arguments of the deployer's application mode (e.g. --ico=...)
	 * @param deploymentCheck called with the target directory after deployment, before the application is started
	 */
	static void testDeployerApp(String applicationName, List<String> deployerArguments, Consumer<File> deploymentCheck, String...modules) throws InterruptedException, IOException {
    	String version = QtUtilities.qtjambiVersion().toString();
    	boolean isDebug = TestUtility.isDebugBuild();
    	String jambidir = System.getProperty("user.dir");
    	Assumptions.assumeTrue(jambidir!=null);
    	final File testsDir = new File(jambidir).getParentFile();
    	Assumptions.assumeTrue(testsDir!=null && testsDir.isDirectory(), new File(jambidir).getParentFile()+" not a directory");
    	final File targetDir = new File(testsDir, "tmp_"+TestUtility.processName());
    	targetDir.mkdirs();
    	Assertions.assertTrue(targetDir.isDirectory());
    	String classPath;
    	String modulePath;
    	String executable = "";
    	// os.name is "Linux" on Android, so check the OS type before evaluating os.name
    	Assumptions.assumeFalse(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Android), "Cannot run on android");
    	String osName = System.getProperty("os.name").toLowerCase();
    	if(osName.startsWith("windows")) {
    		if(isDebug)
    			executable += "d";
    		executable += ".exe";
    	}else if(osName.startsWith("mac")) {
    		if(isDebug)
    			executable += "_debug";
    		executable += ".app";
    	}else {
    		if(isDebug)
    			executable += "_debug";
    	}
    	String qtBinariesPath = "";
    	if(isDebug) {
    		qtBinariesPath = System.getProperty("io.qt.library-path-override");
    	}else {
        	File qtLibraryPath = TestUtility.qtLibraryPath();    		
        	if(qtLibraryPath!=null) {
        		qtBinariesPath = qtLibraryPath.getAbsolutePath();
        	}
    	}
    	String macosPrefix = "";
    	File utilitiesDir = new File(macosPrefix + "../../../build/" + TestUtility.osArchName() + (isDebug ? "/debug/utilities" : "/release/utilities"));
    	File launcher = launcherExecutable(utilitiesDir, executable, targetDir, version, isDebug);
		final File tmpDir = new File(System.getProperty("java.io.tmpdir"));
		String processName = "";
    	File jambiDeploymentDir = null;
    	final QProcess process = new QProcess();
    	try {
    		classPath = "../"+macosPrefix+"../../distribute/qtjambi-autotests-"+version+".jar";
    		modulePath = "../"+macosPrefix+"../../distribute/qtjambi-"+version+".jar";
    		for(String mod : modules) {
	    		modulePath += File.pathSeparator+macosPrefix+"../../../distribute/qtjambi-"+mod+"-"+version+".jar";
	    		if("sql".equals(mod) && !System.getProperty("qtjambi.deployer.test.jdbc", "").isEmpty()) {
	    			String jdbcPath = targetDir.toPath().toAbsolutePath().relativize(new File(System.getProperty("qtjambi.deployer.test.jdbc")).toPath().toAbsolutePath()).toString();
		    		classPath += File.pathSeparator+macosPrefix+jdbcPath;
	    		}
    		}
        	io.qt.qtjambi.deployer.Main.main(withDeployerArguments(deployerArguments, new String[]{
        			"application",
        			"--application-name="+applicationName,
        			"--dir="+targetDir.getAbsolutePath(),
        			"--class-path="+classPath,
        			"--module-path="+modulePath,
        			"--main-class=io.qt.autotests."+applicationName,
        			"--jvm-path="+System.getProperty("java.home"),
        			"--executable="+launcher.getAbsolutePath(),
        			"--",
        			"-Djava.library.path="+qtBinariesPath,
        			"-Dio.qt.debug="+(isDebug ? "debug" : "release"),
        			"-Djava.util.logging.config.file="+System.getProperty("java.util.logging.config.file", ""),
        			"-Xrs",
        			"-Dio.qt.log-messages="+System.getProperty("io.qt.log-messages", "ALL")
            	}));
	    	if(deploymentCheck!=null)
	    		deploymentCheck.accept(targetDir);
	    	File testFile = new File(targetDir, applicationName+".touch.test");
	    	testFile.delete();
	    	Assertions.assertFalse(testFile.exists());
	    	UUID uuid = UUID.randomUUID();
	    	QProcessEnvironment processEnvironment = new QProcessEnvironment(QProcessEnvironment.systemEnvironment());
	    	process.setWorkingDirectory(targetDir.getAbsolutePath());
	    	process.setStandardErrorFile(new File(targetDir, applicationName+".err.log").getAbsolutePath());
	    	process.setStandardOutputFile(new File(targetDir, applicationName+".out.log").getAbsolutePath());
	    	if(osName.startsWith("windows")) {
	    		File exeFile = new File(targetDir, applicationName+".exe");
	    		Assertions.assertTrue(exeFile.exists(), "Executable "+exeFile.getAbsolutePath()+" does not exist");
	    		process.setProgram(exeFile.getAbsolutePath());
	    		process.setArguments(new QStringList(testFile.getAbsolutePath(), uuid.toString()));
	    		processEnvironment.insert("PATH", qtBinariesPath+File.pathSeparator+System.getenv("PATH"));
	    	}else if(osName.startsWith("mac")) {
	    		File exeFile = new File(targetDir, applicationName+".app/Contents/MacOS/"+applicationName);
	    		Assertions.assertTrue(exeFile.exists(), "Executable "+exeFile.getAbsolutePath()+" does not exist");
	    		Assertions.assertTrue(exeFile.canExecute(), "Executable "+exeFile.getAbsolutePath()+" cannot be executed");
	    		switch(System.getProperty("os.arch").toLowerCase()) {
	        	case "arm64":
	        	case "aarch64":
	        		process.setProgram("/usr/bin/arch");
		    		process.setArguments(new QStringList("-arm64", "-e", "DYLD_FRAMEWORK_PATH=" + qtBinariesPath, exeFile.getAbsolutePath(), testFile.getAbsolutePath(), uuid.toString()));
	    			break;
	        	case "x86_64":
	        	case "x64":
	        	case "amd64":
	        		process.setProgram("/usr/bin/arch");
		    		process.setArguments(new QStringList("-x86_64", "-e", "DYLD_FRAMEWORK_PATH=" + qtBinariesPath, exeFile.getAbsolutePath(), testFile.getAbsolutePath(), uuid.toString()));
	    			break;
	    		default:
	    			process.setProgram(exeFile.getAbsolutePath());
		    		process.setArguments(new QStringList(testFile.getAbsolutePath(), uuid.toString()));
		    		processEnvironment.insert("DYLD_FRAMEWORK_PATH", qtBinariesPath);
	    		}
	    		//if(!new File(targetDir, applicationName+".app/Contents/Frameworks").exists())
	    		//	Files.createSymbolicLink(new File(targetDir, applicationName+".app/Contents/Frameworks").toPath(), new File(qtBinariesPath).toPath());
	    	}else {
	    		File exeFile = new File(targetDir, applicationName);
	    		Assertions.assertTrue(exeFile.exists(), "Executable "+exeFile.getAbsolutePath()+" does not exist");
	    		Assertions.assertTrue(exeFile.canExecute(), "Executable "+exeFile.getAbsolutePath()+" cannot be executed");
	    		process.setProgram(exeFile.getAbsolutePath());
	    		process.setArguments(new QStringList(testFile.getAbsolutePath(), uuid.toString()));
	    		processEnvironment.insert("LD_LIBRARY_PATH", qtBinariesPath);
	    	}
	    	process.setProcessEnvironment(processEnvironment);
	    	processEnvironment = null;
	    	process.start(QIODevice.OpenModeFlag.ReadWrite);
	    	processName = ""+process.processId();
			jambiDeploymentDir = new File(tmpDir, "QtJambi" + version + "_" + System.getProperty("user.name") + "_" + processName);
			while(!process.waitForFinished(500)) {
				if(Thread.interrupted())
					throw new InterruptedException();
			}
			if(process.state()==QProcess.ProcessState.Running) {
				try{
	    			process.write("quit".getBytes());
	    			process.closeWriteChannel();
	    			if(!process.waitForFinished(500) || process.state()==QProcess.ProcessState.Running)
	    				process.terminate();
				}catch(Throwable t) {}
			}
	    	Assertions.assertTrue(testFile.exists(), "Test file does not exist, i.e. standalone program did not run. Process returned: "+process.exitCode());
	    	Assertions.assertEquals(uuid.toString(), new String(Files.readAllBytes(testFile.toPath())));
    	}catch(InterruptedException e) {
    	}finally {
    		if(process.state()==QProcess.ProcessState.Running) {
    			process.write("quit".getBytes());
    			process.closeWriteChannel();
    			if(!process.waitForFinished(500) || process.state()==QProcess.ProcessState.Running) {
    				process.kill();
    			}
    		}
    		if((processName==null || processName.isEmpty()) && new File(targetDir, "pid").isFile()) {
    			processName = new String(Files.readAllBytes(new File(targetDir, "pid").toPath())).trim();
				jambiDeploymentDir = new File(tmpDir, "QtJambi" + version + "_" + System.getProperty("user.name") + "_" + processName);
    		}
    		process.waitForFinished();
    		process.dispose();
    		runGC();
    		synchronized(ApplicationInitializer.class) {
    			Thread.sleep(1000);
    		}
    		runGC();
			try {
				String content = new String(Files.readAllBytes(new File(targetDir, applicationName+".out.log").toPath()));
				if(!content.trim().isEmpty()) {
					System.out.println("##### "+applicationName+".out.log begin #####");
					System.out.println(content);
					System.out.println("###### "+applicationName+".out.log end ######");
					System.out.flush();
				}
			} catch (Throwable e) {}
			try {
				String content = new String(Files.readAllBytes(new File(targetDir, applicationName+".err.log").toPath()));
				if(!content.trim().isEmpty()) {
					System.err.println("##### "+applicationName+".err.log begin #####");
					System.err.println(content);
					System.err.println("###### "+applicationName+".err.log end ######");
					System.err.flush();
				}
			} catch (Throwable e) {}
			Preferences preferences = Preferences.userNodeForPackage(io.qt.internal.TestUtility.class);
			String dirs = preferences.get("qtjambi.previous.deployment.dir", null);
    		if(dirs!=null && !dirs.isEmpty()) {
    	        preferences.remove("qtjambi.previous.deployment.dir");
    	        for(String dir : dirs.split("\\"+File.pathSeparator)) {
    	        	final File jambiTempDir = new File(dir);
        			if(jambiTempDir.exists() && jambiTempDir.isDirectory()) {
        				Logger.getLogger("io.qt.autotests").log(Level.FINEST, ()->"Cleaning previous deployment directory "+jambiTempDir);
        				clearAndDelete(jambiTempDir);
        			}
    	        }
    		}
    		if(jambiDeploymentDir!=null && jambiDeploymentDir.isDirectory()) {
    			Logger.getLogger("io.qt.autotests").log(Level.FINEST, "Cleaning lib directory "+jambiDeploymentDir);
    			clearAndDelete(jambiDeploymentDir);
    		}
    		if(!Boolean.getBoolean("qtjambi.deployer.skip.deletion")) {
    			Logger.getLogger("io.qt.autotests").log(Level.FINEST, ()->"Cleaning deployer directory "+targetDir);
    			clearAndDelete(targetDir);
    		}
    	}
    }
    
    /** Inserts the additional deployer arguments before the JVM arguments ("--"). */
    private static String[] withDeployerArguments(List<String> deployerArguments, String[] args) {
    	List<String> result = new ArrayList<>(Arrays.asList(args));
    	int idx = result.indexOf("--");
    	result.addAll(idx<0 ? result.size() : idx, deployerArguments);
    	return result.toArray(new String[result.size()]);
    }

    /**
     * QtJambiLauncher of the build tree, or without build tree (tests from the deployment, e.g. on an ssh test
     * host that only has the jars of distribute) the one of qtjambi-deployer-native-&lt;os&gt;-&lt;version&gt;.jar
     * in distribute/native, extracted into the deployer's target directory (a file, on macOS an .app bundle).
     * The deployed application finds QtJambi and Qt by the native jars next to the qtjambi jar (distribute/native).
     */
    private static File launcherExecutable(File utilitiesDir, String executable, File targetDir, String version, boolean isDebug) throws IOException {
    	String name = "QtJambiLauncher" + executable;
    	File launcher = new File(utilitiesDir, name);
    	if(launcher.exists())
    		return launcher;
    	String jarName = "qtjambi-deployer-native-" + TestUtility.osArchName() + (isDebug ? "-debug" : "") + "-" + version + ".jar";
    	File jar = null;
    	for(String dir : new String[] {"../../../distribute/native", "../../../distribute"}) {
    		File file = new File(dir, jarName);
    		if(file.isFile()) {
    			jar = file;
    			break;
    		}
    	}
    	Assumptions.assumeTrue(jar!=null, "Neither " + launcher.getAbsolutePath() + " nor " + jarName + " in distribute/native found");
    	File extractDir = new File(targetDir, "launcher");
    	String prefix = "utilities/" + name;
    	try(java.util.zip.ZipFile zip = new java.util.zip.ZipFile(jar)){
    		java.util.Enumeration<? extends java.util.zip.ZipEntry> entries = zip.entries();
    		while(entries.hasMoreElements()) {
    			java.util.zip.ZipEntry entry = entries.nextElement();
    			String entryName = entry.getName();
    			if(!entryName.equals(prefix) && !entryName.startsWith(prefix + "/"))
    				continue;
    			File file = new File(extractDir, entryName.substring("utilities/".length()));
    			if(entry.isDirectory()) {
    				file.mkdirs();
    				continue;
    			}
    			file.getParentFile().mkdirs();
    			try(java.io.InputStream in = zip.getInputStream(entry)){
    				Files.copy(in, file.toPath(), java.nio.file.StandardCopyOption.REPLACE_EXISTING);
    			}
    			// jar entries carry no permissions: the launcher itself (Linux) or the binary of the bundle (macOS)
    			if(entryName.equals(prefix) || entryName.contains("/Contents/MacOS/"))
    				file.setExecutable(true, false);
    		}
    	}
    	launcher = new File(extractDir, name);
    	Assertions.assertTrue(launcher.exists(), "QtJambiLauncher not found in " + jar.getAbsolutePath());
    	return launcher;
    }

    static void clearAndDelete(File directory) {
    	if(directory!=null) {
    		if(directory.isDirectory()) {
		    	for(File file : directory.listFiles()) {
		    		if(file.getName().equals(".") || file.getName().equals(".."))
		    			continue;
		    		if(file.isDirectory() && !Files.isSymbolicLink(file.toPath())) {
		    			clearAndDelete(file);
		    		}else {
		    			file.delete();
		    		}
		    	}
    		}
	    	directory.delete();
    	}
    }
    
    private static Consumer<Runtime> runFinalization;
    static{
    	Consumer<Runtime> _runFinalization = null;
    	if(System.getProperty("os.name").toLowerCase().startsWith("linux")
    			&& System.getProperty("java.runtime.name").toLowerCase().startsWith("android")) {
	    	try{
	    		Method runFinalization = Runtime.class.getMethod("runFinalization");
	    		_runFinalization = runtime->{
	    			runtime.gc();
	    	    	try{
	    	    		runFinalization.invoke(runtime);
	    	    	}catch(Throwable t) {}
	    		};
	    	}catch(Throwable t) {}
    	}
    	if(_runFinalization==null)
    		runFinalization = Runtime::gc;
		else
			runFinalization = _runFinalization;
    }
    
    static void runGC() {
    	Thread.yield();
    	runFinalization.accept(Runtime.getRuntime());
    	Thread.yield();
    }

    /**
     * Maximum time to wait for the cleanup of garbage collected objects.
     * Replaces the former fixed Thread.sleep(50).
     */
    private static final long CLEANUP_WAIT_TIMEOUT_MS = 50;
    private static Thread referenceHandlerThread;
    private static Thread qtjambiCleanupThread;

    private static Thread findThread(Thread cached, String name) {
    	if(cached!=null && cached.isAlive())
    		return cached;
    	for(Thread t : Thread.getAllStackTraces().keySet()) {
    		if(name.equals(t.getName()))
    			return t;
    	}
    	return null;
    }

    private static boolean hasFrame(Thread thread, String className, String methodPrefix) {
    	for(StackTraceElement e : thread.getStackTrace()) {
    		if(className.equals(e.getClassName()) && e.getMethodName().startsWith(methodPrefix))
    			return true;
    	}
    	return false;
    }

    /**
     * Runs the garbage collector and waits until QtJambi's cleanup thread has processed
     * all references cleared by this collection, at most {@link #CLEANUP_WAIT_TIMEOUT_MS}.
     * <ol>
     * <li>A sentinel registered at QtJambi's cleaner is collected together with the garbage.
     * When it is cleaned, the reference handler has taken the pending references of this collection.</li>
     * <li>When the reference handler waits for new pending references again, all of them are enqueued.</li>
     * <li>When the cleanup thread waits in {@code ReferenceQueue.remove()}, the queue is empty: all references are cleaned.</li>
     * </ol>
     */
    static void runGCAndWaitForCleanup() throws InterruptedException {
    	long deadline = System.nanoTime() + java.util.concurrent.TimeUnit.MILLISECONDS.toNanos(CLEANUP_WAIT_TIMEOUT_MS);
    	qtjambiCleanupThread = findThread(qtjambiCleanupThread, "QtJambiCleanupThread");
    	java.util.concurrent.CountDownLatch sentinelCleaned = new java.util.concurrent.CountDownLatch(1);
    	if(qtjambiCleanupThread!=null)
    		General.internalAccess.registerCleaner(new Object(), sentinelCleaned::countDown);
    	runGC();
    	if(qtjambiCleanupThread==null)
    		return; // nothing is cleaned anymore (e.g. after shutdown)
    	if(!sentinelCleaned.await(Math.max(0, deadline - System.nanoTime()), java.util.concurrent.TimeUnit.NANOSECONDS))
    		return;
    	referenceHandlerThread = findThread(referenceHandlerThread, "Reference Handler");
    	while(System.nanoTime() < deadline) {
    		Thread rh = referenceHandlerThread;
    		boolean referenceHandlerIdle = rh==null || !rh.isAlive()
    				|| hasFrame(rh, "java.lang.ref.Reference", "waitForReferencePendingList");
    		Thread ct = qtjambiCleanupThread;
    		boolean cleanupIdle = !ct.isAlive()
    				|| ((ct.getState()==Thread.State.WAITING || ct.getState()==Thread.State.TIMED_WAITING)
    						&& hasFrame(ct, "java.lang.ref.ReferenceQueue", "remove"));
    		if(referenceHandlerIdle && cleanupIdle)
    			return;
    		Thread.sleep(1);
    	}
    }
    
    public static String currentThreadToString(){
    	return threadToString(Thread.currentThread());
    }

    @Deprecated
	private static String threadToString(Thread thread){
		return ""+thread.getId();
	}

	public static void setTestClassName(String n) {
		testClassName = n;
	}

	public static String testClassName() {
		return testClassName;
	}
	public String testMethodName() {
		return testMethodName;
	}
}
