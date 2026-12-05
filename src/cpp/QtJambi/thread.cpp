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

#include <QtCore/qcompilerdetection.h>
QT_WARNING_DISABLE_DEPRECATED

#include "pch_p.h"
#include <QtCore/private/qthread_p.h>
#include <QtCore/private/qobject_p.h>
#include <QtCore/private/qcoreapplication_p.h>
#include <QtCore/private/qthread_p.h>

#if defined(Q_OS_LINUX)
#include <sys/syscall.h>
#include <unistd.h>
#endif

#define QTJAMBI_INTERNAL_METHOD_CALL(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::Internal, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#if defined(Q_OS_LINUX)
#include <sys/syscall.h>
#endif

#include "qtjambi_cast.h"

bool threadRequiresCoreApplication(QThread* thread){
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
    Q_UNUSED(thread)
    return QCoreApplicationPrivate::threadRequiresCoreApplication();
#else
    QThreadData *data = QThreadData::get2(thread);
    if (Q_UNLIKELY(!data))
        return true;    // default setting
    return data->requiresCoreApplication;
#endif
}

#define MutexLocker QMutexLocker<QMutex>

AbstractThreadEvent::AbstractThreadEvent()
    : QEvent(QEvent::DeferredDelete)
{
}

AbstractThreadEvent::AbstractThreadEvent(const AbstractThreadEvent& clone)
    : QEvent(QEvent::DeferredDelete)
{
    Q_UNUSED(clone)
    Q_UNUSED(reserved1)
    Q_UNUSED(reserved2)
}

bool AbstractThreadEvent::execute(QEvent* event){
    if(AbstractThreadEvent* devent = static_cast<AbstractThreadEvent*>(event)){
        devent->execute();
        return true;
    }
    return false;
}

class Deleter : public QObject{
public:
    using QObject::QObject;
    bool event(QEvent* event) override;
    void deleteLater();
};

template<typename T>
class DestructorEvent : public AbstractThreadEvent
{
public:
    DestructorEvent(T *pointer);
protected:
    DestructorEvent(const DestructorEvent& clone);
    DestructorEvent* clone() const override;
private:
    void execute() override;
    T *m_pointer;
};

template<typename T>
DestructorEvent<T>::DestructorEvent(T *pointer)
    : AbstractThreadEvent(),
    m_pointer(pointer)
{}

template<typename T>
DestructorEvent<T>::DestructorEvent(const DestructorEvent& clone)
    : AbstractThreadEvent(),
    m_pointer(clone.m_pointer)
{}

template<typename T>
DestructorEvent<T>* DestructorEvent<T>::clone() const{
    return new DestructorEvent(*this);
}

template<typename T>
void DestructorEvent<T>::execute() {
    T *pointer = m_pointer;
    m_pointer = nullptr;
    delete pointer;
}

template<typename Fun>
class FunctorEvent : public AbstractThreadEvent
{
public:
    FunctorEvent(Fun&& functor);
    FunctorEvent(const FunctorEvent& clone);
    void execute() override;
    FunctorEvent* clone() const override;
private:
    Fun m_functor;
};

template<typename Fun>
FunctorEvent<Fun>::FunctorEvent(Fun&& functor)
    : AbstractThreadEvent(),
    m_functor(std::move(functor))
{}

template<typename Fun>
FunctorEvent<Fun>::FunctorEvent(const FunctorEvent& clone)
    : AbstractThreadEvent(),
    m_functor(clone.m_functor)
{}

template<typename Fun>
FunctorEvent<Fun>* FunctorEvent<Fun>::clone() const{
    return new FunctorEvent(*this);
}

template<typename Fun>
void FunctorEvent<Fun>::execute() {
    m_functor();
}

void Deleter::deleteLater(){
    QCoreApplication::postEvent(this, new DestructorEvent<Deleter>(this));
}

bool Deleter::event(QEvent* event) {
    switch(event->type()){
    case QEvent::DeferredDelete:
        if(AbstractThreadEvent::execute(event))
            return true;
        break;
    default: break;
    }
    return QObject::event(event);
}

struct QThreadObjectDataPrivate : public QSharedData{
    QScopedPointer<QObject> m_threadDeleter{new Deleter};
    QList<QPointer<QObject>> m_objectsForDeletion;
    QWeakPointer<QList<QtJambiUtils::Runnable>> m_finalActions;
    QSharedPointer<QMutex> m_mutex{new QMutex()};
    QMetaObject::Connection m_finishedConnection;
    // object of an adopted thread keeping a reference to its QThreadData, see holdAdoptedThreadData
    QObject* m_adoptedThreadKeeper{nullptr};
    void cleanup(bool isInDestructor);
    void holdAdoptedThreadData(QThread* thread);
    void releaseAdoptedThreadData();
};

/*
 * An adopted thread (QAdoptedThread) is deleted by the last QThreadData::deref(). Each connection to an object
 * of the thread holds such a reference (Connection::receiverThreadData), which QObject::disconnect releases in
 * QObjectPrivate::ConnectionData::removeConnection while holding the signal slot locks of sender and receiver.
 * If the thread has ended before, this is the last reference: ~QThread then waits for the lock of the receiver,
 * which this thread holds itself (deadlock, e.g. disconnecting a signal from QThread::quit after quitting).
 * QtJambi therefore keeps a reference of its own until the thread has finished and releases it by an event in
 * the main thread, where no signal slot lock is held. The reference is held by an object of the thread (each
 * QObject references the QThreadData of its thread and releases it in ~QObject): QThreadData::deref() itself
 * cannot be called here, its destructor is not exported by QtCore.
 */
void QThreadObjectDataPrivate::holdAdoptedThreadData(QThread* thread){
    QTJAMBI_INTERNAL_METHOD_CALL("QThreadObjectDataPrivate::holdAdoptedThreadData()")
    if(m_adoptedThreadKeeper)
        return;
    // only while finished is still to come, which releases the reference
    if(QThreadData* td = thread->isFinished() ? nullptr : QThreadData::get2(thread)){
        if(td->isAdopted){
            QObject* keeper = new QObject();
            keeper->moveToThread(thread);
            m_adoptedThreadKeeper = keeper;
        }
    }
}

void QThreadObjectDataPrivate::releaseAdoptedThreadData(){
    QTJAMBI_INTERNAL_METHOD_CALL("QThreadObjectDataPrivate::releaseAdoptedThreadData()")
    QObject* keeper = m_adoptedThreadKeeper;
    m_adoptedThreadKeeper = nullptr;
    if(!keeper)
        return;
    if(QCoreApplication* app = QCoreApplication::instance()){
        if(!QCoreApplication::closingDown()){
            // the thread has finished: the object may be deleted in another thread
            QMetaObject::invokeMethod(app, [keeper](){
                QTJAMBI_INTERNAL_METHOD_CALL("delete adopted thread data keeper")
                delete keeper;
            }, Qt::QueuedConnection);
            return;
        }
    }
    delete keeper;
}

QThreadObjectData::QThreadObjectData():
    QtJambiObjectData(),
    p(new QThreadObjectDataPrivate),
    m_threadType(DefaultThread)
{
}

QThreadObjectData::~QThreadObjectData(){
    QTJAMBI_INTERNAL_METHOD_CALL("QThreadObjectData::~QThreadObjectData()")
    switch(m_threadType){
    case ProcessMainThread:
        p->cleanup(true);
        break;
    default:
        if(p->m_finishedConnection){
            QObject::disconnect(p->m_finishedConnection);
            p->cleanup(true);
        }
        // a native thread detached from the JVM (JniEnvironment) loses its data while it keeps running, so the
        // finished handler releasing the reference to its QThreadData is gone: without releasing it here, the
        // adopted thread would never be deleted (one leaked reference per attachment)
        p->releaseAdoptedThreadData();
        break;
    }
}

QObject* QThreadObjectData::threadDeleter() const {return p->m_threadDeleter.get();}

void QThreadObjectData::initializeDefault(QThread* thread){
    p->m_threadDeleter->moveToThread(thread);
    m_threadType = QThreadData::get2(thread)->isAdopted ? AdoptedThread : DefaultThread;
    if(m_threadType==AdoptedThread)
        p->holdAdoptedThreadData(thread);
    p->m_finishedConnection = QObject::connect(thread, &QThread::finished, thread, [p{this->p}]() {
        QTJAMBI_INTERNAL_METHOD_CALL("QThread::finished received")
        QObject::disconnect(p->m_finishedConnection);
        p->m_finishedConnection = QMetaObject::Connection();
        p->cleanup(false);
        p->releaseAdoptedThreadData();
    }, Qt::DirectConnection);
}

void QThreadObjectData::initializeAdopted(QThread* thread){
    m_isJavaLaunched = true;
    p->m_threadDeleter->moveToThread(thread);
    m_threadType = AdoptedThread;
    p->holdAdoptedThreadData(thread);
    p->m_finishedConnection = QObject::connect(thread, &QThread::finished, thread, [p{this->p}]() mutable {
        QTJAMBI_INTERNAL_METHOD_CALL("QThread::finished received")
        QObject::disconnect(p->m_finishedConnection);
        p->m_finishedConnection = QMetaObject::Connection();
        p->cleanup(false);
        p->releaseAdoptedThreadData();
    }, Qt::DirectConnection);
}

void QThreadObjectData::reinitializeMain(QThread* thread){
#if defined(Q_OS_LINUX)
    m_threadType = quintptr(syscall(SYS_gettid)) == quintptr(getpid()) ? ProcessMainThread : VirtualMainThread;
#elif defined(Q_OS_MACOS)
    m_threadType = pthread_main_np() ? ProcessMainThread : VirtualMainThread;
#elif defined(Q_OS_WIN)
    m_threadType = ProcessMainThread;
#endif
    QObject::disconnect(p->m_finishedConnection);
    switch(m_threadType){
    case ProcessMainThread:
        if(p->m_finishedConnection){
            QObject::disconnect(p->m_finishedConnection);
            p->m_finishedConnection = QMetaObject::Connection();
        }
        break;
    case VirtualMainThread:
        p->m_finishedConnection = QObject::connect(thread, &QThread::finished, thread, [p{this->p}]() mutable {
            QCoreApplicationPrivate::theMainThread.storeRelaxed(nullptr);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
            QCoreApplicationPrivate::theMainThreadId.storeRelaxed(nullptr);
#else
            QThreadObjectData::theMainThreadId.storeRelaxed(nullptr);
#endif
            QTJAMBI_INTERNAL_METHOD_CALL("QThread::finished received")
            QObject::disconnect(p->m_finishedConnection);
            p->m_finishedConnection = QMetaObject::Connection();
            p->cleanup(false);
        }, Qt::DirectConnection);
        break;
    default:
        break;
    }
}

void QThreadObjectDataPrivate::cleanup(bool isInDestructor){
    QTJAMBI_INTERNAL_METHOD_CALL("QThreadObjectData::cleanup()")
    QList<QPointer<QObject>> objectsForDeletion;
    {
        MutexLocker locker(m_mutex.data());
        objectsForDeletion.swap(m_objectsForDeletion);
    }
    for(const QPointer<QObject>& ptr : objectsForDeletion){
        if(ptr)
            delete ptr.data();
    }
    Q_UNUSED(isInDestructor)
    m_threadDeleter.reset();
}

#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
QBasicAtomicPointer<void> QThreadObjectData::theMainThreadId = Q_BASIC_ATOMIC_INITIALIZER(nullptr);
#endif

QThreadObjectData::Result QThreadObjectData::ensureThreadUserDataLocked(QThread* thread){
    QThreadObjectData* threadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
    bool init = false;
    if(!threadData){
        threadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
        if(!threadData){
            threadData = new QThreadObjectData();
            init = true;
            QThreadObjectData* _threadData = QtJambiObjectData::setUserData<QThreadObjectData>(thread, threadData);
            if(_threadData)
                delete _threadData;
        }
    }
    return {threadData, init};
}

QThreadObjectData* QThreadObjectData::ensureThreadUserData(QThread* thread){
    QThreadObjectData* threadData{nullptr};
    {
        auto locker = QtJambiObjectData::readLock();
        threadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
    }
    QThreadObjectData* init{nullptr};
    if(!threadData){
        threadData = new QThreadObjectData();
        init = threadData;
        {
            auto locker = QtJambiObjectData::writeLock();
            threadData = QtJambiObjectData::setUserData<QThreadObjectData>(thread, threadData);
        }
        if(threadData)
            delete threadData;
        threadData = init;
    }
    if(init)
        init->initializeDefault(thread);
    return threadData;
}

QThreadInitializationObjectData::QThreadInitializationObjectData(JNIEnv *env, jobject threadGroup)
    : QtJambiObjectData(),
    m_threadGroup(env->NewGlobalRef(threadGroup)),
    m_isDaemon(true){
}

QThreadInitializationObjectData::QThreadInitializationObjectData()
    : QtJambiObjectData(),
    m_threadGroup(nullptr),
    m_isDaemon(true){
}

QThreadInitializationObjectData::~QThreadInitializationObjectData()
{
    if(!m_uncaughtExceptionHandler.isNull() || m_threadGroup || !m_contextClassLoader.isNull()){
        if(DefaultJniEnvironment env{200}){
            m_contextClassLoader.clear(env);
            m_uncaughtExceptionHandler.clear(env);
            if(m_threadGroup){
                env->DeleteGlobalRef(m_threadGroup);
                m_threadGroup = nullptr;
            }
        }
    }
}

jobject QThreadInitializationObjectData::getThreadGroup() const { return m_threadGroup; }

jobject QThreadInitializationObjectData::getUncaughtExceptionHandler(JNIEnv *env) const { return m_uncaughtExceptionHandler.object(env); }

void QThreadInitializationObjectData::setUncaughtExceptionHandler(JNIEnv *env, jobject uncaughtExceptionHandler) {
    m_uncaughtExceptionHandler.assign(env, uncaughtExceptionHandler);
}

jobject QThreadInitializationObjectData::getContextClassLoader(JNIEnv *env) const { return m_contextClassLoader.object(env); }

void QThreadInitializationObjectData::setContextClassLoader(JNIEnv *env, jobject contextClassLoader) {
    m_contextClassLoader.assign(env, contextClassLoader);
}

void QThreadInitializationObjectData::clear(JNIEnv *env) {
    m_contextClassLoader.clear(env);
    if(m_threadGroup){
        env->DeleteGlobalRef(m_threadGroup);
        m_threadGroup = nullptr;
    }
    m_uncaughtExceptionHandler.clear(env);
}

QThreadAdoptionObjectData::QThreadAdoptionObjectData(JNIEnv * env, jobject java_qthread) : QtJambiObjectData(), m_java_object(env, java_qthread){}

void QThreadAdoptionObjectData::clear(JNIEnv* env){
    m_java_object.clear(env);
}
jobject QThreadAdoptionObjectData::getLocalRef(JNIEnv* env){
    return m_java_object.object(env);
}

QThreadAdoptionObjectData::~QThreadAdoptionObjectData(){}

namespace ThreadPrivate{

QThread* currentThread(){
    return QThread::currentThread();
}

void purgeThread(JNIEnv* env, EventDispatcherCheck::Data* threadData){
    QSharedPointer<QtJambiLink> link;
    {
        auto locker = QtJambiObjectData::readLock();
        link = threadData->m_wlink.toStrongRef();
        threadData->m_wlink = QWeakPointer<QtJambiLink>{};
    }
    if(!threadData->m_isAdoptedQThread
        && link
        && link->qobject()
        && !link->qobject()->parent()
        && link->qobject()!=QCoreApplicationPrivate::theMainThread.loadRelaxed()){
        link->setJavaOwnership(env);
    }
    if(threadData->m_jthreadObject){
        jobject jthreadObject = threadData->m_jthreadObject;
        threadData->m_jthreadObject = nullptr;
        if(!env->IsSameObject(jthreadObject, nullptr)){
            try{
                Java::QtJambi::ThreadUtility::setThreadInterruptible(env, nullptr, jthreadObject, false);
            } catch (const JavaException& exn) {
                exn.report(env);
            }
            env->DeleteWeakGlobalRef(jthreadObject);
            jthreadObject = nullptr;
        }
    }
    if(env->ExceptionCheck()){
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
}

class ThreadPurger : public AbstractThreadEvent{
    EventDispatcherCheck::Data* m_threadData;
public:
    ThreadPurger(EventDispatcherCheck::Data* threadData)
        : AbstractThreadEvent(),
        m_threadData(threadData){
        QTJAMBI_INTERNAL_METHOD_CALL("ThreadPurger::ThreadPurger()")
    }
    ThreadPurger(const ThreadPurger& other) : AbstractThreadEvent(other), m_threadData(other.m_threadData) {}
    ThreadPurger* clone() const override
    {
        return new ThreadPurger(*this);
    }
    void execute() override{
        QTJAMBI_INTERNAL_METHOD_CALL("ThreadPurger::~ThreadPurger()")
        if(m_threadData){
            if(JniEnvironment env{200}){
                try{
                    ThreadPrivate::purgeThread(env, m_threadData);
                }catch(...){}
            }else{
                QTJAMBI_DEBUG_PRINT("Unable to cleanup thread due to missing JNI")
            }
            delete m_threadData;
            m_threadData = nullptr;
        }
    }
};

void eventless_thread_cleaner(JNIEnv *env, EventDispatcherCheck::Data* threadData){
    bool noDeletion = false;
    if(env){
        try{
            ThreadPrivate::purgeThread(env, threadData);
        }catch(...){}
    }else if(threadData->m_threadId==QThread::currentThreadId()){
        if(JniEnvironment env{200}){
            try{
                ThreadPrivate::purgeThread(env, threadData);
            }catch(...){}
        }else{
            QThreadObjectData* mainThreadData{nullptr};
            if(QThread* thread = QCoreApplicationPrivate::theMainThread.loadRelaxed()){
                auto locker = QtJambiObjectData::readLock();
                mainThreadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
            }
            if(mainThreadData){
                QCoreApplication::postEvent(mainThreadData->threadDeleter(), new ThreadPurger(threadData));
                noDeletion = true;
            }
        }
    }else{
        if(DefaultJniEnvironment env{200})
            ThreadPrivate::purgeThread(env, threadData);
        else{
            QThreadObjectData* mainThreadData{nullptr};
            if(QThread* thread = QCoreApplicationPrivate::theMainThread.loadRelaxed()){
                auto locker = QtJambiObjectData::readLock();
                mainThreadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
            }
            if(mainThreadData){
                QCoreApplication::postEvent(mainThreadData->threadDeleter(), new ThreadPurger(threadData));
                noDeletion = true;
            }
        }
    }
    QList<QtJambiUtils::Runnable> finalActions;
    {
        MutexLocker locker(threadData->m_mutex.data());
        threadData->m_finalActions->swap(finalActions);
    }
    while(!finalActions.isEmpty()){
        finalActions.takeFirst()();
    }
    QThreadObjectData* data{nullptr};
    if(QThread* thread = threadData->m_thread.data()){
        {
            auto locker = QtJambiObjectData::readLock();
            data = QtJambiObjectData::userData<QThreadObjectData>(thread);
        }
        if(data && data->purgeOnExit()){
            auto locker = QtJambiObjectData::writeLock();
            data = QtJambiObjectData::setUserData<QThreadObjectData>(thread, nullptr);
        }
    }
    if(data && data->purgeOnExit())
        delete data;
    if(!noDeletion)
        delete threadData;
}
struct ThreadDataReleaser : public QtJambiObjectData {
    EventDispatcherCheck::Data* m_threadData;
    ThreadDataReleaser(EventDispatcherCheck::Data* threadData)
        : QtJambiObjectData(),
        m_threadData(threadData) {
        QTJAMBI_INTERNAL_METHOD_CALL("ThreadDataReleaser::ThreadDataReleaser()")
    }
    typedef void(*Finisher)(EventDispatcherCheck::Data* threadData, Qt::HANDLE currentThread);
    ~ThreadDataReleaser() override {
        Qt::HANDLE currentThread = QThread::currentThreadId();
        QPointer<QObject> threadDeleter;
        QTJAMBI_INTERNAL_METHOD_CALL("ThreadDataReleaser::~ThreadDataReleaser()")
        if(m_threadData->m_threadId==currentThread){
            if(JniEnvironment env{200}){
                try{
                    ThreadPrivate::purgeThread(env, m_threadData);
                }catch(...){}
            }else{
                QThreadObjectData* mainThreadData{nullptr};
                if(QThread* thread = QCoreApplicationPrivate::theMainThread.loadRelaxed()){
                    auto locker = QtJambiObjectData::readLock();
                    mainThreadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
                }
                if(mainThreadData)
                    threadDeleter = mainThreadData->threadDeleter();
            }
        }else{
            if(DefaultJniEnvironment env{200})
                try{
                    ThreadPrivate::purgeThread(env, m_threadData);
                }catch(...){}
            else{
                QThreadObjectData* mainThreadData{nullptr};
                if(QThread* thread = QCoreApplicationPrivate::theMainThread.loadRelaxed()){
                    auto locker = QtJambiObjectData::readLock();
                    mainThreadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
                }
                if(mainThreadData)
                    threadDeleter = mainThreadData->threadDeleter();
            }
        }
        QList<QtJambiUtils::Runnable> finalActions;
        {
            MutexLocker locker(m_threadData->m_mutex.data());
            m_threadData->m_finalActions->swap(finalActions);
        }
        while(!finalActions.isEmpty()){
            finalActions.takeFirst()();
        }
        QThreadObjectData* data{nullptr};
        if(QThread* thread = m_threadData->m_thread.data()){
            {
                auto locker = QtJambiObjectData::readLock();
                data = QtJambiObjectData::userData<QThreadObjectData>(thread);
            }
            if(data && data->purgeOnExit()){
                auto locker = QtJambiObjectData::writeLock();
                data = QtJambiObjectData::setUserData<QThreadObjectData>(thread, nullptr);
            }
        }
        if(data && data->purgeOnExit())
            delete data;
        if(threadDeleter){
            QCoreApplication::postEvent(threadDeleter.data(), new ThreadPurger(m_threadData));
        }else{
            delete m_threadData;
        }
    }
};

void thread_cleaner(JNIEnv *env, EventDispatcherCheck::Data* threadData){
#ifndef Q_OS_ANDROID
    QAbstractEventDispatcher * eventDispatcher = nullptr;
    if(QThread* thread = threadData->m_thread.data()){
        if(!(eventDispatcher = thread->eventDispatcher())){
            if (QThread::currentThreadId()==threadData->m_threadId && (QCoreApplication::instance() || !threadRequiresCoreApplication(thread))) {
                QEventLoop loop;
                eventDispatcher = thread->eventDispatcher();
            }
        }
    }
    if(eventDispatcher){
        ThreadDataReleaser* t = new ThreadDataReleaser(threadData);
        {
            auto locker = QtJambiObjectData::writeLock();
            t = QtJambiObjectData::setUserData<ThreadDataReleaser>(eventDispatcher, t);
        }
        if(t)
            delete t;
    }else
#endif
        eventless_thread_cleaner(env, threadData);
}

jobject adoptCurrentJavaThread(JNIEnv *env, QThread *qt_thread, QSharedPointer<QtJambiLink> link)
{
    jobject java_thread = Java::Runtime::Thread::currentThread(env);
    QString threadName = qtjambi_cast<QString>(env, Java::Runtime::Thread::getName(env, java_thread));
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    {
        QObjectPrivate* opvt = QObjectPrivate::get(qt_thread);
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        opvt->setObjectNameWithoutBindings(threadName);
#else
        opvt->ensureExtraData();
        opvt->extraData->objectName.setValueBypassingBindings(threadName);
#endif
    }
#else
    qt_thread->setObjectName(threadName);
#endif
    Q_ASSERT(link);
    if(jobject javaQThread = link->getJavaObjectLocalRef(env)){
        QThreadObjectData* threadData;
        QThreadInitializationObjectData* threadInitializationData;
        {
            auto locker = QtJambiObjectData::readLock();
            threadData = QtJambiObjectData::userData<QThreadObjectData>(qt_thread);
            threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(qt_thread);
        }
        QThreadObjectData* init = nullptr;
        if(threadInitializationData){
            if(jobject uncaughtExceptionHandler = threadInitializationData->getUncaughtExceptionHandler(env)){
                Java::Runtime::Thread::setUncaughtExceptionHandler(env, java_thread, uncaughtExceptionHandler);
            }
            if(jobject contextClassLoader = threadInitializationData->getContextClassLoader(env)){
                Java::Runtime::Thread::setContextClassLoader(env, java_thread, contextClassLoader);
            }
            threadInitializationData->clear(env);
        }
        if(threadData){
            if(threadInitializationData){
                auto locker = QtJambiObjectData::writeLock();
                threadInitializationData = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(qt_thread, nullptr);
            }
            if(threadInitializationData)
                delete threadInitializationData;
        }else{
            threadData = new QThreadObjectData();
            init = threadData;
            {
                auto locker = QtJambiObjectData::writeLock();
                threadData = QtJambiObjectData::setUserData<QThreadObjectData>(qt_thread, threadData);
                if(threadInitializationData)
                    threadInitializationData = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(qt_thread, nullptr);
            }
            if(threadData)
                delete threadData;
            if(threadInitializationData)
                delete threadInitializationData;
        }
        if(init)
            init->initializeAdopted(qt_thread);
        Java::QtCore::Internal::QThread::setJavaThreadReference(env, javaQThread, java_thread);
        jint associationHashcode = Java::QtJambi::NativeUtility::createAssociation(env, java_thread, javaQThread);
        Java::QtJambi::ThreadUtility::setThreadInterruptible(env, javaQThread, java_thread, true);
        EventDispatcherCheck::adoptThread(env, java_thread, qt_thread, threadData, associationHashcode, link, &thread_cleaner);
        env->DeleteLocalRef(javaQThread);
    }
    return java_thread;
}

jobject fromQThread(JNIEnv * env, jobject java_qthread, QThread *thread, const QSharedPointer<QtJambiLink>& link)
{
    Q_ASSERT(link);
    QThreadData* threadData = QThreadData::get2(thread);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    if(thread->isCurrentThread()){
#else
    if(threadData->threadId.loadRelaxed() == QThread::currentThreadId()){
#endif
        return adoptCurrentJavaThread(env, thread, link);
    }else{
        if(thread->isRunning()){
            if(!threadData->isAdopted || thread->eventDispatcher()){
                QObject* initializer = new QObject();
                QObject::connect(initializer, &QObject::destroyed, initializer, [wrapper = JObjectWrapper(env, java_qthread)]() mutable {
                    if(JniEnvironment env{0}){
                        try{
                            wrapper.clear(env);
                        }catch(...){}
                    }
                }, Qt::DirectConnection);
                initializer->moveToThread(thread);
                initializer->deleteLater();
            }else if(link->ownership()==QtJambiLink::Ownership::Java){
                QThreadAdoptionObjectData* t = new QThreadAdoptionObjectData(env, java_qthread);
                {
                    auto locker = QtJambiObjectData::writeLock();
                    t = QtJambiObjectData::setUserData<QThreadAdoptionObjectData>(thread, t);
                }
                if(t)
                    delete t;
            }
        }else if(!thread->isFinished()){
            if(!threadData->isAdopted){
                QObject::connect(thread, &QThread::started, thread, [wrapper = JObjectWrapper(env, java_qthread)]() mutable {
                    if(JniEnvironment env{0}){
                        try{
                            wrapper.clear(env);
                        }catch(...){}
                    }
                }, Qt::DirectConnection);
            }else if(link->ownership()==QtJambiLink::Ownership::Java){
                QThreadAdoptionObjectData* t = new QThreadAdoptionObjectData(env, java_qthread);
                {
                    auto locker = QtJambiObjectData::writeLock();
                    t = QtJambiObjectData::setUserData<QThreadAdoptionObjectData>(thread, t);
                }
                if(t)
                    delete t;
            }
        }
    }
    return nullptr;
}

} // namespace ThreadPrivate

jobject ThreadAPI::findJThreadForQThread(JNIEnv * env, QtJambiNativeID thread_nid)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? static_cast<QThread*>(link->qobject()) : nullptr;
    QtJambiAPI::checkNullPointer(env, thread);
    return ThreadPrivate::fromQThread(env, link->getJavaObjectLocalRef(env), thread, link);
}

QThreadStorage<EventDispatcherCheckPointer> EventDispatcherCheck::Instance;

void EventDispatcherCheck::adoptThread(JNIEnv *env, jobject jthreadObject, QThread* thread, QThreadObjectData* tdata, jint associationHashcode, QWeakPointer<QtJambiLink>&& wlink, CleanupFunction _cleaner){
    Qt::HANDLE threadId = nullptr;
    bool isAdoptedQThread = false;
    if(thread){
        if(QThreadData* td = QThreadData::get2(thread)){
            threadId = td->threadId.loadRelaxed();
            isAdoptedQThread = td->isAdopted;
        }
    }else{
        threadId = QThread::currentThreadId();
    }
    EventDispatcherCheck* instance = new EventDispatcherCheck(*new Data{jthreadObject ? env->NewWeakGlobalRef(jthreadObject) : nullptr,
                                                                        thread,
                                                                        threadId,
                                                                        isAdoptedQThread, associationHashcode,
                                                                        std::move(wlink), {}}, _cleaner);
    QTJAMBI_INTERNAL_METHOD_CALL("EventDispatcherCheck::EventDispatcherCheck()")
    if(thread && !tdata){
        auto locker = QtJambiObjectData::readLock();
        tdata = QtJambiObjectData::userData<QThreadObjectData>(thread);
    }
    if(tdata){
        tdata->p->m_finalActions = instance->m_data->m_finalActions;
        instance->m_data->m_mutex = tdata->p->m_mutex;
    }else{
        instance->m_data->m_mutex.reset(new QMutex());
    }
    EventDispatcherCheck::Instance.localData() = instance;
}

void EventDispatcherCheck::detach(JNIEnv *env){
    EventDispatcherCheckPointer instance;
    instance.swap(EventDispatcherCheck::Instance.localData());
    if(instance){
        instance->finalize(env);
    }
}

bool EventDispatcherCheck::isAlive(){
    return EventDispatcherCheck::Instance.localData();
}

EventDispatcherCheck::EventDispatcherCheck(Data& data, CleanupFunction _cleaner)
    : QSharedData(),
    m_data(&data),
    m_cleaner(_cleaner) {}

EventDispatcherCheck::Data::~Data(){
}

EventDispatcherCheck::~EventDispatcherCheck(){
    finalize(nullptr);
}

void EventDispatcherCheck::finalize(JNIEnv *env){
    if(m_cleaner || m_data){
        Data* data = m_data;
        CleanupFunction cleaner = m_cleaner;
        m_data = nullptr;
        m_cleaner = nullptr;
        QThreadObjectData* threadUserData{nullptr};
        if(QThread* thread = data ? data->m_thread.data() : nullptr){
            auto locker = QtJambiObjectData::readLock();
            threadUserData = QtJambiObjectData::userData<QThreadObjectData>(thread);
        }
        try{
            if(!QCoreApplicationPrivate::is_app_closing && cleaner){
                if(threadUserData)
                    threadUserData->p->m_finalActions.clear();
                cleaner(env, data);
            }else if(data){
                QList<QtJambiUtils::Runnable> finalActions;
                if(threadUserData)
                    threadUserData->p->m_finalActions.clear();
                {
                    MutexLocker locker(data->m_mutex.data());
                    data->m_finalActions->swap(finalActions);
                }
                while(!finalActions.isEmpty()){
                    finalActions.takeFirst()();
                }
                if(threadUserData && !threadUserData->purgeOnExit()){
                    if(QThread* thread = data->m_thread.data()){
                        auto locker = QtJambiObjectData::writeLock();
                        threadUserData = QtJambiObjectData::setUserData<QThreadObjectData>(thread, nullptr);
                    }
                    if(threadUserData)
                        delete threadUserData;
                }
                delete data;
            }
        } catch (const std::exception& e) {
            qCWarning(DebugAPI::internalCategory, "%s", e.what());
        } catch (...) {
        }
    }
}

LinkInvalidator::LinkInvalidator(QSharedPointer<QtJambiLink>&& link) : AbstractThreadEvent(), m_link(std::move(link)) {}
LinkInvalidator::LinkInvalidator(const LinkInvalidator& other) : AbstractThreadEvent(other), m_link(other.m_link) {}
LinkInvalidator* LinkInvalidator::clone() const
{
    return new LinkInvalidator(*this);
}
void LinkInvalidator::execute() {
    if(JniEnvironment env{200}){
        m_link->invalidate(env);
    }
    m_link.clear();
}

void QThreadObjectData::deleteAtThreadEnd(QObject* object){
    MutexLocker locker(p->m_mutex.data());
    Q_UNUSED(locker)
    p->m_objectsForDeletion.append(QPointer<QObject>(object));
}


void QThreadObjectData::doAtThreadEnd(QtJambiUtils::Runnable&& action){
    if(QSharedPointer<QList<QtJambiUtils::Runnable>> finalActions = p->m_finalActions){
        MutexLocker locker(p->m_mutex.data());
        finalActions->append(std::move(action));
    }
}

void ThreadAPI::initializeThread(JNIEnv *env, QtJambiNativeID thread_nid, jobject threadGroup)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? reinterpret_cast<QThread*>(link->pointer()) : nullptr;
    QtJambiAPI::checkNullPointer(env, thread);
    QThreadObjectData* threadData;
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(!threadData || !threadInitializationData){
        QThreadObjectData* _threadData{nullptr};
        QThreadInitializationObjectData* _threadInitializationData{nullptr};
        if(!threadData){
            threadData = _threadData = new QThreadObjectData();
            threadData->initializeDefault(thread);
        }
        if(!threadInitializationData){
            threadInitializationData = _threadInitializationData = new QThreadInitializationObjectData(env, threadGroup);
        }
        auto locker = QtJambiObjectData::writeLock();
        if(_threadInitializationData)
            QtJambiObjectData::setUserData<QThreadInitializationObjectData>(thread, _threadInitializationData);
        if(_threadData)
            QtJambiObjectData::setUserData<QThreadObjectData>(thread, _threadData);
    }
    jobject current_jthread = Java::Runtime::Thread::currentThread(env);
    jobject contextClassLoader = Java::Runtime::Thread::getContextClassLoader(env, current_jthread);
    if(!contextClassLoader){
        contextClassLoader = Java::Runtime::Class::getClassLoader(env, Java::QtCore::QThread::getClass(env));
    }
    threadInitializationData->setContextClassLoader(env, contextClassLoader);
    threadInitializationData->setDaemon(Java::Runtime::Thread::isDaemon(env, current_jthread));
    QSharedPointer<QMetaObject::Connection> connection(new QMetaObject::Connection());
    *connection = QObject::connect(thread, &QThread::started, [connection](){
        JniEnvironment env;
        QObject::disconnect(*connection);
    });
}

void ThreadAPI::setDaemon(JNIEnv *env, QtJambiNativeID thread_nid, bool daemon)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? reinterpret_cast<QThread*>(link->pointer()) : nullptr;
    QtJambiAPI::checkNullPointer(env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(!threadInitializationData){
        QThreadInitializationObjectData* d = new QThreadInitializationObjectData();
        threadInitializationData = d;
        {
            auto locker = QtJambiObjectData::writeLock();
            d = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(thread, d);
        }
        if(d)
            delete d;
    }
    threadInitializationData->setDaemon(daemon);
}

bool ThreadAPI::isDaemon(JNIEnv *__jni_env, QtJambiNativeID thread_nid)
{
    QThread* thread = qtjambi_cast<QThread*>(thread_nid);
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(threadInitializationData){
        return threadInitializationData->isDaemon();
    }
    return true;
}

void ThreadAPI::setName(JNIEnv *__jni_env, QtJambiNativeID thread_nid, jstring name)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? reinterpret_cast<QThread*>(link->pointer()) : nullptr;
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(!threadInitializationData){
        QThreadInitializationObjectData* d = new QThreadInitializationObjectData();
        threadInitializationData = d;
        {
            auto locker = QtJambiObjectData::writeLock();
            d = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(thread, d);
        }
        if(d)
            delete d;
    }
    QString _name = qtjambi_cast<QString>(__jni_env, name);
    threadInitializationData->setName(_name.toUtf8());
}

jstring ThreadAPI::getName(JNIEnv *__jni_env, QtJambiNativeID thread_nid)
{
    QThread* thread = qtjambi_cast<QThread*>(thread_nid);
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(threadInitializationData){
        return qtjambi_cast<jstring>(__jni_env, QLatin1String(threadInitializationData->getName()));
    }
    return nullptr;
}

jobject ThreadAPI::getThreadGroup(JNIEnv *__jni_env, QtJambiNativeID thread_nid)
{
    QThread* thread = qtjambi_cast<QThread*>(thread_nid);
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(threadInitializationData){
        return __jni_env->NewLocalRef(threadInitializationData->getThreadGroup());
    }
    return nullptr;
}

void ThreadAPI::setUncaughtExceptionHandler(JNIEnv *__jni_env, QtJambiNativeID thread_nid, jobject handler)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? reinterpret_cast<QThread*>(link->pointer()) : nullptr;
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(!threadInitializationData){
        QThreadInitializationObjectData* d = new QThreadInitializationObjectData();
        threadInitializationData = d;
        {
            auto locker = QtJambiObjectData::writeLock();
            d = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(thread, d);
        }
        if(d)
            delete d;
    }
    threadInitializationData->setUncaughtExceptionHandler(__jni_env, handler);
}

jobject ThreadAPI::getUncaughtExceptionHandler(JNIEnv *__jni_env, QtJambiNativeID thread_nid)
{
    QThread* thread = qtjambi_cast<QThread*>(thread_nid);
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(threadInitializationData){
        return threadInitializationData->getUncaughtExceptionHandler(__jni_env);
    }
    return nullptr;
}

void ThreadAPI::setContextClassLoader(JNIEnv *__jni_env, QtJambiNativeID thread_nid, jobject cl)
{
    QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(thread_nid);
    QThread* thread = link ? reinterpret_cast<QThread*>(link->pointer()) : nullptr;
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(!threadInitializationData){
        QThreadInitializationObjectData* d = new QThreadInitializationObjectData();
        threadInitializationData = d;
        {
            auto locker = QtJambiObjectData::writeLock();
            d = QtJambiObjectData::setUserData<QThreadInitializationObjectData>(thread, d);
        }
        if(d)
            delete d;
    }
    threadInitializationData->setContextClassLoader(__jni_env, cl);
}

jobject ThreadAPI::getContextClassLoader(JNIEnv *__jni_env, QtJambiNativeID thread_nid)
{
    QThread* thread = qtjambi_cast<QThread*>(thread_nid);
    QtJambiAPI::checkNullPointer(__jni_env, thread);
    QThreadInitializationObjectData* threadInitializationData;
    {
        auto locker = QtJambiObjectData::readLock();
        threadInitializationData = QtJambiObjectData::userData<QThreadInitializationObjectData>(thread);
    }
    if(threadInitializationData){
        return threadInitializationData->getContextClassLoader(__jni_env);
    }
    return nullptr;
}

void ThreadAPI::initializeCurrentThread(JNIEnv *env)
{
    if(QThread* currentQThread = ThreadPrivate::currentThread()){
        QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(currentQThread);
        if(!link){
            jobject javaQThread = Java::QtCore::Internal::QThread::newInstance(env, nullptr);
            link = QtJambiLink::createLinkForNativeQObject(env, javaQThread, currentQThread);
            link->setCppOwnership(env);
        }
        ThreadPrivate::adoptCurrentJavaThread(env, currentQThread, link);
    }else{
        fprintf(stderr, "QThread::currentThread() returning nullptr");
    }
}

void ThreadPrivate::initializeMainThread(JNIEnv *__jni_env)
{
    static bool initialized = false;
    if(!initialized){
        initialized = true;
        QCoreApplicationPrivate::theMainThread.storeRelease(reinterpret_cast<QThread*>(1));
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        QCoreApplicationPrivate::theMainThreadId.storeRelaxed(reinterpret_cast<void*>(1));
#endif
        QThread* currentQThread = QThread::currentThread();
        QThreadObjectData* threadData;
        {
            auto locker = QtJambiObjectData::readLock();
            threadData = QtJambiObjectData::userData<QThreadObjectData>(currentQThread);
        }
        if(threadData)
            threadData->reinitializeMain(currentQThread);
        QCoreApplicationPrivate::theMainThread.storeRelease(currentQThread);
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
        QCoreApplicationPrivate::theMainThreadId.storeRelaxed(QThreadData::get2(currentQThread)->threadId.loadRelaxed());
#else
        QThreadObjectData::theMainThreadId.storeRelaxed(QThreadData::get2(currentQThread)->threadId.loadRelaxed());
#endif
        (void)qtjambi_cast<jobject>(__jni_env, currentQThread);
    }
}

