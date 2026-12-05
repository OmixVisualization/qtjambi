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

#include "utils_p.h"
#include <QtCore/QtGlobal>
#include <QtTaskTree/QTaskTree>
#include <QtTaskTree/QBarrier>
#include <QtTaskTree/QThreadFunction>
#include <QtTaskTree/qprocesstask.h>
#include <QtCore/QList>
#include <QtCore/QVariant>

#include <QtJambi/RegistryAPI>
#include <QtJambi/TimeCast>
#include <QtJambi/Template1Cast>
#include <QtJambi/Template2Cast>
#include <QtJambi/Template3Cast>
#include <QtJambi/ContainerCast>
#include <QtJambiCore/Cast>

inline void containerDisposer(AbstractContainerAccess* _access){
    if(_access)
        _access->dispose();
}

QtTaskTree::QCustomTask<JObjectWrapper>::TaskAdapter::TaskAdapter(JNIEnv* env, jobject task, jobject adapter)
    : task(new Task(env, task)), adapter(env, adapter)
{
    if(Java::QtCore::QObject::isInstanceOf(env, task)){
        object = QtJambiAPI::convertJavaObjectToQObject(env, task);
    }
}

size_t std::hash<QVariant>::_Do_hash(const QVariant& value) const noexcept {
    switch(value.userType()){
    case QMetaType::Type::Char: return qHash(value.value<char>());
    case QMetaType::Type::UChar: return qHash(value.value<uchar>());
    case QMetaType::Type::SChar: return qHash(value.value<signed char>());
    case QMetaType::Type::QChar: return qHash(value.value<QChar>());
    case QMetaType::Type::Short: return qHash(value.value<short>());
    case QMetaType::Type::UShort: return qHash(value.value<ushort>());
    case QMetaType::Type::Int: return qHash(value.value<int>());
    case QMetaType::Type::UInt: return qHash(value.value<uint>());
    case QMetaType::Type::Long: return qHash(value.value<long>());
    case QMetaType::Type::ULong: return qHash(value.value<ulong>());
    case QMetaType::Type::LongLong: return qHash(value.value<long long>());
    case QMetaType::Type::ULongLong: return qHash(value.value<unsigned long long>());
    case QMetaType::Type::Float: return qHash(value.value<float>());
    case QMetaType::Type::Double: return qHash(value.value<double>());
    case QMetaType::Type::Bool: return qHash(value.value<bool>());
    case QMetaType::Type::QStringList: return qHash(value.value<QStringList>());
    case QMetaType::Type::QByteArrayList: return qHash(value.value<QByteArrayList>());
    case QMetaType::Type::QString: return qHash(value.value<QString>());
    case QMetaType::Type::QByteArray: return qHash(value.value<QByteArray>());
    case QMetaType::Type::QBitArray: return qHash(value.value<QBitArray>());
    case QMetaType::Type::QUuid: return qHash(value.value<QUuid>());
    case QMetaType::Type::QJsonValue: return qHash(value.value<QJsonValue>());
    case QMetaType::Type::QJsonObject: return qHash(value.value<QJsonObject>());
    case QMetaType::Type::QCborValue: return qHash(value.value<QCborValue>());
    case QMetaType::Type::QCborArray: return qHash(value.value<QCborArray>());
    case QMetaType::Type::QCborMap: return qHash(value.value<QCborMap>());
    case QMetaType::Type::Float16: return qHash(value.value<qfloat16>());
    default: break;
    }
    if(value.metaType().flags() & QMetaType::IsPointer
        || value.metaType().flags() & QMetaType::PointerToQObject){
        return qHash(*reinterpret_cast<void*const*>(value.data()));
    }
    if(JniEnvironment env{128}){
        jobject obj = qtjambi_cast<jobject>(env, value);
        return Java::Runtime::Object::hashCode(env, obj);
    }
    return 0;
}


#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
QtTaskTree::QCustomTask<JObjectWrapper>::TaskAdapterCreator QtTaskTree::QCustomTask<JObjectWrapper>::taskAdapterConstructor(JNIEnv* env, jobject taskFactory, jobject adapterFactory) {
    return [taskFactory = JObjectWrapper(env, taskFactory), adapterFactory = JObjectWrapper(env, adapterFactory)]() -> std::shared_ptr<void> {
        if(JniEnvironment env{128}){
            return std::make_shared<TaskAdapter>(env, Java::Runtime::Supplier::get(env, taskFactory.object(env)), Java::Runtime::Supplier::get(env, adapterFactory.object(env)));
        }else return std::shared_ptr<void>(nullptr);
    };
}
#else
QtTaskTree::QCustomTask<JObjectWrapper>::TaskAdapterConstructor QtTaskTree::QCustomTask<JObjectWrapper>::taskAdapterConstructor(JNIEnv* env, jobject taskFactory, jobject adapterFactory) {
    return [taskFactory = JObjectWrapper(env, taskFactory), adapterFactory = JObjectWrapper(env, adapterFactory)]() -> TaskAdapter* {
        if(JniEnvironment env{128}){
            return new TaskAdapter(env, Java::Runtime::Supplier::get(env, taskFactory.object(env)), Java::Runtime::Supplier::get(env, adapterFactory.object(env)));
        }else return nullptr;
    };
}
void QtTaskTree::QCustomTask<JObjectWrapper>::taskAdapterDestructor(TaskAdapterPtr voidAdapter) {
    delete static_cast<TaskAdapter *>(voidAdapter);
}
#endif
void QtTaskTree::QCustomTask<JObjectWrapper>::taskAdapterStarter(TaskAdapterPtr voidAdapter, QTaskInterface *iface) {
    TaskAdapter *taskAdapter = static_cast<TaskAdapter *>(voidAdapter);
    std::invoke(taskAdapter->adapter, taskAdapter->task.get(), iface);
}

QtTaskTree::QDefaultTaskAdapter<JObjectWrapper>::QDefaultTaskAdapter(JNIEnv* env, jobject adapter) : m_adapter(env, adapter){}
void QtTaskTree::QDefaultTaskAdapter<JObjectWrapper>::operator()(JObjectWrapper *task, QTaskInterface *iface) const {
    if(JniEnvironment env{128}){
        Java::Runtime::BiConsumer::accept(env, task->object(env), qtjambi_cast<jobject>(env, iface));
    }
}

QtTaskTree::ListIterator<QVariant>::ListIterator(const QPair<const void*,AbstractListAccess*>& info)
    : ListIterator(std::make_shared<Container>(info.first,info.second)) { }

QVariant QtTaskTree::ListIterator<QVariant>::operator*() const {
    return iteration()<0 ? QVariant() : QVariant(m_container->elementMetaType(), valuePtr());
}

jobject QtTaskTree::ListIterator<QVariant>::value(JNIEnv* env) const {
    qsizetype i = iteration();
    return i>=0 && i < qsizetype(m_container->size()) ? m_container->at(env, jint(i)) : nullptr;
}

QtTaskTree::ListIterator<QVariant>::ListIterator(const std::shared_ptr<Container>& container)
    : Iterator(container->size(),[container](qsizetype i) -> void* { return container->at(i); }),
    m_container(container) { }

QtTaskTree::Container::Container(const void* _list, AbstractListAccess* _access)
    : list(_access->createContainer(_list)), access(_access->clone())
{}
QtTaskTree::Container::~Container(){
    access->deleteContainer(list);
    access->dispose();
}
size_t QtTaskTree::Container::size() const {
    return access->size(list);
}
const QMetaType& QtTaskTree::Container::elementMetaType() const {
    return access->elementMetaType();
}
void* QtTaskTree::Container::at(qsizetype i){
    return access->at(list, i);
}
jobject QtTaskTree::Container::at(JNIEnv* env, jint i){
    return access->at(env, list, i);
}

void __qt_destruct_QtTaskTree_QCustomTask_JObjectWrapper_(void* ptr)
{
    QTJAMBI_NATIVE_METHOD_CALL("destruct QtTaskTree::QCustomTask<JObjectWrapper>")
    typedef QtTaskTree::QCustomTask<JObjectWrapper> DESTRUCTOR;
    reinterpret_cast<QtTaskTree::QCustomTask<JObjectWrapper>*>(ptr)->~DESTRUCTOR();
}

void __qt_delete_QtTaskTree_QCustomTask_JObjectWrapper_(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QCustomTask<JObjectWrapper> *_ptr = reinterpret_cast<QtTaskTree::QCustomTask<JObjectWrapper> *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// emitting (writeConstructors)

// new QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QCustomTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    jobject taskFactory = __java_arguments[3].l;
    jobject adapterFactory = __java_arguments[4].l;
    QtTaskTree::QCustomTask<JObjectWrapper>::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](JObjectWrapper& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), arg.object(env));
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QCustomTask<JObjectWrapper>::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const JObjectWrapper& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), arg.object(env), qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QCustomTask<JObjectWrapper> *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QCustomTask<JObjectWrapper>(__jni_env, taskFactory, adapterFactory, std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1by_1factories
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2,
     jobject taskFactory,
     jobject adapterFactory)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[5];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        arguments[3].l = taskFactory;
        arguments[4].l = adapterFactory;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QCustomTask, sizeof(QtTaskTree::QCustomTask<JObjectWrapper>), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QtTaskTree_QCustomTask_JObjectWrapper_, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QTimeoutTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QTimeoutTask *_ptr = reinterpret_cast<QtTaskTree::QTimeoutTask *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QTimeoutTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QTimeoutTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QTimeoutTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QTimeoutTask::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](std::chrono::milliseconds& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject _arg = Java::QtTaskTree::Timeout::newInstance(env, jlong(&arg), true);
                    auto guard = qScopeGuard([&](){Java::QtTaskTree::Timeout::set___qt_directLink(env, _arg, 0);});
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), _arg);
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QTimeoutTask::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const std::chrono::milliseconds& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject _arg = Java::QtTaskTree::Timeout::newInstance(env, jlong(&arg), false);
                    auto guard = qScopeGuard([&](){Java::QtTaskTree::Timeout::set___qt_directLink(env, _arg, 0);});
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), _arg, qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QTimeoutTask *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QTimeoutTask(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QTimeoutTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QTimeoutTask, sizeof(QtTaskTree::QTimeoutTask), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QTimeoutTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QBarrierTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QBarrierTask *_ptr = reinterpret_cast<QtTaskTree::QBarrierTask *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QBarrierTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QBarrierTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QBarrierTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QBarrierTask::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](QtTaskTree::QBarrier& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg));
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QBarrierTask::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const QtTaskTree::QBarrier& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg), qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QBarrierTask *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QBarrierTask(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QBarrierTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QBarrierTask, sizeof(QtTaskTree::QBarrierTask), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QBarrierTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QTaskTreeTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QTaskTreeTask *_ptr = reinterpret_cast<QtTaskTree::QTaskTreeTask *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QTaskTreeTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QTaskTreeTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QTaskTreeTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QTaskTreeTask::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](QtTaskTree::QTaskTree& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg));
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QTaskTreeTask::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const QtTaskTree::QTaskTree& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg), qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QTaskTreeTask *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QTaskTreeTask(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QTaskTreeTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QTaskTreeTask, sizeof(QtTaskTree::QTaskTreeTask), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QTaskTreeTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QThreadFunctionTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QThreadFunctionTask<QVariant> *_ptr = reinterpret_cast<QtTaskTree::QThreadFunctionTask<QVariant> *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QThreadFunctionTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QThreadFunctionTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QThreadFunctionTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QThreadFunctionTask<QVariant>::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](QtTaskTree::QThreadFunction<QVariant>& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironmentScope env{nullptr, 200}){
                QTJAMBI_TRY{
                    // arg is wrapped without copy (object type): passed as pointer, the cast with scope invalidates it after use
                    jobject _arg = qtjambi_cast<jobject>(env, env.scope(), &arg);
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), _arg);
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QThreadFunctionTask<QVariant>::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const QtTaskTree::QThreadFunction<QVariant>& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironmentScope env{nullptr, 200}){
                QTJAMBI_TRY{
                    // arg is wrapped without copy (object type): passed as pointer, the cast with scope invalidates it after use
                    jobject _arg = qtjambi_cast<jobject>(env, env.scope(), &arg);
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), _arg, qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QThreadFunctionTask<QVariant> *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QThreadFunctionTask<QVariant>(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QThreadFunctionTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QThreadFunctionTask, sizeof(QtTaskTree::QThreadFunctionTask<QVariant>), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QThreadFunctionTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QThreadFunctionVoidTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QThreadFunctionTask<void> *_ptr = reinterpret_cast<QtTaskTree::QThreadFunctionTask<void> *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QThreadFunctionTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QThreadFunctionVoidTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QThreadFunctionTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QThreadFunctionTask<void>::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](QtTaskTree::QThreadFunction<void>& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironmentScope env{nullptr, 200}){
                QTJAMBI_TRY{
                    // arg is wrapped without copy (object type): passed as pointer, the cast with scope invalidates it after use
                    jobject _arg = qtjambi_cast<jobject>(env, env.scope(), &arg);
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), _arg);
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QThreadFunctionTask<void>::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const QtTaskTree::QThreadFunction<void>& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironmentScope env{nullptr, 200}){
                QTJAMBI_TRY{
                    // arg is wrapped without copy (object type): passed as pointer, the cast with scope invalidates it after use
                    jobject _arg = qtjambi_cast<jobject>(env, env.scope(), &arg);
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), _arg, qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QThreadFunctionTask<void> *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QThreadFunctionTask<void>(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QThreadFunctionVoidTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QThreadFunctionVoidTask, sizeof(QtTaskTree::QThreadFunctionTask<void>), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QThreadFunctionVoidTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_delete_QProcessTask(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QtTaskTree::QCustomTask<JObjectWrapper>")
    QtTaskTree::QProcessTask *_ptr = reinterpret_cast<QtTaskTree::QProcessTask *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

// new QtTaskTree::QProcessTask(SetupHandler &&,DoneHandler &&,CallDone)
void __qt_construct_QProcessTask(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QProcessTask(QtTaskTree::QSyncBoolSupplier&&)")
    jobject setup0 = __java_arguments[0].l;
    jobject done1 = __java_arguments[1].l;
    jobject callDone2 = __java_arguments[2].l;
    QtTaskTree::QProcessTask::TaskSetupHandler __qt_setup0;
    if(setup0){
        __qt_setup0 = [wrapper = JObjectWrapper(__jni_env, setup0)](QProcess& arg) -> QtTaskTree::SetupResult {
            QtTaskTree::SetupResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Function::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg));
                    result = qtjambi_cast<QtTaskTree::SetupResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QProcessTask::TaskDoneHandler __qt_done1;
    if(done1){
        __qt_done1 = [wrapper = JObjectWrapper(__jni_env, done1)](const QProcess& arg, QtTaskTree::DoneWith arg2) -> QtTaskTree::DoneResult {
            QtTaskTree::DoneResult result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::BiFunction::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, arg), qtjambi_cast<jobject>(env, arg2));
                    result = qtjambi_cast<QtTaskTree::DoneResult>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
    }
    QtTaskTree::QProcessTask *__qt_this;
    __qt_this = new(__qtjambi_ptr) QtTaskTree::QProcessTask(std::move(__qt_setup0), std::move(__qt_done1), qtjambi_cast<QtTaskTree::CallDone>(__jni_env, callDone2));
    Q_UNUSED(__qt_this)
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qtjambi_constructor_options)
}

// QtTaskTree::QCustomTask<JObjectWrapper>(SetupHandler &&,DoneHandler &&,CallDone)
extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QCustomTask_initialize_1native_1QProcessTask
    (JNIEnv *__jni_env,
     jclass __jni_class,
     jobject __jni_object,
     jobject setup0,
     jobject done1,
     jobject callDone2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QtTaskTree::QCustomTask<JObjectWrapper>::QCustomTask<JObjectWrapper>(QtTaskTree::QSyncBoolSupplier&&)")
    QTJAMBI_TRY {
        jvalue arguments[3];
        arguments[0].l = setup0;
        arguments[1].l = done1;
        arguments[2].l = callDone2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QProcessTask, sizeof(QtTaskTree::QProcessTask), alignof(QtTaskTree::QCustomTask<JObjectWrapper>), typeid(QtTaskTree::QCustomTask<JObjectWrapper>), 0, false, &__qt_delete_QProcessTask, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// emitting  (functionsInTargetLang writeFinalFunction)
// emitting (writeJavaLangObjectOverrideFunctions)
// emitting (writeCloneFunction)

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_tasktree_QCustomTask_clone_1native
    (JNIEnv *__jni_env, jobject, QtJambiNativeID __this_nativeId)
{
    jobject __java_return_value = nullptr;
    QTJAMBI_TRY {
        const QtTaskTree::QCustomTask<JObjectWrapper> *__qt_this = qtjambi_cast<const QtTaskTree::QCustomTask<JObjectWrapper>*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        __java_return_value = qtjambi_cast<jobject>(__jni_env, *__qt_this);
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    } QTJAMBI_TRY_END
    return __java_return_value;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_tasktree_Timeout_getTimeout(JNIEnv *__jni_env, jclass, jlong __qt_directLink){
    jobject __java_return_value = nullptr;
    QTJAMBI_TRY {
        Q_ASSERT(__qt_directLink);
        __java_return_value = qtjambi_cast<jobject>(__jni_env, *reinterpret_cast<const std::chrono::milliseconds*>(__qt_directLink));
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    } QTJAMBI_TRY_END
        return __java_return_value;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_Timeout_setTimeout(JNIEnv *__jni_env, jclass, jlong __qt_directLink, jobject time){
    QTJAMBI_TRY {
        Q_ASSERT(__qt_directLink);
        *reinterpret_cast<std::chrono::milliseconds*>(__qt_directLink) = qtjambi_cast<std::chrono::milliseconds>(__jni_env, time);
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    } QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QTaskTree_onStorageSetup(JNIEnv *env, jclass, QtJambiNativeID __this_nativeId, QtJambiNativeID storage, jobject handler){
    QTJAMBI_TRY {
        QtTaskTree::QTaskTree *__qt_this = qtjambi_cast<QtTaskTree::QTaskTree*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        const QtTaskTree::Storage<QVariant> &__qt_storage = qtjambi_cast<QtTaskTree::Storage<QVariant>&>(env, storage);
        __qt_this->onStorageSetup(__qt_storage, [structType = __qt_storage.structType(), handler = JObjectWrapper(env, handler)](QVariant& storageStruct){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject variant = qtjambi_cast<jcoreobject>(env, storageStruct);
                    InvalidateAfterUse invalidate(env, variant);
                    jobject activeStorage = Java::QtTaskTree::Storage$ActiveStorage::newInstance(env, structType.object(env), variant);
                    Java::Runtime::Consumer::accept(env, activeStorage);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        });
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    } QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QTaskTree_onStorageDone(JNIEnv *env, jclass, QtJambiNativeID __this_nativeId, QtJambiNativeID storage, jobject handler){
    QTJAMBI_TRY {
        QtTaskTree::QTaskTree *__qt_this = qtjambi_cast<QtTaskTree::QTaskTree*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        const QtTaskTree::Storage<QVariant> &__qt_storage = qtjambi_cast<QtTaskTree::Storage<QVariant>&>(env, storage);
        __qt_this->onStorageDone(__qt_storage, [handler = JObjectWrapper(env, handler)](const QVariant& storageStruct){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject activeStorage = qtjambi_cast<jobject>(env, storageStruct);
                    Java::Runtime::Consumer::accept(env, activeStorage);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        });
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    } QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QTaskTree_onStorageSetupBarrier(JNIEnv *env, jclass, QtJambiNativeID __this_nativeId, QtJambiNativeID storage, jobject handler){
    QTJAMBI_TRY {
        QtTaskTree::QTaskTree *__qt_this = qtjambi_cast<QtTaskTree::QTaskTree*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        const QtTaskTree::QStoredBarrier &__qt_storage = qtjambi_cast<QtTaskTree::QStoredBarrier&>(env, storage);
        __qt_this->onStorageSetup(__qt_storage, [handler = JObjectWrapper(env, handler)](QtTaskTree::QStartedBarrier& storageStruct){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::Runtime::Consumer::accept(env, qtjambi_cast<jobject>(env, storageStruct));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        });
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    } QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_tasktree_QTaskTree_onStorageDoneBarrier(JNIEnv *env, jclass, QtJambiNativeID __this_nativeId, QtJambiNativeID storage, jobject handler){
    QTJAMBI_TRY {
        QtTaskTree::QTaskTree *__qt_this = qtjambi_cast<QtTaskTree::QTaskTree*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        const QtTaskTree::QStoredBarrier &__qt_storage = qtjambi_cast<QtTaskTree::QStoredBarrier&>(env, storage);
        __qt_this->onStorageDone(__qt_storage, [handler = JObjectWrapper(env, handler)](const QtTaskTree::QStartedBarrier& storageStruct){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::Runtime::Consumer::accept(env, qtjambi_cast<jobject>(env, storageStruct));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        });
    } QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    } QTJAMBI_TRY_END
}

QtTaskTree::Storage<QVariant>::Storage(JNIEnv* env, jclass structType, jobject supplier)
#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
    : StorageBase([supplier = JObjectWrapper(env, supplier)] {
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject value = Java::Runtime::Supplier::get(env, supplier.object(env));
                QVariant variant = qtjambi_cast<QVariant>(env, value);
                if(variant.metaType().flags() & QMetaType::IsPointer){
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to use %1 as storage.").arg(variant.metaType().name()) QTJAMBI_STACKTRACEINFO );
                }
                return std::make_shared<QVariant>(std::move(variant));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
        return std::make_shared<QVariant>();
    }),
#else
    : StorageBase(Storage::ctor(env, supplier), Storage::dtor()),
#endif
    m_structType(env, structType)
{}
QVariant *QtTaskTree::Storage<QVariant>::activeStorage() const {
    return static_cast<QVariant *>(activeStorageVoid());
}
const JObjectWrapper& QtTaskTree::Storage<QVariant>::structType() const{
    return m_structType;
}

#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
#else
auto QtTaskTree::Storage<QVariant>::ctor(JNIEnv* env, jobject supplier) -> StorageConstructor {
    return [supplier = JObjectWrapper(env, supplier)] {
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject value = Java::Runtime::Supplier::get(env, supplier.object(env));
                QVariant variant = qtjambi_cast<QVariant>(env, value);
                if(variant.metaType().flags() & QMetaType::IsPointer){
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to use %1 as storage.").arg(variant.metaType().name()) QTJAMBI_STACKTRACEINFO );
                }
                return new QVariant(std::move(variant));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
        return new QVariant();
    };
}
auto QtTaskTree::Storage<QVariant>::dtor() -> StorageDestructor {
    return [](void *storage) {
        QVariant * variant = static_cast<QVariant *>(storage);
        if(QObject* object = variant->value<QObject*>()){
            delete object;
        }
        delete variant;
    };
}
#endif

namespace Java{
namespace QtTaskTree{
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/tasktree,Timeout,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(JZ)
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(__qt_directLink,J)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/tasktree,Storage$ActiveStorage,
                                QTJAMBI_REPOSITORY_DEFINE_CONSTRUCTOR(Ljava/lang/Class;Lio/qt/core/QVariant;)
                                )
}
}

// details of the value type QtTaskTree::QCustomTask<JObjectWrapper>, loaded on demand
static void load_meta_info_QtTaskTree_QCustomTask(RegistryAPI::TypeRegistry& registry){
    using namespace RegistryAPI;
    registry.setConstructorInfos(&__qt_destruct_QtTaskTree_QCustomTask_JObjectWrapper_, {});
    registry.setDeleter(&__qt_delete_QtTaskTree_QCustomTask_JObjectWrapper_);
}

// static type entry of the hand written value type QtTaskTree::QCustomTask<JObjectWrapper>, injected into metainfo.cpp (see InjectStaticTypeEntry in the type system)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QtTaskTree_QCustomTask{
    &typeid(QtTaskTree::QCustomTask<JObjectWrapper>), "QtTaskTree::QCustomTask<JObjectWrapper>", "io/qt/tasktree/QCustomTask", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QtTaskTree::QCustomTask<JObjectWrapper>), alignof(QtTaskTree::QCustomTask<JObjectWrapper>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QtTaskTree::QCustomTask<JObjectWrapper>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_QtTaskTree_QCustomTask,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QtTaskTree::QCustomTask<JObjectWrapper>>,
    RegistryAPI::Private::hashFunctionOf<QtTaskTree::QCustomTask<JObjectWrapper>>()
};
