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

# Counterpart of autotests.pro: native library of the unit tests (built by the autotests ant targets with
# QTJAMBI_AUTOTESTS_ONLY against the libraries of the main build)

set(autotests_moc_headers
    bindableowner.h flagsandenumtest.h injectedcode.h interfaces.h internal.h memorymanagement.h
    multisignaltest.h propertyandmethodcalltest.h signalsandslots.h smartpointertest.h testdialog.h
    threadfactory.h)

qtjambi_add_module(autotests
    QT core gui concurrent widgets sql qml network xml quick
    DEPENDS QtJambiGui QtJambiWidgets
    MINGW_DEBUG_FLAGS -O2
    SOURCES
        bindableowner.cpp cast.cpp containercast.cpp containercast2.cpp containercast3.cpp
        containerconverter.cpp containerfactory.cpp containerreferences.cpp containers.cpp
        debugtools.cpp destruction.cpp exceptiontest.cpp flagsandenumtest.cpp global.cpp
        injectedcode.cpp interfaces.cpp mapfactory.cpp memorymanagement.cpp multisignaltest.cpp
        performancetests.cpp polymorphictype.cpp propertyandmethodcalltest.cpp settingstest.cpp
        smartpointertest.cpp testdialog.cpp threadfactory.cpp variants.cpp
        resources.qrc
    HEADERS
        abstractclass.h bindableowner.h containerconverter.h containerfactory.h containerreferences.h
        containers.h destruction.h enums.h exceptiontest.h flagsandenumtest.h general.h global.h
        injectedcode.h interfaces.h internal.h mapfactory.h memorymanagement.h messagehandler.h
        metaobjectqtmetacast.h multisignaltest.h namespace.h nativepointertester.h paintengine.h
        performancetests.h propertyandmethodcalltest.h settingstest.h signalsandslots.h
        smartpointertest.h testdialog.h threadfactory.h variants.h)

# INCLUDEPATH += ../
target_include_directories(autotests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
# RESOURCES += resources.qrc
set_target_properties(autotests PROPERTIES AUTORCC ON)
# moc like qmake: one translation unit per header
qtjambi_moc_options(autotests_moc_options)
qt6_wrap_cpp(autotests_mocs ${autotests_moc_headers} TARGET autotests OPTIONS ${autotests_moc_options})
target_sources(autotests PRIVATE ${autotests_mocs})
# macx: OBJECTIVE_SOURCES += mac_util.mm
qtjambi_objective_sources(autotests mac_util.mm)
