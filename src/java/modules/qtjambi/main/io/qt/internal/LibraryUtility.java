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

package io.qt.internal;

import java.io.*;
import java.net.*;
import java.nio.*;
import java.nio.charset.*;
import java.nio.file.*;
import java.util.*;
import java.util.concurrent.*;
import java.util.concurrent.atomic.*;
import java.util.function.*;
import java.util.logging.*;
import java.util.prefs.*;
import java.util.zip.*;
import javax.xml.parsers.*;

import org.w3c.dom.Document;
import org.xml.sax.*;
import io.qt.*;
import io.qt.QtUtilities.*;
import io.qt.core.*;
import io.qt.internal.LibraryBundle.*;

/**
 * @hidden
 */
final class LibraryUtility {
	
	private final static Logger logger = Logger.getLogger("io.qt.internal");
	
	enum Architecture{
		x86,
		x86_64,
		arm,
		arm64,
		sparc,
		mips,
		mips64;
		
	    static Architecture decideArchitecture() {
	    	String arch = System.getProperty("os.arch").toLowerCase();
	    	switch(arch) {
	    	case "arm":
	    	case "armv":
	    	case "armv6":
	    	case "armv7":
	    	case "arm32":
	    		return arm;
	    	case "arm64":
	    	case "aarch64":
	    		return arm64;
	    	case "x86_64":
	    	case "x64":
	    	case "amd64":
	    		return x86_64;
	    	case "i386":
	    	case "x86":
	    		return x86;
        	case "sparc":
        		return sparc;
        	case "mips":
        		return mips;
        	case "mips64":
        		return mips64;
	    	default:
	    		// 64 bit ARM first; then 32 bit ARM, e.g. armv7l, or armv8l for a 32 bit process on a 64 bit
	    		// ARM core or in the ARM translation of an x86 Android emulator
	    		if(arch.startsWith("aarch64") || arch.startsWith("arm64"))
	    			return arm64;
	    		else if(arch.startsWith("arm"))
	    			return arm;
	    		else
	    			return x86;
	    	}
	    }
	}
	
	enum OperatingSystem {
	    Windows,
	    MacOS,
	    Linux,
	    Android,
	    IOS,
	    FreeBSD,
	    NetBSD,
	    OpenBSD,
	    Solaris
	    ;
		final boolean isAndroid() {
			return this==Android;
		}
		final boolean isUnixLike() {
			switch (this) {
			case FreeBSD:
			case NetBSD:
			case OpenBSD:
			case Solaris:
			case Linux:
				return true;
			default:
				return false;
			}
		}

	    static OperatingSystem decideOperatingSystem() {
	        String osName = System.getProperty("os.name").toLowerCase();
	        if (osName.startsWith("windows")) return Windows;
	        else if (osName.startsWith("mac")) return MacOS;
	        else if (osName.startsWith("ios")) return IOS;
	        else if (osName.startsWith("freebsd")) return FreeBSD;
	        else if (osName.startsWith("netbsd")) return NetBSD;
	        else if (osName.startsWith("openbsd")) return OpenBSD;
	        else if (osName.startsWith("solaris") || osName.startsWith("sunos")) return Solaris;
	        else if (osName.startsWith("linux")) {
	        	if(System.getProperty("java.runtime.name").toLowerCase().startsWith("android"))
	        		return OperatingSystem.Android;
	        	else 
	        		return OperatingSystem.Linux;
	        }
	        return OperatingSystem.Linux;
	    }
	}
	
	private LibraryUtility() { throw new RuntimeException();}
	
	static final String DEPLOY_XML = "META-INF/qtjambi-deployment.xml";
	static final String DEPLOY_XML_IN_JAR = "!/"+DEPLOY_XML;
	
	public static final String ICU_VERSION;
    public static final String LIBINFIX;
    private static final List<String> systemLibrariesList;
    private static final List<String> jniLibdirBeforeList;
    private static final List<String> jniLibdirList;
    private static Boolean isMinGWBuilt = null;
    
	static final OperatingSystem operatingSystem = OperatingSystem.decideOperatingSystem();
	static final Architecture architecture = Architecture.decideArchitecture();
    static final String osArchName;
    
    private static LibraryBundle.Configuration configuration = null;
    private static File qtJambiLibraryPath = null;
    private static File qtLibraryPath = null;
	private static Boolean dontUseQtJambiFrameworks = operatingSystem==OperatingSystem.MacOS ? null : Boolean.FALSE;
	private static Boolean dontUseQtFrameworks = operatingSystem==OperatingSystem.MacOS ? null : Boolean.FALSE;
    
    private static boolean dontSearchDeploymentSpec = false;
    private static final boolean useStaticLibs = operatingSystem==OperatingSystem.IOS 
    											 || Boolean.getBoolean("io.qt.staticlibs");
    private static final boolean debugInfoDeployment = Boolean.getBoolean("io.qt.provide-debuginfo");
    private static final boolean noNativeDeployment = Boolean.getBoolean("io.qt.no-native-deployment") 
    		|| Boolean.getBoolean("qtjambi.no-native-deployment")
    		|| Boolean.getBoolean("io.qt.no-deployment-spec") 
    		|| Boolean.getBoolean("qtjambi.no-deployment-spec")
    		|| operatingSystem==OperatingSystem.Android
    		|| useStaticLibs;
    private static final Set<URL> loadedNativeDeploymentUrls = new HashSet<>();
    private static final List<LibraryBundle> nativeDeployments = new ArrayList<>();

    private static final File jambiDeploymentDir;
    /**
     * true for persistent deployments (io.qt.deploymentdir=user, common or a path):
     * every native bundle is extracted to a subdirectory named after its content
     * (see {@link #contentKey(URL)}), and files are written atomically.
     * Deliberately without initializer: it is assigned in the static initializer below.
     */
    private static boolean contentAddressedDeployment;
    private static File contentAddressedQtDir;
    private static final Set<File> usedContentDirs = new HashSet<>();
    // declared before the static initializer, which uses it via userCacheDirectory
    private static final Set<File> restrictedDirs = new HashSet<>();
    private static final File jambiSourcesDir;
    private static final File jambiHeadersDir;
    private static final File jambiJarDir;
    private static final boolean isMavenRepo, isGradleCache, isNativeSubdir, isDebuginfoSubdir;
    private static final List<Library> pluginLibraries = Collections.synchronizedList(new ArrayList<>());

    private static final boolean deleteTmpDeployment;
    
    private static final Map<String,List<String>> javaLibraryPaths = Collections.synchronizedMap(new TreeMap<>());
    private static final Map<String,List<String>> ldLibraryPaths = Collections.synchronizedMap(new TreeMap<>());
    private static final Map<String,List<String>> javaLibraryPathOverrides = Collections.synchronizedMap(new TreeMap<>());
    
    private static final AtomicBoolean isQmlLoaded = new AtomicBoolean(false);

    /**
     * Extraction mode of the software OpenGL library (opengl32sw.dll, Windows only).
     * Qt loads it only when an OpenGL context has to fall back to software rendering.
     * <ul>
     * <li>eager: extract together with Qt6Gui (behavior until QtJambi 6.12.1)</li>
     * <li>async (default): extract in a background thread; loading QtOpenGL waits for it</li>
     * <li>lazy: extract when QtOpenGL is loaded</li>
     * </ul>
     * QT_OPENGL=software or QT_OPENGL_DLL=opengl32sw select eager mode.
     */
    private static final String softwareOpenGLMode;
    static {
    	String mode = System.getProperty("io.qt.software-opengl", "async").trim().toLowerCase();
    	if("software".equalsIgnoreCase(System.getenv("QT_OPENGL"))
    			|| "opengl32sw".equalsIgnoreCase(System.getenv("QT_OPENGL_DLL"))) {
    		mode = "eager";
    	}
    	switch(mode) {
    	case "eager":
    	case "lazy":
    		break;
    	default:
    		mode = "async";
    		break;
    	}
    	softwareOpenGLMode = mode;
    }
    private static volatile FutureTask<Void> softwareOpenGLExtraction;

    private static class LibVersion{
        LibVersion(int qtMajorVersion, int qtMinorVersion, int qtJambiPatch) {
			this.qtMajorVersion = qtMajorVersion;
			this.qtMinorVersion = qtMinorVersion;
			this.qtJambiPatch = qtJambiPatch;
		}
		final int qtMajorVersion;
        final int qtMinorVersion;
        final int qtJambiPatch;
    }
    private static final Map<Class<?>,LibVersion> qtJambiVersionsByClass = Collections.synchronizedMap(new HashMap<>());
    
    private static final Set<String> loadedLibraries = Collections.synchronizedSet(new TreeSet<>());
    
	private static BiConsumer<Class<?>, String> libraryLoader;
	
	// set by LibraryExtractor before any QtJambi class is initialized: extract libraries but never load them
	static boolean dontLoadLibraries = Boolean.getBoolean("io.qt.internal.extract-only");
    
    static {
    	libraryLoader = (callerClass, lib) -> {
    		synchronized(LibraryUtility.class) {
				boolean found = false;
    			try {
					if(operatingSystem==OperatingSystem.Android) {
						@SuppressWarnings({ "rawtypes", "unchecked" })
			    		QDeclarableSignals.Signal2<String, ClassLoader> loadLibrary = new QDeclarableSignals.Signal2(String.class, ClassLoader.class);
						QMetaObject.Connection connection = loadLibrary.connect(Runtime.getRuntime(), "load(String, ClassLoader)");
						if(connection.isConnected()) {
							libraryLoader = (_callerClass, _lib)->loadLibrary.emit(_lib, _callerClass.getClassLoader());
							found = true;
						}
					}else {
						@SuppressWarnings({ "rawtypes", "unchecked" })
			    		QDeclarableSignals.Signal2<Class<?>, String> loadLibrary = new QDeclarableSignals.Signal2(Class.class, String.class);
						QMetaObject.Connection connection = loadLibrary.connect(Runtime.getRuntime(), "load0(Class, String)");
						if(connection.isConnected()) {
							libraryLoader = loadLibrary::emit;
							found = true;
						}
					}
				} catch (QNoSuchSlotException e) {
				}
    			if(!found)
    				libraryLoader = (_callerClass, _lib)->Runtime.getRuntime().load(_lib);
    		}
    		libraryLoader.accept(callerClass, lib);
    	};
    	
        String icuVersion = null;
        String libInfix = null;
        List<String> systemLibraries = null;
        List<String> jniLibdirsPrepended = null;
        List<String> jniLibdirs = null;
        boolean isProcessTmpDeploymentDir = false;
        try {
            libInfix = QtJambi_LibraryUtilities.properties.getProperty("qtjambi.libinfix");
            if(QtJambi_LibraryUtilities.qtMajorVersion>6 || (Integer.compare(QtJambi_LibraryUtilities.qtMajorVersion, 6)==0 && QtJambi_LibraryUtilities.qtMinorVersion>=7)) {
            	icuVersion = QtJambi_LibraryUtilities.properties.getProperty("qtjambi.icu.version", "73.2");
            }else {
            	icuVersion = QtJambi_LibraryUtilities.properties.getProperty("qtjambi.icu.version", "56.1");
            }
            
            SortedMap<String,String> tmpSystemLibrariesMap = new TreeMap<String,String>();
            SortedMap<String,String> tmpJniLibdirBeforeMap = new TreeMap<String,String>();
            SortedMap<String,String> tmpJniLibdirMap = new TreeMap<String,String>();
            Enumeration<? extends Object> e = QtJambi_LibraryUtilities.properties.propertyNames();
            while (e.hasMoreElements()) {
                String key = (String) e.nextElement();
                String value = QtJambi_LibraryUtilities.properties.getProperty(key);
                if (key.equals("qtjambi.system.libraries") || key.startsWith("qtjambi.system.libraries.")) {
                    tmpSystemLibrariesMap.put(key, value);
                } else if(key.equals("qtjambi.jni.libdir.before") || key.startsWith("qtjambi.jni.libdir.before.")) {
                    tmpJniLibdirBeforeMap.put(key, value);
                } else if(key.equals("qtjambi.jni.libdir") || key.startsWith("qtjambi.jni.libdir.")) {
                   tmpJniLibdirMap.put(key, value);
                }
            }
            // Map will automatically sort the lists { "", ".0", ".01", ".1", ".10", ".2", ".A", ".a" }
            systemLibraries = new ArrayList<String>();
            for (String v : tmpSystemLibrariesMap.values())
                systemLibraries.add(v);

            if (systemLibraries.size() > 0)
                systemLibraries = resolveSystemLibraries(systemLibraries);
            else
                systemLibraries = null;

            jniLibdirsPrepended = new ArrayList<String>();
            for (String v : tmpJniLibdirBeforeMap.values())
                jniLibdirsPrepended.add(v);

            if (jniLibdirsPrepended.size() > 0)
                jniLibdirsPrepended = Collections.unmodifiableList(jniLibdirsPrepended);
            else
                jniLibdirsPrepended = null;

            jniLibdirs = new ArrayList<String>();
            for (String v : tmpJniLibdirMap.values())
                jniLibdirs.add(v);

            if (jniLibdirs.size() > 0)
                jniLibdirs = Collections.unmodifiableList(jniLibdirs);
            else
                jniLibdirs = null;
        } catch(Throwable e) {
            logger.log(java.util.logging.Level.SEVERE, "", e);
        }finally {
        	ICU_VERSION = icuVersion;
            systemLibrariesList = systemLibraries!=null ? Collections.unmodifiableList(systemLibraries) : Collections.emptyList();
            jniLibdirBeforeList = jniLibdirsPrepended!=null ? Collections.unmodifiableList(jniLibdirsPrepended) : Collections.emptyList();
            jniLibdirList = jniLibdirs!=null ? Collections.unmodifiableList(jniLibdirs) : Collections.emptyList();
            LIBINFIX = libInfix;
        }

        boolean isOSNameSpecified = false;
        String _osArchName;
        switch (operatingSystem) {
        case MacOS:
        case IOS:
            _osArchName = operatingSystem.name().toLowerCase();
            break;
        default:
        	switch(architecture) {
        	case x86_64:
        		_osArchName = operatingSystem.name().toLowerCase()+"-x64"; 
        		switch (operatingSystem) {
                case Windows:
    	            	if((isOSNameSpecified = System.getProperty("qtjambi.osname", "").endsWith("mingw-x64")))
    	            		_osArchName = System.getProperty("qtjambi.osname", "");
    	            break;
    	            default:
                }
        		break;
        	default:
        		_osArchName = operatingSystem.name().toLowerCase()+"-"+architecture.name().toLowerCase(); break;
        	}
            break;
        }
        
        if(operatingSystem!=OperatingSystem.Android) {
	        try{
	        	Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
	        	cleanupRegisteredTempDeployments(preferences);
	        }catch(Throwable t) {}
        }
        try {
	        boolean loadQtJambiFromLibraryPath = noNativeDeployment;
	        boolean loadQtFromLibraryPath = loadQtJambiFromLibraryPath;
	        File jambiLibraryDir = null;
	        if(!loadQtJambiFromLibraryPath){
	            List<String> libraryPaths = new ArrayList<>();
	            if (System.getProperties().containsKey("io.qt.library-path-override")) {
	            	libraryPaths.addAll(javaLibraryPathOverrides.computeIfAbsent(System.getProperty("io.qt.library-path-override"), LibraryUtility::splitPath));
	        	} else {
	        		libraryPaths.addAll(javaLibraryPaths.computeIfAbsent(System.getProperty("java.library.path"), LibraryUtility::splitPath));
		            switch(operatingSystem) {
					case IOS:
					case MacOS:
						String ldPath = System.getenv("DYLD_FRAMEWORK_PATH");
						if(ldPath!=null)
							libraryPaths.addAll(ldLibraryPaths.computeIfAbsent(ldPath, LibraryUtility::splitPath));
						ldPath = System.getenv("DYLD_LIBRARY_PATH");
						if(ldPath!=null)
							libraryPaths.addAll(ldLibraryPaths.computeIfAbsent(ldPath, LibraryUtility::splitPath));
						break;
					default:
						if(operatingSystem.isUnixLike()) {
							ldPath = System.getenv("LD_LIBRARY_PATH");
							if(ldPath!=null)
								libraryPaths.addAll(ldLibraryPaths.computeIfAbsent(ldPath, LibraryUtility::splitPath));
							break;
						}
						break;
		            }
	    		}
	            libraryPaths = mergeJniLibdir(libraryPaths);
	
		    	List<String> replacements = new ArrayList<>();
		    	configuration = decideConfiguration();
		    	if(configuration!=null) {
		    		String libFormat = qtjambiLibraryName(null, "QtJambi", false, configuration, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
		    		String libFormatNoFw = null;
		    		if(operatingSystem==OperatingSystem.MacOS) {
			    		if(dontUseQtJambiFrameworks==null) {
			    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, configuration, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			    		}else if(dontUseQtJambiFrameworks) {
			    			libFormat = null;
			    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, configuration, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			    		}
		    		}
			    	loop1: for (String path : libraryPaths) {
			            Iterator<String> iter = replacements.iterator();
			            do {
			            	String lib = null;
			            	String libNoFw = null;
			            	if(!iter.hasNext()) {
			            		lib = libFormat;
			            		libNoFw = libFormatNoFw;
			            	}else {
			            		if(libFormat!=null)
			            			lib = String.format(libFormat, iter.next());
			            		if(libFormatNoFw!=null)
			            			libNoFw = String.format(libFormatNoFw, iter.next());
			            	}
			            	if(lib!=null) {
					        	File f = new File(path, lib);
					        	if (f.exists()) {
					        		loadQtJambiFromLibraryPath = true;
					        		jambiLibraryDir = f.getParentFile();
					        		if(operatingSystem==OperatingSystem.MacOS) {
					        			jambiLibraryDir = jambiLibraryDir.getParentFile().getParentFile();
					        		}
					        		dontUseQtJambiFrameworks = false;
					        		break loop1;
					        	}
			            	}
			            	if(libNoFw!=null) {
					        	File f = new File(path, libNoFw);
					        	if (f.exists()) {
					        		loadQtJambiFromLibraryPath = true;
					        		jambiLibraryDir = f.getParentFile();
					        		dontUseQtJambiFrameworks = true;
					        		break loop1;
					        	}
			            	}
			        	}while(iter.hasNext());
			    	}
		    	}else {
		    		replacements.clear();
		    		String libFormat = qtjambiLibraryName(null, "QtJambi", false, LibraryBundle.Configuration.Release, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
		    		String libFormatNoFw = null;
		    		if(operatingSystem==OperatingSystem.MacOS) {
			    		if(dontUseQtJambiFrameworks==null) {
			    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, LibraryBundle.Configuration.Release, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			    		}else if(dontUseQtJambiFrameworks) {
			    			libFormat = null;
			    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, LibraryBundle.Configuration.Release, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			    		}
		    		}
			    	loop1: for (String path : libraryPaths) {
			            Iterator<String> iter = replacements.iterator();
			            do {
			            	String lib = null;
			            	String libNoFw = null;
			            	if(!iter.hasNext()) {
			            		lib = libFormat;
			            		libNoFw = libFormatNoFw;
			            	}else {
			            		if(libFormat!=null)
			            			lib = String.format(libFormat, iter.next());
			            		if(libFormatNoFw!=null)
			            			libNoFw = String.format(libFormatNoFw, iter.next());
			            	}
			            	if(lib!=null) {
					        	File f = new File(path, lib);
					        	if (f.exists()) {
					        		loadQtJambiFromLibraryPath = true;
					        		jambiLibraryDir = f.getParentFile();
					        		if(operatingSystem==OperatingSystem.MacOS) {
					        			jambiLibraryDir = jambiLibraryDir.getParentFile().getParentFile();
					        		}
					        		configuration = LibraryBundle.Configuration.Release;
					        		dontUseQtJambiFrameworks = false;
					        		break loop1;
					        	}
			            	}else if(libNoFw!=null) {
					        	File f = new File(path, libNoFw);
					        	if (f.exists()) {
					        		loadQtJambiFromLibraryPath = true;
					        		jambiLibraryDir = f.getParentFile();
					        		configuration = LibraryBundle.Configuration.Release;
					        		dontUseQtJambiFrameworks = true;
					        		break loop1;
					        	}
			            	}
			    		}while(iter.hasNext());
			    	}
		    		if(!loadQtJambiFromLibraryPath) {
		    			replacements.clear();
			    		libFormat = qtjambiLibraryName(null, "QtJambi", false, LibraryBundle.Configuration.Debug, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			    		libFormatNoFw = null;
			    		if(operatingSystem==OperatingSystem.MacOS) {
				    		if(dontUseQtJambiFrameworks==null) {
				    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, LibraryBundle.Configuration.Debug, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
				    		}else if(dontUseQtJambiFrameworks) {
				    			libFormat = null;
				    			libFormatNoFw = qtjambiLibraryName(null, "QtJambi", true, LibraryBundle.Configuration.Debug, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
				    		}
			    		}
				    	loop1: for (String path : libraryPaths) {
				            Iterator<String> iter = replacements.iterator();
				            do {
				            	String lib = null;
				            	String libNoFw = null;
				            	if(!iter.hasNext()) {
				            		lib = libFormat;
				            		libNoFw = libFormatNoFw;
				            	}else {
				            		if(libFormat!=null)
				            			lib = String.format(libFormat, iter.next());
				            		if(libFormatNoFw!=null)
				            			libNoFw = String.format(libFormatNoFw, iter.next());
				            	}
				            	if(lib!=null) {
						        	File f = new File(path, lib);
						        	if (f.exists()) {
						        		loadQtJambiFromLibraryPath = true;
						        		jambiLibraryDir = f.getParentFile();
						        		if(operatingSystem==OperatingSystem.MacOS) {
						        			jambiLibraryDir = jambiLibraryDir.getParentFile().getParentFile();
						        		}
						        		configuration = LibraryBundle.Configuration.Debug;
						        		dontUseQtJambiFrameworks = false;
						        		break loop1;
						        	}
				            	}
				            	if(libNoFw!=null) {
						        	File f = new File(path, libNoFw);
						        	if (f.exists()) {
						        		loadQtJambiFromLibraryPath = true;
						        		jambiLibraryDir = f.getParentFile();
						        		configuration = LibraryBundle.Configuration.Debug;
						        		dontUseQtJambiFrameworks = true;
						        		break loop1;
						        	}
				            	}
				    		}while(iter.hasNext());
				    	}
		    		}
		    		if(configuration==null)
		    			configuration = LibraryBundle.Configuration.Release;
		    	}
		    	replacements.clear();
	    		String libFormat = qtLibraryName("Qt", "Core", null, null, configuration, replacements, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, -1);
		    	loop1: for (String path : libraryPaths) {
		            Iterator<String> iter = replacements.iterator();
		            do {
		            	String lib;
		            	if(!iter.hasNext()) {
		            		lib = libFormat;
		            	}else {
		            		lib = String.format(libFormat, iter.next());
		            	}
		    			File f = new File(path, lib);
		    			if(operatingSystem.isUnixLike()) {
		    				// libQt6Core.so.6 could point to libQt6Core.so.6.x with x < qtMinorVersion
		    				if(f.exists() && (
		    						lib.endsWith(".so."+QtJambi_LibraryUtilities.qtMajorVersion)
		    						|| lib.endsWith(".so")
		    						) && Files.isSymbolicLink(f.toPath())) {
		    					try {
									File link = f.toPath().toRealPath().toFile();
									if(lib.endsWith(".so")) {
										if(!link.getName().startsWith(lib+"."+QtJambi_LibraryUtilities.qtMajorVersion+"."+QtJambi_LibraryUtilities.qtMinorVersion)) {
											f = null;
											continue;
										}
									}else {
										if(!link.getName().startsWith(lib+"."+QtJambi_LibraryUtilities.qtMinorVersion)) {
											f = null;
											continue;
										}
									}
								} catch (IOException e) {
								}
		    				}
    					}
			        	if (f!=null && f.exists()) {
			        		loadQtFromLibraryPath = true;
			        		if(!isOSNameSpecified && operatingSystem==OperatingSystem.Windows && _osArchName.equals("windows-x64")) {
			        			// check mingw
			        			File util = new File(path, "libstdc++-6.dll");
			        			if(util.exists()) {
			        				isMinGWBuilt = Boolean.TRUE;
				    				_osArchName = "windows-mingw-x64";
			        			}else {
			        				util = new File(path, "libc++.dll");
				        			if(util.exists()) {
				        				isMinGWBuilt = Boolean.TRUE;
					    				_osArchName = "windows-llvm-mingw-x64";
				        			}else {
				        				
				        			}
			        			}
			        		}
			        		break loop1;
			        	}
		    		}while(iter.hasNext());
		    	}
	        }
	        
	        if(!loadQtJambiFromLibraryPath || !loadQtFromLibraryPath){
		        File tmpDir = new File(System.getProperty("java.io.tmpdir"));
		        String deploymentdir = System.getProperty("io.qt.deploymentdir", "");
		        boolean keepDeployment = Boolean.getBoolean("io.qt.keep-temp-deployment");
		        String dirprefix = "v";
		        String dirinfix = "";
		        //if((isMinGWBuilt!=null && isMinGWBuilt) || architecture!=Architecture.x86_64) 
		        {
		        	dirinfix = "-" + _osArchName;
		        }
		        if(deploymentdir!=null 
		        		&& !deploymentdir.isEmpty()
		        		&& !"tmp".equalsIgnoreCase(deploymentdir)
		        		&& !"temp".equalsIgnoreCase(deploymentdir)) {
	        		keepDeployment = true;
		        	if("user".equalsIgnoreCase(deploymentdir)) {
		        		tmpDir = userCacheDirectory(tmpDir);
		        	}else if("common".equalsIgnoreCase(deploymentdir)) {
		        		tmpDir = commonCacheDirectory(tmpDir);
		        	}else {
			        	File deploymentDir = new File(deploymentdir);
			        	if(!deploymentDir.isAbsolute()) {
			        		deploymentDir = new File(System.getProperty("user.home"), deploymentdir);
			        	}
		        		if(!deploymentDir.getName().toLowerCase().startsWith("qtjambi"))
	        				dirprefix = "QtJambi";
		        		tmpDir = deploymentDir;
		        	}
	        		File versionDir = new File(tmpDir, dirprefix + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix);
	        		boolean fallbackToUserCache = false;
	        		if(operatingSystem==OperatingSystem.Windows && isWindowsDeploymentPathTooLong(versionDir)) {
	        			// libraries below this directory would exceed the Windows path limit for loading
	        			File userDir = userCacheDirectory(tmpDir);
	        			File fallback = new File(userDir, "v" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix);
	        			if(!"user".equalsIgnoreCase(deploymentdir) && !isWindowsDeploymentPathTooLong(fallback)) {
	        				logger.warning(String.format("Deployment directory %1$s is too long to load libraries on Windows (at most %2$s characters). Using %3$s instead. Specify a shorter io.qt.deploymentdir.",
	        						versionDir.getAbsolutePath(), LibraryUtility.WINDOWS_MAX_LOADABLE_PATH - LibraryUtility.WINDOWS_DEPLOYMENT_PATH_RESERVE, fallback.getAbsolutePath()));
	        				tmpDir = userDir;
	        				versionDir = fallback;
	        				fallbackToUserCache = true;
	        			}else {
	        				logger.warning(String.format("Deployment directory %1$s is too long to load libraries on Windows (at most %2$s characters). Some libraries may fail to load.",
	        						versionDir.getAbsolutePath(), LibraryUtility.WINDOWS_MAX_LOADABLE_PATH - LibraryUtility.WINDOWS_DEPLOYMENT_PATH_RESERVE));
	        			}
	        		}
	        		// note: isUnixLike() is false for macOS
	        		if((operatingSystem==OperatingSystem.MacOS || operatingSystem.isUnixLike()) && "common".equalsIgnoreCase(deploymentdir) && !fallbackToUserCache) {
	        			String reason = checkCommonDeploymentDirectory(tmpDir, versionDir);
	        			if(reason!=null) {
	        				File userDir = userCacheDirectory(tmpDir);
	        				File fallback = new File(userDir, "v" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix);
	        				logger.warning(String.format("Machine-wide deployment directory cannot be used: %1$s. Using %2$s instead. "
	        						+ "Populate %3$s in advance with administrator rights and make sure it belongs to root and is not writable by other users.",
	        						reason, fallback.getAbsolutePath(), tmpDir.getAbsolutePath()));
	        				tmpDir = userDir;
	        				versionDir = fallback;
	        				fallbackToUserCache = true;
	        			}
	        		}
	        		jambiDeploymentDir = versionDir;
	        		if(operatingSystem==OperatingSystem.Windows && "common".equalsIgnoreCase(deploymentdir) && !fallbackToUserCache) {
	        			warnIfWritableByOthers(jambiDeploymentDir);
	        		}
	        		if(!fallbackToUserCache && ("user".equalsIgnoreCase(deploymentdir) || "common".equalsIgnoreCase(deploymentdir))) {
	        			deleteLegacyDeployment("common".equalsIgnoreCase(deploymentdir), jambiDeploymentDir);
	        		}
	        		contentAddressedDeployment = true;
	        		cleanupContentAddressedDeployments(tmpDir, jambiDeploymentDir);
		        }else {
			        if(keepDeployment) {
			        	switch (operatingSystem) {
						default:
							if(operatingSystem.isUnixLike()) {
								if(!tmpDir.getAbsolutePath().startsWith(System.getProperty("user.home"))) {
									jambiDeploymentDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix + "_" + System.getProperty("user.name"));
									break;
								}
							}
				        	jambiDeploymentDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix);
							break;
			        	}
			        }else {
			        	if(RetroHelper.processName()!=null && !RetroHelper.processName().isEmpty()){
			        		isProcessTmpDeploymentDir = true;
				        	jambiDeploymentDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch+dirinfix + "_" + RetroHelper.processName());
				        	try{
					        	Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
					        	Preferences pids = preferences.node(LibraryUtility.TEMP_DEPLOYMENTS_NODE);
					        	pids.put(RetroHelper.processName(), jambiDeploymentDir.getAbsolutePath());
					        	pids.sync();
					        	preferences.sync();
					        }catch(Throwable t) {}
				        }else {
				        	jambiDeploymentDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + System.getProperty("user.name"));
				        }
			        }
		        }
		        deleteTmpDeployment = !keepDeployment;
		        if(deleteTmpDeployment)
		        	logger.log(Level.FINEST, ()->"Requires deletion of tmp deployment directory "+jambiDeploymentDir.getAbsolutePath()+" during program termination.");
		        
		        if(Boolean.getBoolean("io.qt.provide-headers")) {
		        	tmpDir = new File(System.getProperty("java.io.tmpdir"));
			        String headersdir = System.getProperty("io.qt.headersdir", "");
			        dirprefix = "v";
			        if(headersdir!=null 
			        		&& !headersdir.isEmpty()
			        		&& !"tmp".equalsIgnoreCase(headersdir)
			        		&& !"temp".equalsIgnoreCase(headersdir)) {
			        	if("user".equalsIgnoreCase(headersdir)) {
			        		tmpDir = userCacheDirectory(tmpDir);
			        	}else if("common".equalsIgnoreCase(headersdir)) {
			        		tmpDir = commonCacheDirectory(tmpDir);
			        	}else {
				        	File deploymentDir = new File(headersdir);
				        	if(!deploymentDir.isAbsolute()) {
				        		deploymentDir = new File(System.getProperty("user.home"), headersdir);
				        	}
			        		if(!deploymentDir.getName().toLowerCase().startsWith("qtjambi"))
		        				dirprefix = "QtJambi";
			        		tmpDir = deploymentDir;
			        	}
		        		jambiHeadersDir = new File(tmpDir, dirprefix + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix);
			        }else if("tmp".equalsIgnoreCase(headersdir)
			        		|| "temp".equalsIgnoreCase(headersdir)){
				        if(deleteTmpDeployment) {
				        	switch (operatingSystem) {
							default:
								if(operatingSystem.isUnixLike()) {
									if(!tmpDir.getAbsolutePath().startsWith(System.getProperty("user.home"))) {
										jambiHeadersDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + System.getProperty("user.name"));
										break;
									}
								}
								jambiHeadersDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix);
								break;
				        	}
				        }else {
				        	if(RetroHelper.processName()!=null && !RetroHelper.processName().isEmpty()){
				        		jambiHeadersDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + RetroHelper.processName());
					        	try{
						        	Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
						        	Preferences pids = preferences.node(LibraryUtility.TEMP_DEPLOYMENTS_NODE);
						        	pids.put(RetroHelper.processName(), jambiDeploymentDir.getAbsolutePath());
						        	pids.sync();
						        	preferences.sync();
						        }catch(Throwable t) {}
					        }else {
					        	jambiHeadersDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + System.getProperty("user.name"));
					        }
				        }
			        }else {
			        	jambiHeadersDir = null;
			        }
		        }else {
		        	jambiHeadersDir = null;
		        }
	        	if(debugInfoDeployment) {
	        		tmpDir = new File(System.getProperty("java.io.tmpdir"));
			        String sourcesdir = System.getProperty("io.qt.sourcesdir", "");
			        dirprefix = "v";
			        if(sourcesdir!=null 
			        		&& !sourcesdir.isEmpty()
			        		&& !"tmp".equalsIgnoreCase(sourcesdir)
			        		&& !"temp".equalsIgnoreCase(sourcesdir)) {
			        	if("user".equalsIgnoreCase(sourcesdir)) {
			        		tmpDir = userCacheDirectory(tmpDir);
			        	}else if("common".equalsIgnoreCase(sourcesdir)) {
			        		tmpDir = commonCacheDirectory(tmpDir);
			        	}else {
				        	File deploymentDir = new File(sourcesdir);
				        	if(!deploymentDir.isAbsolute()) {
				        		deploymentDir = new File(System.getProperty("user.home"), sourcesdir);
				        	}
			        		if(!deploymentDir.getName().toLowerCase().startsWith("qtjambi"))
		        				dirprefix = "QtJambi";
			        		tmpDir = deploymentDir;
			        	}
		        		jambiSourcesDir = new File(tmpDir, dirprefix + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix);
			        }else if("tmp".equalsIgnoreCase(sourcesdir)
			        		|| "temp".equalsIgnoreCase(sourcesdir)){
				        if(deleteTmpDeployment) {
				        	switch (operatingSystem) {
							default:
								if(operatingSystem.isUnixLike()) {
									if(!tmpDir.getAbsolutePath().startsWith(System.getProperty("user.home"))) {
										jambiSourcesDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + System.getProperty("user.name"));
										break;
									}
								}
								jambiSourcesDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix);
								break;
				        	}
				        }else {
				        	if(RetroHelper.processName()!=null && !RetroHelper.processName().isEmpty()){
				        		jambiSourcesDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + RetroHelper.processName());
					        	try{
						        	Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
						        	Preferences pids = preferences.node(LibraryUtility.TEMP_DEPLOYMENTS_NODE);
						        	pids.put(RetroHelper.processName(), jambiDeploymentDir.getAbsolutePath());
						        	pids.sync();
						        	preferences.sync();
						        }catch(Throwable t) {}
					        }else {
					        	jambiSourcesDir = new File(tmpDir, "QtJambi" + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch + dirinfix + "_" + System.getProperty("user.name"));
					        }
				        }
			        }else {
			        	jambiSourcesDir = null;
			        }
		        }else {
		        	jambiSourcesDir = null;
	        	}
		    	
	    		boolean maybeMavenRepo = false;
	    		boolean maybeGradleCache = false;
		    	{
		    		File _jambiJarDir = null;
		        	URL _classURL = LibraryUtility.class.getResource(LibraryUtility.class.getSimpleName()+".class");
		        	if(_classURL!=null) {
			        	int index;
			        	String classURL = _classURL.toString();
			    		File jarFile = null;
				    	if(classURL.startsWith("jar:file:") && (index = classURL.indexOf("!/"))>0) {
				    		String jarFileURL = classURL.substring(4, index);
				    		try {
								jarFile = new File(CoreUtility.createURL(jarFileURL).toURI());
							} catch (Exception e) {
								try{
									jarFileURL = jarFileURL.substring(5);
									jarFile = new File(jarFileURL);
								} catch (Throwable e2) {
								}
							}
				    	}
				    	if(jarFile==null || !jarFile.exists()) {
			    			try {
								URLConnection connection = _classURL.openConnection();
								if(connection instanceof JarURLConnection) {
									jarFile = new File(((JarURLConnection) connection).getJarFile().getName());
								}
							} catch (Throwable e) {
							}
			    		}
				    	if(jarFile!=null && jarFile.exists()) {
			    			_jambiJarDir = jarFile.getParentFile();
			    			try {
				    			if(_jambiJarDir.getName().equals(QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch)
				    					&& _jambiJarDir.getParentFile().getName().equals("qtjambi")) {
				    				maybeMavenRepo = true;
				    			}
			    			} catch (Throwable e) {
							}
			    			if(!maybeMavenRepo) {
			    				try {
					    			if(_jambiJarDir.getParentFile().getName().equals(QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + "." + QtJambi_LibraryUtilities.qtJambiPatch)
					    					&& _jambiJarDir.getParentFile().getParentFile().getName().equals("qtjambi")) {
					    				maybeGradleCache = true;
					    			}
				    			} catch (Throwable e) {
								}
			    			}
		    			}
		        	}
			    	jambiJarDir = _jambiJarDir;
		    	}
		        
	
	    		ClassLoader loader = classLoader();
	            List<URL> specsFound = new ArrayList<>();
	            try {
					Enumeration<URL> enm = loader.getResources(DEPLOY_XML);
					while(enm.hasMoreElements()) {
						specsFound.add(enm.nextElement());
					}
				} catch (IOException e) {
					logger.log(Level.WARNING, "", e);
				}
	            if(!isOSNameSpecified) {
		            switch (operatingSystem) {
	                case Windows:
	                	DocumentBuilderFactory factory = DocumentBuilderFactory.newInstance();
	                    factory.setValidating(false);
	                    DocumentBuilder builder = factory.newDocumentBuilder();
			            for(URL _url : specsFound) {
			            	try(InputStream inStream = _url.openStream()){
			            		Document doc = builder.parse(inStream);
			                    String system = doc.getDocumentElement().getAttribute("system");
			                    if("qtjambi".equals(doc.getDocumentElement().getAttribute("module"))
			                    		&& system!=null
			                    		&& system.startsWith("windows-")) {
			                    	_osArchName = system;
			                    	break;
			                    }
			            	}catch(Exception e) {}
			            }
			            break;
			            default:
		            }
	            }
	            dontSearchDeploymentSpec = !specsFound.isEmpty();
            	Map<URL,URL> debuginfosByURL = Collections.emptyMap();
	            if(dontSearchDeploymentSpec && !"debug".equals(System.getProperty("io.qt.debug")) && debugInfoDeployment) {
	            	debuginfosByURL = new HashMap<>();
	            	List<URL> foundURLs = new ArrayList<>();
	            	Map<String,URL[]> urlsByFileName = new TreeMap<>();
		            for(URL _url : specsFound) {
		            	String url = _url.toString();
		            	if(url.startsWith("jar:file:") && url.endsWith(DEPLOY_XML_IN_JAR)) {
		            		url = url.substring(4, url.length()-DEPLOY_XML_IN_JAR.length());
		            		File jar = new File(url);
		            		Function<String,URL[]> pairFactory = n->new URL[2];
		            		if(jar.getName().contains("-native-")) {
		            			URL[] pair = urlsByFileName.computeIfAbsent(jar.getName(), pairFactory);
		            			pair[0] = _url;
		            			foundURLs.add(_url);
		            		}else if(jar.getName().contains("-debuginfo-")) {
		            			URL[] pair = urlsByFileName.computeIfAbsent(jar.getName().replace("-debuginfo-", "-native-"), pairFactory);
		            			pair[1] = _url;
		            		}
		            	}
		            }
		            for(URL[] pair : urlsByFileName.values()) {
		            	if(pair[0]!=null) {
		            		if(pair[1]!=null) {
		            			debuginfosByURL.put(pair[0], pair[1]);
		            		}else {
		            			String url = pair[0].toString();
		            			url = url.substring(4, url.length()-DEPLOY_XML_IN_JAR.length());
			            		File jar = new File(url);
		            			File debuginfo = new File(jar.getParentFile(), jar.getName().replace("-native-", "-debuginfo-"));
			            		if(!debuginfo.exists()) {
			            			debuginfo = new File(jar.getParent().replace("-native-", "-debuginfo-"), jar.getName().replace("-native-", "-debuginfo-"));
			            		}
			            		if(!debuginfo.exists()) {
			            			debuginfo = new File(jar.getParent().replace(File.separator+"native"+File.separator, File.separator+"debuginfo"+File.separator), jar.getName().replace("-native-", "-debuginfo-"));
			            		}
			            		if(debuginfo.exists()) {
			            			debuginfosByURL.put(pair[0], CoreUtility.createURL("jar:"+debuginfo.toURI()+DEPLOY_XML_IN_JAR));
			            		}
		            		}
		            	}
		            }
		            specsFound = foundURLs;
	            }
	            
	            if(!dontSearchDeploymentSpec && jambiJarDir!=null) {
		            boolean _isNativeSubdir = false;
		            boolean _isDebuginfoSubdir = false;
		            boolean _isMavenRepo = false;
		            boolean _isGradleCache = false;
	            	List<URL> foundURLs = new ArrayList<>();
	            	boolean isDebug = false;
	            	debuginfosByURL = new HashMap<>();
	            	if(!loadQtJambiFromLibraryPath) {
	            		String version = String.format("%1$s.%2$s.%3$s", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
	            		String nativeModule = String.format("qtjambi-native-%1$s", _osArchName);
	            		String debuginfoModule = String.format("qtjambi-debuginfo-%1$s", _osArchName);
		            	if("debug".equals(System.getProperty("io.qt.debug"))) {
			    			File nativeFile = null;
			    			if(maybeMavenRepo) {
			    				try {
				    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
				    				nativeFile = new File(jarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
				    				_isMavenRepo = nativeFile.exists();
			    				} catch (Throwable e) {}
			    			}
			    			if(maybeGradleCache) {
			    				try {
				    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
				    				for(File subdir : jarDir.listFiles()) {
		        						if(subdir.isDirectory()) {
		        							nativeFile = new File(subdir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
		        							if(nativeFile.exists())
		        								break;
		        						}
				    				}
				    				_isGradleCache = nativeFile.exists();
			    				} catch (Throwable e) {}
			    			}
			    			if(nativeFile==null || !nativeFile.exists()) {
			    				nativeFile = new File(jambiJarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
			    				if(!nativeFile.exists()) {
				    				nativeFile = new File(new File(jambiJarDir, "native"), String.format("%1$s-debug-%2$s.jar", nativeModule, version));
				    				_isNativeSubdir = nativeFile.exists();
				    			}
			    			}
			    			if(!nativeFile.exists() && "windows-x64".equals(_osArchName)) {
			    				for(String compiler : new String[]{"windows-llvm-mingw-x64", "windows-mingw-x64"}) {
				    				nativeModule = String.format("qtjambi-native-%1$s", compiler);
				            		debuginfoModule = String.format("qtjambi-debuginfo-%1$s", compiler);
				            		nativeFile = null;
				            		if(maybeMavenRepo) {
					    				try {
						    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
						    				nativeFile = new File(jarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
						    				_isMavenRepo = nativeFile.exists();
					    				} catch (Throwable e) {}
					    			}
					    			if(maybeGradleCache) {
					    				try {
						    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
						    				for(File subdir : jarDir.listFiles()) {
				        						if(subdir.isDirectory()) {
				        							nativeFile = new File(subdir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
				        							if(nativeFile.exists())
				        								break;
				        						}
						    				}
						    				_isGradleCache = nativeFile.exists();
					    				} catch (Throwable e) {}
					    			}
					    			if(nativeFile==null || !nativeFile.exists()) {
					    				nativeFile = new File(jambiJarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
					    				if(!nativeFile.exists()) {
						    				nativeFile = new File(new File(jambiJarDir, "native"), String.format("%1$s-debug-%2$s.jar", nativeModule, version));
						    				_isNativeSubdir = nativeFile.exists();
						    			}
					    			}
					    			if(nativeFile.exists()) {
					    				isMinGWBuilt = Boolean.TRUE;
					    				_osArchName = compiler;
					    				break;
					    			}
			    				}
		            		}
			    			if(nativeFile.exists()) {
			    				isDebug = true;
			    				try {
			    					foundURLs.add(CoreUtility.createURL("jar:"+nativeFile.toURI()+DEPLOY_XML_IN_JAR));
								} catch (IOException e) {
								}
			    			}
			    			osArchName = _osArchName;
		            	}else {
		            		File nativeFile = null;
		            		if(maybeMavenRepo) {
			    				try {
				    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), nativeModule), version);
				    				nativeFile = new File(jarDir, String.format("%1$s-%2$s.jar", nativeModule, version));
				    				_isMavenRepo = nativeFile.exists();
			    				} catch (Throwable e) {}
			    			}
		            		if(maybeGradleCache) {
			    				try {
				    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), nativeModule), version);
				    				for(File subdir : jarDir.listFiles()) {
		        						if(subdir.isDirectory()) {
		        							nativeFile = new File(subdir, String.format("%1$s-%2$s.jar", nativeModule, version));
		        							if(nativeFile.exists())
		        								break;
		        						}
				    				}
				    				_isGradleCache = nativeFile.exists();
			    				} catch (Throwable e) {}
			    			}
		            		if(nativeFile==null || !nativeFile.exists()) {
		            			nativeFile = new File(jambiJarDir, String.format("%1$s-%2$s.jar", nativeModule, version));
		            			if(!nativeFile.exists()) {
				    				nativeFile = new File(new File(jambiJarDir, "native"), String.format("%1$s-%2$s.jar", nativeModule, version));
				    				_isNativeSubdir = nativeFile.exists();
				    			}
		            		}
		            		if(!nativeFile.exists() && "windows-x64".equals(_osArchName)) {
			    				for(String compiler : new String[]{"windows-llvm-mingw-x64", "windows-mingw-x64"}) {
				    				nativeModule = String.format("qtjambi-native-%1$s", compiler);
				            		debuginfoModule = String.format("qtjambi-debuginfo-%1$s", compiler);
				            		nativeFile = null;
				            		if(maybeMavenRepo) {
					    				try {
						    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), nativeModule), version);
						    				nativeFile = new File(jarDir, String.format("%1$s-%2$s.jar", nativeModule, version));
						    				_isMavenRepo = nativeFile.exists();
					    				} catch (Throwable e) {}
					    			}
				            		if(maybeGradleCache) {
					    				try {
						    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), nativeModule), version);
						    				for(File subdir : jarDir.listFiles()) {
				        						if(subdir.isDirectory()) {
				        							nativeFile = new File(subdir, String.format("%1$s-%2$s.jar", nativeModule, version));
				        							if(nativeFile.exists())
				        								break;
				        						}
						    				}
						    				_isGradleCache = nativeFile.exists();
					    				} catch (Throwable e) {}
					    			}
				            		if(nativeFile==null || !nativeFile.exists()) {
				            			nativeFile = new File(jambiJarDir, String.format("%1$s-%2$s.jar", nativeModule, version));
				            			if(!nativeFile.exists()) {
						    				nativeFile = new File(new File(jambiJarDir, "native"), String.format("%1$s-%2$s.jar", nativeModule, version));
						    				_isNativeSubdir = nativeFile.exists();
						    			}
				            		}
					    			if(nativeFile.exists()) {
					    				_osArchName = compiler;
					    				isMinGWBuilt = Boolean.TRUE;
					    				break;
					    			}
			    				}
		            		}
		            		osArchName = _osArchName;
			    			if(nativeFile.exists()) {
			    				try {
			    					URL url = CoreUtility.createURL("jar:"+nativeFile.toURI()+DEPLOY_XML_IN_JAR);
			    					foundURLs.add(url);
			    					if(debugInfoDeployment) {
					            		File debuginfoFile = null;
					            		if(_isMavenRepo) {
						    				try {
							    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), debuginfoModule), version);
							    				debuginfoFile = new File(jarDir, String.format("%1$s-%2$s.jar", debuginfoModule, version));
						    				} catch (Throwable e) {}
						    			} else if(_isGradleCache) {
						    				try {
							    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), debuginfoModule), version);
							    				for(File subdir : jarDir.listFiles()) {
					        						if(subdir.isDirectory()) {
					        							debuginfoFile = new File(subdir, String.format("%1$s-%2$s.jar", debuginfoModule, version));
					        							if(debuginfoFile.exists())
					        								break;
					        						}
							    				}
						    				} catch (Throwable e) {}
						    			}
					            		if(debuginfoFile==null || !debuginfoFile.exists()) {
					            			debuginfoFile = new File(jambiJarDir, String.format("%1$s-%2$s.jar", debuginfoModule, version));
						            		if(!debuginfoFile.exists()) {
						            			debuginfoFile = new File(new File(jambiJarDir, "debuginfo"), String.format("%1$s-%2$s.jar", debuginfoModule, version));
							    				_isDebuginfoSubdir = debuginfoFile.exists();
						            		}
					            		}
					            		if(debuginfoFile.exists()) {
					            			try {
					            				debuginfosByURL.put(url, CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR));
											} catch (IOException e) {
											}
					            		}
				    				}
								} catch (IOException e) {
								}
			    			}else if(!"release".equals(System.getProperty("io.qt.debug"))){
			    				nativeFile = null;
			    				if(maybeMavenRepo) {
			    					try {
					    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
					    				nativeFile = new File(jarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
					    				_isMavenRepo = nativeFile.exists();
				    				} catch (Throwable e) {}
			    				}
			    				if(maybeGradleCache) {
			    					try {
					    				File jarDir = new File(new File(jambiJarDir.getParentFile().getParentFile().getParentFile(), String.format("%1$s-debug", nativeModule)), version);
					    				for(File subdir : jarDir.listFiles()) {
			        						if(subdir.isDirectory()) {
			        							nativeFile = new File(subdir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
			        							if(nativeFile.exists())
			        								break;
			        						}
					    				}
					    				_isGradleCache = nativeFile.exists();
				    				} catch (Throwable e) {}
			    				}
			    				if(nativeFile==null || !nativeFile.exists()) {
			    					nativeFile = new File(jambiJarDir, String.format("%1$s-debug-%2$s.jar", nativeModule, version));
				    				if(!nativeFile.exists()) {
					    				nativeFile = new File(new File(jambiJarDir, "native"), String.format("%1$s-debug-%2$s.jar", nativeModule, version));
					    				_isNativeSubdir = nativeFile.exists();
					    			}
			    				}
				    			if(nativeFile.exists()) {
				    				isDebug = true;
				    				try {
				    					foundURLs.add(CoreUtility.createURL("jar:"+nativeFile.toURI()+DEPLOY_XML_IN_JAR));
									} catch (IOException e) {
									}
				    			}
			    			}
		            	}
		        		final String suffix;
	        			if(isDebug) {
	        				suffix = String.format("-native-%1$s-debug", _osArchName);
		        		}else {
		        			suffix = String.format("-native-%1$s", _osArchName);
		        		}
		            	final String versionedSuffix = String.format("%1$s-%2$s.%3$s.", suffix, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
		        		if(_isMavenRepo) {
		        			try {
			        			for(File dir : jambiJarDir.getParentFile().getParentFile().listFiles()) {
			        				if(dir.isDirectory() && dir.getName().startsWith("qtjambi-plugin-") && dir.getName().endsWith(suffix)) {
			        					dir = new File(dir, version);
			        					for(File f : dir.listFiles()) {
											if(f.getName().startsWith("qtjambi-plugin-") && f.getName().contains(versionedSuffix)) {
												try {
													URL url = CoreUtility.createURL("jar:"+f.toURI()+DEPLOY_XML_IN_JAR);
													foundURLs.add(url);
													if(!isDebug && debugInfoDeployment) {
														String name = f.getName().replace("-native-", "-debuginfo-");
														File debuginfoFile = new File(f.getParentFile(), name);
														if(debuginfoFile.exists()) {
															debuginfosByURL.put(url, CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR));
														}
													}
												} catch (IOException e) {
												}
											}
										}
			        				}
			        			}
		    				} catch (Throwable e) {}
		        		}
		        		if(_isGradleCache) {
		        			try {
			        			// Gradle cache layout: <group>/<artifact>/<version>/<hash>/<artifact>-<version>.jar
			        			for(File dir : jambiJarDir.getParentFile().getParentFile().getParentFile().listFiles()) {
			        				if(dir.isDirectory() && dir.getName().startsWith("qtjambi-plugin-") && dir.getName().endsWith(suffix)) {
			        					dir = new File(dir, version);
			        					for(File subdir : dir.listFiles()) {
			        						if(subdir.isDirectory()) {
					        					for(File f : subdir.listFiles()) {
													if(f.getName().startsWith("qtjambi-plugin-") && f.getName().contains(versionedSuffix)) {
														try {
															URL url = CoreUtility.createURL("jar:"+f.toURI()+DEPLOY_XML_IN_JAR);
															foundURLs.add(url);
															if(!isDebug && debugInfoDeployment) {
																String name = f.getName().replace("-native-", "-debuginfo-");
																File debuginfoFile = new File(f.getParentFile(), name);
																if(debuginfoFile.exists()) {
																	debuginfosByURL.put(url, CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR));
																}
															}
														} catch (IOException e) {
														}
													}
												}
			        						}
			        					}
			        				}
			        			}
		    				} catch (Throwable e) {}
		        		}
		        		try {
			        		for(File f : (_isNativeSubdir ? new File(jambiJarDir, "native") : jambiJarDir).listFiles()) {
								if(f.getName().startsWith("qtjambi-plugin-") && f.getName().contains(versionedSuffix)) {
									try {
										URL url = CoreUtility.createURL("jar:"+f.toURI()+DEPLOY_XML_IN_JAR);
										foundURLs.add(url);
										if(!isDebug && debugInfoDeployment) {
											String name = f.getName().replace("-native-", "-debuginfo-");
											File debuginfoFile = new File((_isNativeSubdir ? new File(jambiJarDir, "debuginfo") : jambiJarDir), name);
											if(debuginfoFile.exists()) {
												debuginfosByURL.put(url, CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR));
											}
										}
									} catch (IOException e) {
									}
								}
							}
	    				} catch (Throwable e) {}
	            	}else {
	            		osArchName = _osArchName;
	            	}
	            	if(!loadQtFromLibraryPath) {
	            		int qtPatchVersion = -1;
	            		String libPrefix = String.format("qt-lib-core-native-%1$s%2$s-%3$s.%4$s.", _osArchName, isDebug && operatingSystem==OperatingSystem.Windows ? "-debug" : "", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
	        			for(File lib : (_isNativeSubdir ? new File(jambiJarDir, "native") : jambiJarDir).listFiles()) {
	            			if(lib.isFile() && lib.getName().startsWith(libPrefix) && lib.getName().endsWith(".jar")) {
	            				String version = lib.getName().substring(libPrefix.length(), lib.getName().length()-4);
	            				int v = Integer.parseInt(version);
	            				if(v>qtPatchVersion)
	            					qtPatchVersion = v;
	            			}
	            		}
	            		if(qtPatchVersion>=0) {
	            			String libSuffix = String.format("-native-%1$s%2$s-%3$s.%4$s.%5$s.jar", _osArchName, isDebug && operatingSystem==OperatingSystem.Windows ? "-debug" : "", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, qtPatchVersion);
	            			for(File lib : (_isNativeSubdir ? new File(jambiJarDir, "native") : jambiJarDir).listFiles()) {
	            				if(lib.isFile() && lib.getName().startsWith("qt-") && lib.getName().endsWith(libSuffix)) {
	            					try {
	            						URL url = CoreUtility.createURL("jar:"+lib.toURI()+DEPLOY_XML_IN_JAR);
				    					foundURLs.add(url);
				    					if(!isDebug && debugInfoDeployment) {
											String name = lib.getName().replace("-native-", "-debuginfo-");
											File debuginfoFile = new File((_isNativeSubdir ? new File(jambiJarDir, "debuginfo") : jambiJarDir), name);
											if(debuginfoFile.exists()) {
												debuginfosByURL.put(url, CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR));
											}
										}
									} catch (IOException e) {
									}
	            				}
	            			}
	            		}
	            	}
	            	if(!foundURLs.isEmpty())
	            		specsFound = foundURLs;
			    	isMavenRepo = _isMavenRepo;
			    	isGradleCache = _isGradleCache;
			    	isNativeSubdir = _isNativeSubdir;
			    	isDebuginfoSubdir = _isDebuginfoSubdir;
	            }else {
	            	isMavenRepo = false;
			    	isGradleCache = false;
	            	isNativeSubdir = false;
	            	isDebuginfoSubdir = false;
	            	osArchName = _osArchName;
	            }
	            
	            for(URL url : specsFound) {
	                if(loadedNativeDeploymentUrls.contains(url))
	                	continue;
	                loadedNativeDeploymentUrls.add(url);
	
	                logger.log(Level.FINEST, ()->String.format("Found %1$s", url.getFile().replace(DEPLOY_XML_IN_JAR, "")));
	
	                LibraryBundle spec = null;
	                String protocol = url.getProtocol();
	                if (protocol.equals("jar")) {
	                    // Using toExternalForm() will convert a space character into %20 which breaks java.lang.File use of the resulting path.
	                    String eform = url.toExternalForm();
	
	                    // Try to decide the name of the .jar file to have a
	                    // reference point for later..
	                    int start = 4; //"jar:".length();
	                    int end = eform.indexOf("!/", start);
	                    // eform has the "jar:url!/entry" format
	                    if (end != -1) {
		                        try {
									URL jarUrl = CoreUtility.createURL(eform.substring(start, end));
									String jarName = new File(jarUrl.getFile()).getName();
									try {
										URL debuginfoURL = debuginfosByURL.get(url);
										logger.log(Level.FINEST, ()->debuginfoURL==null ? String.format("Extracting libraries from %1$s", url.getFile().replace(DEPLOY_XML_IN_JAR, "")) : String.format("Extracting libraries from %1$s and %2$s", url.getFile().replace(DEPLOY_XML_IN_JAR, ""), debuginfoURL.getFile().replace(DEPLOY_XML_IN_JAR, "")));
									    spec = prepareNativeDeployment(url, debuginfoURL, jarName, null);
									} catch (ParserConfigurationException | SAXException | ZipException e) {
										logger.log(Level.WARNING, String.format("Unable to load native libraries from %1$s: %2$s", (jarName==null ? jarUrl : jarName), e.getMessage()), e);
									} catch (IOException e) {
									}
								} catch (MalformedURLException e) {
									logger.log(Level.WARNING, "", e);
								}
	                    }
	                } else if (protocol.equals("file")) {
	                    // No unpack since we presume we are already unpacked
	                    try {
	                    	URL debuginfoURL = debuginfosByURL.get(url);
	                    	logger.log(Level.FINEST, ()->debuginfoURL==null ? String.format("Extracting libraries from %1$s", url.getFile().replace(DEPLOY_XML_IN_JAR, "")) : String.format("Extracting libraries from %1$s and %2$s", url.getFile().replace(DEPLOY_XML_IN_JAR, ""), debuginfoURL.getFile().replace(DEPLOY_XML_IN_JAR, "")));
							spec = prepareNativeDeployment(url, debuginfoURL, null, Boolean.FALSE);
						} catch (ParserConfigurationException | SAXException | ZipException e) {
							logger.log(Level.WARNING, String.format("Unable to load native libraries from %1$s: %2$s", url, e.getMessage()), e);
						} catch (IOException e) {
						}
	                }
	                if(spec != null) {
	                	if("qtjambi".equals(spec.module())) {
	                		nativeDeployments.add(0, spec);
	                	}else {
	                		nativeDeployments.add(spec);
	                	}
	                }
	            }
	            if(!nativeDeployments.isEmpty()) {
	            	LibraryBundle qtjambiSpec = nativeDeployments.get(0);
                	configuration = qtjambiSpec.configuration();
	            	switch (operatingSystem) {
	                case Windows:
	                	qtJambiLibraryPath = new File(qtjambiSpec.extractionDir(), "bin");
	                	break;
	            	default:
	            		qtJambiLibraryPath = new File(qtjambiSpec.extractionDir(), "lib");
	            		break;
	            	}
	            	if(isProcessTmpDeploymentDir) {
	            		try {
	            			clearAndDelete(jambiDeploymentDir);
		            	}catch(Throwable t) {
	            			t.printStackTrace();
	            		}
	            		markTempDeployment(jambiDeploymentDir);
	            	}
	            	for(LibraryBundle spec : nativeDeployments) {
	            		if(spec.compiler()!=null && qtjambiSpec.compiler()!=null && !spec.compiler().equals(qtjambiSpec.compiler())) {
	            			if(operatingSystem==OperatingSystem.Windows) {
	            				if((spec.compiler().startsWith("msvc20") && !qtjambiSpec.compiler().startsWith("msvc20"))
	            						|| (qtjambiSpec.compiler().startsWith("msvc20") && !spec.compiler().startsWith("msvc20"))
	            						|| (spec.compiler().endsWith("x64") && !qtjambiSpec.compiler().endsWith("x64"))
	            						|| (qtjambiSpec.compiler().endsWith("x64") && !spec.compiler().endsWith("x64")))
			            			throw new WrongBuildException(String.format("Native deployments of different builts: %1$s (%2$s) and %3$s (%4$s)", 
			            					qtjambiSpec.module(), qtjambiSpec.compiler(),  
			            					spec.module(), spec.compiler()));
	            			}
	            		}else if(!spec.configuration().equals(qtjambiSpec.configuration())) {
	            			if(operatingSystem==OperatingSystem.Windows || spec.module()==null || !spec.module().startsWith("qt.")) {
		            			throw new WrongConfigurationException(String.format("Native deployments of different configurations: %1$s and %2$s", qtjambiSpec.configuration(), spec.configuration()));
	            			}
	            		}
	            	}
	            }else if(configuration==null){
	            	configuration = decideConfiguration();
	            }
	    	}else {
	    		if(configuration==null)
	            	configuration = decideConfiguration();
	    		deleteTmpDeployment = false;
	    		dontSearchDeploymentSpec = true;
	    		jambiDeploymentDir = jambiLibraryDir;
	    		jambiSourcesDir = null;
	    		jambiHeadersDir = null;
	    		jambiJarDir = null;
	    		isMavenRepo = false;
		    	isGradleCache = false;
            	isNativeSubdir = false;
            	isDebuginfoSubdir = false;
            	osArchName = _osArchName;
	    	}
		} catch (RuntimeException | Error e) {
			logger.log(Level.WARNING, "", e);
			throw e;
		} catch (Throwable e) {
			logger.log(Level.WARNING, "", e);
			throw new ExceptionInInitializerError(e);
        }
    }
    
    /**
     * Longest library path that System.load/LoadLibrary accepts on Windows. java.exe is not long-path aware,
     * so LongPathsEnabled has no effect, and \\?\ or 8.3 names do not help because Java canonicalizes the path.
     * Measured with JDK 25 on Windows 11: 251 characters load, 252 fail with ERROR_FILENAME_EXCED_RANGE.
     */
    private static final int WINDOWS_MAX_LOADABLE_PATH = 251;
    /**
     * Characters needed below the version directory of a deployment: separator plus the longest library path
     * of the native bundles (QML plugins, e.g. Qt6.12.0-&lt;hash&gt;\qml\QtQuick\Controls\FluentWinUI3\impl\...plugin.dll,
     * 112 characters) and a small margin.
     */
    private static final int WINDOWS_DEPLOYMENT_PATH_RESERVE = 116;

    private static boolean isWindowsDeploymentPathTooLong(File versionDir) {
    	return versionDir.getAbsolutePath().length() + WINDOWS_DEPLOYMENT_PATH_RESERVE > WINDOWS_MAX_LOADABLE_PATH;
    }

    /**
     * Per-user cache location (io.qt.deploymentdir/headersdir/sourcesdir=user).
     * Extracted files can be recreated at any time, so they belong into the platform's cache location.
     * Returns fallback for unknown platforms.
     */
    private static File userCacheDirectory(File fallback) {
    	switch (operatingSystem) {
        case Windows: {
        	// %LOCALAPPDATA% (non-roaming); may be redirected, so prefer the environment.
        	String localAppData = System.getenv("LOCALAPPDATA");
        	if(localAppData!=null && !localAppData.isEmpty() && new File(localAppData).isAbsolute())
        		return new File(localAppData, "QtJambi");
        	return new File(System.getProperty("user.home"), "AppData\\Local\\QtJambi");
        }
		case MacOS:
			// ~/Library/Caches is excluded from Time Machine backups.
			return restrictToOwner(new File(System.getProperty("user.home"), "Library/Caches/QtJambi"));
		default:
			if(operatingSystem.isUnixLike()) {
				// XDG Base Directory Specification: $XDG_CACHE_HOME, default ~/.cache;
				// relative values are invalid and must be ignored.
				String xdgCacheHome = System.getenv("XDG_CACHE_HOME");
				if(xdgCacheHome!=null && !xdgCacheHome.isEmpty() && new File(xdgCacheHome).isAbsolute())
					return restrictToOwner(new File(xdgCacheHome, "qtjambi"));
				return restrictToOwner(new File(System.getProperty("user.home"), ".cache/qtjambi"));
			}
			return fallback;
    	}
    }

    /**
     * Unix only: makes sure that the per-user cache directory is accessible by its owner only (0700),
     * so that no other user can place libraries loaded by this user.
     * A missing directory is created with these permissions; an existing one owned by the current user
     * is restricted if group or others may write to it. If it belongs to another user, a warning is logged.
     */
    private static File restrictToOwner(File dir) {
    	synchronized(restrictedDirs) {
    		if(!restrictedDirs.add(dir))
    			return dir;
    	}
    	try {
    		java.nio.file.Path path = dir.toPath();
    		if(Files.getFileAttributeView(path.getParent()!=null ? path.getParent() : path, java.nio.file.attribute.PosixFileAttributeView.class)==null)
    			return dir;
    		Set<java.nio.file.attribute.PosixFilePermission> ownerOnly = java.nio.file.attribute.PosixFilePermissions.fromString("rwx------");
    		if(!Files.exists(path, LinkOption.NOFOLLOW_LINKS)) {
    			if(path.getParent()!=null)
    				Files.createDirectories(path.getParent());
    			try {
    				Files.createDirectory(path, java.nio.file.attribute.PosixFilePermissions.asFileAttribute(ownerOnly));
    			}catch(FileAlreadyExistsException e) {
    				// created concurrently by another process, checked below
    			}
    		}
    		java.nio.file.attribute.PosixFileAttributes attributes = Files.readAttributes(path, java.nio.file.attribute.PosixFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
    		java.nio.file.attribute.UserPrincipal currentUser = path.getFileSystem().getUserPrincipalLookupService().lookupPrincipalByName(System.getProperty("user.name"));
    		if(attributes.isSymbolicLink()) {
    			logger.warning(String.format("Library cache %1$s is a symbolic link. Make sure its target is accessible by the current user only.", dir.getAbsolutePath()));
    		}else if(!attributes.owner().equals(currentUser)) {
    			logger.warning(String.format("Library cache %1$s does not belong to the current user (owner: %2$s). Other users may modify the libraries loaded from there.",
    					dir.getAbsolutePath(), attributes.owner().getName()));
    		}else if(!attributes.permissions().equals(ownerOnly)) {
    			Set<java.nio.file.attribute.PosixFilePermission> permissions = attributes.permissions();
    			if(permissions.contains(java.nio.file.attribute.PosixFilePermission.GROUP_WRITE)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.OTHERS_WRITE)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.GROUP_READ)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.OTHERS_READ)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.GROUP_EXECUTE)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.OTHERS_EXECUTE)) {
    				Files.setPosixFilePermissions(path, ownerOnly);
    			}
    		}
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to restrict permissions of "+dir, t);
    	}
    	return dir;
    }

    /**
     * Machine-wide cache location (io.qt.deploymentdir/headersdir/sourcesdir=common).
     * Except on Windows it is writable by administrators only, i.e. it has to be
     * populated in advance (e.g. by an installer). Returns fallback for unknown platforms.
     */
    private static File commonCacheDirectory(File fallback) {
    	switch (operatingSystem) {
        case Windows: {
        	// %ProgramData% may be located on another drive, so prefer the environment.
        	String programData = System.getenv("ProgramData");
        	if(programData!=null && !programData.isEmpty() && new File(programData).isAbsolute())
        		return new File(programData, "QtJambi");
        	return new File("C:\\ProgramData\\QtJambi");
        }
		case MacOS:
			return new File("/Library/Caches/QtJambi");
		default:
			if(operatingSystem.isUnixLike())
				// FHS: /var/cache holds regenerable application data.
				return new File("/var/cache/qtjambi");
			return fallback;
    	}
    }

    /**
     * Unix only (io.qt.deploymentdir=common): checks whether the machine-wide deployment directory can be used safely.
     * Returns null if it can be used, otherwise the reason why not.
     * <ul>
     * <li>The cache directory and the version directory must belong to root or to the current user
     * and must not be writable by group or others. Otherwise another user could place libraries loaded by this user.
     * (On macOS, /Library/Caches is writable by everyone: the first user creating /Library/Caches/QtJambi owns it.)</li>
     * <li>If the version directory does not exist, it must be possible to create it.
     * A directory populated in advance by an administrator is used even if it is not writable.</li>
     * </ul>
     */
    private static String checkCommonDeploymentDirectory(File cacheDir, File versionDir) {
    	try {
    		java.nio.file.attribute.UserPrincipal currentUser = null;
    		for(File dir : new File[] {cacheDir, versionDir}) {
    			java.nio.file.Path path = dir.toPath();
    			if(!Files.exists(path, LinkOption.NOFOLLOW_LINKS))
    				continue;
    			java.nio.file.attribute.PosixFileAttributes attributes;
    			try {
    				attributes = Files.readAttributes(path, java.nio.file.attribute.PosixFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
    			}catch(UnsupportedOperationException e) {
    				return null;
    			}
    			if(attributes.isSymbolicLink())
    				return String.format("%1$s is a symbolic link", dir.getAbsolutePath());
    			if(!attributes.isDirectory())
    				return String.format("%1$s is not a directory", dir.getAbsolutePath());
    			if(currentUser==null)
    				currentUser = path.getFileSystem().getUserPrincipalLookupService().lookupPrincipalByName(System.getProperty("user.name"));
    			String owner = attributes.owner().getName();
    			if(!"root".equals(owner) && !attributes.owner().equals(currentUser))
    				return String.format("%1$s belongs to user %2$s", dir.getAbsolutePath(), owner);
    			Set<java.nio.file.attribute.PosixFilePermission> permissions = attributes.permissions();
    			if(permissions.contains(java.nio.file.attribute.PosixFilePermission.GROUP_WRITE)
    					|| permissions.contains(java.nio.file.attribute.PosixFilePermission.OTHERS_WRITE))
    				return String.format("%1$s is writable by other users (%2$s)", dir.getAbsolutePath(), java.nio.file.attribute.PosixFilePermissions.toString(permissions));
    		}
    		if(!versionDir.isDirectory() && !versionDir.mkdirs())
    			return String.format("%1$s does not exist and cannot be created", versionDir.getAbsolutePath());
    		return null;
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to check "+versionDir, t);
    		return null;
    	}
    }

    /**
     * Hint for extraction failures: names the deployment directory if the current user cannot write to it.
     */
    private static String notWritableHint() {
    	try {
    		File dir = jambiDeploymentDir;
    		if(dir!=null && contentAddressedDeployment) {
    			// a missing version directory that cannot be created: check its nearest existing ancestor
    			File existing = dir;
    			while(existing!=null && !existing.isDirectory())
    				existing = existing.getParentFile();
    			if(existing!=null && !Files.isWritable(existing.toPath())) {
    				return String.format(" (deployment directory %1$s is not writable for the current user: populate it in advance with sufficient rights or specify another io.qt.deploymentdir)", dir.getAbsolutePath());
    			}
    		}
    	}catch(Throwable t) {}
    	return "";
    }

    /**
     * Content key of a native bundle: hash over name, size and CRC32 of all entries of its jar file,
     * read from the zip directory without inflating. Path and timestamp of the jar do not contribute,
     * so the same jar at another location shares the key while a rebuilt jar of the same version gets a new one.
     * Returns null if the bundle is not a jar file.
     */
    private static String contentKey(URL deploymentSpec) {
    	if(deploymentSpec==null || !"jar".equals(deploymentSpec.getProtocol()))
    		return null;
    	try {
    		URLConnection connection = deploymentSpec.openConnection();
    		if(!(connection instanceof JarURLConnection))
    			return null;
    		java.util.jar.JarFile jarFile = ((JarURLConnection) connection).getJarFile();
    		List<java.util.zip.ZipEntry> entries = new ArrayList<>();
    		for(Enumeration<? extends java.util.zip.ZipEntry> en = jarFile.entries(); en.hasMoreElements();) {
    			entries.add(en.nextElement());
    		}
    		entries.sort((e1, e2) -> e1.getName().compareTo(e2.getName()));
    		java.security.MessageDigest digest = java.security.MessageDigest.getInstance("SHA-256");
    		for(java.util.zip.ZipEntry entry : entries) {
    			digest.update(entry.getName().getBytes(java.nio.charset.StandardCharsets.UTF_8));
    			digest.update((byte)0);
    			digest.update(java.nio.ByteBuffer.allocate(16).putLong(entry.getSize()).putLong(entry.getCrc()).array());
    		}
    		byte[] hash = digest.digest();
    		StringBuilder result = new StringBuilder();
    		for(int i=0; i<8; ++i)
    			result.append(String.format("%02x", hash[i]));
    		return result.toString();
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to compute content key of "+deploymentSpec, t);
    		return null;
    	}
    }

    /**
     * Content-addressed extraction directory of a native bundle, or null if no content key is available.
     * QtJambi bundles get a directory of their own. All Qt bundles share one directory below the deployment directory
     * (Qt expects libraries, plugins and qml below a common prefix, see qt.conf); it is named after the content key
     * of the qt-lib-core jar next to the bundle's jar, or of the first Qt bundle if there is none.
     */
    private static File contentAddressedDirectory(LibraryBundle spec, URL deploymentSpec, boolean isQtBundle) {
    	if(isQtBundle) {
    		synchronized(usedContentDirs) {
    			if(contentAddressedQtDir==null) {
    				URL keyURL = deploymentSpec;
    				try {
	    				String url = deploymentSpec.toString();
	    				int idx = url.indexOf("!/");
	    				String jarPath = idx>0 ? url.substring(0, idx) : url;
	    				String jarName = jarPath.substring(jarPath.lastIndexOf('/')+1);
	    				int native_ = jarName.indexOf("-native-");
	    				if(native_>0 && !jarName.startsWith("qt-lib-core-native-")) {
	    					String artifact = jarName.substring(0, native_+8);
	    					URL coreURL = CoreUtility.createURL(url.replace(artifact, "qt-lib-core-native-"));
	    					String coreJar = coreURL.toString();
	    					idx = coreJar.indexOf("!/");
	    					if(idx>0 && new File(CoreUtility.createURL(coreJar.substring(4, idx)).toURI()).isFile())
	    						keyURL = coreURL;
	    				}
    				}catch(Throwable t) {}
    				String key = contentKey(keyURL);
    				if(key==null)
    					return null;
    				contentAddressedQtDir = new File(jambiDeploymentDir, "Qt"+spec.version()+"-"+key);
    			}
    			markContentDirUsed(contentAddressedQtDir);
    			ensureCurrentQtBundle(spec, deploymentSpec, contentAddressedQtDir);
    			return contentAddressedQtDir;
    		}
    	}else {
    		String key = contentKey(deploymentSpec);
    		if(key==null)
    			return null;
    		String module = spec.module()==null ? "bundle" : spec.module().replaceAll("[^A-Za-z0-9._-]", "_");
    		File dir = new File(jambiDeploymentDir, module+"-"+key);
    		synchronized(usedContentDirs) {
    			markContentDirUsed(dir);
    		}
    		return dir;
    	}
    }

    /**
     * Updates the access marker .used of a content-addressed directory once per process.
     * Must be called while holding the usedContentDirs monitor.
     */
    private static void markContentDirUsed(File dir) {
    	if(usedContentDirs.add(dir)) {
    		try {
    			dir.mkdirs();
    			File marker = new File(dir, ".used");
    			if(!marker.createNewFile())
    				marker.setLastModified(System.currentTimeMillis());
    		}catch(Throwable t) {
    			logger.log(Level.FINEST, "Unable to mark "+dir+" as used", t);
    		}
    	}
    }

    /**
     * The shared Qt directory is named after the qt-lib-core jar only. To detect a changed jar of another
     * Qt bundle (e.g. qt-lib-qml repackaged for the same Qt version), every Qt bundle keeps a marker
     * .bundle-&lt;module&gt;-&lt;content key of its jar&gt; in the directory. If the marker of the current jar is missing,
     * the files this bundle lists are deleted (they may stem from another jar) and get extracted again on demand.
     * Only regular files strictly inside the directory are deleted; files in use (Windows) remain.
     * Must be called while holding the usedContentDirs monitor, before any file of the bundle is extracted.
     */
    private static void ensureCurrentQtBundle(LibraryBundle spec, URL deploymentSpec, File qtDir) {
    	try {
    		String key = contentKey(deploymentSpec);
    		if(key==null)
    			return;
    		String module = spec.module()==null ? "bundle" : spec.module().replaceAll("[^A-Za-z0-9._-]", "_");
    		String prefix = ".bundle-" + module + "-";
    		File marker = new File(qtDir, prefix + key);
    		if(marker.isFile())
    			return;
    		qtDir.mkdirs();
    		File canonicalDir = qtDir.getCanonicalFile();
    		String canonicalPrefix = canonicalDir.getPath() + File.separator;
    		List<String> names = new ArrayList<>();
    		for(Map.Entry<String,Boolean> pair : spec.files())
    			names.add(pair.getKey());
    		for(Library library : spec.libraries())
    			names.add(library.getName());
    		int deleted = 0;
    		for(String name : names) {
    			if(name==null || name.isEmpty() || name.startsWith("/") || name.contains(".."))
    				continue;
    			File file = new File(qtDir, name.replace('/', File.separatorChar));
    			if(!file.isFile() || Files.isSymbolicLink(file.toPath()))
    				continue;
    			if(!file.getCanonicalPath().startsWith(canonicalPrefix))
    				continue;
    			if(file.delete())
    				++deleted;
    		}
    		String[] others = qtDir.list((dir, n) -> n.startsWith(prefix));
    		if(others!=null) {
    			for(String other : others)
    				new File(qtDir, other).delete();
    		}
    		marker.createNewFile();
    		if(deleted>0) {
    			final int count = deleted;
    			logger.log(Level.FINEST, ()->String.format("Removed %1$s outdated files of %2$s from %3$s", count, module, qtDir.getAbsolutePath()));
    		}
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to check Qt bundle "+deploymentSpec, t);
    	}
    }

    /**
     * Entries extracted only on demand to the headers directory (io.qt.provide-headers): header files and,
     * on Windows, the import libraries (lib/*.lib) bundled with the generator to link generated code against QtJambi.
     */
    private static boolean isHeaderEntry(String name) {
    	return name.startsWith("include/")
    			|| (operatingSystem==OperatingSystem.MacOS && name.contains("/Headers/"))
    			// framework symlink Foo.framework/Headers -> Versions/Current/Headers: dangling without headers
    			|| (operatingSystem==OperatingSystem.MacOS && name.endsWith(".framework/Headers"))
    			|| (operatingSystem==OperatingSystem.Windows && name.startsWith("lib/") && name.endsWith(".lib"));
    }
    private static boolean isContentAddressedName(String name) {
    	return name.matches(".+-[0-9a-f]{16}");
    }

    /**
     * Background cleanup of a persistent deployment (io.qt.deploymentdir=user, common or a path):
     * <ul>
     * <li>content-addressed directories (of all QtJambi versions below root) whose .used marker is older than
     * io.qt.deployment-cleanup-days (default 30, 0 disables), unless they belong to this process,</li>
     * <li>temporary files of interrupted extractions (*.tmp-*) older than one day,</li>
     * <li>library directories of the former, not content-addressed layout of this version.</li>
     * </ul>
     * Failures (permissions, libraries in use on Windows) are ignored and retried at the next start.
     */
    private static void cleanupContentAddressedDeployments(File root, File deploymentDir) {
    	int days;
    	try {
    		days = Integer.parseInt(System.getProperty("io.qt.deployment-cleanup-days", "30"));
    	}catch(NumberFormatException e) {
    		days = 30;
    	}
    	if(days<=0)
    		return;
    	final long maxAge = days * 24L * 3600L * 1000L;
    	Thread thread = new Thread(()->{
    		try {
	    		long now = System.currentTimeMillis();
	    		File[] versionDirs = root.listFiles();
	    		if(versionDirs!=null) {
		    		for(File versionDir : versionDirs) {
		    			if(!versionDir.isDirectory() || Files.isSymbolicLink(versionDir.toPath()))
		    				continue;
		    			String vname = versionDir.getName();
		    			if(!vname.matches("(v|QtJambi)\\d+\\.\\d+\\.\\d+(-.*)?")) // only QtJambi version directories, e.g. v6.12.1-windows-x64
		    				continue;
		    			File[] contentDirs = versionDir.listFiles();
		    			if(contentDirs==null)
		    				continue;
		    			int remaining = 0;
	    			boolean deleted = false;
		    			for(File contentDir : contentDirs) {
		    				if(!contentDir.isDirectory() || Files.isSymbolicLink(contentDir.toPath()) || !isContentAddressedName(contentDir.getName())) {
		    					++remaining;
		    					continue;
		    				}
		    				boolean inUse;
		    				synchronized(usedContentDirs) {
		    					inUse = usedContentDirs.contains(contentDir);
		    				}
		    				File marker = new File(contentDir, ".used");
		    				if(!inUse && marker.isFile() && now - marker.lastModified() > maxAge) {
		    					deleteDeploymentDirectory(contentDir, "unused deployment directory");
		    					if(contentDir.exists())
		    						++remaining;
		    					else
		    						deleted = true;
		    				}else {
		    					deleteStaleTemporaryFiles(contentDir, now);
		    					++remaining;
		    				}
		    			}
		    			if(deleted && remaining==0 && !versionDir.equals(deploymentDir))
		    				versionDir.delete();
		    		}
	    		}
	    		// former layout of this version: libraries directly below the deployment directory
	    		File[] entries = deploymentDir.listFiles();
	    		if(entries!=null) {
	    			for(File entry : entries) {
	    				String name = entry.getName();
	    				if(Files.isSymbolicLink(entry.toPath()))
	    					continue;
	    				if(entry.isDirectory()) {
	    					if(name.equals("bin") || name.equals("lib") || name.equals("libexec") || name.equals("plugins") || name.equals("qml") || name.equals("translations")
	    							|| (name.matches("Qt\\d+\\.\\d+\\.\\d+") )) {
	    						deleteDeploymentDirectory(entry, "former deployment directory");
	    					}
	    				}else if(name.equals(".dummy") || (name.startsWith(".") && name.endsWith(".dummy"))) {
	    					entry.delete();
	    				}
	    			}
	    		}
    		}catch(Throwable t) {
    			logger.log(Level.FINEST, "Unable to clean up deployment directories", t);
    		}
    	}, "QtJambi_DeploymentCleanup");
    	thread.setDaemon(true);
    	thread.start();
    }

    /**
     * Writes the stream to a temporary file next to outFile and renames it atomically.
     * If another process published the same file meanwhile (identical content in a content-addressed directory)
     * and it cannot be replaced, e.g. because it is loaded on Windows, the existing file is kept.
     */
    private static void copyAtomically(InputStream in, File outFile, boolean executable) throws IOException {
    	String pid = RetroHelper.processName();
    	File tmpFile = new File(outFile.getParentFile(), outFile.getName() + ".tmp-" + (pid==null ? "" : pid + "-") + Long.toHexString(new Random().nextLong()));
    	try {
	    	Files.copy(in, tmpFile.toPath());
	    	if(executable)
	    		tmpFile.setExecutable(true);
	    	try {
	    		Files.move(tmpFile.toPath(), outFile.toPath(), StandardCopyOption.ATOMIC_MOVE);
	    	}catch(IOException e) {
	    		if(!outFile.isFile())
	    			throw e;
	    	}
    	}finally {
    		Files.deleteIfExists(tmpFile.toPath());
    	}
    }

    /**
     * Deletes a directory of a persistent deployment in a cleanup thread and logs the outcome.
     * Directories the current user cannot modify (e.g. populated in advance by an administrator)
     * are not touched at all instead of failing file by file.
     * Returns true if the directory is gone afterwards.
     */
    private static boolean deleteDeploymentDirectory(File dir, String kind) {
    	try {
    		File parent = dir.getParentFile();
    		if(!Files.isWritable(dir.toPath()) || (parent!=null && !Files.isWritable(parent.toPath()))) {
    			logger.log(Level.FINE, ()->String.format("Not deleting %1$s %2$s: not writable for the current user.", kind, dir.getAbsolutePath()));
    			return false;
    		}
    	}catch(Throwable t) {}
    	logger.log(Level.FINEST, ()->String.format("Deleting %1$s %2$s.", kind, dir.getAbsolutePath()));
    	clearAndDelete(dir);
    	if(dir.exists()) {
    		logger.log(Level.FINE, ()->String.format("Unable to delete %1$s %2$s completely (files in use or missing permissions).", kind, dir.getAbsolutePath()));
    		return false;
    	}
    	return true;
    }

    private static void deleteStaleTemporaryFiles(File dir, long now) {
    	File[] files = dir.listFiles();
    	if(files==null)
    		return;
    	for(File file : files) {
    		if(Files.isSymbolicLink(file.toPath()))
    			continue;
    		if(file.isDirectory()) {
    			deleteStaleTemporaryFiles(file, now);
    		}else if(file.getName().contains(".tmp-") && now - file.lastModified() > 24L * 3600L * 1000L) {
    			file.delete();
    		}
    	}
    }

    /**
     * Until QtJambi 6.12.1, io.qt.deploymentdir/headersdir/sourcesdir=user|common used other locations
     * (Application Support, ~/.local/share, /usr/local/share, hard-coded Windows paths).
     * Deletes the directory of this QtJambi version and architecture at the legacy location in a background thread.
     * Directories of other versions are kept because older QtJambi versions still use them.
     * Failures (missing permissions, libraries in use on Windows) do not abort the start, they are logged on level FINE.
     */
    private static void deleteLegacyDeployment(boolean common, File deploymentDir) {
    	try {
	    	File legacyBase;
	    	switch (operatingSystem) {
	        case Windows:
	        	legacyBase = common ? new File("C:\\ProgramData\\QtJambi") : new File(System.getProperty("user.home"), "AppData\\Local\\QtJambi");
	        	break;
			case MacOS:
				legacyBase = common ? new File("/Library/Application Support/QtJambi") : new File(System.getProperty("user.home"), "Library/Application Support/QtJambi");
				break;
			default:
				if(!operatingSystem.isUnixLike())
					return;
				legacyBase = common ? new File("/usr/local/share/QtJambi") : new File(System.getProperty("user.home"), ".local/share/QtJambi");
				break;
	    	}
	    	File legacyDir = new File(legacyBase, deploymentDir.getName());
	    	if(!legacyDir.isDirectory() || Files.isSymbolicLink(legacyDir.toPath()))
	    		return;
	    	// on Windows, the legacy location usually equals the new one
	    	if(legacyDir.getCanonicalFile().equals(deploymentDir.getCanonicalFile()))
	    		return;
	    	Thread thread = new Thread(()->{
	    		deleteDeploymentDirectory(legacyDir, "legacy deployment directory");
	    		String[] remaining = legacyBase.list();
	    		if(remaining!=null && remaining.length==0)
	    			legacyBase.delete();
	    	}, "QtJambi_LegacyDeploymentCleanup");
	    	thread.setDaemon(true);
	    	thread.start();
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to delete legacy deployment directory", t);
    	}
    }

    /**
     * Logs a warning if principals other than the current user, SYSTEM, TrustedInstaller
     * and full-control holders (administrators, owners) may add files to the given
     * deployment directory (Windows only). If the directory does not exist yet,
     * the ACL entries its nearest existing ancestor passes on to new subdirectories are checked.
     * Group names are localized and Java cannot look up principals by SID, therefore
     * administrators are recognized by holding WRITE_ACL and WRITE_OWNER.
     * Limitation: write access of untrusted principals with full control is not detected.
     */
    private static void warnIfWritableByOthers(File directory) {
    	try {
    		File dir = directory;
    		boolean inherited = false;
    		while(dir!=null && !dir.exists()) {
    			dir = dir.getParentFile();
    			inherited = true;
    		}
    		if(dir==null)
    			return;
    		java.nio.file.attribute.AclFileAttributeView view = Files.getFileAttributeView(dir.toPath(), java.nio.file.attribute.AclFileAttributeView.class);
    		if(view==null)
    			return;
    		java.nio.file.attribute.UserPrincipalLookupService lookupService = dir.toPath().getFileSystem().getUserPrincipalLookupService();
    		List<java.nio.file.attribute.UserPrincipal> trusted = new ArrayList<>();
    		for(String name : new String[]{System.getProperty("user.name"), "SYSTEM", "NT SERVICE\\TrustedInstaller"}) {
    			try {
    				trusted.add(lookupService.lookupPrincipalByName(name));
    			}catch(Throwable t) {}
    		}
    		Set<String> untrusted = new TreeSet<>();
    		for(java.nio.file.attribute.AclEntry entry : view.getAcl()) {
    			if(entry.type()!=java.nio.file.attribute.AclEntryType.ALLOW)
    				continue;
    			Set<java.nio.file.attribute.AclEntryFlag> flags = entry.flags();
    			if(inherited) {
    				// only entries inherited by new subdirectories are relevant
    				if(!flags.contains(java.nio.file.attribute.AclEntryFlag.DIRECTORY_INHERIT))
    					continue;
    			}else if(flags.contains(java.nio.file.attribute.AclEntryFlag.INHERIT_ONLY)) {
    				continue;
    			}
    			Set<java.nio.file.attribute.AclEntryPermission> permissions = entry.permissions();
    			if(!permissions.contains(java.nio.file.attribute.AclEntryPermission.ADD_FILE)
    					&& !permissions.contains(java.nio.file.attribute.AclEntryPermission.ADD_SUBDIRECTORY))
    				continue;
    			if(permissions.contains(java.nio.file.attribute.AclEntryPermission.WRITE_ACL)
    					&& permissions.contains(java.nio.file.attribute.AclEntryPermission.WRITE_OWNER))
    				continue;
    			if(trusted.contains(entry.principal()))
    				continue;
    			untrusted.add(entry.principal().getName());
    		}
    		if(!untrusted.isEmpty()) {
    			logger.warning(String.format("Libraries in %1$s can be modified by other users (%2$s). "
    					+ "Restrict the write permissions of this directory or use -Dio.qt.deploymentdir=user.",
    					directory.getAbsolutePath(), String.join(", ", untrusted)));
    		}
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to check permissions of deployment directory", t);
    	}
    }

    /**
     * Makes sure the software OpenGL library (opengl32sw.dll) is extracted before Qt may need it,
     * i.e. before QtOpenGL is loaded. Waits for the background extraction (async mode)
     * or extracts in the current thread (lazy mode, or when the background thread has not started yet).
     */
    private static void awaitSoftwareOpenGL() {
    	FutureTask<Void> task = softwareOpenGLExtraction;
    	if(task!=null) {
    		task.run();
    		try {
    			task.get();
    		} catch (ExecutionException e) {
    			logger.log(Level.WARNING, "Unable to extract software OpenGL library", e.getCause());
    		} catch (InterruptedException e) {
    			Thread.currentThread().interrupt();
    		}
    	}
    }

    /**
     * Extracts a file via a temporary file and an atomic rename, so that an aborted extraction
     * (e.g. program termination while extracting in background) never leaves a truncated file.
     */
    private static void extractAtomically(URL source, File outFile) throws IOException {
    	if(outFile.exists())
    		return;
    	File outFileDir = outFile.getParentFile();
    	if (!outFileDir.exists())
    		outFileDir.mkdirs();
    	File tmpFile = new File(outFileDir, outFile.getName() + ".tmp-" + RetroHelper.processName());
    	logger.log(Level.FINEST, ()->String.format(" - copying '%1$s' to %2$s", source, outFile.getAbsolutePath()));
    	try(InputStream in = source.openStream()){
    		Files.copy(in, tmpFile.toPath(), StandardCopyOption.REPLACE_EXISTING);
    	}
    	try {
    		Files.move(tmpFile.toPath(), outFile.toPath(), StandardCopyOption.ATOMIC_MOVE);
    	}catch(IOException e) {
    		tmpFile.delete();
    		// another process may have extracted the same file in the meantime
    		if(!outFile.exists())
    			throw e;
    	}
    }

    /**
     * Recursively deletes a directory created by QtJambi's library deployment.
     * The directory may stem from shared preferences written by other processes, therefore
     * it is checked by {@link #isDeletableDeploymentDirectory(File)} first and left untouched otherwise.
     */
    private static void clearAndDelete(File directory) {
    	if(directory==null)
    		return;
    	if(!isDeletableDeploymentDirectory(directory)) {
    		logger.log(Level.WARNING, ()->"Refusing to delete "+directory+": not a QtJambi deployment directory.");
    		return;
    	}
    	clearAndDeleteRecursively(directory);
    }

    private static void clearAndDeleteRecursively(File directory) {
    	java.nio.file.Path root;
    	try {
    		root = directory.toPath().toRealPath();
    	}catch(Throwable t) {
    		return;
    	}
    	clearAndDeleteRecursively(directory, root, 0);
    }

    /** Maximum nesting depth below a deployment directory that is deleted recursively. */
    private static final int MAX_DELETE_DEPTH = 32;

    private static void clearAndDeleteRecursively(File directory, java.nio.file.Path root, int depth) {
		if(directory.isDirectory()) {
			File[] files = directory.listFiles();
			if(files!=null) {
		    	for(File file : files) {
		    		if(file.getName().equals(".") || file.getName().equals(".."))
		    			continue;
		    		if(file.isDirectory() && !Files.isSymbolicLink(file.toPath()) && !isRedirected(directory, file)) {
		    			// never leave the root, never descend unboundedly
		    			if(depth+1<MAX_DELETE_DEPTH && isInside(root, file))
		    				clearAndDeleteRecursively(file, root, depth+1);
		    		}else {
		    			// files, symbolic links and junctions: delete the entry itself, never the target
		    			file.delete();
		    		}
		    	}
			}
		}
    	directory.delete();
    }

    private static boolean isInside(java.nio.file.Path root, File file) {
    	try {
    		java.nio.file.Path real = file.toPath().toRealPath();
    		return !real.equals(root) && real.startsWith(root);
    	}catch(Throwable t) {
    		return false;
    	}
    }

    /** Marker file in process-specific temporary deployment directories, required for their deletion via shared preferences. */
    private static final String TEMP_DEPLOYMENT_MARKER = ".qtjambi-deployment";

    private static void markTempDeployment(File directory) {
    	try {
    		directory.mkdirs();
    		new File(directory, TEMP_DEPLOYMENT_MARKER).createNewFile();
    	}catch(Throwable t) {
    		logger.log(Level.FINEST, "Unable to mark temporary deployment directory "+directory, t);
    	}
    }

    private enum RegisteredTempDeployment { DELETE, KEEP, DISCARD }

    /**
     * Preferences node in which this QtJambi version registers its process-specific temporary deployment directories.
     * Older QtJambi versions only read qtjambi.pids and qtjambi.previous.pids and delete every directory registered
     * there without further checks; using a node of its own keeps them away from this version's directories.
     */
    private static final String TEMP_DEPLOYMENTS_NODE = "qtjambi.tmp-deployments";

    /**
     * Decides about a temporary deployment directory registered in the shared preferences by a terminated process.
     * The entries are shared by all QtJambi versions and processes of the user, so they are treated as untrusted.
     * Deleted is only a directory that
     * <ul>
     * <li>is given by an absolute path without . and .. elements,</li>
     * <li>is named QtJambi&lt;major&gt;.&lt;minor&gt;.&lt;patch&gt;[-&lt;arch&gt;]_&lt;pid&gt; with pid being the entry's key,</li>
     * <li>is located directly in this process' java.io.tmpdir (compared by real paths) and is not a link or junction,</li>
     * <li>contains the marker written by {@link #markTempDeployment(File)} (entries of this version) or, for entries of
     * older versions which do not write the marker, contains nothing but typical deployment entries
     * (see {@link #hasTempDeploymentContent(File)}), and</li>
     * <li>passes {@link #isDeletableDeploymentDirectory(File)}.</li>
     * </ul>
     * Well-formed entries of another tmpdir are kept for a process using that tmpdir, all other entries are discarded.
     */
    private static RegisteredTempDeployment checkRegisteredTempDeployment(String pid, String value, java.nio.file.Path tmpReal, boolean legacy) {
    	try {
    		if(pid==null || !pid.matches("\\d+") || value==null || value.isEmpty())
    			return RegisteredTempDeployment.DISCARD;
    		File dir = new File(value);
    		if(!dir.isAbsolute())
    			return RegisteredTempDeployment.DISCARD;
    		for(java.nio.file.Path element : dir.toPath()) {
    			String e = element.toString();
    			if(e.equals(".") || e.equals(".."))
    				return RegisteredTempDeployment.DISCARD;
    		}
    		String name = dir.getName();
    		if(!name.matches("QtJambi\\d+\\.\\d+\\.\\d+(-[A-Za-z0-9_.-]+)?_"+pid))
    			return RegisteredTempDeployment.DISCARD;
    		if(!dir.exists())
    			return RegisteredTempDeployment.DISCARD;
    		java.nio.file.Path parent = dir.toPath().getParent();
    		if(parent==null)
    			return RegisteredTempDeployment.DISCARD;
    		java.nio.file.Path parentReal = parent.toRealPath();
    		if(!parentReal.equals(tmpReal))
    			return RegisteredTempDeployment.KEEP;
    		if(!dir.isDirectory() || Files.isSymbolicLink(dir.toPath())
    				|| !dir.toPath().toRealPath().equals(parentReal.resolve(name)))
    			return RegisteredTempDeployment.DISCARD;
    		if(legacy ? !hasTempDeploymentContent(dir) : !new File(dir, TEMP_DEPLOYMENT_MARKER).isFile())
    			return RegisteredTempDeployment.DISCARD;
    		if(!isDeletableDeploymentDirectory(dir))
    			return RegisteredTempDeployment.DISCARD;
    		return RegisteredTempDeployment.DELETE;
    	}catch(Throwable t) {
    		return RegisteredTempDeployment.DISCARD;
    	}
    }

    /**
     * true if the directory contains nothing but entries of a temporary library deployment:
     * the directories bin, lib, libexec, plugins, qml, translations, include, sources and Qt&lt;version&gt;,
     * and the files qt.conf, .dummy, .&lt;module&gt;.dummy and the marker. Links and junctions are not accepted.
     */
    private static boolean hasTempDeploymentContent(File directory) {
    	File[] entries = directory.listFiles();
    	if(entries==null)
    		return false;
    	for(File entry : entries) {
    		String name = entry.getName();
    		if(Files.isSymbolicLink(entry.toPath()) || isRedirected(directory, entry))
    			return false;
    		if(entry.isDirectory()) {
    			if(!Arrays.asList("bin", "lib", "libexec", "plugins", "qml", "translations", "include", "sources").contains(name)
    					&& !name.matches("Qt\\d+\\.\\d+\\.\\d+"))
    				return false;
    		}else if(!name.equals("qt.conf") && !name.equals(TEMP_DEPLOYMENT_MARKER)
    				&& !(name.startsWith(".") && name.endsWith(".dummy"))) {
    			return false;
    		}
    	}
    	return true;
    }

    /**
     * Deletes temporary deployment directories of terminated processes registered in the shared preferences,
     * see {@link #checkRegisteredTempDeployment(String, String, java.nio.file.Path, boolean)}. Rejected entries are removed
     * from the preferences without touching their path.
     */
    private static void cleanupRegisteredTempDeployments(Preferences preferences) {
    	java.nio.file.Path tmpReal = null;
    	try {
    		tmpReal = new File(System.getProperty("java.io.tmpdir")).getAbsoluteFile().toPath().toRealPath();
    	}catch(Throwable t) {}
    	List<String> nodeNames = new ArrayList<>();
    	nodeNames.add(TEMP_DEPLOYMENTS_NODE);
    	// nodes of older QtJambi versions, still evaluated to remove their temporary deployment directories
    	// (literals: this method runs in the static initializer before non-constant static fields are set)
    	nodeNames.add("qtjambi.pids");
    	nodeNames.add("qtjambi.previous.pids");
    	for(String nodeName : nodeNames) {
    		boolean legacy = !TEMP_DEPLOYMENTS_NODE.equals(nodeName);
    		try {
    			if(!preferences.nodeExists(nodeName))
    				continue;
    			Preferences node = preferences.node(nodeName);
    			for(String pid : node.keys()) {
    				String value = node.get(pid, "");
    				if(pid.matches("\\d+") && RetroHelper.isProcessAlive(pid))
    					continue;
    				RegisteredTempDeployment decision = tmpReal==null ? RegisteredTempDeployment.KEEP : checkRegisteredTempDeployment(pid, value, tmpReal, legacy);
    				switch(decision) {
    				case DELETE:
    					File dir = new File(value);
    					clearAndDelete(dir);
    					if(!dir.exists())
    						node.remove(pid);
    					break;
    				case DISCARD:
    					if(value!=null && !value.isEmpty() && new File(value).exists())
    						logger.log(Level.WARNING, ()->"Ignoring registered temporary deployment directory "+value+" of process "+pid+": not a QtJambi temporary deployment directory.");
    					node.remove(pid);
    					break;
    				default:
    					break;
    				}
    			}
    			if(node.keys().length==0)
    				node.removeNode();
    		}catch(Throwable t) {
    			logger.log(Level.FINEST, "Unable to clean up "+nodeName, t);
    		}
    	}
    	try {
    		// no longer written; entries of former versions are forgotten without being evaluated
    		if(preferences.get("qtjambi.previous.deployment.dir", null)!=null)
    			preferences.remove("qtjambi.previous.deployment.dir");
    	}catch(Throwable t) {}
    	try {
    		preferences.sync();
    	}catch(Throwable t) {}
    }

    /**
     * true if the subdirectory resolves to a location outside of its parent,
     * e.g. an NTFS junction (not reported as symbolic link by Files.isSymbolicLink).
     */
    private static boolean isRedirected(File parent, File subdir) {
    	try {
    		return !subdir.toPath().toRealPath().startsWith(parent.toPath().toRealPath());
    	}catch(Throwable t) {
    		return true;
    	}
    }

    /**
     * Safety check before recursively deleting a directory.
     * Accepted are absolute paths of directories that look like QtJambi deployment directories
     * (QtJambi&lt;version&gt;-&lt;arch&gt;*, v&lt;version&gt;-&lt;arch&gt;*, or directly inside one of them a content-addressed
     * &lt;name&gt;-&lt;hash&gt;, Qt&lt;version&gt;[-&lt;hash&gt;] or a directory of the former layout such as bin, lib, plugins or qml)
     * and that are neither a file system root, the working directory, the user's home, the Java installation
     * nor an ancestor of them, and that contain no version control or source tree markers.
     */
    static boolean isDeletableDeploymentDirectory(File directory) {
    	try {
    		if(!directory.isAbsolute() || !directory.isDirectory() || Files.isSymbolicLink(directory.toPath()))
    			return false;
    		java.nio.file.Path real = directory.toPath().toRealPath();
    		if(real.getParent()==null || real.getNameCount()<2)
    			return false;
    		for(String property : new String[]{"user.dir", "user.home", "java.home"}) {
    			String value = System.getProperty(property);
    			if(value!=null && !value.isEmpty()) {
    				try {
    					java.nio.file.Path protectedPath = new File(value).toPath().toRealPath();
    					if(protectedPath.startsWith(real))
    						return false;
    				}catch(IOException e) {}
    			}
    		}
    		String name = real.getFileName().toString();
    		String parentName = real.getParent().getFileName()==null ? "" : real.getParent().getFileName().toString();
    		boolean accepted;
    		if(isVersionDirectoryName(name)) {
    			// QtJambi<version>-<arch>..., v<version>-<arch>...
    			accepted = true;
    		}else if(isVersionDirectoryName(parentName)) {
    			// content-addressed <module>-<hash>, Qt<version>[-<hash>] and the former layout, directly in a version directory
    			accepted = isContentAddressedName(name)
    					|| name.matches("Qt\\d+\\.\\d+\\.\\d+(-.*)?")
    					|| Arrays.asList("bin", "lib", "libexec", "plugins", "qml", "translations", "include", "sources").contains(name);
    		}else {
    			accepted = false;
    		}
    		if(!accepted)
    			return false;
    		for(String marker : new String[]{".svn", ".git", ".hg", "src", "build.xml", "pom.xml", "build.gradle"}) {
    			if(new File(directory, marker).exists())
    				return false;
    		}
    		return true;
    	}catch(Throwable t) {
    		return false;
    	}
    }

    /**
     * QtJambi&lt;version&gt;-&lt;arch&gt;... (case-insensitive) or v&lt;version&gt;-&lt;arch&gt;..., as created for the deployment.
     * The architecture suffix excludes source trees or installations named like QtJambi6.12.0.
     */
    private static boolean isVersionDirectoryName(String name) {
    	return name.matches("(?i)QtJambi\\d+\\.\\d+\\.\\d+-.+")
    			// temporary directories of former versions without architecture suffix: QtJambi<version>_<pid>
    			|| name.matches("(?i)QtJambi\\d+\\.\\d+\\.\\d+_\\d+")
    			|| name.matches("v\\d+\\.\\d+\\.\\d+-.+");
    }
    
    private static List<String> resolveSystemLibraries(List<String> tmpSystemLibrariesList) {
        if(tmpSystemLibrariesList == null)
            return null;
        List<String> resolvedList = new ArrayList<String>();
        for(String original : tmpSystemLibrariesList) {
            String s = original;
            if(File.separatorChar!='/')   // convert "/" into "\"
                s = s.replace('/', File.separatorChar);

            String resolvedPath = null;
            synchronized(loadedNativeDeploymentUrls) {
	            for(LibraryBundle deploymentSpec : nativeDeployments) {
	                File f = new File(deploymentSpec.extractionDir(), s);
	                if(f.isFile()) {
	                    resolvedPath = s;
	                    break;
	                }
	
	                File libDir = new File(deploymentSpec.extractionDir(), "lib");
	                f = new File(libDir, s);
	                if(f.isFile()) {
	                    resolvedPath = "lib" + File.separator + s;
	                    break;
	                }
	
	                File binDir = new File(deploymentSpec.extractionDir(), "bin");
	                f = new File(binDir, s);
	                if(f.isFile()) {
	                    resolvedPath = "bin" + File.separator + s;
	                    break;
	                }
	            }
            }

            if(resolvedPath != null)
                resolvedList.add(resolvedPath);
            else
                System.err.println("IGNORED version.properties qtjambi.system.libraries entry \"" + original + "\": file could not be found");
        }
        return Collections.unmodifiableList(resolvedList);
    }

	static LibraryBundle.Configuration configuration() {
		return configuration;
	}
	
    private static LibraryBundle.Configuration decideConfiguration() {
    	LibraryBundle.Configuration configuration = null;

        String debugString = System.getProperty("io.qt.debug");
        try {
            if(debugString != null) {
                // This was added to allow unit tests to specify Configuration (as no MANIFEST.MF is available)
                if(LibraryBundle.Configuration.Release.toString().compareToIgnoreCase(debugString) == 0)
                    configuration = LibraryBundle.Configuration.Release;
                else if(LibraryBundle.Configuration.Debug.toString().compareToIgnoreCase(debugString) == 0)
                    configuration = LibraryBundle.Configuration.Debug;

                if(configuration == null) {
                    Boolean booleanValue = Boolean.valueOf(debugString);
                    if((booleanValue != null && booleanValue.booleanValue()) || debugString.length() == 0) {
                        configuration = LibraryBundle.Configuration.Debug;
                        logger.log(java.util.logging.Level.WARNING, "-Dio.qt.debug=" + Boolean.TRUE + "; is set instead of =debug.");
                    }
                }
            }
        } catch(Exception e) {
            logger.log(java.util.logging.Level.SEVERE, "-Dio.qt.debug=" + Boolean.FALSE + "; is assumed default", e);
            // only because Configuration.Release is assumed
        }

        if(configuration==null)
        	configuration = LibraryBundle.Configuration.Release;
        return configuration;
    }
    
    static File jambiDeploymentDir() {
        return jambiDeploymentDir;
    }
    
    @NativeAccess
	@QtUninvokable
	static void clear() {
    	synchronized(loadedNativeDeploymentUrls) {
    		nativeDeployments.clear();
    	}
        if(deleteTmpDeployment) {
        	Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
	        if(jambiDeploymentDir.exists() && jambiDeploymentDir.isDirectory()) {
	        	logger.log(Level.FINEST, ()->"Deleting tmp deployment directory "+jambiDeploymentDir.getAbsolutePath()+".");
	        	clearAndDelete(jambiDeploymentDir);
	        	if(jambiDeploymentDir.exists() && jambiDeploymentDir.isDirectory()) {
	        		logger.log(Level.FINEST, "Preparing pending deletion...");
	        		// files in use (e.g. loaded libraries on Windows) remain; restore the marker
	        		// so that the next start accepts the directory for deletion
	        		markTempDeployment(jambiDeploymentDir);
	        	}
	    	}else {
	    		logger.log(Level.FINEST, ()->"Tmp deployment directory "+jambiDeploymentDir.getAbsolutePath()+" does not exist.");
	    	}
        	try{
        		// the entry registered at startup stays as long as the directory exists (pending deletion by the next start)
	        	Preferences pids = preferences.node(TEMP_DEPLOYMENTS_NODE);
	        	if(!jambiDeploymentDir.exists()) {
	        		pids.remove(RetroHelper.processName());
	        		if(pids.keys().length==0)
	        			pids.removeNode();
	        	}
	        	preferences.flush();
	        }catch(Throwable t) {}
        	try {
	        	preferences.sync();
        	}catch(Throwable t) {}
        }
    }

    /**
     * Extracts all libraries, utility files, qml files and plugins of all native bundles found on the class path
     * into the deployment directory, without loading any library and without initializing QtJambi modules.
     * Used by {@link LibraryExtractor} to populate a deployment directory in advance.
     * @param out receives one line per bundle
     * @return descriptions of all failures, empty on success
     */
    static List<String> extractAll(java.io.PrintStream out) {
    	List<LibraryBundle> bundles;
    	synchronized(loadedNativeDeploymentUrls) {
    		bundles = new ArrayList<>(nativeDeployments);
    	}
    	List<String> failures = new ArrayList<>();
    	for(LibraryBundle bundle : bundles) {
    		if(out!=null)
    			out.println(String.format("Extracting %1$s to %2$s", bundle.module(), bundle.extractionDir()));
    		for(Library library : bundle.libraries()) {
    			try {
    				if(library.isExtracting())
    					library.extract();
    			}catch(Throwable t) {
    				failures.add(String.format("%1$s (%2$s): %3$s", library.getName(), bundle.module(), t));
    			}
    			try {
    				if(library.isQmlExtracting())
    					library.extractQml();
    			}catch(Throwable t) {
    				failures.add(String.format("%1$s (%2$s, qml): %3$s", library.getName(), bundle.module(), t));
    			}
    			// extraction functions log copy errors instead of throwing them
    			// (headers and sources are extracted on demand only, see io.qt.provide-headers and io.qt.sourcesdir)
    			File file = library.extractionPath();
    			if(file!=null && !(library instanceof LibraryBundle.Symlink) && !library.getName().endsWith("/")
    					&& !isHeaderEntry(library.getName()) && !library.getName().startsWith("sources/")
    					&& !Files.exists(file.toPath(), LinkOption.NOFOLLOW_LINKS))
    				failures.add(String.format("%1$s (%2$s): not extracted to %3$s", library.getName(), bundle.module(), file.getAbsolutePath()));
    		}
    	}
    	return failures;
    }

    @NativeAccess
    private static List<String> pluginPaths() {
		pluginLibraries.removeIf( l -> {
			try {
				l.extract();
			}catch(Throwable t) {
				logger.log(java.util.logging.Level.SEVERE, "Error while extracting library", t);
			}
			if(isQmlLoaded.get()) {
				try {
					l.extractQml();
				}catch(Throwable t) {
					logger.log(java.util.logging.Level.SEVERE, "Error while extracting library", t);
				}
			}
			return true;
		});
        List<String> paths = new ArrayList<String>();
        synchronized(loadedNativeDeploymentUrls) {
	        for (LibraryBundle spec : nativeDeployments) {
	            if(spec.hasPluginPaths()) {
		            File root = spec.extractionDir();
	            	String p = new File(root, "plugins").getAbsolutePath();
	            	if(!paths.contains(p))
	            		paths.add(p);
	            }
	        }
        }
        return paths;
    }

    static void loadLibrary(String library) {
    	int idx = library.lastIndexOf('/');
    	String libPath = "";
    	if(idx>0) {
    		libPath = library.substring(0, idx+1);
    		library = library.substring(idx+1);
    	}
    	String libraryPlatformName;
    	if(useStaticLibs) {
    		libraryPlatformName = library;
    	}else {
	    	switch (operatingSystem) {
	        case Windows: 
	        	libraryPlatformName = library + ".dll";
	        	break;
	        case IOS: 
	        case MacOS: 
	        	{
	        		Availability availability = getLibraryAvailability(libPath, library, library + ".framework/" + library, Collections.emptyList(), null);
	        		if(availability.isAvailable()) {
	        			libraryPlatformName = library + ".framework/" + library;
	        		}else {
	        			availability = getLibraryAvailability(libPath, library, "lib" + library + ".dylib", Collections.emptyList(), null);
	        			if(availability.isAvailable()) {
	        				libraryPlatformName = "lib" + library + ".dylib";
	        			}else {
	        				libraryPlatformName = "lib" + library + ".jnilib";
	        			}
	        		}
	        	}
	        	break;
	        case Android:
	        	switch (architecture) {
				case arm:
					libraryPlatformName = library + "_armeabi-v7a";
					break;
				case arm64:
					libraryPlatformName = library + "_arm64-v8a";
					break;
				case x86:
					libraryPlatformName = library + "_x86";
					break;
				case x86_64:
					libraryPlatformName = library + "_x86_64";
					break;
				default:
					libraryPlatformName = library;
					break;
				}
	//        	libraryPlatformName = "lib" + libraryPlatformName + ".so";
	        	break;
			default:
				if(operatingSystem.isUnixLike()) {
					libraryPlatformName = "lib" + library + ".so";
		        	break;
				}
				return;
	        }
    	}
    	loadNativeLibrary(Object.class, getLibraryAvailability(libPath, library, libraryPlatformName, Collections.emptyList(), null), null);
    }
    
    static void loadQtJambiLibrary() {
    	try{
	    	loadSystemLibraries();
        	loadUtilityLibrary("icudata", LibraryUtility.ICU_VERSION, LibraryRequirementMode.Optional);
    		loadUtilityLibrary("icuuc", LibraryUtility.ICU_VERSION, LibraryRequirementMode.Optional);
    		loadUtilityLibrary("icui18n", LibraryUtility.ICU_VERSION, LibraryRequirementMode.Optional);
    	} catch (Throwable e) {
    		logger.log(java.util.logging.Level.SEVERE, "Error while loading system library", e);
    	}
    	Availability qtlibAvailability = getLibraryAvailability("Qt", "Core", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
    	if(!qtlibAvailability.isAvailable()) {
			if(configuration==LibraryBundle.Configuration.Release) {
				// try to run qtjambi with debug libraries instead
				configuration=LibraryBundle.Configuration.Debug;
				Availability _availability = getLibraryAvailability("Qt", "Core", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
				if(_availability.isAvailable())
					qtlibAvailability = _availability;
			}else {
				if(dontUseQtFrameworks==null) {
					dontUseQtFrameworks = Boolean.TRUE;
					Availability _availability = getLibraryAvailability("Qt", "Core", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
					if(!_availability.isAvailable()) {
						configuration=LibraryBundle.Configuration.Debug;
						_availability = getLibraryAvailability("Qt", "Core", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
						if(_availability.isAvailable())
							qtlibAvailability = _availability;
					}
				}else {
					if(isMinGWBuilt==null && operatingSystem==OperatingSystem.Windows) {
						Availability stdCAvailability = getLibraryAvailability(null, "libstdc++-6", null, null, LibraryBundle.Configuration.Release, null);
				    	if(stdCAvailability.entry!=null){
				    		isMinGWBuilt = Boolean.TRUE;
				    	}else if(stdCAvailability.file!=null){
				    		isMinGWBuilt = Boolean.valueOf(new File(stdCAvailability.file.getParentFile(), "Qt"+QtJambi_LibraryUtilities.qtMajorVersion+"Core.dll").isFile());
				    	}else {
				    		isMinGWBuilt = Boolean.FALSE;
				    	}
				    	if(isMinGWBuilt()) {
				    		qtlibAvailability = getLibraryAvailability("Qt", "Core", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
				    	}
			    	}
				}
			}
    	}
    	if(!qtlibAvailability.isAvailable() && operatingSystem.isUnixLike() && !System.getProperties().containsKey("io.qt.library-path-override")) {
    		String key = QtJambi_LibraryUtilities.qtMajorVersion+"."+QtJambi_LibraryUtilities.qtMinorVersion;
    		String qtlibpath;
    		Preferences preferences = Preferences.userNodeForPackage(LibraryUtility.class);
    		Preferences pathsPref = preferences.node("qt.library.path");
    		qtlibpath = pathsPref.get(key, "");
    		boolean setPref = false;
    		if(!qtlibpath.isEmpty()){
    			File libDir = new File(qtlibpath);
				if(!libDir.exists()) {
					qtlibpath = "";
					pathsPref.remove(key);
				}
    		}
    		if(qtlibpath.isEmpty()) {
	    		String exeName = "qmake" + QtJambi_LibraryUtilities.qtMajorVersion;
	    		try {
					Process process = Runtime.getRuntime().exec(new String[]{exeName, "-query", "QT_INSTALL_LIBS"});
					byte[] data;
					try(InputStream input = process.getInputStream()){
						process.waitFor();
						data = input.readAllBytes();
					}
					if(data!=null) {
						qtlibpath = new String(data);
						setPref = true;
					}
				} catch (Exception e) {
				}
    		}
    		if(!qtlibpath.isEmpty()){
    			File libDir = new File(qtlibpath);
				if(libDir.exists()) {
					String libPaths = System.getProperty("java.library.path");
					if(libPaths==null)
						libPaths = libDir.getAbsolutePath();
					else
						libPaths += File.pathSeparator + libDir.getAbsolutePath();
					System.setProperty("java.library.path", libPaths);
					if(setPref) {
						pathsPref.put(key, libDir.getAbsolutePath());
						try {
							pathsPref.sync();
							preferences.sync();
						} catch (Exception e) {
						}
					}
				}
    		}
    	}
        if(jambiSourcesDir!=null) {
        	switch (operatingSystem) {
        	case MacOS:
				logger.log(Level.INFO, ()->String.format("Call debugger command: set substitute-path ../../../../../sources/ %1$s/", new File(jambiSourcesDir, "sources").getAbsolutePath()));
				break;
        	case Windows:
        		if(!isMinGWBuilt()) {
        			logger.log(Level.INFO, ()->String.format("Call debugger command: srcpath %1$s", new File(jambiSourcesDir, "sources").getAbsolutePath()));
        			break;
        		}
			default:
				logger.log(Level.INFO, ()->String.format("Call debugger command: set substitute-path ../sources/ %1$s/", new File(jambiSourcesDir, "sources").getAbsolutePath()));
				break;
    		}
        }
    	java.io.File coreLib;
    	try{
    		coreLib = loadNativeLibrary(Object.class, qtlibAvailability, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
    		if(coreLib!=null)
    			qtLibraryPath = coreLib.getParentFile();
        } catch(UnsatisfiedLinkError t) {
            LibraryUtility.analyzeUnsatisfiedLinkError(t, qtlibAvailability.file, qtlibAvailability, null);
            throw t;
		}finally {
			if(dontUseQtFrameworks==null) {
				dontUseQtFrameworks = Boolean.FALSE;
			}
		}
    	switch (operatingSystem) {
    	case Android:{
	    		Availability guiAvailability = getLibraryAvailability("Qt", "Gui", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
	    		loadNativeLibrary(Object.class, guiAvailability, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
	    		guiAvailability = getLibraryAvailability(null, "plugins_platforms_qtforandroid", LIBINFIX, null, configuration, null, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
	    		loadNativeLibrary(Object.class, guiAvailability, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion);
	    	}
			break;
		default:
			break;
    	}
    	Availability[] qtjambiOrigin = {null};
    	java.io.File qtjambiLib;
        try{
            qtjambiLib = loadQtJambiLibrary(LibraryUtility.class, null, "QtJambi", qtjambiOrigin, QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
            if(dontLoadLibraries) {
            	// LibraryExtractor: libraries are only extracted, nothing native may be called
            	return;
            }
            if(LibraryUtility.operatingSystem!=OperatingSystem.Android) {
                List<String> paths = new ArrayList<>();
                String path;
                switch(LibraryUtility.operatingSystem) {
                case MacOS:
                    path = QtUtilities.getenv("DYLD_LIBRARY_PATH");
                    String path2 = QtUtilities.getenv("DYLD_FRAMEWORK_PATH");
                    List<String> paths2 = new ArrayList<>();
                	String dir;
                    if(qtjambiLib.getParentFile().getName().equals(""+QtJambi_LibraryUtilities.qtJambiPatch)
                    		&& qtjambiLib.getParentFile().getParentFile().getName().equals("Versions")
                    		&& qtjambiLib.getParentFile().getParentFile().getParentFile().getName().endsWith(".framework")) {
                    	dir = qtjambiLib.getParentFile().getParentFile().getParentFile().getParentFile().getAbsolutePath();
                        paths2.remove(dir);
                        paths2.add(0, dir);
                    	if(debugInfoDeployment) {
                            String sources = new File(qtjambiLib.getParentFile().getParentFile().getParentFile().getParentFile().getParentFile(), "sources").getAbsolutePath();
                            QtUtilities.putenv("SOURCE_PATH", sources);
                            QtUtilities.putenv("SRCROOT", sources);
                        }
                    }else {
                    	dir = qtjambiLib.getParentFile().getAbsolutePath();
                    }
                    paths.remove(dir);
                    paths.add(0, dir);
                    if(coreLib.getParentFile().getName().equals(""+QtJambi_LibraryUtilities.qtJambiPatch)
                    		&& coreLib.getParentFile().getParentFile().getName().equals("Versions")
                    		&& coreLib.getParentFile().getParentFile().getParentFile().getName().endsWith(".framework")) {
                    	dir = coreLib.getParentFile().getParentFile().getParentFile().getParentFile().getAbsolutePath();
                        paths2.remove(dir);
                        paths2.add(0, dir);
                    }else {
                    	dir = coreLib.getParentFile().getAbsolutePath();
                    }
                    paths.remove(dir);
                    paths.add(0, dir);
                    if(path2!=null && !path2.isEmpty()) {
                        for(String p : path2.split("\\"+java.io.File.pathSeparator)) {
                            if(!paths2.contains(p))
                                paths2.add(0, p);
                        }
                    }
                    path2 = String.join(java.io.File.pathSeparator, paths2);
                    QtUtilities.putenv("DYLD_FRAMEWORK_PATH", path2);
                    if(debugInfoDeployment) {
                        QtUtilities.putenv("DWARF_DSYM_FOLDER_PATH", path2);
                    }
                    break;
                case Windows:
                    path = QtUtilities.getenv("PATH");
                    paths.remove(qtjambiLib.getParentFile().getAbsolutePath());
                    paths.add(0, qtjambiLib.getParentFile().getAbsolutePath());
                    paths.remove(coreLib.getParentFile().getAbsolutePath());
                    paths.add(0, coreLib.getParentFile().getAbsolutePath());
                    break;
                default:
                    path = QtUtilities.getenv("LD_LIBRARY_PATH");
                    paths.remove(qtjambiLib.getParentFile().getAbsolutePath());
                    paths.add(0, qtjambiLib.getParentFile().getAbsolutePath());
                    paths.remove(coreLib.getParentFile().getAbsolutePath());
                    paths.add(0, coreLib.getParentFile().getAbsolutePath());
                    break;
                }
                if(path!=null && !path.isEmpty()) {
                    for(String p : path.split("\\"+java.io.File.pathSeparator)) {
                        if(!paths.contains(p))
                            paths.add(p);
                    }
                }
                path = String.join(java.io.File.pathSeparator, paths);
                switch(LibraryUtility.operatingSystem) {
                case MacOS:
                    QtUtilities.putenv("DYLD_LIBRARY_PATH", path);
                    break;
                case Windows:
                    QtUtilities.putenv("PATH", path);
//                    System.out.println("setting PATH="+path);
//                    System.out.println("testing PATH="+System.getenv("PATH"));
                    break;
                default:
                    QtUtilities.putenv("LD_LIBRARY_PATH", path);
                    if(debugInfoDeployment) {
                        QtUtilities.putenv("DEBUGINFODIR", path);
                        String sources = new File(qtjambiLib.getParentFile().getParentFile(), "sources").getAbsolutePath();
                        QtUtilities.putenv("SOURCE_PATH", sources);
                        QtUtilities.putenv("SRCROOT", sources);
                    }
                    break;
                }
            }
        } catch(UnsatisfiedLinkError t) {
            LibraryUtility.analyzeUnsatisfiedLinkError(t, coreLib, qtlibAvailability, qtjambiOrigin[0]);
            throw t;
        }
        int version;
        try {
        	version = qtJambiVersion();
        } catch(UnsatisfiedLinkError t) {
        	final List<String> qtjambiLibraryBuilds = readVersion(qtjambiLib, "QtJambi ".getBytes(StandardCharsets.US_ASCII));
        	if(qtjambiLibraryBuilds.isEmpty()) {
            	throw new UnsatisfiedLinkError("Cannot combine QtJambi " 
    					+ QtJambi_LibraryUtilities.qtMajorVersion + "." 
    					+ QtJambi_LibraryUtilities.qtMinorVersion + "." 
    					+ QtJambi_LibraryUtilities.qtJambiPatch + " with outdated native library.");        		
        	}else {
        		String qtjambiLibraryBuild = qtjambiLibraryBuilds.get(0);
            	throw new UnsatisfiedLinkError("Cannot combine QtJambi " 
    					+ QtJambi_LibraryUtilities.qtMajorVersion + "." 
    					+ QtJambi_LibraryUtilities.qtMinorVersion + "." 
    					+ QtJambi_LibraryUtilities.qtJambiPatch + " with native library "+qtjambiLibraryBuild+".");        		
        	}
        }
        int majorVersion = (version >> 16) & 0xff;
        int minorVersion = (version >> 8) & 0xff;
        int patchVersion = version & 0xff;
        if(majorVersion!=QtJambi_LibraryUtilities.qtMajorVersion || minorVersion!=QtJambi_LibraryUtilities.qtMinorVersion || patchVersion!=QtJambi_LibraryUtilities.qtJambiPatch) {
        	throw new UnsatisfiedLinkError("Cannot combine QtJambi " 
					+ QtJambi_LibraryUtilities.qtMajorVersion + "." 
					+ QtJambi_LibraryUtilities.qtMinorVersion + "." 
					+ QtJambi_LibraryUtilities.qtJambiPatch + " with native library "
					+ majorVersion + "." 
					+ minorVersion + "." 
					+ patchVersion + ".");
        }
        String _qtJambiConfFile = null;
        if(qtLibraryPath!=null && jambiDeploymentDir!=null) {
        	if(jambiDeploymentDir.equals(qtLibraryPath.getParentFile()) || jambiDeploymentDir.getAbsolutePath().contains(qtLibraryPath.getParentFile().getAbsolutePath())) {
	        	File file = new File(new File(qtLibraryPath.getParentFile(), "bin"), "qt.conf");
	        	if(file.exists()) {
	        		_qtJambiConfFile = file.getAbsolutePath();
	        	}
        	}
        }
        ResourceUtility.initialize(_qtJambiConfFile);
    }
    private static native int qtJambiVersion();

    static void loadQtJambiLibrary(Class<?> callerClass, String library) {
    	RetroHelper.enableNativeAccessOnModule(callerClass);
    	LibVersion libVersion = getLibVersion(callerClass);
    	try {
    		loadQtJambiLibrary(callerClass, "QtJambi", library, null, libVersion.qtMajorVersion, libVersion.qtMinorVersion, libVersion.qtJambiPatch);
    	} catch (RuntimeException | Error e) {
			if(libVersion.qtMajorVersion!=QtJambi_LibraryUtilities.qtMajorVersion 
					|| libVersion.qtMinorVersion!=QtJambi_LibraryUtilities.qtMinorVersion
					|| libVersion.qtJambiPatch!=QtJambi_LibraryUtilities.qtJambiPatch) {
				throw new LinkageError("Cannot combine QtJambi" + library + " " 
					+ libVersion.qtMajorVersion + "." 
					+ libVersion.qtMinorVersion + "." 
					+ libVersion.qtJambiPatch + " with QtJambi " 
					+ QtJambi_LibraryUtilities.qtMajorVersion + "." 
					+ QtJambi_LibraryUtilities.qtMinorVersion + "." 
					+ QtJambi_LibraryUtilities.qtJambiPatch + ".", e);
			}
			throw e;
		}
    }
    
    static void loadJambiLibrary(Class<?> callerClass, String library) {
    	LibVersion libVersion = getLibVersion(callerClass);
    	try {
    		loadQtJambiLibrary(callerClass, null, library, null, libVersion.qtMajorVersion, libVersion.qtMinorVersion, libVersion.qtJambiPatch);
    	} catch (RuntimeException | Error e) {
			if(libVersion.qtMajorVersion!=QtJambi_LibraryUtilities.qtMajorVersion 
					|| libVersion.qtMinorVersion!=QtJambi_LibraryUtilities.qtMinorVersion
					|| libVersion.qtJambiPatch!=QtJambi_LibraryUtilities.qtJambiPatch) {
				throw new LinkageError("Cannot combine " + library + " " 
					+ libVersion.qtMajorVersion + "." 
					+ libVersion.qtMinorVersion + "." 
					+ libVersion.qtJambiPatch + " with QtJambi " 
					+ QtJambi_LibraryUtilities.qtMajorVersion + "." 
					+ QtJambi_LibraryUtilities.qtMinorVersion + "." 
					+ QtJambi_LibraryUtilities.qtJambiPatch + ".", e);
			}
			throw e;
		}
    }
    
    private static File loadQtJambiLibrary(Class<?> callerClass, String prefix, String library, Availability[] originOut, int... versionArray) {
    	Availability availability = getQtJambiLibraryAvailability(prefix, library, null, null, configuration, null, versionArray);
    	if(!availability.isAvailable()
    			&& versionArray!=null 
        		&& versionArray.length==3 
        		&& !noNativeDeployment) {
        	String className = callerClass.getName();
        	int idx = className.lastIndexOf('.');
        	className = className.substring(idx+1);
        	URL _classURL = callerClass.getResource(className+".class");
        	if(_classURL!=null) {
	        	int index;
	        	String classURL = _classURL.toString();
	    		File jarFile = null;
		    	if(classURL.startsWith("jar:file:") && (index = classURL.indexOf("!/"))>0) {
		    		String jarFileURL = classURL.substring(4, index);
		    		try {
						jarFile = new File(CoreUtility.createURL(jarFileURL).toURI());
					} catch (Exception e) {
						jarFile = new File(jarFileURL.substring(5));
					}
		    	}
		    	if(jarFile==null || !jarFile.exists()) {
		    		try {
						URLConnection connection = _classURL.openConnection();
						if(connection instanceof JarURLConnection) {
							jarFile = new File(((JarURLConnection) connection).getJarFile().getName());
						}
					} catch (Throwable e) {
					}
		    	}
	    		if(jarFile!=null && jarFile.exists()) {
	    			final File directory;
	    			if(isNativeSubdir) {
	    				directory = new File(jarFile.getParentFile(), "native");
	    			}else {
	    				directory = jarFile.getParentFile();
	    			}
	    			final File debuginfoDirectory;
	    			if(isDebuginfoSubdir) {
	    				debuginfoDirectory = new File(jarFile.getParentFile(), "debuginfo");
	    			}else {
	    				debuginfoDirectory = jarFile.getParentFile();
	    			}
	    			String fileName = jarFile.getName();
	    			String qtjambiVersion = String.format("-%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]);
    				index = fileName.indexOf(qtjambiVersion+".jar");
	    			if(index>0) {
	    				String moduleName = fileName.substring(0, index);
		    			String infix = "-native-" + osArchName;
		    			String dinfix = "-debuginfo-" + osArchName;
		    			if(configuration==LibraryBundle.Configuration.Debug)
		    				infix += "-debug";
		    			final File _directory;
		    			final File _debuginfoDirectory;
		    			if(isGradleCache) {
		    				File __directory = directory;
		    				File dir = new File(new File(directory.getParentFile().getParentFile().getParentFile(), moduleName + infix), String.format("%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]));
		    				if(dir.isDirectory()) {
		    					for(File subdir : dir.listFiles()) {
		    						if(subdir.isDirectory() && new File(subdir, moduleName + infix + qtjambiVersion+".jar").exists()) {
		    							__directory = subdir;
		    							break;
		    						}
		    					}
		    				}
		    				File __debuginfoDirectory = directory;
		    				dir = new File(new File(directory.getParentFile().getParentFile().getParentFile(), moduleName + dinfix), String.format("%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]));
		    				if(dir.isDirectory()) {
		    					for(File subdir : dir.listFiles()) {
		    						if(subdir.isDirectory() && new File(subdir, moduleName + dinfix + qtjambiVersion+".jar").exists()) {
		    							__debuginfoDirectory = subdir;
		    							break;
		    						}
		    					}
		    				}
		    				_directory = __directory;
		    				_debuginfoDirectory = __debuginfoDirectory;
		    			}else if(isMavenRepo) {
		    				_directory = new File(new File(directory.getParentFile().getParentFile(), moduleName + infix), String.format("%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]));
		    				_debuginfoDirectory = new File(new File(directory.getParentFile().getParentFile(), moduleName + dinfix), String.format("%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]));
		    			}else {
		    				_directory = directory;
		    				_debuginfoDirectory = debuginfoDirectory;
		    			}
		    			File nativeFile = new File(_directory, moduleName + infix + qtjambiVersion+".jar");
		    			if(!nativeFile.exists()) {
		    				nativeFile = new File(jarFile.getParentFile(), moduleName + infix + qtjambiVersion+".jar");
		    			}
		    			if(nativeFile.exists() && !dontSearchDeploymentSpec) {
		    				try {
								URL nativeFileURL = CoreUtility.createURL("jar:"+nativeFile.toURI()+DEPLOY_XML_IN_JAR);
								LibraryBundle deployment = null;
								synchronized(loadedNativeDeploymentUrls) {
									if(!loadedNativeDeploymentUrls.contains(nativeFileURL)) {
										loadedNativeDeploymentUrls.add(nativeFileURL);
										URL debuginfoFileURL = null;
										File debuginfoFile = null;
										if(debugInfoDeployment && configuration!=LibraryBundle.Configuration.Debug) {
											debuginfoFile = new File(_debuginfoDirectory, moduleName + dinfix + qtjambiVersion+".jar");
											if(!debuginfoFile.exists()) {
												debuginfoFile = new File(jarFile.getParentFile(), moduleName + dinfix + qtjambiVersion+".jar");
							    			}
											if(debuginfoFile.exists()) {
												debuginfoFileURL = CoreUtility.createURL("jar:"+debuginfoFile.toURI()+DEPLOY_XML_IN_JAR);
											}else {
												debuginfoFile = null;
											}
										}
										File _debuginfoFile = debuginfoFile;
										File _nativeFile = nativeFile;
										logger.log(Level.FINEST, ()->_debuginfoFile==null ? String.format("Extracting libraries from %1$s", _nativeFile.getAbsolutePath()) : String.format("Extracting libraries from %1$s and %2$s", _nativeFile.getAbsolutePath(), _debuginfoFile.getAbsolutePath()));
										deployment = prepareNativeDeployment(nativeFileURL, debuginfoFileURL, nativeFile.getName(), null);
										if(deployment != null 
												&& String.format("%1$s.%2$s.%3$s", versionArray[0], versionArray[1], versionArray[2]).equals(deployment.version())
												&& deployment.configuration()==configuration
												&& (nativeDeployments.isEmpty() || deployment.compiler().equals(nativeDeployments.get(0).compiler()))) {
						                	if("qtjambi".equals(deployment.module()))
						                		nativeDeployments.add(0, deployment);
						                	else
						                		nativeDeployments.add(deployment);
						                	if(qtJambiLibraryPath==null) {
							                	switch (operatingSystem) {
							                    case Windows:
							                    	qtJambiLibraryPath = new File(deployment.extractionDir(), "bin");
							                    	break;
							                	default:
							                		qtJambiLibraryPath = new File(deployment.extractionDir(), "lib");
							                		break;
							                	}
						                	}
						                }else {
						                	deployment = null;
						                }
									}
								}
								if(deployment!=null) {
				                	availability = getQtJambiLibraryAvailability(prefix, library, null, null, configuration, moduleName + infix, versionArray);
								}
							} catch (ParserConfigurationException | SAXException | ZipException e) {
								logger.log(Level.WARNING, String.format("Unable to load native libraries from %1$s: %2$s", nativeFile.getName(), e.getMessage()), e);
							} catch (IOException e) {
							}
		    			}else {
		    				availability = getQtJambiLibraryAvailability(prefix, library, null, null, configuration, moduleName + infix, versionArray);
		    			}
	    			}
	    		}
        	}
        }
    	if(originOut!=null && originOut.length>0) {
    		originOut[0] = availability;
    	}
        return loadNativeLibrary(callerClass, availability, versionArray);
    }

	static void loadQtLibrary(Class<?> callerClass, String library, LibraryRequirementMode libraryRequirementMode, String...platforms) {
    	if(platforms!=null && platforms.length>0) {
			boolean skip = true;
			for(String platform : platforms) {
				if(osArchName.startsWith(platform)) {
					skip = false;
					break;
				}
			}
			if(skip)
				return;
		}
    	LibVersion libVersion = getLibVersion(callerClass);
    	Availability availability = getLibraryAvailability("Qt", library, LIBINFIX, null, configuration, null, libVersion.qtMajorVersion, libVersion.qtMinorVersion);
    	switch(libraryRequirementMode) {
		case ProvideOnly:
			availability.extractLibrary();
			return;
		case Optional:
			if(!availability.isAvailable()) {
				logger.log(Level.FINEST, ()->String.format("Library unavailable: %1$s", library));
				return;
			}
			break;
		default:
			break;
    	}
    	try {
    		switch(library) {
    		case "Qml":
				isQmlLoaded.set(true);
				LibraryBundle.deployQml();
				break;
    		case "OpenGL":
    			// QtOpenGL is loaded by all modules using OpenGL (OpenGL, Quick, 3D, WebEngine, ...).
    			awaitSoftwareOpenGL();
    			break;
    		}
			loadNativeLibrary(Object.class, availability, libVersion.qtMajorVersion, libVersion.qtMinorVersion);
		} catch (RuntimeException | Error e) {
			switch(libraryRequirementMode) {
			case Optional:
	        	logger.log(Level.FINEST, ()->e.getMessage());
				return;
			default:
				break;
			}
			if(libVersion.qtMajorVersion!=QtJambi_LibraryUtilities.qtMajorVersion
					|| libVersion.qtMinorVersion!=QtJambi_LibraryUtilities.qtMinorVersion) {
				throw new LinkageError("Cannot combine Qt" + library + " " + libVersion.qtMajorVersion + "." + libVersion.qtMinorVersion + " with Qt " + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + ".", e);
			}
			throw e;
		}
    }
    
    static void loadUtilityLibrary(String library, String version, LibraryRequirementMode libraryRequirementMode, String...platforms) {
    	if(platforms!=null && platforms.length>0) {
			boolean skip = true;
			for(String platform : platforms) {
				if(osArchName.startsWith(platform)) {
					skip = false;
					break;
				}
			}
			if(skip)
				return;
		}
    	if(libraryRequirementMode==LibraryRequirementMode.ProvideOnly
    			&& "opengl32sw".equals(library)
    			&& !"eager".equals(softwareOpenGLMode)
    			&& softwareOpenGLExtraction!=null) {
    		// extracted in background or when QtOpenGL is loaded, see awaitSoftwareOpenGL()
    		return;
    	}
    	Availability availability = getLibraryAvailability(null, library, LIBINFIX, version, configuration, null);
    	switch(libraryRequirementMode) {
		case ProvideOnly:
			availability.extractLibrary();
			return;
		case Optional:
			if(!availability.isAvailable()) {
				if(library.startsWith("icu")) {
					if(LIBINFIX==null || LIBINFIX.isEmpty()) {
						availability = getLibraryAvailability(null, library, null, "", configuration, null);
					}else {
						availability = getLibraryAvailability(null, library, null, version, configuration, null);
						if(!availability.isAvailable())
							availability = getLibraryAvailability(null, library, null, "", configuration, null);
					}
				}
				return;
			}
			try {
				loadNativeLibrary(Object.class, availability, null);
			}catch(RuntimeException | Error t){
				logger.log(Level.FINEST, "Unable to load optional library "+library, t);
			}
			break;
		default:
	    	loadNativeLibrary(Object.class, availability, null);
			break;
    	}
    }
    
    private static LibVersion getLibVersion(Class<?> callerClass) {
    	return qtJambiVersionsByClass.computeIfAbsent(callerClass, cls -> {
    		// the initializers of a package's additional native libraries are subclasses of QtJambi_LibraryUtilities
    		if(callerClass.getSimpleName().equals("QtJambi_LibraryUtilities")
    				|| (callerClass.getSuperclass()!=null && callerClass.getSuperclass().getSimpleName().equals("QtJambi_LibraryUtilities"))) {
    			io.qt.ModuleVersion moduleVersion = callerClass.getAnnotation(io.qt.ModuleVersion.class);
    			if(moduleVersion!=null) {
    				return new LibVersion(moduleVersion.major(), moduleVersion.minor(), moduleVersion.patch());
    			}
	    		try {
	    			int qtMajorVersion = ReflectionUtility.readField(null, callerClass, "qtMajorVersion", int.class);
	    			int qtMinorVersion = ReflectionUtility.readField(null, callerClass, "qtMinorVersion", int.class);
	    			int qtJambiPatch = ReflectionUtility.readField(null, callerClass, "qtJambiPatch", int.class);
	    			return new LibVersion(qtMajorVersion, qtMinorVersion, qtJambiPatch);
	    		}catch(Throwable t) {}
	    		
	        	URL _classURL = callerClass.getResource(callerClass.getSimpleName()+".class");
	        	if(_classURL!=null) {
		        	int index;
		        	String classURL = _classURL.toString();
		    		File jarFile = null;
			    	if(classURL.startsWith("jar:file:") && (index = classURL.indexOf("!/"))>0) {
			    		String jarFileURL = classURL.substring(4, index);
			    		try {
							jarFile = new File(CoreUtility.createURL(jarFileURL).toURI());
						} catch (Exception e) {
							jarFile = new File(jarFileURL.substring(5));
						}
			    	}
			    	if(jarFile==null || !jarFile.exists()) {
			    		try {
							URLConnection connection = _classURL.openConnection();
							if(connection instanceof JarURLConnection) {
								jarFile = new File(((JarURLConnection) connection).getJarFile().getName());
							}
						} catch (Throwable e) {
						}
			    	}
			    	if(jarFile!=null && jarFile.exists()) {
			    		String fileName = jarFile.getName();
			    		if(fileName.endsWith(".jar") && (index = fileName.lastIndexOf('-'))>0) {
			    			fileName = fileName.substring(index+1);
			    			String[] versionString = fileName.split("\\.");
			    			return new LibVersion(Integer.parseInt(versionString[0]), Integer.parseInt(versionString[1]), Integer.parseInt(versionString[2]));
			    		}
			    	}
	        	}
    		}
    		return new LibVersion(QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
    	});
    }
    
    public static boolean isMinGWBuilt() {
		return Boolean.TRUE.equals(isMinGWBuilt);
	}
    
    static boolean isAvailableQtLibrary(Class<?> callerClass, String library) {
    	LibVersion version = getLibVersion(callerClass);
    	return getLibraryAvailability("Qt", library, LIBINFIX, null, configuration, null, version.qtMajorVersion, version.qtMinorVersion).isAvailable();
    }
    
    static Availability getQtLibraryAvailability(Class<?> callerClass, String library) {
    	LibVersion version = getLibVersion(callerClass);
    	return getLibraryAvailability("Qt", library, LIBINFIX, null, configuration, null, version.qtMajorVersion, version.qtMinorVersion);
    }
    
    static boolean isAvailableLibrary(String library, String version) {
    	if(version!=null && !version.isEmpty()) {
	    	String[] parts = version.split("\\.");
	    	int[] iparts = new int[parts.length];
	    	for (int i = 0; i < iparts.length; i++) {
	    		try {
					iparts[i] = Integer.parseInt(parts[i]);
				} catch (Exception e) {
					iparts = null;
					break;
				}
			}
	    	if(iparts!=null)
	    		return getLibraryAvailability(null, library, null, null, configuration, null, iparts).isAvailable();
    	}
    	return getLibraryAvailability(null, library, null, version, configuration, null).isAvailable();
    }
    
    private static class Availability{
    	public Availability(String libraryRawName, File file, String libFormat, List<String> replacements, String expectedModuleName) {
			super();
			this.libraryRawName = libraryRawName;
			this.file = file;
			this.entry = null;
			this.libFormat = libFormat;
			this.replacements = replacements;
			this.expectedModuleName = expectedModuleName;
		}
    	public Availability(String libraryRawName, String libFormat, List<String> replacements, String expectedModuleName) {
			super();
			this.libraryRawName = libraryRawName;
			this.file = null;
			this.entry = null;
			this.libFormat = libFormat;
			this.replacements = replacements;
			this.expectedModuleName = expectedModuleName;
		}
    	public Availability(String libraryRawName, Library entry, File file, String libFormat, Iterable<String> replacements, String expectedModuleName) {
			super();
			this.libraryRawName = libraryRawName;
			this.file = file;
			this.entry = entry;
			this.libFormat = libFormat;
			this.replacements = replacements;
			this.expectedModuleName = expectedModuleName;
		}
    	final String libraryRawName;
		final File file;
		final Library entry;
		final Iterable<String> replacements;
		final String libFormat;
		final String expectedModuleName;
		boolean isAvailable() {
			return (file!=null && file.exists()) || entry!=null;
		}
		
		void extractLibrary() {
			if(entry!=null && entry.isExtracting() && !entry.isLoaded()) {
				try {
        			entry.extract();
				} catch (Throwable e1) {
					throw new QLibraryNotLoadedError("Unable to extract library "+entry.getName()+notWritableHint(), e1);
				}
			}
		}
    }

    private static Availability getQtJambiLibraryAvailability(String qtprefix, String library, String libInfix, String versionStrg, LibraryBundle.Configuration configuration, String expectedModuleName, int... version) {
    	List<String> replacements = new ArrayList<>();
    	int idx = library.lastIndexOf('/');
    	String libPath = "";
    	if(idx>0) {
    		libPath = library.substring(0, idx+1);
    		library = library.substring(idx+1);
    	}
    	String libFormat = qtjambiLibraryName(qtprefix, library, dontUseQtJambiFrameworks!=null && dontUseQtJambiFrameworks, configuration, replacements, version);
    	Availability av = getLibraryAvailability(libPath, qtprefix==null ? library : qtprefix+library, libFormat, replacements, expectedModuleName);
    	if(!av.isAvailable() && operatingSystem==OperatingSystem.MacOS && dontUseQtJambiFrameworks!=null && dontUseQtJambiFrameworks) {
			libFormat = qtjambiLibraryName(qtprefix, library, false, configuration, replacements, version);
			Availability av2 = getLibraryAvailability(libPath, qtprefix==null ? library : qtprefix+library, libFormat, replacements, expectedModuleName);
			if(av2.isAvailable())
				av = av2;
    	}
    	return av;
    }

    private static Availability getLibraryAvailability(String qtprefix, String library, String libInfix, String versionStrg, LibraryBundle.Configuration configuration, String expectedModuleName, int... version) {
    	List<String> replacements = new ArrayList<>();
    	int idx = library.lastIndexOf('/');
    	String libPath = "";
    	if(idx>0) {
    		libPath = library.substring(0, idx+1);
    		library = library.substring(idx+1);
    	}
    	String libFormat = qtLibraryName(qtprefix, library, libInfix, versionStrg, configuration, replacements, version);  // "QtDBus" => "libQtDBus.so.4"
    	return getLibraryAvailability(libPath, qtprefix==null ? library : qtprefix+library, libFormat, replacements, expectedModuleName);
    }
    
    private static List<String> computeLibraryPaths(){
    	String libPaths = System.getProperty("io.qt.library-path-override");
    	String libPaths2 = null;
    	if (libPaths == null || libPaths.length() == 0) {
            libPaths = System.getProperty("java.library.path");
        }
    	List<String> libraryPaths = new ArrayList<>();
        if (libPaths != null)
        	libraryPaths.addAll(Arrays.asList(libPaths.split("\\"+File.pathSeparator)));
        switch (operatingSystem) {
        case Windows:
    		libPaths = System.getenv("PATH");
        	break;
        case MacOS: 
    		libPaths = System.getenv("DYLD_FRAMEWORK_PATH");
    		libPaths2 = System.getenv("DYLD_LIBRARY_PATH");
        	break;
    	default:
    		libPaths = System.getenv("LD_LIBRARY_PATH");
    	}
        if (libPaths != null)
            libraryPaths.addAll(ldLibraryPaths.computeIfAbsent(libPaths, LibraryUtility::splitPath));
        if (libPaths2 != null)
            libraryPaths.addAll(ldLibraryPaths.computeIfAbsent(libPaths2, LibraryUtility::splitPath));
        synchronized(loadedNativeDeploymentUrls) {
	        if(qtJambiLibraryPath!=null)
	        	libraryPaths.add(qtJambiLibraryPath.getAbsolutePath());
        }
        switch (operatingSystem) {
        case Windows:
        	libraryPaths.add(new File(jambiDeploymentDir, "bin").getAbsolutePath());
        	if(jambiJarDir!=null && new File(jambiJarDir, "bin").isDirectory())
        		libraryPaths.add(new File(jambiJarDir, "bin").getAbsolutePath());
        	break;
    	default:
    		libraryPaths.add(new File(jambiDeploymentDir, "lib").getAbsolutePath());
        	if(jambiJarDir!=null && new File(jambiJarDir, "lib").isDirectory())
        		libraryPaths.add(new File(jambiJarDir, "lib").getAbsolutePath());
    		break;
    	}
        
        if (System.getProperties().containsKey("io.qt.library-path-override")) {
//            reporter.report(" - using 'io.qt.library-path-override'");
        	libraryPaths.addAll(javaLibraryPathOverrides.computeIfAbsent(System.getProperty("io.qt.library-path-override"), LibraryUtility::splitPath));
        } else {
//            reporter.report(" - using 'java.library.path'");
        	libraryPaths.addAll(javaLibraryPaths.computeIfAbsent(System.getProperty("java.library.path"), LibraryUtility::splitPath));
        }
        
        return mergeJniLibdir(libraryPaths);
    }
    
    private static Availability getLibraryAvailability(String libPath, String libraryRawName, String libFormat, List<String> replacements, String expectedModuleName) {
    	if(operatingSystem!=OperatingSystem.Android
    			&& !useStaticLibs) {
	    	List<String> libraryPaths = null;
	        // search active deploymentSpec for existance of library
	        Iterator<String> iter = replacements.iterator();
	        do {
	        	String lib;
	        	if(!iter.hasNext()) {
	        		lib = libFormat;
	        	}else {
	        		lib = String.format(libFormat, iter.next());
	        	}
	        	if(!noNativeDeployment) {
		        	Library entry = LibraryBundle.findLibrary(libPath, lib);
		        	if(entry!=null) {
		        		return new Availability(libraryRawName, entry, entry.extractionPath(), libFormat, replacements, expectedModuleName);
		        	}
	        	}
	        	if(libraryPaths==null)
	        		libraryPaths = computeLibraryPaths();
		        for (String path : libraryPaths) {
		        	File dir;
		        	if(!libPath.isEmpty()) {
		        		dir = new File(path, File.separatorChar=='/' ? libPath : libPath.replace('/', '\\'));
		        	}else {
		        		dir = new File(path);
		        	}
		            File f = new File(dir, lib);
		            if (f.exists()) {
		            	return new Availability(libraryRawName, f, libFormat, replacements, expectedModuleName);
		            }
		        }
	        }while(iter.hasNext());
    	}else if(operatingSystem==OperatingSystem.Android){
    		String libraryFilePath = libraryFilePath();
    		File dir = new File(libraryFilePath).getParentFile();
    		if(!libPath.isEmpty()) {
    			dir = new File(dir, libPath);
    		}
	        Iterator<String> iter = replacements.iterator();
	        do {
	        	String lib;
	        	if(!iter.hasNext()) {
	        		lib = libFormat;
	        	}else {
	        		lib = String.format(libFormat, iter.next());
	        	}
	    		File f = new File(dir, "lib"+lib+".so");
	    		if (f.exists()) {
	            	return new Availability(libraryRawName, f, libFormat, replacements, expectedModuleName);
	            }
	        }while(iter.hasNext());
    	}
        return new Availability(libraryRawName, libFormat, replacements, expectedModuleName);
    }
    
    private static native String libraryFilePath();

    /**
     * Returns a classloader for current context...
     * @return The classloader
     */
    private static ClassLoader classLoader() {
        ClassLoader loader = Thread.currentThread().getContextClassLoader();
        if (loader == null) {
            loader = LibraryUtility.class.getClassLoader();
            assert(loader != null);
        }
        return loader;
    }

    private static File loadNativeLibrary(Class<?> callerClass, Availability availability, int... versionArray) {
        try {
        	if(loadedLibraries.contains(availability.libFormat))
        		return null;
        	if(operatingSystem==OperatingSystem.Android || useStaticLibs) {
    	        ClassLoader callerClassLoader = callerClass.getClassLoader();
        		if(callerClassLoader==LibraryUtility.class.getClassLoader()
                		|| callerClassLoader==Object.class.getClassLoader()) {
        			Runtime.getRuntime().loadLibrary(availability.libFormat);
    			}else {
                	libraryLoader.accept(callerClass, availability.libFormat);
                }
                loadedLibraries.add(availability.libFormat);
        		return null;
        	}else {
    	    	if(availability.entry!=null && availability.entry.isLoaded()) {
    				File result = availability.entry.extractionPath();
    		        if(operatingSystem==OperatingSystem.MacOS && (dontUseQtFrameworks==null || !dontUseQtFrameworks) && qtLibraryPath==null
    		        		&& !result.getName().endsWith(".dylib") && !result.getName().endsWith(".jnilib")) {
    		        	result = result.getParentFile().getParentFile().getParentFile();
    		        }
    	            return result;
    			}
    	        ClassLoader callerClassLoader = callerClass.getClassLoader();
    	        boolean qmlLoaded = isQmlLoaded.get();
    	        File libFile = availability.file;
    	        if(libFile==null && availability.entry!=null) {
    	    		libFile = availability.entry.extractionPath();
    	        }
    	        if(libFile==null) {
    	        	List<String> fileNames = new ArrayList<>();
    	        	Iterator<String> iter = availability.replacements.iterator();
    		        do {
    		        	if(!iter.hasNext()) {
    		        		fileNames.add(availability.libFormat);
    		        	}else {
    		        		fileNames.add(String.format(availability.libFormat, iter.next()));
    		        	}
    		        }while(iter.hasNext());
    	    		String message;
    		        if(availability.entry!=null) {
    		        	message = String.format("Library %1$s (%2$s) was not found in %3$s", availability.libraryRawName, String.join(", ", fileNames), availability.entry.bundle().origin());
    		        }else {
    		        	if(availability.expectedModuleName!=null) {
    		        		message = String.format("Library %1$s (%2$s) was not found due to missing module '%3$s'", availability.libraryRawName, String.join(", ", fileNames), availability.expectedModuleName);
    		        	}else {
		    	    		if (System.getProperties().containsKey("io.qt.library-path-override")) {
		    	    			message = String.format("Library %1$s (%2$s) was not found in 'io.qt.library-path-override=%3$s%4$s%5$s'", availability.libraryRawName, String.join(", ", fileNames), System.getProperty("io.qt.library-path-override"), File.pathSeparator, jambiDeploymentDir);
		    				}else {
		    	    			message = String.format("Library %1$s (%2$s) was not found in 'java.library.path=%3$s%4$s%5$s'", availability.libraryRawName, String.join(", ", fileNames), System.getProperty("java.library.path"), File.pathSeparator, jambiDeploymentDir);
		    				}
    		        	}
    		        }
    				throw new QLibraryNotFoundError(message);
    	        }
    	        if(availability.entry!=null && (availability.entry.isExtracting() || (qmlLoaded && availability.entry.isQmlExtracting()))) { // might be just writing
    	        	if(availability.entry.isExtracting()) {
    	        		try {
    	        			availability.entry.extract();
    					} catch (Throwable e1) {
    						throw new QLibraryNotLoadedError("Unable to extract library "+availability.entry.getName()+notWritableHint(), e1);
    					}
    	        	}
    	        	if(qmlLoaded && availability.entry.isQmlExtracting()) {
    	        		try {
    	        			availability.entry.extractQml();
    					} catch (Throwable e1) {
    						throw new QLibraryNotLoadedError("Unable to extract library "+availability.entry.getName()+notWritableHint(), e1);
    					}
    	        	}
    	        }
    	    	if(libFile.exists()) {
    	    		File _libFile = libFile;
    	    		logger.log(Level.FINEST, ()->String.format("Loading library: '%1$s' from location: %2$s", availability.libraryRawName, _libFile.getAbsolutePath()));
    	            if(!dontLoadLibraries) {
	    	    		try {
		    	    		if(callerClassLoader==LibraryUtility.class.getClassLoader()
		    	            		|| callerClassLoader==Object.class.getClassLoader()) {
		    	            	Runtime.getRuntime().load(availability.file.getAbsolutePath());
		    	            }else {
		    	            	libraryLoader.accept(callerClass, availability.file.getAbsolutePath());
		    	            }
	    	    		}catch(UnsatisfiedLinkError e) {
	    	    			int length = availability.file.getAbsolutePath().length();
	    	    			if(operatingSystem==OperatingSystem.Windows && length > WINDOWS_MAX_LOADABLE_PATH) {
	    	    				UnsatisfiedLinkError error = new UnsatisfiedLinkError(String.format("%1$s (the path has %2$s characters, Windows loads libraries only up to %3$s characters; specify a shorter io.qt.deploymentdir)",
	    	    						e.getMessage(), length, WINDOWS_MAX_LOADABLE_PATH));
	    	    				error.initCause(e);
	    	    				throw error;
	    	    			}
	    	    			throw e;
	    	    		}
    	            }
    	            loadedLibraries.add(availability.libFormat);
    	            File result = libFile;
    		        if(operatingSystem==OperatingSystem.MacOS && (dontUseQtFrameworks==null || !dontUseQtFrameworks) && qtLibraryPath==null
    		        		&& !result.getName().endsWith(".dylib") && !result.getName().endsWith(".jnilib")) {
    		        	result = result.getParentFile().getParentFile().getParentFile();
    		        }
    		        if(availability.entry!=null)
    		        	availability.entry.setLoaded(true);
    	            return result;
    	    	}else {
    	    		String message;
    	    		if(availability.entry!=null) {
    	    			message = String.format("Library %1$s (%2$s) was not found in %3$s", availability.libraryRawName, libFile.getName(), availability.entry.bundle().origin());
    	    		}else {
    	    			if (System.getProperties().containsKey("io.qt.library-path-override")) {
    	        			message = String.format("Library %1$s (%2$s) was not found in 'io.qt.library-path-override=%3$s'", availability.libraryRawName, libFile.getName(), System.getProperty("io.qt.library-path-override"));
    	    			}else {
    	        			message = String.format("Library %1$s (%2$s) was not found in 'java.library.path=%3$s'", availability.libraryRawName, libFile.getName(), System.getProperty("java.library.path"));
    	    			}
    	    		}
    				throw new QLibraryNotFoundError(message);
    	    	}
        	}
        } catch (UnsatisfiedLinkError e) {
        	if(availability.entry!=null) {
        		String message = e.getMessage();
        		if(message!=null && message.contains(availability.file.getAbsolutePath()))
        			message = message.replace(availability.file.getAbsolutePath(), String.format("%1$s extracted from %2$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin()));
        		else if(message!=null && !message.isEmpty())
        			message = String.format("Unable to load %1$s extracted from %2$s: %3$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin(), message);
        		else
        			message = String.format("Unable to load %1$s extracted from %2$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin());
        		UnsatisfiedLinkError e2 = new UnsatisfiedLinkError(message);
        		e2.setStackTrace(e.getStackTrace());
        		throw e2;
        	}
        	throw e;
        } catch (RuntimeException | Error e) {
        	if(availability.entry!=null) {
        		String message = e.getMessage();
        		if(message!=null && message.contains(availability.file.getAbsolutePath()))
        			message = message.replace(availability.file.getAbsolutePath(), String.format("%1$s extracted from %2$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin()));
        		else if(message!=null && !message.isEmpty())
        			message = String.format("Unable to load %1$s extracted from %2$s: %3$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin(), message);
        		else
        			message = String.format("Unable to load %1$s extracted from %2$s", availability.file.getAbsolutePath(), availability.entry.bundle().origin());
    			throw new QLibraryNotLoadedError(message, e);
        	}
        	throw e;
        } catch (Throwable e) {
    		if(e.getMessage().isEmpty()) {
        		throw new QLibraryNotLoadedError("Loading library failed.", e);
        	}else {
        		throw new QLibraryNotLoadedError(e.getMessage(), e);
        	}
        }
    }
    
    private static List<String> splitPath(String path){
    	if(path!=null) {
    		return Arrays.asList(path.split("\\"+File.pathSeparator));
    	}else {
    		return Collections.emptyList();
    	}
    }

    private static class ExecutorThread extends Thread implements Executor{
    	
    	private final List<Runnable> commands = new LinkedList<>();
    	private boolean noMoreExpected = false;
    	
		private ExecutorThread(String module) {
			super();
			this.setDaemon(true);
			this.setName("QtJambi_LibraryExtractor_"+module);
		}

		@Override
		public void execute(Runnable command) {
			synchronized(this.commands) {
				this.commands.add(command);
				this.commands.notifyAll();
			}
		}

		@Override
		public void run() {
			try {
				while(true) {
					Runnable first;
					synchronized(this.commands) {
						if(this.commands.isEmpty()) {
							if(noMoreExpected)
								break;
							this.commands.wait();
							if(!this.commands.isEmpty()) {
								first = this.commands.remove(0);
							}else {
								if(noMoreExpected)
									break;
								continue;
							}
						}else {
							first = this.commands.remove(0);
						}
					}
					try {
						first.run();
					} catch (Throwable e) {
						if(e instanceof InterruptedException)
							throw e;
						logger.log(java.util.logging.Level.SEVERE, "", e);
					}
				}
			} catch (InterruptedException e) {
			}
		}

		void setNoMoreExpected() {
			synchronized(this.commands) {
				noMoreExpected = true;
				this.commands.notifyAll();
			}
		}
    }
    
    private static Library.ExtractionFunction getLibraryExtractor(String urlBase, String libName, File outFile, boolean executable, boolean isDebug, boolean isQtLib, int... version){
    	String qtLibName = null;
    	if(isQtLib) {
	    	qtLibName = outFile.getName();
	        switch(operatingSystem) {
			case Android:
				String prefix = "libQt"+QtJambi_LibraryUtilities.qtMajorVersion;
				if(qtLibName.startsWith(prefix)) {
					qtLibName = qtLibName.substring(prefix.length());
		        	String suffix;
					switch (architecture) {
					case arm:
						suffix = "_armeabi-v7a.so";
						break;
					case arm64:
						suffix = "_arm64-v8a.so";
						break;
					case x86:
						suffix = "_x86.so";
						break;
					case x86_64:
						suffix = "_x86_64.so";
						break;
					default:
						suffix = ".so";
						break;
					}
					if(qtLibName.endsWith(suffix)) {
						qtLibName = qtLibName.substring(0, qtLibName.length() - suffix.length());
					}else {
						qtLibName = null;
					}
				}
				break;
			case MacOS:
				if(!libName.contains(".framework/")) {
					prefix = "libQt"+QtJambi_LibraryUtilities.qtMajorVersion;
					int dot = qtLibName.indexOf('.');
					if(dot>0) {
						qtLibName = qtLibName.substring(0, dot);
					}else {
						qtLibName = null;
					}
				}
				break;
			case Windows:
				prefix = "Qt"+QtJambi_LibraryUtilities.qtMajorVersion;
				String suffix = isDebug ? "d.dll" : ".dll";
				if(qtLibName.endsWith(suffix)) {
					qtLibName = qtLibName.substring(0, qtLibName.length() - suffix.length());
				}else {
					qtLibName = null;
				}
				break;
			default:
				if(operatingSystem.isUnixLike()) {
					prefix = "libQt"+QtJambi_LibraryUtilities.qtMajorVersion;
					int dot = qtLibName.indexOf('.');
					if(dot>0) {
						qtLibName = qtLibName.substring(0, dot);
					}else {
						qtLibName = null;
					}
				}
				break;
	        }
    	}
		List<Dependency> dependencies = qtLibName==null ? Collections.emptyList() : QtJambi_LibraryUtilities.dependencies.getOrDefault("Qt"+qtLibName, Collections.emptyList());
		
    	// the same extractor may be registered for several libraries and invoked by several threads
    	return new Library.OnceExtraction(()->{
    		boolean writing = false;
	        try{
		    	URL entryURL = CoreUtility.createURL(urlBase+libName);
	        	try(InputStream in = entryURL.openStream()){
		        	File outFileDir = outFile.getParentFile();
		        	logger.log(Level.FINEST, ()->String.format(" - copying '%1$s' to %2$s", libName, outFile.getAbsolutePath()));
		            if (!outFileDir.exists()) {
		            	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
		                outFileDir.mkdirs();
		            }
		            if(contentAddressedDeployment) {
		            	// Persistent deployment: write to a temporary file and publish it atomically,
		            	// so other processes and later starts never see an incomplete file.
		            	copyAtomically(in, outFile, executable);
		            }else {
			            writing = true;
			            Files.copy(in, outFile.toPath(), StandardCopyOption.REPLACE_EXISTING);
			            writing = false;
		                if(executable)
		                	outFile.setExecutable(true);
		            }
	        	}
			} catch (Exception e1) {
				logger.log(Level.WARNING, String.format("Unable to extract %1$s to %2$s", libName, outFile.getAbsolutePath()), e1);
				if(writing) {
					// don't leave a truncated file behind, a persistent deployment would reuse it
					try {
						Files.deleteIfExists(outFile.toPath());
					} catch (Exception e2) {
						logger.log(Level.WARNING, String.format("Unable to delete possibly incomplete file %1$s", outFile.getAbsolutePath()), e2);
					}
				}
				return;
			}
	        try{
        		if(!dependencies.isEmpty()) {
        			boolean qmlExtract = isQmlLoaded.get();
        			for(Dependency dep : dependencies) {
        				List<String> replacements = new ArrayList<>();
        				String libFormat = qtLibraryName("Qt", dep.library, LIBINFIX, null, configuration, replacements, version);
        		        Iterator<String> iter = replacements.iterator();
        		        do {
        		        	String library;
        		        	if(!iter.hasNext()) {
        		        		library = libFormat;
        		        	}else {
        		        		library = String.format(libFormat, iter.next());
        		        	}
        		        	Library qmlLibrary = LibraryBundle.findLibrary("", library);
        					if(qmlLibrary!=null) {
        						if(!qmlLibrary.isLoaded() && qmlLibrary.isExtracting()) {
	        						qmlLibrary.extract();
	        						if(qmlExtract && qmlLibrary.isQmlExtracting()) {
	    		            			qmlLibrary.extractQml();
	        		            	}
        						}
        						break;
        					}
        		        }while(iter.hasNext());
        			}
    			}
			} catch (Exception e1) {
				logger.log(Level.WARNING, String.format("Unable to extract dependencies of %1$s", libName), e1);
			}
		});
    }
    
    private static LibraryBundle prepareNativeDeployment(URL deploymentSpec, URL debuginfoFileURL, String jarName, Boolean shouldUnpack) throws ParserConfigurationException, SAXException, IOException{
        LibraryBundle spec = null;
        try {
			spec = LibraryBundle.read(deploymentSpec);
        } catch (java.util.zip.ZipException e1) {
		} catch (SpecificationException e1) {
			logger.warning(String.format("Unable to load native libraries from %1$s: %2$s", (jarName==null ? deploymentSpec : jarName), e1.getMessage()));
		}
        if (spec==null)
            return null;
        LibraryBundle debuginfoSpec = null;
        if(debuginfoFileURL!=null) {
	        try {
	        	debuginfoSpec = LibraryBundle.read(debuginfoFileURL);
	        	if(!debuginfoSpec.isDebuginfo()
	        			|| !Objects.equals(spec.compiler(), debuginfoSpec.compiler())
	        			|| spec.configuration()!=debuginfoSpec.configuration()
	        			|| !Objects.equals(spec.module(), debuginfoSpec.module())
	        			|| !Objects.equals(spec.version(), debuginfoSpec.version())) {
	        		debuginfoSpec = null;
	        	}
	        } catch (java.util.zip.ZipException e1) {
			} catch (SpecificationException e1) {
				logger.warning(String.format("Unable to load native libraries from %1$s: %2$s", (jarName==null ? deploymentSpec : jarName), e1.getMessage()));
			}
        }
        boolean isDebug = spec.configuration()==LibraryBundle.Configuration.Debug;
        boolean isQtLib = spec.module()!=null && spec.module().startsWith("qt.lib.");
        boolean isQtQml = spec.module()!=null && spec.module().startsWith("qt.qml.");
        boolean isQtPlugin = spec.module()!=null && spec.module().startsWith("qt.plugin.");
        boolean isQtJambiPlugin = spec.module()!=null && spec.module().startsWith("qtjambi.plugin.");
        
        final File tmpDir;
        if(contentAddressedDeployment && shouldUnpack!=Boolean.FALSE && "jar".equals(deploymentSpec.getProtocol())) {
        	File dir = contentAddressedDirectory(spec, deploymentSpec, isQtLib || isQtQml || isQtPlugin);
        	if(dir==null) {
        		// no content key available: use a separate directory which is never cleaned up automatically
        		dir = new File(jambiDeploymentDir, (isQtLib || isQtQml || isQtPlugin) ? "Qt"+spec.version()+"-unhashed" : (spec.module()==null ? "bundle" : spec.module().replaceAll("[^A-Za-z0-9._-]", "_"))+"-unhashed");
        	}
        	tmpDir = dir;
        }else if((isQtLib || isQtQml || isQtPlugin) && !deleteTmpDeployment) {
    		tmpDir = new File(jambiDeploymentDir, "Qt"+spec.version());
        }else {
        	tmpDir = jambiDeploymentDir;
        }
        spec.setExtractionDir(tmpDir);
        if(debuginfoSpec!=null)
        	debuginfoSpec.setExtractionDir(tmpDir);
        File dummyFile = null;
        if(shouldUnpack == null) {
        	if(spec.module()!=null) {
        		shouldUnpack = Boolean.TRUE;
        	}else {
	            // If the dir exists and contains .dummy, sanity check the contents...
	            dummyFile = new File(tmpDir, ".dummy");
	            if(spec.module()!=null)
	            	dummyFile = new File(tmpDir, "."+spec.module()+".dummy");
	            if (dummyFile.exists()) {
	            	logger.log(Level.FINEST, " - cache directory exists");
	                shouldUnpack = Boolean.FALSE;
	            } else {
	                shouldUnpack = Boolean.TRUE;
	            }
        	}
        }

        if (shouldUnpack.booleanValue()) {
        	logger.log(Level.FINEST, ()->String.format(" - prepare library extraction for %1$s...", (jarName==null ? deploymentSpec : new File(jarName).getName())));
            
            LibVersion specVersion;
            try {
				String[] versionString = spec.version().split("\\.");
				specVersion = new LibVersion(Integer.parseInt(versionString[0]), Integer.parseInt(versionString[1]), Integer.parseInt(versionString[2]));
			} catch (Exception e2) {
				specVersion = new LibVersion(QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, QtJambi_LibraryUtilities.qtJambiPatch);
			}
        	
            List<Library.ExtractionFunction> qmlExtractionFunctions = new LinkedList<>();
            List<Library.ExtractionFunction> utilExtractionFunctions = new LinkedList<>();
            {
            	String urlBase = deploymentSpec.toString();
                int idx = urlBase.indexOf("!/");
                if(idx>0) {
                	urlBase = urlBase.substring(0, idx+2);
                }
	            for(Map.Entry<String,Boolean> pair : spec.files()) {
	            	final File outFile;
	            	if(pair.getKey().startsWith("sources/")) {
	            		if(jambiSourcesDir!=null) {
	            			outFile = new File(jambiSourcesDir, pair.getKey().replace('/', File.separatorChar));
	            		}else {
	            			continue;
	            		}
                	}else if(isHeaderEntry(pair.getKey())) {
	            		if(jambiHeadersDir!=null) {
	            			outFile = new File(jambiHeadersDir, pair.getKey().replace('/', File.separatorChar));
	            		}else {
	            			continue;
	            		}
                	}else {
                		outFile = new File(tmpDir, pair.getKey().replace('/', File.separatorChar));
                	}
	                if(!outFile.exists()) {
	                	logger.log(Level.FINEST, ()->String.format(" - adding extractor for %1$s", pair.getKey()));
	                	Library.ExtractionFunction extractor = getLibraryExtractor(urlBase, pair.getKey(), outFile, Boolean.TRUE.equals(pair.getValue()), isDebug, false, specVersion.qtMajorVersion, specVersion.qtMinorVersion, specVersion.qtJambiPatch);
	                	if(pair.getKey().startsWith("qml/")) {
	                		qmlExtractionFunctions.add(extractor);
	                	}else {
	                		utilExtractionFunctions.add(extractor);
	                	}
	                }
	            }
            }
            if(debuginfoSpec!=null) {
            	String debuginfoUrlBase = debuginfoFileURL.toString();
                int idx = debuginfoUrlBase.indexOf("!/");
                if(idx>0) {
                	debuginfoUrlBase = debuginfoUrlBase.substring(0, idx+2);
                }
            	for(Map.Entry<String,Boolean> pair : debuginfoSpec.files()) {
            		final File outFile;
	            	if(pair.getKey().startsWith("sources/")) {
	            		if(jambiSourcesDir!=null) {
	            			outFile = new File(jambiSourcesDir, pair.getKey().replace('/', File.separatorChar));
	            		}else {
	            			continue;
	            		}
                	}else if(isHeaderEntry(pair.getKey())) {
	            		if(jambiHeadersDir!=null) {
	            			outFile = new File(jambiHeadersDir, pair.getKey().replace('/', File.separatorChar));
	            		}else {
	            			continue;
	            		}
                	}else {
                		outFile = new File(tmpDir, pair.getKey().replace('/', File.separatorChar));
                	}
                    if(!outFile.exists()) {
                    	Library.ExtractionFunction extractor = getLibraryExtractor(debuginfoUrlBase, pair.getKey(), outFile, Boolean.TRUE.equals(pair.getValue()), isDebug, false, specVersion.qtMajorVersion, specVersion.qtMinorVersion, specVersion.qtJambiPatch);
                    	if(pair.getKey().startsWith("qml/")) {
                    		qmlExtractionFunctions.add(extractor);
                    	}else {
                    		utilExtractionFunctions.add(extractor);
                    	}
                    }
                }
            }
            
            Map<String,Library> entries = new TreeMap<>();
            
            ExecutorThread executor = null;
            if("qtjambi".equals(spec.module()) || "qt.lib.core".equals(spec.module())) {
            	executor = new ExecutorThread(spec.module());
            	executor.start();
            }
            if(isQtLib && "qt.lib.core".equals(spec.module()) && !spec.isDebuginfo()) {
            	switch(operatingSystem) {
				case Android:
				case IOS:
				case MacOS:
					break;
				default:
            			if((tmpDir.isDirectory() || tmpDir.mkdirs())) {
            				File binFolder = new File(tmpDir, "bin");
            				binFolder.mkdirs();
            				File confFile = new File(binFolder, "qt.conf");
            				if(!confFile.exists()) {
	            				try {
	            					if(contentAddressedDeployment) {
	            						copyAtomically(new ByteArrayInputStream(String.format("[Paths]%nPrefix=..%n").getBytes("UTF-8")), confFile, false);
	            					}else {
			            				try(PrintStream out = new PrintStream(new FileOutputStream(confFile), false, "UTF-8")){
					            			out.println("[Paths]");
					            			out.println("Prefix=..");
					            			out.flush();
			            				}
	            					}
	        					}catch(Throwable t){
	        						confFile.delete();
	        					}
	            				if(confFile.exists()) {
		            				if(operatingSystem!=OperatingSystem.Windows) {
		            					File libFolder = new File(tmpDir, "libexec");
		                				libFolder.mkdirs();
		                				Files.copy(confFile.toPath(), new File(libFolder, "qt.conf").toPath());
		            				}
	            				}
            				}
            			}
					break;
            	}
            }
            try {
            	List<Library> libraries = spec.libraries();
            	if(debuginfoSpec!=null) {
            		libraries = new ArrayList<>(libraries);
            		libraries.addAll(debuginfoSpec.libraries());
    	        }
            	Library library = null;
            	if(isQtLib) {
            		if(!libraries.isEmpty() && !(libraries.get(0) instanceof Symlink)) {
            			libraries = new ArrayList<>(libraries);
            			library = libraries.remove(0);
            			entries.put(library.getName(), library);
            			if(operatingSystem==OperatingSystem.MacOS) {
            				if(library.getName().contains(".framework/") && !library.getName().endsWith(".framework/")) {
            					String path = library.getName();
            					int idx = path.lastIndexOf(File.separatorChar);
            					while(idx>0) {
            						path = path.substring(0, idx);
            						if(path.endsWith(".framework")) {
            							entries.put(path, library);
            							break;
            						}
            						idx = path.lastIndexOf(File.separatorChar);
            					}
            				}else if(library.getName().contains(".framework.dSYM/") && !library.getName().endsWith(".framework.dSYM/")) {
            					String path = library.getName();
            					int idx = path.lastIndexOf(File.separatorChar);
            					while(idx>0) {
            						path = path.substring(0, idx);
            						if(path.endsWith(".framework.dSYM")) {
            							entries.put(path, library);
            							break;
            						}
            						idx = path.lastIndexOf(File.separatorChar);
            					}
            				}
            			}
	            		String libName = library.getName();
	            		String urlBase = library.source().toString();
	                    int idx = urlBase.indexOf("!/");
	                    if(idx>0) {
	                    	urlBase = urlBase.substring(0, idx+2);
	                    }
	                    File outFile = new File(tmpDir, libName.replace('/', File.separatorChar));
	                    
	                    if(!outFile.exists()) {
	                		Library.ExtractionFunction extractLibrary = getLibraryExtractor(urlBase, libName, outFile, false, isDebug, isQtLib, specVersion.qtMajorVersion, specVersion.qtMinorVersion, specVersion.qtJambiPatch);
	                		if(executor!=null) {
	                    		CompletableFuture<Throwable> future = CompletableFuture.supplyAsync(()->{
	        	                    try {
		                    			extractLibrary.extract();
	                    				Library.ExtractionFunction first = null;
		                    			while(true) {
		                    				synchronized(utilExtractionFunctions) {
		                    					utilExtractionFunctions.remove(first);
			                    				if(utilExtractionFunctions.isEmpty())
			                    					break;
			                    				else
			                    					first = utilExtractionFunctions.get(0);
		                    				}
		                    				first.extract();
		                    			}
	        	                    } catch (Throwable e1) {
	        	                    	return e1;
	        	                    }
	    	                        return null;
	                        	}, executor);
	                    		library.addExtractionFunction(()->{
	                        		Throwable exn = future.get();
	                        		if(exn!=null)
	                        			throw exn;
	                        	});
	                    	}else {
	                    		library.addExtractionFunction(extractLibrary);
                    			library.addExtractionFunctions(utilExtractionFunctions);
	                    	}
	                    	List<String> qmlLibraries = library.bundle().qmlLibraries();
                    		if(!qmlLibraries.isEmpty()) {
                    			library.addQmlExtractionFunction(()->{
                    				for(String lib : qmlLibraries) {
                                    	if(lib.startsWith("lib/") || lib.startsWith("bin/"))
                                    		lib = lib.substring(4);
                    					Library qmlLibrary = LibraryBundle.findLibrary("", lib);
                    					if(qmlLibrary!=null && !qmlLibrary.isLoaded() && qmlLibrary.isExtracting()) {
                    						qmlLibrary.extract();
                    						if(qmlLibrary.isQmlExtracting()) {
                		            			qmlLibrary.extractQml();
                    		            	}
                    					}
                    				}
                    			});
                    		}
                			library.addQmlExtractionFunctions(qmlExtractionFunctions);
	                    }
            		}
            	}
	            for (Library e : libraries) {
	            	entries.put(e.getName(), e);
	            	if(operatingSystem==OperatingSystem.MacOS) {
        				if(e.getName().contains(".framework/") && !e.getName().endsWith(".framework/")) {
        					String path = e.getName();
        					int idx = path.lastIndexOf(File.separatorChar);
        					while(idx>0) {
        						path = path.substring(0, idx);
        						if(path.endsWith(".framework")) {
        							entries.put(path, e);
        							break;
        						}
        						idx = path.lastIndexOf(File.separatorChar);
        					}
        				}else if(e.getName().contains(".framework.dSYM/") && !e.getName().endsWith(".framework.dSYM/")) {
        					String path = e.getName();
        					int idx = path.lastIndexOf(File.separatorChar);
        					while(idx>0) {
        						path = path.substring(0, idx);
        						if(path.endsWith(".framework.dSYM")) {
        							entries.put(path, e);
        							break;
        						}
        						idx = path.lastIndexOf(File.separatorChar);
        					}
        				}
        			}
	            	if(!(e instanceof Symlink)) {
	            		String libName = e.getName();
	            		final File outFile;
		            	if(libName.startsWith("sources/")) {
		            		if(jambiSourcesDir!=null) {
		            			outFile = new File(jambiSourcesDir, libName.replace('/', File.separatorChar));
		            		}else {
		            			continue;
		            		}
	                	}else if(isHeaderEntry(libName)) {
		            		if(jambiHeadersDir!=null) {
		            			outFile = new File(jambiHeadersDir, libName.replace('/', File.separatorChar));
		            		}else {
		            			continue;
		            		}
	                	}else {
	                		outFile = new File(tmpDir, libName.replace('/', File.separatorChar));
	                	}
	                    if(!outFile.exists()) {
	                		if(isQtJambiPlugin || isQtPlugin) {
	                			pluginLibraries.add(e);
	                		}
                			outFile.getParentFile().mkdirs();
	                		String urlBase = e.source().toString();
		                    int idx = urlBase.indexOf("!/");
		                    if(idx>0) {
		                    	urlBase = urlBase.substring(0, idx+2);
		                    }
	                		Library.ExtractionFunction extractLibrary = getLibraryExtractor(urlBase, libName, outFile, false, isDebug, 
	                				libName.startsWith("lib/libQt"+QtJambi_LibraryUtilities.qtMajorVersion)
	                				|| (libName.startsWith("lib/Qt") && !libName.startsWith("lib/QtJambi"))
	                				|| libName.startsWith("bin/Qt"+QtJambi_LibraryUtilities.qtMajorVersion), 
	                				specVersion.qtMajorVersion, specVersion.qtMinorVersion, specVersion.qtJambiPatch);
	                		if(library!=null && isQtLib && libName.equals("bin/opengl32sw.dll") && !"eager".equals(softwareOpenGLMode)) {
	                			// Software OpenGL is only needed on systems without a usable OpenGL driver:
	                			// don't extract it together with Qt6Gui but in the background (async)
	                			// or when QtOpenGL is loaded (lazy), see awaitSoftwareOpenGL().
	                			final String sourceUrl = urlBase+libName;
	                			FutureTask<Void> task = new FutureTask<>(()->{
	                				extractAtomically(CoreUtility.createURL(sourceUrl), outFile);
	                				return null;
	                			});
	                			softwareOpenGLExtraction = task;
	                			e.addExtractionFunction(()->{
	                				task.run();
	                				try {
	                					task.get();
	                				}catch(ExecutionException exn) {
	                					throw exn.getCause();
	                				}
	                			});
	                			if("async".equals(softwareOpenGLMode)) {
	                				Thread thread = new Thread(task, "QtJambi_SoftwareOpenGLExtractor");
	                				thread.setDaemon(true);
	                				thread.setPriority(Thread.MIN_PRIORITY);
	                				thread.start();
	                			}
	                		}else if(library!=null) {
	                			logger.log(Level.FINEST, ()->String.format(" - adding extractor for %1$s", e.getName()));
	                			if(libName.startsWith("qml/")) {
	                				library.addQmlExtractionFunction(extractLibrary);
	                			}else {
	                				library.addExtractionFunction(extractLibrary);
	                			}
	                			e.addExtractionFunction(extractLibrary);
                    			e.addExtractionFunctions(utilExtractionFunctions);
	                		}else if(executor!=null
	                    			&& ((!libName.contains("QtJambiGui")
	                            			&& !libName.contains("QtJambiWidgets")
	                            			&& !(isHeaderEntry(libName)))
	                            			|| isQtJambiPlugin)) {
	                    		CompletableFuture<Throwable> future = CompletableFuture.supplyAsync(()->{
	        	                    try {
		                    			extractLibrary.extract();
	                    				Library.ExtractionFunction first = null;
		                    			while(true) {
		                    				synchronized(utilExtractionFunctions) {
		                    					utilExtractionFunctions.remove(first);
			                    				if(utilExtractionFunctions.isEmpty())
			                    					break;
			                    				else
			                    					first = utilExtractionFunctions.get(0);
		                    				}
		                    				first.extract();
		                    			}
	        	                    } catch (Throwable e1) {
	        	                    	return e1;
	        	                    }
	    	                        return null;
	                        	}, executor);
	                        	e.addExtractionFunction(()->{
	                        		Throwable exn = future.get();
	                        		if(exn!=null)
	                        			throw exn;
	                        	});
	                    	}else {
	                    		if(libName.startsWith("qml/")) {
	                    			qmlExtractionFunctions.add(extractLibrary);
	                    			qmlExtractionFunctions.addAll(utilExtractionFunctions);
	                			}else {
	                				e.addExtractionFunction(extractLibrary);
	                    			e.addExtractionFunctions(utilExtractionFunctions);
	                			}
	                    	}
                			e.addQmlExtractionFunctions(qmlExtractionFunctions);
		            	}
	            	}
	            }
	            List<Symlink> shiftedLinks = new ArrayList<>();
	            for (Library e : libraries) {
	            	if(e instanceof Symlink) {
	            		final File outFile;
		            	if(e.getName().startsWith("sources/")) {
		            		if(jambiSourcesDir!=null) {
		            			outFile = new File(jambiSourcesDir, e.getName().replace('/', File.separatorChar));
		            		}else {
		            			continue;
		            		}
	                	}else if(isHeaderEntry(e.getName())) {
		            		if(jambiHeadersDir!=null) {
		            			outFile = new File(jambiHeadersDir, e.getName().replace('/', File.separatorChar));
		            		}else {
		            			continue;
		            		}
	                	}else {
	                		outFile = new File(tmpDir, e.getName().replace('/', File.separatorChar));
	                	}
		        		if(!Files.exists(outFile.toPath(), LinkOption.NOFOLLOW_LINKS)) {
		            		Symlink s = (Symlink)e;
		                    File outFileDir = outFile.getParentFile();
		                    // links in the headers directory point to targets in the headers directory
		                    File target = new File(isHeaderEntry(e.getName()) && jambiHeadersDir!=null ? jambiHeadersDir : tmpDir, s.getTarget().replace('/', File.separatorChar));
		                    if(target.exists()) {
			                    if (!outFileDir.exists()) {
			                    	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
			                        outFileDir.mkdirs();
			                    }
			                    logger.log(Level.FINEST, ()->String.format(" - creating symbolic link %1$s pointing to %2$s", outFile.getAbsolutePath(), target.getAbsolutePath()));
		                    	Files.createSymbolicLink(outFile.toPath(), outFile.getParentFile().toPath().relativize(target.toPath()));
		                    }else {
		                    	Library.ExtractionFunction linker = ()->{
	                    			if(!Files.exists(outFile.toPath(), LinkOption.NOFOLLOW_LINKS)) {
		    		                    if (!outFileDir.exists()) {
		    		                    	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
		    		                        outFileDir.mkdirs();
		    		                    }
		    		                    logger.log(Level.FINEST, ()->String.format(" - creating symbolic link %1$s pointing to %2$s", outFile.getAbsolutePath(), target.getAbsolutePath()));
				                    	Files.createSymbolicLink(outFile.toPath(), outFile.getParentFile().toPath().relativize(target.toPath()));
	                    			}
			                    	s.extractQml();
		                    	};
		                    	Library linkedEntry = entries.get(s.getTarget());
		                    	if(linkedEntry!=null) {
		                    		if(e.getName().startsWith("qml/")) {
                						linkedEntry.addQmlExtractionFunction(linker);
                						if(library!=null)
                							library.addQmlExtractionFunction(linker);
    	                			}else {
    	                				linkedEntry.addExtractionFunction(linker);
    	                				if(library!=null)
    	                					library.addExtractionFunction(linker);
    	                			}
		                    	}else if(operatingSystem==OperatingSystem.MacOS) {
	                				if(s.getTarget().contains(".framework/") && !s.getTarget().endsWith(".framework/")) {
	                					String path = s.getTarget();
	                					int idx = path.lastIndexOf(File.separatorChar);
	                					while(idx>0) {
	                						path = path.substring(0, idx);
	                						if(path.endsWith(".framework")) {
	                							linkedEntry = entries.get(path);
	                							break;
	                						}
	                						idx = path.lastIndexOf(File.separatorChar);
	                					}
	                				}else if(s.getTarget().contains(".framework.dSYM/") && !s.getTarget().endsWith(".framework.dSYM/")) {
	                					String path = s.getTarget();
	                					int idx = path.lastIndexOf(File.separatorChar);
	                					while(idx>0) {
	                						path = path.substring(0, idx);
	                						if(path.endsWith(".framework.dSYM")) {
	                							linkedEntry = entries.get(path);
	                							break;
	                						}
	                						idx = path.lastIndexOf(File.separatorChar);
	                					}
	                				}
	                				if(linkedEntry!=null) {
	                					if(e.getName().startsWith("qml/")) {
	                						linkedEntry.addQmlExtractionFunction(linker);
	                						if(library!=null)
	                							library.addQmlExtractionFunction(linker);
	    	                			}else {
	    	                				linkedEntry.addExtractionFunction(linker);
	    	                				if(library!=null)
	    	                					library.addExtractionFunction(linker);
	    	                			}
			                    	}else {
			                    		shiftedLinks.add(s);
			                    	}
	                			}else {
	                				shiftedLinks.add(s);
	                			}
		                    }
	            		}
	            	}
	            }
	            if(!shiftedLinks.isEmpty()) {
	            	List<Symlink> _shiftedLinks = new ArrayList<>();
	                while(!shiftedLinks.isEmpty()) {
	                	_shiftedLinks.clear();
	                	for (Symlink s : shiftedLinks) {
		            		final File outFile;
			            	if(s.getName().startsWith("sources/")) {
			            		if(jambiSourcesDir!=null) {
			            			outFile = new File(jambiSourcesDir, s.getName().replace('/', File.separatorChar));
			            		}else {
			            			continue;
			            		}
		                	}else if(isHeaderEntry(s.getName())) {
			            		if(jambiHeadersDir!=null) {
			            			outFile = new File(jambiHeadersDir, s.getName().replace('/', File.separatorChar));
			            		}else {
			            			continue;
			            		}
		                	}else {
		                		outFile = new File(tmpDir, s.getName().replace('/', File.separatorChar));
		                	}
	                		if(!Files.exists(outFile.toPath(), LinkOption.NOFOLLOW_LINKS)) {
		                        File outFileDir = outFile.getParentFile();
		                        // links in the headers directory point to targets in the headers directory
		                        File target = new File(isHeaderEntry(s.getName()) && jambiHeadersDir!=null ? jambiHeadersDir : tmpDir, s.getTarget().replace('/', File.separatorChar));
		                        if(target.exists()) {
			                        if (!outFileDir.exists()) {
			                        	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
			                            outFileDir.mkdirs();
			                        }
			                        logger.log(Level.FINEST, ()->String.format(" - creating symbolic link %1$s pointing to %2$s", outFile.getAbsolutePath(), target.getAbsolutePath()));
		                        	Files.createSymbolicLink(outFile.toPath(), outFile.getParentFile().toPath().relativize(target.toPath()));
		                        }else {
		                        	Library linkedEntry = entries.get(s.getTarget());
		                        	if(linkedEntry==null && operatingSystem==OperatingSystem.MacOS) {
		                				if(s.getTarget().contains(".framework/") && !s.getTarget().endsWith(".framework/")) {
		                					String path = s.getTarget();
		                					int idx = path.lastIndexOf(File.separatorChar);
		                					while(idx>0) {
		                						path = path.substring(0, idx);
		                						if(path.endsWith(".framework")) {
		                							linkedEntry = entries.get(path);
		                							break;
		                						}
		                						idx = path.lastIndexOf(File.separatorChar);
		                					}
		                				}else if(s.getTarget().contains(".framework.dSYM/") && !s.getTarget().endsWith(".framework.dSYM/")) {
		                					String path = s.getTarget();
		                					int idx = path.lastIndexOf(File.separatorChar);
		                					while(idx>0) {
		                						path = path.substring(0, idx);
		                						if(path.endsWith(".framework.dSYM")) {
		                							linkedEntry = entries.get(path);
		                							break;
		                						}
		                						idx = path.lastIndexOf(File.separatorChar);
		                					}
		                				}
		                			}
			                    	if(linkedEntry!=null) {
			                    		Library.ExtractionFunction linker = ()->{
			                    			if(!Files.exists(outFile.toPath(), LinkOption.NOFOLLOW_LINKS)) {
						                        if (!outFileDir.exists()) {
						                        	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
						                            outFileDir.mkdirs();
						                        }
						                        logger.log(Level.FINEST, ()->String.format(" - creating symbolic link %1$s pointing to %2$s", outFile.getAbsolutePath(), target.getAbsolutePath()));
						                    	Files.createSymbolicLink(outFile.toPath(), outFile.getParentFile().toPath().relativize(target.toPath()));
			                    			}
					                    	s.extractQml();
				                    	};
			                    		if(s.getName().startsWith("qml/")) {
			                				linkedEntry.addQmlExtractionFunction(linker);
			                				if(library!=null)
			                					library.addQmlExtractionFunction(linker);
			                			}else {
			                				linkedEntry.addExtractionFunction(linker);
			                				if(library!=null)
			                					library.addExtractionFunction(linker);
			                			}
			                    	}else {
			                    		if(library!=null) {
			                    			Library.ExtractionFunction linker = ()->{
				                    			if(!Files.exists(outFile.toPath(), LinkOption.NOFOLLOW_LINKS)) {
							                        if (!outFileDir.exists()) {
							                        	logger.log(Level.FINEST, ()->String.format(" - creating directory: %1$s", outFileDir.getAbsolutePath()));
							                            outFileDir.mkdirs();
							                        }
							                        logger.log(Level.FINEST, ()->String.format(" - creating symbolic link %1$s pointing to %2$s", outFile.getAbsolutePath(), target.getAbsolutePath()));
							                    	Files.createSymbolicLink(outFile.toPath(), outFile.getParentFile().toPath().relativize(target.toPath()));
				                    			}
						                    	s.extractQml();
					                    	};
				                    		if(s.getName().startsWith("qml/")) {
				                    			library.addQmlExtractionFunction(linker);
		    	                			}else {
		    	                				library.addExtractionFunction(linker);
		    	                			}
				                    	}else {
				                    		_shiftedLinks.add(s);
				                    	}
			                    	}
		                        }
	                		}
						}
	                	if(_shiftedLinks.size()==shiftedLinks.size()) {
	                		break;
	                	}
	                	shiftedLinks.clear();
	                	shiftedLinks.addAll(_shiftedLinks);
	                }
	            }
	
	            if (dummyFile != null && !dummyFile.createNewFile()) {
	                throw new SpecificationException("Can't create dummy file in cache directory");
	            }
	            spec.setExtractionDir(tmpDir);
	            if(debuginfoSpec!=null) {
            		debuginfoSpec.setExtractionDir(tmpDir);
    	        }
            }finally {
            	if(executor!=null)
            		executor.setNoMoreExpected();
            }
        } else if(spec.extractionDir() == null) {
            String path = deploymentSpec.getPath();
            int i = path.lastIndexOf('/');  // URL path
            if(i >= 0)
                path = path.substring(0, i);
            spec.setExtractionDir(new File(path));
            if(debuginfoSpec!=null) {
        		debuginfoSpec.setExtractionDir(new File(path));
	        }
//            spec.setExtractionUrl(CoreUtility.createURL(deploymentSpec, path));
        }

        return spec;
    }

    private static boolean loadSystemLibrary(String name) {
    	logger.log(Level.FINEST, ()->String.format(" - trying to load: %1$s", name));

        File foundFile = null;
        synchronized(loadedNativeDeploymentUrls) {
	        for(LibraryBundle deploymentSpec : nativeDeployments) {
	            File f = new File(deploymentSpec.extractionDir(), name);
	            if(f.isFile()) {
	                foundFile = f;
	                break;
	            }
	        }
        }
        if(foundFile == null)
            return false;

        Runtime rt = Runtime.getRuntime();
        rt.load(foundFile.getAbsolutePath());
        logger.log(Level.FINEST, " - ok!");
        return true;
    }

    private static String qtjambiLibraryName(String prefix, String lib, boolean dontUseQtJambiFrameworks, LibraryBundle.Configuration configuration, List<String> replacements, int... version) {
        if(prefix!=null)
        	lib = prefix + lib;
    	replacements.clear();
    	if(useStaticLibs) {
    		return lib;
    	}else {
	        switch (operatingSystem) {
	        case Windows: {
	        	if(version.length>0)
	        		replacements.add(""+version[0]);
	        	replacements.add("");
	        	if (configuration == LibraryBundle.Configuration.Debug)
	                lib += "d";
	    		return lib + "%1$s.dll";  // "foobar1.dll"
	        }
			case IOS: 
	        case MacOS: 
	        	if(dontUseQtJambiFrameworks) {
	            	switch(version.length) {
	            	default:
	            		replacements.add("."+version[0]);
	            		replacements.add("."+version[0]+"."+version[1]);
	        			replacements.add("."+version[0]+"."+version[1]+"."+version[2]);
	            		replacements.add("");
	            		break;
	            	case 2:
	            		replacements.add("."+version[0]);
	            		replacements.add("."+version[0]+"."+version[1]);
	            		replacements.add("");
	            		break;
	            	case 1:
	            		replacements.add("."+version[0]);
	            	case 0: 
	            		replacements.add("");
	            		break;
	            	}
	            	if (configuration == LibraryBundle.Configuration.Debug)
	                    lib += "_debug";
	            	return "lib" + lib + "%1$s.jnilib";
	        	}else {
	            	switch(version.length) {
	            	default:
	            		replacements.add(""+version[0]);
	            	case 0: 
	            		replacements.add("6");
	            		break;
	            	}
	            	if (configuration == LibraryBundle.Configuration.Debug)
	                    lib += "_debug";
	            	return lib + ".framework/Versions/%1$s/"+lib;
	        	}
			case Android: 
				if (configuration == LibraryBundle.Configuration.Debug)
					switch(architecture) {
		        	case arm:
		        		return lib + "_debug_armeabi-v7a";
		        	case arm64:
		        		return lib + "_debug_arm64-v8a";
		        	case x86_64:
		        		return lib + "_debug_x86_64";
		        	default:
		        		return lib + "_debug_x86";
		        	}
				else
		        	switch(architecture) {
		        	case arm:
		        		return lib + "_armeabi-v7a";
		        	case arm64:
		        		return lib + "_arm64-v8a";
		        	case x86_64:
		        		return lib + "_x86_64";
		        	default:
		        		return lib + "_x86";
		        	}
			default:
				if(operatingSystem.isUnixLike()) {
					switch(version.length) {
		        	default:
		    			replacements.add("."+version[0]+"."+version[1]+"."+version[2]);
		        	case 2:
		        		replacements.add("."+version[0]+"."+version[1]);
		        	case 1:
		        		replacements.add("."+version[0]);
		        	case 0: 
		        		replacements.add("");
		        		break;
		        	}
		        	if (configuration == LibraryBundle.Configuration.Debug)
		        		return "lib" + lib + "_debug.so%1$s";
		        	else return "lib" + lib + ".so%1$s";
				}
				break;
	        }
	        throw new RuntimeException("Unreachable statement");
    	}
    }


    private static String qtLibraryName(String qtprefix, String libraryName, String libInfix, String versionStrg, LibraryBundle.Configuration configuration, List<String> replacements, int... version) {
        if(libInfix==null)
        	libInfix = "";
        if(qtprefix==null)
        	qtprefix = "";
        boolean isQt = "Qt".equals(qtprefix);
        String qtXlibName;
        if(version!=null && version.length>0 && isQt){
    		qtXlibName = qtprefix + version[0] + libraryName + libInfix;
    	}else {
    		qtXlibName = qtprefix + libraryName + libInfix;
    	}
        String prefix = qtXlibName.startsWith("lib") ? "" : "lib";
        replacements.clear();
    	if(useStaticLibs) {
    		return qtXlibName;
    	}else {
	        switch (operatingSystem) {
	        case Windows:
	        	if(version!=null && version.length>0 && !isQt){
	        		replacements.add(""+version[0]);
	        		replacements.add("");
		            return configuration == LibraryBundle.Configuration.Debug && !isMinGWBuilt()
			                ? qtXlibName + "d%1$s.dll"  // "QtFood4.dll"
			                : qtXlibName + "%1$s.dll";  // "QtFoo4.dll"
	        	}else {
		            return configuration == LibraryBundle.Configuration.Debug && !isMinGWBuilt()
		                ? qtXlibName + "d.dll"  // "QtFood4.dll"
		                : qtXlibName + ".dll";  // "QtFoo4.dll"
	        	}
	        case IOS:
	        case MacOS:
	        	if(dontUseQtFrameworks==null || !dontUseQtFrameworks) {
	        		if(version!=null && version.length>0 && version[0]<6)
	        			return String.format("%1$s%2$s.framework/Versions/%3$s/%1$s%2$s", qtprefix, libraryName, version[0]);
	        		else
	        			return String.format("%1$s%2$s.framework/Versions/A/%1$s%2$s", qtprefix, libraryName);
	        	}else {
	        		if(version!=null) {
	    	        	switch(version.length) {
	    	        	default:
	            			replacements.add("."+version[0]+"."+version[1]+"."+version[2]);
	    	        	case 2:
	    	        		replacements.add("."+version[0]+"."+version[1]);
	    	        	case 1:
	    	        		replacements.add("."+version[0]);
	    	        	case 0: 
	    	        		replacements.add("");
	    	        		break;
	    	        	}
	        		}else if(versionStrg!=null && !versionStrg.isEmpty()) {
	        			List<String> parts = new ArrayList<>();
	        			parts.addAll(Arrays.asList(versionStrg.split("\\.")));
	        			while(!parts.isEmpty()) {
	        				replacements.add("."+String.join(".", parts));
	        				parts.remove(parts.size()-1);
	        			}
	        			replacements.add("");
	        		}else {
	        			replacements.add("");
	        		}
		        	if(version!=null && version.length>1 && version[0]>=5 && version[1]>=14) {
		        		return prefix + qtXlibName + "%1$s.dylib";
		        	}else {
			            return configuration == LibraryBundle.Configuration.Debug
			                ? prefix + qtXlibName + "_debug%1$s.dylib"  // "libQtFoo_debug.4.dylib"
			                : prefix + qtXlibName + "%1$s.dylib";  // "libQtFoo.4.dylib"
		        	}
	        	}
	        case Android:
	        	switch (architecture) {
				case arm:
					return qtXlibName + "_armeabi-v7a";
				case arm64:
					return qtXlibName + "_arm64-v8a";
				case x86:
					return qtXlibName + "_x86";
				case x86_64:
					return qtXlibName + "_x86_64";
				default:
					break;
				}
	            // Linux doesn't have a dedicated "debug" library since 4.2
	            return prefix + qtXlibName + ".so";  // "libQtFoo.so.4"
			default:
				if(operatingSystem.isUnixLike()) {
					if(version!=null) {
			        	switch(version.length) {
			        	default:
		        			replacements.add("."+version[0]+"."+version[1]+"."+version[2]);
			        	case 2:
			        		replacements.add("."+version[0]+"."+version[1]);
			        	case 1:
			        		replacements.add("."+version[0]);
			        	case 0: 
			        		replacements.add("");
			        		break;
			        	}
		    		}else if(versionStrg!=null && !versionStrg.isEmpty()) {
		    			List<String> parts = new ArrayList<>();
		    			parts.addAll(Arrays.asList(versionStrg.split("\\.")));
		    			while(!parts.isEmpty()) {
		    				replacements.add("."+String.join(".", parts));
		    				parts.remove(parts.size()-1);
		    			}
		    			replacements.add("");
		    		}else {
		    			replacements.add("");
		    		}
		        	return prefix + qtXlibName + ".so%1$s";
				}
				break;
	        }
    	}
        throw new RuntimeException("Unreachable statement");
    }

    @NativeAccess
    private static boolean isNativeDeployment() {
    	synchronized(loadedNativeDeploymentUrls) {
    		return !nativeDeployments.isEmpty();
    	}
    }

    private static List<String> mergeJniLibdir(List<String> middle) {
    	if((jniLibdirBeforeList != null && !jniLibdirBeforeList.isEmpty()) 
    			|| (jniLibdirList != null && !jniLibdirList.isEmpty())) {
	    	List<String> newList = new ArrayList<String>();
	        if(jniLibdirBeforeList != null)
	            newList.addAll(jniLibdirBeforeList);
	        newList.addAll(middle);
	        if(jniLibdirList != null)
	            newList.addAll(jniLibdirList);
	        middle = newList;
    	}
    	Set<String> set = new TreeSet<>();
    	for (int i = 0; i < middle.size(); ++i) {
    		String a = middle.get(i);
			if(!set.contains(a))
				set.add(a);
			else {
				middle.remove(i);
				--i;
			}
		}
        return middle;
    }
    
    static void loadSystemLibraries() {
        if (systemLibrariesList != null) {
            for (String s : systemLibrariesList) {
                LibraryUtility.loadSystemLibrary(s);
            }
        }
    }

    static File qtJambiLibraryPath() {
    	synchronized(loadedNativeDeploymentUrls) {
    		return qtJambiLibraryPath;
    	}
	}

	static File qtLibraryPath() {
		return qtLibraryPath;
	}

	static String osArchName() {
		return osArchName;
	}
	
	private static int findSequence(int offset, byte[] array, byte[] sequence) {
	    for (int i = offset; i < array.length - sequence.length + 1; ++i) {
	        boolean found = true;
	        for (int j = 0; j < sequence.length; j++) {
	            if (array[i + j] != sequence[j]) {
	                found = false;
	                break;
	            }
	        }
	        if (found) {
	            return i;
	        }
	    }
	    return -1;
	}
	
	private static int reverseFindSequence(int offset, byte[] array, byte[] sequence) {
	    for (int i = offset-sequence.length; i >= 0; --i) {
	        boolean found = true;
	        for (int j = 0; j < sequence.length; j++) {
	            if (array[i + j] != sequence[j]) {
	                found = false;
	                break;
	            }
	        }
	        if (found) {
	            return i;
	        }
	    }
	    return -1;
	}
	
	private static List<String> readVersion(java.io.File file, final byte[] prefix) {
		switch(LibraryUtility.operatingSystem) {
        case MacOS:
        	if(file.isDirectory() && file.getName().endsWith(".framework")) {
        		String name = file.getName().substring(0, file.getName().length()-10);
        		File library = new File(file, name);
        		if(!library.exists()) {
        			library = new File(file, "Versions/Current/"+name);
        			if(!library.exists()) {
            			library = new File(file, "Versions/A/"+name);
            			if(!library.exists()) {
                			library = new File(file, "Versions/"+QtJambi_LibraryUtilities.qtMajorVersion+"/"+name);
                		}
            		}
        		}
        		if(library.exists()) {
        			file = library;
        		}
        	}
			break;
		default:
			break;
		}
		final boolean canUniversalBuild = LibraryUtility.operatingSystem==OperatingSystem.MacOS
				|| LibraryUtility.operatingSystem==OperatingSystem.IOS;
		final List<String> qtLibraryBuilds = new ArrayList<>();
		final Set<Integer> indexes = new HashSet<>();
		final byte[] buildBy = "build; by".getBytes(StandardCharsets.US_ASCII);
		// no file e.g. on Android, where the libraries are loaded by name: no version (the original error is reported)
		if(file!=null && file.isFile()) try {
			byte[] data = Files.readAllBytes(file.toPath());
			int idx = 0;
			while(true) {
				idx = findSequence(idx, data, buildBy);
				if(idx<0)
					break;
				idx = reverseFindSequence(idx, data, prefix);
				if(idx<0 || indexes.contains(idx))
					break;
				indexes.add(idx);
				ByteArrayOutputStream os = new ByteArrayOutputStream();
				int parenCount = 0;
				for(int i=idx; i<data.length; ++i){
					byte c = data[i];
					switch(c) {
					case (byte)'(':
						++parenCount;
						os.write(c);
						break;
					case (byte)')':
						--parenCount;
						os.write(c);
						if(parenCount==0)
							i = data.length;
						break;
					case (byte)'<':
					case (byte)'>':
					case (byte)'-':
					case (byte)'_':
					case (byte)' ':
					case (byte)';':
					case (byte)':':
					case (byte)'/':
					case (byte)'.':
						os.write(c);
						break;
					default:
						if(Character.isLetterOrDigit(c)) {
							os.write(c);
						}else {
							i = data.length;
						}
						break;
					}
				}
				String qtLibraryBuild = new String(os.toByteArray(), StandardCharsets.US_ASCII);
				if(qtLibraryBuild.contains("build; by")) {
					qtLibraryBuilds.add(qtLibraryBuild);
					if(!canUniversalBuild)
						break;
				}
				idx += prefix.length+1;
			}
		}catch(Throwable t2){}
		return qtLibraryBuilds;
	}

	private static void analyzeUnsatisfiedLinkError(UnsatisfiedLinkError t, java.io.File coreLib, Availability qtlibAvailability, Availability availability) {
		final String architecture;
		if(LibraryUtility.architecture==Architecture.x86) {
			architecture = "i386-"+ByteOrder.nativeOrder().toString().toLowerCase();
		}else {
			architecture = LibraryUtility.architecture.name()+"-"+ByteOrder.nativeOrder().toString().toLowerCase();
		}
		final List<String> qtLibraryBuilds = readVersion(coreLib, "Qt ".getBytes(StandardCharsets.US_ASCII));
		List<String> qtjambiLibraryBuilds = Collections.emptyList();
		UnsatisfiedLinkError newError = null;
		if(availability==null){
			 // error when loading QtCore:
			String qtLibraryBuild = null;
			switch(qtLibraryBuilds.size()) {
			case 0: throw t;
			case 1:
				qtLibraryBuild = qtLibraryBuilds.get(0);
				if(qtLibraryBuild.contains(architecture)) {
					throw t;
				}
				newError = new UnsatisfiedLinkError("Cannot load " + qtLibraryBuild + " on " + architecture + " architecture.");
			default:
				for(String s : qtLibraryBuilds) {
					if(s.contains(architecture)) {
						qtLibraryBuild = s;
						break;
					}
				}
				if(qtLibraryBuild==null) {
					newError = new UnsatisfiedLinkError("Cannot load one of " + qtLibraryBuilds + " on " + architecture + " architecture.");
				}else {
					newError = new UnsatisfiedLinkError("Cannot load " + qtLibraryBuild + " on " + architecture + " architecture.");
				}
			}
		}else {
			if(availability.file!=null) {
				qtjambiLibraryBuilds = readVersion(availability.file, "QtJambi ".getBytes(StandardCharsets.US_ASCII));
			}
			if(!qtLibraryBuilds.isEmpty() && !qtjambiLibraryBuilds.isEmpty()) {
				String qtLibraryBuild = qtLibraryBuilds.get(0);
				String qtjambiLibraryBuild = qtjambiLibraryBuilds.get(0);
				String qtcoreFile = coreLib!=null ? coreLib.getAbsolutePath() : "";
				String qtjambiFile = availability.file!=null ? availability.file.getAbsolutePath() : "";
				if(coreLib!=null && qtlibAvailability!=null && qtlibAvailability.entry!=null) {
					qtcoreFile += " extracted from " + qtlibAvailability.entry.bundle().origin();
				}
				if(!qtcoreFile.isEmpty()) {
					qtcoreFile = " (" + qtcoreFile + ")";
				}
				if(availability.file!=null && availability!=null && availability.entry!=null) {
					qtjambiFile += " extracted from " + availability.entry.bundle().origin();
				}
				if(!qtjambiFile.isEmpty()) {
					qtjambiFile = " (" + qtjambiFile + ")";
				}
				switch(LibraryUtility.operatingSystem) {
				case Windows:
					if(LibraryUtility.architecture==Architecture.x86_64 && qtjambiLibraryBuild.contains(architecture)) {
						if(qtjambiLibraryBuild.contains("MSVC") && (qtLibraryBuild.contains("GCC") || qtLibraryBuild.contains("Clang"))) {
							newError = new UnsatisfiedLinkError("Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ". Please install and use Qt (MSVC x64) instead.");
						}else if(qtjambiLibraryBuild.contains("GCC") && (qtLibraryBuild.contains("MSVC") || qtLibraryBuild.contains("Clang"))){
							newError = new UnsatisfiedLinkError("Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ". Please install and use Qt (MinGW x64) instead.");
						}else if(qtjambiLibraryBuild.contains("Clang") && (qtLibraryBuild.contains("GCC") || qtLibraryBuild.contains("MSVC"))){
							newError = new UnsatisfiedLinkError("Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ". Please install and use Qt (LLVM-MinGW x64) instead.");
						}
					}else if(LibraryUtility.architecture==Architecture.x86 && qtjambiLibraryBuild.contains(architecture)) {
						if(qtjambiLibraryBuild.contains("MSVC") && qtLibraryBuild.contains("GCC")) {
							newError = new UnsatisfiedLinkError("Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ". Please install and use Qt (MSVC x86) instead.");
						}else if(qtjambiLibraryBuild.contains("GCC") && qtLibraryBuild.contains("MSVC")){
							newError = new UnsatisfiedLinkError("Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ". Please install and use Qt (MinGW x86) instead.");
						}
					}
					if(newError!=null)
						break;
				default:
					if(!qtLibraryBuild.contains(String.format("Qt %1$s.%2$s.", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion))) {
						if(coreLib!=null)
							newError = new UnsatisfiedLinkError(String.format("Mismatching versions: Cannot run Qtjambi %1$s.%2$s with %3$s (%4$s).", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, qtLibraryBuild, coreLib.getAbsolutePath()));
						else
							newError = new UnsatisfiedLinkError(String.format("Mismatching versions: Cannot run Qtjambi %1$s.%2$s with %3$s.", QtJambi_LibraryUtilities.qtMajorVersion, QtJambi_LibraryUtilities.qtMinorVersion, qtLibraryBuild));
					}else {
						String message = "";
						if(LibraryUtility.operatingSystem.isUnixLike()) {
							if(t.getMessage()!=null && t.getMessage().contains("_PRIVATE_API' not found")) {
								message = "Incompatible Qt builds: ";
							}
						}
						if(qtLibraryBuilds.size()==1) {
							if(qtjambiLibraryBuilds.size()==1) {
								newError = new UnsatisfiedLinkError(message+"Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ".");
							}else {
								newError = new UnsatisfiedLinkError(message+"Cannot run one of " + qtjambiLibraryBuilds + qtjambiFile + " with " + qtLibraryBuild + qtcoreFile + ".");
							}
						}else {
							if(qtjambiLibraryBuilds.size()==1) {
								newError = new UnsatisfiedLinkError(message+"Cannot run " + qtjambiLibraryBuild + qtjambiFile + " with one of " + qtLibraryBuilds + qtcoreFile + ".");
							}else {
								newError = new UnsatisfiedLinkError(message+"Cannot run one of " + qtjambiLibraryBuilds + qtjambiFile + " with one of " + qtLibraryBuilds + qtcoreFile + ".");
							}
						}
					}
					break;
				}
			}else {
				switch(LibraryUtility.operatingSystem) {
		        case MacOS:
		            if(coreLib!=null) {
		                java.io.File prl = new java.io.File(coreLib.getParentFile(), "Resources/QtCore.prl");
		                if(prl.exists()) {
		                    Properties prlProp = new Properties();
		                    try(java.io.FileInputStream inStream = new java.io.FileInputStream(prl)){
		                        prlProp.load(inStream);
		                    } catch(Throwable t2) {}
		                    String version = prlProp.getProperty("QMAKE_PRL_VERSION", "");
		                    if(!version.isEmpty()) {
		                        if(!version.startsWith(QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + ".")) {
		                            newError = new UnsatisfiedLinkError("Cannot combine QtJambi " + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + " with Qt " + version + ".");
		                        }
		                    }
		                }
		            }
		            break;
		        case Windows:
		            if(coreLib!=null) {
		                java.io.File prl = new java.io.File(coreLib.getParentFile(), "Qt"+QtJambi_LibraryUtilities.qtMajorVersion+"Core.prl");
		                if(!prl.exists()) {
		                    prl = new java.io.File(coreLib.getParentFile().getParentFile(), "lib\\Qt"+QtJambi_LibraryUtilities.qtMajorVersion+"Core.prl");
		                }
		                if(prl.exists()) {
		                    Properties prlProp = new Properties();
		                    try(java.io.FileInputStream inStream = new java.io.FileInputStream(prl)){
		                        prlProp.load(inStream);
		                    } catch(Throwable t2) {}
		                    String version = prlProp.getProperty("QMAKE_PRL_VERSION", "");
		                    if(!version.isEmpty()) {
		                        if(!version.startsWith(QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + ".")) {
		                            newError = new UnsatisfiedLinkError("Cannot combine QtJambi " + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + " with Qt " + version + ".");
		                        }
		                    }
		                }
		                if(new java.io.File(coreLib.getParentFile(), "libc++.dll").exists() || new java.io.File(coreLib.getParentFile(), "libstdc++-6.dll").exists() || LibraryUtility.isMinGWBuilt()) {
		                    newError = new UnsatisfiedLinkError("Cannot combine msvc-based QtJambi with mingw-based Qt library. Please install and use Qt (MSVC x64) instead.");
		                }else {
		                	switch(osArchName) {
		                	case "windows-llvm-mingw-x64":
		                		newError = new UnsatisfiedLinkError("Cannot combine llvm-based QtJambi with msvc-based Qt library. Please install and use Qt (LLVM MinGW x64) instead.");
		                	case "windows-mingw-x64":
		                		newError = new UnsatisfiedLinkError("Cannot combine mingw-based QtJambi with msvc-based Qt library. Please install and use Qt (MinGW x64) instead.");
		                	case "windows-x64":
		                		newError = new UnsatisfiedLinkError("Cannot combine msvc-based QtJambi with mingw-based Qt library. Please install and use Qt (MSVC x64) instead.");
		                	}
		                }
		            }
		            break;
		        default:
		            if(coreLib!=null) {
		                java.io.File prl = new java.io.File(coreLib.getParentFile(), "Qt"+QtJambi_LibraryUtilities.qtMajorVersion+"Core.prl");
		                if(prl.exists()) {
		                    Properties prlProp = new Properties();
		                    try(java.io.FileInputStream inStream = new java.io.FileInputStream(prl)){
		                        prlProp.load(inStream);
		                    } catch(Throwable t2) {}
		                    String version = prlProp.getProperty("QMAKE_PRL_VERSION", "");
		                    if(!version.isEmpty()) {
		                        if(!version.startsWith(QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + ".")) {
		                            newError = new UnsatisfiedLinkError("Cannot combine QtJambi " + QtJambi_LibraryUtilities.qtMajorVersion + "." + QtJambi_LibraryUtilities.qtMinorVersion + " with Qt " + version + ".");
		                        }
		                    }
		                }
		            }
		            break;
		        }
			}
			if(newError!=null) {
				try {
					newError.initCause(t);
				} catch (Exception e) {
					newError.addSuppressed(t);
				}
				newError.setStackTrace(new StackTraceElement[0]);
				t = newError;
			}
	        throw t;
		}
	}
}
