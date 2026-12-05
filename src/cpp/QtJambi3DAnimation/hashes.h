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


#ifndef QTJAMBI3DANIMATION_HASHES_H
#define QTJAMBI3DANIMATION_HASHES_H

#include <QtCore/QtGlobal>
#include <QtJambi/QtJambiAPI>
#include <QtJambiGui/hashes.h>
#include <qanimationclipdata.h>
#include <qchannel.h>

namespace Qt3DAnimation {

inline bool operator==(const QChannelComponent &lhs, const QChannelComponent &rhs) Q_DECL_NOTHROW
{
    if(lhs.name() == rhs.name()
            && lhs.keyFrameCount() == rhs.keyFrameCount()){
        QChannelComponent::const_iterator liter = lhs.begin();
        QChannelComponent::const_iterator riter = rhs.begin();
        QChannelComponent::const_iterator lend = lhs.end();
        QChannelComponent::const_iterator rend = rhs.end();
        for(; liter!=lend && riter!=rend; ++liter, ++riter){
            if(!(*liter==*riter))
                return false;
        }
        return true;
    }
    return false;
}

inline bool operator==(const QChannel &lhs, const QChannel &rhs) Q_DECL_NOTHROW
{
    if(lhs.name() == rhs.name()
            && lhs.channelComponentCount() == rhs.channelComponentCount()){
        QChannel::const_iterator liter = lhs.begin();
        QChannel::const_iterator riter = rhs.begin();
        QChannel::const_iterator lend = lhs.end();
        QChannel::const_iterator rend = rhs.end();
        for(; liter!=lend && riter!=rend; ++liter, ++riter){
            if(!(*liter==*riter))
                return false;
        }
        return true;
    }
    return false;
}

#ifndef QTJAMBI_GENERATOR_RUNNING
inline size_t qHash(const QKeyFrame &value, size_t seed = 0)
{
    return qHashMulti(seed, value.coordinates(), value.interpolationType(), value.leftControlPoint(), value.rightControlPoint());
}

inline size_t qHash(const QChannelComponent &value, size_t seed = 0)
{
    return qHashRangeCommutative(value.begin(), value.end(), qHashMultiCommutative(seed, value.name(), value.keyFrameCount()));
}

inline size_t qHash(const QChannel &value, size_t seed = 0)
{
    return qHashRange(value.begin(), value.end(), qHashMulti(seed, value.name(), value.channelComponentCount()));
}

inline size_t qHash(const QAnimationClipData &value, size_t seed = 0)
{
    return qHashRangeCommutative(value.begin(), value.end(), qHashMultiCommutative(seed, value.name(), value.channelCount()));
}

#endif

}

#ifdef QTJAMBI_GENERATOR_RUNNING
size_t qHash(const Qt3DAnimation::QKeyFrame &value, size_t seed = 0);
size_t qHash(const Qt3DAnimation::QChannelComponent &value, size_t seed = 0);
size_t qHash(const Qt3DAnimation::QChannel &value, size_t seed = 0);
size_t qHash(const Qt3DAnimation::QAnimationClipData &value, size_t seed = 0);
#endif

#endif // QTJAMBI3DANIMATION_HASHES_H
