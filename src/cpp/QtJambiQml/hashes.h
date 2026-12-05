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

#ifndef QTJAMBIQML_HASHES_H
#define QTJAMBIQML_HASHES_H

#include <QtCore/QtGlobal>
#include <QtQml/QQmlScriptString>
#include <QtQml/QQmlError>
#include <QtQml/QQmlListReference>
#include <QtQml/QJSEngine>
#include <QtJambi/QtJambiAPI>

#if QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)
#include <QtQml/QJSPrimitiveValue>

inline size_t qHash(const QJSPrimitiveValue &value, size_t seed = 0)
{
    switch(value.type()){
    case QJSPrimitiveValue::Undefined:
        return std::numeric_limits<size_t>::max();
    case QJSPrimitiveValue::Null:
        return 0;
    case QJSPrimitiveValue::Boolean:
        return qHash(value.toBoolean(), seed);
    case QJSPrimitiveValue::Integer:
        return qHash(value.toInteger(), seed);
    case QJSPrimitiveValue::Double:
        return qHash(value.toDouble(), seed);
    case QJSPrimitiveValue::String:
        return qHash(value.toString(), seed);
    }
    return 0;
}
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 1, 0)

inline size_t qHash(const QQmlScriptString &value, size_t seed = 0)
{
    bool n_ok = false;
    qreal n = value.numberLiteral(&n_ok);
    bool b_ok = false;
    bool b = value.booleanLiteral(&b_ok);
    return qHashMulti(seed, value.isEmpty(), value.isNullLiteral(), value.isUndefinedLiteral(),
                      value.stringLiteral(), n, n_ok, b, b_ok);
}

inline size_t qHash(const QQmlError &value, size_t seed = 0)
{
    return qHashMulti(seed, value.url(), value.description(), value.line(), value.column(), quintptr(value.object()), value.messageType());
}

size_t qHash(const QQmlListReference &value, size_t seed = 0);

namespace QtQml {
    typedef QObject *(*QQmlAttachedPropertiesFunc)(QObject *);
    typedef std::function<QObject*(QQmlEngine *, QJSEngine *)> ObjectCallback;
    typedef std::function<QJSValue(QQmlEngine *, QJSEngine *)> ValueCallback;
}

#if defined(QTJAMBI_GENERATOR_RUNNING) && QT_VERSION >= QT_VERSION_CHECK(6,7,0)
template <typename T>
int qmlRegisterSingletonType(
    const char *uri, int versionMajor, int versionMinor, const char *typeName,
    QObject*(*callback)(QQmlEngine*,QJSEngine*));
int qmlRegisterSingletonType(
    const char *uri, int versionMajor, int versionMinor, const char *typeName,
    QJSValue(*callback)(QQmlEngine *, QJSEngine *));
#endif

inline size_t qHash(const QJSValue &value, size_t seed = 0)
{
    return qHash(reinterpret_cast<const quint64&>(value), seed);
}

#endif // QTJAMBIQML_HASHES_H
