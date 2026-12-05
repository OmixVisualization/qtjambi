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

# Counterpart of QtJambiGui.pro

qtjambi_add_module(QtJambiGui
    QT core core-private gui gui-private
    DEFINES QTJAMBIGUI_BUILD_LIB
    PCH pch_p.h
    # because QActionEvent refers to qaction.h
    QT_INCLUDES QtGui/qpa QtWidgets QtPlatformHeaders
    MINGW_DEBUG_FLAGS -O3
    SOURCES impl.cpp
    HEADERS global.h hashes.h qtjambi_cast.h utils_p.h)

# macx: OBJECTIVE_SOURCES += utils.mm, HEADERS += classes_p.h (Q_OBJECT)
qtjambi_objective_sources(QtJambiGui utils.mm)
if(APPLE)
    # NSWindowUtils is declared inside #if defined(Q_OS_MACOS); qt6_wrap_cpp passes no compiler
    # predefines (qmake: moc_predefs.h), so moc would not detect macOS without this define
    qt6_wrap_cpp(gui_mocs classes_p.h TARGET QtJambiGui OPTIONS -DQ_OS_MACOS)
    target_sources(QtJambiGui PRIVATE ${gui_mocs})
    # because QActionEvent refers to qaction.h
    foreach(dir "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_LIBS}/QtGui.framework/Headers/qpa"
                "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_LIBS}/QtWidgets.framework/Headers")
        if(EXISTS "${dir}")
            target_include_directories(QtJambiGui PRIVATE "${dir}")
        endif()
    endforeach()
endif()
