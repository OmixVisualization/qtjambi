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

#if !defined(QTJAMBI_UTILS_H) && !defined(QTJAMBI_GENERATOR_RUNNING)
#define QTJAMBI_UTILS_H

#include <functional>
#include <QtCore/QPointer>
#include <QtCore/QScopedPointer>
#include <memory>
#include "global.h"

#if defined(QTJAMBI_FAST_BUILD)
#define QTJAMBI_CAST_INCLUDE_CHECK(msg, ...)
#else
#define QTJAMBI_CAST_INCLUDE_CHECK(msg, ...) static_assert(__VA_ARGS__, "Cannot cast without including <" #msg ">");
#endif

namespace QtJambiPrivate {

template<typename T, typename = void>
struct is_complete : std::false_type {};

template<typename T>
struct is_complete<T, std::void_t<decltype(sizeof(T))>> : std::true_type {};

template<typename O>
constexpr bool is_complete_v = is_complete<O>::value;

template<typename O>
struct qtjambi_cast_result{
    using type = std::conditional_t<std::is_array_v<O>, std::decay_t<O>, O>;
};

template<typename... Args>
struct qtjambi_cast_enabled_test;

template<typename... Args>
constexpr bool test_qtjambi_cast_enabled() {
    if constexpr(is_complete_v<qtjambi_cast_enabled_test<Args...>>){
        return qtjambi_cast_enabled_test<Args...>::value;
    }else{
        return true;
    }
}

template<class O, typename... Args>
struct qtjambi_cast_impl;

template<typename O>
struct jni_type;

}

template<typename O, typename... Args>
using qtjambi_cast_result_t = std::enable_if_t<QtJambiPrivate::test_qtjambi_cast_enabled<Args...>(), typename QtJambiPrivate::qtjambi_cast_result<O>::type>;

template<class O, typename... Args>
constexpr auto find_qtjambi_cast_impl() {
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/Cast, QtJambiPrivate::is_complete_v< QtJambiPrivate::qtjambi_cast_impl<O,Args...> >);
    return QtJambiPrivate::qtjambi_cast_impl<O, Args...>{};
}

template<typename O, typename... Args>
using qtjambi_cast_impl = decltype(find_qtjambi_cast_impl<O,Args...>());

template<class O, typename... Args>
Q_REQUIRED_RESULT qtjambi_cast_result_t<O,Args...> qtjambi_cast(Args&&... args){
    return qtjambi_cast_impl<O, Args...>::cast(std::forward<Args>(args)...);
}

class QtJambiScope;

template<class O, typename... Args>
Q_REQUIRED_RESULT qtjambi_cast_result_t<O,JNIEnv*,Args...> qtjambi_cast(JNIEnv *env, Args&&... args){
    return qtjambi_cast_impl<O,Args...,JNIEnv*>::cast(std::forward<Args>(args)..., env);
}

template<class O, typename... Args>
Q_REQUIRED_RESULT qtjambi_cast_result_t<O,QtJambiScope&,Args...> qtjambi_cast(QtJambiScope& scope, Args&&... args){
    return qtjambi_cast_impl<O,Args...,QtJambiScope&>::cast(std::forward<Args>(args)..., scope);
}

template<class O, typename... Args>
Q_REQUIRED_RESULT qtjambi_cast_result_t<O,JNIEnv*,QtJambiScope&,Args...> qtjambi_cast(JNIEnv *env, QtJambiScope& scope, Args&&... args){
    return qtjambi_cast_impl<O,Args...,JNIEnv*,QtJambiScope&>::cast(std::forward<Args>(args)..., env, scope);
}

namespace QtJambiUtils{

// Action without arguments, based on std::function.
// Unlike std::function, invoking an empty Runnable does nothing, and move-only functors
// (e.g. lambdas capturing a std::unique_ptr) are accepted: they are kept in a shared holder.
class Runnable : public std::function<void()>{
    typedef std::function<void()> Base;
    template<typename Functor>
    static decltype(auto) wrap(Functor&& functor){
        typedef std::remove_cv_t<std::remove_reference_t<Functor>> F;
        if constexpr(std::is_copy_constructible_v<F>){
            return std::forward<Functor>(functor);
        }else{
            return [holder = std::make_shared<F>(std::forward<Functor>(functor))](){
                (*holder)();
            };
        }
    }
public:
    typedef void(*FunctionPointer)();
    Runnable() noexcept = default;
    Runnable(std::nullptr_t) noexcept : Base(nullptr) {}
    template<typename Functor
             , std::enable_if_t<!std::is_same_v<std::remove_cv_t<std::remove_reference_t<Functor>>, Runnable>, bool> = true
             , std::enable_if_t<!std::is_null_pointer_v<std::remove_cv_t<std::remove_reference_t<Functor>>>, bool> = true
             , std::enable_if_t<std::is_invocable_v<std::remove_cv_t<std::remove_reference_t<Functor>>&>, bool> = true
             >
    Runnable(Functor&& functor) : Base(wrap(std::forward<Functor>(functor))) {}
    void operator()() const{
        if(*this)
            Base::operator()();
    }
    template<typename T>
    static Runnable deleter(T* t){
        if constexpr(std::is_base_of_v<QObject, T>){
            return [pointer = QPointer<T>(t)](){
                if(T* ptr = pointer.get())
                    delete ptr;
            };
        }else{
            return [t](){
                delete t;
            };
        }
    }
    // std::function requires copyable functors: move-only owners are shared,
    // the owned object is deleted when the action runs or when the last copy is destroyed
    template<typename T>
    static Runnable deleter(QScopedArrayPointer<T>&& t){
        return [pointer = std::make_shared<QScopedArrayPointer<T>>(t.take())](){
            pointer->reset();
        };
    }
    template<typename T>
    static Runnable deleter(QScopedPointer<T>&& t){
        return [pointer = std::make_shared<QScopedPointer<T>>(t.take())](){
            pointer->reset();
        };
    }
    template<typename T>
    static Runnable deleter(std::unique_ptr<T>&& t){
        return [pointer = std::make_shared<std::unique_ptr<T>>(std::move(t))](){
            pointer->reset();
        };
    }
    template<typename T>
    static Runnable arrayDeleter(T* t){
        return [t](){
            delete[] t;
        };
    }
};

} // namespace QtJambiUtils

#endif // QTJAMBI_UTILS_H
