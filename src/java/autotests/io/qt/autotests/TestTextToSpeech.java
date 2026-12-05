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

import java.util.*;
import java.util.concurrent.atomic.*;

import org.junit.jupiter.api.Assertions;

import io.qt.core.*;
import io.qt.texttospeech.*;

@QtApplication(AppType.QApplication)
public class TestTextToSpeech extends ApplicationInitializer {
	
    /** Time an engine gets to start speaking or to report an error. */
    private static final int ENGINE_TIMEOUT = 10000;

    @org.junit.jupiter.api.Test
    public void test() throws Throwable {
    	AtomicBoolean said = new AtomicBoolean(false);
    	List<QThread> threads = new ArrayList<>();
    	List<String> engines = new ArrayList<>();
    	List<Throwable> throwables = Collections.synchronizedList(new ArrayList<>());
    	AtomicInteger finished = new AtomicInteger();
    	List<String> availableEngines = new ArrayList<>(QTextToSpeech.availableEngines());
    	System.out.println("TestTextToSpeech: available engines " + availableEngines);
    	if(QOperatingSystemVersion.current().isAnyOfType(QOperatingSystemVersion.OSType.Windows)
    			&& "arm64".equals(QSysInfo.currentCpuArchitecture())
    			&& availableEngines.remove("sapi")) {
    		// On Windows ARM64 (Parallels VM) sapi.dll raises an unhandled exception inside Speak()
    		// (0xe0000002 / SPERR_UNSUPPORTED_FORMAT for the audio device) which terminates the process.
    		System.out.println("TestTextToSpeech: skipping engine sapi on windows-arm64");
    	}
    	for(String engine : availableEngines) {
	    	QThread thread = QThread.create(()->{
	    		long start = System.currentTimeMillis();
	    		QEventLoop loop = new QEventLoop();
	    		System.out.println("TestTextToSpeech[" + engine + "]: creating engine");
	    		QTextToSpeech tts = new QTextToSpeech(engine);
	    		try {
	    			System.out.println("TestTextToSpeech[" + engine + "]: created, state " + tts.state() + ", error " + tts.errorReason() + " " + tts.errorString());
		        	Assertions.assertEquals(QTextToSpeech.ErrorReason.NoError, tts.errorReason(), engine + ": " + tts.errorString());
		        	tts.setLocale(QLocale.Language.English);
		        	tts.stateChanged.connect(state->{
		        		System.out.println("TestTextToSpeech[" + engine + "]: state " + state + " after " + (System.currentTimeMillis()-start) + " ms"
		        				+ (state==QTextToSpeech.State.Error ? ": " + tts.errorReason() + " " + tts.errorString() : ""));
		        		switch(state) {
		    			case Error:
		    	    		QTimer.singleShot(3000, loop::quit);
		    				break;
		    			case Speaking:
		    	    		said.set(true);
		    	    		QTimer.singleShot(3000, loop::quit);
		    				break;
		    			default:
		    				break;
		        		}
		        	});
		        	// an engine reaching neither Speaking nor Error (e.g. no audio device) must not block the thread forever
		        	QTimer.singleShot(ENGINE_TIMEOUT, ()->{
		        		System.out.println("TestTextToSpeech[" + engine + "]: no speech within " + ENGINE_TIMEOUT + " ms, state " + tts.state());
		        		loop.quit();
		        	});
		        	System.out.println("TestTextToSpeech[" + engine + "]: say()");
		        	tts.say("Text to speech test");
		        	System.out.println("TestTextToSpeech[" + engine + "]: say() returned after " + (System.currentTimeMillis()-start) + " ms, state " + tts.state());
		        	loop.exec();
	    		}catch(Throwable t){
	    			throwables.add(t);
	    		}finally {
		        	loop.dispose();
		        	tts.dispose();
		        	System.out.println("TestTextToSpeech[" + engine + "]: done after " + (System.currentTimeMillis()-start) + " ms");
	    		}
	    	});
	    	thread.setDaemon(true);
	    	// the test ends when all engines are done (or at the overall timeout below)
	    	thread.finished.connect(()->{
	    		if(finished.incrementAndGet()==availableEngines.size())
	    			QCoreApplication.quit();
	    	});
	    	threads.add(thread);
	    	engines.add(engine);
	    	thread.start();
	    	Thread.sleep(1000);
    	}
    	// quit() before exec() is lost: only wait if engines are still running
    	if(finished.get()<threads.size()) {
	    	QTimer.singleShot(ENGINE_TIMEOUT + 5000, QCoreApplication::quit);
	    	QCoreApplication.exec();
    	}
    	List<String> blocked = new ArrayList<>();
    	for(int i=0; i<threads.size(); ++i) {
    		QThread thread = threads.get(i);
	    	if(thread.isRunning()) {
	    		// quit() also ends the QEventLoop running in the thread (requestInterruption() does not)
	    		thread.quit();
	    		if(!thread.join(5000))
	    			blocked.add(engines.get(i));
	    	}
    	}
    	if(!blocked.isEmpty()) {
    		// e.g. say() not returning: the thread cannot be ended, but the test does not wait for it any longer
    		System.out.println("TestTextToSpeech: engines blocking their thread: " + blocked);
    		if(!said.get())
    			Assertions.fail("Text to speech engines blocking: " + blocked);
    	}
    	if(!throwables.isEmpty()) {
			if(said.get()) {
				for (Throwable throwable : throwables) {
					throwable.printStackTrace();
				}
			}else {
	    		Throwable error = throwables.get(0);
	    		if(!(error instanceof AssertionError)) {
	    			error = new AssertionError();
	    		}
				for (Throwable throwable : throwables) {
					if(error!=throwable) {
						error.addSuppressed(throwable);
					}
					if(!(throwable instanceof AssertionError)) {
						throwable.printStackTrace();
					}
				}
				throw error;
			}
    	}
    	Assertions.assertTrue(said.get(), "Text to speech test did not run");
    }
}
