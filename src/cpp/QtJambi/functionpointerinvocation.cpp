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
#include "qtjambi_cast_arithmetic.h"
#include "nativecall_p.h"
#include <atomic>

/*
 * QFunctionPointer::invoke(...) calls arbitrary native function pointers.
 * The arguments are converted into their native representation (InvocationArgument)
 * and the call is performed by NativeCall (nativecall.cpp) which implements the
 * calling conventions of all supported platforms without any external library.
 * Java implementations of functional interfaces are passed as native callbacks
 * (NativeCall closures, see functionPointerForJavaFunction). No external library is used.
 */

struct SuccessActionData : QSharedData{
    void* data = nullptr;
    void (*invoker)(void* data, JNIEnv * env) = nullptr;
    void (*deleter)(void* data) = nullptr;
    SuccessActionData(void* _data, void (*_invoker)(void* data, JNIEnv * env), void (*_deleter)(void* data))
        : QSharedData(), data(_data), invoker(_invoker), deleter(_deleter){}
    ~SuccessActionData(){ deleter(data); }
    void invoke(JNIEnv * env){
        invoker(data, env);
    }
};

struct SuccessAction{
    SuccessAction() : d() {}
    SuccessAction(const SuccessAction& other) : d(other.d){}
    SuccessAction(SuccessAction&& other) noexcept : d(std::move(other.d)){}
    template<typename Functor, std::enable_if_t<!std::is_reference_v<Functor> && !std::is_pointer_v<Functor> && !std::is_same_v<Functor, SuccessAction>, bool> = true>
    SuccessAction(Functor&& task)
        : d(new SuccessActionData(
                new Functor(std::move(task)),
                [](void* data, JNIEnv * env){
                        Functor* functor = reinterpret_cast<Functor*>(data);
                        (*functor)(env);
                    },
                [](void* data){
                    delete reinterpret_cast<Functor*>(data);
                })) {}
    SuccessAction(void (*task)(JNIEnv * env))
        : d(new SuccessActionData(
                reinterpret_cast<void*>(task),
                [](void* data, JNIEnv * env){
                        void (*_task)(JNIEnv*) = reinterpret_cast<void(*)(JNIEnv*)>(data);
                        (*_task)(env);
                    },
                [](void*){})) {}
    SuccessAction& operator=(const SuccessAction& other){
        d = other.d;
        return *this;
    }
    SuccessAction& operator=(SuccessAction&& other) noexcept {
        d = std::move(other.d);
        return *this;
    }
    void operator()(JNIEnv * env) const {d->invoke(env);}
private:
    QExplicitlySharedDataPointer<SuccessActionData> d;
};

struct CleanupData : QSharedData{
    void* data = nullptr;
    void (*invokeAndDelete)(void* data) = nullptr;
    CleanupData(void* _data, void (*_invokeAndDelete)(void* data))
        : QSharedData(), data(_data), invokeAndDelete(_invokeAndDelete){}
    ~CleanupData(){ invokeAndDelete(data); }
};

struct Cleanup{
    Cleanup() : d() {}
    Cleanup(const Cleanup& other) : d(other.d){}
    Cleanup(Cleanup&& other) noexcept : d(std::move(other.d)){}
    Cleanup& operator=(const Cleanup& other){
        d = other.d;
        return *this;
    }
    Cleanup& operator=(Cleanup&& other) noexcept {
        d = std::move(other.d);
        return *this;
    }
    template<typename Functor, std::enable_if_t<!std::is_reference_v<Functor> && !std::is_pointer_v<Functor> && !std::is_same_v<Functor, Cleanup>, bool> = true>
    Cleanup(Functor&& task)
        : d(new CleanupData(new Functor(std::move(task)), [](void* data){
        Functor* functor = reinterpret_cast<Functor*>(data);
        (*functor)();
        delete functor;
    })) {}
private:
    QExplicitlySharedDataPointer<CleanupData> d;
};

void delete_callback_pointer(void* ptr, bool){
    delete reinterpret_cast<QFunctionPointer*>(ptr);
}

namespace{

// closures of Java functions, see JavaCallback below
void delete_owned_closure(void* ptr, bool);
jobject closureOwner(JNIEnv* env, QFunctionPointer fp);
jobject javaObjectForOwnedClosure(JNIEnv* env, QFunctionPointer fp, jobject owner, jclass requestedClass);
jobject javaObjectForFunctionPointer(JNIEnv* env, QFunctionPointer fp, jclass functionalInterface);

// Native representation of one argument of QFunctionPointer::invoke(...).
struct InvocationArgument{
    NativeCall::Type type;
    // storage of scalar values
    union{
        quint64 u64;
        double d;
        unsigned char bytes[16];
    } storage = {};
    // by-value aggregates: pointer to the private copy of the value
    const void* external = nullptr;
    bool isSet = false;

    const void* value() const { return external ? external : &storage; }

    void setPointer(const void* ptr){
        type = NativeCall::Type::pointer();
        external = nullptr;
        storage.u64 = 0;
        memcpy(storage.bytes, &ptr, sizeof(ptr));
        isSet = true;
    }
    void setPointer(std::nullptr_t){ setPointer(static_cast<const void*>(nullptr)); }
    void setPointer(jlong ptr){ setPointer(reinterpret_cast<const void*>(quintptr(ptr))); }
    void setPointer(QFunctionPointer ptr){ setPointer(reinterpret_cast<const void*>(ptr)); }

    // Stores a number converted to the given scalar type.
    void setNumber(const NativeCall::Type& target, qint64 integer, double floatingPoint, bool isFloatingPointSource){
        type = target;
        external = nullptr;
        storage.u64 = 0;
        switch(target.kind){
        case NativeCall::Kind::Float:{
            float f = isFloatingPointSource ? float(floatingPoint) : float(integer);
            memcpy(storage.bytes, &f, sizeof(f));
            break;
        }
        case NativeCall::Kind::Double:{
            double d = isFloatingPointSource ? floatingPoint : double(integer);
            memcpy(storage.bytes, &d, sizeof(d));
            break;
        }
        case NativeCall::Kind::Float16:{
            qfloat16 f(isFloatingPointSource ? float(floatingPoint) : float(integer));
            memcpy(storage.bytes, &f, sizeof(f));
            break;
        }
        default:{
            qint64 v = isFloatingPointSource ? qint64(floatingPoint) : integer;
            memcpy(storage.bytes, &v, qMin<size_t>(sizeof(v), target.size)); // little endian
            break;
        }
        }
        isSet = true;
    }
    void setInteger(NativeCall::Kind kind, qint64 value){
        setNumber(NativeCall::Type::scalar(kind), value, 0, false);
    }

    // Passes the private copy ptr of a value by value.
    void setValue(const void* ptr, const NativeCall::Type& valueType){
        type = valueType;
        if(type.isScalar()){
            // a scalar meta type, e.g. long
            external = nullptr;
            storage.u64 = 0;
            memcpy(storage.bytes, ptr, qMin<size_t>(sizeof(storage), type.size));
        }else{
            external = ptr;
        }
        isSet = true;
    }
};

// True if a value meta type has to decide the C++ type instead of the type of the Java class:
// the Java class of a container (QMap, QList...) is registered with a placeholder instantiation
// (e.g. QMap<QVariant,QVariant>) which differs from the actual one (e.g. QMap<QString,QRect>).
bool metaTypeOverridesClass(const QMetaType& metaType, const std::type_info& classTypeId){
    if(!metaType.isValid() || (metaType.flags() & QMetaType::IsPointer))
        return false;
    return ::registeredMetaType(classTypeId)!=metaType;
}

// Meta type of the native value of a link. Container links (e.g. created by QMap.of(...)) carry no
// meta type, only their container access; the instantiation (e.g. QMap<QString,QRect>) is registered
// from its element types the same way as in containers.cpp.
QMetaType metaTypeOfLink(const QSharedPointer<QtJambiLink>& link){
    if(!link || link->isQObject())
        return QMetaType();
    if(const QMetaType* metaType = link->metaType()){
        if(metaType->isValid())
            return *metaType;
    }
    AbstractContainerAccess* containerAccess = link->containerAccess();
    if(!containerAccess)
        return QMetaType();
    QByteArray containerName;
    if(containerAccess->isAssociative()){
        AbstractAssociativeAccess* access = static_cast<AbstractAssociativeAccess*>(containerAccess);
        if(containerAccess->isMultiMap())
            containerName = "QMultiMap<";
        else if(containerAccess->isMultiHash())
            containerName = "QMultiHash<";
        else if(containerAccess->isMap())
            containerName = "QMap<";
        else if(containerAccess->isHash())
            containerName = "QHash<";
        else
            return QMetaType();
        containerName += access->keyMetaType().name();
        containerName += ",";
        containerName += access->valueMetaType().name();
        containerName += ">";
    }else if(containerAccess->isPair()){
        AbstractPairAccess* access = static_cast<AbstractPairAccess*>(containerAccess);
        containerName = "std::pair<";
        containerName += access->firstMetaType().name();
        containerName += ",";
        containerName += access->secondMetaType().name();
        containerName += ">";
    }else if(containerAccess->isList() || containerAccess->isSet()){
        AbstractSequentialAccess* access = static_cast<AbstractSequentialAccess*>(containerAccess);
        containerName = containerAccess->isSet() ? "QSet<" : "QList<";
        containerName += access->elementMetaType().name();
        containerName += ">";
    }else{
        return QMetaType();
    }
    return containerAccess->registerContainer(QMetaObject::normalizedType(containerName));
}

NativeCall::Type nativeTypeOf(const QMetaType* metaType, size_t size, size_t alignment){
    if(metaType && metaType->isValid())
        return NativeCall::Type::fromMetaType(*metaType);
    return NativeCall::Type::aggregate(size, alignment);
}

void deallocateArgumentCopy(const QMetaType& metaType, void* ptr){
    if(metaType.isValid() && size_t(metaType.alignOf()) > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        operator delete(ptr, std::align_val_t(metaType.alignOf()));
    else
        operator delete(ptr);
}

// Releases the private copy of a by-value argument after the invocation.
// Itanium C++ ABI: the caller destroys argument copies.
// MSVC C++ ABI: the callee destroys them, only the memory is released, unless the call did not happen.
Cleanup argumentCopyCleanup(const bool* invocationPerformed, QMetaType metaType, void* ptr){
    return Cleanup{[invocationPerformed, metaType, ptr](){
        if(metaType.isValid() && !(NativeCall::calleeDestroysArguments() && *invocationPerformed))
            metaType.destruct(ptr);
        deallocateArgumentCopy(metaType, ptr);
    }};
}

// Native callback (closure) for a Java implementation of a functional interface, see below.
QFunctionPointer functionPointerForJavaFunction(JNIEnv* env, jclass functionalInterface, jobject function);

template<typename JArray, typename JElement>
void pinPrimitiveArray(JNIEnv* env, JArray array,
                       JElement* (JNIEnv::*getElements)(JArray, jboolean*),
                       void (JNIEnv::*releaseElements)(JArray, JElement*, jint),
                       InvocationArgument& out, QVector<Cleanup>& cleaners){
    JElement* elements = (env->*getElements)(array, nullptr);
    if(!elements && env->GetArrayLength(array)>0){
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QStringLiteral("Unable to access array elements.") QTJAMBI_STACKTRACEINFO );
    }
    out.setPointer(static_cast<const void*>(elements));
    if(elements){
        // mode 0: copy back the content and release the elements
        cleaners.append(Cleanup{[env, array, elements, releaseElements](){ (env->*releaseElements)(array, elements, 0); }});
    }
}

struct BufferArgumentHolder{
    JBufferData data;
    BufferArgumentHolder(JNIEnv* env, jobject buffer) : data(env, buffer) {}
};

// Converts boxed primitives, buffers, QNativePointer and primitive arrays.
void convertPlainArgument(JNIEnv* env, jsize index, jobject val, const QMetaType* argMetaType,
                          InvocationArgument& out, QVector<Cleanup>& cleaners, QVector<SuccessAction>& successActions){
    Q_UNUSED(successActions)
    if(!val){
        out.setPointer(nullptr);
        return;
    }
    // an explicitly specified arithmetic meta type determines the native type of a boxed primitive
    NativeCall::Type metaTypeType;
    bool hasArithmeticMetaType = false;
    if(argMetaType && argMetaType->isValid()){
        metaTypeType = NativeCall::Type::fromMetaType(*argMetaType);
        hasArithmeticMetaType = metaTypeType.isIntegral() || metaTypeType.isFloatingPoint();
    }
    auto target = [&](NativeCall::Kind defaultKind) -> NativeCall::Type {
        return hasArithmeticMetaType ? metaTypeType : NativeCall::Type::scalar(defaultKind);
    };
    if(Java::Runtime::Boolean::isInstanceOf(env, val)){
        bool b = Java::Runtime::Boolean::booleanValue(env, val);
        out.setNumber(target(NativeCall::Kind::UInt8), b ? 1 : 0, b ? 1 : 0, false);
    }else if(Java::Runtime::Character::isInstanceOf(env, val)){
        jchar c = Java::Runtime::Character::charValue(env, val);
        // Character is wchar_t unless a meta type is specified
        out.setNumber(target(sizeof(wchar_t)==2 ? NativeCall::Kind::UInt16 : NativeCall::Kind::UInt32), c, c, false);
    }else if(Java::Runtime::Double::isInstanceOf(env, val)){
        double d = Java::Runtime::Number::doubleValue(env, val);
        out.setNumber(target(NativeCall::Kind::Double), qint64(d), d, true);
    }else if(Java::Runtime::Float::isInstanceOf(env, val)){
        double d = Java::Runtime::Number::floatValue(env, val);
        out.setNumber(target(NativeCall::Kind::Float), qint64(d), d, true);
    }else if(Java::Runtime::Long::isInstanceOf(env, val)){
        qint64 v = Java::Runtime::Number::longValue(env, val);
        out.setNumber(target(NativeCall::Kind::SInt64), v, double(v), false);
    }else if(Java::Runtime::Integer::isInstanceOf(env, val)){
        qint64 v = Java::Runtime::Number::intValue(env, val);
        out.setNumber(target(NativeCall::Kind::SInt32), v, double(v), false);
    }else if(Java::Runtime::Short::isInstanceOf(env, val)){
        qint64 v = Java::Runtime::Number::shortValue(env, val);
        out.setNumber(target(NativeCall::Kind::SInt16), v, double(v), false);
    }else if(Java::Runtime::Byte::isInstanceOf(env, val)){
        qint64 v = Java::Runtime::Number::byteValue(env, val);
        out.setNumber(target(NativeCall::Kind::SInt8), v, double(v), false);
    }else if(Java::Runtime::Buffer::isInstanceOf(env, val)){
        if(Java::Runtime::Buffer::isDirect(env, val)){
            // the base address of a direct buffer
            out.setPointer(static_cast<const void*>(env->GetDirectBufferAddress(val)));
        }else{
            // heap buffer: copied/pinned and written back afterwards
            BufferArgumentHolder* holder = new BufferArgumentHolder(env, val);
            cleaners.append(Cleanup{[holder](){ delete holder; }});
            out.setPointer(static_cast<const void*>(holder->data.data()));
        }
    }else if(Java::QtJambi::QNativePointer::isInstanceOf(env, val)){
        out.setPointer(static_cast<const void*>(QtJambiAPI::convertQNativePointerToNative(env, val)));
    }else{
        jclass argClass = env->GetObjectClass(val);
        if(Java::Runtime::Class::isArray(env, argClass)){
            jclass componentType = Java::Runtime::Class::getComponentType(env, argClass);
            if(env->IsSameObject(componentType, Java::Runtime::Integer::primitiveType(env))){
                pinPrimitiveArray(env, jintArray(val), &JNIEnv::GetIntArrayElements, &JNIEnv::ReleaseIntArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Long::primitiveType(env))){
                pinPrimitiveArray(env, jlongArray(val), &JNIEnv::GetLongArrayElements, &JNIEnv::ReleaseLongArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Short::primitiveType(env))){
                pinPrimitiveArray(env, jshortArray(val), &JNIEnv::GetShortArrayElements, &JNIEnv::ReleaseShortArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Byte::primitiveType(env))){
                pinPrimitiveArray(env, jbyteArray(val), &JNIEnv::GetByteArrayElements, &JNIEnv::ReleaseByteArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Character::primitiveType(env))){
                pinPrimitiveArray(env, jcharArray(val), &JNIEnv::GetCharArrayElements, &JNIEnv::ReleaseCharArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Boolean::primitiveType(env))){
                pinPrimitiveArray(env, jbooleanArray(val), &JNIEnv::GetBooleanArrayElements, &JNIEnv::ReleaseBooleanArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Float::primitiveType(env))){
                pinPrimitiveArray(env, jfloatArray(val), &JNIEnv::GetFloatArrayElements, &JNIEnv::ReleaseFloatArrayElements, out, cleaners);
                return;
            }else if(env->IsSameObject(componentType, Java::Runtime::Double::primitiveType(env))){
                pinPrimitiveArray(env, jdoubleArray(val), &JNIEnv::GetDoubleArrayElements, &JNIEnv::ReleaseDoubleArrayElements, out, cleaners);
                return;
            }
        }
        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QStringLiteral("Argument %1: type %2 not supported.").arg(QString::number(index+1), QtJambiAPI::getObjectClassNamePrintable(env, val)) QTJAMBI_STACKTRACEINFO );
    }
}

void convertArgumentList(QVector<Cleanup>& cleaners, QVector<SuccessAction>& successActions, QVector<InvocationArgument>& nativeArguments, const bool* invocationPerformed, JNIEnv * __jni_env, jobjectArray arguments, jsize length){
    static QMetaType jniEnvType = QMetaType::fromName("JNIEnv*");
    static QMetaType jniObjType = QMetaType::fromName("jobject");
    static QMetaType stringViewType = QMetaType::fromName("QStringView");
    for(jsize i = 0; i<length; ++i){
        jobject arg = __jni_env->GetObjectArrayElement(arguments, i);
        jobject val = nullptr;
        jint argPointerOrReference = 0;
        const QMetaType* argMetaType = nullptr;
        jclass argClassType = nullptr;
        bool resolved = false;
        bool isReferenceMetaType = false;
        QScopedPointer<const QMetaType> _argMetaType;
        InvocationArgument out;
        if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
            argMetaType = qtjambi_cast<QMetaType*>(__jni_env, Java::QtCore::QGenericArgumentType::metaType(__jni_env, arg));
            if(argMetaType)
                isReferenceMetaType = QByteArray(argMetaType->name()).endsWith("&");
            argPointerOrReference = Java::QtCore::QGenericArgumentType::pointerOrReference(__jni_env, arg);
            argClassType = Java::QtCore::QGenericArgumentType::classType(__jni_env, arg);
            val = arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
            if(argMetaType){
                if(argMetaType->id()==QMetaType::Nullptr){
                    out.setPointer(nullptr);
                    resolved = true;
                }else if(jniEnvType==*argMetaType){
                    out.setPointer(static_cast<const void*>(__jni_env));
                    resolved = true;
                }else if(jniObjType==*argMetaType){
                    out.setPointer(static_cast<const void*>(val));
                    resolved = true;
                }
            }
        }else{
            val = arg;
            if(val){
                // plain object (no QGenericArgument): the type follows from its class, or from the
                // meta type of its native value (containers: the Java class QMap only knows the
                // placeholder instantiation, the link knows e.g. QMap<QString,QRect>)
                argClassType = __jni_env->GetObjectClass(val);
                QMetaType linkMetaType = metaTypeOfLink(QtJambiLink::findLinkForJavaInterface(__jni_env, val));
                if(linkMetaType.isValid())
                    _argMetaType.reset(argMetaType = new QMetaType(linkMetaType));
            }else{
                out.setPointer(nullptr);
                resolved = true;
            }
        }
        if(!resolved && argPointerOrReference==2 && argClassType){
            QFunctionPointer ptr = nullptr;
            if(val){
                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                    if(link->pointer() && (link->deleterFunction()==&delete_callback_pointer || link->deleterFunction()==&delete_owned_closure)){
                        ptr = *reinterpret_cast<QFunctionPointer*>(link->pointer());
                        resolved = true;
                    }
                }
                if(!resolved){
                    // native closure calling the Java function
                    ptr = functionPointerForJavaFunction(__jni_env, argClassType, val);
                }
            }
            out.setPointer(ptr);
            resolved = true;
        }
        if(!resolved && !val){
            // QGenericArgument with null value
            out.setPointer(nullptr);
            resolved = true;
        }
        if(!resolved){
            if(Java::Runtime::String::isInstanceOf(__jni_env, val)){
                if(argMetaType){
                    if(argMetaType->id()==QMetaType::Char && argPointerOrReference==-2){
                        const char* chars = __jni_env->GetStringUTFChars(jstring(val), nullptr);
                        out.setPointer(jlong(chars));
                        resolved = true;
                        cleaners.append(Cleanup{[val, chars, __jni_env](){ __jni_env->ReleaseStringUTFChars(jstring(val), chars); }});
                    }else if(argMetaType->id()==QMetaType::Char16 && argPointerOrReference==-2){
                        const jchar* chars = __jni_env->GetStringChars(jstring(val), nullptr);
                        out.setPointer(jlong(chars));
                        resolved = true;
                        cleaners.append(Cleanup{[val, chars, __jni_env](){ __jni_env->ReleaseStringChars(jstring(val), chars); }});
                    }else if(argMetaType->id()==QMetaType::QByteArray){
                        const char* chars = __jni_env->GetStringUTFChars(jstring(val), nullptr);
                        QByteArray* byteArray = new QByteArray(chars);
                        __jni_env->ReleaseStringUTFChars(jstring(val), chars);
                        void* ptr = byteArray;
                        resolved = true;
                        if(argPointerOrReference==0){
                            out.setValue(ptr, NativeCall::Type::fromMetaType(QMetaType::fromType<QByteArray>()));
                            cleaners.append(argumentCopyCleanup(invocationPerformed, QMetaType::fromType<QByteArray>(), ptr));
                        }else{
                            out.setPointer(jlong(ptr));
                            cleaners.append(Cleanup{[byteArray](){ delete byteArray; }});
                        }
                    }else if(*argMetaType==stringViewType){
                        const jchar* chars = __jni_env->GetStringChars(jstring(val), nullptr);
                        resolved = true;
                        QStringView* strg = new QStringView(chars);
                        void* ptr = strg;
                        if(argPointerOrReference==0){
                            // QStringView is trivially copyable: passed in registers where the ABI allows it
                            out.setValue(ptr, NativeCall::Type::fromMetaType(QMetaType::fromType<QStringView>()));
                            cleaners.append(Cleanup{[strg, val, chars, __jni_env](){ delete strg; __jni_env->ReleaseStringChars(jstring(val), chars); }});
                        }else{
                            out.setPointer(jlong(ptr));
                            cleaners.append(Cleanup{[strg, val, chars, __jni_env](){ delete strg; __jni_env->ReleaseStringChars(jstring(val), chars); }});
                        }
                    }
                }
                if(!resolved){
                    QString* string = new QString;
                    *string = qtjambi_cast<QString>(__jni_env, val);
                    void* ptr = string;
                    if(argPointerOrReference==0){
                        out.setValue(ptr, NativeCall::Type::fromMetaType(QMetaType::fromType<QString>()));
                        cleaners.append(argumentCopyCleanup(invocationPerformed, QMetaType::fromType<QString>(), ptr));
                    }else{
                        out.setPointer(jlong(ptr));
                        cleaners.append(Cleanup{[string](){ delete string; }});
                    }
                }
            }else if(Java::Runtime::Class::isArray(__jni_env, __jni_env->GetObjectClass(val))
                     && Java::Runtime::String::isSameClass(__jni_env, Java::Runtime::Class::getComponentType(__jni_env, __jni_env->GetObjectClass(val)))
                     && (!argMetaType || QByteArray("QString&")==argMetaType->name() || QByteArray("QString &")==argMetaType->name()
                                      || QByteArray("QString*")==argMetaType->name() || QByteArray("QString *")==argMetaType->name()
                                      || QByteArray("const char**")==argMetaType->name())){
                jsize length = __jni_env->GetArrayLength(jobjectArray(val));
                if(argMetaType && QByteArray("const char**")==argMetaType->name()){
                    const char** ptr = new const char*[size_t(length)];
                    cleaners.append(Cleanup{[ptr](){ delete[] ptr; }});
                    for(jsize i = 0; i<length; ++i){
                        jstring strg = jstring(__jni_env->GetObjectArrayElement(jobjectArray(val), i));
                        const char* chars = __jni_env->GetStringUTFChars(strg, nullptr);
                        ptr[i] = chars;
                        cleaners.append(Cleanup{[strg, chars, __jni_env](){ __jni_env->ReleaseStringUTFChars(strg, chars); }});
                    }
                    out.setPointer(jlong(ptr));
                    resolved = true;
                }else if(argMetaType && (QByteArray("QString&")==argMetaType->name() || QByteArray("QString &")==argMetaType->name())){
                    if(length!=1){
                        JavaException::raiseIllegalArgumentException(__jni_env, QStringLiteral("String array of size 1 expected, given: %1").arg(length) QTJAMBI_STACKTRACEINFO );
                    }else{
                        jstring strg = jstring(__jni_env->GetObjectArrayElement(jobjectArray(val), 0));
                        if(!strg)
                            JavaException::raiseIllegalArgumentException(__jni_env, QStringLiteral("Argument %1: null not expected as String array entry.").arg(i+1) QTJAMBI_STACKTRACEINFO );
                        QString* string = new QString;
                        cleaners.append(Cleanup{[string](){ delete string; }});
                        *string = qtjambi_cast<QString>(__jni_env, strg);
                        out.setPointer(jlong(string));
                        resolved = true;
                        successActions.append([string, val](JNIEnv * env){
                            jstring strg = jstring(env->GetObjectArrayElement(jobjectArray(val), 0));
                            jstring newStrg = qtjambi_cast<jstring>(env, *string);
                            if(!Java::Runtime::Objects::equals(env, strg, newStrg)){
                                env->SetObjectArrayElement(jobjectArray(val), 0, newStrg);
                            }
                        });
                    }
                }else{
                    QString* strings = new QString[size_t(length)];
                    cleaners.append(Cleanup{[strings](){ delete[] strings; }});
                    for(jsize i = 0; i<length; ++i){
                        jstring strg = jstring(__jni_env->GetObjectArrayElement(jobjectArray(val), i));
                        strings[i] = qtjambi_cast<QString>(__jni_env, strg);
                    }
                    out.setPointer(jlong(strings));
                    resolved = true;
                    if(argPointerOrReference!=-2
                            || (argMetaType && (QByteArray("QString*")==argMetaType->name() || QByteArray("QString *")==argMetaType->name()))){
                        successActions.append([strings, length, val](JNIEnv * env){
                            for(jsize i = 0; i<length; ++i){
                                jstring strg = jstring(env->GetObjectArrayElement(jobjectArray(val), i));
                                jstring newStrg = qtjambi_cast<jstring>(env, strings[i]);
                                if(!Java::Runtime::Objects::equals(env, strg, newStrg)){
                                    env->SetObjectArrayElement(jobjectArray(val), i, newStrg);
                                }
                            }
                        });
                    }
                }
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QLongFlags::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt64, Java::QtJambi::QLongFlags::value(__jni_env, val));
#endif
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QFlags::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt32, Java::QtJambi::QFlags::toInt(__jni_env, val));
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QtEnumerator::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt32, Java::QtJambi::QtEnumerator::value(__jni_env, val));
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QtByteEnumerator::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt8, Java::QtJambi::QtByteEnumerator::value(__jni_env, val));
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QtShortEnumerator::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt16, Java::QtJambi::QtShortEnumerator::value(__jni_env, val));
            }else if(argPointerOrReference==0 && !isReferenceMetaType && Java::QtJambi::QtLongEnumerator::isInstanceOf(__jni_env, val)){
                out.setInteger(NativeCall::Kind::SInt64, Java::QtJambi::QtLongEnumerator::value(__jni_env, val));
            }else if(Java::QtJambi::QNativePointer::isInstanceOf(__jni_env, val)){
                out.setPointer(static_cast<const void*>(QtJambiAPI::convertQNativePointerToNative(__jni_env, val)));
            }else if(argPointerOrReference!=0
                    || isReferenceMetaType
                    || (!Java::Runtime::Byte::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Short::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Integer::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Long::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Float::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Double::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Character::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Boolean::isInstanceOf(__jni_env, val)
                     && !Java::Runtime::Buffer::isInstanceOf(__jni_env, val)
                     && !(argClassType
                          && Java::Runtime::Class::isArray(__jni_env, argClassType)
                          && Java::Runtime::Class::isPrimitive(__jni_env, Java::Runtime::Class::getComponentType(__jni_env, argClassType))))){
                const std::type_info* typeId = nullptr;
                size_t size = 0, alignment = 0;
                if(argPointerOrReference==0
                         && !isReferenceMetaType
                         && Java::Runtime::Class::isArray(__jni_env, __jni_env->GetObjectClass(val))){
                    jsize length = __jni_env->GetArrayLength(jobjectArray(val));
                    jclass argClassType = Java::Runtime::Class::getComponentType(__jni_env, __jni_env->GetObjectClass(val));
                    const QMetaType* argMetaType = nullptr;
                    QScopedPointer<const QMetaType> _argMetaType;
                    for(jsize i = 0; i<length; ++i){
                        jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                        // the meta type field only exists in QGenericArgument
                        argMetaType = Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, entry)
                                ? qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, entry))
                                : nullptr;
                        if(!argMetaType || !argMetaType->isValid()){
                            argClassType = __jni_env->GetObjectClass(entry);
                            argMetaType = nullptr;
                        }else{
                            argClassType = CoreAPI::getClassForMetaType(__jni_env, *argMetaType);
                            break;
                        }
                    }
                    if(!argMetaType)
                        _argMetaType.reset(argMetaType = new QMetaType(registerMetaType(__jni_env, argClassType, false, false)));
                    if(!argMetaType->isValid())
                        _argMetaType.reset(argMetaType = nullptr);

                    {
                        const SuperTypeInfos infos = SuperTypeInfos::fromClass(__jni_env, argClassType);
                        if(infos.isEmpty()){
                            if(argMetaType){
                                typeId = getTypeByMetaType(*argMetaType);
                                size = size_t(argMetaType->sizeOf());
                                alignment = size_t(argMetaType->alignOf());
                            }else{
                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                            }
                        }else{
                            typeId = &infos.first().typeId();
                            size = infos.first().size();
                            alignment = infos.first().alignment();
                        }
                    }
                    resolved = false;
                    if(typeId){
                        bool isValueFunctional = false;
                        switch(getEntryType(*typeId)){
                        case EntryTypes::FunctionPointerTypeInfo:{
                            void** array = length==0 ? nullptr : new void*[size_t(length)];
                            cleaners.append(Cleanup{[array](){ delete[] array; }});
                            QVector<void*> control;
                            for(jsize i = 0; i<length; ++i){
                                jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                                void* ptr = nullptr;
                                if(!entry){
                                    array[i] = nullptr;
                                }else if(QtJambiAPI::convertJavaToNative(__jni_env, entry, &ptr, *typeId)){
                                    // the conversion stores the function address itself into ptr
                                    array[i] = ptr;
                                }else{
                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                }
                                control << array[i];
                            }
                            out.setPointer(jlong(array));
                            successActions.append([array, control, length, val, typeId](JNIEnv * env){
                                for(jsize i = 0; i<length; ++i){
                                    if(control[i] != array[i]){
                                        env->SetObjectArrayElement(jobjectArray(val), i, QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, array[i], *typeId));
                                    }
                                }
                            });
                            resolved = true;
                            break;
                        }
                        case EntryTypes::StdFunctionTypeInfo:
                            isValueFunctional = true;
                            Q_FALLTHROUGH();
                        case EntryTypes::ObjectTypeInfo:
                        case EntryTypes::InterfaceTypeInfo:
                        case EntryTypes::QObjectTypeInfo:
                            if(!isValueFunctional && !resolved){
                                resolved = true;
                                QVector<void*> control;
                                void** array = length==0 ? nullptr : new void*[size_t(length)];
                                cleaners.append(Cleanup{[array](){ delete[] array; }});
                                for(jsize i = 0; i<length; ++i){
                                    jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                                    if(!entry){
                                        array[i] = nullptr;
                                    }else if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, entry)){
                                        array[i] = link->pointer();
                                    }else if(!QtJambiAPI::convertJavaToNative(__jni_env, entry, array+i, *typeId)){
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                    }
                                    control << array[i];
                                }
                                out.setPointer(jlong(array));
                                successActions.append([array, control, length, val, typeId](JNIEnv * env){
                                    for(jsize i = 0; i<length; ++i){
                                        if(control[i] != array[i]){
                                            env->SetObjectArrayElement(jobjectArray(val), i, QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, array[i], *typeId));
                                        }
                                    }
                                });
                                break;
                            }
                            Q_FALLTHROUGH();
                        case EntryTypes::InterfaceValueTypeInfo:
                        case EntryTypes::ValueTypeInfo:
                        case EntryTypes::FlagsTypeInfo:
                        case EntryTypes::SpecialTypeInfo:
                        case EntryTypes::StringTypeInfo:
                        case EntryTypes::PrimitiveTypeInfo:
                        {
                            resolved = true;
                            if(!argMetaType)
                                _argMetaType.reset(argMetaType = new QMetaType(::registeredMetaType(*typeId)));
                            if(!argMetaType->isValid())
                                _argMetaType.reset(argMetaType = nullptr);
                            if(!argMetaType){
                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                return;
                            }
                            char* array = length==0 ? nullptr : new char[size_t(length) * size];
                            try{
                                for(jsize i = 0; i<length; ++i){
                                    jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                                    void * ptr = array+size_t(i)*size;
                                    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, entry)){
                                        argMetaType->construct(ptr, link->pointer());
                                    }else{
                                        argMetaType->construct(ptr, nullptr);
                                        if(!QtJambiAPI::convertJavaToNative(__jni_env, entry, ptr, *typeId)){
                                            if(Java::Runtime::Map::isInstanceOf(__jni_env, entry) || Java::Runtime::Collection::isInstanceOf(__jni_env, entry)){
                                                QVariant variant = CoreAPI::convertCheckedObjectToQVariant(__jni_env, entry, *argMetaType);
                                                if(variant.metaType()==*argMetaType || variant.convert(*argMetaType)){
                                                    argMetaType->destruct(ptr);
                                                    argMetaType->construct(ptr, variant.data());
                                                }else{
                                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                                }
                                            }else{
                                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                            }
                                        }
                                    }
                                    int metaId = argMetaType->id();
                                    cleaners.append(Cleanup{[metaId,ptr](){ QMetaType(metaId).destruct(ptr); }});
                                }
                                cleaners.append(Cleanup{[array](){ delete[] array; }});
                            }catch(...){
                                cleaners.append(Cleanup{[array](){ delete[] array; }});
                                throw;
                            }
                            out.setPointer(jlong(array));
                            int metaType = argMetaType->id();
                            successActions.append([array, length, val, typeId, size, metaType](JNIEnv * env){
                                for(jsize i = 0; i<length; ++i){
                                    jobject obj = env->GetObjectArrayElement(jobjectArray(val), i);
                                    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, obj)){
                                        if(link->pointer() && !link->isShell()){
                                            QMetaType argMetaType(metaType);
                                            argMetaType.destruct(link->pointer());
                                            argMetaType.construct(link->pointer(), array+size_t(i)*size);
                                            continue;
                                        }
                                    }
                                    jobject newObj = QtJambiAPI::convertNativeToJavaObjectAsCopy(env, array+size_t(i)*size, *typeId);
                                    if(!Java::Runtime::Objects::equals(env, obj, newObj)){
                                        env->SetObjectArrayElement(jobjectArray(val), i, newObj);
                                    }
                                }
                            });
                        }
                            break;
                        default:
                            break;
                        }
                    }
                    if(!resolved){
                        if(argMetaType){
                            if(argMetaType->flags() & QMetaType::IsPointer){
                                QVector<void*> control;
                                void** array = length==0 ? nullptr : new void*[size_t(length)];
                                cleaners.append(Cleanup{[array](){ delete[] array; }});
                                for(jsize i = 0; i<length; ++i){
                                    jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                                    if(!entry){
                                        array[i] = nullptr;
                                    }else if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, entry)){
                                        array[i] = link->pointer();
                                    }else if(!typeId || !QtJambiAPI::convertJavaToNative(__jni_env, entry, array+i, *typeId)){
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                    }
                                    control << array[i];
                                }
                                out.setPointer(jlong(array));
                                if(typeId){
                                    successActions.append([array, control, length, val, typeId](JNIEnv * env){
                                        for(jsize i = 0; i<length; ++i){
                                            if(control[i] != array[i]){
                                                env->SetObjectArrayElement(jobjectArray(val), i, QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, array[i], *typeId));
                                            }
                                        }
                                    });
                                }else{
                                    successActions.append([array, control, length, val, argClassType](JNIEnv * env){
                                        for(jsize i = 0; i<length; ++i){
                                            if(control[i] != array[i]){
                                                env->SetObjectArrayElement(jobjectArray(val), i, QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, array[i], argClassType));
                                            }
                                        }
                                    });
                                }
                            }else{
                                resolved = true;
                                if(!argMetaType)
                                    _argMetaType.reset(argMetaType = new QMetaType(::registeredMetaType(*typeId)));
                                if(!argMetaType->isValid())
                                    _argMetaType.reset(argMetaType = nullptr);
                                if(!argMetaType){
                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                    return;
                                }
                                char* array = length==0 ? nullptr : new char[size_t(length) * size];
                                try{
                                    for(jsize i = 0; i<length; ++i){
                                        jobject entry = __jni_env->GetObjectArrayElement(jobjectArray(val), i);
                                        void * ptr = array+size_t(i)*size;
                                        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, entry)){
                                            argMetaType->construct(ptr, link->pointer());
                                        }else{
                                            argMetaType->construct(ptr, nullptr);
                                            if(!typeId || !QtJambiAPI::convertJavaToNative(__jni_env, entry, ptr, *typeId)){
                                                if(Java::Runtime::Map::isInstanceOf(__jni_env, entry) || Java::Runtime::Collection::isInstanceOf(__jni_env, entry)){
                                                    QVariant variant = CoreAPI::convertCheckedObjectToQVariant(__jni_env, entry, *argMetaType);
                                                    if(variant.metaType()==*argMetaType || variant.convert(*argMetaType)){
                                                        argMetaType->destruct(ptr);
                                                        argMetaType->construct(ptr, variant.data());
                                                    }else{
                                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                                    }
                                                }else{
                                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, entry)) QTJAMBI_STACKTRACEINFO );
                                                }
                                            }
                                        }
                                        int metaId = argMetaType->id();
                                        cleaners.append(Cleanup{[metaId,ptr](){ QMetaType(metaId).destruct(ptr); }});
                                    }
                                    cleaners.append(Cleanup{[array](){ delete[] array; }});
                                }catch(...){
                                    cleaners.append(Cleanup{[array](){ delete[] array; }});
                                    throw;
                                }
                                out.setPointer(jlong(array));
                                int metaType = argMetaType->id();
                                if(typeId){
                                    successActions.append([array, length, val, typeId, size, metaType](JNIEnv * env){
                                        for(jsize i = 0; i<length; ++i){
                                            jobject obj = env->GetObjectArrayElement(jobjectArray(val), i);
                                            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, obj)){
                                                if(link->pointer() && !link->isShell()){
                                                    QMetaType argMetaType(metaType);
                                                    argMetaType.destruct(link->pointer());
                                                    argMetaType.construct(link->pointer(), array+size_t(i)*size);
                                                    continue;
                                                }
                                            }
                                            jobject newObj = QtJambiAPI::convertNativeToJavaObjectAsCopy(env, array+size_t(i)*size, *typeId);
                                            if(!Java::Runtime::Objects::equals(env, obj, newObj)){
                                                env->SetObjectArrayElement(jobjectArray(val), i, newObj);
                                            }
                                        }
                                    });
                                }else{
                                    successActions.append([array, length, val, argClassType, size, metaType](JNIEnv * env){
                                        for(jsize i = 0; i<length; ++i){
                                            jobject obj = env->GetObjectArrayElement(jobjectArray(val), i);
                                            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, obj)){
                                                if(link->pointer() && !link->isShell()){
                                                    QMetaType argMetaType(metaType);
                                                    argMetaType.destruct(link->pointer());
                                                    argMetaType.construct(link->pointer(), array+size_t(i)*size);
                                                    continue;
                                                }
                                            }
                                            jobject newObj = QtJambiAPI::convertNativeToJavaObjectAsCopy(env, array+size_t(i)*size, argClassType);
                                            if(!Java::Runtime::Objects::equals(env, obj, newObj)){
                                                env->SetObjectArrayElement(jobjectArray(val), i, newObj);
                                            }
                                        }
                                    });
                                }
                            }
                        }else{
                            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                        }
                    }
                    resolved = true;
                }else{
                    {
                        const SuperTypeInfos infos = SuperTypeInfos::fromClass(__jni_env, argClassType);
                        if(infos.isEmpty()){
                            if(argMetaType){
                                typeId = getTypeByMetaType(*argMetaType);
                                size = size_t(argMetaType->sizeOf());
                                alignment = size_t(argMetaType->alignOf());
                            }else{
                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                            }
                        }else{
                            typeId = &infos.first().typeId();
                            size = infos.first().size();
                            alignment = infos.first().alignment();
                        }
                    }
                    if(typeId && argMetaType && metaTypeOverridesClass(*argMetaType, *typeId)){
                        // e.g. QMap<QString,QRect>: the Java class QMap only knows the placeholder
                        // instantiation; converted via the meta type below (!resolved)
                        typeId = getTypeByMetaType(*argMetaType);
                        size = size_t(argMetaType->sizeOf());
                        alignment = size_t(argMetaType->alignOf());
                    }
                    void* ptr = nullptr;
                    if(typeId){
                        bool isValueFunctional = false;
                        switch(getEntryType(*typeId)){
                        case EntryTypes::FunctionPointerTypeInfo:
                            isValueFunctional = true;
                            // the conversion stores the function address itself into ptr
                            if(QtJambiAPI::convertJavaToNative(__jni_env, val, &ptr, *typeId)){
                                out.setPointer(ptr);
                            }else{
                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                            }
                            resolved = true;
                            break;
                        case EntryTypes::StdFunctionTypeInfo:
                            isValueFunctional = true;
                            Q_FALLTHROUGH();
                        case EntryTypes::ObjectTypeInfo:
                        case EntryTypes::InterfaceTypeInfo:
                        case EntryTypes::QObjectTypeInfo:
                            if(!isValueFunctional && !resolved){
                                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                    out.setPointer(link->pointer());
                                }else if(QtJambiAPI::convertJavaToNative(__jni_env, val, &ptr, *typeId)){
                                    out.setPointer(ptr);
                                }else{
                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                }
                                resolved = true;
                                break;
                            }
                            Q_FALLTHROUGH();
                        case EntryTypes::InterfaceValueTypeInfo:
                        case EntryTypes::ValueTypeInfo:
                        {
                            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                ptr = link->pointer();
                                if(!argMetaType){
                                    QMetaType linkMetaType = metaTypeOfLink(link);
                                    if(linkMetaType.isValid())
                                        _argMetaType.reset(argMetaType = new QMetaType(linkMetaType));
                                }
                                if(argPointerOrReference==0 && !isReferenceMetaType){
                                    if(!argMetaType)
                                        _argMetaType.reset(argMetaType = new QMetaType(::registeredMetaType(*typeId)));
                                    if(!argMetaType->isValid())
                                        _argMetaType.reset(argMetaType = nullptr);
                                    if(argMetaType){
                                        ptr = argMetaType->create(ptr);
                                        out.setValue(ptr, NativeCall::Type::fromMetaType(*argMetaType));
                                        cleaners.append(argumentCopyCleanup(invocationPerformed, *argMetaType, ptr));
                                    }else{
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                    }
                                }else{
                                    out.setPointer(ptr);
                                }
                            }else{
                                if(!argMetaType)
                                    _argMetaType.reset(argMetaType = new QMetaType(::registeredMetaType(*typeId)));
                                if(!argMetaType->isValid())
                                    _argMetaType.reset(argMetaType = nullptr);
                                if(argMetaType){
                                    ptr = argMetaType->create(nullptr);
                                    if(!QtJambiAPI::convertJavaToNative(__jni_env, val, ptr, *typeId)){
                                        if(Java::Runtime::Map::isInstanceOf(__jni_env, val) || Java::Runtime::Collection::isInstanceOf(__jni_env, val)){
                                            QVariant variant = CoreAPI::convertCheckedObjectToQVariant(__jni_env, val, *argMetaType);
                                            if(variant.metaType()==*argMetaType || variant.convert(*argMetaType)){
                                                argMetaType->destruct(ptr);
                                                argMetaType->construct(ptr, variant.data());
                                            }else{
                                                argMetaType->destroy(ptr);
                                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, val)) QTJAMBI_STACKTRACEINFO );
                                                return;
                                            }
                                        }else{
                                            argMetaType->destroy(ptr);
                                            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, val)) QTJAMBI_STACKTRACEINFO );
                                            return;
                                        }
                                    }
                                    if(argPointerOrReference==0 && !isReferenceMetaType){
                                        out.setValue(ptr, NativeCall::Type::fromMetaType(*argMetaType));
                                        cleaners.append(argumentCopyCleanup(invocationPerformed, *argMetaType, ptr));
                                    }else{
                                        out.setPointer(ptr);
                                        QMetaType metaType = *argMetaType;
                                        cleaners.append(Cleanup{[metaType, ptr](){ metaType.destroy(ptr); }});
                                    }
                                }else{
                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, val)) QTJAMBI_STACKTRACEINFO );
                                }
                            }
                            resolved = true;
                        }
                        break;
                        case EntryTypes::FlagsTypeInfo:
                        case EntryTypes::SpecialTypeInfo:
                        case EntryTypes::StringTypeInfo:
                        case EntryTypes::PrimitiveTypeInfo:
                            {
                                if(!argMetaType)
                                    _argMetaType.reset(argMetaType = new QMetaType(::registeredMetaType(*typeId)));
                                if(!argMetaType->isValid())
                                    _argMetaType.reset(argMetaType = nullptr);
                                if(argPointerOrReference==0 && !isReferenceMetaType){
                                    if(size>0){
                                        if(argMetaType)
                                            ptr = argMetaType->create(nullptr);
                                        else{
                                            if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                                                ptr = operator new(size, std::align_val_t(alignment));
                                            else
                                                ptr = operator new(size);
                                        }
                                        if(QtJambiAPI::convertJavaToNative(__jni_env, val, ptr, *typeId)){
                                            out.setValue(ptr, nativeTypeOf(argMetaType, size, alignment));
                                            cleaners.append(argumentCopyCleanup(invocationPerformed, argMetaType ? *argMetaType : QMetaType(), ptr));
                                        }else{
                                            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                        }
                                    }else{
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                    }
                                }else if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                    out.setPointer(link->pointer());
                                }else{
                                    if(size>0){
                                        if(argMetaType){
                                            ptr = argMetaType->create(nullptr);
                                            if(QtJambiAPI::convertJavaToNative(__jni_env, val, ptr, *typeId)){
                                                out.setPointer(ptr);
                                                QMetaType metaType = *argMetaType;
                                                cleaners.append(Cleanup{[metaType, ptr](){ metaType.destroy(ptr); }});
                                                if(argPointerOrReference!=-2 || isReferenceMetaType){
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
                                                    if(Java::QtJambi::QLongFlags::isInstanceOf(__jni_env, val)){
                                                        successActions.append([ptr, val](JNIEnv* env){
                                                            if(jlong* flag = reinterpret_cast<jlong*>(ptr)){
                                                                Java::QtJambi::QLongFlags::setValue(env, val, *flag);
                                                            }
                                                        });
                                                    }else
#endif
                                                    if(Java::QtJambi::QFlags::isInstanceOf(__jni_env, val)){
                                                        successActions.append([ptr, val](JNIEnv* env){
                                                            if(int* flag = reinterpret_cast<int*>(ptr)){
                                                                Java::QtJambi::QFlags::setValue(env, val, *flag);
                                                            }
                                                        });
                                                    }
                                                }
                                            }else{
                                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                            }
                                        }else{
                                            if(PtrDeleterFunction dlt = deleter(*typeId)){
                                                if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                                                    ptr = operator new(size, std::align_val_t(alignment));
                                                else
                                                    ptr = operator new(size);
                                                if(QtJambiAPI::convertJavaToNative(__jni_env, val, ptr, *typeId)){
                                                    out.setPointer(ptr);
                                                    cleaners.append(Cleanup{[dlt, ptr](){ dlt(ptr,false); }});
                                                }else{
                                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                                }
                                            }else{
                                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                            }
                                        }
                                    }else{
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                    }
                                }
                                resolved = true;
                            }
                            break;
                        default:
                            break;
                        }
                    }
                    if(!resolved){
                        if(argPointerOrReference!=0 || isReferenceMetaType){
                            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                out.setPointer(link->pointer());
                            }else{
                                out.setPointer(val);
                            }
                        }else if(argMetaType){
                            if(argMetaType->flags() & QMetaType::IsPointer){
                                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                    out.setPointer(link->pointer());
                                }else if(typeId && QtJambiAPI::convertJavaToNative(__jni_env, arg, &ptr, *typeId)){
                                    out.setPointer(ptr);
                                }else{
                                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                }
                            }else{
                                QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val);
                                if(link && !link->isQObject()){
                                    // the native object of a container can be another instantiation
                                    if(metaTypeOfLink(link)!=*argMetaType)
                                        link.reset();
                                }
                                if(link){
                                    ptr = link->pointer();
                                    if(argPointerOrReference==0 && !isReferenceMetaType){
                                        ptr = argMetaType->create(ptr);
                                        out.setValue(ptr, NativeCall::Type::fromMetaType(*argMetaType));
                                        cleaners.append(argumentCopyCleanup(invocationPerformed, *argMetaType, ptr));
                                    }else{
                                        out.setPointer(ptr);
                                    }
                                }else{
                                    ptr = argMetaType->create(nullptr);
                                    if(!typeId || !QtJambiAPI::convertJavaToNative(__jni_env, val, ptr, *typeId)){
                                        if(Java::Runtime::Map::isInstanceOf(__jni_env, val) || Java::Runtime::Collection::isInstanceOf(__jni_env, val)){
                                            QVariant variant = CoreAPI::convertCheckedObjectToQVariant(__jni_env, val, *argMetaType);
                                            if(variant.metaType()==*argMetaType || variant.convert(*argMetaType)){
                                                argMetaType->destruct(ptr);
                                                argMetaType->construct(ptr, variant.data());
                                            }else{
                                                argMetaType->destroy(ptr);
                                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, val)) QTJAMBI_STACKTRACEINFO );
                                                return;
                                            }
                                        }else{
                                            argMetaType->destroy(ptr);
                                            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(__jni_env, val)) QTJAMBI_STACKTRACEINFO );
                                            return;
                                        }
                                    }
                                    if(argPointerOrReference==0 && !isReferenceMetaType){
                                        out.setValue(ptr, NativeCall::Type::fromMetaType(*argMetaType));
                                        cleaners.append(argumentCopyCleanup(invocationPerformed, *argMetaType, ptr));
                                    }else{
                                        out.setPointer(ptr);
                                        QMetaType metaType = *argMetaType;
                                        cleaners.append(Cleanup{[metaType, ptr](){ metaType.destroy(ptr); }});
                                    }
                                }
                            }
                        }else{
                            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, val)){
                                if(!link->isQObject()){
                                    QMetaType linkMetaType = metaTypeOfLink(link);
                                    if(linkMetaType.isValid()){
                                        _argMetaType.reset(argMetaType = new QMetaType(linkMetaType));
                                        ptr = argMetaType->create(link->pointer());
                                        out.setValue(ptr, NativeCall::Type::fromMetaType(*argMetaType));
                                        cleaners.append(argumentCopyCleanup(invocationPerformed, *argMetaType, ptr));
                                    }else{
                                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                                    }
                                }
                            }else{
                                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, argClassType)) QTJAMBI_STACKTRACEINFO );
                            }
                        }
                    }
                }// all others are allowed
            }
        }
        Q_UNUSED(resolved)
        if(!out.isSet){
            // boxed primitives, buffers, primitive arrays
            convertPlainArgument(__jni_env, i, val, argMetaType, out, cleaners, successActions);
        }
        nativeArguments.append(out);
    }
}

enum class InvocationReturnKind{
    Unresolved,
    Void,
    Byte,
    Short,
    Int,
    Long,
    Float,
    Double,
    Boolean,
    Char,
    Pointer
};

// Storage of a value returned by value; destroys and releases it unless adopted.
struct InvocationReturnBuffer{
    void* data = nullptr;
    size_t size = 0;
    size_t alignment = 1;
    const QMetaType* metaType = nullptr;
    bool constructed = false;

    InvocationReturnBuffer(size_t _size, size_t _alignment, const QMetaType* _metaType)
        : size(qMax<size_t>(_size, 16)), // scalar results are written as 8 byte registers
          alignment(qMax<size_t>(_alignment, alignof(quint64))),
          metaType(_metaType){
        if(alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
            data = operator new(size, std::align_val_t(alignment));
        else
            data = operator new(size);
        memset(data, 0, size);
    }
    ~InvocationReturnBuffer(){
        if(data){
            if(constructed && metaType && metaType->isValid())
                metaType->destruct(data);
            if(alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                operator delete(data, std::align_val_t(alignment));
            else
                operator delete(data);
        }
    }
    void release(){ data = nullptr; }
    Q_DISABLE_COPY_MOVE(InvocationReturnBuffer)
};

} // anonymous namespace

#ifdef QTJAMBI_STACKTRACE
#define QTJAMBI_STACKTRACEINFO_DECL_USE_ENV(env) env QTJAMBI_STACKTRACEINFO
#else
#define QTJAMBI_STACKTRACEINFO_DECL_USE_ENV(env)
#endif

jobject CoreAPI::invokeFunctionPointer(JNIEnv * __jni_env, QFunctionPointer __qt_this, jobject returnType, jobjectArray arguments){
    jsize length = __jni_env->IsSameObject(arguments, nullptr) ? 0 : __jni_env->GetArrayLength(arguments);
    // The first argument marked by QGenericArgument.asVariadic() starts the variadic arguments.
    int fixedArgumentCount = -1;
    for(jsize i = 0; i<length; ++i){
        jobject arg = __jni_env->GetObjectArrayElement(arguments, i);
        bool isVariadic = Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)
                && Java::QtCore::QGenericArgument::variadic(__jni_env, arg);
        __jni_env->DeleteLocalRef(arg);
        if(isVariadic){
            fixedArgumentCount = int(i);
            break;
        }
    }
    // The direct calls below use non-variadic function types; variadic arguments must
    // go through NativeCall because some ABIs pass them differently (Apple arm64, Windows arm64).
    const jsize directCallLength = fixedArgumentCount>=0 && fixedArgumentCount<length ? -1 : length;
    QMetaType* returnMetaType = nullptr;
    jint returnPointerOrReference = 0;
    jclass returnClassType = nullptr;
    const std::type_info* returnTypeId = nullptr;
    InvocationReturnKind returnKind = InvocationReturnKind::Unresolved;
    bool isFunctionPointer = false;
    bool isReferenceMetaType = false;
    if(Java::QtCore::QGenericArgumentType::isInstanceOf(__jni_env, returnType)){
        returnMetaType = qtjambi_cast<QMetaType*>(__jni_env, Java::QtCore::QGenericArgumentType::metaType(__jni_env, returnType));
        if(returnMetaType && !returnMetaType->isValid())
            returnMetaType = nullptr;
        if(returnMetaType)
            isReferenceMetaType = QByteArray(returnMetaType->name()).endsWith("&");
        returnPointerOrReference = Java::QtCore::QGenericArgumentType::pointerOrReference(__jni_env, returnType);
        returnClassType = Java::QtCore::QGenericArgumentType::classType(__jni_env, returnType);
    }else if(Java::Runtime::Class::isInstanceOf(__jni_env, returnType)){
        returnClassType = jclass(returnType);
    }else{
        returnType = nullptr;
    }
    bool returnValueResolved = false;
    if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, nullptr)
            || __jni_env->IsSameObject(returnClassType, Java::Runtime::Void::getClass(__jni_env))
            || __jni_env->IsSameObject(returnClassType, Java::Runtime::Void::primitiveType(__jni_env))))
            || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Void)){
        switch(directCallLength){
        case 0:
            (*__qt_this)();
            return nullptr;
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg));
                    return nullptr;
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    reinterpret_cast<void(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg));
                    return nullptr;
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            reinterpret_cast<void(*)(const void*)>(*__qt_this)(*ptr);
                            return nullptr;
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Void;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Integer::getClass(__jni_env))
                                || __jni_env->IsSameObject(returnClassType, Java::Runtime::Integer::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && ( returnMetaType->id()==QMetaType::Int
                                                                    || returnMetaType->id()==QMetaType::UInt
                                                                    || returnMetaType->id()==QMetaType::Char32
                                                                    ))){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaIntegerObject(__jni_env, reinterpret_cast<jint(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Int;
        returnValueResolved = true;
    }else if(!returnMetaType && Java::QtJambi::QtEnumerator::isAssignableFrom(__jni_env, returnClassType)){
        switch(directCallLength){
        case 0:
            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)()>(*__qt_this)(), returnClassType);
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)), returnClassType);
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint32(*)(const void*)>(*__qt_this)(*ptr), returnClassType);
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Int;
        returnValueResolved = true;
    }else if(!returnMetaType && Java::QtJambi::QtByteEnumerator::isAssignableFrom(__jni_env, returnClassType)){
        switch(directCallLength){
        case 0:
            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)()>(*__qt_this)(), returnClassType);
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)), returnClassType);
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint8(*)(const void*)>(*__qt_this)(*ptr), returnClassType);
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Byte;
        returnValueResolved = true;
    }else if(!returnMetaType && Java::QtJambi::QtShortEnumerator::isAssignableFrom(__jni_env, returnClassType)){
        switch(directCallLength){
        case 0:
            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)()>(*__qt_this)(), returnClassType);
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)), returnClassType);
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint16(*)(const void*)>(*__qt_this)(*ptr), returnClassType);
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Short;
        returnValueResolved = true;
    }else if(!returnMetaType && Java::QtJambi::QtLongEnumerator::isAssignableFrom(__jni_env, returnClassType)){
        switch(directCallLength){
        case 0:
            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)()>(*__qt_this)(), returnClassType);
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)), returnClassType);
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return CoreAPI::convertEnumToJavaObject(__jni_env, reinterpret_cast<qint64(*)(const void*)>(*__qt_this)(*ptr), returnClassType);
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Long;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Byte::getClass(__jni_env))
                                    || __jni_env->IsSameObject(returnClassType, Java::Runtime::Byte::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && ( returnMetaType->id()==QMetaType::Char
                                                                    || returnMetaType->id()==QMetaType::UChar
                                                                    || returnMetaType->id()==QMetaType::SChar ))){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaByteObject(__jni_env, reinterpret_cast<jbyte(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Byte;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Short::getClass(__jni_env))
                                    || __jni_env->IsSameObject(returnClassType, Java::Runtime::Short::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && ( returnMetaType->id()==QMetaType::Short
                                                                    || returnMetaType->id()==QMetaType::UShort))){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaShortObject(__jni_env, reinterpret_cast<jshort(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Short;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Long::getClass(__jni_env))
                                     || __jni_env->IsSameObject(returnClassType, Java::Runtime::Long::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && ( returnMetaType->id()==QMetaType::LongLong
                                                                    || returnMetaType->id()==QMetaType::ULongLong))){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaLongObject(__jni_env, reinterpret_cast<jlong(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Long;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Float::getClass(__jni_env))
                                    || __jni_env->IsSameObject(returnClassType, Java::Runtime::Float::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Float)){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaFloatObject(__jni_env, reinterpret_cast<float(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Float;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Double::getClass(__jni_env))
                                     || __jni_env->IsSameObject(returnClassType, Java::Runtime::Double::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Double)){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaDoubleObject(__jni_env, reinterpret_cast<double(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Double;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Boolean::getClass(__jni_env))
                                     || __jni_env->IsSameObject(returnClassType, Java::Runtime::Boolean::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Bool)){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaBooleanObject(__jni_env, reinterpret_cast<bool(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        returnKind = InvocationReturnKind::Boolean;
        returnValueResolved = true;
    }else if((!returnMetaType && (__jni_env->IsSameObject(returnClassType, Java::Runtime::Character::getClass(__jni_env))
                                    || __jni_env->IsSameObject(returnClassType, Java::Runtime::Character::primitiveType(__jni_env))))
             || (returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Char16)
             ){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)()>(*__qt_this)());
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)));
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)));
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)));
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)));
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)));
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)));
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)));
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::toJavaCharacterObject(__jni_env, reinterpret_cast<jchar(*)(const void*)>(*__qt_this)(*ptr));
                        }
                    }
                }
            }
        }
        if(returnMetaType && returnPointerOrReference==0 && !isReferenceMetaType && returnMetaType->id()==QMetaType::Char16){
            returnKind = InvocationReturnKind::Char;
            returnValueResolved = true;
        }
    }else if(((returnMetaType && AbstractContainerAccess::isPointerType(*returnMetaType))
             || AbstractContainerAccess::isPointerType(QMetaType(registerMetaType(__jni_env, returnClassType, false, false))))
             // returned function pointers may be closures of Java functions: resolved to their owner below
             && !(returnClassType && Java::QtCore::QFunctionPointer::isSameClass(__jni_env, returnClassType))){
        switch(directCallLength){
        case 0:
            return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)()>(*__qt_this)(), returnClassType);
        case 1:
            {
                jobject arg = __jni_env->GetObjectArrayElement(arguments, 0);
                if(Java::Runtime::Byte::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(jbyte)>(*__qt_this)(qtjambi_cast<jbyte>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Short::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(jshort)>(*__qt_this)(qtjambi_cast<jshort>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Integer::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(jint)>(*__qt_this)(qtjambi_cast<jint>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Long::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(jlong)>(*__qt_this)(qtjambi_cast<jlong>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Double::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(double)>(*__qt_this)(qtjambi_cast<double>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Float::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(float)>(*__qt_this)(qtjambi_cast<float>(__jni_env, arg)), returnClassType);
                }else if(Java::Runtime::Boolean::isInstanceOf(__jni_env, arg)){
                    return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(bool)>(*__qt_this)(qtjambi_cast<bool>(__jni_env, arg)), returnClassType);
                }else{
                    // the meta type field only exists in QGenericArgument
                    const QMetaType* metaType = nullptr;
                    if(Java::QtCore::QGenericArgument::isInstanceOf(__jni_env, arg)){
                        metaType = qtjambi_cast<const QMetaType*>(__jni_env, Java::QtCore::QGenericArgument::metaType(__jni_env, arg));
                        arg = Java::QtCore::QGenericArgument::value(__jni_env, arg);
                    }
                    if(metaType && AbstractContainerAccess::isPointerType(*metaType)){
                        QVariant variant = qtjambi_cast<QVariant>(__jni_env, arg);
                        if(variant.isValid() && variant.convert(*metaType)){
                            void*const* ptr = reinterpret_cast<void*const*>(variant.data());
                            return QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, reinterpret_cast<void*(*)(const void*)>(*__qt_this)(*ptr), returnClassType);
                        }
                    }
                }
            }
        }
    }
    // by-value return type: size and alignment, 0 if not returned by value
    size_t returnSize = 0;
    size_t returnAlignment = 1;

    QScopedPointer<QMetaType> _returnMetaType;
    if(!returnValueResolved){
        size_t size = 0;
        size_t alignment = 1;
        const SuperTypeInfos infos = SuperTypeInfos::fromClass(__jni_env, returnClassType);
        if(infos.isEmpty()){
            if(!returnMetaType){
                QMetaType metaTypeId = registerMetaType(__jni_env, returnClassType, false, false);
                if(metaTypeId.isValid())
                    _returnMetaType.reset(returnMetaType = new QMetaType(metaTypeId));
            }
            if(returnMetaType){
                returnTypeId = getTypeByMetaType(*returnMetaType);
                size = returnMetaType->sizeOf();
                alignment = returnMetaType->alignOf();
            }
        }else if(returnMetaType && metaTypeOverridesClass(*returnMetaType, infos.first().typeId())){
            // e.g. QMap<QString,QRect> instead of the placeholder type of the Java class QMap
            returnTypeId = getTypeByMetaType(*returnMetaType);
            size = returnMetaType->sizeOf();
            alignment = returnMetaType->alignOf();
        }else{
            returnTypeId = &infos.first().typeId();
            size = infos.first().size();
            alignment = infos.first().alignment();
        }
        if(returnTypeId){
            switch(getEntryType(*returnTypeId)){
            case EntryTypes::FunctionPointerTypeInfo:
                returnKind = InvocationReturnKind::Pointer;
                isFunctionPointer = true;
                break;
            case EntryTypes::StdFunctionTypeInfo:
                if(returnPointerOrReference==0 && !isReferenceMetaType){
                    if(size==0)
                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, returnClassType)) QTJAMBI_STACKTRACEINFO );
                    returnSize = size;
                    returnAlignment = alignment;
                    if(!returnMetaType){
                        QMetaType metaTypeId = ::registeredMetaType(*returnTypeId);
                        if(metaTypeId.isValid())
                            _returnMetaType.reset(returnMetaType = new QMetaType(metaTypeId));
                    }
                }else{
                    returnKind = InvocationReturnKind::Pointer;
                }
                break;
            case EntryTypes::ObjectTypeInfo:
            case EntryTypes::InterfaceTypeInfo:
            case EntryTypes::QObjectTypeInfo:
                returnKind = InvocationReturnKind::Pointer;
                break;
            case EntryTypes::FlagsTypeInfo:
            case EntryTypes::InterfaceValueTypeInfo:
            case EntryTypes::ValueTypeInfo:
            case EntryTypes::SpecialTypeInfo:
            case EntryTypes::StringTypeInfo:
            case EntryTypes::PrimitiveTypeInfo:
                if(returnPointerOrReference==0 && !isReferenceMetaType){
                    if(size==0)
                        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, returnClassType)) QTJAMBI_STACKTRACEINFO );
                    returnSize = size;
                    returnAlignment = alignment;
                    if(!returnMetaType){
                        QMetaType metaTypeId = ::registeredMetaType(*returnTypeId);
                        if(metaTypeId.isValid())
                            _returnMetaType.reset(returnMetaType = new QMetaType(metaTypeId));
                    }
                }else{
                    returnKind = InvocationReturnKind::Pointer;
                }
                break;
            default:
                if(!returnMetaType){
                    QMetaType metaTypeId = ::registeredMetaType(*returnTypeId);
                    if(metaTypeId.isValid())
                        _returnMetaType.reset(returnMetaType = new QMetaType(metaTypeId));
                }
                if(returnMetaType){
                    if(returnMetaType->flags() & QMetaType::IsPointer){
                        returnKind = InvocationReturnKind::Pointer;
                    }else{
                        returnSize = size;
                        returnAlignment = alignment;
                    }
                }else{
                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, returnClassType)) QTJAMBI_STACKTRACEINFO );
                    return nullptr;
                }
                break;
            }
        }else if(returnPointerOrReference!=0 || isReferenceMetaType){
            returnKind = InvocationReturnKind::Pointer;
        }else if(returnMetaType){
            if(returnMetaType->flags() & QMetaType::IsPointer){
                returnKind = InvocationReturnKind::Pointer;
            }else{
                returnSize = size;
                returnAlignment = alignment;
            }
        }else{
            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(__jni_env, returnClassType)) QTJAMBI_STACKTRACEINFO );
            return nullptr;
        }
    }
    // Declared before the cleaners: argument copies are released depending on whether the call happened.
    bool invocationPerformed = false;
    QVector<Cleanup> cleaners;
    QVector<SuccessAction> successActions;
    QVector<InvocationArgument> nativeArguments;
    nativeArguments.reserve(length);
    convertArgumentList(cleaners, successActions, nativeArguments, &invocationPerformed, __jni_env, arguments, length);
    QVarLengthArray<NativeCall::Argument, 16> callArguments(nativeArguments.size());
    for(int i=0; i<nativeArguments.size(); ++i){
        const InvocationArgument& nativeArgument = nativeArguments.at(i);
        callArguments[i].type = &nativeArgument.type;
        callArguments[i].data = nativeArgument.value();
    }
    QString errorMessage;
    jobject result = nullptr;
    if(returnSize>0){
        // returned by value
        NativeCall::Type nativeReturnType = returnMetaType ? NativeCall::Type::fromMetaType(*returnMetaType)
                                                           : NativeCall::Type::aggregate(returnSize, returnAlignment);
        if(nativeReturnType.isVoid() || nativeReturnType.size!=returnSize){
            nativeReturnType = NativeCall::Type::aggregate(returnSize, returnAlignment);
        }
        InvocationReturnBuffer buffer(returnSize, returnAlignment, returnMetaType);
        invocationPerformed = NativeCall::call(__qt_this, nativeReturnType, buffer.data,
                                               callArguments.constData(), int(callArguments.size()),
                                               fixedArgumentCount, &errorMessage);
        if(!invocationPerformed){
            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, errorMessage QTJAMBI_STACKTRACEINFO );
            return nullptr;
        }
        buffer.constructed = true;
        try{
            if(returnTypeId){
                result = QtJambiAPI::convertNativeToJavaObjectAsCopy(__jni_env, buffer.data, *returnTypeId);
            }else if(!returnMetaType){
                result = QtJambiAPI::convertNativeToJavaObjectAsCopy(__jni_env, buffer.data, returnClassType);
            }
            // else: meta type without C++ type (e.g. QMap<QString,QRect>), converted via QVariant below
        }catch(const JavaException&){
            if(!returnMetaType)
                throw;
            result = nullptr;
        }
        if(result){
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(__jni_env, result)){
                if(link->pointer()==buffer.data){
                    // the Java object adopted the returned value
                    buffer.release();
                }
            }
        }else if(returnMetaType){
            result = QtJambiAPI::convertQVariantToJavaObject(__jni_env, QVariant(*returnMetaType, buffer.data));
        }
    }else{
        NativeCall::Type nativeReturnType;
        switch(returnKind){
        case InvocationReturnKind::Byte: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::SInt8); break;
        case InvocationReturnKind::Short: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::SInt16); break;
        case InvocationReturnKind::Int: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::SInt32); break;
        case InvocationReturnKind::Long: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::SInt64); break;
        case InvocationReturnKind::Float: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::Float); break;
        case InvocationReturnKind::Double: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::Double); break;
        case InvocationReturnKind::Boolean: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::UInt8); break;
        case InvocationReturnKind::Char: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::UInt16); break;
        case InvocationReturnKind::Pointer: nativeReturnType = NativeCall::Type::pointer(); break;
        case InvocationReturnKind::Unresolved:
        case InvocationReturnKind::Void: nativeReturnType = NativeCall::Type::scalar(NativeCall::Kind::Void); break;
        }
        union{
            quint64 u64;
            double d;
            unsigned char bytes[16];
        } value = {};
        invocationPerformed = NativeCall::call(__qt_this, nativeReturnType, &value,
                                               callArguments.constData(), int(callArguments.size()),
                                               fixedArgumentCount, &errorMessage);
        if(!invocationPerformed){
            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(__jni_env, errorMessage QTJAMBI_STACKTRACEINFO );
            return nullptr;
        }
        switch(returnKind){
        case InvocationReturnKind::Byte: { qint8 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaByteObject(__jni_env, v); break; }
        case InvocationReturnKind::Short: { qint16 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaShortObject(__jni_env, v); break; }
        case InvocationReturnKind::Int: { qint32 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaIntegerObject(__jni_env, v); break; }
        case InvocationReturnKind::Long: { qint64 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaLongObject(__jni_env, v); break; }
        case InvocationReturnKind::Float: { float v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaFloatObject(__jni_env, v); break; }
        case InvocationReturnKind::Double: { double v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaDoubleObject(__jni_env, v); break; }
        case InvocationReturnKind::Boolean: { quint8 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaBooleanObject(__jni_env, v!=0); break; }
        case InvocationReturnKind::Char: { quint16 v; memcpy(&v, value.bytes, sizeof(v)); result = QtJambiAPI::toJavaCharacterObject(__jni_env, jchar(v)); break; }
        default: break;
        }
        if(returnKind==InvocationReturnKind::Pointer){
            void* ptr = nullptr;
            memcpy(&ptr, value.bytes, sizeof(ptr));
            if(ptr){
                if(returnPointerOrReference==2 && returnClassType){
                    result = javaObjectForFunctionPointer(__jni_env, reinterpret_cast<QFunctionPointer>(ptr), returnClassType);
                }else if(jobject owner = isFunctionPointer && returnClassType ? closureOwner(__jni_env, reinterpret_cast<QFunctionPointer>(ptr)) : nullptr){
                    // the returned address is a closure of a Java function: its owner (typed)
                    result = javaObjectForOwnedClosure(__jni_env, reinterpret_cast<QFunctionPointer>(ptr), owner, returnClassType);
                }else{
                    // function pointer types take the function address itself
                    // (FunctionPointerTypeEntry::convertToJava copies from &qt_object)
                    void* _ptr = ptr;
                    if(returnTypeId){
                        if(isFunctionPointer || (!isReferenceMetaType && (returnPointerOrReference==0 || returnPointerOrReference==-2)))
                            result = QtJambiAPI::convertNativeToJavaObjectAsCopy(__jni_env, _ptr, *returnTypeId);
                        else
                            result = QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, _ptr, *returnTypeId);
                    }else {
                        if(isFunctionPointer || (!isReferenceMetaType && (returnPointerOrReference==0 || returnPointerOrReference==-2))){
                            result = QtJambiAPI::convertNativeToJavaObjectAsCopy(__jni_env, _ptr, returnClassType);
                        }else{
                            result = QtJambiAPI::convertNativeToJavaObjectAsWrapper(__jni_env, _ptr, returnClassType);
                        }
                    }
                }
            }
        }else if(!returnMetaType && Java::QtJambi::QtEnumerator::isAssignableFrom(__jni_env, returnClassType)){
            if(Java::Runtime::Number::isInstanceOf(__jni_env, result)){
                result = CoreAPI::convertEnumToJavaObject(__jni_env, qint32(Java::Runtime::Number::intValue(__jni_env, result)), returnClassType);
            }else
                result = nullptr;
        }else if(!returnMetaType && Java::QtJambi::QtShortEnumerator::isAssignableFrom(__jni_env, returnClassType)){
            if(Java::Runtime::Number::isInstanceOf(__jni_env, result)){
                result = CoreAPI::convertEnumToJavaObject(__jni_env, qint16(Java::Runtime::Number::shortValue(__jni_env, result)), returnClassType);
            }else
                result = nullptr;
        }else if(!returnMetaType && Java::QtJambi::QtByteEnumerator::isAssignableFrom(__jni_env, returnClassType)){
            if(Java::Runtime::Number::isInstanceOf(__jni_env, result)){
                result = CoreAPI::convertEnumToJavaObject(__jni_env, qint8(Java::Runtime::Number::byteValue(__jni_env, result)), returnClassType);
            }else
                result = nullptr;
        }else if(!returnMetaType && Java::QtJambi::QtLongEnumerator::isAssignableFrom(__jni_env, returnClassType)){
            if(Java::Runtime::Number::isInstanceOf(__jni_env, result)){
                result = CoreAPI::convertEnumToJavaObject(__jni_env, qint64(Java::Runtime::Number::longValue(__jni_env, result)), returnClassType);
            }else
                result = nullptr;
        }
    }
    for(const SuccessAction& action : successActions){
        action(__jni_env);
        JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    }
    return result;
}

/*
 * Native callbacks: Java implementations of functional interfaces as native function pointers.
 * The native function pointer is a NativeCall closure; its handler converts the native
 * arguments to Java, calls QFunctionPointerUtil.CppToJavaInvocationHandler.call(Object[])
 * and converts the result back.
 */
namespace{

enum class CallbackValueKind{
    Void,
    Boolean,
    Byte,
    Short,
    Int,
    Long,
    Float,
    Double,
    Char,
    Enum,               // QtEnumerator, QtByteEnumerator, QtShortEnumerator, QtLongEnumerator
    FunctionalInterface,// Java functional interface as function pointer
    FunctionPointer,    // generated function pointer type
    Pointer,            // objects, pointers and references
    Value               // value types passed by value
};

struct CallbackValue{
    CallbackValueKind kind = CallbackValueKind::Void;
    NativeCall::Type nativeType;
    JObjectWrapper classType;
    QMetaType metaType;
    const std::type_info* typeId = nullptr;
    // const reference argument: values are handed to Java as copies because the Java
    // function may keep the object beyond the call while the referenced value is temporary
    bool isConstReference = false;
};

/*
 * Native side of a closure calling a Java function.
 * The owner is the Java object whose lifetime decides about the closure: the QFunctionPointer
 * created by QFunctionPointer.of() or the Java implementation passed as argument. The owner's link
 * retires the closure when the owner is garbage collected or disposed (see retireJavaCallback):
 * the Java references are released, the closure itself and this object stay as a tombstone so
 * that later calls from native code only issue a warning and return the default value.
 */
struct JavaCallback{
    JObjectWrapper handler;            // CppToJavaInvocationHandler (references the implementation, not the owners)
    // Owners sharing the closure: the QFunctionPointer created by of() and its copies (clone()),
    // or the Java function passed as callback. Weak references; the closure is retired when the
    // last owner is garbage collected or disposed.
    QMutex ownersMutex;
    QList<jweak> owners;
    CallbackValue returnValue;
    QVector<CallbackValue> arguments;
    QFunctionPointer function = nullptr;
    QByteArray interfaceName;
    std::atomic<int> activeCalls{0};
    std::atomic<bool> retired{false};
    std::atomic<bool> released{false};
    std::atomic<bool> warned{false};
};

// Releases the Java references of a retired callback once no call is running anymore.
void releaseJavaCallbackReferences(JavaCallback* callback){
    if(callback->released.exchange(true))
        return;
    QList<jweak> owners;
    {
        QMutexLocker locker(&callback->ownersMutex);
        owners.swap(callback->owners);
    }
    if(!owners.isEmpty()){
        if(DefaultJniEnvironment env{100}){
            for(jweak owner : std::as_const(owners))
                env->DeleteWeakGlobalRef(owner);
        }
    }
    callback->handler = JObjectWrapper();
}


// Link holder of an owner: the closure address (first member, read as QFunctionPointer by the
// conversions) and the owner's entry in JavaCallback::owners.
struct OwnedClosureHolder{
    QFunctionPointer function;
    jweak owner;
};

// Registers object as further owner of the closure; nullptr if the closure is retired already.
OwnedClosureHolder* addClosureOwner(JNIEnv* env, JavaCallback* callback, jobject object){
    jweak owner = env->NewWeakGlobalRef(object);
    {
        QMutexLocker locker(&callback->ownersMutex);
        if(!callback->retired.load()){
            callback->owners << owner;
            return new OwnedClosureHolder{callback->function, owner};
        }
    }
    env->DeleteWeakGlobalRef(owner);
    return nullptr;
}

// Link deleter of an owner: removes it from the owners; the last one retires the closure.
void delete_owned_closure(void* ptr, bool){
    if(OwnedClosureHolder* holder = reinterpret_cast<OwnedClosureHolder*>(ptr)){
        JavaCallback* callback = reinterpret_cast<JavaCallback*>(NativeCall::closureUserData(holder->function));
        bool retire = false;
        if(callback){
            // retired under the lock: addClosureOwner cannot add an owner to a retiring closure
            QMutexLocker locker(&callback->ownersMutex);
            if(callback->owners.removeOne(holder->owner)){
                if(DefaultJniEnvironment env{100})
                    env->DeleteWeakGlobalRef(holder->owner);
            }
            retire = callback->owners.isEmpty() && !callback->retired.exchange(true);
        }
        // the last running call releases the references otherwise
        if(retire && callback->activeCalls.load()==0)
            releaseJavaCallbackReferences(callback);
        delete holder;
    }
}

// Local reference to a living owner of a closure created by QtJambi or nullptr.
jobject closureOwner(JNIEnv* env, QFunctionPointer fp){
    if(!fp)
        return nullptr;
    JavaCallback* callback = reinterpret_cast<JavaCallback*>(NativeCall::closureUserData(fp));
    if(!callback || callback->retired.load())
        return nullptr;
    jobject owner = nullptr;
    QMutexLocker locker(&callback->ownersMutex);
    for(jweak weak : std::as_const(callback->owners)){
        owner = env->NewLocalRef(weak);
        if(owner && !env->IsSameObject(owner, nullptr))
            break;
        if(owner)
            env->DeleteLocalRef(owner);
        owner = nullptr;
    }
    return owner;
}

qint64 loadInteger(const NativeCall::Type& type, const void* data){
    switch(type.kind){
    case NativeCall::Kind::SInt8: { qint8 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::UInt8: { quint8 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::SInt16: { qint16 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::UInt16: { quint16 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::SInt32: { qint32 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::UInt32: { quint32 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::SInt64:
    case NativeCall::Kind::UInt64: { qint64 v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::Float: { float v; memcpy(&v, data, sizeof(v)); return qint64(v); }
    case NativeCall::Kind::Double: { double v; memcpy(&v, data, sizeof(v)); return qint64(v); }
    case NativeCall::Kind::Float16: { qfloat16 v; memcpy(&v, data, sizeof(v)); return qint64(float(v)); }
    case NativeCall::Kind::Pointer: { quintptr v; memcpy(&v, data, sizeof(v)); return qint64(v); }
    default: return 0;
    }
}

double loadFloatingPoint(const NativeCall::Type& type, const void* data){
    switch(type.kind){
    case NativeCall::Kind::Float: { float v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::Double: { double v; memcpy(&v, data, sizeof(v)); return v; }
    case NativeCall::Kind::Float16: { qfloat16 v; memcpy(&v, data, sizeof(v)); return float(v); }
    default: return double(loadInteger(type, data));
    }
}

void storeNumber(const NativeCall::Type& type, void* result, qint64 integer, double floatingPoint, bool isFloatingPointSource){
    InvocationArgument tmp;
    tmp.setNumber(type, integer, floatingPoint, isFloatingPointSource);
    memcpy(result, tmp.value(), type.size);
}

void* loadPointer(const void* data){
    void* ptr = nullptr;
    memcpy(&ptr, data, sizeof(ptr));
    return ptr;
}

void storePointer(void* result, const void* ptr){
    memcpy(result, &ptr, sizeof(ptr));
}

// Java object for a native function pointer of a Java functional interface type.
jobject javaObjectForFunctionPointer(JNIEnv* env, QFunctionPointer fp, jclass functionalInterface){
    if(!fp)
        return nullptr;
    // closure of a Java function: the owner (or an object holding it) instead of a new untyped object
    if(jobject owner = closureOwner(env, fp))
        return javaObjectForOwnedClosure(env, fp, owner, functionalInterface);
    QtJambiStorage* storage = getQtJambiStorage();
    QList<JObjectWrapper> objects;
    {
        QReadLocker locker(storage->lock());
        objects = storage->objectsByFunctionPointers().value(quintptr(fp));
    }
    for(const JObjectWrapper& o : std::as_const(objects)){
        if(o.isInstanceOf(env, functionalInterface))
            return o.object(env);
    }
    jobject result = Java::QtCore::QFunctionPointerUtil::createProxy(env, functionalInterface);
    (void)QtJambiLink::createLinkForNativeObject(
            env,
            result,
            new QFunctionPointer(fp),
            LINK_NAME_ARG(nullptr)
            false/*created_in_java*/,
            false/*is_shell*/,
            &delete_callback_pointer,
            QtJambiLink::Ownership::Java
        );
    JObjectWrapper wrapper(env, result);
    QWriteLocker locker(storage->lock());
    storage->objectsByFunctionPointers()[quintptr(fp)] << std::move(wrapper);
    return result;
}

CallbackValue resolveCallbackValue(JNIEnv* env, jobject genericType, bool isReturn){
    CallbackValue v;
    const QMetaType* metaType = qtjambi_cast<QMetaType*>(env, Java::QtCore::QGenericArgumentType::metaType(env, genericType));
    if(metaType && !metaType->isValid())
        metaType = nullptr;
    const bool isReference = metaType && QByteArray(metaType->name()).endsWith("&");
    const jint pointerOrReference = Java::QtCore::QGenericArgumentType::pointerOrReference(env, genericType);
    jclass classType = Java::QtCore::QGenericArgumentType::classType(env, genericType);
    v.classType = JObjectWrapper(env, classType);
    if(metaType)
        v.metaType = *metaType;
    const bool byValue = pointerOrReference==0 && !isReference;
    v.isConstReference = pointerOrReference==-2 || (isReference && QByteArray(metaType->name()).startsWith("const "));
    NativeCall::Type metaNativeType;
    bool hasArithmeticMetaType = false;
    if(metaType){
        metaNativeType = NativeCall::Type::fromMetaType(*metaType);
        hasArithmeticMetaType = byValue && (metaNativeType.isIntegral() || metaNativeType.isFloatingPoint());
    }
    auto primitive = [&](CallbackValueKind kind, NativeCall::Kind nativeKind){
        v.kind = kind;
        v.nativeType = hasArithmeticMetaType ? metaNativeType : NativeCall::Type::scalar(nativeKind);
    };
    if(pointerOrReference==2 && classType){
        v.kind = CallbackValueKind::FunctionalInterface;
        v.nativeType = NativeCall::Type::pointer();
    }else if((!metaType && (!classType
                            || Java::Runtime::Void::isSameClass(env, classType)
                            || Java::Runtime::Void::isPrimitiveType(env, classType)))
             || (metaType && byValue && metaType->id()==QMetaType::Void)){
        if(!isReturn)
            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QStringLiteral("void is not a valid argument type.") QTJAMBI_STACKTRACEINFO );
        v.kind = CallbackValueKind::Void;
        v.nativeType = NativeCall::Type::scalar(NativeCall::Kind::Void);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Integer::isSameClass(env, classType) || Java::Runtime::Integer::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Int, NativeCall::Kind::SInt32);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Long::isSameClass(env, classType) || Java::Runtime::Long::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Long, NativeCall::Kind::SInt64);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Short::isSameClass(env, classType) || Java::Runtime::Short::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Short, NativeCall::Kind::SInt16);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Byte::isSameClass(env, classType) || Java::Runtime::Byte::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Byte, NativeCall::Kind::SInt8);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Double::isSameClass(env, classType) || Java::Runtime::Double::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Double, NativeCall::Kind::Double);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Float::isSameClass(env, classType) || Java::Runtime::Float::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Float, NativeCall::Kind::Float);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Boolean::isSameClass(env, classType) || Java::Runtime::Boolean::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Boolean, NativeCall::Kind::UInt8);
    }else if(byValue && (!metaType || hasArithmeticMetaType) && (Java::Runtime::Character::isSameClass(env, classType) || Java::Runtime::Character::isPrimitiveType(env, classType))){
        primitive(CallbackValueKind::Char, NativeCall::Kind::UInt16);
    }else if(byValue && !metaType && Java::QtJambi::QtEnumerator::isAssignableFrom(env, classType)){
        v.kind = CallbackValueKind::Enum;
        v.nativeType = NativeCall::Type::scalar(NativeCall::Kind::SInt32);
    }else if(byValue && !metaType && Java::QtJambi::QtByteEnumerator::isAssignableFrom(env, classType)){
        v.kind = CallbackValueKind::Enum;
        v.nativeType = NativeCall::Type::scalar(NativeCall::Kind::SInt8);
    }else if(byValue && !metaType && Java::QtJambi::QtShortEnumerator::isAssignableFrom(env, classType)){
        v.kind = CallbackValueKind::Enum;
        v.nativeType = NativeCall::Type::scalar(NativeCall::Kind::SInt16);
    }else if(byValue && !metaType && Java::QtJambi::QtLongEnumerator::isAssignableFrom(env, classType)){
        v.kind = CallbackValueKind::Enum;
        v.nativeType = NativeCall::Type::scalar(NativeCall::Kind::SInt64);
    }else{
        const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, classType);
        if(infos.isEmpty()){
            if(!v.metaType.isValid() && classType)
                v.metaType = registerMetaType(env, classType, false, false);
            if(v.metaType.isValid())
                v.typeId = getTypeByMetaType(v.metaType);
        }else if(metaTypeOverridesClass(v.metaType, infos.first().typeId())){
            v.typeId = getTypeByMetaType(v.metaType);
        }else{
            v.typeId = &infos.first().typeId();
        }
        if(!byValue){
            v.kind = CallbackValueKind::Pointer;
            v.nativeType = NativeCall::Type::pointer();
        }else if(v.typeId){
            switch(getEntryType(*v.typeId)){
            case EntryTypes::FunctionPointerTypeInfo:
                v.kind = CallbackValueKind::FunctionPointer;
                v.nativeType = NativeCall::Type::pointer();
                break;
            case EntryTypes::ObjectTypeInfo:
            case EntryTypes::InterfaceTypeInfo:
            case EntryTypes::QObjectTypeInfo:
                v.kind = CallbackValueKind::Pointer;
                v.nativeType = NativeCall::Type::pointer();
                break;
            default:
                if(!v.metaType.isValid())
                    v.metaType = ::registeredMetaType(*v.typeId);
                if(!v.metaType.isValid())
                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(env, classType)) QTJAMBI_STACKTRACEINFO );
                v.kind = (v.metaType.flags() & QMetaType::IsPointer) ? CallbackValueKind::Pointer : CallbackValueKind::Value;
                v.nativeType = NativeCall::Type::fromMetaType(v.metaType);
                break;
            }
        }else if(v.metaType.isValid()){
            v.kind = (v.metaType.flags() & QMetaType::IsPointer) ? CallbackValueKind::Pointer : CallbackValueKind::Value;
            v.nativeType = NativeCall::Type::fromMetaType(v.metaType);
        }else{
            JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getClassNamePrintable(env, classType)) QTJAMBI_STACKTRACEINFO );
        }
    }
    return v;
}

// native value -> Java object
jobject callbackValueToJava(JNIEnv* env, const CallbackValue& v, const void* data){
    switch(v.kind){
    case CallbackValueKind::Void: return nullptr;
    case CallbackValueKind::Boolean: return QtJambiAPI::toJavaBooleanObject(env, loadInteger(v.nativeType, data)!=0);
    case CallbackValueKind::Byte: return QtJambiAPI::toJavaByteObject(env, jbyte(loadInteger(v.nativeType, data)));
    case CallbackValueKind::Short: return QtJambiAPI::toJavaShortObject(env, jshort(loadInteger(v.nativeType, data)));
    case CallbackValueKind::Int: return QtJambiAPI::toJavaIntegerObject(env, jint(loadInteger(v.nativeType, data)));
    case CallbackValueKind::Long: return QtJambiAPI::toJavaLongObject(env, jlong(loadInteger(v.nativeType, data)));
    case CallbackValueKind::Float: return QtJambiAPI::toJavaFloatObject(env, jfloat(loadFloatingPoint(v.nativeType, data)));
    case CallbackValueKind::Double: return QtJambiAPI::toJavaDoubleObject(env, jdouble(loadFloatingPoint(v.nativeType, data)));
    case CallbackValueKind::Char: return QtJambiAPI::toJavaCharacterObject(env, jchar(loadInteger(v.nativeType, data)));
    case CallbackValueKind::Enum:{
        jclass enumClass = jclass(v.classType.object(env));
        qint64 value = loadInteger(v.nativeType, data);
        switch(v.nativeType.kind){
        case NativeCall::Kind::SInt8: return CoreAPI::convertEnumToJavaObject(env, qint8(value), enumClass);
        case NativeCall::Kind::SInt16: return CoreAPI::convertEnumToJavaObject(env, qint16(value), enumClass);
        case NativeCall::Kind::SInt64: return CoreAPI::convertEnumToJavaObject(env, qint64(value), enumClass);
        default: return CoreAPI::convertEnumToJavaObject(env, qint32(value), enumClass);
        }
    }
    case CallbackValueKind::FunctionalInterface:
        return javaObjectForFunctionPointer(env, reinterpret_cast<QFunctionPointer>(loadPointer(data)), jclass(v.classType.object(env)));
    case CallbackValueKind::FunctionPointer:
        return QtJambiAPI::convertNativeToJavaObjectAsCopy(env, data, *v.typeId);
    case CallbackValueKind::Pointer:{
        void* ptr = loadPointer(data);
        if(!ptr)
            return nullptr;
        if(v.isConstReference){
            // copy of the referenced value (see CallbackValue::isConstReference)
            if(v.typeId){
                switch(getEntryType(*v.typeId)){
                case EntryTypes::ObjectTypeInfo:
                case EntryTypes::InterfaceTypeInfo:
                case EntryTypes::QObjectTypeInfo:
                case EntryTypes::FunctionPointerTypeInfo:
                    break;
                default:
                    return QtJambiAPI::convertNativeToJavaObjectAsCopy(env, ptr, *v.typeId);
                }
            }else if(v.metaType.isValid()
                     && !(v.metaType.flags() & QMetaType::IsPointer)
                     && !QByteArray(v.metaType.name()).endsWith("&")){
                return QtJambiAPI::convertQVariantToJavaObject(env, QVariant(v.metaType, ptr));
            }
        }
        if(v.typeId)
            return QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, ptr, *v.typeId);
        if(v.metaType.isValid() && (v.metaType.flags() & QMetaType::IsPointer))
            return QtJambiAPI::convertQVariantToJavaObject(env, QVariant(v.metaType, data));
        return QtJambiAPI::convertNativeToJavaObjectAsWrapper(env, ptr, jclass(v.classType.object(env)));
    }
    case CallbackValueKind::Value:
        if(v.typeId)
            return QtJambiAPI::convertNativeToJavaObjectAsCopy(env, data, *v.typeId);
        return QtJambiAPI::convertQVariantToJavaObject(env, QVariant(v.metaType, data));
    }
    return nullptr;
}

QFunctionPointer functionPointerForJavaFunction(JNIEnv* env, jclass functionalInterface, jobject function);

// default return value if the Java function failed
void constructDefaultReturn(const CallbackValue& v, void* result){
    if(v.kind==CallbackValueKind::Value && v.metaType.isValid())
        v.metaType.construct(result, nullptr);
    // scalars and pointers: the result buffer is zero-initialized
}

// Java object -> native value constructed in result
void callbackValueFromJava(JNIEnv* env, const CallbackValue& v, jobject object, void* result){
    switch(v.kind){
    case CallbackValueKind::Void:
        break;
    case CallbackValueKind::Boolean:
        storeNumber(v.nativeType, result, object && Java::Runtime::Boolean::booleanValue(env, object) ? 1 : 0, 0, false);
        break;
    case CallbackValueKind::Char:
        storeNumber(v.nativeType, result, object ? Java::Runtime::Character::charValue(env, object) : 0, 0, false);
        break;
    case CallbackValueKind::Float:
    case CallbackValueKind::Double:
        storeNumber(v.nativeType, result, 0, object ? Java::Runtime::Number::doubleValue(env, object) : 0., true);
        break;
    case CallbackValueKind::Byte:
    case CallbackValueKind::Short:
    case CallbackValueKind::Int:
    case CallbackValueKind::Long:
        storeNumber(v.nativeType, result, object ? Java::Runtime::Number::longValue(env, object) : 0, 0, false);
        break;
    case CallbackValueKind::Enum:{
        qint64 value = 0;
        if(object){
            if(Java::QtJambi::QtEnumerator::isInstanceOf(env, object))
                value = Java::QtJambi::QtEnumerator::value(env, object);
            else if(Java::QtJambi::QtByteEnumerator::isInstanceOf(env, object))
                value = Java::QtJambi::QtByteEnumerator::value(env, object);
            else if(Java::QtJambi::QtShortEnumerator::isInstanceOf(env, object))
                value = Java::QtJambi::QtShortEnumerator::value(env, object);
            else if(Java::QtJambi::QtLongEnumerator::isInstanceOf(env, object))
                value = Java::QtJambi::QtLongEnumerator::value(env, object);
        }
        storeNumber(v.nativeType, result, value, 0, false);
        break;
    }
    case CallbackValueKind::FunctionalInterface:
        storePointer(result, object ? reinterpret_cast<const void*>(functionPointerForJavaFunction(env, jclass(v.classType.object(env)), object)) : nullptr);
        break;
    case CallbackValueKind::FunctionPointer:{
        void* ptr = nullptr;
        if(object){
            // the conversion stores the function address itself into ptr
            if(!QtJambiAPI::convertJavaToNative(env, object, &ptr, *v.typeId))
                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
        }
        storePointer(result, ptr);
        break;
    }
    case CallbackValueKind::Pointer:{
        void* ptr = nullptr;
        if(object){
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
                ptr = link->pointer();
            }else if(Java::QtJambi::QNativePointer::isInstanceOf(env, object)){
                ptr = QtJambiAPI::convertQNativePointerToNative(env, object);
            }else if(!v.typeId || !QtJambiAPI::convertJavaToNative(env, object, &ptr, *v.typeId)){
                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
            }
        }
        storePointer(result, ptr);
        break;
    }
    case CallbackValueKind::Value:{
        QSharedPointer<QtJambiLink> link;
        if(!object){
            v.metaType.construct(result, nullptr);
        }else if(v.typeId && (link = QtJambiLink::findLinkForJavaInterface(env, object))){
            // only with a C++ type: the native object of a container (QMap, QList...) can be any
            // instantiation, it is converted via QVariant below
            if(link->isQObject() || !link->pointer())
                JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
            v.metaType.construct(result, link->pointer());
        }else{
            v.metaType.construct(result, nullptr);
            if(!v.typeId || !QtJambiAPI::convertJavaToNative(env, object, result, *v.typeId)){
                QVariant variant = CoreAPI::convertCheckedObjectToQVariant(env, object, v.metaType);
                if(variant.metaType()==v.metaType || variant.convert(v.metaType)){
                    v.metaType.destruct(result);
                    v.metaType.construct(result, variant.data());
                }else{
                    JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QString("Type %1 not supported.").arg(QtJambiAPI::getObjectClassNamePrintable(env, object)) QTJAMBI_STACKTRACEINFO );
                }
            }
        }
        break;
    }
    }
}

void javaCallbackHandler(void* userData, void* result, void* const* arguments){
    JavaCallback* callback = reinterpret_cast<JavaCallback*>(userData);
    bool resultConstructed = false;
    callback->activeCalls.fetch_add(1);
    struct CallGuard{
        JavaCallback* callback;
        ~CallGuard(){
            if(callback->activeCalls.fetch_sub(1)==1 && callback->retired.load())
                releaseJavaCallbackReferences(callback);
        }
    } guard{callback};
    if(callback->retired.load()){
        // the owner has been garbage collected or disposed: warning + default value
        if(!callback->warned.exchange(true)){
            qCWarning(DebugAPI::internalCategory, "Call of disposed function pointer %s", callback->interfaceName.constData());
        }else{
            qCDebug(DebugAPI::internalCategory, "Call of disposed function pointer %s", callback->interfaceName.constData());
        }
    }else if(JniEnvironment env{300}){
        try{
            const jsize count = jsize(callback->arguments.size());
            jobjectArray javaArguments = env->NewObjectArray(count, Java::Runtime::Object::getClass(env), nullptr);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            for(jsize i=0; i<count; ++i){
                env->SetObjectArrayElement(javaArguments, i, callbackValueToJava(env, callback->arguments[i], arguments[i]));
            }
            jobject handler = callback->handler.object(env);
            jobject javaResult = Java::QtCore::QFunctionPointerUtil$CppToJavaInvocationHandler::call(env, handler, javaArguments);
            callbackValueFromJava(env, callback->returnValue, javaResult, result);
            resultConstructed = true;
        }catch(const JavaException& exn){
            exn.report(env);
        }catch(const std::exception& exn){
            qCWarning(DebugAPI::internalCategory, "Exception in native callback: %s", exn.what());
        }catch(...){
            qCWarning(DebugAPI::internalCategory, "Exception in native callback.");
        }
    }
    if(!resultConstructed)
        constructDefaultReturn(callback->returnValue, result);
}

// Creates a closure calling handler (a CppToJavaInvocationHandler), owned by owner.
// The owner's new link retires the closure when the owner is collected or disposed.
QFunctionPointer createOwnedClosure(JNIEnv* env, jclass functionalInterface, jobject handler, jobject owner){
    if(Java::QtCore::QFunctionPointerUtil$CppToJavaInvocationHandler::isVarArgs(env, handler)){
        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, QStringLiteral("Variadic functions are not supported as native callbacks: %1").arg(QtJambiAPI::getClassNamePrintable(env, functionalInterface)) QTJAMBI_STACKTRACEINFO );
    }
    // test switch, read once: closures use stubs of their own instead of the thunk pool
    static const bool withoutThunkPool = [env]() -> bool {
        bool value = Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.experimental.closures-without-thunk-pool"));
        if(value)
            NativeCall::setThunkPoolEnabled(false);
        return value;
    }();
    Q_UNUSED(withoutThunkPool)
    std::unique_ptr<JavaCallback> callback(new JavaCallback);
    callback->handler = JObjectWrapper(env, handler);
    callback->interfaceName = QtJambiAPI::getClassNamePrintable(env, functionalInterface).toUtf8();
    callback->returnValue = resolveCallbackValue(env, Java::QtCore::QFunctionPointerUtil$CppToJavaInvocationHandler::returnType(env, handler), true);
    jobjectArray argumentTypes = Java::QtCore::QFunctionPointerUtil$CppToJavaInvocationHandler::argumentTypes(env, handler);
    const jsize count = argumentTypes ? env->GetArrayLength(argumentTypes) : 0;
    QVector<NativeCall::Type> nativeTypes;
    for(jsize i=0; i<count; ++i){
        callback->arguments << resolveCallbackValue(env, env->GetObjectArrayElement(argumentTypes, i), false);
        nativeTypes << callback->arguments.last().nativeType;
    }
    QString errorMessage;
    QFunctionPointer fp = NativeCall::createClosure(callback->returnValue.nativeType,
                                                    nativeTypes.constData(), int(nativeTypes.size()),
                                                    &javaCallbackHandler, callback.get(), &errorMessage);
    if(!fp){
        JavaException::raise<Java::QtJambi::QUnsuccessfulInvocationException>(env, errorMessage QTJAMBI_STACKTRACEINFO );
        return nullptr;
    }
    callback->function = fp;
    OwnedClosureHolder* holder = addClosureOwner(env, callback.get(), owner);
    callback.release();
    Java::QtCore::QFunctionPointerUtil$CppToJavaInvocationHandler::set_peer(env, handler, jlong(quintptr(fp)));
    // Java ownership: garbage collection of the (last) owner retires the closure (C++ ownership
    // keeps it, dispose() of the last owner retires it immediately)
    (void)QtJambiLink::createLinkForNativeObject(
            env,
            owner,
            holder,
            LINK_NAME_ARG(nullptr)
            false/*created_in_java*/,
            false/*is_shell*/,
            &delete_owned_closure,
            QtJambiLink::Ownership::Java
        );
    return fp;
}

// Native callback for a Java function object passed as argument; reuses an existing one.
// The function object itself is the owner: it is kept during the invocation by the caller.
QFunctionPointer functionPointerForJavaFunction(JNIEnv* env, jclass functionalInterface, jobject function){
    if(!function)
        return nullptr;
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
        if(link->pointer() && (link->deleterFunction()==&delete_owned_closure || link->deleterFunction()==&delete_callback_pointer))
            return *reinterpret_cast<QFunctionPointer*>(link->pointer());
    }
    jobject handler = Java::QtCore::QFunctionPointerUtil::createCallbackHandler(env, functionalInterface, function);
    return createOwnedClosure(env, functionalInterface, handler, function);
}

// New QFunctionPointer object referring to fp; holds owner (if any) in __rcOwner.
jobject newFunctionPointerObject(JNIEnv* env, QFunctionPointer fp, jobject owner){
    jobject result = Java::QtCore::QFunctionPointer::newInstance(env, nullptr);
    (void)QtJambiLink::createLinkForNativeObject(
            env,
            result,
            new QFunctionPointer(fp),
            LINK_NAME_ARG(nullptr)
            false/*created_in_java*/,
            false/*is_shell*/,
            &delete_callback_pointer,
            QtJambiLink::Ownership::Java
        );
    if(owner)
        Java::QtCore::QFunctionPointer::set___rcOwner(env, result, owner);
    return result;
}

// Java object of a QtJambi closure for a requested type: the owner, its implementation or a proxy holding the owner.
jobject javaObjectForOwnedClosure(JNIEnv* env, QFunctionPointer fp, jobject owner, jclass requestedClass){
    if(env->IsInstanceOf(owner, requestedClass))
        return owner;
    if(Java::QtCore::QFunctionPointer::isInstanceOf(env, owner)){
        // shortcut: the interface the function pointer was created with
        jclass createdInterface = jclass(Java::QtCore::QFunctionPointer::__rcInterface(env, owner));
        if(createdInterface && env->IsSameObject(createdInterface, requestedClass))
            return Java::QtCore::QFunctionPointer::__rcFunction(env, owner);
    }
    if(Java::QtCore::QFunctionPointer::isSameClass(env, requestedClass)){
        // not via qtjambi_cast: the conversion of function pointers maps closure addresses to this function
        return newFunctionPointerObject(env, fp, owner);
    }
    // proxies hold the owner strongly; they are not cached because a global cache would keep the owner forever
    jobject result = Java::QtCore::QFunctionPointerUtil::createOwnedProxy(env, requestedClass, owner);
    (void)QtJambiLink::createLinkForNativeObject(
            env,
            result,
            new QFunctionPointer(fp),
            LINK_NAME_ARG(nullptr)
            false/*created_in_java*/,
            false/*is_shell*/,
            &delete_callback_pointer,
            QtJambiLink::Ownership::Java
        );
    return result;
}

} // anonymous namespace

// Closure address for the conversion of a Java object into a function pointer type (functionalClass):
// QFunctionPointer objects and cast() proxies (link deleter delete_callback_pointer) refer to a native
// address, objects of QFunctionPointer.of() and Java functions passed as callback own a closure.
// found is false if the object is none of them (generated functional shells etc.).
QFunctionPointer closureAddressForConversion(JNIEnv* env, jobject object, const QSharedPointer<QtJambiLink>& link, jclass functionalClass, bool& found){
    found = false;
    if(!link || !link->pointer())
        return nullptr;
    if(link->deleterFunction()==&delete_callback_pointer){
        found = true;
        return *reinterpret_cast<QFunctionPointer*>(link->pointer());
    }
    if(link->deleterFunction()==&delete_owned_closure){
        QFunctionPointer fp = *reinterpret_cast<QFunctionPointer*>(link->pointer());
        if(!Java::QtCore::QFunctionPointer::isInstanceOf(env, object)){
            // a Java function used as callback before: its closure has the signature of the interface it was created for
            JavaCallback* callback = reinterpret_cast<JavaCallback*>(NativeCall::closureUserData(fp));
            if(!callback || callback->interfaceName!=QtJambiAPI::getClassNamePrintable(env, functionalClass).toUtf8()){
                JavaException::raiseIllegalArgumentException(env, QStringLiteral("Java function of type %1 is used as native callback of another signature (%2).")
                                                                    .arg(QtJambiAPI::getObjectClassNamePrintable(env, object),
                                                                         callback ? QLatin1String(callback->interfaceName) : QLatin1String("?")) QTJAMBI_STACKTRACEINFO );
                return nullptr;
            }
        }
        found = true;
        return fp;
    }
    return nullptr;
}

// Java object for a function pointer value returned by native code (functionalClass): for closures of
// living Java functions the owner, its implementation or an object holding the owner; nullptr otherwise.
jobject javaObjectForClosureAddress(JNIEnv* env, QFunctionPointer fp, jclass functionalClass){
    if(!fp)
        return nullptr;
    if(jobject owner = closureOwner(env, fp))
        return javaObjectForOwnedClosure(env, fp, owner, functionalClass);
    return nullptr;
}

void CoreAPI::cloneFunctionPointer(JNIEnv *env, jobject function, jobject copy){
    QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function);
    if(!link || !link->pointer()){
        JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, function)) QTJAMBI_STACKTRACEINFO );
        return;
    }
    QFunctionPointer fp = *reinterpret_cast<QFunctionPointer*>(link->pointer());
    if(link->deleterFunction()==&delete_owned_closure){
        // QFunctionPointer.of() or a copy of it: the copy shares the closure, which is retired
        // when the last of them is garbage collected or disposed
        JavaCallback* callback = reinterpret_cast<JavaCallback*>(NativeCall::closureUserData(fp));
        if(OwnedClosureHolder* holder = callback ? addClosureOwner(env, callback, copy) : nullptr){
            (void)QtJambiLink::createLinkForNativeObject(
                    env,
                    copy,
                    holder,
                    LINK_NAME_ARG(nullptr)
                    false/*created_in_java*/,
                    false/*is_shell*/,
                    &delete_owned_closure,
                    QtJambiLink::Ownership::Java
                );
            return;
        }
    }
    // native function or object derived from a closure: a copy of the address
    (void)QtJambiLink::createLinkForNativeObject(
            env,
            copy,
            new QFunctionPointer(fp),
            LINK_NAME_ARG(nullptr)
            false/*created_in_java*/,
            false/*is_shell*/,
            &delete_callback_pointer,
            QtJambiLink::Ownership::Java
        );
}

void CoreAPI::initializeFunctionPointer(JNIEnv *env, jobject functionPointer, jclass functionalInterface, jobject handler){
    (void)createOwnedClosure(env, functionalInterface, handler, functionPointer);
}

namespace{
// shared global reference; released on the last copy, nothing after the end of the JVM
std::shared_ptr<_jobject> sharedGlobalReference(JNIEnv *env, jobject object){
    jobject globalRef = env->NewGlobalRef(object);
    return std::shared_ptr<_jobject>(globalRef, [](jobject ref){
        if(DefaultJniEnvironment env{0})
            env->DeleteGlobalRef(ref);
    });
}
}

QFunctionPointer QtJambiAPI::resolveJavaClosure(JNIEnv *env, jobject object, const QtJambiAPI::ClosureType& returnType, const QtJambiAPI::ClosureType* argumentTypes, size_t argumentCount, std::shared_ptr<_jobject>& owner){
    if(!object)
        return nullptr;
    // only QFunctionPointer objects and cast proxies; Java functions implementing a generated functional
    // interface keep using the generated conversion even if they have been passed as native callback before
    const bool isFunctionPointerObject = Java::QtCore::QFunctionPointer::isInstanceOf(env, object);
    QFunctionPointer fp = nullptr;
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        if(link->pointer()
                && (isFunctionPointerObject || link->deleterFunction()==&delete_callback_pointer)){
            fp = *reinterpret_cast<QFunctionPointer*>(link->pointer());
        }
    }
    if(!fp)
        return nullptr;
    JavaCallback* callback = reinterpret_cast<JavaCallback*>(NativeCall::closureUserData(fp));
    if(!callback){
        // native function pointer without known signature: only the address
        if(!isFunctionPointerObject)
            return nullptr;
        owner = sharedGlobalReference(env, object);
        return fp;
    }
    // compare the native signature of the closure with the requested one
    auto matches = [](const QtJambiAPI::ClosureType& requested, const NativeCall::Type& actual) -> bool {
        switch(requested.kind){
        case QtJambiAPI::ClosureType::Void: return actual.isVoid();
        case QtJambiAPI::ClosureType::Integer: return actual.isIntegral() && actual.size==requested.size;
        case QtJambiAPI::ClosureType::FloatingPoint: return actual.isFloatingPoint() && actual.size==requested.size;
        case QtJambiAPI::ClosureType::Pointer: return actual.kind==NativeCall::Kind::Pointer;
        case QtJambiAPI::ClosureType::Class: return actual.kind==NativeCall::Kind::Aggregate && actual.size==requested.size;
        }
        return false;
    };
    bool ok = matches(returnType, callback->returnValue.nativeType) && size_t(callback->arguments.size())==argumentCount;
    for(size_t i=0; ok && i<argumentCount; ++i)
        ok = matches(argumentTypes[i], callback->arguments[qsizetype(i)].nativeType);
    if(!ok){
        JavaException::raiseIllegalArgumentException(env, QStringLiteral("Function pointer of type %1 does not match the requested signature.").arg(QLatin1String(callback->interfaceName)) QTJAMBI_STACKTRACEINFO );
        return nullptr;
    }
    jobject ownerObject = closureOwner(env, fp);
    owner = sharedGlobalReference(env, ownerObject ? ownerObject : object);
    return fp;
}

jobject QtJambiAPI::findJavaClosureOwner(JNIEnv *env, QFunctionPointer fp){
    return closureOwner(env, fp);
}


jobject CoreAPI::castFunctionPointer(JNIEnv * env, jobject function, jclass functionalInterface){
    if(env->IsInstanceOf(function, functionalInterface))
        return function;
    // closure of a Java function (QFunctionPointer.of, Java function passed as argument or objects derived
    // from them): the result holds the owner
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
        if(link->pointer()){
            QFunctionPointer fp = nullptr;
            if(link->deleterFunction()==&delete_owned_closure
                    || link->deleterFunction()==&delete_callback_pointer
                    || Java::QtCore::QFunctionPointer::isInstanceOf(env, function)){
                fp = *reinterpret_cast<QFunctionPointer*>(link->pointer());
            }
            if(jobject owner = closureOwner(env, fp))
                return javaObjectForOwnedClosure(env, fp, owner, functionalInterface);
        }
    }
    QtJambiStorage* storage = getQtJambiStorage();
    {
        jclass sourceClass = env->GetObjectClass(function);
        const std::type_info* sourceTypeId = nullptr;
        const std::type_info* targetTypeId = nullptr;
        {
            const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, functionalInterface);
            if(infos.isEmpty()){
                targetTypeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, functionalInterface));
            }else{
                targetTypeId = &infos.first().typeId();
            }
        }
        {
            const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, sourceClass);
            if(infos.isEmpty()){
                sourceTypeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, sourceClass));
            }else{
                sourceTypeId = &infos.first().typeId();
            }
        }
        if(targetTypeId && isFunctionPointer(*targetTypeId)){
            if(sourceTypeId && isFunctionPointer(*sourceTypeId)){
                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
                    QFunctionPointer ptr = nullptr;
                    if(QtJambiAPI::convertJavaToNative(env, function, &ptr, *sourceTypeId)){
                        QList<JObjectWrapper> objects;
                        {
                            QReadLocker locker(storage->lock());
                            if(storage->objectsByFunctionPointers().contains(quintptr(ptr))){
                                objects = storage->objectsByFunctionPointers()[quintptr(ptr)];
                            }
                        }
                        for(const JObjectWrapper& o : std::as_const(objects)){
                            if(o.isInstanceOf(env, functionalInterface))
                                return o.object(env);
                        }
                        jobject result = QtJambiAPI::convertNativeToJavaObjectAsCopy(env, &ptr, *targetTypeId);
                        JObjectWrapper wrapper(env, result);
                        QWriteLocker locker(storage->lock());
                        storage->objectsByFunctionPointers()[quintptr(ptr)] << std::move(wrapper);
                        return result;
                    }else{
                        JavaException::raise<Java::Runtime::ClassCastException>(env, QStringLiteral("Unable to convert java object of type '%1' to function pointer '%2'.").arg(QtJambiAPI::getObjectClassNamePrintable(env, function), QtJambiAPI::typeName(*sourceTypeId)) QTJAMBI_STACKTRACEINFO );
                        return nullptr;
                    }
                }else{
                    JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, sourceClass)) QTJAMBI_STACKTRACEINFO );
                }
            }
        }

        if(sourceTypeId){
            if(isFunctionPointer(*sourceTypeId)){
                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
                    if(env->IsInstanceOf(link->getJavaObjectLocalRef(env), functionalInterface)){
                        return function;
                    }else{
                        QFunctionPointer ptr = nullptr;
                        if(QtJambiAPI::convertJavaToNative(env, function, &ptr, *sourceTypeId) && ptr){
                            if(Java::QtCore::QFunctionPointer::isSameClass(env, functionalInterface)){
                                return qtjambi_cast<jobject>(env, ptr, "QFunctionPointer");
                            }else{
                                QList<JObjectWrapper> objects;
                                {
                                    QReadLocker locker(storage->lock());
                                    if(storage->objectsByFunctionPointers().contains(quintptr(ptr))){
                                        objects = storage->objectsByFunctionPointers()[quintptr(ptr)];
                                    }
                                }
                                for(JObjectWrapper o : std::as_const(objects)){
                                    if(o.isInstanceOf(env, functionalInterface)){
                                        return o.object(env);
                                    }
                                }
                                jobject result = Java::QtCore::QFunctionPointerUtil::createProxy(env, functionalInterface);
                                (void)QtJambiLink::createLinkForNativeObject(
                                        env,
                                        result,
                                        new QFunctionPointer(ptr),
                                        LINK_NAME_ARG(nullptr)
                                        false/*created_in_java*/,
                                        false/*is_shell*/,
                                        &delete_callback_pointer,
                                        QtJambiLink::Ownership::Java
                                    );
                                JObjectWrapper wrapper(env, result);
                                QWriteLocker locker(storage->lock());
                                storage->objectsByFunctionPointers()[quintptr(ptr)] << std::move(wrapper);
                                return result;
                            }
                        }else{
                            JavaException::raise<Java::Runtime::ClassCastException>(env, QStringLiteral("Unable to convert java object of type '%1' to function pointer '%2'.").arg(QtJambiAPI::getObjectClassNamePrintable(env, function), QtJambiAPI::typeName(*sourceTypeId)) QTJAMBI_STACKTRACEINFO );
                            return nullptr;
                        }
                    }
                }else{
                    JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, sourceClass)) QTJAMBI_STACKTRACEINFO );
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
            if(link->deleterFunction()==&delete_callback_pointer){
                QFunctionPointer* ptr = nullptr;
                if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, function)){
                    ptr = reinterpret_cast<QFunctionPointer*>(link->pointer());
                    if(ptr && *ptr){
                        if(Java::QtCore::QFunctionPointer::isSameClass(env, functionalInterface)){
                            return qtjambi_cast<jobject>(env, *ptr, "QFunctionPointer");
                        }else{
                            QList<JObjectWrapper> objects;
                            {
                                QReadLocker locker(storage->lock());
                                if(storage->objectsByFunctionPointers().contains(quintptr(*ptr))){
                                    objects = storage->objectsByFunctionPointers()[quintptr(*ptr)];
                                }
                            }
                            for(JObjectWrapper o : std::as_const(objects)){
                                if(o.isInstanceOf(env, functionalInterface)){
                                    return o.object(env);
                                }
                            }
                            jobject result = Java::QtCore::QFunctionPointerUtil::createProxy(env, functionalInterface);
                            (void)QtJambiLink::createLinkForNativeObject(
                                    env,
                                    result,
                                    new QFunctionPointer(*ptr),
                                    LINK_NAME_ARG(nullptr)
                                    false/*created_in_java*/,
                                    false/*is_shell*/,
                                    &delete_callback_pointer,
                                    QtJambiLink::Ownership::Java
                                );
                            QWriteLocker locker(storage->lock());
                            storage->objectsByFunctionPointers()[quintptr(*ptr)] << JObjectWrapper(env, result);
                            return result;
                        }
                    }
                }else{
                    JavaException::raise<Java::Runtime::ClassCastException>(env, QStringLiteral("Unable to convert java object of type '%1' to function pointer.").arg(QtJambiAPI::getObjectClassNamePrintable(env, function)) QTJAMBI_STACKTRACEINFO );
                    return nullptr;
                }
            }
            JavaException::raiseIllegalArgumentException(env, QStringLiteral("Object of type %1 is not a function pointer type.").arg(QtJambiAPI::getClassNamePrintable(env, sourceClass)) QTJAMBI_STACKTRACEINFO );
        }else{
            JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, sourceClass)) QTJAMBI_STACKTRACEINFO );
        }
    }
    return nullptr;
}
