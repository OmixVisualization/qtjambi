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

import static io.qt.qtjambi.deployer.NativeLibraries.isCompatible;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.PrintWriter;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Enumeration;
import java.util.List;
import java.util.Map;
import java.util.jar.JarEntry;
import java.util.jar.JarFile;

import io.qt.core.QCommandLineOption;
import io.qt.core.QCommandLineParser;
import io.qt.core.QStringList;

final class QMLGenerator {
	static void generate(QCommandLineParser parser, String[] args, QCommandLineOption platformOption, QCommandLineOption dirOption, QCommandLineOption classPathOption, QCommandLineOption configurationOption) throws InterruptedException, IOException {
	    QCommandLineOption qmlTargetOption = new QCommandLineOption(QStringList.of("library"), "Java library for qml.", "jar");
	    QCommandLineOption qmlLibraryOption = new QCommandLineOption(QStringList.of("jarimport"), "Path to jarimport library.\nExamples:\n--jarimport=path"+File.separator+"jarimport.dll\n--jarimport=macos"+File.pathSeparator+"path"+File.separator+"jarimport.dylib", "file");
	    QCommandLineOption qmlLibraryLocationOption = new QCommandLineOption(QStringList.of("jarimport-location"), "Directory containing jarimport library", "path");
	    QCommandLineOption qmlNativeLibraryPathOption = new QCommandLineOption(QStringList.of("native-library-path"), "Native library path", "path");
	    
	    parser.addOptions(Arrays.asList(
	    		platformOption,
	    		configurationOption,
	    		qmlTargetOption,
	    		qmlLibraryOption,
	    		qmlLibraryLocationOption,
	    		qmlNativeLibraryPathOption,
	    		dirOption,
	    		classPathOption
			));
		if(args.length==1)
			parser.showHelp();
    	parser.process(new QStringList(args));
		QStringList unusedArguments = new QStringList(parser.positionalArguments());
		
		if(unusedArguments.size()==1)
			throw new Error("QML import library generation, illegal argument: "+unusedArguments.join(", "));
		if(unusedArguments.size()>1)
			throw new Error("QML import library generation, illegal argument: "+unusedArguments.join(", "));
		
		File library = null;
		if(parser.isSet(qmlTargetOption))
			library = new File(parser.value(qmlTargetOption));
		
		String platform = null;
		if(parser.isSet(platformOption))
			platform = parser.value(platformOption);

		List<String> classPaths = new ArrayList<>();
		if(parser.isSet(classPathOption))
			classPaths.addAll(Arrays.asList(parser.value(classPathOption).split(File.pathSeparator)));
		
		List<String> natives = new ArrayList<>();
		if(parser.isSet(qmlNativeLibraryPathOption))
			classPaths.addAll(Arrays.asList(parser.value(qmlNativeLibraryPathOption).split(File.pathSeparator)));
		
		File dir = null;
		if(parser.isSet(dirOption))
			dir = new File(parser.value(dirOption));
		
        Boolean isDebug = null;
        if(parser.isSet(configurationOption))
        	isDebug = "debug".equals(parser.value(configurationOption));
        
        List<Map.Entry<String,URL>> libraries = new ArrayList<>();
        if(parser.isSet(qmlLibraryOption)) {
			libraries.addAll(NativeLibraries.fromOption(parser.value(qmlLibraryOption), "jarimport", "jarimport"));
        }else if(parser.isSet(qmlLibraryLocationOption)) {
            if(isDebug==null){
                throw new Error("Please specify --configuration=debug or --configuration=release prior to --jarimport-location");
            }
			libraries.addAll(NativeLibraries.fromLocation(new File(parser.value(qmlLibraryLocationOption)), "jarimport", isDebug));
        }
        
		if(library==null) {
			throw new Error("Missing qml library. Please use --library=...");
		}
		if(!library.isFile() || !library.getName().endsWith(".jar")) {
			throw new Error("Qml library "+library.getAbsolutePath()+" is not a jar file.");
		}
		if(dir==null) {
			throw new Error("Missing target directory. Please use --dir=...");
		}
		if(dir.isFile()) {
			throw new Error("File not allowed as target directory. Please specify a directory --dir=...");
		}
		if(libraries.isEmpty()) {
			libraries.addAll(NativeLibraries.fromDeploymentSpecs(isDebug, "jarimport"));
		}
		if(libraries.isEmpty()) {
			throw new Error("Missing paths to jarimport library. Please use --jarimport=<path to jarimport library>, --jarimport=<platform>"+File.pathSeparatorChar+"<path to jarimport library> or --jarimport-location=<path> in combination with --configuration=debug/release");
		}
		String packageName = null;
		try (JarFile jarFile = new JarFile(library)) {
			Enumeration<JarEntry> enries = jarFile.entries();
			while (enries.hasMoreElements()) {
				JarEntry entry = (JarEntry) enries.nextElement();
				if(!entry.isDirectory() && entry.getName().endsWith(".class")) {
					int idx = entry.getName().lastIndexOf('/');
					if(idx>=0) {
						packageName = entry.getName();
						packageName = packageName.substring(packageName.startsWith("/") ? 1 : 0, idx);
						break;
					}
				}
			}
		}catch(IOException e) {
			throw new Error("Unable to read jar file.", e);
		}
		if(packageName==null) {
			throw new Error(String.format("Unable to detect package in jar file %1$s.", library.getName()));
		}
		File parentDir = dir;
		dir = new File(dir, "qml"+File.separatorChar+packageName.replace('/', File.separatorChar));
		dir.mkdirs();
		if(dir.isDirectory()) {
			boolean found = false;
			for(Map.Entry<String,URL> entry : libraries) {
				String os = entry.getKey();
				boolean isAndroid = false;
				String family = NativeLibraries.platformFamily(os);
				if(family!=null && (platform==null || isCompatible(platform, os))) {
					File targetLibFile;
					boolean copyDebugInfo;
					String abi = NativeLibraries.androidAbi(family);
					if(abi!=null) {
						File _dir = new File(parentDir, "lib/"+abi);
						_dir.mkdirs();
						targetLibFile = new File(_dir, "libqml_"+packageName.replace('/', '_')+"_jarimport_"+abi+".so");
						isAndroid = true;
						copyDebugInfo = false;
					}else {
						switch(family) {
						case NativeLibraries.WINDOWS:
							if(isDebug==null){
								targetLibFile = new File(dir, "jarimport" + (entry.getValue().toExternalForm().endsWith("d.dll") ? "d.dll" : ".dll"));
							}else{
								targetLibFile = new File(dir, "jarimport" + (isDebug ? "d.dll" : ".dll"));
							}
							copyDebugInfo = Boolean.FALSE.equals(isDebug) || !entry.getValue().toExternalForm().endsWith("d.dll");
							System.gc();
							break;
						case NativeLibraries.MACOS:
							targetLibFile = new File(dir, "libjarimport.dylib");
							copyDebugInfo = Boolean.FALSE.equals(isDebug);
							break;
						case NativeLibraries.LINUX_UNIX:
							targetLibFile = new File(dir, "libjarimport.so");
							copyDebugInfo = Boolean.FALSE.equals(isDebug);
							break;
						default: continue;
						}
					}
                    try(InputStream in = entry.getValue().openStream()){
                    	targetLibFile.getParentFile().mkdirs();
                    	Files.copy(in, targetLibFile.toPath(), StandardCopyOption.REPLACE_EXISTING);
                    	found = true;
					}catch(IOException e) {
                        throw new Error("Unable to write file "+targetLibFile, e);
					}
                    if(copyDebugInfo)
                    	NativeLibraries.copyDebugInfo(family, entry.getValue(), targetLibFile);
				}
				if(found) {
					try{
                    	Files.copy(library.toPath(), new File(dir, library.getName()).toPath(), StandardCopyOption.REPLACE_EXISTING);
					}catch(IOException e) {
                        throw new Error("Unable to write file "+new File(dir, library.getName()), e);
					}
                    if(!classPaths.isEmpty()) {
                    	for(String cp : classPaths) {
                    		if(cp.endsWith(".jar")) {
                        		File jar = new File(cp);
                        		if(jar.exists()) {
                        			try{
        	                        	Files.copy(jar.toPath(), new File(dir, jar.getName()).toPath(), StandardCopyOption.REPLACE_EXISTING);
        							}catch(IOException e) {
        	                            throw new Error("Unable to write file "+new File(dir, jar.getName()), e);
        							}
                        		}
                    		}
                    	}
                    }
                    try(PrintWriter writer = new PrintWriter(new File(dir, "qmldir"), StandardCharsets.UTF_8)){
                    	writer.print("module ");
                    	writer.println(packageName.replace('/', '.'));
                    	if(isAndroid) {
                    		writer.println("plugin qml_"+packageName.replace('/', '_')+"_jarimport");
                    	}else {
                    		writer.println("plugin jarimport");
                    	}
                    	if(!natives.isEmpty()) {
                    		writer.print("librarypath ");
                        	writer.println(new QStringList(natives).join(","));
                    	}
                    }catch(IOException e) {
                        throw new Error("Unable to write file "+new File(dir, "qmldir"), e);
					}
                    System.out.println("Plugin written to "+dir.getAbsolutePath());
				}
			}
		}else {
			throw new Error(String.format("Unable to create directory %1$s.", dir.getAbsolutePath()));
		}
	}
}
