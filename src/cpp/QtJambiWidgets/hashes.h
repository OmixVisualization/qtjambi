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

#if defined __cplusplus
#ifndef QTJAMBIWIDGETS_HASHES_H
#define QTJAMBIWIDGETS_HASHES_H

#include <QtJambi/Global>
#include <QtJambiGui/hashes.h>
#include <QtWidgets/QScrollerProperties>
#include <QtWidgets/QTableWidgetSelectionRange>

inline size_t qHash(const QScrollerProperties & value, size_t seed = 0)
{
    class ScrollerProperties : public QScrollerProperties{
    public:
        inline size_t hashCode(size_t seed) const{
            return qHash(qintptr(d.get()), seed);
        }
    };

    return reinterpret_cast<const ScrollerProperties&>(value).hashCode(seed);
}

inline size_t qHash(const QTableWidgetSelectionRange& value, size_t seed = 0)
{
    return qHashMulti(seed, value.topRow(), value.leftColumn(), value.bottomRow(), value.rightColumn());
}

// interface ID of the plugin class, used by its static type entry (QtJambiPrivate::interfaceIID<T>())
#include <QtWidgets/qstyleplugin.h>
template <> constexpr const char *qobject_interface_iid<QStylePlugin *>() { return QStyleFactoryInterface_iid; }

#endif // QTJAMBIWIDGETS_HASHES_H
#endif // defined __cplusplus
