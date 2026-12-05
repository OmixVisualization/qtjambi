/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** ** $BEGIN_LICENSE$
** GNU Lesser General Public License Usage
** This file may be used under the terms of the GNU Lesser
** General Public License version 2.1 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU Lesser General Public License version 2.1 requirements
** will be met: http://www.gnu.org/licenses/old-licenses/lgpl-2.1.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3.0 as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL included in the
** packaging of this file.  Please review the following information to
** ensure the GNU General Public License version 3.0 requirements will be
** met: http://www.gnu.org/copyleft/gpl.html.
**
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#define QTJAMBI_CORE_H
#define QQMLPRIVATE_H
#define QML_GETTYPENAMES
#define QGENERICMATRIX_H
#define QTJAMBI_UTILS_H
#define QTJAMBI_REGISTRY_H
#define QT_KEYPAD_NAVIGATION

#define QT_NO_STL
#define Q_BYTE_ORDER 1

//qtjambi preprocessor does not understand properly
#define GL_APIENTRY
#define Q_COMPILER_CONSTEXPR
#define Q_COMPILER_UNIFORM_INIT

#undef Q_STATIC_ASSERT
#undef Q_STATIC_ASSERT_X

#include <QtCore/qcompilerdetection.h>

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
#   define __GLIBCXX__
#   include <QtCore/qcompare.h>
#   undef __GLIBCXX__
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)

#include <QtCore/qstringliteral.h>
#undef QStringLiteral
#define QStringLiteral QString

#include <QtCore/private/qabstractfileengine_p.h>
#include <QtCore/private/qfsfileengine_p.h>
#include <QtCore/private/qmetaobject_p.h>
#include <QtCore/private/qfactoryloader_p.h>

#define QCOREAPPLICATION_PLATFORM_H
#define QSGTEXTURE_PLATFORM_H
#define QOPENGLCONTEXT_PLATFORM_H
#define QGUIAPPLICATION_PLATFORM_H
#define QGUIAPPLICATION_P_H

#define QSETTINGS_H
#include <QtCore/QtCore>
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0) && !defined(QPERMISSIONS_H)
#   include <QtCore/qpermissions.h>
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 5, 0) && !defined(QPERMISSIONS_H)
#include <QtCore/qfloat16.h>
#undef QSETTINGS_H
#define Q_OS_WIN
#include <QtCore/QSettings>
#undef Q_OS_WIN
#include <QtJambiCore/hashes.h>
#include <QtJambiCore/utils.h>
#include <QtJambi/QNativeEvent>

// opengl:
#define GL_TEXTURE_2D                     0x0DE1
#define GL_NEAREST                        0x2600
#define GL_COLOR_BUFFER_BIT               0x00004000

#ifndef QTJAMBI_NO_GUI
#   define PFN_vkVoidFunction QFunctionPointer
#   define VK_VERSION_1_0 1
#   define VK_VERSION_1_1 1
#   define VK_VERSION_1_2 1
#   define VK_VERSION_1_3 1
#   define VK_VERSION_1_4 1
#   define QACCESSIBLE_H
#   undef QSCREEN_PLATFORM_H
typedef struct __GLsync *GLsync;
#   include <QtGui/QtGui>
#ifndef QTJAMBI_NO_VULKAN
#   include <QtGui/qvulkanwindow.h>
#   include <QtGui/qvulkaninstance.h>
#endif
typedef void (*GLDEBUGPROC)(GLenum source,GLenum type,GLuint id,GLenum severity,GLsizei length,const GLchar *message,const void *userParam);

#   undef QACCESSIBLE_H
#   define quint64 bool
#   include <QtGui/qaccessible.h>
#   undef quint64
#   include <QtGui/qpa/qplatformintegration.h>

#   if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#       include <QtGui/rhi/qrhi.h>
#       include <QtGui/rhi/qshader.h>
#       include <QtGui/rhi/qshaderdescription.h>
#       ifndef Q_OS_WIN
#       	define Q_OS_WIN
#       	ifndef Q_OS_MACOS
#               define Q_FORWARD_DECLARE_OBJC_CLASS(X)
#       		define Q_OS_MACOS
#               define Q_OS_APPLE
#       		include <QtGui/rhi/qrhi_platform.h>
#       		undef Q_OS_MACOS
#               undef Q_OS_APPLE
#			else
#       		include <QtGui/rhi/qrhi_platform.h>
#			endif
#       	undef Q_OS_WIN
#       elif !defined(Q_OS_MACOS)
#           define Q_FORWARD_DECLARE_OBJC_CLASS(X)
#       	define Q_OS_MACOS
#       	define Q_OS_APPLE
#       	include <QtGui/rhi/qrhi_platform.h>
#       	undef Q_OS_MACOS
#       	undef Q_OS_APPLE
#		else
#       	include <QtGui/rhi/qrhi_platform.h>
#		endif
#       include <QtJambiGuiRhi/hashes.h>
#   endif // QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)

#   if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#       include <QtGui/qutimimeconverter.h>
#       include <QtGui/qwindowsmimeconverter.h>
#   endif // QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)

#ifndef QTJAMBI_NO_SHADERTOOLS
#   include <QtShaderTools/rhi/qshaderbaker.h>
#endif // QTJAMBI_NO_SHADERTOOLS

#   include <QtJambiGui/hashes.h>
#endif // QTJAMBI_NO_GUI

#ifndef QTJAMBI_NO_NETWORK
#   include <QtNetwork/qtnetworkglobal.h>
#   undef QT_NO_SSL
#   include <QtNetwork/QtNetwork>
#   include <QtJambiNetwork/hashes.h>
#endif // QTJAMBI_NO_NETWORK

#ifndef QTJAMBI_NO_WIDGETS
#   include <QtWidgets/QtWidgets>
#   include <QtJambiWidgets/hashes.h>
#endif // QTJAMBI_NO_WIDGETS

#ifndef QTJAMBI_NO_UITOOLS
#   include <QtUiTools/QtUiTools>
#endif // QTJAMBI_NO_UITOOLS

#ifndef QTJAMBI_NO_ACTIVEX
#   ifdef Q_OBJECT_FAKE
#       undef Q_OBJECT_FAKE
#   endif // Q_OBJECT_FAKE
#   define Q_OBJECT_FAKE
#   if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
#       include <ActiveQt/ActiveQt>
#   else
#       include <ActiveQt/QtActiveQt>
#   endif // QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
#   include <QtAxContainer/QtAxContainer>
#endif // QTJAMBI_NO_ACTIVEX

#ifndef QTJAMBI_NO_DESIGNER
#   define DEPRECATED_HEADER_QtDesigner_customwidget_h
#   include <QtUiPlugin/QtUiPlugin>
#   include <QtDesigner/QtDesigner>
#endif // QTJAMBI_NO_DESIGNER

#ifndef QTJAMBI_NO_UI4
#   include <QtDesigner/private/ui4_p.h>
#endif // QTJAMBI_NO_UI4

#ifndef QTJAMBI_NO_QML
#   include <QtQml/QtQml>
#   include <QtJambiQml/hashes.h>
#endif // QTJAMBI_NO_QML

#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
#ifndef QTJAMBI_NO_QML_DESIGN_SUPPORT
#   include <QtQmlDesignSupport/QtQmlDesignSupport>
#endif // QTJAMBI_NO_QML_DESIGN_SUPPORT
#ifndef QTJAMBI_NO_LABS_STYLE_KIT
#   include <QtLabsStyleKit/QtLabsStyleKit>
#endif // QTJAMBI_NO_LABS_STYLE_KIT
#endif //QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)

#ifndef QTJAMBI_NO_QUICK
#   include <QtQuick/qtquickglobal.h>
#   ifndef Q_OS_WIN
#       define Q_OS_WIN
#       ifndef Q_OS_MACOS
#           define Q_OS_MACOS
#       	define Q_OS_APPLE
#   		include <QtQuick/QQuickRenderTarget>
#    		include <QtQuick/QQuickGraphicsDevice>
#           undef Q_OS_MACOS
#       	undef Q_OS_APPLE
#   	else
#    		include <QtQuick/QQuickRenderTarget>
#           include <QtQuick/QQuickGraphicsDevice>
#       endif
#   	undef Q_OS_WIN
#    elif !defined(Q_OS_MACOS)
#       define Q_OS_MACOS
#   	define Q_OS_APPLE
#           include <QtQuick/QQuickRenderTarget>
#       	include <QtQuick/QQuickGraphicsDevice>
#   	undef Q_OS_MACOS
#    	undef Q_OS_APPLE
#   else
#       include <QtQuick/QQuickRenderTarget>
#   	include <QtQuick/QQuickGraphicsDevice>
#	endif
#   include <QtQuick/QtQuick>
#   include <QtQuick/private/qquickevents_p_p.h>
#   include <QtJambiQuick/hashes.h>
#endif // QTJAMBI_NO_QUICK

#ifndef QTJAMBI_NO_QUICKWIDGETS
#   include <QtQuickWidgets/QtQuickWidgets>
#endif // QTJAMBI_NO_QUICKWIDGETS

#ifndef QTJAMBI_NO_QUICKTEST
#   include <QtQuickTest/QtQuickTest>
#endif // QTJAMBI_NO_QUICKTEST

#ifndef QTJAMBI_NO_QUICKCONTROLS2
#   include <QtQuickControls2/QtQuickControls2>
#endif // QTJAMBI_NO_QUICKCONTROLS2

#ifndef QTJAMBI_NO_XML
#   include <QtXml/QtXml>
#   include <QtJambiXml/hashes.h>
#endif // QTJAMBI_NO_XML

#ifndef QTJAMBI_NO_PRINTSUPPORT
    #include <QtPrintSupport/QtPrintSupport>
#endif // QTJAMBI_NO_PRINTSUPPORT
#ifndef QTJAMBI_NO_CONCURRENT
    #include <QtConcurrent/QtConcurrent>
#endif // QTJAMBI_NO_CONCURRENT

#ifndef QTJAMBI_NO_NETWORKAUTH
#   include <QtNetworkAuth/QtNetworkAuth>
#endif // QTJAMBI_NO_NETWORKAUTH

#ifndef QTJAMBI_NO_VIRTUAL_KEYBOARD
#   include <QtVirtualKeyboard/QtVirtualKeyboard>
#endif // QTJAMBI_NO_VIRTUAL_KEYBOARD

#ifndef QTJAMBI_NO_QUICK3D
#   include <QtQuick3D/QtQuick3D>
#   include <QtJambiQuick3D/hashes.h>
#endif // QTJAMBI_NO_QUICK3D

#if QT_VERSION < QT_VERSION_CHECK(6, 6, 0)
#   ifndef QTJAMBI_NO_DATA_VISUALIZATION
#       include <QtDataVisualization/QtDataVisualization>
#       include <QtJambiDataVisualization/hashes.h>
#   endif
#   ifndef QTJAMBI_NO_CHARTS
#       include <QtCharts/QtCharts>
#   endif
#else
#   ifndef QTJAMBI_NO_GRAPHS
#       include <QtGraphs/QtGraphs>
#       include <QtGraphs/qcustomseriescanvasrenderer.h>
#       include <QtJambiGraphs/hashes.h>
#   endif
#   ifndef QTJAMBI_NO_GRAPHS_WIDGETS
#       include <QtGraphsWidgets/QtGraphsWidgets>
#   endif
#endif // QT_VERSION < QT_VERSION_CHECK(6, 6, 0)

#ifndef QTJAMBI_NO_LOTTIE
#   include <QtBodymovin/QtBodymovin>
#endif

#ifndef QTJAMBI_NO_SQL
#   ifdef QT_WIDGETS_LIB
#       include <QtSql/QtSql>
#   else
#       define QT_WIDGETS_LIB
#       include <QtSql/QtSql>
#       undef QT_WIDGETS_LIB
#   endif
#   include <QtJambiSql/hashes.h>
#endif

#ifndef QTJAMBI_NO_SVG
#   include <QtSvg/QtSvg>
#endif

#ifndef QTJAMBI_NO_SVGWIDGETS
#   include <QtSvgWidgets/QtSvgWidgets>
#endif

#ifndef QTJAMBI_NO_HELP
#   include <QtHelp/QtHelp>
#   include <QtJambiHelp/hashes.h>
#endif

#ifndef QTJAMBI_NO_MULTIMEDIA
#   include <QtMultimedia/QtMultimedia>
#   include <QtJambiMultimedia/hashes.h>
#   ifndef QTJAMBI_NO_MULTIMEDIAWIDGETS
#       include <QtMultimediaWidgets/QtMultimediaWidgets>
#   endif
#endif

#ifndef QTJAMBI_NO_DBUS
#   include <QtDBus/QtDBus>
#endif

#ifndef QTJAMBI_NO_TEST
#   define QT_WIDGETS_LIB
#   include <QtTest/QtTest>
#   include <QtGui/qtestsupport_gui.h>
#   include <QtWidgets/qtestsupport_widgets.h>
#   include <QtCore/qtestsupport_core.h>
#   include <QtTest/qtest_gui.h>
#   include <QtTest/qtest_widgets.h>
#   include <QtTest/qtest_network.h>
#   include <QtTest/qtestsystem.h>
#endif

#ifndef QTJAMBI_NO_WEBENGINECORE
#   include <QtJambiWebEngineCore/hashes.h>
#   include <QtWebEngineCore/QtWebEngineCore>
#endif

#ifndef QTJAMBI_NO_WEBENGINEQUICK
#   include <QtWebEngineQuick/QtWebEngineQuick>
#endif
#ifndef QTJAMBI_NO_WEBENGINEWIDGETS
#   include <QtWebEngineWidgets/QtWebEngineWidgets>
#   include <QtJambiWebEngineWidgets/hashes.h>
#endif

#ifndef QTJAMBI_NO_WEBSOCKETS
#   include <QtWebSockets/QtWebSockets>
#   include <QtJambiWebSockets/hashes.h>
#endif

#ifndef QTJAMBI_NO_WEBCHANNEL
#   include <QtWebChannel/QtWebChannel>
#endif

#ifndef QTJAMBI_NO_WEBCHANNELQUICK
#   include <QtWebChannelQuick/QtWebChannelQuick>
#endif

#ifndef QTJAMBI_NO_WEBVIEW
#   include <QtWebView/QtWebView>
#endif

#ifndef QTJAMBI_NO_SERIALPORT
#   include <QtSerialPort/QtSerialPort>
#endif

#ifndef QTJAMBI_NO_REMOTEOBJECTS
#   define QREMOTEOBJECTS_ABSTRACT_ITEM_MODEL_TYPES_H
#   define QREMOTEOBJECTSOURCE_H
#   include <QtRemoteObjects/QtRemoteObjects>
#   include <QtJambiRemoteObjects/hashes.h>
#endif

#ifndef QTJAMBI_NO_STATEMACHINE
#   include <QtStateMachine/QtStateMachine>
#endif

#ifndef QTJAMBI_NO_SCXML
#   include <QtScxml/QtScxml>
#endif

#ifndef QTJAMBI_NO_NFC
#   include <QtNfc/QtNfc>
#   include <QtJambiNfc/hashes.h>
#endif

#ifndef QTJAMBI_NO_TEXTTOSPEECH
#   include <QtTextToSpeech/QtTextToSpeech>
#   include <QtJambiTextToSpeech/hashes.h>
#endif

#ifndef QTJAMBI_NO_SERIALBUS
#   include <QtSerialBus/QtSerialBus>
#   include <QtJambiSerialBus/hashes.h>
#endif

#ifndef QTJAMBI_NO_SENSORS
#   include <QtSensors/QtSensors>
#endif

//#define Q_COMPILER_EXPLICIT_OVERRIDES
#ifndef QTJAMBI_NO_QT3DCORE
#   include <Qt3DCore/Qt3DCore>
#endif

#ifndef QTJAMBI_NO_QT3DQUICKSCENE2D
#   include <Qt3DQuickScene2D/Qt3DQuickScene2D>
#endif

#ifndef QTJAMBI_NO_QT3DINPUT
#   include <Qt3DInput/Qt3DInput>
#   include <QtJambi3DInput/hashes.h>
#endif

#ifndef QTJAMBI_NO_QT3DEXTRAS
#   include <Qt3DExtras/Qt3DExtras>
#endif

#ifndef QTJAMBI_NO_QT3DLOGIC
#   include <Qt3DLogic/Qt3DLogic>
#endif

#ifndef QTJAMBI_NO_QT3DQUICK
#   include <Qt3DQuick/Qt3DQuick>
#endif

#ifndef QTJAMBI_NO_QT3DQUICKEXTRAS
#   include <Qt3DQuickExtras/Qt3DQuickExtras>
#endif

#ifndef QTJAMBI_NO_QT3DRENDER
#   include <Qt3DRender/Qt3DRender>
#   include <QtJambi3DRender/hashes.h>
#endif

#ifndef QTJAMBI_NO_QT3DQUICKRENDER
#   include <Qt3DQuickRender/Qt3DQuickRender>
#endif

#ifndef QTJAMBI_NO_QT3DANIMATION
#   include <Qt3DAnimation/Qt3DAnimation>
#   include <QtJambi3DAnimation/hashes.h>
#endif

#ifndef QTJAMBI_NO_LOCATION
#   include <QtLocation/QtLocation>
#   include <QtJambiLocation/hashes.h>
#endif

#ifndef QTJAMBI_NO_POSITIONING
#   include <QtPositioning/QtPositioning>
#   include <QtJambiPositioning/hashes.h>
#endif

#ifndef QTJAMBI_NO_BLUETOOTH
#   include <QtBluetooth/QtBluetooth>
#   include <QtJambiBluetooth/hashes.h>
#endif

#if !defined(QTJAMBI_NO_INSIGHTTRACKER)
#   include <QtInsightTracker/QtInsightTracker>
#endif

#if !defined(QTJAMBI_NO_COAP)
#   include <QtCoap/QtCoap>
#endif

#if !defined(QTJAMBI_NO_MQTT)
#   include <QtMqtt/QtMqtt>
#   include <QtJambiMqtt/hashes.h>
#endif

#if !defined(QTJAMBI_NO_OPCUA)
#   include <QtOpcUa/QtOpcUa>
// defines the module's features (e.g. gds), which no public header of QtOpcUa includes: the generator learns
// the feature's configuration header and the generated code includes it before #if QT_CONFIG(gds)
#   if __has_include(<QtOpcUa/qtopcua-config.h>)
#       include <QtOpcUa/qtopcua-config.h>
#   endif
// The GDS client and X509 headers are only installed with feature gds; otherwise the build provides them as missing headers.
#   ifndef QTJAMBI_NO_HEADER_qopcuagdsclient
#       include <QtOpcUa/qopcuagdsclient.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuakeypair
#       include <QtOpcUa/qopcuakeypair.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509certificatesigningrequest
#       include <QtOpcUa/qopcuax509certificatesigningrequest.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509distinguishedname
#       include <QtOpcUa/qopcuax509distinguishedname.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509extension
#       include <QtOpcUa/qopcuax509extension.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509extensionbasicconstraints
#       include <QtOpcUa/qopcuax509extensionbasicconstraints.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509extensionextendedkeyusage
#       include <QtOpcUa/qopcuax509extensionextendedkeyusage.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509extensionkeyusage
#       include <QtOpcUa/qopcuax509extensionkeyusage.h>
#   endif
#   ifndef QTJAMBI_NO_HEADER_qopcuax509extensionsubjectalternativename
#       include <QtOpcUa/qopcuax509extensionsubjectalternativename.h>
#   endif
#endif

#ifndef QTJAMBI_NO_OPENGLWIDGETS
#   include <QtOpenGLWidgets/QtOpenGLWidgets>
#endif

#ifndef QTJAMBI_NO_PDF
#   include <QtPdf/QtPdf>
#   include <QtJambiPdf/hashes.h>
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 11, 0)
#ifndef QTJAMBI_NO_TASKTREE
#   include <QtTaskTree/QtTaskTree>
#   include <QtJambiTaskTree/hashes.h>
#endif

#ifndef QTJAMBI_NO_CANVASPAINTER
#   include <QtCanvasPainter/QtCanvasPainter>
#endif

#ifndef QTJAMBI_NO_OPENAPI
#   include <QtOpenApiCommon/QtOpenApiCommon>
#   include <QtJambiOpenApiCommon/hashes.h>
#endif
#endif

#ifndef QTJAMBI_NO_PDFWIDGETS
#   include <QtPdfWidgets/QtPdfWidgets>
#endif

#if !defined(QTJAMBI_NO_HTTPSERVER) && QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
#   define QT_WEBSOCKETS_LIB
#   include <QtHttpServer/QtHttpServer>
#   include <QtJambiHttpServer/hashes.h>
#endif

#if !defined(QTJAMBI_NO_SPATIALAUDIO) && QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
#   include <QtSpatialAudio/QtSpatialAudio>
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#   ifndef QTJAMBI_NO_GRPC
#       include <QtGrpc/QtGrpc>
#   endif
#   ifndef QTJAMBI_NO_PROTOBUF
#       include <QtProtobuf/QtProtobuf>
#   endif
#endif //QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)

#ifndef QTJAMBI_NO_OPENGL
#   ifdef QT_NO_OPENGL
#       undef QT_NO_OPENGL
#       define QT_NO_OPENGL_BRIDGE
#   endif
#   include <QtOpenGL/QtOpenGL>
#   include <QtJambiOpenGL/hashes.h>
#   include <QtOpenGL/qopenglfunctions_es2.h>
#   define QTJAMBI_FEATURE_opengles2 -1
#   include <QtOpenGL/qopenglfunctions_1_0.h>
#   include <QtOpenGL/qopenglfunctions_1_1.h>
#   include <QtOpenGL/qopenglfunctions_1_2.h>
#   include <QtOpenGL/qopenglfunctions_1_3.h>
#   include <QtOpenGL/qopenglfunctions_1_4.h>
#   include <QtOpenGL/qopenglfunctions_1_5.h>
#   include <QtOpenGL/qopenglfunctions_2_0.h>
#   include <QtOpenGL/qopenglfunctions_2_1.h>
#   include <QtOpenGL/qopenglfunctions_3_0.h>
#   include <QtOpenGL/qopenglfunctions_3_1.h>
#   include <QtOpenGL/qopenglfunctions_3_2_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_3_2_core.h>
#   include <QtOpenGL/qopenglfunctions_3_3_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_3_3_core.h>
#   include <QtOpenGL/qopenglfunctions_4_0_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_0_core.h>
#   include <QtOpenGL/qopenglfunctions_4_1_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_1_core.h>
#   include <QtOpenGL/qopenglfunctions_4_2_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_2_core.h>
#   include <QtOpenGL/qopenglfunctions_4_3_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_3_core.h>
#   include <QtOpenGL/qopenglfunctions_4_4_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_4_core.h>
#   include <QtOpenGL/qopenglfunctions_4_5_compatibility.h>
#   include <QtOpenGL/qopenglfunctions_4_5_core.h>
#   define QTJAMBI_FEATURE_opengles2 1
#endif

#ifdef QT_NO_OPENGL_BRIDGE
#   undef QT_NO_OPENGL_BRIDGE
#   define QT_NO_OPENGL
#endif

#undef Q_OS_ANDROID_EMBEDDED
#define Q_OS_ANDROID
#undef Q_OS_WEBOS
#define Q_OS_WIN
#define Q_OS_MACOS
#define Q_OS_APPLE
#define Q_CLANG_QDOC
#define Q_OS_WEBOS
#define __OBJC__

#if QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
#   undef QCOREAPPLICATION_PLATFORM_H
#   include <QtCore/qcoreapplication_platform.h>
#endif //QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)

#ifndef QTJAMBI_NO_GUI
#   undef QGUIAPPLICATION_P_H
#   include <QtGui/private/qguiapplication_p.h>
#   undef QGUIAPPLICATION_PLATFORM_H
#   if QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
#       include <QtGui/qguiapplication_platform.h>
#   endif //QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
#   include <QtGui/qoffscreensurface_platform.h>

#   undef QOPENGLCONTEXT_PLATFORM_H
#   include <QtGui/qopenglcontext_platform.h>

#   include <QtGui/qpa/qplatformwindow_p.h>
#   include <QtGui/qpa/qplatformscreen_p.h>
#endif // QTJAMBI_NO_GUI

#ifndef QTJAMBI_NO_QUICK
#   undef QSGTEXTURE_PLATFORM_H
#   include <QtQuick/qsgtexture_platform.h>
#endif // QTJAMBI_NO_QUICK

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
#   undef QSCREEN_PLATFORM_H
#   define Q_OS_WIN32
#   define Q_OS_ANDROID
#   include <QtGui/qscreen_platform.h>
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)

