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

import java.io.File;
import java.io.IOException;
import java.util.Map;
import java.util.TreeMap;
import java.util.logging.Handler;
import java.util.logging.Level;
import java.util.logging.LogRecord;
import java.util.logging.Logger;

import org.junit.jupiter.api.Assertions;

/**
 * Records the native libraries loaded by QtJambi's library loader
 * (log message "Loading library: '...' from location: ..." of logger io.qt.internal).
 * The initialization tests use it to check that the additional native libraries of a module
 * (e.g. QtJambiSqlWidgets in qtjambi-sql-native) are extracted and loaded only when needed.
 * {@link #install()} has to be called before QtJambi is initialized, i.e. in the static initializer of the test class.
 */
final class NativeLibraryLog extends Handler {
	private static final String PREFIX = "Loading library: '";
	private static final String LOCATION = "' from location: ";
	// strong reference: the logger configuration is kept as long as the logger exists
	private static final Logger logger = Logger.getLogger("io.qt.internal");
	private static final NativeLibraryLog instance = new NativeLibraryLog();
	// base name of the library file (without lib prefix and suffixes) -> file
	private final Map<String,File> loadedLibraries = new TreeMap<>();

	private NativeLibraryLog() {
		setLevel(Level.FINEST);
	}

	static void install() {
		synchronized(instance) {
			if(logger.getLevel()==null || logger.getLevel().intValue()>Level.FINEST.intValue())
				logger.setLevel(Level.FINEST);
			logger.removeHandler(instance);
			logger.addHandler(instance);
		}
	}

	@Override
	public void publish(LogRecord record) {
		String message = record.getMessage();
		if(message!=null && message.startsWith(PREFIX)) {
			int idx = message.indexOf(LOCATION);
			if(idx>0) {
				File file = new File(message.substring(idx+LOCATION.length()));
				synchronized(this) {
					loadedLibraries.put(baseName(file), file);
				}
			}
		}
	}

	/**
	 * QtJambiSqlWidgets6.dll -> QtJambiSqlWidgets6, libQtJambiSqlWidgets.so.6, QtJambiSqlWidgets.framework/... -> QtJambiSqlWidgets
	 */
	private static String baseName(File file) {
		String name = file.getName();
		File parent = file.getParentFile();
		// macOS framework: .../QtJambiSqlWidgets.framework/Versions/A/QtJambiSqlWidgets
		while(parent!=null) {
			if(parent.getName().endsWith(".framework")) {
				name = parent.getName();
				break;
			}
			parent = parent.getParentFile();
		}
		if(name.startsWith("lib"))
			name = name.substring(3);
		int idx = name.indexOf('.');
		if(idx>0)
			name = name.substring(0, idx);
		// Windows names keep the major version (QtJambiSql6.dll, debug QtJambiSqld6.dll): see loadedLibrary.
		// It cannot be stripped here because a library name may end with digits itself (QtJambiOpcUaX5096.dll).
		return name;
	}

	static File loadedLibrary(String baseName) {
		synchronized(instance) {
			File file = instance.loadedLibraries.get(baseName);
			if(file==null) {
				// Windows: <name>[d]<major version>, e.g. QtJambiSql6 or QtJambiSqld6
				for(Map.Entry<String,File> entry : instance.loadedLibraries.entrySet()) {
					String key = entry.getKey();
					if(key.startsWith(baseName) && key.substring(baseName.length()).matches("d?\\d+")
							&& entry.getValue().getName().toLowerCase().endsWith(".dll")) {
						file = entry.getValue();
						break;
					}
				}
			}
			return file;
		}
	}

	/**
	 * Library loading is only recorded if the loader logs it (not on Android or with static libraries):
	 * QtJambi itself is always loaded first.
	 */
	private static boolean isRecording() {
		synchronized(instance) {
			if(instance.loadedLibraries.isEmpty()) {
				System.out.println("NativeLibraryLog: no library loading recorded, skipping the check.");
				return false;
			}
			return true;
		}
	}

	static void assertLoaded(String baseName) {
		if(!isRecording())
			return;
		Assertions.assertNotNull(loadedLibrary(baseName), "native library "+baseName+" has not been loaded; loaded: "+loadedLibraries());
	}

	static void assertNotLoaded(String baseName) {
		if(!isRecording())
			return;
		Assertions.assertNull(loadedLibrary(baseName), "native library "+baseName+" must not be loaded; loaded: "+loadedLibraries());
	}

	/**
	 * The library has been loaded from the extracted native deployment, i.e. below java.io.tmpdir.
	 */
	static void assertExtracted(String baseName) {
		if(!isRecording())
			return;
		File file = loadedLibrary(baseName);
		Assertions.assertNotNull(file, "native library "+baseName+" has not been loaded; loaded: "+loadedLibraries());
		Assertions.assertTrue(file.exists(), "native library "+baseName+" does not exist: "+file);
		try {
			String tmpDir = new File(System.getProperty("java.io.tmpdir")).getCanonicalPath();
			String path = file.getCanonicalPath();
			Assertions.assertTrue(path.startsWith(tmpDir), "native library "+baseName+" has not been extracted to "+tmpDir+": "+path);
		} catch (IOException e) {
			Assertions.fail(e.getMessage());
		}
	}

	/**
	 * Name of a Qt library file, e.g. Qt6Widgets for "Widgets".
	 */
	static String qtLibrary(String library) {
		return "Qt"+io.qt.core.QLibraryInfo.version().majorVersion()+library;
	}

	static String loadedLibraries() {
		synchronized(instance) {
			return String.join(", ", instance.loadedLibraries.keySet());
		}
	}

	@Override
	public void flush() {
	}

	@Override
	public void close() throws SecurityException {
	}
}
