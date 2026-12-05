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

# Android release libraries, as qtjambi_apply_force_debug_info in cmake/QtJambiBuild.cmake does it:
# the debug info goes to <lib>.debug (packed into the debuginfo jar), the library is stripped and gets a debuglink.
# QTJAMBI_ANDROID_STRIP (ant property android.strip): unneeded (default), debug (keeps the symbol table, so crash
# logs show function names) or none (no debug info, nothing stripped).
# To be included before the project's "CONFIG(release, debug|release): CONFIG(force_debug_info)" block,
# which turns on separate_debug_info.
android:CONFIG(release, debug|release):!equals(QTJAMBI_ANDROID_STRIP, none) {
    # the Android mkspec compiles release without -g (the NDK's CMake toolchain always with it)
    CONFIG += force_debug_info
    !equals(QTJAMBI_ANDROID_STRIP, debug) {
        # separate_debug_info puts its steps (copy of the debug info, --strip-debug, debuglink) in front of
        # QMAKE_POST_LINK, so this runs on the stripped library with its debuglink
        strip_unneeded = $$QMAKE_OBJCOPY --strip-unneeded $(DESTDIR)$(TARGET)
        isEmpty(QMAKE_POST_LINK): QMAKE_POST_LINK = $$strip_unneeded
        else: QMAKE_POST_LINK = $$QMAKE_POST_LINK$$escape_expand(\\n\\t)$$strip_unneeded
    }
}
