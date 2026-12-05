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

# Counterpart of QtJambiLauncher.pro

set(sources main.cpp)
if(WIN32)
    list(APPEND sources icon.rc)   # RC_FILE = icon.rc (replaces the version resource)
endif()
# Windows GUI executable; macOS: bin/QtJambiLauncher.app (qmake's default app_bundle)
add_executable(QtJambiLauncher WIN32 MACOSX_BUNDLE ${sources})
qtjambi_set_output_name(QtJambiLauncher QtJambiLauncher UNVERSIONED)
set_target_properties(QtJambiLauncher PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${QTJAMBI_BIN_DIR}")
qtjambi_apply_common(QtJambiLauncher QtJambiLauncher)
qtjambi_qt_targets(qtlibs core)
target_link_libraries(QtJambiLauncher PRIVATE ${qtlibs})
if(WIN32)
    set_target_properties(QtJambiLauncher PROPERTIES VERSION "${QTJAMBI_VERSION_MAJOR}.${QTJAMBI_VERSION_MINOR}")
    if(TARGET Qt6::EntryPointPrivate)
        target_link_libraries(QtJambiLauncher PRIVATE Qt6::EntryPointPrivate)
    endif()
    if(MSVC)
        target_link_options(QtJambiLauncher PRIVATE
            "/MANIFESTDEPENDENCY:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' publicKeyToken='6595b64144ccf1df' language='*' processorArchitecture='*'")
    endif()
endif()
qtjambi_set_runpath(QtJambiLauncher "$ORIGIN/." "$ORIGIN/lib" "$ORIGIN/../lib")
qtjambi_set_macos_rpath(QtJambiLauncher
    "@executable_path/." "@executable_path/lib" "@executable_path/../lib" "@executable_path/../../lib"
    "@executable_path/Frameworks" "@executable_path/../Frameworks" "@executable_path/../../Frameworks")
