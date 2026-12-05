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

#ifndef QTJAMBI_FUNCTIONPOINTER_H
#define QTJAMBI_FUNCTIONPOINTER_H

#include "global.h"
#include "qtjambiapi.h"
#include "typetests.h"
#include <QtCore/QVector>
#include <QtCore/QQueue>
#include <QtCore/QHash>
#include <QtCore/QMutex>
#include <QtCore/QReadWriteLock>
#include <QtCore/qlogging.h>
#include <atomic>
#include <memory>
#include <functional>
#include <limits>
#include <utility>
#include <type_traits>

#if Q_CC_MSVC && !defined(QT_DEBUG)
// required because msvc merges the templates as code optimization
QTJAMBI_EXPORT QFunctionPointer template_keep_dummy(QFunctionPointer ptr, ushort n);
#endif

namespace QtJambiAPI {
template<typename Ret, typename... Args>
struct FunctionType{
    typedef Ret(*type)(Args...);
    typedef Ret(signature)(Args...);
};
QTJAMBI_EXPORT uint getJavaObjectIdentity(JNIEnv *env, jobject object);
}//namespace QtJambiAPI

namespace FunctionPointerPrivate{

typedef void(*FunctionPointerDisposer)(QFunctionPointer);

template<typename T>
struct TSize{
    constexpr static size_t size = sizeof(T);
};
template<>
struct TSize<void>{
    constexpr static size_t size = 0;
};

struct FunctionParamTypeInfo{
    bool isPointer;
    bool isReference;
    bool isConst;
    bool isEnum;
    bool isArithmetic;
    size_t sizeOfType;
    const std::type_info& plainTypeId;
    FunctionParamTypeInfo(const FunctionParamTypeInfo& copy)
        : isPointer(copy.isPointer),
          isReference(copy.isReference),
          isConst(copy.isConst),
          isEnum(copy.isEnum),
          isArithmetic(copy.isArithmetic),
          sizeOfType(copy.sizeOfType),
          plainTypeId(copy.plainTypeId)
    {}
public:
    template<typename T>
    static FunctionParamTypeInfo create(){
        return  FunctionParamTypeInfo(std::is_pointer_v<T>,
                                      std::is_reference<T>::value,
                                      std::is_const<std::remove_reference_t<T>>::value,
                                      std::is_enum<T>::value,
                                      std::is_arithmetic<T>::value,
                                      TSize<T>::size,
                                      typeid(std::conditional_t<std::is_pointer_v<T>, std::remove_pointer_t<T>, T>));
    }
private:
    FunctionParamTypeInfo(bool _isPointer,
                          bool _isReference,
                          bool _isConst,
                          bool _isEnum,
                          bool _isArithmetic,
                          size_t _sizeOfType,
                          const std::type_info& _plainTypeId)
        : isPointer(_isPointer),
          isReference(_isReference),
          isConst(_isConst),
          isEnum(_isEnum),
          isArithmetic(_isArithmetic),
          sizeOfType(_sizeOfType),
          plainTypeId(_plainTypeId)
    {}
};

QTJAMBI_EXPORT QFunctionPointer extractFunction(QVector<FunctionParamTypeInfo> functionParamTypeInfos,
                                                         const std::type_info& functionTypeId,
                                                         FunctionPointerDisposer disposer, QFunctionPointer caller);
QTJAMBI_EXPORT QRecursiveMutex* functionPointerLock();
QTJAMBI_EXPORT void registerFunctionPointerCleanup(void* ptr, void(*cleanup)(void*));
QTJAMBI_EXPORT void unregisterFunctionPointerCleanup(void* ptr);
QTJAMBI_EXPORT bool disposeFunction(QFunctionPointer fn);
QTJAMBI_EXPORT void noFunctionAvailable(const std::type_info& functionTypeId);

// Allocated function pointers (default): instead of the count compiled functions and the
// function pointer libraries every function pointer is a thunk allocated at runtime that
// calls `invoker`. The compiled functions and libraries are the legacy option
// (-Dio.qt.legacy-function-pointers=true, see initializeFunctionPointerMode).
// useAllocatedFunctions() is false in legacy mode, if the platform does not support thunks or
// after an allocation failed; then the compiled functions and libraries are used again.
QTJAMBI_EXPORT bool useAllocatedFunctions();
// Returns a new thunk calling `invoker`, or nullptr.
QTJAMBI_EXPORT QFunctionPointer allocateFunction(QFunctionPointer invoker);
// Address of the thunk that invoked the calling invoker. Must be the first call in the invoker.
QTJAMBI_EXPORT QFunctionPointer currentAllocatedFunction() noexcept;
// True if a function pointer library exists for the signature (see extractFunction).
QTJAMBI_EXPORT bool hasFunctionLibrary(const QVector<FunctionParamTypeInfo>& functionParamTypeInfos, const std::type_info& functionTypeId);
// Thunk calling `invoker` for signatures without function pointer library while allocated function
// pointers are disabled; nullptr if the platform does not support it. Does not change the mode.
QTJAMBI_EXPORT QFunctionPointer allocateFallbackFunction(QFunctionPointer invoker);

template<typename Callable>
union storage
{
    storage() {}
    storage(Callable&& clb) : callable(std::forward<Callable>(clb)) {}
    ~storage() {}
    std::decay_t<Callable> callable;
};

template<ushort count, typename Callable, typename Ret, typename... Args>
void setInitialFunction(QQueue<typename QtJambiAPI::FunctionType<Ret, Args...>::type>& freeFunctions);

// Locking rules:
// - m_lock is non-recursive and only ever held around QHash/QQueue operations,
//   never while calling a callable, logging, JNI or disposeFunction().
// - Lock order is functionPointerLock() before m_lock, never the reverse.
// - caller() takes m_lock for reading only to copy the storage pointer and calls the
//   callable without any lock. The shared storage keeps it alive while a concurrent
//   remove()/dispose() takes it out of the hash.
// - alive is constant-initialized and trivially destructible, so caller() can still
//   read it after the static instance has been destroyed (process exit, DLL unload).
template<ushort count, typename Callable, typename Ret, typename... Args>
class CallableHash{
    typedef typename QtJambiAPI::FunctionType<Ret,Args...>::type Fn;
public:
    typedef std::shared_ptr<storage<Callable>> StoragePointer;
private:
    CallableHash();
    ~CallableHash();
    static void cleanup(void* ptr){
        CallableHash* _this = reinterpret_cast<CallableHash*>(ptr);
        QWriteLocker locker(&_this->m_lock);
        _this->hashes.clear();
        _this->freeFunctions.clear();
        _this->s.clear();
    }
public:
    static CallableHash& instance();
    static bool isAlive(){
        return alive.load(std::memory_order_acquire);
    }

    Fn functionOf(size_t hash) const{
        QReadLocker locker(&m_lock);
        return Fn(hashes.key(hash));
    }
    void insert(Fn fn, size_t hash, Callable&& clb){
        StoragePointer stor(new storage<Callable>(std::forward<Callable>(clb)));
        QWriteLocker locker(&m_lock);
        hashes[qintptr(fn)] = hash;
        s[hash] = std::move(stor);
    }
    // Replaces the callable of fn and returns the previous one.
    // The caller has to release it outside of m_lock.
    [[nodiscard]] StoragePointer replace(Fn fn, size_t hash, Callable&& clb){
        StoragePointer stor(new storage<Callable>(std::forward<Callable>(clb)));
        QWriteLocker locker(&m_lock);
        hashes[qintptr(fn)] = hash;
        std::swap(s[hash], stor);
        return stor;
    }
    void dispose(Fn fn){
        StoragePointer stor;
        {
            QWriteLocker locker(&m_lock);
            auto iter = hashes.find(qintptr(fn));
            if(iter!=hashes.end()){
                size_t hash = iter.value();
                hashes.erase(iter);
                stor = s.take(hash);
            }
            freeFunctions.removeAll(fn);
        }
        // stor is released outside of the lock
    }
    void remove(size_t hash){
        Fn fn = nullptr;
        StoragePointer stor;
        {
            QWriteLocker locker(&m_lock);
            auto iter = s.find(hash);
            if(iter==s.end())
                return;
            stor = std::move(iter.value());
            s.erase(iter);
            fn = Fn(hashes.key(hash));
            if(fn)
                hashes.remove(qintptr(fn));
        }
        // disposeFunction() locks functionPointerLock(): never call it while holding m_lock
        if(fn && !disposeFunction(QFunctionPointer(fn))){
            QWriteLocker locker(&m_lock);
            freeFunctions.enqueue(fn);
        }
    }
    int size() const{
        QReadLocker locker(&m_lock);
        return hashes.size();
    }
    Fn next(){
        QWriteLocker locker(&m_lock);
        if(freeFunctions.isEmpty())
            return nullptr;
        return freeFunctions.dequeue();
    }
    StoragePointer value(Fn fn) const{
        QReadLocker locker(&m_lock);
        auto iter = hashes.constFind(qintptr(fn));
        if(iter!=hashes.cend())
            return s.value(iter.value());
        return {};
    }
    // Enqueues the count compiled functions unless done before.
    // Returns false if they have been enqueued already.
    bool fillCompiledFunctions();

    static Ret caller(Fn fn, Args...args);
    // Invoker of allocated function pointers (thunks).
    static Ret thunkCaller(Args...args);
private:
    static inline std::atomic<bool> alive{false};
    mutable QReadWriteLock m_lock;
    QHash<qintptr,size_t> hashes;
    QQueue<Fn> freeFunctions;
    QHash<size_t,StoragePointer> s;
    bool compiledFunctionsFilled = false;
};

template<ushort n, ushort count, typename Callable, typename Ret, typename... Args>
struct CallableHashInitializer{
    typedef typename QtJambiAPI::FunctionType<Ret,Args...>::type Fn;

    static Ret call(Args...args){
#if Q_CC_MSVC && !defined(QT_DEBUG)
        // required because msvc merges the templates as code optimization
        return CallableHash<count, Callable, Ret, Args...>::caller(Fn(template_keep_dummy(QFunctionPointer(&call), n)), std::forward<Args>(args)...);
#endif
        return CallableHash<count, Callable, Ret, Args...>::caller(&call, std::forward<Args>(args)...);
    }
};

// enqueues the count function pointers CallableHashInitializer<0..count-1>::call
// via pack expansion in a braced array initializer:
// - a recursive instantiation exceeds the template depth limit of MSVC 19.5x (C2999)
// - a comma fold expression is nested count levels deep and exceeds clang's
//   default expression nesting limit of 256 (-fbracket-depth) for count > 256
template<ushort count, typename Callable, typename Ret, typename... Args>
struct CallableHashFiller{
    typedef typename QtJambiAPI::FunctionType<Ret,Args...>::type Fn;
    template<std::size_t... I>
    static void initialize(QQueue<Fn>& freeFunctions, std::index_sequence<I...>){
        const Fn functions[] = { &CallableHashInitializer<ushort(I), count, Callable, Ret, Args...>::call... };
        for(Fn fn : functions)
            freeFunctions.enqueue(fn);
    }
};

template<ushort count, typename Callable, typename Ret, typename... Args>
CallableHash<count, Callable,Ret,Args...>::CallableHash() : m_lock(), hashes(), freeFunctions(), s()
{
    // With allocated function pointers the compiled functions are only used
    // if allocating fails (see functionPointer()).
    if(!useAllocatedFunctions())
        fillCompiledFunctions();
    registerFunctionPointerCleanup(this, &CallableHash::cleanup);
    alive.store(true, std::memory_order_release);
}

template<ushort count, typename Callable, typename Ret, typename... Args>
bool CallableHash<count, Callable,Ret,Args...>::fillCompiledFunctions()
{
    QWriteLocker locker(&m_lock);
    if(compiledFunctionsFilled)
        return false;
    compiledFunctionsFilled = true;
    freeFunctions.reserve(freeFunctions.size() + count);
    CallableHashFiller<count, Callable, Ret, Args...>::initialize(freeFunctions, std::make_index_sequence<count>{});
    return true;
}

template<ushort count, typename Callable, typename Ret, typename... Args>
Ret CallableHash<count, Callable,Ret,Args...>::thunkCaller(Args...args){
    // must be the first call: the next thunk called on this thread replaces the value
    Fn fn = Fn(currentAllocatedFunction());
    return caller(fn, std::forward<Args>(args)...);
}

template<ushort count, typename Callable, typename Ret, typename... Args>
CallableHash<count, Callable,Ret,Args...>::~CallableHash()
{
    // from here on caller() returns without touching this instance
    alive.store(false, std::memory_order_release);
    if constexpr(std::is_same_v<Fn, QtMessageHandler>){
        // A Java message handler is still installed when the process exits without
        // regular shutdown (e.g. abort()). Fall back to Qt's default handler so that
        // late messages are printed instead of being dropped.
        QtMessageHandler current = qInstallMessageHandler(nullptr);
        bool isOwnHandler;
        {
            QReadLocker locker(&m_lock);
            isOwnHandler = hashes.contains(qintptr(current));
        }
        if(!isOwnHandler)
            qInstallMessageHandler(current);
    }
    {
        // QHash::clear() resets the d-pointer
        QWriteLocker locker(&m_lock);
        hashes.clear();
        freeFunctions.clear();
        s.clear();
    }
    unregisterFunctionPointerCleanup(this);
}

template<ushort count, typename Callable, typename Ret, typename... Args>
Ret CallableHash<count, Callable,Ret,Args...>::caller(Fn fn, Args...args){
    StoragePointer stor;
    const bool instanceAlive = isAlive();
    if(Q_LIKELY(instanceAlive))
        stor = instance().value(fn);
    if(!stor){
        if(instanceAlive)
            noFunctionAvailable(typeid(Ret(*)(Args...)));
        if constexpr(std::is_same_v<Ret,void>){
            return;
        }else if constexpr(std::is_pointer_v<Ret> || std::is_null_pointer_v<Ret>){
            return nullptr;
        }else if constexpr(std::is_integral_v<Ret> || std::is_floating_point_v<Ret>){
            return Ret{0};
        }else if constexpr(QtJambiPrivate::is_default_constructible_v<Ret>){
            return Ret{};
        }else{
            throw std::bad_function_call();
        }
    }
    return stor->callable(std::forward<Args>(args)...);
};

template<ushort count, typename Callable, typename Ret, typename... Args>
CallableHash<count,Callable,Ret,Args...>& CallableHash<count,Callable,Ret,Args...>::instance(){
    static CallableHash<count,Callable,Ret,Args...> _instance;
    return _instance;
}


template<ushort count, typename Callable, typename Ret, typename... Args>
typename QtJambiAPI::FunctionType<Ret,Args...>::type functionPointer(Callable&& c, size_t hash, std::function<void()>* deleterFunction, std::function<const Callable*(Ret(*)(Args...))>* reverseFunctionGetter, bool replaceCallable)
{
    typedef typename QtJambiAPI::FunctionType<Ret,Args...>::type Fn;
    CallableHash<count,Callable,Ret,Args...>& callables = CallableHash<count,Callable,Ret,Args...>::instance();
    // declared before the locker: a replaced callable is destroyed after unlocking
    typename CallableHash<count,Callable,Ret,Args...>::StoragePointer previousCallable;
    QMutexLocker locker(functionPointerLock());
    Fn fn = callables.functionOf(hash);
    if(fn && replaceCallable){
        // the function pointer for hash keeps its address (it may be registered elsewhere)
        // and calls the new callable from now on; running calls finish with the previous one
        previousCallable = callables.replace(fn, hash, std::forward<Callable>(c));
    }else if(!fn){
        fn = callables.next();
        if(!fn && useAllocatedFunctions())
            fn = Fn(allocateFunction(QFunctionPointer(&CallableHash<count,Callable,Ret,Args...>::thunkCaller)));
        // allocated function pointers were requested at creation of this instance but
        // allocating failed (now or earlier): fall back to the compiled functions
        if(!fn && callables.fillCompiledFunctions())
            fn = callables.next();
        // compiled functions exhausted and no library for this signature (e.g. value types by value,
        // floating point): a thunk instead of the error "Unable to find function pointer library"
        if(!fn && !hasFunctionLibrary(QVector<FunctionParamTypeInfo>{FunctionParamTypeInfo::create<Ret>(), FunctionParamTypeInfo::create<Args>()...},
                                      typeid(Ret(Args...))))
            fn = Fn(allocateFallbackFunction(QFunctionPointer(&CallableHash<count,Callable,Ret,Args...>::thunkCaller)));
        if(!fn){
            FunctionPointerDisposer disposer = [](QFunctionPointer fn){
                if(!CallableHash<count,Callable,Ret,Args...>::isAlive())
                    return;
                QMutexLocker locker(functionPointerLock());
                CallableHash<count,Callable,Ret,Args...>::instance().dispose(Fn(fn));
            };
            fn = Fn(extractFunction(QVector<FunctionParamTypeInfo>{FunctionParamTypeInfo::create<Ret>(), FunctionParamTypeInfo::create<Args>()...},
                                             typeid(Ret(Args...)),
                                             disposer,
                                             QFunctionPointer(CallableHash<count,Callable,Ret,Args...>::caller)));
        }
        if(fn)
            callables.insert(fn, hash, std::forward<Callable>(c));
    }
    if(fn){
        if(reverseFunctionGetter){
            *reverseFunctionGetter = [](Fn fn) -> const Callable* {
                if(!CallableHash<count,Callable,Ret,Args...>::isAlive())
                    return nullptr;
                QMutexLocker locker(functionPointerLock());
                if(auto stor = CallableHash<count,Callable,Ret,Args...>::instance().value(fn)){
                    return &stor->callable;
                }
                return nullptr;
            };
        }
        if(deleterFunction){
            *deleterFunction = [hash](){
                if(!CallableHash<count,Callable,Ret,Args...>::isAlive())
                    return;
                QMutexLocker locker(functionPointerLock());
                CallableHash<count,Callable,Ret,Args...>::instance().remove(hash);
            };
        }
    }
    return fn;
}

// makes T a non-deduced context (std::type_identity requires C++20)
template<typename T>
struct NonDeduced{ typedef T type; };

} // namespace FunctionPointerPrivate

// Returns the function pointer for hash. If there is one already, it keeps its callable
// unless replaceCallable is true: then the given callable replaces it (re-registration).
// Callable is deduced from c only, so nullptr can be passed for reverseFunctionGetter.
template<ushort count, typename Fn, typename Callable>
Fn* qtjambi_function_pointer(Callable&& c, size_t hash = 0, std::function<void()>* deleterFunction = nullptr,
                             typename FunctionPointerPrivate::NonDeduced<std::function<const Callable*(Fn*)>>::type* reverseFunctionGetter = nullptr,
                             bool replaceCallable = false)
{
    return FunctionPointerPrivate::functionPointer<count>(std::move(c), hash, deleterFunction, reverseFunctionGetter, replaceCallable);
}

#endif // QTJAMBI_FUNCTIONPOINTER_H
