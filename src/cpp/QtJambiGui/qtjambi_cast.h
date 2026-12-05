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

#ifndef QTJAMBIGUI_CAST_H
#define QTJAMBIGUI_CAST_H

#include <QtJambiCore/Cast>
#include "global.h"


#if defined(QBRUSH_H)
extern template QTJAMBIGUI_EXPORT QBrush const & qtjambi_cast<QBrush const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QBrush const & qtjambi_cast<QBrush const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QLinearGradient const & qtjambi_cast<QLinearGradient const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QLinearGradient const & qtjambi_cast<QLinearGradient const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QLinearGradient qtjambi_cast<QLinearGradient,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QBrush>(JNIEnv *,QBrush &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QBrush const &>(JNIEnv *,QBrush const &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QLinearGradient>(JNIEnv *,QLinearGradient &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QLinearGradient const &>(JNIEnv *,QLinearGradient const &);
#endif
#if defined(QCOLOR_H)
extern template QTJAMBIGUI_EXPORT QColor const & qtjambi_cast<QColor const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QColor const & qtjambi_cast<QColor const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QColor qtjambi_cast<QColor,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QColor qtjambi_cast<QColor,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor>(JNIEnv *,QColor &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor const >(JNIEnv *,QColor const &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QColor const &>(JNIEnv *,QColor const &);
#endif
#if defined(QCURSOR_H)
extern template QTJAMBIGUI_EXPORT QCursor const & qtjambi_cast<QCursor const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QCursor>(JNIEnv *,QCursor &&);
#endif
#if defined(QEVENTPOINT_H)
extern template QTJAMBIGUI_EXPORT QEventPoint qtjambi_cast<QEventPoint,jobject &>(JNIEnv *,jobject &);
#endif
#if defined(QEVENT_H)
extern template QTJAMBIGUI_EXPORT QCloseEvent * qtjambi_cast<QCloseEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QExposeEvent * qtjambi_cast<QExposeEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QFocusEvent * qtjambi_cast<QFocusEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QHideEvent * qtjambi_cast<QHideEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QKeyEvent * qtjambi_cast<QKeyEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QMouseEvent * qtjambi_cast<QMouseEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QMoveEvent * qtjambi_cast<QMoveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPaintEvent * qtjambi_cast<QPaintEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QResizeEvent * qtjambi_cast<QResizeEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QShowEvent * qtjambi_cast<QShowEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QTouchEvent * qtjambi_cast<QTouchEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QCloseEvent * &>(JNIEnv *,QCloseEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QEnterEvent * &>(JNIEnv *,QEnterEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QExposeEvent * &>(JNIEnv *,QExposeEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFocusEvent * &>(JNIEnv *,QFocusEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QHideEvent * &>(JNIEnv *,QHideEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QHoverEvent * &>(JNIEnv *,QHoverEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QKeyEvent * &>(JNIEnv *,QKeyEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMouseEvent * &>(JNIEnv *,QMouseEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMoveEvent * &>(JNIEnv *,QMoveEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintEvent * &>(JNIEnv *,QPaintEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QResizeEvent * &>(JNIEnv *,QResizeEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QShowEvent * &>(JNIEnv *,QShowEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTouchEvent * &>(JNIEnv *,QTouchEvent * &);
#endif
#if defined(QFONTMETRICS_H)
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFontMetrics const &>(JNIEnv *,QFontMetrics const &);
#endif
#if defined(QFONT_H)
extern template QTJAMBIGUI_EXPORT QFont const & qtjambi_cast<QFont const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QFont const & qtjambi_cast<QFont const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFont>(JNIEnv *,QFont &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QFont const &>(JNIEnv *,QFont const &);
#endif
#if defined(QGENERICMATRIX_H)
extern template QTJAMBIGUI_EXPORT QGenericMatrix<3,3,float> const & qtjambi_cast<QGenericMatrix<3,3,float> const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QGenericMatrix<3,3,float> >(JNIEnv *,QGenericMatrix<3,3,float> &&);
#endif
#if defined(QICON_H)
extern template QTJAMBIGUI_EXPORT QIcon const & qtjambi_cast<QIcon const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QIcon const & qtjambi_cast<QIcon const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QIcon qtjambi_cast<QIcon,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon>(JNIEnv *,QIcon &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon const &>(JNIEnv *,QIcon const &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QIcon::Mode &>(JNIEnv *,QIcon::Mode &);
#endif
#if defined(QIMAGE_H)
extern template QTJAMBIGUI_EXPORT QImage const & qtjambi_cast<QImage const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QImage const & qtjambi_cast<QImage const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QImage::Format qtjambi_cast<QImage::Format,int &>(JNIEnv *,int &);
extern template QTJAMBIGUI_EXPORT QImage::Format qtjambi_cast<QImage::Format,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage>(JNIEnv *,QImage &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage const &>(JNIEnv *,QImage const &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QImage::Format const &>(JNIEnv *,QImage::Format const &);
#endif
#if defined(QPAGELAYOUT_H)
extern template QTJAMBIGUI_EXPORT QPageLayout const & qtjambi_cast<QPageLayout const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QPAGERANGES_H)
extern template QTJAMBIGUI_EXPORT QPageRanges const & qtjambi_cast<QPageRanges const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QPAINTDEVICE_H)
extern template QTJAMBIGUI_EXPORT QPaintDevice * qtjambi_cast<QPaintDevice *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPaintDevice * qtjambi_cast<QPaintDevice *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QPaintDevice::PaintDeviceMetric qtjambi_cast<QPaintDevice::PaintDeviceMetric,int &>(JNIEnv *,int &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintDevice * &>(JNIEnv *,QPaintDevice * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintDevice::PaintDeviceMetric &>(JNIEnv *,QPaintDevice::PaintDeviceMetric &);
#endif
#if defined(QPAINTENGINE_H)
extern template QTJAMBIGUI_EXPORT QPaintEngine * qtjambi_cast<QPaintEngine *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPaintEngine * &>(JNIEnv *,QPaintEngine * &);
#endif
#if defined(QPAINTERPATH_H)
extern template QTJAMBIGUI_EXPORT QPainterPath const & qtjambi_cast<QPainterPath const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPainterPath qtjambi_cast<QPainterPath,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainterPath>(JNIEnv *,QPainterPath &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainterPath const &>(JNIEnv *,QPainterPath const &);
#endif
#if defined(QPAINTER_H)
extern template QTJAMBIGUI_EXPORT QPainter * qtjambi_cast<QPainter *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPainter * qtjambi_cast<QPainter *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPainter * &>(JNIEnv *,QPainter * &);
#endif
#if defined(QPALETTE_H)
extern template QTJAMBIGUI_EXPORT QPalette & qtjambi_cast<QPalette &,QtJambiNativeID &>(JNIEnv *,QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPalette qtjambi_cast<QPalette,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette>(JNIEnv *,QPalette &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette *>(JNIEnv *,QPalette * &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette const &>(JNIEnv *,QPalette const &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPalette::ColorRole &>(JNIEnv *,QPalette::ColorRole &);
#endif
#if defined(QPEN_H)
extern template QTJAMBIGUI_EXPORT QPen const & qtjambi_cast<QPen const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPen>(JNIEnv *,QPen &&);
#endif
#if defined(QPIXMAP_H)
extern template QTJAMBIGUI_EXPORT QPixmap const & qtjambi_cast<QPixmap const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QPixmap qtjambi_cast<QPixmap,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPixmap>(JNIEnv *,QPixmap &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPixmap const &>(JNIEnv *,QPixmap const &);
#endif
#if defined(QPOLYGON_H)
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QPolygonF>(JNIEnv *,QPolygonF &&);
#endif
#if defined(QSCREEN_H)
extern template QTJAMBIGUI_EXPORT QScreen * qtjambi_cast<QScreen *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QScreen * qtjambi_cast<QScreen *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QScreen * &>(JNIEnv *,QScreen * &);
#endif
#if defined(QSURFACEFORMAT_H)
extern template QTJAMBIGUI_EXPORT QSurfaceFormat const & qtjambi_cast<QSurfaceFormat const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QSurfaceFormat qtjambi_cast<QSurfaceFormat,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QSurfaceFormat>(JNIEnv *,QSurfaceFormat &&);
#endif
#if defined(QSURFACE_H)
extern template QTJAMBIGUI_EXPORT QSurface::SurfaceType qtjambi_cast<QSurface::SurfaceType,jobject &>(JNIEnv *,jobject &);
#endif
#if defined(QTEXTDOCUMENT_H)
extern template QTJAMBIGUI_EXPORT QTextDocument * qtjambi_cast<QTextDocument *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTextDocument * &>(JNIEnv *,QTextDocument * &);
#endif
#if defined(QTRANSFORM_H)
extern template QTJAMBIGUI_EXPORT QTransform const & qtjambi_cast<QTransform const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTransform>(JNIEnv *,QTransform &&);
#endif
#if defined(QWINDOW_H)
extern template QTJAMBIGUI_EXPORT QWindow * qtjambi_cast<QWindow *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QWindow * qtjambi_cast<QWindow *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWindow * &>(JNIEnv *,QWindow * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWindow * const &>(JNIEnv *,QWindow * const &);
#endif
#if defined(QACCESSIBLE_H) && QT_CONFIG(accessibility)
extern template QTJAMBIGUI_EXPORT QAccessibleInterface * qtjambi_cast<QAccessibleInterface *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QAccessibleInterface * &>(JNIEnv *,QAccessibleInterface * &);
#endif
#if defined(QACTIONGROUP_H) && QT_CONFIG(action)
extern template QTJAMBIGUI_EXPORT QActionGroup * qtjambi_cast<QActionGroup *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QActionGroup * &>(JNIEnv *,QActionGroup * &);
#endif
#if defined(QACTION_H) && QT_CONFIG(action)
extern template QTJAMBIGUI_EXPORT QAction * qtjambi_cast<QAction *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QAction * qtjambi_cast<QAction *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QAction * &>(JNIEnv *,QAction * &);
#endif
#if defined(QBRUSH_H) && defined(QLIST_H)
extern template QTJAMBIGUI_EXPORT QList<QLinearGradient> & qtjambi_cast<QList<QLinearGradient> &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
extern template QTJAMBIGUI_EXPORT QList<QLinearGradient> const & qtjambi_cast<QList<QLinearGradient> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QLinearGradient> >(JNIEnv *,QList<QLinearGradient> &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QLinearGradient> const &>(JNIEnv *,QList<QLinearGradient> const &);
#endif
#if defined(QCOLOR_H) && defined(QLIST_H)
extern template QTJAMBIGUI_EXPORT QList<QColor> & qtjambi_cast<QList<QColor> &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
extern template QTJAMBIGUI_EXPORT QList<QColor> const & qtjambi_cast<QList<QColor> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QColor> >(JNIEnv *,QList<QColor> &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QColor> const &>(JNIEnv *,QList<QColor> const &);
#endif
#if defined(QEVENT_H) && !defined(QT_NO_CONTEXTMENU)
extern template QTJAMBIGUI_EXPORT QContextMenuEvent * qtjambi_cast<QContextMenuEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QContextMenuEvent * &>(JNIEnv *,QContextMenuEvent * &);
#endif
#if defined(QEVENT_H) && !defined(QT_NO_INPUTMETHOD)
extern template QTJAMBIGUI_EXPORT QInputMethodEvent * qtjambi_cast<QInputMethodEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QInputMethodEvent * &>(JNIEnv *,QInputMethodEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(action)
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QActionEvent * &>(JNIEnv *,QActionEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(draganddrop)
extern template QTJAMBIGUI_EXPORT QDragEnterEvent * qtjambi_cast<QDragEnterEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QDragLeaveEvent * qtjambi_cast<QDragLeaveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QDragMoveEvent * qtjambi_cast<QDragMoveEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QDropEvent * qtjambi_cast<QDropEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragEnterEvent * &>(JNIEnv *,QDragEnterEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragLeaveEvent * &>(JNIEnv *,QDragLeaveEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDragMoveEvent * &>(JNIEnv *,QDragMoveEvent * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QDropEvent * &>(JNIEnv *,QDropEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(tabletevent)
extern template QTJAMBIGUI_EXPORT QTabletEvent * qtjambi_cast<QTabletEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QTabletEvent * &>(JNIEnv *,QTabletEvent * &);
#endif
#if defined(QEVENT_H) && QT_CONFIG(wheelevent)
extern template QTJAMBIGUI_EXPORT QWheelEvent * qtjambi_cast<QWheelEvent *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QWheelEvent * &>(JNIEnv *,QWheelEvent * &);
#endif
#if defined(QIMAGE_H) && defined(QLIST_H)
extern template QTJAMBIGUI_EXPORT QList<QImage *> const & qtjambi_cast<QList<QImage *> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
#endif
#if defined(QKEYSEQUENCE_H) && QT_CONFIG(shortcut)
extern template QTJAMBIGUI_EXPORT QKeySequence const & qtjambi_cast<QKeySequence const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QMATRIX4X4_H) && !defined(QT_NO_MATRIX4X4)
extern template QTJAMBIGUI_EXPORT QMatrix4x4 * qtjambi_cast<QMatrix4x4 *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QMatrix4x4 const & qtjambi_cast<QMatrix4x4 const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QMatrix4x4 const & qtjambi_cast<QMatrix4x4 const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4>(JNIEnv *,QMatrix4x4 &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4 * &>(JNIEnv *,QMatrix4x4 * &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QMatrix4x4 const &>(JNIEnv *,QMatrix4x4 const &);
#endif
#if defined(QOPENGLCONTEXT_H) && !defined(QT_NO_OPENGL)
extern template QTJAMBIGUI_EXPORT QOpenGLContext * qtjambi_cast<QOpenGLContext *,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QOpenGLContext * &>(JNIEnv *,QOpenGLContext * &);
#endif
#if defined(QQUATERNION_H) && !defined(QT_NO_QUATERNION)
extern template QTJAMBIGUI_EXPORT QQuaternion const & qtjambi_cast<QQuaternion const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QQuaternion const & qtjambi_cast<QQuaternion const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QQuaternion qtjambi_cast<QQuaternion,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion>(JNIEnv *,QQuaternion &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion const >(JNIEnv *,QQuaternion const &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QQuaternion const &>(JNIEnv *,QQuaternion const &);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR2D)
extern template QTJAMBIGUI_EXPORT QVector2D qtjambi_cast<QVector2D,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QVector2D qtjambi_cast<QVector2D,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector2D>(JNIEnv *,QVector2D &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector2D const >(JNIEnv *,QVector2D const &&);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR3D)
extern template QTJAMBIGUI_EXPORT QVector3D const & qtjambi_cast<QVector3D const &,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QVector3D const & qtjambi_cast<QVector3D const &,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT QVector3D qtjambi_cast<QVector3D,QtJambiNativeID &>(QtJambiNativeID &);
extern template QTJAMBIGUI_EXPORT QVector3D qtjambi_cast<QVector3D,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D>(JNIEnv *,QVector3D &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D const >(JNIEnv *,QVector3D const &&);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QVector3D const &>(JNIEnv *,QVector3D const &);
#endif
#if defined(QVECTORND_H) && !defined(QT_NO_VECTOR4D)
extern template QTJAMBIGUI_EXPORT QVector4D const & qtjambi_cast<QVector4D const &,QtJambiNativeID &>(QtJambiNativeID &);
#endif
#if defined(QACTION_H) && defined(QLIST_H) && QT_CONFIG(action)
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QList<QAction *> >(JNIEnv *,QList<QAction *> &&);
#endif
#if defined(QUNDOSTACK_H) && QT_CONFIG(undocommand) && QT_CONFIG(undostack)
extern template QTJAMBIGUI_EXPORT QUndoStack * qtjambi_cast<QUndoStack *,jobject &>(JNIEnv *,jobject &);
extern template QTJAMBIGUI_EXPORT jobject qtjambi_cast<jobject,QUndoStack * &>(JNIEnv *,QUndoStack * &);
#endif

#endif // QTJAMBIGUI_CAST_H
