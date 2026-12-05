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

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.net.MalformedURLException;
import java.net.URISyntaxException;
import java.net.URL;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.AbstractMap.SimpleEntry;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.logging.Level;
import java.util.logging.Logger;

import javax.xml.parsers.DocumentBuilder;
import javax.xml.parsers.DocumentBuilderFactory;

import org.w3c.dom.Document;
import org.w3c.dom.Element;
import org.w3c.dom.Node;

/**
 * Shared by {@link PluginGenerator} and {@link QMLGenerator}: locating the native template library
 * (QtJambiPlugin resp. jarimport) per platform, platform names and the Android library naming,
 * and copying the debug information of a library.
 */
final class NativeLibraries {
	static final String WINDOWS = "windows";
	static final String MACOS = "macos";
	static final String LINUX_UNIX = "linux_unix";

	private NativeLibraries() {}

	/**
	 * Platform family of a platform name: windows, macos, linux_unix (incl. BSD and Solaris)
	 * or the Android platform itself (android-x64, android-x86, android-arm64, android-arm).
	 * Returns null for unknown platforms.
	 */
	static String platformFamily(String os) {
		if(os==null)
			return null;
		String _os = os.toLowerCase();
		if(_os.contains("bsd-") || _os.startsWith("solaris-") || _os.startsWith("linux-"))
			return LINUX_UNIX;
		if(_os.startsWith("windows-"))
			return WINDOWS;
		switch(_os) {
		case "win32":
		case "win64":
		case "windows":
			return WINDOWS;
		case "macos":
		case "osx":
			return MACOS;
		case "linux_unix":
		case "linux":
		case "linux32":
		case "linux64":
			return LINUX_UNIX;
		case "android-x64":
		case "android-x86":
		case "android-arm64":
		case "android-arm":
			return _os;
		default:
			return null;
		}
	}

	/**
	 * Android ABI of an Android platform (android-x64 to x86_64 etc.), null for other platforms.
	 */
	static String androidAbi(String family) {
		if(family==null)
			return null;
		switch(family) {
		case "android-x64": return "x86_64";
		case "android-x86": return "x86";
		case "android-arm64": return "arm64-v8a";
		case "android-arm": return "armeabi-v7a";
		default: return null;
		}
	}

	private static final String[] ANDROID_PLATFORMS = {"android-x64", "android-x86", "android-arm64", "android-arm"};

	static boolean isCompatible(String platform, String os) {
		os = os.toLowerCase();
		platform = platform.toLowerCase();
		if(platform.startsWith(os)) {
			return true;
		}else if(os.equals(LINUX_UNIX)){
			if(platform.contains("bsd-") || platform.startsWith("solaris-") || platform.startsWith("linux-")) {
				return true;
			}
		}else if(platform.equals(LINUX_UNIX)){
			if(os.contains("bsd-") || os.startsWith("solaris-") || os.startsWith("linux-")) {
				return true;
			}
		}
		return false;
	}

	/**
	 * Platform of a library file derived from its name, null if unknown.
	 */
	private static String platformOfFileName(String fileName) {
		if(fileName.endsWith(".dll"))
			return WINDOWS;
		if(fileName.endsWith(".dylib"))
			return MACOS;
		for(String android : ANDROID_PLATFORMS) {
			if(fileName.endsWith("_"+androidAbi(android)+".so"))
				return android;
		}
		if(fileName.endsWith(".so"))
			return LINUX_UNIX;
		return null;
	}

	/**
	 * Library given by command line option: {@code <platform><path separator><path>} or {@code <path>}
	 * with the platform derived from the file name.
	 */
	static List<Map.Entry<String,URL>> fromOption(String value, String libraryName, String optionName) throws MalformedURLException {
		List<Map.Entry<String,URL>> libraries = new ArrayList<>();
		String[] libinfo = value.split(File.pathSeparator);
		if(libinfo.length==2){
			File libFile = new File(libinfo[1]);
			if(!libFile.isFile())
				throw new Error("Specified "+libraryName+" library does not exist: "+libinfo[1]);
			libraries.add(new SimpleEntry<>(libinfo[0], libFile.toURI().toURL()));
		}else {
			String os = platformOfFileName(libinfo[0]);
			if(os==null)
				throw new Error("Unable to determine platform for library "+libinfo[0]+". Please use --"+optionName+"=<platform>"+File.pathSeparatorChar+"<path to "+libraryName+" library>");
			File libFile = new File(libinfo[0]);
			if(!libFile.isFile())
				throw new Error("Specified "+libraryName+" library does not exist: "+libinfo[0]);
			libraries.add(new SimpleEntry<>(os, libFile.toURI().toURL()));
		}
		return libraries;
	}

	/**
	 * File names of library {@code baseName} for the given platform, preferred name first.
	 * Debug libraries fall back to the release names where the build does not use a debug suffix.
	 */
	private static String[] candidateNames(String family, String baseName, boolean isDebug) {
		String abi = androidAbi(family);
		if(abi!=null) {
			return isDebug
					? new String[]{"lib"+baseName+"_debug_"+abi+".so", "lib"+baseName+"_"+abi+".so"}
					: new String[]{"lib"+baseName+"_"+abi+".so"};
		}
		switch(family) {
		case WINDOWS:
			return new String[]{baseName+(isDebug ? "d.dll" : ".dll")};
		case MACOS:
			return isDebug
					? new String[]{"lib"+baseName+"_debug.dylib", "lib"+baseName+".dylib"}
					: new String[]{"lib"+baseName+".dylib"};
		case LINUX_UNIX:
			return isDebug
					? new String[]{"lib"+baseName+"_debug.so", "lib"+baseName+".so"}
					: new String[]{"lib"+baseName+".so"};
		default:
			return new String[0];
		}
	}

	/**
	 * Libraries {@code baseName} of all platforms found in directory {@code location}, at most one per platform.
	 */
	static List<Map.Entry<String,URL>> fromLocation(File location, String baseName, boolean isDebug) throws MalformedURLException {
		List<Map.Entry<String,URL>> libraries = new ArrayList<>();
		if(location.isDirectory()) {
			List<String> families = new ArrayList<>();
			families.add(WINDOWS);
			families.add(MACOS);
			for(String android : ANDROID_PLATFORMS)
				families.add(android);
			families.add(LINUX_UNIX);
			for(String family : families) {
				for(String name : candidateNames(family, baseName, isDebug)) {
					File libFile = new File(location, name);
					if(libFile.isFile()) {
						libraries.add(new SimpleEntry<>(family, libFile.toURI().toURL()));
						break;
					}
				}
			}
		}
		return libraries;
	}

	/**
	 * Libraries whose name contains {@code nameFragment} listed in the deployment specifications (META-INF/qtjambi-utilities.xml)
	 * of the available native bundles, restricted to the given configuration if {@code isDebug} is not null.
	 */
	static List<Map.Entry<String,URL>> fromDeploymentSpecs(Boolean isDebug, String nameFragment) throws MalformedURLException {
		List<Map.Entry<String,URL>> libraries = new ArrayList<>();
		Enumeration<URL> specsFound = Main.findSpecs();
		Set<URL> specsUrls = new HashSet<>();
		while (specsFound.hasMoreElements()) {
			URL url = specsFound.nextElement();
			if(!specsUrls.add(url))
				continue;
			if (!url.getProtocol().equals("jar"))
				continue;
			String eform = url.toExternalForm();
			int end = eform.indexOf("!/", 4);
			if (end == -1)
				continue;
			try {
				Document doc;
				try(InputStream inStream = url.openStream()){
					DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
					factory.setValidating(false);
					DocumentBuilder builder = factory.newDocumentBuilder();
					doc = builder.parse(inStream);
				}
				String system = doc.getDocumentElement().getAttribute("system");
				String configuration = doc.getDocumentElement().getAttribute("configuration");
				if(isDebug==null || isDebug.booleanValue()=="debug".equals(configuration)) {
					for(int i=0; i<doc.getDocumentElement().getChildNodes().getLength(); ++i) {
						Node child = doc.getDocumentElement().getChildNodes().item(i);
						if(child instanceof Element && child.getNodeName().equals("library")) {
							String library = ((Element)child).getAttribute("name");
							if(library.contains(nameFragment)) {
								libraries.add(new SimpleEntry<>(system, Main.createURL(eform.substring(0, end+2)+library)));
							}
						}
					}
				}
			}catch (Exception e) {
				Logger.getLogger("io.qt").log(Level.WARNING, "", e);
			}
		}
		return libraries;
	}

	private static void copy(URL source, File target) {
		try(InputStream in = source.openStream()){
			target.getParentFile().mkdirs();
			Files.copy(in, target.toPath(), StandardCopyOption.REPLACE_EXISTING);
		}catch(IOException e) {
		}
	}

	private static boolean exists(URL url) {
		try(InputStream s = url.openStream()){
			return true;
		}catch(IOException e) {
			return false;
		}
	}

	/**
	 * Debug info jar belonging to the native bundle jar (URL without "jar:" prefix), null if not available.
	 */
	private static String debuginfoJar(String nativeJarURL) {
		try {
			String debuginfo = nativeJarURL.replace("-native-", "-debuginfo-");
			if(new File(Main.createURL(debuginfo).toURI()).exists())
				return debuginfo;
			debuginfo = debuginfo.replace("/native/", "/debuginfo/");
			if(new File(Main.createURL(debuginfo).toURI()).exists())
				return debuginfo;
		} catch (MalformedURLException | URISyntaxException | IllegalArgumentException e) {
		}
		return null;
	}

	/**
	 * Copies the debug information of the library {@code source} next to its copy {@code targetLibFile}:
	 * pdb or .dll.debug on Windows, dSYM bundle on macOS, .debug on Linux.
	 * The debug information is taken from beside a library file or, for a library in a native bundle,
	 * from the corresponding debuginfo bundle. Missing debug information is ignored.
	 */
	static void copyDebugInfo(String family, URL source, File targetLibFile) {
		String targetName = targetLibFile.getName();
		File targetDir = targetLibFile.getParentFile();
		try {
			switch(source.getProtocol()) {
			case "file": {
				File rfile = new File(source.toURI());
				switch(family) {
				case WINDOWS:
					if(rfile.getName().endsWith(".dll")) {
						File dfile = new File(rfile.getParentFile(), rfile.getName().substring(0, rfile.getName().length()-3) + "pdb");
						if(dfile.exists()) {
							copy(dfile.toURI().toURL(), new File(targetDir, targetName.substring(0, targetName.length()-3)+"pdb"));
						}else {
							dfile = new File(rfile.getAbsolutePath()+".debug");
							if(dfile.exists())
								copy(dfile.toURI().toURL(), new File(targetDir, targetName+".debug"));
						}
					}
					break;
				case MACOS: {
					File dfile = new File(rfile.getAbsolutePath()+".dSYM/Contents/Resources/DWARF/"+rfile.getName());
					if(dfile.exists())
						copy(dfile.toURI().toURL(), new File(targetDir, targetName+".dSYM/Contents/Resources/DWARF/"+targetName));
					dfile = new File(rfile.getAbsolutePath()+".dSYM/Contents/Info.plist");
					if(dfile.exists())
						copy(dfile.toURI().toURL(), new File(targetDir, targetName+".dSYM/Contents/Info.plist"));
					break;
				}
				case LINUX_UNIX: {
					File dfile = new File(rfile.getAbsolutePath()+".debug");
					if(dfile.exists())
						copy(dfile.toURI().toURL(), new File(targetDir, targetName+".debug"));
					break;
				}
				default: break;
				}
				break;
			}
			case "jar": {
				String path = source.toString();
				int idx = path.indexOf("!/");
				if(idx<=0)
					break;
				String debuginfoJar = debuginfoJar(path.substring(4, idx));
				if(debuginfoJar==null)
					break;
				// entry path including the leading "!/"
				String filePath = path.substring(idx);
				String sourceName = filePath.substring(filePath.lastIndexOf('/')+1);
				switch(family) {
				case WINDOWS:
					if(path.endsWith(".dll") || path.endsWith(".exe")) {
						URL pdb = Main.createURL("jar:"+debuginfoJar+filePath.substring(0, filePath.length()-3)+"pdb");
						if(exists(pdb)) {
							copy(pdb, new File(targetDir, targetName.substring(0, targetName.length()-3)+"pdb"));
						}else {
							URL debug = Main.createURL("jar:"+debuginfoJar+filePath+".debug");
							if(exists(debug))
								copy(debug, new File(targetDir, targetName+".debug"));
						}
					}
					break;
				case MACOS: {
					URL dwarf = Main.createURL("jar:"+debuginfoJar+filePath+".dSYM/Contents/Resources/DWARF/"+sourceName);
					if(exists(dwarf))
						copy(dwarf, new File(targetDir, targetName+".dSYM/Contents/Resources/DWARF/"+targetName));
					URL plist = Main.createURL("jar:"+debuginfoJar+filePath+".dSYM/Contents/Info.plist");
					if(exists(plist))
						copy(plist, new File(targetDir, targetName+".dSYM/Contents/Info.plist"));
					break;
				}
				case LINUX_UNIX: {
					URL debug = Main.createURL("jar:"+debuginfoJar+filePath+".debug");
					if(exists(debug))
						copy(debug, new File(targetDir, targetName+".debug"));
					break;
				}
				default: break;
				}
				break;
			}
			default: break;
			}
		} catch (URISyntaxException | MalformedURLException e) {
		}
	}
}
