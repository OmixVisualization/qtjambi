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

#ifndef QTJAMBILINK_P_H
#define QTJAMBILINK_P_H

#include <atomic>
#include <QtCore/QMutex>
#include <QtCore/QPointer>
#include <QtCore/QObject>
#include <QtCore/QEvent>
#include <QtCore/QList>
#include <QtCore/QVarLengthArray>
#include <QtCore/QRunnable>
#include "utils_p.h"
#include "registryutil_p.h"
#include "objectdata.h"
#include "coreapi.h"

enum class QtJambiNativeID : jlong;

#if defined(QTJAMBI_DEBUG_TOOLS) || !defined(QT_NO_DEBUG)
#define QTJAMBI_INCREASE_COUNTER_THIS(counter) TestAPI::increaseDebugCounter(TestAPI::DebugCounters::counter, QtJambiLink::qtTypeName());
#define QTJAMBI_INCREASE_COUNTER(counter, _this) if(_this) TestAPI::increaseDebugCounter(TestAPI::DebugCounters::counter, _this->qtTypeName());
#define QTJAMBI_INCREASE_COUNTER2(counter, qtTypeName) TestAPI::increaseDebugCounter(TestAPI::DebugCounters::counter, qtTypeName);
namespace TestAPI{
enum class DebugCounters;
void increaseDebugCounter(DebugCounters debugCounter, const char*className);
}
#else
#define QTJAMBI_INCREASE_COUNTER_THIS(counter)
#define QTJAMBI_INCREASE_COUNTER(counter, _this)
#define QTJAMBI_INCREASE_COUNTER2(counter, qtTypeName)
#endif

#if defined(QTJAMBI_DEBUG_TOOLS) || defined(QTJAMBI_LINK_NAME) || !defined(QT_NO_DEBUG)
#define LINK_NAME_ARG(A) A,
#define LINK_NAME_META_TYPE_ARG(META_TYPE) META_TYPE.name(),
#else
#define LINK_NAME_ARG(A)
#define LINK_NAME_META_TYPE_ARG(META_TYPE)
#endif

class SuperTypeInfos;

typedef std::function<void(JNIEnv*, jobject, jvalue *)> CallEmitMethod;

class QtJambiLink;

class QThreadObjectData;

struct ValueOwnerObjectDataPrivate;

struct ValueOwnerObjectData : public QtJambiObjectData
{
    ValueOwnerObjectData(const QObject* object);
    ~ValueOwnerObjectData() override;
    void addDeleter(const QtJambiUtils::Runnable& deleter);
    void addDeleter(QtJambiUtils::Runnable&& deleter);
    const QPointer<const QObject>& pointer() const;
private:
    Q_DISABLE_COPY_MOVE(ValueOwnerObjectData)
    QExplicitlySharedDataPointer<ValueOwnerObjectDataPrivate> d;
    template<typename>
    friend class OwnedObjectLink;
};

struct DependencyManagerObjectData : public QtJambiObjectData
{
    DependencyManagerObjectData();
    ~DependencyManagerObjectData() override;
    void addFinalization(void* data, FinalizationExecutor executor, FinalizationDeleter deleter);
    void addFinalization(JNIEnv* env, jobject data, FinalizationExecutor executor, FinalizationDeleter deleter);
    void removeFinalization(JNIEnv* env, void* data, bool execute = false);
    void removeFinalization(JNIEnv* env, jobject data, bool execute = false);
    bool hasDependencies() const;
    void invalidateDependentObjects(QObject* obj, JNIEnv* env);
    void clear(QObject* obj, JNIEnv* env);
    void clear(QObject* obj);
    void addDependentObject(const QSharedPointer<QtJambiLink>& dependent);
    void removeDependentObject(const QSharedPointer<QtJambiLink>& dependent);
    QList<QSharedPointer<QtJambiLink>> takeDependentObjects(const void* pointer);
    static DependencyManagerObjectData* instance(const QObject* object, bool forceConstruction = true);
private:
    void addConDestroyedObject(const QSharedPointer<QtJambiLink>& dependent);
    void removeConDestroyedObject(const QSharedPointer<QtJambiLink>& dependent);
    Q_DISABLE_COPY_MOVE(DependencyManagerObjectData)
    void clear(JNIEnv* env,
               QSet<QWeakPointer<QtJambiLink>>& dependentObjects,
               QHash<void*,QPair<FinalizationExecutor,FinalizationDeleter>>& finalizations,
               QSet<QWeakPointer<QtJambiLink>>& qpropertyObjects);
    QSet<QWeakPointer<QtJambiLink>> m_dependentObjects;
    QHash<void*,QPair<FinalizationExecutor,FinalizationDeleter>> m_finalizations;
    QHash<jint,void*> m_finalizationData;
    QSet<QWeakPointer<QtJambiLink>> m_condestroyedObjects;
    friend QtJambiLink;
};

class ExtendedLinkInterface{
protected:
    ExtendedLinkInterface() = default;
    virtual ~ExtendedLinkInterface();
public:
    virtual bool hasExtension()const = 0;
};

struct QtJambiLinkObjectData : public QtJambiObjectData
{
    QtJambiLinkObjectData(const QWeakPointer<QtJambiLink> & link);

    inline const QWeakPointer<QtJambiLink>& link() const { return m_link; }
    virtual const QMetaObject* metaObject() const = 0;
    void clear(JNIEnv * env);

private:
    inline void resetLink(QWeakPointer<QtJambiLink>&& link) {m_link = std::move(link);}
    Q_DISABLE_COPY_MOVE(QtJambiLinkObjectData)
    QWeakPointer<QtJambiLink> m_link;
    friend class QtJambiLink;
    friend struct LinkObjectData;
    friend struct ThreadLinkObjectData;
    friend struct MetaObjectThreadLinkObjectData;
};

struct LinkObjectData : public QtJambiLinkObjectData{
    using QtJambiLinkObjectData::QtJambiLinkObjectData;
    ~LinkObjectData() override;
    inline const QMetaObject* metaObject() const override {return nullptr; }
    Q_DISABLE_COPY_MOVE(LinkObjectData)
};

struct MetaObjectLinkObjectData : public LinkObjectData{
    MetaObjectLinkObjectData(const QWeakPointer<QtJambiLink> & link, const QMetaObject* metaObject);
    inline const QMetaObject* metaObject() const override {return m_metaObject; }
private:
    const QMetaObject* m_metaObject;
    Q_DISABLE_COPY_MOVE(MetaObjectLinkObjectData)
};

struct ThreadLinkObjectDataImpl{
private:
    ThreadLinkObjectDataImpl(QThread* thread);
    Qt::HANDLE m_threadId;
    Q_DISABLE_COPY_MOVE(ThreadLinkObjectDataImpl)
    friend struct ThreadLinkObjectData;
    friend struct MetaObjectThreadLinkObjectData;
};

struct ThreadLinkObjectData : public QtJambiLinkObjectData, public ThreadLinkObjectDataImpl{
    ThreadLinkObjectData(QThread* thread, const QWeakPointer<QtJambiLink> & link);
    ~ThreadLinkObjectData() override;
    inline const QMetaObject* metaObject() const override {return nullptr; }
private:
    Q_DISABLE_COPY_MOVE(ThreadLinkObjectData)
};

struct MetaObjectThreadLinkObjectData : public ThreadLinkObjectData{
    MetaObjectThreadLinkObjectData(QThread* thread, const QWeakPointer<QtJambiLink> & link, const QMetaObject* metaObject);
    inline const QMetaObject* metaObject() const override {return m_metaObject; }
private:
    const QMetaObject* m_metaObject;
    Q_DISABLE_COPY_MOVE(MetaObjectThreadLinkObjectData)
};

/*
 * Primary base of QtJambiLink. Its only member m_fastPointer is part of the
 * ABI contract of QtJambiNativeID (see QtJambiPrivate::fastPointerFromNativeId
 * in qtjambiapi_nativeid.h): it is the second pointer-sized word after the vptr.
 * It is either nullptr or a pointer equal to typedPointer(any type),
 * i.e. not null, without interface offset and without dangling pointer check.
 * It is set once after construction and only ever reset to nullptr.
 */
class QtJambiLinkHead{
public:
    inline void* fastPointer() const noexcept { return m_fastPointer.load(std::memory_order_acquire); }
protected:
    inline QtJambiLinkHead() noexcept {
        // layout required by QtJambiPrivate::fastPointerFromNativeId
        Q_ASSERT(reinterpret_cast<const std::atomic<void*>*>(this)+1 == &m_fastPointer);
    }
    virtual ~QtJambiLinkHead() = default;
    inline void setFastPointer(void* ptr) noexcept { m_fastPointer.store(ptr, std::memory_order_release); }
    inline void clearFastPointer() noexcept { m_fastPointer.store(nullptr, std::memory_order_release); }
private:
    std::atomic<void*> m_fastPointer{nullptr};
    Q_DISABLE_COPY_MOVE(QtJambiLinkHead)
};

class QtJambiLink : public QtJambiLinkHead{
public:
    enum class Ownership : quint8 {
        None =                      0x00000000,
        Java =                      0x00000001,   // Weak ref to java object, deleteNativeObject deletes c++ object
        Cpp =                       0x00000002,    // Strong ref to java object until c++ object is deleted, deleteNativeObject does *not* delete c++ obj.
        Split =                     0x00000004  // Weak ref to java object, deleteNativeObject does *not* delete c++ object. Only for objects not created by Java.
    };

    enum class Flag : quint32{
        None = 0,
        // the ownership is kept separately in m_ownership
        IsDeletionReporting =       0x00000001, // the object reports its deletion (CoreAPI::reportDeletion)
        // 0x00000002 and 0x00000004 are free
        IsInitialized =             0x00000008,
        JavaObjectIsReleased =      0x00000010,
        IsOffsetsUnregistered =     0x00000020,
        CreatedByJava =             0x00000040,
        IsScheduledForInvalidation = 0x00000080, // an enclosing scope already invalidates this link after use
        IsShell =                   0x00000100,
        IsJavaLinkDetached =        0x00000200,
        HasBeenCleaned =            0x00000400,
        BlockDeletion =             0x00000800,
        IsDisposed =                0x00001000,
        IsInDestructor =            0x00002000,
        IsDeleteLater =             0x00004000,
        NoNativeDeletion =          0x00008000,
        IsDependent =               0x00010000,
        HasDependencies =           0x00020000,
        IsManaged =                 0x00040000,
        HasDisposedSignal =         0x00080000,
        IsPendingValueOwner =       0x00100000,
        NoDebugMessaging =          0x00200000,
        IsPointerRegistered =       0x00400000,
        NeedsReferenceCounting =    0x00800000,
        shared_ptr =                0x01000000,
        QSharedPointer =            0x02000000,
        weak_ptr =                  0x04000000,
        QWeakPointer =              0x08000000,
        SmartPointerMask =          0x0f000000,
        IsQThread =                 0x10000000,
        IsAdoptedThread =           0x20000000,
        NoGlobalRef =               0x40000000,
#if defined(QTJAMBI_DEBUG_TOOLS)
        IsListed =                  0x80000000,
#endif
    };
    typedef QFlags<Flag> Flags;

    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool isCopy,
                                                                 PtrDeleterFunction destructor_function,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool isCopy,
                                                                 PtrDeleterFunction destructor_function,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool isCopy,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool isCopy,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrDeleterFunction destructor_function,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrDeleterFunction destructor_function,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrDeleterFunction destructor_function,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrDeleterFunction destructor_function,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                 QtJambiLink::Ownership ownership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);

    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 AbstractContainerAccess* containerAccess,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 AbstractContainerAccess* containerAccess,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 AbstractContainerAccess* containerAccess,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool cppOwnership,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 PtrDeleterFunction destructor_function,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 PtrOwnerFunction ownerFunction,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                 const QMetaType& metaType,
                                                                 SafeBool cppOwnership,
                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                 TypeInfoSupplier typeInfoSupplier);

    static QSharedPointer<QtJambiLink> createLinkForDependentObject(JNIEnv *env, jobject java, void *ptr, const QMetaType& metaType,
                                                                           SafeBool created_by_java, SafeBool is_shell, PtrOwnerFunction ownerFunction, const QObject* dependsOn, QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForDependentObject(JNIEnv *env, jobject java, void *ptr, const QMetaType& metaType,
                                                                           SafeBool created_by_java, SafeBool is_shell, PtrOwnerFunction ownerFunction, const QObject* dependsOn, QtJambiLink::Ownership ownership,
                                                                           const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForDependentObject(JNIEnv *env, jobject java, void *ptr,
                                                                           LINK_NAME_ARG(const char* qt_name)
                                                                           SafeBool created_by_java, SafeBool is_shell,
                                                                           PtrDeleterFunction destructor_function,
                                                                           const QObject* dependsOn, QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createExtendedLinkForObject(JNIEnv *env, jobject java, void *ptr,
                                                                    LINK_NAME_ARG(const char* qt_name)
                                                                    SafeBool created_by_java, SafeBool is_shell,
                                                                    PtrDeleterFunction destructor_function,
                                                                    QPointer<const QObject>&& extension, QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForDependentObject(JNIEnv *env, jobject java, void *ptr, const QMetaType& metaType,
                                                                           SafeBool created_by_java, SafeBool is_shell, const QObject* dependsOn, QtJambiLink::Ownership ownership);
    static QSharedPointer<QtJambiLink> createLinkForDependentObject(JNIEnv *env, jobject java, void *ptr, const QMetaType& metaType,
                                                                           SafeBool created_by_java, SafeBool is_shell, const QObject* dependsOn, QtJambiLink::Ownership ownership,
                                                                           const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForOwnedObject(JNIEnv *env, jobject java, void *ptr,
                                                                       LINK_NAME_ARG(const char* qt_name)
                                                                       const QSharedPointer<QtJambiLink>& owner, PtrDeleterFunction destructor_function);
    static QSharedPointer<QtJambiLink> createLinkForOwnedObject(JNIEnv *env, jobject java, void *ptr,
                                                                       LINK_NAME_ARG(const char* qt_name)
                                                                       const QSharedPointer<QtJambiLink>& owner);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                       LINK_NAME_ARG(const char* qt_name)
                                                                       const QSharedPointer<QtJambiLink>& owner, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForNativeObject(JNIEnv *env, jobject java, void *ptr,
                                                                       LINK_NAME_ARG(const char* qt_name)
                                                                       const QSharedPointer<QtJambiLink>& owner, PtrDeleterFunction destructor_function, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const QSharedPointer<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const std::shared_ptr<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const QSharedPointer<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const std::shared_ptr<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const QSharedPointer<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const std::shared_ptr<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const QSharedPointer<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const std::shared_ptr<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const QSharedPointer<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const QSharedPointer<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const std::shared_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const std::shared_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const SmartPointer<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const SmartPointer<char>& smartPointer,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         PtrOwnerFunction ownerFunction,
                                                                         const SmartPointer<char>& smartPointer);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         SafeBool created_by_java, SafeBool is_shell,
                                                                         const SmartPointer<char>& smartPointer);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const SmartPointer<char>& smartPointer,
                                                                         AbstractContainerAccess* containerAccess);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                         LINK_NAME_ARG(const char* qt_name)
                                                                         const SmartPointer<char>& smartPointer,
                                                                         AbstractContainerAccess* containerAccess,
                                                                         const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QSharedPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QSharedPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QWeakPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QWeakPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::shared_ptr<char>& smartPointer,
                                                                            const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::shared_ptr<char>& smartPointer,
                                                                                const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::weak_ptr<char>& smartPointer,
                                                                            const QMetaType& elementMetaType);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                    SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::weak_ptr<char>& smartPointer,
                                                                                const QMetaType& elementMetaType);

    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QSharedPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QSharedPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::shared_ptr<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::shared_ptr<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction);

    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QWeakPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QWeakPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::weak_ptr<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::weak_ptr<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QSharedPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QSharedPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::shared_ptr<char>& smartPointer,
                                                                            const QMetaType& elementMetaType,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::shared_ptr<char>& smartPointer,
                                                                                const QMetaType& elementMetaType,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QWeakPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QWeakPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::weak_ptr<char>& smartPointer,
                                                                            const QMetaType& elementMetaType,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::weak_ptr<char>& smartPointer,
                                                                                const QMetaType& elementMetaType,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QSharedPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QSharedPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            QWeakPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                QWeakPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::shared_ptr<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::shared_ptr<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            std::weak_ptr<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                std::weak_ptr<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                        LINK_NAME_ARG(const char* qt_name)
                                                                                        SafeBool created_by_java, SafeBool is_shell,
                                                                                        QPointer<const QObject>&& extension,
                                                                                        PtrOwnerFunction ownerFunction,
                                                                                        const QSharedPointer<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                                 QPointer<const QObject>&& extension,
                                                                                 const QSharedPointer<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                        LINK_NAME_ARG(const char* qt_name)
                                                                                        SafeBool created_by_java, SafeBool is_shell,
                                                                                        QPointer<const QObject>&& extension,
                                                                                        PtrOwnerFunction ownerFunction,
                                                                                        const std::shared_ptr<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                                 QPointer<const QObject>&& extension,
                                                                                 const std::shared_ptr<char>& smartPointer);
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QObject *object, SafeBool isQThread);
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QObject *object){
        return createLinkForNativeQObject(env, java, object, false);
    }
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QThread *object){
        return createLinkForNativeQObject(env, java, object, true);
    }
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QObject *object, SafeBool isQThread, /*nonnull*/ const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QObject *object, SafeBool isQThread, const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNativeQObject(JNIEnv *env, jobject& java, QObject *object, SafeBool isQThread, const InterfaceOffsetInfo& interfaceOffsetInfo, /*nonnull*/ const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, std::weak_ptr<QObject>& smartPointer, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, std::weak_ptr<QObject>& smartPointer,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, QWeakPointer<QObject>& smartPointer, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, QWeakPointer<QObject>& smartPointer,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, std::shared_ptr<QObject>& smartPointer, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, std::shared_ptr<QObject>& smartPointer,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, QSharedPointer<QObject>& smartPointer, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell, QObject* object, SafeBool isQThread, QSharedPointer<QObject>& smartPointer,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, const QMetaObject* superTypeForCustomMetaObject = nullptr);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const std::shared_ptr<QObject>& smartPointer, SafeBool isQThread);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const std::shared_ptr<QObject>& smartPointer, SafeBool isQThread, /*nonnull*/const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const std::shared_ptr<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const std::shared_ptr<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, /*nonnull*/const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const QSharedPointer<QObject>& smartPointer, SafeBool isQThread);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const QSharedPointer<QObject>& smartPointer, SafeBool isQThread, /*nonnull*/const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const QSharedPointer<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell, const QSharedPointer<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo, /*nonnull*/const QMetaObject* superTypeForCustomMetaObject);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, QSharedPointer<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, QSharedPointer<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                                   const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, std::shared_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, std::shared_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                                   const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, QWeakPointer<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, QWeakPointer<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                                   const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, std::weak_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess);
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, std::weak_ptr<char>& smartPointer, AbstractContainerAccess* containerAccess,
                                                                                   const InterfaceOffsetInfo& interfaceOffsetInfo);
    static QSharedPointer<QtJambiLink> createLinkForNewQObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, const QMetaObject* metaObject, QObject *object, const SuperTypeInfos* superTypeInfos, SafeBool created_by_java, SafeBool is_shell, SafeBool hasCustomMetaObject, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewQObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, const QMetaObject* metaObject, QThread *object, const SuperTypeInfos* superTypeInfos, SafeBool created_by_java, SafeBool is_shell, SafeBool hasCustomMetaObject, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, void *ptr, const SuperTypeInfos* superTypeInfos, const QMetaType& metaType, SafeBool created_by_java, SafeBool is_shell, PtrOwnerFunction ownerFunction, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, void *ptr, const SuperTypeInfos* superTypeInfos, const QMetaType& metaType, SafeBool created_by_java, SafeBool is_shell, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, void *ptr, const SuperTypeInfos* superTypeInfos, SafeBool created_by_java, SafeBool is_shell, PtrDeleterFunction destructor_function, PtrOwnerFunction ownerFunction, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, void *ptr, const SuperTypeInfos* superTypeInfos, SafeBool created_by_java, SafeBool is_shell, PtrDeleterFunction destructor_function, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env, jclass objectClass, jobject nativeLink, jobject java, const std::type_info& typeId, void *ptr, const SuperTypeInfos* superTypeInfos, SafeBool created_by_java, SafeBool is_shell, JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env,
                                                                        jclass objectClass,
                                                                        jobject nativeLink,
                                                                        jobject java,
                                                                        const std::type_info& typeId,
                                                                        void *ptr,
                                                                        const SuperTypeInfos* superTypeInfos,
                                                                        SafeBool created_by_java,
                                                                        SafeBool is_shell,
                                                                        AbstractContainerAccess* containerAccess,
                                                                        JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env,
                                                                        jclass objectClass,
                                                                        jobject nativeLink,
                                                                        jobject java,
                                                                        const std::type_info& typeId,
                                                                        void *ptr,
                                                                        const SuperTypeInfos* superTypeInfos,
                                                                        SafeBool created_by_java,
                                                                        SafeBool is_shell,
                                                                        AbstractContainerAccess* containerAccess,
                                                                        PtrDeleterFunction destructor_function,
                                                                        JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> createLinkForNewObject(JNIEnv *env,
                                                                        jclass objectClass,
                                                                        jobject nativeLink,
                                                                        jobject java,
                                                                        const std::type_info& typeId,
                                                                        void *ptr,
                                                                        const SuperTypeInfos* superTypeInfos,
                                                                        SafeBool created_by_java,
                                                                        SafeBool is_shell,
                                                                        AbstractContainerAccess* containerAccess,
                                                                        PtrDeleterFunction destructor_function,
                                                                        PtrOwnerFunction ownerFunction,
                                                                        JavaException& ocurredException);
    static QSharedPointer<QtJambiLink> fromNativeId(QtJambiNativeID native_id) noexcept;
    static QSharedPointer<QtJambiLink> findLinkForQObject(const QObject *qobject);
    // Usually zero or one link per pointer: kept on the stack, no heap allocation.
    typedef QVarLengthArray<QSharedPointer<QtJambiLink>,4> LinksForPointer;
    static LinksForPointer findLinksForPointer(const void *ptr);
    static QSharedPointer<QtJambiLink> findFirstLinkForPointer(const void *ptr);
    static jobject findObjectForPointer(JNIEnv* env, jclass clazz, const void *ptr);
    static jobject findObjectForPointer(JNIEnv* env, jclass clazz, const void *ptr, QSharedPointer<QtJambiLink>& link);
    static QSharedPointer<QtJambiLink> findLinkForJavaObject(JNIEnv *env, jobject java);
    static QSharedPointer<QtJambiLink> findLinkForJavaInterface(JNIEnv *env, jobject java, bool forceCreation = true, bool initialize = true);
    static void* findPointerForJavaObject(JNIEnv *env, jobject java);
    static void* findPointerForJavaInterface(JNIEnv *env, jobject java, const std::type_info& typeId);
    static jobject getNativeLink(JNIEnv *env, jobject java);
    static void registerQObjectInitialization(void *ptr, const QSharedPointer<QtJambiLink>& link);
    static void unregisterQObjectInitialization(void *ptr);
private:
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell,
                                                                                 const SmartPointer<QObject>& smartPointer, SafeBool isQThread);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell,
                                                                                 const SmartPointer<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const QMetaObject* superTypeForCustomMetaObject);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell,
                                                                                 const SmartPointer<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, SafeBool is_shell,
                                                                                 const SmartPointer<QObject>& smartPointer, SafeBool isQThread,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                                 const QMetaObject* superTypeForCustomMetaObject);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                 QObject* object, SafeBool isQThread, SmartPointer<QObject>& smartPointer,
                                                                                 const QMetaObject* superTypeForCustomMetaObject = nullptr);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToQObject(JNIEnv *env, jobject java, SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                 QObject* object, SafeBool isQThread, SmartPointer<QObject>& smartPointer,
                                                                                 const InterfaceOffsetInfo& interfaceOffsetInfo,
                                                                                 const QMetaObject* superTypeForCustomMetaObject = nullptr);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                        LINK_NAME_ARG(const char* qt_name)
                                                                                        SafeBool created_by_java, SafeBool is_shell,
                                                                                        QPointer<const QObject>&& extension,
                                                                                        PtrOwnerFunction ownerFunction,
                                                                                        const SmartPointer<char>& smartPointer);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createExtendedLinkForSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                 LINK_NAME_ARG(const char* qt_name)
                                                                                 SafeBool created_by_java, SafeBool is_shell,
                                                                                 QPointer<const QObject>&& extension,
                                                                                 const SmartPointer<char>& smartPointer);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                SmartPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                SmartPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction,
                                                                                const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                SmartPointer<char>& smartPointer,
                                                                                const QMetaType& elementMetaType);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                LINK_NAME_ARG(const char* qt_name)
                                                                                SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                                PtrOwnerFunction ownerFunction,
                                                                                void* pointer,
                                                                                SmartPointer<char>& smartPointer,
                                                                                PtrDeleterFunction deleterFunction);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, SmartPointer<char>& smartPointer,
                                                                                   AbstractContainerAccess* containerAccess);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                                   LINK_NAME_ARG(const char* qt_name)
                                                                                   QtJambiLink::Ownership ownership,
                                                                                   void* pointer, SmartPointer<char>& smartPointer,
                                                                                   AbstractContainerAccess* containerAccess,
                                                                                   const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            SmartPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            SmartPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction,
                                                                            const InterfaceOffsetInfo& interfaceOffsetInfo);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            SmartPointer<char>& smartPointer,
                                                                            const QMetaType& elementMetaType);
    template<template<typename> class SmartPointer>
    static QSharedPointer<QtJambiLink> createLinkForNewSmartPointerToObject(JNIEnv *env, jobject java,
                                                                            LINK_NAME_ARG(const char* qt_name)
                                                                            SafeBool created_by_java, QtJambiLink::Ownership ownership, SafeBool is_shell,
                                                                            void* pointer,
                                                                            SmartPointer<char>& smartPointer,
                                                                            PtrDeleterFunction deleterFunction);
public:
    QtJambiLink(JNIEnv *env, jobject nativeLink,
                    LINK_NAME_ARG(const char* qt_name)
                    SafeBool created_by_java, SafeBool is_shell, JavaException& ocurredException);
protected:
    virtual ~QtJambiLink();
    virtual void deleteNativeObject(JNIEnv *env = nullptr, bool forced = false) = 0;
public:
    bool hasDisposedSignal() const;
    void setHasDisposedSignal();
    jobject getJavaObjectLocalRef(JNIEnv *env) const;
    bool createdByJava() const;
    bool isShell() const;
    // the native object reported its deletion when the link was created (CoreAPI::registerDeletionReportingObject)
    inline bool isDeletionReporting() const { return m_flags.testFlag(Flag::IsDeletionReporting); }
    inline void clearDeletionReporting() { m_flags.setFlag(Flag::IsDeletionReporting, false); }
    bool needsReferenceCounting() const;
    void setNeedsReferenceCounting(bool);
    bool isDebugMessagingDisabled()const;
    void disableDebugMessaging();
    virtual void setCppOwnership(JNIEnv *env);
    virtual void setSplitOwnership(JNIEnv *env);
    virtual void setJavaOwnership(JNIEnv *env);
    virtual void setDefaultOwnership(JNIEnv *env);
    virtual Ownership ownership() const;
    void reset(JNIEnv *env);
    void detachJavaLink(JNIEnv *env);
    virtual void invalidate(JNIEnv *env) = 0;
    virtual QObject *qobject() const = 0;
    virtual bool isQObject() const = 0;
    bool isQThread() const;
    void setIsQThread(bool n);
    bool isAdoptedThread() const;
    void setAdoptedThread(bool n);
    virtual bool qobjectDeleted() const = 0;
    virtual bool isSmartPointer() const = 0;
    QString describe() const;
    virtual bool isMultiInheritanceType() const;

    bool isInDestructor() const;
    QtJambiLink::Flag smartPointerType() const;

    /* Deletes any global references to the java object so that it can
       be finalized by the virtual machine.
       Returns disposition bitmask. */
    void releaseJavaObject(JNIEnv *env);

    /* Triggered by native jni functions when a java object has been
       finalized. */
    void onClean(JNIEnv *env);

    /* Called by the native jni fucntion when the java object has been
       disposed */
    void onDispose(JNIEnv *env);

    jobject nativeLink(JNIEnv* env) const;

    virtual void init(JNIEnv* env);

    inline virtual AbstractContainerAccess* containerAccess() const { return nullptr; }
    inline virtual const InterfaceOffsetInfo* interfaceOffsetInfo() const { return nullptr; }
    inline virtual const QMetaType* metaType() const { return nullptr; }
    inline virtual PtrOwnerFunction ownerFunction() const{return nullptr;}
    inline virtual PtrDeleterFunction deleterFunction() const{return nullptr;}
    inline virtual jobject getExtraSignal(JNIEnv *, const QMetaMethod&) const{
        return nullptr;
    }

    virtual void *pointer() const = 0;
    virtual void addInterface(const std::type_info& qtInterfaceType);
    virtual void removeInterface(const std::type_info& qtInterfaceType);
    virtual bool isInterfaceAvailable(const std::type_info& qtInterfaceType) const;

    virtual void* typedPointer(const std::type_info& qtType) const;
    void addFinalization(void* data, FinalizationExecutor executor, FinalizationDeleter deleter);
    void addFinalization(JNIEnv * env, jobject data, FinalizationExecutor executor, FinalizationDeleter deleter);
    void removeFinalization(JNIEnv * env, void* data, bool execute = false);
    void removeFinalization(JNIEnv * env, jobject data, bool execute = false);
    void registerDependentObject(const QSharedPointer<QtJambiLink>& link);
    void unregisterDependentObject(const QSharedPointer<QtJambiLink>& link);
    void registerConDestroyedObject(JNIEnv * env, const QSharedPointer<QtJambiLink>& link);
    void unregisterConDestroyedObject(JNIEnv * env, const QSharedPointer<QtJambiLink>& link);
    static void registerDependentObject(const QObject* object, const QSharedPointer<QtJambiLink>& link);
    static void unregisterDependentObject(const QObject* object, const QSharedPointer<QtJambiLink>& link);
    static void registerConDestroyedObject(JNIEnv * env, const QObject* object, const QSharedPointer<QtJambiLink>& link);
    static void unregisterConDestroyedObject(JNIEnv * env, const QObject* object, const QSharedPointer<QtJambiLink>& link);
    static void addFinalization(const QObject* object, void* data, FinalizationExecutor executor, FinalizationDeleter deleter);
    static void addFinalization(const QObject* object, JNIEnv * env, jobject data, FinalizationExecutor executor, FinalizationDeleter deleter);
    static void removeFinalization(const QObject* object, JNIEnv * env, void* data, bool execute = false);
    static void removeFinalization(const QObject* object, JNIEnv * env, jobject data, bool execute = false);

#if defined(QTJAMBI_DEBUG_TOOLS) || defined(QTJAMBI_LINK_NAME) || !defined(QT_NO_DEBUG)
    const char* qtTypeName() const;
#endif
#if defined(QTJAMBI_DEBUG_TOOLS)
    const char* debugFlagsToString(char* buf)const;
protected:
    static void registerLink(QtJambiLink* link);
    static void unregisterLink(QtJambiLink* link);
public:
    static int dumpLinks(JNIEnv * env);
    static bool hasDeleteLaterEvents();
#endif
public:
    bool isInitialized() const;
    bool isDeleteLater() const;
    bool isCleanedUp() const;
    // Marks the link as scheduled for invalidation after use.
    // Returns false if it is already scheduled, i.e. an enclosing scope invalidates it.
    bool scheduleInvalidation();
    void unscheduleInvalidation();
    bool isScheduledForInvalidation() const;
    // Invalidates a wrapper created for an argument that is invalidated after use.
    // Detaching first also releases the strong Java reference, so that neither
    // invalidate() nor the destructor needs a further Java call.
    void invalidateBorrowed(JNIEnv *env);
    QSharedPointer<QtJambiLink> getStrongPointer() const;
    inline QWeakPointer<QtJambiLink> getWeakPointer() const { return getStrongPointer(); }
    inline operator QSharedPointer<QtJambiLink>() const { return getStrongPointer(); }
    inline operator QWeakPointer<QtJambiLink>() const { return getStrongPointer(); }
protected:
    void resetDataLink(QtJambiLinkObjectData* data);
    void dispose();
    void setDeleteLater();
    void invalidateDependentObjects(JNIEnv *env);
    void clearAllDependencies(JNIEnv *env);
    void clearAllDependencies();
    void setInDestructor();
    virtual void unregisterOffsets(void *ptr);
    void registerPointer(void*);
    void unregisterPointer(void*);
    void unregisterPointers(const QVector<void*>& pointers);
    virtual void *plainPointer() const = 0;
private:
    struct LinkDeleter{
        void operator()(QtJambiLink*);
    };
    struct LinkDisposer{
        void operator()(QtJambiLink*);
    };
    typedef QtSharedPointer::ExternalRefCountWithCustomDeleter<QtJambiLink, LinkDeleter> ExternalRefCountData;
    // The reference counter is placed in front of the link in the same allocation (see operator new).
    static QtSharedPointer::ExternalRefCountData* createRefCount(QtJambiLink* link);
    bool hasEmbeddedRefCount() const;
    QtSharedPointer::ExternalRefCountData *const m_refCount;
public:
    // Links are allocated together with their reference counter: [counter][link].
    // The block is released when the last weak reference to the counter is gone.
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
private:
protected:
    jobject m_nativeLink;
    Flags m_flags;
    // fits into the padding behind m_flags
    Ownership m_ownership = Ownership::None;
#if defined(QTJAMBI_DEBUG_TOOLS) || defined(QTJAMBI_LINK_NAME) || !defined(QT_NO_DEBUG)
    const char* m_qtTypeName;
#endif
private:
    void disposeManaged(JNIEnv *env);
    friend class QtJambiShellImpl;
    friend struct ThreadLinkObjectDataImpl;
    friend struct QtJambiLinkObjectData;
    friend struct DependencyManagerObjectData;
    friend class AbstractPointerToQObjectLink;
    friend QtSharedPointer::ExternalRefCountWithCustomDeleter<QtJambiLink, QtSharedPointer::NormalDeleter>;
    friend QtSharedPointer::ExternalRefCountWithCustomDeleter<const QtJambiLink, QtSharedPointer::NormalDeleter>;
    friend jobject CoreAPI::metaObjectCast(JNIEnv *env, jobject object, jclass targetType);
};

template<>
struct QtSharedPointer::ExternalRefCountWithCustomDeleter<QtJambiLink, QtSharedPointer::NormalDeleter>{
    typedef const void* DestroyerFn;
    static constexpr char safetyCheckDeleter = 0;
    static constexpr char deleter = 0;
    static ExternalRefCountData* create(QtJambiLink*, QtSharedPointer::NormalDeleter, DestroyerFn);
};

template<>
struct QtSharedPointer::ExternalRefCountWithCustomDeleter<const QtJambiLink, QtSharedPointer::NormalDeleter>{
    typedef const void* DestroyerFn;
    static constexpr char safetyCheckDeleter = 0;
    static constexpr char deleter = 0;
    static ExternalRefCountData* create(const QtJambiLink*, QtSharedPointer::NormalDeleter, DestroyerFn);
};

namespace QtJambiPrivate{
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, QSharedPointer<QObject>& output);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, QWeakPointer<QObject>& output);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, std::shared_ptr<QObject>& output);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, std::weak_ptr<QObject>& output);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, QSharedPointer<char>& output, const std::type_info* typeId = nullptr);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, QWeakPointer<char>& output, const std::type_info* typeId = nullptr);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, std::shared_ptr<char>& output, const std::type_info* typeId = nullptr);
bool convertToNativeSmartPointer(const QSharedPointer<QtJambiLink>& link, std::weak_ptr<char>& output, const std::type_info* typeId = nullptr);

template<template<typename> class SmartPointer>
struct SmartPointerUtility{
};

template<>
struct SmartPointerUtility<QSharedPointer>{
    template<typename T, typename... Args>
    static constexpr QSharedPointer<T> SharedPointer(Args... args){
        return QSharedPointer<T>(args...);
    }
    template<typename T>
    static constexpr QSharedPointer<T> SharedPointer(const QSharedPointer<T>& other, T* ptr){
        return QtSharedPointer::copyAndSetPointer(ptr, other);
    }
    template<typename T, typename X>
    static constexpr QSharedPointer<T> SharedPointer(const QSharedPointer<X>& other, T* ptr){
        return QtSharedPointer::copyAndSetPointer(ptr, reinterpret_cast<const QSharedPointer<T>&>(other));
    }
    template<typename T, typename... Args>
    static constexpr QWeakPointer<T> WeakPointer(Args... args){
        return QWeakPointer<T>(args...);
    }
    static constexpr auto SharedPointerFlag = QtJambiLink::Flag::QSharedPointer;
    static constexpr auto WeakPointerFlag = QtJambiLink::Flag::QWeakPointer;
};

template<>
struct SmartPointerUtility<std::shared_ptr>{
    template<typename T, typename... Args>
    static constexpr std::shared_ptr<T> SharedPointer(Args... args){
        return std::shared_ptr<T>(args...);
    }
    template<typename T>
    static constexpr std::shared_ptr<T> SharedPointer(const std::shared_ptr<T>& other, T* ptr){
        return std::shared_ptr<T>(other, ptr);
    }
    template<typename T, typename X>
    static constexpr std::shared_ptr<T> SharedPointer(const std::shared_ptr<X>& other, T* ptr){
        return std::shared_ptr<T>(reinterpret_cast<const std::shared_ptr<X>&>(other), ptr);
    }
    template<typename T, typename... Args>
    static constexpr std::weak_ptr<T> WeakPointer(Args... args){
        return std::weak_ptr<T>(args...);
    }
    static constexpr auto SharedPointerFlag = QtJambiLink::Flag::shared_ptr;
    static constexpr auto WeakPointerFlag = QtJambiLink::Flag::weak_ptr;
};

template<>
struct SmartPointerUtility<QWeakPointer>{
    template<typename T, typename... Args>
    static constexpr QSharedPointer<T> SharedPointer(Args... args){
        return QSharedPointer<T>(args...);
    }
    template<typename T>
    static constexpr QSharedPointer<T> SharedPointer(const QSharedPointer<T>& other, T* ptr){
        return QtSharedPointer::copyAndSetPointer(ptr, other);
    }
    template<typename T, typename X>
    static constexpr QSharedPointer<T> SharedPointer(const QSharedPointer<X>& other, T* ptr){
        return QtSharedPointer::copyAndSetPointer(ptr, reinterpret_cast<const QSharedPointer<T>&>(other));
    }
    template<typename T, typename... Args>
    static constexpr QWeakPointer<T> WeakPointer(Args... args){
        return QWeakPointer<T>(args...);
    }
    static constexpr auto SharedPointerFlag = QtJambiLink::Flag::QSharedPointer;
    static constexpr auto WeakPointerFlag = QtJambiLink::Flag::QWeakPointer;
};

template<>
struct SmartPointerUtility<std::weak_ptr>{
    template<typename T, typename... Args>
    static constexpr std::shared_ptr<T> SharedPointer(Args... args){
        return std::shared_ptr<T>(args...);
    }
    template<typename T>
    static constexpr std::shared_ptr<T> SharedPointer(const std::shared_ptr<T>& other, T* ptr){
        return std::shared_ptr<T>(other, ptr);
    }
    template<typename T, typename X>
    static constexpr std::shared_ptr<T> SharedPointer(const std::shared_ptr<X>& other, T* ptr){
        return std::shared_ptr<T>(reinterpret_cast<const std::shared_ptr<X>&>(other), ptr);
    }
    template<typename T, typename... Args>
    static constexpr std::shared_ptr<T> WeakPointer(Args... args){
        return std::weak_ptr<T>(args...);
    }
    static constexpr auto SharedPointerFlag = QtJambiLink::Flag::shared_ptr;
    static constexpr auto WeakPointerFlag = QtJambiLink::Flag::weak_ptr;
};

}//namespace QtJambiPrivate


class QtJambiLinkScope : public QtJambiScope{
public:
    QtJambiLinkScope(const QSharedPointer<QtJambiLink>& _link);
    Q_DISABLE_COPY_MOVE(QtJambiLinkScope)

    QtJambiLink * link() const;
};

#endif // QTJAMBILINK_P_H
