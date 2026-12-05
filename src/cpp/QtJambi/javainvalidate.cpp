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
#include <new>
#include <type_traits>

// Common test for all non-forced invalidations.
// Evaluated at invalidation time because Java may take ownership during the call.
static bool invalidateLinkTest(const QSharedPointer<QtJambiLink>& link){
    return link
            && link->ownership() != QtJambiLink::Ownership::Java
//          && !link->createdByJava()
            && !link->isShell()
            && !link->isQObject()
            // the wrapper of an object reporting its deletion is invalidated on deletion
            && !link->isDeletionReporting();
}
static bool forcedInvalidateLinkTest(const QSharedPointer<QtJambiLink>& link){return !link.isNull();}

// For scope.cpp: invalidation by an already known link.
void invalidateLink(JNIEnv *env, const QSharedPointer<QtJambiLink>& link, bool forced){
    if(forced ? forcedInvalidateLinkTest(link) : invalidateLinkTest(link))
        link->invalidate(env);
}

// for wrappers created for an argument that is invalidated after use
void invalidateBorrowedLink(JNIEnv *env, const QSharedPointer<QtJambiLink>& link){
    if(invalidateLinkTest(link))
        link->invalidateBorrowed(env);
}

bool invalidateJavaObject(JNIEnv *env, jobject java_object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object, false, false)){
        if (invalidateLinkTest(link)) {
            link->invalidate(env);
        }
        return true;
    }
    return false;
}

bool invalidateArray(JNIEnv *env, jobjectArray java_array)
{
    bool result = false;
    Q_ASSERT(java_array);
    jsize array_size = env->GetArrayLength(java_array);
    for (int i=0; i<array_size; ++i) {
        jobject java_element = env->GetObjectArrayElement(java_array, i);
        if (java_element) {
            result |= invalidateJavaObject(env, java_element);
        }
    }
    return result;
}

bool invalidateCollection(JNIEnv *env, jobject java_collection)
{
    bool result = false;
    Q_ASSERT(java_collection);
    if(!invalidateJavaObject(env, java_collection)){
        jobject __qt__iterator = QtJambiAPI::iteratorOfJavaIterable(env, java_collection);
        while(QtJambiAPI::hasJavaIteratorNext(env, __qt__iterator)) {
            jobject java_element = QtJambiAPI::nextOfJavaIterator(env, __qt__iterator);
            if (java_element) {
                result |= invalidateJavaObject(env, java_element);
            }
        }
    }
    return result;
}

bool forcedInvalidateJavaObject(JNIEnv *env, jobject java_object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object, false, false)){
        link->invalidate(env);
        return true;
    }
    return false;
}

bool forcedInvalidateArray(JNIEnv *env, jobjectArray java_array)
{
    bool result = false;
    Q_ASSERT(java_array);
    jsize array_size = env->GetArrayLength(java_array);
    for (int i=0; i<array_size; ++i) {
        jobject java_element = env->GetObjectArrayElement(java_array, i);
        if (java_element) {
            result |= forcedInvalidateJavaObject(env, java_element);
        }
    }
    return result;
}

bool forcedInvalidateCollection(JNIEnv *env, jobject java_collection)
{
    bool result = false;
    Q_ASSERT(java_collection);
    if(!forcedInvalidateJavaObject(env, java_collection)){
        jobject __qt__iterator = QtJambiAPI::iteratorOfJavaIterable(env, java_collection);
        while(QtJambiAPI::hasJavaIteratorNext(env, __qt__iterator)) {
            jobject java_element = QtJambiAPI::nextOfJavaIterator(env, __qt__iterator);
            if (java_element) {
                result |= forcedInvalidateJavaObject(env, java_element);
            }
        }
    }
    return result;
}

void InvalidateAfterUse::invalidate(JNIEnv *env, jobject java_object){
    (void)invalidateJavaObject(env, java_object);
}

void InvalidateAfterUse::invalidate(JNIEnv *env, QtJambiNativeID nativeId){
    invalidateLink(env, QtJambiLink::fromNativeId(nativeId), false);
}

void InvalidateAfterUse::forcedInvalidate(JNIEnv *env, jobject java_object){
    (void)forcedInvalidateJavaObject(env, java_object);
}

void InvalidateAfterUse::forcedInvalidate(JNIEnv *env, QtJambiNativeID nativeId){
    if (QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(nativeId)) {
        link->invalidate(env);
    }
}

template<typename JObject, bool(INVALIDATE)(JNIEnv*, JObject)>
struct InvalidateObjectAfterUsePrivate{
    InvalidateObjectAfterUsePrivate(JObject object) noexcept
        : m_object(object)
    {}
    void invalidate(JNIEnv *env) noexcept {
        jthrowable exn = nullptr;
        if(env->ExceptionCheck()){
            exn = env->ExceptionOccurred();
            env->ExceptionClear();
        }
        QtJambiExceptionInhibitor __exnHandler;
        try{
            INVALIDATE(env, m_object);
        }catch(const JavaException& exn){
            m_object = nullptr;
            __exnHandler.handle(env, exn, nullptr);
        } catch (const std::exception& e) {
            qCWarning(DebugAPI::internalCategory, "%s", e.what());
        } catch (...) {
        }
        if(exn){
            env->Throw(exn);
        }
    }

    JObject m_object;
};

template<bool(TEST)(const QSharedPointer<QtJambiLink>&)>
struct InvalidateNativeIDAfterUsePrivate{
    InvalidateNativeIDAfterUsePrivate(const QSharedPointer<QtJambiLink>& link) noexcept
        : m_link(link)
    {}
    void invalidate(JNIEnv *env) noexcept {
        QtJambiExceptionInhibitor __exnHandler;
        try{
            QSharedPointer<QtJambiLink> link = m_link.toStrongRef();
            if(TEST(link)){
                link->invalidate(env);
            }
        }catch(const JavaException& exn){
            __exnHandler.handle(env, exn, nullptr);
        } catch (const std::exception& e) {
            qCWarning(DebugAPI::internalCategory, "%s", e.what());
        } catch (...) {
        }
    }
    QWeakPointer<QtJambiLink> m_link;
};


template<typename Impl>
static void cleanupAfterUse(JNIEnv *env, void* storage) noexcept {
    Impl* impl = std::launder(reinterpret_cast<Impl*>(storage));
    impl->invalidate(env);
    impl->~Impl();
}

template<typename Impl, typename... Args>
AbstractInvalidateAfterUse::AbstractInvalidateAfterUse(std::in_place_type_t<Impl>, JNIEnv *env, Args&&... args) noexcept
    : m_env(env),
      m_cleanup(&cleanupAfterUse<Impl>)
{
    static_assert(sizeof(Impl) <= sizeof(m_storage), "m_storage too small");
    static_assert(alignof(Impl) <= alignof(void*), "m_storage insufficiently aligned");
    new (m_storage) Impl(std::forward<Args>(args)...);
}

AbstractInvalidateAfterUse::~AbstractInvalidateAfterUse()
{
    m_cleanup(m_env, m_storage);
}

InvalidateAfterUse::InvalidateAfterUse(JNIEnv *env, jobject object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobject,invalidateJavaObject>>, env, object)
{}

InvalidateAfterUse::InvalidateAfterUse(JNIEnv *env, QtJambiNativeID nativeId) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateNativeIDAfterUsePrivate<invalidateLinkTest>>, env, QtJambiLink::fromNativeId(nativeId))
{}

ForcedInvalidateAfterUse::ForcedInvalidateAfterUse(JNIEnv *env, jobject object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobject,forcedInvalidateJavaObject>>, env, object)
{}

ForcedInvalidateAfterUse::ForcedInvalidateAfterUse(JNIEnv *env, QtJambiNativeID nativeId) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateNativeIDAfterUsePrivate<forcedInvalidateLinkTest>>, env, QtJambiLink::fromNativeId(nativeId))
{}

InvalidateContainerAfterUse::InvalidateContainerAfterUse(JNIEnv *env, jobject object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobject,invalidateCollection>>, env, object)
{}

InvalidateArrayAfterUse::InvalidateArrayAfterUse(JNIEnv *env, jobjectArray object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobjectArray,invalidateArray>>, env, object)
{}

ForcedInvalidateContainerAfterUse::ForcedInvalidateContainerAfterUse(JNIEnv *env, jobject object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobject,forcedInvalidateCollection>>, env, object)
{}

ForcedInvalidateArrayAfterUse::ForcedInvalidateArrayAfterUse(JNIEnv *env, jobjectArray object) noexcept
    : AbstractInvalidateAfterUse(std::in_place_type<InvalidateObjectAfterUsePrivate<jobjectArray,forcedInvalidateArray>>, env, object)
{}
