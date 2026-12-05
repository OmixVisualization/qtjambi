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
import java.net.JarURLConnection;
import java.net.URL;
import java.net.URLClassLoader;
import java.net.URLConnection;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.Collections;
import java.util.List;
import java.util.Map;
import java.util.jar.Attributes;
import java.util.jar.JarFile;
import java.util.logging.Level;
import java.util.logging.Logger;

import io.qt.core.QByteArray;
import io.qt.core.QCborMap;
import io.qt.core.QCborValue;
import io.qt.core.QCommandLineOption;
import io.qt.core.QCommandLineParser;
import io.qt.core.QDir;
import io.qt.core.QFile;
import io.qt.core.QIODevice;
import io.qt.core.QJsonDocument;
import io.qt.core.QJsonObject;
import io.qt.core.QJsonParseError.ParseError;
import io.qt.core.QStringList;
import io.qt.core.QTextStream;

final class PluginGenerator {

	private static class PluginClassLoader extends URLClassLoader{
		public PluginClassLoader() {
			super(new URL[0]);
		}
		protected void addURLs(Collection<URL> urls) {
			for(URL url : urls) {
				super.addURL(url);
			}
		}
		protected void addURL(URL url) {
			super.addURL(url);
		}
	}
	
	static void generate(QCommandLineParser parser, String[] args, QCommandLineOption platformOption, QCommandLineOption dirOption, QCommandLineOption classPathOption, QCommandLineOption configurationOption) throws InterruptedException, IOException {
	    QCommandLineOption subdirOption = new QCommandLineOption(QStringList.of("subdir"), "Plugin sub-directory", "subdir");
	    QCommandLineOption pluginIIDOption = new QCommandLineOption(QStringList.of("iid"), "Plugin IID", "iid");
	    QCommandLineOption pluginClassNameOption = new QCommandLineOption(QStringList.of("class-name"), "Class name", "name");
	    QCommandLineOption pluginNameOption = new QCommandLineOption(QStringList.of("plugin-name"), "Plugin name", "name");
	    QCommandLineOption pluginLibraryOption = new QCommandLineOption(QStringList.of("plugin-library"), "Path to QtJambiPlugin library.\nExamples:\n--plugin-library=path"+File.separator+"QtJambiPlugin.dll\n--plugin-library=macos"+File.pathSeparator+"path"+File.separator+"libQtJambiPlugin.dylib", "file");
	    QCommandLineOption pluginLibraryLocationOption = new QCommandLineOption(QStringList.of("plugin-library-location"), "Directory containing QtJambiPlugin library", "path");
	    QCommandLineOption pluginMetaDataOption = new QCommandLineOption(QStringList.of("meta-data"), "Plugin meta data as json code or path to existing json file.", "json|file");
	    QCommandLineOption pluginSourceOption = new QCommandLineOption(QStringList.of("source"), "Generate C++ source project");
		parser.addOptions(Arrays.asList(
				platformOption,
	    		pluginIIDOption,
	    		configurationOption,
	    		pluginClassNameOption,
	    		pluginNameOption,
	    		pluginLibraryOption,
	    		pluginLibraryLocationOption,
	    		pluginMetaDataOption,
	    		pluginSourceOption,
	    		dirOption,
	    		subdirOption,
	    		classPathOption
			));
		
		if(args.length==1)
			parser.showHelp();
    	parser.process(new QStringList(args));

		QStringList unusedArguments = new QStringList(parser.positionalArguments());
		if(unusedArguments.size()==1)
			throw new Error("Qt plugin generation, illegal argument: "+unusedArguments.join(", "));
		if(unusedArguments.size()>1)
			throw new Error("Qt plugin generation, illegal argument: "+unusedArguments.join(", "));
		
		String iid = null;
		if(parser.isSet(pluginIIDOption)) 
			iid = parser.value(pluginIIDOption);
		
		String className = null;
		if(parser.isSet(pluginClassNameOption)) 
			className = parser.value(pluginClassNameOption);
		
		String pluginName = null;
		if(parser.isSet(pluginNameOption)) 
			pluginName = parser.value(pluginNameOption);
		
		File dir = null;
		if(parser.isSet(dirOption))
			dir = new File(parser.value(dirOption));
		else
			throw new Error("Missing target directory. Please use --dir=...");
		
		String subdir = null;
		if(parser.isSet(subdirOption))
			subdir = parser.value(subdirOption);
		
		QJsonObject metaData = null;
		if(parser.isSet(pluginMetaDataOption)) {
			String _metaData = parser.value(pluginMetaDataOption);
			if(_metaData.startsWith("\"") && _metaData.endsWith("\"")) {
				_metaData = _metaData.substring(1, _metaData.length()-2);
			}
			QByteArray data;
			if(_metaData.startsWith("{") && _metaData.endsWith("}")) {
				data = new QByteArray(_metaData.replace("''", "\""));
			}else{
				File file = new File(_metaData);
				if(file.exists()) {
					data = new QByteArray(Files.readAllBytes(file.toPath()));
				}else {
					data = null;
				}
			}
			if(data!=null) {
				QJsonDocument.FromJsonResult result = QJsonDocument.fromJson(data);
				if(result.error.error()==ParseError.NoError && result.document.isObject()) {
					metaData = result.document.object();
				}
			}
		}
		
        Boolean isDebug = null;
        if(parser.isSet(configurationOption))
        	isDebug = "debug".equals(parser.value(configurationOption));
        
		List<String> classPath = new ArrayList<>();
		if(parser.isSet(classPathOption))
			Collections.addAll(classPath, parser.value(classPathOption).split(File.pathSeparator));
		if(classPath.isEmpty())
			throw new Error("Missing classpath. Please use --class-path=...");
		
		String platform = null;
		if(parser.isSet(platformOption))
			platform = parser.value(platformOption);
		
		List<Map.Entry<String,URL>> libraries = new ArrayList<>();
		boolean generateSource = parser.isSet(pluginSourceOption);
		if(parser.isSet(pluginLibraryOption)) {
			libraries.addAll(NativeLibraries.fromOption(parser.value(pluginLibraryOption), "QtJambiPlugin", "plugin-library"));
		}else if(parser.isSet(pluginLibraryLocationOption)) {
            if(isDebug==null){
                throw new Error("Please specify --configuration=debug or --configuration=release prior to --plugin-library-location");
            }
			libraries.addAll(NativeLibraries.fromLocation(new File(parser.value(pluginLibraryLocationOption)), "QtJambiPlugin", isDebug));
		}
        
		if(className==null || metaData==null || pluginName==null) {
			try(JarFile jarFile = new JarFile(new File(classPath.get(0)))){
				Attributes mainAttributes = jarFile.getManifest().getMainAttributes();
				if(metaData==null) {
					String _metaData = mainAttributes.getValue("QtJambi-Plugin-Metadata");
					if(_metaData!=null) {
						QByteArray data = new QByteArray(_metaData.replace("''", "\""));
						QJsonDocument.FromJsonResult result = QJsonDocument.fromJson(data);
						if(result.error.error()==ParseError.NoError && result.document.isObject()) {
							metaData = result.document.object();
						}
					}
				}
				if(className==null) {
					className = mainAttributes.getValue("QtJambi-Plugin-Class");
				}
				if(pluginName==null) {
					pluginName = mainAttributes.getValue("QtJambi-Plugin-Name");
				}
			}
		}
		if(className==null || className.isEmpty())
			throw new Error("Missing class name. Please use --class-name=...");
		if(metaData==null)
			throw new Error("Missing metadata. Please use --meta-data=...");
		
		if(libraries.isEmpty() && !generateSource) {
			libraries.addAll(NativeLibraries.fromDeploymentSpecs(isDebug, "QtJambiPlugin"));
			if(libraries.isEmpty())
				throw new Error("Missing paths to QtJambiPlugin library. Please use --plugin-library=<path to library>, --plugin-library=<platform>"+File.pathSeparatorChar+"<path to library> or --plugin-library-location=<path> in combination with --configuration=debug/release");
		}
		
		if(pluginName==null) {
			if(classPath.size()==1) {
				File file = new File(classPath.get(0));
				String path = file.getName();
				if(path.endsWith(".jar")) {
					pluginName = path.substring(0, path.length()-4);
				}
			}
		}
		if(pluginName==null)
			throw new Error("Missing plugin name. Please use --plugin-name=...");
		
		if(iid==null) {
			//System.out.println("Analyzing IID...");
			//System.out.flush();
			List<URL> urls = new ArrayList<>();
			List<File> libraryPath = new ArrayList<>();
			for(String path : classPath) {
				File file = new File(path);
				if(file.exists()) {
					if(file.isFile() && !file.getName().endsWith(".jar")) {
						libraryPath.add(file.getParentFile());
					}else {
						urls.add(file.toURI().toURL());
					}
				}else {
					throw new Error("Classpath not a file or directory: "+path);
				}
			}
			StringBuilder lp = new StringBuilder(System.getProperty("java.library.path", ""));
			if(!libraryPath.isEmpty()) {
				for(File file : libraryPath) {
					if(lp.length()!=0) {
						lp.append(File.pathSeparator);
					}
					lp.append(file.getAbsolutePath());
				}
				System.setProperty("java.library.path", lp.toString());
			}
			
			Class<?> cls;
			try(PluginClassLoader pluginClassLoader = new PluginClassLoader()){
				pluginClassLoader.addURLs(urls);
				try {
					cls = pluginClassLoader.loadClass(className);
					iid = DeployerUtility.getInterfaceIID(cls);
				} catch (ClassNotFoundException | NoClassDefFoundError e) {
					System.err.println("Loading class "+className+" failed. Trying to extend classpath.");
					URL url = QFile.class.getResource("QFile.class");
					if(url!=null) {
						String path = url.toString();
						int idx = -1;
						File jarFile = null;
						if(path.startsWith("jar:file:") && (idx = path.indexOf("!/")) >= 0) {
							path = path.substring(4, idx);
							try {
								jarFile = new File(Main.createURL(path).toURI());
							} catch (Exception e1) {
								throw new Error("Unable to find class: "+className, e1);
							}
				    	}else {
				    		try {
								URLConnection connection = url.openConnection();
								if(connection instanceof JarURLConnection) {
									jarFile = new File(((JarURLConnection) connection).getJarFile().getName());
								}
							} catch (Throwable e1) {
							}
						}
						if(jarFile!=null) {
							if(jarFile.getParentFile().isDirectory()) {
								for(File other : jarFile.getParentFile().listFiles()) {
									if(other.isFile() && other.getName().startsWith("qtjambi")
											 && !other.getName().endsWith("javadoc.jar")
											 && !other.getName().endsWith("sources.jar")
											 && other.getName().endsWith(".jar")) {
										urls.add(other.toURI().toURL());
									}
								}
							}
							pluginClassLoader.close();
							try(PluginClassLoader pluginClassLoader2 = new PluginClassLoader()){
								pluginClassLoader2.addURLs(urls);
								try {
									cls = pluginClassLoader2.loadClass(className);
									iid = DeployerUtility.getInterfaceIID(cls);
								} catch (Exception e1) {
									throw new Error("Unable to find class: "+className, e1);
								}
							}
						}else {
							System.err.println(url);
							throw new Error("Unable to find class: "+className);
						}
					}else {
						System.err.println(url);
						throw new Error("Unable to find class: "+className);
					}
				}
			}
			if(iid==null) {
				throw new Error("Unable to detect IID from class: "+cls.getName());
			}
		}
		if(iid!=null && className!=null) {
			//System.out.println("Collecting metadata...");
			//System.out.flush();
			QCborMap cborValue = new QCborMap();
			cborValue.setValue(/*QtPluginMetaDataKeys::IID*/ 2, new QCborValue(iid));
			cborValue.setValue(/*QtPluginMetaDataKeys::ClassName*/ 3, new QCborValue(className.replace(".", "::")));
			cborValue.setValue(/*QtPluginMetaDataKeys::MetaData*/ 4, new QCborValue(QCborMap.fromJsonObject(metaData)));
			cborValue.setValue(0x0_CAFE_0L, new QCborValue(pluginName));
			QByteArray cborData = cborValue.toCborValue().toCbor();
			System.gc();
			if(generateSource) {
				File subdirectory = new File(dir, pluginName);
				subdirectory.mkdirs();
				if(classPath.size()==1) {
					File file = new File(classPath.get(0));
					Files.copy(file.toPath(), new File(subdirectory, pluginName+".jar").toPath(), StandardCopyOption.REPLACE_EXISTING);
				}else {
					subdirectory = new File(subdirectory, pluginName);
					subdirectory.mkdirs();
					for (String path : classPath) {
						File target = new File(subdirectory, path);
						target.getParentFile().mkdirs();
						Files.copy(new File(path).toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
					}
				}
				generateSource(dir, subdir, pluginName, cborData);
			}else {
				File subdirectory;
				if(subdir!=null) {
					subdirectory = new File(new File(dir, "plugins"), subdir);
					subdirectory.mkdirs();
				} else
					subdirectory = dir;
				if(classPath.size()==1) {
					File file = new File(classPath.get(0));
					Files.copy(file.toPath(), new File(subdirectory, pluginName+".jar").toPath(), StandardCopyOption.REPLACE_EXISTING);
				}else {
					subdirectory = new File(subdirectory, pluginName);
					subdirectory.mkdirs();
					for (String path : classPath) {
						File target = new File(subdirectory, path);
						target.getParentFile().mkdirs();
						Files.copy(new File(path).toPath(), target.toPath(), StandardCopyOption.REPLACE_EXISTING);
					}
				}
				
				final QByteArray QTMETADATA;
				{
					QCborMap map = new QCborMap();
					map.insert(0xCAFEBABE, QCborValue.fromVariant(new QByteArray(1006, (byte)10)));
					map.insert(0xBABECAFE, QCborValue.fromVariant("END"));
					QTMETADATA = map.toCborValue().toCbor();
				}
				if(cborData.size()>QTMETADATA.size()) {
					throw new Error("Plugin metadata exceeds maximum size of "+QTMETADATA.size()+" byte.");
				}else if(cborData.size()<QTMETADATA.size()) {
					// pad with zeros: resize(long) leaves the new bytes uninitialized,
					// which would write arbitrary process memory into the plugin library
					cborData.resize(QTMETADATA.size(), (byte)0);
				}
				
				for(Map.Entry<String,URL> entry : libraries) {
					String os = entry.getKey();
					String family = NativeLibraries.platformFamily(os);
					if(family!=null && (platform==null || isCompatible(platform, os))) {
						File newFile;
						String abi = NativeLibraries.androidAbi(family);
						if(abi!=null) {
							if(subdir!=null) {
								subdirectory = new File(new File(dir, "lib"), abi);
								subdirectory.mkdirs();
								newFile = new File(subdirectory, "libplugins_" + subdir + "_" + pluginName + "_" + abi + ".so");
							}else {
								newFile = new File(dir, "libplugins_" + dir.getName() + "_" + pluginName + "_" + abi + ".so");
							}
						}else {
							if(subdir!=null) {
								subdirectory = new File(new File(dir, "plugins"), subdir);
								subdirectory.mkdirs();
							} else
								subdirectory = dir;
							switch(family) {
							case NativeLibraries.WINDOWS:
								if(isDebug==null){
									newFile = new File(subdirectory, pluginName + (entry.getValue().toExternalForm().endsWith("d.dll") ? "d.dll" : ".dll"));
								}else{
									newFile = new File(subdirectory, pluginName + (isDebug ? "d.dll" : ".dll"));
								}
								System.gc();
								break;
							case NativeLibraries.MACOS:
								newFile = new File(subdirectory, "lib" + pluginName + ".dylib");
								break;
							case NativeLibraries.LINUX_UNIX:
								newFile = new File(subdirectory, "lib" + pluginName + ".so");
								break;
							default: continue;
							}
						}
	                    try{
							QIODevice device = QIODevice.fromInputStream(entry.getValue().openStream());
                            QByteArray libData = device.readAll();
                            device.close();
                            int idx = (int)libData.indexOf(QTMETADATA);
                            if(idx>0) {
                            	byte[] bytes = libData.toArray();
                            	byte[] cborBytes = cborData.toArray();
                            	while(idx>0) {
                            		System.arraycopy(cborBytes, 0, bytes, idx, cborBytes.length);
                            		idx = (int)libData.indexOf(QTMETADATA, idx+QTMETADATA.size());
                            	}
                            	// Patching invalidates the page hashes of the Mach-O code signature.
                            	// macOS refuses to load such libraries, thus, the hashes have to be recomputed.
                            	if(MachOCodeSignature.isMachO(bytes)) {
                            		try {
	                            		if(MachOCodeSignature.updatePageHashes(bytes)==MachOCodeSignature.Result.UpdatedNeedsResign) {
	                            			Logger.getLogger("io.qt").log(Level.WARNING, "QtJambiPlugin library "+entry.getValue().toExternalForm()+" is not ad-hoc signed. Generated plugin "+newFile.getName()+" needs to be re-signed: codesign --force --sign - "+newFile.getName());
	                            		}
                            		}catch(IllegalArgumentException e) {
                            			throw new Error("Unable to update code signature of "+newFile.getAbsolutePath(), e);
                            		}
                            	}
                            	// Write a new file instead of overwriting the existing one in place:
                            	// macOS caches code signatures per file node.
                            	try {
                            		Files.deleteIfExists(newFile.toPath());
                            		Files.write(newFile.toPath(), bytes);
                            	}catch(IOException e) {
                            		throw new Error("Unable to write file "+newFile.getAbsolutePath(), e);
                            	}
                            }else{
                                throw new Error("Unable to find plugin meta data in file "+entry.getValue().toExternalForm());
                            }
						}catch(IOException e) {
	                        throw new Error("Unable to read file "+entry.getValue().toExternalForm(), e);
						}
					}
				}
			}
		}
	}
	
	private static void generateSource(File dir, String subdir, String pluginName, QByteArray cborData) {
		QDir subdirectory = new QDir(dir.getAbsolutePath());
		subdirectory.mkpath(pluginName);
		subdirectory.cd(pluginName);
		String fileName = subdirectory.absoluteFilePath("plugin.cpp");
		QFile filein = new QFile(":io/qt/qtjambi/deployer/plugin.cpp");
		QFile fileout = new QFile(fileName);
		if(filein.open(QIODevice.OpenModeFlag.ReadOnly)) {
			try {
				if(fileout.open(QIODevice.OpenModeFlag.WriteOnly, QIODevice.OpenModeFlag.Text)) {
					QTextStream s = new QTextStream(fileout);
					try {
						s.append("#include <QtCore/QtPlugin>").endl()
						 .append("#include <QtCore/QPluginLoader>").endl().endl()
						 .append("#define CBOR_DATA \\").endl()
						 .append("    ");
						byte[] data = cborData.toArray();
						for (int i = 0, j = 0; i < data.length; ++i, ++j) {
							byte b = data[i];
							if(Character.isAlphabetic(b)) {
								s.append('\'').append((char)b).append("', ");
							}else {
								String hex = Integer.toHexString(Byte.toUnsignedInt(b));
								while(hex.length()>2 && hex.charAt(0)=='0') {
									hex = hex.substring(1);
								}
								s.append("0x").append(hex).append(", ");
							}
							if(j==7) {
								s.append("\\").endl().append("    ");
								j = 0;
							}
						}
						s.endl().endl().flush();
						QTextStream in = new QTextStream(filein);
						while(!in.atEnd()) {
							s.append(in.readLine()).endl();
						}
						in.dispose();
					}finally {
						s.flush();
						s.dispose();
						fileout.close();
					}
				}else {
					throw new Error("Unable to write file "+fileName);
				}
			}finally {
				filein.close();
			}
		}else {
			throw new Error("Unable to read resource plugin.cpp");
		}
		
		
		fileName = subdirectory.absoluteFilePath("plugin.pro");
		fileout = new QFile(fileName);
		filein = new QFile(":io/qt/qtjambi/deployer/plugin.pro");
		if(filein.open(QIODevice.OpenModeFlag.ReadOnly)) {
			try {
				if(fileout.open(QIODevice.OpenModeFlag.WriteOnly, QIODevice.OpenModeFlag.Text)) {
					QTextStream s = new QTextStream(fileout);
					try {
						if(subdir!=null) {
							s.append("android:TARGET = plugins_").append(subdir).append('_').append(pluginName).endl()
							 .append("else:TARGET = ").append(pluginName).endl();
						}else {
							s.append("TARGET = ").append(pluginName).endl();
						}
						QTextStream in = new QTextStream(filein);
						while(!in.atEnd()) {
							s.append(in.readLine()).endl();
						}
						in.dispose();
					}finally {
						s.flush();
						s.dispose();
						fileout.close();
					}
				}else {
					throw new Error("Unable to write file "+fileName);
				}
			}finally {
				filein.close();
			}
		}else {
			throw new Error("Unable to read resource plugin.pro");
		}
	}
}
