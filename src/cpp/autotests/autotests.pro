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

QTJAMBI_LIB_PATH = ../../qtjambi/lib
DESTDIR = ../lib
DLLDESTDIR = ../bin

include(../QtJambi/configure.pri)
LIBS += $$libraryName(QtJambiGui)
LIBS += $$libraryName(QtJambiWidgets)

GENERATOR_PRI = $$clean_path($$PWD/../../../$$VERSION/generate/tests/cpp/$$QTJAMBI_PROJECT/generated.pri)
exists($$GENERATOR_PRI): include($$GENERATOR_PRI)

QT = core gui concurrent widgets sql qml network xml quick

INCLUDEPATH += ../

HEADERS += \
    abstractclass.h \
    bindableowner.h \
    containerconverter.h \
    containerfactory.h \
    containerreferences.h \
    containers.h \
    destruction.h \
    enums.h \
    exceptiontest.h \
    flagsandenumtest.h \
    general.h \
    global.h \
    injectedcode.h \
    interfaces.h \
    internal.h \
    mapfactory.h \
    memorymanagement.h \
    messagehandler.h \
    metaobjectqtmetacast.h \
    multisignaltest.h \
    namespace.h \
    nativepointertester.h \
    paintengine.h \
    performancetests.h \
    propertyandmethodcalltest.h \
    settingstest.h \
    signalsandslots.h \
    smartpointertest.h \
    testdialog.h \
    threadfactory.h \
    variants.h


SOURCES += \
    bindableowner.cpp \
    cast.cpp \
    containercast.cpp \
    containercast2.cpp \
    containercast3.cpp \
    containerconverter.cpp \
    containerfactory.cpp \
    containerreferences.cpp \
    containers.cpp \
    debugtools.cpp \
    destruction.cpp \
    exceptiontest.cpp \
    flagsandenumtest.cpp \
    global.cpp \
    injectedcode.cpp \
    interfaces.cpp \
    mapfactory.cpp \
    memorymanagement.cpp \
    multisignaltest.cpp \
    performancetests.cpp \
    polymorphictype.cpp \
    propertyandmethodcalltest.cpp \
    settingstest.cpp \
    smartpointertest.cpp \
    testdialog.cpp \
    threadfactory.cpp \
    variants.cpp

win32-g++* {
    CONFIG(debug, debug|release) {
        QMAKE_CXXFLAGS += -O2
    }
}

macx:{
    OBJECTIVE_SOURCES += mac_util.mm
}

CONFIG += warn_on

RESOURCES += \
    resources.qrc

OTHER_FILES += autotests.qml
