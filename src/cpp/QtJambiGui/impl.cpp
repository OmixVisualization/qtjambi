/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
**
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

#include <QtCore/QtPlugin>
#include <QtCore/private/qplugin_p.h>
#include <private/qguiapplication_p.h>
#include <qpa/qplatformintegration.h>
#include <QtJambi/GuiAPI>
#if defined(Q_OS_MACOS)
#include "classes_p.h"
#endif
#include "pch_p.h"
#include <QtJambi/ArithmeticCast>
#include <QtJambi/ArrayCast>
#include <QtJambi/BufferCast>
#include <QtJambi/ContainerCast>
#include <QtJambi/EnumCast>
#include <QtJambi/IteratorCast>
#include <QtJambi/SmartPointerCast>
#include <QtJambi/Template1Cast>
#include <QtJambi/Template2Cast>
#include <QtJambi/Template3Cast>
#include <QtJambi/Template4Cast>
#include <QtJambi/Template5Cast>
#include <QtJambi/TimeCast>
#include <QtJambi/ModelCast>
#include <QtJambi/QList>
#include <QtJambi/QMap>
#include <QtJambi/QHash>
#include <QtJambi/QSet>
#include <QtJambi/QPair>
#include <QtJambi/QMultiMap>
#include <QtJambi/QMultiHash>
#include <QtJambi/QSpan>
#include <QtJambi/QStringList>
#include <QtJambi/QByteArrayList>
#include <QtJambi/QVariantList>
#include <QtJambi/QObjectList>
#include "qtjambi_cast.h"

namespace Java{
namespace QtGui{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/gui,QClipboard$Text,
    QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Ljava/lang/String;Ljava/lang/String;)
)

#if QT_VERSION < QT_VERSION_CHECK(6,11,0)
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/gui,QQuaternion$Axes,
    QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Lio/qt/gui/QVector3D;Lio/qt/gui/QVector3D;Lio/qt/gui/QVector3D;)
    QTJAMBI_REPOSITORY_DEFINE_FIELD(xAxis, Lio/qt/gui/QVector3D;)
    QTJAMBI_REPOSITORY_DEFINE_FIELD(yAxis, Lio/qt/gui/QVector3D;)
    QTJAMBI_REPOSITORY_DEFINE_FIELD(zAxis, Lio/qt/gui/QVector3D;)
)
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/gui,QQuaternion$EulerAngles,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(FFF)
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(pitch, F)
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(roll, F)
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(yaw, F)
                                )
#else
#endif
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/gui,QQuaternion$AxisAndAngle,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Lio/qt/gui/QVector3D;F)
                                )

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/gui,QTextCursor$SelectedTableCells,
    QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(IIII)
)
}
namespace QtWidgets{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QMenu,
)
#if QT_VERSION >= QT_VERSION_CHECK(6,2,0)
#define QTJAMBI_REPOSITORY_DEFINE_METHOD_QT6(M,P) QTJAMBI_REPOSITORY_DEFINE_METHOD(M,P)
#else
#define QTJAMBI_REPOSITORY_DEFINE_METHOD_QT6(M,P)
#endif

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QApplication,
                                 QTJAMBI_REPOSITORY_DEFINE_STATIC_METHOD(exec,()I)
                                 QTJAMBI_REPOSITORY_DEFINE_METHOD_QT6(resolveInterface,(Ljava/lang/Class;)Lio/qt/QtObjectInterface;)
                                )
}
}

#if defined(Q_OS_MACOS)
class MacOSUtilsPlugin final : public QGenericPlugin{
public:
    MacOSUtilsPlugin();
    QObject* create(const QString& name, const QString &spec) override;
};

MacOSUtilsPlugin::MacOSUtilsPlugin()
    : QGenericPlugin()
{
    moveToThread(nullptr);
}

QObject* MacOSUtilsPlugin::create(const QString& key, const QString &){
    if (!key.compare(QLatin1String("NSWindowUtils"), Qt::CaseInsensitive))
        return new NSWindowUtils();
    return nullptr;
}

class MacOSUtilsPluginData{
    QPointer<MacOSUtilsPlugin> pointer;
    const QByteArray metaData;

    MacOSUtilsPluginData()
      : pointer(new MacOSUtilsPlugin),
        metaData(
              []()->QByteArray{
                  QByteArray result;
#ifndef QT_MOC_EXPORT_PLUGIN_V2
                  result += 'Q';
                  result += 'T';
                  result += 'M';
                  result += 'E';
                  result += 'T';
                  result += 'A';
                  result += 'D';
                  result += 'A';
                  result += 'T';
                  result += 'A';
                  result += ' ';
                  result += '!';
#endif
                  result += char(0);
                  result += char(QT_VERSION_MAJOR);
                  result += char(QT_VERSION_MINOR);
                  result += char(qPluginArchRequirements()
#ifdef QTJAMBI_NO_DEBUG_PLUGINS
                                 & ~1
#endif
                                 );
                  QCborMap cborValue;
                  cborValue.insert(qint64(QtPluginMetaDataKeys::IID), QGenericPluginFactoryInterface_iid);
                  QJsonObject json;
                  json["Keys"] = QJsonArray({"NSWindowUtils"});
                  cborValue.insert(qint64(QtPluginMetaDataKeys::MetaData), QCborMap::fromJsonObject(json));
                  result += cborValue.toCborValue().toCbor();
                  return result;
              }()
            ){}
    ~MacOSUtilsPluginData(){
        if(pointer)
            delete pointer.get();
    }

    MacOSUtilsPlugin* macOSUtils(){
        if(!pointer)
            pointer = new MacOSUtilsPlugin();
        return pointer.get();
    }

    static MacOSUtilsPluginData instance;
    static QObject* pluginInstance(){
        return instance.macOSUtils();
    }
    static QPluginMetaData pluginMetaData(){
        return {reinterpret_cast<decltype(std::declval<QPluginMetaData>().data)>(instance.metaData.constData()), size_t(instance.metaData.size())};
    }
public:
    static void install(){
        QStaticPlugin sp{MacOSUtilsPluginData::pluginInstance, MacOSUtilsPluginData::pluginMetaData};
        sp.metaData();
        qRegisterStaticPluginFunction(sp);
    }
};

MacOSUtilsPluginData MacOSUtilsPluginData::instance;
#endif

// QGradient without gradient type is converted to null
static bool polymorphy_handler_impl_QGradient(void *ptr, qintptr& offset){
    QGradient *object = reinterpret_cast<QGradient *>(ptr);
    Q_ASSERT(object);
    offset = 0;
    return object->type() == QGradient::NoGradient;
}

static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QGradient[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(std::nullptr_t), &polymorphy_handler_impl_QGradient, RegistryAPI::StaticPolymorphyHandler::TargetConverter},
};

// supplementary polymorphy handler of QGradient, injected into metainfo.cpp (see InjectStaticTypeEntry in the type system)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QGradient{
    &typeid(QGradient), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QGradient, sizeof(static_polymorphy_handlers_impl_QGradient)/sizeof(static_polymorphy_handlers_impl_QGradient[0])
};

void initialize_meta_info_gui(){
    QPixmapCache::cacheLimit();
    GuiAPI::installThreadedPixmapsChecker([]()->bool{ return QGuiApplicationPrivate::platformIntegration()->hasCapability(QPlatformIntegration::ThreadedPixmaps); });
#if defined(Q_OS_MACOS)
    MacOSUtilsPluginData::install();
#endif
}

const QObject* getPointerOwner(const QTextCursor* __qt_this){
    if(__qt_this->isNull()){
        return nullptr;
    }else if(const QTextDocument* document = __qt_this->document()){
        if(!RegistryAPI::Private::PolymorphicTypeInfoSupplier<QTextDocument>::value(document)){
            document = nullptr;
        }
        return document;
    }else{
        return nullptr;
    }
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_gui_QPointerEvent_setPoint
(JNIEnv *__jni_env,
 jobject _this,
 jlong i0,
 jobject __point)
{
    QTJAMBI_TRY{
        QPointerEvent *__qt_this = QtJambiAPI::convertJavaObjectToNative<QPointerEvent>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QPointerEvent::setPoint(qsizetype, QEventPoint)", __qt_this)
        if(QEventPoint *__qt_point = qtjambi_cast<QEventPoint*>(__jni_env, __point)){
            QEventPoint& point = __qt_this->point(static_cast<qsizetype>(i0));
            point = *__qt_point;
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// QGradient::QGradient(QGradient::Preset arg__1)
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_gui_QGradient_create(JNIEnv *__jni_env, jclass, int preset){
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QGradient::QGradient(QGradient::Preset arg__1)")
    QTJAMBI_TRY{
        _result = qtjambi_cast<jobject>(__jni_env, QGradient(QGradient::Preset(preset)));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

#ifndef QTJAMBI_GENERATOR_RUNNING
#include <QtGui/private/qcolortransform_p.h>

size_t qHash(const QColorVector &value, size_t seed = 0)
{
    if(!value.isNull()){
        return qHashMulti(seed, value.x, value.y, value.z);
    }
    return seed;
}

size_t qHash(const QColorMatrix &value, size_t seed = 0)
{
    return qHashMulti(seed, value.r, value.g, value.b);
}
#endif

size_t qHash(const QColorTransform &value, size_t seed)
{
#if QT_VERSION < QT_VERSION_CHECK(6,2,0)
    QColorTransformPrivate* p = *reinterpret_cast<QColorTransformPrivate*const*>(&value);
#else
    QColorTransformPrivate* p = QColorTransformPrivate::get(value);
#endif
    if(p){
        HASHCOMBINE(hash,seed);
        seed = hash(seed, p->colorMatrix);
        seed = hash(seed, bool(p->colorSpaceIn));
        if(p->colorSpaceIn){
            seed = hash(seed, *reinterpret_cast<const QColorSpace*>(&p->colorSpaceIn));
        }
        seed = hash(seed, bool(p->colorSpaceOut));
        if(p->colorSpaceOut){
            seed = hash(seed, *reinterpret_cast<const QColorSpace*>(&p->colorSpaceOut));
        }
    }
    return seed;
}

struct QRegionPrivate{
    static bool isSharedWith(const QRegion& container, const QRegion& other){
        return container.d==other.d;
    }
};

bool QtJambiPrivate::is_shared_with(const QRegion& container, const QRegion& other){
    return QRegionPrivate::isSharedWith(container, other);
}

#if defined(QBRUSH_H)
template QTJAMBIGUI_EXPORT QBrush const & qtjambi_cast<QBrush const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QBrush const & qtjambi_cast<QBrush const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QLinearGradient const & qtjambi_cast<QLinearGradient const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QLinearGradient const & qtjambi_cast<QLinearGradient const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QLinearGradient qtjambi_cast<QLinearGradient,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QBrush>(JNIEnv *,QBrush &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QBrush const &>(JNIEnv *,QBrush const &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QLinearGradient>(JNIEnv *,QLinearGradient &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QLinearGradient const &>(JNIEnv *,QLinearGradient const &);
#endif
#if defined(QCOLOR_H)
template QTJAMBIGUI_EXPORT QColor const & qtjambi_cast<QColor const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QColor const & qtjambi_cast<QColor const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QColor qtjambi_cast<QColor,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QColor qtjambi_cast<QColor,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor>(JNIEnv *,QColor &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor const >(JNIEnv *,QColor const &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor const &>(JNIEnv *,QColor const &);
#endif
#if defined(QCURSOR_H)
template QTJAMBIGUI_EXPORT QCursor const & qtjambi_cast<QCursor const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QCursor>(JNIEnv *,QCursor &&);
#endif
#if defined(QEVENTPOINT_H)
template QTJAMBIGUI_EXPORT QEventPoint qtjambi_cast<QEventPoint,jobject &>(JNIEnv *,jobject &);
#endif
#if defined(QEVENT_H)
template QTJAMBIGUI_EXPORT QCloseEvent * qtjambi_cast<QCloseEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QExposeEvent * qtjambi_cast<QExposeEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QFocusEvent * qtjambi_cast<QFocusEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QHideEvent * qtjambi_cast<QHideEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QKeyEvent * qtjambi_cast<QKeyEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QMouseEvent * qtjambi_cast<QMouseEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QMoveEvent * qtjambi_cast<QMoveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPaintEvent * qtjambi_cast<QPaintEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QResizeEvent * qtjambi_cast<QResizeEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QShowEvent * qtjambi_cast<QShowEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QTouchEvent * qtjambi_cast<QTouchEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QCloseEvent * &>(JNIEnv *,QCloseEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QEnterEvent * &>(JNIEnv *,QEnterEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QExposeEvent * &>(JNIEnv *,QExposeEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFocusEvent * &>(JNIEnv *,QFocusEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QHideEvent * &>(JNIEnv *,QHideEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QHoverEvent * &>(JNIEnv *,QHoverEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QKeyEvent * &>(JNIEnv *,QKeyEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMouseEvent * &>(JNIEnv *,QMouseEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMoveEvent * &>(JNIEnv *,QMoveEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintEvent * &>(JNIEnv *,QPaintEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QResizeEvent * &>(JNIEnv *,QResizeEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QShowEvent * &>(JNIEnv *,QShowEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTouchEvent * &>(JNIEnv *,QTouchEvent * &);
#endif
#if defined(QFONTMETRICS_H)
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFontMetrics const &>(JNIEnv *,QFontMetrics const &);
#endif
#if defined(QFONT_H)
template QTJAMBIGUI_EXPORT QFont const & qtjambi_cast<QFont const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QFont const & qtjambi_cast<QFont const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFont>(JNIEnv *,QFont &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFont const &>(JNIEnv *,QFont const &);
#endif
#if defined(QGENERICMATRIX_H)
template QTJAMBIGUI_EXPORT QGenericMatrix<3,3,float> const & qtjambi_cast<QGenericMatrix<3,3,float> const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QGenericMatrix<3,3,float> >(JNIEnv *,QGenericMatrix<3,3,float> &&);
#endif
#if defined(QICON_H)
template QTJAMBIGUI_EXPORT QIcon const & qtjambi_cast<QIcon const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QIcon const & qtjambi_cast<QIcon const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QIcon qtjambi_cast<QIcon,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon>(JNIEnv *,QIcon &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon const &>(JNIEnv *,QIcon const &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon::Mode &>(JNIEnv *,QIcon::Mode &);
#endif
#if defined(QIMAGE_H)
template QTJAMBIGUI_EXPORT QImage const & qtjambi_cast<QImage const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QImage const & qtjambi_cast<QImage const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QImage::Format qtjambi_cast<QImage::Format,int &>(JNIEnv *,int &);
template QTJAMBIGUI_EXPORT QImage::Format qtjambi_cast<QImage::Format,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage>(JNIEnv *,QImage &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage const &>(JNIEnv *,QImage const &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage::Format const &>(JNIEnv *,QImage::Format const &);
#endif
#if defined(QPAGELAYOUT_H)
template QTJAMBIGUI_EXPORT QPageLayout const & qtjambi_cast<QPageLayout const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QPAGERANGES_H)
template QTJAMBIGUI_EXPORT QPageRanges const & qtjambi_cast<QPageRanges const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QPAINTDEVICE_H)
template QTJAMBIGUI_EXPORT QPaintDevice * qtjambi_cast<QPaintDevice *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPaintDevice * qtjambi_cast<QPaintDevice *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QPaintDevice::PaintDeviceMetric qtjambi_cast<QPaintDevice::PaintDeviceMetric,int &>(JNIEnv *,int &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintDevice * &>(JNIEnv *,QPaintDevice * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintDevice::PaintDeviceMetric &>(JNIEnv *,QPaintDevice::PaintDeviceMetric &);
#endif
#if defined(QPAINTENGINE_H)
template QTJAMBIGUI_EXPORT QPaintEngine * qtjambi_cast<QPaintEngine *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintEngine * &>(JNIEnv *,QPaintEngine * &);
#endif
#if defined(QPAINTERPATH_H)
template QTJAMBIGUI_EXPORT QPainterPath const & qtjambi_cast<QPainterPath const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPainterPath qtjambi_cast<QPainterPath,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainterPath>(JNIEnv *,QPainterPath &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainterPath const &>(JNIEnv *,QPainterPath const &);
#endif
#if defined(QPAINTER_H)
template QTJAMBIGUI_EXPORT QPainter * qtjambi_cast<QPainter *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPainter * qtjambi_cast<QPainter *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainter * &>(JNIEnv *,QPainter * &);
#endif
#if defined(QPALETTE_H)
template QTJAMBIGUI_EXPORT QPalette & qtjambi_cast<QPalette &,QtJambiNativeID &>(JNIEnv *,QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPalette qtjambi_cast<QPalette,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette>(JNIEnv *,QPalette &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette *>(JNIEnv *,QPalette * &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette const &>(JNIEnv *,QPalette const &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette::ColorRole &>(JNIEnv *,QPalette::ColorRole &);
#endif
#if defined(QPEN_H)
template QTJAMBIGUI_EXPORT QPen const & qtjambi_cast<QPen const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPen>(JNIEnv *,QPen &&);
#endif
#if defined(QPIXMAP_H)
template QTJAMBIGUI_EXPORT QPixmap const & qtjambi_cast<QPixmap const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QPixmap qtjambi_cast<QPixmap,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPixmap>(JNIEnv *,QPixmap &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPixmap const &>(JNIEnv *,QPixmap const &);
#endif
#if defined(QPOLYGON_H)
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPolygonF>(JNIEnv *,QPolygonF &&);
#endif
#if defined(QSCREEN_H)
template QTJAMBIGUI_EXPORT QScreen * qtjambi_cast<QScreen *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QScreen * qtjambi_cast<QScreen *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QScreen * &>(JNIEnv *,QScreen * &);
#endif
#if defined(QSURFACEFORMAT_H)
template QTJAMBIGUI_EXPORT QSurfaceFormat const & qtjambi_cast<QSurfaceFormat const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QSurfaceFormat qtjambi_cast<QSurfaceFormat,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QSurfaceFormat>(JNIEnv *,QSurfaceFormat &&);
#endif
#if defined(QSURFACE_H)
template QTJAMBIGUI_EXPORT QSurface::SurfaceType qtjambi_cast<QSurface::SurfaceType,jobject &>(JNIEnv *,jobject &);
#endif
#if defined(QTEXTDOCUMENT_H)
template QTJAMBIGUI_EXPORT QTextDocument * qtjambi_cast<QTextDocument *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTextDocument * &>(JNIEnv *,QTextDocument * &);
#endif
#if defined(QTRANSFORM_H)
template QTJAMBIGUI_EXPORT QTransform const & qtjambi_cast<QTransform const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTransform>(JNIEnv *,QTransform &&);
#endif
#if defined(QWINDOW_H)
template QTJAMBIGUI_EXPORT QWindow * qtjambi_cast<QWindow *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QWindow * qtjambi_cast<QWindow *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWindow * &>(JNIEnv *,QWindow * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWindow * const &>(JNIEnv *,QWindow * const &);
#endif
#if defined(QACCESSIBLE_H) && QT_CONFIG(accessibility)
template QTJAMBIGUI_EXPORT QAccessibleInterface * qtjambi_cast<QAccessibleInterface *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QAccessibleInterface * &>(JNIEnv *,QAccessibleInterface * &);
#endif
#if defined(QACTIONGROUP_H) && QT_CONFIG(action)
template QTJAMBIGUI_EXPORT QActionGroup * qtjambi_cast<QActionGroup *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QActionGroup * &>(JNIEnv *,QActionGroup * &);
#endif
#if defined(QACTION_H) && QT_CONFIG(action)
template QTJAMBIGUI_EXPORT QAction * qtjambi_cast<QAction *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QAction * qtjambi_cast<QAction *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QAction * &>(JNIEnv *,QAction * &);
#endif
#if defined(QBRUSH_H) && defined(QLIST_H)
template QTJAMBIGUI_EXPORT QList<QLinearGradient> & qtjambi_cast<QList<QLinearGradient> &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
template QTJAMBIGUI_EXPORT QList<QLinearGradient> const & qtjambi_cast<QList<QLinearGradient> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QLinearGradient> >(JNIEnv *,QList<QLinearGradient> &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QLinearGradient> const &>(JNIEnv *,QList<QLinearGradient> const &);
#endif
#if defined(QCOLOR_H) && defined(QLIST_H)
template QTJAMBIGUI_EXPORT QList<QColor> & qtjambi_cast<QList<QColor> &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
template QTJAMBIGUI_EXPORT QList<QColor> const & qtjambi_cast<QList<QColor> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QColor> >(JNIEnv *,QList<QColor> &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QColor> const &>(JNIEnv *,QList<QColor> const &);
#endif
#if defined(QEVENT_H) && !defined(QT_NO_CONTEXTMENU)
template QTJAMBIGUI_EXPORT QContextMenuEvent * qtjambi_cast<QContextMenuEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QContextMenuEvent * &>(JNIEnv *,QContextMenuEvent * &);
#endif
#if defined(QEVENT_H) && !defined(QT_NO_INPUTMETHOD)
template QTJAMBIGUI_EXPORT QInputMethodEvent * qtjambi_cast<QInputMethodEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QInputMethodEvent * &>(JNIEnv *,QInputMethodEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(action)
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QActionEvent * &>(JNIEnv *,QActionEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(draganddrop)
template QTJAMBIGUI_EXPORT QDragEnterEvent * qtjambi_cast<QDragEnterEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QDragLeaveEvent * qtjambi_cast<QDragLeaveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QDragMoveEvent * qtjambi_cast<QDragMoveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QDropEvent * qtjambi_cast<QDropEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragEnterEvent * &>(JNIEnv *,QDragEnterEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragLeaveEvent * &>(JNIEnv *,QDragLeaveEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragMoveEvent * &>(JNIEnv *,QDragMoveEvent * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDropEvent * &>(JNIEnv *,QDropEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(tabletevent)
template QTJAMBIGUI_EXPORT QTabletEvent * qtjambi_cast<QTabletEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTabletEvent * &>(JNIEnv *,QTabletEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(wheelevent)
template QTJAMBIGUI_EXPORT QWheelEvent * qtjambi_cast<QWheelEvent *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWheelEvent * &>(JNIEnv *,QWheelEvent * &);
#endif
#if defined(QIMAGE_H) && defined(QLIST_H)
template QTJAMBIGUI_EXPORT QList<QImage *> const & qtjambi_cast<QList<QImage *> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
#endif
#if defined(QKEYSEQUENCE_H) && QT_CONFIG(shortcut)
template QTJAMBIGUI_EXPORT QKeySequence const & qtjambi_cast<QKeySequence const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QMATRIX4X4_H) && !defined(QT_NO_MATRIX4X4)
template QTJAMBIGUI_EXPORT QMatrix4x4 * qtjambi_cast<QMatrix4x4 *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QMatrix4x4 const & qtjambi_cast<QMatrix4x4 const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QMatrix4x4 const & qtjambi_cast<QMatrix4x4 const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4>(JNIEnv *,QMatrix4x4 &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4 * &>(JNIEnv *,QMatrix4x4 * &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4 const &>(JNIEnv *,QMatrix4x4 const &);
#endif
#if defined(QOPENGLCONTEXT_H) && !defined(QT_NO_OPENGL)
template QTJAMBIGUI_EXPORT QOpenGLContext * qtjambi_cast<QOpenGLContext *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QOpenGLContext * &>(JNIEnv *,QOpenGLContext * &);
#endif
#if defined(QQUATERNION_H) && !defined(QT_NO_QUATERNION)
template QTJAMBIGUI_EXPORT QQuaternion const & qtjambi_cast<QQuaternion const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QQuaternion const & qtjambi_cast<QQuaternion const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QQuaternion qtjambi_cast<QQuaternion,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion>(JNIEnv *,QQuaternion &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion const >(JNIEnv *,QQuaternion const &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion const &>(JNIEnv *,QQuaternion const &);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR2D)
template QTJAMBIGUI_EXPORT QVector2D qtjambi_cast<QVector2D,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QVector2D qtjambi_cast<QVector2D,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector2D>(JNIEnv *,QVector2D &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector2D const >(JNIEnv *,QVector2D const &&);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR3D)
template QTJAMBIGUI_EXPORT QVector3D const & qtjambi_cast<QVector3D const &,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QVector3D const & qtjambi_cast<QVector3D const &,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT QVector3D qtjambi_cast<QVector3D,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIGUI_EXPORT QVector3D qtjambi_cast<QVector3D,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D>(JNIEnv *,QVector3D &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D const >(JNIEnv *,QVector3D const &&);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D const &>(JNIEnv *,QVector3D const &);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR4D)
template QTJAMBIGUI_EXPORT QVector4D const & qtjambi_cast<QVector4D const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QACTION_H) && defined(QLIST_H) && QT_CONFIG(action)
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QAction *> >(JNIEnv *,QList<QAction *> &&);
#endif
#if defined(QUNDOSTACK_H) && QT_CONFIG(undocommand) && QT_CONFIG(undostack)
template QTJAMBIGUI_EXPORT QUndoStack * qtjambi_cast<QUndoStack *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QUndoStack * &>(JNIEnv *,QUndoStack * &);
#endif
