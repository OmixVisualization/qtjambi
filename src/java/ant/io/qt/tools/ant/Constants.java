/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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

public abstract class Constants {

    /*
     * These properties are set outside of this task
     *
     * TODO: These flags should be documented here and if possibly, outside in
     * build documentation.
     * Or rather these binds shouldn't exist, how much of this could be moved to
     * xml side?
     */
    public static final String QMAKE                    = "qtjambi.qt.qmake";
    public static final String QMAKE_ABSPATH            = "qtjambi.qt.qmake.abspath";
    public static final String BINDIR                   = "qtjambi.qt.bindir";
    public static final String LIBDIR                   = "qtjambi.qt.libdir";
    public static final String LIBEXECDIR               = "qtjambi.qt.libexecdir";
    public static final String INCLUDEDIR               = "qtjambi.qt.includedir";
    public static final String DOCSDIR                  = "qtjambi.qt.docdir";
    public static final String PLUGINSDIR               = "qtjambi.qt.pluginsdir";
    public static final String IMPORTSDIR               = "qtjambi.qt.importsdir";
    public static final String QMLMODULESDIR            = "qtjambi.qt.qmlmodulesdir";
    public static final String TRANSLATIONSDIR          = "qtjambi.qt.translationsdir";
    public static final String RESOURCESDIR             = "qtjambi.qt.resourcesdir";
    public static final String GENERATOR_PREPROC_DEFINES = "qtjambi.generator.preproc.defines";
    public static final String GENERATOR_PREPROC_FILE    = "qtjambi.generator.preproc.file";
    public static final String GENERATOR_STATICLIBS      = "qtjambi.generator.staticlibs";
    public static final String CACHEKEY                 = "qtjambi.version.cachekey";
    public static final String VERSION                  = "qtjambi.version";
    public static final String QT_BUNDLE_VERSION        = "qtjambi.qtversion.bundle";
    public static final String QT_BUNDLE_VERSION_MODE   = "qtjambi.qtversion.bundle.mode";
    public static final String QT_SUFFIX_VERSION        = "qtjambi.qtversion.suffix";
    public static final String SUFFIX_VERSION           = "qtjambi.version.suffix";
    public static final String JAVA_HOME_TARGET         = "java.home.target"; // build
    public static final String JAVA_ARM64_HOME_TARGET   = "java.arm64.home.target"; // build
    public static final String JAVA_X64_HOME_TARGET     = "java.x64.home.target"; // build
    public static final String JAVA_OSARCH_TARGET       = "java.osarch.target"; // target
    public static final String JAVA_OSCPU               = "java.oscpu"; // build
    public static final String JAVA_OSCPU_TARGET        = "java.oscpu.target"; // target
    public static final String EXEC_STRIP               = "exec.strip";
    public static final String MAC_OS_CONVERT_QT_FRAMEWORK  = "macos.convert.qt.frameworks";
    public static final String MAC_OS_USE_FRAMEWORK     = "macos.frameworks";
    public static final String PRIVATE_MODULES          = "qtjambi.private.modules";

    public static final String QT_VERSION_MAJOR         = "qt.version.major";
    public static final String QT_VERSION_MINOR         = "qt.version.minor";
    public static final String QT_VERSION_PATCHLEVEL    = "qt.version.patchlevel";
    public static final String QT_VERSION               = "qt.version";
    public static final String QT_SPEC                  = "qt.qmakespec";

    public static final String QT_VERSION_MAJOR_NEXT    = "qt.version.major.next";
    public static final String QT_VERSION_MINOR_NEXT    = "qt.version.minor.next";

    public static final String CONFIG_RELEASE           = "release";
    public static final String CONFIG_DEBUG             = "debug";
    public static final String CONFIG_TEST              = "test";
    public static final String CONFIG_DEBUG_AND_RELEASE = "debug_and_release";

    public static final String QMAKE_TARGET_DEFAULT     = "qtjambi.qmake.target.default";
    public static final String MAC_OS_GENERATE_FRAMEWORKS         = "qtjambi.macos.frameworks";
    public static final String GENERATOR_INCLUDEPATHS   = "generator.includepaths";

    // Cross compiling, for example (host = intel x86, target = arm)
    public static final String TOOLS_BINDIR             = "tools.qt.bindir";
    public static final String TOOLS_LIBDIR             = "tools.qt.libdir";
    /** Qt headers the generator parses: those of the native kit (tools), also for cross configurations. */
    public static final String GENERATOR_QT_INCLUDEDIR  = "generator.qt.includedir";
    /** Configuration of the native kit building the host tools (generator), e.g. windows-x64. */
    public static final String TOOLS_OSNAME             = "tools.qtjambi.osname";
    public static final String TOOLS_QMAKE              = "tools.qt.qmake";
    public static final String TOOLS_QMAKE_ABSPATH      = "tools.qt.qmake.abspath";
    public static final String TOOLS_QMAKESPEC          = "tools.qt.qmakespec";
    public static final String TOOLS_COMPILER           = "tools.compiler";

    /*
     * This is needed for Linux/Unix/MacOSX so that the bundled item filename matches the
     *  one referenced by the dynamic linker.
     * This is not needed on Windows.
     */
    public static final String QTJAMBI_SONAME_VERSION_MAJOR   = "qtjambi.soname.version.major";
    public static final String QTJAMBI_SONAME_VERSION_MINOR   = "qtjambi.soname.version.minor";
    public static final String QTJAMBI_QT_LIBINFIX			  = "qtjambi.qt.libinfix";
    public static final String QTJAMBI_ABIS  			  	  = "qtjambi.android.abis";

    /*
     * These properties are set inside this task
     */
    public static final String COMPILER           = "qtjambi.compiler";
    public static final String CONFIG             = "qtjambi.config";
    public static final String CONFIGURATION      = "qtjambi.configuration";
    public static final String CONFIGURATION_DASH = "qtjambi.configuration.dash";
    public static final String CONFIGURATION_OSGI = "qtjambi.configuration.osgi";
    public static final String OSNAME             = "qtjambi.osname";
    public static final String OSPLATFORM         = "qtjambi.osplatform";   // linux windows macosx
    public static final String OSCPU              = "qtjambi.oscpu";        // i386 x86_64 x86 x32
    public static final String QTJAMBI_MODULES    = "qtjambi.modules";
    public static final String QTJAMBI_FORCE_DEBUG_INFO    = "qtjambi.force.debug.info";
    /**
     * Whether a configuration with release and debug Qt (Windows/MSVC) builds QtJambi as debug_and_release:
     * set to true by the targets native.all, run.debug and run.all (foreach-version debug="true"), to QTJAMBI_DEBUG_BUILD_ONLY
     * by native.debug (foreach-version debug="only": debug alone, the release build is left as it is), otherwise release.
     */
    public static final String QTJAMBI_DEBUG_BUILD         = "qtjambi.debug.build";
    /** Value of QTJAMBI_DEBUG_BUILD: the configuration is debug instead of debug_and_release. */
    public static final String QTJAMBI_DEBUG_BUILD_ONLY    = "only";
    /** Android release libraries: unneeded (default), debug or none, see QTJAMBI_ANDROID_STRIP (QtJambiBuild.cmake). */
    public static final String ANDROID_STRIP               = "android.strip";
    /** Set (true) for Android builds that split the debug info off: the bundling creates debuginfo jars. */
    public static final String QTJAMBI_ANDROID_DEBUGINFO   = "qtjambi.android.debuginfo";

    /**
     * Amount of debug info of release libraries (GCC, Clang): full or lines, per configuration as
     * debuginfo.level@&lt;spec&gt; (see QTJAMBI_DEBUG_INFO_LEVEL in QtJambiBuild.cmake).
     */
    public static final String DEBUGINFO_LEVEL             = "debuginfo.level";

    /**
     * debuginfo.level for the configuration spec (debuginfo.level@&lt;spec&gt;, else debuginfo.level): full, lines or
     * empty (the build's default: lines for MinGW, full otherwise).
     */
    static String debugInfoLevel(org.apache.tools.ant.Project project, String spec) {
        String value = spec==null ? null : PlatformProperties.lookup(project, DEBUGINFO_LEVEL, spec, null);
        if(value==null)
            value = PlatformProperties.lookup(project, DEBUGINFO_LEVEL, null, null);
        value = value==null ? "" : value.trim().toLowerCase();
        switch(value) {
        case "":
        case "full":
        case "lines":
            return value;
        default:
            throw new org.apache.tools.ant.BuildException(DEBUGINFO_LEVEL + ": full or lines expected, not " + value);
        }
    }

    /** android.strip as unneeded, debug or none (unknown values: unneeded). */
    static String androidStrip(org.apache.tools.ant.Project project) {
        String value = PlatformProperties.lookup(project, ANDROID_STRIP, null, null);
        value = value==null ? "" : value.trim().toLowerCase();
        switch(value) {
        case "debug":
        case "none":
            return value;
        default:
            return "unneeded";
        }
    }

    public static final String QTJAMBI_MACOSX_QTMENUNIB_DIR = "qtjambi.macosx.qtmenunib.dir";
    public static final String QTJAMBI_MACOSX_MAC_SDK       = "qtjambi.macosx.macsdk";

    // Windows specific vars...
    public static final String VSINSTALLDIR        = "qtjambi.vsinstalldir";
    public static final String VSREDISTDIR         = "qtjambi.vsredistdir";
    public static final String VSREDISTDIR_PACKAGE = "qtjambi.vsredistdir.package";

    public static final String QTJAMBI_DEBUG_TOOLS         = "qtjambi.debug-tools";
    public static final String QTJAMBI_QREALTYPE           = "qtjambi.qrealtype";

    // Initialize these to empty string if unset.
    public static final String QTJAMBI_CONFIG_JUMPTABLE    = "qtjambi.config.jumptable";
    public static final String QTJAMBI_GENERATOR_JUMPTABLE = "qtjambi.generator.jumptable";

    /**
     * Maximum number of parallel compile jobs of the native build (cmake --build --parallel, make -j),
     * from jobs@&lt;spec&gt;[-&lt;major&gt;.&lt;minor&gt;] (platform.properties). Unset: the build tool's default.
     */
    public static final String BUILD_JOBS = "qtjambi.build.jobs";

    /** Positive value of {@link #BUILD_JOBS} or 0 if unset. */
    public static int buildJobs(org.apache.tools.ant.Project project) {
        String value = AntUtil.getPropertyAsString(org.apache.tools.ant.PropertyHelper.getPropertyHelper(project), BUILD_JOBS);
        if(value==null || value.trim().isEmpty())
            return 0;
        try {
            return Math.max(0, Integer.parseInt(value.trim()));
        } catch (NumberFormatException e) {
            return 0;
        }
    }
}
