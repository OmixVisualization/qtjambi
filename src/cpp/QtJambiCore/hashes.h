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

#ifndef QTJAMBICORE_HASHES_H
#define QTJAMBICORE_HASHES_H

#define QFUTURE_TEST
#include <QtCore/QAbstractEventDispatcher>
#include <QtCore/QSizeF>
#include <QtCore/QByteArrayMatcher>
#include <QtCore/QCalendar>
#include <QtCore/QCborError>
#include <QtCore/QCborParserError>
#include <QtCore/QOperatingSystemVersion>
#include <QtCore/QCollator>
#include <QtCore/QFutureInterface>
#include <QtCore/QPoint>
#include <QtCore/QFuture>
#include <QtCore/QDebug>
#include <QtCore/QFileInfo>
#include <QtCore/QDir>
#include <QtCore/QRect>
#include <QtCore/QLine>
#include <QtCore/QItemSelectionRange>
#include <QtCore/QJsonValue>
#include <QtCore/QMetaClassInfo>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonObject>
#include <QtCore/QEasingCurve>
#include <QtCore/QXmlStreamAttribute>
#include <QtCore/QStorageInfo>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QElapsedTimer>
#include <QtJambi/Global>
#include <QtJambi/CoreAPI>
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0) && QT_CONFIG(permissions)
#include <QtCore/qpermissions.h>
#endif
#include <QtJambi/HashCombine>

#if defined(QTJAMBI_GENERATOR_RUNNING)
size_t qHash(QSizePolicy);
#endif

class QWidget;

template<class T>
size_t genericHash(const T &value, size_t seed = 0)
{
    return qHashBits(&value, sizeof(T), seed);
}

inline size_t qHash(const QAbstractEventDispatcher::TimerInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.interval, value.timerId, value.timerType);
}

inline bool operator==(const QAbstractEventDispatcher::TimerInfo &v1, const QAbstractEventDispatcher::TimerInfo &v2){
    return v1.interval==v2.interval
            && v1.timerId==v2.timerId
            && v1.timerType==v2.timerType;
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
inline size_t qHash(const QAbstractEventDispatcher::TimerInfoV2 &value, size_t seed = 0)
{
    return qHashMulti(seed, value.interval.count(), value.timerId, value.timerType);
}

inline bool operator==(const QAbstractEventDispatcher::TimerInfoV2 &v1, const QAbstractEventDispatcher::TimerInfoV2 &v2){
    return v1.interval==v2.interval
           && v1.timerId==v2.timerId
           && v1.timerType==v2.timerType;
}
#endif


#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
inline size_t qHash(const QMetaType &value, size_t seed = 0)
{
    return qHash(value.id(), seed);
}
#endif

inline size_t qHash(const QSizeF &size, size_t seed = 0)
{
    return qHashMulti(seed, qint64(size.width()), qint64(size.height()));
}

inline size_t qHash(const QByteArrayMatcher &value, size_t seed = 0)
{
    return qHash(value.pattern(), seed);
}

inline bool operator==(const QByteArrayMatcher &value1, const QByteArrayMatcher &value2)
{
    return value1.pattern()==value2.pattern();
}

inline size_t qHash(const QCalendar &value, size_t seed = 0)
{
    return qHash(value.name(), seed);
}

inline bool operator==(const QCalendar &value1, const QCalendar &value2)
{
    return value1.name()==value2.name();
}

inline size_t qHash(const QCalendar::YearMonthDay &value, size_t seed = 0)
{
    return genericHash(value, seed);
}

inline bool operator==(const QCalendar::YearMonthDay &value1, const QCalendar::YearMonthDay &value2)
{
    return value1.year==value2.year && value1.month==value2.month && value1.day==value2.day;
}

inline size_t qHash(const QCborError &value, size_t seed = 0)
{
    return qHash(QCborError::Code(value), seed);
}

inline bool operator==(const QCborError &value1, const QCborError &value2)
{
    return QCborError::Code(value1)==QCborError::Code(value2);
}

inline size_t qHash(const QCborParserError &value, size_t seed = 0)
{
    return qHashMulti(seed, value.offset, value.error);
}

inline bool operator==(const QCborParserError &value1, const QCborParserError &value2)
{
    return value1.offset==value2.offset && value1.error==value2.error;
}

inline size_t qHash(const QOperatingSystemVersion &value, size_t seed = 0)
{
    return qHashMulti(seed, value.type(), value.majorVersion(), value.minorVersion(), value.microVersion());
}

inline bool operator==(const QOperatingSystemVersion &value1, const QOperatingSystemVersion &value2)
{
    return value1.type()==value2.type()
            && value1.majorVersion()==value2.majorVersion()
            && value1.minorVersion()==value2.minorVersion()
            && value1.microVersion()==value2.microVersion();
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
inline size_t qHash(const QOperatingSystemVersionBase &value, size_t seed = 0)
{
    return qHashMulti(seed, value.type(), value.majorVersion(), value.minorVersion(), value.microVersion());
}

inline bool operator==(const QOperatingSystemVersionBase &value1, const QOperatingSystemVersionBase &value2)
{
    return value1.type()==value2.type()
            && value1.majorVersion()==value2.majorVersion()
            && value1.minorVersion()==value2.minorVersion()
            && value1.microVersion()==value2.microVersion();
}

class QPluginParsedMetaData;

inline size_t qHash(const QPluginParsedMetaData &value, size_t seed = 0)
{
    return qHash(*reinterpret_cast<const QCborValue*>(&value), seed);
}

inline bool operator==(const QPluginParsedMetaData &value1, const QPluginParsedMetaData &value2)
{
    return *reinterpret_cast<const QCborValue*>(&value1)==*reinterpret_cast<const QCborValue*>(&value2);
}
#endif

inline size_t qHash(const QCollator &value, size_t seed = 0)
{
    return qHashMulti(seed, value.locale(), value.caseSensitivity(), value.numericMode(), value.ignorePunctuation());
}

#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
inline bool operator==(const QCollator &value1, const QCollator &value2)
{
    return value1.locale()==value2.locale()
            && value1.caseSensitivity()==value2.caseSensitivity()
            && value1.numericMode()==value2.numericMode()
            && value1.ignorePunctuation()==value2.ignorePunctuation();
}
#endif

inline size_t qHash(const QDeadlineTimer &value, size_t seed = 0)
{
#if QT_VERSION < QT_VERSION_CHECK(6, 6, 0)
    return qHashMulti(seed, value.timerType(), value._q_data().first, value._q_data().second);
#else
    const QPair<qint64,unsigned> &t = reinterpret_cast<const QPair<qint64,unsigned> &>(value);
    return qHashMulti(seed, value.timerType(), t.first, t.second);
#endif
}

#if defined(QTJAMBI_GENERATOR_RUNNING)
QDeadlineTimer operator+(QDeadlineTimer dt, qint64 msecs);
QDeadlineTimer& QDeadlineTimer::operator=(const QDeadlineTimer& other);
#endif

inline size_t qHash(const QFutureInterfaceBase &value, size_t seed = 0)
{
    return qHash(quintptr(CoreAPI::futurePrivate(&value)), seed);
}

#if defined(QTJAMBI_GENERATOR_RUNNING)
size_t qHash(const QFuture<QVariant> &, size_t = 0);
template<class T>
bool operator==(const QFuture<QVariant> &f1, const QFuture<T> &f2);
template<class T>
bool operator==(const QFutureInterface<QVariant> &f1, const QFutureInterface<T> &f2);
QDebug operator<<(QDebug out, const QFutureInterfaceBase &);
QDebug operator<<(QDebug out, const QFutureInterface<QVariant> &);
QDebug operator<<(QDebug out, const QFuture<QVariant> &);
#else
template<class T>
inline size_t qHash(const QFuture<T> &value, size_t seed = 0)
{
    return qHash(CoreAPI::futureInterface(value), seed);
}
template<class T>
bool operator==(const QFuture<T> &f1, const QFuture<T> &f2) {
    return CoreAPI::futureInterface(f1)==CoreAPI::futureInterface(f2);
}
inline QDebug operator<<(QDebug out, const QFutureInterfaceBase &value){
    const void* ptr = CoreAPI::futurePrivate(&value);
    if(dynamic_cast<const QFutureInterface<QVariant>*>(&value)){
        out << "QFutureInterface<QVariant>(" << ptr << ")";
    }else if(dynamic_cast<const QFutureInterface<void>*>(&value)){
        out << "QFutureInterface<void>(" << ptr << ")";
    }else{
        out << "QFutureInterfaceBase(" << ptr << ")";
    }
    return out;
}
template<class T>
QDebug operator<<(QDebug out, const QFutureInterface<T> &value){
    const void* ptr = CoreAPI::futurePrivate(&value);
    const QFutureInterfaceBase* base = &value;
    if(dynamic_cast<const QFutureInterface<QVariant>*>(base)){
        out << "QFutureInterface<QVariant>(" << ptr << ")";
    }else if(dynamic_cast<const QFutureInterface<void>*>(base)){
        out << "QFutureInterface<void>(" << ptr << ")";
    }else{
        out << "QFutureInterface<T>(" << ptr << ")";
    }
    return out;
}
template<class T>
QDebug operator<<(QDebug out, const QFuture<T> &value){
    const QFutureInterfaceBase& base = CoreAPI::futureInterface(value);
    const void* ptr = CoreAPI::futurePrivate(&base);
    if(dynamic_cast<const QFutureInterface<QVariant>*>(&base)){
        out << "QFuture<QVariant>(" << ptr << ")";
    }else{
        out << "QFuture<void>(" << ptr << ")";
    }
    return out;
}
#endif

inline size_t qHash(const QPointF &point,
#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
    QHashDummyValue,
#endif
    size_t seed = 0)
{
    return qHashMulti(seed, point.x(), point.y());
}

inline size_t qHash(const QFileInfo &fileInfo, size_t seed = 0)
{
    return qHash(fileInfo.absoluteFilePath(), seed);
}

inline size_t qHash(const QDir &dir, size_t seed = 0)
{
    return qHash(dir.absolutePath(), seed);
}

inline size_t qHash(const QRectF &rect, size_t seed = 0)
{
    return qHashMulti(seed, rect.x(), rect.y(), rect.width(), rect.height());
}

inline size_t qHash(const QLineF &line, size_t seed = 0)
{
    return qHashMulti(seed, line.p1().x(), line.p1().y(), line.p2().x(), line.p2().y());
}

inline size_t qHash(const QItemSelectionRange &value, size_t seed = 0)
{
    return qHashMulti(seed, value.topLeft(), value.bottomRight());
}

inline size_t qHash(const QJsonValueRef &value, size_t seed = 0)
{
    switch (value.type()) {
    case QJsonValue::Null:
        return qHash(nullptr, seed);
    case QJsonValue::Bool:
        return qHash(value.toBool(), seed);
    case QJsonValue::Double:
        return qHash(value.toDouble(), seed);
    case QJsonValue::String:
        return qHash(value.toString(), seed);
    case QJsonValue::Array:
        return qHash(value.toArray(), seed);
    case QJsonValue::Object:
        return qHash(value.toObject(), seed);
    default: break;
    }
    return seed;
}

inline size_t qHash(const QItemSelection &value, size_t seed = 0)
{
    return qHashRangeCommutative(value.begin(), value.end(), qHash(value.size(), seed));
}

inline size_t qHash(const QJsonDocument &value, size_t seed = 0)
{
    if(value.isArray()){
        return qHashMulti(seed, value.isArray(), value.isObject(), value.isNull(), value.isEmpty(), value.array());
    }else if(value.isObject()){
        return qHashMulti(seed, value.isArray(), value.isObject(), value.isNull(), value.isEmpty(), value.object());
    }else{
        return qHashMulti(seed, value.isArray(), value.isObject(), value.isNull(), value.isEmpty());
    }
}

inline size_t qHash(const QEasingCurve &curve, size_t seed = 0)
{
    if(curve.type()==QEasingCurve::Custom){
        return qHashMulti(seed, curve.amplitude(), curve.period(),
                          curve.overshoot(), int(curve.type()),
                          qint64( reinterpret_cast<const void*>(curve.customType() )));
    }else{
        return qHashMulti(seed, curve.amplitude(), curve.period(),
                          curve.overshoot(), int(curve.type()));
    }
    return seed;
}

inline size_t qHash(const QLine &line, size_t seed = 0)
{
    return qHashMulti(seed, line.p1(), line.p2());
}

inline size_t qHash(const QMargins &value, size_t seed = 0)
{
    return qHashMulti(seed, value.top(), value.right(), value.bottom(), value.left());
}

inline size_t qHash(const QMarginsF &value, size_t seed = 0)
{
    return qHashMulti(seed, value.top(), value.right(), value.bottom(), value.left());
}

inline size_t qHash(const QXmlStreamAttribute &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.namespaceUri(), value.prefix(), value.qualifiedName(), value.value(), value.isDefault());
}

inline size_t qHash(const QXmlStreamAttributes &value, size_t seed = 0)
{
    return qHashRangeCommutative(value.begin(), value.end(), qHash(value.size(), seed));
}

inline size_t qHash(const QTimeZone &value, size_t seed = 0)
{
    return qHash(value.id(), seed);
}

#if QT_CONFIG(processenvironment)
inline size_t qHash(const QProcessEnvironment &value, size_t seed = 0){
    HASHCOMBINE(hash,seed,Commutative);
    seed = hash(seed, value.keys().size());
    for(const QString& key : value.keys()){
        seed = hash(seed, key);
        seed = hash(seed, value.value(key));
    }
    return seed;
}
#endif

inline size_t qHash(const QXmlStreamEntityDeclaration &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.notationName(), value.publicId(), value.systemId(), value.value());
}

inline size_t qHash(const QXmlStreamNamespaceDeclaration &value, size_t seed = 0)
{
    return qHashMulti(seed, value.namespaceUri(), value.prefix());
}

inline size_t qHash(const QXmlStreamNotationDeclaration &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.publicId(), value.systemId());
}

size_t qHash(const QMetaMethod &value, size_t seed = 0);

inline size_t qHash(const QStorageInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.rootPath(), value.device(),
                      value.isRoot(), value.isReady(), value.isValid(),
                      value.blockSize(), value.subvolume(), value.isReadOnly(), value.displayName());
}

inline size_t qHash(const QElapsedTimer &value, size_t seed = 0)
{
    struct ElapsedTimer{
        qint64 t1;
        qint64 t2;
    };
    const ElapsedTimer* t = reinterpret_cast<const ElapsedTimer*>(&value);
    return qHashMulti(seed, t->t1, t->t2);
}

inline size_t qHash(const QMetaObject &value, size_t seed = 0)
{
    return qHash(qintptr(&value), seed);
}

inline size_t qHash(const QMetaEnum &value, size_t seed = 0)
{
    if(!value.isValid())
        return seed;
    return qHashMulti(seed, value.enclosingMetaObject(), value.enclosingMetaObject()->indexOfEnumerator(value.name()));
}

inline size_t qHash(const QMetaMethod &value, size_t seed)
{
    if(!value.isValid())
        return seed;
    return qHashMulti(seed, value.enclosingMetaObject(), value.methodIndex());
}

inline size_t qHash(const QMetaProperty &value, size_t seed = 0)
{
    if(!value.isValid())
        return seed;
    return qHashMulti(seed, value.enclosingMetaObject(), value.propertyIndex());
}

inline bool operator==(const QMetaEnum &value1, const QMetaEnum &value2)
{
    return value1.enclosingMetaObject()==value2.enclosingMetaObject()
            && value1.enclosingMetaObject()->indexOfEnumerator(value1.name())==value2.enclosingMetaObject()->indexOfEnumerator(value2.name());
}

inline bool operator==(const QMetaProperty &value1, const QMetaProperty &value2)
{
    return value1.enclosingMetaObject()==value2.enclosingMetaObject()
            && value2.propertyIndex()==value2.propertyIndex();
}

inline size_t qHash(const QMetaClassInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.enclosingMetaObject(), quintptr(value.name()), quintptr(value.value()));
}

inline bool operator==(const QMetaClassInfo &value1, const QMetaClassInfo &value2)
{
    return value1.enclosingMetaObject()==value2.enclosingMetaObject()
    && value2.name()==value2.name() && value2.value()==value2.value();
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#if QT_CONFIG(permissions)
inline size_t qHash(const QBluetoothPermission &, size_t seed = 0)
{
    return qHash(QString("QBluetoothPermission"), seed);
}
inline bool operator==(const QBluetoothPermission &, const QBluetoothPermission &){return true;}

inline size_t qHash(const QCameraPermission &, size_t seed = 0)
{
    return qHash(QString("QCameraPermission"), seed);
}
inline bool operator==(const QCameraPermission &, const QCameraPermission &){return true;}

inline size_t qHash(const QMicrophonePermission &, size_t seed = 0)
{
    return qHash(QString("QMicrophonePermission"), seed);
}
inline bool operator==(const QMicrophonePermission &, const QMicrophonePermission &){return true;}

inline size_t qHash(const QContactsPermission &value, size_t seed = 0)
{
    return qHashMulti(seed, QString("QContactsPermission"), value.accessMode());
}
inline bool operator==(const QContactsPermission &v1, const QContactsPermission &v2){return v1.accessMode()==v2.accessMode();}

inline size_t qHash(const QCalendarPermission &value, size_t seed = 0)
{
    return qHashMulti(seed, QString("QCalendarPermission"), value.accessMode());
}
inline bool operator==(const QCalendarPermission &v1, const QCalendarPermission &v2){return v1.accessMode()==v2.accessMode();}

inline size_t qHash(const QLocationPermission &value, size_t seed = 0)
{
    return qHashMulti(seed, QString("QLocationPermission"), value.accuracy(), value.availability());
}
inline bool operator==(const QLocationPermission &v1, const QLocationPermission &v2){
    return v1.accuracy()==v2.accuracy() && v1.availability()==v2.availability();
}

inline size_t qHash(const QPermission &value, size_t seed = 0)
{
    if(value.type()==QMetaType::fromType<QBluetoothPermission>()){
        seed = qHash(value.value<QBluetoothPermission>().value(), seed);
    }else if(value.type()==QMetaType::fromType<QCalendarPermission>()){
        seed = qHash(value.value<QCalendarPermission>().value(), seed);
    }else if(value.type()==QMetaType::fromType<QCameraPermission>()){
        seed = qHash(value.value<QCameraPermission>().value(), seed);
    }else if(value.type()==QMetaType::fromType<QContactsPermission>()){
        seed = qHash(value.value<QContactsPermission>().value(), seed);
    }else if(value.type()==QMetaType::fromType<QLocationPermission>()){
        seed = qHash(value.value<QLocationPermission>().value(), seed);
    }else if(value.type()==QMetaType::fromType<QMicrophonePermission>()){
        seed = qHash(value.value<QMicrophonePermission>().value(), seed);
    }
    return qHash(value.status(), seed);
}
inline bool operator==(const QPermission &v1, const QPermission &v2){
    if(v1.status()==v2.status()){
        if(v1.type()==QMetaType::fromType<QBluetoothPermission>() && v2.type()==QMetaType::fromType<QBluetoothPermission>()){
            return v1.value<QBluetoothPermission>().value()==v2.value<QBluetoothPermission>().value();
        }else if(v1.type()==QMetaType::fromType<QCalendarPermission>() && v2.type()==QMetaType::fromType<QCalendarPermission>()){
            return v1.value<QCalendarPermission>().value()==v2.value<QCalendarPermission>().value();
        }else if(v1.type()==QMetaType::fromType<QCameraPermission>() && v2.type()==QMetaType::fromType<QCameraPermission>()){
            return v1.value<QCameraPermission>().value()==v2.value<QCameraPermission>().value();
        }else if(v1.type()==QMetaType::fromType<QContactsPermission>() && v2.type()==QMetaType::fromType<QContactsPermission>()){
            return v1.value<QContactsPermission>().value()==v2.value<QContactsPermission>().value();
        }else if(v1.type()==QMetaType::fromType<QLocationPermission>() && v2.type()==QMetaType::fromType<QLocationPermission>()){
            return v1.value<QLocationPermission>().value()==v2.value<QLocationPermission>().value();
        }else if(v1.type()==QMetaType::fromType<QMicrophonePermission>() && v2.type()==QMetaType::fromType<QMicrophonePermission>()){
            return v1.value<QMicrophonePermission>().value()==v2.value<QMicrophonePermission>().value();
        }
    }
    return false;
}
#endif // QT_CONFIG(permissions)

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
inline bool operator==(const QUuid::Id128Bytes &v1, const QUuid::Id128Bytes &v2){
    return memcmp(&v1, &v2, sizeof(QUuid::Id128Bytes))==0;
}
inline size_t qHash(const QUuid::Id128Bytes &value, size_t seed = 0){
    return qHashBits(&value, sizeof(QUuid::Id128Bytes), seed);
}
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)

#endif // QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)

#ifdef QTJAMBI_GENERATOR_RUNNING
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
namespace QtMocConstants{}
#endif

QDebug operator<<(QDebug out, const QByteArrayView &);

struct QtJambiItemSelection{
    QtJambiItemSelection(std::initializer_list<QItemSelectionRange>);
    QtJambiItemSelection();
};

struct QtJambiStringList{
    QtJambiStringList() = delete;
    QtJambiStringList(QList<QString>);
    void sort(Qt::CaseSensitivity cs);
    qsizetype removeDuplicates();
    QString join(QStringView sep);
    QString join(QChar sep);
    QStringList filter(const QStringView str, Qt::CaseSensitivity cs);
    void replaceInStrings(QStringView before, QStringView after, Qt::CaseSensitivity cs);
    bool contains(const QStringView str, Qt::CaseSensitivity cs) noexcept;
#if QT_CONFIG(regularexpression)
    QStringList filter(const QRegularExpression &re);
    void replaceInStrings(const QRegularExpression &re, const QString &after);
    qsizetype indexOf(const QRegularExpression &re, qsizetype from);
    qsizetype lastIndexOf(const QRegularExpression &re, qsizetype from);
#endif // QT_CONFIG(regularexpression)
};
#endif //QTJAMBI_GENERATOR_RUNNING

#endif // QTJAMBICORE_HASHES_H
