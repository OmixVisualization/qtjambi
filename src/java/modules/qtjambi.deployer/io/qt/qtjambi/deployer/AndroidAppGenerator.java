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
package io.qt.qtjambi.deployer;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.ByteArrayOutputStream;
import java.io.Closeable;
import java.io.File;
import java.io.FileOutputStream;
import java.io.FilterOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Calendar;
import java.util.Collections;
import java.util.Comparator;
import java.util.Deque;
import java.util.GregorianCalendar;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashMap;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeMap;
import java.util.logging.Level;
import java.util.logging.Logger;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.stream.Stream;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;
import java.util.zip.ZipInputStream;

import javax.xml.parsers.DocumentBuilderFactory;
import javax.xml.transform.OutputKeys;
import javax.xml.transform.Transformer;
import javax.xml.transform.TransformerFactory;
import javax.xml.transform.dom.DOMSource;
import javax.xml.transform.stream.StreamResult;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.NamedNodeMap;
import org.w3c.dom.Node;
import org.w3c.dom.NodeList;
import java.util.zip.ZipOutputStream;


/**
 * Android branch of the application deployment: <code>application --platform=android-arm64</code>
 * (several platforms separated by comma, <code>android</code> for all platforms found in the class path)
 * builds an APK (or, with --android-format=aab, an Android App Bundle) instead of patching a launcher executable.
 * <p>
 * The deployer runs at the user's side, independent of the QtJambi build. Inputs:
 * <ul>
 * <li><code>--class-path</code>: the application's jars (or class directories), the QtJambi jars and the
 * QtJambi native bundles for Android (<code>qtjambi-native-android-&lt;platform&gt;-&lt;version&gt;.jar</code> etc.),
 * as resolved by Maven or Gradle. Everything given here is packed into the app.</li>
 * <li>Qt library bundles <code>qt-*-native-android-*.jar</code> (from <code>--qt-bundles</code> or the class path):
 * only the Qt libraries needed by the native libraries (ELF DT_NEEDED, transitively) are packed, plus the plugins
 * whose Qt libraries are part of the app and the Java part of the used bundles (<code>-native-android-common</code>:
 * Qt's Android classes, QML imports). <code>--qt-modules</code> adds libraries that no library depends on,
 * e.g. QuickControls2 for QML apps.</li>
 * </ul>
 * The tools come from the Android SDK installed by the user (build-tools: aapt2, lib/d8.jar, lib/apksigner.jar;
 * a platform's android.jar). The Java tools run in a JVM of the Java installation running the deployer.
 * The app is signed with the debug keystore of the user (created if missing) unless a keystore is given.
 * App bundles are built by bundletool (not part of the SDK, see --android-bundletool) and signed by the JDK's jarsigner.
 */
public final class AndroidAppGenerator {
	private static final Logger LOGGER = Logger.getLogger("io.qt");
	private static final boolean WINDOWS = System.getProperty("os.name", "").toLowerCase().startsWith("windows");
	private static final String NATIVE_ANDROID = "-native-android-";
	/** Name of the main library loaded by Qt's activity: libQtJambi_&lt;abi&gt;.so */
	private static final String MAIN_LIBRARY = "QtJambi";
	private static final int DEFAULT_MIN_SDK = 28;
	/** Alignment of uncompressed entries (resources.arsc). */
	private static final int DEFAULT_ALIGNMENT = 4;
	private static final long ENTRY_TIME = new GregorianCalendar(2010, Calendar.JANUARY, 1).getTimeInMillis();
	private static final Pattern PACKAGE_PATTERN = Pattern.compile("[A-Za-z][A-Za-z0-9_]*(\\.[A-Za-z][A-Za-z0-9_]*)+");
	private static final Pattern LIBRARY_ENTRY = Pattern.compile("lib/([^/]+)/([^/]+\\.so)");
	private static final Pattern STRING_REFERENCE = Pattern.compile("@string/[A-Za-z_][A-Za-z0-9_.]*");

	static final String PACKAGE = "android-package";
	static final String LABEL = "android-label";
	static final String VERSION_CODE = "android-version-code";
	static final String VERSION_NAME = "android-version-name";
	static final String MIN_SDK = "android-min-sdk";
	static final String TARGET_SDK = "android-target-sdk";
	static final String PERMISSION = "android-permission";
	static final String DEBUGGABLE = "android-debuggable";
	static final String EXCLUDE = "android-exclude";
	static final String SDK = "android-sdk";
	static final String BUILD_TOOLS = "android-build-tools";
	static final String SDK_PLATFORM = "android-platform";
	static final String QT_BUNDLES = "qt-bundles";
	static final String QT_MODULES = "qt-modules";
	static final String QML_IMPORTS = "qml-imports";
	static final String KEYSTORE = "android-keystore";
	static final String KEY_ALIAS = "android-key-alias";
	static final String KEYSTORE_PASS = "android-ks-pass";
	static final String KEY_PASS = "android-key-pass";
	static final String FORMAT = "android-format";
	static final String BUNDLETOOL = "android-bundletool";
	static final String RESOURCES = "android-res";
	static final String MANIFEST = "android-manifest";
	private static final String ANDROID_NS = "http://schemas.android.com/apk/res/android";
	private static final String QT_ACTIVITY = "org.qtproject.qt.android.bindings.QtActivity";
	/** Main class of bundletool (Maven artifact com.android.tools.build:bundletool, repository https://maven.google.com). */
	private static final String BUNDLETOOL_MAIN = "com.android.tools.build.bundletool.BundleToolMain";

	/**
	 * Options of the Android app: name, description, value name (null: option without value).
	 * The class does not use Qt: the deployer's command line parser registers these options, build tools call
	 * {@link #build(List)} with the same options.
	 */
	static final String[][] OPTIONS = {
		{FORMAT, "Android: format of the app: apk (default, installable app) or aab (Android App Bundle for app stores, needs bundletool)", "format"},
		{BUNDLETOOL, "Android: bundletool jar for --android-format=aab, e.g. bundletool-all-<version>.jar (default: bundletool in the class path of the deployer, Maven artifact com.android.tools.build:bundletool)", "file"},
		{RESOURCES, "Android: resource directories of the app (res layout: mipmap-*, drawable-*, values-*, ...), separated by path separator; mipmap/ic_launcher becomes the launcher icon", "path"},
		{MANIFEST, "Android: AndroidManifest.xml of the app, completed by the deployer (package, versions, SDK levels, permissions, Qt's application, activity and meta-data if missing)", "file"},
		{PACKAGE, "Android: application package name (default: package of the main class)", "name"},
		{LABEL, "Android: label of the app shown by the launcher, text or a string resource like @string/app_name (default: application name)", "text"},
		{VERSION_CODE, "Android: version code (default: 1)", "number"},
		{VERSION_NAME, "Android: version name (default: 1.0)", "name"},
		{MIN_SDK, "Android: minimum API level (default: "+DEFAULT_MIN_SDK+")", "level"},
		{TARGET_SDK, "Android: target API level (default: API level of the SDK platform)", "level"},
		{PERMISSION, "Android: permission of the app, e.g. INTERNET or android.permission.CAMERA (repeatable, comma separated)", "permission"},
		{DEBUGGABLE, "Android: debuggable app also with release configuration (e.g. for adb run-as)", null},
		{EXCLUDE, "Android: classes and resources of the class path not packed into the app, as paths with wildcard *, e.g. com/example/Test* (repeatable, comma separated)", "pattern"},
		{SDK, "Android: Android SDK directory (default: ANDROID_HOME, ANDROID_SDK_ROOT or the default location of Android Studio)", "path"},
		{BUILD_TOOLS, "Android: version of the SDK build-tools (default: newest installed)", "version"},
		{SDK_PLATFORM, "Android: SDK platform to compile against, e.g. android-35 (default: newest installed)", "platform"},
		{QT_BUNDLES, "Android: Qt library bundles qt-*-native-android-*.jar (e.g. created by \"deployer qtbundles\"), jar files or directories separated by path separator", "path"},
		{QT_MODULES, "Android: Qt libraries packed in addition to the ones needed by library dependencies, e.g. quickcontrols2 (libQt6QuickControls2), a bundle like qt-lib-quick, or all (repeatable, comma separated)", "modules"},
		{QML_IMPORTS, "Android: QML modules used by the app in addition to the imports found in the .qml files of the class path, e.g. QtQuick.Controls or the style QtQuick.Controls.Material (repeatable, comma separated)", "modules"},
		{KEYSTORE, "Android: keystore for signing the app (default: debug keystore ~/.android/debug.keystore)", "file"},
		{KEY_ALIAS, "Android: alias of the signing key in the keystore", "alias"},
		{KEYSTORE_PASS, "Android: keystore password in apksigner syntax: pass:<password>, env:<variable> or file:<file>", "password"},
		{KEY_PASS, "Android: key password in apksigner syntax (default: keystore password)", "password"},
	};

	/** Options of the application command used by {@link #build(List)} in addition to {@link #OPTIONS}. */
	private static final List<String> APPLICATION_OPTIONS = Arrays.asList("platform", "application", "main-class", "class-path", "dir", "configuration", "application-icon");

	/**
	 * Builds an Android app without Qt on the build machine, for build tools like the QtJambi build
	 * (loading the deployer jar in a class loader of their own). The arguments are the options of
	 * <code>deployer application --platform=android-...</code>: <code>--name=value</code> or <code>--name</code>
	 * for options without value; values of the class path and of --qt-bundles are separated by the path separator.
	 * @return the app (&lt;dir&gt;/&lt;application&gt;.apk or .aab)
	 */
	public static File build(List<String> arguments) throws IOException, InterruptedException {
		Set<String> flags = new HashSet<>();
		Set<String> known = new HashSet<>(APPLICATION_OPTIONS);
		for(String[] option : OPTIONS) {
			known.add(option[0]);
			if(option[2]==null)
				flags.add(option[0]);
		}
		Map<String,List<String>> options = new HashMap<>();
		for(String argument : arguments) {
			if(!argument.startsWith("--"))
				throw new Error("Unexpected argument: "+argument);
			int idx = argument.indexOf('=');
			String name = idx>0 ? argument.substring(2, idx) : argument.substring(2);
			if(!known.contains(name))
				throw new Error("Unknown option: --"+name);
			if(flags.contains(name) != (idx<0))
				throw new Error(flags.contains(name) ? "Option --"+name+" takes no value" : "Missing value of option --"+name);
			List<String> values = options.computeIfAbsent(name, n->new ArrayList<>());
			if(idx>0)
				values.add(argument.substring(idx+1));
		}
		String platform = value(options, "platform", null);
		if(!isAndroid(platform))
			throw new Error("Missing Android platform. Please use --platform=android-...");
		String appName = value(options, "application", null);
		String mainClass = value(options, "main-class", null);
		String dir = value(options, "dir", null);
		if(appName==null || dir==null || mainClass==null)
			throw new Error("Missing option. Please use --application=..., --main-class=... and --dir=...");
		String classPath = value(options, "class-path", "");
		return new AndroidAppGenerator().generate(options, platform, appName, mainClass, new File(dir),
				Arrays.asList(classPath.split(Pattern.quote(File.pathSeparator))),
				"debug".equals(value(options, "configuration", "release")), value(options, "application-icon", null));
	}

	/**
	 * True if the platform names Android platforms only.
	 * @throws Error if Android and other platforms are combined
	 */
	static boolean isAndroid(String platform) {
		if(platform==null)
			return false;
		boolean android = false, other = false;
		for(String p : platform.split("[,;]")) {
			p = p.trim().toLowerCase();
			if(p.isEmpty())
				continue;
			if(p.startsWith("android"))
				android = true;
			else
				other = true;
		}
		if(android && other)
			throw new Error("Android platforms cannot be combined with other platforms: "+platform);
		return android;
	}

	/** ABI of an Android platform name, null if unknown. */
	static String abiOf(String platform) {
		// without NativeLibraries: this class is used without Qt (see build)
		switch(platform) {
		case "android-arm64":
		case "android-aarch64": return "arm64-v8a";
		case "android-arm":
		case "android-arm32": return "armeabi-v7a";
		case "android-x64":
		case "android-x86_64": return "x86_64";
		case "android-x86": return "x86";
		default: return null;
		}
	}

	/** A native library in a jar. */
	private static final class Library {
		final File jar;
		final String entry;
		final String name;
		final Bundle bundle;
		/** Names of the needed libraries (DT_NEEDED), read on demand. */
		List<String> needed;
		Library(File jar, String entry, String name, Bundle bundle) {
			this.jar = jar;
			this.entry = entry;
			this.name = name;
			this.bundle = bundle;
		}
		/** Qt plugin (libplugins_&lt;type&gt;_&lt;name&gt;) or QML import plugin (libqml_&lt;uri&gt;_&lt;name&gt;): loaded at runtime, not by dependency. */
		boolean isPlugin() {
			return name.startsWith("libplugins_") || name.startsWith("libqml_");
		}
	}

	/** A Qt bundle jar: qt-&lt;kind&gt;-&lt;name&gt;-native-android-&lt;platform|common&gt;[-debug]-&lt;version&gt;.jar */
	private static final class Bundle {
		final String key;
		final File jar;
		final Map<String,List<Library>> libraries = new HashMap<>();
		/** True if a library of the bundle is packed: its Java part (-native-android-common) is packed, too. */
		boolean used;
		Bundle(String key, File jar) {
			this.key = key;
			this.jar = jar;
		}
		List<Library> libraries(String abi){
			List<Library> result = libraries.get(abi);
			return result==null ? Collections.emptyList() : result;
		}
	}

	/** Libraries packed for one ABI: added libraries are queued for resolving their dependencies. */
	private static final class Selection {
		final List<Library> packed = new ArrayList<>();
		final Set<String> names = new HashSet<>();
		final Deque<Library> queue = new ArrayDeque<>();
		final Set<String> missing = new LinkedHashSet<>();
		void add(Library library) {
			if(names.add(library.name)) {
				packed.add(library);
				queue.add(library);
				if(library.bundle!=null)
					library.bundle.used = true;
			}
		}
	}

	/** Open jar files, closed at the end. */
	private static final class Archives implements Closeable {
		private final Map<File,ZipFile> files = new HashMap<>();
		ZipFile get(File file) throws IOException {
			ZipFile zip = files.get(file);
			if(zip==null)
				files.put(file, zip = new ZipFile(file));
			return zip;
		}
		byte[] read(Library library) throws IOException {
			ZipFile zip = get(library.jar);
			ZipEntry entry = zip.getEntry(library.entry);
			if(entry==null)
				throw new IOException("Missing "+library.entry+" in "+library.jar);
			try(InputStream in = zip.getInputStream(entry)){
				return in.readAllBytes();
			}
		}
		@Override
		public void close() throws IOException {
			for(ZipFile zip : files.values())
				zip.close();
			files.clear();
		}
	}

	AndroidAppGenerator() {}

	/**
	 * Builds the app.
	 * @param options values of the {@link #OPTIONS} by name (empty list for set options without value)
	 * @return the app (&lt;targetDir&gt;/&lt;appName&gt;.apk or .aab)
	 */
	File generate(Map<String,List<String>> options, String platform, String appName, String mainClass, File targetDir,
			List<String> classPath, boolean debug, String iconFile) throws IOException, InterruptedException {
		// app settings
		Document userManifest = null;
		String manifestFile = value(options, MANIFEST, null);
		if(manifestFile!=null) {
			File file = new File(manifestFile);
			if(!file.isFile())
				throw new Error("Specified Android manifest does not exist: "+file.getAbsolutePath());
			userManifest = parseXml(file);
			if(!"manifest".equals(userManifest.getDocumentElement().getTagName()))
				throw new Error("Not an Android manifest (root element <manifest> expected): "+file.getAbsolutePath());
		}
		String packageName = value(options, PACKAGE, null);
		String manifestPackage = userManifest==null ? "" : userManifest.getDocumentElement().getAttribute("package");
		if(!manifestPackage.isEmpty()) {
			if(packageName!=null && !packageName.equals(manifestPackage))
				throw new Error("Package of the Android manifest ("+manifestPackage+") differs from --"+PACKAGE+"="+packageName);
			packageName = manifestPackage;
		}
		if(packageName==null) {
			int idx = mainClass.lastIndexOf('.');
			packageName = idx>0 ? mainClass.substring(0, idx) : "";
		}
		if(!PACKAGE_PATTERN.matcher(packageName).matches())
			throw new Error("Invalid Android package name \""+packageName+"\". Please use --android-package=<name> with at least two segments, e.g. com.example.app");
		String label = value(options, LABEL, appName);
		int versionCode = intValue(options, VERSION_CODE, 1);
		String versionName = value(options, VERSION_NAME, "1.0");
		int minSdk = intValue(options, MIN_SDK, DEFAULT_MIN_SDK);
		boolean debuggable = debug || options.containsKey(DEBUGGABLE);
		List<String> permissions = new ArrayList<>();
		for(String permission : listValues(options, PERMISSION))
			permissions.add(permission.contains(".") ? permission : "android.permission."+permission);
		List<Pattern> excludes = new ArrayList<>();
		for(String exclude : listValues(options, EXCLUDE)) {
			StringBuilder regex = new StringBuilder();
			for(String part : exclude.split("\\*", -1)) {
				if(regex.length()>0)
					regex.append(".*");
				regex.append(Pattern.quote(part));
			}
			excludes.add(Pattern.compile(regex.toString()));
		}
		File icon = null;
		if(iconFile!=null) {
			if(iconFile.toLowerCase().endsWith(".png")) {
				icon = new File(iconFile);
				if(!icon.isFile())
					throw new Error("Specified application icon does not exist: "+icon.getAbsolutePath());
			}else {
				LOGGER.warning("Android apps need a .png application icon. Ignored: "+iconFile);
			}
		}
		List<File> resourceDirs = new ArrayList<>();
		for(String value : options.getOrDefault(RESOURCES, Collections.emptyList())) {
			for(String entry : value.split(Pattern.quote(File.pathSeparator))) {
				entry = entry.trim();
				if(entry.isEmpty())
					continue;
				File dir = new File(entry);
				if(!dir.isDirectory())
					throw new Error("Specified Android resource directory does not exist: "+dir.getAbsolutePath());
				resourceDirs.add(dir);
			}
		}
		// launcher icons of the resource directories: mipmap*/ic_launcher.* (and ic_launcher_round.*)
		boolean resourceIcon = hasMipmap(resourceDirs, "ic_launcher");
		boolean resourceRoundIcon = hasMipmap(resourceDirs, "ic_launcher_round");
		Set<String> requestedModules = new HashSet<>();
		for(String module : listValues(options, QT_MODULES))
			requestedModules.add(module.toLowerCase());
		Set<String> requestedQmlImports = new LinkedHashSet<>(listValues(options, QML_IMPORTS));
		String format = value(options, FORMAT, "apk").toLowerCase();
		if(!format.equals("apk") && !format.equals("aab"))
			throw new Error("Invalid app format \""+format+"\". Please use --"+FORMAT+"=apk or --"+FORMAT+"=aab");
		boolean appBundle = format.equals("aab");
		List<String> bundletool = appBundle ? bundletool(value(options, BUNDLETOOL, null)) : null;

		// Android SDK
		File sdk = findSdk(value(options, SDK, null));
		File buildTools = findBuildTools(sdk, value(options, BUILD_TOOLS, null));
		File platformDir = findPlatform(sdk, value(options, SDK_PLATFORM, null));
		File androidJar = new File(platformDir, "android.jar");
		int targetSdk = intValue(options, TARGET_SDK, Math.max(minSdk, apiLevel(platformDir.getName())));
		File aapt2 = new File(buildTools, WINDOWS ? "aapt2.exe" : "aapt2");
		File d8 = new File(buildTools, "lib"+File.separator+"d8.jar");
		File apksigner = new File(buildTools, "lib"+File.separator+"apksigner.jar");

		// signing
		File keystore;
		String keyAlias, keystorePass, keyPass;
		String keystoreFile = value(options, KEYSTORE, null);
		if(keystoreFile!=null) {
			keystore = new File(keystoreFile);
			if(!keystore.isFile())
				throw new Error("Specified keystore does not exist: "+keystore.getAbsolutePath());
			keyAlias = value(options, KEY_ALIAS, null);
			if(keyAlias==null)
				throw new Error("Missing key alias. Please use --android-key-alias=...");
			keystorePass = value(options, KEYSTORE_PASS, null);
			if(keystorePass==null)
				throw new Error("Missing keystore password. Please use --android-ks-pass=pass:<password>, env:<variable> or file:<file>");
			keyPass = value(options, KEY_PASS, null);
		}else {
			keystore = debugKeystore();
			keyAlias = "androiddebugkey";
			keystorePass = "pass:android";
			keyPass = "pass:android";
		}

		// inputs
		List<File> javaInputs = new ArrayList<>();
		List<File> bundleJars = new ArrayList<>();
		for(String entry : classPath) {
			entry = entry.trim();
			if(entry.isEmpty())
				continue;
			File file = new File(entry);
			if(!file.exists())
				throw new Error("Class path entry does not exist: "+file.getAbsolutePath());
			String name = file.getName();
			if(file.isFile() && isQtBundle(name)) {
				bundleJars.add(file);
			}else if(file.isFile() && (name.contains("-debuginfo-") || (name.contains("-native-") && !name.contains(NATIVE_ANDROID)) || name.startsWith("qtjambi-deployer"))) {
				LOGGER.log(Level.FINE, "Not packed into the Android app: "+file);
			}else {
				javaInputs.add(file);
			}
		}
		for(String value : options.getOrDefault(QT_BUNDLES, Collections.emptyList())) {
			for(String entry : value.split(Pattern.quote(File.pathSeparator))) {
				entry = entry.trim();
				if(entry.isEmpty())
					continue;
				File file = new File(entry);
				if(file.isDirectory()) {
					File[] jars = file.listFiles(f->f.isFile() && isQtBundle(f.getName()));
					if(jars!=null) {
						Arrays.sort(jars);
						bundleJars.addAll(Arrays.asList(jars));
					}
				}else if(file.isFile()) {
					bundleJars.add(file);
				}else {
					throw new Error("Qt bundle path does not exist: "+file.getAbsolutePath());
				}
			}
		}

		try(Archives archives = new Archives()){
			// native libraries of the class path, by ABI
			Map<String,Map<String,Library>> appLibraries = new TreeMap<>();
			for(File input : javaInputs) {
				if(!input.isFile())
					continue;
				for(ZipEntry entry : Collections.list(archives.get(input).entries())) {
					Matcher matcher = LIBRARY_ENTRY.matcher(entry.getName());
					if(matcher.matches())
						appLibraries.computeIfAbsent(matcher.group(1), abi->new LinkedHashMap<>())
									.putIfAbsent(matcher.group(2), new Library(input, entry.getName(), matcher.group(2), null));
				}
			}
			List<String> abis = abis(platform, appLibraries.keySet());
			for(String abi : abis) {
				String mainLibrary = "lib"+MAIN_LIBRARY+"_"+abi+".so";
				if(!appLibraries.containsKey(abi) || !appLibraries.get(abi).containsKey(mainLibrary))
					throw new Error(mainLibrary+" not found in the class path. Please add the QtJambi native bundle for "+platformOf(abi)+" (qtjambi-native-"+platformOf(abi)+"-<version>.jar) to --class-path.");
			}

			// Qt bundles: providers of the libraries by ABI
			Map<String,File> commonBundles = new LinkedHashMap<>();
			List<Bundle> bundles = new ArrayList<>();
			Map<String,Map<String,Library>> providers = new HashMap<>();
			for(File jar : preferConfiguration(bundleJars, debug)) {
				String name = jar.getName();
				int idx = name.indexOf(NATIVE_ANDROID);
				String key = name.substring(0, idx);
				if(name.startsWith("common-", idx+NATIVE_ANDROID.length())) {
					commonBundles.putIfAbsent(key, jar);
					continue;
				}
				Bundle bundle = new Bundle(key, jar);
				for(ZipEntry entry : Collections.list(archives.get(jar).entries())) {
					Matcher matcher = LIBRARY_ENTRY.matcher(entry.getName());
					if(matcher.matches() && abis.contains(matcher.group(1))) {
						Library library = new Library(jar, entry.getName(), matcher.group(2), bundle);
						bundle.libraries.computeIfAbsent(matcher.group(1), abi->new ArrayList<>()).add(library);
						providers.computeIfAbsent(matcher.group(1), abi->new HashMap<>()).putIfAbsent(library.name, library);
					}
				}
				if(!bundle.libraries.isEmpty())
					bundles.add(bundle);
			}

			// QML modules: imports of the .qml files in the class path and --qml-imports, with the imports of their qmldir files
			Set<File> qmlModuleJars = new HashSet<>();
			List<String> qmlPlugins = qmlPlugins(archives, javaInputs, commonBundles.values(), requestedQmlImports, qmlModuleJars);

			// libraries packed into the app by ABI: the class path's libraries, their dependencies (DT_NEEDED),
			// the plugins of the used QML modules and the plugins whose Qt libraries are part of the app
			Map<String,List<Library>> packedLibraries = new TreeMap<>();
			Set<String> foundModules = new HashSet<>();
			for(String abi : abis) {
				Selection selection = new Selection();
				for(Library library : appLibraries.get(abi).values())
					selection.add(library);
				Map<String,Library> abiProviders = providers.getOrDefault(abi, Collections.emptyMap());
				for(String plugin : qmlPlugins) {
					String name = "lib"+plugin+"_"+abi+".so";
					Library library = abiProviders.get(name);
					if(library!=null)
						selection.add(library);
					else if(!selection.names.contains(name))
						LOGGER.log(Level.FINE, "QML plugin "+name+" not found in the Qt bundles");
				}
				// --qt-modules: whole bundles (e.g. qt-lib-quick) or single Qt libraries (e.g. QuickControls2)
				for(Bundle bundle : bundles) {
					if(!bundle.libraries(abi).isEmpty() && isRequested(bundle.key, requestedModules, foundModules)) {
						for(Library library : bundle.libraries(abi))
							selection.add(library);
					}
				}
				for(Library library : abiProviders.values()) {
					String module = moduleOf(library.name, abi);
					if(module!=null && requestedModules.contains(module)) {
						foundModules.add(module);
						selection.add(library);
					}
				}
				resolve(archives, selection, abiProviders);
				// plugins: packed if all Qt libraries they need are part of the app
				boolean changed = true;
				while(changed) {
					changed = false;
					for(Library library : abiProviders.values()) {
						if(library.isPlugin() && !selection.names.contains(library.name)
								&& pluginSatisfied(archives, library, selection.names)) {
							selection.add(library);
							resolve(archives, selection, abiProviders);
							changed = true;
						}
					}
				}
				if(!selection.missing.isEmpty() && requestedModules.contains("all")) {
					// all bundles: a library needing a Qt library that is not available is packed anyway
					LOGGER.warning("Qt libraries for "+platformOf(abi)+" not found: "+String.join(", ", selection.missing));
				}else if(!selection.missing.isEmpty())
					throw new Error("Qt libraries for "+platformOf(abi)+" not found: "+String.join(", ", selection.missing)
								+". Please add the Qt bundles of your Qt for Android installation with --qt-bundles=<path> (created by: deployer qtbundles).");
				packedLibraries.put(abi, selection.packed);
			}
			for(String module : requestedModules) {
				if(!module.equals("all") && !foundModules.contains(module) && !commonBundles.keySet().stream().anyMatch(key->matches(key, module)))
					throw new Error("Qt module \""+module+"\" (--qt-modules) not found in the Qt bundles.");
			}
			// Java part of the used bundles (Qt's Android classes, QML imports)
			Set<String> selectedKeys = new LinkedHashSet<>();
			for(Bundle bundle : bundles) {
				if(bundle.used)
					selectedKeys.add(bundle.key);
			}
			for(Map.Entry<String,File> common : commonBundles.entrySet()) {
				if(selectedKeys.contains(common.getKey()) || qmlModuleJars.contains(common.getValue())
						|| isRequested(common.getKey(), requestedModules, foundModules))
					javaInputs.add(common.getValue());
			}
			int libraryCount = 0;
			for(List<Library> libraries : packedLibraries.values())
				libraryCount += libraries.size();
			System.out.println(String.format("Android app %1$s (%2$s): %3$s Qt bundles, %4$s native libraries", appName, String.join(", ", abis), selectedKeys.size(), libraryCount));

			Path work = Files.createTempDirectory("qtjambi-android-app");
			try {
				// classes and Java resources (first occurrence wins)
				File classesJar = work.resolve("classes.jar").toFile();
				File resourcesZip = work.resolve("resources.zip").toFile();
				merge(javaInputs, classesJar, resourcesZip, excludes);
				// dex
				File dexDir = work.resolve("dex").toFile();
				dexDir.mkdirs();
				System.out.println("Compiling classes to dex...");
				run("d8", java("-cp", d8.getAbsolutePath(), "com.android.tools.r8.D8", debug ? "--debug" : "--release",
								"--min-api", Integer.toString(minSdk), "--lib", androidJar.getAbsolutePath(),
								"--output", dexDir.getAbsolutePath(), classesJar.getAbsolutePath()));
				// manifest and Android resources
				File manifest = work.resolve("AndroidManifest.xml").toFile();
				String generatedManifest = manifest(packageName, versionCode, versionName, minSdk, targetSdk, permissions,
												label, icon!=null || resourceIcon, resourceRoundIcon, debuggable, mainClass);
				if(userManifest!=null)
					generatedManifest = mergeManifest(userManifest, generatedManifest);
				Files.write(manifest.toPath(), generatedManifest.getBytes(StandardCharsets.UTF_8));
				File resDir = work.resolve("res").toFile();
				new File(resDir, "values").mkdirs();
				Files.write(new File(resDir, "values"+File.separator+"libs.xml").toPath(), libsXml(abis).getBytes(StandardCharsets.UTF_8));
				if(icon!=null) {
					new File(resDir, "mipmap").mkdirs();
					Files.copy(icon.toPath(), new File(resDir, "mipmap"+File.separator+"ic_launcher.png").toPath());
				}
				File compiledRes = work.resolve("res.zip").toFile();
				File baseApk = work.resolve("base.apk").toFile();
				run("aapt2", Arrays.asList(aapt2.getAbsolutePath(), "compile", "--dir", resDir.getAbsolutePath(), "-o", compiledRes.getAbsolutePath()));
				List<String> link = new ArrayList<>(Arrays.asList(aapt2.getAbsolutePath(), "link", "-o", baseApk.getAbsolutePath(), "-I", androidJar.getAbsolutePath(),
								"--manifest", manifest.getAbsolutePath(), compiledRes.getAbsolutePath(), "--auto-add-overlay"));
				// the app's resources overlay the deployer's (e.g. its own ic_launcher instead of --application-icon)
				for(int i=0; i<resourceDirs.size(); ++i) {
					File compiled = work.resolve("app-res"+i+".zip").toFile();
					run("aapt2", Arrays.asList(aapt2.getAbsolutePath(), "compile", "--dir", resourceDirs.get(i).getAbsolutePath(), "-o", compiled.getAbsolutePath()));
					link.add("-R");
					link.add(compiled.getAbsolutePath());
				}
				if(appBundle)
					link.add("--proto-format"); // app bundles contain the manifest and resource table in protobuf format
				run("aapt2", link);
				targetDir.mkdirs();
				if(appBundle) {
					System.out.println("Packing app bundle...");
					File module = work.resolve("base-module.zip").toFile();
					assembleModule(archives, module, baseApk, dexDir, resourcesZip, packedLibraries);
					// Qt and QtJambi load the native libraries from the file system: the libraries stay compressed and are extracted at installation
					File config = work.resolve("BundleConfig.json").toFile();
					Files.write(config.toPath(), "{\"optimizations\":{\"uncompressNativeLibraries\":{\"enabled\":false}}}".getBytes(StandardCharsets.UTF_8));
					File unsigned = work.resolve("unsigned.aab").toFile();
					List<String> command = new ArrayList<>(bundletool);
					command.addAll(Arrays.asList("build-bundle", "--modules="+module.getAbsolutePath(),
										"--output="+unsigned.getAbsolutePath(), "--config="+config.getAbsolutePath()));
					run("bundletool", command);
					// app bundles are signed like jar files (the store signs the APKs it creates from the bundle)
					File aab = new File(targetDir, appName+".aab");
					Files.deleteIfExists(aab.toPath());
					List<String> sign = new ArrayList<>();
					sign.add(jdkTool("jarsigner").getAbsolutePath());
					sign.add("-keystore");
					sign.add(keystore.getAbsolutePath());
					sign.addAll(jarsignerPassword("-storepass", keystorePass));
					if(keyPass!=null)
						sign.addAll(jarsignerPassword("-keypass", keyPass));
					sign.addAll(Arrays.asList("-signedjar", aab.getAbsolutePath(), unsigned.getAbsolutePath(), keyAlias));
					System.out.println("Signing app bundle...");
					run("jarsigner", sign);
					System.out.println(String.format("Android app bundle: %1$s (%2$s MB)", aab.getAbsolutePath(), aab.length()/(1024*1024)));
					return aab;
				}
				// assemble with aligned native libraries
				System.out.println("Packing app...");
				File unsigned = work.resolve("unsigned.apk").toFile();
				assemble(archives, unsigned, baseApk, dexDir, resourcesZip, packedLibraries);
				// sign
				File apk = new File(targetDir, appName+".apk");
				Files.deleteIfExists(apk.toPath());
				List<String> sign = java("-jar", apksigner.getAbsolutePath(), "sign", "--ks", keystore.getAbsolutePath(),
										"--ks-key-alias", keyAlias, "--ks-pass", keystorePass, "--v4-signing-enabled", "false");
				if(keyPass!=null) {
					sign.add("--key-pass");
					sign.add(keyPass);
				}
				sign.addAll(Arrays.asList("--out", apk.getAbsolutePath(), unsigned.getAbsolutePath()));
				System.out.println("Signing app...");
				run("apksigner", sign);
				System.out.println(String.format("Android app: %1$s (%2$s MB)", apk.getAbsolutePath(), apk.length()/(1024*1024)));
				return apk;
			}finally {
				deleteRecursively(work);
			}
		}
	}

	// ------------------------------------------------------------------ library selection

	private static boolean isQtBundle(String fileName) {
		return fileName.startsWith("qt-") && fileName.contains(NATIVE_ANDROID) && fileName.endsWith(".jar");
	}

	/**
	 * Bundle key (e.g. qt-lib-quick) equals the name given by --qt-modules. Short names (e.g. quickcontrols2)
	 * name single Qt libraries instead (see {@link #moduleOf(String, String)}), since a bundle may contain many libraries.
	 */
	private static boolean matches(String key, String module) {
		return key.toLowerCase().equals(module);
	}

	private static boolean isRequested(String key, Set<String> requestedModules, Set<String> foundModules) {
		if(requestedModules.contains("all"))
			return true;
		for(String module : requestedModules) {
			if(matches(key, module)) {
				foundModules.add(module);
				return true;
			}
		}
		return false;
	}

	/** Debug bundles for debug apps and release bundles for release apps, if both are available. */
	private static List<File> preferConfiguration(List<File> jars, boolean debug){
		Set<String> names = new HashSet<>();
		Set<String> releaseNamesOfDebugJars = new HashSet<>();
		for(File jar : jars) {
			names.add(jar.getName());
			if(jar.getName().contains("-debug-"))
				releaseNamesOfDebugJars.add(jar.getName().replace("-debug-", "-"));
		}
		List<File> result = new ArrayList<>();
		for(File jar : jars) {
			String name = jar.getName();
			boolean keep;
			if(name.contains("-debug-"))
				keep = debug || !names.contains(name.replace("-debug-", "-"));
			else
				keep = !debug || !releaseNamesOfDebugJars.contains(name);
			if(keep)
				result.add(jar);
		}
		return result;
	}

	private static final String QML_IMPORTS_PREFIX = "qt-project.org/imports/";
	/** Style Qt Quick Controls uses on Android unless the app selects another one. */
	private static final String ANDROID_DEFAULT_STYLE = "QtQuick.Controls.Material";
	private static final Pattern QMLDIR_ENTRY = Pattern.compile(Pattern.quote(QML_IMPORTS_PREFIX)+"(.+)/qmldir");
	private static final Pattern QML_IMPORT = Pattern.compile("^\\s*import\\s+([A-Za-z_]\\w*(?:\\.[A-Za-z_]\\w*)*)");

	/**
	 * Names of the plugins (qml_&lt;uri&gt;_&lt;name&gt;, library lib&lt;name&gt;_&lt;abi&gt;.so) of the QML modules the app uses:
	 * the imports of the .qml files of the inputs and the requested imports, followed through the import, depends and
	 * default import lines of the modules' qmldir files (qt-project.org/imports/&lt;uri path&gt;/qmldir in the jars).
	 * Optional imports (e.g. the Qt Quick Controls styles) are not followed, except the Android default style Material.
	 * The jars containing the qmldir files of the used modules are added to qmlModuleJars.
	 */
	private static List<String> qmlPlugins(Archives archives, List<File> inputs, java.util.Collection<File> commonJars,
			Set<String> requestedImports, Set<File> qmlModuleJars) throws IOException {
		Map<String,File> qmldirs = new HashMap<>();
		List<File> jars = new ArrayList<>();
		for(File input : inputs) {
			if(input.isFile())
				jars.add(input);
		}
		jars.addAll(commonJars);
		Set<String> scannedImports = new LinkedHashSet<>();
		for(File jar : jars) {
			boolean isInput = inputs.contains(jar);
			for(ZipEntry entry : Collections.list(archives.get(jar).entries())) {
				Matcher matcher = QMLDIR_ENTRY.matcher(entry.getName());
				if(matcher.matches()) {
					qmldirs.putIfAbsent(matcher.group(1).replace('/', '.'), jar);
				}else if(isInput && entry.getName().endsWith(".qml")) {
					try(InputStream in = archives.get(jar).getInputStream(entry)){
						scanQmlImports(new String(in.readAllBytes(), StandardCharsets.UTF_8), scannedImports);
					}
				}
			}
		}
		for(File input : inputs) {
			if(input.isDirectory()) {
				List<Path> files;
				try(Stream<Path> stream = Files.walk(input.toPath())){
					files = stream.filter(p->p.toString().endsWith(".qml")).collect(java.util.stream.Collectors.toList());
				}
				for(Path file : files)
					scanQmlImports(new String(Files.readAllBytes(file), StandardCharsets.UTF_8), scannedImports);
			}
		}
		List<String> plugins = new ArrayList<>();
		Set<String> seen = new HashSet<>();
		Deque<String> pending = new ArrayDeque<>(requestedImports);
		pending.addAll(scannedImports);
		while(!pending.isEmpty()) {
			String uri = pending.poll();
			if(!seen.add(uri))
				continue;
			File jar = qmldirs.get(uri);
			if(jar==null) {
				LOGGER.log(requestedImports.contains(uri) ? Level.WARNING : Level.FINE, "QML module "+uri+" not found in the class path or the Qt bundles.");
				continue;
			}
			qmlModuleJars.add(jar);
			ZipFile zip = archives.get(jar);
			String content;
			try(InputStream in = zip.getInputStream(zip.getEntry(QML_IMPORTS_PREFIX+uri.replace('.', '/')+"/qmldir"))){
				content = new String(in.readAllBytes(), StandardCharsets.UTF_8);
			}
			for(String line : content.split("\\r?\\n")) {
				String[] tokens = line.trim().split("\\s+");
				if(tokens.length>=2 && tokens[0].equals("plugin"))
					plugins.add(tokens[1]);
				else if(tokens.length>=3 && tokens[0].equals("optional") && tokens[1].equals("plugin"))
					plugins.add(tokens[2]);
				else if(tokens.length>=2 && (tokens[0].equals("import") || tokens[0].equals("depends")))
					pending.add(tokens[1]);
				else if(tokens.length>=3 && tokens[0].equals("default") && tokens[1].equals("import"))
					pending.add(tokens[2]);
				else if(tokens.length>=3 && tokens[0].equals("optional") && tokens[1].equals("import") && tokens[2].equals(ANDROID_DEFAULT_STYLE))
					pending.add(tokens[2]); // chosen by Qt Quick Controls on Android, without fallback if missing
			}
		}
		if(!seen.isEmpty())
			LOGGER.log(Level.FINE, "QML modules: "+seen);
		return plugins;
	}

	private static void scanQmlImports(String qml, Set<String> imports) {
		for(String line : qml.split("\\r?\\n")) {
			Matcher matcher = QML_IMPORT.matcher(line);
			if(matcher.find())
				imports.add(matcher.group(1));
		}
	}

	/** Qt module of a Qt library name (libQt6QuickControls2_arm64-v8a.so: quickcontrols2), null for other libraries. */
	private static String moduleOf(String libraryName, String abi) {
		Matcher matcher = Pattern.compile("libQt\\d*(.+)_"+Pattern.quote(abi)+"\\.so").matcher(libraryName);
		return matcher.matches() ? matcher.group(1).toLowerCase() : null;
	}

	private static List<String> neededLibraries(Archives archives, Library library) throws IOException {
		if(library.needed==null) {
			try {
				library.needed = ElfDependencies.neededLibraries(archives.read(library));
			}catch(IllegalArgumentException e) {
				LOGGER.warning("Unable to read the dependencies of "+library.entry+" in "+library.jar+": "+e.getMessage());
				library.needed = Collections.emptyList();
			}
		}
		return library.needed;
	}

	/** Adds the libraries needed by the queued libraries, transitively. Missing Qt libraries are collected. */
	private static void resolve(Archives archives, Selection selection, Map<String,Library> providers) throws IOException {
		while(!selection.queue.isEmpty()) {
			Library library = selection.queue.poll();
			for(String needed : neededLibraries(archives, library)) {
				if(selection.names.contains(needed))
					continue;
				Library provider = providers.get(needed);
				if(provider!=null) {
					selection.add(provider);
				}else if(needed.startsWith("libQt")) {
					selection.missing.add(needed);
				}
				// other libraries are provided by the system
			}
		}
	}

	/**
	 * True if all Qt libraries the plugin needs are part of the app: a plugin does not add Qt libraries
	 * (e.g. the image format plugins of QtGui are packed, the QML plugins of QtNetwork only with QtQml).
	 * Other libraries of the bundles (e.g. FFmpeg of the multimedia plugin) are added with the plugin.
	 */
	private static boolean pluginSatisfied(Archives archives, Library plugin, Set<String> names) throws IOException {
		for(String needed : neededLibraries(archives, plugin)) {
			if(!names.contains(needed) && needed.startsWith("libQt"))
				return false;
		}
		return true;
	}

	private static List<String> abis(String platform, Set<String> available) {
		Set<String> result = new LinkedHashSet<>();
		for(String p : platform.split("[,;]")) {
			p = p.trim().toLowerCase();
			if(p.isEmpty())
				continue;
			if(p.equals("android")) {
				if(available.isEmpty())
					throw new Error("No QtJambi native bundle for Android in the class path.");
				result.addAll(available);
				continue;
			}
			String abi = abiOf(p);
			if(abi==null)
				throw new Error("Unknown Android platform: "+p+". Expected android-arm64, android-arm, android-x64 or android-x86");
			result.add(abi);
		}
		return new ArrayList<>(result);
	}

	private static String platformOf(String abi) {
		switch(abi) {
		case "arm64-v8a": return "android-arm64";
		case "armeabi-v7a": return "android-arm";
		case "x86_64": return "android-x64";
		case "x86": return "android-x86";
		default: return "android-"+abi;
		}
	}

	// ------------------------------------------------------------------ Android SDK

	private static File findSdk(String explicit) {
		List<String> candidates = new ArrayList<>();
		if(explicit!=null) {
			candidates.add(explicit);
		}else {
			candidates.add(System.getenv("ANDROID_HOME"));
			candidates.add(System.getenv("ANDROID_SDK_ROOT"));
			String home = System.getProperty("user.home");
			if(WINDOWS && System.getenv("LOCALAPPDATA")!=null)
				candidates.add(System.getenv("LOCALAPPDATA")+File.separator+"Android"+File.separator+"Sdk");
			candidates.add(home+File.separator+"Library"+File.separator+"Android"+File.separator+"sdk");
			candidates.add(home+File.separator+"Android"+File.separator+"Sdk");
		}
		for(String candidate : candidates) {
			if(candidate!=null && !candidate.isEmpty() && new File(candidate, "build-tools").isDirectory())
				return new File(candidate);
		}
		if(explicit!=null)
			throw new Error("No Android SDK with build-tools in "+explicit);
		throw new Error("Android SDK not found. Please install it (e.g. with Android Studio or the command-line tools) and use --android-sdk=<path> or set ANDROID_HOME.");
	}

	private static boolean isUsableBuildTools(File dir) {
		return new File(dir, WINDOWS ? "aapt2.exe" : "aapt2").isFile()
				&& new File(dir, "lib"+File.separator+"d8.jar").isFile()
				&& new File(dir, "lib"+File.separator+"apksigner.jar").isFile();
	}

	private static File findBuildTools(File sdk, String version) {
		File root = new File(sdk, "build-tools");
		if(version!=null) {
			File dir = new File(root, version);
			if(!isUsableBuildTools(dir))
				throw new Error("Android SDK build-tools "+version+" not found or incomplete (aapt2, lib/d8.jar, lib/apksigner.jar) in "+root
								+". Install them with: sdkmanager \"build-tools;"+version+"\"");
			return dir;
		}
		File[] dirs = root.listFiles(File::isDirectory);
		if(dirs!=null) {
			Arrays.sort(dirs, Comparator.comparing((File f)->versionKey(f.getName())).reversed());
			for(File dir : dirs) {
				if(isUsableBuildTools(dir))
					return dir;
			}
		}
		throw new Error("No usable Android SDK build-tools (aapt2, lib/d8.jar, lib/apksigner.jar) in "+root
						+". Install them with: sdkmanager \"build-tools;35.0.0\"");
	}

	private static File findPlatform(File sdk, String platform) {
		File root = new File(sdk, "platforms");
		if(platform!=null) {
			if(!platform.startsWith("android-"))
				platform = "android-"+platform;
			File dir = new File(root, platform);
			if(!new File(dir, "android.jar").isFile())
				throw new Error("Android SDK platform "+platform+" not found in "+root+". Install it with: sdkmanager \"platforms;"+platform+"\"");
			return dir;
		}
		File[] dirs = root.listFiles(f->new File(f, "android.jar").isFile());
		if(dirs!=null && dirs.length>0) {
			Arrays.sort(dirs, Comparator.comparing((File f)->versionKey(f.getName())).reversed());
			return dirs[0];
		}
		throw new Error("No Android SDK platform in "+root+". Install one with: sdkmanager \"platforms;android-35\"");
	}

	/** API level of a platform directory name like android-35, 0 if unknown. */
	private static int apiLevel(String platformName) {
		Matcher matcher = Pattern.compile("android-(\\d+).*").matcher(platformName);
		return matcher.matches() ? Integer.parseInt(matcher.group(1)) : 0;
	}

	/** Sort key of a version like 35.0.0 or 36.0.0-rc1: numeric parts, then releases before pre-releases. */
	private static String versionKey(String name) {
		StringBuilder key = new StringBuilder();
		Matcher matcher = Pattern.compile("\\d+").matcher(name);
		int count = 0;
		while(matcher.find() && count<3) {
			key.append(String.format("%08d", Long.parseLong(matcher.group())));
			++count;
		}
		while(count++<3)
			key.append("00000000");
		key.append(name.contains("-") ? '0' : '1');
		return key.toString();
	}

	/** The user's debug keystore (~/.android/debug.keystore), created like by the Android tools if missing. */
	private static File debugKeystore() throws IOException, InterruptedException {
		File keystore = new File(System.getProperty("user.home"), ".android"+File.separator+"debug.keystore");
		if(!keystore.isFile()) {
			keystore.getParentFile().mkdirs();
			System.out.println("Creating debug keystore "+keystore.getAbsolutePath());
			File keytool = jdkTool("keytool");
			run("keytool", Arrays.asList(keytool.getAbsolutePath(), "-genkeypair", "-keystore", keystore.getAbsolutePath(),
							"-storepass", "android", "-keypass", "android", "-alias", "androiddebugkey", "-keyalg", "RSA",
							"-keysize", "2048", "-validity", "10000", "-dname", "CN=Android Debug,O=Android,C=US"));
		}
		return keystore;
	}

	// ------------------------------------------------------------------ manifest and resources

	private static String manifest(String packageName, int versionCode, String versionName, int minSdk, int targetSdk,
			List<String> permissions, String label, boolean hasIcon, boolean hasRoundIcon, boolean debug, String mainClass) {
		StringBuilder manifest = new StringBuilder();
		manifest.append("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n");
		manifest.append("<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\"\n");
		manifest.append("    package=\"").append(packageName).append("\"\n");
		manifest.append("    android:versionCode=\"").append(versionCode).append("\"\n");
		manifest.append("    android:versionName=\"").append(attribute(versionName)).append("\">\n");
		manifest.append("    <uses-sdk android:minSdkVersion=\"").append(minSdk).append("\" android:targetSdkVersion=\"").append(targetSdk).append("\" />\n");
		for(String permission : permissions)
			manifest.append("    <uses-permission android:name=\"").append(attribute(permission)).append("\" />\n");
		manifest.append("    <application\n");
		manifest.append("        android:name=\"org.qtproject.qt.android.bindings.QtApplication\"\n");
		// a string resource of --android-res (e.g. @string/app_name, translated) stays a reference
		manifest.append("        android:label=\"").append(STRING_REFERENCE.matcher(label).matches() ? label : attribute(label)).append("\"\n");
		if(hasIcon)
			manifest.append("        android:icon=\"@mipmap/ic_launcher\"\n");
		if(hasRoundIcon)
			manifest.append("        android:roundIcon=\"@mipmap/ic_launcher_round\"\n");
		if(debug)
			manifest.append("        android:debuggable=\"true\"\n");
		manifest.append("        android:extractNativeLibs=\"true\"\n");
		manifest.append("        android:hardwareAccelerated=\"true\">\n");
		// main class called by libQtJambi's main()
		manifest.append("        <meta-data android:name=\"qtjambi.main\" android:value=\"").append(attribute(mainClass)).append("\" />\n");
		manifest.append("        <activity\n");
		manifest.append("            android:name=\"org.qtproject.qt.android.bindings.QtActivity\"\n");
		manifest.append("            android:configChanges=\"orientation|uiMode|screenLayout|screenSize|smallestScreenSize|layoutDirection|locale|fontScale|keyboard|keyboardHidden|navigation|mcc|mnc|density\"\n");
		manifest.append("            android:launchMode=\"singleTop\"\n");
		manifest.append("            android:exported=\"true\">\n");
		manifest.append("            <intent-filter>\n");
		manifest.append("                <action android:name=\"android.intent.action.MAIN\" />\n");
		manifest.append("                <category android:name=\"android.intent.category.LAUNCHER\" />\n");
		manifest.append("            </intent-filter>\n");
		manifest.append("            <meta-data android:name=\"android.app.lib_name\" android:value=\"").append(MAIN_LIBRARY).append("\" />\n");
		manifest.append("        </activity>\n");
		manifest.append("    </application>\n");
		manifest.append("</manifest>\n");
		return manifest.toString();
	}

	/** Manifest attribute value: escaped for aapt2 (references, quotes) and XML. */
	private static String attribute(String value) {
		value = value.replace("\\", "\\\\").replace("'", "\\'").replace("\"", "\\\"");
		if(value.startsWith("@") || value.startsWith("?"))
			value = "\\"+value;
		return value.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;");
	}

	/** True if a mipmap directory of the resource directories contains the resource (any file name extension). */
	private static boolean hasMipmap(List<File> resourceDirs, String name) {
		for(File dir : resourceDirs) {
			File[] mipmaps = dir.listFiles(f->f.isDirectory() && (f.getName().equals("mipmap") || f.getName().startsWith("mipmap-")));
			if(mipmaps!=null) {
				for(File mipmap : mipmaps) {
					File[] files = mipmap.listFiles(f->f.isFile() && f.getName().startsWith(name+"."));
					if(files!=null && files.length>0)
						return true;
				}
			}
		}
		return false;
	}

	private static Document parseXml(File file) {
		try {
			DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
			factory.setNamespaceAware(true);
			factory.setExpandEntityReferences(false);
			factory.setFeature("http://apache.org/xml/features/disallow-doctype-decl", true);
			return factory.newDocumentBuilder().parse(file);
		} catch (Exception e) {
			throw new Error("Unable to read "+file.getAbsolutePath()+": "+e.getMessage(), e);
		}
	}

	private static Document parseXml(String xml) {
		try {
			DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
			factory.setNamespaceAware(true);
			return factory.newDocumentBuilder().parse(new org.xml.sax.InputSource(new java.io.StringReader(xml)));
		} catch (Exception e) {
			throw new Error("Unable to parse the generated manifest: "+e.getMessage(), e);
		}
	}

	/** Child elements with the tag name. */
	private static List<Element> children(Element parent, String tagName) {
		List<Element> result = new ArrayList<>();
		NodeList nodes = parent.getChildNodes();
		for(int i=0; i<nodes.getLength(); ++i) {
			Node node = nodes.item(i);
			if(node instanceof Element && tagName.equals(((Element)node).getTagName()))
				result.add((Element)node);
		}
		return result;
	}

	/** The element of the tag name whose android:name is the given name, null if none. */
	private static Element namedChild(Element parent, String tagName, String name) {
		for(Element element : children(parent, tagName)) {
			if(name.equals(element.getAttributeNS(ANDROID_NS, "name")))
				return element;
		}
		return null;
	}

	/** Copies the attributes of source the target does not have. */
	private static void addMissingAttributes(Element target, Element source) {
		NamedNodeMap attributes = source.getAttributes();
		for(int i=0; i<attributes.getLength(); ++i) {
			Node attribute = attributes.item(i);
			if("xmlns".equals(attribute.getPrefix()) || "xmlns".equals(attribute.getNodeName()))
				continue;
			boolean present = attribute.getNamespaceURI()==null ? target.hasAttribute(attribute.getNodeName())
															: target.hasAttributeNS(attribute.getNamespaceURI(), attribute.getLocalName());
			if(!present)
				target.setAttributeNode((org.w3c.dom.Attr)target.getOwnerDocument().importNode(attribute, true));
		}
	}

	/**
	 * The app's manifest (--android-manifest) completed by the generated one: its own values win; added are the
	 * missing attributes of manifest, uses-sdk and application, the missing permissions, the meta-data qtjambi.main,
	 * Qt's activity (with the launcher intent filter if no other activity is launched) and its meta-data android.app.lib_name.
	 */
	private static String mergeManifest(Document user, String generatedXml) {
		Document generated = parseXml(generatedXml);
		Element root = user.getDocumentElement();
		Element generatedRoot = generated.getDocumentElement();
		if(!root.hasAttribute("xmlns:android"))
			root.setAttributeNS("http://www.w3.org/2000/xmlns/", "xmlns:android", ANDROID_NS);
		addMissingAttributes(root, generatedRoot);
		Element generatedApplication = children(generatedRoot, "application").get(0);
		List<Element> applications = children(root, "application");
		Node beforeApplication = applications.isEmpty() ? null : applications.get(0);
		// uses-sdk
		Element generatedSdk = children(generatedRoot, "uses-sdk").get(0);
		List<Element> sdks = children(root, "uses-sdk");
		if(sdks.isEmpty())
			root.insertBefore(user.importNode(generatedSdk, true), beforeApplication);
		else
			addMissingAttributes(sdks.get(0), generatedSdk);
		// permissions
		for(Element permission : children(generatedRoot, "uses-permission")) {
			if(namedChild(root, "uses-permission", permission.getAttributeNS(ANDROID_NS, "name"))==null)
				root.insertBefore(user.importNode(permission, true), beforeApplication);
		}
		// application
		if(applications.isEmpty()) {
			root.appendChild(user.importNode(generatedApplication, true));
		}else {
			Element application = applications.get(0);
			addMissingAttributes(application, generatedApplication);
			if("false".equals(application.getAttributeNS(ANDROID_NS, "extractNativeLibs")))
				LOGGER.warning("The Android manifest sets android:extractNativeLibs=\"false\": QtJambi and Qt need the native libraries extracted.");
			boolean hasMain = namedChild(application, "meta-data", "qtjambi.main")!=null;
			for(Element activity : children(application, "activity")) {
				if(namedChild(activity, "meta-data", "qtjambi.main")!=null)
					hasMain = true;
			}
			if(!hasMain)
				application.insertBefore(user.importNode(namedChild(generatedApplication, "meta-data", "qtjambi.main"), true), application.getFirstChild());
			Element generatedActivity = namedChild(generatedApplication, "activity", QT_ACTIVITY);
			Element activity = namedChild(application, "activity", QT_ACTIVITY);
			if(activity==null) {
				activity = (Element)user.importNode(generatedActivity, true);
				// the launcher starts another activity of the app: Qt's activity without launcher intent filter
				if(hasLauncherActivity(application)) {
					for(Element filter : children(activity, "intent-filter"))
						activity.removeChild(filter);
				}
				application.appendChild(activity);
			}else {
				addMissingAttributes(activity, generatedActivity);
				if(namedChild(activity, "meta-data", "android.app.lib_name")==null)
					activity.appendChild(user.importNode(namedChild(generatedActivity, "meta-data", "android.app.lib_name"), true));
			}
		}
		try {
			Transformer transformer = TransformerFactory.newInstance().newTransformer();
			transformer.setOutputProperty(OutputKeys.ENCODING, "UTF-8");
			java.io.StringWriter writer = new java.io.StringWriter();
			transformer.transform(new DOMSource(user), new StreamResult(writer));
			return writer.toString();
		} catch (Exception e) {
			throw new Error("Unable to write the Android manifest: "+e.getMessage(), e);
		}
	}

	/** True if an activity of the application has the intent filter MAIN/LAUNCHER. */
	private static boolean hasLauncherActivity(Element application) {
		for(String tag : Arrays.asList("activity", "activity-alias")) {
			for(Element activity : children(application, tag)) {
				for(Element filter : children(activity, "intent-filter")) {
					if(namedChild(filter, "action", "android.intent.action.MAIN")!=null
							&& namedChild(filter, "category", "android.intent.category.LAUNCHER")!=null)
						return true;
				}
			}
		}
		return false;
	}

	/**
	 * Settings of Qt's Android loader: only libc++_shared is loaded from Qt's list, QtJambi loads the Qt libraries itself.
	 * Only the ABIs of the app are listed: the loader names the main library by the first listed ABI the device supports.
	 */
	private static String libsXml(List<String> abis) {
		StringBuilder xml = new StringBuilder();
		xml.append("<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<resources>\n    <array name=\"qt_libs\">\n");
		for(String abi : abis)
			xml.append("        <item>").append(abi).append(";c++_shared</item>\n");
		xml.append("    </array>\n");
		xml.append("    <array name=\"bundled_libs\"/>\n");
		xml.append("    <array name=\"load_local_libs\"/>\n");
		xml.append("    <string name=\"bundle_local_qt_libs\">1</string>\n");
		xml.append("    <string name=\"use_local_qt_libs\">1</string>\n");
		xml.append("    <string name=\"static_init_classes\"></string>\n");
		xml.append("</resources>\n");
		return xml.toString();
	}

	// ------------------------------------------------------------------ classes and resources

	private static boolean skipResource(String name) {
		if(name.endsWith("/") || name.endsWith(".class"))
			return true;
		if(name.startsWith("lib/") || name.startsWith("include/") || name.startsWith("META-INF/versions/"))
			return true;
		if(name.equals("META-INF/MANIFEST.MF") || name.equals("META-INF/INDEX.LIST"))
			return true;
		if(name.startsWith("META-INF/")) {
			String ext = name.substring(name.lastIndexOf('.')+1);
			if(ext.equals("SF") || ext.equals("RSA") || ext.equals("DSA") || ext.equals("EC"))
				return true;
		}
		return false;
	}

	/** Collects the classes of all inputs into one jar (for d8) and all other Java resources into a zip. */
	private static final class Merger implements Closeable {
		private final Set<String> classNames = new HashSet<>();
		private final Set<String> resourceNames = new HashSet<>();
		private final Map<String,ByteArrayOutputStream> services = new TreeMap<>();
		private final ZipOutputStream classes;
		private final ZipOutputStream resources;
		private final List<Pattern> excludes;

		Merger(File classesJar, File resourcesZip, List<Pattern> excludes) throws IOException {
			this.excludes = excludes;
			classes = new ZipOutputStream(new BufferedOutputStream(new FileOutputStream(classesJar), 1<<16));
			resources = new ZipOutputStream(new BufferedOutputStream(new FileOutputStream(resourcesZip), 1<<16));
		}

		void add(String name, InputStream in) throws IOException {
			for(Pattern exclude : excludes) {
				if(exclude.matcher(name).matches())
					return;
			}
			if(name.endsWith(".class")) {
				if(name.endsWith("module-info.class") || name.startsWith("META-INF/") || !classNames.add(name))
					return;
				classes.putNextEntry(new ZipEntry(name));
				in.transferTo(classes);
				classes.closeEntry();
			}else if(name.startsWith("META-INF/services/") && !name.endsWith("/")) {
				// service registrations of several jars are concatenated
				ByteArrayOutputStream content = services.computeIfAbsent(name, n->new ByteArrayOutputStream());
				in.transferTo(content);
				content.write('\n');
			}else if(!skipResource(name) && resourceNames.add(name)) {
				resources.putNextEntry(new ZipEntry(name));
				in.transferTo(resources);
				resources.closeEntry();
			}
		}

		@Override
		public void close() throws IOException {
			try {
				for(Map.Entry<String,ByteArrayOutputStream> service : services.entrySet()) {
					resources.putNextEntry(new ZipEntry(service.getKey()));
					resources.write(service.getValue().toByteArray());
					resources.closeEntry();
				}
			}finally {
				try {
					classes.close();
				}finally {
					resources.close();
				}
			}
		}
	}

	private static void merge(List<File> inputs, File classesJar, File resourcesZip, List<Pattern> excludes) throws IOException {
		try(Merger merger = new Merger(classesJar, resourcesZip, excludes)){
			for(File input : inputs) {
				if(input.isDirectory()) {
					Path root = input.toPath();
					List<Path> files;
					try(Stream<Path> stream = Files.walk(root)){
						files = stream.filter(Files::isRegularFile).sorted().collect(java.util.stream.Collectors.toList());
					}
					for(Path file : files) {
						try(InputStream in = Files.newInputStream(file)){
							merger.add(root.relativize(file).toString().replace(File.separatorChar, '/'), in);
						}
					}
				}else {
					try(ZipInputStream in = new ZipInputStream(new BufferedInputStream(Files.newInputStream(input.toPath()), 1<<16))){
						ZipEntry entry;
						while((entry = in.getNextEntry())!=null) {
							if(!entry.isDirectory())
								merger.add(entry.getName(), in);
						}
					}
				}
			}
		}
	}

	// ------------------------------------------------------------------ APK

	/** Output stream counting the written bytes (position in the zip file for the alignment). */
	private static final class CountingOutputStream extends FilterOutputStream {
		long count;
		CountingOutputStream(OutputStream out) {
			super(out);
		}
		@Override
		public void write(int b) throws IOException {
			out.write(b);
			++count;
		}
		@Override
		public void write(byte[] b, int off, int len) throws IOException {
			out.write(b, off, len);
			count += len;
		}
	}

	/** Zip file whose uncompressed entries are aligned (like zipalign) by an alignment extra field (0xD935). */
	private static final class AlignedZip implements Closeable {
		private final CountingOutputStream counter;
		private final ZipOutputStream zip;
		private final Set<String> names = new HashSet<>();

		AlignedZip(File file) throws IOException {
			counter = new CountingOutputStream(new BufferedOutputStream(new FileOutputStream(file), 1<<16));
			zip = new ZipOutputStream(counter);
		}

		boolean add(String name) {
			return names.add(name);
		}

		void putStored(String name, byte[] data, int alignment) throws IOException {
			CRC32 crc = new CRC32();
			crc.update(data);
			ZipEntry entry = new ZipEntry(name);
			entry.setTime(ENTRY_TIME);
			entry.setMethod(ZipEntry.STORED);
			entry.setSize(data.length);
			entry.setCompressedSize(data.length);
			entry.setCrc(crc.getValue());
			// local file header: 30 bytes + name + extra field (4 bytes header, 2 bytes alignment, padding)
			long dataStart = counter.count + 30 + name.getBytes(StandardCharsets.UTF_8).length + 6;
			int padding = (int)((alignment - dataStart % alignment) % alignment);
			byte[] extra = new byte[6+padding];
			extra[0] = (byte)0x35;
			extra[1] = (byte)0xD9;
			extra[2] = (byte)((2+padding) & 0xff);
			extra[3] = (byte)(((2+padding)>>8) & 0xff);
			extra[4] = (byte)(alignment & 0xff);
			extra[5] = (byte)((alignment>>8) & 0xff);
			entry.setExtra(extra);
			zip.putNextEntry(entry);
			zip.write(data);
			zip.closeEntry();
		}

		void putDeflated(String name, InputStream in) throws IOException {
			ZipEntry entry = new ZipEntry(name);
			entry.setTime(ENTRY_TIME);
			zip.putNextEntry(entry);
			in.transferTo(zip);
			zip.closeEntry();
		}

		@Override
		public void close() throws IOException {
			zip.close();
		}
	}

	/** APK: base.apk of aapt2 + classes*.dex + Java resources + lib/&lt;abi&gt;/*.so. */
	private static void assemble(Archives archives, File out, File baseApk, File dexDir, File resourcesZip, Map<String,List<Library>> libraries) throws IOException {
		try(AlignedZip apk = new AlignedZip(out)){
			try(ZipFile base = new ZipFile(baseApk)){
				for(ZipEntry entry : Collections.list(base.entries())) {
					if(entry.isDirectory() || !apk.add(entry.getName()))
						continue;
					try(InputStream in = base.getInputStream(entry)){
						// uncompressed entries stay uncompressed (resources.arsc must be stored for Android 11+)
						if(entry.getMethod()==ZipEntry.STORED)
							apk.putStored(entry.getName(), in.readAllBytes(), DEFAULT_ALIGNMENT);
						else
							apk.putDeflated(entry.getName(), in);
					}
				}
			}
			File[] dexFiles = dexDir.listFiles((d,n)->n.startsWith("classes") && n.endsWith(".dex"));
			if(dexFiles==null || dexFiles.length==0)
				throw new Error("d8 did not create any dex file.");
			Arrays.sort(dexFiles);
			for(File dex : dexFiles) {
				if(apk.add(dex.getName())) {
					try(InputStream in = Files.newInputStream(dex.toPath())){
						apk.putDeflated(dex.getName(), in);
					}
				}
			}
			try(ZipInputStream in = new ZipInputStream(new BufferedInputStream(Files.newInputStream(resourcesZip.toPath()), 1<<16))){
				ZipEntry entry;
				while((entry = in.getNextEntry())!=null) {
					if(apk.add(entry.getName()))
						apk.putDeflated(entry.getName(), in);
				}
			}
			// the app extracts its native libraries at installation (extractNativeLibs): stored compressed
			for(Map.Entry<String,List<Library>> abiLibraries : libraries.entrySet()) {
				for(Library library : abiLibraries.getValue()) {
					String name = "lib/"+abiLibraries.getKey()+"/"+library.name;
					if(apk.add(name)) {
						ZipFile jar = archives.get(library.jar);
						try(InputStream in = jar.getInputStream(jar.getEntry(library.entry))){
							apk.putDeflated(name, in);
						}
					}
				}
			}
		}
	}

	// ------------------------------------------------------------------ app bundle

	/**
	 * Base module of an app bundle (input of bundletool build-bundle): manifest/AndroidManifest.xml, resources.pb and res/
	 * of aapt2 (protobuf format), dex/classes*.dex, root/ (Java resources: the APK's root) and lib/&lt;abi&gt;/*.so.
	 */
	private static void assembleModule(Archives archives, File out, File baseProto, File dexDir, File resourcesZip, Map<String,List<Library>> libraries) throws IOException {
		try(AlignedZip module = new AlignedZip(out)){
			try(ZipFile base = new ZipFile(baseProto)){
				for(ZipEntry entry : Collections.list(base.entries())) {
					if(entry.isDirectory())
						continue;
					String name = entry.getName().equals("AndroidManifest.xml") ? "manifest/AndroidManifest.xml" : entry.getName();
					if(module.add(name)) {
						try(InputStream in = base.getInputStream(entry)){
							module.putDeflated(name, in);
						}
					}
				}
			}
			File[] dexFiles = dexDir.listFiles((d,n)->n.startsWith("classes") && n.endsWith(".dex"));
			if(dexFiles==null || dexFiles.length==0)
				throw new Error("d8 did not create any dex file.");
			Arrays.sort(dexFiles);
			for(File dex : dexFiles) {
				if(module.add("dex/"+dex.getName())) {
					try(InputStream in = Files.newInputStream(dex.toPath())){
						module.putDeflated("dex/"+dex.getName(), in);
					}
				}
			}
			try(ZipInputStream in = new ZipInputStream(new BufferedInputStream(Files.newInputStream(resourcesZip.toPath()), 1<<16))){
				ZipEntry entry;
				while((entry = in.getNextEntry())!=null) {
					if(module.add("root/"+entry.getName()))
						module.putDeflated("root/"+entry.getName(), in);
				}
			}
			for(Map.Entry<String,List<Library>> abiLibraries : libraries.entrySet()) {
				for(Library library : abiLibraries.getValue()) {
					String name = "lib/"+abiLibraries.getKey()+"/"+library.name;
					if(module.add(name)) {
						ZipFile jar = archives.get(library.jar);
						try(InputStream in = jar.getInputStream(jar.getEntry(library.entry))){
							module.putDeflated(name, in);
						}
					}
				}
			}
		}
	}

	/**
	 * Command running bundletool: the given jar (e.g. bundletool-all-&lt;version&gt;.jar), else bundletool found in the
	 * class path of the deployer (Maven artifact com.android.tools.build:bundletool with its dependencies),
	 * run with the deployer's class and module path.
	 */
	private static List<String> bundletool(String jar) {
		if(jar!=null) {
			File file = new File(jar);
			if(!file.isFile())
				throw new Error("Specified bundletool does not exist: "+file.getAbsolutePath());
			return java("-jar", file.getAbsolutePath());
		}
		boolean found = false;
		for(ClassLoader loader : Arrays.asList(AndroidAppGenerator.class.getClassLoader(), Thread.currentThread().getContextClassLoader(), ClassLoader.getSystemClassLoader())) {
			if(loader!=null && loader.getResource(BUNDLETOOL_MAIN.replace('.', '/')+".class")!=null) {
				found = true;
				break;
			}
		}
		if(found) {
			StringBuilder classPath = new StringBuilder();
			for(String property : Arrays.asList("java.class.path", "jdk.module.path")) {
				String value = System.getProperty(property, "");
				if(!value.isEmpty()) {
					if(classPath.length()>0)
						classPath.append(File.pathSeparatorChar);
					classPath.append(value);
				}
			}
			if(classPath.length()>0)
				return java("-cp", classPath.toString(), BUNDLETOOL_MAIN);
		}
		throw new Error("Android App Bundles (--"+FORMAT+"=aab) need bundletool. Please add the Maven dependency com.android.tools.build:bundletool"
				+ " (repository https://maven.google.com) to the deployer's class path or use --"+BUNDLETOOL+"=<bundletool-all.jar>"
				+ " (download: https://github.com/google/bundletool/releases).");
	}

	/** Password option of jarsigner for a password in apksigner syntax (pass:, env:, file:). */
	private static List<String> jarsignerPassword(String option, String password) {
		if(password.startsWith("pass:"))
			return Arrays.asList(option, password.substring(5));
		if(password.startsWith("env:"))
			return Arrays.asList(option+":env", password.substring(4));
		if(password.startsWith("file:"))
			return Arrays.asList(option+":file", password.substring(5));
		return Arrays.asList(option, password);
	}

	/** A tool of the Java installation running the deployer, e.g. jarsigner or keytool. */
	private static File jdkTool(String name) {
		File tool = new File(System.getProperty("java.home"), "bin"+File.separator+(WINDOWS ? name+".exe" : name));
		if(!tool.isFile())
			throw new Error(name+" not found in "+System.getProperty("java.home")+". Please run the deployer with a JDK.");
		return tool;
	}

	// ------------------------------------------------------------------ helpers

	private static List<String> java(String... args){
		List<String> command = new ArrayList<>();
		command.add(new File(System.getProperty("java.home"), "bin"+File.separator+(WINDOWS ? "java.exe" : "java")).getAbsolutePath());
		command.addAll(Arrays.asList(args));
		return command;
	}

	private static void run(String tool, List<String> command) throws IOException, InterruptedException {
		LOGGER.log(Level.FINE, String.join(" ", command));
		Process process = new ProcessBuilder(command).redirectErrorStream(true).start();
		process.getOutputStream().close();
		ByteArrayOutputStream output = new ByteArrayOutputStream();
		try(InputStream in = process.getInputStream()){
			in.transferTo(output);
		}
		int exitCode = process.waitFor();
		String text = output.toString().trim();
		if(exitCode!=0)
			throw new Error(tool+" failed with exit code "+exitCode+(text.isEmpty() ? "" : ":\n"+text));
		if(!text.isEmpty())
			LOGGER.log(Level.FINE, tool+": "+text);
	}

	/** Last value of the option, defaultValue if not set or empty. */
	private static String value(Map<String,List<String>> options, String name, String defaultValue) {
		List<String> values = options.get(name);
		if(values!=null && !values.isEmpty()) {
			String value = values.get(values.size()-1).trim();
			if(!value.isEmpty())
				return value;
		}
		return defaultValue;
	}

	/** All values of a repeatable option, each split at commas. */
	private static List<String> listValues(Map<String,List<String>> options, String name) {
		List<String> result = new ArrayList<>();
		for(String value : options.getOrDefault(name, Collections.emptyList())) {
			for(String item : value.split(",")) {
				item = item.trim();
				if(!item.isEmpty())
					result.add(item);
			}
		}
		return result;
	}

	private static int intValue(Map<String,List<String>> options, String name, int defaultValue) {
		String value = value(options, name, null);
		if(value==null)
			return defaultValue;
		try {
			return Integer.parseInt(value);
		}catch(NumberFormatException e) {
			throw new Error("Invalid number for --"+name+": "+value);
		}
	}

	private static void deleteRecursively(Path path) {
		try(Stream<Path> stream = Files.walk(path)){
			stream.sorted(Comparator.reverseOrder()).forEach(p->p.toFile().delete());
		}catch(IOException e) {
			LOGGER.log(Level.FINE, "Unable to delete "+path, e);
		}
	}
}
