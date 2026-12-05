###################################################################################################
##
## Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
##
## This file is part of Qt Jambi.
##
## $BEGIN_LICENSE$
##
## GNU Lesser General Public License Usage
## This file may be used under the terms of the GNU Lesser
## General Public License version 2.1 as published by the Free Software
## Foundation and appearing in the file LICENSE.LGPL included in the
## packaging of this file.  Please review the following information to
## ensure the GNU Lesser General Public License version 2.1 requirements
## will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
##
## GNU General Public License Usage
## Alternatively, this file may be used under the terms of the GNU
## General Public License version 3.0 as published by the Free Software
## Foundation and appearing in the file LICENSE.GPL included in the
## packaging of this file.  Please review the following information to
## ensure the GNU General Public License version 3.0 requirements will be
## met: http://www.gnu.org/copyleft/gpl.html.
##
## $END_LICENSE$
##
## This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
## WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
##
###################################################################################################

# CMake counterpart of QtJambi/configure.pri.
# Goal: produce the same file names, flags and output layout as the qmake build,
# so that ant's bundle/deployment steps work unchanged.

include_guard(GLOBAL)

# ---------------------------------------------------------------------------
# Inputs (passed by ant, see io.qt.tools.ant.CMakeTask)
# ---------------------------------------------------------------------------
set(QTJAMBI_MODULES "" CACHE STRING "QtJambi modules to build (ant: qtjambi.modules, separated by , or ;)")
string(REPLACE "," ";" QTJAMBI_MODULES "${QTJAMBI_MODULES}")
set(QTJAMBI_PATCH_VERSION "" CACHE STRING "QtJambi patch version")
set(QTJAMBI_PLATFORM_BUILDDIR "" CACHE PATH "Output root (ant: qtjambi.builddir)")
set(QTJAMBI_GENERATOR_OUTPUT_DIR "" CACHE PATH "Generator output (ant: qtjambi.generator.outputdir)")
set(JAVA_HOME_TARGET "$ENV{JAVA_HOME_TARGET}" CACHE PATH "JDK used for JNI headers")
option(QTJAMBI_FORCE_DEBUG_INFO "Generate debug info for release builds" OFF)
set(QTJAMBI_DEBUG_INFO_LEVEL "" CACHE STRING "Debug info of release libraries (GCC, Clang): full, lines or empty (lines for MinGW, full otherwise)")
# Android release libraries (the NDK toolchain always compiles with -g): the debug info goes to <lib>.debug
# (debuginfo jar), the library is stripped: unneeded (also symbols not needed for linking), debug (only the
# debug info) or none (unchanged, with debug info). ant: android.strip
set(QTJAMBI_ANDROID_STRIP "unneeded" CACHE STRING "Android release libraries: unneeded, debug or none")
option(QTJAMBI_DEBUG_TOOLS "Define QTJAMBI_DEBUG_TOOLS" OFF)
# macOS (ant: mac.os.generate.frameworks): QtJambi libraries as frameworks, else plain libraries
option(QTJAMBI_GENERATE_FRAMEWORKS "macOS: build the QtJambi libraries as frameworks" OFF)
set(QTJAMBI_EXTENSION_SHLIB "" CACHE STRING "macOS without frameworks: file extension of the QtJambi libraries (e.g. jnilib)")
# Vulkan SDK like configure.pri (INCLUDEPATH += $$VULKAN_HOME/Include); ant sets VULKAN_HOME from vulkan.home[.<spec>].
# Cached, so that reconfiguring without the environment keeps it. Qt's own Vulkan detection uses VULKAN_SDK.
set(QTJAMBI_VULKAN_HOME "$ENV{VULKAN_HOME}" CACHE PATH "Vulkan SDK (VULKAN_HOME)")
set(QTJAMBI_VULKAN_INCLUDE "")
if(NOT QTJAMBI_VULKAN_HOME STREQUAL "")
    if(EXISTS "${QTJAMBI_VULKAN_HOME}/include")
        set(QTJAMBI_VULKAN_INCLUDE "${QTJAMBI_VULKAN_HOME}/include")
    elseif(EXISTS "${QTJAMBI_VULKAN_HOME}/Include")
        set(QTJAMBI_VULKAN_INCLUDE "${QTJAMBI_VULKAN_HOME}/Include")
    endif()
endif()
# Cross builds with a sysroot (CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY) re-root every include search into the
# sysroot, so Qt's FindWrapVulkanHeaders cannot find the SDK outside it and warns at each find_package(Qt6 <module>).
# The Vulkan headers do not depend on the architecture: hand the SDK's directory over as found.
if(CMAKE_CROSSCOMPILING AND NOT QTJAMBI_VULKAN_INCLUDE STREQUAL ""
        AND NOT Vulkan_INCLUDE_DIR AND EXISTS "${QTJAMBI_VULKAN_INCLUDE}/vulkan/vulkan.h")
    set(Vulkan_INCLUDE_DIR "${QTJAMBI_VULKAN_INCLUDE}" CACHE PATH "Vulkan headers (from QTJAMBI_VULKAN_HOME)" FORCE)
endif()

if(QTJAMBI_PATCH_VERSION STREQUAL "")
    message(FATAL_ERROR "Please set QTJAMBI_PATCH_VERSION")
endif()
if(QTJAMBI_PLATFORM_BUILDDIR STREQUAL "")
    message(FATAL_ERROR "Please set QTJAMBI_PLATFORM_BUILDDIR")
endif()
if(NOT CMAKE_BUILD_TYPE MATCHES "^(Release|Debug)$")
    message(FATAL_ERROR "CMAKE_BUILD_TYPE must be Release or Debug (one build dir per configuration)")
endif()
if(IOS)
    # Not ported yet: iOS (no PCH, static plugins)
    message(FATAL_ERROR "The CMake build does not support this platform yet. Use qmake.")
endif()
set(QTJAMBI_FRAMEWORKS OFF)
if(APPLE AND QTJAMBI_GENERATE_FRAMEWORKS)
    set(QTJAMBI_FRAMEWORKS ON)
endif()

if(JAVA_HOME_TARGET STREQUAL "")
    set(JAVA_HOME_TARGET "$ENV{JAVA_HOME}")
endif()
if(NOT EXISTS "${JAVA_HOME_TARGET}/include/jni.h")
    message(FATAL_ERROR "Please set JAVA_HOME_TARGET or JAVA_HOME to a JDK. Current: '${JAVA_HOME_TARGET}'")
endif()
# MinGW's windres passes the include directories of .rc files unquoted to its preprocessor, so a JDK below
# "C:\Program Files" breaks the resource compilation: use the short (8.3) name of such a path. Without 8.3 names
# the path stays as it is.
if(MINGW AND CMAKE_HOST_WIN32 AND JAVA_HOME_TARGET MATCHES " ")
    # the directory as working directory: no quoting of the path on cmd's command line
    execute_process(COMMAND cmd /c for %I in (.) do @echo %~sI
                    WORKING_DIRECTORY "${JAVA_HOME_TARGET}"
                    OUTPUT_VARIABLE _qtjambi_jdk_short OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(_qtjambi_jdk_short AND NOT _qtjambi_jdk_short MATCHES " " AND EXISTS "${_qtjambi_jdk_short}/include/jni.h")
        file(TO_CMAKE_PATH "${_qtjambi_jdk_short}" JAVA_HOME_TARGET)
    endif()
endif()

file(TO_CMAKE_PATH "${QTJAMBI_PLATFORM_BUILDDIR}" QTJAMBI_PLATFORM_BUILDDIR)
if(QTJAMBI_GENERATOR_OUTPUT_DIR STREQUAL "")
    # same fallback as configure.pri: <root>/<version>/generate/qtjambi
    set(QTJAMBI_GENERATED_SOURCES_BASE "")
else()
    file(TO_CMAKE_PATH "${QTJAMBI_GENERATOR_OUTPUT_DIR}/cpp" QTJAMBI_GENERATED_SOURCES_BASE)
endif()

# Generated sources live outside the source tree, so their object paths contain the mangled
# full path. cl.exe fails beyond 260 characters; ~100 characters for the build dir are safe.
string(LENGTH "${CMAKE_BINARY_DIR}" binary_dir_length)
if(WIN32 AND binary_dir_length GREATER 100)
    message(WARNING "Build directory path has ${binary_dir_length} characters; object paths of generated "
                    "sources may exceed 260 characters (cl.exe error C1083). Use a shorter qtjambi.builddir.")
endif()

set(QTJAMBI_SOURCES_BASE "${CMAKE_CURRENT_LIST_DIR}/..")
cmake_path(NORMAL_PATH QTJAMBI_SOURCES_BASE)
string(REGEX REPLACE "/$" "" QTJAMBI_SOURCES_BASE "${QTJAMBI_SOURCES_BASE}")
# separate debug information of ELF targets once per link (qtjambi_apply_force_debug_info)
set(QTJAMBI_SEPARATE_DEBUG_INFO_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/QtJambiSeparateDebugInfo.cmake")

# ---------------------------------------------------------------------------
# Output layout: identical to qmake (DESTDIR = <builddir>/lib, DLLDESTDIR = <builddir>/bin)
# ---------------------------------------------------------------------------
set(QTJAMBI_LIB_DIR "${QTJAMBI_PLATFORM_BUILDDIR}/lib")
set(QTJAMBI_BIN_DIR "${QTJAMBI_PLATFORM_BUILDDIR}/bin")
set(QTJAMBI_INCLUDE_DIR "${QTJAMBI_PLATFORM_BUILDDIR}/include")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")

# RUNPATH/LC_RPATH on Unix incl. macOS, like CONFIG += no_default_rpath no_qt_rpath in the .pro files:
# only the $ORIGIN/@loader_path paths set per target (INSTALL_RPATH, see qtjambi_set_runpath), never the
# build machine's Qt library path or absolute build-tree paths that CMake would add to the build RPATH.
if(UNIX)
    set(CMAKE_BUILD_WITH_INSTALL_RPATH ON)
    set(CMAKE_INSTALL_RPATH_USE_LINK_PATH OFF)
endif()
if(APPLE)
    set(CMAKE_MACOSX_RPATH ON)   # install names @rpath/...
endif()

# qYieldCpu() of older Qt versions (e.g. 6.8.3) calls __yield() if __has_builtin(__yield). Apple clang 21 (Xcode 27)
# reports that builtin for arm64 but rejects its use without <arm_acle.h>: "implicitly declaring library function
# '__yield'" is an error in every source including qglobal.h. Without the diagnostic the builtin compiles to the yield
# instruction. Newer Qt versions test __builtin_arm_yield first and do not need this. In C++ the option only affects
# such library builtins: calling an undeclared function remains an error (undeclared identifier).
if(APPLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    foreach(header "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_LIBS}/QtCore.framework/Headers/qyieldcpu.h"
                   "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}/QtCore/qyieldcpu.h")
        if(EXISTS "${header}")
            file(READ "${header}" yieldcpu)
            string(FIND "${yieldcpu}" "__has_builtin(__yield)" yield_pos)
            string(FIND "${yieldcpu}" "__has_builtin(__builtin_arm_yield)" arm_yield_pos)
            if(yield_pos GREATER_EQUAL 0 AND (arm_yield_pos LESS 0 OR yield_pos LESS arm_yield_pos))
                message(STATUS "qyieldcpu.h uses __yield(): compiling with -Wno-implicit-function-declaration")
                add_compile_options($<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:-Wno-implicit-function-declaration>)
            endif()
            break()
        endif()
    endforeach()
endif()

# qtjambi_set_runpath(<target> <paths...>): RUNPATH of <target> on non-Apple Unix except Android (no paths: none)
function(qtjambi_set_runpath target)
    if(UNIX AND NOT APPLE AND NOT ANDROID)
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "${ARGN}")
    endif()
endfunction()

# qtjambi_set_macos_rpath(<target> <paths...>): LC_RPATH entries of <target> on macOS (no paths: none)
function(qtjambi_set_macos_rpath target)
    if(APPLE)
        set_target_properties(${target} PROPERTIES INSTALL_RPATH "${ARGN}")
    endif()
endfunction()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(QTJAMBI_IS_DEBUG ON)
    set(QTJAMBICONF debug)
else()
    set(QTJAMBI_IS_DEBUG OFF)
    set(QTJAMBICONF release)
endif()

# ---------------------------------------------------------------------------
# Compiler flags matching the qmake mkspecs
# ---------------------------------------------------------------------------
set(QTJAMBI_GNU_LIKE OFF)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
    set(QTJAMBI_GNU_LIKE ON)
endif()

if(MSVC)
    # qmake (win32-msvc): -O2 / -Zi -MDd, no /RTC1, no /D_WINDOWS
    set(CMAKE_CXX_FLAGS "/DWIN32")
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG")
    # /Zi for Debug comes from CMAKE_MSVC_DEBUG_INFORMATION_FORMAT (policy CMP0141)
    set(CMAKE_CXX_FLAGS_DEBUG "/Od /Ob0")
    set(CMAKE_SHARED_LINKER_FLAGS_RELEASE "/INCREMENTAL:NO /OPT:REF /OPT:ICF")
    set(CMAKE_SHARED_LINKER_FLAGS_DEBUG "/DEBUG")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/INCREMENTAL:NO /OPT:REF /OPT:ICF")
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "/DEBUG")
    set(QTJAMBI_MSVC_COMMON_FLAGS
        /Zc:wchar_t /FS /Zc:rvalueCast /Zc:inline /Zc:strictStrings /Zc:throwingNew
        /permissive- /Zc:__cplusplus /Zc:externConstexpr /await:strict /utf-8
        /W3 /w34100 /w34189 /w44456 /w44457 /w44458 /wd4577 /wd4467 /EHsc)
endif()

# Compiler option for the amount of debug info of release libraries (GCC, Clang), QTJAMBI_DEBUG_INFO_LEVEL
# (ant: debuginfo.level[@<spec>]): full (-g) or lines (-g1: line tables and function names, enough for backtraces
# with file and line, no variables and types). Empty: lines for MinGW (GCC and llvm-mingw, where full debug info
# made QtJambi6.dll some 300 MB and GNU ld take many minutes to link it), full otherwise.
function(qtjambi_debug_info_option var)
    set(level "${QTJAMBI_DEBUG_INFO_LEVEL}")
    if(level STREQUAL "")
        if(MINGW)
            set(level "lines")
        else()
            set(level "full")
        endif()
    endif()
    if(level STREQUAL "lines")
        set(${var} -g1 PARENT_SCOPE)
    elseif(level STREQUAL "full")
        set(${var} -g PARENT_SCOPE)
    else()
        message(FATAL_ERROR "QTJAMBI_DEBUG_INFO_LEVEL: full or lines expected, not ${level}")
    endif()
endfunction()

# Android: host independent paths in debug info and __FILE__ (-ffile-prefix-map), so that macOS, Windows and Linux
# hosts produce comparable libraries. Mapped are the sources (src/cpp), the generator output (as <module>/<file>,
# like sources/<module>/<file> in the debuginfo jars), the build directory (DW_AT_comp_dir), the NDK and the Qt kit.
# The directories do not contain each other, so the order of the options does not matter.
function(qtjambi_android_prefix_map target)
    if(NOT ANDROID)
        return()
    endif()
    set(maps "${QTJAMBI_SOURCES_BASE}/=")
    if(NOT QTJAMBI_GENERATED_SOURCES_BASE STREQUAL "")
        list(APPEND maps "${QTJAMBI_GENERATED_SOURCES_BASE}/=")
    endif()
    list(APPEND maps "${CMAKE_BINARY_DIR}=.")
    if(ANDROID_NDK)
        file(TO_CMAKE_PATH "${ANDROID_NDK}" ndk)
    elseif(CMAKE_ANDROID_NDK)
        file(TO_CMAKE_PATH "${CMAKE_ANDROID_NDK}" ndk)
    else()
        set(ndk "")
    endif()
    if(NOT ndk STREQUAL "")
        string(REGEX REPLACE "/$" "" ndk "${ndk}")
        list(APPEND maps "${ndk}=/android-ndk")
    endif()
    if(QT6_INSTALL_PREFIX)
        file(TO_CMAKE_PATH "${QT6_INSTALL_PREFIX}" qt)
        string(REGEX REPLACE "/$" "" qt "${qt}")
        list(APPEND maps "${qt}=/qt")
    endif()
    foreach(map IN LISTS maps)
        target_compile_options(${target} PRIVATE "-ffile-prefix-map=${map}")
    endforeach()
endfunction()

# Release with debug info: what qmake does for CONFIG+=force_debug_info
function(qtjambi_apply_force_debug_info target)
    qtjambi_debug_info_option(debug_info_option)
    if(ANDROID AND NOT QTJAMBI_IS_DEBUG)
        # the NDK toolchain compiles with -g: a later -g1 reduces it
        if(debug_info_option STREQUAL "-g1")
            target_compile_options(${target} PRIVATE -g1)
        endif()
        # separate_debug_info for Android: <file>.debug (packed into the debuginfo jar), the library stripped
        # (QTJAMBI_ANDROID_STRIP) with a debuglink; crash logs keep their function names with "debug"
        if(CMAKE_OBJCOPY AND NOT QTJAMBI_ANDROID_STRIP STREQUAL "none")
            if(QTJAMBI_ANDROID_STRIP STREQUAL "debug")
                set(strip_mode --strip-debug)
            else()
                set(strip_mode --strip-unneeded)
            endif()
            # once per link, see QtJambiSeparateDebugInfo.cmake
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} "-DOBJCOPY=${CMAKE_OBJCOPY}" "-DREADELF=${CMAKE_READELF}"
                        "-DFILE=$<TARGET_FILE:${target}>" "-DSTRIP_MODE=${strip_mode}"
                        -P "${QTJAMBI_SEPARATE_DEBUG_INFO_SCRIPT}"
                WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
                VERBATIM)
        endif()
        return()
    endif()
    if(NOT QTJAMBI_FORCE_DEBUG_INFO OR QTJAMBI_IS_DEBUG)
        return()
    endif()
    if(MSVC)
        target_compile_options(${target} PRIVATE /Zi)
        target_link_options(${target} PRIVATE /DEBUG)
    elseif(APPLE)
        target_compile_options(${target} PRIVATE ${debug_info_option})
        # separate_debug_info on macOS (like qmake): <lib>/<bundle or file>.dSYM/Contents/Resources/DWARF/<name>
        # via dsymutil --flat, then strip -S
        get_target_property(is_framework ${target} FRAMEWORK)
        get_target_property(is_bundle ${target} MACOSX_BUNDLE)
        if(is_framework OR is_bundle)
            set(dsym "$<TARGET_BUNDLE_DIR:${target}>.dSYM")
        else()
            set(dsym "$<TARGET_FILE:${target}>.dSYM")
        endif()
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${dsym}/Contents/Resources/DWARF"
            COMMAND dsymutil $<TARGET_FILE:${target}> --flat -o "${dsym}/Contents/Resources/DWARF/$<TARGET_FILE_NAME:${target}>"
            COMMAND strip -S $<TARGET_FILE:${target}>
            VERBATIM)
    elseif(MINGW)
        # MinGW (GCC and llvm-mingw), by default with line tables only (see qtjambi_debug_info_option).
        # objcopy is GNU objcopy or llvm-objcopy (COFF: --only-keep-debug, --strip-debug and --add-gnu-debuglink
        # work alike).
        target_compile_options(${target} PRIVATE ${debug_info_option})
        # separate_debug_info like on Linux: <dll>.debug next to the library (packed into the debuginfo jar,
        # see CreateNativeDeploymentTask), the library stripped with a debuglink (read by gdb)
        if(CMAKE_OBJCOPY)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_OBJCOPY} --only-keep-debug $<TARGET_FILE:${target}> $<TARGET_FILE:${target}>.debug
                COMMAND ${CMAKE_OBJCOPY} --strip-debug $<TARGET_FILE:${target}>
                COMMAND ${CMAKE_OBJCOPY} --add-gnu-debuglink=$<TARGET_FILE_NAME:${target}>.debug $<TARGET_FILE:${target}>
                # next to the copy of the DLL in bin (qtjambi_copy_dll_to_bin), where the deployment looks for it
                COMMAND ${CMAKE_COMMAND} -E make_directory "${QTJAMBI_BIN_DIR}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${target}>.debug "${QTJAMBI_BIN_DIR}"
                WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
                VERBATIM)
        endif()
    else()
        target_compile_options(${target} PRIVATE ${debug_info_option})
        # separate_debug_info: <file>.debug next to the library, debuglink in the library; once per link (the
        # versioned libraries run their POST_BUILD commands with the symlinks, see QtJambiSeparateDebugInfo.cmake)
        if(CMAKE_OBJCOPY AND NOT WIN32)
            add_custom_command(TARGET ${target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} "-DOBJCOPY=${CMAKE_OBJCOPY}" "-DREADELF=${CMAKE_READELF}"
                        "-DFILE=$<TARGET_FILE:${target}>" -DSTRIP_MODE=--strip-debug
                        -P "${QTJAMBI_SEPARATE_DEBUG_INFO_SCRIPT}"
                WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
                VERBATIM)
        endif()
    endif()
endfunction()

# ---------------------------------------------------------------------------
# File names
# ---------------------------------------------------------------------------
# qmake: debug suffix "d" (Windows) or "_debug"; on Windows the major version
# is appended to versioned libraries (QtJambiCore6.dll / QtJambiCored6.dll).
function(qtjambi_set_output_name target base)
    cmake_parse_arguments(A "UNVERSIONED" "" "" ${ARGN})
    set(name "${base}")
    if(QTJAMBI_IS_DEBUG)
        if(WIN32)
            string(APPEND name "d")
        else()
            string(APPEND name "_debug")
        endif()
    endif()
    if(ANDROID)
        # android: TARGET = $${TARGET}_$${QT_ARCH}, unversioned (soname lib<name>_<abi>.so)
        set_target_properties(${target} PROPERTIES OUTPUT_NAME "${name}_${ANDROID_ABI}")
        return()
    endif()
    if(WIN32 AND NOT A_UNVERSIONED)
        string(APPEND name "${QTJAMBI_VERSION_MAJOR}")
        # gives /VERSION:<major>.<minor> like qmake
        set_target_properties(${target} PROPERTIES VERSION "${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}")
    endif()
    set_target_properties(${target} PROPERTIES OUTPUT_NAME "${name}")
    if(WIN32)
        # qmake (also MinGW): no "lib" prefix on the DLL, import library lib<name>.a
        set_target_properties(${target} PROPERTIES PREFIX "")
        if(NOT MSVC)
            set_target_properties(${target} PROPERTIES IMPORT_PREFIX "lib" IMPORT_SUFFIX ".a")
        endif()
    elseif(APPLE)
        if(A_UNVERSIONED)
            # plain lib<name>.dylib with the install name lib<name>.dylib (no @rpath/) like qmake
            set_target_properties(${target} PROPERTIES MACOSX_RPATH OFF INSTALL_NAME_DIR "" BUILD_WITH_INSTALL_NAME_DIR ON)
            return()
        endif()
        # compatibility version <major>.<minor>, current version <major>.<minor>.<patch> like qmake
        set_target_properties(${target} PROPERTIES
            MACHO_COMPATIBILITY_VERSION "${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}"
            MACHO_CURRENT_VERSION "${QTJAMBI_VERSION}")
        if(QTJAMBI_FRAMEWORKS)
            # CONFIG += lib_bundle, QMAKE_TARGET_BUNDLE_PREFIX = io.qtjambi:
            # <name>.framework/Versions/<major>/<name>, install name @rpath/<name>.framework/Versions/<major>/<name>
            set_target_properties(${target} PROPERTIES
                FRAMEWORK TRUE
                FRAMEWORK_VERSION "${QTJAMBI_VERSION_MAJOR}"
                MACOSX_FRAMEWORK_IDENTIFIER "io.qtjambi.${name}"
                MACOSX_FRAMEWORK_SHORT_VERSION_STRING "${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}"
                MACOSX_FRAMEWORK_BUNDLE_VERSION "${QTJAMBI_VERSION}")
        elseif(NOT QTJAMBI_EXTENSION_SHLIB STREQUAL "" AND NOT QTJAMBI_EXTENSION_SHLIB STREQUAL "dylib")
            set_target_properties(${target} PROPERTIES SUFFIX ".${QTJAMBI_EXTENSION_SHLIB}")
        endif()
    elseif(NOT A_UNVERSIONED)
        # lib<name>.so.<major>.<minor>.<patch> with links .so.<major> and .so like qmake ...
        set_target_properties(${target} PROPERTIES
            VERSION "${QTJAMBI_VERSION}"
            SOVERSION "${QTJAMBI_VERSION_MAJOR}")
        # ... plus lib<name>.so.<major>.<minor>, which CMake does not create
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E create_symlink "$<TARGET_FILE_NAME:${target}>"
                    "$<TARGET_LINKER_FILE_NAME:${target}>.${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}"
            WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>"
            VERBATIM)
    endif()
endfunction()

# Windows version resource, equivalent to the <target>_resource.rc qmake writes for VERSION'ed DLLs
function(qtjambi_add_version_resource target base)
    if(NOT WIN32)
        return()
    endif()
    get_target_property(outname ${target} OUTPUT_NAME)
    set(QTJAMBI_RC_ORIGINAL_FILENAME "${outname}.dll")
    set(QTJAMBI_RC_PRODUCT_NAME "${base}")
    string(REPLACE "." "," QTJAMBI_RC_VERSION_COMMA "${QTJAMBI_VERSION}.0")
    set(QTJAMBI_RC_VERSION "${QTJAMBI_VERSION}.0")
    configure_file("${QTJAMBI_SOURCES_BASE}/cmake/version.rc.in"
                   "${CMAKE_CURRENT_BINARY_DIR}/${base}_resource.rc" @ONLY)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/${base}_resource.rc")
endfunction()

# ---------------------------------------------------------------------------
# Generator output: generated.cmake (QTJAMBI_GENERATED_SOURCES/_HEADERS) written by the generator.
# Fallback for output of older generators: parse generated.pri
# ("SOURCES += \" / "HEADERS += \" followed by "$$PWD/<file> \" lines).
# Both files are configure dependencies: a regenerated file list reconfigures automatically.
# ---------------------------------------------------------------------------
# Stops with a clear message when the generator output is missing (e.g. 'ant compile' on a fresh working copy).
# module: a project the generator always writes (QtJambi, autotests)
function(qtjambi_require_generator_output module)
    if(NOT QTJAMBI_GENERATED_SOURCES_BASE STREQUAL "" AND NOT EXISTS "${QTJAMBI_GENERATED_SOURCES_BASE}/${module}")
        message(FATAL_ERROR "Generator output not found: ${QTJAMBI_GENERATED_SOURCES_BASE}\n"
            "Run the generator first, e.g. 'ant generate.all' or 'ant all' instead of 'ant compile'.")
    endif()
endfunction()

function(qtjambi_read_generated_sources module out_sources)
    set(result "")
    if(NOT QTJAMBI_GENERATED_SOURCES_BASE STREQUAL "")
        set(dir "${QTJAMBI_GENERATED_SOURCES_BASE}/${module}")
        set(pri "${dir}/generated.pri")
        if(EXISTS "${dir}/generated.cmake")
            set(QTJAMBI_GENERATED_SOURCES "")
            include("${dir}/generated.cmake")   # include() makes it a configure dependency
            set(result ${QTJAMBI_GENERATED_SOURCES})
        elseif(EXISTS "${pri}")
            # regenerated generator output -> reconfigure automatically
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${pri}")
            # Lines end with "\" which would escape CMake's list separator: drop them first.
            file(READ "${pri}" content)
            string(REPLACE "\\" "" content "${content}")
            string(REPLACE "\r" "" content "${content}")
            string(REPLACE "\n" ";" lines "${content}")
            set(section "")
            foreach(line IN LISTS lines)
                if(line MATCHES "^[ \t]*SOURCES[ \t]*\\+=")
                    set(section SOURCES)
                elseif(line MATCHES "^[ \t]*HEADERS[ \t]*\\+=")
                    set(section HEADERS)
                elseif(line MATCHES "^[ \t]*\\$\\$PWD/([^ \t]+)")
                    if(section STREQUAL "SOURCES")
                        list(APPEND result "${dir}/${CMAKE_MATCH_1}")
                    endif()
                elseif(NOT line MATCHES "^[ \t]*$")
                    message(FATAL_ERROR "Unexpected line in ${pri}: ${line}")
                endif()
            endforeach()
        endif()
    endif()
    set(${out_sources} "${result}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# Settings shared by QtJambi and all QtJambi modules (configure.pri)
# ---------------------------------------------------------------------------
# DLLDESTDIR = <builddir>/bin
function(qtjambi_copy_dll_to_bin target)
    if(WIN32)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${QTJAMBI_BIN_DIR}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${target}> "${QTJAMBI_BIN_DIR}"
            VERBATIM)
    endif()
endfunction()

function(qtjambi_apply_common target project)
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_compile_definitions(${target} PRIVATE
        QT_DISABLE_DEPRECATED_UP_TO=0x050000
        QTJAMBI_PATCH_VERSION=${QTJAMBI_PATCH_VERSION})
    if(QTJAMBI_DEBUG_TOOLS)
        target_compile_definitions(${target} PRIVATE QTJAMBI_DEBUG_TOOLS)
    endif()
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${QTJAMBI_SOURCES_BASE}")
    # Android: jni.h of the NDK sysroot (like configure.pri: !android:INCLUDEPATH += $$JAVA_HOME_TARGET/include);
    # the JDK's jni.h would need its platform jni_md.h, which a JDK has not for Android
    if(NOT ANDROID)
        target_include_directories(${target} PRIVATE "${JAVA_HOME_TARGET}/include")
    endif()
    if(WIN32)
        target_include_directories(${target} PRIVATE "${JAVA_HOME_TARGET}/include/win32")
    elseif(APPLE)
        target_include_directories(${target} PRIVATE "${JAVA_HOME_TARGET}/include/darwin")
        # some modules include non-framework Qt headers ($$[QT_INSTALL_HEADERS], $(QTDIR)/include)
        if(EXISTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}")
            target_include_directories(${target} PRIVATE "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}")
        endif()
        target_compile_definitions(${target} PRIVATE _XOPEN_SOURCE)   # ant: DEFINES+=_XOPEN_SOURCE
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        target_include_directories(${target} PRIVATE "${JAVA_HOME_TARGET}/include/linux")
    elseif(CMAKE_SYSTEM_NAME MATCHES "BSD")
        string(TOLOWER "${CMAKE_SYSTEM_NAME}" sysname)
        target_include_directories(${target} PRIVATE "${JAVA_HOME_TARGET}/include/${sysname}")
    endif()
    if(NOT QTJAMBI_VULKAN_INCLUDE STREQUAL "")
        target_include_directories(${target} PRIVATE "${QTJAMBI_VULKAN_INCLUDE}")
    endif()
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT QTJAMBI_GENERATED_SOURCES_BASE STREQUAL "")
        target_include_directories(${target} PRIVATE
            "${QTJAMBI_GENERATED_SOURCES_BASE}"
            "${QTJAMBI_GENERATED_SOURCES_BASE}/${project}")
    endif()

    if(MSVC)
        target_compile_options(${target} PRIVATE ${QTJAMBI_MSVC_COMMON_FLAGS} /bigobj)
    elseif(APPLE)
        # configure.pri (macx | ios)
        target_compile_options(${target} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX,OBJCXX>:-fpermissive -Wc++14-extensions>)
        set(prefixmap
            "-fdebug-prefix-map=${QTJAMBI_SOURCES_BASE}/="
            "-fdebug-prefix-map=${QTJAMBI_PLATFORM_BUILDDIR}/${project}=../../../../../sources/"
            "-fdebug-prefix-map=../../../qtjambi/cpp/=")
        if(QTJAMBI_IS_DEBUG OR QTJAMBI_FORCE_DEBUG_INFO)
            target_compile_options(${target} PRIVATE ${prefixmap})
        endif()
    elseif(QTJAMBI_GNU_LIKE)
        target_compile_options(${target} PRIVATE
            -fexceptions -frtti -funwind-tables
            -Wno-unused-function)
        if(NOT WIN32)
            target_link_options(${target} PRIVATE -Wl,--no-undefined)
            set(prefixmap
                "-fdebug-prefix-map=${QTJAMBI_SOURCES_BASE}/="
                "-fdebug-prefix-map=${QTJAMBI_PLATFORM_BUILDDIR}/${project}=../sources/"
                "-fdebug-prefix-map=../../../qtjambi/cpp/=")
            if(ANDROID)
                qtjambi_android_prefix_map(${target})
            elseif(QTJAMBI_IS_DEBUG OR QTJAMBI_FORCE_DEBUG_INFO)
                target_compile_options(${target} PRIVATE ${prefixmap})
            endif()
            if(ANDROID)
                # configure.pri (android)
                target_link_options(${target} PRIVATE
                    -Wl,--export-dynamic -Wl,--exclude-libs,libgcc_real.a -Wl,--exclude-libs,libunwind.a
                    -Wl,--exclude-libs,libgcc.a -lunwind)
            endif()
        else()
            target_compile_options(${target} PRIVATE -Wa,-mbig-obj -fno-asynchronous-unwind-tables)
            target_link_options(${target} PRIVATE -Wl,--no-undefined)
        endif()
    endif()

    qtjambi_set_runpath(${target} "$ORIGIN/.")
    if(QTJAMBI_FRAMEWORKS)
        qtjambi_set_macos_rpath(${target} "@loader_path/../../../")   # <lib>/<name>.framework/Versions/<major>/
    else()
        qtjambi_set_macos_rpath(${target} "@loader_path/.")
    endif()

    # Generated code never contains Q_OBJECT; the few hand-written moc cases are handled explicitly.
    set_target_properties(${target} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    qtjambi_apply_force_debug_info(${target})
    get_target_property(type ${target} TYPE)
    if(type STREQUAL "SHARED_LIBRARY")
        qtjambi_copy_dll_to_bin(${target})
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Qt plugins of QtJambi (QtJambiPlugin.pro, jarimport.pro): unversioned name,
# version resource, links QtCore only, no JNI.
# ---------------------------------------------------------------------------
function(qtjambi_add_plugin name)
    cmake_parse_arguments(P "" "" "SOURCES;RPATH_LEVELS" ${ARGN})
    add_library(${name} SHARED ${P_SOURCES})
    qtjambi_set_output_name(${name} ${name} UNVERSIONED)
    if(WIN32)
        set_target_properties(${name} PROPERTIES VERSION "${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}")
    endif()
    qtjambi_add_version_resource(${name} ${name})
    target_compile_features(${name} PRIVATE cxx_std_17)
    target_compile_definitions(${name} PRIVATE QT_NO_VERSION_TAGGING QT_PLUGIN)
    target_link_libraries(${name} PRIVATE Qt6::Core)
    if(MSVC)
        target_compile_options(${name} PRIVATE ${QTJAMBI_MSVC_COMMON_FLAGS})
    elseif(APPLE)
        target_compile_options(${name} PRIVATE -fpermissive -Wc++14-extensions)
        target_compile_definitions(${name} PRIVATE _XOPEN_SOURCE)
        list(LENGTH CMAKE_OSX_ARCHITECTURES arch_count)
        if(arch_count GREATER 1)
            target_compile_definitions(${name} PRIVATE QTJAMBI_APPLE_MULTI_ARCHS)
        endif()
    elseif(QTJAMBI_GNU_LIKE)
        target_compile_options(${name} PRIVATE -Wno-unused-function)
        target_link_options(${name} PRIVATE -Wl,--no-undefined)
        if(ANDROID)
            qtjambi_android_prefix_map(${name})
            if(QTJAMBI_IS_DEBUG)
                target_compile_options(${name} PRIVATE -g)
            elseif(QTJAMBI_FORCE_DEBUG_INFO)
                qtjambi_debug_info_option(debug_info_option)
                target_compile_options(${name} PRIVATE ${debug_info_option})
            endif()
        elseif(QTJAMBI_IS_DEBUG)
            target_compile_options(${name} PRIVATE -g "-fdebug-prefix-map=${QTJAMBI_SOURCES_BASE}=../sources")
        elseif(QTJAMBI_FORCE_DEBUG_INFO)
            qtjambi_debug_info_option(debug_info_option)
            target_compile_options(${name} PRIVATE ${debug_info_option} "-fdebug-prefix-map=${QTJAMBI_SOURCES_BASE}=../sources")
        endif()
    endif()
    # $ORIGIN/../lib, $ORIGIN/../../lib, ... (macOS: @loader_path/...)
    set(rpath "")
    set(macos_rpath "")
    set(up "")
    foreach(i RANGE 1 ${P_RPATH_LEVELS})
        string(APPEND up "../")
        list(APPEND rpath "$ORIGIN/${up}lib")
        list(APPEND macos_rpath "@loader_path/${up}lib")
    endforeach()
    qtjambi_set_runpath(${name} ${rpath})
    qtjambi_set_macos_rpath(${name} ${macos_rpath})
    qtjambi_apply_force_debug_info(${name})
    qtjambi_copy_dll_to_bin(${name})
endfunction()

# Precompiled header like PRECOMPILED_HEADER = pch_p.h; like qmake also for the Objective-C++ sources
# (e.g. QtJambiGui/utils.mm relies on it)
function(qtjambi_precompiled_header target header)
    target_precompile_headers(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${header}")
endfunction()

# OBJECTIVE_SOURCES (macOS only)
function(qtjambi_objective_sources target)
    if(APPLE)
        target_sources(${target} PRIVATE ${ARGN})
    endif()
endfunction()

# INSTALL_HEADERS: into <builddir>/include/<dir>, on macOS with frameworks into <name>.framework/Headers/<dir>
function(qtjambi_install_headers target dir)
    if(NOT ARGN)
        return()
    endif()
    if(QTJAMBI_FRAMEWORKS)
        target_sources(${target} PRIVATE ${ARGN})
        set_source_files_properties(${ARGN} PROPERTIES MACOSX_PACKAGE_LOCATION "Headers/${dir}" HEADER_FILE_ONLY ON)
    else()
        install(FILES ${ARGN} DESTINATION "${QTJAMBI_INCLUDE_DIR}/${dir}")
    endif()
endfunction()

# ---------------------------------------------------------------------------
# Qt modules in qmake syntax (QT = core gui gui-private ...) -> Qt6:: targets.
# The CMake component name is taken from mkspecs/modules/qt_lib_<module>[_private].pri
# (QT.<module>.name = QtFoo -> Qt6::Foo / Qt6::FooPrivate).
# ---------------------------------------------------------------------------
function(qtjambi_qt_targets out)
    set(result "")
    foreach(m IN LISTS ARGN)
        if(m MATCHES "^(.+)-private$")
            set(key "${CMAKE_MATCH_1}_private")
            set(suffix "Private")
        else()
            set(key "${m}")
            set(suffix "")
        endif()
        set(pri "${QT6_INSTALL_PREFIX}/mkspecs/modules/qt_lib_${key}.pri")
        if(NOT EXISTS "${pri}")
            message(FATAL_ERROR "Qt module '${m}' not found (${pri})")
        endif()
        file(STRINGS "${pri}" line REGEX "^QT\\.${key}\\.name[ \t]*=")
        string(REGEX REPLACE "^[^=]*=[ \t]*Qt" "" base "${line}")
        string(STRIP "${base}" base)
        set(component "${base}${suffix}")
        if(suffix)
            # Qt 6.8 and older define Qt6::<Module>Private with the public package (Qt6CorePrivateConfig.cmake
            # does not exist), only private-only modules have a package of their own; since Qt 6.9 every
            # private module is a package of its own
            find_package(Qt6 QUIET COMPONENTS ${base})
            if(NOT TARGET Qt6::${component})
                find_package(Qt6 REQUIRED COMPONENTS ${component})
            endif()
        else()
            find_package(Qt6 REQUIRED COMPONENTS ${component})
        endif()
        list(APPEND result "Qt6::${component}")
    endforeach()
    set(${out} "${result}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# qtjambi_add_module(<name>
#     [QT <qmake module names...>]      e.g. core gui gui-private (as in the .pro file)
#     [DEPENDS <QtJambi modules...>]    LIBS += $$libraryName(...) beyond QtJambi and QtJambiCore
#     [SOURCES <files...>] [HEADERS <files...>]
#     [DEFINES <defs...>]
#     [PCH <header>]
#     [QT_INCLUDES <dirs...>]           relative to the Qt include dir, e.g. QtGui/qpa
#     [MINGW_DEBUG_FLAGS <flags...>]    win32-g++ CONFIG(debug): QMAKE_CXXFLAGS += ...
#     [INSTALL_HEADERS <files...>])     relative to the module source dir
# ---------------------------------------------------------------------------
function(qtjambi_add_module name)
    cmake_parse_arguments(M "" "PCH" "QT;DEPENDS;SOURCES;HEADERS;DEFINES;QT_INCLUDES;MINGW_DEBUG_FLAGS;INSTALL_HEADERS" ${ARGN})

    qtjambi_read_generated_sources(${name} generated_sources)
    if(NOT M_SOURCES AND NOT generated_sources)
        message(FATAL_ERROR "${name}: no sources, generator output missing in "
            "${QTJAMBI_GENERATED_SOURCES_BASE}/${name} (generated.cmake / generated.pri). "
            "Run the generator first, e.g. 'ant generate.all'.")
    endif()
    add_library(${name} SHARED ${M_SOURCES} ${M_HEADERS} ${generated_sources})

    qtjambi_set_output_name(${name} ${name})
    qtjambi_add_version_resource(${name} ${name})
    qtjambi_apply_common(${name} ${name})
    if(QTJAMBI_GNU_LIKE AND NOT QTJAMBI_IS_DEBUG AND NOT WIN32)
        target_compile_options(${name} PRIVATE -O3)   # CONFIG += optimize_full
    endif()
    if(MINGW AND QTJAMBI_IS_DEBUG AND M_MINGW_DEBUG_FLAGS)
        target_compile_options(${name} PRIVATE ${M_MINGW_DEBUG_FLAGS})
    endif()
    foreach(dir IN LISTS M_QT_INCLUDES)
        target_include_directories(${name} PRIVATE "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_HEADERS}/${dir}")
    endforeach()

    if(M_QT)
        qtjambi_qt_targets(qtlibs ${M_QT})
        target_link_libraries(${name} PRIVATE ${qtlibs})
    endif()
    target_link_libraries(${name} PRIVATE QtJambi)
    if(NOT name STREQUAL "QtJambiCore")
        # QtJambiCore exports the casts that QtJambi itself does not use
        target_link_libraries(${name} PRIVATE QtJambiCore)
    endif()
    if(M_DEPENDS)
        target_link_libraries(${name} PRIVATE ${M_DEPENDS})
    endif()
    if(M_DEFINES)
        target_compile_definitions(${name} PRIVATE ${M_DEFINES})
    endif()
    if(M_PCH)
        qtjambi_precompiled_header(${name} ${M_PCH})
    endif()

    # INSTALL_HEADERS: generated <name>, <name>Depends, <name>Version, version.h and the module's hashes.h
    set(headers "")
    if(NOT QTJAMBI_GENERATED_SOURCES_BASE STREQUAL "")
        foreach(f ${name} ${name}Depends ${name}Version version.h)
            if(EXISTS "${QTJAMBI_GENERATED_SOURCES_BASE}/${name}/${f}")
                list(APPEND headers "${QTJAMBI_GENERATED_SOURCES_BASE}/${name}/${f}")
            endif()
        endforeach()
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/hashes.h")
        list(APPEND headers "${CMAKE_CURRENT_SOURCE_DIR}/hashes.h")
    endif()
    foreach(f IN LISTS M_INSTALL_HEADERS)
        list(APPEND headers "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
    endforeach()
    qtjambi_install_headers(${name} ${name} ${headers})
endfunction()

# ---------------------------------------------------------------------------
# qtjambi_moc_options(<var>): options for moc runs by qt6_wrap_cpp. With Qt frameworks (macOS) moc needs the
# framework search path (-F) to resolve <QtCore/...>: the compiler gets -iframework from CMake, moc does not, and
# without the Qt headers QT_VERSION is unknown to moc (QT_VERSION_CHECK conditions of the headers go wrong).
# ---------------------------------------------------------------------------
function(qtjambi_moc_options var)
    set(options "")
    if(APPLE AND DEFINED Qt6_DIR)
        get_filename_component(qt_lib_dir "${Qt6_DIR}/../.." ABSOLUTE)
        if(EXISTS "${qt_lib_dir}/QtCore.framework")
            list(APPEND options "-F${qt_lib_dir}")
        endif()
    endif()
    set(${var} ${options} PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# qtjambi_import_library(<name> <lib dir>): an already built QtJambi library (e.g. QtJambiCore from the main
# build) as IMPORTED target <name>, with the file names qtjambi_set_output_name gives (autotests build).
# ---------------------------------------------------------------------------
function(qtjambi_import_library name dir)
    set(base "${name}")
    if(QTJAMBI_IS_DEBUG)
        if(WIN32)
            string(APPEND base "d")
        else()
            string(APPEND base "_debug")
        endif()
    endif()
    add_library(${name} SHARED IMPORTED GLOBAL)
    if(ANDROID)
        set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${dir}/lib${base}_${ANDROID_ABI}.so")
    elseif(WIN32)
        string(APPEND base "${QTJAMBI_VERSION_MAJOR}")
        if(MSVC)
            set(implib "${dir}/${base}.lib")
        else()
            set(implib "${dir}/lib${base}.a")
        endif()
        set_target_properties(${name} PROPERTIES IMPORTED_IMPLIB "${implib}" IMPORTED_LOCATION "${dir}/${base}.dll")
    elseif(APPLE)
        if(QTJAMBI_FRAMEWORKS)
            set_target_properties(${name} PROPERTIES FRAMEWORK TRUE
                IMPORTED_LOCATION "${dir}/${base}.framework/Versions/${QTJAMBI_VERSION_MAJOR}/${base}")
        elseif(NOT QTJAMBI_EXTENSION_SHLIB STREQUAL "")
            set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${dir}/lib${base}.${QTJAMBI_EXTENSION_SHLIB}")
        else()
            set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${dir}/lib${base}.dylib")
        endif()
    else()
        set_target_properties(${name} PROPERTIES
            IMPORTED_LOCATION "${dir}/lib${base}.so.${QTJAMBI_VERSION}"
            IMPORTED_SONAME "lib${base}.so.${QTJAMBI_VERSION_MAJOR}")
    endif()
    # No check for the files: ant configures the autotests (compile.native.qmake) before the main build
    # builds the libraries (library.native.make-impl); a missing library shows when linking autotests.
endfunction()

# Adds a project that QtJambi.pro builds under extra conditions (once).
function(qtjambi_add_extra_project name)
    if(NOT TARGET ${name})
        add_subdirectory(${name})
        set_property(GLOBAL APPEND PROPERTY QTJAMBI_CMAKE_MODULES ${name})
    endif()
endfunction()

# Adds the module subdirectory when ant selected it and a CMakeLists.txt exists.
function(qtjambi_add_selected_module name)
    if(name IN_LIST QTJAMBI_MODULES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${name}/CMakeLists.txt")
        add_subdirectory(${name})
        set_property(GLOBAL APPEND PROPERTY QTJAMBI_CMAKE_MODULES ${name})
    endif()
endfunction()
