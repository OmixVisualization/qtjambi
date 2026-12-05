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

#ifndef QTJAMBISQL_HASHES_H
#define QTJAMBISQL_HASHES_H

#include <QtSql/QSqlError>
#include <QtSql/QSqlField>
#include <QtSql/QSqlRecord>
#include <QtJambi/Global>

inline size_t qHash(const QSqlError &value, size_t seed = 0)
{
    return qHashMulti(seed, int(value.type()), value.driverText(), value.databaseText(), value.nativeErrorCode(), value.text(), value.isValid());
}

inline size_t qHash(const QSqlField &value, size_t seed = 0)
{
    return qHashMulti(seed, value.metaType().name(), int(value.requiredStatus()), value.name(), value.tableName(), value.isReadOnly(),
                      value.isAutoValue(), value.isValid(), value.length(), value.precision(),
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
                      value.typeID(),
#endif
                      value.isGenerated(), value.isValid());
}

size_t qHash(const QSqlRecord &value, size_t seed = 0);

// interface ID of the plugin class, used by its static type entry (QtJambiPrivate::interfaceIID<T>())
#include <QtSql/qsqldriverplugin.h>
template <> constexpr const char *qobject_interface_iid<QSqlDriverPlugin *>() { return QSqlDriverFactoryInterface_iid; }

#endif // QTJAMBISQL_HASHES_H
