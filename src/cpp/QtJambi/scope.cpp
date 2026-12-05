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

#include "pch_p.h"
#include <variant>

DoFinally::DoFinally(QtJambiUtils::Runnable&& _action) : action(std::move(_action))
{

}

DoFinally::~DoFinally(){
    QtJambiExceptionInhibitor __exnHandler;
    try{
        if(action)
            action();
    }catch(const JavaException& exn){
        if(DefaultJniEnvironment env{200}){
            __exnHandler.handle(env, exn, nullptr);
        }else qCWarning(DebugAPI::internalCategory, "%s", exn.what());
    } catch (const std::exception& e) {
        qCWarning(DebugAPI::internalCategory, "%s", e.what());
    } catch (...) {
    }
}

bool invalidateCollection(JNIEnv *env, jobject java_collection);
bool forcedInvalidateCollection(JNIEnv *env, jobject java_collection);
bool invalidateArray(JNIEnv *env, jobjectArray java_array);
bool forcedInvalidateArray(JNIEnv *env, jobjectArray java_array);
void invalidateLink(JNIEnv *env, const QSharedPointer<QtJambiLink>& link, bool forced);
void invalidateBorrowedLink(JNIEnv *env, const QSharedPointer<QtJambiLink>& link);

// Final actions of a scope. Invalidations are stored as typed entries instead of
// Runnable lambdas, because each Runnable with a functor needs two heap allocations
// (functor and RunnablePrivate). All entry kinds share one vector to keep LIFO order.
struct QtJambiScopeLinkInvalidation{
    QWeakPointer<QtJambiLink> link;
    JNIEnv* env; // nullptr: persistent, the environment is obtained when run
    bool forced;
    bool scheduled; // this entry set the link's IsScheduledForInvalidation flag and resets it when run
    const void* pointer; // not nullptr: the link is on the thread's scheduled link stack under this pointer
    const QtJambiLink* key; // identifies the stack item, never dereferenced
};

// Thread-local stack of wrappers created for native pointers that are scheduled for
// invalidation after use. Such wrappers are not registered in the pointer table.
// Nested overrides converting the same pointer (e.g. notify -> event -> actionEvent)
// find the wrapper here and get the same Java object instead of a second wrapper.
class QtJambiScheduledLinkStack{
public:
    static void push(const void* pointer, const QSharedPointer<QtJambiLink>& link);
    static void remove(const void* pointer, const QtJambiLink* key);
    static jobject find(JNIEnv *env, const void* pointer, jclass clazz);
private:
    struct Item{
        const void* pointer;
        const QtJambiLink* key; // identifies the item, never dereferenced
        QWeakPointer<QtJambiLink> link;
    };
    struct Holder;
    static QVector<Item>* items();
};

namespace{
enum class ScheduledLinkStackState : quint8 { Uninitialized, Alive, Destroyed };
// trivially destructible, hence still accessible while thread-local objects are destroyed
thread_local ScheduledLinkStackState tl_scheduledLinkStackState = ScheduledLinkStackState::Uninitialized;
}

struct QtJambiScheduledLinkStack::Holder{
    QVector<Item> items;
    Holder(){ tl_scheduledLinkStackState = ScheduledLinkStackState::Alive; }
    ~Holder(){ tl_scheduledLinkStackState = ScheduledLinkStackState::Destroyed; }
};

QVector<QtJambiScheduledLinkStack::Item>* QtJambiScheduledLinkStack::items(){
    if(tl_scheduledLinkStackState==ScheduledLinkStackState::Destroyed)
        return nullptr;
    static thread_local Holder holder;
    return &holder.items;
}

void QtJambiScheduledLinkStack::push(const void* pointer, const QSharedPointer<QtJambiLink>& link){
    if(QVector<Item>* stack = items())
        stack->append(Item{pointer, link.data(), link.toWeakRef()});
}

void QtJambiScheduledLinkStack::remove(const void* pointer, const QtJambiLink* key){
    if(tl_scheduledLinkStackState!=ScheduledLinkStackState::Alive)
        return;
    if(QVector<Item>* stack = items()){
        // usually the top item since scopes end in reverse order
        for(qsizetype i = stack->size()-1; i>=0; --i){
            const Item& item = stack->at(i);
            if(item.pointer==pointer && item.key==key){
                stack->remove(i);
                return;
            }
        }
    }
}

jobject QtJambiScheduledLinkStack::find(JNIEnv *env, const void* pointer, jclass clazz){
    if(tl_scheduledLinkStackState!=ScheduledLinkStackState::Alive)
        return nullptr;
    if(QVector<Item>* stack = items()){
        for(qsizetype i = stack->size()-1; i>=0; --i){
            const Item& item = stack->at(i);
            if(item.pointer==pointer){
                QSharedPointer<QtJambiLink> link = item.link.toStrongRef();
                // the flag is reset when the scheduling entry runs; an item whose entry ran
                // on another thread is stale and must not be returned
                if(link && link->isScheduledForInvalidation()){
                    if(jobject o = link->getJavaObjectLocalRef(env)){
                        if(env->IsInstanceOf(o, clazz))
                            return o;
                        env->DeleteLocalRef(o);
                    }
                }
            }
        }
    }
    return nullptr;
}

jobject findScheduledJavaObjectForPointer(JNIEnv *env, const void* pointer, jclass clazz){
    return QtJambiScheduledLinkStack::find(env, pointer, clazz);
}

enum class QtJambiScopeInvalidationKind : quint8 { Object, ForcedObject, Container, ForcedContainer, Array, ForcedArray };

struct QtJambiScopeObjectInvalidation{
    JObjectWrapper persistentObject; // used if env is nullptr
    JNIEnv* env;
    jobject localObject;
    QtJambiScopeInvalidationKind kind;
};

typedef std::variant<QtJambiUtils::Runnable, QtJambiScopeLinkInvalidation, QtJambiScopeObjectInvalidation> QtJambiScopeEntry;

class QtJambiScopePrivate : public QVector<QtJambiScopeEntry>
{
public:
    QtJambiScopePrivate();
    virtual ~QtJambiScopePrivate();
    virtual QtJambiLink * link() const;
    virtual jobject getJavaObjectLocalRef(JNIEnv *env) const;
    // called by ~QtJambiScope instead of delete after all final actions ran
    virtual void release();
    static jobject getJavaObjectLocalRef(JNIEnv *env, QtJambiScope& scope){
        Q_ASSERT(scope.d);
        return scope.d->getJavaObjectLocalRef(env);
    }
    static void addEntry(QtJambiScope& scope, QtJambiScopeEntry&& entry);
    static void run(QtJambiScopeEntry& entry);
    // Marks the scope as bound to the local frame of env. Used by the JniEnvironmentScope
    // classes: their scope member is destroyed before the environment pops its local frame,
    // on the same thread, so local references and env stay valid for all final actions.
    static void bindToFrame(QtJambiScope& scope, JNIEnv* env);
    // persistent invalidation entries (global reference, own JNI environment when run)
    // are not necessary if the scope is bound to the frame of env
    static bool isBoundToFrame(const QtJambiScope& scope, JNIEnv* env){
        return env && scope.d && scope.d->m_frameEnv==env;
    }
protected:
    JNIEnv* m_frameEnv = nullptr;
};

namespace QtJambiPrivate{
jobject getJavaObjectLocalRef(JNIEnv *env, QtJambiScope& scope){
    return QtJambiScopePrivate::getJavaObjectLocalRef(env, scope);
}
}

QtJambiScopePrivate::QtJambiScopePrivate() : QVector<QtJambiScopeEntry>() {}
QtJambiScopePrivate::~QtJambiScopePrivate(){}
QtJambiLink *QtJambiScopePrivate::link() const { return nullptr; }
jobject QtJambiScopePrivate::getJavaObjectLocalRef(JNIEnv *) const { return nullptr; }
void QtJambiScopePrivate::release() { delete this; }

// Scope data with an optional link. Instances are recycled through a small
// thread-local pool, so that shell calls (one scope per call) and scopes with
// final actions do not need a heap allocation for the scope data and for the
// action vector's buffer each time.
class QtJambiScopePrivateLink : public QtJambiScopePrivate
{
public:
    // by value: temporaries and moved links are passed on without reference counting
    static QtJambiScopePrivateLink* acquire(QSharedPointer<QtJambiLink> link);
    QtJambiLink * link() const override;
    jobject getJavaObjectLocalRef(JNIEnv *env) const override;
    void release() override;
private:
    QtJambiScopePrivateLink() = default;
    struct Pool;
    struct PoolHolder;
    static Pool* pool();
    QSharedPointer<QtJambiLink> m_link;
    QtJambiScopePrivateLink* m_next = nullptr;
};

struct QtJambiScopePrivateLink::Pool{
    // keeps the per-thread memory small
    static constexpr int MaxEntries = 8;
    static constexpr qsizetype MaxCapacity = 16;
    QtJambiScopePrivateLink* head = nullptr;
    int count = 0;
};

namespace{
enum class ScopePoolState : quint8 { Uninitialized, Alive, Destroyed };
// trivially destructible, hence still accessible while thread-local objects are destroyed
thread_local ScopePoolState tl_scopePoolState = ScopePoolState::Uninitialized;
}

struct QtJambiScopePrivateLink::PoolHolder{
    Pool pool;
    PoolHolder(){ tl_scopePoolState = ScopePoolState::Alive; }
    ~PoolHolder(){
        // runs after JNI thread detach: pooled entries hold neither a link nor final actions
        tl_scopePoolState = ScopePoolState::Destroyed;
        while(QtJambiScopePrivateLink* entry = pool.head){
            pool.head = entry->m_next;
            delete entry;
        }
        pool.count = 0;
    }
};

QtJambiScopePrivateLink::Pool* QtJambiScopePrivateLink::pool(){
    if(tl_scopePoolState==ScopePoolState::Destroyed)
        return nullptr;
    // first use constructs the holder and marks the pool as alive
    static thread_local PoolHolder holder;
    return &holder.pool;
}

QtJambiScopePrivateLink* QtJambiScopePrivateLink::acquire(QSharedPointer<QtJambiLink> link){
    QtJambiScopePrivateLink* result = nullptr;
    if(Pool* p = pool()){
        if((result = p->head)){
            p->head = result->m_next;
            --p->count;
            result->m_next = nullptr;
        }
    }
    if(!result)
        result = new QtJambiScopePrivateLink();
    result->m_link = std::move(link);
    return result;
}

void QtJambiScopePrivateLink::release(){
    Q_ASSERT(isEmpty());
    // releasing the link may call Java; do it before touching the pool
    m_link.reset();
    m_frameEnv = nullptr;
    Pool* p = pool();
    if(p && p->count < Pool::MaxEntries && capacity() <= Pool::MaxCapacity){
        m_next = p->head;
        p->head = this;
        ++p->count;
    }else{
        delete this;
    }
}

void QtJambiScopePrivate::bindToFrame(QtJambiScope& scope, JNIEnv* env){
    if(!env)
        return;
    if(!scope.d)
        scope.d = QtJambiScopePrivateLink::acquire({});
    scope.d->m_frameEnv = env;
}

namespace QtJambiPrivate{
void bindScopeToFrame(QtJambiScope& scope, JNIEnv *env){
    QtJambiScopePrivate::bindToFrame(scope, env);
}
}

QtJambiLink *QtJambiScopePrivateLink::link() const { return m_link.data(); }
jobject QtJambiScopePrivateLink::getJavaObjectLocalRef(JNIEnv *env) const { return m_link ? m_link->getJavaObjectLocalRef(env) : nullptr; }

class QtJambiScopePrivateObject : public QtJambiScopePrivate
{
public:
    QtJambiScopePrivateObject(JNIEnv* env, jobject object);
    QtJambiLink * link() const override;
    jobject getJavaObjectLocalRef(JNIEnv *env) const override;
private:
    JNIEnv* m_env;
    jobject m_object;
};

QtJambiScopePrivateObject::QtJambiScopePrivateObject(JNIEnv* env, jobject object) : QtJambiScopePrivate(), m_env(env), m_object(object) {}
QtJambiLink *QtJambiScopePrivateObject::link() const {
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(m_env, m_object))
        return link.data();
    else return nullptr;
}

jobject QtJambiScopePrivateObject::getJavaObjectLocalRef(JNIEnv *) const { return m_env->NewLocalRef(m_object); }

QtJambiLinkScope::QtJambiLinkScope(const QSharedPointer<QtJambiLink>& _link)
 : QtJambiScope(*QtJambiScopePrivateLink::acquire(_link)){

}

QtJambiLink * QtJambiLinkScope::link() const{
    return reinterpret_cast<QtJambiLink *>(relatedNativeID());
}

QtJambiScope::QtJambiScope() : d(nullptr) {}

QtJambiScope::QtJambiScope(QtJambiNativeID nativeId)
    : d(!nativeId ? nullptr : QtJambiScopePrivateLink::acquire(QtJambiLink::fromNativeId(nativeId)))
{
}

QtJambiScope::QtJambiScope(JNIEnv *env, jobject object)
    : d(object ? new QtJambiScopePrivateObject(env, object) : nullptr)
{
}

QtJambiScope::QtJambiScope(QtJambiShell* shell)
    : d(nullptr)
{
    if(shell){
        if(QSharedPointer<QtJambiLink> link = static_cast<QtJambiShellImpl*>(shell)->link())
            d = QtJambiScopePrivateLink::acquire(std::move(link));
    }
}

QtJambiScope::QtJambiScope(QtJambiScopePrivate& _d)
    :d(&_d)
{
}

QtJambiScope::~QtJambiScope(){
    if(d){
        while(!d->isEmpty()){
            try {
                QtJambiScopeEntry entry = d->takeLast();
                QtJambiScopePrivate::run(entry);
            }catch(const JavaException& exn){
                if(DefaultJniEnvironment env{200}){
                    exn.report(env);
                }
                else qCWarning(DebugAPI::internalCategory, "%s", exn.what());
            } catch (const std::exception& e) {
                qCWarning(DebugAPI::internalCategory, "%s", e.what());
            } catch (...) {
            }
        }
        d->release();
    }
}

void QtJambiScopePrivate::addEntry(QtJambiScope& scope, QtJambiScopeEntry&& entry){
    if(!scope.d)
        scope.d = QtJambiScopePrivateLink::acquire({});
    scope.d->append(std::move(entry));
}

static void invalidateObject(JNIEnv *env, jobject object, QtJambiScopeInvalidationKind kind){
    switch(kind){
    case QtJambiScopeInvalidationKind::Object:
        InvalidateAfterUse::invalidate(env, object);
        break;
    case QtJambiScopeInvalidationKind::ForcedObject:
        InvalidateAfterUse::forcedInvalidate(env, object);
        break;
    case QtJambiScopeInvalidationKind::Container:
        (void)invalidateCollection(env, object);
        break;
    case QtJambiScopeInvalidationKind::ForcedContainer:
        (void)forcedInvalidateCollection(env, object);
        break;
    case QtJambiScopeInvalidationKind::Array:
        (void)invalidateArray(env, jobjectArray(object));
        break;
    case QtJambiScopeInvalidationKind::ForcedArray:
        (void)forcedInvalidateArray(env, jobjectArray(object));
        break;
    }
}

// Wrappers newly created for an argument (entry with pointer) take the short path
// with a single Java call; all others are invalidated as before.
static void invalidateScheduledLink(JNIEnv *env, const QSharedPointer<QtJambiLink>& link, const QtJambiScopeLinkInvalidation& entry){
    if(entry.pointer && !entry.forced)
        invalidateBorrowedLink(env, link);
    else
        invalidateLink(env, link, entry.forced);
}

void QtJambiScopePrivate::run(QtJambiScopeEntry& entry){
    if(QtJambiUtils::Runnable* action = std::get_if<QtJambiUtils::Runnable>(&entry)){
        (*action)();
    }else if(QtJambiScopeLinkInvalidation* linkInvalidation = std::get_if<QtJambiScopeLinkInvalidation>(&entry)){
        QSharedPointer<QtJambiLink> link = linkInvalidation->link.toStrongRef();
        if(linkInvalidation->pointer)
            QtJambiScheduledLinkStack::remove(linkInvalidation->pointer, linkInvalidation->key);
        if(!link)
            return;
        if(linkInvalidation->scheduled)
            link->unscheduleInvalidation();
        if(linkInvalidation->env){
            QtJambiExceptionInhibitor __exnHandler;
            try{
                invalidateScheduledLink(linkInvalidation->env, link, *linkInvalidation);
            }catch(const JavaException& exn){
                __exnHandler.handle(linkInvalidation->env, exn, nullptr);
            } catch (const std::exception& e) {
                qCWarning(DebugAPI::internalCategory, "%s", e.what());
            } catch (...) {
            }
        }else{
            if(JniEnvironmentExceptionInhibitor env{200}){
                try{
                    invalidateScheduledLink(env, link, *linkInvalidation);
                }catch(const JavaException& exn){
                    env.handleException(exn, nullptr);
                } catch (const std::exception& e) {
                    qCWarning(DebugAPI::internalCategory, "%s", e.what());
                } catch (...) {
                }
            }
        }
    }else if(QtJambiScopeObjectInvalidation* objectInvalidation = std::get_if<QtJambiScopeObjectInvalidation>(&entry)){
        if(objectInvalidation->env){
            QtJambiExceptionInhibitor __exnHandler;
            try{
                invalidateObject(objectInvalidation->env, objectInvalidation->localObject, objectInvalidation->kind);
            }catch(const JavaException& exn){
                __exnHandler.handle(objectInvalidation->env, exn, nullptr);
            } catch (const std::exception& e) {
                qCWarning(DebugAPI::internalCategory, "%s", e.what());
            } catch (...) {
            }
        }else if(JniEnvironmentExceptionInhibitor env{200}){
            try{
                invalidateObject(env, objectInvalidation->persistentObject.object(env), objectInvalidation->kind);
                objectInvalidation->persistentObject.clear(env);
            }catch(const JavaException& exn){
                env.handleException(exn, nullptr);
            } catch (const std::exception& e) {
                qCWarning(DebugAPI::internalCategory, "%s", e.what());
            } catch (...) {
            }
        }
    }
}

void QtJambiScope::addDeletion(QMetaType metaType, void* pointer){
    addFinalAction([metaType,pointer](){metaType.destroy(pointer);});
}

static QtJambiScopeEntry objectInvalidation(const QtJambiScope& scope, JNIEnv *env, jobject object, bool persistent, QtJambiScopeInvalidationKind kind){
    // a scope bound to the frame of env keeps the local reference valid: no global reference needed
    if(persistent && !QtJambiScopePrivate::isBoundToFrame(scope, env))
        return QtJambiScopeObjectInvalidation{JObjectWrapper(env, object), nullptr, nullptr, kind};
    else
        return QtJambiScopeObjectInvalidation{JObjectWrapper(), env, object, kind};
}

// Nested overrides (e.g. notify -> event -> actionEvent) register the same link
// in each of their scopes. Only the outermost registration is kept, so that the
// object is not invalidated before the outermost override returns.
// A forced invalidation is always registered because it is explicitly requested.
static void addLinkInvalidation(QtJambiScope& scope, JNIEnv *env, const QSharedPointer<QtJambiLink>& link, bool persistent, bool forced, const void* pointer = nullptr){
    if(!link)
        return;
    const bool scheduled = link->scheduleInvalidation();
    if(!scheduled && !forced)
        return; // an enclosing scope invalidates the link
    // only the scheduling entry puts the link on the stack, it also removes it again
    if(!scheduled)
        pointer = nullptr;
    // a scope bound to the frame of env runs the entry with env: no own JNI environment needed
    if(persistent && QtJambiScopePrivate::isBoundToFrame(scope, env))
        persistent = false;
    QtJambiScopePrivate::addEntry(scope, QtJambiScopeLinkInvalidation{link.toWeakRef(), persistent ? nullptr : env, forced, scheduled, pointer, link.data()});
    if(pointer)
        QtJambiScheduledLinkStack::push(pointer, link);
}

static void addLinkInvalidation(QtJambiScope& scope, JNIEnv *env, QtJambiNativeID nativeId, bool persistent, bool forced){
    addLinkInvalidation(scope, env, QtJambiLink::fromNativeId(nativeId), persistent, forced);
}

// Schedules the invalidation of a wrapper newly created for pointer and makes it
// findable for nested conversions of the same pointer on this thread.
void addLinkInvalidationForPointer(QtJambiScope& scope, JNIEnv *env, const QSharedPointer<QtJambiLink>& link, const void* pointer){
    addLinkInvalidation(scope, env, link, true, false, pointer);
}

void QtJambiScope::addObjectInvalidation(JNIEnv *env, jobject object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::Object));
}

void QtJambiScope::addObjectInvalidation(JNIEnv *env, QtJambiNativeID nativeId, bool persistent){
    if(!nativeId)
        return;
    addLinkInvalidation(*this, env, nativeId, persistent, false);
}

void QtJambiScope::addForcedObjectInvalidation(JNIEnv *env, jobject object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::ForcedObject));
}

void QtJambiScope::addForcedObjectInvalidation(JNIEnv *env, QtJambiNativeID nativeId, bool persistent){
    if(!nativeId)
        return;
    addLinkInvalidation(*this, env, nativeId, persistent, true);
}

void QtJambiScope::addContainerInvalidation(JNIEnv *env, jobject object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::Container));
}

void QtJambiScope::addForcedContainerInvalidation(JNIEnv *env, jobject object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::ForcedContainer));
}

void QtJambiScope::addArrayInvalidation(JNIEnv *env, jobjectArray object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::Array));
}

void QtJambiScope::addForcedArrayInvalidation(JNIEnv *env, jobjectArray object, bool persistent){
    if(!object)
        return;
    QtJambiScopePrivate::addEntry(*this, objectInvalidation(*this, env, object, persistent, QtJambiScopeInvalidationKind::ForcedArray));
}

void QtJambiScope::addFinalAction(QtJambiUtils::Runnable&& action){
    QtJambiScopePrivate::addEntry(*this, std::move(action));
}

QtJambiNativeID QtJambiScope::relatedNativeID() const{
    return d ? QtJambiNativeID(jlong(d->link())) : InvalidNativeID;
}

