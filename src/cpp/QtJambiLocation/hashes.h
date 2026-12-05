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

#ifndef QTJAMBILOCATION_HASHES_H
#define QTJAMBILOCATION_HASHES_H

#include <QtJambiCore/hashes.h>
#include <QtLocation/QPlaceUser>
#include <QtLocation/QPlaceContentRequest>
#include <QtLocation/QPlaceRatings>
#include <QtLocation/QPlaceIcon>
#include <QtLocation/QPlaceSearchResult>
#include <QtLocation/QPlaceContactDetail>
#include <QtLocation/QPlaceCategory>
#include <QtLocation/QPlaceAttribute>
#include <QtLocation/QGeoRouteRequest>
#include <QtLocation/QPlace>
#include <QtLocation/QPlaceMatchRequest>
#include <QtLocation/QPlaceSearchRequest>
#include <QtLocation/QGeoRouteSegment>
#include <QtLocation/QGeoRoute>
#include <QtLocation/QGeoManeuver>
#include <QtJambiPositioning/hashes.h>

inline size_t qHash(const QPlaceUser &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.userId());
}

inline size_t qHash(const QPlaceContentRequest &value, size_t seed = 0)
{
    return qHashMulti(seed, value.placeId(), value.limit(), value.contentType());
}

inline size_t qHash(const QPlaceRatings &value, size_t seed = 0)
{
    return qHashMulti(seed, value.isEmpty(), value.count(), value.average(), value.maximum());
}

inline size_t qHash(const QPlaceIcon &value, size_t seed = 0)
{
    return qHashMulti(seed, value.isEmpty(), value.url());
}

inline size_t qHash(const QPlaceSearchResult &value, size_t seed = 0)
{
    return qHashMulti(seed, value.icon(), value.type(), value.title());
}

inline size_t qHash(const QPlaceContactDetail &value, size_t seed = 0)
{
    return qHashMulti(seed, value.label(), value.value());
}

inline size_t qHash(const QPlaceCategory &value, size_t seed = 0)
{
    return qHashMulti(seed, value.icon(), value.name(), value.isEmpty(), value.categoryId(), value.visibility());
}

inline size_t qHash(const QPlaceAttribute &value, size_t seed = 0)
{
    return qHashMulti(seed, value.text(), value.label(), value.isEmpty());
}

inline size_t qHash(const QPlaceSupplier &value, size_t seed = 0)
{
    return qHashMulti(seed, value.url(), value.icon(), value.name(),
                      value.supplierId(), value.isEmpty());
}

inline size_t qHash(const QGeoRouteRequest &value, size_t seed = 0)
{
    return qHashMulti(seed, value.waypoints(), value.travelModes(), value.excludeAreas(),
                      value.featureTypes(), value.departureTime(), value.segmentDetail(),
                      value.maneuverDetail(), value.routeOptimization(), value.numberAlternativeRoutes());
}

inline size_t qHash(const QPlace &value, size_t seed = 0)
{
    return qHashMulti(seed, value.icon(), value.name(), value.isEmpty(), value.placeId(),
                      value.ratings(), value.location(), value.supplier(), value.categories(),
                      value.primaryFax(), value.visibility(), value.attribution(), value.contactTypes(),
                      value.primaryEmail(), value.primaryPhone(), value.detailsFetched(), value.primaryWebsite(),
                      value.extendedAttributeTypes());
}

inline size_t qHash(const QPlaceMatchRequest &value, size_t seed = 0)
{
    return qHash(value.places(), seed);
}

inline size_t qHash(const QPlaceSearchRequest &value, size_t seed = 0)
{
    return qHashMulti(seed, value.limit(), value.categories(), value.searchArea(),
                      value.searchTerm(), value.relevanceHint(), value.visibilityScope(), value.recommendationId());
}

#if !defined(QTJAMBI_GENERATOR_RUNNING)
namespace QtJambiLocationPrivate{
size_t variantHash(const QVariant& v, size_t seed = 0);
}
#endif

size_t qHash(const QPlaceContent &value, size_t seed = 0);

inline size_t qHash(const QGeoManeuver &value, size_t seed = 0)
{
    if(!value.isValid())
        return seed;
    return qHashMulti(seed, value.position(), value.waypoint(), value.instructionText(),
                      value.timeToNextInstruction(), value.distanceToNextInstruction());
}

inline size_t qHash(const QGeoRouteSegment &value, size_t seed = 0)
{
    if(!value.isValid())
        return seed;
    return qHashMulti(seed, value.path(), value.maneuver(), value.travelTime(), value.distance(), value.isLegLastSegment());
}

inline size_t qHash(const QGeoRoute &value, size_t seed = 0)
{
    return qHashMulti(seed, value.path(), value.bounds(), value.request(), value.routeId(),
                      value.distance(), value.routeLegs(), value.travelMode(), value.travelTime(),
                      value.firstRouteSegment());
}

#endif // QTJAMBI_LOCATION_HASHES_H
