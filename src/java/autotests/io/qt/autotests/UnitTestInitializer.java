package io.qt.autotests;

import java.io.BufferedReader;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStreamReader;
import java.util.Properties;
import java.util.logging.LogManager;

import org.junit.jupiter.api.Assumptions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.TestInfo;

/**
 * Base class of all tests (JUnit Jupiter). Its {@code @BeforeAll} method runs first for every test class, as JUnit
 * Jupiter runs the {@code @BeforeAll} methods of superclasses before those of subclasses (the application of
 * {@link ApplicationInitializer} follows, then the {@code @BeforeAll} methods of the test class).
 */
public abstract class UnitTestInitializer {

	/**
	 * Skips the test on Android, e.g. for modules or JDK features that are not available there.
	 */
	static void assumeNotAndroid(String reason) {
		Assumptions.assumeFalse(io.qt.core.QOperatingSystemVersion.current().isAnyOfType(io.qt.core.QOperatingSystemVersion.OSType.Android),
				reason+" not available on Android");
	}

	/**
	 * Skips the test on Android unless the app may access Android's hidden APIs (system property test.hiddenapi,
	 * set by AndroidTestTask for the classes in its HIDDEN_API_CLASSES), e.g. for features QtJambi implements with
	 * internal fields of the runtime that Android hides from apps.
	 */
	static void assumeNotAndroidWithoutHiddenApi(String reason) {
		Assumptions.assumeFalse(isAndroidWithoutHiddenApi(), reason+" needs access to hidden APIs on Android");
	}

	/**
	 * Whether the test runs on Android without access to hidden APIs, see {@link #assumeNotAndroidWithoutHiddenApi(String)}.
	 */
	static boolean isAndroidWithoutHiddenApi() {
		return io.qt.core.QOperatingSystemVersion.current().isAnyOfType(io.qt.core.QOperatingSystemVersion.OSType.Android)
				&& !Boolean.getBoolean("test.hiddenapi");
	}

	/**
	 * Skips the test when 32 bit ARM code runs translated on an x86 Android emulator (armeabi-v7a on the x86
	 * Android 11 image). Its ARM translator (libndk_translation) crashes when longjmp returns to the setjmp call of
	 * Qt's antialiasing rasterizer (qgrayraster.c), which happens whenever a larger antialiased area overflows the
	 * raster pool, e.g. when showing styled widgets or rendering a big SVG.
	 * The translator is recognized by its library in the memory map of the process (os.arch reports the guest
	 * architecture there).
	 */
	static void assumeNoArm32Translation(String reason) {
		Assumptions.assumeFalse(isArm32Translation(), reason+" crashes the ARM translator of the x86 Android emulator");
	}

	private static Boolean isArm32Translation;

	static synchronized boolean isArm32Translation() {
		if(isArm32Translation==null) {
			isArm32Translation = false;
			if(io.qt.core.QOperatingSystemVersion.current().isAnyOfType(io.qt.core.QOperatingSystemVersion.OSType.Android)
					&& "arm".equals(io.qt.core.QSysInfo.buildCpuArchitecture())) {
				try(BufferedReader reader = new BufferedReader(new java.io.FileReader("/proc/self/maps"))){
					String line;
					while((line = reader.readLine())!=null) {
						if(line.contains("libndk_translation")) {
							isArm32Translation = true;
							break;
						}
					}
				} catch (IOException e) {
				}
			}
		}
		return isArm32Translation;
	}

	static {
		try {
			String logLevel = System.getProperty("qtjambi.log-level", "");
			switch(logLevel) {
			case "ALL":
			case "FINE":
			case "FINEST":
			case "SEVERE":
			case "INFO":
			case "WARNING":
				ByteArrayOutputStream out = new ByteArrayOutputStream();
				Properties properties = new Properties();
				properties.load(UnitTestInitializer.class.getResourceAsStream("debuglogging.properties"));
				properties.setProperty(".level", logLevel);
				properties.setProperty("io.qt.level", logLevel);
				properties.setProperty("io.qt.core.level", logLevel);
				properties.setProperty("io.qt.internal.level", logLevel);
				properties.setProperty("io.qt.cleanup.level", logLevel);
				properties.setProperty("io.qt.autotests.level", logLevel);
				properties.store(out, null);
				LogManager.getLogManager().readConfiguration(new ByteArrayInputStream(out.toByteArray()));
				break;
			default:
				LogManager.getLogManager().readConfiguration(UnitTestInitializer.class.getResourceAsStream("debuglogging.properties"));
				break;
			}
		} catch (SecurityException | IOException e1) {
			e1.printStackTrace();
		}
	}
	
	/**
	 * Before the first test of a class, before the application is created:
	 * waits for input (QTJAMBI_TEST_ATTACH, -Dtest.attach) or for a delay (QTJAMBI_TEST_DELAY, -Dtest.delay)
	 * to attach a debugger, and registers the name of the test class.
	 * The initialization tests (TestInitialization*) get their JVM settings from run.init
	 * (src/java/autotests/build.xml): release only, empty io.qt.library-path-override, no deployment settings.
	 */
	@BeforeAll
	static void prepareTestClass(TestInfo testInfo) {
		Class<?> testClass = testInfo.getTestClass().orElseThrow(IllegalStateException::new);
		if(System.getenv().containsKey("QTJAMBI_TEST_ATTACH") || Boolean.getBoolean("test.attach")) {
			System.out.println(testClass.getSimpleName()+" continues after input:");
			try (BufferedReader br = new BufferedReader(new InputStreamReader(System.in))){
				String l = br.readLine();
				while(l==null || l.isEmpty()){
					Thread.sleep(500);
					l = br.readLine();
				}
			} catch (Exception e) {
				throw new ExceptionInInitializerError(e);
			}
		}else if(System.getenv().containsKey("QTJAMBI_TEST_DELAY") || !"".equals(System.getProperty("test.delay", ""))) {
			try {
				int delay = Integer.parseInt(System.getenv().containsKey("QTJAMBI_TEST_DELAY") ? System.getenv("QTJAMBI_TEST_DELAY") : System.getProperty("test.delay", ""));
				for (int i = delay; i > 0; --i) {
					System.out.println(testClass.getSimpleName()+" starts in "+i+"s");
					Thread.sleep(1000);
				}
			} catch (Exception e) {
				throw new ExceptionInInitializerError(e);
			}
		}
		ApplicationInitializer.setTestClassName(testClass.getSimpleName());
	}
}
