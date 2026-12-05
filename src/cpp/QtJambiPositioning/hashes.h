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

#ifndef QTJAMBIPOSITIONING_HASHES_H
#define QTJAMBIPOSITIONING_HASHES_H

#include <QtCore/QtCore>
#include <QtPositioning/QGeoLocation>
#include <QtPositioning/QGeoRectangle>
#include <QtPositioning/QGeoPath>
#include <QtPositioning/QGeoCircle>
#include <QtPositioning/QGeoPolygon>
#include <QtJambi/Global>
#include <QtJambiCore/hashes.h>

size_t qHash(const QGeoRectangle &value, size_t seed = 0);
size_t qHash(const QGeoPath &value, size_t seed = 0);
size_t qHash(const QGeoCircle &value, size_t seed = 0);
size_t qHash(const QGeoPolygon &value, size_t seed = 0);

inline size_t qHash(const QGeoCircle &value, size_t seed)
{
    if(!value.isValid())
        return 0;
    return qHashMulti(seed, value.radius(), value.isEmpty(), value.center());
}

inline size_t qHash(const QGeoPath &value, size_t seed)
{
    if(!value.isValid())
        return 0;
    return qHashMulti(seed, value.path(), value.isEmpty(), value.center());
}

inline size_t qHash(const QGeoPolygon &value, size_t seed)
{
    if(!value.isValid())
        return 0;
    return qHashMulti(seed, value.perimeter(), value.isEmpty(), value.center());
}

inline size_t qHash(const QGeoRectangle &value, size_t seed)
{
    if(!value.isValid())
        return 0;
    return qHashMulti(seed, value.width(), value.isEmpty(), value.center(), value.height());
    return seed;
}

#endif // QTJAMBI_POSITIONING_HASHES_H
