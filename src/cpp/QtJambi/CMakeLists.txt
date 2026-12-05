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

# Counterpart of QtJambi.pro

set(QTJAMBI_SOURCES
    applicationdata.cpp cast.cpp containeraccess.cpp containeraccess_hash.cpp
    containeraccess_iterator.cpp containeraccess_list.cpp containeraccess_map.cpp
    containeraccess_multihash.cpp containeraccess_multimap.cpp containeraccess_optional.cpp
    containeraccess_pair.cpp containeraccess_set.cpp containeraccess_span.cpp containers.cpp
    convert.cpp coreapi.cpp debug.cpp enums.cpp events.cpp exception.cpp fileengine.cpp
    functionalbase.cpp functionpointer.cpp functionpointerinvocation.cpp future.cpp java.cpp
    javaarrays.cpp javabuffers.cpp javainvalidate.cpp javastrings.cpp jni_deployer.cpp jni_enum.cpp
    jni_metaobjecttools.cpp jni_metatype.cpp jni_native.cpp jni_nativepointer.cpp jni_reflection.cpp
    jni_signals.cpp jni_test.cpp jni_utilities.cpp jnienvironment.cpp jobjectwrapper.cpp
    messagehandler.cpp metainfo.cpp modelapi.cpp nativecall.cpp objectdata.cpp paint.cpp plugin.cpp
    qmlapi.cpp qtjambiapi.cpp qtjambilink.cpp qtjambimetaobject.cpp qtjambishell.cpp registry.cpp
    scope.cpp setup.cpp supertypeinfo.cpp thread.cpp thunkpool.cpp typeentry.cpp typemanager.cpp
    utils.cpp)

set(QTJAMBI_HEADERS
    androidapi.h cast_p.h containeraccess.h containeraccess_associative.h
    containeraccess_export_bytearraylist.h containeraccess_export_hash.h
    containeraccess_export_list.h containeraccess_export_map.h containeraccess_export_multihash.h
    containeraccess_export_multimap.h containeraccess_export_objectlist.h
    containeraccess_export_pair.h containeraccess_export_set.h containeraccess_export_stringlist.h
    containeraccess_export_variantlist.h containeraccess_iterator.h containeraccess_p.h
    containeraccess_sequential.h containerapi.h containerutils.h coreapi.h debugapi.h events.h
    exception.h functionalbase.h functionpointer.h futureapi.h global.h guiapi.h hashcombine.h
    java_p.h javaapi.h javaarrays.h javabuffers.h javainvalidate.h javastrings.h javautils.h
    jnienvironment.h jobjectwrapper.h metainfo.h modelapi.h nativecall_p.h objectdata.h paint.h
    qmlapi.h qtjambi_cast.h qtjambi_cast_arithmetic.h qtjambi_cast_array.h qtjambi_cast_buffer.h
    qtjambi_cast_container.h qtjambi_cast_enum.h qtjambi_cast_future.h qtjambi_cast_iterator.h
    qtjambi_cast_model.h qtjambi_cast_object.h qtjambi_cast_smartpointer.h qtjambi_cast_template1.h
    qtjambi_cast_template2.h qtjambi_cast_template3.h qtjambi_cast_template4.h
    qtjambi_cast_template5.h qtjambi_cast_time.h qtjambi_cast_util.h qtjambiapi.h qtjambiapi_array.h
    qtjambiapi_boxed.h qtjambiapi_construct.h qtjambiapi_container.h qtjambiapi_convert.h
    qtjambiapi_iterator.h qtjambiapi_model.h qtjambiapi_name.h qtjambiapi_nativeid.h
    qtjambiapi_optional.h qtjambiapi_ownership.h qtjambiapi_smartpointer.h qtjambiapi_string.h
    qtjambiapi_thread.h qtjambiapi_time.h qtjambiapi_variant.h qtjambilink_p.h qtjambimetaobject_p.h
    qtjambishell.h qtjambishell_p.h registryapi.h registryutil_p.h scope.h supertypeinfo_p.h
    testapi.h threadapi.h threadutils_p.h thunkpool_dfp_p.h thunkpool_p.h typeentry_p.h
    typemanager_p.h typetests.h utils.h utils_p.h)

qtjambi_read_generated_sources(QtJambi generated_sources)
add_library(QtJambi SHARED ${QTJAMBI_SOURCES} ${QTJAMBI_HEADERS} ${generated_sources})
qtjambi_set_output_name(QtJambi QtJambi)
qtjambi_add_version_resource(QtJambi QtJambi)
qtjambi_apply_common(QtJambi QtJambi)
qtjambi_precompiled_header(QtJambi pch_p.h)
# thunkpool.cpp includes windows.h with its own NOMINMAX/_WIN32_WINNT settings
set_source_files_properties(thunkpool.cpp PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

qtjambi_qt_targets(qtlibs core core-private)
target_link_libraries(QtJambi PRIVATE ${qtlibs})
target_compile_definitions(QtJambi PRIVATE QTJAMBI_BUILD_LIB=)

if(QTJAMBI_GNU_LIKE)
    target_compile_options(QtJambi PRIVATE -ftemplate-depth=20000 -Wall -fexceptions -fnon-call-exceptions)
    if(WIN32 AND QTJAMBI_IS_DEBUG)
        target_compile_options(QtJambi PRIVATE -O3)
    endif()
endif()
if(ANDROID)
    target_link_libraries(QtJambi PRIVATE android)   # android:LIBS += -landroid
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux|BSD")
    target_link_libraries(QtJambi PRIVATE ${CMAKE_DL_LIBS})
endif()

# RESOURCES = <builddir>/QtJambi/functionpointers-<conf>.qrc (written by ant: create-function-pointer-qrc).
# The qrc refers to ../lib/<function pointer library>, so the libraries must be built first.
set(fp_qrc "${QTJAMBI_PLATFORM_BUILDDIR}/QtJambi/functionpointers-${QTJAMBICONF}.qrc")
if(NOT EXISTS "${fp_qrc}")
    message(FATAL_ERROR "Missing ${fp_qrc} (created by ant target library.native.qmake-impl/cmake-impl)")
endif()
set(fp_cpp "${CMAKE_CURRENT_BINARY_DIR}/qrc_functionpointers-${QTJAMBICONF}.cpp")
add_custom_command(OUTPUT "${fp_cpp}"
    COMMAND Qt6::rcc -no-compress -name functionpointers-${QTJAMBICONF} --no-zstd "${fp_qrc}" -o "${fp_cpp}"
    DEPENDS "${fp_qrc}" ${QTJAMBI_FUNCTIONPOINTER_TARGETS}
    COMMENT "RCC functionpointers-${QTJAMBICONF}.qrc"
    VERBATIM)
target_sources(QtJambi PRIVATE "${fp_cpp}")
set_source_files_properties("${fp_cpp}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)

# INSTALL_HEADERS: all extension-less files of this directory plus the public (non *_p.h) headers
file(GLOB candidates RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*")
set(install_headers "")
foreach(f IN LISTS candidates)
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
        continue()
    endif()
    if(NOT f MATCHES "\\.")
        list(APPEND install_headers "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
    elseif(f IN_LIST QTJAMBI_HEADERS AND NOT f MATCHES "_p\\.h$")
        list(APPEND install_headers "${CMAKE_CURRENT_SOURCE_DIR}/${f}")
    endif()
endforeach()
qtjambi_install_headers(QtJambi QtJambi ${install_headers})
