#include <QtJambi/QtJambiAPI>
#include <QtJambi/RegistryAPI>

extern "C" JNIEXPORT int JNICALL Java_io_qt_activex_QtJambi_1LibraryUtilities_qtCompileVersion(JNIEnv *, jclass){
    return QT_VERSION;
}

#if defined(Q_OS_WIN)
#include <QtCore/qt_windows.h>

// HRESULT is a typedef of long: primitive type mapped to Java int, its meta type is the one of long, also known as HRESULT
// (static type entry injected into metainfo.cpp, see InjectStaticTypeEntry in the type system)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_HRESULT{
    &typeid(HRESULT), "HRESULT", "int", RegistryAPI::StaticTypeKind::PrimitiveType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(HRESULT), alignof(HRESULT),
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::metaTypeOf<HRESULT>,
    RegistryAPI::Private::hashFunctionOf<HRESULT>()
};
#endif // defined(Q_OS_WIN)
