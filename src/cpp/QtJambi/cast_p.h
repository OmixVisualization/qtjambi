/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of Qt Jambi.
**
** ** $BEGIN_LICENSE$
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

#ifndef CAST_P_H
#define CAST_P_H

#include "qtjambi_cast.h"

// Casts, die nur QtJambi selbst verwendet (in mehreren cpp-Dateien).
// Sie werden in cast.cpp ohne Export instanziiert.

extern template jobject qtjambi_cast<jobject,const char16_t&>(JNIEnv *, const char16_t&);
extern template jobject qtjambi_cast<jobject,const char32_t&>(JNIEnv *, const char32_t&);
extern template jobject qtjambi_cast<jobject,qint8&>(JNIEnv *, qint8&);
extern template jobject qtjambi_cast<jobject,qint16&>(JNIEnv *, qint16&);
extern template jobject qtjambi_cast<jobject,char16_t&>(JNIEnv *, char16_t&);
extern template jobject qtjambi_cast<jobject,char32_t&>(JNIEnv *, char32_t&);
extern template jobject qtjambi_cast<jobject,qint8>(JNIEnv *, qint8&&);
extern template jobject qtjambi_cast<jobject,QChar>(JNIEnv *, QChar&&);
extern template jobject qtjambi_cast<jobject,char16_t>(JNIEnv *, char16_t&&);
extern template jobject qtjambi_cast<jobject,char32_t>(JNIEnv *, char32_t&&);

#ifdef QTJAMBI_CAST_MODEL_H
extern template jobject qtjambi_cast<jobject,QModelIndex&>(JNIEnv *, QModelIndex&);
#endif


#endif // CAST_P_H
