package io.qt.autotests;

import org.junit.jupiter.api.AfterAll;
import org.junit.jupiter.api.Assertions;
import org.junit.jupiter.api.BeforeAll;
import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.TestInfo;

import io.qt.qml.QQmlDebuggingEnabler;

public class TestQmlDebugging extends ApplicationInitializer{
	
	@BeforeAll
    public static void initializeTestApplication(TestInfo testInfo) throws Exception {
		System.setProperty("io.qt.enabled-qml-debugging", "true");
    	ApplicationInitializer.testInitializeWithGui();
    }
	
	@AfterAll
    public static void disposeTestApplication(TestInfo testInfo) throws Exception {
		ApplicationInitializer.macOSQt65EventLoopWorkaround();
    	ApplicationInitializer.testDispose();
    }
	
	@Test
	public void test() {
		Assertions.assertTrue(QQmlDebuggingEnabler.startTcpDebugServer(50000, QQmlDebuggingEnabler.StartMode.DoNotWaitForClient));
	}
}
