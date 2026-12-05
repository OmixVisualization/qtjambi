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

# Counterpart of functionpointers.pro / functionpointers.pri:
# tiny unversioned libraries that only need the Qt headers (QT -= core gui).

set(QTJAMBI_FUNCTIONPOINTERS
    GenericFunction Generic1Function Generic2Function Generic3Function
    Generic4Function Generic5Function Generic6Function
    DoubleToDoubleFunction FloatToFloatFunction
    VariantInterpolatorFunction
    PluginMetaDataFunction MetaTypeFunction QmlTypeCreatorFunction)
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.5)
    list(APPEND QTJAMBI_FUNCTIONPOINTERS
        PropertyBindingWrapperFunction BindingSetterFunction MakeBindingFunction)
endif()

get_target_property(qtcore_includes Qt6::Core INTERFACE_INCLUDE_DIRECTORIES)
foreach(fp IN LISTS QTJAMBI_FUNCTIONPOINTERS)
    add_library(${fp} SHARED ${fp}/impl.cpp)
    qtjambi_set_output_name(${fp} ${fp} UNVERSIONED)
    target_compile_features(${fp} PRIVATE cxx_std_17)
    target_compile_definitions(${fp} PRIVATE QT_NO_VERSION_TAGGING)
    # INCLUDEPATH += $$[QT_INSTALL_HEADERS] without linking QtCore
    target_include_directories(${fp} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/${fp}" ${qtcore_includes})
    if(MSVC)
        target_compile_options(${fp} PRIVATE ${QTJAMBI_MSVC_COMMON_FLAGS})
    elseif(APPLE)
        target_compile_options(${fp} PRIVATE -Wc++14-extensions)
        # qmake: compatibility/current version 1.0.0 (install name lib<name>.1.dylib, here lib<name>.dylib)
        set_target_properties(${fp} PROPERTIES MACHO_COMPATIBILITY_VERSION 1.0.0 MACHO_CURRENT_VERSION 1.0.0)
    elseif(QTJAMBI_GNU_LIKE)
        target_compile_options(${fp} PRIVATE -fexceptions -frtti -funwind-tables -Wno-unused-function)
        target_link_options(${fp} PRIVATE -Wl,--no-undefined)
    endif()
endforeach()

set(QTJAMBI_FUNCTIONPOINTER_TARGETS ${QTJAMBI_FUNCTIONPOINTERS} CACHE INTERNAL "")
