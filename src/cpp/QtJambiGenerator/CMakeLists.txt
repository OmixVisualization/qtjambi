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

# Counterpart of QtJambiGenerator.pro (library) and QtJambiGeneratorExec.pro (executable)

qtjambi_qt_targets(generator_qt core xml network qml concurrent)
find_package(Qt6 REQUIRED COMPONENTS QmlTools)   # qmltyperegistrar

set(rxx parser)
add_library(QtJambiGenerator SHARED
    # parser/rxx.pri
    ${rxx}/ast.cpp ${rxx}/binder.cpp ${rxx}/class_compiler.cpp ${rxx}/codemodel.cpp
    ${rxx}/codemodel_finder.cpp ${rxx}/compiler_utils.cpp ${rxx}/control.cpp
    ${rxx}/declarator_compiler.cpp ${rxx}/default_visitor.cpp ${rxx}/dumptree.cpp ${rxx}/lexer.cpp
    ${rxx}/list.cpp ${rxx}/name_compiler.cpp ${rxx}/parser.cpp ${rxx}/smallobject.cpp
    ${rxx}/tokens.cpp ${rxx}/type_compiler.cpp ${rxx}/visitor.cpp
    # parser/rpp/rpp.pri
    ${rxx}/rpp/pp-engine-bits.cpp ${rxx}/rpp/pp-environment.cpp ${rxx}/rpp/pp-macro-expander.cpp
    ${rxx}/rpp/preprocessor.cpp
    # QtJambiGenerator.pro
    abstractgenerator.cpp asttoxml.cpp bufferedoutputstream.cpp cppgenerator.cpp
    cppheadergenerator.cpp cppimplgenerator.cpp docindex/docclass.cpp docindex/docelement.cpp
    docindex/docenum.cpp docindex/docfunction.cpp docindex/docindexreader.cpp docindex/docmodel.cpp
    docindex/docmodule.cpp docindex/docnamespace.cpp docindex/docpage.cpp docindex/docproperty.cpp
    docindex/doctypedef.cpp docindex/docvariable.cpp generator.cpp javagenerator.cpp
    javanativemethods.cpp metabuilder.cpp metainfogenerator.cpp metalang.cpp preprocesshandler.cpp
    prigenerator.cpp reporthandler.cpp typeparser.cpp typesystem/codesnip.cpp
    typesystem/modification.cpp typesystem/qml_abstractobject.cpp typesystem/qml_include.cpp
    typesystem/qml_injectcode.cpp typesystem/qml_injectstatictypeentry.cpp
    typesystem/qml_loadtypesystem.cpp typesystem/qml_modify.cpp typesystem/qml_suppressedwarning.cpp
    typesystem/qml_template.cpp typesystem/qml_types.cpp typesystem/qml_typesystem.cpp
    typesystem/qmltypesystemreader.cpp typesystem/typedatabase.cpp typesystem/typeentry.cpp
    typesystem/utils.cpp util.cpp
    # RESOURCES += generator.qrc (QMAKE_RESOURCE_FLAGS += -no-compress)
    generator.qrc)

qtjambi_set_output_name(QtJambiGenerator QtJambiGenerator)
qtjambi_add_version_resource(QtJambiGenerator QtJambiGenerator)
target_compile_features(QtJambiGenerator PRIVATE cxx_std_17)
target_compile_definitions(QtJambiGenerator PRIVATE
    QTJAMBI_PATCH_VERSION=${QTJAMBI_PATCH_VERSION}
    RXX_ALLOCATOR_INIT_0)
target_include_directories(QtJambiGenerator PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/typesystem"
    "${CMAKE_CURRENT_SOURCE_DIR}/parser"
    "${CMAKE_CURRENT_SOURCE_DIR}/parser/rpp"
    "${JAVA_HOME_TARGET}/include")
if(WIN32)
    target_include_directories(QtJambiGenerator PRIVATE "${JAVA_HOME_TARGET}/include/win32")
elseif(APPLE)
    target_include_directories(QtJambiGenerator PRIVATE "${JAVA_HOME_TARGET}/include/darwin")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_include_directories(QtJambiGenerator PRIVATE "${JAVA_HOME_TARGET}/include/linux")
endif()
target_link_libraries(QtJambiGenerator PRIVATE ${generator_qt})
if(MSVC)
    target_compile_options(QtJambiGenerator PRIVATE ${QTJAMBI_MSVC_COMMON_FLAGS})
elseif(APPLE)
    # macx: QMAKE_CXXFLAGS += -fpermissive; framework (lib_bundle) via qtjambi_set_output_name, no LC_RPATH
    target_compile_options(QtJambiGenerator PRIVATE -fpermissive)
    target_compile_definitions(QtJambiGenerator PRIVATE _XOPEN_SOURCE)
    if(QTJAMBI_IS_DEBUG OR QTJAMBI_FORCE_DEBUG_INFO)
        target_compile_options(QtJambiGenerator PRIVATE -g
            "-fdebug-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=../sources/QtJambiGenerator")
    endif()
elseif(QTJAMBI_GNU_LIKE)
    target_compile_options(QtJambiGenerator PRIVATE -Wno-unused-function)
    target_link_options(QtJambiGenerator PRIVATE -Wl,--no-undefined)
    if(QTJAMBI_IS_DEBUG OR QTJAMBI_FORCE_DEBUG_INFO)
        target_compile_options(QtJambiGenerator PRIVATE -g
            "-fdebug-prefix-map=${CMAKE_CURRENT_SOURCE_DIR}=../sources/QtJambiGenerator")
    endif()
endif()
qtjambi_apply_force_debug_info(QtJambiGenerator)
qtjambi_copy_dll_to_bin(QtJambiGenerator)
# loaded after the Qt libraries; keep the build machine's Qt path out of RUNPATH
qtjambi_set_runpath(QtJambiGenerator "$ORIGIN/.")

set_target_properties(QtJambiGenerator PROPERTIES
    AUTORCC ON
    AUTORCC_OPTIONS "-no-compress;--no-zstd")

# moc like qmake: one translation unit per header (AUTOMOC would compile all moc files in one
# unit, where the typesystem headers clash), with --output-json for the QML type registration.
set(generator_moc_headers
    generator.h
    typesystem/qml_abstractobject.h typesystem/qml_include.h typesystem/qml_injectcode.h
    typesystem/qml_injectstatictypeentry.h typesystem/qml_loadtypesystem.h typesystem/qml_modify.h
    typesystem/qml_suppressedwarning.h typesystem/qml_template.h typesystem/qml_types.h
    typesystem/qml_typesystem.h)
qtjambi_moc_options(generator_moc_options)
qt6_wrap_cpp(generator_mocs ${generator_moc_headers} TARGET QtJambiGenerator OPTIONS --output-json ${generator_moc_options})
target_sources(QtJambiGenerator PRIVATE ${generator_mocs})
set(generator_moc_jsons "")
foreach(moc IN LISTS generator_mocs)
    list(APPEND generator_moc_jsons "${moc}.json")   # written by moc next to its output
endforeach()

# CONFIG += qmltypes, QML_IMPORT_NAME = QtJambiGenerator, QML_IMPORT_MAJOR_VERSION = 1:
# moc --collect-json -> qmltyperegistrar -> registration source in the library
set(generator_metatypes "${CMAKE_CURRENT_BINARY_DIR}/qtjambigenerator_metatypes.json")
add_custom_command(
    OUTPUT "${generator_metatypes}"
    COMMAND Qt6::moc --collect-json -o "${generator_metatypes}" ${generator_moc_jsons}
    DEPENDS ${generator_mocs}
    COMMENT "Collecting meta types of QtJambiGenerator"
    VERBATIM)
set(generator_registrations "${CMAKE_CURRENT_BINARY_DIR}/qtjambigenerator_qmltyperegistrations.cpp")
# the type description lies in a QML module directory (qmldir + qmltypes) for the QML tooling (qmllint, qmlls,
# Qt Creator) reading the typesystem files (import QtJambiGenerator 1.0); QML_IMPORT_PATH names its parent
set(generator_qml_import_dir "${PROJECT_BINARY_DIR}/qml")
set(generator_qml_module_dir "${generator_qml_import_dir}/QtJambiGenerator")
set(generator_qmltypes "${generator_qml_module_dir}/qtjambigenerator.qmltypes")
# qmldir is copied together with the qmltypes when building: before the generator has been built, the module
# is missing as a whole (instead of a module without types, each of them an "unknown component")
set(generator_qmldir_template "${CMAKE_CURRENT_BINARY_DIR}/qtjambigenerator_qmldir")
# file(CONFIGURE) writes only when changed (no rebuild of the registrations after each configure)
file(CONFIGURE OUTPUT "${generator_qmldir_template}" CONTENT "module QtJambiGenerator\ntypeinfo qtjambigenerator.qmltypes\ndepends QtQml\n")
if(NOT EXISTS "${generator_qmltypes}")
    file(REMOVE "${generator_qml_module_dir}/qmldir")   # written at configure time by an earlier version
endif()
set(QML_IMPORT_PATH "${generator_qml_import_dir}" CACHE STRING "QML import path of the QML tooling (typesystem files of the generator)")
# Foreign types (QObject etc.) of QtCore and QtQml: without --foreign-types qmltyperegistrar only looks for
# qt6core_metatypes.json, but Linux and macOS kits name it qt6core_relwithdebinfo_metatypes.json
# ("QObject is used as base type but cannot be found", the qmltypes then lack the base types).
file(GLOB generator_foreign_types
    "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_ARCHDATA}/metatypes/qt6core_*metatypes.json"
    "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_ARCHDATA}/metatypes/qt6qml_*metatypes.json")
set(generator_foreign_types_option "")
if(generator_foreign_types)
    list(JOIN generator_foreign_types "," generator_foreign_types_joined)
    set(generator_foreign_types_option "--foreign-types=${generator_foreign_types_joined}")
endif()
add_custom_command(
    OUTPUT "${generator_registrations}" "${generator_qmltypes}" "${generator_qml_module_dir}/qmldir"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${generator_qml_module_dir}"
    COMMAND Qt6::qmltyperegistrar
        "--generate-qmltypes=${generator_qmltypes}"
        --import-name=QtJambiGenerator --major-version=1 --minor-version=0
        ${generator_foreign_types_option}
        -o "${generator_registrations}" "${generator_metatypes}"
    COMMAND "${CMAKE_COMMAND}" -E copy "${generator_qmldir_template}" "${generator_qml_module_dir}/qmldir"
    DEPENDS "${generator_metatypes}" Qt6::qmltyperegistrar "${generator_qmldir_template}"
    COMMENT "Generating QML type registrations of QtJambiGenerator"
    VERBATIM)
target_sources(QtJambiGenerator PRIVATE "${generator_registrations}")

# ---------------------------------------------------------------------------
# QtJambiGeneratorExec.pro: console executable bin/QtJambiGenerator(d), no Qt.
# QtJambi.pro builds it only when QTJAMBI_MODULE contains QtJambiGeneratorExec; the tools build always.
# ---------------------------------------------------------------------------
if(NOT QTJAMBI_GENERATOR_ONLY AND NOT "QtJambiGeneratorExec" IN_LIST QTJAMBI_MODULES)
    return()
endif()
set(exec_sources main.cpp)
if(WIN32)
    list(APPEND exec_sources icon.rc)   # RC_FILE = icon.rc
endif()
add_executable(QtJambiGeneratorExec ${exec_sources})
if(QTJAMBI_IS_DEBUG)
    if(WIN32)
        set(exec_name QtJambiGeneratord)
    else()
        set(exec_name QtJambiGenerator_debug)
    endif()
else()
    set(exec_name QtJambiGenerator)
endif()
set_target_properties(QtJambiGeneratorExec PROPERTIES
    OUTPUT_NAME ${exec_name}
    RUNTIME_OUTPUT_DIRECTORY "${QTJAMBI_BIN_DIR}")
target_compile_features(QtJambiGeneratorExec PRIVATE cxx_std_17)
target_include_directories(QtJambiGeneratorExec PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(QtJambiGeneratorExec PRIVATE QtJambiGenerator)
if(MSVC)
    target_compile_options(QtJambiGeneratorExec PRIVATE ${QTJAMBI_MSVC_COMMON_FLAGS})
    target_link_options(QtJambiGeneratorExec PRIVATE
        "/MANIFESTDEPENDENCY:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' publicKeyToken='6595b64144ccf1df' language='*' processorArchitecture='*'")
endif()
qtjambi_set_runpath(QtJambiGeneratorExec "$ORIGIN/../lib")
qtjambi_set_macos_rpath(QtJambiGeneratorExec "@executable_path/../lib" "@executable_path/../Frameworks")
qtjambi_apply_force_debug_info(QtJambiGeneratorExec)
