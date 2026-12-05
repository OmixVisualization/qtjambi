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

#include <QtCore/QMutex>
#include "hashes.h"
#include "utils_p.h"
#include <QtJambi/CoreAPI>

namespace Java{
namespace QtLocation{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/location,QGeoServiceProviderFactory$Result,
    QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Lio/qt/core/QObject;Lio/qt/location/QGeoServiceProvider$Error;Ljava/lang/String;)
    QTJAMBI_REPOSITORY_DEFINE_METHOD(engine,()Lio/qt/core/QObject;)
    QTJAMBI_REPOSITORY_DEFINE_METHOD(error,()Lio/qt/location/QGeoServiceProvider$Error;)
    QTJAMBI_REPOSITORY_DEFINE_METHOD(errorString,()Ljava/lang/String;)
)
}
}

namespace QtJambiLocationPrivate{
size_t variantHash(const QVariant& v, size_t seed){
    return CoreAPI::computeHash(v.metaType(), v.constData(), seed);
}
}

size_t qHash(const QPlaceContent &value, size_t seed)
{
    QtPrivate::QHashCombine hash
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        {seed}
#endif
        ;
    seed = hash(seed, value.type());
    for(QPlaceContent::DataTag tag : value.dataTags()){
        seed = hash(seed, tag);
        QVariant variant = value.value(tag);
        if(variant.isValid()){
            switch(tag){
            case QPlaceContent::ContentSupplier:
                seed = hash(seed, variant.value<QPlaceSupplier>());
                break;
            case QPlaceContent::ContentUser:
                seed = hash(seed, variant.value<QPlaceUser>());
                break;
            case QPlaceContent::ReviewTitle:
            case QPlaceContent::ReviewText:
            case QPlaceContent::ReviewLanguage:
            case QPlaceContent::ReviewRating:
            case QPlaceContent::ReviewId:
            case QPlaceContent::EditorialLanguage:
            case QPlaceContent::EditorialTitle:
            case QPlaceContent::EditorialText:
            case QPlaceContent::ImageId:
            case QPlaceContent::ImageUrl:
            case QPlaceContent::ImageMimeType:
            case QPlaceContent::ContentAttribution:
                seed = hash(seed, variant.value<QString>());
                break;
                break;
            case QPlaceContent::ReviewDateTime:
                seed = hash(seed, variant.value<QDateTime>());
                break;
            default:
                if(variant.metaType()==QMetaType::fromType<QString>()){
                    seed = hash(seed, variant.value<QString>());
                } else if(variant.metaType()==QMetaType::fromType<char>()){
                    seed = hash(seed, variant.value<char>());
                } else if(variant.metaType()==QMetaType::fromType<uchar>()){
                    seed = hash(seed, variant.value<uchar>());
                } else if(variant.metaType()==QMetaType::fromType<signed char>()){
                    seed = hash(seed, variant.value<signed char>());
                } else if(variant.metaType()==QMetaType::fromType<qint16>()){
                    seed = hash(seed, variant.value<qint16>());
                } else if(variant.metaType()==QMetaType::fromType<quint16>()){
                    seed = hash(seed, variant.value<quint16>());
                } else if(variant.metaType()==QMetaType::fromType<qint32>()){
                    seed = hash(seed, variant.value<qint32>());
                } else if(variant.metaType()==QMetaType::fromType<quint32>()){
                    seed = hash(seed, variant.value<quint32>());
                } else if(variant.metaType()==QMetaType::fromType<float>()){
                    seed = hash(seed, variant.value<float>());
                } else if(variant.metaType()==QMetaType::fromType<double>()){
                    seed = hash(seed, variant.value<double>());
                } else if(variant.metaType()==QMetaType::fromType<QChar>()){
                    seed = hash(seed, variant.value<QChar>());
                } else if(variant.metaType()==QMetaType::fromType<QDateTime>()){
                    seed = hash(seed, variant.value<QDateTime>());
                } else if(variant.metaType()==QMetaType::fromType<QDate>()){
                    seed = hash(seed, variant.value<QDate>());
                } else if(variant.metaType()==QMetaType::fromType<QTime>()){
                    seed = hash(seed, variant.value<QTime>());
                } else if(variant.metaType()==QMetaType::fromType<QUrl>()){
                    seed = hash(seed, variant.value<QUrl>());
                }else{
                    seed = QtJambiLocationPrivate::variantHash(variant, seed);
                }
                break;
            }
        }
    }
    return seed;
}