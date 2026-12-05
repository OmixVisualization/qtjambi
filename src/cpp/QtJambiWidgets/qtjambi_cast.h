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

#ifndef QTJAMBIWIDGETS_CAST_H
#define QTJAMBIWIDGETS_CAST_H

#include <QtJambiGui/Cast>
#include "global.h"


#if defined(QLAYOUT_H)
extern template QTJAMBIWIDGETS_EXPORT QLayout * qtjambi_cast<QLayout *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QLayout * &>(JNIEnv *,QLayout * &);
#endif
#if defined(QSTYLEOPTION_H)
extern template QTJAMBIWIDGETS_EXPORT QStyleOptionGraphicsItem * qtjambi_cast<QStyleOptionGraphicsItem *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QStyleOptionFrame * &>(JNIEnv *,QStyleOptionFrame * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QStyleOptionGraphicsItem const * &>(JNIEnv *,QStyleOptionGraphicsItem const * &);
#endif
#if defined(QWIDGET_H)
extern template QTJAMBIWIDGETS_EXPORT QWidget * qtjambi_cast<QWidget *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIWIDGETS_EXPORT QWidget * qtjambi_cast<QWidget *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QWidget * &>(JNIEnv *,QWidget * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QWidget * const &>(JNIEnv *,QtJambiScope &,QWidget * const &);
#endif
#if defined(QGRAPHICSITEM_H) && QT_CONFIG(graphicsview)
extern template QTJAMBIWIDGETS_EXPORT QGraphicsItem * qtjambi_cast<QGraphicsItem *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem * &>(JNIEnv *,QGraphicsItem * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem const * &>(JNIEnv *,QGraphicsItem const * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem::Extension &>(JNIEnv *,QGraphicsItem::Extension &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem::GraphicsItemChange &>(JNIEnv *,QGraphicsItem::GraphicsItemChange &);
#endif
#if defined(QGRAPHICSSCENEEVENT_H) && QT_CONFIG(graphicsview)
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneContextMenuEvent * &>(JNIEnv *,QGraphicsSceneContextMenuEvent * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneDragDropEvent * &>(JNIEnv *,QGraphicsSceneDragDropEvent * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneHoverEvent * &>(JNIEnv *,QGraphicsSceneHoverEvent * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneMouseEvent * &>(JNIEnv *,QGraphicsSceneMouseEvent * &);
extern template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneWheelEvent * &>(JNIEnv *,QGraphicsSceneWheelEvent * &);
#endif
#if defined(QLIST_H) && defined(QWIDGET_H)
extern template QTJAMBIWIDGETS_EXPORT QList<QWidget *> const & qtjambi_cast<QList<QWidget *> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
#endif

#endif // QTJAMBIWIDGETS_CAST_H
