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

#ifndef UTILS_P_H
#define UTILS_P_H

#include <QtTaskTree/QTaskTree>
#include <QtCore/QVariant>
#include <QtCore/QVariant>
#include <QtCore/QBitArray>
#include <QtCore/QUuid>
#include <QtCore/QJsonObject>
#include <QtCore/QCborMap>
#include <QtCore/QCborArray>
#include <QtCore/QPromise>
#include <QtCore/QPointer>
#include <QtJambi/Global>

#include <QtJambi/QtJambiAPI>
#include <QtJambi/ContainerAPI>
#include <QtJambi/FutureAPI>
#include <QtJambi/JObjectWrapper>
#include <QtJambi/JavaAPI>

namespace Java{
namespace QtTaskTree{
QTJAMBI_REPOSITORY_DECLARE_CLASS(Timeout,
                                 QTJAMBI_REPOSITORY_DECLARE_CONSTRUCTOR()
                                 QTJAMBI_REPOSITORY_DECLARE_LONG_WRITABLE_FIELD(__qt_directLink))
QTJAMBI_REPOSITORY_DECLARE_CLASS(Storage$ActiveStorage,
                                 QTJAMBI_REPOSITORY_DECLARE_CONSTRUCTOR())
}
}

std::initializer_list<QtTaskTree::GroupItem> convertGroupItems(JNIEnv* env, jobjectArray array);
void createGroupItem(void* placement);
QtTaskTree::ExecutableItem executableItem();
void createExecutableItem(void* placement);
QObject* taskOfQProcessTask(void *taskAdapter);
QObject* taskOfQTaskTreeTask(void *taskAdapter);
QObject* taskOfQBarrierTask(void *taskAdapter);

namespace QtTaskTree{

struct Container{
    void* list;
    AbstractListAccess* access;
    Container(const void* _list, AbstractListAccess* _access);
    ~Container();
    size_t size() const;
    const QMetaType& elementMetaType() const;
    void* at(qsizetype i);
    jobject at(JNIEnv* env, jint i);
};

template <>
class ListIterator<QVariant> final : public Iterator
{
public:
    explicit ListIterator(const QPair<const void*,AbstractListAccess*>& info);
    QVariant operator*() const;
    jobject value(JNIEnv* env) const;
private:
    ListIterator(const std::shared_ptr<Container>& container);
    std::shared_ptr<Container> m_container;
};

inline jobject getValue(JNIEnv* env, const QtTaskTree::ListIterator<QVariant> *iterator){
    return iterator->value(env);
}

template <>
class QDefaultTaskAdapter<JObjectWrapper>
{
    JObjectWrapper m_adapter;
public:
    QDefaultTaskAdapter(JNIEnv* env, jobject adapter);
    void operator()(JObjectWrapper *task, QTaskInterface *iface) const;
};

template <>
class QCustomTask<JObjectWrapper> final : public ExecutableItem
{
public:
    using Task = JObjectWrapper;
    using Adapter = QDefaultTaskAdapter<JObjectWrapper>;
    using TaskSetupHandler = std::function<SetupResult(Task &)>;
    using TaskDoneHandler = std::function<DoneResult(const Task &, DoneWith)>;

    template <typename SetupHandler, typename DoneHandler>
    explicit QCustomTask(JNIEnv* env, jobject taskFactory, jobject adapterFactory,
                         SetupHandler &&setup,
                         DoneHandler &&done,
                         CallDone callDone)
        : ExecutableItem(TaskHandler{taskAdapterConstructor(env, taskFactory, adapterFactory),
#if QT_VERSION < QT_VERSION_CHECK(6,12,0)
                                     &taskAdapterDestructor,
#endif
                                     &taskAdapterStarter,
                                     wrapSetup(std::forward<SetupHandler>(setup)),
                                     wrapDone(std::forward<DoneHandler>(done)),
                                     callDone})
    {}

    struct TaskAdapter {
        TaskAdapter(JNIEnv* env, jobject task, jobject adapter);
        std::unique_ptr<Task> task;
        QPointer<QObject> object;
        Adapter adapter;
    };
private:
    friend class When;

#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
    static TaskAdapterCreator taskAdapterConstructor(JNIEnv* env, jobject taskFactory, jobject adapterFactory);
#else
    static TaskAdapterConstructor taskAdapterConstructor(JNIEnv* env, jobject taskFactory, jobject adapterFactory);
    static void taskAdapterDestructor(TaskAdapterPtr voidAdapter);
#endif
    static void taskAdapterStarter(TaskAdapterPtr voidAdapter, QTaskInterface *iface);

    template <typename Handler>
    static TaskAdapterSetupHandler wrapSetup(Handler &&handler) {
        if constexpr (std::is_same_v<std::decay_t<Handler>, TaskSetupHandler>) {
            if (!handler)
                return {}; // User passed {} for the setup handler.
        }
        return [handler = std::forward<Handler>(handler)](TaskAdapterPtr voidAdapter) {
            Task *task = static_cast<TaskAdapter *>(voidAdapter)->task.get();
            return std::invoke(handler, *task);
        };
    }

    template <typename Handler>
    static TaskAdapterDoneHandler wrapDone(Handler &&handler) {
        if constexpr (std::is_same_v<std::decay_t<Handler>, TaskDoneHandler>) {
            if (!handler)
                return {}; // User passed {} for the done handler.
        }
        return [handler = std::forward<Handler>(handler)](TaskAdapterPtr voidAdapter,
                                                          DoneWith result) {
            Task *task = static_cast<TaskAdapter *>(voidAdapter)->task.get();
            return std::invoke(handler, *task, result);
        };
    }
};

template <>
class Storage<QVariant> final : public StorageBase
{
public:
    Storage(JNIEnv* env, jclass structType, jobject supplier);
    QVariant *activeStorage() const;
    const JObjectWrapper& structType() const;
private:
#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
#else
    static StorageConstructor ctor(JNIEnv* env, jobject supplier);
    static StorageDestructor dtor();
#endif
    JObjectWrapper m_structType;
};
} // namespace QtTaskTree

template <>
struct std::hash<QVariant> {
    size_t _Do_hash(const QVariant& value) const noexcept;
    inline size_t operator()(const QVariant& value) const noexcept {
        return _Do_hash(value);
    }
};

namespace QtTaskTree{
class GroupItemPrivate{
public:
    using TaskHandler = GroupItem::TaskHandler;
    template <typename Task, typename Adapter, typename Deleter>
    static QtTaskTree::GroupItemPrivate::TaskHandler taskHandler(const QtTaskTree::QCustomTask<Task, Adapter, Deleter> &task){
        return task.taskHandler();
    }
};
}

QtTaskTree::ExecutableItem executableItem(const QtTaskTree::GroupItemPrivate::TaskHandler& h);

#endif // UTILS_P_H
