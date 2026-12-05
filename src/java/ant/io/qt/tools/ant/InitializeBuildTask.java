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

package io.qt.tools.ant;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintStream;
import java.net.MalformedURLException;
import java.net.URI;
import java.net.URL;
import java.net.URLConnection;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.Collections;
import java.util.Date;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.Properties;
import java.util.Set;
import java.util.StringTokenizer;
import java.util.TreeMap;
import java.util.TreeSet;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;

import io.qt.tools.ant.FindCompiler.Compiler;
import io.qt.tools.ant.OSInfo.Architecture;
import io.qt.tools.ant.OSInfo.OperationSystem;

public class InitializeBuildTask extends AbstractInitializeTask {
	
	private List<String> androidAbis = new ArrayList<>();
	private String qtVersion;
	private int qtMajorVersion;
	private int qtMinorVersion;
	private int qtPatchlevelVersion;
	private int qtJambiVersion;
	private int qtJambiReleaseVersion;
	private boolean useQtFramework;
	private String qtVersionSource = "";
	private String versionSuffix; // beta4
	private String libInfix = "";
	private boolean isMinGW;

	private final List<String> generatorPreProcDefinesList = new ArrayList<>();
	private final List<String> generatorStaticLibsList = new ArrayList<>();
	private final Set<String> skippedModules = new HashSet<>();
	/** host kit whose qmake runs with the target kit's target_qt.conf, see {@link #hostQmake(File, String)} */
	private File crossHostKit;

	/**
	 * qmake of the host kit for a cross kit (windows-arm64, Android): from tools.qt.bindir if already known,
	 * otherwise the sibling kit of the same compiler (msvc2022_64 for msvc2022_arm64) or, for Android kits,
	 * the first existing desktop kit; null if there is none.
	 */
	private File hostQmake(File targetKitDir, String qmakeName) {
		String toolsBindir = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(getProject()), Constants.TOOLS_BINDIR);
		if(toolsBindir!=null && !toolsBindir.isEmpty()) {
			File qmake = new File(toolsBindir, qmakeName);
			if(qmake.isFile())
				return qmake;
		}
		if(targetKitDir==null)
			return null;
		String kit = targetKitDir.getName();
		List<String> hostKits = new ArrayList<>();
		if(kit.endsWith("_arm64"))
			hostKits.add(kit.substring(0, kit.length()-"_arm64".length()) + "_64");
		if(kit.startsWith("android_"))
			hostKits.addAll(Arrays.asList("msvc2022_64", "msvc2019_64", "llvm-mingw_64", "mingw_64"));
		for(String hostKit : hostKits) {
			File qmake = new File(new File(new File(targetKitDir.getParentFile(), hostKit), "bin"), qmakeName);
			if(qmake.isFile())
				return qmake;
		}
		return null;
	}

	/**
	 * The "qmake -query" information of a kit: read from the kit's files for Qt 6 kits on this machine
	 * ({@link QtKitFiles}), otherwise (system Qt installations, kits on a cross host without a generated qt.conf) by running qmake -query.
	 * For a cross kit whose target_qt.conf names a host that does not exist here (installed Android and
	 * windows-arm64 kits), the host kit is searched like for the qmake wrapper ({@link #hostQmake(File, String)}).
	 */
	private Map<String,String> queryKit(OSInfo osInfo, File kitDir, String qmake) {
		Map<String,String> files = kitDir==null ? null : QtKitFiles.query(kitDir);
		if(files==null)
			return QMakeTask.query(osInfo, this, qmake);
		AntUtil.log(this, "Qt kit " + kitDir.getAbsolutePath() + ": read from its files (no qmake -query)", Project.MSG_INFO);
		if("true".equals(files.get(QtKitFiles.CROSS_KIT)) && !"true".equals(files.get(QtKitFiles.HOST_FOUND))) {
			if(crossHostKit==null) {
				File hostQmakeFile = hostQmake(kitDir.getAbsoluteFile(), QMakeTask.executableName(osInfo));
				if(hostQmakeFile!=null)
					crossHostKit = hostQmakeFile.getParentFile().getParentFile();
			}
			if(crossHostKit==null) {
				AntUtil.log(this, "host kit of " + kitDir.getName() + " not found: target_qt.conf names " + files.get("QT_HOST_PREFIX") + "; specify " + Constants.TOOLS_BINDIR, Project.MSG_WARN);
				return files;
			}
			AntUtil.log(this, "host kit of " + kitDir.getName() + ": " + crossHostKit.getAbsolutePath() + " (target_qt.conf names " + files.get("QT_HOST_PREFIX") + ")", Project.MSG_INFO);
			// the host tools are those of the host kit (same values as for qmake of the host kit with -qtconf)
			Map<String,String> query = new TreeMap<>(files);
			String hostKit = crossHostKit.getAbsolutePath().replace('\\', '/');
			query.put("QT_HOST_PREFIX", hostKit);
			query.put("QT_HOST_DATA", hostKit);
			query.put("QT_HOST_BINS", hostKit + "/bin");
			query.put("QT_HOST_LIBS", hostKit + "/lib");
			query.put("QT_HOST_LIBEXECS", hostKit + "/bin");
			query.put("QMAKE_SPEC", hostSpecOfKit(crossHostKit));
			return Collections.unmodifiableMap(query);
		}
		return files;
	}

	/** true if the Qt documentation directory contains qdoc index files (<module>/<module>.index) */
	private static boolean hasDocIndexFiles(File docDir) {
		File[] modules = docDir.listFiles(File::isDirectory);
		if(modules!=null) {
			for(File module : modules) {
				if(new File(module, module.getName() + ".index").isFile())
					return true;
			}
		}
		return false;
	}

	/** mkspec of a Windows desktop kit, derived from its directory name (msvc2022_64, mingw_64, llvm-mingw_64) */
	private static String hostSpecOfKit(File hostKit) {
		String kit = hostKit.getName();
		if(kit.startsWith("msvc"))
			return "win32-msvc";
		if(kit.startsWith("llvm-mingw"))
			return "win32-clang-g++";
		return "win32-g++";
	}

	/**
	 * true if the kit's qmake wrapper (qmake.bat, host-qmake.bat) calls a qmake that does not exist,
	 * e.g. "/Users/qt/work/install/bin\qmake6.exe" of Qt's build machine in installed Android and arm64 kits.
	 */
	private static boolean isBrokenQmakeWrapper(File wrapper) {
		if(!wrapper.isFile() || !wrapper.getName().endsWith(".bat"))
			return false;
		try {
			for(String line : Files.readAllLines(wrapper.toPath())) {
				line = line.trim();
				int idx = line.toLowerCase().indexOf(".exe");
				if(line.startsWith("@") || line.startsWith("rem ") || idx<0)
					continue;
				String exe = line.substring(0, idx+4).replace("\"", "").replace("%~dp0", wrapper.getParent()+File.separator);
				return !new File(exe).isFile();
			}
		} catch (IOException e) {
			return false;
		}
		return false;
	}

	/**
	 * Replaces a broken qmake wrapper of a cross kit by the qmake of the host kit with the kit's target_qt.conf
	 * (qmake -qtconf), sets qtjambi.qmake.args accordingly and returns that qmake; null if not possible.
	 */
	private File replaceBrokenQmakeWrapper(PropertyHelper propertyHelper, File kitBinDir, String qmakeName) {
		File targetQtConf = new File(kitBinDir, "target_qt.conf");
		File hostQmakeFile = hostQmake(kitBinDir.getParentFile(), qmakeName);
		if(!targetQtConf.isFile() || hostQmakeFile==null)
			return null;
		AntUtil.setProperty(propertyHelper, CrossHost.QMAKE_ARGS, "-qtconf\n" + targetQtConf.getAbsolutePath());
		crossHostKit = hostQmakeFile.getParentFile().getParentFile();
		AntUtil.log(this, "qmake of " + kitBinDir.getParentFile().getName() + ": " + hostQmakeFile.getAbsolutePath() + " -qtconf " + targetQtConf.getAbsolutePath(), Project.MSG_INFO);
		return hostQmakeFile;
	}

	static class ModuleInfo {
		enum Headers{
			Public,
			Private,
			PrivateOptional
		};
		ModuleInfo(String preprocdef, String libraryName){
			this(preprocdef, libraryName, Headers.Public);
		}
		ModuleInfo(String preprocdef, String libraryName, Headers requiredHeaders) {
			this.preprocdef = preprocdef;
			this.libraryName = libraryName;
			this.requiredHeaders = requiredHeaders;
			this.isPureStaticLib = false;
		}
		ModuleInfo(String preprocdef, String libraryName, Headers requiredHeaders, boolean staticlib) {
			this.preprocdef = preprocdef;
			this.libraryName = libraryName;
			this.requiredHeaders = requiredHeaders;
			this.isPureStaticLib = staticlib;
		}

		final String preprocdef;
		final String libraryName;
		final Headers requiredHeaders;
		final boolean isPureStaticLib;
	}

	private Map<String, ModuleInfo> moduleInfos;
	Map<String, ModuleInfo> moduleInfos(){
		if(moduleInfos==null) {
			Map<String, ModuleInfo> _moduleInfos = new TreeMap<>();
			_moduleInfos.put("core", new ModuleInfo("QTJAMBI_NO_CORE", "QtCore", ModuleInfo.Headers.Private));
			_moduleInfos.put("gui", new ModuleInfo("QTJAMBI_NO_GUI", "QtGui", ModuleInfo.Headers.Private));
			_moduleInfos.put("opengl", new ModuleInfo("QTJAMBI_NO_OPENGL", "QtOpenGL"));
			_moduleInfos.put("widgets", new ModuleInfo("QTJAMBI_NO_WIDGETS", "QtWidgets", ModuleInfo.Headers.Private));
			_moduleInfos.put("qml", new ModuleInfo("QTJAMBI_NO_QML", "QtQml", ModuleInfo.Headers.Private));
			_moduleInfos.put("quick", new ModuleInfo("QTJAMBI_NO_QUICK", "QtQuick", ModuleInfo.Headers.PrivateOptional));
			_moduleInfos.put("quicktest", new ModuleInfo("QTJAMBI_NO_QUICKTEST", "QtQuickTest"));
			_moduleInfos.put("quickcontrols", new ModuleInfo("QTJAMBI_NO_QUICKCONTROLS2", "QtQuickControls2"));
			_moduleInfos.put("quickwidgets", new ModuleInfo("QTJAMBI_NO_QUICKWIDGETS", "QtQuickWidgets"));
			_moduleInfos.put("xml", new ModuleInfo("QTJAMBI_NO_XML", "QtXml"));
			_moduleInfos.put("network", new ModuleInfo("QTJAMBI_NO_NETWORK", "QtNetwork"));
			_moduleInfos.put("concurrent", new ModuleInfo("QTJAMBI_NO_CONCURRENT", "QtConcurrent"));
			_moduleInfos.put("sql", new ModuleInfo("QTJAMBI_NO_SQL", "QtSql"));
			_moduleInfos.put("printsupport", new ModuleInfo("QTJAMBI_NO_PRINTSUPPORT", "QtPrintSupport"));
			_moduleInfos.put("networkauth", new ModuleInfo("QTJAMBI_NO_NETWORKAUTH", "QtNetworkAuth"));
			_moduleInfos.put("virtualkeyboard", new ModuleInfo("QTJAMBI_NO_VIRTUAL_KEYBOARD", "QtVirtualKeyboard"));
			_moduleInfos.put("serialport", new ModuleInfo("QTJAMBI_NO_SERIALPORT", "QtSerialPort"));
			_moduleInfos.put("serialbus", new ModuleInfo("QTJAMBI_NO_SERIALBUS", "QtSerialBus"));
			_moduleInfos.put("sensors", new ModuleInfo("QTJAMBI_NO_SENSORS", "QtSensors", ModuleInfo.Headers.PrivateOptional));
			_moduleInfos.put("location", new ModuleInfo("QTJAMBI_NO_LOCATION", "QtLocation"));
			_moduleInfos.put("positioning", new ModuleInfo("QTJAMBI_NO_POSITIONING", "QtPositioning"));
			_moduleInfos.put("bluetooth", new ModuleInfo("QTJAMBI_NO_BLUETOOTH", "QtBluetooth"));
			_moduleInfos.put("multimedia", new ModuleInfo("QTJAMBI_NO_MULTIMEDIA", "QtMultimedia"));
			_moduleInfos.put("svg", new ModuleInfo("QTJAMBI_NO_SVG", "QtSvg"));
			_moduleInfos.put("dbus", new ModuleInfo("QTJAMBI_NO_DBUS", "QtDBus", ModuleInfo.Headers.PrivateOptional));
			_moduleInfos.put("test", new ModuleInfo("QTJAMBI_NO_TEST", "QtTest"));
			_moduleInfos.put("help", new ModuleInfo("QTJAMBI_NO_HELP", "QtHelp"));
			_moduleInfos.put("qt3dcore", new ModuleInfo("QTJAMBI_NO_QT3DCORE", "Qt3DCore"));
			_moduleInfos.put("qt3dextras", new ModuleInfo("QTJAMBI_NO_QT3DEXTRAS", "Qt3DExtras"));
			_moduleInfos.put("qt3drender", new ModuleInfo("QTJAMBI_NO_QT3DRENDER", "Qt3DRender"));
			_moduleInfos.put("qt3dinput", new ModuleInfo("QTJAMBI_NO_QT3DINPUT", "Qt3DInput"));
			_moduleInfos.put("qt3dquick", new ModuleInfo("QTJAMBI_NO_QT3DQUICK", "Qt3DQuick"));
			_moduleInfos.put("qt3dquickrender", new ModuleInfo("QTJAMBI_NO_QT3DQUICKRENDER", "Qt3DQuickRender"));
			_moduleInfos.put("qt3dquickscene2d", new ModuleInfo("QTJAMBI_NO_QT3DQUICKSCENE2D", "Qt3DQuickScene2D"));
			_moduleInfos.put("qt3dquickextras", new ModuleInfo("QTJAMBI_NO_QT3DQUICKEXTRAS", "Qt3DQuickExtras"));
			_moduleInfos.put("qt3dlogic", new ModuleInfo("QTJAMBI_NO_QT3DLOGIC", "Qt3DLogic"));
			_moduleInfos.put("qt3danimation", new ModuleInfo("QTJAMBI_NO_QT3DANIMATION", "Qt3DAnimation"));
			_moduleInfos.put("websockets", new ModuleInfo("QTJAMBI_NO_WEBSOCKETS", "QtWebSockets"));
			_moduleInfos.put("webchannel", new ModuleInfo("QTJAMBI_NO_WEBCHANNEL", "QtWebChannel"));
			_moduleInfos.put("webchannelquick", new ModuleInfo("QTJAMBI_NO_WEBCHANNELQUICK", "QtWebChannelQuick"));
			_moduleInfos.put("webenginecore", new ModuleInfo("QTJAMBI_NO_WEBENGINECORE", "QtWebEngineCore"));
			_moduleInfos.put("webenginewidgets", new ModuleInfo("QTJAMBI_NO_WEBENGINEWIDGETS", "QtWebEngineWidgets"));
			_moduleInfos.put("webview", new ModuleInfo("QTJAMBI_NO_WEBVIEW", "QtWebView"));
			_moduleInfos.put("uitools", new ModuleInfo("QTJAMBI_NO_UITOOLS", "QtUiTools"));
			_moduleInfos.put("bodymovin", new ModuleInfo("QTJAMBI_NO_LOTTIE", "QtBodymovin"));
			_moduleInfos.put("datavisualization", new ModuleInfo("QTJAMBI_NO_DATA_VISUALIZATION", "QtDataVisualization"));
			_moduleInfos.put("charts", new ModuleInfo("QTJAMBI_NO_CHARTS", "QtCharts"));
			_moduleInfos.put("designer", new ModuleInfo("QTJAMBI_NO_DESIGNER", "QtDesigner"));
			_moduleInfos.put("uic", new ModuleInfo("QTJAMBI_NO_UI4", "QtDesigner", ModuleInfo.Headers.Private));
			_moduleInfos.put("remoteobjects", new ModuleInfo("QTJAMBI_NO_REMOTEOBJECTS", "QtRemoteObjects"));
			_moduleInfos.put("scxml", new ModuleInfo("QTJAMBI_NO_SCXML", "QtScxml"));
			_moduleInfos.put("nfc", new ModuleInfo("QTJAMBI_NO_NFC", "QtNfc"));
			_moduleInfos.put("texttospeech", new ModuleInfo("QTJAMBI_NO_TEXTTOSPEECH", "QtTextToSpeech"));
			_moduleInfos.put("xcbqpa", new ModuleInfo(null, "QtXcbQpa"));
			_moduleInfos.put("pdf", new ModuleInfo("QTJAMBI_NO_PDF", "QtPdf"));
			_moduleInfos.put("pdfwidgets", new ModuleInfo("QTJAMBI_NO_PDFWIDGETS", "QtPdfWidgets"));
			_moduleInfos.put("activex", new ModuleInfo("QTJAMBI_NO_ACTIVEX", "QtAxBase", ModuleInfo.Headers.Public, true));
			_moduleInfos.put("multimediawidgets", new ModuleInfo("QTJAMBI_NO_MULTIMEDIAWIDGETS", "QtMultimediaWidgets"));
			_moduleInfos.put("quick3d", new ModuleInfo("QTJAMBI_NO_QUICK3D", "QtQuick3D"));
			_moduleInfos.put("insighttracker", new ModuleInfo("QTJAMBI_NO_INSIGHTTRACKER", "QtInsightTracker"));
			_moduleInfos.put("openglwidgets", new ModuleInfo("QTJAMBI_NO_OPENGLWIDGETS", "QtOpenGLWidgets"));
			_moduleInfos.put("svgwidgets", new ModuleInfo("QTJAMBI_NO_SVGWIDGETS", "QtSvgWidgets"));
			_moduleInfos.put("webenginequick", new ModuleInfo("QTJAMBI_NO_WEBENGINEQUICK", "QtWebEngineQuick", ModuleInfo.Headers.PrivateOptional));
			_moduleInfos.put("statemachine", new ModuleInfo("QTJAMBI_NO_STATEMACHINE", "QtStateMachine"));
			_moduleInfos.put("coap", new ModuleInfo("QTJAMBI_NO_COAP", "QtCoap"));
			_moduleInfos.put("mqtt", new ModuleInfo("QTJAMBI_NO_MQTT", "QtMqtt"));
			_moduleInfos.put("opcua", new ModuleInfo("QTJAMBI_NO_OPCUA", "QtOpcUa"));
			if((qtMajorVersion==6 && qtMinorVersion>=4) || qtMajorVersion>=7) {
				_moduleInfos.put("httpserver", new ModuleInfo("QTJAMBI_NO_HTTPSERVER", "QtHttpServer"));
				_moduleInfos.put("spatialaudio", new ModuleInfo("QTJAMBI_NO_SPATIALAUDIO", "QtSpatialAudio"));
			}
			if((qtMajorVersion==6 && qtMinorVersion>=5) || qtMajorVersion>=7) {
//				up to now there is no easy way to make these modules java-able. They are actually available as raw-Java solution.
				_moduleInfos.put("grpc", new ModuleInfo("QTJAMBI_NO_GRPC", "QtGrpc"));
				_moduleInfos.put("protobuf", new ModuleInfo("QTJAMBI_NO_PROTOBUF", "QtProtobuf"));
				skippedModules.add("grpc");
				skippedModules.add("protobuf");
			}
			if((qtMajorVersion==6 && qtMinorVersion>=6) || qtMajorVersion>=7) {
				_moduleInfos.put("shadertools", new ModuleInfo("QTJAMBI_NO_SHADERTOOLS", "QtShaderTools", ModuleInfo.Headers.Private));
				_moduleInfos.put("graphs", new ModuleInfo("QTJAMBI_NO_GRAPHS", "QtGraphs"));
			}
			if((qtMajorVersion==6 && qtMinorVersion>=8) || qtMajorVersion>=7) {
				_moduleInfos.put("graphswidgets", new ModuleInfo("QTJAMBI_NO_GRAPHS_WIDGETS", "QtGraphsWidgets"));
			}
			if((qtMajorVersion==6 && qtMinorVersion>=7) || qtMajorVersion>=7) {
				_moduleInfos.put("qmlbuiltins", new ModuleInfo("QTJAMBI_NO_QMLBUILTINS", "QtQmlBuiltins", ModuleInfo.Headers.Public, true));
			}
			if((qtMajorVersion==6 && qtMinorVersion>=11) || qtMajorVersion>=7) {
				_moduleInfos.put("tasktree", new ModuleInfo("QTJAMBI_NO_TASKTREE", "QtTaskTree"));
				_moduleInfos.put("canvaspainter", new ModuleInfo("QTJAMBI_NO_CANVASPAINTER", "QtCanvasPainter"));
				_moduleInfos.put("openapi", new ModuleInfo("QTJAMBI_NO_OPENAPI", "QtOpenApiCommon"));
				skippedModules.add("openapi");
			}
			if((qtMajorVersion==6 && qtMinorVersion>=12) || qtMajorVersion>=7) {
				_moduleInfos.put("qmldesignsupport", new ModuleInfo("QTJAMBI_NO_QML_DESIGN_SUPPORT", "QtQmlDesignSupport"));
				_moduleInfos.put("labsstylekit", new ModuleInfo("QTJAMBI_NO_LABS_STYLE_KIT", "QtLabsStyleKit"));
			}
			moduleInfos = Collections.unmodifiableMap(_moduleInfos);
		}
		return moduleInfos;
	}
	
	static class QtContent {
		QtContent(String query, String dir) {
			this.query = query;
			this.dir = dir;
		}

		final String query;
		final String dir;
	}
	private final static Map<String,QtContent> qtContents;
	static{
		Map<String,QtContent> _qtContents = new TreeMap<>();
		_qtContents.put("qtjambi.qtdir", new QtContent("QT_INSTALL_PREFIX", null));
		_qtContents.put(Constants.BINDIR, new QtContent("QT_INSTALL_BINS", "bin"));
		_qtContents.put(Constants.TOOLS_BINDIR, new QtContent("QT_HOST_BINS", "bin"));
		_qtContents.put(Constants.TOOLS_LIBDIR, new QtContent("QT_HOST_LIBS", "lib"));
		_qtContents.put(Constants.LIBDIR, new QtContent("QT_INSTALL_LIBS", "lib"));
		_qtContents.put(Constants.LIBEXECDIR, new QtContent("QT_INSTALL_LIBEXECS", "libexec"));
		_qtContents.put(Constants.INCLUDEDIR, new QtContent("QT_INSTALL_HEADERS", "include"));
		_qtContents.put(Constants.PLUGINSDIR, new QtContent("QT_INSTALL_PLUGINS", "plugins"));
		_qtContents.put(Constants.DOCSDIR, new QtContent("QT_INSTALL_DOCS", null));
		_qtContents.put(Constants.QMLMODULESDIR, new QtContent("QT_INSTALL_QML", "qml"));
		_qtContents.put(Constants.TRANSLATIONSDIR, new QtContent("QT_INSTALL_TRANSLATIONS", "translations"));
		_qtContents.put(Constants.RESOURCESDIR, new QtContent("QT_INSTALL_DATA", "resources"));
		qtContents = Collections.unmodifiableMap(_qtContents);
	}

	// did somebody mention something about methods never being longer than 10
	// lines?
	@SuppressWarnings("unused")
	public void executeInitialize() throws BuildException {
		OSInfo osInfo = OSInfo.instance(getProject());
		String testConf = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.test.conf");
		String testVersion = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.test.version");
		if(!"true".equals(AntUtil.getPropertyAsString(propertyHelper, "build.properties.loaded"))){
			Properties properties = new Properties();
			try (FileInputStream stream = new FileInputStream(new File("build.properties"))) {
				properties.load(stream);
			} catch (IOException e) {
				getProject().log("reading build.properties", e, Project.MSG_ERR);
			}
			for(Object key : properties.keySet()) {
				propertyHelper.setNewProperty(key.toString(), properties.get(key));
			}
		}
		String skip = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.skipped.modules");
		if (skip != null) {
			for (String s : skip.split(",")) {
				if("core".equals(s)
						|| "gui".equals(s)
						|| "widgets".equals(s))
					throw new BuildException("It's not possible to exclude module "+s+" from being generated.");
				skippedModules.add(s.trim());
			}
		}

		String sourceValue;

		String sep = AntUtil.getPropertyAsString(propertyHelper, "sep");
		if (sep == null || sep.isEmpty()) {
			sep = File.separator;
			sourceValue = " (auto-detect)";
		} else {
			sourceValue = null;
		}
		mySetProperty(-1, "sep", sourceValue, sep, true);

		String psep = AntUtil.getPropertyAsString(propertyHelper, "psep");
		if (psep == null || psep.isEmpty()) {
			psep = File.pathSeparator;
			sourceValue = " (auto-detect)";
		} else {
			sourceValue = null;
		}
		mySetProperty(-1, "psep", sourceValue, psep, true);

		{
			String value = AntUtil.getPropertyAsString(propertyHelper, "jnicheck"); // used here
			if (value == null || value.isEmpty()) {
				value = System.getenv("JNICHECK");
				AntUtil.setProperty(propertyHelper, "jnicheck", Boolean.toString(value != null));
			}
			value = TestSelection.raw(getProject()); // test, TEST or $TEST; per configuration see TestSelection
			if (value != null && !value.isEmpty()) {
				AntUtil.setProperty(propertyHelper, "test", value);
				AntUtil.log(this, "test=" + value, Project.MSG_INFO);
			}
		}
		
		String s;
		FindCompiler finder = new FindCompiler(this.propertyHelper, osInfo, this);
		Compiler compiler;
		{
			Compiler detectedCompiler = null;
			String compilerError = null;
			try {
				detectedCompiler = finder.decideCompiler();
			} catch (BuildException e) {
				String makeTool = AntUtil.getPropertyAsString(propertyHelper, "make.tool");
				if(makeTool==null || makeTool.isEmpty())
					compilerError = e.getMessage();
			}
			String compilerValue = AntUtil.getPropertyAsString(propertyHelper, Constants.COMPILER);
			if (compilerValue == null || compilerValue.isEmpty()) {
				sourceValue = " (available compilers: " + finder.getAvailableCompilers() + "; auto-detected)";
				compilerValue = (detectedCompiler==null ? "" : detectedCompiler.toString());
				compiler = detectedCompiler;
			} else {
				if ("help".equals(compilerValue) || "?".equals(compilerValue)) {
					Compiler[] values = Compiler.values();
					s = Arrays.toString(values);
					throw new BuildException(Constants.COMPILER + " valid values: " + s);
				}
				compiler = Compiler.resolve(compilerValue);
				sourceValue = " (available compilers: " + finder.getAvailableCompilers() + "; detected: "
						+ (detectedCompiler==null ? "none" : detectedCompiler) + ")";
			}
			isMinGW = compiler==Compiler.MinGW || compiler==Compiler.MinGW_W64 || compiler==Compiler.LLVM_MinGW_W64;
			mySetProperty(-1, Constants.COMPILER, sourceValue, compilerValue, true); // report value
			if(compilerError!=null)
				mySetProperty(-1, "qtjambi.compiler.error", sourceValue, compilerError, true);
		}

		String qtQmake = AntUtil.getPropertyAsString(propertyHelper, "qmake");

		String qtjambiFullVersion;
		if(testConf==null) {
			Map<String,String> qmakeQuery;
			if(qtQmake!=null && !qtQmake.isEmpty()) {
				sourceValue = " (from property:qmake)";
				qmakeQuery = queryKit(osInfo, CrossHost.of(getProject())==null ? QtKitFiles.kitOfQmake(qtQmake) : null, qtQmake);
				if(new File(qtQmake).isAbsolute() || new File(qtQmake).exists()) {
					mySetProperty(-1, Constants.QMAKE, sourceValue, new File(qtQmake).getName(), true);
					mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, new File(qtQmake).getAbsolutePath(), true);
				}else{
					String fsroot = AntUtil.getPropertyAsString(propertyHelper, "fsroot");
					String binDir = qmakeQuery.get("QT_INSTALL_BINS");
					if(fsroot!=null && !fsroot.isEmpty()) {
						binDir = fsroot + binDir.replace('/', File.separatorChar);
					}
					File qmakeFile = new File(binDir, QMakeTask.executableName(osInfo));
					if(qmakeFile.exists()) {
						mySetProperty(-1, Constants.QMAKE, sourceValue, qmakeFile.getName(), true);
						mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, qtQmake = qmakeFile.getAbsolutePath(), true);
					}else {
						qmakeFile = Util.TRY_LOCATE_EXEC(qtQmake, "", "");
						if(qmakeFile.exists()) {
							mySetProperty(-1, Constants.QMAKE, sourceValue, qmakeFile.getName(), true);
							mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, qtQmake = qmakeFile.getAbsolutePath(), true);
						}else {
							mySetProperty(-1, Constants.QMAKE, sourceValue, qtQmake, true);
							mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, qtQmake, true);
						}
					}
				}
			}else {
				String QTDIR = AntUtil.getPropertyAsString(propertyHelper, "QTDIR"); // used here
				if (QTDIR == null || QTDIR.isEmpty()) {
					QTDIR = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir");
				}
				if (QTDIR == null || QTDIR.isEmpty()) {
					QTDIR = System.getenv("QTDIR");
				}
				if (QTDIR != null && !QTDIR.isEmpty()) {
					File qtdirDir = new File(QTDIR);
					if (qtdirDir.isDirectory()) {
						QTDIR = qtdirDir.getAbsolutePath();
						AntUtil.log(this, "QTDIR is set: " + prettyValue(QTDIR), Project.MSG_INFO);
					} else {
						QTDIR = null;
					}
				}
				if (QTDIR == null || QTDIR.isEmpty()) {
					String value = AntUtil.getPropertyAsString(propertyHelper, Constants.BINDIR);
					if (value != null && !value.isEmpty()) {
						File binDir = new File(value);
						if (binDir.isDirectory()) {
							QTDIR = binDir.getParent();
						} else {
							throw new BuildException("No QTDIR specified.");
						}
					} else {
						throw new BuildException("No QTDIR specified.");
					}
				}
				if (QTDIR != null && !QTDIR.isEmpty()) {
					AntUtil.setProperty(propertyHelper, "QTDIR", QTDIR);
					AntUtil.setProperty(propertyHelper, "qtjambi.qtdir", QTDIR);
					AntUtil.setProperty(propertyHelper, Constants.BINDIR, new File(QTDIR, "bin").getAbsolutePath());
				}
				CrossHost crossHost = CrossHost.of(getProject());
				String hostQmake = AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE_ABSPATH);
				if(crossHost!=null && hostQmake!=null && !hostQmake.isEmpty()) {
					// qmake running on the cross host (e.g. inside of WSL)
					sourceValue = " (on " + crossHost.url() + ")";
					mySetProperty(-1, Constants.QMAKE, sourceValue, AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE), true);
					mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, hostQmake, true);
					// target Qt in a sysroot (sysroot@/target.qtdir@ of platform.properties): everything qmake -query
					// would report is in the generated qt.conf, only QT_VERSION is read from the target Qt
					qmakeQuery = null;
					String generatedQtConf = AntUtil.getPropertyAsString(propertyHelper, CrossHost.QTCONF);
					if(generatedQtConf!=null && generatedQtConf.indexOf('\n')>0) {
						String hostKit = hostQmake.replace('\\', '/');
						hostKit = hostKit.substring(0, Math.max(0, hostKit.lastIndexOf('/')));
						if(hostKit.endsWith("/bin"))
							hostKit = hostKit.substring(0, hostKit.length()-4);
						hostKit = hostKit.substring(hostKit.lastIndexOf('/')+1);
						String hostSpec = hostKit.startsWith("macos") || hostKit.startsWith("clang_64") ? "macx-clang"
								: hostKit.contains("arm64") ? "linux-aarch64-gnu-g++" : "linux-g++";
						qmakeQuery = QtKitFiles.fromGeneratedQtConf(generatedQtConf.substring(generatedQtConf.indexOf('\n')+1),
								AntUtil.getPropertyAsString(propertyHelper, "fsroot"), hostSpec);
						if(qmakeQuery!=null)
							AntUtil.log(this, "Qt kit " + qmakeQuery.get("QT_INSTALL_PREFIX") + " on " + crossHost.url() + ": read from the generated qt.conf (no qmake -query)", Project.MSG_INFO);
					}
					if(qmakeQuery==null)
						qmakeQuery = QMakeTask.query(osInfo, this, hostQmake);
				}else {
				sourceValue = null;
				qtQmake = AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE);
				String detectedQmake = QMakeTask.executableName(osInfo);
				if (qtQmake == null || qtQmake.isEmpty()) {
					qtQmake = detectedQmake;
					sourceValue = " (default)";
				} else if (!qtQmake.equals(detectedQmake)) {
					sourceValue = " (WARNING expected " + detectedQmake + ")";
				}
				String qtQmakeAbspath = AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE_ABSPATH);
				// a Qt 6 kit without qmake is described by its files (QtKitFiles) and built with CMake:
				// no qmake from PATH then, it would belong to another Qt
				File kitBin = new File(QTDIR, "bin");
				boolean kitWithoutQmake = !new File(kitBin, qtQmake).isFile()
						&& !(qtQmake.endsWith(".exe") && new File(kitBin, qtQmake.substring(0, qtQmake.length()-3)+"bat").isFile())
						&& QtKitFiles.query(new File(QTDIR))!=null;
				String detectedQmakeAbsolutePath = kitWithoutQmake ? null : QMakeTask.resolveExecutableAbsolutePath(getProject(), qtQmake);
				if(kitWithoutQmake)
					AntUtil.log(this, "Qt kit " + QTDIR + " has no " + qtQmake + ": building without qmake", Project.MSG_INFO);
				if ((qtQmakeAbspath == null || qtQmakeAbspath.isEmpty()) && detectedQmakeAbsolutePath!=null) {
					File detectedQmakeFile = new File(detectedQmakeAbsolutePath);
					if(!detectedQmakeFile.exists() && detectedQmakeAbsolutePath.endsWith(".exe")) {
						detectedQmakeAbsolutePath = detectedQmakeAbsolutePath.substring(0, detectedQmakeAbsolutePath.length()-3)+"bat";
						detectedQmakeFile = new File(detectedQmakeAbsolutePath);
						if(detectedQmakeFile.exists()) {
							qtQmake = qtQmake.substring(0, qtQmake.length()-3)+"bat";
						}
					}else if(osInfo.os()==OperationSystem.Windows && osInfo.crossOS()==OperationSystem.Windows) {
						if(osInfo.arch()==Architecture.x86_64 && osInfo.crossArch()==Architecture.arm64 && detectedQmakeAbsolutePath.endsWith(".exe")) {
							// The kit's host-qmake.bat calls the qmake of Qt's build machine (\Users\qt\work\install\bin\qmake6.exe),
							// so the qmake of the x64 host kit runs with the target kit's target_qt.conf instead.
							File hostQmakeFile = replaceBrokenQmakeWrapper(propertyHelper, detectedQmakeFile.getParentFile(), detectedQmakeFile.getName());
							if(hostQmakeFile!=null) {
								qtQmake = hostQmakeFile.getName();
								detectedQmakeFile = hostQmakeFile;
								detectedQmakeAbsolutePath = hostQmakeFile.getAbsolutePath();
							}else {
								qtQmake = "host-qmake.bat";
								detectedQmakeFile = new File(detectedQmakeFile.getParentFile(), qtQmake);
								detectedQmakeAbsolutePath = detectedQmakeFile.getAbsolutePath();
							}
						}
					}
					// e.g. Android kits: qmake.bat calls the qmake of Qt's build machine (/Users/qt/work/install/bin\qmake6.exe),
					// so the qmake of a host kit runs with the kit's target_qt.conf instead.
					// (QMakeTask.resolveExecutableAbsolutePath already returns qmake.bat when qmake.exe is missing)
					if(crossHostKit==null && osInfo.os()==OperationSystem.Windows && isBrokenQmakeWrapper(detectedQmakeFile)) {
						File hostQmakeFile = replaceBrokenQmakeWrapper(propertyHelper, detectedQmakeFile.getParentFile(), QMakeTask.executableName(osInfo));
						if(hostQmakeFile!=null) {
							qtQmake = hostQmakeFile.getName();
							detectedQmakeFile = hostQmakeFile;
							detectedQmakeAbsolutePath = hostQmakeFile.getAbsolutePath();
						}
					}
				}
				
				mySetProperty(-1, Constants.QMAKE, sourceValue, qtQmake, true);
	
				if (qtQmakeAbspath == null || qtQmakeAbspath.isEmpty()) {
					qtQmakeAbspath = detectedQmakeAbsolutePath;
					if (qtQmakeAbspath != null)
						sourceValue = " (auto-detected)";
					else
						sourceValue = " (WARNING not found)";
				} else {
					if (detectedQmakeAbsolutePath!=null && !qtQmakeAbspath.equals(detectedQmakeAbsolutePath))
						sourceValue = " (WARNING detected at " + detectedQmakeAbsolutePath + ")";
				}
				if(qtQmakeAbspath!=null)
					mySetProperty(-1, Constants.QMAKE_ABSPATH, sourceValue, qtQmakeAbspath, true);
				qmakeQuery = queryKit(osInfo, new File(QTDIR), qtQmakeAbspath);
				if(crossHostKit!=null) {
					// target_qt.conf of installed cross kits names the host of Qt's build machine
					// (arm64: HostPrefix=../../, HostSpec=win32-g++; Android: HostSpec=macx-clang):
					// the host tools are those of the host kit running qmake
					Map<String,String> query = new TreeMap<>(qmakeQuery);
					String hostKit = crossHostKit.getAbsolutePath().replace('\\', '/');
					query.put("QT_HOST_PREFIX", hostKit);
					query.put("QT_HOST_DATA", hostKit);
					query.put("QT_HOST_BINS", hostKit + "/bin");
					query.put("QT_HOST_LIBS", hostKit + "/lib");
					query.put("QT_HOST_LIBEXECS", hostKit + "/bin");
					query.put("QMAKE_SPEC", hostSpecOfKit(crossHostKit));
					qmakeQuery = query;
				}
				}
			}
			sourceValue = " (from qmake -query)";
			if(AntUtil.getPropertyAsString(propertyHelper, "QTDIR")==null)
				AntUtil.setProperty(propertyHelper, "QTDIR", AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir"));
			if (!decideQtVersion(qmakeQuery))
				throw new BuildException("Unable to determine Qt version.");
			String qtVersionShort = String.format("%1$s.%2$s", qtMajorVersion, qtMinorVersion);
			InputStream inStream = null;
			try {
				inStream = new FileInputStream("releases.properties");
				Properties releases = new Properties();
				releases.load(inStream);
				try {
					String value = releases.getProperty("current", "0");
					qtJambiReleaseVersion = Integer.parseInt(value);
					if(qtJambiReleaseVersion<0)
						qtJambiReleaseVersion = 0;
				} catch (NumberFormatException e) {
					qtJambiReleaseVersion = 0;
				}
				try {
					String value = releases.getProperty(String.format("%1$s.%2$s.0", qtMajorVersion, qtMinorVersion), "");
					if(value!=null && !value.isEmpty()) {
						qtJambiVersion = qtJambiReleaseVersion - Integer.parseInt(value);
						if(qtJambiVersion<0)
							qtJambiVersion = 0;
					}else {
						qtJambiVersion = 0;
					}
				} catch (NumberFormatException e) {
					qtJambiVersion = 0;
				}
			} catch (FileNotFoundException e) {
				// Acceptable failure
			} catch (IOException e) {
				throw new BuildException(e);
			} finally {
				if (inStream != null) {
					try {
						inStream.close();
					} catch (IOException e) {
						throw new BuildException(e);
					}
				}
			}
			sourceValue = " (auto-detected)";
			mySetProperty(-1, "qtjambi.patchversion", sourceValue, "" + qtJambiVersion, true); // report value
			qtjambiFullVersion = qtVersionShort + "." + qtJambiVersion;
			String versionSuffix = AntUtil.getPropertyAsString(propertyHelper, Constants.SUFFIX_VERSION);
			if(versionSuffix!=null && !versionSuffix.isEmpty()) {
				if (versionSuffix.equals("auto-suffix-date") || versionSuffix.equals("yyyyMMdd")) {
					SimpleDateFormat sdf = new SimpleDateFormat("yyyyMMdd");
					versionSuffix = "." + sdf.format(new Date());
				}
				mySetProperty(-1, "qtjambi.jar.version", sourceValue, qtjambiFullVersion + versionSuffix, true); // report
			}else {
				mySetProperty(-1, "qtjambi.jar.version", sourceValue, qtjambiFullVersion, true); // report
			}
			
			if(compiler!=null && compiler.name().startsWith("MSVC")) {
				if(compiler.name().endsWith("_arm64")) {
					if(osInfo.arch()!=OSInfo.Architecture.arm64) {
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Windows, OSInfo.Architecture.arm64);
					}else {
						qmakeQuery = new TreeMap<>(qmakeQuery);
						qmakeQuery.put("QMAKE_SPEC", qmakeQuery.get("QMAKE_XSPEC"));
						qmakeQuery.put("QT_HOST_BINS", qmakeQuery.get("QT_INSTALL_BINS"));
						qmakeQuery.put("QT_HOST_LIBS", qmakeQuery.get("QT_INSTALL_LIBS"));
						qmakeQuery.put("QT_HOST_LIBEXECS", qmakeQuery.get("QT_INSTALL_LIBEXECS"));
						qmakeQuery.put("QT_HOST_PREFIX", qmakeQuery.get("QT_INSTALL_PREFIX"));
						qmakeQuery = Collections.unmodifiableMap(qmakeQuery);
					}
				}else if(compiler.name().endsWith("_x64")) {
					if(osInfo.arch()!=OSInfo.Architecture.x86_64)
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Windows, OSInfo.Architecture.x86_64);
				}
			}
			if (!decideQMAKE_XSPEC(osInfo, qmakeQuery))
				throw new BuildException("Unable to determine QMAKE_XSPEC");
			String fsroot = AntUtil.getPropertyAsString(propertyHelper, "fsroot");
			for(Map.Entry<String, QtContent> entry : qtContents.entrySet()) {
				String value = AntUtil.getPropertyAsString(propertyHelper, entry.getKey());
				if(value==null || value.isEmpty()) {
					value = qmakeQuery.get(entry.getValue().query);
					if(fsroot!=null && !fsroot.isEmpty()) {
						value = fsroot + value.replace('/', File.separatorChar);
					}
					switch(entry.getKey()) {
					case Constants.RESOURCESDIR:
						value += "/" + entry.getValue().dir;
						break;
					case Constants.DOCSDIR:
						// kits installed without the installer's post-processing report <kit>/doc (only config and global);
						// the documentation with the *.index files the generator reads is in <Qt>/Docs/Qt-<version>
						if(value!=null && !hasDocIndexFiles(new File(value))) {
							File kitDir = new File(value).getParentFile();
							File docs = kitDir==null || kitDir.getParentFile()==null ? null
									: new File(new File(kitDir.getParentFile().getParentFile(), "Docs"), "Qt-" + qtVersion);
							if(docs!=null && hasDocIndexFiles(docs)) {
								value = docs.getAbsolutePath();
								mySetProperty(-1, entry.getKey(), " (auto-detected, QT_INSTALL_DOCS has no *.index files)", value, true);
								continue;
							}
						}
						break;
					}
					mySetProperty(-1, entry.getKey(), sourceValue, value, true);
				}
			}
		}else { // testConf
			parseQtVersion(testVersion);
			String qtVersionShort = String.format("%1$s.%2$s", qtMajorVersion, qtMinorVersion);
			InputStream inStream = null;
			try {
				inStream = new FileInputStream("releases.properties");
				Properties releases = new Properties();
				releases.load(inStream);
				try {
					String value = releases.getProperty("current", "0");
					qtJambiReleaseVersion = Integer.parseInt(value);
				} catch (NumberFormatException e) {
					qtJambiReleaseVersion = 0;
				}
				try {
					String value = releases.getProperty(String.format("%1$s.%2$s.0", qtMajorVersion, qtMinorVersion), "");
					if(value!=null && !value.isEmpty())
						qtJambiVersion = qtJambiReleaseVersion - Integer.parseInt(value);
					else
						qtJambiVersion = 0;
				} catch (NumberFormatException e) {
					qtJambiVersion = 0;
				}
			} catch (FileNotFoundException e) {
				// Acceptable failure
			} catch (IOException e) {
				throw new BuildException(e);
			} finally {
				if (inStream != null) {
					try {
						inStream.close();
					} catch (IOException e) {
						throw new BuildException(e);
					}
				}
			}
			sourceValue = " (auto-detected)";
			mySetProperty(-1, "qtjambi.patchversion", sourceValue, "" + qtJambiVersion, true); // report value
			qtjambiFullVersion = qtVersionShort + "." + qtJambiVersion;
			String versionSuffix = AntUtil.getPropertyAsString(propertyHelper, Constants.SUFFIX_VERSION);
			if(versionSuffix!=null && !versionSuffix.isEmpty()) {
				mySetProperty(-1, "qtjambi.jar.version", sourceValue, qtjambiFullVersion + versionSuffix, true); // report
			}else {
				mySetProperty(-1, "qtjambi.jar.version", sourceValue, qtjambiFullVersion, true); // report
			}
			// the test version is only major.minor (ForeachVersionTask.deployedVersions): the exact Qt version of the
			// deployment (qt.version, qtjambi.qtversion.bundle, QT_VERSION of the tests) comes from its Qt library jars
			String deployedQt = deployedQtVersion(qtjambiFullVersion, testConf, qtVersionShort);
			if(deployedQt!=null)
				parseQtVersion(deployedQt);
		}
		String targetversions = AntUtil.getPropertyAsString(propertyHelper, "targetversions");
		if(targetversions!=null && !targetversions.isEmpty()) {
			List<String> versions = new ArrayList<>(Arrays.asList(targetversions.split("[\\,\\:\\;\\ \\+]")));
			String shortVersion = qtMajorVersion + "." + qtMinorVersion;
			boolean found = false;
			for(String version : versions) {
				if(version.contains(".")) {
					if(version.equals(shortVersion)) {
						found = true;
						break;
					}
				}else {
					if(version.equals(""+qtMajorVersion)) {
						found = true;
						break;
					}
				}
			}
			if(!found)
				throw new VersionSkip(); 
		}
		// value
		String osname = AntUtil.getPropertyAsString(propertyHelper, Constants.OSNAME);
		if (osname == null || osname.isEmpty()) {
			sourceValue = " (auto-detected)";
			if(osInfo.crossOS()==OSInfo.OperationSystem.Android && osInfo.crossArch()==null) {
				if(androidAbis.size()==1) {
					switch(androidAbis.get(0)) {
					case "arm64-v8a":
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.arm64);
						break;
					case "armeabi-v7a":
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.arm);
						break;
					case "x86":
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.x86);
						break;
					case "x86_64":
						osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.x86_64);
						break;
					}
				}else {
					String QTDIR = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir");
					if(QTDIR!=null) {
						String androidSpec = new File(QTDIR).getName();
						switch(androidSpec) {
						case "android_arm64_v8a":
							osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.arm64);
							break;
						case "android_armv7":
							osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.arm);
							break;
						case "android_x86":
							osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.x86);
							break;
						case "android_x86_64":
							osInfo.setCrossCompilation(OSInfo.OperationSystem.Android, OSInfo.Architecture.x86_64);
							break;
						}
					}else {
						osInfo.setCrossCompilation(null, null);
					}
				}
			}else if(osInfo.crossArch()!=null){
			}else {
				osInfo.setCrossCompilation(null, null);
			}
			osname = osInfo.targetPlatform(compiler);
		} else {
			if ("help".equals(osname) || "?".equals(osname)) {
				OSInfo.OperationSystem[] values = OSInfo.OperationSystem.values();
				s = Arrays.toString(values);
				throw new BuildException(Constants.OSNAME + " valid values: " + s);
			}
			sourceValue = " (predefined " + Constants.OSNAME + ")";
		}
		mySetProperty(-1, Constants.OSNAME, sourceValue, osname, true); // report value

		// -Dtest per configuration (TestSelection): the include patterns of this configuration's tests and
		// whether it runs a part of them only (src/java/autotests/build.xml)
		if(AntUtil.getPropertyAsString(propertyHelper, "test.includes")==null) {
			String selected = TestSelection.resolve(getProject(), osname);
			String raw = TestSelection.raw(getProject());
			if(selected!=null || raw!=null) {
				String includes = selected==null ? "*" : selected;
				mySetProperty(-1, "test.includes", " (-Dtest for " + osname + ")", includes, false);
				if(TestSelection.NO_TESTS.equals(selected))
					AntUtil.log(this, "No tests selected for " + osname + " by -Dtest=" + raw, Project.MSG_INFO);
			}
			if(selected!=null)
				mySetProperty(-1, "test.partial", " (-Dtest for " + osname + ")", "true", false);
		}

		String vsredistdirValue = AntUtil.getPropertyAsString(propertyHelper, Constants.VSREDISTDIR);
		if (vsredistdirValue != null && !vsredistdirValue.isEmpty()) {
			sourceValue = null; // " (environment variable $" + "VSREDISTDIR" + ")"; // not strictly true it
								// could be set by ant cmdline
			mySetProperty(-1, Constants.VSREDISTDIR_PACKAGE, sourceValue, vsredistdirValue, true); // report value

			String vsredistdirPackageValue = AntUtil.getPropertyAsString(propertyHelper, Constants.VSREDISTDIR_PACKAGE);
			if (vsredistdirPackageValue == null) {
				sourceValue = " (default value; feature need explicit enabling)";
				vsredistdirPackageValue = "false";
			} else {
				sourceValue = null;
			}
			mySetProperty(-1, Constants.VSREDISTDIR_PACKAGE, sourceValue, vsredistdirPackageValue, true); // report
																											// value
		} else {
			mySetProperty(0, Constants.VSREDISTDIR_PACKAGE, null, "false", true); // silently set false
		}

		String CROSS_COMPILE = System.getenv("CROSS_COMPILE"); // used here
		if (CROSS_COMPILE != null && !CROSS_COMPILE.isEmpty())
			AntUtil.log(this, "CROSS_COMPILE is set: " + prettyValue(CROSS_COMPILE), Project.MSG_INFO);

		s = null;
		switch (osInfo.crossOS()) {
		case Unknown:
			break;
		case MacOS:
			// Plugins are created by patching the prebuilt QtJambiPlugin library like on all other platforms;
			// the deployer updates the Mach-O code signature afterwards. Building the plugin loader from
			// generated C++ sources is still available via -Dqtjambi.pluginloader.build.from.source=true.
		default:
			s = osInfo.crossOS().name().toLowerCase();
			break;
		}
		if (s != null)
			AntUtil.setProperty(propertyHelper, Constants.OSPLATFORM, s);
		if(osInfo.crossOS().isUnixLike())
			AntUtil.setProperty(propertyHelper, "qtjambi.osplatform.islinuxorunix", "true");

		s = null;

		{
			Properties props = System.getProperties();
			for(String k : props.stringPropertyNames()) {
				Object v = System.getProperty(k);
				getProject().log("systemProperty[" + k + "] = " + v, Project.MSG_VERBOSE);
			}
		}

		String javaOsArch = System.getProperty("os.arch"); // arm|
		if ("arm".equals(javaOsArch)) {
			// FIXME get LE or BE
			s = "arm";
		} else {
			if (osname.endsWith("64"))
				s = "x86_64";
			else
				s = "i386";
		}
		if (s != null)
			AntUtil.setProperty(propertyHelper, Constants.OSCPU, s);

		if(testConf==null)
			finder.checkCompilerDetails();

		mySetProperty(-1, Constants.EXEC_STRIP, null, null, true); // report value

		String javaHomeTarget = decideJavaHomeTarget();
		if (javaHomeTarget == null)
			throw new BuildException(
					"Unable to determine JAVA_HOME_TARGET, setup environment variable JAVA_HOME (or JAVA_HOME_TARGET) or edit build.properties");

		String javaOsarchTarget = decideJavaOsarchTarget();
		if (javaOsarchTarget == null) {
			if (osInfo.os() != OSInfo.OperationSystem.MacOS) // On MacOSX there is no sub-dir inside the JDK include directory that
												// contains jni.h
				throw new BuildException(
						"Unable to determine JAVA_OSARCH_TARGET, setup environment variable JAVA_OSARCH_TARGET or edit build.properties");
		}

		String javaOscpu = decideJavaOscpu();
		if (javaOscpu == null)
			throw new BuildException(
					"Unable to determine JAVA_OSCPU, setup environment variable JAVA_OSCPU or edit build.properties");

		String javaOscpuTarget = decideJavaOscpuTarget();
		if (javaOscpuTarget == null)
			throw new BuildException(
					"Unable to determine JAVA_OSCPU_TARGET, setup environment variable JAVA_OSCPU_TARGET or edit build.properties");

		String generatorQtDir = AntUtil.getPropertyAsString(propertyHelper, "tools.qtdir");
		if (generatorQtDir != null && !generatorQtDir.isEmpty()) {
			final String[] emitB = { Constants.TOOLS_BINDIR, Constants.TOOLS_LIBDIR };
			for (String emit : emitB) {
				sourceValue = null;
				String value = AntUtil.getPropertyAsString(propertyHelper, emit);
				File dir = null;
				if (value != null && !value.isEmpty()) {
					dir = new File(value);
				} else if ((value == null || value.isEmpty()) && generatorQtDir != null) {
					dir = resolveDirectoryViaQTDIR(osInfo, generatorQtDir, emit);
					if (dir != null) {
						value = dir.getAbsolutePath();
						sourceValue = " (from qtjambi.generator.qtdir)";
					}
				}
				if (dir != null) {
					if (dir.isDirectory() == false)
						sourceValue = " (WARNING: path does not exist or is not a directory)";
				}
				mySetProperty(-1, emit, sourceValue, value, true);
			}
		} else {
			{
				sourceValue = null;
				String toolsBindir = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_BINDIR);
				if (toolsBindir == null || toolsBindir.isEmpty()) {
					String bindir = AntUtil.getPropertyAsString(propertyHelper, Constants.BINDIR);
					if (bindir != null && !bindir.isEmpty()) {
						sourceValue = " (inherited from ${" + Constants.BINDIR + "})";
						toolsBindir = bindir;
					}
				}
				mySetProperty(-1, Constants.TOOLS_BINDIR, sourceValue, toolsBindir, true); // report value
			}
			{
				sourceValue = null;
				String toolsLibdir = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_LIBDIR);
				if (toolsLibdir == null || toolsLibdir.isEmpty()) {
					String libdir = AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR);
					if (libdir != null && !libdir.isEmpty()) {
						sourceValue = " (inherited from ${" + Constants.LIBDIR + "})";
						toolsLibdir = libdir;
					}
				}
				mySetProperty(-1, Constants.TOOLS_LIBDIR, sourceValue, toolsLibdir, true); // report value
			}
		}
		if(testConf==null){
			sourceValue = null;
			String toolsQmake = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_QMAKE);
			String toolsBindir = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_BINDIR);
			String binDirProp = Constants.TOOLS_BINDIR;
			if (toolsQmake == null || toolsQmake.isEmpty()) {
				if(toolsBindir==null) {
					binDirProp = Constants.BINDIR;
					toolsQmake = AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE);
					sourceValue = " (inherited from ${" + Constants.QMAKE + "})";
				}else {
					sourceValue = " (auto-detected)";
					toolsQmake = QMakeTask.executableName(osInfo);
				}
			}
			mySetProperty(-1, Constants.TOOLS_QMAKE, sourceValue, toolsQmake, true); // report value

			// This method needs to look in Constants.TOOLS_BINDIR not Constants.BINDIR

			String toolsQmakeAbspath = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_QMAKE_ABSPATH);
			if (toolsQmakeAbspath == null || toolsQmakeAbspath.isEmpty()) {
				toolsQmakeAbspath = QMakeTask.resolveExecutableAbsolutePath(getProject(), toolsQmake, binDirProp);
				if (toolsQmakeAbspath != null)
					sourceValue = " (auto-detected)";
				else
					sourceValue = " (WARNING not found)";
			} else {
				try {
					String detectedQmakeAbsolutePath = QMakeTask.resolveExecutableAbsolutePath(getProject(), toolsQmake, binDirProp);
					if (!toolsQmakeAbspath.equals(detectedQmakeAbsolutePath))
						sourceValue = " (WARNING detected at " + detectedQmakeAbsolutePath + ")";
				} catch (Throwable e) {
				}
			}
			mySetProperty(-1, Constants.TOOLS_QMAKE_ABSPATH, sourceValue, toolsQmakeAbspath, true);
		}

		List<String> privateModules = new ArrayList<>();
//		privateModules.add("QtCore");
//		privateModules.add("QtGui");
//		privateModules.add("QtDesigner");
//		privateModules.add("QtRemoteObjects");
//		privateModules.add("QtQuick");
//		privateModules.add("QtShaderTools");
		Map<String, ModuleInfo> moduleInfos = moduleInfos();
		for (Map.Entry<String, ModuleInfo> entry : moduleInfos.entrySet()) {
			switch(entry.getValue().requiredHeaders) {
			case Private:
			case PrivateOptional:
				privateModules.add(entry.getValue().libraryName);
				break;
			default:
				break;
			}
		}
		{
			String pm = AntUtil.getPropertyAsString(propertyHelper, Constants.PRIVATE_MODULES);
			if(pm!=null)
				privateModules.addAll(Arrays.asList(pm.split(",")));
		}
		if (osInfo.os() == OSInfo.OperationSystem.MacOS) {
			String wantedSdk = AntUtil.getPropertyAsString(propertyHelper, Constants.QTJAMBI_MACOSX_MAC_SDK);
			String generatorIncludepaths = AntUtil.getPropertyAsString(propertyHelper, Constants.MAC_OS_GENERATE_FRAMEWORKS);
			if(generatorIncludepaths==null || generatorIncludepaths.isEmpty()) {
				AntUtil.setProperty(propertyHelper, Constants.MAC_OS_GENERATE_FRAMEWORKS, "true");
			}
		}
		if (qtMajorVersion >= 5) {
			AntUtil.setProperty(propertyHelper, "qt.feature.QT_NO_STYLE_PLASTIQUE", "true");
		}

		s = String.valueOf(qtVersion);
		AntUtil.log(this, Constants.QT_VERSION + " is " + s + qtVersionSource, Project.MSG_VERBOSE);
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION, s);
		AntUtil.setProperty(propertyHelper, Constants.VERSION, s); // this won't overwrite existing value
		if(testConf==null){
			String docs = AntUtil.getPropertyAsString(propertyHelper, Constants.DOCSDIR);
			if(docs==null) {
				String QTDIR = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir");
				File tryPath = new File(new File(new File(QTDIR).getParentFile().getParentFile(), "Docs"), "Qt-" + s);
				if(tryPath.isDirectory())
					mySetProperty(-1, Constants.DOCSDIR, " (auto-detected)", tryPath.getAbsolutePath(), true);
			}
		}

		s = String.valueOf(qtMajorVersion);
		AntUtil.log(this, Constants.QT_VERSION_MAJOR + " is " + s, Project.MSG_VERBOSE);
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION_MAJOR, s);
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION_MAJOR_NEXT, String.valueOf(qtMajorVersion + 1));
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION_MINOR, String.valueOf(qtMinorVersion));
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION_MINOR_NEXT, String.valueOf(qtMinorVersion + 1));
		AntUtil.setProperty(propertyHelper, Constants.QT_VERSION_PATCHLEVEL, String.valueOf(qtPatchlevelVersion));
		decideAlternativeJavaHomesTarget();

		versionSuffix = AntUtil.getPropertyAsString(propertyHelper, Constants.QT_SUFFIX_VERSION);
		mySetProperty(-1, Constants.QT_SUFFIX_VERSION, null, null, true); // report

		String canonVersionSuffix;
		if (versionSuffix != null)
			canonVersionSuffix = versionSuffix;
		else
			canonVersionSuffix = "";
		String bundleVersionMode = AntUtil.getPropertyAsString(propertyHelper, Constants.QT_BUNDLE_VERSION_MODE);
		if (bundleVersionMode != null) {
			if (bundleVersionMode.equals("auto-suffix-date")) {
				SimpleDateFormat sdf = new SimpleDateFormat("yyyyMMdd");
				s = qtVersion + "." + sdf.format(new Date()) + canonVersionSuffix;
			}
		} else {
			s = qtVersion + canonVersionSuffix;
		}
		mySetProperty(-1, Constants.QT_BUNDLE_VERSION, null, s, true);
		if(testConf==null){
			analyzeLibinfix(osInfo);
			List<String> includePaths = new ArrayList<>();
			String generatorIncludepaths = AntUtil.getPropertyAsString(propertyHelper, Constants.GENERATOR_INCLUDEPATHS);
			if (osInfo.crossOS() == OSInfo.OperationSystem.MacOS && useQtFramework) {
				String libdir = AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR);
				for (File frameworkDir : new File(libdir).listFiles()) {
					if (frameworkDir.isDirectory() && frameworkDir.getName().endsWith(".framework")) {
						String libName = frameworkDir.getName();
						libName = libName.substring(0, libName.length() - 10);
						File headers = new File(frameworkDir, "/Versions/" + qtMajorVersion + "/Headers");
						if (!headers.isDirectory())
							headers = new File(frameworkDir, "/Versions/A/Headers");
						if (!headers.isDirectory())
							headers = new File(frameworkDir, "/Versions/Current/Headers");
						if (!headers.isDirectory())
							headers = new File(frameworkDir, "/Headers");
						if (privateModules.contains(libName) && !includePaths.contains(headers.getAbsolutePath()
								+ "/" + qtMajorVersion + "." + qtMinorVersion + "." + qtPatchlevelVersion)) {
							includePaths.add(headers.getAbsolutePath() + "/" + qtMajorVersion + "." + qtMinorVersion
									+ "." + qtPatchlevelVersion);
						}
					}
				}
			} else {
				String includedir = generatorQtIncludedir();
				for (String privateModule : privateModules) {
					if (!includePaths.contains(new File(new File(includedir),
							privateModule + "/" + qtMajorVersion + "." + qtMinorVersion + "." + qtPatchlevelVersion)
									.getAbsolutePath()))
						includePaths.add(new File(new File(includedir),
								privateModule + "/" + qtMajorVersion + "." + qtMinorVersion + "." + qtPatchlevelVersion)
										.getAbsolutePath());
				}
			}
			if (generatorIncludepaths != null) {
				for (String path : generatorIncludepaths
						.split("[;" + (File.pathSeparatorChar == ';' ? "" : File.pathSeparator) + "]")) {
					if (!includePaths.contains(path))
						includePaths.add(path);
				}
			}
			String path = propertyHelper.replaceProperties(null, "${basedir}/src/cpp", null);
			if (!includePaths.contains(path))
				includePaths.add(path);
			mySetProperty(-1, Constants.GENERATOR_QT_INCLUDEDIR, null, generatorQtIncludedir(), true);
			AntUtil.setProperty(propertyHelper, Constants.GENERATOR_INCLUDEPATHS,
					String.join(File.pathSeparator, includePaths));
			AntUtil.log(this,
					Constants.GENERATOR_INCLUDEPATHS + ": " + String.join(File.pathSeparator, includePaths),
					Project.MSG_INFO);
		}

		{ // Need to detect the version of Qt we a reworking with before deciding
			// configuration
			String wantedConfiguration = AntUtil.getPropertyAsString(propertyHelper, Constants.CONFIGURATION);
			detectConfiguration(osInfo, wantedConfiguration); // all the magic is in here now
		}
		
		// intentionally not configurable (a -Dqtjambi.force.debug.info is overridden): no build without debug info.
		// Release libraries get debug info (MSVC: PDB); on Android and iOS the flag is off, Android strips the
		// libraries and keeps their debug info in debuginfo jars.
		{
			switch (osInfo.crossOS()) {
			case Android:
				// the release libraries are stripped by the build (android.strip), their debug info goes to debuginfo jars
				if(!"none".equals(Constants.androidStrip(getProject())))
					AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_ANDROID_DEBUGINFO, "true");
				AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_FORCE_DEBUG_INFO, "false");
				break;
			case IOS:
				AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_FORCE_DEBUG_INFO, "false");
				break;
			default:
				AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_FORCE_DEBUG_INFO, "true");
				break;
			}
		}

		// Moved until after auto-detect of configuration is complete
		s = null;
		if (Constants.CONFIG_RELEASE.equals(getConfiguration()))
			s = ""; // empty
		else if (Constants.CONFIG_DEBUG.equals(getConfiguration()))
			s = "-debug";
		else if (Constants.CONFIG_TEST.equals(getConfiguration()))
			s = "-test";
		else
			s = ""; // empty (debug_and_release)
		if (s != null)
			AntUtil.setProperty(propertyHelper, Constants.CONFIGURATION_DASH, s);
		s = null;
		if (Constants.CONFIG_RELEASE.equals(getConfiguration()))
			s = ""; // empty
		else if (Constants.CONFIG_DEBUG.equals(getConfiguration()))
			s = ".debug";
		else if (Constants.CONFIG_TEST.equals(getConfiguration()))
			s = ".test";
		else
			s = ""; // empty (debug_and_release)
		if (s != null)
			AntUtil.setProperty(propertyHelper, Constants.CONFIGURATION_OSGI, s);

		{
			sourceValue = null;
			String value = AntUtil.getPropertyAsString(propertyHelper, Constants.QTJAMBI_DEBUG_TOOLS);
			if (value == null) {
				// not for the debug build of native.debug: its build directory (cmake-debug) is the same as with
				// debug_and_release (run.debug, run.all), a different QTJAMBI_DEBUG_TOOLS would rebuild it every time
				if ((isConfigurationDebug() && !debugOnlyBuild) || isConfigurationTest())
					value = Boolean.TRUE.toString();
				else
					value = Boolean.FALSE.toString();
				sourceValue = " (auto-configured based on ${" + Constants.CONFIGURATION + "})";
			}
			mySetProperty(-1, Constants.QTJAMBI_DEBUG_TOOLS, sourceValue, value, true);
		}

		{
			sourceValue = null;
			String qmakeTargetDefault = AntUtil.getPropertyAsString(propertyHelper, Constants.QMAKE_TARGET_DEFAULT);
			if (qmakeTargetDefault == null) {
				// We only need to override the default when the Qt SDK is debug_and_release but
				// we are only building the project for one kind.
//              if(Constants.CONFIG_RELEASE.equals(configuration))
//                  qmakeTargetDefault = configuration;
//              else if(Constants.CONFIG_DEBUG.equals(configuration))
//                  qmakeTargetDefault = configuration;
				if (Constants.CONFIG_DEBUG_AND_RELEASE.equals(getConfiguration()))
					qmakeTargetDefault = "all";
				else
					qmakeTargetDefault = ""; // must be set to empty string (avoid ant subst ${qmake.target.default})
			}
			mySetProperty(-1, Constants.QMAKE_TARGET_DEFAULT, sourceValue, qmakeTargetDefault, true); // report value
		}

		// build system of the native libraries and of the generator (host tools)
		mySetProperty(-1, CMakeTask.NATIVE_BUILDSYSTEM, null, CMakeTask.resolveBuildSystem(getProject(), false), true);
		mySetProperty(-1, CMakeTask.GENERATOR_BUILDSYSTEM, null, CMakeTask.resolveBuildSystem(getProject(), true), true);

		mySetProperty(-1, Constants.QTJAMBI_SONAME_VERSION_MAJOR, " (taken from qt version)", "" + qtMajorVersion,
				true);
		mySetProperty(-1, Constants.QTJAMBI_SONAME_VERSION_MINOR, " (taken from qt version)", "" + qtMinorVersion,
				true);

		String cachekeyVersion = AntUtil.getPropertyAsString(propertyHelper, Constants.CACHEKEY);
		String cachekeyVersionSource = " (already set)";
		if (cachekeyVersion == null || cachekeyVersion.isEmpty()) { // auto-configure
			cachekeyVersionSource = " (set by init)";
			cachekeyVersion = propertyHelper.replaceProperties(null,
					"${qtjambi.compiler}${qtjambi.configuration.dash}-${DSTAMP}-${TSTAMP}", null);
		}
		mySetProperty(-1, Constants.CACHEKEY, cachekeyVersionSource, cachekeyVersion, true);

		String qtjambiQtLibdir = AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR);
		if (qtjambiQtLibdir != null && !qtjambiQtLibdir.isEmpty()) {
			sourceValue = null;
			s = null;
//            s = AntUtil.getPropertyAsString(propertyHelper, Constants.QTJAMBI_MACOSX_QTMENUNIB_DIR);
			if (osInfo.os() == OSInfo.OperationSystem.MacOS) {
				s = doesQtLibExistDir(qtjambiQtLibdir, "Resources/qt_menu.nib");
				if (s == null)
					s = doesQtLibExistDir(qtjambiQtLibdir, "qt_menu.nib");
				if (s == null)
					s = doesQtLibExistDir(qtjambiQtLibdir, "../src/gui/mac/qt_menu.nib");
				if (s == null)
					s = doesQtLibExistDir(qtjambiQtLibdir, "../qtbase/src/plugins/platforms/cocoa/qt_menu.nib");
				// FIXME: auto-detect, directory from source, directory from QtSDK on MacOSX,
				// directory from framework on MacOSX

				if (s != null)
					sourceValue = " (auto-detected)";
			}
			if (s == null) {
				if (osInfo.os() == OSInfo.OperationSystem.MacOS)
					sourceValue = " (WARNING you should resolve this for targetting MacOSX)";
				else
					sourceValue = " (expected for non-MacOSX platform)";
				s = "";
			}
			mySetProperty(-1, Constants.QTJAMBI_MACOSX_QTMENUNIB_DIR, sourceValue, s, true);
		}
		String qtmenudir = AntUtil.getPropertyAsString(propertyHelper, Constants.QTJAMBI_MACOSX_QTMENUNIB_DIR);
		if (qtmenudir == null || qtmenudir.isEmpty())
			AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_MACOSX_QTMENUNIB_DIR, "", false);

		// The 'qreal' Qt C++ type is 'float' on ARM platforms and 'double' on all
		// others
		String qrealtype = "double";
		String qrealSource = " (the default)";
		if ("arm".equals(javaOsArch)) {
			qrealtype = "float";
			qrealSource = " (${" + Constants.OSCPU + "} is \"arm\")";
		}
		mySetProperty(-1, Constants.QTJAMBI_QREALTYPE, qrealSource, qrealtype, true);

		if(testConf==null){
			if (detectQtDsoExistAndSetProperty(osInfo, "qtjambi.core", "QtCore", libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null)) {
				Set<String> availableModules = new TreeSet<>();
				for (String module : moduleInfos.keySet()) {
					switch(module) {
					case "core": break;
					default:
						if (detectQtDsoExistAndSetProperty(osInfo, "qtjambi." + module, moduleInfos.get(module).libraryName, libInfix,
								qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, module))
							availableModules.add(module);
						break;
					}
				}
				if((qtMajorVersion==6 && qtMinorVersion>=6) || qtMajorVersion>=7) {
					if (Boolean.parseBoolean(AntUtil.getPropertyAsString(propertyHelper, "qtjambi.datavisualization.any.true"))
							|| Boolean.parseBoolean(AntUtil.getPropertyAsString(propertyHelper, "qtjambi.charts.any.true"))) {
						mySetProperty(-1, "generate.legacy.modules", "", "true", true);
					}
				}
			}else {
				String filename;
				if (useQtFramework) {
					filename = CreateNativeDeploymentTask.formatQtNameAsFramework("QtCore", null, false, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion);
				} else {
					filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", null, false, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, false);
				}
				throw new BuildException("Unable to detect "+filename+" library.");
			}
			// Other build information sanity testing and warning
	
			String generatorIncludepaths = AntUtil.getPropertyAsString(propertyHelper, Constants.GENERATOR_INCLUDEPATHS);
			if (generatorIncludepaths != null) {
				// Validate the settings
				sourceValue = null;
				mySetProperty(-1, Constants.GENERATOR_INCLUDEPATHS, sourceValue, generatorIncludepaths, true);
	
				prettifyPathSeparator(generatorIncludepaths, true);
			}
			// On Windows it is usual to configure the compile include directory via envvar
			String INCLUDE = System.getenv("INCLUDE");
			if (INCLUDE != null) {
				AntUtil.log(this, "INCLUDE is set: " + INCLUDE, Project.MSG_INFO);
				prettifyPathSeparator(INCLUDE, false);
			}
			switch(osInfo.os()) {
				case Windows: { // Check we have Qt6Core.dll in one of the paths in PATH
					String PATH = System.getenv("PATH");
					AntUtil.log(this, "PATH is set: " + ((PATH == null) ? "<notset>" : PATH), Project.MSG_INFO);
					if (PATH != null) {
						String[] sA = PATH.split(File.pathSeparator); // should regex escape it
						String filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, isConfigurationDebug(), qtMajorVersion,
								qtMinorVersion, qtPatchlevelVersion);
						int found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							if (testDir.isDirectory() == false)
								AntUtil.log(this, " WARNING: PATH directory does not exit: " + element, Project.MSG_INFO);
							File testFile = new File(element, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"   FOUND: PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
		
						// FIXME: Refactor this duplicate code later (we look for !debug here but don't
						// WARNING is we dont find it)
						filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, !isConfigurationDebug(), qtMajorVersion,
								qtMinorVersion, qtPatchlevelVersion);
						found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							// we already warned about non-existing directory here
							File testFile = new File(testDir, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"  XFOUND: PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
					}
				}
				break;
				case MacOS: { // Check we have libQtCore.4.dylib in one of the paths in
														// DYLD_LIBRARY_PATH
					String DYLD_LIBRARY_PATH = System.getenv("DYLD_LIBRARY_PATH");
					AntUtil.log(this,
							"DYLD_LIBRARY_PATH is set: " + ((DYLD_LIBRARY_PATH == null) ? "<notset>" : DYLD_LIBRARY_PATH),
							Project.MSG_INFO);
					if (DYLD_LIBRARY_PATH != null) {
						String[] sA = DYLD_LIBRARY_PATH.split(File.pathSeparator); // should regex escape it
						String filename;
						if (useQtFramework) {
							filename = CreateNativeDeploymentTask.formatQtNameAsFramework("QtCore", libInfix, isConfigurationDebug(),
									qtMajorVersion, qtMinorVersion, qtPatchlevelVersion);
						} else {
							filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, isConfigurationDebug(), qtMajorVersion,
									qtMinorVersion, qtPatchlevelVersion);
						}
						int found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							File testFile = new File(element, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"   FOUND: DYLD_LIBRARY_PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
		
						// FIXME: Refactor this duplicate code later (we look for !debug here but don't
						// WARNING is we dont find it)
						if (useQtFramework) {
							filename = CreateNativeDeploymentTask.formatQtNameAsFramework("QtCore", libInfix, !isConfigurationDebug(),
									qtMajorVersion, qtMinorVersion, qtPatchlevelVersion);
						} else {
							filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, !isConfigurationDebug(), qtMajorVersion,
									qtMinorVersion, qtPatchlevelVersion);
						}
						found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							// we already warned about non-existing directory here
							File testFile = new File(testDir, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"  XFOUND: DYLD_LIBRARY_PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
					}
				}
				break;
			default:
				if(osInfo.os().isUnixLike()) {
					String LD_LIBRARY_PATH = System.getenv("LD_LIBRARY_PATH");
					AntUtil.log(this,
							"LD_LIBRARY_PATH is set: " + ((LD_LIBRARY_PATH == null) ? "<notset>" : LD_LIBRARY_PATH),
							Project.MSG_INFO);
					if (LD_LIBRARY_PATH != null) {
						String[] sA = LD_LIBRARY_PATH.split(File.pathSeparator); // should regex escape it
						String filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, isConfigurationDebug(), qtMajorVersion,
								qtMinorVersion, qtPatchlevelVersion);
						int found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							if (testDir.isDirectory() == false)
								AntUtil.log(this, " WARNING: LD_LIBRARY_PATH directory does not exit: " + element,
										Project.MSG_INFO);
							File testFile = new File(element, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"   FOUND: LD_LIBRARY_PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
		
						// FIXME: Refactor this duplicate code later (we look for !debug here but don't
						// WARNING is we dont find it)
						filename = CreateNativeDeploymentTask.formatQtName(osInfo, "QtCore", libInfix, !isConfigurationDebug(), qtMajorVersion,
								qtMinorVersion, qtPatchlevelVersion);
						found = 0;
						for (String element : sA) {
							File testDir = new File(element);
							// we already warned about non-existing directory here
							File testFile = new File(testDir, filename);
							if (testFile.isFile()) {
								AntUtil.log(this,
										"  XFOUND: LD_LIBRARY_PATH directory contains QtCore: " + testFile.getAbsolutePath(),
										Project.MSG_INFO);
								found++;
							}
						}
					} else { // Maybe we should check to see if (QTDIR != null) before warning
					}
				}
				break;
			}
	
			// Setup some properties to be silently set to an empty string for safe ANT
			// substitution
			{
				final String[] emptyStringIfNotSetA = { Constants.QTJAMBI_CONFIG_JUMPTABLE,
						Constants.QTJAMBI_GENERATOR_JUMPTABLE };
				for (String emptyStringIfNotSet : emptyStringIfNotSetA) {
					String value = AntUtil.getPropertyAsString(propertyHelper, emptyStringIfNotSet);
					if (value == null)
						value = ""; // set this empty-string default here
					mySetProperty(0, emptyStringIfNotSet, " (default)", value, true); // silent
				}
			}
	
			// Sanity checking, the goal here is to abort the build process early
			// on so the developer doesn't waste their time getting an error
			// message later in the build process.
			if (generatorIncludepaths == null) // ${generator.includepaths}
				throw new BuildException("ERROR: " + Constants.GENERATOR_INCLUDEPATHS
						+ " property is not configured, please ensure you read and edit build.properties");
		}
		mySetProperty(-1, "TODAY", null, new SimpleDateFormat("yyyy-MM-dd").format(new Date()), false);
		
		File buildDir = new File(new File(qtjambiFullVersion), "build");
		File generateDir = new File(new File(qtjambiFullVersion), "generate");
		File deploymentdir = new File(new File(qtjambiFullVersion), "distribute");
		File testDir = new File(new File(qtjambiFullVersion), "test");
		File platformBuildDir = new File(buildDir, osname);
		File commonBuildDir = new File(buildDir, "common");
		mySetProperty(-1, "outputDir", null, buildDir.getAbsolutePath(), true);//TODO replace
		mySetProperty(-1, "buildDir", null, buildDir.getAbsolutePath(), true);
		mySetProperty(-1, "platformBuildDir", null, platformBuildDir.getAbsolutePath(), true);
		mySetProperty(-1, "commonBuildDir", null, commonBuildDir.getAbsolutePath(), true);
		mySetProperty(-1, "plugins.builddir", null, new File(platformBuildDir, "plugins").getAbsolutePath(), true);
		mySetProperty(-1, "plugins.commondir", null, new File(commonBuildDir, "plugins").getAbsolutePath(), true);
		mySetProperty(-1, "qml.commondir", null, new File(commonBuildDir, "qml").getAbsolutePath(), true);
		mySetProperty(-1, "deploymentdir", null, deploymentdir.getAbsolutePath(), true);
		mySetProperty(-1, "testdir", null, testDir.getAbsolutePath(), true);
		if(testConf!=null) {
			// a test run of a configuration (qtjambi.test.conf, e.g. from the jars on a test host without Qt) does not
			// detect Qt's libraries: the available modules (qtjambi.<module>.any.true, selecting the test classes in
			// src/java/autotests/build.xml) are those with a native jar of the configuration in distribute/native
			File nativeDir = new File(deploymentdir, "native");
			String jarVersion = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.jar.version");
			List<String> deployedModules = new ArrayList<>();
			for(String module : moduleInfos().keySet()) {
				String propName = "qtjambi." + module;
				if(Boolean.parseBoolean(AntUtil.getPropertyAsString(propertyHelper, propName + ".any.true")))
					continue;
				File jar = new File(nativeDir, "qtjambi-" + module + "-native-" + osname + "-" + jarVersion + ".jar");
				File debugJar = new File(nativeDir, "qtjambi-" + module + "-native-" + osname + "-debug-" + jarVersion + ".jar");
				if(jar.isFile())
					AntUtil.setProperty(propertyHelper, propName + ".true", "true");
				if(debugJar.isFile())
					AntUtil.setProperty(propertyHelper, propName + ".debug.true", "true");
				if(jar.isFile() || debugJar.isFile()) {
					AntUtil.setProperty(propertyHelper, propName + ".any.true", "true");
					deployedModules.add(module);
				}
			}
			if(!deployedModules.isEmpty())
				AntUtil.log(this, "Modules with native jars in " + nativeDir + ": " + String.join(", ", deployedModules), Project.MSG_VERBOSE);
		}
		mySetProperty(-1, "java.outdir", null, new File(commonBuildDir, "java").getAbsolutePath(), true);
		mySetProperty(-1, "java.outsrcdir", null, new File(commonBuildDir, "java-src").getAbsolutePath(), true);
		mySetProperty(-1, "qtjambi.javadocsDir", null, new File(commonBuildDir, "javadocs").getAbsolutePath(), true);
		mySetProperty(-1, "qtjambi.builddir", null, new File(platformBuildDir, "qtjambi").getAbsolutePath(), true);
		mySetProperty(-1, "qtjambi.test.builddir", null, new File(platformBuildDir, "tests").getAbsolutePath(), true);
		// the generator runs on this machine: always built with the native kit in build/<native configuration>/generator,
		// shared by all configurations (cross builds such as Android included)
		String toolsOsname = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_OSNAME);
		if(toolsOsname!=null && !toolsOsname.isEmpty()) {
			mySetProperty(-1, "generator.builddir", null, new File(new File(buildDir, toolsOsname), "generator").getAbsolutePath(), true);
		}else if(Objects.equals(osInfo.os(), osInfo.crossOS()) && Objects.equals(osInfo.arch(), osInfo.crossArch())) {
			mySetProperty(-1, "generator.builddir", null, new File(platformBuildDir, "generator").getAbsolutePath(), true);
		}else {
			mySetProperty(-1, "generator.builddir", null, new File(platformBuildDir, "qtjambi").getAbsolutePath(), true);
		}
		
		if(testConf==null){
			File generatorOutputdir = new File(generateDir, "qtjambi");
			mySetProperty(-1, "qtjambi.generator.outputdir", null, generatorOutputdir.getAbsolutePath(), true);
			configureGenerator(osInfo, generatorOutputdir);
			generatorOutputdir = new File(generateDir, "tests");
			mySetProperty(-1, "test.generator.outputdir", null, generatorOutputdir.getAbsolutePath(), true);
		}
		
		mySetProperty(-1, Constants.GENERATOR_PREPROC_DEFINES, null, listJoinToString(generatorPreProcDefinesList, ","), true);
		mySetProperty(-1, Constants.GENERATOR_STATICLIBS, null, listJoinToString(generatorStaticLibsList, ","), true);
		mySetProperty(-1, "skipped.qtjambi.modules", null, listJoinToString(skippedModules, ","), true);
		
		int threads = 1;
		{
			String qtjambiJunitThreads = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.junit.threads");
			try {
				threads = Integer.parseInt(qtjambiJunitThreads);
			} catch (Throwable e) {
				if (!"false".equalsIgnoreCase(AntUtil.getPropertyAsString(propertyHelper, "parallel"))) {
					AntUtil.setProperty(propertyHelper, "qtjambi.junit.threads",
							"" + (threads = Runtime.getRuntime().availableProcessors()));
				} else {
					AntUtil.setProperty(propertyHelper, "qtjambi.junit.threads", "1");
				}
			}
		}
		{
			String qtjambiJunitThreads = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.junit.timeout");
			try {
				Integer.parseInt(qtjambiJunitThreads);
			} catch (Throwable e) {
				AntUtil.setProperty(propertyHelper, "qtjambi.junit.timeout", "" + (360000 + 60000 * threads));
			}
		}
	}

	public static String listToString(Collection<?> list) {
		StringBuffer sb = new StringBuffer();
		sb.append("[");
		boolean first = true;
		for (Object o : list) {
			if (first)
				first = false;
			else
				sb.append(", ");
			sb.append("\"");
			sb.append(o.toString());
			sb.append("\"");
		}
		sb.append("]");
		return sb.toString();
	}

	public static String listJoinToString(Collection<?> list, CharSequence delim) {
		StringBuffer sb = new StringBuffer();
		boolean first = true;
		for (Object o : list) {
			if (first)
				first = false;
			else
				sb.append(delim);
			sb.append(o.toString());
		}
		return sb.toString();
	}

	private String detectConfiguration(OSInfo osInfo, String wantedConfiguration) {
//		System.out.println("InitializeBuildTask.detectConfiguration("+wantedConfiguration+")");
		String dsoName = "QtCore";
		boolean isStatic = false;
		String dsoPath = doesQtLibExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.FALSE, false);
		if (dsoPath == null)
			dsoPath = doesQtBinExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.FALSE, false);
		if (dsoPath == null) {
			dsoPath = doesQtStaticLibExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.FALSE, false);
			isStatic = dsoPath != null;
		}
		String dsoDebugPath = doesQtLibExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.TRUE, false);
		if (dsoDebugPath == null)
			dsoDebugPath = doesQtBinExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.TRUE, false);
		if (dsoDebugPath == null) {
			dsoDebugPath = doesQtStaticLibExist(osInfo, dsoName, libInfix, qtMajorVersion, qtMinorVersion, qtPatchlevelVersion, null, Boolean.TRUE, false);
			isStatic = dsoDebugPath != null;
		}
		AntUtil.log(this, "dsoPath="+dsoPath, Project.MSG_INFO);
		AntUtil.log(this, "dsoDebugPath="+dsoDebugPath, Project.MSG_INFO);
		String thisConfiguration = null;
		String sourceValue = null;
		if (wantedConfiguration != null) {
			// if we parsed *.prl we error on invalid configurations against it
			if (Constants.CONFIG_DEBUG_AND_RELEASE.equals(wantedConfiguration)) {
				thisConfiguration = wantedConfiguration;
			} else if (Constants.CONFIG_RELEASE.equals(wantedConfiguration)) {
				thisConfiguration = wantedConfiguration;
			} else if (Constants.CONFIG_DEBUG.equals(wantedConfiguration)) {
				thisConfiguration = wantedConfiguration;
			} else if (Constants.CONFIG_TEST.equals(wantedConfiguration)) {
				thisConfiguration = wantedConfiguration;
			} else {
				throw new BuildException(Constants.CONFIGURATION + " could not be set to " + wantedConfiguration
						+ " try one of " + Constants.CONFIG_RELEASE + ", " + Constants.CONFIG_DEBUG + ", "
						+ Constants.CONFIG_DEBUG_AND_RELEASE + ", " + Constants.CONFIG_TEST);
			}
			sourceValue = "default";
		}else if(isStatic) {
			thisConfiguration = Constants.CONFIG_DEBUG_AND_RELEASE;
			sourceValue = "detected";
		}else if(dsoPath!=null && dsoDebugPath!=null){
			switch (osInfo.crossOS()) {
			case Windows:
				// debug QtJambi only on request (native.debug, run.debug, run.all): it is needed for a debug Qt only,
				// which MSVC cannot mix with a release QtJambi (debug runtime), and it is neither bundled nor published.
				// Release builds always have debug info (PDB).
				thisConfiguration = Constants.CONFIG_RELEASE;
				sourceValue = "detected";
				String compiler = (String)PropertyHelper.getProperty(getProject(), Constants.COMPILER);
				String debugBuild = AntUtil.getPropertyAsString(propertyHelper, Constants.QTJAMBI_DEBUG_BUILD);
				if(compiler==null || compiler.startsWith("msvc")) {
					if(Constants.QTJAMBI_DEBUG_BUILD_ONLY.equals(debugBuild)) {
						// native.debug: the debug build alone, the release build stays as it is
						thisConfiguration = Constants.CONFIG_DEBUG;
						debugOnlyBuild = true;
						sourceValue = "detected, " + Constants.QTJAMBI_DEBUG_BUILD + "=" + debugBuild;
					}else if(Boolean.parseBoolean(debugBuild)) {
						thisConfiguration = Constants.CONFIG_DEBUG_AND_RELEASE;
						sourceValue = "detected, " + Constants.QTJAMBI_DEBUG_BUILD;
					}
				}
				break;
			default:
				thisConfiguration = Constants.CONFIG_RELEASE;
				sourceValue = "detected";
				break;
			}
		}else if(dsoPath!=null) {
			thisConfiguration = Constants.CONFIG_RELEASE;
			sourceValue = "detected";
		}else if(dsoDebugPath!=null) {
			thisConfiguration = Constants.CONFIG_DEBUG;
			sourceValue = "detected";			
		} else {
			thisConfiguration = Constants.CONFIG_DEBUG_AND_RELEASE; // this is the configuration of last resort
			sourceValue = "default";
		}
		setConfiguration(thisConfiguration);
		{
        	String debugBundles = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.debug.bundles");
        	if(debugBundles==null || debugBundles.isEmpty()) {
        		AntUtil.setProperty(propertyHelper, "qtjambi.debug.bundles", "false");
        	}else {
        		AntUtil.setProperty(propertyHelper, "qtjambi.debug.bundles", ""+Boolean.parseBoolean(debugBundles));
        	}
        }
		mySetProperty(-1, Constants.CONFIGURATION, " (" + sourceValue + ")", thisConfiguration, true);
		return thisConfiguration;
	}

	/** The configuration is debug because of native.debug (Constants.QTJAMBI_DEBUG_BUILD_ONLY), not by request. */
	private boolean debugOnlyBuild;

	/**
	 * Qt headers the generator parses: like the generator itself (build/&lt;native configuration&gt;/generator) those of
	 * the native kit (&lt;tools kit&gt;/include, e.g. msvc2022_64) for cross configurations such as Android, otherwise
	 * the include directory of the configuration.
	 */
	private String generatorQtIncludedir() {
		String toolsOsname = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_OSNAME);
		String toolsBindir = AntUtil.getPropertyAsString(propertyHelper, Constants.TOOLS_BINDIR);
		if(toolsOsname!=null && !toolsOsname.isEmpty() && toolsBindir!=null && !toolsBindir.isEmpty()) {
			File include = new File(new File(toolsBindir).getParentFile(), "include");
			if(include.isDirectory())
				return include.getAbsolutePath();
		}
		return AntUtil.getPropertyAsString(propertyHelper, Constants.INCLUDEDIR);
	}

	private void prettifyPathSeparator(String generatorIncludepaths, boolean allowRecurse) {
		StringTokenizer tokenizer = new StringTokenizer(generatorIncludepaths, File.pathSeparator);
		while (tokenizer.hasMoreTokens()) {
			String path = tokenizer.nextToken();
			path = propertyHelper.replaceProperties(null, path, null); // one round of substitution
			if (allowRecurse && path.indexOf(File.pathSeparatorChar) >= 0) {
				prettifyPathSeparator(path, false); // this is due to ${env.INCLUDE}
				continue;
			}
			File dir = new File(path);
			String msg = dir.getAbsolutePath();
			if (dir.isDirectory()) {
				AntUtil.log(this, "   FOUND: " + msg, Project.MSG_INFO);
			} else {
				AntUtil.log(this, " MISSING: " + msg, Project.MSG_WARN);
			}
		}
	}

	private File resolveDirectoryViaQTDIR(OSInfo osInfo, String qtdir, String attrName) {
		File tryPath = null;

		if (attrName.equals(Constants.BINDIR)) {
			tryPath = new File(qtdir, "bin"); // $QTDIR/bin
		} else if (attrName.equals(Constants.LIBDIR)) {
			tryPath = new File(qtdir, "lib"); // $QTDIR/lib
		} else if (attrName.equals(Constants.TOOLS_BINDIR)) {
			tryPath = new File(qtdir, "bin"); // $QTDIR/bin
		} else if (attrName.equals(Constants.TOOLS_LIBDIR)) {
			tryPath = new File(qtdir, "lib"); // $QTDIR/lib
		} else if (attrName.equals(Constants.LIBEXECDIR)) {
			tryPath = new File(qtdir, "libexec"); // $QTDIR/libexec
		} else if (attrName.equals(Constants.INCLUDEDIR)) {
			tryPath = new File(qtdir, "include"); // $QTDIR/include
		} else if (attrName.equals(Constants.PLUGINSDIR)) {
			tryPath = new File(qtdir, "plugins"); // $QTDIR/plugins
		} else if (attrName.equals(Constants.QMLMODULESDIR)) {
			tryPath = new File(qtdir, "qml"); // $QTDIR/qml
		} else if (attrName.equals(Constants.IMPORTSDIR)) {
			tryPath = new File(qtdir, "imports"); // $QTDIR/imports
		} else if (attrName.equals(Constants.TRANSLATIONSDIR)) {
			tryPath = new File(qtdir, "translations"); // $QTDIR/translations
		} else if (attrName.equals(Constants.RESOURCESDIR)) {
			tryPath = new File(qtdir, "resources"); // $QTDIR/resources
		} else if (attrName.equals(Constants.QMAKE)) {
			String qmakeExecName = QMakeTask.executableName(osInfo);
			tryPath = new File(qtdir, "bin" + File.separator + qmakeExecName); // $QTDIR/bin
			if(!tryPath.isFile() && qmakeExecName.endsWith(".exe")) {
				tryPath = new File(qtdir, "bin" + File.separator + qmakeExecName.replace(".exe", ".bat"));
			}
		}

		if (tryPath.isDirectory())
			return tryPath;
		return null;
	}

	private boolean parseQtVersion(String versionString) {
		if (versionString == null || versionString.isEmpty())
			return false;

		// Remove leading, remove trailing whitespace
		versionString = Util.stripLeadingAndTrailingWhitespace(versionString);

		{
			// Check for valid character set "[0-9\.]+"
			final int len = versionString.length();
			for (int i = 0; i < len; i++) {
				char c = versionString.charAt(i);
				if ((c >= '0' && c <= '9') || c == '.')
					continue;
				return false;
			}
		}

		// Check for non-empty
		final int len = versionString.length();
		if (len == 0)
			return false;

		// Check for [0-9\.] and no double dots, no leading/trailing dots.
		if (versionString.charAt(0) == '.' || versionString.charAt(len - 1) == '.')
			return false;

		if (versionString.indexOf("..") >= 0)
			return false;

		// Split
		String[] versionParts = versionString.split("\\.");

		String tmpQtVersion = null;
		Integer tmpQtMajorVersion = null;
		Integer tmpQtMinorVersion = null;
		Integer tmpQtPatchlevelVersion = null;

		try {
			tmpQtVersion = versionString;
			if (versionParts.length < 1)
				return false;
			tmpQtMajorVersion = Integer.valueOf(versionParts[0]);
			if (versionParts.length < 2)
				return false;
			tmpQtMinorVersion = Integer.valueOf(versionParts[1]);
			if (versionParts.length < 3)
				tmpQtPatchlevelVersion = 0;
			else
				tmpQtPatchlevelVersion = Integer.valueOf(versionParts[2]);
		} catch (NumberFormatException e) {
			return false;
		}

		// Ok we happy
		qtVersion = tmpQtVersion;
		qtMajorVersion = tmpQtMajorVersion.intValue();
		qtMinorVersion = tmpQtMinorVersion.intValue();
		qtPatchlevelVersion = tmpQtPatchlevelVersion.intValue();
		return true;
	}

	/**
	 * Qt version of the deployed Qt library jars of a configuration (&lt;version&gt;/distribute/native/
	 * qt-lib-core-native-&lt;conf&gt;-&lt;Qt version&gt;.jar) that matches major.minor, or null.
	 */
	private String deployedQtVersion(String qtjambiVersion, String conf, String qtVersionShort) {
		File nativeDir = new File(getProject().getBaseDir(), qtjambiVersion + File.separator + "distribute" + File.separator + "native");
		String prefix = "qt-lib-core-native-" + conf + "-";
		File[] jars = nativeDir.listFiles((dir, name) -> name.startsWith(prefix) && name.endsWith(".jar"));
		if(jars==null)
			return null;
		// the highest patch version: jars of an earlier Qt patch release may still lie there (e.g. 6.12.0 next to 6.12.1)
		String result = null;
		int resultPatch = -1;
		for(File jar : jars) {
			String version = jar.getName().substring(prefix.length(), jar.getName().length() - ".jar".length());
			// not the debug variant (qt-lib-core-native-<conf>-debug-<version>.jar)
			if(version.startsWith(qtVersionShort + ".") && version.matches("\\d+\\.\\d+\\.\\d+")) {
				int patch = Integer.parseInt(version.substring(version.lastIndexOf('.') + 1));
				if(patch > resultPatch) {
					result = version;
					resultPatch = patch;
				}
			}
		}
		return result;
	}

	private boolean decideQtVersion(Map<String,String> qmakeQuery) {
		boolean versionFound = false;

		String tmpQtVersion = null;

		if (!versionFound) {
			tmpQtVersion = AntUtil.getPropertyAsString(propertyHelper, Constants.QT_VERSION);
			if (parseQtVersion(tmpQtVersion)) {
				versionFound = true;
				qtVersionSource = " (${" + Constants.QT_VERSION + "})";
			}
		}

		if (!versionFound) {
			tmpQtVersion = qmakeQuery.get("QT_VERSION");
			if (tmpQtVersion != null) {
				if (parseQtVersion(tmpQtVersion)) {
					versionFound = true;
					qtVersionSource = " (qmake -query QT_VERSION)";
				}
			}
		}

		// This is last method as it is the target we are trying to set and also
		// debatable if it should be here at all. Maybe the only use is with maybe
		// supporting really older Qt which does not allow: qmake -query
		if (!versionFound) {
			tmpQtVersion = AntUtil.getPropertyAsString(propertyHelper, Constants.VERSION);
			if (parseQtVersion(tmpQtVersion)) {
				versionFound = true;
				qtVersionSource = " (${" + Constants.VERSION + "})";
			}
		}

		return versionFound;
	}

	private boolean decideQMAKE_XSPEC(OSInfo osInfo, Map<String,String> qmakeQuery) {
		boolean specFound = false;

		String qmakeXspecSource = "";
		String qmakeSpec = null;
		String qmakeXSpec = null;

		if (!specFound) {
			qmakeXSpec = AntUtil.getPropertyAsString(propertyHelper, Constants.QT_SPEC);
			if (parseQtVersion(qmakeXSpec)) {
				specFound = true;
				qmakeXspecSource = " (${" + Constants.QT_SPEC + "})";
			}
		}

		if (!specFound) {
			qmakeSpec = qmakeQuery.get("QMAKE_SPEC");
			qmakeXSpec = qmakeQuery.get("QMAKE_XSPEC");
			if (qmakeXSpec != null) {
				specFound = true;
				mySetProperty(-1, Constants.QT_SPEC, qmakeXspecSource, qmakeXSpec, true);
				mySetProperty(-1, Constants.TOOLS_QMAKESPEC, qmakeXspecSource, qmakeSpec, true);
				if (!qmakeXSpec.equals(qmakeSpec)) {
					osInfo.setQMakeXSpec(qmakeXSpec);
				}
			}else {
				mySetProperty(-1, Constants.QT_SPEC, qmakeXspecSource, qmakeSpec, true);
				mySetProperty(-1, Constants.TOOLS_QMAKESPEC, qmakeXspecSource, qmakeSpec, true);
				specFound = qmakeSpec!=null;
			}
		}else {
			mySetProperty(-1, Constants.TOOLS_QMAKESPEC, qmakeXspecSource, qmakeSpec, true);
		}
		return specFound;
	}

	private void configureGenerator(OSInfo osInfo, File generatorOutputdir) {
		String qtsources = AntUtil.getPropertyAsString(propertyHelper, "qtsources");
		if(qtsources==null || qtsources.isEmpty()) {
			String qtdir = AntUtil.getPropertyAsString(propertyHelper, "qtjambi.qtdir");
			if (new File(new File(qtdir),
					".." + File.separator + "Src" + File.separator + "qtbase").isDirectory()
					&& new File(new File(qtdir),
							".." + File.separator + "Src" + File.separator + "qtbase")
									.listFiles().length > 0) {
				qtsources = new File(new File(qtdir), ".." + File.separator + "Src").getAbsolutePath();
				AntUtil.setProperty(propertyHelper, "qtsources", qtsources, false);
			}else {
				qtsources = null;
			}
		}
		String qtsourcesUrl = AntUtil.getPropertyAsString(propertyHelper, "qt.sources.url");
		if(qtsourcesUrl==null || qtsourcesUrl.isEmpty()) {
			qtsourcesUrl = "https://raw.githubusercontent.com/qt/%1$s/refs/heads/%2$s/%3$s/%4$s";
		}
		String generatorExtraIncludes = AntUtil.getPropertyAsString(propertyHelper, "generator.extra.includes");
		String version = AntUtil.getPropertyAsString(propertyHelper, Constants.QT_VERSION);
		File libPath = new File(AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR));
		File includePath = new File(AntUtil.getPropertyAsString(propertyHelper, Constants.INCLUDEDIR));
		Map<String, ModuleInfo> moduleInfos = moduleInfos();
		List<String> modules = new ArrayList<>();
		File headersdir = new File(generatorOutputdir, "missing-headers").getAbsoluteFile();
		for (String module : moduleInfos.keySet()) {
			ModuleInfo info = moduleInfos.get(module);
			if (Boolean.parseBoolean(AntUtil.getPropertyAsString(propertyHelper, "qtjambi." + module + ".any.true"))) {
				String qtjambiLibName = "QtJambi"+info.libraryName.substring(2);
				if (Boolean.parseBoolean(
						AntUtil.getPropertyAsString(propertyHelper, "qtjambi." + module + ".staticlib"))
						|| info.isPureStaticLib) {
					generatorStaticLibsList.add(info.libraryName);
				}
				if(info.preprocdef!=null) {
					if(!modules.contains(qtjambiLibName))
						modules.add(qtjambiLibName);
				}
				boolean optional = false;
				switch(info.requiredHeaders) {
				case PrivateOptional:
					optional = true;
				case Private:
					File privateHeaders = new File(includePath + "/" + info.libraryName + "/" + version + "/" + info.libraryName + "/private");
					if((!privateHeaders.exists() || !privateHeaders.isDirectory()) 
							&& osInfo.crossOS()==OSInfo.OperationSystem.MacOS && useQtFramework) {
						privateHeaders = new File(libPath, info.libraryName+".framework/Versions/A/Headers/" + version + "/" + info.libraryName + "/private");
					}
					if(!privateHeaders.exists() || !privateHeaders.isDirectory()){
						File publicHeaders = new File(includePath + "/" + info.libraryName);
						if((!publicHeaders.exists() || !publicHeaders.isDirectory()) 
								&& osInfo.crossOS()==OSInfo.OperationSystem.MacOS && useQtFramework) {
							publicHeaders = new File(libPath, info.libraryName+".framework/Versions/A/Headers");
						}
						if(publicHeaders.isDirectory()) {
							for(File content : publicHeaders.listFiles()) {
								if(content.isDirectory()) {
									File _privateHeaders = new File(content, info.libraryName + "/private");
									if(_privateHeaders.isDirectory()) {
										privateHeaders = _privateHeaders;
										break;
									}
								}
							}
						}
						if((!privateHeaders.exists() || !privateHeaders.isDirectory())
								&& osInfo.crossOS()==OSInfo.OperationSystem.MacOS && useQtFramework){
							publicHeaders = new File(libPath, info.libraryName+".framework/Versions/A/Headers");
							if(publicHeaders.isDirectory()) {
								for(File content : publicHeaders.listFiles()) {
									if(content.isDirectory()) {
										File _privateHeaders = new File(content, info.libraryName + "/private");
										if(_privateHeaders.isDirectory()) {
											privateHeaders = _privateHeaders;
											break;
										}
									}
								}
							}
						}
					}
					if(!privateHeaders.exists() || !privateHeaders.isDirectory()) {
						if(osInfo.crossOS().isUnixLike()) {
							File dir = new File(includePath, info.libraryName);
							if(dir.isDirectory()) {
								String versionX = String.format("%1$s.%2$s.", qtMajorVersion, qtMinorVersion);
								File _dir = null;
								for(File f : dir.listFiles()) {
									if(f.isDirectory() && f.getName().startsWith(versionX)) {
										_dir = f;
										break;
									}
								}
								if(_dir!=null) {
									dir = new File(_dir, info.libraryName);
									dir = new File(dir, "private");
									if(dir.exists() && dir.isDirectory()) {
										if(!modules.contains(qtjambiLibName))
											modules.add(qtjambiLibName);
										break;
									}
								}
							}
						}
						if(optional) {
							generatorPreProcDefinesList.add(info.preprocdef+"_PRIVATE");
						}else {
							switch(module) {
							case "core":
							case "gui":
							case "widgets":
								throw new BuildException("Private headers missing for module "+info.libraryName+". Expecting: "+privateHeaders.getAbsolutePath());
							default:
								break;
							}
							generatorPreProcDefinesList.add(info.preprocdef);
						}
						AntUtil.log(this, "qtjambi." + module + ": private headers missing. Expecting: "+privateHeaders.getAbsolutePath(), Project.MSG_WARN);
					}else {
						AntUtil.setProperty(propertyHelper, module + ".privateheaders.true", "true");
						if(info.preprocdef!=null) {
							if(!modules.contains(qtjambiLibName+"-private"))
								modules.add(qtjambiLibName+"-private");
						}
					}
					break;
				default:
					break;
				}
			} else if (info.preprocdef != null) {
				switch (module) {
				case "activex":
					if (skippedModules.contains(module) || qtsources==null || qtsources.isEmpty()
						|| !Boolean.parseBoolean(AntUtil.getPropertyAsString(propertyHelper, "qtjambi." + module + ".staticlib"))) {
						generatorPreProcDefinesList.add(info.preprocdef);
					} else {
						File srcDir = new File(new File(new File(new File(qtsources), "qtactiveqt"), "src"), "activeqt");
						File cmakeFile = new File(srcDir, "CMakeLists.txt");
						if(cmakeFile.isFile()) {
							try {
								String cmakeSpec = new String(Files.readAllBytes(cmakeFile.toPath()), "UTF-8");
								int idx = cmakeSpec.indexOf("qt_internal_add_module");
								if(idx>0) {
									idx = cmakeSpec.indexOf('(', idx);
									if(idx>0) {
										int idx2 = cmakeSpec.indexOf(')', idx);
										String qt_internal_add_module = cmakeSpec.substring(idx+1, idx2);
										if(qt_internal_add_module.contains("HEADER_MODULE") && qt_internal_add_module.contains("SOURCES")) {
											idx = qt_internal_add_module.indexOf("MODULE_INCLUDE_NAME ");
											if(idx>0) {
												idx = qt_internal_add_module.indexOf(' ', idx);
												idx2 = qt_internal_add_module.indexOf('\n', idx);
												String includeName = qt_internal_add_module.substring(idx+1, idx2).trim();
												idx = qt_internal_add_module.indexOf("SOURCES", idx2);
												if(idx>0) {
													File axcontainerHeaders = new File(headersdir, "QtAxContainer");
													if(!axcontainerHeaders.isDirectory()) {
														axcontainerHeaders.mkdirs();
													}
													File moduleHeaders = new File(headersdir, includeName);
													if(!moduleHeaders.isDirectory()) {
														moduleHeaders.mkdirs();
													}
													try(PrintStream out1 = new PrintStream(new File(moduleHeaders, qtMajorVersion>6 || qtMinorVersion>=5 ? "QtActiveQt" : "ActiveQt"));
															PrintStream out2 = new PrintStream(new File(axcontainerHeaders, "QtAxContainer"))){
														String[] sources = qt_internal_add_module.substring(idx+7).trim().split("[\\s]+");
														for(String srcentry : sources) {
															if(srcentry.endsWith(".h") && !srcentry.endsWith("_p.h")) {
																if(File.separatorChar!='/')
																	srcentry = srcentry.replace('/', File.separatorChar);
																File srcFile = new File(srcDir, srcentry);
																File target = new File(moduleHeaders, srcFile.getName());
																Files.copy(srcFile.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
																target = new File(axcontainerHeaders, srcFile.getName());
																Files.copy(srcFile.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
																out1.print("#include \"");
																out1.print(srcFile.getName());
																out1.println("\"");
																out2.print("#include \"");
																out2.print(srcFile.getName());
																out2.println("\"");
															}
														}
													}
												}
											}
										}
									}
								}
								String qtjambiLibName = "QtJambi"+info.libraryName.substring(2);
								if (Boolean.parseBoolean(
										AntUtil.getPropertyAsString(propertyHelper, "qtjambi." + module + ".staticlib"))
										|| info.isPureStaticLib) {
									generatorStaticLibsList.add(info.libraryName);
								}
								if(!modules.contains(qtjambiLibName))
									modules.add(qtjambiLibName);
							} catch (IOException e) {
								e.printStackTrace();
							}
						}else {
							generatorPreProcDefinesList.add(info.preprocdef);
						}
					}
					break;
				default:
					generatorPreProcDefinesList.add(info.preprocdef);
				}
			}
		}
		AntUtil.setProperty(propertyHelper, Constants.QTJAMBI_MODULES, String.join(",", modules), false);
		class MissingHeader{
			private MissingHeader(String module, boolean required, String base, String... sourcePath) {
				super();
				this.module = module;
				this.required = required;
				this.base = base;
				this.sourcePath = sourcePath;
			}
			final String module;
			final boolean required;
			final String base;
			final String[] sourcePath;
			boolean available;
			File resolve(String qtsources, String header) {
				File file = new File(qtsources);
				file = new File(file, base);
				for (String p : sourcePath) {
					file = new File(file, p);
				}
				return new File(file, header);
			}
			URL resolveURL(String urlBase, String version, String header) throws MalformedURLException {
				return URI.create(String.format(urlBase, base, version, String.join("/", sourcePath), header)).toURL();
			}
		}
		
		Map<String,MissingHeader> sourcePaths = new TreeMap<>();
		sourcePaths.put("qvulkaninstance", new MissingHeader("QtGui", false, "qtbase","src","gui","vulkan"));
		sourcePaths.put("qvulkanwindow", new MissingHeader("QtGui", false, "qtbase","src","gui","vulkan"));
		sourcePaths.put("qopenglfunctions_es2", new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
		for(int i=0; i<=5; ++i) {
			sourcePaths.put("qopenglfunctions_1_"+i, new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
			if(i==0 || i==1) {
				sourcePaths.put("qopenglfunctions_2_"+i, new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
				sourcePaths.put("qopenglfunctions_3_"+i, new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
			}
			if(i==2 || i==3) {
				sourcePaths.put("qopenglfunctions_3_"+i+"_core", new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
				sourcePaths.put("qopenglfunctions_3_"+i+"_compatibility", new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));					
			}
			sourcePaths.put("qopenglfunctions_4_"+i+"_core", new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
			sourcePaths.put("qopenglfunctions_4_"+i+"_compatibility", new MissingHeader("QtOpenGL", false, "qtbase","src","opengl"));
		}
		
		if((qtMajorVersion==6 && qtMinorVersion>=5) || qtMajorVersion>6) {
			sourcePaths.put("qpermissions", new MissingHeader("QtCore", true, "qtbase","src","corelib","kernel"));
			sourcePaths.put("qutimimeconverter", new MissingHeader("QtGui", false, "qtbase","src","gui","platform","darwin"));
			sourcePaths.put("qwindowsmimeconverter", new MissingHeader("QtGui", false, "qtbase","src","gui","platform","windows"));
			if(((qtMajorVersion==6 && qtMinorVersion>=12) || qtMajorVersion>6)) {
				sourcePaths.put("qcustomseriescanvasrenderer", new MissingHeader("QtGraphs", true, "qtgraphs","src","graphs2d","qsgrenderer"));
			}
			// QtOpcUa installs the GDS client and X509 headers only with feature gds (OpenSSL 3), and never on Apple platforms.
			sourcePaths.put("qopcuagdsclient", new MissingHeader("QtOpcUa", true, "qtopcua","src","opcua","client"));
			// The generator needs them anyway to generate the Java API; the native code is guarded by ppCondition.
			for(String header : new String[] {"qopcuakeypair",
					"qopcuax509certificatesigningrequest",
					"qopcuax509distinguishedname",
					"qopcuax509extension",
					"qopcuax509extensionbasicconstraints",
					"qopcuax509extensionextendedkeyusage",
					"qopcuax509extensionkeyusage",
					"qopcuax509extensionsubjectalternativename"}) {
				sourcePaths.put(header, new MissingHeader("QtOpcUa", true, "qtopcua","src","opcua","x509"));
			}
			
			boolean needsSources = false;
			for(Map.Entry<String,MissingHeader> entry : sourcePaths.entrySet()) {
				MissingHeader missingHeader = entry.getValue();
				File originalIncludeDir = new File(includePath, missingHeader.module);
				if((!originalIncludeDir.exists() || !originalIncludeDir.isDirectory()) 
						&& osInfo.crossOS()==OSInfo.OperationSystem.MacOS && useQtFramework) {
					originalIncludeDir = new File(libPath, missingHeader.module+".framework/Versions/A/Headers");
				}
				String fileName = entry.getKey()+".h";
				if(!(missingHeader.available = new File(originalIncludeDir, fileName).exists())) {
					File target = new File(new File(headersdir, missingHeader.module), fileName);
					if(!(missingHeader.available = target.exists())) {
						if(qtsources!=null) {
							File file = missingHeader.resolve(qtsources, fileName);
							if(file.exists()) {
								try {
									target.getParentFile().mkdirs();
									Files.copy(file.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
									missingHeader.available = true;
								} catch (IOException e) {
									e.printStackTrace();
								}
							}
						}else {
							try {
								URLConnection connection = null;
								// the release tag first (refs/tags/v<version>), then the branches <version>, <major>.<minor> and dev
								java.util.List<URL> candidates = new java.util.ArrayList<>();
								if(qtsourcesUrl.contains("/refs/heads/"))
									candidates.add(missingHeader.resolveURL(qtsourcesUrl.replace("/refs/heads/", "/refs/tags/v"), version, fileName));
								candidates.add(missingHeader.resolveURL(qtsourcesUrl, version, fileName));
								candidates.add(missingHeader.resolveURL(qtsourcesUrl, String.format("%1$s.%2$s", qtMajorVersion, qtMinorVersion), fileName));
								candidates.add(missingHeader.resolveURL(qtsourcesUrl, "dev", fileName));
								for(URL url : candidates) {
									URLConnection candidate = url.openConnection();
									JdkProvider.trust(candidate); // also the Windows certificate store (TLS-inspecting proxies)
									candidate.setDoInput(true);
									// a missing file is HTTP 404 with a short error text, not an empty answer
									boolean found = candidate instanceof java.net.HttpURLConnection
											? ((java.net.HttpURLConnection)candidate).getResponseCode()==200 && candidate.getContentLengthLong()!=0
											: candidate.getContentLengthLong()>0;
									if(found) {
										connection = candidate;
										break;
									}
									if(candidate instanceof java.net.HttpURLConnection)
										((java.net.HttpURLConnection)candidate).disconnect();
								}
								if(connection!=null) {
									target.getParentFile().mkdirs();
									// downloaded into <header>.part and renamed when complete: an interrupted download
									// leaves no half header that a later run would take as available
									File part = new File(target.getParentFile(), target.getName() + ".part");
									AntUtil.log(this, "Downloading "+connection.getURL()+"...", Project.MSG_INFO);
									// progress reports while it takes longer than sync.progress.interval (stalled connections)
									try(SyncProgress progress = new SyncProgress(getProject(), "download " + fileName, 1, connection.getContentLengthLong());
											InputStream in = progress.wrap(connection.getInputStream())){
										progress.file(fileName);
										Files.copy(in, part.toPath(), StandardCopyOption.REPLACE_EXISTING);
										Files.move(part.toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
									} finally {
										Files.deleteIfExists(part.toPath());
									}
									missingHeader.available = true;
								}
							} catch (IOException e) {
								e.printStackTrace();
								needsSources = true;
							}
						}
					}
				}
			}
			if(needsSources)
				AntUtil.log(this, "Unable to detect missing headers. Please specify Qt source code directory by setting property 'qtsources'.", Project.MSG_WARN);
		}
		for(Map.Entry<String,MissingHeader> entry : sourcePaths.entrySet()) {
			if(entry.getValue().required) {
				if(entry.getValue().available) {
					AntUtil.setProperty(propertyHelper, "qtjambi.header."+entry.getKey()+".true", "true");
				}else {
					generatorPreProcDefinesList.add("QTJAMBI_NO_HEADER_"+entry.getKey());
				}
			}else if("qvulkaninstance".equals(entry.getKey())){
				if(entry.getValue().available) {
					AntUtil.setProperty(propertyHelper, "qtjambi.gui.vulkan.true", "true");
				}else {
					generatorPreProcDefinesList.add("QTJAMBI_NO_VULKAN");
				}
			}
		}
		
		if(headersdir.isDirectory()) {
			if (generatorExtraIncludes == null)
				generatorExtraIncludes = "";
			if (!generatorExtraIncludes.isEmpty())
				generatorExtraIncludes += ";";
			generatorExtraIncludes += headersdir.getAbsolutePath();
		}
		if(generatorExtraIncludes!=null) {
			AntUtil.setProperty(propertyHelper, "generator.extra.includes", generatorExtraIncludes, false);
		}
	}

	private String doesQtLibExistDir(String librarydir, String name) {
		File dir = new File(librarydir, name);
		if (dir.exists() && dir.isDirectory())
			return dir.getAbsolutePath();
		return null;
	}

	private String doesQtDsoExist(OSInfo osInfo, String name, String infix, int majorVersion, int minorVersion, int patchVersion,
			String librarydir, Boolean debugValue, boolean prl, boolean staticLib, String propName) {
		if ((infix == null || infix.isEmpty()) && osInfo.crossOS()==OSInfo.OperationSystem.Android && osInfo.crossArch()==null && !androidAbis.isEmpty()) {
			infix = "_" + androidAbis.get(0);
		}
		String path = null;

		if (librarydir != null) {
			path = librarydir;
		} else if (propName != null) {
			String propValue = AntUtil.getPropertyAsString(propertyHelper, propName);
			if (propValue != null && !propValue.isEmpty())
				path = propValue;
		}

		boolean thisDebug = isConfigurationDebug();
		if (debugValue != null)
			thisDebug = debugValue.booleanValue();
		String filename;
		if (prl) {
			if (useQtFramework && name.startsWith("Qt")) {
				filename = CreateNativeDeploymentTask.formatQtPrlNameAsFramework(name, infix, thisDebug);
			} else {
				filename = CreateNativeDeploymentTask.formatQtPrlName(osInfo, name, infix, thisDebug, qtMajorVersion, qtMinorVersion,
						qtPatchlevelVersion);
			}
		} else if (useQtFramework && name.startsWith("Qt") && !staticLib) {
			filename = CreateNativeDeploymentTask.formatQtNameAsFramework(name, infix, thisDebug, majorVersion, minorVersion,
					patchVersion);
		} else {
			filename = CreateNativeDeploymentTask.formatQtName(osInfo, name, infix, thisDebug, majorVersion, minorVersion, patchVersion,
					staticLib);
		}
		if(path==null)
			return null;
		File testForFile = new File(new File(path), filename);
		AntUtil.log(this, "Checking " + testForFile + " " + testForFile.exists(), Project.MSG_VERBOSE);
		if (testForFile.exists()) {
			try {
				return testForFile.getCanonicalPath();
			} catch (IOException e) {
				return testForFile.getAbsolutePath();
			}
		}else if(osInfo.crossOS().isUnixLike() && !staticLib){
			filename = CreateNativeDeploymentTask.formatQtName(osInfo, name, infix, thisDebug, majorVersion, minorVersion, -1,
					staticLib);
			testForFile = new File(new File(path), filename);
			AntUtil.log(this, "Checking " + testForFile + " " + testForFile.exists(), Project.MSG_VERBOSE);
			if(testForFile.exists()) {
				if(Files.isSymbolicLink(testForFile.toPath())) {
					try {
						testForFile = testForFile.toPath().toRealPath().toFile();
					} catch (Exception e) {
					}
				}
				try {
					return testForFile.getCanonicalPath();
				} catch (IOException e) {
					return testForFile.getAbsolutePath();
				}
			}else {
				filename = CreateNativeDeploymentTask.formatQtName(osInfo, name, infix, thisDebug, majorVersion, -1, -1, staticLib);
				testForFile = new File(new File(path), filename);
				AntUtil.log(this, "Checking " + testForFile + " " + testForFile.exists(), Project.MSG_VERBOSE);
				if(testForFile.exists()) {
					if(Files.isSymbolicLink(testForFile.toPath())) {
						try {
							testForFile = testForFile.toPath().toRealPath().toFile();
						} catch (Exception e) {
						}
					}
					try {
						return testForFile.getCanonicalPath();
					} catch (IOException e) {
						return testForFile.getAbsolutePath();
					}
				}else {
					filename = CreateNativeDeploymentTask.formatQtName(osInfo, name, infix, thisDebug, -1, -1, -1, staticLib);
					testForFile = new File(new File(path), filename);
					AntUtil.log(this, "Checking " + testForFile + " " + testForFile.exists(), Project.MSG_VERBOSE);
					if(testForFile.exists()) {
						if(Files.isSymbolicLink(testForFile.toPath())) {
							try {
								testForFile = testForFile.toPath().toRealPath().toFile();
							} catch (Exception e) {
							}
						}
						try {
							return testForFile.getCanonicalPath();
						} catch (IOException e) {
							return testForFile.getAbsolutePath();
						}
					}else {
						filename = CreateNativeDeploymentTask.formatQtName(osInfo, name, infix, thisDebug, majorVersion, -1, -1, staticLib);
						try {
							for(File f : new File(path).listFiles()) {
								if(f.getName().startsWith(filename+".")) {
									try {
										return f.getCanonicalPath();
									} catch (IOException e) {
										return f.getAbsolutePath();
									}
								}
							}
						} catch (Exception e) {
						}
					}
				}
			}
		}
		return null;
	}

	private String doesQtBinExist(OSInfo osInfo, String name, String infix, int majorVersion, int minorVersion, int patchVersion,
			String librarydir, Boolean debugValue, boolean prl) {
		return doesQtDsoExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, librarydir, debugValue, prl, false,
				Constants.BINDIR);
	}

	private String doesQtLibExist(OSInfo osInfo, String name, String infix, int majorVersion, int minorVersion, int patchVersion,
			String librarydir, Boolean debugValue, boolean prl) {
		return doesQtDsoExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, librarydir, debugValue, prl, false,
				Constants.LIBDIR);
	}

	private String doesQtStaticLibExist(OSInfo osInfo, String name, String infix, int majorVersion, int minorVersion, int patchVersion,
			String librarydir, Boolean debugValue, boolean prl) {
		return doesQtDsoExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, librarydir, debugValue, prl, true,
				Constants.LIBDIR);
	}

	static class LibResult {
		private LibResult(String path, boolean isStatic) {
			this.path = path;
			this.isStatic = isStatic;
		}

		final String path;
		final boolean isStatic;
	}

	private LibResult doesQtLibOrBinExist(OSInfo osInfo, String name, String infix, int majorVersion, int minorVersion,
			int patchVersion, Boolean debugValue) {
		boolean isStatic = false;
		String path = doesQtLibExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, null, debugValue, false);
		if (path == null)
			path = doesQtBinExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, null, debugValue, false);
		if (path == null) {
			path = doesQtStaticLibExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, null, debugValue, false);
			isStatic = path != null;
		}
		return path != null ? new LibResult(path, isStatic) : null;
	}

	private boolean detectQtDsoExistAndSetProperty(OSInfo osInfo, String propName, String name, String infix, int majorVersion,
			int minorVersion, int patchVersion, String addQtConfig, String altLibdir) {
		if (addQtConfig != null) {
			if (skippedModules.contains(addQtConfig)) {
				return false;
			} else if (addQtConfig.startsWith("qt3d") && skippedModules.contains("qt3d")) {
				skippedModules.add(addQtConfig);
				return false;
			} else if (addQtConfig.startsWith("multimedia") && skippedModules.contains("multimedia")) {
				skippedModules.add(addQtConfig);
				return false;
			} else if (addQtConfig.startsWith("webengine") && skippedModules.contains("webengine")) {
				skippedModules.add(addQtConfig);
				return false;
			} else if (addQtConfig.startsWith("pdf") && skippedModules.contains("pdf")) {
				skippedModules.add(addQtConfig);
				return false;
			} else if ((addQtConfig.startsWith("quick") || addQtConfig.endsWith("quick")) && (skippedModules.contains("quick") || skippedModules.contains("qml"))) {
				skippedModules.add(addQtConfig);
				return false;
			} else if (addQtConfig.startsWith("svg") && skippedModules.contains("svg")) {
				skippedModules.add(addQtConfig);
				return false;
			}
		}
		// We detect both non-debug and debug forms manually
		// On Linux the debug and the release are the same DSO name, so we have to look
		// at configuration before detecting which one to detect first
		LibResult dsoPath;
		LibResult dsoDebugPath;
		if (Constants.CONFIG_DEBUG.equals(getConfiguration())) {
			dsoDebugPath = doesQtLibOrBinExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, Boolean.TRUE);
			dsoPath = doesQtLibOrBinExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, Boolean.FALSE);
			// if(dsoDebugPath != null && dsoDebugPath.equals(dsoPath))
			// dsoPath = null; // same name on linux it can only be one kind
		} else {
			dsoPath = doesQtLibOrBinExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, Boolean.FALSE);
			dsoDebugPath = doesQtLibOrBinExist(osInfo, name, infix, majorVersion, minorVersion, patchVersion, Boolean.TRUE);
			if (dsoDebugPath == null && dsoPath != null && isMinGW) {
				File file = new File(dsoPath.path);
				String _name = file.getName() + ".debug";
				file = new File(file.getParentFile().getParentFile(), "lib");
				file = new File(file, _name);
				if (file.exists()) {
					AntUtil.setProperty(propertyHelper, propName + ".debug.true", "true");
					dsoDebugPath = dsoPath;
				}
			}
			// if(dsoPath != null && dsoPath.equals(dsoDebugPath))
			// dsoDebugPath = null; // same name on linux it can only be one kind
		}

		String dsoDebugFilename = null;
		String sourceValue = null;
		if (dsoDebugPath != null && !dsoDebugPath.isStatic) { // ideally we want to resolve and display the relative
																// path difference
			dsoDebugFilename = new File(dsoDebugPath.path).getName();
			sourceValue = " (found debug DSO: " + dsoDebugFilename + ")";
		}

		mySetProperty(((dsoPath != null || dsoDebugPath == null) ? -1 : 0), propName, sourceValue,
				dsoPath != null ? dsoPath.path : null, true); // silent if null
		if (dsoPath != null) { // we do this because the setting is used for both the Qt library itself and the
								// JNI linkage DSO
			AntUtil.setProperty(propertyHelper, propName + ".true", "true"); // true or not-set
			AntUtil.setProperty(propertyHelper, propName + ".any.true", "true"); // true or not-set
		}

		sourceValue = null;
		if (Constants.CONFIG_DEBUG_AND_RELEASE.equals(getConfiguration()) && dsoPath == null && dsoDebugPath != null
				&& !dsoDebugPath.isStatic)
			sourceValue = " (no release DSO found)";
		mySetProperty(((dsoPath != null || dsoDebugPath == null) ? 0 : -1), propName + ".debug", sourceValue,
				dsoDebugPath != null ? dsoDebugPath.path : null, true); // silent unless dsoPath==null
		if (dsoDebugPath != null) { // we do this because the setting is used for both the Qt library itself and the
									// JNI linkage DSO
			AntUtil.setProperty(propertyHelper, propName + ".debug.true", "true"); // true or not-set
			AntUtil.setProperty(propertyHelper, propName + ".any.true", "true"); // true or not-set
		}
		if ((dsoDebugPath != null && dsoDebugPath.isStatic) || (dsoPath != null && dsoPath.isStatic)) {
			AntUtil.setProperty(propertyHelper, propName + ".staticlib", "true");
			if (dsoPath != null && dsoPath.path != null && dsoDebugPath == null) {
				if (dsoPath.path.endsWith(".a")) {
					Path path = new File(dsoPath.path).toPath();
					File link = new File(dsoPath.path.substring(0, dsoPath.path.length() - 2) + "_debug.a");
					if (!link.exists()) {
						try {
							Files.createLink(link.toPath(), path);
						} catch (IOException e) {
							AntUtil.log(this, "unable to create symbolic link to " + link, e, Project.MSG_WARN);
						}
					}
				}
			}
		}

		return dsoPath != null || dsoDebugPath != null;
	}

	private boolean detectQtDsoExistAndSetProperty(OSInfo osInfo, String propName, String name, String infix, int majorVersion,
			int minorVersion, int patchVersion, String addQtConfig) {
		return detectQtDsoExistAndSetProperty(osInfo, propName, name, infix, majorVersion, minorVersion, patchVersion,
				addQtConfig, null);
	}

	public static boolean findInString(String haystack, String needle, char delimChar) {
		final int nLen = needle.length();
		final int hLen = haystack.length();
		int o = 0;
		boolean found = false;
		while (o < hLen) {
			int stringOffset = haystack.indexOf(needle, o);
			if (stringOffset < 0)
				break;
			if (stringOffset == 0 || haystack.charAt(stringOffset - 1) == delimChar) {
				if (hLen <= stringOffset + nLen || haystack.charAt(stringOffset + nLen) == delimChar) {
					// found
					found = true;
					break;
				}
			}
			o = stringOffset + nLen;
		}
		return found;
	}

	private String decideQtLibDso(OSInfo osInfo, String attrName, String name, String infix, int majorVersion, int minorVersion,
			int patchlevelVersion, boolean verboseFlag) {
		String path = doesQtLibExist(osInfo, name, infix, majorVersion, minorVersion, patchlevelVersion, null, Boolean.FALSE,
				false);
		if (verboseFlag && path != null)
			AntUtil.log(this, attrName + ": " + path, Project.MSG_INFO);
		return path;
	}

	// unused
	@SuppressWarnings("unused")
	private String decideQtLibDso(OSInfo osInfo, String attrName, String name, String infix, int majorVersion, int minorVersion,
			int patchlevelVersion) {
		boolean verbose = getVerboseLevel() > 0;
		return decideQtLibDso(osInfo, attrName, name, infix, majorVersion, minorVersion, patchlevelVersion, verbose);
	}

	// unused
	@SuppressWarnings("unused")
	private String decideQtLibDso(OSInfo osInfo, String attrName, String name, String infix, int[][] tryVersionA,
			Boolean verboseBoolean) {
		boolean thisVerbose = getVerboseLevel() > 0;
		if (verboseBoolean != null)
			thisVerbose = verboseBoolean.booleanValue();

		if (tryVersionA == null)
			return decideQtLibDso(osInfo, attrName, name, infix, -1, -1, -1, thisVerbose); // run at least once

		String rv = null;
		for (int[] tryVersion : tryVersionA) {
			if (tryVersion != null && tryVersion.length == 3)
				rv = decideQtLibDso(osInfo, attrName, name, infix, tryVersion[0], tryVersion[1], tryVersion[2], thisVerbose);
			else
				rv = decideQtLibDso(osInfo, attrName, name, infix, -1, -1, -1, thisVerbose);
			if (rv != null)
				return rv;
		}
		return rv;
	}

	private void analyzeLibinfix(OSInfo osInfo) {
		File libraryPath;
		if (osInfo.crossOS() == OSInfo.OperationSystem.Windows) {
			libraryPath = new File(AntUtil.getPropertyAsString(propertyHelper, Constants.BINDIR));
		} else {
			libraryPath = new File(AntUtil.getPropertyAsString(propertyHelper, Constants.LIBDIR));
		}

		String libName = "Qt" + qtMajorVersion + "Gui";

		String[] libSuffixes;
		boolean isAndroid = false;
		switch (osInfo.crossOS()) {
		case Windows:
			if(isMinGW)
				libSuffixes = new String[] { ".dll.debug", ".dll" };
			else
				libSuffixes = new String[] { "d.dll", ".dll" };
			break;
		case MacOS:
			libSuffixes = new String[] { "_debug." + qtVersion + ".dylib", "." + qtVersion + ".dylib" };
			libName = "lib" + libName;
			break;
		case Android:
			libSuffixes = new String[] { ".so" };
			libName = "lib" + libName;
			isAndroid = true;
			break;
		case IOS:
			libSuffixes = new String[] { ".a" };
			libName = "lib" + libName;
			break;
		case Unknown:
		default:
			if(osInfo.crossOS().isUnixLike()) {
				libSuffixes = new String[] { ".so." + qtVersion };
				libName = "lib" + libName;
			}else {
				libSuffixes = new String[0];
			}
			break;
		}

		String availableAbis = "";
		if(libraryPath.isDirectory()) {
			loop: for (String libSuffix : libSuffixes) {
				if (!new File(libraryPath, libName + libSuffix).exists()) {
					for (File libfile : libraryPath.listFiles()) {
						String fileName = libfile.getName();
						if (libfile.isFile() && fileName.startsWith(libName) && fileName.endsWith(libSuffix)) {
							fileName = fileName.substring(0, fileName.length() - libSuffix.length());
							fileName = fileName.substring(libName.length());
							if (isAndroid) {
								fileName = fileName.substring(1);
								availableAbis += " " + fileName;
								androidAbis.add(fileName);
							} else {
								libInfix = fileName;
								break loop;
							}
						} else if (osInfo.crossOS() == OSInfo.OperationSystem.MacOS && libfile.isDirectory()
								&& fileName.equals("QtGui.framework")) {
							mySetProperty(-1, Constants.MAC_OS_USE_FRAMEWORK, " (as detected in lib directory)", "true", true);
							useQtFramework = true;
							break loop;
						}
					}
				}
			}
		}
		if (isAndroid) {
			mySetProperty(-1, Constants.QTJAMBI_ABIS, " (taken from library name)", availableAbis.trim(), true);
			detectAndroidNdkVersion(libraryPath.getParentFile());
			// android.jar for compiling QtAndroidBindings: the platform of the Android SDK also used by the tests;
			// without one modules.xml downloads android.platform.version
			if(AntUtil.getPropertyAsString(propertyHelper, "qtjambi.android.platform.dir")==null) {
				File platformDir = AndroidSdk.findPlatformDir(getProject());
				if(platformDir!=null)
					mySetProperty(-1, "qtjambi.android.platform.dir", " (platform of the Android SDK)", platformDir.getAbsolutePath(), false);
			}
			AntUtil.log(this, "qtjambi.android.ndk: " + getProject().getProperty("qtjambi.android.ndk"), Project.MSG_INFO);
		}
		mySetProperty(-1, Constants.QTJAMBI_QT_LIBINFIX, " (taken from library name)", libInfix, true);
	}

	/** The NDK version to provide for Android (see build.xml): which NDK the Android kit was built with. */
	static final String ANDROID_NDK_VERSION = "qtjambi.android.ndk.version";

	/**
	 * Sets {@link #ANDROID_NDK_VERSION}: -Dandroid.ndk.version if given, otherwise the NDK the Qt kit was built with
	 * (ndk_version of modules/Core.json, older kits: DEFAULT_ANDROID_NDK_ROOT in mkspecs/qdevice.pri, e.g.
	 * .../android-ndk-r30), otherwise android.ndk.version
	 * of build.properties. The libc++_shared.so of an older NDK lacks symbols the Qt libraries need.
	 */
	private void detectAndroidNdkVersion(File kitDir) {
		String userVersion = getProject().getUserProperty("android.ndk.version");
		if(userVersion!=null && !userVersion.trim().isEmpty()) {
			mySetProperty(-1, ANDROID_NDK_VERSION, " (-Dandroid.ndk.version)", userVersion.trim(), false);
			return;
		}
		String kitVersion = ndkReleaseName(QtKitFiles.androidNdkVersion(kitDir));
		if(kitVersion==null && kitDir!=null) {
			Pattern pattern = Pattern.compile("android-ndk-(r\\d+[a-z]?)");
			for(String file : new String[] {"mkspecs/qdevice.pri", "lib/cmake/Qt6/qt.toolchain.cmake"}) {
				File f = new File(kitDir, file);
				if(!f.isFile())
					continue;
				try {
					Matcher matcher = pattern.matcher(new String(Files.readAllBytes(f.toPath()), StandardCharsets.UTF_8));
					if(matcher.find()) {
						kitVersion = matcher.group(1);
						break;
					}
				} catch (IOException e) {
					getProject().log("reading " + f, e, Project.MSG_WARN);
				}
			}
		}
		if(kitVersion!=null) {
			mySetProperty(-1, ANDROID_NDK_VERSION, " (NDK of the Qt kit)", kitVersion, false);
		}else {
			mySetProperty(-1, ANDROID_NDK_VERSION, " (android.ndk.version, not found in the Qt kit)", getProject().getProperty("android.ndk.version"), false);
		}
	}

	/**
	 * The release name of an NDK revision as in modules/Core.json (Qt 6.9 and later): 30.0.16248370 -&gt; r30,
	 * 26.1.10909125 -&gt; r26b, 27.2.12479018 -&gt; r27c; null if not given.
	 */
	static String ndkReleaseName(String revision) {
		if(revision==null)
			return null;
		Matcher m = Pattern.compile("^(\\d+)\\.(\\d+)").matcher(revision.trim());
		if(!m.find())
			return null;
		int minor = Integer.parseInt(m.group(2));
		return "r" + m.group(1) + (minor>0 && minor<26 ? String.valueOf((char)('a' + minor)) : "");
	}

	public static class VersionSkip extends BuildException {
		private static final long serialVersionUID = -8078599301090344345L;
	}
}
