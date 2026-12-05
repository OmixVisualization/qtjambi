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

#ifndef QTJAMBI3DRENDER_HASHES_H
#define QTJAMBI3DRENDER_HASHES_H

#include <Qt3DRender/QLevelOfDetailBoundingSphere>
#include <Qt3DRender/QTextureImageData>
#include <Qt3DRender/QTextureDataUpdate>
#include <QtJambiGui/hashes.h>

#ifdef QTJAMBI_GENERATOR_RUNNING
namespace Qt3DRender{
    typedef Qt3DCore::QNode QNode;
}
size_t qHash(const Qt3DRender::QLevelOfDetailBoundingSphere& p, size_t seed = 0);

size_t qHash(const Qt3DRender::QTextureImageData& p, size_t seed = 0);

size_t qHash(const Qt3DRender::QTextureDataUpdate& p, size_t seed = 0);

#else
namespace Qt3DRender{
	typedef Qt3DCore::QNode QNode;
    inline size_t qHash(const QLevelOfDetailBoundingSphere& p, size_t seed = 0){
        return qHashMulti(seed, p.center(), p.radius());
    }
    inline size_t qHash(const QTextureImageData& p, size_t seed = 0){
        QList<QByteArray> data;
        data.reserve(p.layers() * p.faces() * p.mipLevels());
        for(int i=0; i<p.layers(); ++i){
            for(int j=0; j<p.faces(); ++j){
                for(int k=0; k<p.mipLevels(); ++k){
                    data << p.data(i,j,k);
                }
            }
        }
        return qHashMultiCommutative(seed, p.width(), p.height(), p.depth(),
                                     p.layers(), p.mipLevels(), p.faces(), p.target(),
                                     p.format(), p.pixelType(), p.pixelFormat(), data);
    }

    inline size_t qHash(const QTextureDataUpdate& p, size_t seed = 0){
        if(p.data())
            return qHashMulti(seed, p.x(), p.y(), p.z(), p.layer(), p.mipLevel(), p.face(), *p.data().get());
        else
            return qHashMulti(seed, p.x(), p.y(), p.z(), p.layer(), p.mipLevel(), p.face());
    }
};
#endif

#endif // QTJAMBI3DRENDER_HASHES_H

