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

#ifndef CONTAINERACCESS_EXPORT_LIST_H
#define CONTAINERACCESS_EXPORT_LIST_H

#include "containeraccess_sequential.h"
#include "qtjambi_cast_arithmetic.h"
#include "qtjambi_cast_template1.h"

namespace QtJambiPrivate{
template<typename T>
struct QListExport{};
} // namespace QtJambiPrivate

extern template QTJAMBI_EXPORT QListAccess<unsigned char>* QListAccess<unsigned char>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<const unsigned int>* QSpanAccess<const unsigned int>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<unsigned int>* QListAccess<unsigned int>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<bool>* QSpanAccess<bool>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const bool>* QSpanAccess<const bool>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<bool>* QListAccess<bool>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<qint16>* QSpanAccess<qint16>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const qint16>* QSpanAccess<const qint16>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<qint16>* QListAccess<qint16>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<qint32>* QSpanAccess<qint32>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const qint32>* QSpanAccess<const qint32>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<qint32>* QListAccess<qint32>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<qint64>* QSpanAccess<qint64>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const qint64>* QSpanAccess<const qint64>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<qint64>* QListAccess<qint64>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<const double>* QSpanAccess<const double>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<double>* QListAccess<double>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<double>* QSpanAccess<double>::newInstance();

extern template QTJAMBI_EXPORT QSpanAccess<float>* QSpanAccess<float>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const float>* QSpanAccess<const float>::newInstance();
extern template QTJAMBI_EXPORT QListAccess<float>* QListAccess<float>::newInstance();

#ifdef QCHAR_H
extern template QTJAMBI_EXPORT QSpanAccess<QChar>* QSpanAccess<QChar>::newInstance();
extern template QTJAMBI_EXPORT QSpanAccess<const QChar>* QSpanAccess<const QChar>::newInstance();
#endif

#endif // CONTAINERACCESS_EXPORT_LIST_H
