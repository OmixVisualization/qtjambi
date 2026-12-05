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

#ifndef QTJAMI_BLUETOOTH_HASHES_H
#define QTJAMI_BLUETOOTH_HASHES_H

#include <QtBluetooth/QBluetoothServiceInfo>
#include <QtBluetooth/QLowEnergyCharacteristicData>
#if QT_VERSION < QT_VERSION_CHECK(6, 11, 0)
#include <QtBluetooth/QBluetoothUuid>
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 6, 0)
#include <QtBluetooth/QBluetoothAddress>
#endif
#include <QtBluetooth/QBluetoothDeviceInfo>
#include <QtBluetooth/QBluetoothHostInfo>
#include <QtBluetooth/QLowEnergyDescriptor>
#include <QtBluetooth/QLowEnergyAdvertisingData>
#include <QtBluetooth/QLowEnergyServiceData>
#include <QtBluetooth/QLowEnergyAdvertisingParameters>
#include <QtBluetooth/QLowEnergyDescriptorData>
#include <QtJambi/QtJambiAPI>
#include <QtJambi/TypeTests>

namespace QtJambiPrivate {
    template<> struct supports_qHash<const QBluetoothServiceInfo::Alternative&> : supports_qHash<const QList<QVariant>&>{};
    template<> struct supports_qHash<const QBluetoothServiceInfo::Sequence&> : supports_qHash<const QList<QVariant>&>{};
}

size_t qHash(const QLowEnergyCharacteristicData &value, size_t seed = 0);

#if QT_VERSION <= QT_VERSION_CHECK(6, 11, 0)
inline size_t qHash(const QBluetoothUuid &value, size_t seed = 0)
{
    return qHash(value.toByteArray(), seed);
}
#endif

#if QT_VERSION < QT_VERSION_CHECK(6, 6, 0)
inline size_t qHash(const QBluetoothAddress &value, size_t seed = 0)
{
    return qHash(value.toString(), seed);
}
#endif

inline size_t qHash(const QBluetoothDeviceInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(),
                      value.rssi(),
                      value.address(),
                      value.isValid(),
                      value.isCached(),
                      value.deviceUuid(),
                      value.serviceUuids(),
                      value.serviceClasses(),
                      value.majorDeviceClass(),
                      value.minorDeviceClass(),
                      value.coreConfigurations(),
                      value.manufacturerData(),
                      value.coreConfigurations());
}

inline size_t qHash(const QBluetoothHostInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.address());
}

inline size_t qHash(const QLowEnergyDescriptor &value, size_t seed = 0)
{
    return qHashMulti(seed, value.name(), value.type(), value.uuid(), value.value(), value.isValid());
}

inline size_t qHash(const QLowEnergyAdvertisingData &value, size_t seed = 0)
{
    return qHashMulti(seed, value.rawData(),
                      value.services(),
                      value.localName(),
                      value.manufacturerId(),
                      value.discoverability(),
                      value.manufacturerData(),
                      value.includePowerLevel(),
                      value.invalidManufacturerId());
}

inline size_t qHash(const QLowEnergyServiceData &value, size_t seed = 0)
{
    return qHashMulti(seed, value.type(),
                      value.uuid(),
                      value.isValid(),
                      value.characteristics(),
                      value.includedServices());
}

inline size_t qHash(const QLowEnergyAdvertisingParameters::AddressInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.type, value.address);
}

inline size_t qHash(const QLowEnergyAdvertisingParameters &value, size_t seed = 0)
{
    return qHashMulti(seed, value.mode(),
                      value.filterPolicy(),
                      value.maximumInterval(),
                      value.minimumInterval(),
                      value.whiteList());
}

inline size_t qHash(const QLowEnergyDescriptorData &value, size_t seed = 0)
{
    return qHashMulti(seed, value.uuid(),
                      value.value(),
                      int(value.readConstraints()),
                      int(value.writeConstraints()),
                      value.isReadable(),
                      value.isWritable(),
                      value.isValid());
}

inline size_t qHash(const QLowEnergyCharacteristicData &value, size_t seed)
{
    return qHashMulti(seed, value.uuid(),
                      value.value(),
                      int(value.properties()),
                      int(value.readConstraints()),
                      int(value.writeConstraints()),
                      value.minimumValueLength(),
                      value.maximumValueLength(),
                      value.isValid(),
                      value.descriptors());
}

inline size_t qHash(const QLowEnergyCharacteristic &value, size_t seed = 0)
{
    return qHashMulti(seed, value.uuid(),
                      value.value(),
                      int(value.properties()),
                      value.isValid(),
                      value.descriptors(),
                      value.clientCharacteristicConfiguration());
}

inline size_t qHash(const QLowEnergyConnectionParameters &value, size_t seed = 0)
{
    return qHashMulti(seed, value.minimumInterval(),
                      value.maximumInterval(),
                      value.latency(),
                      value.supervisionTimeout());
}

inline size_t qHash(const QBluetoothServiceInfo &value, size_t seed = 0)
{
    return qHashMulti(seed, value.serviceName(), value.serviceDescription(), value.serviceProvider(), value.serverChannel(),
                      value.protocolServiceMultiplexer(), int(value.socketProtocol()), value.device(), value.isComplete(),
                      value.isValid(), value.serviceAvailability(), value.serviceUuid(), value.isRegistered(),
                      value.serviceClassUuids(), value.attributes());
}

#endif // QTJAMI_BLUETOOTH_HASHES_H
