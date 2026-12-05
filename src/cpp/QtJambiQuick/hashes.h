/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** $BEGIN_LICENSE$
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
** $END_LICENSE$
**
** This file is provided AS IS with NO WARRANTY OF ANY KIND, INCLUDING THE
** WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
**
****************************************************************************/

#ifndef QTJAMBIQUICK_HASHES_H
#define QTJAMBIQUICK_HASHES_H

#include <QtCore/qglobal.h>
#include <QtJambi/QtJambiAPI>
#include <QtJambiGui/hashes.h>
#include <QtQuick/QQuickWindow>
#include <QtQuick/QSGGeometry>
#include <QtQuick/QSGMaterialShader>

#ifndef QTJAMBI_GENERATOR_RUNNING
struct RenderState{
    QSGMaterialShader::RenderState::DirtyStates m_dirty;
    const void *m_data;
};
#endif

inline size_t qHash(const QSGMaterialShader::RenderState &value, size_t seed = 0)
{
    return qHashMulti(seed, value.dirtyStates(), quintptr(reinterpret_cast<const RenderState&>(value).m_data));
}
inline bool operator==(const QSGMaterialShader::RenderState &value1, const QSGMaterialShader::RenderState &value2)
{
    return value1.dirtyStates()==value2.dirtyStates()
            && reinterpret_cast<const RenderState&>(value1).m_data==reinterpret_cast<const RenderState&>(value2).m_data;
}


inline size_t qHash(const QSGMaterialShader::GraphicsPipelineState &value, size_t seed = 0)
{
    return qHashMulti(seed, value.blendEnable, value.srcColor, value.dstColor, value.colorWrite, value.blendConstant, value.cullMode
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
                        , value.polygonMode
#endif
                     );
}
inline bool operator==(const QSGMaterialShader::GraphicsPipelineState &value1, const QSGMaterialShader::GraphicsPipelineState &value2)
{
    return value1.blendEnable==value2.blendEnable
            && value1.srcColor==value2.srcColor
            && value1.dstColor==value2.dstColor
            && value1.colorWrite==value2.colorWrite
            && value1.blendConstant==value2.blendConstant
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
            && value1.polygonMode==value2.polygonMode
#endif
            && value1.cullMode==value2.cullMode;
}

inline size_t qHash(const QSGGeometry::ColoredPoint2D &value, size_t seed = 0)
{
    return qHashMulti(seed, value.x, value.y, value.r, value.g, value.b, value.a);
}
inline bool operator==(const QSGGeometry::ColoredPoint2D &value1, const QSGGeometry::ColoredPoint2D &value2)
{
    return value1.x==value2.x
            && value1.y==value2.y
            && value1.r==value2.r
            && value1.g==value2.g
            && value1.b==value2.b
            && value1.a==value2.a;
}

inline size_t qHash(const QSGGeometry::TexturedPoint2D &value, size_t seed = 0)
{
    return qHashMulti(seed, value.x, value.y, value.tx, value.ty);
}
inline bool operator==(const QSGGeometry::TexturedPoint2D &value1, const QSGGeometry::TexturedPoint2D &value2)
{
    return value1.x==value2.x
            && value1.y==value2.y
            && value1.tx==value2.tx
            && value1.ty==value2.ty;
}

inline size_t qHash(const QSGGeometry::Point2D &value, size_t seed = 0)
{
    return qHashMulti(seed, value.x, value.y);
}
inline bool operator==(const QSGGeometry::Point2D &value1, const QSGGeometry::Point2D &value2)
{
    return value1.x==value2.x
            && value1.y==value2.y;
}

inline size_t qHash(const QSGGeometry::Attribute &value, size_t seed = 0)
{
    return qHashMulti(seed, value.position, value.tupleSize, value.type, value.isVertexCoordinate, int(value.attributeType));
}
inline bool operator==(const QSGGeometry::Attribute &value1, const QSGGeometry::Attribute &value2)
{
    return value1.position==value2.position
            && value1.tupleSize==value2.tupleSize
            && value1.type==value2.type
            && value1.isVertexCoordinate==value2.isVertexCoordinate
            && value1.attributeType==value2.attributeType;
}

inline size_t qHash(const QSGGeometry::AttributeSet &value, size_t seed = 0)
{
    return qHashRange(value.attributes, value.attributes+value.count, qHashMulti(seed, value.stride, value.count));
}
inline bool operator==(const QSGGeometry::AttributeSet &value1, const QSGGeometry::AttributeSet &value2)
{
    if(value1.stride==value2.stride
            && value1.count==value2.count){
        for(int i=0; i<value1.count; ++i){
            if(!(value1.attributes[i]==value2.attributes[i]))
                return false;
        }
        return true;
    }
    return false;
}

#include <QtQuick/QQuickWindow>
inline size_t qHash(const QQuickWindow::GraphicsStateInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.currentFrameSlot, value.framesInFlight);
}
inline bool operator==(const QQuickWindow::GraphicsStateInfo &value1, const QQuickWindow::GraphicsStateInfo &value2)
{
    return value1.currentFrameSlot==value2.currentFrameSlot && value1.framesInFlight==value2.framesInFlight;
}

#include <QtQuick/QQuickGraphicsDevice>
#include <QtQuick/QQuickGraphicsConfiguration>

inline size_t qHash(const QQuickGraphicsDevice &value, size_t seed = 0)
{
    return qHash(*reinterpret_cast<quintptr const*>(&value), seed);
}
inline bool operator==(const QQuickGraphicsDevice &value1, const QQuickGraphicsDevice &value2)
{
    return *reinterpret_cast<quintptr const*>(&value1)==*reinterpret_cast<quintptr const*>(&value2);
}
inline size_t qHash(const QQuickGraphicsConfiguration &value, size_t seed = 0)
{
    return qHash(*reinterpret_cast<quintptr const*>(&value), seed);
}
inline bool operator==(const QQuickGraphicsConfiguration &value1, const QQuickGraphicsConfiguration &value2)
{
    return *reinterpret_cast<quintptr const*>(&value1)==*reinterpret_cast<quintptr const*>(&value2);
}

#include <QtQuick/QQuickRenderTarget>

#ifndef QTJAMBI_GENERATOR_RUNNING
#include <QtQuick/private/qquickrendertarget_p.h>
inline size_t qHash(const QQuickRenderTarget &value, size_t seed = 0)
{
    const QQuickRenderTargetPrivate* p = QQuickRenderTargetPrivate::get(&value);
    if(!p){
        return seed;
    }
    switch(p->type){
    case QQuickRenderTargetPrivate::Type::NativeTexture:
        return qHashMulti(seed, int(p->type), p->pixelSize, p->sampleCount,
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
                          p->u.nativeTexture.layoutOrState,
                          p->u.nativeTexture.rhiFormat,
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
                          p->u.nativeTexture.rhiFlags,
#endif
#else
                          p->u.nativeTexture.layout,
#endif
                          p->u.nativeTexture.object);
    case QQuickRenderTargetPrivate::Type::RhiRenderTarget:
        return qHashMulti(seed, int(p->type), p->pixelSize, p->sampleCount, p->u.rhiRt);
    default:
        return qHashMulti(seed, int(p->type), p->pixelSize, p->sampleCount);
    }
}
#else
size_t qHash(const QQuickRenderTarget &value, size_t seed = 0);
#endif

#endif // QTJAMBIQUICK_HASHES_H
