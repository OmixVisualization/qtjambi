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

#ifndef REGISTRYUTIL_P_H
#define REGISTRYUTIL_P_H

#include <QtCore/QSet>
#include <QtCore/QMap>
#include <QtCore/QVector>
#include <typeindex>
#include "registryapi.h"
#include "jobjectwrapper.h"
#include "typeentry_p.h"
#include "utils_p.h"

class SuperTypeInfos;

#define OptionalBool std::optional<bool>
jclass getGlobalClassRef(JNIEnv *env, jclass cls, QByteArrayView className = {});

size_t qHash(const std::type_index& idx, size_t seed = 0) Q_DECL_NOEXCEPT;
size_t qHash(const char *p, size_t seed = 0) Q_DECL_NOEXCEPT;
const QMetaObject* registeredOriginalMetaObject(const std::type_info& typeId);
PtrDeleterFunction deleter(const std::type_info& typeId);
const char* getInterface(QByteArrayView qt_name);
const char * getQtName(const std::type_info& typeId);
const char * getJavaName(const std::type_info& typeId);
bool isFunctional(const std::type_info& typeId);
bool isStdFunction(const std::type_info& typeId);
bool isFunctionPointer(const std::type_info& typeId);
bool isInterface(const std::type_info& typeId);
const std::type_info* getInterfaceTypeForIID(const char*interface_iid);
const std::type_info* getTypeByJavaName(QByteArrayView javaName);
inline const std::type_info* getTypeByJavaName(const QByteArray& java_name){
    return getTypeByJavaName(QByteArrayView(java_name));
}
inline const std::type_info* getTypeByJavaName(const char * java_name){
    return getTypeByJavaName(QByteArrayView(java_name));
}
inline const std::type_info* getTypeByJavaName(const QString& java_name){
    return getTypeByJavaName(java_name.toLatin1());
}
bool isJavaNameNamespace(const QByteArray& java_name);
bool isQtNameNamespace(const QByteArray& qt_name);
const QMetaObject* registeredNamespaceMetaObject(const QByteArray& java_name);
const std::type_info* getTypeByQtName(const QByteArray& qt_name);
const std::type_info* getTypeByQtName(QByteArrayView qt_name);
inline const std::type_info* getTypeByQtName(const char * qt_name){
    return getTypeByQtName(QByteArrayView(qt_name));
}
const std::type_info* getTypeByMetaObject(const QMetaObject* metaObject);
QMetaType registeredMetaType(const std::type_info& typeId);
int registeredInterfaceOffset(const std::type_info& qt_base, const std::type_info& qt_interface);
const QVector<const RegistryAPI::SignalMetaInfo>* signalMetaInfos(const QMetaObject* metaObject);
QList<QMetaMethod> getExtraSignalsOfMetaObject(const QMetaObject* metaObject);
RegistryAPI::ParameterInfoProviderFn registeredParameterInfoProviderFn(const QMetaObject* metaObject);
bool isValueOwner(const QMetaObject* metaObject);
const std::type_info* getTypeByMetaType(const QMetaType& metaType);
PtrOwnerFunction registeredOwnerFunction(const std::type_info& typeId);
NewContainerAccessFunction getContainerAccessFactory(const std::type_info& typeId);
bool isPolymorphicBase(const std::type_info& typeId);
QPair<size_t,size_t> getValueSizeAndAlignment(const std::type_info& typeId);
QPair<size_t,size_t> getShellSizeAndAlignment(const std::type_info& typeId);
QPair<const char*,const char*> iteratorJavaType(const std::type_info& containerTypeId, const std::type_info& iteratorTypeId);

enum class EntryTypes
{
    Unspecific = 0,
    ObjectTypeInfo,
    EnumTypeInfo,
    FlagsTypeInfo,
    StdFunctionTypeInfo,
    FunctionPointerTypeInfo,
    InterfaceValueTypeInfo,
    InterfaceTypeInfo,
    QObjectTypeInfo,
    ValueTypeInfo,
    SpecialTypeInfo,
    StringTypeInfo,
    PrimitiveTypeInfo,
    IteratorTypeInfo
};
EntryTypes getEntryType(const std::type_info& typeId);

bool isInterface(QByteArrayView qt_interface);
bool hasCustomMetaObject(const std::type_info& typeId, const QMetaObject** superTypeMetaObject = nullptr);
const QMetaObject* customMetaObject(const std::type_info& typeId);
RegistryAPI::DestructorFn registeredDestructor(const std::type_info& typeId);
FunctionalResolver registeredFunctionalResolver(const std::type_info& typeId);
jmethodID findInternalPrivateConstructor(JNIEnv *env, jclass clazz);
QList<const std::type_info*> getPolymorphicBases(const std::type_info& typeId);

void registeredInterfaceOffsets(const std::type_info& qt_type, InterfaceOffsetInfo* info);
const InterfaceOffsetInfo* getInterfaceOffsets(JNIEnv *env, jclass clazz, const std::type_info& typeId, const SuperTypeInfos* superTypeInfos);
const InterfaceOffsetInfo* getInterfaceOffsets(JNIEnv *env, jclass clazz);

RegistryAPI::qHashFn registeredHashFunction(const std::type_info& typeId);
jfieldID resolveField(JNIEnv *env, const char *fieldName, const char *signature, jclass clazz, bool isStatic = false, jthrowable* exceptionOccurred = nullptr);
void registerJavaClassForCustomMetaType(JNIEnv *env, const QMetaType& metaType, jclass javaClass, bool isJObjectWrapped = false);
bool isJObjectWrappedMetaType(const QMetaType& metaType);
QMetaType getNativeWrapperType(const QMetaType& metaType);
bool isNativeWrapperMetaType(const QMetaType& metaType);

QMetaType registerMetaType(JNIEnv *env, jclass clazz, jboolean isPointer = false, jboolean isReference = false, const QMetaType& superMetaType = {});
const QVector<const RegistryAPI::ConstructorInfo>* registeredConstructorInfos(const std::type_info& typeId);
uint returnScopes(const std::type_info& typeId);
jclass getArrayClass(JNIEnv *env, jclass cls, int arrayDepth);

std::vector<RegistryAPI::ParameterInfo> getParameterInfo(RegistryAPI::ParameterInfoProviderFn ptip, const QMetaMethod& method);

void registerConverterVariant(JNIEnv *env, const QMetaType& metaType, QByteArrayView qtName, QByteArrayView fullJavaName, jclass clazz, const QMetaType& nativeWrapperType = {});

void registerLambdaClass(JNIEnv *env, jclass lambdaClass, const char *className);
jclass resolveClass(JNIEnv *env, QByteArrayView className, jobject classLoader = nullptr);
jclass resolveClass(JNIEnv *env, const QByteArray& className, jobject classLoader = nullptr);
jclass resolveClass(JNIEnv *env, const char *className, jobject classLoader = nullptr);

const char * getJavaInterfaceName(const std::type_info& typeId);
QMap<QString,QPair<size_t,size_t>> getRegisteredTypeSizesAndAlignments();
void registerTypeInfo(const std::type_info& typeId, const char *qt_name, const char *java_name, EntryTypes entryTypes, bool registerJavaToQtType = true);
void registerTypeAlias(const std::type_info& typeId, const char *qt_name, const char *java_name);
void registerContainerTypeInfo(const std::type_info& typeId, const char *qt_name, const char *java_name, const char *java_interface);
void registerMetaType(const std::type_info& typeId,
                        const std::type_info& nonPointerTypeId,
                        const QMetaType& metaType,
                        AbstractContainerAccess* access = nullptr,
                        const QSharedPointer<AbstractContainerAccess>& sharedAccess = {});

struct PolymorphicIdHandler : QSharedData{
    PolymorphicIdHandler(const std::type_info& targetTypeId, PolymorphyHandler polymorphyHandler)
        : QSharedData(),
          m_targetTypeId(targetTypeId),
          m_polymorphyHandler(polymorphyHandler)
    {
    }
    const std::type_info& m_targetTypeId;
    PolymorphyHandler m_polymorphyHandler;
};
QList<QExplicitlySharedDataPointer<const PolymorphicIdHandler>> getPolymorphicIdHandlers(const std::type_info& polymorphicBaseTypeId);
const char * registeredInterfaceID(const std::type_info& typeId);
const char * registeredInterfaceIDForClassName(QByteArrayView className);
bool isQObject(const std::type_info& typeId);
QList<jclass> getFlatClassHirarchy(JNIEnv *env, jclass clazz);

struct RegisteredTypeInfo{
    EntryTypes entryType = EntryTypes::Unspecific;
    QMetaType metaType;
    const char * qtName = nullptr;
    const char * javaName = nullptr;
    const char * javaInterfaceName = nullptr;
    const std::type_info* flagForEnum = nullptr;
    QPair<size_t,size_t> valueSizeAndAlignment;
    QPair<size_t,size_t> shellSizeAndAlignment;
    const std::type_info* enumForFlag = nullptr;
    QVector<RegistryAPI::FunctionInfo> virtualFunctions;
    RegistryAPI::DestructorFn destructor = nullptr;
    FunctionalResolver functionalResolver = nullptr;
    PtrDeleterFunction deleter = nullptr;
    PtrOwnerFunction ownerFunction = nullptr;
    TypeInfoSupplier typeInfoSupplier = nullptr;
    QList<QExplicitlySharedDataPointer<const PolymorphicIdHandler>> polymorphicIdHandlers;
    NewContainerAccessFunction containerAccessFactory = nullptr;
    const QMetaObject*  customMetaObject = nullptr;
    const QMetaObject*  originalMetaObject = nullptr;
    InterfaceOffsetInfo interfaceOffsetInfo;
};

RegisteredTypeInfo registeredTypeInfo(const std::type_info& typeId, const char* qtName);

QMetaType createMetaType(QByteArrayView typeName,
                                        bool copyName,
                                        QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
                                        QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
                                        QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
                                        QtPrivate::QMetaTypeInterface::DtorFn dtor,
                                        QtPrivate::QMetaTypeInterface::EqualsFn equals,
                                        QtPrivate::QMetaTypeInterface::LessThanFn lessThan,
                                        QtPrivate::QMetaTypeInterface::DebugStreamFn debugStream,
                                        QtPrivate::QMetaTypeInterface::DataStreamOutFn dataStreamOutFn,
                                        QtPrivate::QMetaTypeInterface::DataStreamInFn dataStreamInFn,
                                        QtPrivate::QMetaTypeInterface::LegacyRegisterOp legacyRegisterOp,
                                        uint size,
                                        ushort align,
                                        int builtInTypeId,
                                        QMetaType::TypeFlags flags,
                                        const QMetaObject *metaObject,
                                        QtPrivate::QMetaTypeInterface::MetaObjectFn metaObjectFn);

QSharedPointer<AbstractContainerAccess> findContainerAccess(const QMetaType& metaType);

const char* getPersistentByteArray(QByteArray&& typeName);
const char* getPersistentByteArray(QByteArrayView typeName);
const QMetaObject* metaobjectByMetaTypeInterface(const QtPrivate::QMetaTypeInterface* iface);

struct JQObjectWrapperPrivate;

class JQObjectWrapper{
private:
    QObject* m_qobject;
    friend JQObjectWrapperPrivate;
    JQObjectWrapperPrivate* p;
public:
    JQObjectWrapper();
    JQObjectWrapper(JNIEnv* env, QSharedPointer<QtJambiLink>&& link);
    ~JQObjectWrapper();
    JQObjectWrapper(const JQObjectWrapper& other);
    JQObjectWrapper(JQObjectWrapper&& other);
    JQObjectWrapper& operator=(const JQObjectWrapper &wrapper);
    JQObjectWrapper& operator=(JQObjectWrapper &&wrapper);
    QSharedPointer<QtJambiLink> link() const;
    jobject javaObject(JNIEnv* env) const;
    inline QObject* qobject() const { return m_qobject; }
};

namespace QtJambiPrivate{

void registerUnspecificTypeInfo(const std::type_info& typeId, const char *qt_name, const char *java_name);
void registerPrimitiveTypeInfo(const std::type_info& typeId, const char *qt_name, const char *java_name);
void registerEnumTypeInfo(const std::type_info& enumTypeId, const char *qt_name, const char *java_name);
void registerEnumTypeInfo(const std::type_info& enumTypeId, const char *qt_name, const char *java_name, const std::type_info& flagsTypeId, const char *flags_qt_name, const char *flags_qt_name_alias, const char *flags_java_name);
void registerValueTypeInfo(const std::type_info& typeId, const char *qt_name, const char *java_name);
void registerTypeInfoSupplier(const std::type_info& typeId, TypeInfoSupplier resolver);
void registerSizeOfType(const std::type_info& typeId, size_t size, size_t alignment);
void registerOwnerFunction(const std::type_info& typeId, PtrOwnerFunction ownerFunction);

void registerMetaType(const std::type_info& typeId, const QMetaType& qtMetaType);

typedef void (*AfterRegistrationFunction)(const QtPrivate::QMetaTypeInterface *);

QMetaType registerMetaType( const std::type_info& typeId,
                                         const std::type_info& nonPointerTypeId,
                                         const char *typeName,
                                         QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
                                         QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
                                         QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
                                         QtPrivate::QMetaTypeInterface::DtorFn dtor,
                                         QtPrivate::QMetaTypeInterface::EqualsFn equals,
                                         QtPrivate::QMetaTypeInterface::LessThanFn lessThan,
                                         QtPrivate::QMetaTypeInterface::DebugStreamFn debugStream,
                                         QtPrivate::QMetaTypeInterface::DataStreamOutFn dataStreamOutFn,
                                         QtPrivate::QMetaTypeInterface::DataStreamInFn dataStreamInFn,
                                         QtPrivate::QMetaTypeInterface::LegacyRegisterOp legacyRegisterOp,
                                         uint size,
                                         ushort align,
                                         int builtInTypeId,
                                         QMetaType::TypeFlags flags,
                                         const QMetaObject *metaObject,
                                         AfterRegistrationFunction afterRegistrationFunction);

template<typename T, size_t N>
QMetaType registerMetaType(const char (&typeName)[N],
                                   QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
                                   QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
                                   QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
                                   QtPrivate::QMetaTypeInterface::DtorFn dtor,
                                   QtPrivate::QMetaTypeInterface::EqualsFn equals,
                                   QtPrivate::QMetaTypeInterface::LessThanFn lessThan,
                                   QtPrivate::QMetaTypeInterface::DebugStreamFn debugStream,
                                   QtPrivate::QMetaTypeInterface::DataStreamOutFn dataStreamOutFn,
                                   QtPrivate::QMetaTypeInterface::DataStreamInFn dataStreamInFn
                    )
{
    RegistryAPI::registerOperators<T>();
    return registerMetaType(typeid(T),
                              typeid(std::remove_pointer_t<T>),
                              typeName,
                              defaultCtr,
                              copyCtr,
                              moveCtr,
                              dtor,
                              equals,
                              lessThan,
                              debugStream,
                              dataStreamOutFn,
                              dataStreamInFn,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::legacyRegisterOp,
                              sizeof(T),
                              alignof(T),
                              QtPrivate::BuiltinMetaType<T>::value,
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
                              QMetaType::TypeFlags(QtPrivate::QMetaTypeTypeFlags<T>::Flags),
#else
                              QMetaType::TypeFlags(QtPrivate::QMetaTypeForType<T>::flags()),
#endif
                              QtPrivate::MetaObjectForType<T>::value(),
                              [](const QtPrivate::QMetaTypeInterface *){
                                    QtPrivate::SequentialContainerTransformationHelper<T>::registerConverter();
                                    QtPrivate::AssociativeContainerTransformationHelper<T>::registerConverter();
                                    QtPrivate::SequentialContainerTransformationHelper<T>::registerMutableView();
                                    QtPrivate::AssociativeContainerTransformationHelper<T>::registerMutableView();
                                    QtPrivate::MetaTypePairHelper<T>::registerConverter();
                                    QtPrivate::MetaTypeSmartPointerHelper<T>::registerConverter();
                                }
                            );
}

template<typename T, bool = QMetaTypeId<T>::Defined>
struct MetaTypeUtil{
    template<size_t N>
    static QMetaType registerMetaType(const char (&typeName)[N]){
        return QtJambiPrivate::registerMetaType<T,N>(typeName,
                                  QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
                                  QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
                                  QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr,
                                  QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor,
                                  QtPrivate::QEqualityOperatorForType<T>::equals,
                                  QtPrivate::QLessThanOperatorForType<T>::lessThan,
                                  QtPrivate::QDebugStreamOperatorForType<T>::debugStream,
                                  QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
                                  QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn);
    }
};

template<typename T>
struct MetaTypeUtil<T,true>{
    template<size_t N>
    static QMetaType registerMetaType(const char (&)[N]){
        RegistryAPI::registerOperators<T>();
        QMetaType mt(QMetaTypeId<T>::qt_metatype_id());
        QtJambiPrivate::registerMetaType(typeid(T), mt);
        return mt;
    }
};

template<typename T,size_t N>
QMetaType registerMetaType(const char (&typeName)[N])
{
    return MetaTypeUtil<T>::registerMetaType(typeName);
}


/*
 * Registrations without registryLock(): the caller has to hold registryLock() for writing
 * or to have exclusive access to the storage (JNI_OnLoad of QtJambi registers the basic types
 * before any other thread can access the registry).
 */
void registerTypeAliasUnlocked(QtJambiStorage* storage, const std::type_info& typeId, const char *qt_name, const char *java_name);
void registerTypeInfoUnlocked(QtJambiStorage* storage, const std::type_info& typeId, const char *qt_name, const char *java_name, EntryTypes entryTypes, bool registerJavaToQtType = true);
void registerContainerTypeInfoUnlocked(QtJambiStorage* storage, const std::type_info& typeId, const char *qt_name, const char *java_name, const char *java_interface);
void registerEnumTypeInfoUnlocked(QtJambiStorage* storage, const std::type_info& typeId, const char *qt_name, const char *java_name, const std::type_info& flagsTypeId, const char *flags_qt_name, const char *flags_qt_name_alias, const char *flags_java_name);
void registerSizeOfTypeUnlocked(QtJambiStorage* storage, const std::type_info& typeId, size_t size, size_t alignment);
void registerTypeInfoSupplierUnlocked(QtJambiStorage* storage, const std::type_info& typeId, TypeInfoSupplier resolver);
void registerOwnerFunctionUnlocked(QtJambiStorage* storage, const std::type_info& typeId, PtrOwnerFunction ownerFunction);
void registerDeleterUnlocked(QtJambiStorage* storage, const std::type_info& typeId, PtrDeleterFunction deleter);
void registerHashFunctionUnlocked(QtJambiStorage* storage, const std::type_info& typeId, RegistryAPI::qHashFn hashFunction);
void registerMetaTypeUnlocked(QtJambiStorage* storage, const std::type_info& typeId, const std::type_info& nonPointerTypeId, const QMetaType& metaType);
QMetaType registerMetaTypeUnlocked(QtJambiStorage* storage,
                                   const std::type_info& typeId,
                                   const std::type_info& nonPointerTypeId,
                                   const char *typeName,
                                   QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
                                   QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
                                   QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
                                   QtPrivate::QMetaTypeInterface::DtorFn dtor,
                                   QtPrivate::QMetaTypeInterface::EqualsFn equals,
                                   QtPrivate::QMetaTypeInterface::LessThanFn lessThan,
                                   QtPrivate::QMetaTypeInterface::DebugStreamFn debugStream,
                                   QtPrivate::QMetaTypeInterface::DataStreamOutFn dataStreamOutFn,
                                   QtPrivate::QMetaTypeInterface::DataStreamInFn dataStreamInFn,
                                   QtPrivate::QMetaTypeInterface::LegacyRegisterOp legacyRegisterOp,
                                   uint size,
                                   ushort align,
                                   int builtInTypeId,
                                   QMetaType::TypeFlags flags,
                                   const QMetaObject *metaObject,
                                   AfterRegistrationFunction afterRegistrationFunction);

// hash function of T, without registryLock()
template<typename T>
void registerOperatorsUnlocked(QtJambiStorage* storage){
    if(RegistryAPI::qHashFn hashFunction = RegistryAPI::Private::hashFunctionOf<T>())
        registerHashFunctionUnlocked(storage, typeid(T), hashFunction);
}

// like registerMetaType<T>(typeName), without registryLock()
template<typename T, size_t N>
QMetaType registerMetaTypeUnlocked(QtJambiStorage* storage, const char (&typeName)[N]){
    registerOperatorsUnlocked<T>(storage);
    if constexpr(QMetaTypeId<T>::Defined){
        QMetaType metaType(QMetaTypeId<T>::qt_metatype_id());
        registerMetaTypeUnlocked(storage, typeid(T), typeid(T), metaType);
        return metaType;
    }else{
        return registerMetaTypeUnlocked(storage,
                              typeid(T),
                              typeid(std::remove_pointer_t<T>),
                              typeName,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor,
                              QtPrivate::QEqualityOperatorForType<T>::equals,
                              QtPrivate::QLessThanOperatorForType<T>::lessThan,
                              QtPrivate::QDebugStreamOperatorForType<T>::debugStream,
                              QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
                              QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn,
                              QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::legacyRegisterOp,
                              sizeof(T),
                              alignof(T),
                              QtPrivate::BuiltinMetaType<T>::value,
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
                              QMetaType::TypeFlags(QtPrivate::QMetaTypeTypeFlags<T>::Flags),
#else
                              QMetaType::TypeFlags(QtPrivate::QMetaTypeForType<T>::flags()),
#endif
                              QtPrivate::MetaObjectForType<T>::value(),
                              [](const QtPrivate::QMetaTypeInterface *){
                                    QtPrivate::SequentialContainerTransformationHelper<T>::registerConverter();
                                    QtPrivate::AssociativeContainerTransformationHelper<T>::registerConverter();
                                    QtPrivate::SequentialContainerTransformationHelper<T>::registerMutableView();
                                    QtPrivate::AssociativeContainerTransformationHelper<T>::registerMutableView();
                                    QtPrivate::MetaTypePairHelper<T>::registerConverter();
                                    QtPrivate::MetaTypeSmartPointerHelper<T>::registerConverter();
                                }
                            );
    }
}

} // namespace QtJambiPrivate

#endif // REGISTRYUTIL_P_H
