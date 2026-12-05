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

#ifndef QTJAMBIGUI_HASHES_H
#define QTJAMBIGUI_HASHES_H

#include <QtJambi/Global>
#include <QtCore/QPointF>
#include <QtGui/QColor>
#include <QtGui/QPixmap>
#include <QtGui/QCursor>
#include <QtGui/QBrush>
#include <QtGui/QGradient>
#include <QtGui/QPolygon>
#include <QtGui/QPalette>
#include <QtGui/QPen>
#include <QtGui/QAccessible>
#include <QtGui/QFont>
#include <QtGui/QFontMetrics>
#include <QtGui/QTextLayout>
#include <QtGui/QIconEngine>
#include <QtGui/QAbstractTextDocumentLayout>
#include <QtGui/QTextTableCell>
#include <QtGui/QTextFragment>
#include <QtGui/QSurfaceFormat>
#include <QtGui/QColorSpace>
#include <QtGui/QStaticText>
#include <QtGui/QPainterPath>
#include <QtGui/QPageSize>
#include <QtGui/QPageRanges>
#include <QtGui/QPageLayout>
#include <QtGui/QMatrix2x2>
#include <QtGui/QMatrix4x4>
#include <QtGui/QQuaternion>
#include <QtGui/QPolygon>
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
#include <QtGui/QVector2D>
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
#include <QtGui/QFontVariableAxis>
#endif
#include <QtCore/QExplicitlySharedDataPointer>

#include <QtJambiCore/hashes.h>

#ifndef QTJAMBI_GENERATOR_RUNNING
inline bool operator <(const QPointF& p1, const QPointF& p2){
    if(p1.x()>=p2.x())
        return p1.y()<p2.y();
    return p1.x()<p2.x();
}

inline bool operator <(const QPoint& p1, const QPoint& p2){
    if(p1.x()>=p2.x())
        return p1.y()<p2.y();
    return p1.x()<p2.x();
}

inline bool operator <(const QColor& c1, const QColor& c2){
    return quint64(c1.rgba64())<quint64(c2.rgba64());
}

namespace QtJambiPrivate{
    bool is_shared_with(const QRegion& container, const QRegion& other);
    template<typename Container, bool>
    struct ContainerSharedInfo;

    template<>
    struct ContainerSharedInfo<QRegion,false>{
        static constexpr bool is_shared = true;
        using Fn = bool(&)(const QRegion&,const QRegion&);
        static constexpr Fn isSharedWith = is_shared_with;
    };
}
#endif

inline size_t qHash(const QPixmap &value, size_t seed = 0)
{
    return qHash(quintptr(value.handle()), seed);
}

inline size_t qHash(const QCursor &cursor, size_t seed = 0)
{
    if(cursor.shape()==Qt::BitmapCursor){
        return qHashMulti(seed, int(cursor.shape()),
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
            cursor.bitmap(Qt::ReturnByValue),
            cursor.mask(Qt::ReturnByValue),
#else
            cursor.bitmap(),
            cursor.mask(),
#endif
            cursor.pixmap(),
            cursor.hotSpot());
    }else{
        return qHash(int(cursor.shape()), seed);
    }
}

inline size_t qHash(const QPixelFormat &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QColor &color, size_t seed = 0)
{
    return qHash(quint64(color.rgba64()), seed);
}

inline size_t qHash(const QBrush &brush, size_t seed = 0)
{
    return qHashMulti(seed, int(brush.style()),
                      brush.color());
}

inline size_t qHash(const QGradient &gradient, size_t seed = 0)
{
    QGradientStops stops = gradient.stops();
    return qHashRange(stops.begin(), stops.end(), qHashMulti(seed, int(gradient.interpolationMode()), int(gradient.type()), int(gradient.spread()), int(gradient.coordinateMode())));
}

inline size_t qHash(const QLinearGradient &gradient, size_t seed = 0)
{
    return qHashMulti(seed, gradient.start().x(),
                      gradient.start().y(),
                      gradient.finalStop().x(),
                      gradient.finalStop().y(),
                      static_cast<const QGradient &>(gradient));
}

inline size_t qHash(const QRadialGradient &gradient, size_t seed = 0)
{
    return qHashMulti(seed, gradient.center().x(),
                      gradient.center().y(),
                      gradient.centerRadius(),
                      gradient.focalPoint().x(),
                      gradient.focalPoint().y(),
                      gradient.focalRadius(),
                      gradient.radius(),
                      static_cast<const QGradient &>(gradient));
}

inline size_t qHash(const QConicalGradient &gradient, size_t seed = 0)
{
    return qHashMulti(seed, gradient.angle(),
                      gradient.center().x(),
                      gradient.center().y(),
                      static_cast<const QGradient &>(gradient));
}

inline size_t qHash(const QRegion &region, size_t seed = 0)
{
    return qHashMulti(qHashRange(region.begin(), region.end(), seed), region.rectCount());
}

inline size_t qHash(const QPolygon &polygon, size_t seed = 0)
{
    return qHashMulti(qHashRange(polygon.begin(), polygon.end(), seed), polygon.size());
}

inline size_t qHash(const QPalette &palette, size_t seed = 0)
{
    QList<QBrush> brushes;
    brushes.reserve(int(QPalette::NColorRoles) * int(QPalette::NColorGroups));
    for (int role=0;role<int(QPalette::NColorRoles);++role) {
        for (int group=0;group<int(QPalette::NColorGroups);++group) {
            brushes << palette.brush(QPalette::ColorGroup(group), QPalette::ColorRole(role));
        }
    }
    return qHash(brushes, seed);
}

inline size_t qHash(const QImage &image, size_t seed = 0)
{
    if(image.isNull())
        return seed;
    return qHash(image.cacheKey(), seed);
}

inline size_t qHash(const QPen &pen, size_t seed = 0)
{
    return qHashMulti(seed, int(pen.style()),
                      int(pen.capStyle()),
                      int(pen.joinStyle()),
                      pen.width(),
                      pen.brush(),
                      pen.isCosmetic());
}

inline size_t qHash(const QPolygonF &polygon, size_t seed = 0)
{
    HASHCOMBINE(hash,seed);
    seed = hash(seed, polygon.size());
    for (int i=0; i<polygon.size(); ++i){
        seed = hash(seed, polygon.at(i).x());
        seed = hash(seed, polygon.at(i).y());
    }
    return seed;
}

#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
inline size_t qHash(const QVector2D &vec, size_t seed = 0)
{
    return qHashMulti(seed, vec.x(),
                      vec.y());
}

inline size_t qHash(const QVector3D &vec, size_t seed = 0)
{
    return qHashMulti(seed, vec.x(),
                      vec.y(),
                      vec.z());
}

inline size_t qHash(const QVector4D &vec, size_t seed = 0)
{
    return qHashMulti(seed, vec.x(),
                      vec.y(),
                      vec.z(),
                      vec.w());
}
#endif

inline size_t qHash(const QFontMetrics &value, size_t seed = 0)
{
    struct FontMetrics{
        QExplicitlySharedDataPointer<QFontPrivate> p;
    };
    return qHash(quintptr(reinterpret_cast<const FontMetrics&>(value).p.constData()), seed);
}

inline size_t qHash(const QFontMetricsF &value, size_t seed = 0)
{
    struct FontMetrics{
        QExplicitlySharedDataPointer<QFontPrivate> p;
    };
    return qHash(quintptr(reinterpret_cast<const FontMetrics&>(value).p.constData()), seed);
}

inline size_t qHash(const QGlyphRun &value, size_t seed = 0){
    HASHCOMBINE(hash,seed);
    seed = hash(seed, value.rawFont());
    seed = hash(seed, value.glyphIndexes());
    auto positions = value.positions();
    seed = hash(seed, positions.size());
    for (int i=0; i<positions.size(); ++i){
        seed = hash(seed, positions.at(i).x());
        seed = hash(seed, positions.at(i).y());
    }
    seed = hash(seed, value.overline());
    seed = hash(seed, value.underline());
    seed = hash(seed, value.strikeOut());
    seed = hash(seed, value.isRightToLeft());
    seed = hash(seed, int(value.flags()));
    seed = hash(seed, value.boundingRect());
    seed = hash(seed, value.isEmpty());
    return seed;
}

inline size_t qHash(const QAccessible::State &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix2x2 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix2x3 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix2x4 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix3x2 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix3x3 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix3x4 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix4x2 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix4x3 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QMatrix4x4 &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QEventPoint &value, size_t seed = 0)
{
    return qHashMulti(seed, quintptr(value.device()),
                      value.ellipseDiameters(),
                      value.globalGrabPosition().x(),
                      value.globalGrabPosition().y(),
                      value.globalLastPosition().x(),
                      value.globalLastPosition().y(),
                      value.globalPosition().x(),
                      value.globalPosition().y(),
                      value.globalPressPosition().x(),
                      value.globalPressPosition().y(),
                      value.grabPosition().x(),
                      value.grabPosition().y(),
                      value.id(),
                      value.isAccepted(),
                      value.lastPosition().x(),
                      value.lastPosition().y(),
                      value.lastTimestamp(),
                      value.normalizedPosition().x(),
                      value.normalizedPosition().y(),
                      value.position().x(),
                      value.position().y(),
                      value.pressPosition().x(),
                      value.pressPosition().y(),
                      value.pressTimestamp(),
                      value.pressure(),
                      value.rotation(),
                      value.sceneGrabPosition().x(),
                      value.sceneGrabPosition().y(),
                      value.sceneLastPosition().x(),
                      value.sceneLastPosition().y(),
                      value.scenePosition().x(),
                      value.scenePosition().y(),
                      value.scenePressPosition().x(),
                      value.scenePressPosition().y(),
                      value.state(),
                      value.timeHeld(),
                      value.timestamp(),
                      value.uniqueId(),
                      value.velocity());
}

inline size_t qHash(const QPageRanges::Range &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QPageRanges &value, size_t seed = 0)
{
    return qHash(value.toRangeList(), seed);
}

size_t qHash(const QTextFormat &value, size_t seed = 0);

inline size_t qHash(const QTextLayout::FormatRange &value, size_t seed = 0)
{
    return qHashMulti(seed, value.start,
                      value.length,
                      value.format);
}

inline size_t qHash(const QPageSize &value, size_t seed = 0)
{
    return qHashMulti(seed, value.isValid(),
                      value.key(),
                      int(value.id()),
                      int(value.definitionUnits()),
                      value.name(),
                      value.windowsId(),
                      value.definitionSize(),
                      value.sizePoints(),
                      value.rectPoints());
}

inline size_t qHash(const QPageLayout &value, size_t seed = 0)
{
    return qHashMulti(seed, value.isValid(),
                      value.pageSize(),
                      int(value.mode()),
                      int(value.orientation()),
                      int(value.units()),
                      value.margins(),
                      value.marginsPoints(),
                      value.minimumMargins(),
                      value.fullRect(),
                      value.fullRectPoints(),
                      value.paintRect(),
                      value.paintRectPoints());
}

inline size_t qHash(const QPainterPath::Element &value, size_t seed = 0)
{
    return qHashMulti(seed, int(value.type),
                      value.x,
                      value.y);
}

inline size_t qHash(const QPainterPath &value, size_t seed = 0){
    HASHCOMBINE(hash,seed);
    seed = hash(seed, int(value.fillRule()));
    seed = hash(seed, value.elementCount());
    for(int i=0; i<value.elementCount(); ++i){
        seed = hash(seed, value.elementAt(i));
    }
    return seed;
}

inline size_t qHash(const QTextOption::Tab &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QTextOption &value, size_t seed = 0)
{
    return qHashMulti(seed, int(value.alignment()),
                      int(value.textDirection()),
                      int(value.wrapMode()),
                      int(value.flags()),
                      int(value.useDesignMetrics()),
                      value.tabStopDistance(),
                      value.tabArray(),
                      value.tabs());
}

inline size_t qHash(const QStaticText &value, size_t seed = 0)
{
    return qHashMulti(seed, int(value.textFormat()),
                      int(value.performanceHint()),
                      value.text(),
                      value.textWidth(),
                      value.textOption(),
                      value.size());
}

inline size_t qHash(const QColorSpace &value, size_t seed = 0)
{
    return qHashMulti(seed, size_t(value.primaries()), size_t(value.transferFunction()), value.gamma(), value.isValid());
}
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
inline size_t qHash(const QColorSpace::PrimaryPoints &value, size_t seed = 0)
{
    if(value.isValid()){
        return qHashMulti(seed, value.redPoint.x(), value.redPoint.y(), value.greenPoint.x(), value.greenPoint.y(),
                          value.bluePoint.x(), value.bluePoint.y(), value.whitePoint.x(), value.whitePoint.y());
    }
    return seed;
}
#endif

inline size_t qHash(const QSurfaceFormat &value, size_t seed = 0)
{
    return qHashMulti(seed, int(value.swapBehavior()), int(value.profile()), int(value.renderableType()),
                      int(value.options()), value.colorSpace(), value.depthBufferSize(), value.stencilBufferSize(),
                      value.redBufferSize(), value.greenBufferSize(), value.blueBufferSize(), value.alphaBufferSize(),
                      value.samples(), value.hasAlpha(), value.majorVersion(), value.minorVersion(), value.stereo(), value.swapInterval());
}

inline size_t qHash(const QQuaternion &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

#if QT_VERSION < QT_VERSION_CHECK(6,6,0)
inline size_t qHash(const QPixmapCache::Key &value, size_t seed = 0)
{
    return genericHash(value, seed);
}
#endif

inline size_t qHash(const QTextFragment &value, size_t seed = 0)
{
    return qHashMulti(seed, value.position(), value.length());
}

inline size_t qHash(const QTextBlock::iterator &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QTextBlock &value, size_t seed = 0)
{
    return qHashMulti(seed, value.position(), value.blockNumber());
}

inline size_t qHash(const QTextCursor &value, size_t seed = 0)
{
    return qHashMulti(seed, value.position(), value.anchor(), value.selectedText());
}

size_t qHash(const QTextLength &value, size_t seed = 0);

inline size_t qHash(const QTextFrame &value, size_t seed = 0)
{
    return qHashMulti(seed, value.parentFrame(), value.firstPosition(), value.lastPosition());
}

inline size_t qHash(const QTextFrame::iterator &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline size_t qHash(const QTextLength &value, size_t seed)
{
    return qHashMulti(seed, value.type(), value.rawValue());
}

inline size_t qHash(const QTextTableCell &value, size_t seed = 0)
{
    return qHashMulti(seed, value.firstPosition(), value.lastPosition(), value.row(),
                      value.column(), value.rowSpan(), value.columnSpan(), value.tableCellFormatIndex());
}

inline size_t qHash(const QTextFormat &value, size_t seed)
{
    HASHCOMBINE(hash,seed);
    seed = hash(seed, value.type());
    seed = hash(seed, value.objectIndex());
    seed = hash(seed, value.objectType());
    seed = hash(seed, value.propertyCount());
    QMap<int, QVariant> properties = value.properties();
    for(int key : properties.keys()){
        seed = hash(seed, key);
        const QVariant& variant = properties[key];
        switch(variant.userType()){
        case QMetaType::Bool:
            seed = hash(seed, variant.toBool());
            break;
        case QMetaType::Int:
            seed = hash(seed, variant.toInt());
            break;
        case QMetaType::Float:
            seed = hash(seed, variant.toFloat());
            break;
        case QMetaType::Double:
            seed = hash(seed, variant.toDouble());
            break;
        case QMetaType::QString:
            seed = hash(seed, variant.toString());
            break;
        case QMetaType::QColor:
            seed = hash(seed, variant.value<QColor>());
            break;
        case QMetaType::QPen:
            seed = hash(seed, variant.value<QPen>());
            break;
        case QMetaType::QTextLength:
            seed = hash(seed, variant.value<QTextLength>());
            break;
        default:
            if(variant.userType()==qMetaTypeId<QList<QTextLength>>()){
                seed = hash(seed, variant.value<QList<QTextLength>>());
            }
            break;
        }
    }
    return seed;
}

inline size_t qHash(const QAbstractTextDocumentLayout::Selection &value, size_t seed = 0)
{
    return qHashMulti(seed, value.cursor, value.format);
}

inline bool operator==(const QAbstractTextDocumentLayout::Selection &v1, const QAbstractTextDocumentLayout::Selection &v2){
    return v1.cursor==v2.cursor
            && v1.format==v2.format;
}

#if QT_VERSION <= QT_VERSION_CHECK(6, 11, 0)
inline size_t qHash(const QRgba64 &value, size_t seed = 0)
{
    return qHash(value.operator unsigned long long(), seed);
}
#endif

inline bool operator==(const QRgba64 &v1, const QRgba64 &v2){
    return v1.operator unsigned long long()==v2.operator unsigned long long();
}

inline size_t qHash(const QAbstractTextDocumentLayout::PaintContext &value, size_t seed = 0)
{
    return qHashMulti(seed, value.cursorPosition, value.palette, value.clip, value.selections);
}

inline bool operator==(const QAbstractTextDocumentLayout::PaintContext &v1, const QAbstractTextDocumentLayout::PaintContext &v2){
    return v1.cursorPosition==v2.cursorPosition
            && v1.palette==v2.palette
            && v1.clip==v2.clip
            && v1.selections==v2.selections;
}

inline bool operator==(const QIconEngine::ScaledPixmapArgument &v1, const QIconEngine::ScaledPixmapArgument &v2){
    return v1.size==v2.size
           && v1.mode==v2.mode
           && v1.state==v2.state
           && v1.scale==v2.scale
           && v1.pixmap.handle()==v2.pixmap.handle();
}

inline size_t qHash(const QIconEngine::ScaledPixmapArgument &value, size_t seed = 0)
{
    return qHashMulti(seed, value.size, value.mode, value.state, value.scale, value.pixmap);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
inline size_t qHash(const QFontVariableAxis& value, size_t seed = 0){
    return qHashMulti(seed, value.defaultValue(), value.maximumValue(), value.minimumValue(), value.name(), value.tag());
}
#endif

#ifdef QTJAMBI_GENERATOR_RUNNING
#define QTJAMBIMATRIX(M,N) QMatrix##M##x##N
#define QMATRIX(M,N) QMatrix##M##x##N

#define QTJAMBI_MATRIX_CONTENT(M,N)\
public:\
    QTJAMBIMATRIX(M,N)();\
    QTJAMBIMATRIX(M,N)(const QMATRIX(M,N)& other);\
    explicit QTJAMBIMATRIX(M,N)(const float *values);\
    bool isIdentity() const;\
    void setToIdentity();\
    void fill(float value);\
    float& operator ()(int row, int column);\
    const float& operator ()(int row, int column) const;\
    QMATRIX(M,N)& operator=(const QMATRIX(M,N)& other);\
    QMATRIX(M,N)& operator+=(const QMATRIX(M,N)& other);\
    QMATRIX(M,N)& operator-=(const QMATRIX(M,N)& other);\
    QMATRIX(M,N)& operator*=(float factor);\
    QMATRIX(M,N)& operator/=(float divisor);\
    QMATRIX(M,N) operator+(const QMATRIX(M,N)& other);\
    QMATRIX(M,N) operator-(const QMATRIX(M,N)& other);\
    QMATRIX(M,N) operator*(float factor);\
    QMATRIX(M,N) operator/(float factor);\
    bool operator==(const QMATRIX(M,N)& other) const;\
    QMATRIX(N,M) transposed() const;\
    void copyDataTo(float *values) const;\
    float *data();\
    const float *data() const;\
    const float *constData() const;\

#define QTJAMBI_MATRIX(M,N)\
    class QTJAMBIMATRIX(M,N){\
    QTJAMBI_MATRIX_CONTENT(M,N)\
    };\
    size_t qHash(const QTJAMBIMATRIX(M,N) &);
QTJAMBI_MATRIX(2,2)
QTJAMBI_MATRIX(2,3)
QTJAMBI_MATRIX(2,4)
QTJAMBI_MATRIX(3,2)
QTJAMBI_MATRIX(3,3)
QTJAMBI_MATRIX(3,4)
QTJAMBI_MATRIX(4,2)
QTJAMBI_MATRIX(4,3)

size_t qHash(const QColorTransform &value, size_t seed = 0);

#endif

// interface IDs of plugin classes, used by their static type entries (QtJambiPrivate::interfaceIID<T>())
#if QT_CONFIG(accessibility)
#include <QtGui/qaccessiblebridge.h>
template <> constexpr const char *qobject_interface_iid<QAccessibleBridgePlugin *>() { return QAccessibleBridgeFactoryInterface_iid; }
#endif
#include <QtGui/qiconengineplugin.h>
template <> constexpr const char *qobject_interface_iid<QIconEnginePlugin *>() { return QIconEngineFactoryInterface_iid; }
#include <QtGui/qimageiohandler.h>
template <> constexpr const char *qobject_interface_iid<QImageIOPlugin *>() { return QImageIOHandlerFactoryInterface_iid; }
#include <QtGui/qgenericplugin.h>
template <> constexpr const char *qobject_interface_iid<QGenericPlugin *>() { return QGenericPluginFactoryInterface_iid; }

#endif // QTJAMBIGUI_HASHES_H
