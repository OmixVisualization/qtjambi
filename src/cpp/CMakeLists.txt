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

# CMake build of the QtJambi native libraries (counterpart of QtJambi.pro).
# ant uses it by default where supported (see io.qt.tools.ant.CMakeTask); one build directory per configuration.

# Qt 6.12 requires CMake >= 3.25 for projects using Qt (QT_SUPPORTED_MIN_CMAKE_VERSION_FOR_USING_QT)
cmake_minimum_required(VERSION 3.25)

# macOS like qmake: universal binaries (QMAKE_APPLE_DEVICE_ARCHS = x86_64 arm64) and the deployment
# target of the Qt kit (QMAKE_MACOSX_DEPLOYMENT_TARGET in <Qt>/mkspecs/qconfig.pri); before project()
if(CMAKE_HOST_APPLE AND NOT CMAKE_CROSSCOMPILING)
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
    endif()
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
        foreach(prefix IN LISTS CMAKE_PREFIX_PATH)
            if(EXISTS "${prefix}/mkspecs/qconfig.pri")
                file(STRINGS "${prefix}/mkspecs/qconfig.pri" line REGEX "^QMAKE_MACOSX_DEPLOYMENT_TARGET[ \t]*=")
                string(REGEX REPLACE "^[^=]*=[ \t]*" "" target "${line}")
                string(STRIP "${target}" target)
                if(NOT target STREQUAL "")
                    set(CMAKE_OSX_DEPLOYMENT_TARGET "${target}" CACHE STRING "macOS deployment target (from the Qt kit)")
                endif()
                break()
            endif()
        endforeach()
    endif()
endif()

project(QtJambiNative LANGUAGES CXX)
if(WIN32)
    enable_language(RC)
endif()
if(APPLE)
    enable_language(OBJCXX)   # OBJECTIVE_SOURCES
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # FindWrapOpenGL of older Qt versions (e.g. 6.8) links "-framework AGL": find_library(WrapOpenGL_AGL) finds the
    # runtime framework /System/Library/Frameworks/AGL.framework of the host (or nothing, then it adds the flag anyway),
    # but the macOS 27 SDK has no AGL framework any more ("ld: framework 'AGL' not found"). So WrapOpenGL_AGL is
    # searched in the SDK only, with the OpenGL framework as fallback: Qt then adds OpenGL a second time instead.
    if(IS_ABSOLUTE "${CMAKE_OSX_SYSROOT}")
        set(_qtjambi_sdk "${CMAKE_OSX_SYSROOT}")
    else()
        execute_process(COMMAND xcrun --sdk macosx --show-sdk-path OUTPUT_VARIABLE _qtjambi_sdk OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    endif()
    if(_qtjambi_sdk)
        set(_qtjambi_sdk_frameworks "${_qtjambi_sdk}/System/Library/Frameworks")
        # a value outside the SDK (cached by an earlier configuration) is searched again
        if(WrapOpenGL_AGL)
            string(FIND "${WrapOpenGL_AGL}" "${_qtjambi_sdk_frameworks}/" _qtjambi_pos)
            if(NOT _qtjambi_pos EQUAL 0)
                unset(WrapOpenGL_AGL CACHE)
            endif()
        endif()
        find_library(WrapOpenGL_AGL NAMES AGL OpenGL PATHS "${_qtjambi_sdk_frameworks}" NO_DEFAULT_PATH)
    endif()
endif()

# like CONFIG += no_private_qt_headers_warning
set(QT_NO_PRIVATE_MODULE_WARNING ON)
# QtJambi links Qt modules only, never Qt plugin targets (shared build, no qt_import_plugins).
# Qt's automatic plugin package inclusion would otherwise pull in every installed (QML) plugin
# with its dependencies, e.g. Gui -> QVirtualKeyboardPlugin -> Qml -> protobufquickplugin
# -> Protobuf -> host ProtobufTools -> protoc, which warns in cross builds without protoc.
if(NOT DEFINED QT_SKIP_AUTO_PLUGIN_INCLUSION)
    set(QT_SKIP_AUTO_PLUGIN_INCLUSION ON)
endif()
if(NOT DEFINED QT_SKIP_AUTO_QML_PLUGIN_INCLUSION)
    set(QT_SKIP_AUTO_QML_PLUGIN_INCLUSION ON)
endif()
# Qt6PrintSupport (Linux, built with CUPS) looks for Cups as an optional dependency. Only
# Qt6::PrintSupportPrivate uses Cups::Cups (include directories); QtJambi links the public module
# only, so skip the search and its "Could NOT find Cups" message on hosts without libcups2-dev.
# Linux only: on macOS Cups is a required dependency of Qt6PrintSupport, which is not found without it.
if(NOT DEFINED CMAKE_DISABLE_FIND_PACKAGE_Cups AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(CMAKE_DISABLE_FIND_PACKAGE_Cups ON)
endif()
find_package(Qt6 REQUIRED COMPONENTS Core)

include(cmake/QtJambiBuild.cmake)

set(QTJAMBI_VERSION_MAJOR ${Qt6_VERSION_MAJOR})
set(QTJAMBI_VERSION_MINOR ${Qt6_VERSION_MINOR})
set(QTJAMBI_VERSION "${Qt6_VERSION_MAJOR}.${Qt6_VERSION_MINOR}.${QTJAMBI_PATCH_VERSION}")
message(STATUS "QtJambi ${QTJAMBI_VERSION} (${CMAKE_BUILD_TYPE}) -> ${QTJAMBI_PLATFORM_BUILDDIR}")

# ant target tools.generator.*: only the generator, built with the tools Qt
option(QTJAMBI_GENERATOR_ONLY "Build only QtJambiGenerator and its executable" OFF)
if(QTJAMBI_GENERATOR_ONLY)
    add_subdirectory(QtJambiGenerator)
    return()
endif()

# ant target compile.native (src/java/autotests/build.xml): only the test library autotests, linked against
# the libraries of the main build (QTJAMBI_LIB_PATH), generated sources from the test generator output
option(QTJAMBI_AUTOTESTS_ONLY "Build only the autotests library" OFF)
if(QTJAMBI_AUTOTESTS_ONLY)
    set(QTJAMBI_LIB_PATH "" CACHE PATH "lib directory of the main build")
    set(QTJAMBI_TEST_GENERATOR_OUTPUT_DIR "" CACHE PATH "Generator output of the tests (ant: test.generator.outputdir)")
    if(QTJAMBI_LIB_PATH STREQUAL "" OR QTJAMBI_TEST_GENERATOR_OUTPUT_DIR STREQUAL "")
        message(FATAL_ERROR "QTJAMBI_AUTOTESTS_ONLY needs QTJAMBI_LIB_PATH and QTJAMBI_TEST_GENERATOR_OUTPUT_DIR")
    endif()
    file(TO_CMAKE_PATH "${QTJAMBI_LIB_PATH}" QTJAMBI_LIB_PATH)
    file(TO_CMAKE_PATH "${QTJAMBI_TEST_GENERATOR_OUTPUT_DIR}/cpp" QTJAMBI_GENERATED_SOURCES_BASE)
    qtjambi_require_generator_output(autotests)
    foreach(lib QtJambi QtJambiCore QtJambiGui QtJambiWidgets)
        qtjambi_import_library(${lib} "${QTJAMBI_LIB_PATH}")
    endforeach()
    add_subdirectory(autotests)
    return()
endif()

qtjambi_require_generator_output(QtJambi)
add_subdirectory(functionpointers)
add_subdirectory(QtJambi)

if("QtJambiCore" IN_LIST QTJAMBI_MODULES)
    qtjambi_add_selected_module(QtJambiCore)
    # Order does not matter: dependencies come from target_link_libraries.
    foreach(mod IN LISTS QTJAMBI_MODULES)
        if(NOT mod STREQUAL "QtJambiCore" AND NOT mod MATCHES "-private$")
            qtjambi_add_selected_module(${mod})
        endif()
    endforeach()

    # Projects that QtJambi.pro adds under extra conditions
    if("QtJambiQml" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(jarimport)
    endif()
    if(WIN32 AND "QtJambiAxBase" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(QtJambiActiveX)
    endif()
    # io.qt.sql types depending on QtWidgets (NativeLibrary in QtSql.qml)
    if("QtJambiSql" IN_LIST QTJAMBI_MODULES AND "QtJambiWidgets" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(QtJambiSqlWidgets)
    endif()
    # io.qt.opcua GDS client and X509 types depending on the QtOpcUa feature gds (NativeLibrary in QtOpcUa.qml)
    if("QtJambiOpcUa" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(QtJambiOpcUaX509)
    endif()
    # io.qt.test types and QTest functions depending on QtGui or QtWidgets (NativeLibrary in QtTest.qml)
    if("QtJambiTest" IN_LIST QTJAMBI_MODULES AND "QtJambiGui" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(QtJambiTestGui)
    endif()
    if("QtJambiTest" IN_LIST QTJAMBI_MODULES AND "QtJambiWidgets" IN_LIST QTJAMBI_MODULES)
        qtjambi_add_extra_project(QtJambiTestWidgets)
    endif()
    if("QtJambiGui-private" IN_LIST QTJAMBI_MODULES AND Qt6_VERSION VERSION_GREATER_EQUAL 6.6)
        qtjambi_add_extra_project(QtJambiGuiRhi)
        qtjambi_add_extra_project(QtJambiGuiVulkan)
    endif()
    # QtJambiGuiQpa is only built for Qt >= 7
    if(NOT ANDROID AND NOT IOS)   # !android:!ios
        if("QtJambiDesigner-private" IN_LIST QTJAMBI_MODULES)
            qtjambi_add_extra_project(QtJambiUIC)
        endif()
        qtjambi_add_extra_project(QtJambiLauncher)
        qtjambi_add_extra_project(QtJambiGenerator)
    endif()
    qtjambi_add_extra_project(QtJambiPlugin)
endif()

# IDE projects (ant cmake-project): the autotests library in the same project, linked against the libraries of
# this build instead of a separate QTJAMBI_AUTOTESTS_ONLY build; generated sources from the test generator
# output, output folder <platform build dir>/../tests/lib as by the ant test build. Not used by the ant builds.
option(QTJAMBI_INCLUDE_AUTOTESTS "Also the autotests library (IDE projects)" OFF)
if(QTJAMBI_INCLUDE_AUTOTESTS)
    set(QTJAMBI_TEST_GENERATOR_OUTPUT_DIR "" CACHE PATH "Generator output of the tests (ant: test.generator.outputdir)")
    file(TO_CMAKE_PATH "${QTJAMBI_TEST_GENERATOR_OUTPUT_DIR}/cpp" autotests_generated_sources_base)
    if(QTJAMBI_TEST_GENERATOR_OUTPUT_DIR STREQUAL "" OR NOT EXISTS "${autotests_generated_sources_base}/autotests")
        message(WARNING "QTJAMBI_INCLUDE_AUTOTESTS: no test generator output in '${QTJAMBI_TEST_GENERATOR_OUTPUT_DIR}' (ant generate.all), autotests not included")
    elseif(NOT TARGET QtJambiGui OR NOT TARGET QtJambiWidgets)
        message(WARNING "QTJAMBI_INCLUDE_AUTOTESTS: the autotests need QtJambiGui and QtJambiWidgets, autotests not included")
    else()
        # the settings of the main build are restored after the subdirectory has taken its copy
        set(main_generated_sources_base "${QTJAMBI_GENERATED_SOURCES_BASE}")
        set(main_lib_dir "${QTJAMBI_LIB_DIR}")
        set(main_bin_dir "${QTJAMBI_BIN_DIR}")
        set(QTJAMBI_GENERATED_SOURCES_BASE "${autotests_generated_sources_base}")
        get_filename_component(autotests_builddir "${QTJAMBI_PLATFORM_BUILDDIR}/../tests" ABSOLUTE)
        set(QTJAMBI_LIB_DIR "${autotests_builddir}/lib")
        set(QTJAMBI_BIN_DIR "${autotests_builddir}/bin")
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
        add_subdirectory(autotests)
        set(QTJAMBI_GENERATED_SOURCES_BASE "${main_generated_sources_base}")
        set(QTJAMBI_LIB_DIR "${main_lib_dir}")
        set(QTJAMBI_BIN_DIR "${main_bin_dir}")
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
        set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
        set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${QTJAMBI_LIB_DIR}")
    endif()
endif()

get_property(ported GLOBAL PROPERTY QTJAMBI_CMAKE_MODULES)
set(missing "")
foreach(mod IN LISTS QTJAMBI_MODULES)
    if(NOT mod MATCHES "-private$" AND NOT mod IN_LIST ported
       AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${mod}/${mod}.pro")
        list(APPEND missing ${mod})
    endif()
endforeach()
if(missing)
    message(WARNING "Selected modules without CMakeLists.txt (not built): ${missing}")
endif()
