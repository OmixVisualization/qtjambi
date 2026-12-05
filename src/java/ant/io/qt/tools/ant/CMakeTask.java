/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

package io.qt.tools.ant;

import java.io.File;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import org.apache.tools.ant.BuildException;
import org.apache.tools.ant.Project;
import org.apache.tools.ant.PropertyHelper;
import org.apache.tools.ant.Task;

/**
 * Builds the native libraries (src/cpp/CMakeLists.txt) with CMake and Ninja; alternative to {@link QMakeTask} + {@link MakeTask}.
 * <p>
 * One build directory per configuration: &lt;dir&gt;/cmake-release and &lt;dir&gt;/cmake-debug.
 * The outputs land in the same places as with qmake (&lt;dir&gt;/lib, &lt;dir&gt;/bin, &lt;dir&gt;/include).
 * <p>
 * Usage: {@code <cmake action="configure|build|install" dir="${qtjambi.builddir}" source="..." qtjambiModules="..."/>}
 * <p>
 * Which build system is used is decided per build configuration by {@link #resolveBuildSystem(Project, boolean)}:
 * property qtjambi.buildsystem=qmake|cmake (or short buildsystem=qmake|cmake), default cmake wherever the CMake build supports the configuration.
 */
public class CMakeTask extends Task {

    /** Requested build system: qmake, cmake or empty (default). */
    static final String BUILDSYSTEM = "qtjambi.buildsystem";
    /** Short form of {@link #BUILDSYSTEM} (e.g. -Dbuildsystem=qmake), used if qtjambi.buildsystem is not set. */
    static final String BUILDSYSTEM_SHORT = "buildsystem";
    /** Effective build system of the native libraries of the current build configuration. */
    static final String NATIVE_BUILDSYSTEM = "qtjambi.native.buildsystem";
    /** Effective build system of the generator (host tools). */
    static final String GENERATOR_BUILDSYSTEM = "qtjambi.generator.buildsystem";

    // set by ForeachVersionTask for builds on a cross host (paths on the host)
    /** Prefix of the target Qt (CMAKE_PREFIX_PATH), e.g. a Qt in a sysroot. */
    static final String CROSS_QT_PREFIX = "qtjambi.crosshost.qt.prefix";
    /** Prefix of the host's own Qt kit (QT_HOST_PATH when cross compiling). */
    static final String CROSS_HOST_PREFIX = "qtjambi.crosshost.qt.hostprefix";
    /** Sysroot of the target. */
    static final String CROSS_SYSROOT = "qtjambi.crosshost.sysroot";
    /** qmake mkspec of the target, e.g. linux-aarch64-gnu-g++ (gives the cross compiler). */
    static final String CROSS_MKSPEC = "qtjambi.crosshost.mkspec";
    /** CMake toolchain file on the host (cmake.toolchain@&lt;spec&gt;) instead of the generated one. */
    static final String CROSS_TOOLCHAIN = "qtjambi.crosshost.cmake.toolchain";
    /** cmake on the host (cmake@&lt;spec&gt;). */
    static final String CROSS_CMAKE = "qtjambi.crosshost.cmake";

    /**
     * Reason why the CMake build cannot build the configuration, or null.
     * @param tools true for the generator (built with the host's own kit), false for the native libraries
     */
    static String unsupportedReason(Project project, boolean tools) {
        OSInfo osInfo = OSInfo.instance(project);
        if(!tools) {
            if(osInfo.crossOS()==OSInfo.OperationSystem.IOS)
                return "iOS is not supported by the CMake build yet";
            CrossHost host = CrossHost.of(project);
            if(host!=null && !(host instanceof Wsl) && osInfo.crossOS()!=OSInfo.OperationSystem.Linux)
                return "builds on " + host.url() + " for " + osInfo.crossOS() + " are not supported by the CMake build yet";
        }
        if(osInfo.os()==OSInfo.OperationSystem.IOS)
            return "iOS is not supported by the CMake build yet";
        return null;
    }

    /**
     * Reason why the configuration has not been compared with the qmake build yet (it is built with CMake anyway), or null.
     * Verified: Windows with MSVC, macOS (native, frameworks).
     */
    static String unverifiedReason(Project project, boolean tools) {
        OSInfo osInfo = OSInfo.instance(project);
        if(!tools) {
            CrossHost host = CrossHost.of(project);
            if(host!=null)
                return "builds on " + host.url() + " have not been compared with qmake yet";
            if(osInfo.crossOS()!=osInfo.os() || (osInfo.crossArch()!=null && osInfo.crossArch()!=osInfo.arch()))
                return "cross builds to " + osInfo.crossOS() + " " + osInfo.crossArch() + " have not been compared with qmake yet";
        }
        if(osInfo.os()==OSInfo.OperationSystem.MacOS)
            return null;
        if(osInfo.os()!=OSInfo.OperationSystem.Windows)
            return osInfo.os() + " has not been verified with the CMake build yet";
        Toolchain toolchain = toolchain(project, tools);
        if(toolchain==null) {
            String compiler = AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), tools ? Constants.TOOLS_COMPILER : Constants.COMPILER);
            if(compiler!=null && compiler.startsWith("msvc"))
                return null; // MSVC environment of the calling shell
            return "compiler " + compiler + " has not been verified with the CMake build yet";
        }
        if(toolchain.kind!=Toolchain.Kind.msvc)
            return "toolchain " + toolchain.kind.id() + " has not been verified with the CMake build yet";
        return null;
    }

    private static Toolchain toolchain(Project project, boolean tools) {
        return Toolchain.fromId(AntUtil.getPropertyAsString(PropertyHelper.getPropertyHelper(project), tools ? Toolchain.TOOLS_PROPERTY : Toolchain.PROPERTY));
    }

    /**
     * Effective build system (qmake or cmake): qtjambi.buildsystem if set, otherwise cmake wherever the CMake build
     * supports the configuration (also cross builds), qmake elsewhere (iOS).
     * @param tools true for the generator, false for the native libraries
     */
    static String resolveBuildSystem(Project project, boolean tools) {
        PropertyHelper propertyHelper = PropertyHelper.getPropertyHelper(project);
        String requested = AntUtil.getPropertyAsString(propertyHelper, BUILDSYSTEM);
        if(requested==null || requested.trim().isEmpty())
            requested = AntUtil.getPropertyAsString(propertyHelper, BUILDSYSTEM_SHORT);
        String what = tools ? "generator" : "native libraries";
        if(requested!=null)
            requested = requested.trim().toLowerCase();
        if(requested==null || requested.isEmpty()) {
            String reason = unsupportedReason(project, tools);
            if(reason!=null) {
                project.log("Building the " + what + " with qmake: " + reason, Project.MSG_INFO);
                return "qmake";
            }
            reason = unverifiedReason(project, tools);
            if(reason!=null)
                project.log("Building the " + what + " with CMake; note: " + reason + " (" + BUILDSYSTEM + "=qmake uses qmake)", Project.MSG_INFO);
            return "cmake";
        }
        switch(requested) {
        case "qmake":
            return "qmake";
        case "cmake": {
            String reason = unsupportedReason(project, tools);
            if(reason!=null)
                throw new BuildException(BUILDSYSTEM + "=cmake: " + reason + ". Use " + BUILDSYSTEM + "=qmake.");
            reason = unverifiedReason(project, tools);
            if(reason!=null)
                project.log("Building the " + what + " with CMake; note: " + reason, Project.MSG_INFO);
            return "cmake";
        }
        default:
            throw new BuildException("Unknown " + BUILDSYSTEM + " '" + requested + "' (expected qmake or cmake)");
        }
    }

    private String action = "build";
    private String dir;
    private String source;
    private String qtjambiModules;
    private String target;
    private boolean isTools;
    /** Library directory of the main build: builds only the autotests library against it (QTJAMBI_AUTOTESTS_ONLY). */
    private String autotestsLibDir;

    @Override
    public void execute() throws BuildException {
        PropertyHelper props = PropertyHelper.getPropertyHelper(getProject());
        String reason = unsupportedReason(getProject(), isTools);
        if(reason!=null)
            throw new BuildException("CMake build: " + reason + ". Use " + BUILDSYSTEM + "=qmake.");
        if(dir==null)
            throw new BuildException("attribute dir is missing");
        File buildRoot = Util.makeCanonical(dir);
        CrossHost host = isTools ? null : CrossHost.of(getProject());
        if(host!=null) {
            // sources and generator output into the host's working directory, like QMakeTask/MakeTask
            host.pushBuildInputs(getProject());
            host.mkdirs(buildRoot);
            pushFunctionPointerResources(host, buildRoot);
        }
        try {
            for(String config : configurations(props)) {
                String binaryDir = binaryDir(host, buildRoot, config);
                switch(action) {
                case "configure":
                    configure(props, host, buildRoot, binaryDir, config);
                    break;
                case "build":
                    if(host==null)
                        discardStaleSysroot(new File(binaryDir));
                    discardForeignQtKit(props, host, binaryDir);
                    // also when the relinking setting of the build directory differs (an incremental build without
                    // the configure step, e.g. native.rebuild, would keep the setting of the first configure)
                    if(!isConfigured(host, binaryDir) || !linkDependsSettingMatches(host, binaryDir))
                        configure(props, host, buildRoot, binaryDir, config);
                    runBuild(host, buildRoot, buildArgs(props, host, binaryDir));
                    break;
                case "install":
                    run(host, buildRoot, list(cmake(props, host), "--install", binaryDir));
                    break;
                default:
                    throw new BuildException("unknown action: " + action);
                }
            }
        }finally {
            if(host!=null && !"configure".equals(action))
                host.pullBuildResults(getProject()); // libraries etc. back for bundling the native jars here
        }
    }

    /**
     * Build directory of a configuration: &lt;dir&gt;/cmake-&lt;config&gt; (generator: cmake-generator-&lt;config&gt;);
     * on a cross host a directory in the host's own file system (/var/tmp/qtjambi-cmake/&lt;tree&gt;/&lt;version&gt;/&lt;spec&gt;), so that
     * objects and dependency files are neither written over a shared file system (WSL /mnt) nor copied back.
     */
    private String binaryDir(CrossHost host, File buildRoot, String config) {
        String name = (isTools ? "cmake-generator-" : autotestsLibDir!=null ? "cmake-autotests-" : "cmake-") + config.toLowerCase();
        if(host==null) {
            File binaryDir = new File(buildRoot, name);
            binaryDir.mkdirs();
            return binaryDir.getAbsolutePath();
        }
        return hostScratchDir() + "/" + name;
    }

    /**
     * /var/tmp/qtjambi-cmake/&lt;name of this source tree&gt;-&lt;id&gt;/&lt;version&gt;/&lt;spec&gt; on the cross host. Not /tmp: systemd
     * empties /tmp when the host boots, and a WSL distribution boots again after each idle shutdown, so every
     * build would start from scratch (/var/tmp is kept across boots).
     */
    private String hostScratchDir() {
        String spec = getProject().getProperty("qtjambi.osname");
        // the version is part of the path: the versions of a source tree (6.8.x, 6.12.x) build with different Qt
        // installations, a shared directory would reuse the CMakeCache.txt (and Qt include paths) of another version
        String version = getProject().getProperty("qtjambi.jar.version");
        return "/var/tmp/qtjambi-cmake/" + CrossHost.workdirName(getProject().getBaseDir())
                + "/" + (version==null ? "default" : version)
                + "/" + (spec==null ? "default" : spec);
    }

    /**
     * Whether CMAKE_LINK_DEPENDS_NO_SHARED in the CMakeCache.txt of the build directory is the current setting
     * (see {@link #linkDependsNoShared}); true if the cache cannot be read here (a host without shared file system
     * is configured anyway).
     */
    private boolean linkDependsSettingMatches(CrossHost host, String binaryDir) {
        File cache;
        if(host==null) {
            cache = new File(binaryDir, "CMakeCache.txt");
        }else {
            String fsroot = host.fsroot();
            if(fsroot==null)
                return true;
            cache = new File(fsroot + binaryDir.replace('/', File.separatorChar), "CMakeCache.txt");
        }
        if(!cache.isFile())
            return true;
        String wanted = linkDependsNoShared(getProject()) ? "ON" : "OFF";
        try {
            for(String line : java.nio.file.Files.readAllLines(cache.toPath(), java.nio.charset.StandardCharsets.UTF_8)) {
                if(line.startsWith("CMAKE_LINK_DEPENDS_NO_SHARED:"))
                    return line.substring(line.indexOf('=')+1).trim().equalsIgnoreCase(wanted);
            }
        } catch (java.io.IOException | java.io.UncheckedIOException e) {
            return true;
        }
        return false; // configured before the setting existed
    }

    private boolean isConfigured(CrossHost host, String binaryDir) {
        if(host==null)
            return new File(binaryDir, "build.ninja").isFile();
        String fsroot = host.fsroot();
        if(fsroot!=null)
            return new File(fsroot + binaryDir.replace('/', File.separatorChar), "build.ninja").isFile();
        return false; // reconfiguring an existing build directory is cheap
    }

    /**
     * The function pointer resources (created here by create-function-pointer-qrc) on a host without shared file system.
     */
    private void pushFunctionPointerResources(CrossHost host, File buildRoot) {
        if(host.sharesFileSystem())
            return;
        File[] qrcs = new File(buildRoot, "QtJambi").listFiles((d, n)->n.startsWith("functionpointers") && n.endsWith(".qrc"));
        if(qrcs==null)
            return;
        for(File qrc : qrcs) {
            try {
                host.writeFile(host.toHostPath(qrc.getAbsolutePath()), new String(java.nio.file.Files.readAllBytes(qrc.toPath()), java.nio.charset.StandardCharsets.UTF_8));
            } catch (java.io.IOException e) {
                throw new BuildException(e);
            }
        }
    }

    /** qtjambi.configuration -> CMAKE_BUILD_TYPE values, mirroring QMakeTask.parseArguments(). */
    private List<String> configurations(PropertyHelper props) {
        String configuration = AntUtil.getPropertyAsString(props, Constants.CONFIGURATION);
        boolean forceDbg = Boolean.parseBoolean(AntUtil.getPropertyAsString(props, Constants.QTJAMBI_FORCE_DEBUG_INFO));
        List<String> result = new ArrayList<>();
        if(Constants.CONFIG_DEBUG_AND_RELEASE.equals(configuration)) {
            result.add("Release");
            // don't compile debug with forced debug info (except MSVC), like configure.pri
            if(!forceDbg || isMsvc(props))
                result.add("Debug");
        }else if(Constants.CONFIG_DEBUG.equals(configuration)) {
            result.add("Debug");
        }else {
            result.add("Release");
        }
        return result;
    }

    private boolean isMsvc(PropertyHelper props) {
        Toolchain toolchain = toolchain(getProject(), isTools);
        if(toolchain!=null)
            return toolchain.kind==Toolchain.Kind.msvc;
        if(!isTools && (CrossHost.of(getProject())!=null || OSInfo.instance(getProject()).crossOS()==OSInfo.OperationSystem.Android))
            return false;
        String compiler = AntUtil.getPropertyAsString(props, isTools ? Constants.TOOLS_COMPILER : Constants.COMPILER);
        return compiler!=null && compiler.startsWith("msvc");
    }

    /**
     * CMake resolves the Apple SDK (CMAKE_OSX_SYSROOT, e.g. .../SDKs/MacOSX27.0.sdk) once and keeps it in the cache.
     * After an Xcode update that SDK is gone and every compilation fails ("'type_traits' file not found"), as do the
     * compiler's implicit include directories cached with it. Such a cache is discarded, the configuration starts anew.
     */
    private void discardStaleSysroot(File binaryDir) {
        File cache = new File(binaryDir, "CMakeCache.txt");
        if(!cache.isFile())
            return;
        String sysroot = null;
        try {
            for(String line : java.nio.file.Files.readAllLines(cache.toPath(), java.nio.charset.StandardCharsets.UTF_8)) {
                if(line.startsWith("CMAKE_OSX_SYSROOT:")) {
                    int idx = line.indexOf('=');
                    if(idx>0)
                        sysroot = line.substring(idx+1).trim();
                    break;
                }
            }
        } catch (java.io.IOException e) {
            return;
        }
        // an SDK name (macosx) instead of a path is resolved anew by CMake
        if(sysroot==null || sysroot.isEmpty() || !sysroot.startsWith("/") || new File(sysroot).exists())
            return;
        getProject().log(this, "The SDK of the CMake cache no longer exists (" + sysroot + "): configuring " + binaryDir + " anew", Project.MSG_WARN);
        if(!cache.delete())
            throw new BuildException("Unable to delete " + cache);
        deleteRecursively(new File(binaryDir, "CMakeFiles"));
        // build.ninja depends on the deleted cache: without it the build action configures first
        new File(binaryDir, "build.ninja").delete();
    }

    /**
     * CMake caches the packages it found (Qt6_DIR, Qt6CoreTools_DIR, ...). A later configuration with another Qt kit,
     * e.g. a new Qt patch release in the same QtJambi version directory or another host kit (qtkit@&lt;spec&gt;),
     * passes the new CMAKE_PREFIX_PATH or QT_HOST_PATH, but CMake keeps using the packages of the old kit. Such a
     * cache is discarded (CMakeCache.txt and build.ninja): the objects stay, those whose command line changes are
     * compiled again.
     */
    private void discardForeignQtKit(PropertyHelper props, CrossHost host, String binaryDir) {
        File dirHere;
        if(host==null) {
            dirHere = new File(binaryDir);
        }else {
            String fsroot = host.fsroot();
            if(fsroot==null)
                return; // not readable here
            dirHere = new File(fsroot + binaryDir.replace('/', File.separatorChar));
        }
        File cache = new File(dirHere, "CMakeCache.txt");
        if(!cache.isFile())
            return;
        String cachedQtDir = null;
        String cachedHostPath = null;
        try {
            for(String line : java.nio.file.Files.readAllLines(cache.toPath(), java.nio.charset.StandardCharsets.UTF_8)) {
                if(line.startsWith("Qt6_DIR:"))
                    cachedQtDir = line.substring(line.indexOf('=')+1).trim();
                else if(line.startsWith("QT_HOST_PATH:"))
                    cachedHostPath = line.substring(line.indexOf('=')+1).trim();
            }
        } catch (java.io.IOException | java.io.UncheckedIOException e) {
            return;
        }
        String targetPrefix = host==null ? qtdir(props) : AntUtil.getPropertyAsString(props, CROSS_QT_PREFIX);
        String hostPath = expectedHostPath(props, host);
        String reason = null;
        if(cachedQtDir!=null && !cachedQtDir.isEmpty() && !cachedQtDir.endsWith("-NOTFOUND")
                && targetPrefix!=null && !targetPrefix.isEmpty() && !isBelow(host, cachedQtDir, targetPrefix)) {
            reason = "Qt6_DIR " + cachedQtDir + " is not in " + targetPrefix;
        }else if(cachedHostPath!=null && !cachedHostPath.isEmpty() && hostPath!=null && !samePath(host, cachedHostPath, hostPath)) {
            reason = "QT_HOST_PATH " + cachedHostPath + " instead of " + hostPath;
        }
        if(reason==null)
            return;
        getProject().log(this, "The CMake cache was configured with another Qt kit (" + reason + "): configuring " + binaryDir + " anew", Project.MSG_WARN);
        if(!cache.delete())
            throw new BuildException("Unable to delete " + cache);
        // build.ninja depends on the deleted cache: without it the build action configures first
        new File(dirHere, "build.ninja").delete();
    }

    /** QT_HOST_PATH the configuration passes (see {@link #configure}), null if none. */
    private String expectedHostPath(PropertyHelper props, CrossHost host) {
        if(isTools)
            return null;
        if(host!=null) {
            String hostPrefix = AntUtil.getPropertyAsString(props, CROSS_HOST_PREFIX);
            String toolchainFile = AntUtil.getPropertyAsString(props, CROSS_TOOLCHAIN);
            String sysroot = AntUtil.getPropertyAsString(props, CROSS_SYSROOT);
            if(hostPrefix==null || hostPrefix.isEmpty()
                    || ((toolchainFile==null || toolchainFile.isEmpty()) && (sysroot==null || sysroot.isEmpty())))
                return null;
            return cmakeHostKit(host, hostPrefix);
        }
        OSInfo osInfo = OSInfo.instance(getProject());
        if(osInfo.crossOS()==OSInfo.OperationSystem.Android
                || (osInfo.crossArch()!=null && osInfo.crossArch()!=osInfo.arch())) {
            try {
                return slashes(hostKit(props));
            } catch (BuildException e) {
                return null; // reported by the configuration
            }
        }
        return null;
    }

    /** Whether path lies in (or is) the directory dir: on this machine resolved and canonical, on a host as text. */
    private static boolean isBelow(CrossHost host, String path, String dir) {
        String p = normalizedPath(host, path);
        String d = normalizedPath(host, dir);
        return p.equals(d) || p.startsWith(d.endsWith("/") ? d : d + "/");
    }

    private static boolean samePath(CrossHost host, String a, String b) {
        return normalizedPath(host, a).equals(normalizedPath(host, b));
    }

    private static String normalizedPath(CrossHost host, String path) {
        String result = path;
        if(host==null) {
            try {
                result = new File(path).getCanonicalPath();
            } catch (java.io.IOException e) {
                result = new File(path).getAbsolutePath();
            }
            if(File.separatorChar=='\\')
                result = result.toLowerCase(java.util.Locale.ROOT);
        }
        result = result.replace('\\', '/');
        while(result.length()>1 && result.endsWith("/"))
            result = result.substring(0, result.length()-1);
        return result;
    }

    private static void deleteRecursively(File file) {
        File[] children = file.listFiles();
        if(children!=null) {
            for(File child : children)
                deleteRecursively(child);
        }
        file.delete();
    }

    /** Property: whether libraries are not relinked when a shared library they link against changes (see build.properties). */
    static final String LINK_DEPENDS_NO_SHARED_PROPERTY = "cmake.link.depends.no.shared";

    /**
     * Whether CMAKE_LINK_DEPENDS_NO_SHARED is set: the property cmake.link.depends.no.shared, by default true for
     * development builds and false for release builds, i.e. builds of Maven artifacts (maven* on the command line,
     * see {@link #markReleaseBuild}).
     */
    static boolean linkDependsNoShared(org.apache.tools.ant.Project project) {
        String value = PlatformProperties.lookup(project, LINK_DEPENDS_NO_SHARED_PROPERTY, null, null);
        return value==null || Boolean.parseBoolean(value.trim());
    }

    /**
     * Builds of Maven artifacts (maven* targets on the command line) are release builds: they relink against
     * changed shared libraries. Set as user property, so that ssh hosts get it with the other -D properties.
     */
    static void markReleaseBuild(org.apache.tools.ant.Project project) {
        if(project.getUserProperty(LINK_DEPENDS_NO_SHARED_PROPERTY)!=null || project.getProperty(RemoteAnt.REMOTE_PROPERTY)!=null)
            return;
        String invoked = project.getProperty("ant.project.invoked-targets");
        if(invoked==null)
            return;
        for(String target : invoked.split("\\s*,\\s*")) {
            if(Targets.isMavenTarget(target.trim())) {
                project.setUserProperty(LINK_DEPENDS_NO_SHARED_PROPERTY, "false");
                return;
            }
        }
    }

    /** Local paths are converted to host paths by {@link CrossHost#command}; host paths (e.g. /tmp/...) stay as they are. */
    private void configure(PropertyHelper props, CrossHost host, File buildRoot, String binaryDir, String config) {
        if(source==null)
            throw new BuildException("attribute source is missing");
        if(host==null)
            discardStaleSysroot(new File(binaryDir));
        discardForeignQtKit(props, host, binaryDir);
        OSInfo osInfo = OSInfo.instance(getProject());
        List<String> cmd = list(cmake(props, host),
                "-S", Util.makeCanonical(source).getAbsolutePath(),
                "-B", binaryDir,
                "-G", "Ninja",
                "-DCMAKE_BUILD_TYPE=" + config,
                "-DQTJAMBI_PLATFORM_BUILDDIR=" + slashes(buildRoot.getAbsolutePath()),
                "-DQTJAMBI_PATCH_VERSION=" + getProject().getProperty("qtjambi.patchversion"),
                "-DQTJAMBI_GENERATOR_OUTPUT_DIR=" + slashes(getProject().getProperty("qtjambi.generator.outputdir")),
                "-DQTJAMBI_FORCE_DEBUG_INFO=" + (Boolean.parseBoolean(AntUtil.getPropertyAsString(props, Constants.QTJAMBI_FORCE_DEBUG_INFO)) ? "ON" : "OFF"),
                "-DQTJAMBI_DEBUG_TOOLS=" + ("true".equals(AntUtil.getPropertyAsString(props, Constants.QTJAMBI_DEBUG_TOOLS)) ? "ON" : "OFF"));
        // development builds: a rebuilt shared library (e.g. libQtJambi) does not relink the libraries linked
        // against it, the symbols are resolved at load time; release builds (Maven artifacts) relink as usual
        cmd.add("-DCMAKE_LINK_DEPENDS_NO_SHARED=" + (linkDependsNoShared(getProject()) ? "ON" : "OFF"));
        if(isTools)
            cmd.add("-DQTJAMBI_GENERATOR_ONLY=ON");
        if(!isTools && osInfo.crossOS()==OSInfo.OperationSystem.Android)
            cmd.add("-DQTJAMBI_ANDROID_STRIP=" + Constants.androidStrip(getProject()));
        // debuginfo.level[@<spec>]: amount of debug info (the generator built here: the native configuration's spec)
        cmd.add("-DQTJAMBI_DEBUG_INFO_LEVEL=" + Constants.debugInfoLevel(getProject(), getProject().getProperty("qtjambi.osname")));
        if(autotestsLibDir!=null) {
            cmd.add("-DQTJAMBI_AUTOTESTS_ONLY=ON");
            cmd.add("-DQTJAMBI_LIB_PATH=" + slashes(Util.makeCanonical(autotestsLibDir).getAbsolutePath()));
            cmd.add("-DQTJAMBI_TEST_GENERATOR_OUTPUT_DIR=" + slashes(getProject().getProperty("test.generator.outputdir")));
        }
        // comma separated (as given by ant): a ';' would be turned into ':' for a WSL host (path lists)
        if(qtjambiModules!=null)
            cmd.add("-DQTJAMBI_MODULES=" + qtjambiModules);
        if(host!=null) {
            configureCrossHost(props, host, cmd);
        }else {
            String ninja = ninja(props);
            if(ninja!=null)
                cmd.add("-DCMAKE_MAKE_PROGRAM=" + slashes(ninja));
            String qtdir = qtdir(props);
            if(qtdir!=null)
                cmd.add("-DCMAKE_PREFIX_PATH=" + slashes(qtdir));
            // the target system, not the host (an Android build on a Mac builds no frameworks or jnilibs)
            if((isTools ? osInfo.os() : osInfo.crossOS())==OSInfo.OperationSystem.MacOS) {
                // like QMakeTask: frameworks (mac.os.generate.frameworks) or libraries with extension jnilib
                boolean frameworks = Boolean.parseBoolean(AntUtil.getPropertyAsString(props, Constants.MAC_OS_GENERATE_FRAMEWORKS));
                cmd.add("-DQTJAMBI_GENERATE_FRAMEWORKS=" + (frameworks ? "ON" : "OFF"));
                if(!frameworks)
                    cmd.add("-DQTJAMBI_EXTENSION_SHLIB=jnilib");
            }
            if(!isTools && osInfo.crossOS()==OSInfo.OperationSystem.Android) {
                // Qt for Android: toolchain of the kit (chains the NDK's), host tools from the host kit
                cmd.add("-DCMAKE_TOOLCHAIN_FILE=" + slashes(new File(qtdir, "lib/cmake/Qt6/qt.toolchain.cmake").getAbsolutePath()));
                cmd.add("-DQT_HOST_PATH=" + slashes(hostKit(props)));
                String ndk = AntUtil.getPropertyAsString(props, "qtjambi.android.ndk");
                if(ndk!=null && !ndk.isEmpty())
                    cmd.add("-DANDROID_NDK_ROOT=" + slashes(new File(ndk).getAbsolutePath()));
            }else if(!isTools && osInfo.crossArch()!=null && osInfo.crossArch()!=osInfo.arch()) {
                // e.g. windows-arm64 on x64: toolchain of the target kit, host tools (moc, rcc) from the host kit;
                // the compiler environment (vcvarsall x64_arm64) comes from Toolchain
                cmd.add("-DCMAKE_TOOLCHAIN_FILE=" + slashes(new File(qtdir, "lib/cmake/Qt6/qt.toolchain.cmake").getAbsolutePath()));
                cmd.add("-DQT_HOST_PATH=" + slashes(hostKit(props)));
            }
            // the compiler of the toolchain, not whatever CMake finds first on PATH
            Toolchain toolchain = toolchain(getProject(), isTools);
            if(toolchain!=null) {
                switch(toolchain.kind) {
                case msvc:
                    cmd.add("-DCMAKE_CXX_COMPILER=cl.exe");
                    break;
                case mingw:
                    cmd.add("-DCMAKE_CXX_COMPILER=" + slashes(new File(toolchain.location, "bin/g++.exe").getAbsolutePath()));
                    break;
                case llvm_mingw:
                    cmd.add("-DCMAKE_CXX_COMPILER=" + slashes(new File(toolchain.location, "bin/clang++.exe").getAbsolutePath()));
                    break;
                }
            }
            String javaHome = AntUtil.getPropertyAsString(props, Constants.JAVA_HOME_TARGET);
            if(javaHome!=null)
                cmd.add("-DJAVA_HOME_TARGET=" + slashes(javaHome));
            // vulkan.home[.<spec>] or the environment (Toolchain.applyVulkan); also the environment of cmake itself
            String vulkan = Toolchain.getEnv(Toolchain.environment(getProject(), isTools), "VULKAN_HOME");
            cmd.add("-DQTJAMBI_VULKAN_HOME=" + (vulkan==null ? "" : slashes(vulkan)));
        }
        run(host, buildRoot, cmd);
    }

    /**
     * Arguments for a build on a cross host (e.g. WSL): Qt and Ninja of the host, JDK of the host and, for a target
     * in a sysroot (linux-arm64), a toolchain file with the cross compiler of the mkspec and QT_HOST_PATH.
     */
    private void configureCrossHost(PropertyHelper props, CrossHost host, List<String> cmd) {
        String targetPrefix = AntUtil.getPropertyAsString(props, CROSS_QT_PREFIX);
        String hostPrefix = AntUtil.getPropertyAsString(props, CROSS_HOST_PREFIX);
        if(targetPrefix==null || targetPrefix.isEmpty())
            throw new BuildException("CMake build on " + host.url() + ": prefix of the target Qt unknown (" + CROSS_QT_PREFIX + ")");
        cmd.add("-DCMAKE_PREFIX_PATH=" + targetPrefix);
        String ninja = hostTool(host, hostPrefix, "Ninja/ninja");
        if(ninja!=null)
            cmd.add("-DCMAKE_MAKE_PROGRAM=" + ninja);
        String javaHome = host.javaHomeTarget(getProject());
        if(javaHome!=null)
            cmd.add("-DJAVA_HOME_TARGET=" + javaHome);
        String vulkan = host.buildEnvironment(getProject()).get("VULKAN_HOME");
        cmd.add("-DQTJAMBI_VULKAN_HOME=" + (vulkan==null ? "" : vulkan));
        String toolchainFile = AntUtil.getPropertyAsString(props, CROSS_TOOLCHAIN);
        String sysroot = AntUtil.getPropertyAsString(props, CROSS_SYSROOT);
        if((toolchainFile==null || toolchainFile.isEmpty()) && sysroot!=null && !sysroot.isEmpty()) {
            String mkspec = AntUtil.getPropertyAsString(props, CROSS_MKSPEC);
            // linux-aarch64-gnu-g++ -> aarch64-linux-gnu-g++ (the compiler qmake's mkspec uses)
            java.util.regex.Matcher matcher = java.util.regex.Pattern.compile("linux-(\\w+)-gnu-g\\+\\+").matcher(mkspec==null ? "" : mkspec);
            if(!matcher.matches())
                throw new BuildException("CMake build on " + host.url() + ": no cross compiler for mkspec " + mkspec + ". Specify cmake.toolchain@<spec>.");
            String processor = matcher.group(1);
            String compilerPrefix = processor + "-linux-gnu-";
            toolchainFile = hostScratchDir() + "/toolchain.cmake";
            host.writeFile(toolchainFile, String.join("\n",
                    "# generated by ant (CMakeTask) for " + mkspec,
                    "set(CMAKE_SYSTEM_NAME Linux)",
                    "set(CMAKE_SYSTEM_PROCESSOR " + processor + ")",
                    "set(CMAKE_SYSROOT \"" + sysroot + "\")",
                    "set(CMAKE_C_COMPILER " + compilerPrefix + "gcc)",
                    "set(CMAKE_CXX_COMPILER " + compilerPrefix + "g++)",
                    "set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)",
                    "set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)",
                    "set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)",
                    "set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE BOTH)",
                    ""));
        }
        if(toolchainFile!=null && !toolchainFile.isEmpty()) {
            cmd.add("-DCMAKE_TOOLCHAIN_FILE=" + toolchainFile);
            if(hostPrefix!=null && !hostPrefix.isEmpty()) {
                String cmakeHostPrefix = cmakeHostKit(host, hostPrefix);
                cmd.add("-DQT_HOST_PATH=" + cmakeHostPrefix);
                cmd.add("-DQT_HOST_PATH_CMAKE_DIR=" + cmakeHostPrefix + "/lib/cmake");
            }
        }
    }

    /** Prefix of the host's Qt kit (host tools when cross compiling): tools.qtdir, else the parent of tools.qt.bindir. */
    private String hostKit(PropertyHelper props) {
        String qtdir = AntUtil.getPropertyAsString(props, "tools.qtdir");
        if(qtdir!=null && !qtdir.isEmpty())
            return qtdir;
        String bindir = AntUtil.getPropertyAsString(props, Constants.TOOLS_BINDIR);
        if(bindir==null || bindir.isEmpty())
            throw new BuildException("CMake cross build: host Qt kit unknown (tools.qt.bindir)");
        return new File(bindir).getParentFile().getAbsolutePath();
    }

    /**
     * The host kit for QT_HOST_PATH: it needs the CMake packages of the host tools (lib/cmake/Qt6CoreTools).
     * A kit without them (e.g. gcc_64_minimal, chosen by qtkit@&lt;spec&gt; for qmake) would let CMake take the
     * tools packages of the target Qt in the sysroot, and the build would run the target's moc on the host
     * ("/lib/ld-linux-aarch64.so.1: No such file or directory"). Then the full kit next to it is used (gcc_64).
     */
    private String cmakeHostKit(CrossHost host, String hostPrefix) {
        String coreTools = "/lib/cmake/Qt6CoreTools";
        if(host.hostFileExists(hostPrefix + coreTools))
            return hostPrefix;
        int idx = hostPrefix.lastIndexOf('_');
        if(idx>hostPrefix.lastIndexOf('/')) {
            String fullKit = hostPrefix.substring(0, idx);
            if(host.hostFileExists(fullKit + coreTools)) {
                getProject().log(this, "Host kit " + hostPrefix + " has no CMake packages of the host tools: QT_HOST_PATH=" + fullKit, Project.MSG_VERBOSE);
                return fullKit;
            }
        }
        getProject().log(this, "Host kit " + hostPrefix + " has no " + coreTools.substring(1) + ": CMake may use the tools of the target Qt", Project.MSG_WARN);
        return hostPrefix;
    }

    /**
     * A tool of the Qt installer on the host: &lt;installer root&gt;/Tools/&lt;relative&gt; where the installer root
     * is two levels above the host kit (e.g. /opt/Qt for /opt/Qt/6.12.0/gcc_64), or null if it does not exist there.
     */
    private static String hostTool(CrossHost host, String hostPrefix, String relative) {
        if(hostPrefix==null || hostPrefix.isEmpty())
            return null;
        int idx = hostPrefix.lastIndexOf('/');
        idx = idx>0 ? hostPrefix.lastIndexOf('/', idx-1) : -1;
        if(idx<=0)
            return null;
        String tool = hostPrefix.substring(0, idx) + "/Tools/" + relative;
        String fsroot = host.fsroot();
        if(fsroot!=null && !new File(fsroot + tool.replace('/', File.separatorChar)).isFile())
            return null;
        return tool;
    }

    private List<String> buildArgs(PropertyHelper props, CrossHost host, String binaryDir) {
        List<String> cmd = list(cmake(props, host), "--build", binaryDir);
        if(target!=null && !target.isEmpty() && !"all".equals(target))
            cmd.addAll(list("--target", target));
        if("false".equalsIgnoreCase(AntUtil.getPropertyAsString(props, "parallel"))) {
            cmd.addAll(list("--parallel", "1"));
        }else {
            // jobs@<spec>: without it ninja starts cores+2 jobs, which can exhaust the memory of a WSL VM
            int jobs = Constants.buildJobs(getProject());
            if(jobs>0)
                cmd.addAll(list("--parallel", Integer.toString(jobs)));
        }
        return cmd;
    }

    /** Attempts of a build whose link step failed only because an output file was locked. */
    private static final int LOCKED_OUTPUT_ATTEMPTS = 4;

    /**
     * Messages of the MSVC linker that an output file could not be opened or written: on Windows a scanner (e.g. an
     * antivirus Auto-Protect) briefly holds a freshly written DLL, so that the next write of it fails.
     */
    private static final java.util.regex.Pattern LOCKED_OUTPUT = java.util.regex.Pattern.compile("\\bLNK(1104|1168|1201)\\b");

    /**
     * cmake --build; if it failed only at locked output files (see {@link #LOCKED_OUTPUT}), it is repeated after a
     * pause: ninja runs only the failed and remaining steps again.
     */
    private void runBuild(CrossHost host, File buildRoot, List<String> cmd) {
        for(int attempt=1; ; ++attempt) {
            java.util.concurrent.atomic.AtomicBoolean locked = new java.util.concurrent.atomic.AtomicBoolean();
            java.util.concurrent.atomic.AtomicBoolean otherError = new java.util.concurrent.atomic.AtomicBoolean();
            org.apache.tools.ant.BuildListener listener = new org.apache.tools.ant.BuildListener() {
                @Override public void messageLogged(org.apache.tools.ant.BuildEvent event) {
                    // all messages while cmake runs: its output is logged by stand-in tasks (AntUtil.prefixed)
                    // and by the threads of the output consumers, so the task of the event is not this one
                    String message = event.getMessage();
                    if(message==null)
                        return;
                    if(LOCKED_OUTPUT.matcher(message).find())
                        locked.set(true);
                    else if(message.contains(": error") || message.contains(": fatal error") || message.contains("error LNK"))
                        otherError.set(true);
                }
                @Override public void buildStarted(org.apache.tools.ant.BuildEvent event) {}
                @Override public void buildFinished(org.apache.tools.ant.BuildEvent event) {}
                @Override public void targetStarted(org.apache.tools.ant.BuildEvent event) {}
                @Override public void targetFinished(org.apache.tools.ant.BuildEvent event) {}
                @Override public void taskStarted(org.apache.tools.ant.BuildEvent event) {}
                @Override public void taskFinished(org.apache.tools.ant.BuildEvent event) {}
            };
            getProject().addBuildListener(listener);
            try {
                run(host, buildRoot, cmd);
                return;
            } catch (BuildException e) {
                if(!locked.get() || otherError.get() || attempt>=LOCKED_OUTPUT_ATTEMPTS)
                    throw e;
                long pause = 5L * attempt;
                AntUtil.log(getProject(), this, "Link step failed at a locked output file (attempt " + attempt + " of " + LOCKED_OUTPUT_ATTEMPTS
                        + ", e.g. an antivirus scanning the new DLL): building again in " + pause + " s", Project.MSG_WARN);
                try {
                    Thread.sleep(pause*1000);
                } catch (InterruptedException ie) {
                    Thread.currentThread().interrupt();
                    throw e;
                }
            } finally {
                getProject().removeBuildListener(listener);
            }
        }
    }

    private void run(CrossHost host, File buildRoot, List<String> cmd) {
        if(host!=null) {
            // cmake runs on the cross host; the local environment is not passed through
            Exec.execute(this, host.command(buildRoot, host.buildEnvironment(getProject()), cmd), null, getProject(), null, null, new java.util.HashMap<>());
            return;
        }
        PropertyHelper props = PropertyHelper.getPropertyHelper(getProject());
        // environment of the toolchain (e.g. MSVC loaded from vcvarsall.bat) plus JAVA_HOME_TARGET,
        // like QMakeTask/MakeTask; Qt's bin directory (rcc, moc, Qt DLLs for the build tools) first on PATH
        Map<String,String> env = Toolchain.environment(getProject(), isTools);
        String path = Toolchain.getEnv(env, "PATH");
        String prefix = AntUtil.getPropertyAsString(props, isTools ? Constants.TOOLS_BINDIR : Constants.BINDIR);
        if(isTools) {
            String compilerPath = AntUtil.getPropertyAsString(props, "tools.compiler.path");
            if(compilerPath!=null && !compilerPath.isEmpty())
                prefix = (prefix==null || prefix.isEmpty() ? "" : prefix + File.pathSeparator) + new File(compilerPath).getAbsolutePath();
        }
        if(prefix!=null && !prefix.isEmpty())
            Toolchain.putEnv(env, "PATH", prefix + (path==null || path.isEmpty() ? "" : File.pathSeparator + path));
        if(!isTools && OSInfo.instance(getProject()).crossOS()==OSInfo.OperationSystem.Android) {
            String ndk = AntUtil.getPropertyAsString(props, "qtjambi.android.ndk");
            if(ndk!=null && !ndk.isEmpty())
                Toolchain.putEnv(env, "ANDROID_NDK_ROOT", new File(ndk).getAbsolutePath().replace('\\', '/'));
        }
        Exec.execute(this, cmd, buildRoot, getProject(), null, null, env);
    }

    /** cmake of the cross host (cmake@&lt;spec&gt;, else Tools/CMake of the host's Qt installer, else PATH) or {@link #cmake(PropertyHelper)}. */
    private String cmake(PropertyHelper props, CrossHost host) {
        if(host==null)
            return cmake(props);
        String value = AntUtil.getPropertyAsString(props, CROSS_CMAKE);
        if(value!=null && !value.isEmpty())
            return value;
        String tool = hostTool(host, AntUtil.getPropertyAsString(props, CROSS_HOST_PREFIX), "CMake/bin/cmake");
        return tool!=null ? tool : "cmake";
    }

    /** qtjambi.cmake, else the CMake shipped with the Qt installer, else cmake from PATH. */
    private String cmake(PropertyHelper props) {
        String value = AntUtil.getPropertyAsString(props, "qtjambi.cmake");
        if(value!=null && !value.isEmpty())
            return value;
        File tools = qtTools(props);
        if(tools!=null) {
            // Windows: Tools/CMake_64, Linux: Tools/CMake, macOS: Tools/CMake/CMake.app
            for(String candidate : new String[] {"CMake_64/bin/cmake.exe", "CMake/bin/cmake", "CMake/CMake.app/Contents/bin/cmake"}) {
                File f = new File(tools, candidate);
                if(f.isFile())
                    return f.getAbsolutePath();
            }
        }
        return "cmake";
    }

    /** qtjambi.ninja, else the Ninja shipped with the Qt installer, else null (CMake searches PATH). */
    private String ninja(PropertyHelper props) {
        String value = AntUtil.getPropertyAsString(props, "qtjambi.ninja");
        if(value!=null && !value.isEmpty())
            return value;
        File tools = qtTools(props);
        if(tools!=null) {
            File f = new File(tools, OSInfo.instance(getProject()).os()==OSInfo.OperationSystem.Windows ? "Ninja/ninja.exe" : "Ninja/ninja");
            if(f.isFile())
                return f.getAbsolutePath();
        }
        return null;
    }

    /** <Qt installer root>/Tools, derived from qtjambi.qtdir = <root>/<version>/<kit> like MakeTask does for jom. */
    private File qtTools(PropertyHelper props) {
        String qtdir = qtdir(props);
        if(qtdir==null)
            return null;
        File root = new File(qtdir).getParentFile();
        root = root==null ? null : root.getParentFile();
        File tools = root==null ? null : new File(root, "Tools");
        return tools!=null && tools.isDirectory() ? tools : null;
    }

    /**
     * Qt installation: for the generator build the host kit (tools.qtdir, else the parent of tools.qt.bindir,
     * which differs from qtjambi.qtdir in cross builds), else qtjambi.qtdir.
     */
    private String qtdir(PropertyHelper props) {
        if(isTools) {
            String qtdir = AntUtil.getPropertyAsString(props, "tools.qtdir");
            if(qtdir!=null && !qtdir.isEmpty())
                return qtdir;
            String bindir = AntUtil.getPropertyAsString(props, Constants.TOOLS_BINDIR);
            if(bindir!=null && !bindir.isEmpty() && new File(bindir).getParentFile()!=null)
                return new File(bindir).getParentFile().getAbsolutePath();
        }
        return AntUtil.getPropertyAsString(props, "qtjambi.qtdir");
    }

    private static String slashes(String path) {
        return path==null ? "" : path.replace('\\', '/');
    }

    private static List<String> list(String... values) {
        List<String> result = new ArrayList<>();
        for(String v : values)
            result.add(v);
        return result;
    }

    public void setAction(String action) {
        this.action = action;
    }

    public void setDir(String dir) {
        this.dir = dir;
    }

    public void setSource(String source) {
        this.source = source;
    }

    public void setQtjambiModules(String qtjambiModules) {
        this.qtjambiModules = qtjambiModules;
    }

    public void setTarget(String target) {
        this.target = target;
    }

    /** true: build only the generator with the tools Qt (ant targets tools.generator.*). */
    public void setTools(boolean tools) {
        this.isTools = tools;
    }

    /** Builds only the autotests library, linked against the libraries in this directory (lib of the main build). */
    public void setAutotests(String libDir) {
        this.autotestsLibDir = libDir==null || libDir.isEmpty() ? null : libDir;
    }
}
