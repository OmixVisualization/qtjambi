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

TEMPLATE = subdirs

SUBDIRS = functionpointers QtJambi
QtJambi.depends = functionpointers

GUI_DEPENDENT_MODULES = QtJambiWidgets QtJambiQuick QtJambiDataVisualization \
                        QtJambiGraphs QtJambiLocation QtJambiMultimedia QtJambiOpenGL \
                        QtJambiShaderTools QtJambiStateMachine QtJambiVirtualKeyboard QtJambiWebSockets \
                        QtJambi3DAnimation QtJambi3DCore QtJambi3DExtras QtJambi3DQuickExtras \
                        QtJambi3DRender QtJambiLabsStyleKit QtJambiPdf QtJambiWebEngineCore \
                        QtJambiWebView
WIDGETS_DEPENDENT_MODULES = QtJambiActiveX QtJambiCanvasPainter QtJambiCharts \
                            QtJambiDesigner QtJambiGraphsWidgets QtJambiHelp \
                            QtJambiMultimediaWidgets QtJambiOpenGLWidgets \
                            QtJambiPdfWidgets QtJambiPrintSupport QtJambiQuickWidgets \
                            QtJambiSvg QtJambiUiTools QtJambiWebEngineWidgets \
                            QtJambiLabsStyleKit
QML_DEPENDENT_MODULES = QtJambiQuick QtJambiWebEngineCore
QUICK_DEPENDENT_MODULES = QtJambiCanvasPainter QtJambiQuick3D QtJambiQuickControls2 \
                          QtJambiQuickTest QtJambiQuickWidgets QtJambiWebChannelQuick \
                          QtJambiWebEngineQuick
NETWORK_DEPENDENT_MODULES = QtJambiHttpServer QtJambiMqtt QtJambiNetworkAuth QtJambiOpcUa
WEBENGINE_DEPENDENT_MODULES = QtJambiWebEngineWidgets QtJambiWebEngineQuick

contains(QTJAMBI_MODULE, QtJambiCore) {
    for(MOD, QTJAMBI_MODULE) {
        exists($$member(MOD,0)/$$member(MOD,0).pro):{
            SUBDIRS += $$MOD
            equals(MOD, QtJambiCore) {
                eval($${MOD}.depends = QtJambi)
            }else{
                eval($${MOD}.depends = QtJambiCore)
            }
        }
    }

    contains(QTJAMBI_MODULE, QtJambiQml) {
        SUBDIRS += jarimport
        jarimport.depends = QtJambiQml
    }

    contains(QTJAMBI_MODULE, QtJambiAxBase) {
        SUBDIRS += QtJambiActiveX
        QtJambiActiveX.depends = QtJambiWidgets
    }

    # io.qt.sql types depending on QtWidgets (NativeLibrary in QtSql.qml)
    contains(QTJAMBI_MODULE, QtJambiSql):contains(QTJAMBI_MODULE, QtJambiWidgets) {
        SUBDIRS += QtJambiSqlWidgets
        QtJambiSqlWidgets.depends = QtJambiSql QtJambiWidgets
    }

    # io.qt.opcua GDS client and X509 types depending on the QtOpcUa feature gds (NativeLibrary in QtOpcUa.qml)
    contains(QTJAMBI_MODULE, QtJambiOpcUa) {
        SUBDIRS += QtJambiOpcUaX509
        QtJambiOpcUaX509.depends = QtJambiOpcUa
    }

    # io.qt.test types and QTest functions depending on QtGui or QtWidgets (NativeLibrary in QtTest.qml)
    contains(QTJAMBI_MODULE, QtJambiTest):contains(QTJAMBI_MODULE, QtJambiGui) {
        SUBDIRS += QtJambiTestGui
        QtJambiTestGui.depends = QtJambiTest QtJambiGui
    }
    contains(QTJAMBI_MODULE, QtJambiTest):contains(QTJAMBI_MODULE, QtJambiWidgets) {
        SUBDIRS += QtJambiTestWidgets
        QtJambiTestWidgets.depends = QtJambiTest QtJambiWidgets
    }

    greaterThan(QT_MAJOR_VERSION, 6) | greaterThan(QT_MINOR_VERSION, 5){
    contains(QTJAMBI_MODULE, QtJambiGui-private) {
        SUBDIRS += QtJambiGuiRhi
        QtJambiGuiRhi.depends = QtJambiGui
        SUBDIRS += QtJambiGuiVulkan
        QtJambiGuiVulkan.depends = QtJambiGui
    }
    }

    greaterThan(QT_MAJOR_VERSION, 6) {
        contains(QTJAMBI_MODULE, QtJambiGui-private) {
            SUBDIRS += QtJambiGuiQpa
            QtJambiGuiQpa.depends = QtJambiGui
        }
    }

    !android:!ios {
        contains(QTJAMBI_MODULE, QtJambiDesigner-private) {
            SUBDIRS += QtJambiUIC
            QtJambiUIC.depends = QtJambiWidgets
        }
        SUBDIRS += QtJambiLauncher
        QtJambiLauncher.depends = QtJambiCore

        SUBDIRS += QtJambiGenerator
        QtJambiGenerator.file = QtJambiGenerator/QtJambiGenerator.pro
        contains(QTJAMBI_MODULE, QtJambiGeneratorExec) {
            SUBDIRS += QtJambiGeneratorExec
            QtJambiGeneratorExec.file = QtJambiGenerator/QtJambiGeneratorExec.pro
            QtJambiGeneratorExec.depends = QtJambiGenerator
        }
    }

    SUBDIRS += QtJambiPlugin
    QtJambiPlugin.depends = QtJambiCore

    for(MOD, GUI_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiGui
        }
    }

    for(MOD, WIDGETS_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiWidgets
        }
    }

    for(MOD, NETWORK_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiNetwork
        }
    }

    for(MOD, QUICK_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiQuick
        }
    }

    for(MOD, QML_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiQml
        }
    }

    for(MOD, WEBENGINE_DEPENDENT_MODULES) {
        contains(QTJAMBI_MODULE, $${MOD}) {
            $${MOD}.depends += QtJambiWebEngineCore
        }
    }

    contains(QTJAMBI_MODULE, QtJambiPdfWidgets) {
        QtJambiPdfWidgets.depends += QtJambiPdf
    }
    contains(QTJAMBI_MODULE, QtJambiLocation) {
        QtJambiLocation.depends += QtJambiPositioning
    }
    contains(QTJAMBI_MODULE, QtJambiSpatialAudio) {
        QtJambiSpatialAudio.depends += QtJambiMultimedia
    }
    contains(QTJAMBI_MODULE, QtJambiSvgWidgets) {
        QtJambiSvgWidgets.depends += QtJambiSvg
    }
}

contains(QT_CONFIG, release):contains(QT_CONFIG, debug) {
    # Qt was configued with both debug and release libs
    CONFIG += debug_and_release build_all
}
