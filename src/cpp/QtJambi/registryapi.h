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

#if !defined(QTJAMBI_REGISTRYAPI_H) && !defined(QTJAMBI_GENERATOR_RUNNING)
#define QTJAMBI_REGISTRYAPI_H

#include <QtCore/QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
#include <QtCore/qnativeinterface.h>
#endif
#include "global.h"
#include "typetests.h"
#include "qtjambiapi_construct.h"

class QtJambiScope;
class AbstractContainerAccess;
enum class jValueType;
class QtJambiScope;

namespace RegistryAPI{

struct SignalMetaInfo
{
    typedef int(*SignalMethodIndexProviderFn)();
    const char * signal_name = nullptr;
    const char * signal_signature = nullptr;
    int signal_argumentcount = 0;
    SignalMethodIndexProviderFn signal_method_index_provider = nullptr;
};

struct FunctionInfo{
    enum Flags : quint8{
        None = 0,
        Abstract = 0x01,
        Private = 0x02,
    };
    const char * name = nullptr;
    const char * signature = nullptr;
    Flags flags = None;
};

struct ConstructorInfo{
    QtJambiAPI::ConstructorFn constructorFunction = nullptr;
    const char *signature = nullptr;
};

struct ParameterInfo{
    typedef bool(*QtToJavaConverterFn)(JNIEnv* env, QtJambiScope* scope, const void* in, jvalue& out, bool forceBoxedType);
    typedef bool(*JavaToQtConverterFn)(JNIEnv* env, QtJambiScope* scope, jvalue val, void* &out, jValueType valueType);
    int metaTypeId = 0;
    const char* javaClass = nullptr;
    QtToJavaConverterFn qtToJavaConverterFunction = nullptr;
    JavaToQtConverterFn javaToQtConverterFunction = nullptr;
};

typedef void (*DestructorFn)(void *);

typedef const char *(*QMetaMethodRenamerFn)(int);

typedef size_t (*qHashFn)(const void *, size_t);

QTJAMBI_EXPORT void registerHashFunction(const std::type_info& typeId, qHashFn hashFunction);
} // namespace RegistryAPI

namespace QtJambiPrivate {

template <class T>
constexpr const char * interfaceIID(){
#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
    if constexpr(!QtJambiPrivate::supports_qobject_interface_iid_v<T*>)
        return nullptr;
    else
#endif
        return qobject_interface_iid<T*>();
}

template<typename T, bool = QtJambiPrivate::supports_qHash_v<const T&>>
struct RegistryHelper{
    static void registerHashFunction(){ RegistryAPI::registerHashFunction(typeid(T), [](const void* ptr, size_t seed)->size_t{ return !ptr ? 0 : qHash(*reinterpret_cast<const T*>(ptr), seed); }); }
};

template<typename T>
struct RegistryHelper<T,false>{
    static void registerHashFunction(){}
};

template<typename T>
struct QMetaTypeInterfaceFunctions
{
#if defined(Q_CC_GNU) && !defined(Q_CC_CLANG)
    // Qt's constructors and destructor are converted lambdas without linkage. GCC (Linux and MinGW) rejects
    // them as template arguments (customMetaTypeOf), so they are forwarded by named functions with linkage.
    static void callDefaultCtr(const QtPrivate::QMetaTypeInterface* iface, void* addr){ QtPrivate::QMetaTypeForType<T>::getDefaultCtr()(iface, addr); }
    static void callCopyCtr(const QtPrivate::QMetaTypeInterface* iface, void* addr, const void* other){ QtPrivate::QMetaTypeForType<T>::getCopyCtr()(iface, addr, other); }
    static void callMoveCtr(const QtPrivate::QMetaTypeInterface* iface, void* addr, void* other){ QtPrivate::QMetaTypeForType<T>::getMoveCtr()(iface, addr, other); }
    static void callDtor(const QtPrivate::QMetaTypeInterface* iface, void* addr){ QtPrivate::QMetaTypeForType<T>::getDtor()(iface, addr); }
    static inline constexpr const QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr = QtPrivate::QMetaTypeForType<T>::getDefaultCtr() ? &callDefaultCtr : nullptr;
    static inline constexpr const QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr = QtPrivate::QMetaTypeForType<T>::getCopyCtr() ? &callCopyCtr : nullptr;
    static inline constexpr const QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr = QtPrivate::QMetaTypeForType<T>::getMoveCtr() ? &callMoveCtr : nullptr;
    static inline constexpr const QtPrivate::QMetaTypeInterface::DtorFn dtor = QtPrivate::QMetaTypeForType<T>::getDtor() ? &callDtor : nullptr;
#else
    static inline constexpr const QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr= QtPrivate::QMetaTypeForType<T>::getDefaultCtr();
    static inline constexpr const QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr= QtPrivate::QMetaTypeForType<T>::getCopyCtr();
    static inline constexpr const QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr= QtPrivate::QMetaTypeForType<T>::getMoveCtr();
    static inline constexpr const QtPrivate::QMetaTypeInterface::DtorFn dtor = QtPrivate::QMetaTypeForType<T>::getDtor();
#endif
    static inline constexpr const QtPrivate::QMetaTypeInterface::LegacyRegisterOp  legacyRegisterOp = QtPrivate::QMetaTypeForType<T>::getLegacyRegister();
};
} // end of namespace QtJambiPrivate

typedef void (*AfterRegistrationFunction)(const QtPrivate::QMetaTypeInterface *);
typedef AbstractContainerAccess*(*NewContainerAccessFunction)();
typedef bool (*PolymorphyHandler)(void *object, qintptr& offset);
typedef jobject(* FunctionalResolver)(JNIEnv*,const void*,bool*);
typedef const std::type_info* (*TypeInfoSupplier)(const void *object);

namespace RegistryAPI{

template<typename T>
void registerOperators(){
    QtJambiPrivate::RegistryHelper<T>::registerHashFunction();
}

struct ParameterInfosPrivate;

class ParameterInfos{
public:
    QTJAMBI_EXPORT ParameterInfos(std::initializer_list<ParameterInfo>) noexcept;
    ~ParameterInfos() noexcept;
    ParameterInfos() noexcept = default;
private:
    Q_DISABLE_COPY_MOVE(ParameterInfos)
    friend ParameterInfosPrivate;
    ParameterInfosPrivate* d = nullptr;
};

typedef ParameterInfos (*ParameterInfoProviderFn)(const QMetaMethod &method);

QTJAMBI_EXPORT QMetaType registerMetaType( const std::type_info& typeId,
                                         const std::type_info& nonPointerTypeId,
                                         QByteArrayView typeName,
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
                                         AfterRegistrationFunction afterRegistrationFunction,
                                         AbstractContainerAccess* access = nullptr);

namespace Private{

template<typename T, bool = std::is_polymorphic<T>::value>
struct PolymorphicTypeInfoSupplier{
    static const std::type_info* value(const void *ptr) {
        const T* object = reinterpret_cast<const T*>(ptr);
        try{
            const std::type_info* typeId = &typeid(*object);
            if(!typeId)
                typeId = &typeid(T);
            return typeId;
        }catch(const std::bad_typeid&){
            return nullptr;
        }catch(...){
            return nullptr;
        }
    };
};

template<typename T>
struct PolymorphicTypeInfoSupplier<T,false>{
    static constexpr TypeInfoSupplier value = nullptr;
};

}

template<typename T>
QMetaType registerMetaType(QByteArrayView typeName,
                     QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
                     QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
                     QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
                     QtPrivate::QMetaTypeInterface::DtorFn dtor,
                     QtPrivate::QMetaTypeInterface::EqualsFn equals,
                     QtPrivate::QMetaTypeInterface::LessThanFn lessThan,
                     QtPrivate::QMetaTypeInterface::DebugStreamFn debugStream,
                     QtPrivate::QMetaTypeInterface::DataStreamOutFn dataStreamOutFn,
                     QtPrivate::QMetaTypeInterface::DataStreamInFn dataStreamInFn,
                     AbstractContainerAccess* access)
{
    registerOperators<T>();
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
                            },
                            access
                        );
}

template<typename T>
QMetaType registerMetaType(QByteArrayView typeName, AbstractContainerAccess* access)
{
    return registerMetaType<T>(typeName,
                               QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
                               QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
                               QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr,
                               QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor,
                               QtPrivate::QEqualityOperatorForType<T>::equals,
                               QtPrivate::QLessThanOperatorForType<T>::lessThan,
                               QtPrivate::QDebugStreamOperatorForType<T>::debugStream,
                               QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
                               QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn,
                               access);
}

QTJAMBI_EXPORT void registerIID(const std::type_info& typeId, const char *interface_iid);
QTJAMBI_EXPORT const char * registerInterfaceID(JNIEnv* env, jclass cls);

template<size_t N>
void registerInterfaceID(const std::type_info& typeId, const char (&interface_iid)[N]){
    registerIID(typeId, interface_iid);
}

template<typename T, size_t N>
const std::type_info& registerInterfaceID(const char (&interface_iid)[N]){
    const std::type_info& id = typeid(T);
    registerIID(id, interface_iid);
    return id;
}

// namespaces are registered by StaticTypeEntry with StaticTypeKind::NamespaceType

struct TypeRegistryPrivate;

/**
 * Collects the detailed meta information of one type (functions, constructors, signals, shell size, deleter...).
 * An instance is handed to the detail loader of a StaticTypeEntry and is bound to the entry's type.
 * All data is stored in the instance and handed over to the registry under one single lock after the loader returned.
 */
class QTJAMBI_EXPORT TypeRegistry{
public:
    void setFunctionInfos(std::initializer_list<FunctionInfo> virtualFunctions);
    void setConstructorInfos(DestructorFn destructor, std::initializer_list<ConstructorInfo> constructors);
    void setReturnScopes(uint returnScopes);
    void setDeleter(PtrDeleterFunction deleter);
    void setOwnerFunction(PtrOwnerFunction ownerFunction);
    void setSizeOfShell(size_t size, size_t alignment);
    void setCustomMetaObject(const QMetaObject& superTypeMetaObject);
    // the following setters refer to the QMetaObject provided by the StaticTypeEntry's metaObject getter
    void setSignalMetaInfos(std::initializer_list<SignalMetaInfo> signalMetaInfos);
    void setParameterInfoProvider(ParameterInfoProviderFn parameterTypeInfoProvider);
    void setMethodRenamer(QMetaMethodRenamerFn methodRenamer);
    // further meta types (e.g. containers used in signal and slot signatures), may be called several times
    template<typename T>
    void addMetaType(const char* qtName);
    void addMetaType(const std::type_info& typeId, const QMetaType& metaType, qHashFn hashFunction);
private:
    explicit TypeRegistry(TypeRegistryPrivate& _d) noexcept : d(_d) {}
    Q_DISABLE_COPY_MOVE(TypeRegistry)
    TypeRegistryPrivate& d;
    friend TypeRegistryPrivate;
};

typedef void (*TypeInitializer)();
typedef void (*TypeDetailLoader)(TypeRegistry& registry);
// same signature as QtPrivate::QMetaTypeInterface::MetaObjectFn: a getter can be used as metaObjectFn of a QMetaTypeInterface.
// Callers outside of QMetaType pass nullptr.
typedef QtPrivate::QMetaTypeInterface::MetaObjectFn MetaObjectGetter;

namespace Private{
// a template function (unlike a lambda) keeps a StaticTypeEntry constant-initialized with MSVC
template<typename T>
const QMetaObject* staticMetaObjectOf(const QtPrivate::QMetaTypeInterface*){ return &T::staticMetaObject; }
}

struct StaticTypeEntry;
typedef QMetaType (*MetaTypeGetter)(const StaticTypeEntry& entry);

enum class StaticTypeKind : quint8{
    None = 0,       // no type registration, only initializer (namespaces, fake classes)
    ObjectType,
    QObjectType,
    ValueType,
    InterfaceType,
    InterfaceValueType,
    IteratorType,
    EnumType,
    FlagsType,
    NamespaceType,  // no typeId, only qtName, javaName and optional metaObject
    FunctionPointerType,
    StdFunctionType,
    Supplement,     // supplementary information (container access factory, meta type, hash function) for typeId, without own type info
    UnspecificType, // type info without a specific kind
    PrimitiveType   // primitive type known by another Qt name, e.g. a typedef
};

/**
 * Returns the QMetaType registered for typeName or creates and registers a new one in Qt.
 * Unlike registerMetaType, this function does not access the QtJambi registry and takes no lock.
 */
QTJAMBI_EXPORT QMetaType createMetaType(const char *typeName,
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
                                        QtPrivate::QMetaTypeInterface::MetaObjectFn metaObjectFn,
                                        AfterRegistrationFunction afterRegistrationFunction);

// named null values for the members of StaticTypeEntry, used by the generated entries
inline constexpr std::nullptr_t no_typeId = nullptr;
inline constexpr std::nullptr_t no_qtName = nullptr;
inline constexpr std::nullptr_t no_javaName = nullptr;
inline constexpr std::nullptr_t no_metaObject = nullptr;
inline constexpr std::nullptr_t no_typeInfoSupplier = nullptr;
inline constexpr std::nullptr_t no_interfaceIID = nullptr;
inline constexpr std::nullptr_t no_relatedTypeId = nullptr;
inline constexpr std::nullptr_t no_initializer = nullptr;
inline constexpr std::nullptr_t no_detailLoader = nullptr;
inline constexpr std::nullptr_t no_qtNameAlias = nullptr;
inline constexpr std::nullptr_t no_metaType = nullptr;
inline constexpr std::nullptr_t no_hashFunction = nullptr;
inline constexpr std::nullptr_t no_nestedEntries = nullptr;
inline constexpr std::nullptr_t no_polymorphyHandlers = nullptr;
inline constexpr std::nullptr_t no_interfaceOffsets = nullptr;
inline constexpr std::nullptr_t no_containerAccessFactory = nullptr;
inline constexpr std::nullptr_t no_nativeInterfaceName = nullptr;
inline constexpr std::nullptr_t no_functionalResolver = nullptr;

// a polymorphy handler decides whether an object of the base type is an object of the target type (and its offset).
// One of both types is the StaticTypeEntry's typeId, the other one is otherTypeId.
struct StaticPolymorphyHandler{
    enum Kind : quint8{
        BaseConverter,   // otherTypeId is the base type, the entry's type is the target type
        TargetConverter  // the entry's type is the base type, otherTypeId is the target type
    };
    const std::type_info* otherTypeId;
    PolymorphyHandler     handler;
    Kind                  kind;
};

// the offset is computed at runtime (reinterpret_cast is no constant expression), 0 if none
typedef int (*InterfaceOffsetGetter)();
struct StaticInterfaceOffset{
    const std::type_info* interfaceTypeId;
    InterfaceOffsetGetter offset;
};

/**
 * Constant meta information of a type.
 * A StaticTypeEntry is initialized at compile time. registerModuleTypes makes the type known immediately.
 * The details are loaded by loadDetails when they are needed for the first time.
 */
struct StaticTypeEntry{
    enum Flag : quint32{
        NoFlags = 0x00,
        IsValueOwner = 0x01,
        IsNativeInterface = 0x02 // with typeId: see nativeInterfaceName; without (condition not met): registered for javaName without interface info
    };
    const std::type_info*  typeId;           // nullptr if kind is None or NamespaceType
    const char*            qtName;
    const char*            javaName;
    StaticTypeKind         kind;
    quint32                flags;
    size_t                 size;             // sizeof(T), 0 if not to be registered
    size_t                 alignment;        // alignof(T)
    MetaObjectGetter       metaObject;       // nullptr if the type has no registered QMetaObject
    TypeInfoSupplier       typeInfoSupplier;
    const char*            interfaceIID;     // only for interface types
    const std::type_info*  relatedTypeId;    // iterator: container type, enum: flags type, flags: enum type
    TypeInitializer        initialize;       // registrations to be done immediately, nullptr if none
    TypeDetailLoader       loadDetails;      // registrations to be done on demand, nullptr if none
    // the following members are optional (aggregate initialization keeps the defaults):
    const char*            qtNameAlias = no_qtNameAlias;     // flags: alternative Qt name, e.g. QFlags<Enum>
    MetaTypeGetter         metaType = no_metaType;           // enum, flags: provides the QMetaType
    qHashFn                hashFunction = no_hashFunction;   // enum, flags
    const StaticTypeEntry* const* nestedEntries = no_nestedEntries; // entries registered together with this one, e.g. its enums
    size_t                 nestedCount = 0;                  // nestedEntries may contain nullptr
    const StaticPolymorphyHandler* polymorphyHandlers = no_polymorphyHandlers;
    size_t                 polymorphyHandlerCount = 0;
    const StaticInterfaceOffset* interfaceOffsets = no_interfaceOffsets; // offsets of the interfaces in typeId
    size_t                 interfaceOffsetCount = 0;
    NewContainerAccessFunction containerAccessFactory = no_containerAccessFactory; // classes inheriting a container
    const char*            nativeInterfaceName = no_nativeInterfaceName; // native interfaces: QNativeInterface::Private::TypeInfo<T>::name(), registered for javaName
    int                    nativeInterfaceRevision = 0;
    // functionals: the resolver (needed without loading the details)
    FunctionalResolver     functionalResolver = no_functionalResolver;
};

namespace Private{
template<typename T>
QMetaType metaTypeOf(const StaticTypeEntry&){ return QMetaType::fromType<T>(); }

template<typename T>
size_t hashOf(const void* ptr, size_t seed){ return !ptr ? 0 : qHash(*reinterpret_cast<const T*>(ptr), seed); }

template<typename T>
constexpr qHashFn hashFunctionOf(){
    if constexpr(QtJambiPrivate::supports_qHash_v<const T&>)
        return &hashOf<T>;
    else
        return nullptr;
}

// The following MetaTypeGetters only create the QMetaType (Qt registers it by its id).
// They never access the QtJambi registry: registerModuleTypes enters the meta type under its single lock.

// QMetaType of an enum or flags type without meta object: only the interface (one per type, named after the entry's qtName).
// registerModuleTypes registers it in Qt (or uses an already registered meta type of that name) and registers the alias.
template<typename T>
QMetaType metaTypeWithoutMetaObjectOf(const StaticTypeEntry& entry){
    static QtPrivate::QMetaTypeInterface metaTypeInterface{
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
        /*.revision=*/ 0,
#else
        /*.revision=*/ QtPrivate::QMetaTypeInterface::CurrentRevision,
#endif
        /*.alignment=*/ alignof(T),
        /*.size=*/ sizeof(T),
        /*.flags=*/ uint(QMetaType::RelocatableType | QMetaType::IsEnumeration),
        /*.typeId=*/ QtPrivate::BuiltinMetaType<T>::value,
        /*.metaObject=*/ nullptr,
        /*.name=*/ entry.qtName,
        /*.defaultCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
        /*.copyCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
        /*.moveCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr,
        /*.dtor=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor,
        /*.equals=*/ QtPrivate::QEqualityOperatorForType<T>::equals,
        /*.lessThan=*/ QtPrivate::QLessThanOperatorForType<T>::lessThan,
        /*.debugStream=*/ nullptr,
        /*.dataStreamOutFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
        /*.dataStreamInFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn,
        /*.legacyRegisterOp=*/ nullptr
    };
    QMetaType metaType(&metaTypeInterface);
    metaType.id(); // registers the meta type in Qt
    QtPrivate::SequentialContainerTransformationHelper<T>::registerConverter();
    QtPrivate::AssociativeContainerTransformationHelper<T>::registerConverter();
    QtPrivate::SequentialContainerTransformationHelper<T>::registerMutableView();
    QtPrivate::AssociativeContainerTransformationHelper<T>::registerMutableView();
    QtPrivate::MetaTypePairHelper<T>::registerConverter();
    QtPrivate::MetaTypeSmartPointerHelper<T>::registerConverter();
    return metaType;
}

// QMetaType of a class with the given (possibly generated custom) constructors and destructor.
// The hash function is not registered here but by StaticTypeEntry::hashFunction.
template<typename T,
         QtPrivate::QMetaTypeInterface::DefaultCtrFn defaultCtr,
         QtPrivate::QMetaTypeInterface::CopyCtrFn copyCtr,
         QtPrivate::QMetaTypeInterface::MoveCtrFn moveCtr,
         QtPrivate::QMetaTypeInterface::DtorFn dtor = QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor>
QMetaType customMetaTypeOf(const StaticTypeEntry& entry){
    QMetaType metaType = QMetaType::fromName(entry.qtName);
    if(!metaType.isValid()){
        // one interface per type, created at the first call (registerModuleTypes calls each getter once)
        static QtPrivate::QMetaTypeInterface metaTypeInterface{
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
            /*.revision=*/ 0,
#else
            /*.revision=*/ QtPrivate::QMetaTypeInterface::CurrentRevision,
#endif
            /*.alignment=*/ alignof(T),
            /*.size=*/ sizeof(T),
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
            /*.flags=*/ uint(QtPrivate::QMetaTypeTypeFlags<T>::Flags),
#else
            /*.flags=*/ uint(QtPrivate::QMetaTypeForType<T>::flags()),
#endif
            /*.typeId=*/ QtPrivate::BuiltinMetaType<T>::value,
            /*.metaObject=*/ entry.metaObject, // the entry's getter has the signature of MetaObjectFn
            /*.name=*/ entry.qtName,
            /*.defaultCtr=*/ defaultCtr,
            /*.copyCtr=*/ copyCtr,
            /*.moveCtr=*/ moveCtr,
            /*.dtor=*/ dtor,
            /*.equals=*/ QtPrivate::QEqualityOperatorForType<T>::equals,
            /*.lessThan=*/ QtPrivate::QLessThanOperatorForType<T>::lessThan,
            /*.debugStream=*/ QtPrivate::QDebugStreamOperatorForType<T>::debugStream,
            /*.dataStreamOutFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
            /*.dataStreamInFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn,
            /*.legacyRegisterOp=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::legacyRegisterOp
        };
        metaType = QMetaType(&metaTypeInterface);
        metaType.id(); // registers the meta type in Qt
        QtPrivate::SequentialContainerTransformationHelper<T>::registerConverter();
        QtPrivate::AssociativeContainerTransformationHelper<T>::registerConverter();
        QtPrivate::SequentialContainerTransformationHelper<T>::registerMutableView();
        QtPrivate::AssociativeContainerTransformationHelper<T>::registerMutableView();
        QtPrivate::MetaTypePairHelper<T>::registerConverter();
        QtPrivate::MetaTypeSmartPointerHelper<T>::registerConverter();
    }
    return metaType;
}

// like registeredMetaTypeOf, but for a meta type name differing from the entry's qtName (for hand written MetaTypeGetters).
// qtName has to be persistent (string literal), it is used as name of the interface.
template<typename T>
QMetaType namedMetaTypeOf(const char* qtName){
    if constexpr(QMetaTypeId<T>::Defined){
        Q_UNUSED(qtName)
        return QMetaType(QMetaTypeId<T>::qt_metatype_id());
    }else{
        QMetaType metaType = QMetaType::fromName(qtName);
        if(!metaType.isValid()){
            // one interface per type, created at the first call (registerModuleTypes calls each getter once)
            static QtPrivate::QMetaTypeInterface metaTypeInterface{
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
                /*.revision=*/ 0,
#else
                /*.revision=*/ QtPrivate::QMetaTypeInterface::CurrentRevision,
#endif
                /*.alignment=*/ alignof(T),
                /*.size=*/ sizeof(T),
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
                /*.flags=*/ uint(QtPrivate::QMetaTypeTypeFlags<T>::Flags),
#else
                /*.flags=*/ uint(QtPrivate::QMetaTypeForType<T>::flags()),
#endif
                /*.typeId=*/ QtPrivate::BuiltinMetaType<T>::value,
                /*.metaObject=*/ QtPrivate::MetaObjectForType<T>::metaObjectFunction,
                /*.name=*/ qtName,
                /*.defaultCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
                /*.copyCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
                /*.moveCtr=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr,
                /*.dtor=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::dtor,
                /*.equals=*/ QtPrivate::QEqualityOperatorForType<T>::equals,
                /*.lessThan=*/ QtPrivate::QLessThanOperatorForType<T>::lessThan,
                /*.debugStream=*/ QtPrivate::QDebugStreamOperatorForType<T>::debugStream,
                /*.dataStreamOutFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamOut,
                /*.dataStreamInFn=*/ QtPrivate::QDataStreamOperatorForType<T>::dataStreamIn,
                /*.legacyRegisterOp=*/ QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::legacyRegisterOp
            };
            metaType = QMetaType(&metaTypeInterface);
            metaType.id(); // registers the meta type in Qt
            QtPrivate::SequentialContainerTransformationHelper<T>::registerConverter();
            QtPrivate::AssociativeContainerTransformationHelper<T>::registerConverter();
            QtPrivate::SequentialContainerTransformationHelper<T>::registerMutableView();
            QtPrivate::AssociativeContainerTransformationHelper<T>::registerMutableView();
            QtPrivate::MetaTypePairHelper<T>::registerConverter();
            QtPrivate::MetaTypeSmartPointerHelper<T>::registerConverter();
        }
        return metaType;
    }
}

// QMetaType of a class: the one declared by Q_DECLARE_METATYPE or otherwise one with the class' own constructors
template<typename T>
QMetaType registeredMetaTypeOf(const StaticTypeEntry& entry){
    if constexpr(QMetaTypeId<T>::Defined){
        Q_UNUSED(entry)
        return QMetaType(QMetaTypeId<T>::qt_metatype_id());
    }else{
        return customMetaTypeOf<T,
                                QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::defaultCtr,
                                QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::copyCtr,
                                QtJambiPrivate::QMetaTypeInterfaceFunctions<T>::moveCtr>(entry);
    }
}

// NewContainerAccessFunction of a container access class: Access::newInstance returns Access*,
// a cast of &Access::newInstance would not be a constant expression
template<typename Access>
AbstractContainerAccess* newContainerAccess(){
    return Access::newInstance();
}

// kind of a functional type: function pointer or std::function
template<typename T>
constexpr StaticTypeKind functionalKindOf(){
    return std::is_function_v<std::remove_pointer_t<T>> ? StaticTypeKind::FunctionPointerType : StaticTypeKind::StdFunctionType;
}


// polymorphy handler testing an object of Super for being a Class by dynamic_cast
template<typename Super, typename Class>
bool defaultPolymorphyHandler(void *ptr, qintptr& offset){
    Super* object = reinterpret_cast<Super*>(ptr);
    Q_ASSERT(object);
    offset = 0;
    bool _result = false;
    try{
        _result = dynamic_cast<Class*>(object);
    }catch(...){
    }
    return _result;
}

// offset of the interface I in an object of T
template<typename T, typename I>
int interfaceOffsetOf(){
    return int(reinterpret_cast<quintptr>(static_cast<I*>(reinterpret_cast<T*>(0x10000000)))) - 0x10000000;
}
}

// QMetaType of a further type of the type's details: the one declared by Q_DECLARE_METATYPE
// or otherwise one with the type's own constructors (static interface per type, created without accessing the registry).
// qtName has to be persistent (string literal), it is used as name of the interface.
template<typename T>
void TypeRegistry::addMetaType(const char* qtName){
    QMetaType metaType = Private::namedMetaTypeOf<T>(qtName);
    metaType.id(); // registers the meta type in Qt
    addMetaType(typeid(T), metaType, Private::hashFunctionOf<T>());
}

/**
 * Registers all types of a module with one single lock and subsequently calls the entries' initializers.
 */
QTJAMBI_EXPORT void registerModuleTypes(const char* moduleName, const StaticTypeEntry* const* entries, size_t count);

} // end of namespace RegistryAPI

namespace QtJambiPrivate {
template<typename T>
struct container_registry{
    static QMetaType register_container(QByteArrayView typeName, AbstractContainerAccess* access){
        return RegistryAPI::registerMetaType<T>(typeName, access);
    }
};
} // namespace QtJambiPrivate

#endif // QTJAMBI_REGISTRYAPI_H
