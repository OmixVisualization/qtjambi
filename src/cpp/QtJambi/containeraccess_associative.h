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

#ifndef CONTAINERACCESS_ASSOCIATIVE_H
#define CONTAINERACCESS_ASSOCIATIVE_H

#include "containeraccess_sequential.h"

namespace QtJambiPrivate {

typedef bool (*IsAssociativeContainerFunction)(JNIEnv *, jobject, const std::type_info&, const QMetaType&, const std::type_info&, const QMetaType&, void*& pointer);
typedef bool (*IsAssociativeContainerAccessFunction)(JNIEnv *, jobject, const QMetaType&, const QMetaType&, void*& pointer, AbstractContainerAccess*& access);

#define UNSUPPORTED_RETURN(Struct,R,msg)\
template<template<typename K, typename T> class Container, typename K, typename T>\
struct Struct<Container,K,T,false>{\
    template<typename...Args>\
    static R function(JNIEnv * env,Args&&...) {\
        JavaException::raiseUnsupportedOperationException(env, #msg QTJAMBI_STACKTRACEINFO );\
    }\
};
#define UNSUPPORTED_VOID(Struct,msg) UNSUPPORTED_RETURN(Struct,void,msg)

template<template<typename K, typename T> class Container>
struct is_qmultimap : std::false_type{};
template<>
struct is_qmultimap<QMultiMap> : std::true_type{};

#if QT_VERSION < QT_VERSION_CHECK(6,12,0)
// Before Qt 6.12, QMultiMap looks up a single key with std::multimap::find() (find, take, value, replace
// and remove(key,value)). The C++ standard lets find() return any element of the key's range, and libc++ 22
// no longer returns the first one, so these functions miss the most recently inserted element documented
// by Qt. Qt 6.12 uses lower_bound() instead (findIteratorByKey); the functions below do the same.
#define QTJAMBI_MULTIMAP_KEY_LOOKUP 1

template<typename K, typename T>
typename QMultiMap<K,T>::const_iterator multiMapFindKey(const QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key){
    auto i = map.lowerBound(key);
    if(i != map.cend() && !std::less<K>{}(key, i.key()))
        return i;
    return map.cend();
}

template<typename K, typename T>
typename QMultiMap<K,T>::iterator multiMapFindKey(QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key){
    auto i = map.lowerBound(key); // detaches like QMultiMap::find
    if(i != map.end() && !std::less<K>{}(key, i.key()))
        return i;
    return map.end();
}

template<typename K, typename T>
T multiMapTake(QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key){
    auto i = multiMapFindKey(map, key);
    if(i == map.end())
        return T();
    T result(std::move(i.value()));
    map.erase(i);
    return result;
}

template<typename K, typename T>
T multiMapValue(const QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key, const typename QMultiMap<K,T>::mapped_type& defaultValue){
    auto i = multiMapFindKey(map, key);
    return i == map.cend() ? defaultValue : i.value();
}

template<typename K, typename T>
void multiMapReplace(QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key, const typename QMultiMap<K,T>::mapped_type& value){
    auto i = multiMapFindKey(map, key);
    if(i != map.end())
        i.value() = value;
    else
        map.insert(key, value);
}

template<typename K, typename T>
qsizetype multiMapRemove(QMultiMap<K,T>& map, const typename QMultiMap<K,T>::key_type& key, const typename QMultiMap<K,T>::mapped_type& value){
    qsizetype result = 0;
    auto i = map.lowerBound(key);
    while(i != map.end() && !std::less<K>{}(key, i.key())){
        if(i.value() == value){
            i = map.erase(i);
            ++result;
        }else{
            ++i;
        }
    }
    return result;
}
#endif

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_capacity_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerCapacity{
    static qsizetype function(JNIEnv *, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->capacity();
    }
};
UNSUPPORTED_RETURN(AssociativeContainerCapacity,qsizetype,capacity)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_reserve_v<Container<K,T>,qsizetype> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerReserve{
    static void function(JNIEnv *, const ContainerInfo& ptr, qsizetype size) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
        container->reserve(size);
    }
    static void function(void* ptr, qsizetype size) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr);
        container->reserve(size);
    }
};
template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerReserve<Container,K,T,false>{
    static void function(JNIEnv * env,...) {
        JavaException::raiseUnsupportedOperationException(env, "reserve" QTJAMBI_STACKTRACEINFO );
    }
    static void function(void*,...) {
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_contains_v<const Container<K,T>,const K&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerContains{
    static jboolean function(JNIEnv * env, const void* ptr, jobject object) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->contains(qtjambi_cast<K>(env, object));
    }
    static bool function(const void* ptr, const void* object) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->contains(*reinterpret_cast<const K*>(object));
    }
};

template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerContains<Container, K, T,false>{
    static jboolean function(JNIEnv * env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "contains(key)" QTJAMBI_STACKTRACEINFO );
        return false;
    }
    static bool function(const void*, ...) {
        return false;
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_count_v<const Container<K,T>,const K&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerCountObject{
    static qsizetype function(JNIEnv * env, const void* ptr, jobject object) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->count(qtjambi_cast<K>(env, object));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerCountObject,qsizetype,count)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_first_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerFirst{
    static jobject function(JNIEnv *env, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return ::qtjambi_cast<jobject>(env, container->first());
    }
};
UNSUPPORTED_RETURN(AssociativeContainerFirst,jobject,first)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_last_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerLast{
    static jobject function(JNIEnv *env, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return ::qtjambi_cast<jobject>(env, container->last());
    }
};
UNSUPPORTED_RETURN(AssociativeContainerLast,jobject,last)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_firstKey_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerFirstKey{
    static jobject function(JNIEnv *env, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return ::qtjambi_cast<jobject>(env, container->firstKey());
    }
};
UNSUPPORTED_RETURN(AssociativeContainerFirstKey,jobject,firstKey)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_lastKey_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerLastKey{
    static jobject function(JNIEnv *env, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return ::qtjambi_cast<jobject>(env, container->lastKey());
    }
};
UNSUPPORTED_RETURN(AssociativeContainerLastKey,jobject,lastKey)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_key_v<const Container<K,T>,T,const K&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerKey{
    static jobject function(JNIEnv *env, const void* ptr, jobject value, jobject defaultKey) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return ::qtjambi_cast<jobject>(env, container->key(qtjambi_cast<T>(env, value), qtjambi_cast<K>(env, defaultKey)));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerKey,jobject,key)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_keys_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerKeys{
    static ContainerAndAccessInfo function(JNIEnv *env, const ConstContainerInfo& ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr.container);
        ContainerAndAccessInfo result;
        result.container = new QList<K>(container->keys());
        result.access = QListAccess<K>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
UNSUPPORTED_RETURN(AssociativeContainerKeys,ContainerAndAccessInfo,keys)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_keys_v<const Container<K,T>,const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerKeysForValue{
    static ContainerAndAccessInfo function(JNIEnv *env, const ConstContainerInfo& ptr, jobject value) {
        ContainerAndAccessInfo result;
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr.container);
        result.container = new QList<K>(container->keys(::qtjambi_cast<T>(env, value)));
        result.access = QListAccess<K>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
UNSUPPORTED_RETURN(AssociativeContainerKeysForValue,ContainerAndAccessInfo,keys)

#if QT_VERSION < QT_VERSION_CHECK(6, 2, 0)
template<typename K, typename T>
struct AssociativeContainerKeysForValue<QMultiHash, K, T, true>{
    static ContainerAndAccessInfo function(JNIEnv *env, const ConstContainerInfo& ptr, jobject value) {
        ContainerAndAccessInfo result;
        const QMultiHash<K,T> *container = static_cast<const QMultiHash<K,T> *>(ptr.container);
        QList<K> _keys;
        typename QMultiHash<K,T>::const_iterator i = reinterpret_cast<const QMultiHash<K,T> *>(container)->begin();
        typename QMultiHash<K,T>::const_iterator end = reinterpret_cast<const QMultiHash<K,T> *>(container)->end();
        const T& _qvalue = ::qtjambi_cast<T>(env, value);
        while (i != end) {
            if(i.value() == _qvalue)
                _keys.append(i.key());
            ++i;
        }
        result.container = new QList<K>(std::move(_keys));
        result.access = QListAccess<K>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
#endif

template<template<typename K, typename T> class Container, typename K, typename T, IsAssociativeContainerFunction isContainer, bool = supports_equal_v<K> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerEquals{
    static jboolean function(JNIEnv * env, const void* ptr, jobject other) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        std::unique_ptr<Container<K,T> > __qt_scoped_pointer;
        Container<K,T> *__qt_other_pointer = nullptr;
        if (other!= nullptr) {
            if (!isContainer(env, other, qtjambi_type<K>::id(), QMetaType::fromType<std::remove_cv_t<K>>(), qtjambi_type<T>::id(), QMetaType::fromType<std::remove_cv_t<T>>(), reinterpret_cast<void*&>(__qt_other_pointer))) {
                __qt_scoped_pointer.reset(new Container<K,T>());
                __qt_other_pointer = __qt_scoped_pointer.get();
                jobject iterator = QtJambiAPI::entrySetIteratorOfJavaMap(env, other);
                while(QtJambiAPI::hasJavaIteratorNext(env, iterator)) {
                    jobject entry = QtJambiAPI::nextOfJavaIterator(env, iterator);
                    jobject key = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                    jobject val = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                    __qt_other_pointer->insert( qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, val));
                }
            }
        }else{
            __qt_scoped_pointer.reset(new Container<K,T> ());
            __qt_other_pointer = __qt_scoped_pointer.get();
        }
        const Container<K,T>& __qt_other = *__qt_other_pointer;
        return (*container)==__qt_other;
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, IsAssociativeContainerFunction isContainer>
struct AssociativeContainerEquals<Container, K, T, isContainer, false>{
    static jboolean function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "operator==(map)" QTJAMBI_STACKTRACEINFO );
        return false;
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_size_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerSize{
    static qsizetype function(JNIEnv *, const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->size();
    }
    static qsizetype function(const void* ptr) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->size();
    }
};

template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerSize<Container, K, T, false>{
    static qsizetype function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "size()" QTJAMBI_STACKTRACEINFO );
    }
    static qsizetype function(const void*) {
        return 0;
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_uniqueKeys_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerUniqueKeys{
    static ContainerAndAccessInfo function(JNIEnv *env, const ConstContainerInfo& ptr) {
        ContainerAndAccessInfo result;
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr.container);
        result.container = new QList<K>(container->uniqueKeys());
        result.access = QListAccess<K>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
UNSUPPORTED_RETURN(AssociativeContainerUniqueKeys,ContainerAndAccessInfo,uniqueKeys)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_value_v<Container<K,T>&, const K&, const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerValue{
    static jobject function(JNIEnv * env, const void* ptr, jobject key, jobject defaultValue) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
        if constexpr(is_qmultimap<Container>::value)
            return ::qtjambi_cast<jobject>(env, multiMapValue(*container, ::qtjambi_cast<K>(env, key), ::qtjambi_cast<T>(env, defaultValue)));
        else
#endif
        return ::qtjambi_cast<jobject>(env, container->value(::qtjambi_cast<K>(env, key), ::qtjambi_cast<T>(env, defaultValue)));
    }
    static const void* function(const void* ptr, const void* key, const void* defaultValue) {
        const Container<K,T> &container = *static_cast<const Container<K,T> *>(ptr);
        const K& _key = *reinterpret_cast<const K*>(key);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
        auto iter = [&]{
            if constexpr(is_qmultimap<Container>::value)
                return multiMapFindKey(container, _key);
            else
                return container.find(_key);
        }();
#else
        auto iter = container.find(_key);
#endif
        if(iter != container.end()){
            return &iter.value();
        }else{
            return defaultValue;
        }
    }
};

template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerValue<Container, K, T, false>{
    static jobject function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "value(key)" QTJAMBI_STACKTRACEINFO );
    }
    static const void* function(const void*, ...) {
        return nullptr;
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_values_v<const Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerValues{
    static ContainerAndAccessInfo function(JNIEnv * env, const ConstContainerInfo& ptr) {
        ContainerAndAccessInfo result;
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr.container);
        result.container = new QList<T>(container->values());
        result.access = QListAccess<T>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
UNSUPPORTED_RETURN(AssociativeContainerValues,ContainerAndAccessInfo,values)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_values_v<const Container<K,T>,const K&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerValuesKey{
    static ContainerAndAccessInfo function(JNIEnv * env, const ConstContainerInfo& ptr, jobject key) {
        ContainerAndAccessInfo result;
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr.container);
        result.container = new QList<T>(container->values(qtjambi_cast<K>(env, key)));
        result.access = QListAccess<T>::newInstance();
        result.object = ContainerAPI::objectFromQList(env, result.container, result.access);
        return result;
    }
};
UNSUPPORTED_RETURN(AssociativeContainerValuesKey,ContainerAndAccessInfo,values)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_clear_v<Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerClear{
    static void function(JNIEnv * __jni_env, const ContainerInfo& ptr) {
        Q_UNUSED(__jni_env)
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
        container->clear();
    }
};
UNSUPPORTED_VOID(AssociativeContainerClear,clear)

template<typename T, bool = supports_less_than<T>::value>
struct AssociativeContainerElementLessThan{
    static bool function(JNIEnv * __jni_env, jobject value1, jobject value2) {
        return qtjambi_cast<T>(__jni_env, value1) < qtjambi_cast<T>(__jni_env, value2);
    }
};

template<typename T>
struct AssociativeContainerElementLessThan<T, false>{
    static bool function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "key1 < key2" QTJAMBI_STACKTRACEINFO );
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_insert_v<Container<K,T>,const K&,const T&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerInsert{
    static void function(JNIEnv * __jni_env, const ContainerInfo& ptr, jobject key, jobject value) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
        container->insert(qtjambi_cast<K>(__jni_env, key), qtjambi_cast<T>(__jni_env, value));
    }
    static void function(void* ptr, const void* key, const void* value) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr);
        container->insert(*reinterpret_cast<const K*>(key), *reinterpret_cast<const T*>(value));
    }
};

template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerInsert<Container, K, T, false>{
    static void function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "insert(key,value)" QTJAMBI_STACKTRACEINFO );
    }
    static void function(void*, ...) {
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_remove_v<Container<K,T>,const K&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerRemove{
    static qsizetype function(JNIEnv * __jni_env, const ContainerInfo& ptr, jobject key) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
        return container->remove(qtjambi_cast<K>(__jni_env, key));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerRemove,qsizetype,remove)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_take_v<Container<K,T>,const K&> && is_default_constructible_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerTake{
    static jobject function(JNIEnv * env, const ContainerInfo& ptr, jobject key) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
        if constexpr(is_qmultimap<Container>::value)
            return ::qtjambi_cast<jobject>(env, multiMapTake(*container, qtjambi_cast<K>(env, key)));
        else
#endif
        return ::qtjambi_cast<jobject>(env, container->take(qtjambi_cast<K>(env, key)));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerTake,jobject,take)

template<template<typename K, typename T> class Container, typename K, typename T, IsAssociativeContainerAccessFunction isContainer, bool = supports_unite_v<Container<K,T>, const Container<K,T>&> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerUnite{
    static void function(JNIEnv * env, const ContainerInfo& ptr, ContainerAndAccessInfo& other) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
        std::unique_ptr<Container<K,T> > __qt_scoped_pointer;
        Container<K,T> *__qt_other_pointer = nullptr;
        if (other.object != nullptr) {
            if (isContainer(env, other.object, QMetaType::fromType<std::remove_cv_t<K>>(), QMetaType::fromType<std::remove_cv_t<T>>(), reinterpret_cast<void*&>(__qt_other_pointer), other.access)) {
                other.container = __qt_other_pointer;
            }else{
                __qt_scoped_pointer.reset(new Container<K,T> ());
                __qt_other_pointer = __qt_scoped_pointer.get();
                jobject iterator = QtJambiAPI::entrySetIteratorOfJavaMap(env, other.object);
                while(QtJambiAPI::hasJavaIteratorNext(env, iterator)) {
                    jobject entry = QtJambiAPI::nextOfJavaIterator(env, iterator);
                    jobject key = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                    jobject valCollection = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                    jobject iterator2 = QtJambiAPI::iteratorOfJavaIterable(env, valCollection);
                    while(QtJambiAPI::hasJavaIteratorNext(env, iterator2)) {
                        jobject val = QtJambiAPI::nextOfJavaIterator(env, iterator2);
                        __qt_other_pointer->insert(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, val));
                    }
                }
            }
        }else{
            __qt_scoped_pointer.reset(new Container<K,T> ());
            __qt_other_pointer = __qt_scoped_pointer.get();
        }
        container->unite(*__qt_other_pointer);
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, IsAssociativeContainerAccessFunction isContainer>
struct AssociativeContainerUnite<Container, K, T, isContainer, false>{
    static void function(JNIEnv *env, ...) {
        JavaException::raiseUnsupportedOperationException(env, "unite(map)" QTJAMBI_STACKTRACEINFO );
    }
};

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_contains_v<const Container<K,T>,const K&,const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerContainsPair{
    static jboolean function(JNIEnv * env, const void* ptr, jobject key, jobject object) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->contains(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerContainsPair,jboolean,contains)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_count_v<const Container<K,T>,const K&,const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerCountPair{
    static qsizetype function(JNIEnv * env, const void* ptr, jobject key, jobject object) {
        const Container<K,T> *container = static_cast<const Container<K,T> *>(ptr);
        return container->count(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerCountPair,qsizetype,count)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_remove_v<Container<K,T>,const K&,const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerRemovePair{
    static qsizetype function(JNIEnv * env, const ContainerInfo& ptr, jobject key, jobject object) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
        if constexpr(is_qmultimap<Container>::value)
            return multiMapRemove(*container, qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
        else
#endif
        return container->remove(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
    }
};
UNSUPPORTED_RETURN(AssociativeContainerRemovePair,qsizetype,remove)

template<template<typename K, typename T> class Container, typename K, typename T, bool = supports_replace_v<Container<K,T>,const K&,const T&> && supports_equal_v<T> && supports_map_sort_v<Container,K,T>>
struct AssociativeContainerReplacePair{
    static void function(JNIEnv * env, const ContainerInfo& ptr, jobject key, jobject object) {
        Container<K,T> *container = static_cast<Container<K,T> *>(ptr.container);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
        if constexpr(is_qmultimap<Container>::value)
            multiMapReplace(*container, qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
        else
#endif
        container->replace(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, object));
    }
};
UNSUPPORTED_VOID(AssociativeContainerReplacePair,replace)

template<template<typename K, typename T> class Container, typename K, typename T, bool isPointer, bool = is_copy_constructible_v<K> && is_copy_constructible_v<T> && is_default_constructible_v<K> && is_default_constructible_v<T> && is_copy_constructible_v<Container<K,T>> && supports_map_sort_v<Container,K,T>>
struct CloneAssociativeContainer{
    static constexpr CopyFunction function = nullptr;
};

template<template<typename K, typename T> class Container, typename K, typename T>
struct CloneAssociativeContainer<Container,K,T,false,true>{
    static void* clone(const void* ptr) { return new Container<K,T>(*reinterpret_cast<const Container<K,T>*>(ptr)); }
    static constexpr CopyFunction function = &clone;
};

template<typename K, typename T, typename Super>
class OwnerFunctionAssociativeAccess : public Super{
protected:
    OwnerFunctionAssociativeAccess(){}
public:
    const QObject* getOwner(const void* container) override{
        Super* _this = this;
        const QObject* owner = nullptr;
        if constexpr(QtJambiPrivate::ContainerContentType<K>::isContainer){
            if(AbstractContainerAccess* elementNestedContainerAccess = ContainerContentType<K>::accessFactory()){
                auto iter = _this->constKeyValueIterator(container);
                while(iter->hasNext()){
                    auto current = iter->next();
                    owner = elementNestedContainerAccess->getOwner(current.first);
                    if(owner)
                        break;
                }
                elementNestedContainerAccess->dispose();
            }
        }else{
            if(PtrOwnerFunction ownerFunctionK = registeredOwnerFunction<K>()){
                auto iter = _this->constKeyValueIterator(container);
                while(iter->hasNext()){
                    auto current = iter->next();
                    if((owner = ownerFunctionK(current.first)))
                        break;
                }
            }
        }
        if(!owner){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::isContainer){
                if(AbstractContainerAccess* elementNestedContainerAccess = ContainerContentType<T>::accessFactory()){
                    auto iter = _this->constKeyValueIterator(container);
                    while(iter->hasNext()){
                        auto current = iter->next();
                        owner = elementNestedContainerAccess->getOwner(current.second);
                        if(owner)
                            break;
                    }
                    elementNestedContainerAccess->dispose();
                }
            }else{
                if(PtrOwnerFunction ownerFunctionT = registeredOwnerFunction<T>()){
                    auto iter = _this->constKeyValueIterator(container);
                    while(iter->hasNext()){
                        auto current = iter->next();
                        if((owner = ownerFunctionT(current.second)))
                            break;
                    }
                }
            }
        }
        return owner;
    }
    bool hasOwnerFunction() override{
        bool result = false;
        if constexpr(QtJambiPrivate::ContainerContentType<K>::isContainer){
            if(AbstractContainerAccess* elementNestedContainerAccess = ContainerContentType<K>::accessFactory()){
                result = elementNestedContainerAccess->hasOwnerFunction();
                elementNestedContainerAccess->dispose();
            }
        }else{
            result = registeredOwnerFunction<K>()!=nullptr;
        }
        if(!result){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::isContainer){
                if(AbstractContainerAccess* elementNestedContainerAccess = ContainerContentType<T>::accessFactory()){
                    result = elementNestedContainerAccess->hasOwnerFunction();
                    elementNestedContainerAccess->dispose();
                }
            }else{
                result = registeredOwnerFunction<T>()!=nullptr;
            }
        }
        return result;
    }
};

template<typename K, typename T, typename Super>
class ReferenceCountingAssociativeSetAccess : public Super, public ReferenceCountingSetContainer{
protected:
    ReferenceCountingAssociativeSetAccess(){}
public:
    AbstractReferenceCountingContainer* asRC() override {return this;}
    void updateRC(JNIEnv * env, const ContainerInfo& container) override {
        Super* _this = this;
        JniLocalFrame frame(env, 200);
        jobject set{nullptr};
        if constexpr((QtJambiPrivate::ContainerContentType<K>::isContainer && ContainerContentType<K>::needsReferenceCounting)
                      || (QtJambiPrivate::ContainerContentType<K>::isContainer && ContainerContentType<K>::needsReferenceCounting)){
            set = QtJambiAPI::newJavaHashSet(env);
            auto access1 = _this->keyNestedContainerAccess();
            auto access2 = _this->valueNestedContainerAccess();
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto current = iterator->next();
                unfoldAndAddContainer(env, set, current.first, ContainerContentType<K>::type, _this->keyMetaType(), access1);
                unfoldAndAddContainer(env, set, current.second, ContainerContentType<T>::type, _this->valueMetaType(), access2);
            }
            if(access1)
                access1->dispose();
            if(access2)
                access2->dispose();
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::PointerToQObject){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.first)))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::FunctionPointer){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = findFunctionPointerObject(env, content.first, typeid(K)))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::Pointer){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = QtJambiAPI::findObject(env, content.first))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::PointerToQObject){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.second)))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::FunctionPointer){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = findFunctionPointerObject(env, content.second, typeid(T)))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::Pointer){
            Q_STATIC_ASSERT_X(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::Value, "Associative reference counting required");
            set = QtJambiAPI::newJavaArrayList(env);
            auto iterator = _this->constKeyValueIterator(container.container);
            while(iterator->hasNext()){
                auto content = iterator->next();
                if(jobject obj = QtJambiAPI::findObject(env, content.second))
                    QtJambiAPI::addToJavaCollection(env, set, obj);
            }
        }else{
            //Q_STATIC_ASSERT_X(false, "No reference counting required");
            return;
        }
        clearRC(env, container.object);
        addAllRC(env, container.object, set);
    }
};

template<typename K, typename T, typename Super>
class ReferenceCountingAssociativeMapAccess : public Super, public ReferenceCountingMapContainer{
protected:
    ReferenceCountingAssociativeMapAccess(){}
    Q_STATIC_ASSERT_X((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0
                          && (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0, "Sequential reference counting required");
public:
    AbstractReferenceCountingContainer* asRC() override {return this;}
    void updateRC(JNIEnv * env, const ContainerInfo& container) override {
        Super* _this = this;
        JniLocalFrame frame(env, 200);
        jobject map = QtJambiAPI::newJavaHashMap(env);
        jobject key{nullptr};
        jobject value{nullptr};
        auto iterator = _this->constKeyValueIterator(container.container);
        while(iterator->hasNext()){
            auto content = iterator->next();
            if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::PointerToQObject){
                key = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.first));
            }else if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::FunctionPointer){
                key = findFunctionPointerObject(env, content.first, typeid(K));
            }else{
                key = QtJambiAPI::findObject(env, content.first);
            }
            if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::PointerToQObject){
                value = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.second));
            }else if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::FunctionPointer){
                value = findFunctionPointerObject(env, content.second, typeid(T));
            }else{
                value = QtJambiAPI::findObject(env, content.second);
            }
            QtJambiAPI::putJavaMap(env, map, key, value);
        }
        clearRC(env, container.object);
        putAllRC(env, container.object, map);
    }
};

template<typename K, typename T, typename Super>
class ReferenceCountingAssociativeMultiMapAccess : public Super, public ReferenceCountingMultiMapContainer{
protected:
    ReferenceCountingAssociativeMultiMapAccess(){}
public:
    Q_STATIC_ASSERT_X((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0
                          && (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0, "Sequential reference counting required");
    AbstractReferenceCountingContainer* asRC() override {return this;}
    void updateRC(JNIEnv * env, const ContainerInfo& container) override {
        Super* _this = this;
        JniLocalFrame frame(env, 200);
        jobject map = ReferenceCountingMultiMapContainer::newRCMultiMap(env);
        jobject key{nullptr};
        jobject value{nullptr};
        auto iterator = _this->constKeyValueIterator(container.container);
        while(iterator->hasNext()){
            auto content = iterator->next();
            if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::PointerToQObject){
                key = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.first));
            }else if constexpr(QtJambiPrivate::ContainerContentType<K>::type==AbstractContainerAccess::FunctionPointer){
                key = findFunctionPointerObject(env, content.first, typeid(K));
            }else{
                key = QtJambiAPI::findObject(env, content.first);
            }
            if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::PointerToQObject){
                value = QtJambiAPI::findObject(env, reinterpret_cast<const QObject*>(content.second));
            }else if constexpr(QtJambiPrivate::ContainerContentType<T>::type==AbstractContainerAccess::FunctionPointer){
                value = findFunctionPointerObject(env, content.second, typeid(T));
            }else{
                value = QtJambiAPI::findObject(env, content.second);
            }
            QtJambiAPI::putJavaMap(env, map, key, value);
        }
        clearRC(env, container.object);
        putAllRC(env, container.object, map);
    }
};

template<typename K, typename T, typename Super,
         bool K_is_pointer = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0,
         bool T_is_pointer = (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0,
         bool K_is_container = ContainerContentType<K>::isContainer /*true*/,
         bool T_is_container = ContainerContentType<T>::isContainer /*true*/>
struct AssociativeAccessSuperclassDecider_IsContainer{
    typedef Super type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,false,true,true,false>{
    // Container<Container,Ptr*>
    typedef std::conditional_t<ContainerContentType<K>::needsOwnerCheck, OwnerFunctionAssociativeAccess<K,T,Super>, Super> ownerSuper;
    typedef ReferenceCountingAssociativeSetAccess<K,T,ownerSuper> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,true,false,false,true>{
    // Container<Ptr*,Container>
    typedef std::conditional_t<ContainerContentType<T>::needsOwnerCheck, OwnerFunctionAssociativeAccess<K,T,Super>, Super> ownerSuper;
    typedef ReferenceCountingAssociativeSetAccess<K,T,ownerSuper> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,false,true,false,false>{
    // Container<Value,Ptr*>
    typedef ReferenceCountingAssociativeSetAccess<K,T,OwnerFunctionAssociativeAccess<K,T,Super>> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,true,false,false,false>{
    // Container<Ptr*,Value>
    typedef ReferenceCountingAssociativeSetAccess<K,T,OwnerFunctionAssociativeAccess<K,T,Super>> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,false,false,true,false>{
    // Container<Container,Value>
    typedef OwnerFunctionAssociativeAccess<K,T,Super> ownerSuper;
    typedef std::conditional_t<ContainerContentType<K>::needsReferenceCounting, ReferenceCountingAssociativeSetAccess<K,T,ownerSuper>,ownerSuper> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,false,false,false,true>{
    // Container<Value,Container>
    typedef OwnerFunctionAssociativeAccess<K,T,Super> ownerSuper;
    typedef std::conditional_t<ContainerContentType<T>::needsReferenceCounting, ReferenceCountingAssociativeSetAccess<K,T,ownerSuper>,ownerSuper> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider_IsContainer<K,T,Super,false,false,false,false>{
    // Container<Value,Value>
    typedef OwnerFunctionAssociativeAccess<K,T,Super> type;
};

template<typename K, typename T, typename Super,
         bool isMulti = std::is_same_v<Super,AbstractMultiMapAccess> || std::is_same_v<Super,AbstractMultiHashAccess>,
         bool K_is_pointer = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0,
         bool T_is_pointer = (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0>
struct AssociativeAccessSuperclassDecider : AssociativeAccessSuperclassDecider_IsContainer<K,T,Super>{
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider<K,T,Super,/*isMulti*/false,true,true>{
    typedef ReferenceCountingAssociativeMapAccess<K,T,Super> type;
};

template<typename K, typename T, typename Super>
struct AssociativeAccessSuperclassDecider<K,T,Super,/*isMulti*/true,true,true>{
    typedef ReferenceCountingAssociativeMultiMapAccess<K,T,Super> type;
};

#undef UNSUPPORTED_VOID
#undef UNSUPPORTED_RETURN

template<typename T>
struct QMapExport;
template<typename T>
struct QMultiMapExport;
template<typename T>
struct QHashExport;
template<typename T>
struct QMultiHashExport;
template<typename T>
struct QPairExport;

template<template<typename> class ExportTest, typename K, typename T, typename...Args>
struct AssociativeAccessExportTest;

template<template<typename> class ExportTest, typename K, typename T>
struct AssociativeAccessExportTest<ExportTest, K,T> : std::true_type{};

template<template<typename> class ExportTest, bool is_same, typename K, typename T, typename...Args>
struct AssociativeAccessExportCond : AssociativeAccessExportTest<ExportTest, K, T, Args...>{};

template<template<typename> class ExportTest, typename K, typename T, typename...Args>
struct AssociativeAccessExportCond<ExportTest, true, K, T, Args...> : is_complete<ExportTest<T>>{};

template<template<typename> class ExportTest, typename K, typename T, typename K2, typename T2, typename...Args>
struct AssociativeAccessExportTest<ExportTest, K,T,K2,T2,Args...> : AssociativeAccessExportCond<ExportTest, std::is_same_v<K,K2> && std::is_same_v<T,T2>, K, T, Args...> {};

} // namespace QtJambiPrivate



template<typename K, typename T>
class QMapAccess : public QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMapAccess>::type{
    typedef typename QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMapAccess>::type Super;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/QMap, QtJambiPrivate::AssociativeAccessExportTest<QtJambiPrivate::QMapExport, K,T,
                                                                                                   qint32,qint32,
                                                                                                   qint32,QVariant,
                                                                                                   QString,QString,
                                                                                                   QString,QVariant,
                                                                                                   QByteArray,QByteArray,
                                                                                                   QByteArray,QVariant
                                                                                                   >::value);
    using Container = QMap<K,T>;

    static constexpr bool supports_map_sort = QtJambiPrivate::supports_map_sort_v<QMap,K,T>;

    ~QMapAccess() override {}

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMapIteratorToJavaObject(env,
                                                          new Iterator(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iterator>,
                                                          QAssociativeConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMapIteratorToJavaObject(env,
                                                              owner,
                                                              new Iterator(std::move(iter)),
                                                              QtJambiAPI::deletePointer<Iterator>,
                                                              QAssociativeIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMapKeyIteratorToJavaObject(env,
                                                             new Iterator(std::move(iter)),
                                                             QtJambiAPI::deletePointer<Iterator>,
                                                             QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_key_value_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMapKeyValueIteratorToJavaObject(env,
                                                                  new Iterator(std::move(iter)),
                                                                  QtJambiAPI::deletePointer<Iterator>,
                                                                  QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_value_iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMapKeyValueIteratorToJavaObject(env,
                                                                      owner,
                                                                      new Iterator(std::move(iter)),
                                                                      QtJambiAPI::deletePointer<Iterator>,
                                                                      QSequentialIteratorAccess<Iterator,Container>::newInstance());
    }
protected:
    QMapAccess(){}
public:
    static QMapAccess<K, T>* newInstance();

    AbstractMapAccess* clone() override{
        return this;
    }

    auto constBegin(const void* container) const {
        return std::cbegin(*static_cast<const QMap<K,T> *>(container));
    }

    auto constEnd(const void* container) const {
        return std::cend(*static_cast<const QMap<K,T> *>(container));
    }

    auto begin(void* container) const {
        return std::begin(*static_cast<QMap<K,T> *>(container));
    }

    auto end(void* container) const {
        return std::end(*static_cast<QMap<K,T> *>(container));
    }

    template<typename Iter>
    bool isBegin(const void* container, const Iter& iter)const{
        return iter==constBegin(container);
    }

    template<typename Iter>
    bool isEnd(const void* container, const Iter& iter)const{
        return iter==constEnd(container);
    }

    template<typename Iter>
    bool isValid(const void* container, const Iter& iter)const{
        if constexpr(QtJambiPrivate::supports_less_than_v<Iter>){
            auto end = constEnd(container);
            auto begin = constBegin(container);
            return (begin<iter || begin==iter) && iter<end;
        }else{
            return !isEnd(container, iter);
        }
    }

    bool isDetached(const void* container) override{
        return reinterpret_cast<const QMap<K,T> *>(container)->isDetached();
    }

    void detach(const ContainerInfo& container) override{
        reinterpret_cast<QMap<K,T> *>(container.container)->detach();
    }

    bool isSharedWith(const void* container, const void* container2) override{
        return reinterpret_cast<const QMap<K,T> *>(container)->isSharedWith(*reinterpret_cast<const QMap<K,T> *>(container2));
    }

    void swap(JNIEnv *env, const ContainerInfo& container, const ContainerAndAccessInfo& container2) override{
        reinterpret_cast<QMap<K,T> *>(container.container)->swap(*reinterpret_cast<QMap<K,T> *>(container2.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCMap())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMap<K,T>>::needsReferenceCounting){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCSet())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    const QMetaType& keyMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<K>>());
        return type;
    }
    const QMetaType& valueMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<T>>());
        return type;
    }

    AbstractContainerAccess::DataType keyType() override{
        return QtJambiPrivate::ContainerContentType<K>::type;
    }

    AbstractContainerAccess::DataType valueType() override{
        return QtJambiPrivate::ContainerContentType<T>::type;
    }

    AbstractContainerAccess* keyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::accessFactory();
    }

    AbstractContainerAccess* valueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::accessFactory();
    }

    bool hasKeyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer;
    }
    bool hasValueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer;
    }
    bool hasKeyNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer && QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting;
    }
    bool hasValueNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer && QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    }

    void assign(void* container, const void* other) override {
        (*reinterpret_cast<QMap<K,T>*>(container)) = (*reinterpret_cast<const QMap<K,T>*>(other));
    }
    void assign(JNIEnv *env, const ContainerInfo& container, const ConstContainerAndAccessInfo& other) override {
        (*reinterpret_cast<QMap<K,T>*>(container.container)) = (*reinterpret_cast<const QMap<K,T>*>(other.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCMap())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMap<K,T>>::needsReferenceCounting){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCSet())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }
    size_t sizeOf() const override {
        return sizeof(QMap<K,T>);
    }
    size_t alignOf() const override {
        return alignof(QMap<K,T>);
    }
    void* constructContainer(void* placement) override {
        return new(placement) QMap<K,T>();
    }

    void* constructContainer(void* placement, const void* copyOf) override {
        return new(placement) QMap<K,T>(*reinterpret_cast<const QMap<K,T>*>(copyOf));
    }
    void* constructContainer(JNIEnv *, void* placement, const ConstContainerAndAccessInfo& copyOf) override {
        return constructContainer(placement, copyOf.container);
    }
    void* constructContainer(void* placement, void* move) override {
        return new(placement) QMap<K,T>(std::move(*reinterpret_cast<const QMap<K,T>*>(move)));
    }
    void* constructContainer(JNIEnv *, void* placement, const ContainerAndAccessInfo& move) override {
        return constructContainer(placement, move.container);
    }
    bool destructContainer(void* container) override {
        reinterpret_cast<QMap<K,T>*>(container)->~QMap<K,T>();
        return true;
    }

    QMetaType registerContainer(QByteArrayView containerTypeName) override {
        return QtJambiPrivate::container_registry_impl<QMap<K,T>>::register_container(containerTypeName, this);
    }

    jboolean contains(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMap, K, T>::function(env, container, key);
    }

    bool contains(const void* container, const void* key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMap, K, T>::function(container, key);
    }

    qsizetype count(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerCountObject<QMap, K, T>::function(env, container, key);
    }

    jobject begin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::begin(container), container, ptr));
    }

    jobject end(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::end(container), container, ptr));
    }

    jobject constEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cend(container), container, ptr));
    }

    jobject constBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cbegin(container), container, ptr));
    }

    jobject keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyEnd(), container, ptr));
    }

    jobject keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyBegin(), container, ptr));
    }

    jobject constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueEnd(), container, ptr));
    }

    jobject constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueBegin(), container, ptr));
    }

    jobject keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueEnd(), container, ptr));
    }

    jobject keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueBegin(), container, ptr));
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::find(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::find(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constUpperBound(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_upperBound_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.upperBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::upperBound(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constLowerBound(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_lowerBound_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.lowerBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::lowerBound(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject upperBound(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_upperBound_v<const Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.upperBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::upperBound(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject lowerBound(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_lowerBound_v<const Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.lowerBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMap<K,T>::lowerBound(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject first(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerFirst<QMap, K, T>::function(env, container);
    }

    jobject firstKey(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerFirstKey<QMap, K, T>::function(env, container);
    }

    jobject key(JNIEnv * env, const void* container, jobject value, jobject defaultKey) override {
        return QtJambiPrivate::AssociativeContainerKey<QMap, K, T>::function(env, container, value, defaultKey);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerKeys<QMap, K, T>::function(env, container);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container, jobject value) override {
        return QtJambiPrivate::AssociativeContainerKeysForValue<QMap, K, T>::function(env, container, value);
    }

    jobject last(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerLast<QMap, K, T>::function(env, container);
    }

    jobject lastKey(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerLastKey<QMap, K, T>::function(env, container);
    }

    jboolean equal(JNIEnv * env, const void* container, jobject other) override {
        return QtJambiPrivate::AssociativeContainerEquals<QMap, K, T, ContainerAPI::getAsQMap>::function(env, container, other);
    }

    qsizetype size(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMap, K, T>::function(env, container);
    }

    qsizetype size(const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMap, K, T>::function(container);
    }

    jobject value(JNIEnv * env, const void* container, jobject key, jobject defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMap, K, T>::function(env, container, key, defaultValue);
    }

    const void* value(const void* container, const void* key, const void* defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMap, K, T>::function(container, key, defaultValue);
    }

    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerValues<QMap, K, T>::function(env, container);
    }

    bool keyLessThan(JNIEnv *env, jobject key1, jobject key2) override {
        return QtJambiPrivate::AssociativeContainerElementLessThan<K>::function(env, key1, key2);
    }

    void clear(JNIEnv * env, const ContainerInfo& container) override {
        QtJambiPrivate::AssociativeContainerClear<QMap, K, T>::function(env, container);
        if constexpr(QtJambiPrivate::ContainerContentType<QMap<K,T>>::needsReferenceCounting){
            Super::clearRC(env, container.object);
        }
    }

    void insert(JNIEnv *env, const ContainerInfo& container,jobject key,jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
                Super::addUniqueRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
            Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
            Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(env, container, key, _value);
        }
    }

    void insert(void* container,const void* key,const void* _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::putRC(env, object, _key, __value);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                        }
                    }
                }
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addUniqueRC(env, object, _key);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                                Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                                Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                            }
                        }
                    }
                }
            }else{
                const void* oldValue = value(container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(oldValue){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(oldValue))){
                                Super::removeRC(env, object, __value);
                            }
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addRC(env, object, __value);
                        }
                    }
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                    }
                    if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                        Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                    }
                }
            }
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMap, K, T>::function(container, key, _value);
        }
    }

    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
            Super::removeRC(env, container.object, key, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, oldValue);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemove<QMap, K, T>::function(env, container, key);
        }
        return result;
    }

    jobject take(JNIEnv *env, const ContainerInfo& container,jobject key) override {
        jobject result = QtJambiPrivate::AssociativeContainerTake<QMap, K, T>::function(env, container, key);
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            Super::removeRC(env, container.object, key);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
        return result;
    }
private:
    template<bool _isConst>
    class KeyValueIterator : public AbstractMapAccess::KeyValueIterator{
        using Container = std::conditional_t<_isConst, const QMap<K,T>, QMap<K,T>>;
        using iterator = decltype(std::declval<Container>().begin());
        QMapAccess<K,T>* m_access;
        iterator current;
        iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(QMapAccess<K,T>* _access, Container& container)
            : m_access(_access),
            current(container.begin()),
            end(container.end()) {}
        ~KeyValueIterator() override {};
        bool hasNext() override {return current!=end;};
        QPair<jobject,jobject> next(JNIEnv * env) override {
            QPair<jobject,jobject> result{::qtjambi_cast<jobject>(env, current.key()),
                                          ::qtjambi_cast<jobject>(env, current.value())};
            ++current;
            return result;
        }
        QPair<const void*,const void*> next() override {
            QPair<const void*,const void*> result{QtJambiPrivate::ContainerContentDeref<K>::deref(current.key()), QtJambiPrivate::ContainerContentDeref<T>::deref(current.value())};
            ++current;
            return result;
        }
        bool isConst() override{
            return _isConst;
        }
        QPair<const void*,const void*> constNext() override {
            QPair<const void*,const void*> result{&current.key(), &current.value()};
            ++current;
            return result;
        }
        QPair<const void*,void*> mutableNext() override {
            if constexpr(!_isConst){
                QPair<const void*,void*> result{&current.key(), &current.value()};
                ++current;
                return result;
            }else{
                return {nullptr,nullptr};
            }
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
            };
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
            };
        }
    };
public:
    std::unique_ptr<AbstractMapAccess::KeyValueIterator> keyValueIterator(const void* container) override {
        return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator<true>(this, *reinterpret_cast<const QMap<K,T>*>(container)));
    }
    std::unique_ptr<AbstractMapAccess::KeyValueIterator> keyValueIterator(void* container) override {
        return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator<false>(this, *reinterpret_cast<QMap<K,T>*>(container)));
    }
};

template<typename K, typename T>
QMapAccess<K, T>* QMapAccess<K, T>::newInstance(){
    static QMapAccess<K, T> instance;
    return &instance;
}

class QUrl;

template<typename K, typename T>
class QMultiMapAccess : public QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMultiMapAccess>::type{
    typedef typename QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMultiMapAccess>::type Super;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/QMultiMap, QtJambiPrivate::AssociativeAccessExportTest<QtJambiPrivate::QMultiMapExport, K,T,
                                                                        qint32,QString,
                                                                        QString,QUrl,
                                                                        QString,QVariant,
                                                                        QByteArray,QByteArray
                                                                        >::value);
    using Container = QMultiMap<K,T>;

    static constexpr bool supports_map_sort = QtJambiPrivate::supports_map_sort_v<QMultiMap,K,T>;

    ~QMultiMapAccess() override {}

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiMapIteratorToJavaObject(env,
                                                          new Iterator(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iterator>,
                                                          QAssociativeConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMultiMapIteratorToJavaObject(env,
                                                                   owner,
                                                                   new Iterator(std::move(iter)),
                                                                   QtJambiAPI::deletePointer<Iterator>,
                                                                   QAssociativeIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiMapKeyIteratorToJavaObject(env,
                                                             new Iterator(std::move(iter)),
                                                             QtJambiAPI::deletePointer<Iterator>,
                                                             QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_key_value_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiMapKeyValueIteratorToJavaObject(env,
                                                                  new Iterator(std::move(iter)),
                                                                  QtJambiAPI::deletePointer<Iterator>,
                                                                  QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_value_iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMultiMapKeyValueIteratorToJavaObject(env,
                                                                           owner,
                                                                           new Iterator(std::move(iter)),
                                                                           QtJambiAPI::deletePointer<Iterator>,
                                                                           QSequentialIteratorAccess<Iterator,Container>::newInstance());
    }
protected:
    QMultiMapAccess(){}
public:
    static QMultiMapAccess<K, T>* newInstance();

    AbstractMultiMapAccess* clone() override{
        return this;
    }

    auto constBegin(const void* container) const {
        return std::cbegin(*static_cast<const QMultiMap<K,T> *>(container));
    }

    auto constEnd(const void* container) const {
        return std::cend(*static_cast<const QMultiMap<K,T> *>(container));
    }

    auto begin(void* container) const {
        return std::begin(*static_cast<QMultiMap<K,T> *>(container));
    }

    auto end(void* container) const {
        return std::end(*static_cast<QMultiMap<K,T> *>(container));
    }

    template<typename Iter>
    bool isBegin(const void* container, const Iter& iter)const{
        return iter==constBegin(container);
    }

    template<typename Iter>
    bool isEnd(const void* container, const Iter& iter)const{
        return iter==constEnd(container);
    }

    template<typename Iter>
    bool isValid(const void* container, const Iter& iter)const{
        if constexpr(QtJambiPrivate::supports_less_than_v<Iter>){
            auto end = constEnd(container);
            auto begin = constBegin(container);
            return (begin<iter || begin==iter) && iter<end;
        }else{
            return !isEnd(container, iter);
        }
    }

    bool isDetached(const void* container) override{
        return reinterpret_cast<const QMultiMap<K,T> *>(container)->isDetached();
    }

    void detach(const ContainerInfo& container) override{
        reinterpret_cast<QMultiMap<K,T> *>(container.container)->detach();
    }

    bool isSharedWith(const void* container, const void* container2) override{
        return reinterpret_cast<const QMultiMap<K,T> *>(container)->isSharedWith(*reinterpret_cast<const QMultiMap<K,T> *>(container2));
    }

    void swap(JNIEnv *env, const ContainerInfo& container, const ContainerAndAccessInfo& container2) override{
        reinterpret_cast<QMultiMap<K,T> *>(container.container)->swap(*reinterpret_cast<QMultiMap<K,T> *>(container2.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCMultiMap())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMultiMap<K,T>>::needsReferenceCounting){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCSet())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    const QMetaType& keyMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<K>>());
        return type;
    }

    const QMetaType& valueMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<T>>());
        return type;
    }

    AbstractContainerAccess::DataType keyType() override{
        return QtJambiPrivate::ContainerContentType<K>::type;
    }

    AbstractContainerAccess::DataType valueType() override{
        return QtJambiPrivate::ContainerContentType<T>::type;
    }

    AbstractContainerAccess* keyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::accessFactory();
    }

    AbstractContainerAccess* valueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::accessFactory();
    }

    bool hasKeyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer;
    }
    bool hasValueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer;
    }
    bool hasKeyNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer && QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting;
    }
    bool hasValueNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer && QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    }

    size_t sizeOf() const override {
        return sizeof(QMultiMap<K,T>);
    }
    size_t alignOf() const override {
        return alignof(QMultiMap<K,T>);
    }

    void* constructContainer(void* placement) override {
        return new(placement) QMultiMap<K,T>();
    }

    void* constructContainer(void* placement, const void* copyOf) override {
        return new(placement) QMultiMap<K,T>(*reinterpret_cast<const QMultiMap<K,T>*>(copyOf));
    }
    void* constructContainer(JNIEnv *, void* placement, const ConstContainerAndAccessInfo& copyOf) override {
        return constructContainer(placement, copyOf.container);
    }
    void* constructContainer(void* placement, void* move) override {
        return new(placement) QMultiMap<K,T>(std::move(*reinterpret_cast<const QMultiMap<K,T>*>(move)));
    }
    void* constructContainer(JNIEnv *, void* placement, const ContainerAndAccessInfo& move) override {
        return constructContainer(placement, move.container);
    }
    bool destructContainer(void* container) override {
        reinterpret_cast<QMultiMap<K,T>*>(container)->~QMultiMap<K,T>();
        return true;
    }

    void assign(void* container, const void* other) override {
        (*reinterpret_cast<QMultiMap<K,T>*>(container)) = (*reinterpret_cast<const QMultiMap<K,T>*>(other));
    }

    void assign(JNIEnv *env, const ContainerInfo& container, const ConstContainerAndAccessInfo& other) override {
        (*reinterpret_cast<QMultiMap<K,T>*>(container.container)) = (*reinterpret_cast<const QMultiMap<K,T>*>(other.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCMap())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMultiMap<K,T>>::needsReferenceCounting){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCSet())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    QMetaType registerContainer(QByteArrayView containerTypeName) override {
        return QtJambiPrivate::container_registry_impl<QMultiMap<K,T>>::register_container(containerTypeName, this);
    }

    jboolean contains(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMultiMap, K, T>::function(env, container, key);
    }

    bool contains(const void* container, const void* key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMultiMap, K, T>::function(container, key);
    }

    qsizetype count(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerCountObject<QMultiMap, K, T>::function(env, container, key);
    }

    jobject begin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::begin(container), container, ptr));
    }

    jobject end(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::end(container), container, ptr));
    }

    jobject constEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cend(container), container, ptr));
    }

    jobject constBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        using Container = QMultiMap<K,T>;
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cbegin(container), container, ptr));
    }

    jobject keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyEnd(), container, ptr));
    }

    jobject keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyBegin(), container, ptr));
    }

    jobject constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueEnd(), container, ptr));
    }

    jobject constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueBegin(), container, ptr));
    }

    jobject keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueEnd(), container, ptr));
    }

    jobject keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueBegin(), container, ptr));
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
            return convertIterator(env, ContainerIterator(QtJambiPrivate::multiMapFindKey(container, qtjambi_cast<K>(env, key)), container, ptr));
#else
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
#endif
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::find(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key, jobject value) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&,const T&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, value)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            Q_UNUSED(value)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::find(K,T)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
#ifdef QTJAMBI_MULTIMAP_KEY_LOOKUP
            return convertIterator(env, ContainerIterator(QtJambiPrivate::multiMapFindKey(container, qtjambi_cast<K>(env, key)), container, ptr));
#else
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
#endif
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::find(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key, jobject value) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&,const T&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, value)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            Q_UNUSED(value)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::find(K,T)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constUpperBound(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_upperBound_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.upperBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::upperBound(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constLowerBound(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_lowerBound_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.lowerBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::lowerBound(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject upperBound(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_upperBound_v<const Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.upperBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::upperBound(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject lowerBound(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_lowerBound_v<const Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.lowerBound(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiMap<K,T>::lowerBound(K)" QTJAMBI_STACKTRACEINFO );
        }
    }
    jobject first(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerFirst<QMultiMap, K, T>::function(env, container);
    }

    jobject firstKey(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerFirstKey<QMultiMap, K, T>::function(env, container);
    }

    jobject key(JNIEnv * env, const void* container, jobject value, jobject defaultKey) override {
        return QtJambiPrivate::AssociativeContainerKey<QMultiMap, K, T>::function(env, container, value, defaultKey);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerKeys<QMultiMap, K, T>::function(env, container);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container, jobject value) override {
        return QtJambiPrivate::AssociativeContainerKeysForValue<QMultiMap, K, T>::function(env, container, value);
    }

    jobject last(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerLast<QMultiMap, K, T>::function(env, container);
    }

    jobject lastKey(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerLastKey<QMultiMap, K, T>::function(env, container);
    }

    jboolean equal(JNIEnv * env, const void* container, jobject other) override {
        return QtJambiPrivate::AssociativeContainerEquals<QMultiMap, K, T, ContainerAPI::getAsQMultiMap>::function(env, container, other);
    }

    qsizetype size(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMultiMap, K, T>::function(env, container);
    }

    qsizetype size(const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMultiMap, K, T>::function(container);
    }

    ContainerAndAccessInfo uniqueKeys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerUniqueKeys<QMultiMap, K, T>::function(env, container);
    }

    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerValuesKey<QMultiMap, K, T>::function(env, container, key);
    }

    jobject value(JNIEnv * env, const void* container, jobject key, jobject defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMultiMap, K, T>::function(env, container, key, defaultValue);
    }

    const void* value(const void* container, const void* key, const void* defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMultiMap, K, T>::function(container, key, defaultValue);
    }

    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerValues<QMultiMap, K, T>::function(env, container);
    }

    jboolean contains(JNIEnv *env, const void* container, jobject key, jobject value) override {
        return QtJambiPrivate::AssociativeContainerContainsPair<QMultiMap, K, T>::function(env, container, key, value);
    }

    qsizetype count(JNIEnv *env, const void* container, jobject key, jobject value) override {
        return QtJambiPrivate::AssociativeContainerCountPair<QMultiMap, K, T>::function(env, container, key, value);
    }

    bool keyLessThan(JNIEnv *env, jobject key1, jobject key2) override {
        return QtJambiPrivate::AssociativeContainerElementLessThan<K>::function(env, key1, key2);
    }

    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key, jobject _value) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
            Super::removeRC(env, container.object, key, _value, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);

            }else{
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, _value, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiMap, K, T>::function(env, container, key, _value);
        }
        return result;
    }

    void replace(JNIEnv * env, const ContainerInfo& container,jobject key, jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
            Super::removeRC(env, container.object, key);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
                Super::updateRC(env, container);
            }else{
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
                Super::addRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
            Super::updateRC(env, container);
        }else{
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiMap, K, T>::function(env, container, key, _value);
        }
    }

    void clear(JNIEnv * env, const ContainerInfo& container) override {
        QtJambiPrivate::AssociativeContainerClear<QMultiMap, K, T>::function(env, container);
        if constexpr(QtJambiPrivate::ContainerContentType<QMultiMap<K,T>>::needsReferenceCounting){
            Super::clearRC(env, container.object);
        }
    }

    void insert(JNIEnv *env, const ContainerInfo& container,jobject key,jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
                Super::addUniqueRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
            Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
            Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(env, container, key, _value);
        }
    }

    void insert(void* container,const void* key,const void* _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::putRC(env, object, _key, __value);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                        }
                    }
                }
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addUniqueRC(env, object, _key);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                                Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                                Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                            }
                        }
                    }
                }
            }else{
                const void* oldValue = value(container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(oldValue){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(oldValue))){
                                Super::removeRC(env, object, __value);
                            }
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addRC(env, object, __value);
                        }
                    }
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                    }
                    if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                        Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                    }
                }
            }
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMultiMap, K, T>::function(container, key, _value);
        }
    }

    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
            Super::removeRC(env, container.object, key, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, oldValue);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiMap, K, T>::function(env, container, key);
        }
        return result;
    }

    jobject take(JNIEnv *env, const ContainerInfo& container,jobject key) override {
        jobject result = QtJambiPrivate::AssociativeContainerTake<QMultiMap, K, T>::function(env, container, key);
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            Super::removeRC(env, container.object, key);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
        return result;
    }

    void unite(JNIEnv *env, const ContainerInfo& container, ContainerAndAccessInfo& other) override {
        QtJambiPrivate::AssociativeContainerUnite<QMultiMap, K, T, ContainerAPI::getAsQMultiMap>::function(env, container, other);
        if constexpr(QtJambiPrivate::ContainerContentType<QMultiMap<K,T>>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
    }
private:
    template<bool _isConst>
    class KeyValueIterator : public AbstractMapAccess::KeyValueIterator{
        using Container = std::conditional_t<_isConst, const QMultiMap<K,T>, QMultiMap<K,T>>;
        using iterator = decltype(std::declval<Container>().begin());
        QMultiMapAccess* m_access;
        iterator current;
        iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(QMultiMapAccess* _access, Container& container)
            : m_access(_access){
            current = container.begin();
            end = container.end();
        }
        ~KeyValueIterator() override {};
        bool hasNext() override {return current!=end;};
        QPair<jobject,jobject> next(JNIEnv * env) override {
            QPair<jobject,jobject> result{::qtjambi_cast<jobject>(env, current.key()),
                                          ::qtjambi_cast<jobject>(env, current.value())};
            ++current;
            return result;
        }
        QPair<const void*,const void*> next() override {
            QPair<const void*,const void*> result{QtJambiPrivate::ContainerContentDeref<K>::deref(current.key()), QtJambiPrivate::ContainerContentDeref<T>::deref(current.value())};
            ++current;
            return result;
        }
        bool isConst() override{
            return _isConst;
        }
        QPair<const void*,const void*> constNext() override {
            QPair<const void*,const void*> result{&current.key(), &current.value()};
            ++current;
            return result;
        }
        QPair<const void*,void*> mutableNext() override {
            if constexpr(!_isConst){
                QPair<const void*,void*> result{&current.key(), &current.value()};
                ++current;
                return result;
            }else{
                return {nullptr,nullptr};
            }
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
            };
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
            };
        }
    };
public:
    std::unique_ptr<AbstractMapAccess::KeyValueIterator> keyValueIterator(const void* container) override {
        return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator<true>(this, *reinterpret_cast<const QMultiMap<K,T>*>(container)));
    }
    std::unique_ptr<AbstractMapAccess::KeyValueIterator> keyValueIterator(void* container) override {
        return std::unique_ptr<AbstractMapAccess::KeyValueIterator>(new KeyValueIterator<false>(this, *reinterpret_cast<QMultiMap<K,T>*>(container)));
    }
};

template<typename K, typename T>
QMultiMapAccess<K, T>* QMultiMapAccess<K, T>::newInstance(){
    static QMultiMapAccess<K, T> instance;
    return &instance;
}

template<typename K, typename T>
class QHashAccess : public QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractHashAccess>::type{
    typedef typename QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractHashAccess>::type Super;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/QHash, QtJambiPrivate::AssociativeAccessExportTest<QtJambiPrivate::QHashExport, K,T,
                                                                        qint32,QByteArray,
                                                                        QString,QVariant,
                                                                        QByteArray,QByteArray
                                                                        >::value);
    using Container = QHash<K,T>;

    static constexpr bool supports_map_sort = QtJambiPrivate::supports_map_sort_v<QHash,K,T>;

    ~QHashAccess() override {}

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertHashIteratorToJavaObject(env,
                                                          new Iterator(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iterator>,
                                                          QAssociativeConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertHashIteratorToJavaObject(env,
                                                               owner,
                                                               new Iterator(std::move(iter)),
                                                               QtJambiAPI::deletePointer<Iterator>,
                                                               QAssociativeIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertHashKeyIteratorToJavaObject(env,
                                                             new Iterator(std::move(iter)),
                                                             QtJambiAPI::deletePointer<Iterator>,
                                                             QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_key_value_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertHashKeyValueIteratorToJavaObject(env,
                                                                  new Iterator(std::move(iter)),
                                                                  QtJambiAPI::deletePointer<Iterator>,
                                                                  QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_value_iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertHashKeyValueIteratorToJavaObject(env,
                                                                       owner,
                                                                       new Iterator(std::move(iter)),
                                                                       QtJambiAPI::deletePointer<Iterator>,
                                                                       QSequentialIteratorAccess<Iterator,Container>::newInstance());
    }
protected:
    QHashAccess(){}
public:
    static QHashAccess<K, T>* newInstance();

    AbstractHashAccess* clone() override{
        return this;
    }

    auto constBegin(const void* container) const {
        return std::cbegin(*static_cast<const QHash<K,T> *>(container));
    }

    auto constEnd(const void* container) const {
        return std::cend(*static_cast<const QHash<K,T> *>(container));
    }

    auto begin(void* container) const {
        return std::begin(*static_cast<QHash<K,T> *>(container));
    }

    auto end(void* container) const {
        return std::end(*static_cast<QHash<K,T> *>(container));
    }

    template<typename Iter>
    bool isBegin(const void* container, const Iter& iter)const{
        return iter==constBegin(container);
    }

    template<typename Iter>
    bool isEnd(const void* container, const Iter& iter)const{
        return iter==constEnd(container);
    }

    template<typename Iter>
    bool isValid(const void* container, const Iter& iter)const{
        if constexpr(QtJambiPrivate::supports_less_than_v<Iter>){
            auto end = constEnd(container);
            auto begin = constBegin(container);
            return (begin<iter || begin==iter) && iter<end;
        }else{
            return !isEnd(container, iter);
        }
    }

    bool isDetached(const void* container) override{
        return reinterpret_cast<const QHash<K,T> *>(container)->isDetached();
    }

    void detach(const ContainerInfo& container) override{
        reinterpret_cast<QHash<K,T> *>(container.container)->detach();
    }

    bool isSharedWith(const void* container, const void* container2) override{
        return reinterpret_cast<const QHash<K,T> *>(container)->isSharedWith(*reinterpret_cast<const QHash<K,T> *>(container2));
    }

    void swap(JNIEnv *env, const ContainerInfo& container, const ContainerAndAccessInfo& container2) override{
        reinterpret_cast<QHash<K,T> *>(container.container)->swap(*reinterpret_cast<QHash<K,T> *>(container2.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCMap())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QHash<K,T>>::needsReferenceCounting){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCSet())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    const QMetaType& keyMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<K>>());
        return type;
    }

    const QMetaType& valueMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<T>>());
        return type;
    }

    AbstractContainerAccess::DataType keyType() override{
        return QtJambiPrivate::ContainerContentType<K>::type;
    }

    AbstractContainerAccess::DataType valueType() override{
        return QtJambiPrivate::ContainerContentType<T>::type;
    }

    AbstractContainerAccess* keyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::accessFactory();
    }

    AbstractContainerAccess* valueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::accessFactory();
    }

    bool hasKeyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer;
    }
    bool hasValueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer;
    }
    bool hasKeyNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer && QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting;
    }
    bool hasValueNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer && QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    }

    void assign(void* container, const void* other) override {
        (*reinterpret_cast<QHash<K,T>*>(container)) = (*reinterpret_cast<const QHash<K,T>*>(other));
    }

    void assign(JNIEnv *env, const ContainerInfo& container, const ConstContainerAndAccessInfo& other) override {
        (*reinterpret_cast<QHash<K,T>*>(container.container)) = (*reinterpret_cast<const QHash<K,T>*>(other.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCMap())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QHash<K,T>>::needsReferenceCounting){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCSet())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    QMetaType registerContainer(QByteArrayView containerTypeName) override {
        return QtJambiPrivate::container_registry_impl<QHash<K,T>>::register_container(containerTypeName, this);
    }

    size_t sizeOf() const override {
        return sizeof(QHash<K,T>);
    }
    size_t alignOf() const override {
        return alignof(QHash<K,T>);
    }
    void* constructContainer(void* placement) override {
        return new(placement) QHash<K,T>();
    }
    void* constructContainer(void* placement, const void* copyOf) override {
        return new(placement) QHash<K,T>(*reinterpret_cast<const QHash<K,T>*>(copyOf));
    }
    void* constructContainer(JNIEnv *, void* placement, const ConstContainerAndAccessInfo& copyOf) override {
        return constructContainer(placement, copyOf.container);
    }
    void* constructContainer(void* placement, void* move) override {
        return new(placement) QHash<K,T>(std::move(*reinterpret_cast<const QHash<K,T>*>(move)));
    }
    void* constructContainer(JNIEnv *, void* placement, const ContainerAndAccessInfo& move) override {
        return constructContainer(placement, move.container);
    }
    bool destructContainer(void* container) override {
        reinterpret_cast<QHash<K,T>*>(container)->~QHash<K,T>();
        return true;
    }

    qsizetype capacity(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerCapacity<QHash, K, T>::function(env, container);
    }

    jboolean contains(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerContains<QHash, K, T>::function(env, container, key);
    }

    bool contains(const void* container, const void* key) override {
        return QtJambiPrivate::AssociativeContainerContains<QHash, K, T>::function(container, key);
    }

    qsizetype count(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerCountObject<QHash, K, T>::function(env, container, key);
    }

    jobject begin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::begin(container), container, ptr));
    }
    jobject end(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::end(container), container, ptr));
    }

    jobject constEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cend(container), container, ptr));
    }

    jobject constBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cbegin(container), container, ptr));
    }

    jobject keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyEnd(), container, ptr));
    }

    jobject keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyBegin(), container, ptr));
    }

    jobject constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueEnd(), container, ptr));
    }

    jobject constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueBegin(), container, ptr));
    }

    jobject keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueEnd(), container, ptr));
    }

    jobject keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueBegin(), container, ptr));
    }

    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QHash<K,T>::find(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QHash<K,T>::find(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject key(JNIEnv * env, const void* container, jobject value, jobject defaultKey) override {
        return QtJambiPrivate::AssociativeContainerKey<QHash, K, T>::function(env, container, value, defaultKey);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerKeys<QHash, K, T>::function(env, container);
    }

    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container, jobject value) override {
        return QtJambiPrivate::AssociativeContainerKeysForValue<QHash, K, T>::function(env, container, value);
    }

    jboolean equal(JNIEnv * env, const void* container, jobject other) override {
        return QtJambiPrivate::AssociativeContainerEquals<QHash, K, T, ContainerAPI::getAsQHash>::function(env, container, other);
    }

    qsizetype size(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QHash, K, T>::function(env, container);
    }

    qsizetype size(const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QHash, K, T>::function(container);
    }

    jobject value(JNIEnv * env, const void* container, jobject key, jobject defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QHash, K, T>::function(env, container, key, defaultValue);
    }

    const void* value(const void* container, const void* key, const void* defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QHash, K, T>::function(container, key, defaultValue);
    }

    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerValues<QHash, K, T>::function(env, container);
    }
    void clear(JNIEnv * env, const ContainerInfo& container) override {
        QtJambiPrivate::AssociativeContainerClear<QHash, K, T>::function(env, container);
        if constexpr(QtJambiPrivate::ContainerContentType<QHash<K,T>>::needsReferenceCounting){
            Super::clearRC(env, container.object);
        }
    }
    void insert(JNIEnv *env, const ContainerInfo& container,jobject key,jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
                Super::addUniqueRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
            Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
            Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(env, container, key, _value);
        }
    }

    void insert(void* container,const void* key,const void* _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::putRC(env, object, _key, __value);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                        }
                    }
                }
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addUniqueRC(env, object, _key);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                                Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                                Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                            }
                        }
                    }
                }
            }else{
                const void* oldValue = value(container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(oldValue){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(oldValue))){
                                Super::removeRC(env, object, __value);
                            }
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addRC(env, object, __value);
                        }
                    }
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                    }
                    if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                        Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                    }
                }
            }
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QHash, K, T>::function(container, key, _value);
        }
    }

    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
            Super::removeRC(env, container.object, key, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, oldValue);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemove<QHash, K, T>::function(env, container, key);
        }
        return result;
    }
    jobject take(JNIEnv *env, const ContainerInfo& container,jobject key) override {
        jobject result = QtJambiPrivate::AssociativeContainerTake<QHash, K, T>::function(env, container, key);
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            Super::removeRC(env, container.object, key);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
        return result;
    }
    void reserve(JNIEnv * env, const ContainerInfo& container, qsizetype newSize) override {
        QtJambiPrivate::AssociativeContainerReserve<QHash, K, T>::function(env, container, newSize);
    }
    void reserve(void* container, qsizetype newSize) override {
        QtJambiPrivate::AssociativeContainerReserve<QHash, K, T>::function(container, newSize);
    }
private:
    template<bool _isConst>
    class KeyValueIterator : public AbstractHashAccess::KeyValueIterator{
        using Container = std::conditional_t<_isConst, const QHash<K,T>, QHash<K,T>>;
        using iterator = decltype(std::declval<Container>().begin());
        QHashAccess<K,T>* m_access;
        iterator current;
        iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(QHashAccess<K,T>* _access, Container& container)
            : m_access(_access), current(container.begin()),
              end(container.end()) {}
        ~KeyValueIterator() override {};
        bool hasNext() override {return current!=end;};
        QPair<jobject,jobject> next(JNIEnv * env) override {
            QPair<jobject,jobject> result{::qtjambi_cast<jobject>(env, current.key()),
                                          ::qtjambi_cast<jobject>(env, current.value())};
            ++current;
            return result;
        }
        QPair<const void*,const void*> next() override {
            QPair<const void*,const void*> result{QtJambiPrivate::ContainerContentDeref<K>::deref(current.key()), QtJambiPrivate::ContainerContentDeref<T>::deref(current.value())};
            ++current;
            return result;
        }
        bool isConst() override{
            return _isConst;
        }
        QPair<const void*,const void*> constNext() override {
            QPair<const void*,const void*> result{&current.key(), &current.value()};
            ++current;
            return result;
        }
        QPair<const void*,void*> mutableNext() override {
            if constexpr(!_isConst){
                QPair<const void*,void*> result{&current.key(), &current.value()};
                ++current;
                return result;
            }else{
                return {nullptr,nullptr};
            }
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
            };
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
            };
        }
    };
public:
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(const void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<true>(this, *reinterpret_cast<const QHash<K,T>*>(container)));
    }
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<false>(this, *reinterpret_cast<QHash<K,T>*>(container)));
    }
};

template<typename K, typename T>
QHashAccess<K, T>* QHashAccess<K, T>::newInstance(){
    static QHashAccess<K, T> instance;
    return &instance;
}

template<typename K, typename T>
class QMultiHashAccess : public QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMultiHashAccess>::type{
    typedef typename QtJambiPrivate::AssociativeAccessSuperclassDecider<K,T,AbstractMultiHashAccess>::type Super;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/QMultiHash, QtJambiPrivate::AssociativeAccessExportTest<QtJambiPrivate::QMultiHashExport, K,T,
                                                                        qint16,QByteArray,
                                                                        QByteArray,QByteArray
                                                                        >::value);
    using Container = QMultiHash<K,T>;

    static constexpr bool supports_map_sort = QtJambiPrivate::supports_map_sort_v<QMultiHash,K,T>;

    ~QMultiHashAccess() override {}

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiHashIteratorToJavaObject(env,
                                                          new Iterator(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iterator>,
                                                          QAssociativeConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMultiHashIteratorToJavaObject(env,
                                                                    owner,
                                                                    new Iterator(std::move(iter)),
                                                                    QtJambiAPI::deletePointer<Iterator>,
                                                                    QAssociativeIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiHashKeyIteratorToJavaObject(env,
                                                             new Iterator(std::move(iter)),
                                                             QtJambiAPI::deletePointer<Iterator>,
                                                             QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::const_key_value_iterator, Container>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        return QtJambiAPI::convertMultiHashKeyValueIteratorToJavaObject(env,
                                                                  new Iterator(std::move(iter)),
                                                                  QtJambiAPI::deletePointer<Iterator>,
                                                                  QSequentialConstIteratorAccess<Iterator,Container>::newInstance());
    }

    jobject convertIterator(JNIEnv * env, ContainerIterator<Container, typename Container::key_value_iterator, QtJambiPrivate::ContainerRef<Container>>&& iter){
        using Iterator = std::remove_reference_t<decltype(iter)>;
        QSharedPointer<QtJambiPrivate::ContainerRefPrivate> owner = iter.storage().reference();
        return QtJambiPrivate::convertMultiHashKeyValueIteratorToJavaObject(env,
                                                                            owner,
                                                                            new Iterator(std::move(iter)),
                                                                            QtJambiAPI::deletePointer<Iterator>,
                                                                            QSequentialIteratorAccess<Iterator,Container>::newInstance());
    }
protected:
    QMultiHashAccess(){}
public:
    static QMultiHashAccess<K, T>* newInstance();

    AbstractMultiHashAccess* clone() override{
        return this;
    }

    auto constBegin(const void* container) const {
        return std::cbegin(*static_cast<const QMultiHash<K,T> *>(container));
    }

    auto constEnd(const void* container) const {
        return std::cend(*static_cast<const QMultiHash<K,T> *>(container));
    }

    auto begin(void* container) const {
        return std::begin(*static_cast<QMultiHash<K,T> *>(container));
    }

    auto end(void* container) const {
        return std::end(*static_cast<QMultiHash<K,T> *>(container));
    }

    template<typename Iter>
    bool isBegin(const void* container, const Iter& iter)const{
        return iter==constBegin(container);
    }

    template<typename Iter>
    bool isEnd(const void* container, const Iter& iter)const{
        return iter==constEnd(container);
    }

    template<typename Iter>
    bool isValid(const void* container, const Iter& iter)const{
        if constexpr(QtJambiPrivate::supports_less_than_v<Iter>){
            auto end = constEnd(container);
            auto begin = constBegin(container);
            return (begin<iter || begin==iter) && iter<end;
        }else{
            return !isEnd(container, iter);
        }
    }

    bool isDetached(const void* container) override{
        return reinterpret_cast<const QMultiHash<K,T> *>(container)->isDetached();
    }

    void detach(const ContainerInfo& container) override{
        reinterpret_cast<QMultiHash<K,T> *>(container.container)->detach();
    }

    bool isSharedWith(const void* container, const void* container2) override{
        return reinterpret_cast<const QMultiHash<K,T> *>(container)->isSharedWith(*reinterpret_cast<const QMultiHash<K,T> *>(container2));
    }

    void swap(JNIEnv *env, const ContainerInfo& container, const ContainerAndAccessInfo& container2) override{
        reinterpret_cast<QMultiHash<K,T> *>(container.container)->swap(*reinterpret_cast<QMultiHash<K,T> *>(container2.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCMultiMap())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMultiHash<K,T>>::needsReferenceCounting){
            if(container2.access!=this){
                if(AbstractReferenceCountingContainer* access = container2.access->asRC()){
                    if(access->asRCSet())
                        Super::swapRC(env, container, container2);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }

    const QMetaType& keyMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<K>>());
        return type;
    }

    const QMetaType& valueMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<T>>());
        return type;
    }

    AbstractContainerAccess::DataType keyType() override{
        return QtJambiPrivate::ContainerContentType<K>::type;
    }

    AbstractContainerAccess::DataType valueType() override{
        return QtJambiPrivate::ContainerContentType<T>::type;
    }

    AbstractContainerAccess* keyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::accessFactory();
    }

    AbstractContainerAccess* valueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::accessFactory();
    }

    bool hasKeyNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer;
    }
    bool hasValueNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer;
    }
    bool hasKeyNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer && QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting;
    }
    bool hasValueNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer && QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    }

    void assign(void* container, const void* other) override {
        (*reinterpret_cast<QMultiHash<K,T>*>(container)) = (*reinterpret_cast<const QMultiHash<K,T>*>(other));
    }
    void assign(JNIEnv *env, const ContainerInfo& container, const ConstContainerAndAccessInfo& other) override {
        (*reinterpret_cast<QMultiHash<K,T>*>(container.container)) = (*reinterpret_cast<const QMultiHash<K,T>*>(other.container));
        if constexpr ((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0 && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCMap())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<QMultiHash<K,T>>::needsReferenceCounting){
            if(other.access!=this){
                if(AbstractReferenceCountingContainer* access = other.access->asRC()){
                    if(access->asRCSet())
                        Super::assignRC(env, container.object, other.object);
                    else
                        Super::updateRC(env, container);
                }else{
                    Super::updateRC(env, container);
                }
            }
        }else{
            Q_UNUSED(env);
        }
    }
    QMetaType registerContainer(QByteArrayView containerTypeName) override {
        return QtJambiPrivate::container_registry_impl<QMultiHash<K,T>>::register_container(containerTypeName, this);
    }

    size_t sizeOf() const override {
        return sizeof(QMultiHash<K,T>);
    }
    size_t alignOf() const override {
        return alignof(QMultiHash<K,T>);
    }
    void* constructContainer(void* placement) override {
        return new(placement) QMultiHash<K,T>();
    }
    void* constructContainer(void* placement, const void* copyOf) override {
        return new(placement) QMultiHash<K,T>(*reinterpret_cast<const QMultiHash<K,T>*>(copyOf));
    }
    void* constructContainer(JNIEnv *, void* placement, const ConstContainerAndAccessInfo& copyOf) override {
        return constructContainer(placement, copyOf.container);
    }
    void* constructContainer(void* placement, void* move) override {
        return new(placement) QMultiHash<K,T>(std::move(*reinterpret_cast<const QMultiHash<K,T>*>(move)));
    }
    void* constructContainer(JNIEnv *, void* placement, const ContainerAndAccessInfo& move) override {
        return constructContainer(placement, move.container);
    }
    bool destructContainer(void* container) override {
        reinterpret_cast<QMultiHash<K,T>*>(container)->~QMultiHash<K,T>();
        return true;
    }
    qsizetype capacity(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerCapacity<QMultiHash, K, T>::function(env, container);
    }
    jboolean contains(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMultiHash, K, T>::function(env, container, key);
    }
    bool contains(const void* container, const void* key) override {
        return QtJambiPrivate::AssociativeContainerContains<QMultiHash, K, T>::function(container, key);
    }
    qsizetype count(JNIEnv * env, const void* container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerCountObject<QMultiHash, K, T>::function(env, container, key);
    }
    jobject begin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::begin(container), container, ptr));
    }
    jobject end(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::end(container), container, ptr));
    }
    jobject constBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cbegin(container), container, ptr));
    }
    jobject constEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(std::cend(container), container, ptr));
    }

    jobject keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyEnd(), container, ptr));
    }

    jobject keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyBegin(), container, ptr));
    }

    jobject constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueEnd(), container, ptr));
    }

    jobject constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& ptr) override {
        const Container &container = *static_cast<const Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.constKeyValueBegin(), container, ptr));
    }

    jobject keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueEnd(), container, ptr));
    }

    jobject keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& ptr) override {
        Container &container = *static_cast<Container *>(ptr.container);
        return convertIterator(env, ContainerIterator(container.keyValueBegin(), container, ptr));
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiHash<K,T>::find(K)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject find(JNIEnv * env, const ExtendedContainerInfo& ptr, jobject key, jobject value) override {
        if constexpr(QtJambiPrivate::supports_find_v<Container,const K&,const T&> && supports_map_sort){
            Container &container = *static_cast<Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, value)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            Q_UNUSED(value)
            JavaException::raiseUnsupportedOperationException(env, "QMultiHash<K,T>::find(K,T)" QTJAMBI_STACKTRACEINFO );
        }
    }

    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            JavaException::raiseUnsupportedOperationException(env, "QMultiHash<K,T>::find(K)const" QTJAMBI_STACKTRACEINFO );
        }
    }
    jobject constFind(JNIEnv * env, const ConstExtendedContainerInfo& ptr, jobject key, jobject value) override {
        if constexpr(QtJambiPrivate::supports_find_v<const Container,const K&,const T&> && supports_map_sort){
            const Container &container = *static_cast<const Container *>(ptr.container);
            return convertIterator(env, ContainerIterator(container.find(qtjambi_cast<K>(env, key), qtjambi_cast<T>(env, value)), container, ptr));
        }else{
            Q_UNUSED(ptr)
            Q_UNUSED(key)
            Q_UNUSED(value)
            JavaException::raiseUnsupportedOperationException(env, "QMultiHash<K,T>::find(K,T)const" QTJAMBI_STACKTRACEINFO );
        }
    }
    jobject key(JNIEnv * env, const void* container, jobject value, jobject defaultKey) override {
        return QtJambiPrivate::AssociativeContainerKey<QMultiHash, K, T>::function(env, container, value, defaultKey);
    }
    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerKeys<QMultiHash, K, T>::function(env, container);
    }
    ContainerAndAccessInfo keys(JNIEnv * env, const ConstContainerInfo& container, jobject value) override {
        return QtJambiPrivate::AssociativeContainerKeysForValue<QMultiHash, K, T>::function(env, container, value);
    }
    jboolean equal(JNIEnv * env, const void* container, jobject other) override {
        return QtJambiPrivate::AssociativeContainerEquals<QMultiHash, K, T, ContainerAPI::getAsQMultiHash>::function(env, container, other);
    }
    void reserve(JNIEnv * env,const ContainerInfo& container,qsizetype newSize) override {
        QtJambiPrivate::AssociativeContainerReserve<QMultiHash, K, T>::function(env, container, newSize);
    }
    void reserve(void* container, qsizetype newSize) override {
        QtJambiPrivate::AssociativeContainerReserve<QMultiHash, K, T>::function(container, newSize);
    }
    qsizetype size(JNIEnv * env, const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMultiHash, K, T>::function(env, container);
    }
    qsizetype size(const void* container) override {
        return QtJambiPrivate::AssociativeContainerSize<QMultiHash, K, T>::function(container);
    }
    ContainerAndAccessInfo uniqueKeys(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerUniqueKeys<QMultiHash, K, T>::function(env, container);
    }
    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container, jobject key) override {
        return QtJambiPrivate::AssociativeContainerValuesKey<QMultiHash, K, T>::function(env, container, key);
    }
    jobject value(JNIEnv * env, const void* container, jobject key, jobject defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMultiHash, K, T>::function(env, container, key, defaultValue);
    }

    const void* value(const void* container, const void* key, const void* defaultValue) override {
        return QtJambiPrivate::AssociativeContainerValue<QMultiHash, K, T>::function(container, key, defaultValue);
    }
    ContainerAndAccessInfo values(JNIEnv * env, const ConstContainerInfo& container) override {
        return QtJambiPrivate::AssociativeContainerValues<QMultiHash, K, T>::function(env, container);
    }
    jboolean contains(JNIEnv *env, const void* container, jobject key, jobject value) override {
        return QtJambiPrivate::AssociativeContainerContainsPair<QMultiHash, K, T>::function(env, container, key, value);
    }
    qsizetype count(JNIEnv *env, const void* container, jobject key, jobject value) override {
        return QtJambiPrivate::AssociativeContainerCountPair<QMultiHash, K, T>::function(env, container, key, value);
    }
    void clear(JNIEnv * env, const ContainerInfo& container) override {
        QtJambiPrivate::AssociativeContainerClear<QMultiHash, K, T>::function(env, container);
        if constexpr(QtJambiPrivate::ContainerContentType<QMultiHash<K,T>>::needsReferenceCounting){
            Super::clearRC(env, container.object);
        }
    }
    void insert(JNIEnv *env, const ContainerInfo& container,jobject key,jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
                Super::addUniqueRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
                Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
                Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
            Super::addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
            Super::addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), _value);
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(env, container, key, _value);
        }
    }

    void insert(void* container,const void* key,const void* _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::putRC(env, object, _key, __value);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                        }
                    }
                }
            }else{
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            Super::addUniqueRC(env, object, _key);
                        }
                    }
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                                Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                                Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                            }
                        }
                    }
                }
            }else{
                const void* oldValue = value(container, key, nullptr);
                QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
                if(JniEnvironment env{100}){
                    if(jobject object = QtJambiAPI::findObject(env, container)){
                        if(oldValue){
                            if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(oldValue))){
                                Super::removeRC(env, object, __value);
                            }
                        }
                        if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                            Super::addRC(env, object, __value);
                        }
                    }
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
            if(JniEnvironment env{100}){
                if(jobject object = QtJambiAPI::findObject(env, container)){
                    if(jobject _key = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(key))){
                        Super::addNestedValueRC(env, object, keyType(), hasKeyNestedPointers(), _key);
                    }
                    if(jobject __value = QtJambiAPI::findObject(env, *reinterpret_cast<void*const*>(_value))){
                        Super::addNestedValueRC(env, object, valueType(), hasValueNestedPointers(), __value);
                    }
                }
            }
        }else{
            QtJambiPrivate::AssociativeContainerInsert<QMultiHash, K, T>::function(container, key, _value);
        }
    }

    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
            Super::removeRC(env, container.object, key, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
                if(result>0){
                    Super::removeRC(env, container.object, oldValue);
                }
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemove<QMultiHash, K, T>::function(env, container, key);
        }
        return result;
    }
    jobject take(JNIEnv *env, const ContainerInfo& container,jobject key) override {
        jobject result = QtJambiPrivate::AssociativeContainerTake<QMultiHash, K, T>::function(env, container, key);
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            Super::removeRC(env, container.object, key);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                Super::updateRC(env, container);
            }else{
                Super::removeRC(env, container.object, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
        return result;
    }
    qsizetype remove(JNIEnv * env, const ContainerInfo& container,jobject key, jobject _value) override {
        qsizetype result;
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
            Super::removeRC(env, container.object, key, _value, result);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
                if(result>0)
                    Super::updateRC(env, container);
            }else{
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
                if(result>0){
                    Super::removeRC(env, container.object, key);
                }
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);

            }else{
                result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, _value, result);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
            if(result>0)
                Super::updateRC(env, container);
        }else{
            result = QtJambiPrivate::AssociativeContainerRemovePair<QMultiHash, K, T>::function(env, container, key, _value);
        }
        return result;
    }
    void replace(JNIEnv * env, const ContainerInfo& container,jobject key, jobject _value) override {
        if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0
                      && (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
            Super::removeRC(env, container.object, key);
            Super::putRC(env, container.object, key, _value);
        }else if constexpr((QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
                Super::updateRC(env, container);
            }else{
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
                Super::addRC(env, container.object, key);
            }
        }else if constexpr((QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)!=0){
            if constexpr(QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);

            }else{
                jobject oldValue = value(env, container.container, key, nullptr);
                QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
                Super::removeRC(env, container.object, oldValue);
                Super::addRC(env, container.object, _value);
            }
        }else if constexpr(QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting){
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
            Super::updateRC(env, container);
        }else{
            QtJambiPrivate::AssociativeContainerReplacePair<QMultiHash, K, T>::function(env, container, key, _value);
        }
    }
    void unite(JNIEnv *env, const ContainerInfo& container, ContainerAndAccessInfo& other) override {
        QtJambiPrivate::AssociativeContainerUnite<QMultiHash, K, T, ContainerAPI::getAsQMultiHash>::function(env, container, other);
        if constexpr(QtJambiPrivate::ContainerContentType<QMultiHash<K,T>>::needsReferenceCounting){
            Super::updateRC(env, container);
        }
    }
private:
    template<bool _isConst>
    class KeyValueIterator : public AbstractHashAccess::KeyValueIterator{
        using Container = std::conditional_t<_isConst, const QMultiHash<K,T>, QMultiHash<K,T>>;
        using iterator = decltype(std::declval<Container>().begin());
        QMultiHashAccess* m_access;
        iterator current;
        iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(QMultiHashAccess* _access, Container& container)
            : m_access(_access),
              current(container.begin()),
              end(container.end())
        {
        }
        bool hasNext() override {return current!=end;};
        QPair<jobject,jobject> next(JNIEnv * env) override {
            QPair<jobject,jobject> result{::qtjambi_cast<jobject>(env, current.key()),
                                          ::qtjambi_cast<jobject>(env, current.value())};
            ++current;
            return result;
        }
        QPair<const void*,const void*> next() override {
            QPair<const void*,const void*> result{QtJambiPrivate::ContainerContentDeref<K>::deref(current.key()), QtJambiPrivate::ContainerContentDeref<T>::deref(current.value())};
            ++current;
            return result;
        }
        bool isConst() override{
            return _isConst;
        }
        QPair<const void*,const void*> constNext() override {
            QPair<const void*,const void*> result{&current.key(), &current.value()};
            ++current;
            return result;
        }
        QPair<const void*,void*> mutableNext() override {
            if constexpr(!_isConst){
                QPair<const void*,void*> result{&current.key(), &current.value()};
                ++current;
                return result;
            }else{
                return {nullptr,nullptr};
            }
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
            };
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
            };
        }
    };
public:
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(const void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<true>(this, *reinterpret_cast<const QMultiHash<K,T>*>(container)));
    }
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<false>(this, *reinterpret_cast<QMultiHash<K,T>*>(container)));
    }
};

template<typename K, typename T>
QMultiHashAccess<K, T>* QMultiHashAccess<K, T>::newInstance(){
    static QMultiHashAccess<K, T> instance;
    return &instance;
}

template<typename K, typename T>
class QPairAccess : public AbstractPairAccess{
    typedef AbstractMapAccess Super;
    QTJAMBI_CAST_INCLUDE_CHECK(QtJambi/QPair, QtJambiPrivate::AssociativeAccessExportTest<QtJambiPrivate::QPairExport, K,T,
                                                                        qint32,qint32,
                                                                        QVariant,QVariant
                                                                        >::value);
    using Container = QPair<K,T>;
    ~QPairAccess() override {}
protected:
    QPairAccess(){}
public:
    static QPairAccess<K, T>* newInstance();

    AbstractPairAccess* clone() override{
        return this;
    }

    void swap(JNIEnv *, const ContainerInfo& container, const ContainerAndAccessInfo& container2) override{
        reinterpret_cast<QPair<K,T> *>(container.container)->swap(*reinterpret_cast<QPair<K,T> *>(container2.container));
    }

    const QMetaType& firstMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<K>>());
        return type;
    }
    const QMetaType& secondMetaType() override {
        static QMetaType type(QMetaType::fromType<std::remove_cv_t<T>>());
        return type;
    }

    AbstractContainerAccess::DataType firstType() override{
        return QtJambiPrivate::ContainerContentType<K>::type;
    }

    AbstractContainerAccess::DataType secondType() override{
        return QtJambiPrivate::ContainerContentType<T>::type;
    }

    AbstractContainerAccess* firstNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::accessFactory();
    }

    AbstractContainerAccess* secondNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::accessFactory();
    }

    bool hasFirstNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer;
    }
    bool hasSecondNestedContainerAccess() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer;
    }
    bool hasFirstNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<K>::isContainer && QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting;
    }
    bool hasSecondNestedPointers() override {
        return QtJambiPrivate::ContainerContentType<T>::isContainer && QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    }

    void assign(void* container, const void* other) override {
        (*reinterpret_cast<QPair<K,T>*>(container)) = (*reinterpret_cast<const QPair<K,T>*>(other));
    }
    void assign(JNIEnv *, const ContainerInfo& container, const ConstContainerAndAccessInfo& other) override {
        (*reinterpret_cast<QPair<K,T>*>(container.container)) = (*reinterpret_cast<const QPair<K,T>*>(other.container));
    }
    size_t sizeOf() const override {
        return sizeof(QPair<K,T>);
    }
    size_t alignOf() const override {
        return alignof(QPair<K,T>);
    }
    void* constructContainer(void* placement) override {
        if constexpr(QtJambiPrivate::is_default_constructible_v<K> && QtJambiPrivate::is_default_constructible_v<T>){
            return new(placement) QPair<K,T>();
        }else{
            Q_UNUSED(placement)
            return nullptr;
        }
    }

    void* constructContainer(void* placement, const void* copyOf) override {
        if constexpr(QtJambiPrivate::is_copy_constructible_v<K> && QtJambiPrivate::is_copy_constructible_v<T>){
            return new(placement) QPair<K,T>(*reinterpret_cast<const QPair<K,T>*>(copyOf));
        }else{
            Q_UNUSED(placement)
            Q_UNUSED(copyOf)
            return nullptr;
        }
    }
    void* constructContainer(JNIEnv *, void* placement, const ConstContainerAndAccessInfo& copyOf) override {
        return constructContainer(placement, copyOf.container);
    }
    void* constructContainer(void* placement, void* move) override {
        if constexpr(QtJambiPrivate::is_move_constructible_v<K> && QtJambiPrivate::is_move_constructible_v<T>){
            return new(placement) QPair<K,T>(std::move(*reinterpret_cast<const QPair<K,T>*>(move)));
        }else{
            Q_UNUSED(placement)
            Q_UNUSED(move)
            return nullptr;
        }
    }
    void* constructContainer(JNIEnv *, void* placement, const ContainerAndAccessInfo& move) override {
        return constructContainer(placement, move.container);
    }
    bool destructContainer(void* container) override {
        if constexpr(QtJambiPrivate::is_destructible_v<K> && QtJambiPrivate::is_destructible_v<T>){
            reinterpret_cast<QPair<K,T>*>(container)->~QPair<K,T>();
            return true;
        }else{
            Q_UNUSED(container)
            return false;
        }
    }

    QMetaType registerContainer(QByteArrayView containerTypeName) override {
        return QtJambiPrivate::container_registry_impl<QPair<K,T>>::register_container(containerTypeName, this);
    }

    jobject first(JNIEnv * env, const void* container) override {
        const QPair<K,T> *pair = static_cast<const QPair<K,T> *>(container);
        return qtjambi_cast<jobject>(env, pair->first);
    }

    jobject second(JNIEnv * env, const void* container) override {
        const QPair<K,T> *pair = static_cast<const QPair<K,T> *>(container);
        return qtjambi_cast<jobject>(env, pair->second);
    }

    void setFirst(JNIEnv * env, void* container, jobject first) override {
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        pair->first = qtjambi_cast<K>(env, first);
    }

    void setSecond(JNIEnv * env, void* container, jobject second) override {
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        pair->second = qtjambi_cast<T>(env, second);
    }

    const void* first(const void* container) override{
        const QPair<K,T> *pair = static_cast<const QPair<K,T> *>(container);
        return &pair->first;
    }
    const void* second(const void* container) override{
        const QPair<K,T> *pair = static_cast<const QPair<K,T> *>(container);
        return &pair->second;
    }
    void* first(void* container) override{
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        return &pair->first;
    }
    void* second(void* container) override{
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        return &pair->second;
    }
    void setFirst(void* container, const void* first) override{
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        pair->first = *reinterpret_cast<const K*>(first);
    }
    void setSecond(void* container, const void* second) override{
        QPair<K,T> *pair = static_cast<QPair<K,T> *>(container);
        pair->second = *reinterpret_cast<const T*>(second);
    }
public:
    QPair<const void*,const void*> elements(const void* container) override {
        const QPair<K,T> *pair = static_cast<const QPair<K,T> *>(container);
        return {QtJambiPrivate::ContainerContentDeref<K>::deref(pair->first), QtJambiPrivate::ContainerContentDeref<T>::deref(pair->second)};
    }
private:
    template<bool _isConst>
    class KeyValueIterator : public AbstractHashAccess::KeyValueIterator{
        using Container = std::conditional_t<_isConst, const QPair<K,T>, QPair<K,T>>;
        QPairAccess* m_access;
        Container* container;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            container(other.container) {}
    protected:
        AbstractAssociativeAccess* access() override {return nullptr;}
    public:
        KeyValueIterator(QPairAccess* _access, Container& container)
            : m_access(_access),
            container(&container)
        {
        }
        const QMetaType& keyMetaType() override {return m_access->firstMetaType();}
        const QMetaType& valueMetaType() override {return m_access->secondMetaType();}
        DataType keyType() override {return m_access->firstType();}
        DataType valueType() override {return m_access->secondType();}
        AbstractContainerAccess* keyNestedContainerAccess() override {return m_access->firstNestedContainerAccess();}
        AbstractContainerAccess* valueNestedContainerAccess() override {return m_access->secondNestedContainerAccess();}
        bool hasKeyNestedContainerAccess() override {return m_access->hasFirstNestedContainerAccess();}
        bool hasValueNestedContainerAccess() override {return m_access->hasSecondNestedContainerAccess();}
        bool hasKeyNestedPointers() override {return m_access->hasFirstNestedPointers();}
        bool hasValueNestedPointers() override {return m_access->hasSecondNestedPointers();}
        bool hasNext() override {return container;};
        QPair<jobject,jobject> next(JNIEnv * env) override {
            QPair<jobject,jobject> result;
            if(container){
                result.first = m_access->first(env, container);
                result.second = m_access->second(env, container);
                container = nullptr;
            }
            return result;
        }
        QPair<const void*,const void*> next() override {
            QPair<const void*,const void*> result;
            if(container){
                result.first = QtJambiPrivate::ContainerContentDeref<K>::deref(container->first);
                result.second = QtJambiPrivate::ContainerContentDeref<T>::deref(container->second);
                container = nullptr;
            }
            return result;
        }
        bool isConst() override{
            return _isConst;
        }
        QPair<const void*,const void*> constNext() override {
            QPair<const void*,const void*> result;
            if(container){
                result.first = &container->first;
                result.second = &container->second;
                container = nullptr;
            }
            return result;
        }
        QPair<const void*,void*> mutableNext() override {
            if constexpr(!_isConst){
                QPair<const void*,void*> result;
                if(container){
                    result.first = &container->first;
                    result.second = &container->second;
                    container = nullptr;
                }
                return result;
            }else{
                return {nullptr,nullptr};
            }
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return container==reinterpret_cast<const KeyValueIterator&>(other).container;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
            };
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            return [](JNIEnv* env,const void* pointer) -> jobject{
                return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
            };
        }
    };
public:
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(const void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<true>(this, *reinterpret_cast<const QPair<K,T>*>(container)));
    }
    std::unique_ptr<AbstractHashAccess::KeyValueIterator> keyValueIterator(void* container) override {
        return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator<false>(this, *reinterpret_cast<QPair<K,T>*>(container)));
    }
private:
    template<bool is_const>
    class ElementIterator : public AbstractSequentialAccess::ElementIterator{
        using Container = std::conditional_t<is_const, const QPair<K,T>, QPair<K,T>>;
        QPairAccess* m_access;
        Container* container;
        uint index = 0;
        ElementIterator(const ElementIterator& other)
            :m_access(other.m_access),
            container(other.container) {}
    protected:
        AbstractSequentialAccess* access() override { return nullptr; }
    public:
        ElementIterator(QPairAccess* _access, Container& container)
            :m_access(_access),
            container(&container) {}
        ~ElementIterator() override {};
        const QMetaType& elementMetaType() override {
            switch(index){
            case 0:
                return m_access->firstMetaType();
            default:
                return m_access->secondMetaType();
            }
        }
        DataType elementType() override {
            switch(index){
            case 0:
                return m_access->firstType();
            default:
                return m_access->secondType();
            }
        }
        AbstractContainerAccess* elementNestedContainerAccess() override {
            switch(index){
            case 0:
                return m_access->firstNestedContainerAccess();
            case 1:
                return m_access->secondNestedContainerAccess();
            default:
                return nullptr;
            }
        }
        bool hasNestedContainerAccess() override {
            return elementNestedContainerAccess();
        }
        bool hasNestedPointers() override {
            switch(index){
            case 0:
                return m_access->hasFirstNestedPointers();
            default:
                return m_access->hasSecondNestedPointers();
            }
        }
        bool hasNext() override {return index<2;};
        jobject next(JNIEnv * env) override {
            switch(index){
            case 0:
                ++index;
                return m_access->first(env, container);
            case 1:
                ++index;
                return m_access->second(env, container);
            default:
                return nullptr;
            }
        }
        const void* next() override {
            switch(index){
            case 0:
                ++index;
                return QtJambiPrivate::ContainerContentDeref<K>::deref(container->first);
            case 1:
                ++index;
                return QtJambiPrivate::ContainerContentDeref<T>::deref(container->second);
            default:
                return nullptr;
            }
        };
        const void* constNext() override {
            switch(index){
            case 0:
                ++index;
                return &container->first;
            case 1:
                ++index;
                return &container->second;
            default:
                return nullptr;
            }
        };
        bool isConst() override{
            return is_const;
        }
        void* mutableNext() override {
            if constexpr(!is_const){
                switch(index){
                case 0:
                    ++index;
                    return &container->first;
                case 1:
                    ++index;
                    return &container->second;
                default:
                    return nullptr;
                }
            }else{
                return nullptr;
            }
        }
        bool operator==(const AbstractSequentialAccess::ElementIterator& other) const override {
            return container==reinterpret_cast<const ElementIterator&>(other).container && index==reinterpret_cast<const ElementIterator&>(other).index;
        }
        std::unique_ptr<AbstractSequentialAccess::ElementIterator> clone() const override {
            return std::unique_ptr<AbstractSequentialAccess::ElementIterator>(new ElementIterator(*this));
        }
        std::function<jobject(JNIEnv*,const void*)> elementConverter() const override {
            switch(index){
            case 0:
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return ::qtjambi_cast<jobject>(env, reinterpret_cast<const K*>(pointer));
                };
            default:
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return ::qtjambi_cast<jobject>(env, reinterpret_cast<const T*>(pointer));
                };
            }
        }
    };
public:
    std::unique_ptr<AbstractSequentialAccess::ElementIterator> elementIterator(const void* container) override {
        return std::unique_ptr<AbstractSequentialAccess::ElementIterator>(new ElementIterator<true>(this, *reinterpret_cast<const QPair<K,T>*>(container)));
    }
    std::unique_ptr<AbstractSequentialAccess::ElementIterator> elementIterator(void* container) override {
        return std::unique_ptr<AbstractSequentialAccess::ElementIterator>(new ElementIterator<false>(this, *reinterpret_cast<QPair<K,T>*>(container)));
    }
};

template<typename K, typename T>
QPairAccess<K, T>* QPairAccess<K, T>::newInstance(){
    static QPairAccess<K, T> instance;
    return &instance;
}

template<template<typename K, typename T> class Container, typename K, typename T>
struct AssociativeContainerAccess{
    static constexpr AbstractContainerAccess* newInstance(){return nullptr;}
};

template<typename K, typename T>
struct AssociativeContainerAccess<QMap,K,T> : QMapAccess<K,T>{
};

template<typename K, typename T>
struct AssociativeContainerAccess<QMultiMap,K,T> : QMultiMapAccess<K,T>{
};

template<typename K, typename T>
struct AssociativeContainerAccess<QHash,K,T> : QHashAccess<K,T>{
};

template<typename K, typename T>
struct AssociativeContainerAccess<QMultiHash,K,T> : QMultiHashAccess<K,T>{
};

template<typename K, typename T>
struct AssociativeContainerAccess<QPair,K,T> : QPairAccess<K,T>{
};

namespace QtJambiPrivate{

template<typename T>
struct ContainerContentType;

template<typename K, typename T>
struct ContainerContentType<QMap<K,T>>{
    static constexpr AbstractContainerAccess::DataType type = AbstractContainerAccess::Value;
    static constexpr bool isContainer = true;
    static constexpr bool needsReferenceCounting = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)
                                                  || (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)
                                                  || QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting
                                                  || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    static constexpr bool needsOwnerCheck = ContainerContentType<K>::needsOwnerCheck
                                            || QtJambiPrivate::ContainerContentType<T>::needsOwnerCheck;
    static constexpr AbstractContainerAccess* accessFactory(){return QMapAccess<K,T>::newInstance();};
};

template<typename K, typename T>
struct ContainerContentType<QHash<K,T>>{
    static constexpr AbstractContainerAccess::DataType type = AbstractContainerAccess::Value;
    static constexpr bool isContainer = true;
    static constexpr bool needsReferenceCounting = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)
                                                  || (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)
                                                  || QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting
                                                  || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    static constexpr bool needsOwnerCheck = ContainerContentType<K>::needsOwnerCheck
                                            || QtJambiPrivate::ContainerContentType<T>::needsOwnerCheck;
    static constexpr AbstractContainerAccess* accessFactory(){return QHashAccess<K,T>::newInstance();};
};

template<typename K, typename T>
struct ContainerContentType<QMultiMap<K,T>>{
    static constexpr AbstractContainerAccess::DataType type = AbstractContainerAccess::Value;
    static constexpr bool isContainer = true;
    static constexpr bool needsReferenceCounting = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)
                                                  || (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)
                                                  || QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting
                                                  || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    static constexpr bool needsOwnerCheck = ContainerContentType<K>::needsOwnerCheck
                                            || QtJambiPrivate::ContainerContentType<T>::needsOwnerCheck;
    static constexpr AbstractContainerAccess* accessFactory(){return QMultiMapAccess<K,T>::newInstance();};
};

template<typename K, typename T>
struct ContainerContentType<QMultiHash<K,T>>{
    static constexpr AbstractContainerAccess::DataType type = AbstractContainerAccess::Value;
    static constexpr bool isContainer = true;
    static constexpr bool needsReferenceCounting = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)
                                                  || (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)
                                                  || QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting
                                                  || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    static constexpr bool needsOwnerCheck = ContainerContentType<K>::needsOwnerCheck
                                            || QtJambiPrivate::ContainerContentType<T>::needsOwnerCheck;
    static constexpr AbstractContainerAccess* accessFactory(){return QMultiHashAccess<K,T>::newInstance();};
};

template<typename K, typename T>
struct ContainerContentType<QPair<K,T>>{
    static constexpr AbstractContainerAccess::DataType type = AbstractContainerAccess::Value;
    static constexpr bool isContainer = true;
    static constexpr bool needsReferenceCounting = (QtJambiPrivate::ContainerContentType<K>::type & AbstractContainerAccess::PointersMask)
                                                   || (QtJambiPrivate::ContainerContentType<T>::type & AbstractContainerAccess::PointersMask)
                                                   || QtJambiPrivate::ContainerContentType<K>::needsReferenceCounting
                                                   || QtJambiPrivate::ContainerContentType<T>::needsReferenceCounting;
    static constexpr bool needsOwnerCheck = ContainerContentType<K>::needsOwnerCheck
                                            || QtJambiPrivate::ContainerContentType<T>::needsOwnerCheck;
    static constexpr AbstractContainerAccess* accessFactory(){return QPairAccess<K,T>::newInstance();};
};

} // namespace QtJambiPrivate

#endif // CONTAINERACCESS_ASSOCIATIVE_H
