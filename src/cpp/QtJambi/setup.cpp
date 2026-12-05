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

#include <QtCore/QtGlobal>
#include <QtCore/QDataStream>
#include <QtCore/QVariant>

QT_WARNING_DISABLE_DEPRECATED

#if !defined(QT_NO_DATASTREAM)
namespace QTypeTraits {
template <>
struct has_ostream_operator<QDataStream,QVariant::Type,void> : std::true_type {};
template <>
struct has_istream_operator<QDataStream,QVariant::Type,void> : std::true_type {};
template <>
struct has_ostream_operator<QDebug,QVariant::Type,void> : std::true_type {};
}
namespace QtPrivate {
template<>
struct QDataStreamOperatorForType <QVariant::Type, true>
{
    static void dataStreamOut(const QMetaTypeInterface *, QDataStream &ds, const void *a)
    { ds << *reinterpret_cast<const QVariant::Type *>(a); }
    static void dataStreamIn(const QMetaTypeInterface *, QDataStream &ds, void *a)
    { ds >> *reinterpret_cast<QVariant::Type *>(a); }
};
template<>
struct QDebugStreamOperatorForType<QVariant::Type, true>
{
    static void debugStream(const QMetaTypeInterface *, QDebug &dbg, const void *a)
    { dbg << *reinterpret_cast<const QVariant::Type *>(a); }
};
}
#endif

#include "pch_p.h"
#ifdef Q_OS_ANDROID
#include <QtCore/private/qjnihelpers_p.h>
#include "androidapi.h"
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define qAsConst std::as_const
#endif

#ifdef Q_OS_IOS
#ifdef QT_NO_DEBUG
#define JNI_OnLoad JNI_OnLoad_QtJambi
#define JNI_OnUnload JNI_OnUnload_QtJambi
#else
#define JNI_OnLoad JNI_OnLoad_QtJambi_debug
#define JNI_OnUnload JNI_OnUnload_QtJambi_debug
#endif
#endif

#ifndef JNI_VERSION_1_8
#define JNI_VERSION_1_8 JNI_VERSION_1_6
#endif

#if defined(_MSC_VER) && defined(_DEBUG)
#include <crtdbg.h>
#include <stdlib.h>
#include <stdio.h>
#include <intrin.h>
#ifndef FAST_FAIL_FATAL_APP_EXIT
#define FAST_FAIL_FATAL_APP_EXIT 7
#endif

namespace{
// Reports CRT asserts/errors (including Qt's qFatal/Q_ASSERT via _CrtDbgReportW) on stderr
// and terminates immediately: no modal dialog, no nested message loop, no static destructors,
// and a WER report (dump) at the point of failure.
int __cdecl crtReportHookW(int reportType, wchar_t* message, int* returnValue){
    if(reportType == _CRT_WARN)
        return 0; // not handled: default reporting (stderr)
    if(message)
        fputws(message, stderr);
    fflush(stderr);
    if(returnValue)
        *returnValue = 0;
    __fastfail(FAST_FAIL_FATAL_APP_EXIT);
}

int __cdecl crtReportHookA(int reportType, char* message, int* returnValue){
    if(reportType == _CRT_WARN)
        return 0; // not handled: default reporting (stderr)
    if(message)
        fputs(message, stderr);
    fflush(stderr);
    if(returnValue)
        *returnValue = 0;
    __fastfail(FAST_FAIL_FATAL_APP_EXIT);
}
}
#endif

// Disables the modal dialogs of the MSVC debug runtime (asserts, errors, abort()) when
// the system property io.qt.no-crt-dialogs is set. ucrtbased.dll is shared by all /MDd modules,
// so this also applies to the debug Qt libraries.
void disableCrtDialogs(JNIEnv* env){
#if defined(_MSC_VER) && defined(_DEBUG)
    if(!Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.no-crt-dialogs")))
        return;
    for(int reportType : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}){
        _CrtSetReportMode(reportType, _CRTDBG_MODE_FILE | _CRTDBG_MODE_DEBUG);
        _CrtSetReportFile(reportType, _CRTDBG_FILE_STDERR);
    }
    _CrtSetReportHookW2(_CRT_RPTHOOK_INSTALL, &crtReportHookW);
    _CrtSetReportHook2(_CRT_RPTHOOK_INSTALL, &crtReportHookA);
    // keep _CALL_REPORTFAULT so that abort() still produces a WER report
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
#else
    Q_UNUSED(env)
#endif
}

void clearMessageHandlerAtShutdown(JNIEnv * env);
void clearFunctionPointersAtShutdown();
void initializeFunctionPointerMode(JNIEnv *env);
void initializeFileEngineResources();
void clearFileEngineResourcesAtShutdown(JNIEnv* env);
void clearPurgeThreadAtShutdown(JNIEnv *env);
void initializePurgeThread(JNIEnv *env);
JNIEnv *currentJNIEnvironment(JavaVM *vm, bool& requiresDetach, JniEnvironmentFlags flags);
QObject* connectionSender(const QMetaObject::Connection* connection);
void registerPluginImporter();
#ifdef Q_OS_ANDROID
void reinitializeResettableFlags(JNIEnv * env);
#endif

std::atomic<bool>* getJVMLoaded();
std::atomic<JavaVM *>* getJVM();

namespace DebugAPI{
void initialize();
}

// registrations of JNI_OnLoad: no other thread accesses the registry yet, so they are entered directly into the storage without registryLock()
template<typename T, size_t N1, size_t N2>
const std::type_info& registerValueTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::ValueTypeInfo);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    QtJambiPrivate::registerTypeInfoSupplierUnlocked(storage, id, RegistryAPI::Private::PolymorphicTypeInfoSupplier<T>::value);
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerEnumTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::EnumTypeInfo);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    {
        QMetaType metaType = QMetaType::fromType<T>();
        if(QByteArrayView(metaType.name())!=qt_name){
            QMetaType::registerNormalizedTypedef(qt_name, metaType);
        }
        QtJambiPrivate::registerMetaTypeUnlocked(storage, id, id, metaType);
    }
    QtJambiPrivate::registerOperatorsUnlocked<T>(storage);
    return id;
}

template<typename T, size_t N1, size_t N2, size_t N3, size_t N4, size_t N5>
const std::type_info& registerEnumTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2], const char (&flags_qt_name)[N3], const char (&flags_qt_name_alias)[N4], const char (&flags_java_name)[N5])
{
    const std::type_info& id = typeid(T);
    const std::type_info& fid = typeid(QFlags<T>);
    QtJambiPrivate::registerEnumTypeInfoUnlocked(storage, id, qt_name, java_name, fid, flags_qt_name, flags_qt_name_alias, flags_java_name);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, fid, sizeof(QFlags<T>), alignof(QFlags<T>));
    {
        QMetaType metaType = QMetaType::fromType<QFlags<T>>();
        if(QByteArrayView(metaType.name())!=flags_qt_name){
            QMetaType::registerNormalizedTypedef(flags_qt_name, metaType);
        }
        QtJambiPrivate::registerMetaTypeUnlocked(storage, fid, fid, metaType);
    }
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    {
        QMetaType metaType = QMetaType::fromType<T>();
        if(QByteArrayView(metaType.name())!=qt_name){
            QMetaType::registerNormalizedTypedef(qt_name, metaType);
        }
        QtJambiPrivate::registerMetaTypeUnlocked(storage, id, id, metaType);
    }
    QtJambiPrivate::registerOperatorsUnlocked<T>(storage);
    QtJambiPrivate::registerOperatorsUnlocked<QFlags<T>>(storage);
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerSpecialTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2], bool registerJavaToQtType = true)
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::SpecialTypeInfo, registerJavaToQtType);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    QtJambiPrivate::registerOperatorsUnlocked<T>(storage);
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerStringTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::StringTypeInfo);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    QtJambiPrivate::registerOperatorsUnlocked<T>(storage);
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerPrimitiveTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::PrimitiveTypeInfo);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    QtJambiPrivate::registerOperatorsUnlocked<T>(storage);
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerPrimitiveMetaTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = registerPrimitiveTypeInfo<T>(storage, qt_name, java_name);
    QMetaType metaType = QMetaType::fromType<T>();
    if(QByteArrayView(metaType.name())!=qt_name)
        QMetaType::registerNormalizedTypedef(qt_name, metaType);
    QtJambiPrivate::registerMetaTypeUnlocked(storage, id, id, metaType);
    return id;
}

template<typename T, size_t N1, size_t N2, size_t N3>
const std::type_info& registerContainerTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2], const char (&java_interface)[N3])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerContainerTypeInfoUnlocked(storage, id, qt_name, java_name, java_interface);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    return id;
}

template<typename T, size_t N1, size_t N2>
const std::type_info& registerUnspecificTypeInfo(QtJambiStorage* storage, const char (&qt_name)[N1], const char (&java_name)[N2])
{
    const std::type_info& id = typeid(T);
    QtJambiPrivate::registerTypeInfoUnlocked(storage, id, qt_name, java_name, EntryTypes::Unspecific);
    QtJambiPrivate::registerSizeOfTypeUnlocked(storage, id, sizeof(T), alignof(T));
    QtJambiPrivate::registerTypeInfoSupplierUnlocked(storage, id, RegistryAPI::Private::PolymorphicTypeInfoSupplier<T>::value);
    return id;
}

bool enabledEventPrints(JNIEnv*);
bool useFastEnvForOverrides(JNIEnv*);
bool dontUseEventNotify(JNIEnv *);
bool useFastEnv(JNIEnv*);
bool useHiddenObjectData(JNIEnv *);
void forceRemoveObjectData(QObject* object);
void clearQtJambiStorage(JNIEnv*, bool regular);

jint setup(JavaVM *vm){
    DebugAPI::initialize();
    //::atexit([]{shutdown(nullptr, true);});
    QtJambiStorage* storage = getQtJambiStorage();
    QThread* currentThread = ThreadPrivate::currentThread();
    bool requiresDetach = false;
    JNIEnv * env = currentJNIEnvironment(vm, requiresDetach, JniEnvironmentFlag::Default);
    if(!env)
        return JNI_ERR;
    try{
        JniLocalFrame __jniLocalFrame(env, 200);
        // BEGIN these need to be the first steps
        disableCrtDialogs(env);
        avoidJNIGlobalRefs(env);
        useFastEnvForOverrides(env);
        dontUseEventNotify(env);
        useFastEnv(env);
        initializeMethodTraceState(env);
        initializeFunctionPointerMode(env);
        enabledEventPrints(env);
        useHiddenObjectData(env);
        enabledDanglingPointerCheck(env);
#if defined(Q_OS_ANDROID) && !defined(QT_NO_DEBUG)
        Java::Runtime::System::setProperty(env, env->NewStringUTF("io.qt.debug"), env->NewStringUTF("debug"));
#endif
        // END

        initializeFileEngineResources();
        initializePurgeThread(env);
        QThreadObjectData* threadData;
        QThreadObjectData* init{nullptr};
        {
            threadData = QtJambiObjectData::userData<QThreadObjectData>(currentThread);
        }
        if(!threadData){
            QThreadObjectData* _threadData;
            threadData = new QThreadObjectData();
            init = threadData;
            {
                _threadData = QtJambiObjectData::setUserData<QThreadObjectData>(currentThread, threadData);
            }
            if(_threadData)
                delete _threadData;
        }
        if(init){
            if(QThreadData::get2(currentThread)->isAdopted)
                init->initializeAdopted(currentThread);
            else
                init->initializeDefault(currentThread);
        }
        enableThreadAffinity(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-thread-affinity-check")));
        enableSignalEmitThreadCheck(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-signal-emit-thread-check")));
        if(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-event-thread-affinity-check"))){
            QInternal::registerCallback(QInternal::EventNotifyCallback, &threadAffineEventNotify);
        }else{
            QInternal::registerCallback(QInternal::EventNotifyCallback, &simpleEventNotify);
        }
        //qtjambi_register_containeraccess_all();

        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(JObjectWrapper), typeid(JObjectWrapper), QMetaType::fromType<JObjectWrapper>());
        registerSpecialTypeInfo<JObjectWrapper>(storage, "JObjectWrapper", "java/lang/Object");
        registerSpecialTypeInfo<JObjectArrayWrapper>(storage, "JObjectArrayWrapper", "[Ljava/lang/Object;");
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JIntArrayWrapper>(storage, "JIntArrayWrapper", "[I");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JIntArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JIntArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JShortArrayWrapper>(storage, "JShortArrayWrapper", "[S");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JShortArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JShortArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JByteArrayWrapper>(storage, "JByteArrayWrapper", "[B");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JByteArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JByteArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JLongArrayWrapper>(storage, "JLongArrayWrapper", "[J");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JLongArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JLongArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JBooleanArrayWrapper>(storage, "JBooleanArrayWrapper", "[Z");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JBooleanArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JBooleanArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JCharArrayWrapper>(storage, "JCharArrayWrapper", "[C");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JCharArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JCharArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JDoubleArrayWrapper>(storage, "JDoubleArrayWrapper", "[D");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JDoubleArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JDoubleArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<JFloatArrayWrapper>(storage, "JFloatArrayWrapper", "[F");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType::fromType<JFloatArrayWrapper>());
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, QMetaType::fromType<JFloatArrayWrapper>().name(), nullptr);
        }
        {
            const std::type_info& typeId = registerSpecialTypeInfo<std::nullptr_t>(storage, "std::nullptr_t", "java/lang/Object");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType(QMetaType::Nullptr));
        }
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(QObject*), typeid(QObject), QMetaType(QMetaType::QObjectStar));
        QtJambiPrivate::registerMetaTypeUnlocked<JNIEnv*>(storage, "JNIEnv*");
        QtJambiPrivate::registerMetaTypeUnlocked<jobject>(storage, "jobject");
        QtJambiPrivate::registerMetaTypeUnlocked<jobjectArray>(storage, "jobjectArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jintArray>(storage, "jintArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jshortArray>(storage, "jshortArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jbyteArray>(storage, "jbyteArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jlongArray>(storage, "jlongArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jbooleanArray>(storage, "jbooleanArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jcharArray>(storage, "jcharArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jfloatArray>(storage, "jfloatArray");
        QtJambiPrivate::registerMetaTypeUnlocked<jdoubleArray>(storage, "jdoubleArray");
        registerSpecialTypeInfo<void*>(storage, "void*", "io/qt/QNativePointer");
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(void*), typeid(void*), QMetaType(QMetaType::VoidStar));
        {
            const std::type_info& typeId = registerSpecialTypeInfo<QVariant>(storage, "QVariant", "java/lang/Object");
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeId, nullptr, "io/qt/core/QVariant");
            QtJambiPrivate::registerMetaTypeUnlocked(storage, typeId, typeId, QMetaType(QMetaType::QVariant));
        }

        {
            registerEnumTypeInfo<QVariant::Type>(storage, "QVariant::Type", "io/qt/core/QVariant$Type");
        }
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(JObjectArrayWrapper), typeid(JObjectArrayWrapper), QMetaType::fromType<JObjectArrayWrapper>());
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(JMapWrapper), typeid(JMapWrapper), QMetaType::fromType<JMapWrapper>());
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(JCollectionWrapper), typeid(JCollectionWrapper), QMetaType::fromType<JCollectionWrapper>());
        QtJambiPrivate::registerMetaTypeUnlocked<QMap<QVariant,QVariant> >(storage, "QMap<QVariant,QVariant>");
        registerSpecialTypeInfo<JCollectionWrapper>(storage, "JCollectionWrapper", "java/util/Collection");
        registerSpecialTypeInfo<JMapWrapper>(storage, "JMapWrapper", "java/util/Map");
        //qRegisterMetaTypeStreamOperators<JCollectionWrapper>();
        QMetaType::registerConverter<JCollectionWrapper,QList<QVariant>>(&JCollectionWrapper::toList);
        QMetaType::registerConverter<JCollectionWrapper,QStringList>(&JCollectionWrapper::toStringList);
        QMetaType::registerConverter<JCollectionWrapper,JObjectWrapper>([](const JObjectWrapper& w) -> JObjectWrapper {return JObjectWrapper(w);});
        QMetaType::registerConverter<JMapWrapper,JObjectWrapper>([](const JMapWrapper& w) -> JObjectWrapper {return JObjectWrapper(w);});
        QMetaType::registerConverter<JObjectWrapper,QString>(&JObjectWrapper::toString);
        QMetaType::registerConverter<JCollectionWrapper,QString>([](const JObjectWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JMapWrapper,QString>([](const JMapWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JObjectArrayWrapper,QString>(&JObjectArrayWrapper::toString);
        QMetaType::registerConverter<JIntArrayWrapper,QString>([](const JIntArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JShortArrayWrapper,QString>([](const JShortArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JByteArrayWrapper,QString>([](const JByteArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JLongArrayWrapper,QString>([](const JLongArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JBooleanArrayWrapper,QString>([](const JBooleanArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JCharArrayWrapper,QString>([](const JCharArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JDoubleArrayWrapper,QString>([](const JDoubleArrayWrapper& w) -> QString {return w.toString();});
        QMetaType::registerConverter<JFloatArrayWrapper,QString>([](const JFloatArrayWrapper& w) -> QString {return w.toString();});
        if(!QMetaType::hasRegisteredConverterFunction<JObjectWrapper,jobject>())
            QMetaType::registerConverter<JObjectWrapper,jobject>([](const JObjectWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JCollectionWrapper,jobject>([](const JObjectWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JMapWrapper,jobject>([](const JMapWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JObjectArrayWrapper,jobject>([](JObjectArrayWrapper w) -> jobject {return w;});
        QMetaType::registerConverter<JObjectArrayWrapper,jobjectArray>([](JObjectArrayWrapper w) -> jobjectArray {return w;});
        QMetaType::registerConverter<JIntArrayWrapper,jobject>([](const JIntArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JIntArrayWrapper,jintArray>([](const JIntArrayWrapper& w) -> jintArray {return w;});
        QMetaType::registerConverter<JShortArrayWrapper,jobject>([](const JShortArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JShortArrayWrapper,jshortArray>([](const JShortArrayWrapper& w) -> jshortArray {return w;});
        QMetaType::registerConverter<JByteArrayWrapper,jobject>([](const JByteArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JByteArrayWrapper,jbyteArray>([](const JByteArrayWrapper& w) -> jbyteArray {return w;});
        QMetaType::registerConverter<JLongArrayWrapper,jobject>([](const JLongArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JLongArrayWrapper,jlongArray>([](const JLongArrayWrapper& w) -> jlongArray {return w;});
        QMetaType::registerConverter<JBooleanArrayWrapper,jobject>([](const JBooleanArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JBooleanArrayWrapper,jbooleanArray>([](const JBooleanArrayWrapper& w) -> jbooleanArray {return w;});
        QMetaType::registerConverter<JCharArrayWrapper,jobject>([](const JCharArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JCharArrayWrapper,jcharArray>([](const JCharArrayWrapper& w) -> jcharArray {return w;});
        QMetaType::registerConverter<JDoubleArrayWrapper,jobject>([](const JDoubleArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JDoubleArrayWrapper,jdoubleArray>([](const JDoubleArrayWrapper& w) -> jdoubleArray {return w;});
        QMetaType::registerConverter<JFloatArrayWrapper,jobject>([](const JFloatArrayWrapper& w) -> jobject {return w;});
        QMetaType::registerConverter<JFloatArrayWrapper,jfloatArray>([](const JFloatArrayWrapper& w) -> jfloatArray {return w;});
        QMetaType::registerConverter<JObjectWrapper,JCollectionWrapper>([](const JObjectWrapper& w) -> JCollectionWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        if(Java::Runtime::Collection::isInstanceOf(env, obj)){
                            return JCollectionWrapper(env, obj);
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JCollectionWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JMapWrapper>([](const JObjectWrapper& w) -> JMapWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        if(Java::Runtime::Map::isInstanceOf(env, obj)){
                            return JMapWrapper(env, obj);
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JMapWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JObjectArrayWrapper>([](const JObjectWrapper& w) -> JObjectArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && !Java::Runtime::Class::isPrimitive(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JObjectArrayWrapper(env, jobjectArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JObjectArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JIntArrayWrapper>([](const JObjectWrapper& w) -> JIntArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Integer::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JIntArrayWrapper(env, jintArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JIntArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JLongArrayWrapper>([](const JObjectWrapper& w) -> JLongArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Long::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JLongArrayWrapper(env, jlongArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JLongArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JShortArrayWrapper>([](const JObjectWrapper& w) -> JShortArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Short::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JShortArrayWrapper(env, jshortArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JShortArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JByteArrayWrapper>([](const JObjectWrapper& w) -> JByteArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Byte::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JByteArrayWrapper(env, jbyteArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JByteArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JBooleanArrayWrapper>([](const JObjectWrapper& w) -> JBooleanArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Boolean::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JBooleanArrayWrapper(env, jbooleanArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JBooleanArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JCharArrayWrapper>([](const JObjectWrapper& w) -> JCharArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Character::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JCharArrayWrapper(env, jcharArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JCharArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JFloatArrayWrapper>([](const JObjectWrapper& w) -> JFloatArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Float::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JFloatArrayWrapper(env, jfloatArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JFloatArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,JDoubleArrayWrapper>([](const JObjectWrapper& w) -> JDoubleArrayWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    if(jobject obj = w.object(env)){
                        jclass objectClass = env->GetObjectClass(obj);
                        if(Java::Runtime::Class::isArray(env, objectClass)
                            && Java::Runtime::Double::isPrimitiveType(env, Java::Runtime::Class::getComponentType(env, objectClass))){
                            return JDoubleArrayWrapper(env, jdoubleArray(obj));
                        }
                    }
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return JDoubleArrayWrapper();
        });
        QMetaType::registerConverter<JObjectWrapper,QVariant>([](const JObjectWrapper& w) -> QVariant {
            return QVariant::fromValue(w);
        });
        QMetaType::registerConverter<JObjectWrapper,std::nullptr_t>([](const JObjectWrapper&) -> std::nullptr_t {
            return nullptr;
        });
        QMetaType::registerConverter<jobject,JObjectWrapper>([](jobject o) -> JObjectWrapper {
            if(JniEnvironmentExceptionHandler env{200}){
                try{
                    return {env, o};
                }catch(const JavaException& exn){
                    env.handleException(exn, "converter");
                }
            }
            return {};
        });
        QMetaType::registerConverter<JMapWrapper,QMap<QVariant,QVariant>>(&JMapWrapper::toMap);
        QMetaType::registerConverter<JMapWrapper,QMap<QString,QVariant>>(&JMapWrapper::toStringMap);
        QMetaType::registerConverter<JMapWrapper,QHash<QString,QVariant>>(&JMapWrapper::toStringHash);
        QtJambiPrivate::registerTypeInfoUnlocked(storage, typeid(void), "void", "void", EntryTypes::PrimitiveTypeInfo);
        QtJambiPrivate::registerMetaTypeUnlocked(storage, typeid(void), typeid(void), QMetaType(QMetaType::Void));
        registerPrimitiveMetaTypeInfo<qint64>(storage, "qint64", "long");
        registerPrimitiveMetaTypeInfo<quint64>(storage, "quint64", "long");
        registerPrimitiveMetaTypeInfo<qulonglong>(storage, "qulonglong", "long");
        registerPrimitiveMetaTypeInfo<qlonglong>(storage, "qlonglong", "long");
        registerPrimitiveMetaTypeInfo<qint32>(storage, "qint32", "int");
        registerPrimitiveMetaTypeInfo<quint32>(storage, "quint32", "int");
        registerPrimitiveMetaTypeInfo<qint16>(storage, "qint16", "short");
        registerPrimitiveMetaTypeInfo<quint16>(storage, "quint16", "short");
        registerPrimitiveMetaTypeInfo<qint8>(storage, "qint8", "byte");
        registerPrimitiveMetaTypeInfo<quint8>(storage, "quint8", "byte");
        registerPrimitiveMetaTypeInfo<uchar>(storage, "uchar", "byte");
        registerPrimitiveMetaTypeInfo<std::byte>(storage, "char", "byte");
        registerPrimitiveMetaTypeInfo<float>(storage, "float", "float");
        registerPrimitiveMetaTypeInfo<double>(storage, "double", "double");
        registerPrimitiveMetaTypeInfo<bool>(storage, "bool", "boolean");
        registerPrimitiveMetaTypeInfo<int>(storage, "int", "int");
        registerPrimitiveMetaTypeInfo<char>(storage, "char", "byte");
        registerPrimitiveMetaTypeInfo<long long>(storage, "long long", "long");
        registerPrimitiveMetaTypeInfo<short>(storage, "short", "short");
        registerPrimitiveMetaTypeInfo<QChar>(storage, "QChar", "char");
        registerPrimitiveMetaTypeInfo<wchar_t>(storage, "wchar_t", "char");
        registerPrimitiveMetaTypeInfo<char16_t>(storage, "char16_t", "char");
        registerPrimitiveMetaTypeInfo<char32_t>(storage, "char32_t", "int");
        registerPrimitiveTypeInfo<QLatin1Char>(storage, "QLatin1Char", "char");

        registerStringTypeInfo<QString>(storage, "QString", "java/lang/String");
        QtJambiPrivate::registerMetaTypeUnlocked<QString>(storage, "QString");
        QtJambiPrivate::registerTypeAliasUnlocked(storage, typeid(QString), nullptr, "io/qt/core/QString");
        QtJambiPrivate::registerTypeAliasUnlocked(storage, typeid(unsigned int), "QRgb", nullptr);

        registerStringTypeInfo<QAnyStringView>(storage, "QAnyStringView", "java/lang/String");
        QtJambiPrivate::registerMetaTypeUnlocked<QAnyStringView>(storage, "QAnyStringView");
        registerStringTypeInfo<QUtf8StringView>(storage, "QUtf8StringView", "java/lang/String");
        QtJambiPrivate::registerMetaTypeUnlocked<QUtf8StringView>(storage, "QUtf8StringView");

        registerStringTypeInfo<QLatin1String>(storage, "QLatin1String", "java/lang/String");

        registerStringTypeInfo<QStringView>(storage, "QStringView", "java/lang/String");
        QtJambiPrivate::registerMetaTypeUnlocked<QStringView>(storage, "QStringView");

        registerSpecialTypeInfo<QMessageLogContext>(storage, "QMessageLogContext", "io/qt/core/QMessageLogContext");
        registerSpecialTypeInfo<QMetaObject>(storage, "QMetaObject", "io/qt/core/QMetaObject");
        registerEnumTypeInfo<QMetaObject::Call>(storage, "QMetaObject::Call", "io/qt/core/QMetaObject$Call");
        registerSpecialTypeInfo<QMetaEnum>(storage, "QMetaEnum", "io/qt/core/QMetaEnum");
        QtJambiPrivate::registerMetaTypeUnlocked<QMetaEnum>(storage, "QMetaEnum");

        registerSpecialTypeInfo<QMetaMethod>(storage, "QMetaMethod", "io/qt/core/QMetaMethod");
        QtJambiPrivate::registerMetaTypeUnlocked<QMetaMethod>(storage, "QMetaMethod");

        registerSpecialTypeInfo<QMetaProperty>(storage, "QMetaProperty", "io/qt/core/QMetaProperty");
        QtJambiPrivate::registerMetaTypeUnlocked<QMetaProperty>(storage, "QMetaProperty");

        {
            const std::type_info& typeId = registerSpecialTypeInfo<QMetaObject::Connection>(storage, "QMetaObject::Connection", "io/qt/core/QMetaObject$Connection");
            QtJambiPrivate::registerMetaTypeUnlocked<QMetaObject::Connection>(storage, "QMetaObject::Connection");
            QtJambiPrivate::registerOwnerFunctionUnlocked(storage, typeId, [](const void* p) -> const QObject* {
                return connectionSender(reinterpret_cast<const QMetaObject::Connection*>(p));
            });
        }

        registerSpecialTypeInfo<QJsonValueRef>(storage, "QJsonValueRef", "io/qt/core/QJsonValue", false);
        registerSpecialTypeInfo<QJsonValueConstRef>(storage, "QJsonValueConstRef", "io/qt/core/QJsonValue", false);
        registerSpecialTypeInfo<QCborValueRef>(storage, "QCborValueRef", "io/qt/core/QCborValue", false);
#if QT_VERSION >= QT_VERSION_CHECK(6, 4, 0)
        registerSpecialTypeInfo<QCborValueConstRef>(storage, "QCborValueConstRef", "io/qt/core/QCborValue", false);
#endif
        {
            registerSpecialTypeInfo<QUrl::FormattingOptions>(storage, "QUrlTwoFlags<QUrl::UrlFormattingOption,QUrl::ComponentFormattingOption>", "io/qt/core/QUrl$FormattingOptions");
            QtJambiPrivate::registerTypeAliasUnlocked(storage, typeid(QUrl::FormattingOptions), "QUrl::FormattingOptions", nullptr);
            QtJambiPrivate::registerMetaTypeUnlocked<QUrl::FormattingOptions>(storage, "QUrlTwoFlags<QUrl::UrlFormattingOption,QUrl::ComponentFormattingOption>");

            registerValueTypeInfo<QStringList>(storage, "QStringList", "io/qt/core/QStringList");
            QMetaType::registerNormalizedTypedef("QList<QString>", QMetaType(QMetaType::QStringList));
            QMetaType::registerNormalizedTypedef("QList<QByteArray>", QMetaType(QMetaType::QByteArrayList));
            QMetaType::registerNormalizedTypedef("QList<QVariant>", QMetaType(QMetaType::QVariantList));
            QMetaType::registerNormalizedTypedef("QMap<QString,QVariant>", QMetaType(QMetaType::QVariantMap));
            QMetaType::registerNormalizedTypedef("QHash<QString,QVariant>", QMetaType(QMetaType::QVariantHash));
            registerSpecialTypeInfo<QPair<QVariant,QVariant>>(storage, "QPair", "io/qt/core/QPair");
            registerSpecialTypeInfo<std::pair<QVariant,QVariant>>(storage, "QPair", "io/qt/core/QPair");
            registerContainerTypeInfo<QHash<QVariant,QVariant>>(storage, "QHash", "io/qt/core/QHash", "java/util/Map");
            registerContainerTypeInfo<QMultiHash<QVariant,QVariant>>(storage, "QMultiHash", "io/qt/core/QMultiHash", "java/util/Map");
            registerContainerTypeInfo<QMultiMap<QVariant,QVariant>>(storage, "QMultiMap", "io/qt/core/QMultiMap", "java/util/NavigableMap");
            registerContainerTypeInfo<QMap<QVariant,QVariant>>(storage, "QMap", "io/qt/core/QMap", "java/util/NavigableMap");
            registerContainerTypeInfo<QList<QVariant>::iterator>(storage, "QSequentialIterator", "io/qt/core/QSequentialIterator", "java/lang/Iterable");
            registerContainerTypeInfo<QMap<QVariant,QVariant>::iterator>(storage, "QAssociativeIterator", "io/qt/core/QAssociativeIterator", "java/lang/Iterable");
            registerContainerTypeInfo<QList<QVariant>::const_iterator>(storage, "QSequentialConstIterator", "io/qt/core/QSequentialConstIterator", "java/lang/Iterable");
            registerContainerTypeInfo<QMap<QVariant,QVariant>::const_iterator>(storage, "QAssociativeConstIterator", "io/qt/core/QAssociativeConstIterator", "java/lang/Iterable");
            registerContainerTypeInfo<QList<QVariant>>(storage, "QList", "io/qt/core/QList", "java/util/List");
            registerContainerTypeInfo<std::vector<QVariant>>(storage, "std::vector", "java/util/ArrayList", "java/util/List");
            registerContainerTypeInfo<QQueue<QVariant>>(storage, "QQueue", "io/qt/core/QQueue", "java/util/Queue");
            registerContainerTypeInfo<QSet<QVariant>>(storage, "QSet", "io/qt/core/QSet", "java/util/Set");
            registerContainerTypeInfo<QStack<QVariant>>(storage, "QStack", "io/qt/core/QStack", "java/util/Deque");
            registerEnumTypeInfo<QString::SectionFlag>(storage, "QString::SectionFlag", "io/qt/core/QString$SectionFlag", "QFlags<QtString::SectionFlag>", "QtString::SectionFlags", "io/qt/core/QString$SectionFlags");
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
            registerUnspecificTypeInfo<QSpan<QVariant>>(storage, "QSpan", "io/qt/core/QSpan");
            registerUnspecificTypeInfo<QSpan<QVariant>>(storage, "std::span", "io/qt/core/QSpan");
#endif
        }
#if defined(QTJAMBI_LIGHTWEIGHT_MODELINDEX)
        {
            const std::type_info& typeId = registerValueTypeInfo<QModelIndex>(storage, "QModelIndex", "io/qt/core/QModelIndex");
            QtJambiPrivate::registerDeleterUnlocked(storage, typeId, [](void *ptr, bool isShell) {
                QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QModelIndex")
                QModelIndex *_ptr = reinterpret_cast<QModelIndex *>(ptr);
                if(!isShell){
                    QtJambiAPI::registerNonShellDeletion(ptr);
                }
                delete _ptr;
            });
            QtJambiPrivate::registerMetaTypeUnlocked<QModelIndex>(storage, "QModelIndex");
        }
#endif
        registerPluginImporter();

        bool hasChanged = false;
        QStringList libraryPaths = QCoreApplication::libraryPaths();
        {
            QFileInfo thisLibraryPath(getFunctionLibraryPath(reinterpret_cast<QFunctionPointer>(&JNI_OnLoad)));
            QFileInfo sunBootLibraryPath(qtjambi_cast<QString>(env, Java::Runtime::System::getProperty(env, env->NewStringUTF("sun.boot.library.path"), nullptr)));
            if(sunBootLibraryPath.exists())
                hasChanged |= libraryPaths.removeAll(sunBootLibraryPath.absoluteFilePath()) > 0;
#ifdef Q_OS_ANDROID
            if(!QtAndroidPrivate::javaVM()){
                QtAndroidPrivate::initJNI(vm, env);
            }
            // With a native bridge (e.g. an arm64 app on an x86_64 device by ARM translation) the translated
            // native code has an environment of its own: the variables set by Qt's Java loader
            // (QT_BUNDLED_LIBS_PATH, QT_PLUGIN_PATH, ...) are missing, so QML plugins are not found.
            // Take over the Java environment for all variables not set natively.
            if(jclass systemClass = env->FindClass("java/lang/System")){
                jmethodID getenvMethod = env->GetStaticMethodID(systemClass, "getenv", "()Ljava/util/Map;");
                jobject map = getenvMethod ? env->CallStaticObjectMethod(systemClass, getenvMethod) : nullptr;
                jclass mapClass = env->FindClass("java/util/Map");
                jclass setClass = env->FindClass("java/util/Set");
                jmethodID keySetMethod = mapClass ? env->GetMethodID(mapClass, "keySet", "()Ljava/util/Set;") : nullptr;
                jmethodID getMethod = mapClass ? env->GetMethodID(mapClass, "get", "(Ljava/lang/Object;)Ljava/lang/Object;") : nullptr;
                jmethodID toArrayMethod = setClass ? env->GetMethodID(setClass, "toArray", "()[Ljava/lang/Object;") : nullptr;
                jobject keySet = map && keySetMethod ? env->CallObjectMethod(map, keySetMethod) : nullptr;
                jobjectArray keys = keySet && toArrayMethod ? jobjectArray(env->CallObjectMethod(keySet, toArrayMethod)) : nullptr;
                if(keys && getMethod){
                    for(jsize i = 0, length = env->GetArrayLength(keys); i < length; ++i){
                        jstring key = jstring(env->GetObjectArrayElement(keys, i));
                        jstring value = key ? jstring(env->CallObjectMethod(map, getMethod, key)) : nullptr;
                        if(key && value){
                            const char* keyChars = env->GetStringUTFChars(key, nullptr);
                            if(keyChars && keyChars[0] && !qEnvironmentVariableIsSet(keyChars)){
                                const char* valueChars = env->GetStringUTFChars(value, nullptr);
                                if(valueChars){
                                    qputenv(keyChars, valueChars);
                                    env->ReleaseStringUTFChars(value, valueChars);
                                }
                            }
                            if(keyChars)
                                env->ReleaseStringUTFChars(key, keyChars);
                        }
                        if(value)
                            env->DeleteLocalRef(value);
                        if(key)
                            env->DeleteLocalRef(key);
                    }
                }
                if(env->ExceptionCheck())
                    env->ExceptionClear();
                for(jobject ref : {jobject(keys), keySet, map, jobject(mapClass), jobject(setClass), jobject(systemClass)}){
                    if(ref)
                        env->DeleteLocalRef(ref);
                }
            }else if(env->ExceptionCheck()){
                env->ExceptionClear();
            }
            libraryPaths << thisLibraryPath.absolutePath();
            hasChanged = true;
            qputenv("QML_IMPORT_PATH", qPrintable(thisLibraryPath.absolutePath()));
            qputenv("QML2_IMPORT_PATH", qPrintable(thisLibraryPath.absolutePath()));
#else
            if(thisLibraryPath.isFile()){
                if(thisLibraryPath.absolutePath().endsWith("bin")
                    || thisLibraryPath.absolutePath().endsWith("lib")){
                    QDir dir = thisLibraryPath.absoluteDir();
                    dir.cdUp();
                    if(dir.cd("plugins")){
                        libraryPaths << dir.absolutePath();
                        hasChanged = true;
                    }
                }
            }else if(thisLibraryPath.isDir()){
                if(thisLibraryPath.absoluteFilePath().endsWith("bin")
                    || thisLibraryPath.absoluteFilePath().endsWith("lib")){
                    QDir dir = thisLibraryPath.absoluteDir();
                    if(dir.cd("plugins")){
                        libraryPaths << dir.absolutePath();
                        hasChanged = true;
                    }
                }
            }
#endif
#ifdef Q_OS_WINDOWS
#define PATHSEP ';'
#else
#define PATHSEP ':'
#endif
            {
                QStringList paths = qtjambi_cast<QString>(env, Java::Runtime::System::getProperty(env, env->NewStringUTF("io.qt.pluginpath"), nullptr)).split(PATHSEP);
                paths << qtjambi_cast<QString>(env, Java::Runtime::System::getProperty(env, env->NewStringUTF("qtjambi.pluginpath"), nullptr)).split(PATHSEP);
                for (const QString& p : qAsConst(paths)) {
                    libraryPaths << QFileInfo(p).absoluteFilePath();
                    hasChanged = true;
                }
                if(Java::QtJambi::LibraryUtility::isNativeDeployment(env)){
                    jobject pluginPaths = Java::QtJambi::LibraryUtility::pluginPaths(env);
                    // don't use qtjambi_cast here!
                    jobject iter = QtJambiAPI::iteratorOfJavaIterable(env, pluginPaths);
                    while(QtJambiAPI::hasJavaIteratorNext(env, iter)) {
                        jstring p = jstring(QtJambiAPI::nextOfJavaIterator(env, iter));
                        libraryPaths << QFileInfo(qtjambi_cast<QString>(env, p)).absoluteFilePath();
                        hasChanged = true;
                    }
                }
            }
        }
        hasChanged |= libraryPaths.removeDuplicates() > 0 || libraryPaths.removeAll({}) > 0;
        if(hasChanged)
            QCoreApplication::setLibraryPaths(libraryPaths);

        if(!QCoreApplication::instance()){
            qAddPreRoutine([](){
                if(JniEnvironmentExceptionInhibitor env{400}){
                    try{
                        Java::QtCore::Internal::QCoreApplication::execPreRoutines(env);
#ifdef Q_OS_ANDROID
                        reinitializeResettableFlags(env);
                        initializeMethodTraceState(env);
                        initializeFunctionPointerMode(env);
                        enableThreadAffinity(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-thread-affinity-check")));
                        enableSignalEmitThreadCheck(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-signal-emit-thread-check")));
                        if(Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.enable-event-thread-affinity-check"))){
                            QInternal::unregisterCallback(QInternal::EventNotifyCallback, &threadAffineEventNotify);
                            QInternal::unregisterCallback(QInternal::EventNotifyCallback, &simpleEventNotify);
                            QInternal::registerCallback(QInternal::EventNotifyCallback, &threadAffineEventNotify);
                        }else{
                            QInternal::unregisterCallback(QInternal::EventNotifyCallback, &threadAffineEventNotify);
                            QInternal::unregisterCallback(QInternal::EventNotifyCallback, &simpleEventNotify);
                            QInternal::registerCallback(QInternal::EventNotifyCallback, &simpleEventNotify);
                        }
#endif
                    }catch(const JavaException& exn){
                        env.handleException(exn, "preRoutine");
                    }
                }
            });
        }
        qAddPostRoutine([](){
            JniEnvironmentExceptionInhibitor env{400};
            if(env){
                try{
                    Java::QtCore::Internal::QCoreApplication::execPostRoutines(env);
                }catch(const JavaException& exn){
                    env.handleException(exn, "postRoutine");
                }
            }
        });
        Java::Runtime::URL::getClass(env);
        Java::Runtime::URLConnection::getClass(env);
    }catch(const JavaException& e){
        e.raiseInJava(env);
    }catch (const std::exception& exn) {
        qCWarning(DebugAPI::internalCategory, "An error occurred: %s", exn.what());
        return JNI_ERR;
    }catch (...) {
        qCWarning(DebugAPI::internalCategory, "An error occurred.");
        return JNI_ERR;
    }
    storage->setupLocks();
    return JNI_VERSION_1_8;
}

void shutdown(JNIEnv * env, bool regular)
{
    if(std::atomic<bool>* atm = getJVMLoaded()){
        if(!atm->load())
            return;
        if(regular)
            clearMessageHandlerAtShutdown(env);
        JavaException exception;
        if(env){
            try{
                Java::Runtime::System::gc(env);
            }catch (const JavaException& exn) {
                exception.addSuppressed(env, exn);
            }
            try{
                Java::QtJambi::NativeUtility::terminateCleanupThread(env);
            }catch (const JavaException& exn) {
                exception.addSuppressed(env, exn);
            }
        }

        QInternal::unregisterCallback(QInternal::EventNotifyCallback, &simpleEventNotify);
        QInternal::unregisterCallback(QInternal::EventNotifyCallback, &threadAffineEventNotify);
        qInstallMessageHandler(nullptr);
        clearFunctionPointersAtShutdown();
        try{
            clearFileEngineResourcesAtShutdown(env);
        }catch (const JavaException& exn) {
            if(env)
                exception.addSuppressed(env, exn);
        }
        if(env){
            try{
                Java::QtJambi::LibraryUtility::clear(env);
            }catch (const JavaException& exn) {
                exception.addSuppressed(env, exn);
            }
        }
        atm->store(false);
        {
            QThread* thread = QThread::currentThread();
            QThreadObjectData* threadData{nullptr};
            QtJambiLinkObjectData *p{nullptr};
            {
                auto locker = QtJambiObjectData::readLock();
                threadData = QtJambiObjectData::userData<QThreadObjectData>(thread);
                p = QtJambiObjectData::userData<QtJambiLinkObjectData>(thread);
            }
            if(threadData || p){
                QThreadAdoptionObjectData* ta;
                ValueOwnerObjectData* v;
                DependencyManagerObjectData* d;
                {
                    auto locker = QtJambiObjectData::writeLock();
                    p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(thread, nullptr);
                    threadData = QtJambiObjectData::setUserData<QThreadObjectData>(thread, nullptr);
                    ta = QtJambiObjectData::setUserData<QThreadAdoptionObjectData>(thread, nullptr);
                    v = QtJambiObjectData::setUserData<ValueOwnerObjectData>(thread, nullptr);
                    d = QtJambiObjectData::setUserData<DependencyManagerObjectData>(thread, nullptr);
                }
                if(threadData)
                    delete threadData;
                if(ta)
                    delete ta;
                if(v)
                    delete v;
                if(d)
                    delete d;
                if(p){
                    p->clear(env);
                    delete p;
                }
            }
            forceRemoveObjectData(thread);
        }
        try{
            clearQtJambiStorage(env, regular);
        }catch (const JavaException& exn) {
            if(env)
                exception.addSuppressed(env, exn);
        }
        try{
            clearPurgeThreadAtShutdown(env);
        }catch (const JavaException& exn) {
            if(env)
                exception.addSuppressed(env, exn);
        }
        if(exception)
            throw exception;
    }
}

#ifdef Q_OS_ANDROID
/**
 * Copies the environment of the Java side into the one of the native code where they differ.
 * Under a native bridge (ARM code translated on an x86 device or emulator) the native code has a C library of
 * its own with an environment of its own: variables set by android.system.Os.setenv are invisible to it, e.g.
 * TMPDIR and HOME, which Qt's loader sets that way (QDir::tempPath() would fall back to the read-only /tmp).
 * Without a native bridge both environments are the same and nothing changes.
 */
static void synchronizeEnvironment(JavaVM *vm){
    JNIEnv* env = nullptr;
    if(vm->GetEnv(reinterpret_cast<void**>(&env), JNI_VERSION_1_6)!=JNI_OK || !env)
        return;
    if(env->PushLocalFrame(64)!=JNI_OK){
        env->ExceptionClear();
        return;
    }
    if(jclass osClass = env->FindClass("android/system/Os")){
        if(jmethodID environMethod = env->GetStaticMethodID(osClass, "environ", "()[Ljava/lang/String;")){
            jobjectArray entries = jobjectArray(env->CallStaticObjectMethod(osClass, environMethod));
            if(!env->ExceptionCheck() && entries){
                for(jsize i=0, length = env->GetArrayLength(entries); i<length; ++i){
                    jstring entry = jstring(env->GetObjectArrayElement(entries, i));
                    if(!entry)
                        continue;
                    if(const char* chars = env->GetStringUTFChars(entry, nullptr)){
                        QByteArray line(chars);
                        env->ReleaseStringUTFChars(entry, chars);
                        qsizetype idx = line.indexOf('=');
                        if(idx>0){
                            QByteArray name = line.left(idx);
                            QByteArray value = line.mid(idx+1);
                            if(!qEnvironmentVariableIsSet(name.constData()) || qgetenv(name.constData())!=value)
                                qputenv(name.constData(), value);
                        }
                    }
                    env->DeleteLocalRef(entry);
                }
            }
        }
    }
    env->ExceptionClear();
    env->PopLocalFrame(nullptr);
}
#endif

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *){
    using namespace RegistryAPI;
    if(std::atomic<bool>* atm = getJVMLoaded()){
        if(atm->load())
            return JNI_VERSION_1_8;
        atm->store(true);
    }else{
        return JNI_VERSION_1_8;
    }
    if(std::atomic<JavaVM *>* atm = getJVM()){
        if(atm->load()!=nullptr)
            return JNI_VERSION_1_8;
        atm->store(vm);
    }else{
        return JNI_VERSION_1_8;
    }
#ifdef Q_OS_ANDROID
    synchronizeEnvironment(vm);
#endif
    return setup(vm);
}

extern "C" JNIEXPORT void JNICALL JNI_OnUnload(JavaVM *, void *){
    DefaultJniEnvironment env{32};
    shutdown(env, true);
    if(std::atomic<JavaVM *>* atm = getJVM())
        atm->store(nullptr);
}

#ifdef Q_OS_ANDROID
int main(int argc, char *argv[])
{
    if(JniEnvironment env{1024}){
        bool tryKt = false;
        QByteArray className;
        try{
            jobject activity = Java::Android::QtNative::activity(env);
            jobject service = Java::Android::QtNative::service(env);
            if(activity || service){
                if(jstring packageName = Java::Android::ContextWrapper::getPackageName(env, activity ? activity : service)){
                    if(jobject packageManager = Java::Android::ContextWrapper::getPackageManager(env, activity ? activity : service)){
                        jstring mainClassProp = env->NewStringUTF("qtjambi.main");
                        jobject info = nullptr;
                        try{
                            info = Java::Android::PackageManager::getApplicationInfo(env, packageManager, packageName, Java::Android::PackageManager::GET_META_DATA(env));
                        }catch (...) {}
                        if(info){
                            if(jobject metaData = Java::Android::PackageItemInfo::metaData(env, info)){
                                jstring mainClass = Java::Android::BaseBundle::getString(env, metaData, mainClassProp);
                                if(mainClass && env->GetStringLength(mainClass)>0){
                                    const char* c = env->GetStringUTFChars(mainClass, nullptr);
                                    className = c;
                                    env->ReleaseStringUTFChars(mainClass, c);
                                }
                            }
                        }
                        if(className.isEmpty()){
                            if(activity){
                                try{
                                    info = Java::Android::PackageManager::getActivityInfo(env, packageManager, Java::Android::Activity::getComponentName(env, activity), Java::Android::PackageManager::GET_META_DATA(env));
                                }catch (...) {}
                                if(info){
                                    if(jobject metaData = Java::Android::PackageItemInfo::metaData(env, info)){
                                        jstring mainClass = Java::Android::BaseBundle::getString(env, metaData, mainClassProp);
                                        if(mainClass && env->GetStringLength(mainClass)>0){
                                            const char* c = env->GetStringUTFChars(mainClass, nullptr);
                                            className = c;
                                            env->ReleaseStringUTFChars(mainClass, c);
                                        }
                                    }
                                }
                            }else{
                                try{
                                    info = Java::Android::PackageManager::getServiceInfo(env, packageManager, Java::Android::Service::getComponentName(env, activity), Java::Android::PackageManager::GET_META_DATA(env));
                                }catch (...) {}
                                if(info){
                                    if(jobject metaData = Java::Android::PackageItemInfo::metaData(env, info)){
                                        jstring mainClass = Java::Android::BaseBundle::getString(env, metaData, mainClassProp);
                                        if(mainClass && env->GetStringLength(mainClass)>0){
                                            const char* c = env->GetStringUTFChars(mainClass, nullptr);
                                            className = c;
                                            env->ReleaseStringUTFChars(mainClass, c);
                                        }
                                    }
                                }
                            }
                        }
                    }
                    if(className.isEmpty()){
                        const char* c = env->GetStringUTFChars(packageName, nullptr);
                        className = c;
                        env->ReleaseStringUTFChars(packageName, c);
                        className += ".Main";
                        tryKt = true;
                    }
                }
            }
        }catch (const JavaException& exn) {
            Java::Runtime::Throwable::printStackTrace(env, exn.throwable(env));
            return -1;
        }catch (const std::exception& exn) {
            qCWarning(DebugAPI::internalCategory, "An error occurred: %s", exn.what());
            return -1;
        }catch (...) {
            qCWarning(DebugAPI::internalCategory, "An error occurred.");
            return -1;
        }
        int reduceArgs = 1;
        if(className.isEmpty() && argc>=2){
            className = argv[1];
            reduceArgs = 2;
        }
        if(!className.isEmpty()){
            try{
                className.replace('.', '/');
                jclass cls = env->FindClass(className.data());
                if(tryKt && !cls){
                    if(env->ExceptionCheck())
                        env->ExceptionClear();
                    className += "Kt";
                    cls = env->FindClass(className.data());
                }
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                    return -1;
                }
                jmethodID mainMethod = env->GetStaticMethodID(cls, "main", "([Ljava/lang/String;)V");
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                    return -1;
                }
                jsize arrayLength = argc > 0 ? argc-reduceArgs : 0;
                jobjectArray arguments = env->NewObjectArray(arrayLength, Java::Runtime::String::getClass(env), nullptr);
                for(jsize i=0; i<arrayLength; ++i){
                    env->SetObjectArrayElement(arguments, i, env->NewStringUTF(argv[reduceArgs+i]));
                }
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                    return -1;
                }
                env->CallStaticVoidMethod(cls, mainMethod, arguments);
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                    return -1;
                }
            }catch (const JavaException& exn) {
                Java::Runtime::Throwable::printStackTrace(env, exn.throwable(env));
                return -1;
            }catch (const std::exception& exn) {
                qCWarning(DebugAPI::internalCategory, "An error occurred: %s", exn.what());
                return -1;
            }catch (...) {
                qCWarning(DebugAPI::internalCategory, "An error occurred.");
                return -1;
            }
            qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
            return 0;
        }else{
            qCWarning(DebugAPI::internalCategory, "no main class specified");
        }
    }else{
        qCWarning(DebugAPI::internalCategory, "Unable to load JVM.");
    }
    return -1;
}
#endif
