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

#include <QtJambi/Global>
#include <QtCore/QObject>
#include <QtCore/QMutex>
#include <QtCore/private/qobject_p.h>
#include <QtWidgets/QtWidgets>

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define QBACKINGSTORERHISUPPORT_P_H
#endif

#include <QtWidgets/private/qwidget_p.h>
#include <QtJambi/QtJambiAPI>
#include <QtJambi/Template1Cast>
#include <QtJambi/ContainerCast>
#include <QtJambi/ArithmeticCast>
#include <QtJambi/ArrayCast>
#include <QtJambi/BufferCast>
#include <QtJambi/EnumCast>
#include <QtJambi/IteratorCast>
#include <QtJambi/SmartPointerCast>
#include <QtJambi/Template2Cast>
#include <QtJambi/Template3Cast>
#include <QtJambi/Template4Cast>
#include <QtJambi/Template5Cast>
#include <QtJambi/TimeCast>
#include <QtJambi/ModelCast>
#include <QtJambi/QList>
#include <QtJambi/QMap>
#include <QtJambi/QHash>
#include <QtJambi/QSet>
#include <QtJambi/QPair>
#include <QtJambi/QMultiMap>
#include <QtJambi/QMultiHash>
#include <QtJambi/QSpan>
#include <QtJambi/QStringList>
#include <QtJambi/QByteArrayList>
#include <QtJambi/QVariantList>
#include <QtJambi/QObjectList>
#include <QtJambi/CoreAPI>
#include <QtWidgets/private/qlayout_p.h>
#include "utils_p.h"
#include "qtjambi_cast.h"

namespace{

// Layout items created by QLayoutPrivate's factories while QtJambi is loaded.
// They report their deletion, so their Java wrappers are invalidated when a layout deletes them.
class QtJambiWidgetItem final : public QWidgetItemV2{
public:
    explicit QtJambiWidgetItem(QWidget* widget) : QWidgetItemV2(widget){
        CoreAPI::registerDeletionReportingObject(static_cast<QLayoutItem*>(this));
    }
    ~QtJambiWidgetItem() override{
        CoreAPI::reportDeletion(static_cast<QLayoutItem*>(this));
    }
};

class QtJambiSpacerItem final : public QSpacerItem{
public:
    QtJambiSpacerItem(int w, int h, QSizePolicy::Policy hPolicy, QSizePolicy::Policy vPolicy) : QSpacerItem(w, h, hPolicy, vPolicy){
        CoreAPI::registerDeletionReportingObject(static_cast<QLayoutItem*>(this));
    }
    ~QtJambiSpacerItem() override{
        CoreAPI::reportDeletion(static_cast<QLayoutItem*>(this));
    }
};

// Factories installed before QtJambi (e.g. by Qt Designer) keep precedence.
QLayoutPrivate::QWidgetItemFactoryMethod previousWidgetItemFactoryMethod = nullptr;
QLayoutPrivate::QSpacerItemFactoryMethod previousSpacerItemFactoryMethod = nullptr;

QWidgetItem* createWidgetItem(const QLayout *layout, QWidget *widget){
    if(previousWidgetItemFactoryMethod){
        if(QWidgetItem* item = previousWidgetItemFactoryMethod(layout, widget))
            return item;
    }
    return new QtJambiWidgetItem(widget);
}

QSpacerItem* createSpacerItem(const QLayout *layout, int w, int h, QSizePolicy::Policy hPolicy, QSizePolicy::Policy vPolicy){
    if(previousSpacerItemFactoryMethod){
        if(QSpacerItem* item = previousSpacerItemFactoryMethod(layout, w, h, hPolicy, vPolicy))
            return item;
    }
    return new QtJambiSpacerItem(w, h, hPolicy, vPolicy);
}

// Child of QToolBar's layout holding the items declared as deletion reporting.
// The layout's destructor deletes its items before its children: the tracker reports their deletion afterwards.
class ToolBarItemTracker final : public QObject{
public:
    explicit ToolBarItemTracker(QLayout* layout) : QObject(layout){}
    ~ToolBarItemTracker() override{
        for(QLayoutItem* item : std::as_const(m_items))
            CoreAPI::reportDeletion(item);
    }
    static ToolBarItemTracker* find(const QLayout* layout){
        for(QObject* child : layout->children()){
            if(ToolBarItemTracker* tracker = dynamic_cast<ToolBarItemTracker*>(child))
                return tracker;
        }
        return nullptr;
    }
    QSet<QLayoutItem*> m_items;
};

bool isToolBarLayout(const QLayout* layout){
    if(layout){
        if(QToolBar* toolBar = qobject_cast<QToolBar*>(layout->parentWidget()))
            return toolBar->layout()==layout;
    }
    return false;
}

// QToolBar deletes the item of a removed action in its actionEvent (delete layout->takeAt(index)).
// The item (QToolBarItem) is created by the private QToolBarLayout and does not report its deletion.
// Report it (tracked item) or invalidate the wrapper bound to the layout before the event is delivered.
bool toolBarActionRemovedNotify(void **data){
    if(QEvent *event = reinterpret_cast<QEvent*>(data[1])){
        if(event->type()==QEvent::ActionRemoved){
            if(QToolBar* toolBar = qobject_cast<QToolBar*>(reinterpret_cast<QObject*>(data[0]))){
                if(QLayout* layout = toolBar->layout()){
                    if(QWidget* widget = toolBar->widgetForAction(static_cast<QActionEvent*>(event)->action())){
                        for(int i = 0, count = layout->count(); i<count; ++i){
                            QLayoutItem* item = layout->itemAt(i);
                            if(item && item->widget()==widget){
                                ToolBarItemTracker* tracker = ToolBarItemTracker::find(layout);
                                if(tracker && tracker->m_items.remove(item))
                                    CoreAPI::reportDeletion(item);
                                else
                                    CoreAPI::invalidateDependentObject(layout, item);
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

}

void trackToolBarItem(const QLayout* layout, QLayoutItem* item){
    if(item && !item->layout() && isToolBarLayout(layout)){
        ToolBarItemTracker* tracker = ToolBarItemTracker::find(layout);
        if(!tracker)
            tracker = new ToolBarItemTracker(const_cast<QLayout*>(layout));
        if(!tracker->m_items.contains(item)){
            tracker->m_items.insert(item);
            CoreAPI::registerDeletionReportingObject(item);
        }
    }
}

void untrackToolBarItem(const QLayout* layout, QLayoutItem* item){
    if(item && layout){
        if(ToolBarItemTracker* tracker = ToolBarItemTracker::find(layout)){
            if(tracker->m_items.remove(item))
                CoreAPI::unregisterDeletionReportingObject(item);
        }
    }
}

void initialize_meta_info_QtWidgets(){
    if(QLayoutPrivate::widgetItemFactoryMethod!=&createWidgetItem){
        previousWidgetItemFactoryMethod = QLayoutPrivate::widgetItemFactoryMethod;
        QLayoutPrivate::widgetItemFactoryMethod = &createWidgetItem;
    }
    if(QLayoutPrivate::spacerItemFactoryMethod!=&createSpacerItem){
        previousSpacerItemFactoryMethod = QLayoutPrivate::spacerItemFactoryMethod;
        QLayoutPrivate::spacerItemFactoryMethod = &createSpacerItem;
    }
    QInternal::unregisterCallback(QInternal::EventNotifyCallback, &toolBarActionRemovedNotify);
    QInternal::registerCallback(QInternal::EventNotifyCallback, &toolBarActionRemovedNotify);
}

namespace Java{
namespace QtWidgets{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QGraphicsItem$BlockedByModalPanelInfo,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(ZLio/qt/widgets/QGraphicsItem;)
)

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QFileDialog$Result,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Ljava/lang/Object;Ljava/lang/String;)
)

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QFormLayout$ItemInfo,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(ILio/qt/widgets/QFormLayout$ItemInfo;)
)

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QGridLayout$ItemInfo,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(IIII)
)

QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QSplitter$Range,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(II)
)
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/widgets,QStyle,
                                QTJAMBI_REPOSITORY_DEFINE_STATIC_METHOD(findSubControl,(II)Lio/qt/widgets/QStyle$SubControl;)
)
}
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_widgets_QWidgetItem_hasWidgetItemV2(JNIEnv *__jni_env, jobject, jobject wdg){
    jboolean result = false;
    QTJAMBI_TRY{
        const QWidget *widget = qtjambi_cast<const QWidget*>(__jni_env, wdg);
        if(widget){
            const QWidgetPrivate *wd = static_cast<const QWidgetPrivate *>(QObjectPrivate::get(widget));
            Q_ASSERT(wd);
            result = wd->widgetItem!=nullptr;
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

// QInputDialog::open(QObject * receiver, const char * member)
extern "C" JNIEXPORT void JNICALL Java_io_qt_widgets_QInputDialog_open(JNIEnv *__jni_env, jobject _this, jobject obj, jobject metaMethod){
    QTJAMBI_TRY{
#if QT_CONFIG(filedialog)
        QInputDialog *__qt_this = QtJambiAPI::convertJavaObjectToNative<QInputDialog>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QInputDialog::open(QObject * receiver, const char * member)", __qt_this)
        QObject *object = qtjambi_cast<QObject*>(__jni_env, obj);
        QtJambiAPI::checkNullPointer(__jni_env, object);
        QMetaMethod method = qtjambi_cast<QMetaMethod>(__jni_env, metaMethod);
        QByteArray signature;
        if(method.methodType()==QMetaMethod::Signal){
            signature += "2";
        }else{
            signature += "1";
        }
        signature += method.methodSignature();
        __qt_this->open(object, signature);
#else
        Q_UNUSED(_this)
        Q_UNUSED(options0)
        JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif // QT_CONFIG(colordialog)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}


// QFileDialog::open(QObject * receiver, const char * member)
extern "C" JNIEXPORT void JNICALL Java_io_qt_widgets_QFileDialog_open(JNIEnv *__jni_env, jobject _this, jobject obj, jobject metaMethod){
    QTJAMBI_TRY{
#if QT_CONFIG(filedialog)
        QFileDialog *__qt_this = QtJambiAPI::convertJavaObjectToNative<QFileDialog>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QFileDialog::open(QObject * receiver, const char * member)", __qt_this)
        QObject *object = qtjambi_cast<QObject*>(__jni_env, obj);
        QtJambiAPI::checkNullPointer(__jni_env, object);
        QMetaMethod method = qtjambi_cast<QMetaMethod>(__jni_env, metaMethod);
        QByteArray signature;
        if(method.methodType()==QMetaMethod::Signal){
            signature += "2";
        }else{
            signature += "1";
        }
        signature += method.methodSignature();
        __qt_this->open(object, signature);
#else
        Q_UNUSED(_this)
        Q_UNUSED(options0)
        JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif // QT_CONFIG(colordialog)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// QFontDialog::open(QObject * receiver, const char * member)
extern "C" JNIEXPORT void JNICALL Java_io_qt_widgets_QFontDialog_open(JNIEnv *__jni_env, jobject _this, jobject obj, jobject metaMethod){
    QTJAMBI_TRY{
#if QT_CONFIG(fontdialog)
        QFontDialog *__qt_this = QtJambiAPI::convertJavaObjectToNative<QFontDialog>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QFontDialog::open(QObject * receiver, const char * member)", __qt_this)
        QObject *object = qtjambi_cast<QObject*>(__jni_env, obj);
        QtJambiAPI::checkNullPointer(__jni_env, object);
        QMetaMethod method = qtjambi_cast<QMetaMethod>(__jni_env, metaMethod);
        QByteArray signature;
        if(method.methodType()==QMetaMethod::Signal){
            signature += "2";
        }else{
            signature += "1";
        }
        signature += method.methodSignature();
        __qt_this->open(object, signature);
#else
        Q_UNUSED(_this)
        Q_UNUSED(options0)
        JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif // QT_CONFIG(colordialog)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}


// QColorDialog::open(QObject * receiver, const char * member)
extern "C" JNIEXPORT void JNICALL Java_io_qt_widgets_QColorDialog_open(JNIEnv *__jni_env, jobject _this, jobject obj, jobject metaMethod){
    QTJAMBI_TRY{
#if QT_CONFIG(colordialog)
        QColorDialog *__qt_this = QtJambiAPI::convertJavaObjectToNative<QColorDialog>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QColorDialog::open(QObject * receiver, const char * member)", __qt_this)
        QObject *object = qtjambi_cast<QObject*>(__jni_env, obj);
        QtJambiAPI::checkNullPointer(__jni_env, object);
        QMetaMethod method = qtjambi_cast<QMetaMethod>(__jni_env, metaMethod);
        QByteArray signature;
        if(method.methodType()==QMetaMethod::Signal){
            signature += "2";
        }else{
            signature += "1";
        }
        signature += method.methodSignature();
        __qt_this->open(object, signature);
#else
        Q_UNUSED(_this)
        Q_UNUSED(options0)
        JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif // QT_CONFIG(colordialog)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

const QObject* getPointerOwner(const QGraphicsLayoutItem* __qt_this){
    if(__qt_this->graphicsItem()){
        return getPointerOwner(__qt_this->graphicsItem());
    }else if(__qt_this->parentLayoutItem()){
        return getPointerOwner(__qt_this->parentLayoutItem());
    }
    try{
        return dynamic_cast<const QObject*>(__qt_this);
    }catch(...){}
    return nullptr;
}

const QObject* getPointerOwner(const QGraphicsItem* __qt_this)
{
    if(__qt_this->toGraphicsObject()){
        return __qt_this->toGraphicsObject();
    }else if(__qt_this->scene()){
        return __qt_this->scene();
    }else if(__qt_this->parentObject()){
        return __qt_this->parentObject();
    }else if(__qt_this->parentItem()){
        return getPointerOwner(__qt_this->parentItem());
    }
    try{
        return dynamic_cast<const QObject*>(__qt_this);
    }catch(...){}
    return nullptr;
}

const QObject* ownerOrApp(const QObject* obj){
    if(obj && QApplication::instance())
        obj = QApplication::instance();
    return obj;
}

const QObject* getPointerOwner(const QTreeWidgetItemIterator* iter)
{
    struct TreeWidgetItemIteratorPrivate{
        int m_currentIndex;
        QObject *m_model;
    };

    struct TreeWidgetItemIterator{
        QScopedPointer<TreeWidgetItemIteratorPrivate> d_ptr;
    };
    const TreeWidgetItemIteratorPrivate* p = reinterpret_cast<const TreeWidgetItemIterator*>(iter)->d_ptr.get();
    return ownerOrApp(p->m_model);
}

const QObject* getPointerOwner(const QTreeWidgetItem* item)
{
    return ownerOrApp(item->treeWidget());
}

const QObject* getPointerOwner(const QListWidgetItem* item)
{
    return ownerOrApp(item->listWidget());
}

const QObject* getPointerOwner(const QTableWidgetItem* item)
{
    return ownerOrApp(item->tableWidget());
}


#if defined(QLAYOUT_H)
template QTJAMBIWIDGETS_EXPORT QLayout * qtjambi_cast<QLayout *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QLayout * &>(JNIEnv *,QLayout * &);
#endif
#if defined(QSTYLEOPTION_H)
template QTJAMBIWIDGETS_EXPORT QStyleOptionGraphicsItem * qtjambi_cast<QStyleOptionGraphicsItem *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QStyleOptionFrame * &>(JNIEnv *,QStyleOptionFrame * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QStyleOptionGraphicsItem const * &>(JNIEnv *,QStyleOptionGraphicsItem const * &);
#endif
#if defined(QWIDGET_H)
template QTJAMBIWIDGETS_EXPORT QWidget * qtjambi_cast<QWidget *,QtJambiNativeID &>(QtJambiNativeID &);
template QTJAMBIWIDGETS_EXPORT QWidget * qtjambi_cast<QWidget *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QWidget * &>(JNIEnv *,QWidget * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QWidget * const &>(JNIEnv *,QtJambiScope &,QWidget * const &);
#endif
#if defined(QGRAPHICSITEM_H) && QT_CONFIG(graphicsview)
template QTJAMBIWIDGETS_EXPORT QGraphicsItem * qtjambi_cast<QGraphicsItem *,jobject &>(JNIEnv *,jobject &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem * &>(JNIEnv *,QGraphicsItem * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem const * &>(JNIEnv *,QGraphicsItem const * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem::Extension &>(JNIEnv *,QGraphicsItem::Extension &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsItem::GraphicsItemChange &>(JNIEnv *,QGraphicsItem::GraphicsItemChange &);
#endif
#if defined(QGRAPHICSSCENEEVENT_H) && QT_CONFIG(graphicsview)
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneContextMenuEvent * &>(JNIEnv *,QGraphicsSceneContextMenuEvent * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneDragDropEvent * &>(JNIEnv *,QGraphicsSceneDragDropEvent * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneHoverEvent * &>(JNIEnv *,QGraphicsSceneHoverEvent * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneMouseEvent * &>(JNIEnv *,QGraphicsSceneMouseEvent * &);
template QTJAMBIWIDGETS_EXPORT jobject qtjambi_cast<jobject,QGraphicsSceneWheelEvent * &>(JNIEnv *,QGraphicsSceneWheelEvent * &);
#endif
#if defined(QLIST_H) && defined(QWIDGET_H)
template QTJAMBIWIDGETS_EXPORT QList<QWidget *> const & qtjambi_cast<QList<QWidget *> const &,jobject &>(JNIEnv *,QtJambiScope &,jobject &);
#endif
