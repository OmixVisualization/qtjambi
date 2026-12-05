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
#include <qglobal.h>
QT_WARNING_DISABLE_DEPRECATED

#include "future_p.h"
#include "iterators_p.h"
#include <QtJambi/HashCombine>
#include <QtCore/private/qcoreapplication_p.h>
#include <QtCore/private/qthread_p.h>
#include <QtCore/private/qobject_p.h>
#if QT_VERSION >= QT_VERSION_CHECK(6,11,0)
#include <QtCore/private/qlatch_p.h>
#endif
#include <QtCore/private/qabstractfileengine_p.h>

#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
#include <QtCore/qcoreapplication_platform.h>
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#if QT_CONFIG(permissions)
#include <QtCore/QPermission>

#endif
#endif

#if defined(Q_OS_WIN)
#include <windows.h>
#endif

#include <QtJambi/QtJambiAPI>
#include <QtJambi/CoreAPI>
#include <QtJambi/RegistryAPI>
#include <QtJambi/ThreadAPI>
#include <QtJambi/JObjectWrapper>
#include <QtJambi/FunctionPointer>
#include <QtJambi/StringAPI>
#include <QtJambi/BufferAPI>
#include <QtJambi/ArrayAPI>
#include <QtJambi/ArithmeticCast>
#include <QtJambi/Template1Cast>
#include <QtJambi/ContainerCast>
#include <QtJambi/Template2Cast>
#include <QtJambi/QNativeEvent>
#include <QtJambi/QMap>
#include <QtJambi/QHash>
#include <QtJambi/ModelCast>
#include <QtJambi/FutureCast>
#include <QtJambi/TimeCast>
#include <QtJambi/QList>
#include <QtJambi/QSpan>
#include <QtJambi/QSet>
#include <QtJambi/QMultiMap>
#include <QtJambi/QMultiHash>
#include <QtJambi/QPair>
#include <QtJambi/QStringList>
#include <QtJambi/QByteArrayList>
#include <QtJambi/QObjectList>
#include <QtJambi/QVariantList>
#include "qtjambi_cast.h"

QT_WARNING_DISABLE_GCC("-Wfloat-equal")
QT_WARNING_DISABLE_CLANG("-Wfloat-equal")

namespace QtJambiPrivate {

template<typename T>
struct qtjambi_type_container1<QPropertyAlias,T>
        : qtjambi_type_property_decider<QPropertyAlias,T>{
};

template<bool forward,
         bool is_pointer, bool is_const, bool is_reference, bool is_rvalue,
         typename T, typename... Args>
struct qtjambi_jobject_template1_cast<forward,
                                      jobject,
                                      QPropertyAlias, is_pointer, is_const, is_reference, is_rvalue,
                                      T, Args...>{
    typedef QPropertyAlias<T> NativeType;
    typedef std::conditional_t<is_const, std::add_const_t<NativeType>, NativeType> NativeType_c;
    typedef std::conditional_t<is_reference, std::conditional_t<is_rvalue, std::add_rvalue_reference_t<NativeType_c>, std::add_lvalue_reference_t<NativeType_c>>, NativeType_c> NativeType_cr;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_in;
    typedef std::conditional_t<is_pointer, std::add_pointer_t<NativeType_c>, NativeType_cr> NativeType_out;
    typedef std::conditional_t<forward, NativeType_in, jobject> In;
    typedef std::conditional_t<forward, jobject, NativeType_out> Out;

    static Out cast(In in, Args...args){
        auto env = cast_var_args<Args...>::env(args...);
        if constexpr(forward){
            Q_STATIC_ASSERT_X(cast_var_args<Args...>::hasJNIEnv, "Cannot cast to jobject without JNIEnv.");
            NativeType_c* _in = ref_ptr<is_pointer, NativeType_c>::ref(in);
            return QtJambiAPI::convertNativeToJavaObjectAsCopy(env, _in, qtjambi_type<NativeType>::id());
        }else{
            return QtJambiAPI::convertJavaObjectToNative<NativeType>(env, in);
        }
    }
};

} // namespace QtJambiPrivate

extern "C" JNIEXPORT jint JNICALL Java_io_qt_core_QCalendar_unspecified(JNIEnv *, jclass){
    return jint(QCalendar::Unspecified);
}

inline size_t qHash(const QVariant& v, size_t seed = 0){
    if(!v.isValid())
        return seed;
    QMetaType metaType = v.metaType();
    bool ok = false;
    size_t result = CoreAPI::computeHash(metaType, v.constData(), seed, &ok);
    if(!ok)
        throw std::invalid_argument("");
    return result;
}

// The Java side declares the hashes and seeds as long: jlong here, not size_t, which has only 32 bit on
// 32 bit platforms (Android arm, x86), where the return value would get garbage in its upper half and the
// arguments after the seed would be shifted. The hash itself stays a size_t (zero-extended to long).
extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QtGlobal_qHash(JNIEnv * env, jclass, jobject object, jlong _seed){
    size_t seed = size_t(_seed);
    QVariant v = qtjambi_cast<QVariant>(env, object);
    size_t result = 0;
    try{
        result = qHash(v, seed);
    }catch(const std::invalid_argument&){
        JavaException::raiseUnsupportedOperationException(env, qPrintable(QStringLiteral("No qHash() found for type %1.").arg(QtJambiAPI::getObjectClassName(env, object)).replace('$', '.')) QTJAMBI_STACKTRACEINFO );
    }
    return jlong(result);
}

extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QtGlobal_qHashMulti(JNIEnv * env, jclass, jlong _seed, jobjectArray objects){
    size_t seed = size_t(_seed);
    HASHCOMBINE(hash,seed);
    jobject object;
    for(jsize i=0, length = env->GetArrayLength(objects); i<length;  ++i){
        object = env->GetObjectArrayElement(objects, i);
        QVariant v = qtjambi_cast<QVariant>(env, object);
        try{
            seed = hash(seed, v);
        }catch(const std::invalid_argument&){
            JavaException::raiseUnsupportedOperationException(env, qPrintable(QStringLiteral("No qHash() found for type %1.").arg(QtJambiAPI::getObjectClassName(env, object)).replace('$', '.')) QTJAMBI_STACKTRACEINFO );
        }
    }
    return jlong(seed);
}

extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QtGlobal_qHashMultiCommutative(JNIEnv * env, jclass, jlong _seed, jobjectArray objects){
    size_t seed = size_t(_seed);
    HASHCOMBINE(hash,seed,Commutative);
    jobject object;
    for(jsize i=0, length = env->GetArrayLength(objects); i<length;  ++i){
        object = env->GetObjectArrayElement(objects, i);
        QVariant v = qtjambi_cast<QVariant>(env, object);
        try{
            seed = hash(seed, v);
        }catch(const std::invalid_argument&){
            JavaException::raiseUnsupportedOperationException(env, qPrintable(QStringLiteral("No qHash() found for type %1.").arg(QtJambiAPI::getObjectClassName(env, object)).replace('$', '.')) QTJAMBI_STACKTRACEINFO );
        }
    }
    return jlong(seed);
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QString_toUtf8(JNIEnv *__jni_env, jclass, jobject string){
    QTJAMBI_NATIVE_METHOD_CALL("QString::toUtf8(string)")
    jobject __java_return_value{0};
    QTJAMBI_TRY {
        QString __qt_this = qtjambi_cast<QString>(__jni_env, string);
        QByteArray __qt_return_value = __qt_this.toUtf8();
        __java_return_value = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return __java_return_value;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QString_toLatin1(JNIEnv *__jni_env, jclass, jobject string){
    QTJAMBI_NATIVE_METHOD_CALL("QString::toLatin1(string)")
    jobject __java_return_value{0};
    QTJAMBI_TRY {
        QString __qt_this = qtjambi_cast<QString>(__jni_env, string);
        QByteArray __qt_return_value = __qt_this.toUtf8();
        __java_return_value = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return __java_return_value;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QString_toLocal8Bit(JNIEnv *__jni_env, jclass, jobject string){
    QTJAMBI_NATIVE_METHOD_CALL("QString::toLocal8Bit(string)")
    jobject __java_return_value{0};
    QTJAMBI_TRY {
        QString __qt_this = qtjambi_cast<QString>(__jni_env, string);
        QByteArray __qt_return_value = __qt_this.toUtf8();
        __java_return_value = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return __java_return_value;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QDebug_debugStream(JNIEnv *env, jobject, QtJambiNativeID debugId, QtJambiNativeID metaTypeId, jobject value){
    QDebug& debug = qtjambi_cast<QDebug&>(env, debugId);
    const QMetaType& metaType = qtjambi_cast<const QMetaType&>(metaTypeId);
    QTJAMBI_TRY{
        bool success = false;
        if(metaType==QMetaType::fromType<JObjectWrapper>()
                || metaType==QMetaType::fromType<JCollectionWrapper>()
                || metaType==QMetaType::fromType<JMapWrapper>()
                || metaType==QMetaType::fromType<JIntArrayWrapper>()
                || metaType==QMetaType::fromType<JByteArrayWrapper>()
                || metaType==QMetaType::fromType<JShortArrayWrapper>()
                || metaType==QMetaType::fromType<JLongArrayWrapper>()
                || metaType==QMetaType::fromType<JDoubleArrayWrapper>()
                || metaType==QMetaType::fromType<JFloatArrayWrapper>()
                || metaType==QMetaType::fromType<JCharArrayWrapper>()
                || metaType==QMetaType::fromType<JBooleanArrayWrapper>()
                || metaType==QMetaType::fromType<JObjectArrayWrapper>()){
            debug << JObjectWrapper(env, value);
            success = true;
        }
        if(!success && metaType.hasRegisteredDebugStreamOperator()){
            QVariant variant = qtjambi_cast<QVariant>(env, value);
            if(variant.metaType()==metaType || variant.convert(metaType)){
                success = QMetaType(metaType).debugStream(debug, variant.constData());
            }
        }
        if(!success){
            if(value){
                QtJambiScope scope;
                debug << qtjambi_cast<const char*>(env, scope, Java::Runtime::Object::toString(env, value));
            }else{
                debug << "null";
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QLogging_installMessageHandler(JNIEnv *env, jclass, jobject supportedMessageTypes, jobject handler){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::installMessageHandler(env, supportedMessageTypes, handler);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_showCMessageFromSupplier
    (JNIEnv *env, jclass loggingClass, jint messageType, QtJambiNativeID categoryId, jobject messageSupplier)
{
#if !defined(QT_NO_DEBUG_OUTPUT)
    QTJAMBI_TRY{
        const QLoggingCategory& category = qtjambi_cast<const QLoggingCategory&>(env, categoryId);
        if (messageType != QtMsgType::QtFatalMsg && !category.isEnabled(QtMsgType(messageType)))
            return;
        jstring message = Java::Runtime::Object::toString(env, Java::Runtime::Supplier::get(env, messageSupplier));
        J2CStringBuffer _message(env, message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        int line = 0;
#if !defined (QT_NO_DEBUG)
        jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
        jint offset = 2;
        jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
        jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        while(env->IsSameObject(declaringClass, loggingClass)){
            invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
            declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        }
        jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
        line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
        jstring className = Java::Runtime::Class::getName(env, declaringClass);
        J2CStringBuffer _method(env, method);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        J2CStringBuffer _className(env, className);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
#else
        const char* _method = nullptr;
        const char* _className = nullptr;
        Q_UNUSED(loggingClass)
#endif
        QtJambiExceptionRaiser __exnRaiser;
        QMessageLogger logger(_className, line, _method, category.categoryName());
        switch(messageType){
        case QtMsgType::QtWarningMsg:
            logger.warning(category, "%s", _message.constData());
            break;
        case QtMsgType::QtCriticalMsg:
            logger.critical(category, "%s", _message.constData());
            break;
        case QtMsgType::QtDebugMsg:
            logger.debug(category, "%s", _message.constData());
            break;
        case QtMsgType::QtInfoMsg:
            logger.info(category, "%s", _message.constData());
            break;
        case QtMsgType::QtFatalMsg:
            logger.fatal("%s", _message.constData());
            break;
        }
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        __exnRaiser.raise(env);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(message)
    Q_UNUSED(category)
#endif
}

class SilentDevice : public QIODevice{
public:
    SilentDevice() : QIODevice(){
        moveToThread(nullptr);
    }

    qint64 readData(char *, qint64) override{
        return 0;
    }

    qint64 writeData(const char *, qint64) override{
        return 0;
    }
};

Q_GLOBAL_STATIC(SilentDevice, gSilentDevice)

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QLogging_getDebug(JNIEnv *env, jclass loggingClass, jint messageType){
    jobject result = nullptr;
#if !defined(QT_NO_DEBUG_OUTPUT)
    bool enabled = true;
    if (messageType != QtMsgType::QtFatalMsg) {
        if (QLoggingCategory *defaultCategory = QLoggingCategory::defaultCategory()) {
            enabled = defaultCategory->isEnabled(QtMsgType(messageType));
        }
    }
    QTJAMBI_TRY{
        if(enabled){
            int line = 0;
#if !defined (QT_NO_DEBUG)
            jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
            jint offset = 2;
            jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
            jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
            while(env->IsSameObject(declaringClass, loggingClass)){
                invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
                declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
            }
            jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
            line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
            jobject _data = qtjambi_cast<jobject>(env, QByteArray());
            QByteArray* data = qtjambi_cast<QByteArray*>(env, _data);
            jstring className = Java::Runtime::Class::getName(env, declaringClass);
            J2CStringBuffer methodBf(env, method);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            J2CStringBuffer classNameBf(env, className);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            data->append(methodBf.constData());
            data->append('\0');
            auto size = data->size();
            data->append(classNameBf.constData());
            const char* _method = data->constData();
            const char* _className = data->constData()+size;
#else
            const char* _method = nullptr;
            const char* _className = nullptr;
            Q_UNUSED(loggingClass)
#endif
            QMessageLogger logger(_className, line, _method);
            switch(messageType){
            case QtMsgType::QtWarningMsg:
                result = qtjambi_cast<jobject>(env, logger.warning());
                break;
            case QtMsgType::QtCriticalMsg:
                result = qtjambi_cast<jobject>(env, logger.critical());
                break;
            case QtMsgType::QtDebugMsg:
                result = qtjambi_cast<jobject>(env, logger.debug());
                break;
            case QtMsgType::QtInfoMsg:
                result = qtjambi_cast<jobject>(env, logger.info());
                break;
            default:
                break;
            }
#if !defined (QT_NO_DEBUG)
            if(result)
                Java::QtCore::QDebug::set___rcDevice(env, result, _data);
#endif
        }
        if(!result){
            result = qtjambi_cast<jobject>(env, QDebug(gSilentDevice()));
            Java::QtCore::QDebug::set_disabled(env, result, true);
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(category)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QLogging_getCDebug(JNIEnv *env, jclass loggingClass, jint messageType, QtJambiNativeID categoryId){
    jobject result = nullptr;
#if !defined(QT_NO_DEBUG_OUTPUT)
    QTJAMBI_TRY{
        const QLoggingCategory& category = qtjambi_cast<const QLoggingCategory&>(env, categoryId);
        if(messageType != QtMsgType::QtFatalMsg && category.isEnabled(QtMsgType(messageType))){
            int line = 0;
#if !defined (QT_NO_DEBUG)
            jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
            jint offset = 2;
            jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
            jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
            while(env->IsSameObject(declaringClass, loggingClass)){
                invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
                declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
            }
            line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
            jobject _data = qtjambi_cast<jobject>(env, QByteArray());
            QByteArray* data = qtjambi_cast<QByteArray*>(env, _data);
            jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
            jstring className = Java::Runtime::Class::getName(env, declaringClass);
            J2CStringBuffer methodBf(env, method);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            J2CStringBuffer classNameBf(env, className);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            data->append(methodBf.constData());
            data->append('\0');
            auto size = data->size();
            data->append(classNameBf.constData());
            const char* _method = data->constData();
            const char* _className = data->constData()+size;
#else
            const char* _method = nullptr;
            const char* _className = nullptr;
            Q_UNUSED(loggingClass)
#endif
            QMessageLogger logger(_className, line, _method, category.categoryName());
            switch(messageType){
            case QtMsgType::QtWarningMsg:
                result = qtjambi_cast<jobject>(env, logger.warning(category));
                break;
            case QtMsgType::QtCriticalMsg:
                result = qtjambi_cast<jobject>(env, logger.critical(category));
                break;
            case QtMsgType::QtDebugMsg:
                result = qtjambi_cast<jobject>(env, logger.debug(category));
                break;
            case QtMsgType::QtInfoMsg:
                result = qtjambi_cast<jobject>(env, logger.info(category));
                break;
            default:
                break;
            }
#if !defined (QT_NO_DEBUG)
            if(result)
                Java::QtCore::QDebug::set___rcDevice(env, result, _data);
#endif
        }
        if(!result){
            result = qtjambi_cast<jobject>(env, QDebug(gSilentDevice()));
            Java::QtCore::QDebug::set_disabled(env, result, true);
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(category)
#endif
    return result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_showCMessage(JNIEnv *env, jclass loggingClass, jint messageType, QtJambiNativeID categoryId, jstring message){
#if !defined(QT_NO_DEBUG_OUTPUT)
    QTJAMBI_TRY{
        const QLoggingCategory& category = qtjambi_cast<const QLoggingCategory&>(env, categoryId);
        if (messageType != QtMsgType::QtFatalMsg && !category.isEnabled(QtMsgType(messageType)))
            return;
        J2CStringBuffer _message(env, message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        int line = 0;
#if !defined (QT_NO_DEBUG)
        jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
        jint offset = 2;
        jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
        jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        while(env->IsSameObject(declaringClass, loggingClass)){
            invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
            declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        }
        jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
        line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
        jstring className = Java::Runtime::Class::getName(env, declaringClass);
        J2CStringBuffer _method(env, method);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        J2CStringBuffer _className(env, className);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
#else
        const char* _method = nullptr;
        const char* _className = nullptr;
        Q_UNUSED(loggingClass)
#endif
        QtJambiExceptionRaiser __exnRaiser;
        QMessageLogger logger(_className, line, _method, category.categoryName());
        switch(messageType){
        case QtMsgType::QtWarningMsg:
            logger.warning(category, "%s", _message.constData());
            break;
        case QtMsgType::QtCriticalMsg:
            logger.critical(category, "%s", _message.constData());
            break;
        case QtMsgType::QtDebugMsg:
            logger.debug(category, "%s", _message.constData());
            break;
        case QtMsgType::QtInfoMsg:
            logger.info(category, "%s", _message.constData());
            break;
        case QtMsgType::QtFatalMsg:
            logger.fatal("%s", _message.constData());
            break;
        }
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        __exnRaiser.raise(env);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(message)
    Q_UNUSED(category)
#endif
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_showMessageFromSupplier(JNIEnv *env, jclass loggingClass, jint messageType, jobject messageSupplier){
#if !defined(QT_NO_DEBUG_OUTPUT)
    if (messageType != QtMsgType::QtFatalMsg) {
        if (QLoggingCategory *defaultCategory = QLoggingCategory::defaultCategory()) {
            if (!defaultCategory->isEnabled(QtMsgType(messageType)))
                return;
        }
    }
    QTJAMBI_TRY{
        jstring message = Java::Runtime::Object::toString(env, Java::Runtime::Supplier::get(env, messageSupplier));
        J2CStringBuffer _message(env, message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        int line = 0;
#if !defined (QT_NO_DEBUG)
        jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
        jint offset = 2;
        jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
        jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        while(env->IsSameObject(declaringClass, loggingClass)){
            invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
            declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        }
        jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
        line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
        jstring className = Java::Runtime::Class::getName(env, declaringClass);
        J2CStringBuffer _method(env, method);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        J2CStringBuffer _className(env, className);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
#else
        const char* _method = nullptr;
        const char* _className = nullptr;
        Q_UNUSED(loggingClass)
#endif
        QtJambiExceptionRaiser __exnRaiser;
        QMessageLogger logger(_className, line, _method);
        switch(messageType){
        case QtMsgType::QtWarningMsg:
            logger.warning("%s", _message.constData());
            break;
        case QtMsgType::QtCriticalMsg:
            logger.critical("%s", _message.constData());
            break;
        case QtMsgType::QtDebugMsg:
            logger.debug("%s", _message.constData());
            break;
        case QtMsgType::QtInfoMsg:
            logger.info("%s", _message.constData());
            break;
        case QtMsgType::QtFatalMsg:
            logger.fatal("%s", _message.constData());
            break;
        }
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        __exnRaiser.raise(env);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(message)
    Q_UNUSED(category)
#endif
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_showMessage(JNIEnv *env, jclass loggingClass, jint messageType, jstring message){
#if !defined(QT_NO_DEBUG_OUTPUT)
    if (messageType != QtMsgType::QtFatalMsg) {
        if (QLoggingCategory *defaultCategory = QLoggingCategory::defaultCategory()) {
            if (!defaultCategory->isEnabled(QtMsgType(messageType)))
                return;
        }
    }
    QTJAMBI_TRY{
        J2CStringBuffer _message(env, message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        int line = 0;
#if !defined (QT_NO_DEBUG)
        jobject invocationInfoProvider = Java::QtJambi::ReflectionUtility::invocationInfoProvider(env);
        jint offset = 2;
        jobject invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, offset);
        jclass declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        while(env->IsSameObject(declaringClass, loggingClass)){
            invocationInfo = Java::Runtime::IntFunction::apply(env, invocationInfoProvider, ++offset);
            declaringClass = Java::QtJambi::InternalAccess$CallerContext::declaringClass(env, invocationInfo);
        }
        jstring method = Java::QtJambi::InternalAccess$CallerContext::methodName(env, invocationInfo);
        line = Java::QtJambi::InternalAccess$CallerContext::lineNumber(env, invocationInfo);
        J2CStringBuffer _method(env, method);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        jstring className = Java::Runtime::Class::getName(env, declaringClass);
        J2CStringBuffer _className(env, className);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
#else
        const char* _method = nullptr;
        const char* _className = nullptr;
        Q_UNUSED(loggingClass)
#endif
        QtJambiExceptionRaiser __exnRaiser;
        QMessageLogger logger(_className, line, _method);
        switch(messageType){
        case QtMsgType::QtWarningMsg:
            logger.warning("%s", _message.constData());
            break;
        case QtMsgType::QtCriticalMsg:
            logger.critical("%s", _message.constData());
            break;
        case QtMsgType::QtDebugMsg:
            logger.debug("%s", _message.constData());
            break;
        case QtMsgType::QtInfoMsg:
            logger.info("%s", _message.constData());
            break;
        case QtMsgType::QtFatalMsg:
            logger.fatal("%s", _message.constData());
            break;
        }
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        __exnRaiser.raise(env);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(env)
    Q_UNUSED(messageType)
    Q_UNUSED(message)
    Q_UNUSED(category)
#endif
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_qErrnoWarning(JNIEnv *env, jclass, jint code, jstring message){
    QTJAMBI_TRY{
        J2CStringBuffer _message(env, message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        qErrnoWarning(code, _message);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_qSetMessagePattern(JNIEnv *env, jclass, jstring _pattern){
    QTJAMBI_TRY{
        QString pattern = qtjambi_cast<QString>(env, _pattern);
        qSetMessagePattern(pattern);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_qFormatLogMessage(JNIEnv *env, jclass, jint type, jobject context, jstring str){
    QTJAMBI_TRY{
        QString _str = qtjambi_cast<QString>(env, str);
        const QMessageLogContext& _context = reinterpret_value_cast<QMessageLogContext>(reinterpret_cast<const void*>(context ? Java::QtCore::QMessageLogContext::__qt_directLink(env, context) : 0));
        qFormatLogMessage(QtMsgType(type), _context, _str);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

namespace Java{
namespace Runtime{
QTJAMBI_REPOSITORY_DECLARE_CLASS(Formatter,
                             QTJAMBI_REPOSITORY_DECLARE_STRING_METHOD(format))
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/util/logging,Formatter,
                                 QTJAMBI_REPOSITORY_DEFINE_METHOD(format,(Ljava/util/logging/LogRecord;)Ljava/lang/String;))
QTJAMBI_REPOSITORY_DECLARE_CLASS(LogRecord,
                                 QTJAMBI_REPOSITORY_DECLARE_STRING_METHOD(getSourceMethodName)
                                 QTJAMBI_REPOSITORY_DECLARE_STRING_METHOD(getSourceClassName))
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/util/logging,LogRecord,
                                 QTJAMBI_REPOSITORY_DEFINE_METHOD(getSourceMethodName,()Ljava/lang/String;)
                                 QTJAMBI_REPOSITORY_DEFINE_METHOD(getSourceClassName,()Ljava/lang/String;))
}
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLogging_00024Handler_log(JNIEnv *env, jclass, jint msgType, QtJambiNativeID loggingCategoryId, jobject formatter, jobject record){
    QLoggingCategory * loggingCategory;
    if(!!loggingCategoryId){
        loggingCategory = qtjambi_cast<QLoggingCategory*>(loggingCategoryId);
    }else{
        loggingCategory = QLoggingCategory::defaultCategory();
    }
    if (msgType != QtMsgType::QtFatalMsg) {
        if (loggingCategory) {
            if (!loggingCategory->isEnabled(QtMsgType(msgType)))
                return;
        }
    }
    J2CStringBuffer _className(env, Java::Runtime::LogRecord::getSourceClassName(env, record));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    J2CStringBuffer _method(env, Java::Runtime::LogRecord::getSourceMethodName(env, record));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    int line = 0;
    QMessageLogger logger(_className, line, _method);
    J2CStringBuffer _message(env, Java::Runtime::Formatter::format(env, formatter, record));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    switch(msgType){
    case QtMsgType::QtWarningMsg:
        logger.warning("%s", _message.constData());
        break;
    case QtMsgType::QtCriticalMsg:
        logger.critical("%s", _message.constData());
        break;
    case QtMsgType::QtDebugMsg:
        logger.debug("%s", _message.constData());
        break;
    case QtMsgType::QtInfoMsg:
        logger.info("%s", _message.constData());
        break;
    case QtMsgType::QtFatalMsg:
        logger.fatal("%s", _message.constData());
        break;
    }
}

// QByteArrayList::join()
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QByteArray_join__Ljava_util_Collection_2(JNIEnv *__jni_env, jclass, jobject list0){
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayList::join(const QByteArray & sep)")
    QTJAMBI_TRY{
        QtJambiScope __qtjambi_scope;
        const QByteArrayList&  __qt_list0 = qtjambi_cast<const QByteArrayList& >(__jni_env, __qtjambi_scope, list0);
        QByteArray __qt_return_value = __qt_list0.join();
        _result = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

// QByteArrayList::join(char sep)
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QByteArray_join__Ljava_util_Collection_2B
(JNIEnv *__jni_env,
 jclass,
 jobject list0,
 jbyte sep1)
{
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayList::join(const QByteArray & sep)")
    QTJAMBI_TRY{
        QtJambiScope __qtjambi_scope;
        const QByteArrayList&  __qt_list0 = qtjambi_cast<const QByteArrayList& >(__jni_env, __qtjambi_scope, list0);
        QByteArray __qt_return_value = __qt_list0.join(char(sep1));
        _result = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

// QByteArrayList::join(const QByteArray & sep)
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QByteArray_join__Ljava_util_Collection_2Lio_qt_core_QByteArray_2
    (JNIEnv *__jni_env, jclass, jobject list0, jobject sep1)
{
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayList::join(const QByteArray & sep)")
    QTJAMBI_TRY{
        QtJambiScope __qtjambi_scope;
        const QByteArrayList&  __qt_list0 = qtjambi_cast<const QByteArrayList& >(__jni_env, __qtjambi_scope, list0);
        const QByteArray&  __qt_sep1 = qtjambi_cast<QByteArray>(__jni_env, sep1);
        QByteArray __qt_return_value = __qt_list0.join(__qt_sep1);
        _result = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

#if QT_VERSION >= QT_VERSION_CHECK(6,3,0)
// QByteArrayList::join(const QByteArrayView & sep)
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QByteArray_join__Ljava_util_Collection_2Lio_qt_core_QByteArrayView_2
    (JNIEnv *__jni_env, jclass, jobject list0, jobject sep1)
{
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayList::join(const QByteArray & sep)")
    QTJAMBI_TRY{
        QtJambiScope __qtjambi_scope;
        const QByteArrayList&  __qt_list0 = qtjambi_cast<const QByteArrayList& >(__jni_env, __qtjambi_scope, list0);
        QByteArrayView  __qt_sep1 = qtjambi_cast<QByteArrayView>(__jni_env, sep1);
        QByteArray __qt_return_value = __qt_list0.join(__qt_sep1);
        _result = qtjambi_cast<jobject>(__jni_env, std::move(__qt_return_value));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}
#endif


extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QIODevice_fromBuffer(JNIEnv *env, jclass, jobject buffer){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        QIODevice* device = CoreAPI::newDirectAddressDevice(env, buffer);
        _result = qtjambi_cast<jobject>(env, device);
        QtJambiAPI::setJavaOwnershipForTopLevelObject(env, device);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QObject_isObjectsThread(JNIEnv * env, jclass, QtJambiNativeID __this_nativeId){
    jboolean _result{false};
    QTJAMBI_TRY{
        QObject *__qt_this = qtjambi_cast<QObject*>(__this_nativeId);
        Q_ASSERT(__qt_this);
        if(QThreadData* objectThreadData = QObjectPrivate::get(__qt_this)->threadData.loadRelaxed()){
            _result = objectThreadData->threadId.loadRelaxed() == QThread::currentThreadId();
        }else{
            _result = true;
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

// QObject::metaObject() const
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QObject_metaObject(JNIEnv * env, jclass, QtJambiNativeID __this_nativeId){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        QObject *__qt_this = qtjambi_cast<QObject*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        _result = qtjambi_cast<jobject>(env, __qt_this->metaObject());
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QObject_registerProperty(JNIEnv * env, jclass, QtJambiNativeID __object_nativeId, QtJambiNativeID __property_nativeId){
    QTJAMBI_TRY{
        CoreAPI::registerQProperty(env, __object_nativeId, __property_nativeId);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
extern "C" JNIEXPORT jint JNICALL Java_io_qt_core_Qt_00024partial_1ordering_unordered(JNIEnv *, jclass){
    return jint(QtPrivate::Uncomparable::Unordered);
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
QObject* qtjambi_findChild(JNIEnv *, const QObject *__qt_this, QAnyStringView aName, Qt::FindChildOptions options){
#else
QObject* qtjambi_findChild(JNIEnv *, const QObject *__qt_this, const QString& aName, Qt::FindChildOptions options){
#endif
    return qt_qFindChild_helper(__qt_this, aName, QObject::staticMetaObject, options);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
QObject* qtjambi_findChild(JNIEnv *env, const QObject *__qt_this, jclass type, QAnyStringView aName, Qt::FindChildOptions options){
#else
QObject* qtjambi_findChild(JNIEnv *env, const QObject *__qt_this, jclass type, const QString& aName, Qt::FindChildOptions options){
#endif
    const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
    QtJambiAPI::checkNullPointer(env, metaObject);
    return qt_qFindChild_helper(__qt_this, aName, *metaObject, options);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0)
QList<QObject*> qtjambi_findChildren(JNIEnv *, const QObject *__qt_this, Qt::FindChildOptions options){
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this,
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
                            QAnyStringView(),
#endif
                            QObject::staticMetaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}

QList<QObject*> qtjambi_findChildren(JNIEnv *env, const QObject *__qt_this, jclass type, Qt::FindChildOptions options){
    const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
    QtJambiAPI::checkNullPointer(env, metaObject);
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this,
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
                            QAnyStringView(),
#endif
                            *metaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
QObject* qtjambi_findChild(JNIEnv *, const QObject *__qt_this, Qt::FindChildOptions options){
    return qt_qFindChild_helper(__qt_this, {}, QObject::staticMetaObject, options);
}

QObject* qtjambi_findChild(JNIEnv *env, const QObject *__qt_this, jclass type, Qt::FindChildOptions options){
    const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
    QtJambiAPI::checkNullPointer(env, metaObject);
    return qt_qFindChild_helper(__qt_this, {}, *metaObject, options);
}
#endif

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
QList<QObject*> qtjambi_findChildren(JNIEnv *, const QObject *__qt_this, QAnyStringView aName, Qt::FindChildOptions options){
#else
QList<QObject*> qtjambi_findChildren(JNIEnv *, const QObject *__qt_this, const QString& aName, Qt::FindChildOptions options){
#endif
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this, aName, QObject::staticMetaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
QList<QObject*> qtjambi_findChildren(JNIEnv *env, const QObject *__qt_this, jclass type, QAnyStringView aName, Qt::FindChildOptions options){
#else
QList<QObject*> qtjambi_findChildren(JNIEnv *env, const QObject *__qt_this, jclass type, const QString& aName, Qt::FindChildOptions options){
#endif
    const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
    QtJambiAPI::checkNullPointer(env, metaObject);
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this, aName, *metaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}

QList<QObject*> qtjambi_findChildren(JNIEnv *, const QObject *__qt_this, const QRegularExpression& regexp, Qt::FindChildOptions options){
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this, regexp, QObject::staticMetaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}

QList<QObject*> qtjambi_findChildren(JNIEnv *env, const QObject *__qt_this, jclass type, const QRegularExpression& regexp, Qt::FindChildOptions options){
    const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
    QtJambiAPI::checkNullPointer(env, metaObject);
    QList<QObject *> list;
    qt_qFindChildren_helper(__qt_this, regexp, *metaObject, reinterpret_cast<QList<void*>*>(&list), options);
    return list;
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    typedef std::unique_ptr<QAbstractFileEngine> QAbstractFileEnginePointer;
#else
    typedef QAbstractFileEngine* QAbstractFileEnginePointer;
#endif

struct DefaultJniEnvironment : JniEnvironment{
    DefaultJniEnvironment(int capacity = 0) : JniEnvironment(false, capacity){}
};

class FileEngineHandler : public QAbstractFileEngineHandler{
    bool(&predicate)(const void*,const QString &);
    void(&deleter)(void*);
    void* data;
    FileEngineHandler(JNIEnv *env, jobject _factory, bool(&_predicate)(const void*,const QString &), void(&_deleter)(void*), void* _data)
        : predicate(_predicate),
          deleter(_deleter),
          data(_data)
    {
        Java::QtCore::Internal::QAbstractFileEngineHandler::registerFactory(env, jlong(this), _factory);
    }
    template<typename Predicate>
    static bool test(const void* data,const QString & fileName){
        return (*reinterpret_cast<const Predicate*>(data))(fileName);
    }
    template<typename Predicate>
    static void destroy(void* data){
        delete reinterpret_cast<Predicate*>(data);
    }
public:
    template<typename Predicate>
    FileEngineHandler(JNIEnv *env, jobject _factory, Predicate&& predicate)
        : FileEngineHandler(env, _factory,
                            FileEngineHandler::test<Predicate>,
                            FileEngineHandler::destroy<Predicate>,
                            new Predicate(std::move(predicate))
    )
    {
    }
    ~FileEngineHandler(){
        if(DefaultJniEnvironment env{100}){
            Java::QtCore::Internal::QAbstractFileEngineHandler::unregisterFactory(env, jlong(this));
        }
        deleter(data);
    }
    QAbstractFileEnginePointer create(const QString &fileName) const{
        if(predicate(data, fileName)){
            if(JniEnvironment env{100}){
                QTJAMBI_TRY{
                    if(jobject engine = Java::QtCore::Internal::QAbstractFileEngineHandler::createByFactory(env, jlong(this), qtjambi_cast<jstring>(env, fileName))){
                        QtJambiAPI::setCppOwnership(env, engine);
                        return QAbstractFileEnginePointer(qtjambi_cast<QAbstractFileEngine*>(env, engine));
                    }
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return QAbstractFileEnginePointer(nullptr);
        }
        return QAbstractFileEnginePointer(nullptr);
    }
};

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_internal_QAbstractFileEngineHandler_fromFileNameTestString
    (JNIEnv *env, jclass, jobject _factory, int stringComparisonType, jint caseSensitivity, jstring _strg)
{
    jobject result{nullptr};
    QTJAMBI_TRY{
        QAbstractFileEngineHandler* handler;
        switch(StringComparison(stringComparisonType)){
        case StringComparison::Equal:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)==0;
                                            });
            break;
        case StringComparison::NotEqual:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)!=0;
                                            });
            break;
        case StringComparison::LessThan:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)<0;
                                            });
            break;
        case StringComparison::LessThanOrEqual:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)<=0;
                                            });
            break;
        case StringComparison::GreaterThan:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)>0;
                                            });
            break;
        case StringComparison::GreaterThanOrEqual:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.compare(strg, caseSensitivity)>=0;
                                            });
            break;
        case StringComparison::Contains:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.contains(strg, caseSensitivity);
                                            });
            break;
        case StringComparison::ContainsNot:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return !fileName.contains(strg, caseSensitivity);
                                            });
            break;
        case StringComparison::StartsWith:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.startsWith(strg, caseSensitivity);
                                            });
            break;
        case StringComparison::StartsNotWith:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return !fileName.startsWith(strg, caseSensitivity);
                                            });
            break;
        case StringComparison::EndsWith:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return fileName.endsWith(strg, caseSensitivity);
                                            });
            break;
        case StringComparison::EndsNotWith:
            handler = new FileEngineHandler(env, _factory,
                                            [caseSensitivity = Qt::CaseSensitivity(caseSensitivity), strg = qtjambi_cast<QString>(env, _strg)](const QString &fileName) -> bool {
                                                return !fileName.endsWith(strg, caseSensitivity);
                                            });
            break;
        default: return nullptr;
        }
        result = qtjambi_cast<jobject>(env, handler);
        QtJambiAPI::setCppOwnership(env, result);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_internal_QAbstractFileEngineHandler_fromFileNameTestRegexp
    (JNIEnv *env, jclass, jobject _factory, QtJambiNativeID _regexp, jlong _offset, jint _matchType, jint _matchOptions)
{
    jobject result{nullptr};
    QTJAMBI_TRY{
        QAbstractFileEngineHandler* handler = new FileEngineHandler(env, _factory,
                                                                    [regexp = qtjambi_cast<QRegularExpression>(_regexp),
                                                                     offset = qsizetype(_offset),
                                                                     matchType = QRegularExpression::MatchType(_matchType),
                                                                     matchOptions = QRegularExpression::MatchOptions(_matchOptions)](const QString &fileName) -> bool {
                                                                        return regexp.match(fileName, offset, matchType, matchOptions).hasMatch();
                                                                    });
        result = qtjambi_cast<jobject>(env, handler);
        QtJambiAPI::setCppOwnership(env, result);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

class SelectiveEventFilter : public QObject{
    QObject* m_eventFilter;
    bool(&predicate)(const void*,QObject *, QEvent *);
    void(&deleter)(void*);
    void* data;
    SelectiveEventFilter(QObject* _eventFilter, bool(&_predicate)(const void*,QObject *, QEvent *), void(&_deleter)(void*), void* _data)
        : QObject(_eventFilter->parent()),
        m_eventFilter(_eventFilter),
        predicate(_predicate),
        deleter(_deleter),
        data(_data)
    {
        m_eventFilter->setParent(this);
    }
    template<typename Predicate>
    static bool test(const void* data,QObject *watched, QEvent *event){
        return (*reinterpret_cast<const Predicate*>(data))(watched, event);
    }
    template<typename Predicate>
    static void destroy(void* data){
        delete reinterpret_cast<Predicate*>(data);
    }
public:
    template<typename Predicate>
    SelectiveEventFilter(QObject* _eventFilter, Predicate&& predicate)
        : SelectiveEventFilter(_eventFilter, SelectiveEventFilter::test<Predicate>,
                               SelectiveEventFilter::destroy<Predicate>,
                               new Predicate(std::move(predicate)))
    {
    }
    ~SelectiveEventFilter(){
        deleter(data);
    }
    bool eventFilter(QObject *watched, QEvent *event) final override{
        if(predicate(data, watched, event)){
            return m_eventFilter->eventFilter(watched, event);
        }
        return false;
    }
};

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QCoreApplication_asSelectiveEventFilterEventTypes
    (JNIEnv *env, jclass, QtJambiNativeID objectId, jobject firstType, jobjectArray types)
{
    try{
        QObject* eventFilter = qtjambi_cast<QObject*>(objectId);
        QtJambiAPI::checkThread(env, eventFilter);
        QSet<QEvent::Type> typeSet;
        typeSet.insert(qtjambi_cast<QEvent::Type>(env, firstType));
        for(jsize i=0, l = types ? env->GetArrayLength(types) : 0; i<l; ++i){
            typeSet.insert(qtjambi_cast<QEvent::Type>(env, env->GetObjectArrayElement(types, i)));
        }
        eventFilter = new SelectiveEventFilter(eventFilter, [typeSet = std::move(typeSet)](QObject *, QEvent *event){
            return typeSet.contains(event->type());
        });
        jobject result = qtjambi_cast<jobject>(env, eventFilter);
        QtJambiAPI::setJavaOwnershipForTopLevelObject(env, eventFilter);
        return result;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QCoreApplication_asSelectiveEventFilterObjectNames
    (JNIEnv *env, jclass, QtJambiNativeID objectId, jint stringComparisonType, jint caseSensitivity, jstring objectName, jobjectArray objectNames)
{
    try{
        QObject* eventFilter = qtjambi_cast<QObject*>(objectId);
        QtJambiAPI::checkThread(env, eventFilter);
        QList<QString> objectNameList;
        objectNameList << qtjambi_cast<QString>(env, objectName);
        for(jsize i=0, l = objectNames ? env->GetArrayLength(objectNames) : 0; i<l; ++i){
            objectNameList << qtjambi_cast<QString>(env, env->GetObjectArrayElement(objectNames, i));
        }
        switch(StringComparison(stringComparisonType)){
        case StringComparison::Equal:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)==0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::NotEqual:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)!=0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::LessThan:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)<0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::GreaterThan:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)>0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::LessThanOrEqual:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)<=0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::GreaterThanOrEqual:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.compare(objectName, caseSensitivity)>=0)
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::Contains:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.contains(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::ContainsNot:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(!watchedObjectName.contains(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::StartsWith:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.startsWith(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::StartsNotWith:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(!watchedObjectName.startsWith(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::EndsWith:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(watchedObjectName.endsWith(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        case StringComparison::EndsNotWith:
            eventFilter = new SelectiveEventFilter(eventFilter, [caseSensitivity = Qt::CaseSensitivity(caseSensitivity),
                                                                 objectNameList = std::move(objectNameList)](QObject *watched, QEvent *){
                QString watchedObjectName = watched->objectName();
                for(const QString& objectName : objectNameList){
                    if(!watchedObjectName.endsWith(objectName, caseSensitivity))
                        return true;
                }
                return false;
            });
            break;
        default:
            eventFilter = nullptr;
            break;
        }
        jobject result = qtjambi_cast<jobject>(env, eventFilter);
        QtJambiAPI::setJavaOwnershipForTopLevelObject(env, eventFilter);
        return result;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QCoreApplication_asSelectiveEventFilterMetaObjects
    (JNIEnv *env, jclass, QtJambiNativeID objectId, jobject firstMetaObject, jobjectArray metaObjects)
{
    try{
        QObject* eventFilter = qtjambi_cast<QObject*>(objectId);
        QtJambiAPI::checkThread(env, eventFilter);
        QList<const QMetaObject*> metaObjectList;
        metaObjectList << &qtjambi_cast<const QMetaObject&>(env, firstMetaObject);
        for(jsize i=0, l = metaObjects ? env->GetArrayLength(metaObjects) : 0; i<l; ++i){
            metaObjectList << &qtjambi_cast<const QMetaObject&>(env, env->GetObjectArrayElement(metaObjects, i));
        }
        eventFilter = new SelectiveEventFilter(eventFilter, [metaObjectList = std::move(metaObjectList)](QObject *watched, QEvent *){
            const QMetaObject* watchedMetaObject = watched->metaObject();
            for(const QMetaObject* metaObject : metaObjectList){
                if(watchedMetaObject->inherits(metaObject))
                    return true;
            }
            return false;
        });
        jobject result = qtjambi_cast<jobject>(env, eventFilter);
        QtJambiAPI::setJavaOwnershipForTopLevelObject(env, eventFilter);
        return result;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QCoreApplication_asSelectiveEventFilterObjectNameMatches
    (JNIEnv *env, jclass, QtJambiNativeID objectId, QtJambiNativeID regexpId, jlong _offset, jint _matchType, jint _matchOptions)
{
    try{
        QObject* eventFilter = qtjambi_cast<QObject*>(objectId);
        QtJambiAPI::checkThread(env, eventFilter);
        eventFilter = new SelectiveEventFilter(eventFilter, [regexp = qtjambi_cast<QRegularExpression>(regexpId),
                                                             offset = qsizetype(_offset),
                                                             matchType = QRegularExpression::MatchType(_matchType),
                                                             matchOptions = QRegularExpression::MatchOptions(_matchOptions)](QObject *watched, QEvent *){
            QString objectName = watched->objectName();
            if(regexp.match(objectName, offset, matchType, matchOptions).hasMatch())
                return true;
            return false;
        });
        jobject result = qtjambi_cast<jobject>(env, eventFilter);
        QtJambiAPI::setJavaOwnershipForTopLevelObject(env, eventFilter);
        return result;
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QThread_isCurrentThread(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jboolean _result{false};
    QTJAMBI_TRY{
        QThread* __qt_this = qtjambi_cast<QThread*>(thread_nid);
        Q_ASSERT(__qt_this);
        _result = QThread::currentThreadId() == QThreadData::get2(__qt_this)->threadId.loadRelaxed();
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}
#endif

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QThread_findJavaThread(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = ThreadAPI::findJThreadForQThread(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QThread_getThreadGroup(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = ThreadAPI::getThreadGroup(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QThread_setUncaughtExceptionHandler(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid, jobject handler){
    QTJAMBI_TRY{
        ThreadAPI::setUncaughtExceptionHandler(__jni_env, thread_nid, handler);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QThread_getUncaughtExceptionHandler(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = ThreadAPI::getUncaughtExceptionHandler(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QThread_setContextClassLoader(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid, jobject cl){
    QTJAMBI_TRY{
        ThreadAPI::setContextClassLoader(__jni_env, thread_nid, cl);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QThread_getContextClassLoader(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = ThreadAPI::getContextClassLoader(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}


extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QThread_setName(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid, jstring name){
    QTJAMBI_TRY{
        ThreadAPI::setName(__jni_env, thread_nid, name);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QThread_getName(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = ThreadAPI::getName(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QThread_setDaemon(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid, jboolean daemon){
    QTJAMBI_TRY{
        ThreadAPI::setDaemon(__jni_env, thread_nid, daemon);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QThread_isDaemon(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid){
    jboolean _result{false};
    QTJAMBI_TRY{
        _result = ThreadAPI::isDaemon(__jni_env, thread_nid);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QThread_initializeQThread(JNIEnv *__jni_env, jclass, QtJambiNativeID thread_nid, jobject group){
    QTJAMBI_TRY{
        ThreadAPI::initializeThread(__jni_env, thread_nid, group);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QtJambi_1LibraryUtilities_initializeCurrentThread(JNIEnv *env, jclass){
    QTJAMBI_TRY{
        const QMessageLogContext context;
        (void)qtjambi_cast<jobject>(env, &context);
        ThreadAPI::initializeCurrentThread(env);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

// QStaticPlugin::instance()
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QStaticPlugin_instance(JNIEnv *__jni_env, jclass, QtJambiNativeID __this_nativeId){
    jobject _result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QStaticPlugin::instance()")
    QTJAMBI_TRY{
        const QStaticPlugin &__qt_this = qtjambi_cast<QStaticPlugin&>(__jni_env, __this_nativeId);
        _result = qtjambi_cast<jobject>(__jni_env, __qt_this.instance());
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jclass JNICALL Java_io_qt_core_QMetaType_javaType__I(JNIEnv *env, jclass, jint id){
    try{
        return CoreAPI::getClassForMetaType(env, QMetaType(id));
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
        return nullptr;
    }
}

extern "C" JNIEXPORT jclass JNICALL Java_io_qt_core_QMetaType_javaType__J(JNIEnv *env, jclass, QtJambiNativeID __this_nativeId){
    try{
        QMetaType *__qt_this = qtjambi_cast<QMetaType*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(env, __qt_this);
        return CoreAPI::getClassForMetaType(env, *__qt_this);
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
        return nullptr;
    }
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaType_00024GenericValue_buffer(JNIEnv *__jni_env, jclass, QtJambiNativeID __this_nativeId, jint type0){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        if(void* ptr = QtJambiAPI::fromNativeId(__this_nativeId)){
            jlong size = QMetaType::sizeOf(type0);
            if(size>0){
                _result = DataJBuffer(__jni_env, ptr, size).take();
                QtJambiAPI::registerDependency(__jni_env, _result, __this_nativeId);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaType_00024GenericValue_clone(JNIEnv *__jni_env, jclass, QtJambiNativeID __this_nativeId, jint type0){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        QMetaType type(type0);
        if(!type.isCopyConstructible())
            JavaException::raiseQNoImplementationException(__jni_env, QStringLiteral(u"Unable to clone value of type %1").arg(type.name()) QTJAMBI_STACKTRACEINFO );
        if(void* ptr = QtJambiAPI::fromNativeId(__this_nativeId)){
            void* _ptr = type.create(ptr);
            _result = QtJambiAPI::convertNativeToJavaOwnedObjectAsWrapper(__jni_env, _ptr, Java::QtCore::QMetaType$GenericValue::getClass(__jni_env));
            if(_result){
                Java::QtCore::QMetaType$GenericValue::set_type(__jni_env, _result, type0);
            }else{
                type.destroy(_ptr);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_toReflected(JNIEnv * env, jobject _this){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::convertMetaMethodToReflected(env, _this);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_parameterClassTypes_1native(JNIEnv * env, jobject _this){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::getMetaMethodParameterClassTypes(env, _this);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_returnClassType_1native(JNIEnv * env, jobject _this){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::getMetaMethodReturnClassType(env, _this);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_invoke(JNIEnv * env, jclass, QtJambiNativeID _this, QtJambiNativeID object, jint connection, jobjectArray args){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::invokeMetaMethod(env, _this, object, connection, args);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_invokeOnGadget(JNIEnv * env, jclass, QtJambiNativeID native_id, jobject object, jobjectArray args){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::invokeMetaMethodOnGadget(env, native_id, object, args);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QMetaProperty_resetOnGadget(JNIEnv *env, jobject _this, jobject gadget){
    jboolean _result{false};
    QTJAMBI_TRY{
        _result = CoreAPI::resetMetaPropertyOnGadget(env, _this, gadget);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaProperty_readOnGadget(JNIEnv *env, jobject _this, jobject gadget){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::readMetaPropertyOnGadget(env, _this, gadget);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QMetaProperty_writeOnGadget(JNIEnv *env, jobject _this, jobject gadget, jobject value){
    jboolean _result{false};
    QTJAMBI_TRY{
        _result = CoreAPI::writeMetaPropertyOnGadget(env, _this, gadget, value);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jclass JNICALL Java_io_qt_core_QMetaProperty_classType_1native(JNIEnv *env, jobject _this){
    jclass _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::getMetaPropertyClassType(env, _this);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaEnum_resolveEntry(JNIEnv * env, jclass, jclass enumClass, jlong value, jbyte bitSize){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        switch ( bitSize ) {
        case 1:  _result = CoreAPI::convertEnumToJavaObject(env, qint8(value), enumClass); break;
        case 2:  _result = CoreAPI::convertEnumToJavaObject(env, qint16(value), enumClass); break;
        case 8:  _result = CoreAPI::convertEnumToJavaObject(env, qint64(value), enumClass); break;
        default: _result = CoreAPI::convertEnumToJavaObject(env, qint32(value), enumClass); break;
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaEnum_flags(JNIEnv * env, jclass, jclass flagsClass, jint value){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::convertQFlagsToJavaObject(env, value, flagsClass);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaEnum_longFlags(JNIEnv * env, jclass, jclass flagsClass, jlong value){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::convertQFlagsToJavaObject(env, value, flagsClass);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_methodFromMethod(JNIEnv * env, jclass, jlong metaObjectPointer, jobjectArray ok){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::convertReflectedMethodToMeta(env, metaObjectPointer, ok);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_properties(JNIEnv *env, jclass, jlong metaObjectPointer){
    jobject _result{nullptr};
    QTJAMBI_TRY{
        QList<QMetaProperty> propertyList;
        if(metaObjectPointer){
            const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
            int count = metaObject->propertyCount();
            propertyList.resize(count);
            for (int i=0; i<count; ++i) {
                propertyList[i] = metaObject->property(i);
            }
        }
        _result = qtjambi_cast<jobject>(env, propertyList);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

bool method_is_valid(const QMetaMethod& method){
    static const QSet<QMetaMethod> forbidddenMethods = []() -> QSet<QMetaMethod> {
            QSet<QMetaMethod> methods;
            int idx;
            //idx = QObject::staticMetaObject.indexOfMethod("destroyed(QObject*)");
            //if(idx>=0)
            //    methods.insert(QObject::staticMetaObject.method(idx));
            //idx = QObject::staticMetaObject.indexOfMethod("destroyed()");
            //if(idx>=0)
            //    methods.insert(QObject::staticMetaObject.method(idx));
            //idx = QObject::staticMetaObject.indexOfMethod("deleteLater()");
            //if(idx>=0)
            //    methods.insert(QObject::staticMetaObject.method(idx));
            idx = QObject::staticMetaObject.indexOfMethod("_q_reregisterTimers(void*)");
            if(idx>=0)
                methods.insert(QObject::staticMetaObject.method(idx));
            return methods;
        }();
    return method.isValid() && !forbidddenMethods.contains(method);
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_connect
    (JNIEnv *env, jclass, jobject _sender, jstring signalName, jobject _receiver, jstring slotName, jbyte connectionType)
{
    jobject result = nullptr;
    QTJAMBI_TRY{
        QMetaObject::Connection connection;
        QObject *sender = QtJambiAPI::convertJavaObjectToQObject(env, _sender);
        QObject *receiver = QtJambiAPI::convertJavaObjectToQObject(env, _receiver);
        if(sender && receiver){
            QByteArray normalizedSignal = QMetaObject::normalizedSignature(qPrintable(qtjambi_cast<QString>(env, signalName)));
            QByteArray normalizedSlot = QMetaObject::normalizedSignature(qPrintable(qtjambi_cast<QString>(env, slotName)));
            QMetaMethod signalMethod = sender->metaObject()->method(sender->metaObject()->indexOfMethod(normalizedSignal.constData()));
            QMetaMethod slotMethod = receiver->metaObject()->method(receiver->metaObject()->indexOfMethod(normalizedSlot.constData()));
            if(!signalMethod.isValid()){
                for(int i=0; i<sender->metaObject()->methodCount(); ++i){
                    QMetaMethod method = sender->metaObject()->method(i);
                    if(const QHash<int,const char*>* _renamedMethods = CoreAPI::renamedMethods(method.enclosingMetaObject())){
                        if(const char* newName = _renamedMethods->value(method.methodIndex(), nullptr)){
                            QByteArray methodSignature = method.methodSignature();
                            auto idxFirstParen = methodSignature.indexOf('(');
                            if(idxFirstParen>=0){
                                methodSignature = methodSignature.remove(0, idxFirstParen + 1);
                            }
                            methodSignature.prepend(newName);
                            if(normalizedSignal==methodSignature){
                                signalMethod = method;
                                break;
                            }
                        }
                    }
                }
            }
            if(!slotMethod.isValid()){
                for(int i=0; i<receiver->metaObject()->methodCount(); ++i){
                    QMetaMethod method = receiver->metaObject()->method(i);
                    if(const QHash<int,const char*>* _renamedMethods = CoreAPI::renamedMethods(method.enclosingMetaObject())){
                        if(const char* newName = _renamedMethods->value(method.methodIndex(), nullptr)){
                            QByteArray methodSignature = method.methodSignature();
                            auto idxFirstParen = methodSignature.indexOf('(');
                            if(idxFirstParen>=0){
                                methodSignature = methodSignature.remove(0, idxFirstParen + 1);
                            }
                            methodSignature.prepend(newName);
                            if(normalizedSlot==methodSignature){
                                slotMethod = method;
                                break;
                            }
                        }
                    }
                }
            }
            if(method_is_valid(signalMethod) && method_is_valid(slotMethod)){
                connection = QObject::connect(sender, signalMethod, receiver, slotMethod, Qt::ConnectionType(connectionType));
            }
        }
        result = qtjambi_cast<jobject>(env, std::move(connection));
        QtJambiAPI::setJavaOwnership(env, result);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_connectMethods
    (JNIEnv *env, jclass, jobject _sender, jint signalIdx, jlong signalEnclosingMetaObjectPointer, jobject _receiver, jint slotIdx, jlong receiverEnclosingMetaObjectPointer, jbyte connectionType)
{
    jobject result = nullptr;
    QTJAMBI_TRY{
        QMetaObject::Connection connection;
        QObject *sender = QtJambiAPI::convertJavaObjectToQObject(env, _sender);
        QObject *receiver = QtJambiAPI::convertJavaObjectToQObject(env, _receiver);
        const QMetaObject *signalEnclosingMetaObject = reinterpret_cast<const QMetaObject *>(signalEnclosingMetaObjectPointer);
        const QMetaObject *receiverEnclosingMetaObject = reinterpret_cast<const QMetaObject *>(receiverEnclosingMetaObjectPointer);
        if(signalEnclosingMetaObject && receiverEnclosingMetaObjectPointer && sender && receiver){
            QMetaMethod signalMethod = signalEnclosingMetaObject->method(signalIdx);
            QMetaMethod slotMethod = receiverEnclosingMetaObject->method(slotIdx);
            if(method_is_valid(signalMethod) && method_is_valid(slotMethod)){
                connection = QObject::connect(sender, signalMethod, receiver, slotMethod, Qt::ConnectionType(connectionType));
            }
        }
        result = qtjambi_cast<jobject>(env, std::move(connection));
        QtJambiAPI::setJavaOwnership(env, result);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}



extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QMetaObject_disconnect
    (JNIEnv *env, jclass, jobject _sender, jstring signalName, jobject _receiver, jstring slotName)
{
    bool result = false;
    QTJAMBI_TRY{
        QObject *sender = QtJambiAPI::convertJavaObjectToQObject(env, _sender);
        if(sender){
            QObject *receiver = QtJambiAPI::convertJavaObjectToQObject(env, _receiver);
            QString qsignalName = qtjambi_cast<QString>(env, signalName);
            QString qslotName = qtjambi_cast<QString>(env, slotName);
            QByteArray normalizedSignal = QMetaObject::normalizedSignature(qPrintable(qsignalName));
            QByteArray normalizedSlot = QMetaObject::normalizedSignature(qPrintable(qslotName));
            QMetaMethod signalMethod;
            if(!normalizedSignal.isEmpty()){
                signalMethod = sender->metaObject()->method(sender->metaObject()->indexOfMethod(normalizedSignal.constData()));
                if(!signalMethod.isValid()){
                    for(int i=0; i<sender->metaObject()->methodCount(); ++i){
                        QMetaMethod method = sender->metaObject()->method(i);
                        if(const QHash<int,const char*>* _renamedMethods = CoreAPI::renamedMethods(method.enclosingMetaObject())){
                            if(const char* newName = _renamedMethods->value(method.methodIndex(), nullptr)){
                                QByteArray methodSignature = method.methodSignature();
                                auto idxFirstParen = methodSignature.indexOf('(');
                                if(idxFirstParen>=0){
                                    methodSignature = methodSignature.remove(0, idxFirstParen + 1);
                                }
                                methodSignature.prepend(newName);
                                if(normalizedSignal==methodSignature){
                                    signalMethod = method;
                                    normalizedSignal = methodSignature;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            QMetaMethod slotMethod;
            if(receiver){
                slotMethod = receiver->metaObject()->method(receiver->metaObject()->indexOfMethod(normalizedSlot.constData()));
                if(!slotMethod.isValid()){
                    for(int i=0; i<receiver->metaObject()->methodCount(); ++i){
                        QMetaMethod method = receiver->metaObject()->method(i);
                        if(const QHash<int,const char*>* _renamedMethods = CoreAPI::renamedMethods(method.enclosingMetaObject())){
                            if(const char* newName = _renamedMethods->value(method.methodIndex(), nullptr)){
                                QByteArray methodSignature = method.methodSignature();
                                auto idxFirstParen = methodSignature.indexOf('(');
                                if(idxFirstParen>=0){
                                    methodSignature = methodSignature.remove(0, idxFirstParen + 1);
                                }
                                methodSignature.prepend(newName);
                                if(normalizedSlot==methodSignature){
                                    slotMethod = method;
                                    normalizedSlot = methodSignature;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if((!signalMethod.isValid() || method_is_valid(signalMethod))
                    && (!slotMethod.isValid() ||method_is_valid(slotMethod))){
                result = QObject::disconnect(sender, signalMethod, receiver, slotMethod);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QMetaObject_disconnectMethods
    (JNIEnv *env, jclass, jobject _sender, jint signalIdx, jlong signalEnclosingMetaObjectPointer, jobject _receiver, jint slotIdx, jlong receiverEnclosingMetaObjectPointer)
{
    bool result = false;
    QTJAMBI_TRY{
        QObject *sender = QtJambiAPI::convertJavaObjectToQObject(env, _sender);
        if(sender){
            QObject *receiver = QtJambiAPI::convertJavaObjectToQObject(env, _receiver);
            const QMetaObject *signalEnclosingMetaObject = reinterpret_cast<const QMetaObject *>(signalEnclosingMetaObjectPointer);
            const QMetaObject *receiverEnclosingMetaObject = reinterpret_cast<const QMetaObject *>(receiverEnclosingMetaObjectPointer);
            QMetaMethod signalMethod;
            QMetaMethod slotMethod;
            if(signalEnclosingMetaObject && signalIdx>=0){
                signalMethod = signalEnclosingMetaObject->method(signalIdx);
            }
            if(receiverEnclosingMetaObject && slotIdx>=0){
                slotMethod = receiverEnclosingMetaObject->method(slotIdx);
            }
            if((!signalMethod.isValid() || method_is_valid(signalMethod))
                    && (!slotMethod.isValid() ||method_is_valid(slotMethod))){
                result = QObject::disconnect(sender, signalMethod, receiver, slotMethod);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_findEnumForFlags(JNIEnv * __jni_env, jclass, jlong metaObjectPointer, jint enumeratorIndex){
    jobject result = nullptr;
    QTJAMBI_TRY{
        const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
        QMetaEnum enumerator = metaObject->enumerator(enumeratorIndex);
        QStringList keys;
        for (int i=0;i<enumerator.keyCount();++i) {
            keys << QLatin1String(enumerator.key(i));
        }
        for(int e=0; e<metaObject->enumeratorCount(); ++e){
            if(e!=enumeratorIndex){
                QMetaEnum enm = metaObject->enumerator(enumeratorIndex);
                if(!enm.isFlag()){
                    QStringList keys2;
                    for (int i=0;i<enm.keyCount();++i) {
                        keys2 << QLatin1String(enm.key(i));
                    }
                    if(keys==keys2){
                        result = qtjambi_cast<jobject>(__jni_env, enumerator);
                        break;
                    }
                }
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_invokeMethodByIndex
 (JNIEnv * env, jclass, jlong metaObjectPointer, jint index, QtJambiNativeID qobject_id, jint connection, jobjectArray args)
{
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::invokeMetaMethod(env, metaObjectPointer, index, qobject_id, connection, args);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_method(JNIEnv * env, jclass, jlong metaObjectPointer, jstring normalizedSignature){
    jobject result = nullptr;
    QTJAMBI_TRY{
        Q_ASSERT(metaObjectPointer!=0);
        QString sig = qtjambi_cast<QString>(env, normalizedSignature);
        const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
        QMetaMethod method = CoreAPI::findMetaMethod(metaObject, sig);
        result = qtjambi_cast<jobject>(env, std::move(method));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_methods(JNIEnv * env, jclass, jlong metaObjectPointer){
    jobject result = nullptr;
    QTJAMBI_TRY{
        env->EnsureLocalCapacity(500);
        QList<QMetaMethod> methods;
        if(metaObjectPointer){
            const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
            const int methodCount = metaObject->methodCount();
            methods.resize(methodCount);
            for(int i=0; i<methodCount; ++i){
                methods[i] = metaObject->method(i);
            }
        }
        result = qtjambi_cast<jobject>(env, std::move(methods));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_constructors(JNIEnv * env, jclass, jlong metaObjectPointer){
    jobject result = nullptr;
    QTJAMBI_TRY{
        env->EnsureLocalCapacity(100);
        QList<QMetaMethod> methods;
        Q_ASSERT(metaObjectPointer!=0);
        const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
        int count = metaObject->constructorCount();
        methods.resize(count);
        for(int i=0; i<count; ++i){
            methods[i] = metaObject->constructor(i);
        }
        result = qtjambi_cast<jobject>(env, std::move(methods));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_enumerators(JNIEnv * env, jclass, jlong metaObjectPointer){
    jobject result = nullptr;
    QTJAMBI_TRY{
        QList<QMetaEnum> javaEnums;
        if(metaObjectPointer){
            const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
            int count = metaObject->enumeratorCount();
            javaEnums.resize(count);
            for (int i=0; i<count; ++i) {
                javaEnums[i] = metaObject->enumerator(i);
            }
        }
        result = qtjambi_cast<jobject>(env, std::move(javaEnums));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_forType(JNIEnv * env, jclass, jclass type){
    jobject result = nullptr;
    QTJAMBI_TRY{
        const QMetaObject *metaObject = CoreAPI::metaObjectForClass(env, type);
        result = qtjambi_cast<jobject>(env, metaObject);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jclass JNICALL Java_io_qt_core_QMetaObject_type(JNIEnv * env, jclass, jlong metaObjectPointer){
    jclass result = nullptr;
    QTJAMBI_TRY{
        if(metaObjectPointer){
            const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
            result = CoreAPI::getMetaObjectJavaType(env, metaObject);
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jclass JNICALL Java_io_qt_core_QMetaObject_exactType(JNIEnv * env, jclass, jlong metaObjectPointer){
    jclass result = nullptr;
    QTJAMBI_TRY{
        if(metaObjectPointer){
            const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer);
            result = CoreAPI::getMetaObjectJavaType(env, metaObject, true);
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_cast(JNIEnv *env, jclass, jobject object, jclass targetType){
    jobject result = nullptr;
    QTJAMBI_TRY{
        result = CoreAPI::metaObjectCast(env, object, targetType);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_newInstanceImpl(JNIEnv * env, jclass, QtJambiNativeID constructor, jobjectArray args){
    jobject result = nullptr;
    QTJAMBI_TRY{
        result = CoreAPI::newInstanceForMetaObject(env, constructor, args);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

#if QT_VERSION >= QT_VERSION_CHECK(6,11,0)
#define SEMAPHORE QLatch
#else
#define SEMAPHORE QSemaphore
#endif

class JavaMetaCallEvent : public QAbstractMetaCallEvent{
public:
    JavaMetaCallEvent(JNIEnv * env, jobject runnable, SEMAPHORE *semaphore = nullptr);
    ~JavaMetaCallEvent() override;
    void placeMetaCall(QObject *object) override;
private:
    JObjectWrapper m_runnable;
};

JavaMetaCallEvent::JavaMetaCallEvent(JNIEnv * env, jobject runnable, SEMAPHORE *semaphore)
    : QAbstractMetaCallEvent(nullptr, -1, semaphore),
      m_runnable(env, runnable){}
JavaMetaCallEvent::~JavaMetaCallEvent() {}

void JavaMetaCallEvent::placeMetaCall(QObject *){
    if(JniEnvironment env{100}){
        QTJAMBI_TRY{
            Java::Runtime::Runnable::run(env, m_runnable);
        }QTJAMBI_CATCH(const JavaException& exn){
            exn.report(env);
        }QTJAMBI_TRY_END
    }
}


extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QMetaObject_invokeMethod(JNIEnv * env, jclass, QtJambiNativeID context1, jobject runnable, jboolean blocking){
    QTJAMBI_TRY{
        QObject *context = qtjambi_cast<QObject*>(context1);
        QtJambiAPI::checkNullPointer(env, context);
        if(blocking){
#if QT_VERSION >= QT_VERSION_CHECK(6,11,0)
            SEMAPHORE semaphore(1);
            QCoreApplication::postEvent(context, new JavaMetaCallEvent(env, runnable, &semaphore));
            semaphore.wait();
#else
            SEMAPHORE semaphore;
            QCoreApplication::postEvent(context, new JavaMetaCallEvent(env, runnable, &semaphore));
            semaphore.acquire();
#endif
        }else{
            QCoreApplication::postEvent(context, new JavaMetaCallEvent(env, runnable));
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QFuture_futureInterface(JNIEnv *__jni_env, jobject, QtJambiNativeID __this_nativeId){
    jobject result = nullptr;
    QTJAMBI_TRY{
        QFuture<QVariant> *__qt_this = qtjambi_cast<QFuture<QVariant>*>(__this_nativeId);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        result = qtjambi_cast<jobject>(__jni_env, reinterpret_cast<QFutureInterface<QVariant>*>(__qt_this));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QFutureInterfaceBase_reportException(JNIEnv * __jni_env, jobject __this, jthrowable throwable){
    QTJAMBI_TRY{
        if(__jni_env->IsSameObject(nullptr, throwable))
            JavaException::raiseNullPointerException(__jni_env, "Reported exception must not be null." QTJAMBI_STACKTRACEINFO );
        QFutureInterfaceBase *__qt_this = QtJambiAPI::convertJavaObjectToNative<QFutureInterfaceBase>(__jni_env, __this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        __qt_this->reportException(std::make_exception_ptr(JavaException(__jni_env, throwable)));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaObject_metaType(JNIEnv * env, jclass, jlong metaObjectPointer){
#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)

    jobject result = nullptr;
    QTJAMBI_TRY{
        if(const QMetaObject *metaObject = reinterpret_cast<const QMetaObject *>(metaObjectPointer)){
            result = qtjambi_cast<jobject>(env, metaObject->metaType());
        }else{
            result = qtjambi_cast<jobject>(env, QMetaType());
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
#else
    Q_UNUSED(env)
    Q_UNUSED(metaObjectPointer)
    return nullptr;
#endif
}

template<int functorType>
class BindingFunctionVTableHelper : public QtPrivate::BindingFunctionVTable{
public:
    static QtPrivate::BindingFunctionVTable create(){
        return {
                     [](QMetaType metaType, QUntypedPropertyData *dataPtr, void *f) -> bool {
                         Q_UNUSED(metaType)
                         JObjectWrapper* _f = reinterpret_cast<JObjectWrapper*>(f);
                         bool boolOut = false;
                         QTJAMBI_TRY_ANY{
                             if(JniEnvironment env{200}){
                                 QTJAMBI_TRY{
                                     if constexpr(functorType=='L'){
                                         jobject result = Java::Runtime::Supplier::get(env, _f->object(env));
                                         if(metaType.flags() & QMetaType::IsPointer){
                                             jobject propertyObject = QtJambiAPI::findObject(env, dataPtr);
                                             bool setIt = true;
                                             if(Java::QtCore::QPropertyData::isInstanceOf(env, propertyObject)){
                                                 jobject oldValue = Java::QtCore::QPropertyData::getValueBypassingBindings(env, propertyObject);
                                                 if(!oldValue){
                                                     if(!result)
                                                         setIt = false;
                                                 }else{
                                                     if(Java::Runtime::Object::equals(env, oldValue, result))
                                                         setIt = false;
                                                 }
                                                 if(setIt)
                                                    boolOut = Java::QtCore::QPropertyData::setValueBypassingBindings(env, propertyObject, result);
                                             }else{
                                                 QPropertyData<void*> *propertyPtr = static_cast<QPropertyData<void*> *>(dataPtr);
                                                 void* _result = nullptr;
                                                 if(result){
                                                     QVariant variant = qtjambi_cast<QVariant>(env, result);
                                                     if(variant.metaType()!=metaType && !variant.convert(metaType))
                                                         setIt = false;
                                                     else
                                                        _result = *reinterpret_cast<void*const*>(variant.constData());
                                                 }else{
                                                     _result = nullptr;
                                                 }
                                                 if (setIt && _result != propertyPtr->valueBypassingBindings()){
                                                     propertyPtr->setValueBypassingBindings(_result);
                                                     boolOut = true;
                                                 }
                                             }
                                         }else{
                                             switch(metaType.id()){
                                             case QMetaType::QByteArray: {
                                                     QPropertyData<QByteArray> *propertyPtr = static_cast<QPropertyData<QByteArray> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QByteArray>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QByteArrayList: {
                                                     QPropertyData<QByteArrayList> *propertyPtr = static_cast<QPropertyData<QByteArrayList> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QByteArrayList>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QString: {
                                                     QPropertyData<QString> *propertyPtr = static_cast<QPropertyData<QString> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QString>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QStringList: {
                                                     QPropertyData<QStringList> *propertyPtr = static_cast<QPropertyData<QStringList> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QStringList>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QVariantList: {
                                                     QPropertyData<QVariantList> *propertyPtr = static_cast<QPropertyData<QVariantList> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantList>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QVariantMap: {
                                                     QPropertyData<QVariantMap> *propertyPtr = static_cast<QPropertyData<QVariantMap> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantMap>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QVariantHash: {
                                                     QPropertyData<QVariantHash> *propertyPtr = static_cast<QPropertyData<QVariantHash> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantHash>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QVariantPair: {
                                                     QPropertyData<QVariantPair> *propertyPtr = static_cast<QPropertyData<QVariantPair> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantPair>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             case QMetaType::QVariant: {
                                                     QPropertyData<QVariant> *propertyPtr = static_cast<QPropertyData<QVariant> *>(dataPtr);
                                                     propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariant>(env, result));
                                                     boolOut = true;
                                                 }
                                                 break;
                                             default: if(!boolOut){
                                                    QVariant variant = result ? qtjambi_cast<QVariant>(env, result) : QVariant(metaType);
                                                    if(variant.metaType()!=metaType && !variant.convert(metaType)){
                                                         boolOut = false;
                                                    }else if(metaType.isEqualityComparable() && metaType.equals(dataPtr, variant.constData())){
                                                         boolOut = false;
                                                    }else{
                                                        metaType.destruct(dataPtr);
                                                        metaType.construct(dataPtr, variant.constData());
                                                        boolOut = true;
                                                    }
                                                }
                                             }
                                         }
                                     }else if constexpr(functorType=='I'){
                                         jint result = Java::Runtime::IntSupplier::getAsInt(env, _f->object(env));
                                         QPropertyData<qint32> *propertyPtr = static_cast<QPropertyData<qint32> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='S'){
                                         jshort result = Java::QtJambi::QtUtilities$ShortSupplier::getAsShort(env, _f->object(env));
                                         QPropertyData<qint16> *propertyPtr = static_cast<QPropertyData<qint16> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='B'){
                                         jbyte result = Java::QtJambi::QtUtilities$ByteSupplier::getAsByte(env, _f->object(env));
                                         QPropertyData<qint8> *propertyPtr = static_cast<QPropertyData<qint8> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='J'){
                                         jlong result = Java::Runtime::LongSupplier::getAsLong(env, _f->object(env));
                                         QPropertyData<qint64> *propertyPtr = static_cast<QPropertyData<qint64> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='D'){
                                         jdouble result = Java::Runtime::DoubleSupplier::getAsDouble(env, _f->object(env));
                                         QPropertyData<double> *propertyPtr = static_cast<QPropertyData<double> *>(dataPtr);
                                         if (result!=propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='F'){
                                         jfloat result = Java::QtJambi::QtUtilities$FloatSupplier::getAsFloat(env, _f->object(env));
                                         QPropertyData<float> *propertyPtr = static_cast<QPropertyData<float> *>(dataPtr);
                                         if (result!=propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='C'){
                                         char16_t result = char16_t(Java::QtJambi::QtUtilities$CharSupplier::getAsChar(env, _f->object(env)));
                                         QPropertyData<char16_t> *propertyPtr = static_cast<QPropertyData<char16_t> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }else if constexpr(functorType=='Z'){
                                         bool result = Java::Runtime::BooleanSupplier::getAsBoolean(env, _f->object(env));
                                         QPropertyData<bool> *propertyPtr = static_cast<QPropertyData<bool> *>(dataPtr);
                                         if (result != propertyPtr->valueBypassingBindings()){
                                             propertyPtr->setValueBypassingBindings(result);
                                             boolOut = true;
                                         }
                                     }
                                 }QTJAMBI_CATCH(const JavaException& exn){
                                     exn.report(env);
                                 }QTJAMBI_TRY_END
                             }
                         }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                         return boolOut;
                     },
                     /*destroy*/[](void *f){ static_cast<JObjectWrapper *>(f)->~JObjectWrapper(); },
                     /*moveConstruct*/[](void *addr, void *other){
                         new (addr) JObjectWrapper(std::move(*static_cast<JObjectWrapper *>(other)));
                     },
                     /*size*/sizeof(JObjectWrapper)};
    }
};

// new QUntypedPropertyBinding(QMetaType, const BindingFunctionVTable *, void *, const QPropertyBindingSourceLocation &)
void __qt_construct_QUntypedPropertyBinding_QMetaType_BindingFunctionVTable_QPropertyBindingSourceLocation(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    static_assert (alignof(JObjectWrapper) <= alignof(std::max_align_t), "Bindings do not support overaligned functors!");
    QTJAMBI_NATIVE_METHOD_CALL("construct QUntypedPropertyBinding(const QUntypedPropertyBinding & other)")
    QMetaType metaType;
    QtPrivate::BindingFunctionVTable* vtable(nullptr);
    switch(__java_arguments[1].c){
    case 'L':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'L'>::create();
        vtable = &_vtable;
        metaType = qtjambi_cast<QMetaType>(__jni_env, Java::QtCore::QPropertyBinding::analyzeMetaType(__jni_env, __java_arguments[0].l));
        break;
    }
    case 'I':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'I'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::Int);
        break;
    }
    case 'B':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'B'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::UChar);
        break;
    }
    case 'S':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'S'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::Short);
        break;
    }
    case 'J':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'J'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::LongLong);
        break;
    }
    case 'D':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'D'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::Double);
        break;
    }
    case 'F':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'F'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::Float);
        break;
    }
    case 'Z':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'Z'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::Bool);
        break;
    }
    case 'C':{
        static QtPrivate::BindingFunctionVTable _vtable = BindingFunctionVTableHelper<'C'>::create();
        vtable = &_vtable;
        metaType = QMetaType(QMetaType::QChar);
        break;
    }
    default:
        JavaException::raiseIllegalArgumentException(__jni_env, "Unknown type flag." QTJAMBI_STACKTRACEINFO );
        break;
    }
    JObjectWrapper f(__jni_env, __java_arguments[0].l);
    QUntypedPropertyBinding *__qt_this = new(__qtjambi_ptr) QUntypedPropertyBinding(metaType, vtable, &f, QPropertyBindingSourceLocation());
    Q_UNUSED(__jni_object)
    Q_UNUSED(__qt_this)
}

// new QUntypedPropertyBinding(QPropertyBindingPrivate *)
void __qt_construct_QUntypedPropertyBinding_QPropertyBindingPrivate(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QUntypedPropertyBinding(QPropertyBindingPrivate *)")
    jobject data0 = __java_arguments[0].l;
    QtPrivate::QPropertyBindingData * __qt_data0 = qtjambi_cast<QtPrivate::QPropertyBindingData * >(__jni_env, data0);
#if QT_VERSION >= QT_VERSION_CHECK(6,12,0)
    new(__qtjambi_ptr) QPropertyBindingPrivatePtr(__qt_data0 ? __qt_data0->binding() : nullptr);
#else
    new(__qtjambi_ptr) QUntypedPropertyBinding(__qt_data0 ? __qt_data0->binding() : nullptr);
#endif
    Q_UNUSED(__jni_object)
}

// QUntypedPropertyBinding::QUntypedPropertyBinding(QMetaType, const BindingFunctionVTable *, void *, const QPropertyBindingSourceLocation &)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QUntypedPropertyBinding_initialize_1native__Lio_qt_core_QUntypedPropertyBinding_2Ljava_lang_Object_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject functor)
{
    QTJAMBI_NATIVE_METHOD_CALL("QUntypedPropertyBinding::QUntypedPropertyBinding(QMetaType, const BindingFunctionVTable *, void *, const QPropertyBindingSourceLocation &)")
    QTJAMBI_TRY{
        jvalue arguments[2];
        arguments[0].l = functor;

        const std::type_info* typeId;
        if(Java::QtCore::QBooleanPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<bool>);
            arguments[1].c = 'Z';
        }else if(Java::QtCore::QBytePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBytePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint8>);
            arguments[1].c = 'B';
        }else if(Java::QtCore::QShortPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint16>);
            arguments[1].c = 'S';
        }else if(Java::QtCore::QIntPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint32>);
            arguments[1].c = 'I';
        }else if(Java::QtCore::QLongPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint64>);
            arguments[1].c = 'J';
        }else if(Java::QtCore::QFloatPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<float>);
            arguments[1].c = 'F';
        }else if(Java::QtCore::QDoublePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoublePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<double>);
            arguments[1].c = 'D';
        }else if(Java::QtCore::QCharPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QChar>);
            arguments[1].c = 'C';
        }else if(Java::QtCore::QPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            if(!Java::Runtime::Supplier::isInstanceOf(__jni_env, functor))
                functor = nullptr;
            __jni_class = Java::QtCore::QPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QVariant>);
            arguments[1].c = 'L';
        }else{
            typeId = &typeid(QUntypedPropertyBinding);
        }

        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QUntypedPropertyBinding_QMetaType_BindingFunctionVTable_QPropertyBindingSourceLocation, sizeof(QUntypedPropertyBinding), alignof(QUntypedPropertyBinding), *typeId, 0, false, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// QUntypedPropertyBinding::QUntypedPropertyBinding(QPropertyBindingPrivate *)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QUntypedPropertyBinding_initialize_1native__Lio_qt_core_QUntypedPropertyBinding_2Lio_qt_core_QPropertyBindingData_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject bindingData)
{
    QTJAMBI_NATIVE_METHOD_CALL("QUntypedPropertyBinding::QUntypedPropertyBinding(QPropertyBindingPrivate *)")
    QTJAMBI_TRY{
        jvalue arguments;
        arguments.l = bindingData;
        const std::type_info* typeId;
        if(Java::QtCore::QBooleanPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<bool>);
        }else if(Java::QtCore::QBytePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBytePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint8>);
        }else if(Java::QtCore::QShortPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint16>);
        }else if(Java::QtCore::QIntPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint32>);
        }else if(Java::QtCore::QLongPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint64>);
        }else if(Java::QtCore::QFloatPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<float>);
        }else if(Java::QtCore::QDoublePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoublePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<double>);
        }else if(Java::QtCore::QCharPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QChar>);
        }else if(Java::QtCore::QPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QVariant>);
        }else{
            typeId = &typeid(QUntypedPropertyBinding);
        }
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QUntypedPropertyBinding_QPropertyBindingPrivate, sizeof(QUntypedPropertyBinding), alignof(QUntypedPropertyBinding), *typeId, 0, false, &arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

void __qt_construct_QUntypedPropertyBinding_cref_QUntypedPropertyBinding(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions);

// QUntypedPropertyBinding::QUntypedPropertyBinding(QUntypedPropertyBinding)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QUntypedPropertyBinding_initialize_1native__Lio_qt_core_QUntypedPropertyBinding_2Lio_qt_core_QUntypedPropertyBinding_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject other,
 jboolean)
{
    QTJAMBI_NATIVE_METHOD_CALL("QUntypedPropertyBinding::QUntypedPropertyBinding(QUntypedPropertyBinding)")
    QTJAMBI_TRY{
        jvalue arguments;
        arguments.l = other;
        const std::type_info* typeId;
        if(Java::QtCore::QBooleanPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<bool>);
        }else if(Java::QtCore::QBytePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBytePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint8>);
        }else if(Java::QtCore::QShortPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint16>);
        }else if(Java::QtCore::QIntPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint32>);
        }else if(Java::QtCore::QLongPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<qint64>);
        }else if(Java::QtCore::QFloatPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<float>);
        }else if(Java::QtCore::QDoublePropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoublePropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<double>);
        }else if(Java::QtCore::QCharPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QChar>);
        }else if(Java::QtCore::QPropertyBinding::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QPropertyBinding::getClass(__jni_env);
            typeId = &typeid(QPropertyBinding<QVariant>);
        }else{
            typeId = &typeid(QUntypedPropertyBinding);
        }
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QUntypedPropertyBinding_cref_QUntypedPropertyBinding, sizeof(QUntypedPropertyBinding), alignof(QUntypedPropertyBinding), *typeId, 0, false, &arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#if QT_VERSION >= QT_VERSION_CHECK(6,5,0)
void __qt_construct_QUntypedBindable_QObject_ptr_cref_QMetaProperty_const_QtPrivate_QBindableInterface_ptr(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions);

// QUntypedBindable::QUntypedBindable(QObject*,QMetaProperty,const QtPrivate::QBindableInterface*)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QUntypedBindable_initialize_1native__Lio_qt_core_QUntypedBindable_2Lio_qt_core_QObject_2Lio_qt_core_QMetaProperty_2Lio_qt_core_QBindableInterface_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject obj0,
 jobject property1,
 jobject i2)
{
    QTJAMBI_NATIVE_METHOD_CALL("QUntypedBindable::QUntypedBindable(QObject*,QMetaProperty,const QtPrivate::QBindableInterface*)")
    QTJAMBI_TRY {
        const std::type_info* typeId;
        if(Java::QtCore::QBooleanBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<bool>);
        }else if(Java::QtCore::QByteBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QByteBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint8>);
        }else if(Java::QtCore::QShortBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint16>);
        }else if(Java::QtCore::QIntBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint32>);
        }else if(Java::QtCore::QLongBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint64>);
        }else if(Java::QtCore::QFloatBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<float>);
        }else if(Java::QtCore::QDoubleBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoubleBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<double>);
        }else if(Java::QtCore::QCharBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<QChar>);
        }else if(Java::QtCore::QBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<QVariant>);
        }else{
            typeId = &typeid(QUntypedBindable);
        }
        jvalue arguments[3];
        arguments[0].l = obj0;
        arguments[1].l = property1;
        arguments[2].l = i2;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QUntypedBindable_QObject_ptr_cref_QMetaProperty_const_QtPrivate_QBindableInterface_ptr, sizeof(QUntypedBindable), alignof(QUntypedBindable), *typeId, 0, true, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END

}
#endif

void __qt_construct_QUntypedBindable_QUntypedPropertyData_ptr_const_QtPrivate_QBindableInterface_ptr(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions);

// QUntypedBindable::QUntypedBindable(QUntypedPropertyData * d, const QtPrivate::QBindableInterface * i)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QUntypedBindable_initialize_1native__Lio_qt_core_QUntypedBindable_2Lio_qt_core_QUntypedPropertyData_2Lio_qt_core_QBindableInterface_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject d0,
 jobject i1)
{
    QTJAMBI_NATIVE_METHOD_CALL("QUntypedBindable::QUntypedBindable(QUntypedPropertyData * d, const QtPrivate::QBindableInterface * i)")
    QTJAMBI_TRY{
        jvalue arguments[2];
        arguments[0].l = d0;
        arguments[1].l = i1;
        const std::type_info* typeId;
        if(Java::QtCore::QBooleanBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<bool>);
        }else if(Java::QtCore::QByteBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QByteBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint8>);
        }else if(Java::QtCore::QShortBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint16>);
        }else if(Java::QtCore::QIntBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint32>);
        }else if(Java::QtCore::QLongBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<qint64>);
        }else if(Java::QtCore::QFloatBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<float>);
        }else if(Java::QtCore::QDoubleBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoubleBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<double>);
        }else if(Java::QtCore::QCharBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<QChar>);
        }else if(Java::QtCore::QBindable::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBindable::getClass(__jni_env);
            typeId = &typeid(QBindable<QVariant>);
        }else{
            typeId = &typeid(QUntypedBindable);
        }
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QUntypedBindable_QUntypedPropertyData_ptr_const_QtPrivate_QBindableInterface_ptr, sizeof(QUntypedBindable), alignof(QUntypedBindable), *typeId, 0, true, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QUntypedBindable_overrideBinding(JNIEnv *__jni_env, jobject, jobject _iface, jobject _data, jobject binding0){
    jobject result = nullptr;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = QtJambiAPI::convertJavaObjectToNative<QtPrivate::QBindableInterface>(__jni_env, _iface);
        QUntypedPropertyData *data = QtJambiAPI::convertJavaObjectToNative<QUntypedPropertyData>(__jni_env, _data);
        QUntypedPropertyBinding* __qt_binding0 = QtJambiAPI::convertJavaObjectToNative<QUntypedPropertyBinding>(__jni_env, binding0);
        if(_iface){
            QtJambiAPI::checkNullPointer(__jni_env, data);
            QtJambiAPI::checkNullPointer(__jni_env, __qt_binding0);
        }
        if(iface && iface->setBinding && __qt_binding0) {
            result = qtjambi_cast<jobject>(__jni_env, iface->setBinding(data, *__qt_binding0));
        }else{
            result = qtjambi_cast<jobject>(__jni_env, QUntypedPropertyBinding());
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jint JNICALL Java_io_qt_core_QIntBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    jint result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<int>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jshort JNICALL Java_io_qt_core_QShortBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    jshort result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<qint16>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jbyte JNICALL Java_io_qt_core_QByteBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    jbyte result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<char>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QLongBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    jlong result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<qint64>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT double JNICALL Java_io_qt_core_QDoubleBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    double result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<double>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT float JNICALL Java_io_qt_core_QFloatBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    float result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<float>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QBooleanBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    bool result = 0;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<bool>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jchar JNICALL Java_io_qt_core_QCharBindable_value(JNIEnv *__jni_env, jobject, QtJambiNativeID ifaceId, QtJambiNativeID dataId){
    QChar result;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant;
                iface->getter(data, &variant);
                result = variant.value<QChar>();
            }else{
                iface->getter(data, &result);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return jchar(result.unicode());
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QIntBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jint value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jbyte value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QShortBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jshort value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QLongBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jlong value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QDoubleBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 double value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QFloatBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jfloat value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QCharBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jchar value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(value);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &value);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QBooleanBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 jboolean value
 )
{
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            bool b = value;
            if(iface->metaType && iface->metaType().id()==QMetaType::QVariant){
                QVariant variant = QVariant::fromValue(b);
                iface->setter(data, &variant);
            }else{
                iface->setter(data, &b);
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QBindable_value
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 QtJambiNativeID metaTypeId)
{
    jobject _result = nullptr;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->getter) {
            QMetaType metaType;
            if(!!metaTypeId)
                metaType = qtjambi_cast<QMetaType>(metaTypeId);
            else if(iface->metaType)
                metaType = iface->metaType();
            if(metaType.isValid()){
                QVariant result(metaType);
                iface->getter(data, result.data());
                _result = qtjambi_cast<jobject>(__jni_env, std::move(result));
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QBindable_setValue
(JNIEnv *__jni_env,
 jobject,
 QtJambiNativeID ifaceId,
 QtJambiNativeID dataId,
 QtJambiNativeID metaTypeId,
 jobject value
 )
{
    jboolean _result = false;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
        QUntypedPropertyData *data = qtjambi_cast<QUntypedPropertyData*>(dataId);
        if (iface && iface->setter) {
            QMetaType metaType;
            if(!!metaTypeId)
                metaType = qtjambi_cast<QMetaType>(metaTypeId);
            else if(iface->metaType)
                metaType = iface->metaType();
            if(metaType.isValid()){
                QVariant variant = value ? qtjambi_cast<QVariant>(__jni_env, value) : QVariant(metaType);
                if(variant.metaType()!=metaType && !variant.convert(metaType))
                    _result = false;
                else{
                    iface->setter(data, variant.data());
                    _result = true;
                }
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

template<class T>
QMetaType qtjambi_metatype() { return QMetaType::fromType<T>(); }

template<class Property, class T>
void qtjambi_get_property_value(const QUntypedPropertyData *d, void *value){
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                *static_cast<T*>(value) = qtjambi_cast<T>(env, Property::value(env, property));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
}

template<class Property, class T>
void qtjambi_set_property_value(QUntypedPropertyData *d, const void *value){
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                jobject _value = qtjambi_cast<jobject>(env, *static_cast<const T*>(value));
                Property::setValue(env, property, _value);
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
}

template<class Property>
void qtjambi_get_qproperty_value(const QUntypedPropertyData *d, void *value){
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                QMetaType metaType = qtjambi_cast<QMetaType>(env, Java::QtCore::QPropertyData::valueMetaType(env, property));
                QVariant _value = qtjambi_cast<QVariant>(env, Property::value(env, property));
                if(_value.metaType()!=metaType && !_value.convert(metaType))
                    return;
                metaType.destruct(value);
                metaType.construct(value, _value.data());
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
}

template<class Property>
void qtjambi_set_qproperty_value(QUntypedPropertyData *d, const void *value){
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                QMetaType metaType = qtjambi_cast<QMetaType>(env, Java::QtCore::QPropertyData::valueMetaType(env, property));
                jobject _value = qtjambi_cast<jobject>(env, QVariant(metaType, value));
                Property::setValue(env, property, _value);
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
}

template<class Property>
QUntypedPropertyBinding qtjambi_get_binding(const QUntypedPropertyData *d) {
    QUntypedPropertyBinding result;
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                jobject binding = Property::binding(env, property);
                result = qtjambi_cast<QUntypedPropertyBinding>(env, binding);
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
    return result;
}

template<class Property>
QUntypedPropertyBinding qtjambi_set_binding(QUntypedPropertyData *d, const QUntypedPropertyBinding &binding) {
    QUntypedPropertyBinding result;
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                jobject _binding = qtjambi_cast<jobject>(env, binding);
                jobject oldBinding = Property::setBinding(env, property, Java::QtCore::QPropertyBinding::newInstance(env, _binding));
                result = qtjambi_cast<QUntypedPropertyBinding>(env, oldBinding);
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
    return result;
}

template<class Property>
QUntypedPropertyBinding qtjambi_make_binding(const QUntypedPropertyData *d, const QPropertyBindingSourceLocation &) {
    QUntypedPropertyBinding result;
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                if(Property::isInstanceOf(env, property)){
                    jobject binding = Property::makeBinding(env, property);
                    result = qtjambi_cast<QUntypedPropertyBinding>(env, binding);
                }
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
    return result;
}

template<class Property>
void qtjambi_set_observer(const QUntypedPropertyData *d, QPropertyObserver *observer){
    QTJAMBI_TRY_ANY{
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                jobject property = qtjambi_cast<jobject>(env, d);
                jobject bindingData = Property::bindingData(env, property);
                if(QtPrivate::QPropertyBindingData* data = qtjambi_cast<QtPrivate::QPropertyBindingData*>(env, bindingData))
                    observer->setSource(*data);
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
}

template<int propertyType, class T>
struct BuiltInBindableInterface : QtPrivate::QBindableInterface{
    BuiltInBindableInterface() : QtPrivate::QBindableInterface{
                                     nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr
                             }{}
};

template<class T>
struct BuiltInBindableInterface<0,T> : QtPrivate::QBindableInterface{
    BuiltInBindableInterface() : QtPrivate::QBindableInterface{
                                     &qtjambi_get_property_value<Java::QtCore::QProperty,T>,
                                     &qtjambi_set_property_value<Java::QtCore::QProperty,T>,
                                     &qtjambi_get_binding<Java::QtCore::QProperty>,
                                     &qtjambi_set_binding<Java::QtCore::QProperty>,
                                     &qtjambi_make_binding<Java::QtCore::QProperty>,
                                     &qtjambi_set_observer<Java::QtCore::QProperty>,
                                     &qtjambi_metatype<T>
                             }{}
};

template<class T>
struct BuiltInBindableInterface<1,T> : QtPrivate::QBindableInterface{
    BuiltInBindableInterface() : QtPrivate::QBindableInterface{
                                     &qtjambi_get_property_value<Java::QtCore::QObject$QProperty,T>,
                                     &qtjambi_set_property_value<Java::QtCore::QObject$QProperty,T>,
                                     &qtjambi_get_binding<Java::QtCore::QObject$QProperty>,
                                     &qtjambi_set_binding<Java::QtCore::QObject$QProperty>,
                                     &qtjambi_make_binding<Java::QtCore::QObject$QProperty>,
                                     &qtjambi_set_observer<Java::QtCore::QObject$QProperty>,
                                     &qtjambi_metatype<T>
                             }{}
};

template<class T>
struct BuiltInBindableInterface<2,T> : QtPrivate::QBindableInterface{
    BuiltInBindableInterface() : QtPrivate::QBindableInterface{
                                     &qtjambi_get_property_value<Java::QtCore::QObject$QComputedProperty,T>,
                                     nullptr,
                                     nullptr,
                                     nullptr,
                                     nullptr,
                                     &qtjambi_set_observer<Java::QtCore::QObject$QAbstractComputedProperty>,
                                     &qtjambi_metatype<T>
                             }{}
};

template<int propertyType, class T>
struct PrimitiveBindableHelper{
};

template<>
struct PrimitiveBindableHelper<0,bool>{
    using Property = Java::QtCore::QBooleanProperty;
    using PropertyBinding = Java::QtCore::QBooleanPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,qint8>{
    using Property = Java::QtCore::QByteProperty;
    using PropertyBinding = Java::QtCore::QBytePropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,qint16>{
    using Property = Java::QtCore::QShortProperty;
    using PropertyBinding = Java::QtCore::QShortPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,qint32>{
    using Property = Java::QtCore::QIntProperty;
    using PropertyBinding = Java::QtCore::QIntPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,qint64>{
    using Property = Java::QtCore::QLongProperty;
    using PropertyBinding = Java::QtCore::QLongPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,char16_t>{
    using Property = Java::QtCore::QCharProperty;
    using PropertyBinding = Java::QtCore::QCharPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,double>{
    using Property = Java::QtCore::QDoubleProperty;
    using PropertyBinding = Java::QtCore::QDoublePropertyBinding;
};

template<>
struct PrimitiveBindableHelper<0,float>{
    using Property = Java::QtCore::QFloatProperty;
    using PropertyBinding = Java::QtCore::QFloatPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,bool>{
    using Property = Java::QtCore::QObject$QBooleanProperty;
    using PropertyBinding = Java::QtCore::QBooleanPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,qint8>{
    using Property = Java::QtCore::QObject$QByteProperty;
    using PropertyBinding = Java::QtCore::QBytePropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,qint16>{
    using Property = Java::QtCore::QObject$QShortProperty;
    using PropertyBinding = Java::QtCore::QShortPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,qint32>{
    using Property = Java::QtCore::QObject$QIntProperty;
    using PropertyBinding = Java::QtCore::QIntPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,qint64>{
    using Property = Java::QtCore::QObject$QLongProperty;
    using PropertyBinding = Java::QtCore::QLongPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,char16_t>{
    using Property = Java::QtCore::QObject$QCharProperty;
    using PropertyBinding = Java::QtCore::QCharPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,double>{
    using Property = Java::QtCore::QObject$QDoubleProperty;
    using PropertyBinding = Java::QtCore::QDoublePropertyBinding;
};

template<>
struct PrimitiveBindableHelper<1,float>{
    using Property = Java::QtCore::QObject$QFloatProperty;
    using PropertyBinding = Java::QtCore::QFloatPropertyBinding;
};

template<>
struct PrimitiveBindableHelper<2,bool>{
    using Property = Java::QtCore::QObject$QComputedBooleanProperty;
};

template<>
struct PrimitiveBindableHelper<2,qint8>{
    using Property = Java::QtCore::QObject$QComputedByteProperty;
};

template<>
struct PrimitiveBindableHelper<2,qint16>{
    using Property = Java::QtCore::QObject$QComputedShortProperty;
};

template<>
struct PrimitiveBindableHelper<2,qint32>{
    using Property = Java::QtCore::QObject$QComputedIntProperty;
};

template<>
struct PrimitiveBindableHelper<2,qint64>{
    using Property = Java::QtCore::QObject$QComputedLongProperty;
};

template<>
struct PrimitiveBindableHelper<2,char16_t>{
    using Property = Java::QtCore::QObject$QComputedCharProperty;
};

template<>
struct PrimitiveBindableHelper<2,double>{
    using Property = Java::QtCore::QObject$QComputedDoubleProperty;
};

template<>
struct PrimitiveBindableHelper<2,float>{
    using Property = Java::QtCore::QObject$QComputedFloatProperty;
};

template<int propertyType, class T>
struct PrimitiveBindableInterfaceHelper : QtPrivate::QBindableInterface{
    using Property = typename PrimitiveBindableHelper<propertyType,T>::Property;
    using PropertyBinding = typename PrimitiveBindableHelper<propertyType,T>::PropertyBinding;
    static QtPrivate::QBindableInterface create() {
        return {
                                       /*getter=*/ [](const QUntypedPropertyData *d, void *value){
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = QtJambiAPI::findObject(env, d);
                                                                if(Property::isInstanceOf(env, property))
                                                                    *static_cast<T*>(value) = Property::value(env, property);
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                              },
                                       /*setter=*/ [](QUntypedPropertyData *d, const void *value){
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = QtJambiAPI::findObject(env, d);
                                                                QT_WARNING_PUSH
                                                                QT_WARNING_DISABLE_CLANG("-Wdouble-promotion")
                                                                QT_WARNING_DISABLE_GCC("-Wdouble-promotion")
                                                                if(Property::isInstanceOf(env, property))
                                                                    Property::setValue(env, property, *static_cast<const T*>(value));
                                                                QT_WARNING_POP
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                              },
                                       /*getBinding=*/ [](const QUntypedPropertyData *d) -> QUntypedPropertyBinding {
                                                    QUntypedPropertyBinding result;
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = QtJambiAPI::findObject(env, d);
                                                                if(Property::isInstanceOf(env, property)){
                                                                    jobject binding = Property::binding(env, property);
                                                                    result = qtjambi_cast<QUntypedPropertyBinding>(env, binding);
                                                                }
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                                    return result;
                                              },
                                       /*setBinding=*/ [](QUntypedPropertyData *d, const QUntypedPropertyBinding &binding) -> QUntypedPropertyBinding {
                                                    QUntypedPropertyBinding result;
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = QtJambiAPI::findObject(env, d);
                                                                if(Property::isInstanceOf(env, property)){
                                                                   jobject _binding = qtjambi_cast<jobject>(env, binding);
                                                                   jobject oldBinding = Property::setBinding(env, property, PropertyBinding::newInstance(env, _binding));
                                                                   result = qtjambi_cast<QUntypedPropertyBinding>(env, oldBinding);
                                                                }
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                                    return result;
                                              },
                                       /*makeBinding=*/ [](const QUntypedPropertyData *d, const QPropertyBindingSourceLocation &) -> QUntypedPropertyBinding{
                                                    QUntypedPropertyBinding result;
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = QtJambiAPI::findObject(env, d);
                                                                if(Property::isInstanceOf(env, property)){
                                                                    jobject binding = Property::makeBinding(env, property);
                                                                    result = qtjambi_cast<QUntypedPropertyBinding>(env, binding);
                                                                }
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                                    return result;
                                              },
                                       /*setObserver=*/ [](const QUntypedPropertyData *d, QPropertyObserver *observer){
                                                QTJAMBI_TRY_ANY{
                                                    if(JniEnvironment env{200}){
                                                        QTJAMBI_TRY{
                                                           jobject property = QtJambiAPI::findObject(env, d);
                                                           if(Property::isInstanceOf(env, property)){
                                                                jobject bindingData = Property::bindingData(env, property);
                                                                if(QtPrivate::QPropertyBindingData* data = qtjambi_cast<QtPrivate::QPropertyBindingData*>(env, bindingData))
                                                                    observer->setSource(*data);
                                                           }
                                                        }QTJAMBI_CATCH(const JavaException& exn){
                                                            exn.report(env);
                                                        }QTJAMBI_TRY_END
                                                    }
                                                }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                           },
                                        &qtjambi_metatype<T>
                             };
        }
};

template<class T>
struct PrimitiveBindableInterfaceHelper<2, T> : QtPrivate::QBindableInterface{
    using Property = typename PrimitiveBindableHelper<2,T>::Property;
    static QtPrivate::QBindableInterface create () {
        return {
                                       /*getter=*/ [](const QUntypedPropertyData *d, void *value){
                                                        QTJAMBI_TRY_ANY{
                                                            if(JniEnvironment env{200}){
                                                                QTJAMBI_TRY{
                                                                   jobject property = qtjambi_cast<jobject>(env, d);
                                                                   *static_cast<T*>(value) = Property::value(env, property);
                                                                }QTJAMBI_CATCH(const JavaException& exn){
                                                                    exn.report(env);
                                                                }QTJAMBI_TRY_END
                                                            }
                                                        }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                                   },
                                       /*setter=*/ nullptr,
                                       /*getBinding=*/ nullptr,
                                       /*setBinding=*/ nullptr,
                                       /*makeBinding=*/ nullptr,
                                       /*setObserver=*/ [](const QUntypedPropertyData *d, QPropertyObserver *observer){
                                                    QTJAMBI_TRY_ANY{
                                                        if(JniEnvironment env{200}){
                                                            QTJAMBI_TRY{
                                                                jobject property = qtjambi_cast<jobject>(env, d);
                                                                jobject bindingData = Java::QtCore::QObject$QAbstractComputedProperty::bindingData(env, property);
                                                                if(QtPrivate::QPropertyBindingData* data = qtjambi_cast<QtPrivate::QPropertyBindingData*>(env, bindingData))
                                                                    observer->setSource(*data);
                                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                                exn.report(env);
                                                            }QTJAMBI_TRY_END
                                                        }
                                                    }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
                                            },
                                        &qtjambi_metatype<T>
            };
    }
};

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#define CASE3(TYPE)\
case 3:{\
    static QtPrivate::QBindableInterface _iface = {\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::getter,\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::setter,\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::getBinding,\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::setBinding<TYPE>,\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::makeBinding<TYPE>,\
                                            &QtPrivate::PropertyAdaptorSlotObjectHelpers::setObserver,\
                                            &QMetaType::fromType<TYPE>,\
                                        };\
    iface = &_iface;\
}\
break;
#else
#define CASE3(TYPE)
#endif

#define BUILTIN_BINDING_INTERFACE(TYPE)\
    switch(propertyType){\
    case 0:{\
        static QtPrivate::QBindableInterface _iface = BuiltInBindableInterface<0,TYPE>();\
        iface = &_iface;\
    }\
    break;\
    case 1:{\
        static QtPrivate::QBindableInterface _iface = BuiltInBindableInterface<1,TYPE>();\
        iface = &_iface;\
    }\
    break;\
    case 2:{\
        static QtPrivate::QBindableInterface _iface = BuiltInBindableInterface<2,TYPE>();\
        iface = &_iface;\
    }\
    break;\
    CASE3(TYPE)\
    }

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QBindable_bindableInterface(JNIEnv *__jni_env, jclass, jint metaType, jint propertyType){
    jobject _result = nullptr;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface(nullptr);
        switch(metaType){
            case QMetaType::UnknownType:
            case QMetaType::Nullptr:        break;
            case QMetaType::Long:
            case QMetaType::ULong:          switch(QMetaType(QMetaType::ULong).sizeOf()){
                                            case 16: BUILTIN_BINDING_INTERFACE(qint16) break;
                                            case 64: BUILTIN_BINDING_INTERFACE(qint64) break;
                                            }
                                            Q_FALLTHROUGH();
            case QMetaType::UInt:
            case QMetaType::Char32:
            case QMetaType::Int:            BUILTIN_BINDING_INTERFACE(qint32) break;
            case QMetaType::UShort:
            case QMetaType::Short:          BUILTIN_BINDING_INTERFACE(qint16) break;
            case QMetaType::UChar:
            case QMetaType::Char:
            case QMetaType::SChar:          BUILTIN_BINDING_INTERFACE(qint8) break;
            case QMetaType::ULongLong:
            case QMetaType::LongLong:       BUILTIN_BINDING_INTERFACE(qint64) break;
            case QMetaType::Char16:
            case QMetaType::QChar:          BUILTIN_BINDING_INTERFACE(QChar) break;
            case QMetaType::Bool:           BUILTIN_BINDING_INTERFACE(bool) break;
            case QMetaType::Double:         BUILTIN_BINDING_INTERFACE(double) break;
            case QMetaType::Float:          BUILTIN_BINDING_INTERFACE(float) break;
            case QMetaType::QString:        BUILTIN_BINDING_INTERFACE(QString) break;
            case QMetaType::QStringList:    BUILTIN_BINDING_INTERFACE(QStringList) break;
            case QMetaType::QByteArray:     BUILTIN_BINDING_INTERFACE(QByteArray) break;
            case QMetaType::QByteArrayList: BUILTIN_BINDING_INTERFACE(QByteArrayList) break;
            case QMetaType::QVariant:       BUILTIN_BINDING_INTERFACE(QVariant) break;
            case QMetaType::QVariantList:   BUILTIN_BINDING_INTERFACE(QVariantList) break;
            case QMetaType::QVariantMap:    BUILTIN_BINDING_INTERFACE(QVariantMap) break;
            case QMetaType::QVariantHash:   BUILTIN_BINDING_INTERFACE(QVariantHash) break;
            case QMetaType::QVariantPair:   BUILTIN_BINDING_INTERFACE(QVariantPair) break;
            case QMetaType::QObjectStar:    BUILTIN_BINDING_INTERFACE(QObject*) break;
            case QMetaType::VoidStar:       BUILTIN_BINDING_INTERFACE(void*) break;
            default:
            {
                size_t _hash = qHashMulti(0, metaType, propertyType);
                iface = CoreAPI::registeredBindableInterface(_hash);
                if (!iface) {
                    QtPrivate::QBindableInterface::GetMetaType getMetaType = /*metaType=*/ qtjambi_function_pointer<32,QMetaType()>([metaType]()->QMetaType { return QMetaType(metaType); }, size_t(metaType));
                    switch(propertyType){
                    case 0:
                        iface = new QtPrivate::QBindableInterface{
                                &qtjambi_get_qproperty_value<Java::QtCore::QProperty>,
                                &qtjambi_set_qproperty_value<Java::QtCore::QProperty>,
                                &qtjambi_get_binding<Java::QtCore::QProperty>,
                                &qtjambi_set_binding<Java::QtCore::QProperty>,
                                &qtjambi_make_binding<Java::QtCore::QProperty>,
                                &qtjambi_set_observer<Java::QtCore::QProperty>,
                                getMetaType
                        };
                        break;
                    case 1:
                        iface = new QtPrivate::QBindableInterface{
                                &qtjambi_get_qproperty_value<Java::QtCore::QObject$QProperty>,
                                &qtjambi_set_qproperty_value<Java::QtCore::QObject$QProperty>,
                                &qtjambi_get_binding<Java::QtCore::QObject$QProperty>,
                                &qtjambi_set_binding<Java::QtCore::QObject$QProperty>,
                                &qtjambi_make_binding<Java::QtCore::QObject$QProperty>,
                                &qtjambi_set_observer<Java::QtCore::QObject$QProperty>,
                                getMetaType
                        };
                        break;
                    case 2:
                        iface = new QtPrivate::QBindableInterface{
                                &qtjambi_get_qproperty_value<Java::QtCore::QObject$QComputedProperty>,
                                nullptr,
                                nullptr,
                                nullptr,
                                nullptr,
                                nullptr,
                                getMetaType
                        };
                        break;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
                    case 3:{
                        QtPrivate::QPropertyBindingWrapper wrapper = qtjambi_function_pointer<32,bool(QMetaType,QUntypedPropertyData*,QtPrivate::QPropertyBindingFunction)>([metaType](QMetaType type, QUntypedPropertyData *d,
                                                                                                                                                                            QtPrivate::QPropertyBindingFunction binding)->bool {
                            QUntypedPropertyData temp;
                            QVariant variant = QVariant(QMetaType(metaType), nullptr);
                            return QtPrivate::PropertyAdaptorSlotObjectHelpers::bindingWrapper(type, d, binding, &temp, variant.data());
                        }, size_t(metaType));
                        QtPrivate::QBindableInterface::BindingSetter bindingSetter = qtjambi_function_pointer<32,QUntypedPropertyBinding(QUntypedPropertyData *, const QUntypedPropertyBinding&)>([wrapper](QUntypedPropertyData *d, const QUntypedPropertyBinding &binding)->QUntypedPropertyBinding {
                                                                                    return QtPrivate::PropertyAdaptorSlotObjectHelpers::setBinding(d, binding, wrapper);
                                                                                }, qHash(quintptr(wrapper)));
                        QtPrivate::QBindableInterface::MakeBinding makeBinding = qtjambi_function_pointer<32,QUntypedPropertyBinding(const QUntypedPropertyData *, const QPropertyBindingSourceLocation&)>([metaType](const QUntypedPropertyData *d, const QPropertyBindingSourceLocation &location)->QUntypedPropertyBinding {
                                                                                        static QtPrivate::BindingFunctionVTable vtable{
                                                                                            /*call=*/[](QMetaType metaType, QUntypedPropertyData *dataPtr, void *f)->bool{
                                                                                                const QUntypedPropertyData *d = *static_cast<QUntypedPropertyData**>(f);
                                                                                                QVariant v(metaType, nullptr);
                                                                                                QtPrivate::PropertyAdaptorSlotObjectHelpers::getter(d, v.data());
                                                                                                if(metaType.iface()->equals){
                                                                                                    if(metaType.iface()->equals(metaType.iface(), dataPtr, v.data()))
                                                                                                        return false;
                                                                                                }
                                                                                                metaType.destruct(dataPtr);
                                                                                                if(metaType.iface()->moveCtr){
                                                                                                    metaType.iface()->moveCtr(metaType.iface(), dataPtr, v.data());
                                                                                                }else{
                                                                                                    metaType.construct(dataPtr, v.data());
                                                                                                }
                                                                                                return true;
                                                                                            },
                                                                                            /*destroy*/[](void *){},
                                                                                            /*moveConstruct*/[](void *addr, void *other){
                                                                                                new (addr) QUntypedPropertyData*(std::move(*static_cast<QUntypedPropertyData**>(other)));
                                                                                            },
                                                                                            /*size*/sizeof(QUntypedPropertyData**)
                                                                                        };
                                                                                        return QUntypedPropertyBinding(QMetaType(metaType), &vtable, &d, location);
                                                                                }, size_t(metaType));
                        iface = new QtPrivate::QBindableInterface{
                                &QtPrivate::PropertyAdaptorSlotObjectHelpers::getter,
                                &QtPrivate::PropertyAdaptorSlotObjectHelpers::setter,
                                &QtPrivate::PropertyAdaptorSlotObjectHelpers::getBinding,
                                bindingSetter,
                                makeBinding,
                                &QtPrivate::PropertyAdaptorSlotObjectHelpers::setObserver,
                                getMetaType
                        };
                        break;
                        }
#endif
                        iface = CoreAPI::registerBindableInterface(_hash, iface);
                    }
                }
                break;
            }
        }
        _result = qtjambi_cast<jobject>(__jni_env, iface);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

#define PRIMITIVE_BINDING_INTERFACE_METHOD(UTYPE,TYPE)\
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_Q##UTYPE##Bindable_bindableInterface(JNIEnv *__jni_env, jclass, jint propertyType){\
    jobject _result = nullptr;\
    QTJAMBI_TRY{\
    switch(propertyType){\
    case 0:{\
        static QtPrivate::QBindableInterface _iface = PrimitiveBindableInterfaceHelper<0,TYPE>::create();\
        _result = qtjambi_cast<jobject>(__jni_env, &_iface); break;\
    }\
    break;\
    case 1:{\
        static QtPrivate::QBindableInterface _iface = PrimitiveBindableInterfaceHelper<1,TYPE>::create();\
        _result = qtjambi_cast<jobject>(__jni_env, &_iface); break;\
    }\
    break;\
    case 2:{\
        static QtPrivate::QBindableInterface _iface = PrimitiveBindableInterfaceHelper<2,TYPE>::create();\
        _result = qtjambi_cast<jobject>(__jni_env, &_iface); break;\
    }\
    break;\
    }\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return _result;\
}

PRIMITIVE_BINDING_INTERFACE_METHOD(Boolean,bool)
PRIMITIVE_BINDING_INTERFACE_METHOD(Byte,qint8)
PRIMITIVE_BINDING_INTERFACE_METHOD(Short,qint16)
PRIMITIVE_BINDING_INTERFACE_METHOD(Int,qint32)
PRIMITIVE_BINDING_INTERFACE_METHOD(Long,qint64)
PRIMITIVE_BINDING_INTERFACE_METHOD(Double,double)
PRIMITIVE_BINDING_INTERFACE_METHOD(Float,float)
PRIMITIVE_BINDING_INTERFACE_METHOD(Char,char16_t)

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QAbstractPropertyAlias_setObserver
(JNIEnv*,
 jclass,
 QtJambiNativeID thisId,
 QtJambiNativeID aliasedPropertyId,
 QtJambiNativeID ifaceId)
{
    QPropertyObserver *__qt_this = qtjambi_cast<QPropertyObserver*>(thisId);
    const QUntypedPropertyData *aliasedProperty = qtjambi_cast<QUntypedPropertyData*>(aliasedPropertyId);
    const QtPrivate::QBindableInterface *iface = qtjambi_cast<const QtPrivate::QBindableInterface*>(ifaceId);
    if (iface && iface->setObserver)
        iface->setObserver(aliasedProperty, __qt_this);
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QBindableInterface_metaType(JNIEnv* __jni_env, jobject _this){
    jobject result = nullptr;
    QTJAMBI_TRY{
        const QtPrivate::QBindableInterface *iface = QtJambiAPI::convertJavaObjectToNative<QtPrivate::QBindableInterface>(__jni_env, _this);
        if (iface && iface->metaType)
            result = qtjambi_cast<jobject>(__jni_env, iface->metaType());
        else result = qtjambi_cast<jobject>(__jni_env, QMetaType());
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

template<class Property>
void signal_callback(QUntypedPropertyData *d){
    if(d){
        QTJAMBI_TRY_ANY{
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject property = QtJambiAPI::findObject(env, d);
                    if(Property::isInstanceOf(env, property))
                        Property::emitSignal(env, property);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
    }
}

#define IF_IS_RETURN(PROPERTY)\
    if(Java::QtCore::QObject$##PROPERTY::isInstanceOf(env, property) && Java::QtCore::QObject$##PROPERTY::hasSignal(env, property))\
        return &signal_callback<Java::QtCore::QObject$##PROPERTY>;

QtPrivate::QPropertyObserverCallback qtjambi_get_signal_callback(JNIEnv *env, QUntypedPropertyData *d){
    jobject property = qtjambi_cast<jobject>(env, d);
    IF_IS_RETURN(QProperty)
    else IF_IS_RETURN(QBooleanProperty)
    else IF_IS_RETURN(QByteProperty)
    else IF_IS_RETURN(QShortProperty)
    else IF_IS_RETURN(QIntProperty)
    else IF_IS_RETURN(QLongProperty)
    else IF_IS_RETURN(QFloatProperty)
    else IF_IS_RETURN(QDoubleProperty)
    else IF_IS_RETURN(QCharProperty)
    else return nullptr;
}

size_t sizeof_QPropertyObserver_shell();
void __qt_destruct_QPropertyObserver(void* ptr);
size_t alignof_QPropertyObserver_shell();
void __qt_construct_QPropertyObserver_with_ChangeHandler(void* __qtjambi_ptr, void (*changeHandler)(QPropertyObserver*, QUntypedPropertyData *));
void __qt_construct_QPropertyObserver_QUntypedPropertyData_ptr(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions);
void __qt_delete_QPropertyObserver(void *ptr, bool);

void __qt_construct_QPropertyChangeHandler(void* __qtjambi_ptr, JNIEnv*, jobject, jvalue*, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QPropertyChangeHandler()")
    __qt_construct_QPropertyObserver_with_ChangeHandler(__qtjambi_ptr, [](QPropertyObserver* self, QUntypedPropertyData *){
            QTJAMBI_TRY_ANY{
                if(JniEnvironment env{200}){
                    QTJAMBI_TRY{
                        jobject _self = qtjambi_cast<jobject>(env, self);
                        // during GC deletion 'self' is dangling pointer and java object is mapped to QPropertyObserver
                        if(Java::QtCore::QPropertyChangeHandler::isInstanceOf(env, _self)){
                            Java::QtCore::QPropertyChangeHandler::invoke(env, _self);
                        }
                    }QTJAMBI_CATCH(const JavaException& exn){
                        exn.report(env);
                    }QTJAMBI_TRY_END
                }
            }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
        });
}

void __qt_construct_QPropertyNotifier(void* __qtjambi_ptr, JNIEnv*, jobject, jvalue*, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QPropertyNotifier()")
    __qt_construct_QPropertyObserver_with_ChangeHandler(__qtjambi_ptr, [](QPropertyObserver* self, QUntypedPropertyData *){
            QTJAMBI_TRY_ANY{
                if(JniEnvironment env{200}){
                    QTJAMBI_TRY{
                        jobject _self = qtjambi_cast<jobject>(env, self);
                        // during GC deletion 'self' is dangling pointer and java object is mapped to QPropertyObserver
                        if(Java::QtCore::QPropertyNotifier::isInstanceOf(env, _self)){
                            Java::QtCore::QPropertyNotifier::invoke(env, _self);
                        }
                    }QTJAMBI_CATCH(const JavaException& exn){
                        exn.report(env);
                    }QTJAMBI_TRY_END
                }
            }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
        });
}

// QPropertyObserver::QPropertyObserver(QUntypedPropertyData * aliasedPropertyPtr)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QAbstractPropertyAlias_initialize_1native
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject aliasedPropertyPtr0)
{
    QTJAMBI_NATIVE_METHOD_CALL("QPropertyObserver::QPropertyObserver(QUntypedPropertyData *)")
    QTJAMBI_TRY{
        jvalue arguments;
        arguments.l = aliasedPropertyPtr0;
        const std::type_info* typeId;
        if(Java::QtCore::QBooleanPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBooleanPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<bool>);
        }else if(Java::QtCore::QBytePropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QBytePropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<qint8>);
        }else if(Java::QtCore::QShortPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QShortPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<qint16>);
        }else if(Java::QtCore::QIntPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QIntPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<qint32>);
        }else if(Java::QtCore::QLongPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QLongPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<qint64>);
        }else if(Java::QtCore::QFloatPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QFloatPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<float>);
        }else if(Java::QtCore::QDoublePropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QDoublePropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<double>);
        }else if(Java::QtCore::QCharPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QCharPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<QChar>);
        }else if(Java::QtCore::QPropertyAlias::isInstanceOf(__jni_env, __jni_object)){
            __jni_class = Java::QtCore::QPropertyAlias::getClass(__jni_env);
            typeId = &typeid(QPropertyAlias<QVariant>);
        }else{
            typeId = &typeid(QPropertyObserver);
        }
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QPropertyObserver_QUntypedPropertyData_ptr, sizeof_QPropertyObserver_shell(), alignof_QPropertyObserver_shell(), *typeId, 0, true, &__qt_delete_QPropertyObserver, nullptr, &arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// QPropertyChangeHandler::QPropertyChangeHandler()
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QPropertyChangeHandler_initialize_1native(JNIEnv *__jni_env, jclass __jni_class, jobject __jni_object){
    QTJAMBI_NATIVE_METHOD_CALL("QPropertyChangeHandler::QPropertyChangeHandler()")
    QTJAMBI_TRY{
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QPropertyChangeHandler, sizeof_QPropertyObserver_shell(), alignof_QPropertyObserver_shell(), typeid(QPropertyChangeHandler<void(*)()>), 0, true, &__qt_delete_QPropertyObserver, nullptr, nullptr);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QPropertyNotifier_initialize_1native(JNIEnv *__jni_env, jclass __jni_class, jobject __jni_object){
    QTJAMBI_NATIVE_METHOD_CALL("QPropertyNotifier::QPropertyNotifier()")
    QTJAMBI_TRY{
#if QT_VERSION >= QT_VERSION_CHECK(6,2,0)
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QPropertyNotifier, sizeof_QPropertyObserver_shell(), alignof_QPropertyObserver_shell(), typeid(QPropertyNotifier), 0, true, &__qt_delete_QPropertyObserver, nullptr, nullptr);
#else
        Q_UNUSED(__jni_class)
        Q_UNUSED(__jni_object)
        JavaException::raiseQNoImplementationException(__jni_env, "QPropertyNotifier is not available prior to Qt 6.2." QTJAMBI_STACKTRACEINFO );
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#define PRIMITIVE_PROPERTY_DATA(Boxed,jprimitive,primitive,jvalMember)\
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_Q##Boxed##PropertyData_initialize_1native\
(JNIEnv *__jni_env,\
 jclass __jni_class,\
 jobject __jni_object,\
 jprimitive val)\
{\
    QTJAMBI_NATIVE_METHOD_CALL("Q" #Boxed "PropertyData::Q" #Boxed "PropertyData()")\
    jvalue args;\
    args.jvalMember = val;\
    QTJAMBI_TRY{\
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object,\
                                         [](void* __qtjambi_ptr, JNIEnv*, jobject, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions){\
                                            Q_ASSERT(__java_arguments);\
                                            new(__qtjambi_ptr) QPropertyData<primitive>(__java_arguments->jvalMember);\
                                         },\
                                        qMax(sizeof(QUntypedPropertyData), sizeof(QPropertyData<primitive>)),\
                                        qMax(alignof(QUntypedPropertyData), alignof(QPropertyData<primitive>)),\
                                        typeid(QUntypedPropertyData), 0, false,\
                                        [](void *ptr,bool){ delete reinterpret_cast<QPropertyData<primitive> *>(ptr); }, nullptr, &args);\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
}\
extern "C" JNIEXPORT jprimitive JNICALL Java_io_qt_core_Q##Boxed##PropertyData_getValueBypassingBindings\
(JNIEnv *__jni_env,\
 jclass,\
 QtJambiNativeID thisId)\
{\
    QTJAMBI_NATIVE_METHOD_CALL("Q" #Boxed "PropertyData::getValueBypassingBindings()")\
    jprimitive _result{0};\
    QTJAMBI_TRY{\
        QPropertyData<primitive> *__qt_this = qtjambi_cast<QPropertyData<primitive>*>(thisId);\
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);\
        _result = __qt_this->valueBypassingBindings();\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return _result;\
}\
extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_Q##Boxed##PropertyData_setValueBypassingBindings\
(JNIEnv *__jni_env,\
 jclass,\
 QtJambiNativeID thisId,\
 jprimitive val\
 )\
{\
    QTJAMBI_NATIVE_METHOD_CALL("Q" #Boxed "PropertyData::setValueBypassingBindings(value)")\
    jboolean result = false;\
    QTJAMBI_TRY{\
        QPropertyData<primitive> *__qt_this = qtjambi_cast<QPropertyData<primitive>*>(thisId);\
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);\
        if(primitive(val)!=__qt_this->valueBypassingBindings()){\
            __qt_this->setValueBypassingBindings(val);\
            result = true;\
        }\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return result;\
}

PRIMITIVE_PROPERTY_DATA(Boolean,jboolean,bool,z)
PRIMITIVE_PROPERTY_DATA(Byte,jbyte,qint8,b)
PRIMITIVE_PROPERTY_DATA(Short,jshort,qint16,s)
PRIMITIVE_PROPERTY_DATA(Int,jint,qint32,i)
PRIMITIVE_PROPERTY_DATA(Long,jlong,qint64,j)
PRIMITIVE_PROPERTY_DATA(Float,jfloat,float,f)
PRIMITIVE_PROPERTY_DATA(Double,jdouble,double,d)
PRIMITIVE_PROPERTY_DATA(Char,jchar,char16_t,c)


extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QProperty_initialize_1native
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject __metaType,
 jobject val)
{
    QTJAMBI_NATIVE_METHOD_CALL("QProperty::QProperty()")
    jvalue args[2];
    args[0].l = __metaType;
    args[1].l = val;
    QTJAMBI_TRY{
        QMetaType metaType = qtjambi_cast<QMetaType>(__jni_env, __metaType);
        if(metaType.flags() & QMetaType::IsPointer){
            QtJambiShell::initialize(__jni_env, __jni_class, __jni_object,
                                             [](void* __qtjambi_ptr, JNIEnv* env, jobject, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions){
                                                Q_ASSERT(__java_arguments);
                                                void* _result;
                                                if(__java_arguments[1].l){
                                                    QMetaType metaType = qtjambi_cast<QMetaType>(env, __java_arguments[0].l);
                                                    QVariant variant = qtjambi_cast<QVariant>(env, __java_arguments[1].l);
                                                    if(variant.metaType()!=metaType && !variant.convert(metaType)){
                                                        _result = nullptr;
                                                    } else {
                                                        _result = *reinterpret_cast<void*const*>(variant.constData());
                                                    }
                                                }else{
                                                    _result = nullptr;
                                                }
                                                new (__qtjambi_ptr) QPropertyData<void*>(_result);
                                             },
                                            sizeof(QPropertyData<void*>), alignof(QPropertyData<void*>), typeid(QUntypedPropertyData), 0, false,
                                            [](void *ptr,bool){
                                                delete reinterpret_cast<QPropertyData<void*>*>(ptr);
                                            }, args);
        }else{
            QtJambiShell::initialize(__jni_env, __jni_class, __jni_object,
                                             [](void* __qtjambi_ptr, JNIEnv* env, jobject, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions){
                                                Q_ASSERT(__java_arguments);
                                                QMetaType metaType = qtjambi_cast<QMetaType>(env, __java_arguments[0].l);
                                                if(__java_arguments[1].l){
                                                    QVariant variant = qtjambi_cast<QVariant>(env, __java_arguments[1].l);
                                                    if(variant.metaType()!=metaType && !variant.convert(metaType)){
                                                        metaType.construct(__qtjambi_ptr);
                                                    }else{
                                                        metaType.construct(__qtjambi_ptr, variant.constData());
                                                    }
                                                }else{
                                                    metaType.construct(__qtjambi_ptr);
                                                }
                                                CoreAPI::registerMetaTypeOfPointer(__qtjambi_ptr, std::move(metaType));
                                             },
                                            qMax(sizeof(QUntypedPropertyData), size_t(metaType.sizeOf())), qMax(alignof(QUntypedPropertyData), size_t(metaType.alignOf())), typeid(QUntypedPropertyData), 0, false,
                                            [](void *ptr,bool){
                                                QMetaType metaType = CoreAPI::unregisterMetaTypeOfPointer(ptr);
                                                metaType.destruct(ptr);
#ifdef __cpp_sized_deallocation
                                                size_t sz = qMax(sizeof(QUntypedPropertyData), size_t(metaType.sizeOf()));
#endif
                                                size_t al = qMax(alignof(QUntypedPropertyData), size_t(metaType.alignOf()));
                                                if (al > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
#ifdef __cpp_sized_deallocation
                                                    operator delete(ptr, sz, std::align_val_t(al));
#else
                                                    operator delete(ptr, std::align_val_t(al));
#endif
                                                } else {
#ifdef __cpp_sized_deallocation
                                                    operator delete(ptr, sz);
#else
                                                    operator delete(ptr);
#endif
                                                }
                                            }, args);
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QProperty_getValueBypassingBindings(JNIEnv *__jni_env, jclass, QtJambiNativeID thisId, QtJambiNativeID metaTypeId){
    jobject _result = nullptr;
    QTJAMBI_TRY{
        void *__qt_this = QtJambiAPI::fromNativeId(thisId);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QProperty::getValueBypassingBindings()const", __qt_this)
        const QMetaType& metaType = qtjambi_cast<const QMetaType&>(metaTypeId);
        if(metaType.flags() & QMetaType::IsPointer){
            void* value = static_cast<QPropertyData<void*> *>(__qt_this)->valueBypassingBindings();
            _result = qtjambi_cast<jobject>(__jni_env, QVariant(metaType, &value));
        }else{
            switch(metaType.id()){
            case QMetaType::QByteArray:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QByteArray> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QByteArrayList:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QByteArrayList> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QString:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QString> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QStringList:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QStringList> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QVariantList:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QVariantList> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QVariantMap:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QVariantMap> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QVariantHash:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QVariantHash> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QVariantPair:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QVariantPair> *>(__qt_this)->valueBypassingBindings()); break;
            case QMetaType::QVariant:
                _result = qtjambi_cast<jobject>(__jni_env, static_cast<QPropertyData<QVariant> *>(__qt_this)->valueBypassingBindings()); break;
            default:
                _result = qtjambi_cast<jobject>(__jni_env, QVariant(metaType, __qt_this)); break;
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_core_QProperty_setValueBypassingBindings(JNIEnv *__jni_env, jclass, QtJambiNativeID thisId, QtJambiNativeID metaTypeId, jobject val){
    jboolean _result = false;
    QTJAMBI_TRY{
        void *__qt_this = QtJambiAPI::fromNativeId(thisId);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QProperty::setValueBypassingBindings(value)", __qt_this)
        const QMetaType& metaType = qtjambi_cast<const QMetaType&>(metaTypeId);
        if(metaType.flags() & QMetaType::IsPointer){
            QPropertyData<void*> *propertyPtr = static_cast<QPropertyData<void*> *>(__qt_this);
            void* _val = nullptr;
            bool compare = true;
            if(val){
                QVariant variant = qtjambi_cast<QVariant>(__jni_env, val);
                if(variant.metaType()!=metaType && !variant.convert(metaType)){
                    JavaException::raise<Java::Runtime::ClassCastException>(__jni_env, QStringLiteral("Unable to convert java object of type '%1' to '%2'.").arg(QtJambiAPI::getObjectClassName(__jni_env, val).replace('$', '.'), QLatin1String(metaType.name())) QTJAMBI_STACKTRACEINFO );
                    compare = false;
                }else
                    _val = *reinterpret_cast<void*const*>(variant.constData());
            }else{
                _val = nullptr;
            }
            if (compare && _val != propertyPtr->valueBypassingBindings()){
                propertyPtr->setValueBypassingBindings(_val);
                _result = true;
            }
        }else{
            switch(metaType.id()){
            case QMetaType::QByteArray: {
                    QPropertyData<QByteArray> *propertyPtr = static_cast<QPropertyData<QByteArray> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QByteArray>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QByteArrayList: {
                    QPropertyData<QByteArrayList> *propertyPtr = static_cast<QPropertyData<QByteArrayList> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QByteArrayList>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QString: {
                    QPropertyData<QString> *propertyPtr = static_cast<QPropertyData<QString> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QString>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QStringList: {
                    QPropertyData<QStringList> *propertyPtr = static_cast<QPropertyData<QStringList> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QStringList>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QVariantList: {
                    QPropertyData<QVariantList> *propertyPtr = static_cast<QPropertyData<QVariantList> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantList>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QVariantMap: {
                    QPropertyData<QVariantMap> *propertyPtr = static_cast<QPropertyData<QVariantMap> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantMap>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QVariantHash: {
                    QPropertyData<QVariantHash> *propertyPtr = static_cast<QPropertyData<QVariantHash> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantHash>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QVariantPair: {
                    QPropertyData<QVariantPair> *propertyPtr = static_cast<QPropertyData<QVariantPair> *>(__qt_this);
                    propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariantPair>(__jni_env, val));
                    _result = true;
                }break;
            case QMetaType::QVariant: {
                   QPropertyData<QVariant> *propertyPtr = static_cast<QPropertyData<QVariant> *>(__qt_this);
                   propertyPtr->setValueBypassingBindings(qtjambi_cast<QVariant>(__jni_env, val));
                   _result = true;
               }break;
            default: {
                   QVariant variant = val ? qtjambi_cast<QVariant>(__jni_env, val) : QVariant(metaType);
                   if(variant.metaType()!=metaType && !variant.convert(metaType)){
                       JavaException::raise<Java::Runtime::ClassCastException>(__jni_env, QStringLiteral("Unable to convert java object of type '%1' to '%2'.").arg(QtJambiAPI::getObjectClassName(__jni_env, val).replace('$', '.'), QLatin1String(metaType.name())) QTJAMBI_STACKTRACEINFO );
                        _result = false;
                   }else if(metaType.isEqualityComparable() && metaType.equals(__qt_this, variant.constData())){
                        _result = false;
                   }else{
                       metaType.destruct(__qt_this);
                       metaType.construct(__qt_this, variant.constData());
                       _result = true;
                   }
               }break;
            }
        }
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

// QModelRoleData::setData(T)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QModelRoleData_setData(JNIEnv *__jni_env, jobject _this, jobject data){
    QTJAMBI_TRY{
#if QT_CONFIG(itemmodel)
        QModelRoleData *__qt_this = QtJambiAPI::convertJavaObjectToNative<QModelRoleData>(__jni_env, _this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QModelRoleData::setData(T)", __qt_this)
        __qt_this->data() = qtjambi_cast<QVariant>(__jni_env, data);
#else
        Q_UNUSED(__this_nativeId)
        JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif // QT_CONFIG(itemmodel)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// new QByteArrayView(QByteArray)
void __qt_construct_QByteArrayView_QByteArray(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QByteArrayView(QByteArray)")
    const QByteArray& data = qtjambi_cast<const QByteArray&>(__jni_env, __java_arguments->l);
    QByteArrayView *__qt_this = new(__qtjambi_ptr) QByteArrayView(data);
    Q_UNUSED(__jni_object)
    Q_UNUSED(__jni_env)
    Q_UNUSED(__qt_this)
}

// QByteArrayView::QByteArrayView(QByteArray)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteArrayView_initialize_1native__Lio_qt_core_QByteArrayView_2Lio_qt_core_QByteArray_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject data)
{
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayView::QByteArrayView(QByteArray)")
    QTJAMBI_TRY{
        jvalue argument;
        argument.l = data;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QByteArrayView_QByteArray, sizeof(QByteArrayView), alignof(QByteArrayView), typeid(QByteArrayView), 0, false, &argument);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// new QByteArrayView(Buffer)
void __qt_construct_QByteArrayView_Buffer(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QByteArrayView(Buffer)")
    void* address = __jni_env->GetDirectBufferAddress(__java_arguments[0].l);
    jlong capacity = __jni_env->GetDirectBufferCapacity(__java_arguments->l);
    if(capacity!=-1){
        new(__qtjambi_ptr) QByteArrayView(reinterpret_cast<char*>(address)+__java_arguments[1].i, __java_arguments[1].j<0 ? capacity : qMin(capacity, __java_arguments[2].i));
    }else{
        new(__qtjambi_ptr) QByteArrayView();
    }
    Q_UNUSED(__jni_object)
}

// QByteArrayView::QByteArrayView(Buffer,qsizetype)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteArrayView_initialize_1native__Lio_qt_core_QByteArrayView_2Ljava_nio_ByteBuffer_2II
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject data, jint offset, jint length)
{
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayView::QByteArrayView(Buffer)")
    QTJAMBI_TRY{
        jvalue argument[3];
        argument[0].l = data;
        argument[1].j = offset;
        argument[2].j = length;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QByteArrayView_Buffer, sizeof(QByteArrayView), alignof(QByteArrayView), typeid(QByteArrayView), 0, false, argument);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// new QByteArrayView(Buffer,qsizetype)
void __qt_construct_QByteArrayView_Buffer_qsizetype(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QByteArrayView(Buffer)")
    PersistentJBufferConstData* bufferData = new PersistentJBufferConstData(__jni_env, __java_arguments[0].l);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(bufferData->size<char>()>0){
        __java_arguments[1].j = jlong(bufferData);
        new(__qtjambi_ptr) QByteArrayView(bufferData->data<char>(), bufferData->size<char>());
    }else{
        delete bufferData;
        new(__qtjambi_ptr) QByteArrayView();
    }
    Q_UNUSED(__jni_object)
}

// QByteArrayView::QByteArrayView(Buffer,qsizetype)
extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QByteArrayView_initialize_1native__Lio_qt_core_QByteArrayView_2Ljava_nio_ByteBuffer_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jobject data)
{
    jvalue argument[2];
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayView::QByteArrayView(Buffer)")
    QTJAMBI_TRY{
        argument[0].l = data;
        argument[1].j = 0;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QByteArrayView_Buffer_qsizetype, sizeof(QByteArrayView), alignof(QByteArrayView), typeid(QByteArrayView), 0, false, argument);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return argument[1].j;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteArrayView_purgeBuffer(JNIEnv * __jni_env, jclass, jlong pointer){
    QTJAMBI_TRY{
        PersistentJBufferConstData* bufferData = reinterpret_cast<PersistentJBufferConstData*>(pointer);
        delete bufferData;
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// new QByteArrayView(String)
void __qt_construct_QByteArrayView_String(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QByteArrayView(String)")
    PersistentJ2CStringBuffer* bufferData = new PersistentJ2CStringBuffer(__jni_env, jstring(__java_arguments[0].l));
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(bufferData->length()>0){
        __java_arguments[1].j = jlong(bufferData);
        new(__qtjambi_ptr) QByteArrayView(reinterpret_cast<const char*>(bufferData->data()), bufferData->length());
    }else{
        delete bufferData;
        new(__qtjambi_ptr) QByteArrayView();
    }
    Q_UNUSED(__jni_object)
}

// QByteArrayView::QByteArrayView(String)
extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QByteArrayView_initialize_1native__Lio_qt_core_QByteArrayView_2Ljava_lang_String_2
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jstring data)
{
    jvalue argument[2];
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayView::QByteArrayView(String)")
    QTJAMBI_TRY{
        argument[0].l = data;
        argument[1].j = 0;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QByteArrayView_String, sizeof(QByteArrayView), alignof(QByteArrayView), typeid(QByteArrayView), 0, false, argument);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return argument[1].j;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteArrayView_purgeString(JNIEnv * __jni_env, jclass, jlong pointer){
    QTJAMBI_TRY{
        PersistentJ2CStringBuffer* bufferData = reinterpret_cast<PersistentJ2CStringBuffer*>(pointer);
        delete bufferData;
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

// new QByteArrayView(byte[],int)
void __qt_construct_QByteArrayView_byte_array_int(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions)
{
    QTJAMBI_NATIVE_METHOD_CALL("construct QByteArrayView(byte[])")
    PersistentJConstByteArrayPointer* bufferData = new PersistentJConstByteArrayPointer(__jni_env, jbyteArray(__java_arguments[0].l));
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(bufferData->size()>0){
        __java_arguments[3].j = jlong(bufferData);
        new(__qtjambi_ptr) QByteArrayView(bufferData->pointer()+__java_arguments[1].i, __java_arguments[2].i<0 ? bufferData->size()-__java_arguments[1].i : qMin<jsize>(bufferData->size()-__java_arguments[1].i, __java_arguments[2].i));
    }else{
        delete bufferData;
        new(__qtjambi_ptr) QByteArrayView();
    }
    Q_UNUSED(__jni_object)
}

// QByteArrayView::QByteArrayView(byte[],int)
extern "C" JNIEXPORT jlong JNICALL Java_io_qt_core_QByteArrayView_initialize_1native__Lio_qt_core_QByteArrayView_2_3BII
(JNIEnv *__jni_env,
 jclass __jni_class,
 jobject __jni_object,
 jbyteArray data, jint offset, jint length)
{
    jvalue argument[4];
    QTJAMBI_NATIVE_METHOD_CALL("QByteArrayView::QByteArrayView(byte[])")
    QTJAMBI_TRY{
        argument[0].l = data;
        argument[1].i = offset;
        argument[2].i = length;
        argument[3].j = 0;
        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_QByteArrayView_byte_array_int, sizeof(QByteArrayView), alignof(QByteArrayView), typeid(QByteArrayView), 0, false, argument);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return argument[3].j;
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QByteArrayView_purgeBytes(JNIEnv * __jni_env, jclass, jlong pointer){
    QTJAMBI_TRY{
        PersistentJConstByteArrayPointer* bufferData = reinterpret_cast<PersistentJConstByteArrayPointer*>(pointer);
        delete bufferData;
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)
extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_nativeinterface_QAndroidApplication_runOnAndroidMainThread__Ljava_util_function_Supplier_2Lio_qt_core_QDeadlineTimer_2
(JNIEnv * env, jclass, jobject runnable, jobject timer)
{
    jobject _result{nullptr};
    QTJAMBI_TRY{
#if defined(Q_OS_ANDROID) && !defined(Q_OS_ANDROID_EMBEDDED)
        QDeadlineTimer deadlineTimer = qtjambi_cast<QDeadlineTimer>(env, timer);
        JObjectWrapper _runnable(env, runnable);
        _result = qtjambi_cast<jobject>(env, QNativeInterface::QAndroidApplication::runOnAndroidMainThread([_runnable]()->QVariant{
            if(JniEnvironment _env{300}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Supplier::get(_env, _runnable.object(_env));
                    return qtjambi_cast<QVariant>(_env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.raiseInJava(_env);
                }QTJAMBI_TRY_END
            }
            return QVariant();
        }, deadlineTimer));
#else
        Q_UNUSED(runnable)
        Q_UNUSED(timer)
        JavaException::raiseQNoImplementationException(env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_nativeinterface_QAndroidApplication_runOnAndroidMainThread__Ljava_lang_Runnable_2Lio_qt_core_QDeadlineTimer_2
(JNIEnv * env, jclass, jobject runnable, jobject timer)
{
    jobject _result{nullptr};
    QTJAMBI_TRY{
#if defined(Q_OS_ANDROID) && !defined(Q_OS_ANDROID_EMBEDDED)
        QDeadlineTimer deadlineTimer = qtjambi_cast<QDeadlineTimer>(env, timer);
        _result = qtjambi_cast<jobject>(env, QNativeInterface::QAndroidApplication::runOnAndroidMainThread([_runnable = JObjectWrapper(env, runnable)](){
            if(JniEnvironment _env{300}){
                QTJAMBI_TRY{
                    Java::Runtime::Runnable::run(_env, _runnable.object(_env));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.raiseInJava(_env);
                }QTJAMBI_TRY_END
            }
        }, deadlineTimer));
#else
        Q_UNUSED(runnable)
        Q_UNUSED(timer)
        JavaException::raiseQNoImplementationException(env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return _result;
}
#endif //QT_VERSION >= QT_VERSION_CHECK(6, 2, 0)


extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QFunctionPointer_invoke_1native
(JNIEnv * __jni_env, jclass, jobject __this,
 jobject returnType,
 jobjectArray arguments)
{
    jobject _result{nullptr};
    QTJAMBI_TRY{
        QFunctionPointer* __qt_this = QtJambiAPI::convertJavaInterfaceToNative<QFunctionPointer>(__jni_env, __this);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        QTJAMBI_NATIVE_INSTANCE_METHOD_CALL("QFunctionPointer::invoke(...)", __qt_this)
        _result = CoreAPI::invokeFunctionPointer(__jni_env, *__qt_this, returnType, arguments);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QMetaMethod_getExtraSignal
    (JNIEnv *env, jclass, QtJambiNativeID sender__id, QtJambiNativeID method__id)
{
    try{
        return CoreAPI::getExtraSignal(env, sender__id, method__id);
    }catch(const JavaException& exn){
        exn.raiseInJava(env);
    }
    return nullptr;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QFunctionPointer_cast
(JNIEnv * __jni_env, jclass, jobject function,
 jclass functionalInterface)
{
    QTJAMBI_NATIVE_METHOD_CALL("QFunctionPointer::cast(...)")
    jobject _result{nullptr};
    QTJAMBI_TRY{
        _result = CoreAPI::castFunctionPointer(__jni_env, function, functionalInterface);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return _result;
}

// links the new Java object copy to the address of function (the owner is set in Java)
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QFunctionPointer_clone_1native
(JNIEnv * __jni_env, jclass, jobject function, jobject copy)
{
    QTJAMBI_NATIVE_METHOD_CALL("QFunctionPointer::clone()")
    QTJAMBI_TRY{
        CoreAPI::cloneFunctionPointer(__jni_env, function, copy);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QFunctionPointerUtil_initializeFunctionPointer
(JNIEnv * __jni_env, jclass, jobject functionPointer, jclass functionalInterface, jobject handler)
{
    QTJAMBI_NATIVE_METHOD_CALL("QFunctionPointerUtil::initializeFunctionPointer(..)")
    QTJAMBI_TRY{
        CoreAPI::initializeFunctionPointer(__jni_env, functionPointer, functionalInterface, handler);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#if QT_CONFIG(permissions)
struct Permission{
    Qt::PermissionStatus status = Qt::PermissionStatus::Undetermined;
    QVariant data;
};

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QCoreApplication_requestPermissionSlot2
(JNIEnv * __jni_env, jclass, QtJambiNativeID this_id, jobject permission_obj, QtJambiNativeID context_id, jobject slot)
{
    QTJAMBI_TRY{
        QCoreApplication *__qt_this = qtjambi_cast<QCoreApplication*>(this_id);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        Permission pm;
        pm.data = qtjambi_cast<QVariant>(__jni_env, permission_obj);
        QObject *context = qtjambi_cast<QObject*>(context_id);
        auto functor = [_slot = JObjectWrapper(__jni_env, slot)](const QPermission & perm){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    const Permission &accessible_perm = reinterpret_cast<const Permission&>(perm);
                    Java::QtCore::QMetaObject$Slot2::invoke(env, _slot.object(env), qtjambi_cast<jobject>(env, accessible_perm.data), qtjambi_cast<jobject>(env, perm.status()));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.raiseInJava(env);
                }QTJAMBI_TRY_END
            }
        };
        if(context)
            __qt_this->requestPermission<decltype(functor)>(*reinterpret_cast<QPermission*>(&pm), context, std::move(functor));
        else
            __qt_this->requestPermission<decltype(functor)>(*reinterpret_cast<QPermission*>(&pm), std::move(functor));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QCoreApplication_requestPermissionSlot1
(JNIEnv * __jni_env, jclass, QtJambiNativeID this_id, jobject permission_obj, QtJambiNativeID context_id, jobject slot)
{
    QTJAMBI_TRY{
        QCoreApplication *__qt_this = qtjambi_cast<QCoreApplication*>(this_id);
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        Permission pm;
        pm.data = qtjambi_cast<QVariant>(__jni_env, permission_obj);
        QObject *context = qtjambi_cast<QObject*>(context_id);
        auto functor = [_slot = JObjectWrapper(__jni_env, slot)](const QPermission & perm){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::QtCore::QMetaObject$Slot1::invoke(env, _slot.object(env), qtjambi_cast<jobject>(env, perm.status()));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.raiseInJava(env);
                }QTJAMBI_TRY_END
            }
        };
        if(context)
            __qt_this->requestPermission<decltype(functor)>(*reinterpret_cast<QPermission*>(&pm), context, std::move(functor));
        else
            __qt_this->requestPermission<decltype(functor)>(*reinterpret_cast<QPermission*>(&pm), std::move(functor));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#endif
#endif

extern "C" JNIEXPORT jint JNICALL Java_io_qt_core_QNativeEvent_messageType
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)
{
    jint result{0};
    QTJAMBI_NATIVE_METHOD_CALL("QNativeEvent::messageType()")
    QTJAMBI_TRY{
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
#if defined(Q_OS_WIN)
        if(__qt_this->m_eventType=="windows_generic_MSG")
            result = 1;
        else if(__qt_this->m_eventType=="windows_dispatcher_MSG")
            result = 2;
#elif defined(Q_OS_MACOS)
        if(__qt_this->m_eventType=="mac_generic_NSEvent")
            result = 3;
        else if(__qt_this->m_eventType=="NSEvent")
            result = 4;
#elif defined(Q_OS_X11)
        if(__qt_this->m_eventType=="xcb_generic_event_t")
            result = 5;
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
        return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QNativeEvent_messagePointer
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)
{
    jobject result{0};
    QTJAMBI_NATIVE_METHOD_CALL("QNativeEvent::message")
    QTJAMBI_TRY{
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        result = QtJambiAPI::convertNativeToQNativePointer(__jni_env, __qt_this->m_message, QNativePointer::Type::Pointer, -1, 1);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
        return result;
}

#if defined(Q_OS_WIN)
#define MSG_USAGE(...) __VA_ARGS__
#else
#define MSG_USAGE(...) JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif

#define MSG_METHOD(type,name)\
extern "C" JNIEXPORT type JNICALL Java_io_qt_core_QNativeEvent_00024MSG_##name\
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)\
{\
    type result{0};\
    QTJAMBI_NATIVE_METHOD_CALL("MSG::" #name)\
    QTJAMBI_TRY{\
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);\
        MSG_USAGE(\
        MSG* msg = static_cast<MSG*>(__qt_this->m_message);\
        QtJambiAPI::checkNullPointer(__jni_env, msg);\
        result = type(msg->name);)\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return result;\
}

MSG_METHOD(jint,message)
MSG_METHOD(jlong,wParam)
MSG_METHOD(jlong,lParam)
MSG_METHOD(jint,time)
MSG_METHOD(jlong,hwnd)

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QNativeEvent_00024MSG_point
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)
{
    jobject result{0};
    QTJAMBI_NATIVE_METHOD_CALL("MSG::pt")
    QTJAMBI_TRY{
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
#if defined(Q_OS_WIN)
        MSG* msg = static_cast<MSG*>(__qt_this->m_message);
        QtJambiAPI::checkNullPointer(__jni_env, msg);
        result = qtjambi_cast<jobject>(__jni_env, QPoint{msg->pt.x, msg->pt.y});
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
        return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QNativeEvent_00024MSG_asBuffer
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)
{
    jobject result{0};
    QTJAMBI_NATIVE_METHOD_CALL("MSG::asBuffer()")
    QTJAMBI_TRY{
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
#if defined(Q_OS_WIN)
        MSG* msg = static_cast<MSG*>(__qt_this->m_message);
        QtJambiAPI::checkNullPointer(__jni_env, msg);
        result = __jni_env->NewDirectByteBuffer(msg, sizeof(MSG));
#endif
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
        return result;
}

#if defined(Q_OS_MACOS)
jint nse_type(void* message);
jobject nse_asBuffer(JNIEnv * __jni_env, void* message);
#define MM_DECL(...) __VA_ARGS__
#define MM_USAGE(...) __VA_ARGS__
#else
#define MM_DECL(...)
#define MM_USAGE(...) JavaException::raiseQNoImplementationException(__jni_env, "The method has no implementation on this platform." QTJAMBI_STACKTRACEINFO );
#endif

#define NS_EVENT_STATIC_METHOD(type,name)\
MM_DECL(type nse_##name(JNIEnv * __jni_env);)\
extern "C" JNIEXPORT type JNICALL Java_io_qt_core_QNativeEvent_00024NSEvent_##name\
    (JNIEnv * __jni_env, jclass)\
{\
    type result{0};\
    QTJAMBI_NATIVE_METHOD_CALL("NSEvent::" #name)\
    QTJAMBI_TRY{\
        MM_USAGE(result = nse_##name(__jni_env);)\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return result;\
}

#define NS_EVENT_METHOD(type,name)\
MM_DECL(type nse_##name(JNIEnv * __jni_env, void* message);)\
extern "C" JNIEXPORT type JNICALL Java_io_qt_core_QNativeEvent_00024NSEvent_##name\
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)\
{\
    type result{0};\
    QTJAMBI_NATIVE_METHOD_CALL("NSEvent::" #name)\
    QTJAMBI_TRY{\
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);\
        MM_USAGE(result = nse_##name(__jni_env, __qt_this->m_message);)\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
    return result;\
}

NS_EVENT_METHOD(jint,buttonNumber)
NS_EVENT_METHOD(jint,clickCount)
NS_EVENT_METHOD(jlong,associatedEventsMask)
NS_EVENT_METHOD(jint,modifierFlags)
NS_EVENT_METHOD(jint,type)
NS_EVENT_METHOD(jshort,subtype)
NS_EVENT_METHOD(jstring,characters)
NS_EVENT_METHOD(jstring,charactersIgnoringModifiers)
NS_EVENT_METHOD(jobject,locationInWindow)
NS_EVENT_METHOD(double,timestamp)
NS_EVENT_METHOD(jlong,window)
NS_EVENT_METHOD(jshort,keyCode)
NS_EVENT_METHOD(double,deltaX)
NS_EVENT_METHOD(double,deltaY)
NS_EVENT_METHOD(double,deltaZ)
NS_EVENT_METHOD(jboolean,hasPreciseScrollingDeltas)
NS_EVENT_METHOD(double,scrollingDeltaX)
NS_EVENT_METHOD(double,scrollingDeltaY)
NS_EVENT_METHOD(jint,momentumPhase)
NS_EVENT_METHOD(jboolean,isDirectionInvertedFromDevice)
NS_EVENT_METHOD(jboolean,isARepeat)
NS_EVENT_STATIC_METHOD(jint,doubleClickInterval)
NS_EVENT_STATIC_METHOD(jobject,mouseLocation)
NS_EVENT_STATIC_METHOD(double,keyRepeatInterval)
NS_EVENT_STATIC_METHOD(double,keyRepeatDelay)

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QNativeEvent_00024NSEvent_asBuffer
    (JNIEnv * __jni_env, jclass, const QNativeEvent *__qt_this)
{
    jobject result{0};
    QTJAMBI_NATIVE_METHOD_CALL("NSEvent::asBuffer()")
    QTJAMBI_TRY{
        QtJambiAPI::checkNullPointer(__jni_env, __qt_this);
        MM_USAGE(result = nse_asBuffer(__jni_env, __qt_this->m_message);)
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
        return result;
}

struct TypeEventFilter : ForwardedEventFilter{
    QByteArray m_eventType;
    TypeEventFilter(QtJambiNativeID nativeId, const QByteArray& eventType)
        : ForwardedEventFilter(nativeId), m_eventType(eventType) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType==m_eventType){
            if(auto filter = ForwardedEventFilter::filter())
                return filter->nativeEventFilter(eventType, message, result);
        }
        return false;
    }
};

struct TypesEventFilter : ForwardedEventFilter{
    QSet<QByteArray> m_eventTypes;
    TypesEventFilter(QtJambiNativeID nativeId, const QSet<QByteArray>& eventTypes)
        : ForwardedEventFilter(nativeId), m_eventTypes(eventTypes) {}
    TypesEventFilter(QtJambiNativeID nativeId, QSet<QByteArray>&& eventTypes)
        : ForwardedEventFilter(nativeId), m_eventTypes(std::move(eventTypes)) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(m_eventTypes.contains(eventType)){
            if(auto filter = ForwardedEventFilter::filter())
                return filter->nativeEventFilter(eventType, message, result);
        }
        return false;
    }
};

#if defined(Q_OS_WIN)
struct WindowsMSGEventFilter : ForwardedEventFilter{
    WindowsMSGEventFilter(QtJambiNativeID nativeId)
        : ForwardedEventFilter(nativeId) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="windows_generic_MSG" || eventType=="windows_dispatcher_MSG"){
            if(auto filter = ForwardedEventFilter::filter())
                return filter->nativeEventFilter(eventType, message, result);
        }
        return false;
    }
};

struct WindowsMSGMessageEventFilter : ForwardedEventFilter{
    quint32 m_message;
    WindowsMSGMessageEventFilter(QtJambiNativeID nativeId, quint32 message)
        : ForwardedEventFilter(nativeId), m_message(message) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="windows_generic_MSG" || eventType=="windows_dispatcher_MSG"){
            MSG* msg = static_cast<MSG*>(message);
            if(msg && m_message==msg->message){
                if(auto filter = ForwardedEventFilter::filter())
                    return filter->nativeEventFilter(eventType, message, result);
            }
        }
        return false;
    }
};

struct WindowsMSGMessagesEventFilter : ForwardedEventFilter{
    QSet<quint32> m_messages;
    WindowsMSGMessagesEventFilter(QtJambiNativeID nativeId, const QSet<quint32>& messages)
        : ForwardedEventFilter(nativeId), m_messages(messages) {}
    WindowsMSGMessagesEventFilter(QtJambiNativeID nativeId, QSet<quint32>&& messages)
        : ForwardedEventFilter(nativeId), m_messages(std::move(messages)) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="windows_generic_MSG" || eventType=="windows_dispatcher_MSG"){
            MSG* msg = static_cast<MSG*>(message);
            if(msg && m_messages.contains(msg->message)){
                if(auto filter = ForwardedEventFilter::filter())
                    return filter->nativeEventFilter(eventType, message, result);
            }
        }
        return false;
    }
};
#elif defined(Q_OS_MACOS)
struct MacNSEventFilter : ForwardedEventFilter{
    MacNSEventFilter(QtJambiNativeID nativeId)
        : ForwardedEventFilter(nativeId) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="mac_generic_NSEvent" || eventType=="NSEvent"){
            if(auto filter = ForwardedEventFilter::filter())
                return filter->nativeEventFilter(eventType, message, result);
        }
        return false;
    }
};

struct MacNSTypeEventFilter : ForwardedEventFilter{
    qint32 m_type;
    MacNSTypeEventFilter(QtJambiNativeID nativeId, qint32 type)
        : ForwardedEventFilter(nativeId), m_type(type) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="mac_generic_NSEvent" || eventType=="NSEvent"){
            if(message && m_type==nse_type(message)){
                if(auto filter = ForwardedEventFilter::filter())
                    return filter->nativeEventFilter(eventType, message, result);
            }
        }
        return false;
    }
};

struct MacNSTypesEventFilter : ForwardedEventFilter{
    QSet<qint32> m_types;
    MacNSTypesEventFilter(QtJambiNativeID nativeId, const QSet<qint32>& types)
        : ForwardedEventFilter(nativeId), m_types(types) {}
    MacNSTypesEventFilter(QtJambiNativeID nativeId, QSet<qint32>&& types)
        : ForwardedEventFilter(nativeId), m_types(std::move(types)) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override {
        if(eventType=="mac_generic_NSEvent" || eventType=="NSEvent"){
            if(message && m_types.contains(nse_type(message))){
                if(auto filter = ForwardedEventFilter::filter())
                    return filter->nativeEventFilter(eventType, message, result);
            }
        }
        return false;
    }
};
#endif

namespace Java{
namespace QtCore
{
QTJAMBI_REPOSITORY_DECLARE_CLASS(QAbstractNativeEventFilter$ConcreteWrapper,
                             QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(_rc_filter))
QTJAMBI_REPOSITORY_DEFINE_CLASS(io/qt/core,QAbstractNativeEventFilter$ConcreteWrapper,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(_rc_filter,Ljava/lang/Object;)
                                )
}
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveEventFilterEventType
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, QtJambiNativeID eventType)
{
    jobject result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveEventFilterEventType(...)")
    QTJAMBI_TRY {
        const QByteArray& __qt_eventType = qtjambi_cast<const QByteArray&>(__jni_env, eventType);
        QAbstractNativeEventFilter * __qt_result = new TypeEventFilter(filter, __qt_eventType);
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveEventFilterEventTypes
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, QtJambiNativeID eventTypes)
{
    jobject result{nullptr};
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveEventFilterEventTypes(...)")
    QTJAMBI_TRY {
        QSet<QByteArray>& __qt_eventTypes = qtjambi_cast<QSet<QByteArray>&>(__jni_env, eventTypes);
        QAbstractNativeEventFilter * __qt_result = new TypesEventFilter(filter, std::move(__qt_eventTypes));
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveWindowsMSGEventFilter
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter)
{
    jobject result{nullptr};
#if defined(Q_OS_WIN)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveWindowsMSGEventFilter(...)")
    QTJAMBI_TRY {
        QAbstractNativeEventFilter * __qt_result = new WindowsMSGEventFilter(filter);
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveWindowsMSGEventFilterMessage
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, jint message)
{
    jobject result{nullptr};
#if defined(Q_OS_WIN)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveWindowsMSGEventFilterMessage(...)")
    QTJAMBI_TRY {
        QAbstractNativeEventFilter * __qt_result = new WindowsMSGMessageEventFilter(filter, message);
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
    Q_UNUSED(message)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveWindowsMSGEventFilterMessages
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, QtJambiNativeID messages)
{
    jobject result{nullptr};
#if defined(Q_OS_WIN)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveWindowsMSGEventFilterMessages(...)")
    QTJAMBI_TRY {
        QSet<quint32>& __qt_messages = qtjambi_cast<QSet<quint32>&>(__jni_env, messages);
        QAbstractNativeEventFilter * __qt_result = new WindowsMSGMessagesEventFilter(filter, std::move(__qt_messages));
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
    Q_UNUSED(messages)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveMacNSEventFilter
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter)
{
    jobject result{nullptr};
#if defined(Q_OS_MACOS)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveMacNSEventFilter(...)")
    QTJAMBI_TRY {
        QAbstractNativeEventFilter * __qt_result = new MacNSEventFilter(filter);
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveMacNSEventFilterType
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, jint type)
{
    jobject result{nullptr};
#if defined(Q_OS_MACOS)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveMacNSEventFilterType(...)")
    QTJAMBI_TRY {
        QAbstractNativeEventFilter * __qt_result = new MacNSTypeEventFilter(filter, type);
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
    Q_UNUSED(type)
#endif
    return result;
}

extern "C" JNIEXPORT jobject JNICALL Java_io_qt_core_QAbstractNativeEventFilter_asSelectiveMacNSEventFilterTypes
    (JNIEnv *__jni_env,
        jclass,
        QtJambiNativeID filter, QtJambiNativeID types)
{
    jobject result{nullptr};
#if defined(Q_OS_MACOS)
    QTJAMBI_NATIVE_METHOD_CALL("QAbstractNativeEventFilter::asSelectiveMacNSEventFilterTypes(...)")
    QTJAMBI_TRY {
        QSet<qint32>& __qt_messages = qtjambi_cast<QSet<qint32>&>(__jni_env, types);
        QAbstractNativeEventFilter * __qt_result = new MacNSTypesEventFilter(filter, std::move(__qt_messages));
        result = qtjambi_cast<jobject>(__jni_env, __qt_result);
        QtJambiAPI::setJavaOwnership(__jni_env, result);
        Java::QtCore::QAbstractNativeEventFilter$ConcreteWrapper::set__rc_filter(__jni_env, result, CoreAPI::javaObject(filter, __jni_env));
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
#else
    Q_UNUSED(__jni_env)
    Q_UNUSED(filter)
    Q_UNUSED(types)
#endif
    return result;
}

struct Dummy{
    QVariantAnimation::Interpolator func;
    int interpolationType;
};

using DummyFunction = QVariant (*)(const Dummy &from, const Dummy &to, qreal progress);

union DummyU{
    DummyU(DummyFunction _func) : func(_func) {}
    DummyU(Dummy* _dummy) : dummy(_dummy) {}
    operator QVariantAnimation::Interpolator() { return dummy->func; }
    operator int() { return dummy->interpolationType; }
    operator DummyFunction() { return func; };
private:
    DummyFunction func;
    Dummy* dummy;
};

template <>
void qRegisterAnimationInterpolator<Dummy>(DummyFunction func) {
    DummyU u(func);
    QVariantAnimation::registerInterpolator(u, u);
}

void qRegisterAnimationInterpolator(QVariantAnimation::Interpolator interpolator, int interpolationType){
    Dummy d{interpolator, interpolationType};
    DummyU u{&d};
    qRegisterAnimationInterpolator<Dummy>(u);
}

QVariantAnimation::Interpolator createInterpolator(std::function<QVariant(const void*, const void*, qreal)> &&fun, int metaType){
    // registering again for the same meta type replaces the interpolator (like QVariantAnimation::registerInterpolator)
    return qtjambi_function_pointer<14,QVariant(const void*, const void*, qreal)>(std::move(fun), metaType, nullptr, nullptr, true);
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QVariantAnimation_registerAnimationInterpolator
(JNIEnv *__jni_env, jclass, jobject functor, int metaType)
{
    QTJAMBI_NATIVE_METHOD_CALL("qRegisterAnimationInterpolator(QVariantAnimation::Interpolator,int)")
    QTJAMBI_TRY {
        QVariantAnimation::Interpolator interpolator = createInterpolator([metaType = QMetaType(metaType), functor = JObjectWrapper(__jni_env, functor)](const void* from, const void* to, qreal progress) -> QVariant{
            if(JniEnvironmentExceptionHandler env{256}){
                QTJAMBI_TRY {
                    jobject _from = CoreAPI::convertToJavaObject(env, metaType, from);
                    jobject _to = CoreAPI::convertToJavaObject(env, metaType, to);
                    jobject result = Java::QtCore::QVariantAnimation$Interpolator::compute(env, functor.object(env), _from, _to, progress);
                    return qtjambi_cast<QVariant>(env, result);
                }QTJAMBI_CATCH(const JavaException& exn){
                    env.handleException(exn, "qRegisterAnimationInterpolator(QVariantAnimation::Interpolator,int)");
                }QTJAMBI_TRY_END
            }
            return {};
        }, metaType);
        qRegisterAnimationInterpolator(interpolator, metaType);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }QTJAMBI_TRY_END
}

#define PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(P,Ptype,ptype)\
extern "C" JNIEXPORT void JNICALL Java_io_qt_core_QVariantAnimation_registerAnimationInterpolator##P\
(JNIEnv *__jni_env, jclass, jobject functor)\
{\
    QTJAMBI_NATIVE_METHOD_CALL("qRegisterAnimationInterpolator(QVariantAnimation::Interpolator,int)")\
    int metaType = qMetaTypeId<ptype>();\
    QTJAMBI_TRY {\
        QVariantAnimation::Interpolator interpolator = createInterpolator([functor = JObjectWrapper(__jni_env, functor)](const void* from, const void* to, qreal progress) -> QVariant{\
            if(JniEnvironmentExceptionHandler env{256}){\
                QTJAMBI_TRY {\
                    return QVariant::fromValue<ptype>(Java::QtCore::QVariantAnimation$##Ptype##Interpolator::compute(env, functor.object(env), reinterpret_value_cast<ptype>(from), reinterpret_value_cast<ptype>(to), progress));\
                }QTJAMBI_CATCH(const JavaException& exn){\
                    env.handleException(exn, "qRegisterAnimationInterpolator(QVariantAnimation::Interpolator,int)");\
                }QTJAMBI_TRY_END\
            }\
            return {};\
        }, metaType);\
        qRegisterAnimationInterpolator(interpolator, metaType);\
    }QTJAMBI_CATCH(const JavaException& exn){\
        exn.raiseInJava(__jni_env);\
    }QTJAMBI_TRY_END\
}

PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(I,Int,int)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(L,Long,qlonglong)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(B,Byte,char)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(S,Short,short)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(Z,Boolean,bool)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(C,Char,char16_t)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(F,Float,float)
PRIMITIVE_TYPED_REGISTER_ANIMATION_INTERPOLATOR(D,Double,double)

void __qt_delete_QUntypedPropertyBinding(void *ptr, bool isShell);
void __qt_delete_QUntypedBindable(void *ptr, bool isShell);
void __qt_delete_QPropertyObserver(void *ptr, bool isShell);

// Static type entries of the hand written QtCore types, injected into metainfo.cpp (see InjectStaticTypeEntry in the type system)

// QBindable<T>: polymorphic subtypes of QUntypedBindable
struct QtCoreAccessBindable : QUntypedBindable{
    const QtPrivate::QBindableInterface *iface() const{
        return QUntypedBindable::iface;
    }
};
static bool polymorphy_handler_impl_QBindable_bool(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.id()==QMetaType::Bool;
    }
    return false;
}
static void load_meta_info_impl_QBindable_bool(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_bool[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_bool, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_bool{
    &typeid(QBindable<bool>), "QBindable<bool>", "io/qt/core/QBooleanBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<bool>), alignof(QBindable<bool>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<bool>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_bool,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<bool>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<bool>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_bool, sizeof(static_polymorphy_handlers_impl_QBindable_bool)/sizeof(static_polymorphy_handlers_impl_QBindable_bool[0])
};

static bool polymorphy_handler_impl_QBindable_qint8(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==1
                && (metaType.id()==QMetaType::SChar
                    || metaType.id()==QMetaType::Char
                    || metaType.id()==QMetaType::UChar);
    }
    return false;
}
static void load_meta_info_impl_QBindable_qint8(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_qint8[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_qint8, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_qint8{
    &typeid(QBindable<qint8>), "QBindable<qint8>", "io/qt/core/QByteBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<qint8>), alignof(QBindable<qint8>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<qint8>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_qint8,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<qint8>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<qint8>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_qint8, sizeof(static_polymorphy_handlers_impl_QBindable_qint8)/sizeof(static_polymorphy_handlers_impl_QBindable_qint8[0])
};

static bool polymorphy_handler_impl_QBindable_QChar(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==2
                && (metaType.id()==QMetaType::QChar);
    }
    return false;
}
static void load_meta_info_impl_QBindable_QChar(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_QChar[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_QChar, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_QChar{
    &typeid(QBindable<QChar>), "QBindable<QChar>", "io/qt/core/QCharBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<QChar>), alignof(QBindable<QChar>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<QChar>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_QChar,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<QChar>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<QChar>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_QChar, sizeof(static_polymorphy_handlers_impl_QBindable_QChar)/sizeof(static_polymorphy_handlers_impl_QBindable_QChar[0])
};

static bool polymorphy_handler_impl_QBindable_char16_t(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==2
                && (metaType.id()==QMetaType::Char16);
    }
    return false;
}
static void load_meta_info_impl_QBindable_char16_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_char16_t[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_char16_t, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_char16_t{
    &typeid(QBindable<char16_t>), "QBindable<char16_t>", "io/qt/core/QCharBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<char16_t>), alignof(QBindable<char16_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<char16_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_char16_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<char16_t>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<char16_t>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_char16_t, sizeof(static_polymorphy_handlers_impl_QBindable_char16_t)/sizeof(static_polymorphy_handlers_impl_QBindable_char16_t[0])
};

static bool polymorphy_handler_impl_QBindable_qint16(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==2
                && (metaType.id()==QMetaType::Short
                    || metaType.id()==QMetaType::UShort);
    }
    return false;
}
static void load_meta_info_impl_QBindable_qint16(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_qint16[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_qint16, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_qint16{
    &typeid(QBindable<qint16>), "QBindable<qint16>", "io/qt/core/QShortBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<qint16>), alignof(QBindable<qint16>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<qint16>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_qint16,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<qint16>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<qint16>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_qint16, sizeof(static_polymorphy_handlers_impl_QBindable_qint16)/sizeof(static_polymorphy_handlers_impl_QBindable_qint16[0])
};

static bool polymorphy_handler_impl_QBindable_qint32(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==4
                && (metaType.id()==QMetaType::Int
                    || metaType.id()==QMetaType::UInt
                    || metaType.id()==QMetaType::Long
                    || metaType.id()==QMetaType::ULong
                    || metaType.id()==QMetaType::Char32);
    }
    return false;
}
static void load_meta_info_impl_QBindable_qint32(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_qint32[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_qint32, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_qint32{
    &typeid(QBindable<qint32>), "QBindable<qint32>", "io/qt/core/QIntBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<qint32>), alignof(QBindable<qint32>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<qint32>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_qint32,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<qint32>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<qint32>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_qint32, sizeof(static_polymorphy_handlers_impl_QBindable_qint32)/sizeof(static_polymorphy_handlers_impl_QBindable_qint32[0])
};

static bool polymorphy_handler_impl_QBindable_qint64(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==8
                && (metaType.id()==QMetaType::Long
                    || metaType.id()==QMetaType::LongLong
                    || metaType.id()==QMetaType::ULong
                    || metaType.id()==QMetaType::ULongLong);
    }
    return false;
}
static void load_meta_info_impl_QBindable_qint64(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_qint64[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_qint64, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_qint64{
    &typeid(QBindable<qint64>), "QBindable<qint64>", "io/qt/core/QLongBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<qint64>), alignof(QBindable<qint64>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<qint64>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_qint64,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<qint64>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<qint64>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_qint64, sizeof(static_polymorphy_handlers_impl_QBindable_qint64)/sizeof(static_polymorphy_handlers_impl_QBindable_qint64[0])
};

static bool polymorphy_handler_impl_QBindable_char32_t(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType==QMetaType::fromType<char32_t>();
    }
    return false;
}
static void load_meta_info_impl_QBindable_char32_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_char32_t[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_char32_t, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_char32_t{
    &typeid(QBindable<char32_t>), "QBindable<char32_t>", "io/qt/core/QIntBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<char32_t>), alignof(QBindable<char32_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<char32_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_char32_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<char32_t>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<char32_t>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_char32_t, sizeof(static_polymorphy_handlers_impl_QBindable_char32_t)/sizeof(static_polymorphy_handlers_impl_QBindable_char32_t[0])
};

static bool polymorphy_handler_impl_QBindable_float(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==4
                && (metaType.id()==QMetaType::Float
                    || metaType.id()==QMetaType::Double);
    }
    return false;
}
static void load_meta_info_impl_QBindable_float(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_float[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_float, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_float{
    &typeid(QBindable<float>), "QBindable<float>", "io/qt/core/QFloatBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<float>), alignof(QBindable<float>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<float>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_float,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<float>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<float>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_float, sizeof(static_polymorphy_handlers_impl_QBindable_float)/sizeof(static_polymorphy_handlers_impl_QBindable_float[0])
};

static bool polymorphy_handler_impl_QBindable_double(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return metaType.sizeOf()==8
                && (metaType.id()==QMetaType::Float
                    || metaType.id()==QMetaType::Double);
    }
    return false;
}
static void load_meta_info_impl_QBindable_double(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_double[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_double, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_double{
    &typeid(QBindable<double>), "QBindable<double>", "io/qt/core/QDoubleBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<double>), alignof(QBindable<double>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<double>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_double,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<double>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<double>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_double, sizeof(static_polymorphy_handlers_impl_QBindable_double)/sizeof(static_polymorphy_handlers_impl_QBindable_double[0])
};

static bool polymorphy_handler_impl_QBindable_QVariant(void *ptr, qintptr& offset){
    QtCoreAccessBindable *bindable = reinterpret_cast<QtCoreAccessBindable *>(ptr);
    Q_ASSERT(bindable);
    offset = 0;
    if(bindable->iface()
            && bindable->iface()->metaType){
        QMetaType metaType = bindable->iface()->metaType();
        return !(metaType.id()==QMetaType::SChar
                    || metaType.id()==QMetaType::Char
                    || metaType.id()==QMetaType::UChar
                    || metaType.id()==QMetaType::QChar
                    || metaType.id()==QMetaType::Char16
                    || metaType.id()==QMetaType::Short
                    || metaType.id()==QMetaType::UShort
                    || metaType.id()==QMetaType::Int
                    || metaType.id()==QMetaType::UInt
                    || metaType.id()==QMetaType::Char32
                    || metaType.id()==QMetaType::Long
                    || metaType.id()==QMetaType::LongLong
                    || metaType.id()==QMetaType::ULong
                    || metaType.id()==QMetaType::ULongLong
                    || metaType.id()==QMetaType::Float
                    || metaType.id()==QMetaType::Double
                    || metaType.id()==QMetaType::Bool
                    || metaType.id()==QMetaType::Void
                    || metaType.id()==QMetaType::UnknownType);
    }
    return false;
}
static void load_meta_info_impl_QBindable_QVariant(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedBindable);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QBindable_QVariant[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedBindable), &polymorphy_handler_impl_QBindable_QVariant, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QBindable_QVariant{
    &typeid(QBindable<QVariant>), "QBindable<QVariant>", "io/qt/core/QBindable", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QBindable<QVariant>), alignof(QBindable<QVariant>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QBindable<QVariant>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QBindable_QVariant,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QBindable<QVariant>>,
    RegistryAPI::Private::hashFunctionOf<QBindable<QVariant>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QBindable_QVariant, sizeof(static_polymorphy_handlers_impl_QBindable_QVariant)/sizeof(static_polymorphy_handlers_impl_QBindable_QVariant[0])
};

// QPropertyBinding<T>: polymorphic subtypes of QUntypedPropertyBinding
static bool polymorphy_handler_impl_QPropertyBinding_bool(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.id()==QMetaType::Bool;
}
static void load_meta_info_impl_QPropertyBinding_bool(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_bool[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_bool, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_bool{
    &typeid(QPropertyBinding<bool>), "QPropertyBinding<bool>", "io/qt/core/QBooleanPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<bool>), alignof(QPropertyBinding<bool>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<bool>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_bool,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<bool>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<bool>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_bool, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_bool)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_bool[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_qint8(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==1
            && (metaType.id()==QMetaType::SChar
                || metaType.id()==QMetaType::Char
                || metaType.id()==QMetaType::UChar);
}
static void load_meta_info_impl_QPropertyBinding_qint8(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_qint8[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_qint8, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_qint8{
    &typeid(QPropertyBinding<qint8>), "QPropertyBinding<qint8>", "io/qt/core/QBytePropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<qint8>), alignof(QPropertyBinding<qint8>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<qint8>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_qint8,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<qint8>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<qint8>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_qint8, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint8)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint8[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_QChar(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==2
            && (metaType.id()==QMetaType::QChar
                || metaType.id()==QMetaType::Char16);
}
static void load_meta_info_impl_QPropertyBinding_QChar(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_QChar[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_QChar, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_QChar{
    &typeid(QPropertyBinding<QChar>), "QPropertyBinding<QChar>", "io/qt/core/QCharPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<QChar>), alignof(QPropertyBinding<QChar>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<QChar>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_QChar,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<QChar>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<QChar>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_QChar, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_QChar)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_QChar[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_qint16(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==2
            && (metaType.id()==QMetaType::Short
                || metaType.id()==QMetaType::UShort);
}
static void load_meta_info_impl_QPropertyBinding_qint16(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_qint16[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_qint16, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_qint16{
    &typeid(QPropertyBinding<qint16>), "QPropertyBinding<qint16>", "io/qt/core/QShortPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<qint16>), alignof(QPropertyBinding<qint16>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<qint16>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_qint16,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<qint16>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<qint16>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_qint16, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint16)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint16[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_qint32(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==4
            && (metaType.id()==QMetaType::Int
                || metaType.id()==QMetaType::UInt
                || metaType.id()==QMetaType::Long
                || metaType.id()==QMetaType::ULong
                || metaType.id()==QMetaType::Char32);
}
static void load_meta_info_impl_QPropertyBinding_qint32(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_qint32[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_qint32, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_qint32{
    &typeid(QPropertyBinding<qint32>), "QPropertyBinding<qint32>", "io/qt/core/QIntPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<qint32>), alignof(QPropertyBinding<qint32>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<qint32>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_qint32,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<qint32>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<qint32>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_qint32, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint32)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint32[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_qint64(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==8
            && (metaType.id()==QMetaType::Long
                || metaType.id()==QMetaType::LongLong
                || metaType.id()==QMetaType::ULong
                || metaType.id()==QMetaType::ULongLong);
}
static void load_meta_info_impl_QPropertyBinding_qint64(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_qint64[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_qint64, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_qint64{
    &typeid(QPropertyBinding<qint64>), "QPropertyBinding<qint64>", "io/qt/core/QLongPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<qint64>), alignof(QPropertyBinding<qint64>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<qint64>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_qint64,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<qint64>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<qint64>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_qint64, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint64)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_qint64[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_float(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==4
            && (metaType.id()==QMetaType::Float
                || metaType.id()==QMetaType::Double);
}
static void load_meta_info_impl_QPropertyBinding_float(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_float[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_float, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_float{
    &typeid(QPropertyBinding<float>), "QPropertyBinding<float>", "io/qt/core/QFloatPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<float>), alignof(QPropertyBinding<float>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<float>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_float,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<float>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<float>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_float, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_float)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_float[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_double(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return metaType.sizeOf()==8
            && (metaType.id()==QMetaType::Float
                || metaType.id()==QMetaType::Double);
}
static void load_meta_info_impl_QPropertyBinding_double(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_double[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_double, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_double{
    &typeid(QPropertyBinding<double>), "QPropertyBinding<double>", "io/qt/core/QDoublePropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<double>), alignof(QPropertyBinding<double>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<double>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_double,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<double>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<double>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_double, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_double)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_double[0])
};

static bool polymorphy_handler_impl_QPropertyBinding_QVariant(void *ptr, qintptr& offset){
    QUntypedPropertyBinding *binding = reinterpret_cast<QUntypedPropertyBinding *>(ptr);
    Q_ASSERT(binding);
    offset = 0;
    QMetaType metaType = binding->valueMetaType();
    return !(metaType.id()==QMetaType::SChar
                || metaType.id()==QMetaType::Char
                || metaType.id()==QMetaType::UChar
                || metaType.id()==QMetaType::QChar
                || metaType.id()==QMetaType::Char16
                || metaType.id()==QMetaType::Short
                || metaType.id()==QMetaType::UShort
                || metaType.id()==QMetaType::Int
                || metaType.id()==QMetaType::UInt
                || metaType.id()==QMetaType::Char32
                || metaType.id()==QMetaType::Long
                || metaType.id()==QMetaType::LongLong
                || metaType.id()==QMetaType::ULong
                || metaType.id()==QMetaType::ULongLong
                || metaType.id()==QMetaType::Float
                || metaType.id()==QMetaType::Double
                || metaType.id()==QMetaType::Void
                || metaType.id()==QMetaType::UnknownType);
}
static void load_meta_info_impl_QPropertyBinding_QVariant(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QPropertyBinding_QVariant[] = {
    RegistryAPI::StaticPolymorphyHandler{&typeid(QUntypedPropertyBinding), &polymorphy_handler_impl_QPropertyBinding_QVariant, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
};
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_QVariant{
    &typeid(QPropertyBinding<QVariant>), "QPropertyBinding<QVariant>", "io/qt/core/QPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<QVariant>), alignof(QPropertyBinding<QVariant>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<QVariant>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_QVariant,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<QVariant>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<QVariant>>(),
    RegistryAPI::no_nestedEntries, 0,
    static_polymorphy_handlers_impl_QPropertyBinding_QVariant, sizeof(static_polymorphy_handlers_impl_QPropertyBinding_QVariant)/sizeof(static_polymorphy_handlers_impl_QPropertyBinding_QVariant[0])
};

static void load_meta_info_impl_QPropertyBinding_char32_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_char32_t{
    &typeid(QPropertyBinding<char32_t>), "QPropertyBinding<char32_t>", "io/qt/core/QIntPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<char32_t>), alignof(QPropertyBinding<char32_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<char32_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_char32_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<char32_t>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<char32_t>>()
};

static void load_meta_info_impl_QPropertyBinding_char16_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QUntypedPropertyBinding);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyBinding_char16_t{
    &typeid(QPropertyBinding<char16_t>), "QPropertyBinding<char16_t>", "io/qt/core/QCharPropertyBinding", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyBinding<char16_t>), alignof(QPropertyBinding<char16_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyBinding<char16_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyBinding_char16_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyBinding<char16_t>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyBinding<char16_t>>()
};

// QPropertyAlias<T>
static void load_meta_info_impl_QPropertyAlias_bool(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_bool{
    &typeid(QPropertyAlias<bool>), "QPropertyAlias<bool>", "io/qt/core/QBooleanPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<bool>), alignof(QPropertyAlias<bool>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<bool>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_bool,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<bool>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<bool>>()
};

static void load_meta_info_impl_QPropertyAlias_qint8(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_qint8{
    &typeid(QPropertyAlias<qint8>), "QPropertyAlias<qint8>", "io/qt/core/QBytePropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<qint8>), alignof(QPropertyAlias<qint8>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<qint8>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_qint8,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<qint8>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<qint8>>()
};

static void load_meta_info_impl_QPropertyAlias_qint16(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_qint16{
    &typeid(QPropertyAlias<qint16>), "QPropertyAlias<qint16>", "io/qt/core/QShortPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<qint16>), alignof(QPropertyAlias<qint16>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<qint16>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_qint16,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<qint16>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<qint16>>()
};

static void load_meta_info_impl_QPropertyAlias_qint32(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_qint32{
    &typeid(QPropertyAlias<qint32>), "QPropertyAlias<qint32>", "io/qt/core/QIntPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<qint32>), alignof(QPropertyAlias<qint32>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<qint32>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_qint32,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<qint32>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<qint32>>()
};

static void load_meta_info_impl_QPropertyAlias_char32_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_char32_t{
    &typeid(QPropertyAlias<char32_t>), "QPropertyAlias<char32_t>", "io/qt/core/QIntPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<char32_t>), alignof(QPropertyAlias<char32_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<char32_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_char32_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<char32_t>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<char32_t>>()
};

static void load_meta_info_impl_QPropertyAlias_qint64(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_qint64{
    &typeid(QPropertyAlias<qint64>), "QPropertyAlias<qint64>", "io/qt/core/QLongPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<qint64>), alignof(QPropertyAlias<qint64>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<qint64>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_qint64,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<qint64>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<qint64>>()
};

static void load_meta_info_impl_QPropertyAlias_float(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_float{
    &typeid(QPropertyAlias<float>), "QPropertyAlias<float>", "io/qt/core/QFloatPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<float>), alignof(QPropertyAlias<float>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<float>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_float,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<float>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<float>>()
};

static void load_meta_info_impl_QPropertyAlias_double(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_double{
    &typeid(QPropertyAlias<double>), "QPropertyAlias<double>", "io/qt/core/QDoublePropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<double>), alignof(QPropertyAlias<double>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<double>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_double,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<double>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<double>>()
};

static void load_meta_info_impl_QPropertyAlias_QChar(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_QChar{
    &typeid(QPropertyAlias<QChar>), "QPropertyAlias<QChar>", "io/qt/core/QCharPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<QChar>), alignof(QPropertyAlias<QChar>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<QChar>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_QChar,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<QChar>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<QChar>>()
};

static void load_meta_info_impl_QPropertyAlias_char16_t(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_char16_t{
    &typeid(QPropertyAlias<char16_t>), "QPropertyAlias<char16_t>", "io/qt/core/QCharPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<char16_t>), alignof(QPropertyAlias<char16_t>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<char16_t>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_char16_t,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<char16_t>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<char16_t>>()
};

static void load_meta_info_impl_QPropertyAlias_QVariant(RegistryAPI::TypeRegistry& registry){
    registry.setDeleter(&__qt_delete_QPropertyObserver);
}
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyAlias_QVariant{
    &typeid(QPropertyAlias<QVariant>), "QPropertyAlias<QVariant>", "io/qt/core/QPropertyAlias", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyAlias<QVariant>), alignof(QPropertyAlias<QVariant>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyAlias<QVariant>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyAlias_QVariant,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QPropertyAlias<QVariant>>,
    RegistryAPI::Private::hashFunctionOf<QPropertyAlias<QVariant>>()
};

static void load_meta_info_impl_QPropertyChangeHandler(RegistryAPI::TypeRegistry& registry){
    using namespace RegistryAPI;
    registry.setConstructorInfos(&__qt_destruct_QPropertyObserver, {
        ConstructorInfo{&__qt_construct_QPropertyChangeHandler, nullptr}
    });
    registry.setDeleter(&__qt_delete_QPropertyObserver);
    registry.setSizeOfShell(sizeof_QPropertyObserver_shell(), alignof_QPropertyObserver_shell());
}

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyChangeHandler{
    &typeid(QPropertyChangeHandler<void(*)()>), "QPropertyChangeHandler", "io/qt/core/QPropertyChangeHandler", RegistryAPI::StaticTypeKind::ObjectType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyChangeHandler<void(*)()>), alignof(QPropertyChangeHandler<void(*)()>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyChangeHandler<void(*)()>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyChangeHandler
};

#if QT_VERSION >= QT_VERSION_CHECK(6,2,0)
static void load_meta_info_impl_QPropertyNotifier(RegistryAPI::TypeRegistry& registry){
    using namespace RegistryAPI;
    registry.setConstructorInfos(&__qt_destruct_QPropertyObserver, {
        ConstructorInfo{&__qt_construct_QPropertyNotifier, nullptr}
    });
    registry.setDeleter(&__qt_delete_QPropertyObserver);
    registry.setSizeOfShell(sizeof_QPropertyObserver_shell(), alignof_QPropertyObserver_shell());
}

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPropertyNotifier{
    &typeid(QPropertyNotifier), "QPropertyNotifier", "io/qt/core/QPropertyNotifier", RegistryAPI::StaticTypeKind::ObjectType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QPropertyNotifier), alignof(QPropertyNotifier),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPropertyNotifier>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QPropertyNotifier
};
#endif // QT_VERSION >= QT_VERSION_CHECK(6,2,0)

#if QT_VERSION >= QT_VERSION_CHECK(6, 3, 0) && !((QT_VERSION >= QT_VERSION_CHECK(6, 5, 5) && QT_VERSION < QT_VERSION_CHECK(6, 6, 0)) || QT_VERSION >= QT_VERSION_CHECK(6, 6, 3))
// QOperatingSystemVersionBase is QOperatingSystemVersion in Java
// only for Qt versions in which QOperatingSystemVersionBase is not generated (the generated entry provides deleter and constructors)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QOperatingSystemVersionBase{
    &typeid(QOperatingSystemVersionBase), "QOperatingSystemVersion", "io/qt/core/QOperatingSystemVersion", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QOperatingSystemVersionBase), alignof(QOperatingSystemVersionBase),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QOperatingSystemVersionBase>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader
};
#endif

#if (QT_VERSION >= QT_VERSION_CHECK(6, 5, 5) && QT_VERSION < QT_VERSION_CHECK(6, 6, 0)) || QT_VERSION >= QT_VERSION_CHECK(6, 6, 3)
// QOperatingSystemVersion and its enum OSType (the generated QOperatingSystemVersionBase is QOperatingSystemVersion in Java)
static const RegistryAPI::StaticTypeEntry static_meta_info_impl_QOperatingSystemVersion_OSType{
    &typeid(QOperatingSystemVersion::OSType), "QOperatingSystemVersion::OSType", "io/qt/core/QOperatingSystemVersion$OSType", RegistryAPI::StaticTypeKind::EnumType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QOperatingSystemVersion::OSType), alignof(QOperatingSystemVersion::OSType),
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::metaTypeOf<QOperatingSystemVersion::OSType>,
    RegistryAPI::Private::hashFunctionOf<QOperatingSystemVersion::OSType>()
};

static const RegistryAPI::StaticTypeEntry* const static_meta_info_impl_QOperatingSystemVersion_nested[] = {
    &static_meta_info_impl_QOperatingSystemVersion_OSType
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QOperatingSystemVersion{
    &typeid(QOperatingSystemVersion), "QOperatingSystemVersion", "io/qt/core/QOperatingSystemVersion", RegistryAPI::StaticTypeKind::ValueType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QOperatingSystemVersion), alignof(QOperatingSystemVersion),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QOperatingSystemVersion>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    &RegistryAPI::Private::registeredMetaTypeOf<QOperatingSystemVersion>,
    RegistryAPI::Private::hashFunctionOf<QOperatingSystemVersion>(),
    static_meta_info_impl_QOperatingSystemVersion_nested, 1
};
#endif

class QJsonPrivate::Variant{
public:
    inline static bool isSharedWith(const QCborMap& container, const QCborMap& other){
        return container.d==other.d;
    }
    inline static bool isSharedWith(const QCborArray& container, const QCborArray& other){
        return container.d==other.d;
    }
};

class QJsonPrivate::Value{
public:
    inline static bool isSharedWith(const QCborValue& container, const QCborValue& other){
        return container.container==other.container;
    }
    inline static bool isSharedWith(const QJsonValue& container, const QJsonValue& other){
        return container.value.container==other.value.container;
    }
    inline static bool isSharedWith(const QJsonValueConstRef& container, const QJsonValueConstRef& other){
        return container.d==other.d;
    }
    inline static bool isSharedWith(const QJsonObject& container, const QJsonObject& other){
        return container.o==other.o;
    }
    inline static bool isSharedWith(const QJsonArray& container, const QJsonArray& other){
        return container.a==other.a;
    }
    inline static bool isSharedWith(const QJsonArray::Iterator& item, const QJsonArray::ConstIterator& begin, const QJsonArray::ConstIterator& end){
        return item->a==begin->a && item->a==end->a;
    }
    inline static bool isSharedWith(const QJsonArray::ConstIterator& item, const QJsonArray::ConstIterator& begin, const QJsonArray::ConstIterator& end){
        return item->a==begin->a && item->a==end->a;
    }
    inline static bool isSharedWith(const QJsonObject::Iterator& item, const QJsonObject::ConstIterator& begin, const QJsonObject::ConstIterator& end){
        return item->o==begin->o && item->o==end->o;
    }
    inline static bool isSharedWith(const QJsonObject::ConstIterator& item, const QJsonObject::ConstIterator& begin, const QJsonObject::ConstIterator& end){
        return item->o==begin->o && item->o==end->o;
    }

    inline static bool equals(const QJsonObject::Iterator& iter1, const QJsonObject::ConstIterator& iter2){
        return iter1->o==iter2->o && iter1->index==iter2->index;
    }
    inline static bool equals(const QJsonObject::ConstIterator& iter1, const QJsonObject::Iterator& iter2){
        return iter1->o==iter2->o && iter1->index==iter2->index;
    }
};

class QCborContainerPrivate{
public:
    inline static bool isSharedWith(const QCborValueConstRef& container, const QCborValueConstRef& other){
        return container.d==other.d;
    }
    inline static bool isSharedWith(const QCborValueRef& container, const QCborValueRef& other){
        return container.d==other.d;
    }
    inline static bool isSharedWith(const QCborArray::Iterator& item, const QCborArray::ConstIterator& begin, const QCborArray::ConstIterator& end){
        return isSharedWith(*item.operator->(), *begin.operator->()) && isSharedWith(*item.operator->(), *end.operator->());
    }
    inline static bool isSharedWith(const QCborArray::ConstIterator& item, const QCborArray::ConstIterator& begin, const QCborArray::ConstIterator& end){
        return isSharedWith(*item.operator->(), *begin.operator->()) && isSharedWith(*item.operator->(), *end.operator->());
    }
    inline static bool isSharedWith(const QCborMap::Iterator& item, const QCborMap::ConstIterator& begin, const QCborMap::ConstIterator& end){
        return isSharedWith(*item.operator->(), *begin.operator->()) && isSharedWith(*item.operator->(), *end.operator->());
    }
    inline static bool isSharedWith(const QCborMap::ConstIterator& item, const QCborMap::ConstIterator& begin, const QCborMap::ConstIterator& end){
        return isSharedWith(*item.operator->(), *begin.operator->()) && isSharedWith(*item.operator->(), *end.operator->());
    }
    inline static void adapt(QCborMap::Iterator& iterator, const QCborMap& map){
        iterator.operator->()->d = map.d.get();
    }
    inline static bool equals(const QCborMap::Iterator& iter1, const QCborMap::ConstIterator& iter2){
        return iter1->d==iter2->d && iter1->i==iter2->i;
    }
    inline static bool equals(const QCborMap::ConstIterator& iter1, const QCborMap::Iterator& iter2){
        return iter1->d==iter2->d && iter1->i==iter2->i;
    }
};

namespace QtJambiPrivate{
bool ContainerSharedInfo<QCborMap,false>::isSharedWith(const QCborMap& container, const QCborMap& other){
    return QJsonPrivate::Variant::isSharedWith(container, other);
}
bool ContainerSharedInfo<QCborArray,false>::isSharedWith(const QCborArray& container, const QCborArray& other){
    return QJsonPrivate::Variant::isSharedWith(container, other);
}

bool iterator_comparable<QJsonArray,QJsonArray::Iterator,QJsonArray::ConstIterator,QJsonArray::ConstIterator>::test(const QJsonArray::Iterator& item, const QJsonArray::ConstIterator& begin, const QJsonArray::ConstIterator& end){
    return QJsonPrivate::Value::isSharedWith(item, begin, end);
}
bool iterator_comparable<QJsonArray,QJsonArray::ConstIterator,QJsonArray::ConstIterator,QJsonArray::ConstIterator>::test(const QJsonArray::ConstIterator& item, const QJsonArray::ConstIterator& begin, const QJsonArray::ConstIterator& end){
    return QJsonPrivate::Value::isSharedWith(item, begin, end);
}
bool iterator_comparable<QJsonObject,QJsonObject::Iterator,QJsonObject::ConstIterator,QJsonObject::ConstIterator>::test(const QJsonObject::Iterator& item, const QJsonObject::ConstIterator& begin, const QJsonObject::ConstIterator& end){
    return QJsonPrivate::Value::isSharedWith(item, begin, end);
}
bool iterator_comparable<QJsonObject,QJsonObject::ConstIterator,QJsonObject::ConstIterator,QJsonObject::ConstIterator>::test(const QJsonObject::ConstIterator& item, const QJsonObject::ConstIterator& begin, const QJsonObject::ConstIterator& end){
    return QJsonPrivate::Value::isSharedWith(item, begin, end);
}

bool iterator_comparable<QCborArray,QCborArray::Iterator,QCborArray::ConstIterator,QCborArray::ConstIterator>::test(const QCborArray::Iterator& item, const QCborArray::ConstIterator& begin, const QCborArray::ConstIterator& end){
    return QCborContainerPrivate::isSharedWith(item, begin, end);
}
bool iterator_comparable<QCborArray,QCborArray::ConstIterator,QCborArray::ConstIterator,QCborArray::ConstIterator>::test(const QCborArray::ConstIterator& item, const QCborArray::ConstIterator& begin, const QCborArray::ConstIterator& end){
    return QCborContainerPrivate::isSharedWith(item, begin, end);
}
bool iterator_comparable<QCborMap,QCborMap::Iterator,QCborMap::ConstIterator,QCborMap::ConstIterator>::test(const QCborMap::Iterator& item, const QCborMap::ConstIterator& begin, const QCborMap::ConstIterator& end){
    return QCborContainerPrivate::isSharedWith(item, begin, end);
}
bool iterator_comparable<QCborMap,QCborMap::ConstIterator,QCborMap::ConstIterator,QCborMap::ConstIterator>::test(const QCborMap::ConstIterator& item, const QCborMap::ConstIterator& begin, const QCborMap::ConstIterator& end){
    return QCborContainerPrivate::isSharedWith(item, begin, end);
}
void adapt(QCborMap::Iterator& iterator, const QCborMap& map){
    return QCborContainerPrivate::adapt(iterator, map);
}
bool equals(const QCborMap::Iterator& iter1, const QCborMap::ConstIterator& iter2){
    return QCborContainerPrivate::equals(iter1, iter2);
}
bool equals(const QCborMap::ConstIterator& iter1, const QCborMap::Iterator& iter2){
    return QCborContainerPrivate::equals(iter1, iter2);
}
bool equals(const QJsonObject::ConstIterator& iter1, const QJsonObject::Iterator& iter2){
    return QJsonPrivate::Value::equals(iter1, iter2);
}
bool equals(const QJsonObject::Iterator& iter1, const QJsonObject::ConstIterator& iter2){
    return QJsonPrivate::Value::equals(iter1, iter2);
}

bool is_shared_with(const QVersionNumber::const_iterator& item, const QVersionNumber::const_iterator& item2){
    struct It{
        const QVersionNumber *v;
        qsizetype i;
    };
    return reinterpret_cast<const It&>(item).v==reinterpret_cast<const It&>(item2).v;
}
bool iterator_comparable<QVersionNumber,QVersionNumber::const_iterator,QVersionNumber::const_iterator,QVersionNumber::const_iterator>::test(const QVersionNumber::const_iterator& item, const QVersionNumber::const_iterator& begin, const QVersionNumber::const_iterator& end){
    return is_shared_with(item, begin) && is_shared_with(item, end);
}

bool iterator_equals<QVersionNumber,QVersionNumber::const_iterator,QVersionNumber::const_iterator>::function(const QVersionNumber::const_iterator& a, const QVersionNumber::const_iterator& b){
    return is_shared_with(a, b) && a==b;
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
void IteratorSequentialValue<ContainerIterator<QCborMap,QCborMap::key_value_iterator,ContainerRef<QCborMap>>,false,true>::function(JNIEnv * env, void* ptr, jobject newValue) {
    ContainerIterator<QCborMap,QCborMap::key_value_iterator,ContainerRef<QCborMap>>& iterator = *static_cast<ContainerIterator<QCborMap,QCborMap::key_value_iterator,ContainerRef<QCborMap>>*>(ptr);
    (*iterator).second = ::qtjambi_cast<const QCborValue&>(env, newValue);
}

void IteratorSequentialValue<ContainerIterator<QJsonObject,QJsonObject::key_value_iterator,ContainerRef<QJsonObject>>,false,true>::function(JNIEnv * env, void* ptr, jobject newValue) {
    ContainerIterator<QJsonObject,QJsonObject::key_value_iterator,ContainerRef<QJsonObject>>& iterator = *static_cast<ContainerIterator<QJsonObject,QJsonObject::key_value_iterator,ContainerRef<QJsonObject>>*>(ptr);
    (*iterator).second = ::qtjambi_cast<const QJsonValue&>(env, newValue);
}
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)

const QMetaType& getCborValueMetaType(){
    static QMetaType type(QMetaType::fromType<QCborValue>());
    return type;
}
const QMetaType& getCborValuePairMetaType(){
    static QMetaType type(QMetaType::fromType<std::pair<QCborValue,QCborValue>>());
    return type;
}
const QMetaType& getJsonValueMetaType(){
    static QMetaType type(QMetaType::fromType<QJsonValue>());
    return type;
}
const QMetaType& getJsonValuePairMetaType(){
    static QMetaType type(QMetaType::fromType<std::pair<QString,QJsonValue>>());
    return type;
}
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
bool operator==(const QJsonObject::const_key_value_iterator& iter1, const QJsonObject::key_value_iterator& iter2){
    return QtJambiPrivate::equals(iter1.base(), iter2.base());
}

bool operator==(const QJsonObject::key_value_iterator& iter1, const QJsonObject::const_key_value_iterator& iter2){
    return QtJambiPrivate::equals(iter1.base(), iter2.base());
}

bool operator==(const QCborMap::const_key_value_iterator& iter1, const QCborMap::key_value_iterator& iter2){
    return QtJambiPrivate::equals(iter1.base(), iter2.base());
}

bool operator==(const QCborMap::key_value_iterator& iter1, const QCborMap::const_key_value_iterator& iter2){
    return QtJambiPrivate::equals(iter1.base(), iter2.base());
}
#endif // QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)

template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::InputMethodQuery&>(JNIEnv *, Qt::InputMethodQuery&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::ItemSelectionMode&>(JNIEnv *, Qt::ItemSelectionMode&);
template QTJAMBICORE_EXPORT QStringList qtjambi_cast<QStringList,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QStringList& qtjambi_cast<const QStringList&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT QStringList& qtjambi_cast<QStringList&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QObject*>>(JNIEnv *, QList<QObject*>&&);
template QTJAMBICORE_EXPORT QList<QVariant> qtjambi_cast<QList<QVariant>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QList<QVariant>& qtjambi_cast<const QList<QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPromise<QVariant>&>(JNIEnv *, QPromise<QVariant>&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPromise<void>&>(JNIEnv *, QPromise<void>&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<QVariant>>(JNIEnv *, QFuture<QVariant>&&);
template QTJAMBICORE_EXPORT const QFuture<void>& qtjambi_cast<const QFuture<void>&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<void>>(JNIEnv *, QFuture<void>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QFuture<JObjectWrapper>>(JNIEnv *, QFuture<JObjectWrapper>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jcoreobject,QString>(JNIEnv *, QString&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jcoreobject,QString&>(JNIEnv *, QString&);
template QTJAMBICORE_EXPORT QStringView qtjambi_cast<QStringView,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,QStringView&>(JNIEnv *, QStringView&);
template QTJAMBICORE_EXPORT QAnyStringView qtjambi_cast<QAnyStringView,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,const QAnyStringView&>(JNIEnv *, const QAnyStringView&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QEvent*&>(JNIEnv *, QEvent*&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QTimerEvent*&>(JNIEnv *, QTimerEvent*&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QChildEvent*&>(JNIEnv *, QChildEvent*&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMetaMethod&>(JNIEnv *, const QMetaMethod&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<int>>(JNIEnv *, QBindable<int>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<bool>>(JNIEnv *, QBindable<bool>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QString>>(JNIEnv *, QBindable<QString>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QByteArray>>(JNIEnv *, QBindable<QByteArray>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QBindable<QObject*>>(JNIEnv *, QBindable<QObject*>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMargins>(JNIEnv *, QMargins&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMarginsF>(JNIEnv *, QMarginsF&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRect>(JNIEnv *, QRect&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QRect&>(JNIEnv *, const QRect&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRectF>(JNIEnv *, QRectF&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QRectF&>(JNIEnv *, const QRectF&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPoint>(JNIEnv *, QPoint&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QPoint&>(JNIEnv *, const QPoint&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPointF>(JNIEnv *, QPointF&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QPointF&>(JNIEnv *, const QPointF&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QSize>(JNIEnv *, QSize&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QSize&>(JNIEnv *, const QSize&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QSizeF>(JNIEnv *, QSizeF&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QSizeF&>(JNIEnv *, const QSizeF&);
template QTJAMBICORE_EXPORT const QList<QPointF>& qtjambi_cast<const QList<QPointF>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QPointF>>(JNIEnv *, QList<QPointF>&&);
template QTJAMBICORE_EXPORT const QList<QPoint>& qtjambi_cast<const QList<QPoint>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QSize>>(JNIEnv *, QList<QSize>&&);
template QTJAMBICORE_EXPORT QByteArrayView qtjambi_cast<QByteArrayView,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QByteArrayView>(JNIEnv *, QByteArrayView&&);
template QTJAMBICORE_EXPORT QList<QByteArray> qtjambi_cast<QList<QByteArray>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QList<QModelIndex> qtjambi_cast<QList<QModelIndex>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<QModelIndex>>(JNIEnv *, QList<QModelIndex>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QList<QModelIndex>&>(JNIEnv *, const QList<QModelIndex>&);
template QTJAMBICORE_EXPORT QMap<qint32,QVariant> qtjambi_cast<QMap<qint32,QVariant>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMap<qint32,QVariant>>(JNIEnv *, QMap<qint32,QVariant>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMap<qint32,QVariant>&>(JNIEnv *, const QMap<qint32,QVariant>&);
template QTJAMBICORE_EXPORT QMap<QString,QVariant> qtjambi_cast<QMap<QString,QVariant>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QHash<QString,QVariant>& qtjambi_cast<const QHash<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT QHash<qint32,QByteArray> qtjambi_cast<QHash<qint32,QByteArray>,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QHash<qint32,QByteArray>>(JNIEnv *, QHash<qint32,QByteArray>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMultiMap<QString,QVariant>&>(JNIEnv *, const QMultiMap<QString,QVariant>&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMultiMap<QByteArray,QByteArray>>(JNIEnv *, QMultiMap<QByteArray,QByteArray>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QAbstractItemModel*&>(JNIEnv *, QAbstractItemModel*&);
template QTJAMBICORE_EXPORT QAbstractItemModel* qtjambi_cast<QAbstractItemModel*,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QModelIndex&>(JNIEnv *, QtJambiScope&, const QModelIndex&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QModelRoleDataSpan>(JNIEnv *, QModelRoleDataSpan&&);
template QTJAMBICORE_EXPORT const QByteArray& qtjambi_cast<const QByteArray&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QEvent*&>(JNIEnv *, const QEvent*&);
template QTJAMBICORE_EXPORT QEvent* qtjambi_cast<QEvent*,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QEvent::Type qtjambi_cast<QEvent::Type,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QDateTime>(JNIEnv *, QDateTime&&);
template QTJAMBICORE_EXPORT const QDateTime& qtjambi_cast<const QDateTime&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QDateTime qtjambi_cast<QDateTime,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QIODeviceBase::OpenMode&>(JNIEnv *, QIODeviceBase::OpenMode&);
template QTJAMBICORE_EXPORT QIODevice* qtjambi_cast<QIODevice*,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QItemSelection&>(JNIEnv *, const QItemSelection&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QItemSelectionModel*&>(JNIEnv *, QItemSelectionModel*&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QItemSelectionModel::SelectionFlags&>(JNIEnv *, QItemSelectionModel::SelectionFlags&);
template QTJAMBICORE_EXPORT QItemSelectionModel::SelectionFlags qtjambi_cast<QItemSelectionModel::SelectionFlags,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QList<int>>(JNIEnv *, QList<int>&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QList<int>&>(JNIEnv *, const QList<int>&);
template QTJAMBICORE_EXPORT const QList<int>& qtjambi_cast<const QList<int>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT QList<int>& qtjambi_cast<QList<int>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT const QList<qreal>& qtjambi_cast<const QList<qreal>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT const QList<quint32>& qtjambi_cast<const QList<quint32>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QLocale>(JNIEnv *, QLocale&&);
template QTJAMBICORE_EXPORT const QLocale& qtjambi_cast<const QLocale&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMetaType>(JNIEnv *, QMetaType&&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QMimeData*&>(JNIEnv *, QMimeData*&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,const QMimeData*&>(JNIEnv *, const QMimeData*&);
template QTJAMBICORE_EXPORT QMimeData* qtjambi_cast<QMimeData*,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::DropAction&>(JNIEnv *, Qt::DropAction&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::DropActions&>(JNIEnv *, Qt::DropActions&);
template QTJAMBICORE_EXPORT Qt::DropActions qtjambi_cast<Qt::DropActions,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT Qt::ItemFlags qtjambi_cast<Qt::ItemFlags,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::KeyboardModifiers&>(JNIEnv *, Qt::KeyboardModifiers&);
template QTJAMBICORE_EXPORT Qt::KeyboardModifiers qtjambi_cast<Qt::KeyboardModifiers,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::MatchFlags&>(JNIEnv *, Qt::MatchFlags&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::Orientation&>(JNIEnv *, Qt::Orientation&);
template QTJAMBICORE_EXPORT Qt::Orientation qtjambi_cast<Qt::Orientation,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT Qt::Orientations qtjambi_cast<Qt::Orientations,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,Qt::SortOrder&>(JNIEnv *, Qt::SortOrder&);
template QTJAMBICORE_EXPORT Qt::WindowFlags qtjambi_cast<Qt::WindowFlags,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QPoint*&>(JNIEnv *, QPoint*&);
template QTJAMBICORE_EXPORT const QPoint& qtjambi_cast<const QPoint&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QPoint qtjambi_cast<QPoint,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QPointF& qtjambi_cast<const QPointF&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QPointF qtjambi_cast<QPointF,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QRect& qtjambi_cast<const QRect&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QRect qtjambi_cast<QRect,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QRectF& qtjambi_cast<const QRectF&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QRectF qtjambi_cast<QRectF,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,QRegularExpression>(JNIEnv *, QRegularExpression&&);
template QTJAMBICORE_EXPORT const QSize& qtjambi_cast<const QSize&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QSize qtjambi_cast<QSize,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QSizeF qtjambi_cast<QSizeF,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QSizeF& qtjambi_cast<const QSizeF&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT QString& qtjambi_cast<QString&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QUrl& qtjambi_cast<const QUrl&,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT const QMap<QString,QVariant>& qtjambi_cast<const QMap<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT QMap<QString,QVariant>& qtjambi_cast<QMap<QString,QVariant>&,jobject&>(JNIEnv *, QtJambiScope&, jobject&);
template QTJAMBICORE_EXPORT const char* qtjambi_cast<const char*,jstring&>(JNIEnv *, QtJambiScope&, jstring&);
template QTJAMBICORE_EXPORT jstring qtjambi_cast<jstring,const char*&>(JNIEnv *, const char*&);
template QTJAMBICORE_EXPORT std::chrono::milliseconds qtjambi_cast<std::chrono::milliseconds,jobject&>(JNIEnv *, jobject&);
template QTJAMBICORE_EXPORT jobject qtjambi_cast<jobject,std::chrono::milliseconds>(JNIEnv *, std::chrono::milliseconds&&);
