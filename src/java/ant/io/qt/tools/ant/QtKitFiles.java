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

package io.qt.tools.ant;

import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Collections;
import java.util.Map;
import java.util.TreeMap;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * The information of "qmake -query" read from the files of a Qt 6 kit, without running qmake:
 * <ul>
 * <li>installation paths: lib/cmake/Qt6/QtInstallPaths.cmake ("following what qmake -query provides")</li>
 * <li>QT_VERSION: mkspecs/qconfig.pri</li>
 * <li>QMAKE_XSPEC: QT_QMAKE_TARGET_MKSPEC of lib/cmake/Qt6/qt.toolchain.cmake (TargetSpec of bin/target_qt.conf)</li>
 * <li>cross kits (bin/target_qt.conf): QT_HOST_* and QMAKE_SPEC from HostPrefix, HostBinaries, ..., HostSpec,
 *     resolved like qmake does (HostPrefix relative to bin, the others relative to HostPrefix)</li>
 * </ul>
 * Installed cross kits (Android, windows-arm64) name the host of Qt's build machine in target_qt.conf
 * (e.g. HostPrefix=../../ with HostSpec=macx-clang); {@link #HOST_FOUND} tells whether that host exists.
 * A bin/qt.conf (e.g. the installer's Documentation=../../Docs/Qt-&lt;version&gt;) is applied like qmake does.
 * Other layouts (Qt of a Linux distribution, Homebrew) are not supported (null): qmake -query is needed there.
 */
final class QtKitFiles {
	private QtKitFiles() {}

	/** Key of the result: "true" if the host tools of the query exist (always for native kits). */
	static final String HOST_FOUND = "qtjambi.kitfiles.host.found";
	/** Key of the result: "true" for a cross kit (bin/target_qt.conf). */
	static final String CROSS_KIT = "qtjambi.kitfiles.cross";

	private static final Map<File,Map<String,String>> cache = Collections.synchronizedMap(new TreeMap<>());

	/** qt.conf [Paths] keys and the QT6_INSTALL_* names of QtInstallPaths.cmake they correspond to. */
	private static final Map<String,String> QT_CONF_KEYS;
	static {
		Map<String,String> keys = new TreeMap<>();
		keys.put("ArchData", "ARCHDATA");
		keys.put("Binaries", "BINS");
		keys.put("Data", "DATA");
		keys.put("Documentation", "DOCS");
		keys.put("Examples", "EXAMPLES");
		keys.put("Headers", "HEADERS");
		keys.put("Libraries", "LIBS");
		keys.put("LibraryExecutables", "LIBEXECS");
		keys.put("Plugins", "PLUGINS");
		keys.put("QmlImports", "QML");
		keys.put("Settings", "CONFIGURATION");
		keys.put("Tests", "TESTS");
		keys.put("Translations", "TRANSLATIONS");
		QT_CONF_KEYS = Collections.unmodifiableMap(keys);
	}

	/**
	 * The kit of a qmake executable or wrapper: the parent of its bin directory, symbolic links resolved
	 * (/usr/bin/qmake6 -&gt; /usr/lib/qt6/bin/qmake6). Null for a bare name like "qmake" (found in PATH by
	 * running it) or a missing file: such a qmake is queried by running it, as before.
	 */
	static File kitOfQmake(String qmakePath) {
		if(qmakePath==null || qmakePath.isEmpty())
			return null;
		File qmake = new File(qmakePath);
		if(!qmake.isAbsolute() || !qmake.isFile())
			return null;
		try {
			qmake = qmake.toPath().toRealPath().toFile();
		} catch (IOException e) {
			// keep the given path
		}
		File bin = qmake.getParentFile();
		return bin==null ? null : bin.getParentFile();
	}

	/**
	 * The query of the kit, keys as of qmake -query plus {@link #HOST_FOUND} and {@link #CROSS_KIT};
	 * null if the kit lacks the files (another layout, incomplete kit).
	 */
	static Map<String,String> query(File kitDir) {
		if(kitDir==null)
			return null;
		File key = kitDir.getAbsoluteFile();
		if(cache.containsKey(key))
			return cache.get(key);
		Map<String,String> result = read(key);
		cache.put(key, result);
		return result;
	}

	private static Map<String,String> read(File kitDir) {
		File cmakeDir = new File(kitDir, "lib/cmake/Qt6");
		File installPaths = new File(cmakeDir, "QtInstallPaths.cmake");
		File qconfig = new File(kitDir, "mkspecs/qconfig.pri");
		File toolchain = new File(cmakeDir, "qt.toolchain.cmake");
		if(!installPaths.isFile() || !qconfig.isFile())
			return null;
		String paths = text(installPaths), config = text(qconfig);
		if(paths==null || config==null)
			return null;

		Matcher prefixMatcher = Pattern.compile("QT6_INSTALL_PREFIX\\s+\\$\\{CMAKE_CURRENT_LIST_DIR\\}/?([^\\s)]*)").matcher(paths);
		if(!prefixMatcher.find())
			return null;
		File prefix = canonical(new File(cmakeDir, prefixMatcher.group(1)));
		Map<String,String> install = new TreeMap<>();
		Matcher set = Pattern.compile("set\\(QT6_INSTALL_(\\w+)\\s+\"([^\"]*)\"\\)").matcher(paths);
		while(set.find())
			install.put(set.group(1), set.group(2));
		// bin/qt.conf as qmake reads it: the installer writes one with Documentation=../../Docs/Qt-<version>
		// and Examples=../../Examples/Qt-<version>; Prefix relative to bin, the other paths relative to Prefix
		File qtConf = new File(kitDir, "bin/qt.conf");
		if(qtConf.isFile()) {
			Map<String,String> conf = confPaths(qtConf);
			if(conf.containsKey("Prefix"))
				prefix = canonical(new File(qtConf.getParentFile(), conf.get("Prefix")));
			for(Map.Entry<String,String> entry : QT_CONF_KEYS.entrySet()) {
				String value = conf.get(entry.getKey());
				if(value!=null && !value.isEmpty())
					install.put(entry.getValue(), value);
			}
		}

		String version = value(config, "QT_VERSION");
		if(version==null || !version.startsWith("6"))
			return null;

		Map<String,String> result = new TreeMap<>();
		result.put("QT_SYSROOT", "");
		result.put("QT_INSTALL_PREFIX", slashes(prefix));
		result.put("QT_INSTALL_ARCHDATA", path(prefix, install.getOrDefault("ARCHDATA", ".")));
		result.put("QT_INSTALL_DATA", path(prefix, install.getOrDefault("DATA", ".")));
		result.put("QT_INSTALL_DOCS", path(prefix, install.getOrDefault("DOCS", "doc")));
		result.put("QT_INSTALL_HEADERS", path(prefix, install.getOrDefault("HEADERS", "include")));
		result.put("QT_INSTALL_LIBS", path(prefix, install.getOrDefault("LIBS", "lib")));
		result.put("QT_INSTALL_LIBEXECS", path(prefix, install.getOrDefault("LIBEXECS", "libexec")));
		result.put("QT_INSTALL_BINS", path(prefix, install.getOrDefault("BINS", "bin")));
		result.put("QT_INSTALL_TESTS", path(prefix, install.getOrDefault("TESTS", "tests")));
		result.put("QT_INSTALL_PLUGINS", path(prefix, install.getOrDefault("PLUGINS", "plugins")));
		result.put("QT_INSTALL_QML", path(prefix, install.getOrDefault("QML", "qml")));
		result.put("QT_INSTALL_TRANSLATIONS", path(prefix, install.getOrDefault("TRANSLATIONS", "translations")));
		// qmake reports no settings directory on Windows
		result.put("QT_INSTALL_CONFIGURATION", AndroidSdk.WINDOWS ? "" : path(prefix, install.getOrDefault("CONFIGURATION", "etc/xdg")));
		result.put("QT_INSTALL_EXAMPLES", path(prefix, install.getOrDefault("EXAMPLES", "examples")));
		result.put("QT_INSTALL_DEMOS", result.get("QT_INSTALL_EXAMPLES"));
		result.put("QMAKE_VERSION", "3.1");
		result.put("QT_VERSION", version);

		String xspec = null;
		String toolchainText = toolchain.isFile() ? text(toolchain) : null;
		if(toolchainText!=null) {
			Matcher m = Pattern.compile("set\\(QT_QMAKE_TARGET_MKSPEC\\s+([^\\s)]+)").matcher(toolchainText);
			if(m.find())
				xspec = m.group(1);
		}

		File targetQtConf = new File(kitDir, "bin/target_qt.conf");
		if(targetQtConf.isFile()) {
			// cross kit: host part as qmake -qtconf target_qt.conf resolves it
			Map<String,String> conf = confPaths(targetQtConf);
			if(xspec==null)
				xspec = conf.get("TargetSpec");
			File hostPrefix = canonical(new File(targetQtConf.getParentFile(), conf.getOrDefault("HostPrefix", "..")));
			File hostBins = new File(hostPrefix, conf.getOrDefault("HostBinaries", "bin"));
			File hostLibexecs = new File(hostPrefix, conf.getOrDefault("HostLibraryExecutables", "libexec"));
			result.put("QT_HOST_PREFIX", slashes(hostPrefix));
			result.put("QT_HOST_DATA", path(hostPrefix, conf.getOrDefault("HostData", ".")));
			result.put("QT_HOST_BINS", slashes(hostBins));
			result.put("QT_HOST_LIBS", path(hostPrefix, conf.getOrDefault("HostLibraries", "lib")));
			result.put("QT_HOST_LIBEXECS", slashes(hostLibexecs));
			result.put("QMAKE_SPEC", conf.getOrDefault("HostSpec", ""));
			result.put(CROSS_KIT, "true");
			result.put(HOST_FOUND, Boolean.toString(hasMoc(hostBins) || hasMoc(hostLibexecs)));
		}else {
			result.put("QT_HOST_PREFIX", result.get("QT_INSTALL_PREFIX"));
			result.put("QT_HOST_DATA", result.get("QT_INSTALL_DATA"));
			result.put("QT_HOST_BINS", result.get("QT_INSTALL_BINS"));
			result.put("QT_HOST_LIBS", result.get("QT_INSTALL_LIBS"));
			result.put("QT_HOST_LIBEXECS", result.get("QT_INSTALL_LIBEXECS"));
			result.put(CROSS_KIT, "false");
			result.put(HOST_FOUND, "true");
		}
		if(xspec==null)
			return null;
		result.put("QMAKE_XSPEC", xspec);
		if(!result.containsKey("QMAKE_SPEC"))
			result.put("QMAKE_SPEC", xspec);
		return Collections.unmodifiableMap(result);
	}

	/**
	 * The query of a target Qt in a sysroot on a cross host (linux-arm64 in WSL), from the qt.conf the build
	 * generates for it (qtdir@, qtkit@, sysroot@ of platform.properties, see {@link CrossHost#QTCONF}): host paths
	 * as qmake on the host reports them. QT_VERSION comes from mkspecs/qconfig.pri of the target Qt, read
	 * through the host's file system root as seen from here (fsroot, e.g. \\wsl$\Ubuntu-22.04).
	 * @param hostSpec mkspec of the host kit (e.g. linux-g++ for gcc_64)
	 * @return null if the content lacks Prefix, HostPrefix or TargetSpec or qconfig.pri cannot be read
	 */
	static Map<String,String> fromGeneratedQtConf(String content, String fsroot, String hostSpec) {
		Map<String,String> conf = confPaths(content);
		String prefix = conf.get("Prefix"), hostPrefix = conf.get("HostPrefix"), xspec = conf.get("TargetSpec");
		if(prefix==null || hostPrefix==null || xspec==null || fsroot==null || fsroot.isEmpty())
			return null;
		String qconfig = text(new File(fsroot + (prefix + "/mkspecs/qconfig.pri").replace('/', File.separatorChar)));
		String version = qconfig==null ? null : value(qconfig, "QT_VERSION");
		if(version==null)
			return null;
		Map<String,String> result = new TreeMap<>();
		result.put("QT_SYSROOT", conf.getOrDefault("Sysroot", ""));
		result.put("QT_INSTALL_PREFIX", prefix);
		result.put("QT_INSTALL_ARCHDATA", hostPath(prefix, conf.getOrDefault("ArchData", ".")));
		result.put("QT_INSTALL_DATA", hostPath(prefix, conf.getOrDefault("Data", ".")));
		result.put("QT_INSTALL_DOCS", hostPath(prefix, conf.getOrDefault("Documentation", "doc")));
		result.put("QT_INSTALL_HEADERS", hostPath(prefix, conf.getOrDefault("Headers", "include")));
		result.put("QT_INSTALL_LIBS", hostPath(prefix, conf.getOrDefault("Libraries", "lib")));
		result.put("QT_INSTALL_LIBEXECS", hostPath(prefix, conf.getOrDefault("LibraryExecutables", "libexec")));
		result.put("QT_INSTALL_BINS", hostPath(prefix, conf.getOrDefault("Binaries", "bin")));
		result.put("QT_INSTALL_TESTS", hostPath(prefix, conf.getOrDefault("Tests", "tests")));
		result.put("QT_INSTALL_PLUGINS", hostPath(prefix, conf.getOrDefault("Plugins", "plugins")));
		result.put("QT_INSTALL_QML", hostPath(prefix, conf.getOrDefault("QmlImports", "qml")));
		result.put("QT_INSTALL_TRANSLATIONS", hostPath(prefix, conf.getOrDefault("Translations", "translations")));
		result.put("QT_INSTALL_CONFIGURATION", hostPath(prefix, conf.getOrDefault("Settings", "etc/xdg")));
		result.put("QT_INSTALL_EXAMPLES", hostPath(prefix, conf.getOrDefault("Examples", "examples")));
		result.put("QT_INSTALL_DEMOS", result.get("QT_INSTALL_EXAMPLES"));
		result.put("QT_HOST_PREFIX", hostPrefix);
		result.put("QT_HOST_DATA", hostPath(hostPrefix, conf.getOrDefault("HostData", ".")));
		result.put("QT_HOST_BINS", hostPath(hostPrefix, conf.getOrDefault("HostBinaries", "bin")));
		result.put("QT_HOST_LIBS", hostPath(hostPrefix, conf.getOrDefault("HostLibraries", "lib")));
		result.put("QT_HOST_LIBEXECS", hostPath(hostPrefix, conf.getOrDefault("HostLibraryExecutables", "libexec")));
		result.put("QMAKE_SPEC", hostSpec);
		result.put("QMAKE_XSPEC", xspec);
		result.put("QMAKE_VERSION", "3.1");
		result.put("QT_VERSION", version);
		result.put(CROSS_KIT, "true");
		result.put(HOST_FOUND, "true");
		return Collections.unmodifiableMap(result);
	}

	/** A path of a qt.conf on a Unix host: absolute, or relative to the prefix ("." is the prefix). */
	private static String hostPath(String prefix, String value) {
		if(value.startsWith("/"))
			return value;
		if(value.equals(".") || value.isEmpty())
			return prefix;
		return prefix.endsWith("/") ? prefix + value : prefix + "/" + value;
	}

	/** The NDK version an Android kit was built with (modules/Core.json, e.g. 30.0.16248370), or null. */
	static String androidNdkVersion(File kitDir) {
		String core = kitDir==null ? null : text(new File(kitDir, "modules/Core.json"));
		if(core==null)
			return null;
		Matcher m = Pattern.compile("\"ndk_version\"\\s*:\\s*\"([^\"]+)\"").matcher(core);
		return m.find() ? m.group(1) : null;
	}

	/** The [Paths] entries of a qt.conf. */
	private static Map<String,String> confPaths(File conf) {
		String text = text(conf);
		return text==null ? new TreeMap<>() : confPaths(text);
	}

	/** The [Paths] entries of a qt.conf's content. */
	private static Map<String,String> confPaths(String text) {
		Map<String,String> result = new TreeMap<>();
		boolean inPaths = false;
		for(String line : text.split("\\r?\\n")) {
			line = line.trim();
			if(line.startsWith("[")) {
				inPaths = line.equals("[Paths]");
			}else if(inPaths) {
				int idx = line.indexOf('=');
				if(idx>0)
					result.put(line.substring(0, idx).trim(), line.substring(idx+1).trim());
			}
		}
		return result;
	}

	private static boolean hasMoc(File dir) {
		return new File(dir, "moc.exe").isFile() || new File(dir, "moc").isFile();
	}

	/** The value of an assignment "KEY = value" of a .pri file. */
	private static String value(String pri, String key) {
		Matcher m = Pattern.compile("(?m)^\\s*" + Pattern.quote(key) + "\\s*=\\s*(\\S+)\\s*$").matcher(pri);
		return m.find() ? m.group(1) : null;
	}

	private static String path(File prefix, String relative) {
		File f = new File(relative);
		return slashes(canonical(f.isAbsolute() ? f : new File(prefix, relative)));
	}

	private static File canonical(File f) {
		try {
			return f.getCanonicalFile();
		} catch (IOException e) {
			return f.getAbsoluteFile();
		}
	}

	private static String slashes(File f) {
		return f.getPath().replace('\\', '/');
	}

	private static String text(File f) {
		try {
			return f.isFile() ? new String(Files.readAllBytes(f.toPath()), StandardCharsets.UTF_8) : null;
		} catch (IOException e) {
			return null;
		}
	}
}
