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

#include "pch_p.h"
#include "qtjambi_cast_object.h"
#include "qtjambi_cast_template1.h"
#include "qtjambi_cast_container.h"
#include "qtjambi_cast_template2.h"
#include "qtjambi_cast_model.h"
#include "containeraccess_export_list.h"
#include "containeraccess_export_stringlist.h"
#include "containeraccess_export_bytearraylist.h"
#include "containeraccess_export_map.h"
#include "containeraccess_export_hash.h"

const char* getQtNameByFunctional(QByteArrayView java_name);

jobject CoreAPI::convertQFlagsToJavaObject(JNIEnv *env, jint qt_flags, jclass cl)
{
    jobject obj = nullptr;
    Q_ASSERT(cl);
    if(Java::QtJambi::QtFlagEnumerator::isAssignableFrom(env, cl)){
        cl = Java::QtCore::QMetaEnum::flagsType(env, cl);
    }
    if(Java::QtJambi::QFlags::isAssignableFrom(env, cl)){
        if(Java::QtJambi::QFlags::isSameClass(env, cl)){
            cl = Java::QtJambi::QFlags$ConcreteWrapper::getClass(env);
        }
        jobject declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, Java::Runtime::Integer::primitiveType(env));
        if(declaredConstructor){
            obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), qt_flags);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }else{
            declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, Java::Runtime::Long::primitiveType(env));
            if(declaredConstructor){
                obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), jlong(qt_flags));
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
            }else{
                declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor0(env, cl);
                if(declaredConstructor){
                    obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor));
                    JavaException::check(env QTJAMBI_STACKTRACEINFO );
                }else{
                    jclass enumClass = Java::QtJambi::MetaObjectUtility::getEnumForQFlags(env, cl);
                    declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, enumClass);
                    if(declaredConstructor){
                        obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), env->NewObjectArray(0, enumClass, nullptr));
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }else{
                        obj = env->AllocObject(cl);
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }
                }
                Java::QtJambi::QFlags::setValue(env, obj, qt_flags);
            }
        }
    }
    return obj;
}

jobject CoreAPI::convertQFlagsToJavaObject(JNIEnv *env, jlong qt_flags, jclass cl)
{
    jobject obj = nullptr;
    Q_ASSERT(cl);
    if(Java::QtJambi::QtFlagEnumerator::isAssignableFrom(env, cl)){
        cl = Java::QtCore::QMetaEnum::flagsType(env, cl);
    }
    if(Java::QtJambi::QFlags::isAssignableFrom(env, cl)){
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
        if(Java::QtJambi::QLongFlags::isSameClass(env, cl)){
            cl = Java::QtJambi::QLongFlags$ConcreteWrapper::getClass(env);
        }else
#endif
        if(Java::QtJambi::QFlags::isSameClass(env, cl)){
            cl = Java::QtJambi::QFlags$ConcreteWrapper::getClass(env);
        }
        jobject declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, Java::Runtime::Integer::primitiveType(env));
        if(declaredConstructor){
            obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), qt_flags);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }else{
            declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, Java::Runtime::Long::primitiveType(env));
            if(declaredConstructor){
                obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), jlong(qt_flags));
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
            }else{
                declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor0(env, cl);
                if(declaredConstructor){
                    obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor));
                    JavaException::check(env QTJAMBI_STACKTRACEINFO );
                }else{
                    jclass enumClass = Java::QtJambi::MetaObjectUtility::getEnumForQFlags(env, cl);
                    declaredConstructor = Java::QtJambi::ClassAnalyzerUtility::findDeclaredConstructor1(env, cl, enumClass);
                    if(declaredConstructor){
                        obj = env->NewObject(cl, env->FromReflectedMethod(declaredConstructor), env->NewObjectArray(0, enumClass, nullptr));
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }else{
                        obj = env->AllocObject(cl);
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }
                }
#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
                if(Java::QtJambi::QLongFlags::isAssignableFrom(env, cl))
                    Java::QtJambi::QLongFlags::setValue(env, obj, qt_flags);
                else
#endif
                    Java::QtJambi::QFlags::setValue(env, obj, qt_flags);
            }
        }
    }
    return obj;
}

void *QtJambiAPI::convertQNativePointerToNative(JNIEnv *env, jobject java_object, int* size, int* indirections)
{
    if (!java_object)
        return nullptr;
    Q_ASSERT(Java::QtJambi::QNativePointer::isInstanceOf(env, java_object));  // check the java object is right type
    if(size)
        *size = Java::QtJambi::QNativePointer::knownSize(env, java_object);
    if(indirections)
        *indirections = Java::QtJambi::QNativePointer::indirections(env, java_object);
    return reinterpret_cast<void *>(Java::QtJambi::QNativePointer::pointer(env,java_object));
}

jobject QtJambiAPI::convertNativeToQNativePointer(JNIEnv *env, const void *qt_object, QNativePointer::Type type, quint64 size, uint indirections)
{
    return Java::QtJambi::QNativePointer::fromNative(env, reinterpret_cast<jlong>(qt_object), int(type), jlong(size), jint(indirections), false);
}

namespace QtAnyStringView{
jstring convert(JNIEnv *env, QUtf8StringView s){
    jstring str = env->NewStringUTF(s.data());
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    return str;
}

jstring convert(JNIEnv *env, QStringView s){
    Q_ASSERT(s.length()>=0);
    jstring str = env->NewString(reinterpret_cast<const jchar *>(s.data()), jsize(s.length()));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    return str;
}

jstring convert(JNIEnv *env, QLatin1String s){
    jstring str = env->NewStringUTF(s.data());
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    return str;
}
}

void QtJambiAPI::setFlagsValue(JNIEnv *env, jobject flagsObject, jint value){
    Java::QtJambi::QFlags::setValue(env, flagsObject, value);
}

#if QT_VERSION >= QT_VERSION_CHECK(6,9,0)
void QtJambiAPI::setFlagsValue(JNIEnv *env, jobject flagsObject, jlong value){
    Java::QtJambi::QLongFlags::setValue(env, flagsObject, value);
}
#endif

jstring QtJambiAPI::convertNativeToJavaObject(JNIEnv *env, QAnyStringView s)
{
    return s.visit([env](auto text){return QtAnyStringView::convert(env, text);});
}
jstring QtJambiPrivate::convertString(JNIEnv *env, QAnyStringView s)
{
    return QtJambiAPI::convertNativeToJavaObject(env, s);
}

jobject QtJambiAPI::convertQCharToJavaObject(JNIEnv *env, const QChar &strg)
{
    jobject returned = Java::QtCore::QChar::newInstance(env, nullptr);
    QChar* sptr = new QChar(strg);
    if (!QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            sptr,
            LINK_NAME_ARG("QChar")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QChar*>(ptr);}, QtJambiLink::Ownership::Java)) {
        delete sptr;
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQCharToJavaObject(JNIEnv *env, QChar *strg)
{
    jobject returned = Java::QtCore::QChar::newInstance(env, nullptr);
    if (!QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            strg,
            LINK_NAME_ARG("QChar")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QChar*>(ptr);}, QtJambiLink::Ownership::Cpp)) {
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQVariantToJavaVariant(JNIEnv *env, QVariant &&variant)
{
    jobject returned = Java::QtCore::QVariant::newInstance(env, nullptr);
    QVariant* vptr = new QVariant(std::move(variant));
    if (!QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            vptr,
            LINK_NAME_ARG("QVariant")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QVariant*>(ptr);}, QtJambiLink::Ownership::Java)) {
        delete vptr;
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQVariantToJavaVariant(JNIEnv *env, const QVariant &variant)
{
    jobject returned = Java::QtCore::QVariant::newInstance(env, nullptr);
    QVariant* vptr = new QVariant(variant);
    if (!QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            vptr,
            LINK_NAME_ARG("QVariant")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QVariant*>(ptr);}, QtJambiLink::Ownership::Java)) {
        delete vptr;
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQVariantToJavaVariant(JNIEnv *env, QVariant *variant)
{
    jobject returned = Java::QtCore::QVariant::newInstance(env, nullptr);
    if (!QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            variant,
            LINK_NAME_ARG("QVariant")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QVariant*>(ptr);}, QtJambiLink::Ownership::Cpp)) {
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQVariantToJavaVariantAndInvalidateAfterUse(JNIEnv *env, QtJambiScope& scope, QVariant *variant)
{
    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(variant)){
        if(link){
            jobject o = link->getJavaObjectLocalRef(env);
            if(o && Java::QtCore::QVariant::isInstanceOf(env, o)){
                scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.data())));
                return o;
            }
        }
    }
    jobject returned = Java::QtCore::QVariant::newInstance(env, nullptr);
    if (QSharedPointer<QtJambiLink> link = QtJambiLink::createLinkForNativeObject(
            env,
            returned,
            variant,
            LINK_NAME_ARG("QVariant")
            false/*created_in_java*/,
            false/*is_shell*/,
            [](void * ptr,bool){delete reinterpret_cast<QVariant*>(ptr);}, QtJambiLink::Ownership::Cpp)) {
        scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.get())));
    }else{
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQStringToJavaObject(JNIEnv *env, const QString &strg)
{
    jobject returned = Java::QtCore::QString::newInstance(env, nullptr);
    QString* sptr = new QString(strg);
    if (!QtJambiLink::createLinkForNativeObject(
                env,
                returned,
                sptr,
                LINK_NAME_ARG("QString")
                false,
                false, [](void * ptr,bool){delete reinterpret_cast<QString*>(ptr);}, QtJambiLink::Ownership::Java)) {
        delete sptr;
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQStringToJavaObject(JNIEnv *env, QString &&strg)
{
    jobject returned = Java::QtCore::QString::newInstance(env, nullptr);
    QString* sptr = new QString(std::move(strg));
    if (!QtJambiLink::createLinkForNativeObject(
                env,
                returned,
                sptr,
                LINK_NAME_ARG("QString")
                false,
                false, [](void * ptr,bool){delete reinterpret_cast<QString*>(ptr);}, QtJambiLink::Ownership::Java)) {
        delete sptr;
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQStringToJavaObject(JNIEnv *env, QString *strg)
{
    jobject returned = Java::QtCore::QString::newInstance(env, nullptr);
    if (!QtJambiLink::createLinkForNativeObject(
                env,
                returned,
                strg,
                LINK_NAME_ARG("QString")
                false,
                false, [](void * ptr,bool){delete reinterpret_cast<QString*>(ptr);}, QtJambiLink::Ownership::Cpp)) {
        returned = nullptr;
    }
    return returned;
}

jobject QtJambiAPI::convertQStringToJavaObjectAndInvalidateAfterUse(JNIEnv *env, QtJambiScope& scope, QString *strg)
{
    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(strg)){
        if(link){
            jobject o = link->getJavaObjectLocalRef(env);
            if(o && Java::QtCore::QString::isInstanceOf(env, o)){
                scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.data())));
                return o;
            }
        }
    }
    jobject returned = Java::QtCore::QString::newInstance(env, nullptr);
    if (QSharedPointer<QtJambiLink> link = QtJambiLink::createLinkForNativeObject(
                env,
                returned,
                strg,
                LINK_NAME_ARG("QString")
                false,
                false, [](void * ptr,bool){delete reinterpret_cast<QString*>(ptr);}, QtJambiLink::Ownership::Cpp)) {
        scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.get())));
    }else{
        returned = nullptr;
    }
    return returned;
}

// converters...

jobject QtJambiAPI::convertQVariantToJavaObject(JNIEnv *env, const QVariant &qt_variant)
{
    QMetaType metaType = qt_variant.metaType();
    switch (metaType.id()) {
    case QMetaType::UnknownType:
        return nullptr;
    case QMetaType::Nullptr:
    case QMetaType::Void:
        return QtJambiAPI::convertQVariantToJavaVariant(env, qt_variant);
    case QMetaType::SChar:
    case QMetaType::Char:
    case QMetaType::UChar:
        return Java::Runtime::Byte::valueOf(env, qt_variant.value<qint8>());
    case QMetaType::UShort:
    case QMetaType::Short:
        return Java::Runtime::Short::valueOf(env, qt_variant.value<qint16>());
    case QMetaType::Int:
    case QMetaType::UInt:
        return Java::Runtime::Integer::valueOf(env, qt_variant.toInt());
    case QMetaType::Char16:
        return Java::Runtime::Character::valueOf(env, jchar(qt_variant.value<char16_t>()));
    case QMetaType::Char32:
        return Java::Runtime::Integer::valueOf(env, jchar(qt_variant.value<char32_t>()));
    case QMetaType::QChar:
        return Java::Runtime::Character::valueOf(env, jchar(qt_variant.toChar().unicode()));
    case QMetaType::Float:
        return Java::Runtime::Float::valueOf(env, qt_variant.toFloat());
    case QMetaType::Double:
        return Java::Runtime::Double::valueOf(env, qt_variant.toDouble());
    case QMetaType::QString:
        return qtjambi_cast<jstring>(env, qt_variant.toString());
    case QMetaType::Long:
    case QMetaType::ULong:
        if(metaType.sizeOf()==4)
            return Java::Runtime::Integer::valueOf(env, qt_variant.toInt());
        else
            return Java::Runtime::Long::valueOf(env, qt_variant.toLongLong());
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return Java::Runtime::Long::valueOf(env, qt_variant.toLongLong());
    case QMetaType::Bool:
        return Java::Runtime::Boolean::valueOf(env, qt_variant.toBool());
    case QMetaType::QStringList:
        return qtjambi_cast<jobject>(env, qt_variant.value<QStringList>());
    case QMetaType::QByteArrayList:
        return qtjambi_cast<jobject>(env, qt_variant.value<QByteArrayList>());
    case QMetaType::QVariantMap:
        return qtjambi_cast<jobject>(env, qt_variant.value<QVariantMap>());
    case QMetaType::QVariantHash:
        return qtjambi_cast<jobject>(env, qt_variant.value<QVariantHash>());
    case QMetaType::QVariantList:
        return qtjambi_cast<jobject>(env, qt_variant.value<QVariantList>());
    case QMetaType::QVariantPair:
        return qtjambi_cast<jobject>(env, qt_variant.value<QVariantPair>());
    case QMetaType::QObjectStar:
        return qtjambi_cast<jobject>(env, qt_variant.value<QObject*>());
    default:
        // generic java object
        if (metaType == QMetaType::fromType<qint8>()
            || metaType == QMetaType::fromType<quint8>()) {
            return Java::Runtime::Byte::valueOf(env, jbyte(qt_variant.value<qint8>()));
        }else if (metaType == QMetaType::fromType<qint16>()
                   || metaType == QMetaType::fromType<quint16>()) {
            return Java::Runtime::Short::valueOf(env, jshort(qt_variant.value<qint16>()));
        }else if (metaType == QMetaType::fromType<float>()) {
            return Java::Runtime::Float::valueOf(env, qt_variant.value<float>());
        }else if (metaType == QMetaType::fromType<jobject>()) {
            return qt_variant.value<jobject>();
        } else if (isNativeWrapperMetaType(metaType)) {
            if(metaType.flags() & QMetaType::PointerToQObject){
                const JQObjectWrapper& wrapper = *reinterpret_cast<const JQObjectWrapper*>(qt_variant.constData());
                return wrapper.javaObject(env);
            }else{
                const JObjectWrapper& wrapper = *reinterpret_cast<const JObjectWrapper*>(qt_variant.constData());
                return wrapper.object(env);
            }
        } else if (isJObjectWrappedMetaType(metaType)
                   || metaType == QMetaType::fromType<JObjectWrapper>()
                   || metaType == QMetaType::fromType<JIntArrayWrapper>()
                   || metaType == QMetaType::fromType<JByteArrayWrapper>()
                   || metaType == QMetaType::fromType<JShortArrayWrapper>()
                   || metaType == QMetaType::fromType<JLongArrayWrapper>()
                   || metaType == QMetaType::fromType<JBooleanArrayWrapper>()
                   || metaType == QMetaType::fromType<JCharArrayWrapper>()
                   || metaType == QMetaType::fromType<JDoubleArrayWrapper>()
                   || metaType == QMetaType::fromType<JFloatArrayWrapper>()
                   || metaType == QMetaType::fromType<JObjectArrayWrapper>()
                   || metaType == QMetaType::fromType<JCollectionWrapper>()
                   || metaType == QMetaType::fromType<JMapWrapper>()) {
            const JObjectWrapper& wrapper = *reinterpret_cast<const JObjectWrapper*>(qt_variant.constData());
            return wrapper.object(env);
        } else if(JObjectValueWrapper::isValueType(metaType)){
            const JObjectValueWrapper& wrapper = *reinterpret_cast<const JObjectValueWrapper*>(qt_variant.constData());
            return wrapper.value(env);
        }else if((metaType.flags() & (QMetaType::IsPointer | QMetaType::PointerToQObject)) == (QMetaType::IsPointer | QMetaType::PointerToQObject)){
            return qtjambi_cast<jobject>(env, *reinterpret_cast<QObject*const*>(qt_variant.constData()));
        } else {
            QByteArrayView qtType = metaType.name();
            QByteArray javaType = QtJambiTypeManager::getExternalTypeName(env, qtType, metaType);
            // Find usage pattern
            QtJambiUtils::InternalToExternalConverter converter = QtJambiTypeManager::getInternalToExternalConverter(
                env,
                qtType,
                metaType,
                resolveClass(env, javaType),
                true);
            jvalue val;
            val.l = nullptr;
            if(!converter || !converter(env, nullptr, qt_variant.constData(), val, true)){
                qCWarning(DebugAPI::internalCategory, "Unable to convert qVariant to jobject");
            }
            return val.l;
        }
    }
}

jobject CoreAPI::convertToJavaObject(JNIEnv *env, const QMetaType &metaType, const void* data){
    switch (metaType.id()) {
    case QMetaType::UnknownType:
        return nullptr;
    case QMetaType::Nullptr:
    case QMetaType::Void:
        return nullptr;
    case QMetaType::SChar:
    case QMetaType::Char:
    case QMetaType::UChar:
        return Java::Runtime::Byte::valueOf(env, *reinterpret_cast<const qint8*>(data));
    case QMetaType::UShort:
    case QMetaType::Short:
        return Java::Runtime::Short::valueOf(env, *reinterpret_cast<const qint16*>(data));
    case QMetaType::Int:
    case QMetaType::UInt:
        return Java::Runtime::Integer::valueOf(env, *reinterpret_cast<const qint32*>(data));
    case QMetaType::Char16:
        return Java::Runtime::Character::valueOf(env, jchar(*reinterpret_cast<const char16_t*>(data)));
    case QMetaType::Char32:
        return Java::Runtime::Integer::valueOf(env, jchar(*reinterpret_cast<const char32_t*>(data)));
    case QMetaType::QChar:
        return Java::Runtime::Character::valueOf(env, jchar(reinterpret_cast<const QChar*>(data)->unicode()));
    case QMetaType::Float:
        return Java::Runtime::Float::valueOf(env, *reinterpret_cast<const float*>(data));
    case QMetaType::Double:
        return Java::Runtime::Double::valueOf(env, *reinterpret_cast<const double*>(data));
    case QMetaType::QString:
        return qtjambi_cast<jstring>(env, *reinterpret_cast<const QString*>(data));
    case QMetaType::Long:
    case QMetaType::ULong:
        if(metaType.sizeOf()==4)
            return Java::Runtime::Integer::valueOf(env, *reinterpret_cast<const qint32*>(data));
        else
            return Java::Runtime::Long::valueOf(env, *reinterpret_cast<const qint64*>(data));
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return Java::Runtime::Long::valueOf(env, *reinterpret_cast<const qint64*>(data));
    case QMetaType::Bool:
        return Java::Runtime::Boolean::valueOf(env, *reinterpret_cast<const bool*>(data));
    case QMetaType::QStringList:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QStringList*>(data));
    case QMetaType::QByteArrayList:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QByteArrayList*>(data));
    case QMetaType::QVariantMap:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QVariantMap*>(data));
    case QMetaType::QVariantHash:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QVariantHash*>(data));
    case QMetaType::QVariantList:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QVariantList*>(data));
    case QMetaType::QVariantPair:
        return qtjambi_cast<jobject>(env, *reinterpret_cast<const QVariantPair*>(data));
    case QMetaType::QObjectStar:
        return qtjambi_cast<jobject>(env, reinterpret_cast<const QObject*>(data));
    default:
        // generic java object
        if (metaType == QMetaType::fromType<qint8>()
            || metaType == QMetaType::fromType<quint8>()) {
            return Java::Runtime::Byte::valueOf(env, jbyte(*reinterpret_cast<const qint8*>(data)));
        }else if (metaType == QMetaType::fromType<qint16>()
                   || metaType == QMetaType::fromType<quint16>()) {
            return Java::Runtime::Short::valueOf(env, jshort(*reinterpret_cast<const qint16*>(data)));
        }else if (metaType == QMetaType::fromType<float>()) {
            return Java::Runtime::Float::valueOf(env, *reinterpret_cast<const float*>(data));
        }else if (metaType == QMetaType::fromType<jobject>()) {
            return reinterpret_cast<jobject>(const_cast<void*>(data));
        } else if (::isNativeWrapperMetaType(metaType)) {
            if(metaType.flags() & QMetaType::PointerToQObject){
                const JQObjectWrapper& wrapper = *reinterpret_cast<const JQObjectWrapper*>(data);
                return wrapper.javaObject(env);
            }else{
                const JObjectWrapper& wrapper = *reinterpret_cast<const JObjectWrapper*>(data);
                return wrapper.object(env);
            }
        } else if (::isJObjectWrappedMetaType(metaType)
                   || metaType == QMetaType::fromType<JIntArrayWrapper>()
                   || metaType == QMetaType::fromType<JByteArrayWrapper>()
                   || metaType == QMetaType::fromType<JShortArrayWrapper>()
                   || metaType == QMetaType::fromType<JLongArrayWrapper>()
                   || metaType == QMetaType::fromType<JBooleanArrayWrapper>()
                   || metaType == QMetaType::fromType<JCharArrayWrapper>()
                   || metaType == QMetaType::fromType<JDoubleArrayWrapper>()
                   || metaType == QMetaType::fromType<JFloatArrayWrapper>()
                   || metaType == QMetaType::fromType<JObjectArrayWrapper>()
                   || metaType == QMetaType::fromType<JCollectionWrapper>()
                   || metaType == QMetaType::fromType<JMapWrapper>()
                   || JObjectValueWrapper::isValueType(metaType)) {
            const JObjectWrapper& wrapper = *reinterpret_cast<const JObjectWrapper*>(data);
            return wrapper.object(env);
        }else if((metaType.flags() & (QMetaType::IsPointer | QMetaType::PointerToQObject)) == (QMetaType::IsPointer | QMetaType::PointerToQObject)){
            return qtjambi_cast<jobject>(env, reinterpret_cast<const QObject*>(data));
        } else {
            QByteArrayView qtType = metaType.name();
            QByteArray javaType = QtJambiTypeManager::getExternalTypeName(env, qtType, metaType);
            // Find usage pattern
            QtJambiUtils::InternalToExternalConverter converter = QtJambiTypeManager::getInternalToExternalConverter(
                env,
                qtType,
                metaType,
                resolveClass(env, javaType),
                true);
            jvalue val;
            val.l = nullptr;
            if(metaType.flags() & QMetaType::IsPointer){
                if(!converter || !converter(env, nullptr, &data, val, true)){
                    qCWarning(DebugAPI::internalCategory, "Unable to convert qVariant to jobject");
                }
            }else{
                if(!converter || !converter(env, nullptr, data, val, true)){
                    qCWarning(DebugAPI::internalCategory, "Unable to convert qVariant to jobject");
                }
            }
            return val.l;
        }
    }
}

void QtJambiAPI::convertJavaObjectToQModelRoleData(JNIEnv *env, QtJambiScope& scope, jobject java_object, QModelRoleData * &data, qsizetype &length){
    struct ModelRoleData
    {
        int m_role = 0;
        QVariant m_data;
    };
    QMap<int,QVariant> * map{nullptr};
    QHash<int,QVariant> * hash{nullptr};
    if(ContainerAPI::getAsQMap(env, java_object, map)){
        length = map->size();
        if(length>0){
            ModelRoleData* _data = new ModelRoleData[size_t(length)];
            scope.addArrayDeletion(_data);
            data = reinterpret_cast<QModelRoleData*>(_data);
            size_t i=0;
            for(auto iter = map->keyValueBegin(), end = map->keyValueEnd(); iter != end; ++iter){
                _data[i].m_role = iter->first;
                _data[i].m_data = iter->second;
                ++i;
            }
        }
    }else if(ContainerAPI::getAsQHash(env, java_object, hash)){
        length = hash->size();
        if(length>0){
            ModelRoleData* _data = new ModelRoleData[size_t(length)];
            scope.addArrayDeletion(_data);
            data = reinterpret_cast<QModelRoleData*>(_data);
            size_t i=0;
            for(auto iter = hash->keyValueBegin(), end = hash->keyValueEnd(); iter != end; ++iter){
                _data[i].m_role = iter->first;
                _data[i].m_data = iter->second;
                ++i;
            }
        }
    }else{
        length = Java::Runtime::Map::size(env, java_object);
        if(length>0){
            ModelRoleData* _data = new ModelRoleData[size_t(length)];
            scope.addArrayDeletion(_data);
            data = reinterpret_cast<QModelRoleData*>(_data);
            jobject iter = QtJambiAPI::entrySetIteratorOfJavaMap(env, java_object);
            size_t i=0;
            while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                jobject entry = QtJambiAPI::nextOfJavaIterator(env, iter);
                _data[i].m_role = QtJambiAPI::fromJavaIntegerObject(env, QtJambiAPI::keyOfJavaMapEntry(env, entry));
                _data[i].m_data = QtJambiAPI::convertJavaObjectToQVariant(env, QtJambiAPI::valueOfJavaMapEntry(env, entry));
                ++i;
            }
        }
    }
}

QMetaType getMetaTypeIdForObject(JNIEnv *env, jobject java_object){
    if (!java_object)
        return QMetaType(QMetaType::Nullptr);
    jclass object_class = env->GetObjectClass(java_object);
    if (Java::QtCore::QMetaType$GenericTypeInterface::isSameClass(env, object_class)) {
        return qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object));
    } else if (Java::Runtime::String::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::QString);
    } else if (Java::Runtime::Integer::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::Int);
    } else if (Java::Runtime::Character::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::QChar);
    } else if (Java::Runtime::Double::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::Double);
    } else if (Java::Runtime::Float::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::Float);
    } else if (Java::Runtime::Short::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::Short);
    } else if (Java::Runtime::Byte::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::SChar);
    } else if (Java::Runtime::Long::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::LongLong);
    } else if (Java::Runtime::Boolean::isSameClass(env, object_class)) {
        return QMetaType(QMetaType::Bool);
    }else if (Java::QtCore::QList::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QList::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isList()){
                AbstractListAccess* containerAccess = static_cast<AbstractListAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->elementMetaType().name()).contains("*"))
                    return QMetaType::fromType<JCollectionWrapper>();
                QByteArray qtName;
                if(Java::QtCore::QQueue::isInstanceOf(env, java_object)){
                    qtName = "QQueue<";
                }else if(Java::QtCore::QStack::isInstanceOf(env, java_object)){
                    qtName = "QStack<";
                }else{
                    qtName = "QList<";
                }
                qtName += containerAccess->elementMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else if (Java::QtCore::QSet::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QSet::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isSet()){
                AbstractSetAccess* containerAccess = static_cast<AbstractSetAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->elementMetaType().name()).contains("*"))
                    return QMetaType::fromType<JCollectionWrapper>();
                QByteArray qtName = "QSet<";
                qtName += containerAccess->elementMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else if (Java::QtCore::QMap::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QMap::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isMap()){
                AbstractMapAccess* containerAccess = static_cast<AbstractMapAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->valueMetaType().name()).contains("*") || QByteArray(containerAccess->keyMetaType().name()).contains("*"))
                    return QMetaType::fromType<JMapWrapper>();
                QByteArray qtName = "QMap<";
                qtName += containerAccess->keyMetaType().name();
                qtName += ",";
                qtName += containerAccess->valueMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else if (Java::QtCore::QHash::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QHash::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isHash()){
                AbstractHashAccess* containerAccess = static_cast<AbstractHashAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->valueMetaType().name()).contains("*") || QByteArray(containerAccess->keyMetaType().name()).contains("*"))
                    return QMetaType::fromType<JMapWrapper>();
                QByteArray qtName = "QHash<";
                qtName += containerAccess->keyMetaType().name();
                qtName += ",";
                qtName += containerAccess->valueMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else if (Java::QtCore::QMultiMap::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QMultiMap::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isMultiMap()){
                AbstractMultiMapAccess* containerAccess = static_cast<AbstractMultiMapAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->valueMetaType().name()).contains("*") || QByteArray(containerAccess->keyMetaType().name()).contains("*"))
                    return QMetaType::fromType<JMapWrapper>();
                QByteArray qtName = "QMultiMap<";
                qtName += containerAccess->keyMetaType().name();
                qtName += ",";
                qtName += containerAccess->valueMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else if (Java::QtCore::QMultiHash::isInstanceOf(env, java_object)) {
        if (!Java::QtCore::QMultiHash::isSameClass(env, object_class)) {
            if(const std::type_info* typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, object_class))){
                QMetaType metaType = registeredMetaType(*typeId);
                if(metaType.isValid()){
                    return metaType;
                }
            }
        }
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isMultiHash()){
                AbstractMultiHashAccess* containerAccess = static_cast<AbstractMultiHashAccess*>(link->containerAccess());
                if(QByteArray(containerAccess->valueMetaType().name()).contains("*") || QByteArray(containerAccess->keyMetaType().name()).contains("*"))
                    return QMetaType::fromType<JMapWrapper>();
                QByteArray qtName = "QMultiHash<";
                qtName += containerAccess->keyMetaType().name();
                qtName += ",";
                qtName += containerAccess->valueMetaType().name();
                qtName += ">";
                return containerAccess->registerContainer(qtName);
            }
        }
        return QMetaType::fromType<JCollectionWrapper>();
    }else{
        return CoreAPI::registeredMetaType(env, object_class);
    }
}

QMetaType qtjambiRegisterPointerMetaType(JNIEnv *env, jclass clazz, const QByteArray& _type, const QMetaObject *metaObject){
    bool isQObject = Java::QtCore::QObject::isAssignableFrom(env, clazz);
    QMetaType metaType(isQObject ? QMetaType::QObjectStar : QMetaType::VoidStar);
    const QtPrivate::QMetaTypeInterface* iface = metaType.iface();
    QMetaType::TypeFlags flags(int(iface->flags));
    if(!isQObject && metaObject)
        flags |= QMetaType::PointerToGadget;
    QMetaType _metaType = createMetaType(QMetaObject::normalizedType(_type),
                                         true,
                                         iface->defaultCtr,
                                         iface->copyCtr,
                                         iface->moveCtr,
                                         iface->dtor,
                                         iface->equals,
                                         iface->lessThan,
                                         iface->debugStream,
                                         iface->dataStreamOut,
                                         iface->dataStreamIn,
                                         iface->legacyRegisterOp,
                                         uint(iface->size),
                                         ushort(iface->alignment),
                                         QMetaType::UnknownType,
                                         flags,
                                         metaObject, nullptr);
    registerJavaClassForCustomMetaType(env, _metaType, clazz);
    _metaType.id();
    return _metaType;
}

bool trivialConverter(const void *src, void *target) {
    *reinterpret_cast<void**>(target) = *reinterpret_cast<void* const*>(src);
    return true;
};

void registerConverterVariant(JNIEnv *env, const QMetaType& metaType, QByteArrayView qtName, QByteArrayView fullJavaName, jclass clazz, const QMetaType& nativeWrapperType){
    QMetaType jObjectWrapperType = QMetaType::fromType<JObjectWrapper>();
    if(metaType.isValid() && metaType!=jObjectWrapperType){
        if(metaType.flags() & QMetaType::IsPointer || isJObjectWrappedMetaType(metaType)){
            if(!QMetaType::hasRegisteredConverterFunction(QMetaType(QMetaType::Nullptr), metaType)){
                QMetaType::registerConverterFunction([metaType](const void *, void *target) -> bool {
                    metaType.construct(target);
                    return true;
                }, QMetaType(QMetaType::Nullptr), metaType);
            }
        }
        if(Java::QtCore::QObject::isAssignableFrom(env, clazz)){
            if(!QMetaType::hasRegisteredConverterFunction(jObjectWrapperType, metaType))
                QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                                                        if(JniEnvironment env{200}){
                                                            if(src){
                                                                const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                                                                if(Java::QtCore::QObject::isInstanceOf(env, wrapper->object(env))){
                                                                    QObject* object = QtJambiAPI::convertJavaObjectToQObject(env, wrapper->object(env));
                                                                    if(target)
                                                                        *reinterpret_cast<void**>(target) = object;
                                                                    return target && object;
                                                                }else if(env->IsSameObject(nullptr, wrapper->object(env))){
                                                                    if(target)
                                                                        *reinterpret_cast<void**>(target) = nullptr;
                                                                    return target;
                                                                }else{
                                                                    return false;
                                                                }
                                                            }else{
                                                                if(target)
                                                                    *reinterpret_cast<void**>(target) = nullptr;
                                                                return target;
                                                            }
                                                        }
                                                        return false;
                                                    }, jObjectWrapperType, metaType);
            if(!QMetaType::hasRegisteredConverterFunction(metaType, jObjectWrapperType))
                QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                                                         if(JniEnvironment env{200}){
                                                             jobject object = QtJambiAPI::convertQObjectToJavaObject(env, *reinterpret_cast<QObject* const*>(src));
                                                             *reinterpret_cast<JObjectWrapper*>(target) = JObjectWrapper(env, object);
                                                             return true;
                                                         }
                                                         return false;
                                                     }, metaType, jObjectWrapperType);
        }else{
            if(isJObjectWrappedMetaType(metaType)){
                if(!QMetaType::hasRegisteredConverterFunction(jObjectWrapperType, metaType)){
                    JObjectWrapper classWrapper(env, clazz);
                    QMetaType::registerConverterFunction([classWrapper](const void *src, void *target) -> bool {
                        if(src){
                            if(JniEnvironment env{200}){
                                jobject value = reinterpret_cast<const JObjectWrapper*>(src)->object(env);
                                if(value!=nullptr){
                                    if(!env->IsInstanceOf(value, jclass(classWrapper.object(env))))
                                        return false;
                                }
                            }
                            new (target)JObjectWrapper(*reinterpret_cast<const JObjectWrapper*>(src));
                        }else{
                            new (target)JObjectWrapper();
                        }
                        return true;
                    }, jObjectWrapperType, metaType);
                }
                if(!QMetaType::hasRegisteredConverterFunction(metaType, jObjectWrapperType)){
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        if(src){
                            new (target)JObjectWrapper(*reinterpret_cast<const JObjectWrapper*>(src));
                        }else{
                            new (target)JObjectWrapper();
                        }
                        return true;
                    }, metaType, jObjectWrapperType);
                }
                if(!QMetaType::hasRegisteredConverterFunction(metaType, QMetaType::fromType<QString>()))
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        bool ok{false};
                        const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                        *reinterpret_cast<QString*>(target) = wrapper->toString(&ok);
                        return ok;
                    }, metaType, QMetaType::fromType<QString>());
            }else{
                if(!QMetaType::hasRegisteredConverterFunction(jObjectWrapperType, metaType)){
                    QtJambiUtils::ExternalToInternalConverter converter = QtJambiTypeManager::tryGetExternalToInternalConverter(env, clazz, qtName, metaType);
                    clazz = getGlobalClassRef(env, clazz);
                    if(converter){
                        QMetaType::registerConverterFunction([clazz, metaType, converter](const void *src, void *target) -> bool {
                            if(src){
                                if(JniEnvironment env{500}){
                                    const JObjectWrapper * wrapper = reinterpret_cast<const JObjectWrapper *>(src);
                                    if(!wrapper->object(env) || env->IsInstanceOf(wrapper->object(env), clazz)){
                                        if(!target)
                                            metaType.construct(target, nullptr);
                                        if(!wrapper->object(env)){
                                            return true;
                                        }else{
                                            jvalue val;
                                            val.l = wrapper->object(env);
                                            return converter(env, nullptr, val, target, jValueType::l);
                                        }
                                    }
                                }
                            }
                            return false;
                        }, jObjectWrapperType, metaType);
                    }else{
                        QMetaType::registerConverterFunction([clazz, metaType, qtName = qtName.toByteArray(), converter](const void *src, void *target) mutable -> bool {
                            if(src){
                                if(JniEnvironment env{500}){
                                    if(!converter){
                                        converter = QtJambiTypeManager::getExternalToInternalConverter(env, clazz, qtName, metaType);
                                        Q_ASSERT(converter);
                                    }
                                    const JObjectWrapper * wrapper = reinterpret_cast<const JObjectWrapper *>(src);
                                    if(!wrapper->object(env) || env->IsInstanceOf(wrapper->object(env), clazz)){
                                        if(!target)
                                            metaType.construct(target, nullptr);
                                        if(!wrapper->object(env)){
                                            return true;
                                        }else{
                                            jvalue val;
                                            val.l = wrapper->object(env);
                                            return converter(env, nullptr, val, target, jValueType::l);
                                        }
                                    }
                                }
                            }
                            return false;
                        }, jObjectWrapperType, metaType);
                    }
                }
                if(!QMetaType::hasRegisteredConverterFunction(metaType, jObjectWrapperType)){
                    QtJambiUtils::InternalToExternalConverter converter = QtJambiTypeManager::tryGetInternalToExternalConverter(env, qtName, metaType, clazz);
                    if(converter){
                        QMetaType::registerConverterFunction([converter](const void *src, void *target) -> bool {
                            if(!src){
                                *reinterpret_cast<JObjectWrapper*>(target) = JObjectWrapper();
                                return true;
                            }else if(JniEnvironment env{500}){
                                jvalue val;
                                val.l = nullptr;
                                if(converter(env, nullptr, src, val, true)){
                                    *reinterpret_cast<JObjectWrapper*>(target) = JObjectWrapper(env, val.l);
                                    return true;
                                }
                            }
                            return false;
                        }, metaType, jObjectWrapperType);
                    }else{
                        clazz = getGlobalClassRef(env, clazz);
                        QMetaType::registerConverterFunction([converter, qtName = qtName.toByteArray(), metaType, clazz](const void *src, void *target) mutable -> bool {
                            if(!src){
                                *reinterpret_cast<JObjectWrapper*>(target) = JObjectWrapper();
                                return true;
                            }else if(JniEnvironment env{500}){
                                if(!converter){
                                    converter = QtJambiTypeManager::getInternalToExternalConverter(env, qtName, metaType, clazz);
                                    Q_ASSERT(converter);
                                }
                                jvalue val;
                                val.l = nullptr;
                                if(converter(env, nullptr, src, val, true)){
                                    *reinterpret_cast<JObjectWrapper*>(target) = JObjectWrapper(env, val.l);
                                    return true;
                                }
                            }
                            return false;
                        }, metaType, jObjectWrapperType);
                    }
                }
            }
        }
        if(nativeWrapperType.isValid()){
            if(nativeWrapperType.flags().testFlag(QMetaType::PointerToQObject)){
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, jObjectWrapperType))
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        const JQObjectWrapper* wrapper = reinterpret_cast<const JQObjectWrapper*>(src);
                        if(JniEnvironment env{200}){
                            *reinterpret_cast<JObjectWrapper*>(target) = wrapper->javaObject(env);
                            return true;
                        }
                        return false;
                    }, nativeWrapperType, jObjectWrapperType);
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, QMetaType::fromType<QString>()))
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        const JQObjectWrapper* wrapper = reinterpret_cast<const JQObjectWrapper*>(src);
                        *reinterpret_cast<QString*>(target) = QVariant::fromValue(wrapper->qobject()).toString();
                        return true;
                    }, nativeWrapperType, QMetaType::fromType<QString>());
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, metaType)){
                    if(Java::Runtime::Class::isInterface(env, clazz)){
                        if(const std::type_info* interfaceTypeId = getTypeByJavaName(fullJavaName)){
                            QMetaType::registerConverterFunction([interfaceTypeId](const void *src, void *target) -> bool {
                                const JQObjectWrapper* wrapper = reinterpret_cast<const JQObjectWrapper*>(src);
                                if(QSharedPointer<QtJambiLink> link = wrapper->link()){
                                    *reinterpret_cast<void**>(target) = link->typedPointer(*interfaceTypeId);
                                    return true;
                                }
                                return false;
                            }, nativeWrapperType, metaType);
                        }
                    }else{
                        QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                            const JQObjectWrapper* wrapper = reinterpret_cast<const JQObjectWrapper*>(src);
                            *reinterpret_cast<void**>(target) = wrapper->qobject();
                            return true;
                        }, nativeWrapperType, metaType);
                    }
                }
            }else{
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, jObjectWrapperType))
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                        *reinterpret_cast<JObjectWrapper*>(target) = *wrapper;
                        return true;
                    }, nativeWrapperType, jObjectWrapperType);
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, QMetaType::fromType<QString>()))
                    QMetaType::registerConverterFunction([](const void *src, void *target) -> bool {
                        const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                        bool ok = false;
                        *reinterpret_cast<QString*>(target) = wrapper->toString(&ok);
                        return ok;
                    }, nativeWrapperType, QMetaType::fromType<QString>());
                if(!QMetaType::hasRegisteredConverterFunction(nativeWrapperType, metaType) && metaType.flags().testFlag(QMetaType::IsPointer)){
                    if(Java::Runtime::Class::isInterface(env, clazz)){
                        if(const std::type_info* interfaceTypeId = getTypeByJavaName(fullJavaName)){
                            QMetaType::registerConverterFunction([interfaceTypeId](const void *src, void *target) -> bool {
                                const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                                if(JniEnvironment env{200}){
                                    if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, wrapper->object(env))){
                                        *reinterpret_cast<void**>(target) = link->typedPointer(*interfaceTypeId);
                                        return true;
                                    }
                                }
                                return false;
                            }, nativeWrapperType, metaType);
                        }
                    }else{
                        QSharedPointer<QtJambiLink> (*findLinkForJavaObject)(JNIEnv*,jobject)
                            = Java::QtJambi::NativeUtility$Object::isAssignableFrom(env, clazz) ? &QtJambiLink::findLinkForJavaObject : +[](JNIEnv* env, jobject java){ return QtJambiLink::findLinkForJavaInterface(env, java); };
                        QMetaType::registerConverterFunction([findLinkForJavaObject](const void *src, void *target) -> bool {
                            const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                            if(JniEnvironment env{200}){
                                if (QSharedPointer<QtJambiLink> link = findLinkForJavaObject(env, wrapper->object(env))){
                                    *reinterpret_cast<void**>(target) = link->pointer();
                                    return true;
                                }
                            }
                            return false;
                        }, nativeWrapperType, metaType);
                    }
                }
            }
        }
    }
    const std::type_info* typeId = getTypeByJavaName(fullJavaName);
    jclass closestQtSuperclass{nullptr};
    if(!typeId){
        closestQtSuperclass = JavaAPI::resolveClosestQtSuperclass(env, clazz);
        if(!env->IsSameObject(closestQtSuperclass, nullptr) && !env->IsSameObject(clazz, closestQtSuperclass)){
            typeId = getTypeByJavaName(QtJambiAPI::getClassNameJNI(env, closestQtSuperclass));
        }else{
            closestQtSuperclass = nullptr;
        }
    }
    const QList<jclass> hirarchy = getFlatClassHirarchy(env, clazz);
    for(jclass superClass : hirarchy){
        if(!env->IsSameObject(clazz, superClass)
            && !Java::QtJambi::QtObjectInterface::isSameClass(env, superClass)
            && !Java::QtJambi::QtObject::isSameClass(env, superClass)
            && !Java::Runtime::Object::isSameClass(env, superClass)
            && env->GetArrayLength(Java::Runtime::Class::getTypeParameters(env, superClass))==0){
            QByteArray _fullJavaName = QtJambiAPI::getClassNameJNI(env, superClass);
            QByteArray _qtName = QtJambiTypeManager::getInternalTypeName(env, superClass, false);
            QMetaType _metaType = QMetaType::fromName(_qtName);
            const std::type_info* superTypeId = getTypeByJavaName(_fullJavaName);
            if(!_metaType.isValid() && _qtName.endsWith("*") && superTypeId){
                _metaType = qtjambiRegisterPointerMetaType(env, superClass, _qtName, registeredOriginalMetaObject(*superTypeId));
            }
            if(_metaType.isValid()){
                if(!QMetaType::hasRegisteredConverterFunction(metaType, _metaType)){
                    if(metaType==jObjectWrapperType
                        || JObjectValueWrapper::isValueType(metaType)
                        || isJObjectWrappedMetaType(metaType)){
                        superClass = getGlobalClassRef(env, superClass);
                        QSharedPointer<QtJambiLink> (*findLinkForJavaObject)(JNIEnv*,jobject)
                            = Java::QtJambi::NativeUtility$Object::isAssignableFrom(env, superClass) ? &QtJambiLink::findLinkForJavaObject : +[](JNIEnv* env, jobject java){ return QtJambiLink::findLinkForJavaInterface(env, java); };
                        if(_qtName.endsWith("*")){
                            QMetaType::registerConverterFunction([superClass, superTypeId, findLinkForJavaObject](const void *src, void *target) -> bool {
                                if(JniEnvironment env{200}){
                                    if(src){
                                        const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                                        if(!wrapper->object(env) || env->IsInstanceOf(wrapper->object(env), superClass)){
                                            void* object = nullptr;
                                            if(QSharedPointer<QtJambiLink> link = findLinkForJavaObject(env, wrapper->object(env)))
                                                object = superTypeId ? link->typedPointer(*superTypeId) : link->pointer();
                                            *reinterpret_cast<void**>(target) = object;
                                            return true;
                                        }else{
                                            return false;
                                        }
                                    }
                                }
                                return false;
                            }, metaType, _metaType);
                        }else{
                            QMetaType::registerConverterFunction([superClass, superTypeId, findLinkForJavaObject, _metaType](const void *src, void *target) -> bool {
                                if(JniEnvironment env{200}){
                                    if(src){
                                        const JObjectWrapper* wrapper = reinterpret_cast<const JObjectWrapper*>(src);
                                        if(env->IsInstanceOf(wrapper->object(env), superClass)){
                                            void* object = nullptr;
                                            if(QSharedPointer<QtJambiLink> link = findLinkForJavaObject(env, wrapper->object(env)))
                                                object = superTypeId ? link->typedPointer(*superTypeId) : link->pointer();
                                            _metaType.destruct(target);
                                            _metaType.construct(target, object);
                                            return true;
                                        }else{
                                            return false;
                                        }
                                    }
                                }
                                return false;
                            }, metaType, _metaType);
                        }
                    }else if(typeId && superTypeId){
                        int offset = registeredInterfaceOffset(*typeId, *superTypeId);
                        if(offset==0){
                            QMetaType::registerConverterFunction(&trivialConverter, metaType, _metaType);
                        }else if(offset>0){
                            QMetaType::registerConverterFunction([offset](const void *src, void *target) ->bool {
                                char* ptr = *reinterpret_cast<char*const*>(src);
                                ptr += offset;
                                *reinterpret_cast<const void**>(target) = ptr;
                                return true;
                            }, metaType, _metaType);
                        }
                    }
                }
                registerConverterVariant(env, _metaType, _qtName, _fullJavaName, superClass, nativeWrapperType);
            }
        }
    }
}

bool hasReferenceCounts(JNIEnv * env, jobject container);
QList<const QtPrivate::QMetaTypeInterface *> registeredCustomMetaTypesForJavaClass(QByteArrayView javaClass);

QVariant convertJavaObjectToQVariant(JNIEnv *env, jobject java_object, bool allowWrappers){
    static ResettableBoolFlag nullAsNull(env, "io.qt.experimental.javanull-as-nullvariant");
    if (!java_object)
        return nullAsNull ? QVariant(QMetaType(QMetaType::Type::Nullptr), nullptr) : QVariant();

    jclass object_class = env->GetObjectClass(java_object);
    if (!object_class)
        return QVariant();

    // Test some quick ones first...
    if (Java::QtCore::QVariant::isInstanceOf(env, java_object)) {
        QVariant* variant = QtJambiAPI::convertJavaObjectToNative<QVariant>(env, java_object);
        if(variant)
            return *variant;
        else return QVariant();
    } else if (Java::QtCore::QVariant$Null::isInstanceOf(env, java_object)) {
        jint metaTypeID = Java::QtCore::QVariant$Null::metaTypeID(env, java_object);
        return QVariant(QMetaType(metaTypeID), nullptr);
    } else if (Java::Runtime::Object::isSameClass(env, object_class)) {
        return QVariant::fromValue(JObjectWrapper(env, java_object));
    } else if (Java::QtCore::QMetaType$GenericEnumerator::isSameClass(env, object_class)) {
        int value = Java::QtJambi::QtEnumerator::value(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
    } else if (Java::QtCore::QMetaType$GenericByteEnumerator::isSameClass(env, object_class)) {
        qint8 value = Java::QtJambi::QtByteEnumerator::value(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
    } else if (Java::QtCore::QMetaType$GenericShortEnumerator::isSameClass(env, object_class)) {
        qint16 value = Java::QtJambi::QtShortEnumerator::value(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
    } else if (Java::QtCore::QMetaType$GenericLongEnumerator::isSameClass(env, object_class)) {
        qint64 value = Java::QtJambi::QtLongEnumerator::value(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
    } else if (Java::QtCore::QMetaType$GenericFlags::isSameClass(env, object_class)) {
        int value = Java::QtJambi::QFlags::toInt(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    } else if (Java::QtCore::QMetaType$GenericLongFlags::isSameClass(env, object_class)) {
        jlong value = Java::QtJambi::QLongFlags::value(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &value);
#endif
    } else if (Java::QtCore::QMetaType$GenericValue::isSameClass(env, object_class)) {
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), QtJambiAPI::convertJavaObjectToNative(env, java_object));
    } else if (Java::QtCore::QMetaType$GenericObject::isSameClass(env, object_class)) {        
        void* ptr = QtJambiAPI::convertJavaObjectToNative(env, java_object);
        return QVariant(qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object)), &ptr);
    } else if (Java::QtCore::QMetaType$GenericGadget::isSameClass(env, object_class)) {
        QMetaType internalMetaType = qtjambi_cast<QMetaType>(env, Java::QtCore::QMetaType$GenericTypeInterface::metaType(env, java_object));
        void* ptr = QtJambiAPI::convertJavaObjectToNative(env, java_object);
        if(internalMetaType.flags() & QMetaType::PointerToGadget)
            return QVariant(std::move(internalMetaType), &ptr);
        else
            return QVariant(std::move(internalMetaType), ptr);
    } else if (Java::Runtime::String::isSameClass(env, object_class)) {
        return qtjambi_cast<QString>(env, static_cast<jstring>(java_object));
    } else if (Java::QtCore::QString::isSameClass(env, object_class)) {
        QString* strg = QtJambiAPI::convertJavaObjectToNative<QString>(env, java_object);
        return QVariant(QMetaType(QMetaType::QString), strg);
    } else if (Java::Runtime::Integer::isSameClass(env, object_class)) {
        qint32 i = Java::Runtime::Number::intValue(env,java_object);
        return QVariant::fromValue<qint32>(i);
    } else if (Java::Runtime::Character::isSameClass(env, object_class)) {
        ushort s = ushort(Java::Runtime::Character::charValue(env, java_object));
        return QVariant::fromValue<QChar>(QChar(s));
    } else if (Java::Runtime::Double::isSameClass(env, object_class)) {
        double d = Java::Runtime::Number::doubleValue(env, java_object);
        return QVariant::fromValue<double>(d);
    } else if (Java::Runtime::Float::isSameClass(env, object_class)) {
        float f = Java::Runtime::Number::floatValue(env, java_object);
        return QVariant::fromValue<float>(f);
    } else if (Java::Runtime::Short::isSameClass(env, object_class)) {
        qint16 i = Java::Runtime::Number::shortValue(env, java_object);
        return QVariant::fromValue<qint16>(i);
    } else if (Java::Runtime::Byte::isSameClass(env, object_class)) {
        qint8 i = Java::Runtime::Number::byteValue(env, java_object);
        return QVariant::fromValue<qint8>(i);
    } else if (Java::Runtime::Long::isSameClass(env, object_class)) {
        qint64 i = Java::Runtime::Number::longValue(env, java_object);
        return QVariant::fromValue<qint64>(i);
    } else if (Java::Runtime::Boolean::isSameClass(env, object_class)) {
        bool b = Java::Runtime::Boolean::booleanValue(env, java_object);
        return QVariant::fromValue<bool>(b);
    } else if (Java::QtCore::QFuture::isInstanceOf(env, java_object)) {
        if(QFuture<QVariant>* ft = QtJambiAPI::convertJavaObjectToNative<QFuture<QVariant>>(env, java_object)){
            QFutureInterfaceBase* base = CoreAPI::futureInterface(ft);
            if(dynamic_cast<QFutureInterface<QVariant>*>(base)){
                return QVariant::fromValue(*ft);
            }else{
                QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
                if(baseType==QLatin1String("QFutureInterface_shell")
                    || baseType==QLatin1String("QFutureInterface<QVariant>")){
                    return QVariant::fromValue(*ft);
                }else{
                    return QVariant::fromValue(QFuture<void>(base));
                }
            }
        }else{
            return QVariant::fromValue(QFuture<QVariant>());
        }
    } else if (Java::QtCore::QFutureInterface::isInstanceOf(env, java_object)) {
        if(QFutureInterfaceBase* base = QtJambiAPI::convertJavaObjectToNative<QFutureInterfaceBase>(env, java_object)){
            if(QFutureInterface<QVariant>* fiv = dynamic_cast<QFutureInterface<QVariant>*>(base)){
                return QVariant::fromValue(*fiv);
            }else if(QFutureInterface<void>* fiv = dynamic_cast<QFutureInterface<void>*>(base)){
                return QVariant::fromValue(*fiv);
            }else{
                QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)));
                if(baseType==QLatin1String("QFutureInterface_shell")
                    || baseType==QLatin1String("QFutureInterface<QVariant>")){
                    return QVariant::fromValue(*static_cast<QFutureInterface<QVariant>*>(base));
                }else if(baseType==QLatin1String("QFutureInterface_vshell")
                           || baseType==QLatin1String("QFutureInterface<void>")){
                    return QVariant::fromValue(*static_cast<QFutureInterface<void>*>(base));
                }
                return QVariant::fromValue(*base);
            }
        }else{
            return QVariant::fromValue(QFutureInterface<QVariant>());
        }
#if QT_VERSION >= QT_VERSION_CHECK(6,7,0)
    } else if (Java::QtCore::AbstractSpan::isInstanceOf(env, java_object)) {
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            if(link->containerAccess() && link->containerAccess()->isSpan()){
                AbstractSpanAccess* access = static_cast<AbstractSpanAccess*>(link->containerAccess());
                QByteArray containerName = "QSpan<";
                if(access->isConst())
                    containerName += "const ";
                containerName += access->elementMetaType().name();
                containerName += ">";
                QMetaType containerMetaType(access->registerContainer(containerName));
                registerContainerConverter(QSharedPointer<AbstractSequentialAccess>(access->clone(), &containerDisposer), containerMetaType);
                return QVariant::fromValue(JObjectWrapper(env, java_object));
            }else{
                return QVariant();
            }
        }else{
            JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
        }
#endif
    } else if (Java::QtCore::QPair::isInstanceOf(env, java_object)) {
        jobject first = Java::QtCore::QPair::first(env, java_object);
        jobject second = Java::QtCore::QPair::second(env, java_object);
        jclass firstClass = first ? env->GetObjectClass(first) : nullptr;
        jclass secondClass = first ? env->GetObjectClass(second) : nullptr;
        QMetaType firstMetaType(first ? getMetaTypeIdForObject(env, first) : QMetaType(QMetaType::Nullptr));
        QMetaType secondMetaType(second ? getMetaTypeIdForObject(env, second) : QMetaType(QMetaType::Nullptr));
        if(firstMetaType.isValid() && secondMetaType.isValid()){
            AbstractContainerAccess* containerAccess = createContainerAccess(AssociativeContainerType::QPair, firstMetaType, secondMetaType);
            if(!containerAccess){
                QByteArrayView firstType = firstMetaType.name();
                QByteArrayView secondType = secondMetaType.name();
                size_t size1 = 0;
                size_t align1 = 0;
                size_t size2 = 0;
                size_t align2 = 0;
                bool isPointer1 = firstMetaType.flags() & QMetaType::IsPointer;
                if(!isPointer1){
                    size1 = size_t(firstMetaType.sizeOf());
                    align1 = size_t(firstMetaType.alignOf());
                }
                bool isPointer2 = secondMetaType.flags() & QMetaType::IsPointer;
                if(!isPointer2){
                    size2 = size_t(secondMetaType.sizeOf());
                    align2 = size_t(secondMetaType.alignOf());
                }
                QtJambiUtils::QHashFunction hashFunction1 = QtJambiTypeManager::findHashFunction(isPointer1, firstMetaType);
                QtJambiUtils::QHashFunction hashFunction2 = QtJambiTypeManager::findHashFunction(isPointer2, secondMetaType);
                QtJambiUtils::InternalToExternalConverter memberConverter1 = QtJambiTypeManager::getInternalToExternalConverter(
                                                                env,
                                                                firstType,
                                                                firstMetaType,
                                                                firstClass);
                QtJambiUtils::InternalToExternalConverter memberConverter2 = QtJambiTypeManager::getInternalToExternalConverter(
                                                                env,
                                                                secondType,
                                                                secondMetaType,
                                                                secondClass);
                QtJambiUtils::ExternalToInternalConverter memberReConverter1 = QtJambiTypeManager::getExternalToInternalConverter(
                                                                env, firstClass, firstType, firstMetaType);
                QtJambiUtils::ExternalToInternalConverter memberReConverter2 = QtJambiTypeManager::getExternalToInternalConverter(
                                                                env, secondClass, secondType, secondMetaType);
                QSharedPointer<AbstractContainerAccess> memberNestedContainerAccess1 = findContainerAccess(firstMetaType);
                QSharedPointer<AbstractContainerAccess> memberNestedContainerAccess2 = findContainerAccess(secondMetaType);
                const std::type_info* typeId = getTypeByQtName(firstMetaType.name());
                if(!typeId){
                    typeId = getTypeByMetaType(firstMetaType);
                }
                PtrOwnerFunction memberOwnerFunction1 = nullptr;
                if(typeId)
                    memberOwnerFunction1 = ContainerAPI::registeredOwnerFunction(*typeId);
                typeId = getTypeByQtName(secondMetaType.name());
                if(!typeId){
                    typeId = getTypeByMetaType(secondMetaType);
                }
                PtrOwnerFunction memberOwnerFunction2 = nullptr;
                if(typeId)
                    memberOwnerFunction2 = ContainerAPI::registeredOwnerFunction(*typeId);
                containerAccess = createContainerAccess(
                                               env, AssociativeContainerType::QPair,
                                               firstMetaType,
                                               align1, size1,
                                               isPointer1,
                                               hashFunction1,
                                               memberConverter1,
                                               memberReConverter1,
                                               memberNestedContainerAccess1,
                                               memberOwnerFunction1,
                                               secondMetaType,
                                               align2, size2,
                                               isPointer2,
                                               hashFunction2,
                                               memberConverter2,
                                               memberReConverter2,
                                               memberNestedContainerAccess2,
                                               memberOwnerFunction2);
                if(QSharedPointer<AbstractPairAccess> pairAccess = QSharedPointer<AbstractContainerAccess>(containerAccess, &containerDisposer).dynamicCast<AbstractPairAccess>()){
                    QByteArray qtName = "std::pair<";
                    qtName += firstType;
                    qtName += ",";
                    qtName += secondType;
                    qtName += ">";
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(firstType.contains("*") || secondType.contains("*")){
                        registerContainerConverter(std::move(pairAccess), containerMetaType);
                        return QVariant::fromValue(JObjectWrapper(env, java_object));
                    }else{
                        void* pair = pairAccess->createContainer();
                        pairAccess->setFirst(env, pair, first);
                        pairAccess->setSecond(env, pair, second);
                        QVariant variant(containerMetaType, pair);
                        pairAccess->deleteContainer(pair);
                        return variant;
                    }
                }
            }
        }
        return QVariant::fromValue(JObjectWrapper(env, java_object));
    } else if (Java::Runtime::Collection::isInstanceOf(env, java_object)) {
        if (Java::QtCore::QList::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isList()){
                    AbstractListAccess* containerAccess = static_cast<AbstractListAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QList::isSameClass(env, object_class)
                        || Java::QtCore::QQueue::isSameClass(env, object_class)
                        || Java::QtCore::QStack::isSameClass(env, object_class)) {
                        qtName = "QList<";
                        qtName += containerAccess->elementMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                    break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                    }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractSequentialAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JCollectionWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }else if (Java::QtCore::QSet::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isSet()){
                    AbstractSetAccess* containerAccess = static_cast<AbstractSetAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QSet::isSameClass(env, object_class)) {
                        qtName = "QSet<";
                        qtName += containerAccess->elementMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                    break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                    }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractSequentialAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JCollectionWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }
        if(QtJambiAPI::sizeOfJavaCollection(env, java_object)>0){
            jobject iter = QtJambiAPI::iteratorOfJavaIterable(env, java_object);
            jobject element = QtJambiAPI::nextOfJavaIterator(env, iter);
            QMetaType elementMetaType = element ? getMetaTypeIdForObject(env, element) : QMetaType(QMetaType::Nullptr);
            while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                element = QtJambiAPI::nextOfJavaIterator(env, iter);
                if(element){
                    QMetaType _elementMetaType = getMetaTypeIdForObject(env, element);
                    if(elementMetaType.id()==QMetaType::Nullptr){
                        elementMetaType = _elementMetaType;
                    }else if(_elementMetaType!=elementMetaType){
                        elementMetaType = QMetaType();
                        break;
                    }
                }
            }
            if(elementMetaType.id() == QMetaType::QString){
                QStringList list;
                iter = QtJambiAPI::iteratorOfJavaIterable(env, java_object);
                while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                    element = QtJambiAPI::nextOfJavaIterator(env, iter);
                    list << qtjambi_cast<QString>(env, element);
                }
                return QVariant::fromValue(list);
            }else if(elementMetaType.id() == QMetaType::QVariant){
                QVariantList list;
                iter = QtJambiAPI::iteratorOfJavaIterable(env, java_object);
                while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                    element = QtJambiAPI::nextOfJavaIterator(env, iter);
                    list << convertJavaObjectToQVariant(env, element, true);
                }
                return QVariant::fromValue(list);
            }else if(elementMetaType.isValid() && elementMetaType.id() != QMetaType::Nullptr){
                if (Java::Runtime::Set::isInstanceOf(env, java_object)) {
                    return convertJavaObjectToQVariant(env, Java::QtCore::QSet::newInstance2(env, qtjambi_cast<jobject>(env, elementMetaType), java_object), allowWrappers);
                }else if (Java::Runtime::Deque::isInstanceOf(env, java_object)) {
                    return convertJavaObjectToQVariant(env, Java::QtCore::QStack::newInstance2(env, qtjambi_cast<jobject>(env, elementMetaType), java_object), allowWrappers);
                }else if (Java::Runtime::Queue::isInstanceOf(env, java_object)) {
                    return convertJavaObjectToQVariant(env, Java::QtCore::QQueue::newInstance2(env, qtjambi_cast<jobject>(env, elementMetaType), java_object), allowWrappers);
                }else{
                    return convertJavaObjectToQVariant(env, Java::QtCore::QList::newInstance2(env, qtjambi_cast<jobject>(env, elementMetaType), java_object), allowWrappers);
                }
            }
        }
        return QVariant::fromValue<JCollectionWrapper>(JCollectionWrapper(env, java_object));
    } else if (Java::Runtime::Map::isInstanceOf(env, java_object)) {
        if (Java::QtCore::QMap::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isMap()){
                    AbstractMapAccess* containerAccess = static_cast<AbstractMapAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QMap::isSameClass(env, object_class)) {
                        qtName = "QMap<";
                        qtName += containerAccess->keyMetaType().name();
                        qtName += ",";
                        qtName += containerAccess->valueMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                    break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                    }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractAssociativeAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JMapWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }else if (Java::QtCore::QHash::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isHash()){
                    AbstractHashAccess* containerAccess = static_cast<AbstractHashAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QHash::isSameClass(env, object_class)) {
                        qtName = "QHash<";
                        qtName += containerAccess->keyMetaType().name();
                        qtName += ",";
                        qtName += containerAccess->valueMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                    break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                    }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractAssociativeAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JMapWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }else if (Java::QtCore::QMultiMap::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isMultiMap()){
                    AbstractMultiMapAccess* containerAccess = static_cast<AbstractMultiMapAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QMultiMap::isSameClass(env, object_class)) {
                        qtName = "QMultiMap<";
                        qtName += containerAccess->keyMetaType().name();
                        qtName += ",";
                        qtName += containerAccess->valueMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                    }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractAssociativeAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JMapWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }else if (Java::QtCore::QMultiHash::isInstanceOf(env, java_object)) {
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
                if(link->containerAccess() && link->containerAccess()->isMultiHash()){
                    AbstractMultiHashAccess* containerAccess = static_cast<AbstractMultiHashAccess*>(link->containerAccess());
                    QByteArray qtName;
                    if (Java::QtCore::QMultiHash::isSameClass(env, object_class)) {
                        qtName = "QMultiHash<";
                        qtName += containerAccess->keyMetaType().name();
                        qtName += ",";
                        qtName += containerAccess->valueMetaType().name();
                        qtName += ">";
                    }else{
                        QByteArray javaClassName = QtJambiAPI::getClassNameJNI(env, object_class);
                        if(const std::type_info* typeId = getTypeByJavaName(javaClassName)){
                            QMetaType metaType = registeredMetaType(*typeId);
                            if(!metaType.isValid()){
                                QByteArrayView qtType = getQtName(*typeId);
                                EntryTypes entryType = getEntryType(*typeId);
                                switch(entryType){
                                case EntryTypes::ObjectTypeInfo:
                                case EntryTypes::QObjectTypeInfo:
                                case EntryTypes::InterfaceTypeInfo:
                                    metaType = QMetaType::fromName(qtType+"*");
                                    break;
                                default:
                                    metaType = QMetaType::fromName(qtType);
                                    break;
                                }
                            }
                            if(metaType.isValid()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(metaType, link->pointer());
                                }
                            }
                        }else{
                            const auto types = registeredCustomMetaTypesForJavaClass(javaClassName);
                            if(!types.isEmpty()){
                                if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                                    return QVariant::fromValue(JCollectionWrapper(env, java_object));
                                }else{
                                    return QVariant(QMetaType(types[0]), link->pointer());
                                }
                            }
                        }
                        }
                    QMetaType containerMetaType(containerAccess->registerContainer(qtName));
                    if(hasReferenceCounts(env, link->getJavaObjectLocalRef(env))){
                        registerContainerConverter(QSharedPointer<AbstractAssociativeAccess>(containerAccess->clone(), &containerDisposer), containerMetaType);
                        return QVariant::fromValue(JMapWrapper(env, java_object));
                    }else{
                        return QVariant(containerMetaType, link->pointer());
                    }
                }
            }else{
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getClassNamePrintable(env, object_class)) QTJAMBI_STACKTRACEINFO );
            }
        }
        if(Java::Runtime::Map::size(env, java_object)>0){
            jobject iter = QtJambiAPI::entrySetIteratorOfJavaMap(env, java_object);
            jobject entry = QtJambiAPI::nextOfJavaIterator(env, iter);
            jobject keyObject = QtJambiAPI::keyOfJavaMapEntry(env, entry);
            jobject valueObject = QtJambiAPI::valueOfJavaMapEntry(env, entry);
            QMetaType keyMetaType = getMetaTypeIdForObject(env, keyObject);
            QMetaType valueMetaType = getMetaTypeIdForObject(env, valueObject);
            while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                entry = QtJambiAPI::nextOfJavaIterator(env, iter);
                if(entry){
                    keyObject = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                    if(keyObject){
                        QMetaType _keyMetaType = getMetaTypeIdForObject(env, keyObject);
                        if(keyMetaType.id()==QMetaType::Nullptr){
                            keyMetaType = _keyMetaType;
                        }else if(_keyMetaType!=keyMetaType){
                            keyMetaType = QMetaType();
                            break;
                        }
                    }
                    valueObject = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                    if(valueObject){
                        QMetaType _valueMetaType = getMetaTypeIdForObject(env, valueObject);
                        if(valueMetaType.id()==QMetaType::Nullptr){
                            valueMetaType = _valueMetaType;
                        }else if(_valueMetaType!=valueMetaType){
                            valueMetaType = QMetaType();
                            break;
                        }
                    }
                }
            }
            if(keyMetaType.id() == QMetaType::QString && valueMetaType.id() == QMetaType::QVariant){
                if(Java::Runtime::NavigableMap::isInstanceOf(env, java_object)){
                    QVariantMap map;
                    iter = QtJambiAPI::iteratorOfJavaIterable(env, java_object);
                    while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                        jobject entry = QtJambiAPI::nextOfJavaIterator(env, iter);
                        jobject keyObject = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                        jobject valueObject = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                        map[qtjambi_cast<QString>(env, keyObject)] = convertJavaObjectToQVariant(env, valueObject, true);
                    }
                    return QVariant::fromValue(map);
                }else{
                    QVariantHash map;
                    iter = QtJambiAPI::iteratorOfJavaIterable(env, java_object);
                    while(QtJambiAPI::hasJavaIteratorNext(env, iter)){
                        jobject entry = QtJambiAPI::nextOfJavaIterator(env, iter);
                        jobject keyObject = QtJambiAPI::keyOfJavaMapEntry(env, entry);
                        jobject valueObject = QtJambiAPI::valueOfJavaMapEntry(env, entry);
                        map[qtjambi_cast<QString>(env, keyObject)] = convertJavaObjectToQVariant(env, valueObject, true);
                    }
                    return QVariant::fromValue(map);
                }
            }else if(keyMetaType.id() != QMetaType::UnknownType
                     && keyMetaType.id() != QMetaType::Nullptr
                     && valueMetaType.id() != QMetaType::UnknownType
                     && valueMetaType.id() != QMetaType::Nullptr){
                if (Java::Runtime::NavigableMap::isInstanceOf(env, java_object)) {
                    return convertJavaObjectToQVariant(env, Java::QtCore::QMap::newInstance2(env, qtjambi_cast<jobject>(env, keyMetaType), qtjambi_cast<jobject>(env, valueMetaType), java_object), allowWrappers);
                }else{
                    return convertJavaObjectToQVariant(env, Java::QtCore::QHash::newInstance2(env, qtjambi_cast<jobject>(env, keyMetaType), qtjambi_cast<jobject>(env, valueMetaType), java_object), allowWrappers);
                }
            }
        }
        return QVariant::fromValue(JMapWrapper(env, java_object));
    }

    if(Java::Runtime::Class::isArray(env, object_class)){
        jclass componentType = Java::Runtime::Class::getComponentType(env, object_class);
        if(!Java::Runtime::Class::isPrimitive(env, componentType)){
            return QVariant::fromValue(JObjectArrayWrapper(env, jobjectArray(java_object)));
        }else if(Java::Runtime::Integer::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JIntArrayWrapper(env, jintArray(java_object)));
        }else if(Java::Runtime::Long::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JLongArrayWrapper(env, jlongArray(java_object)));
        }else if(Java::Runtime::Short::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JShortArrayWrapper(env, jshortArray(java_object)));
        }else if(Java::Runtime::Byte::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JByteArrayWrapper(env, jbyteArray(java_object)));
        }else if(Java::Runtime::Boolean::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JBooleanArrayWrapper(env, jbooleanArray(java_object)));
        }else if(Java::Runtime::Character::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JCharArrayWrapper(env, jcharArray(java_object)));
        }else if(Java::Runtime::Double::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JDoubleArrayWrapper(env, jdoubleArray(java_object)));
        }else if(Java::Runtime::Float::isPrimitiveType(env, componentType)){
            return QVariant::fromValue(JFloatArrayWrapper(env, jfloatArray(java_object)));
        }
    }

    // Do the slightly slower fallback...
    QByteArray fullJavaName = QtJambiAPI::getClassNameJNI(env, object_class);
    if(Java::Runtime::Class::isSynthetic(env, object_class)){
        object_class = resolveClass(env, fullJavaName);
    }else{
        object_class = getGlobalClassRef(env, object_class, fullJavaName);
    }

    // may it allow enum and flags?
    QByteArray qtName = QtJambiTypeManager::getInternalTypeName(env, object_class, false);
    if(qtName=="JMapWrapper"){
        return QVariant::fromValue(JMapWrapper(env, java_object));
    }else if(qtName=="JCollectionWrapper"){
        return QVariant::fromValue(JCollectionWrapper(env, java_object));
    }else if(qtName=="JIntArrayWrapper" || qtName=="JArrayWrapper<jint>"){
        return QVariant::fromValue(JIntArrayWrapper(env, jintArray(java_object)));
    }else if(qtName=="JLongArrayWrapper" || qtName=="JArrayWrapper<jlong>"){
        return QVariant::fromValue(JLongArrayWrapper(env, jlongArray(java_object)));
    }else if(qtName=="JShortArrayWrapper" || qtName=="JArrayWrapper<jshort>"){
        return QVariant::fromValue(JShortArrayWrapper(env, jshortArray(java_object)));
    }else if(qtName=="JByteArrayWrapper" || qtName=="JArrayWrapper<jbyte>"){
        return QVariant::fromValue(JByteArrayWrapper(env, jbyteArray(java_object)));
    }else if(qtName=="JBooleanArrayWrapper" || qtName=="JArrayWrapper<jboolean>"){
        return QVariant::fromValue(JBooleanArrayWrapper(env, jbooleanArray(java_object)));
    }else if(qtName=="JCharArrayWrapper" || qtName=="JArrayWrapper<jchar>"){
        return QVariant::fromValue(JCharArrayWrapper(env, jcharArray(java_object)));
    }else if(qtName=="JDoubleArrayWrapper"
             || qtName=="JArrayWrapper<double>"
             || qtName=="JArrayWrapper<jdouble>"){
        return QVariant::fromValue(JDoubleArrayWrapper(env, jdoubleArray(java_object)));
    }else if(qtName=="JFloatArrayWrapper"
             || qtName=="JArrayWrapper<float>"
             || qtName=="JArrayWrapper<jfloat>"){
        return QVariant::fromValue(JFloatArrayWrapper(env, jfloatArray(java_object)));
    }
    QMetaType type = QMetaType::fromName(qPrintable(qtName));
    if(!type.isValid()){
        if(qtName.endsWith("*")){
            const std::type_info* typeId = getTypeByJavaName(fullJavaName);
            type = qtjambiRegisterPointerMetaType(env, object_class, qtName,
                                           typeId ? registeredOriginalMetaObject(*typeId) : nullptr);
        }else if(qtName.isEmpty()){
            //const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, object_class);
            //if(!infos.isEmpty()){
                type = QMetaType(CoreAPI::registerMetaType(env, object_class, nullptr));
                qtName = type.name();
            //}
        }
    }
    if(type.isValid() && isJObjectWrappedMetaType(type)){
        JObjectWrapper wrapper(env, java_object);
        return VariantUtility::createVariant(type, &wrapper);
    }

    if(type.isValid() && type != QMetaType::fromType<JObjectWrapper>()){
        bool findConverter = !qtName.endsWith("*");
        if(!findConverter || !allowWrappers){
            if (QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object)){
                switch(link->ownership()){
                case QtJambiLink::Ownership::Java: {
                        QMetaType ntype = getNativeWrapperType(type);
                        if(ntype.isValid()){
                            registerConverterVariant(env, type, qtName, fullJavaName, object_class, ntype);
                            if(type.flags().testFlag(QMetaType::PointerToQObject)){
                                JQObjectWrapper wrapper(env, std::move(link));
                                return VariantUtility::createVariant(ntype, &wrapper);
                            }else{
                                JObjectWrapper wrapper(env, java_object);
                                return VariantUtility::createVariant(ntype, &wrapper);
                            }
                        }
                    }
                    break;
                default:
                    findConverter = true;
                    break;
                }
            }else if(Java::QtJambi::QtObjectInterface::isInstanceOf(env, java_object)){
                JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, java_object)) QTJAMBI_STACKTRACEINFO );
            }
        }
        if(findConverter){
            if(QtJambiUtils::ExternalToInternalConverter converter = QtJambiTypeManager::getExternalToInternalConverter(env, object_class, qtName, type)){
                void* ptr = nullptr;
                QtJambiScope scope;
                jvalue val;
                val.l = java_object;
                bool result = converter(env, &scope, val, ptr, jValueType::l);
                if(!result){
                    qCWarning(DebugAPI::internalCategory, "Cannot convert external type '%s' to '%s'",
                              fullJavaName.replace('/', '.').replace('$', '.').constData(),
                              qtName.constData());
                    return QVariant(QMetaType(QMetaType::UnknownType), nullptr);
                }
                return VariantUtility::createVariant(type, ptr);
            }
        }
    }
    registerConverterVariant(env, type, qtName, fullJavaName, object_class);
    return QVariant::fromValue(JObjectWrapper(env, java_object));
}

QVariant QtJambiAPI::convertJavaObjectToQVariant(JNIEnv *env, jobject java_object){
    return ::convertJavaObjectToQVariant(env, java_object, true);
}

bool QtJambiAPI::convertJavaToNative(JNIEnv *env, jobject java_object, void * output, const std::type_info& typeId)
{
    QtJambiTypeEntryPtr typeEntry;
    const std::type_info* typeIdPtr = &typeId;
    if(typeIdPtr)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId);
    if(java_object && typeEntry && typeEntry->isFunctional() && !env->IsInstanceOf(java_object, typeEntry->javaClass())){
        QByteArray qtName = QtJambiTypeManager::getInternalTypeName(env, env->GetObjectClass(java_object), true);
        if(!qtName.isEmpty()){
            try{
                QtJambiTypeEntryPtr _typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName);
                if(_typeEntry && _typeEntry->isFunctional())
                    typeEntry = _typeEntry;
            }catch(...){}
        }
    }
    if(typeEntry){
        return typeEntry->convertToNative(env, java_object, output);
    }else return false;
}

bool QtJambiAPI::convertJavaToNative(JNIEnv *env, jobject java_object, void * output, QtJambiScope& scope, const std::type_info& typeId)
{
    QtJambiTypeEntryPtr typeEntry;
    const std::type_info* typeIdPtr = &typeId;
    if(typeIdPtr)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId);
    if(java_object && typeEntry && typeEntry->isFunctional() && !env->IsInstanceOf(java_object, typeEntry->javaClass())){
        QByteArray qtName = QtJambiTypeManager::getInternalTypeName(env, env->GetObjectClass(java_object), true);
        if(!qtName.isEmpty()){
            try{
                QtJambiTypeEntryPtr _typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName);
                if(_typeEntry && _typeEntry->isFunctional())
                    typeEntry = _typeEntry;
            }catch(...){}
        }
    }
    if(typeEntry){
        return typeEntry->convertToNative(env, java_object, output, scope);
    }else return false;
}

bool QtJambiAPI::convertJavaToNative(JNIEnv *env, jobject java_object, void * output, const std::type_info& typeId, const char* typeName)
{
    QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, typeName);
    if(!typeEntry){
        if(typeName){
            if(const std::type_info* typeId = getTypeByJavaName(typeName)){
                typeName = getQtName(*typeId);
            }
            if(typeName)
                typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, typeName);
        }
    }
    if(!typeName && java_object && typeEntry && typeEntry->isFunctional() && !env->IsInstanceOf(java_object, typeEntry->javaClass())){
        QByteArray qtName = QtJambiTypeManager::getInternalTypeName(env, env->GetObjectClass(java_object), true);
        if(!qtName.isEmpty()){
            try{
                QtJambiTypeEntryPtr _typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName);
                if(_typeEntry && _typeEntry->isFunctional())
                    typeEntry = _typeEntry;
            }catch(...){}
        }
    }
    if(typeEntry){
        return typeEntry->convertToNative(env, java_object, output);
    }else{
        return false;
    }
}

bool QtJambiAPI::convertJavaToNative(JNIEnv *env, jobject java_object, void * output, QtJambiScope& scope, const std::type_info& typeId, const char* typeName)
{
    QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, typeName);
    if(!typeEntry){
        if(typeName){
            if(const std::type_info* typeId = getTypeByJavaName(typeName)){
                typeName = getQtName(*typeId);
            }
            if(typeName)
                typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, typeName);
        }
    }
    if(!typeName && java_object && typeEntry && typeEntry->isFunctional() && !env->IsInstanceOf(java_object, typeEntry->javaClass())){
        QByteArray qtName = QtJambiTypeManager::getInternalTypeName(env, env->GetObjectClass(java_object), true);
        if(!qtName.isEmpty()){
            try{
                QtJambiTypeEntryPtr _typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName);
                if(_typeEntry && _typeEntry->isFunctional())
                    typeEntry = _typeEntry;
            }catch(...){}
        }
    }
    if(typeEntry){
        return typeEntry->convertToNative(env, java_object, output, scope);
    }else{
        return false;
    }
}

void *QtJambiAPI::convertJavaObjectToNative(JNIEnv *env, jobject java_object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object))
        return link->pointer();
    else if(Java::QtJambi::QtObjectInterface::isInstanceOf(env, java_object))
        JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, java_object)) QTJAMBI_STACKTRACEINFO );
    return nullptr;
}

QObject *QtJambiAPI::convertJavaObjectToQObject(JNIEnv *env, jobject java_object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object))
        return link->isQObject() ? link->qobject() : nullptr;
    else if(Java::QtJambi::QtObjectInterface::isInstanceOf(env, java_object))
        JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, java_object)) QTJAMBI_STACKTRACEINFO );
    return nullptr;
}

namespace QtJambiPrivate{

template<template<typename> class SmartPointer>
SmartPointer<QObject> convertToNativeSmartPointer(JNIEnv *env, jobject java_object){
    SmartPointer<QObject> result;
    if(java_object){
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            Q_ASSERT(link->isQObject());
            if(convertToNativeSmartPointer(link, result)){
                // ok!!
            }else if(!link->isSmartPointer()){
                void* ptr = link->pointer();
                bool createdByJava = link->createdByJava();
                bool is_shell = link->isShell();
                bool isQThread = link->isQThread();
                QtJambiLink::Ownership ownership = link->ownership();
                const InterfaceOffsetInfo* interfaceOffsets = link->interfaceOffsetInfo();
                QtJambiShellImpl* shell = nullptr;
                if(is_shell){
                    const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, env->GetObjectClass(java_object));
                    Q_ASSERT(infos.size());
                    shell = *reinterpret_cast<QtJambiShellImpl**>( quintptr(ptr) + infos.at(0).size() );
                }

                link->reset(env);
                link->invalidate(env);
                link.clear();
                if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                    link = QtJambiLink::createLinkForNewSmartPointerToQObject(env, java_object, createdByJava, ownership, is_shell, reinterpret_cast<QObject*>(ptr), isQThread, result, *interfaceOffsets);
                }else{
                    link = QtJambiLink::createLinkForNewSmartPointerToQObject(env, java_object, createdByJava, ownership, is_shell, reinterpret_cast<QObject*>(ptr), isQThread, result);
                }
                Q_ASSERT(link && link->isSmartPointer());
                if(shell){
                    shell->overrideLink(link);
                }
            }
        }
        else if(Java::QtJambi::QtObjectInterface::isInstanceOf(env, java_object))
            JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, java_object)) QTJAMBI_STACKTRACEINFO );
    }
    return result;
}

template<template<typename> class SmartPointer>
SmartPointer<char> convertToNativeSmartPointer(JNIEnv *env, const std::type_info* typeId, jobject java_object){
    SmartPointer<char> result;
    if(java_object){
        if(typeId && typeid_equals(*typeId, typeid(QVariant)) && !Java::QtCore::QVariant::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<QVariant>(new QVariant(::qtjambi_cast<QVariant>(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, java_object)){
            if(convertToNativeSmartPointer(link, result, typeId)){
                // ok!!
            }else if(!link->isSmartPointer()){
                void* ptr = link->pointer();
                if(typeId){
                    void* tptr = link->typedPointer(*typeId);
                    if(tptr)
                        ptr = tptr;
                }
                bool createdByJava = link->createdByJava();
                bool is_shell = link->isShell();
                QtJambiLink::Ownership ownership = link->ownership();
                QtJambiShellImpl* shell = nullptr;
                if(is_shell){
                    const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, env->GetObjectClass(java_object));
                    Q_ASSERT(infos.size());
                    shell = *reinterpret_cast<QtJambiShellImpl**>( quintptr(ptr) + infos.at(0).size() );
                }
#if defined(QTJAMBI_DEBUG_TOOLS) || defined(QTJAMBI_LINK_NAME) || !defined(QT_NO_DEBUG)
                const char* className = link->qtTypeName();
#endif
                PtrDeleterFunction deleterFunction = link->deleterFunction();
                const QMetaType* elementMetaType = link->metaType();
                AbstractContainerAccess* containerAccess = link->containerAccess();
                if(containerAccess || deleterFunction || elementMetaType){
                    const InterfaceOffsetInfo* interfaceOffsets = link->interfaceOffsetInfo();
                    PtrOwnerFunction registeredOwnerFunction = link->ownerFunction();
                    if(containerAccess)
                        containerAccess = containerAccess->clone();
                    link->reset(env);
                    link->invalidate(env);
                    link.clear();
                    if(containerAccess){
                        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                            link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                     java_object,
                                                                                     LINK_NAME_ARG(className)
                                                                                     ownership,
                                                                                     ptr,
                                                                                     result,
                                                                                     containerAccess,
                                                                                     *interfaceOffsets);
                        }else{
                            link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                     java_object,
                                                                                     LINK_NAME_ARG(className)
                                                                                     ownership,
                                                                                     ptr,
                                                                                     result,
                                                                                     containerAccess);
                        }
                    }else if(deleterFunction){
                        if(registeredOwnerFunction){
                            if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         LINK_NAME_ARG(className)
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         registeredOwnerFunction,
                                                                                         ptr,
                                                                                         result,
                                                                                         deleterFunction,
                                                                                         *interfaceOffsets);
                            }else{
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         LINK_NAME_ARG(className)
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         registeredOwnerFunction,
                                                                                         ptr,
                                                                                         result,
                                                                                         deleterFunction);
                            }
                        }else{
                            if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         LINK_NAME_ARG(className)
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         ptr,
                                                                                         result,
                                                                                         deleterFunction,
                                                                                         *interfaceOffsets);
                            }else{
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         LINK_NAME_ARG(className)
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         ptr,
                                                                                         result,
                                                                                         deleterFunction);
                            }
                        }
                    }else{
                        if(registeredOwnerFunction){
                            if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                      java_object,
                                                                                      createdByJava,
                                                                                      ownership,
                                                                                      is_shell,
                                                                                      registeredOwnerFunction,
                                                                                      ptr,
                                                                                      result,
                                                                                      *elementMetaType,
                                                                                      *interfaceOffsets);
                            }else{
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                      java_object,
                                                                                      createdByJava,
                                                                                      ownership,
                                                                                      is_shell,
                                                                                      registeredOwnerFunction,
                                                                                      ptr,
                                                                                      result,
                                                                                      *elementMetaType);
                            }
                        }else{
                            if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         ptr,
                                                                                         result,
                                                                                         *elementMetaType,
                                                                                         *interfaceOffsets);
                            }else{
                                link = QtJambiLink::createLinkForNewSmartPointerToObject(env,
                                                                                         java_object,
                                                                                         createdByJava,
                                                                                         ownership,
                                                                                         is_shell,
                                                                                         ptr,
                                                                                         result,
                                                                                         *elementMetaType);
                            }
                        }
                    }
                    Q_ASSERT(link && link->isSmartPointer());
                    if(shell){
                        shell->overrideLink(link);
                    }
                }
            }
        }else if(Java::QtJambi::QtObjectInterface::isInstanceOf(env, java_object)){
            JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral("Incomplete object of type: %1").arg(QtJambiAPI::getObjectClassNamePrintable(env, java_object)) QTJAMBI_STACKTRACEINFO );
        }else if((!typeId || typeid_equals(*typeId, typeid(QString))) && Java::Runtime::String::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<QString>(new QString(::qtjambi_cast<QString>(env, static_cast<jstring>(java_object))));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Integer::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint32>(new qint32(Java::Runtime::Number::intValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Byte::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint8>(new qint8(Java::Runtime::Number::byteValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Short::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint16>(new qint16(Java::Runtime::Number::shortValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Long::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint64>(new qint64(Java::Runtime::Number::longValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Float::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<float>(new float(Java::Runtime::Number::floatValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Double::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<double>(new double(Java::Runtime::Number::doubleValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Boolean::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<bool>(new bool(Java::Runtime::Boolean::booleanValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(!typeId && Java::Runtime::Character::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<jchar>(new jchar(Java::Runtime::Character::charValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && (typeid_equals(*typeId, typeid(qint32))
                    || typeid_equals(*typeId, typeid(quint32))
                    || typeid_equals(*typeId, typeid(signed))
                    || typeid_equals(*typeId, typeid(signed int))
                    || typeid_equals(*typeId, typeid(unsigned))
                    || typeid_equals(*typeId, typeid(unsigned int))
                    || typeid_equals(*typeId, typeid(char32_t))
                    || typeid_equals(*typeId, typeid(jint))) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint32>(new qint32(Java::Runtime::Number::intValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && (typeid_equals(*typeId, typeid(qint8))
                    || typeid_equals(*typeId, typeid(quint8))
                    || typeid_equals(*typeId, typeid(char))
                    || typeid_equals(*typeId, typeid(uchar))
                    || typeid_equals(*typeId, typeid(signed char))
                    || typeid_equals(*typeId, typeid(std::byte))
                    || typeid_equals(*typeId, typeid(jbyte))) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            result = SmartPointerUtility<SmartPointer>::template SharedPointer<char>(new char(Java::Runtime::Number::byteValue(env, java_object)));
        }else if(typeId && (typeid_equals(*typeId, typeid(qint16))
                    || typeid_equals(*typeId, typeid(quint16))
                    || typeid_equals(*typeId, typeid(signed short))
                    || typeid_equals(*typeId, typeid(unsigned short))
                    || typeid_equals(*typeId, typeid(jshort))) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint16>(new qint16(Java::Runtime::Number::shortValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && (typeid_equals(*typeId, typeid(qint64))
                    || typeid_equals(*typeId, typeid(quint64))
                    || typeid_equals(*typeId, typeid(signed long long))
                    || typeid_equals(*typeId, typeid(unsigned long long))
                    || typeid_equals(*typeId, typeid(jlong))) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<qint64>(new qint64(Java::Runtime::Number::longValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && typeid_equals(*typeId, typeid(float)) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<float>(new float(Java::Runtime::Number::floatValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && typeid_equals(*typeId, typeid(double)) && Java::Runtime::Number::isInstanceOf(env, java_object)){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<double>(new double(Java::Runtime::Number::doubleValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && (typeid_equals(*typeId, typeid(QChar))
                    || typeid_equals(*typeId, typeid(jchar))
                    || typeid_equals(*typeId, typeid(char16_t))
                    || typeid_equals(*typeId, typeid(wchar_t))) && (Java::Runtime::Number::isInstanceOf(env, java_object) || Java::Runtime::Character::isInstanceOf(env, java_object))){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<jchar>(new jchar(Java::Runtime::Character::isInstanceOf(env, java_object)
                                                                                                     ? Java::Runtime::Character::charValue(env, java_object)
                                                                                                     : Java::Runtime::Number::shortValue(env, java_object)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }else if(typeId && (typeid_equals(*typeId, typeid(bool))
                    || typeid_equals(*typeId, typeid(jboolean))) && (Java::Runtime::Number::isInstanceOf(env, java_object)
                                                                        || Java::Runtime::Character::isInstanceOf(env, java_object)
                                                                        || Java::Runtime::Boolean::isInstanceOf(env, java_object))){
            auto sp = SmartPointerUtility<SmartPointer>::template SharedPointer<bool>(new bool(Java::Runtime::Boolean::isInstanceOf(env, java_object)
                                                                                                 ? Java::Runtime::Boolean::booleanValue(env, java_object)
                                                                                                   : (Java::Runtime::Character::isInstanceOf(env, java_object)
                                                                                                          ? Java::Runtime::Character::charValue(env, java_object)!=0
                                                                                                          : Java::Runtime::Number::longValue(env, java_object)!=0)));
            result = SmartPointer<char>(SmartPointerUtility<SmartPointer>::template SharedPointer<char>(sp, reinterpret_cast<char*>(sp.get())));
        }
    }
    return result;
}

} // namespace QtJambiPrivate

QSharedPointer<QObject> QtJambiAPI::convertJavaObjectToQSharedPointer(JNIEnv *env, jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<QSharedPointer>(env, java_object);
}

QWeakPointer<QObject> QtJambiAPI::convertJavaObjectToQWeakPointer(JNIEnv *env, jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<QWeakPointer>(env, java_object);
}

std::shared_ptr<QObject> QtJambiAPI::convertJavaObjectToSharedPtr(JNIEnv *env, jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<std::shared_ptr>(env, java_object);
}

std::weak_ptr<QObject> QtJambiAPI::convertJavaObjectToWeakPtr(JNIEnv *env, jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<std::weak_ptr>(env, java_object);
}

QSharedPointer<char> QtJambiAPI::convertJavaObjectToQSharedPointer(JNIEnv *env,
                                                                          const std::type_info* typeId,
                                                                          jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<QSharedPointer>(env, typeId, java_object);
}

QWeakPointer<char> QtJambiAPI::convertJavaObjectToQWeakPointer(JNIEnv *env,
                                                               const std::type_info* typeId,
                                                               jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<QWeakPointer>(env, typeId, java_object);
}

std::shared_ptr<char> QtJambiAPI::convertJavaObjectToSharedPtr(JNIEnv *env,
                                                                       const std::type_info* typeId,
                                                                       jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<std::shared_ptr>(env, typeId, java_object);
}

std::weak_ptr<char> QtJambiAPI::convertJavaObjectToWeakPtr(JNIEnv *env,
                                                               const std::type_info* typeId,
                                                               jobject java_object)
{
    return QtJambiPrivate::convertToNativeSmartPointer<std::weak_ptr>(env, typeId, java_object);
}

void *QtJambiAPI::convertJavaInterfaceToNative(JNIEnv *env, jobject object, const char *, const std::type_info& typeId){
    return QtJambiLink::findPointerForJavaInterface(env, object, typeId);
}

void *QtJambiAPI::convertJavaInterfaceToNative(JNIEnv *env, jobject object, const std::type_info& typeId){
    return QtJambiLink::findPointerForJavaInterface(env, object, typeId);
}

jobject convertNativeToJavaObjectOfClass(JNIEnv *env, const void *qt_object, const QByteArray& className, jclass clazz, const InterfaceOffsetInfo* interfaceOffsets, const QMetaType& metaType, NativeToJavaConversionMode mode, bool *ok)
{
    // If it's not a value type, we just link to the pointer directly.
    void *copy = nullptr;
    if (mode!=NativeToJavaConversionMode::MakeCopyOfValues || !metaType.isValid()) {
        // If the object is constructed in Java, then we can look it up
        for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
            if(link){
                jobject obj = link->getJavaObjectLocalRef(env);
                if(!obj && link->ownership()==QtJambiLink::Ownership::Split){
                    link->invalidate(env);
                }else{
                    jclass targetType = nullptr;
                    try{
                        targetType = resolveClass(env, className);
                    }catch(...){}
                    if(targetType && env->IsInstanceOf(obj, targetType)){
                        return obj;
                    }
                }
            }
        }

        // Otherwise we have to create it
        copy = const_cast<void *>(qt_object);
    } else {
        copy = metaType.create(qt_object);
        if (!copy){
            if(ok)
                *ok = false;
            return nullptr;
        }
    }

    jobject returned = nullptr;
    if (clazz) {
        try{
            if(Java::QtJambi::QtObject::isAssignableFrom(env, clazz)){
                if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
                    returned = env->NewObject(clazz, constructorId, 0);
                    JavaException::check(env QTJAMBI_STACKTRACEINFO );
                }else{
                    if (metaType.isValid() && copy)
                        metaType.destroy(copy);
                    if(ok)
                        *ok = false;
                    return nullptr;
                }
            }
        }catch(const JavaException& exn){
            if (metaType.isValid() && copy)
                metaType.destroy(copy);
            throw exn;
        }
    }

    if (!returned){
        if(ok)
            *ok = false;
        return nullptr;
    }
    QtJambiLink::Ownership ownership = QtJambiLink::Ownership::None;
    // If the type is copied in, we own the pointer
    if ((metaType.isValid() && mode==NativeToJavaConversionMode::MakeCopyOfValues) || mode==NativeToJavaConversionMode::TransferOwnership){
        ownership = QtJambiLink::Ownership::Java;
    }
    QSharedPointer<QtJambiLink> link;
    if(!metaType.isValid()){
        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
            link = QtJambiLink::createLinkForNativeObject(
                        env,
                        returned,
                        copy,
                        LINK_NAME_ARG(nullptr)
                        false/*created_in_java*/,
                        false/*is_shell*/,
                        ownership,
                        *interfaceOffsets);
        }else{
            link = QtJambiLink::createLinkForNativeObject(
                        env,
                        returned,
                        copy,
                        LINK_NAME_ARG(nullptr)
                        false/*created_in_java*/,
                        false/*is_shell*/,
                        ownership);
        }
        if(!link){
            if(ok)
                *ok = false;
            returned = nullptr;
        }
    }else{
        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
            link = QtJambiLink::createLinkForNativeObject(
                        env,
                        returned,
                        copy,
                        QMetaType(metaType),
                        false/*created_in_java*/,
                        false/*is_shell*/,
                        ownership,
                        *interfaceOffsets);
        }else{
            link = QtJambiLink::createLinkForNativeObject(
                        env,
                        returned,
                        copy,
                        QMetaType(metaType),
                        false/*created_in_java*/,
                        false/*is_shell*/,
                        ownership);
        }
        if(!link){
            if (mode==NativeToJavaConversionMode::MakeCopyOfValues && copy)
                QMetaType(metaType).destroy(copy);
            returned = nullptr;
            if(ok)
                *ok = false;
        }
    }
    return returned;
}

jobject convertNativeToJavaObjectOfClass(JNIEnv *env, const void *qt_object, const QByteArray& className, jclass clazz, NativeToJavaConversionMode mode, bool *ok)
{
    if(ok)
        *ok = true;
    if (!qt_object || !clazz)
        return nullptr;
    QMetaType metaType;
    if(const std::type_info* typeId = getTypeByJavaName(className)){
        metaType = registeredMetaType(*typeId);
        if(!metaType.isValid()){
            metaType = QMetaType::fromName(getQtName(*typeId));
        }
    }
    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
    return convertNativeToJavaObjectOfClass(env, qt_object, className, clazz, interfaceOffsets, metaType, mode, ok);
}

jobject convertNativeToJavaObjectOfClass(JNIEnv *env, const void *qt_object, const QByteArray& className, jclass clazz, const QMetaType& metaType, NativeToJavaConversionMode mode, bool *ok)
{
    if(ok)
        *ok = true;
    if (!qt_object || !clazz)
        return nullptr;
    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
    return convertNativeToJavaObjectOfClass(env, qt_object, className, clazz, interfaceOffsets, metaType, mode, ok);
}

// defined in scope.cpp
jobject findScheduledJavaObjectForPointer(JNIEnv *env, const void* pointer, jclass clazz);
void addLinkInvalidationForPointer(QtJambiScope& scope, JNIEnv *env, const QSharedPointer<QtJambiLink>& link, const void* pointer);

jobject QtJambiAPI::convertNativeToJavaObjectAsWrapperAndInvalidateAfterUse(JNIEnv *env, QtJambiScope& scope, const void *qt_object, const std::type_info& typeId, const char *qtName){
    if (!qt_object)
        return nullptr;
    if(QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName)){
        jobject result = nullptr;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, qt_object, offset);
        if(offset!=0){
            qt_object = reinterpret_cast<const char*>(qt_object)-offset;
        }
        // wrapper created by an enclosing override for the same pointer: already scheduled for invalidation there
        if(jobject o = findScheduledJavaObjectForPointer(env, qt_object, typeEntry->javaClass()))
            return o;
        for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
            if(link){
                jobject o = link->getJavaObjectLocalRef(env);
                if(o && env->IsInstanceOf(o, typeEntry->javaClass())){
                    scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.data())));
                    return o;
                }
            }
        }
        if(QtJambiTypeEntry::NativeToJavaResult conversion = typeEntry->convertToJava(env, qt_object, NativeToJavaConversionMode::None, result)){
            if(const QSharedPointer<QtJambiLink>& link = conversion.link()){
                // link known from the conversion: register it directly, avoiding the round trip through Java,
                // and make it findable for nested overrides converting the same pointer
                addLinkInvalidationForPointer(scope, env, link, qt_object);
            }else{
                scope.addObjectInvalidation(env, result);
            }
            return result;
        }else{
            return nullptr;
        }
    }else{
        QByteArray className = getJavaName(typeId);
        if(!className.isEmpty()
                && (!className.startsWith("io/qt/core/Q")
                    || (   className!="io/qt/core/QList"
                        && className!="io/qt/core/QVector"
                        && className!="io/qt/core/QLinkedList"
                        && className!="io/qt/core/QMultiMap"
                        && className!="io/qt/core/QMultiHash"
                        && className!="io/qt/core/QMap"
                        && className!="io/qt/core/QHash"
                        && className!="io/qt/core/QSet"
                        && className!="io/qt/core/QStack"
                        && className!="io/qt/core/QQueue"
                        && className!="io/qt/core/QSequentialIterator"
                        && className!="io/qt/core/QAssociativeIterator"
                        && className!="io/qt/core/QSequentialConstIterator"
                        && className!="io/qt/core/QAssociativeConstIterator"
                        && className!="io/qt/core/QPair"))){
            jclass clazz = resolveClass(env, className);
            if(jobject o = findScheduledJavaObjectForPointer(env, qt_object, clazz))
                return o;
            for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
                if(link){
                    jobject o = link->getJavaObjectLocalRef(env);
                    if(o && env->IsInstanceOf(o, clazz)){
                        scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.data())));
                        return o;
                    }
                }
            }
            bool ok = false;
            jobject result = convertNativeToJavaObjectOfClass(env, qt_object, className, clazz, NativeToJavaConversionMode::None, &ok);
            if(ok){
                scope.addObjectInvalidation(env, result);
                return result;
            }
        }
    }
    JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast %1 to java object").arg(QLatin1String(QtJambiAPI::typeName(typeId))) QTJAMBI_STACKTRACEINFO );
    return nullptr;
}

template<NativeToJavaConversionMode mode>
jobject convertNativeToJavaObject(JNIEnv *env, const void *qt_object, const std::type_info& typeId, const char *qtName)
{
    if (!qt_object)
        return nullptr;
    if(QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName)){
        jobject result = nullptr;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, qt_object, offset);
        if(offset!=0){
            qt_object = reinterpret_cast<const char*>(qt_object)-offset;
        }
        if(typeEntry->convertToJava(env, qt_object, mode, result)){
            return result;
        }else{
            return nullptr;
        }
    }else{
        QByteArray className = getJavaName(typeId);
        if(!className.isEmpty()
                && (!className.startsWith("io/qt/core/Q")
                    || (   className!="io/qt/core/QList"
                        && className!="io/qt/core/QVector"
                        && className!="io/qt/core/QLinkedList"
                        && className!="io/qt/core/QMultiMap"
                        && className!="io/qt/core/QMultiHash"
                        && className!="io/qt/core/QMap"
                        && className!="io/qt/core/QHash"
                        && className!="io/qt/core/QSet"
                        && className!="io/qt/core/QStack"
                        && className!="io/qt/core/QQueue"
                        && className!="io/qt/core/QSequentialIterator"
                        && className!="io/qt/core/QAssociativeIterator"
                        && className!="io/qt/core/QSequentialConstIterator"
                        && className!="io/qt/core/QAssociativeConstIterator"
                        && className!="io/qt/core/QPair"))){
            bool ok = false;
            jobject result = convertNativeToJavaObjectOfClass(env, qt_object, className, resolveClass(env, className), mode, &ok);
            if(ok)
                return result;
        }
    }
    JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast %1 to java object").arg(QLatin1String(QtJambiAPI::typeName(typeId))) QTJAMBI_STACKTRACEINFO );
    return nullptr;
}

jobject QtJambiAPI::convertNativeToJavaObjectAsCopy(JNIEnv *env, void *qt_object, const std::type_info& typeId, const char *qtName){
    if (!qt_object)
        return nullptr;
    if(QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId, qtName)){
        jobject result = nullptr;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, qt_object, offset);
        if(offset!=0){
            qt_object = reinterpret_cast<char*>(qt_object)-offset;
        }
        if(typeEntry->convertToJava(env, qt_object, result)){
            return result;
        }else{
            return nullptr;
        }
    }else{
        QByteArray className = getJavaName(typeId);
        if(!className.isEmpty()
            && (!className.startsWith("io/qt/core/Q")
                || (   className!="io/qt/core/QList"
                    && className!="io/qt/core/QVector"
                    && className!="io/qt/core/QLinkedList"
                    && className!="io/qt/core/QMultiMap"
                    && className!="io/qt/core/QMultiHash"
                    && className!="io/qt/core/QMap"
                    && className!="io/qt/core/QHash"
                    && className!="io/qt/core/QSet"
                    && className!="io/qt/core/QStack"
                    && className!="io/qt/core/QQueue"
                    && className!="io/qt/core/QSequentialIterator"
                    && className!="io/qt/core/QAssociativeIterator"
                    && className!="io/qt/core/QSequentialConstIterator"
                    && className!="io/qt/core/QAssociativeConstIterator"
                    && className!="io/qt/core/QPair"))){
            bool ok = false;
            jobject result = convertNativeToJavaObjectOfClass(env, qt_object, className, resolveClass(env, className), NativeToJavaConversionMode::MakeCopyOfValues, &ok);
            if(ok)
                return result;
        }
    }
    JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast %1 to java object").arg(QLatin1String(QtJambiAPI::typeName(typeId))) QTJAMBI_STACKTRACEINFO );
    return nullptr;
}

jobject QtJambiAPI::convertNativeToJavaObjectAsCopy(JNIEnv *env, const void *qt_object, const std::type_info& typeId, const char *qtName){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::MakeCopyOfValues>(env, qt_object, typeId, qtName);
}

jobject QtJambiAPI::convertNativeToJavaObjectAsWrapper(JNIEnv *env, const void *qt_object, const std::type_info& typeId, const char *qtName){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::None>(env, qt_object, typeId, qtName);
}

jobject QtJambiAPI::convertNativeToJavaOwnedObjectAsWrapper(JNIEnv *env, const void *qt_object, const std::type_info& typeId, const char *qtName){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::TransferOwnership>(env, qt_object, typeId, qtName);
}

template<NativeToJavaConversionMode mode>
jobject convertNativeToJavaObject(JNIEnv *env, const void *qt_object, jclass clazz, const QMetaType& metaType){
    QByteArray java_name = QtJambiAPI::getClassNameJNI(env, clazz);
    const char* functionalName = getQtNameByFunctional(java_name);
    const std::type_info* typeId = getTypeByJavaName(java_name);
    if(typeId)
        return convertNativeToJavaObject<mode>(env, qt_object, *typeId, functionalName ? getQtNameByFunctional(functionalName) : getQtName(*typeId));
    else{
        bool ok{false};
        jobject result = convertNativeToJavaObjectOfClass(env, qt_object, java_name, clazz, metaType, mode, &ok);
        if(ok)
            return result;
        JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast %1 to java object").arg(QtJambiAPI::getClassNamePrintable(env, clazz)) QTJAMBI_STACKTRACEINFO );
        return nullptr;
    }
}

template<NativeToJavaConversionMode mode>
jobject convertNativeToJavaObject(JNIEnv *env, const void *qt_object, jclass clazz){
    QByteArray java_name = QtJambiAPI::getClassNameJNI(env, clazz);
    const char* functionalName = getQtNameByFunctional(java_name);
    const std::type_info* typeId = getTypeByJavaName(java_name);
    if(typeId)
        return convertNativeToJavaObject<mode>(env, qt_object, *typeId, functionalName ? getQtNameByFunctional(functionalName) : getQtName(*typeId));
    else{
        bool ok{false};
        jobject result = convertNativeToJavaObjectOfClass(env, qt_object, java_name, clazz, mode, &ok);
        if(ok)
            return result;
        JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast %1 to java object").arg(QtJambiAPI::getClassNamePrintable(env, clazz)) QTJAMBI_STACKTRACEINFO );
        return nullptr;
    }
}

jobject QtJambiAPI::convertModelIndexToJavaObject(JNIEnv *env, QModelIndex&& index){
    jobject result{nullptr};
    if(!QtJambiTypeEntry::convertModelIndexNativeToJava(env, std::move(index), result)){
        result = nullptr;
    }
    return result;
}

jobject QtJambiAPI::convertModelIndexToJavaObject(JNIEnv *env, const QModelIndex& index){
    jobject result{nullptr};
    if(!QtJambiTypeEntry::convertModelIndexNativeToJava(env, index, NativeToJavaConversionMode::MakeCopyOfValues, result)){
        result = nullptr;
    }
    return result;
}

jobject QtJambiAPI::convertModelIndexToJavaObject(JNIEnv *env, const QModelIndex* index){
    jobject result{nullptr};
    if (index){
        if(!QtJambiTypeEntry::convertModelIndexNativeToJava(env, *index, NativeToJavaConversionMode::None, result)){
            result = nullptr;
        }
    }
    return result;
}

jobject QtJambiAPI::convertModelIndexToEphemeralJavaObject(JNIEnv *env, QtJambiScope& scope, const QModelIndex* index){
    jobject result{nullptr};
    if (index){
        if(!QtJambiTypeEntry::convertModelIndexNativeToJava(env, *index, NativeToJavaConversionMode::None, result, scope)){
            result = nullptr;
        }
    }
    return result;
}

jobject QtJambiAPI::convertModelIndexToEphemeralJavaObject(JNIEnv *env, QtJambiScope& scope, const QModelIndex& index){
    jobject result{nullptr};
    if(!QtJambiTypeEntry::convertModelIndexNativeToJava(env, index, NativeToJavaConversionMode::MakeCopyOfValues, result, scope)){
        result = nullptr;
    }
    return result;
}

bool QtJambiAPI::convertJavaToModelIndex(JNIEnv *env, jobject java_object, QModelIndex*& output
#if defined(QTJAMBI_LIGHTWEIGHT_MODELINDEX)
, QtJambiScope& scope
#endif
                                         ){
    if(!java_object)
        return true;
    return QtJambiTypeEntry::convertModelIndexJavaToNative(env, java_object, &output
#if defined(QTJAMBI_LIGHTWEIGHT_MODELINDEX)
                                                           , scope
#endif
                                                           );
}

bool QtJambiAPI::convertJavaToModelIndex(JNIEnv *env, jobject java_object, QModelIndex& output){
    if(!java_object)
        return true;
#if defined(QTJAMBI_LIGHTWEIGHT_MODELINDEX)
    Q_UNUSED(output)
    JavaException::raiseError(env, "Cannot cast to QModelIndex reference without scope." QTJAMBI_STACKTRACEINFO );
#else
    QModelIndex* indexPtr = nullptr;
    bool result = QtJambiTypeEntry::convertModelIndexJavaToNative(env, java_object, &indexPtr);
    if(result && indexPtr)
        output = *indexPtr;
    return result;
#endif
}

jobject QtJambiAPI::convertNativeToJavaObjectAsCopy(JNIEnv *env, const void *qt_object, jclass clazz){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::MakeCopyOfValues>(env, qt_object, clazz);
}

jobject convertNativeToJavaObjectAsCopy(JNIEnv *env, const void *qt_object, jclass clazz, const QMetaType& metaType){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::MakeCopyOfValues>(env, qt_object, clazz, metaType);
}

jobject QtJambiAPI::convertNativeToJavaOwnedObjectAsWrapper(JNIEnv *env, const void *qt_object, jclass clazz){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::TransferOwnership>(env, qt_object, clazz);
}

jobject QtJambiAPI::convertNativeToJavaObjectAsWrapper(JNIEnv *env, const void *qt_object, jclass clazz){
    return ::convertNativeToJavaObject<NativeToJavaConversionMode::None>(env, qt_object, clazz);
}

jobject QtJambiAPI::convertNativeToJavaObjectAsWrapperAndInvalidateAfterUse(JNIEnv *env, QtJambiScope& scope, const void *qt_object, jclass clazz){
    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
        if(link){
            jobject o = link->getJavaObjectLocalRef(env);
            if(o && env->IsInstanceOf(o, clazz)){
                scope.addObjectInvalidation(env, QtJambiNativeID(qintptr(link.data())));
                return o;
            }
        }
    }
    jobject result = convertNativeToJavaObjectAsWrapper(env, qt_object, clazz);
    if(result)
        scope.addObjectInvalidation(env, result);
    return result;
}

template<template<typename> class SmartPointer>
jobject convertSmartPointerToJavaObject_impl(JNIEnv *env,
                            const std::type_info& typeId, const SmartPointer<char>& smartPointer, bool* ok)
{
    if(ok) *ok = true;
    QtJambiTypeEntryPtr typeEntry;
    const std::type_info* typeIdPtr = &typeId;
    if(typeIdPtr)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId);
    if(typeEntry){
        jobject result = nullptr;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, smartPointer.get(), offset);
        if(typeEntry->convertSmartPointerToJava(env, smartPointer, offset, result)){
            return result;
        }else{
            return nullptr;
        }
    }
    if(ok) *ok = false;
    return nullptr;
}

QSharedPointer<char> convertSmartPointer(const QSharedPointer<QObject>& smartPointer){
    char* _ptr = reinterpret_cast<char*>(smartPointer.get());
    return QtSharedPointer::copyAndSetPointer(_ptr, smartPointer);
}

std::shared_ptr<char> convertSmartPointer(const std::shared_ptr<QObject>& smartPointer){
    char* _ptr = reinterpret_cast<char*>(smartPointer.get());
    return std::shared_ptr<char>(smartPointer, _ptr);
}

template<template<typename> class SmartPointer>
jobject convertQObjectSmartPointerToJavaObject_impl(JNIEnv *env, const std::type_info& typeId,
                                                             const SmartPointer<QObject>& smartPointer, bool* ok)
{
    if(ok) *ok = true;
    QtJambiTypeEntryPtr typeEntry;
    const std::type_info* typeIdPtr = &typeId;
    if(!typeEntry && typeIdPtr)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId);
    if(!typeEntry)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeid(QObject));
    if(typeEntry){
        jobject result = nullptr;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, smartPointer.get(), offset);
        if(typeEntry->convertSmartPointerToJava(env, convertSmartPointer(smartPointer), offset, result)){
            return result;
        }else{
            return nullptr;
        }
    }
    if(ok) *ok = false;
    return nullptr;
}

template<template<typename> class SmartPointer>
jobject convertSmartPointerToJavaObject_notype(JNIEnv *env, const char *className,
                                                        const SmartPointer<char>& smartPointer)
{
    void* qt_object = smartPointer.get();
    if (!qt_object)
        return nullptr;

    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
        if(link){
            jobject obj = link->getJavaObjectLocalRef(env);
            if(!obj && link->ownership()==QtJambiLink::Ownership::Split){
                link->invalidate(env);
            }else{
                jclass targetType = nullptr;
                try{
                    targetType = resolveClass(env, className);
                }catch(...){}
                if(targetType && env->IsInstanceOf(obj, targetType)){
                    return obj;
                }
            }
        }
    }

    jobject returned = nullptr;
    jclass clazz = resolveClass(env, className);
    if (clazz && Java::QtJambi::QtObject::isAssignableFrom(env, clazz)) {
        if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
            returned = env->NewObject(clazz, constructorId, 0);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }else{
            return nullptr;
        }
    }
    if (!returned)
        return nullptr;

    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
    QSharedPointer<QtJambiLink> link;
    if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
        link = QtJambiLink::createLinkForSmartPointerToObject(
                    env,
                    returned,
                    LINK_NAME_ARG(nullptr)
                    false,
                    false,
                    smartPointer,
                    *interfaceOffsets);
    }else{
        link = QtJambiLink::createLinkForSmartPointerToObject(
                    env,
                    returned,
                    LINK_NAME_ARG(nullptr)
                    false,
                    false,
                    smartPointer
                    );
    }
    if (!link) {
        returned = nullptr;
    }

    return returned;
}

template<template<typename> class SmartPointer>
jobject convertSmartPointerToJavaObject_notype(JNIEnv *env, jclass clazz,
                                                        const SmartPointer<char>& smartPointer)
{
    Q_ASSERT(clazz);
    void* qt_object = smartPointer.get();
    if (!qt_object)
        return nullptr;

    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(qt_object)){
        if(link){
            jobject obj = link->getJavaObjectLocalRef(env);
            if(!obj && link->ownership()==QtJambiLink::Ownership::Split){
                link->invalidate(env);
            }else{
                if(env->IsInstanceOf(obj, clazz)){
                    return obj;
                }
            }
        }
    }

    jobject returned = nullptr;
    if (Java::QtJambi::QtObject::isAssignableFrom(env, clazz)) {
        if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
            returned = env->NewObject(clazz, constructorId, 0);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }else{
            return nullptr;
        }
    }
    if (!returned)
        return nullptr;

    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
    QSharedPointer<QtJambiLink> link;
    if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
        link = QtJambiLink::createLinkForSmartPointerToObject(
                    env,
                    returned,
                    LINK_NAME_ARG(nullptr)
                    false,
                    false,
                    smartPointer,
                    *interfaceOffsets);
    }else{
        link = QtJambiLink::createLinkForSmartPointerToObject(
                    env,
                    returned,
                    LINK_NAME_ARG(nullptr)
                    false,
                    false,
                    smartPointer
                    );
    }
    if (!link) {
        returned = nullptr;
    }

    return returned;
}

template<template<typename> class SmartPointer>
jobject convertQObjectSmartPointerToJavaObject_notype(JNIEnv *env, const char *className,
                             const SmartPointer<QObject>& smartPointer)
{
    QObject* qt_object = smartPointer.get();
    if(!qt_object)
        return nullptr;

    jobject object = nullptr;
    QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qt_object);
    {
        // Since QObjects are created in a class based on virtual function calls,
        // if they at some point during their constructor are converted to Java,
        // the Java object will get the wrong class. In order to fix this as well
        // as possible, we replace the java object if it turns out it has previously
        // been created using a different metaObject than the current. This should
        // at least make the brokeness identical to that of C++, and we can't do this
        // better than C++ since we depend on C++ to do it.
        if(link){
            object = link->getJavaObjectLocalRef(env);
            if(!object && !link->createdByJava()){
                QtJambiLinkObjectData *p;
                {
                    auto locker = QtJambiObjectData::readLock();
                    p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
                }
                if (p && p->metaObject() && p->metaObject() != qt_object->metaObject()) {
                    {
                        auto locker = QtJambiObjectData::writeLock();
                        p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                    }
                    if(p)
                        delete p;
                    // It should already be split ownership, but in case it has been changed, we need to make sure the c++
                    // object isn't deleted.
                    link->reset(env);
                    link.clear();
                }
            }
            if(link && !link->isSmartPointer()){
                if(object){
                    bool createdByJava = link->createdByJava();
                    bool is_shell = link->isShell();
                    bool isQThread = link->isQThread();
                    QtJambiShellImpl* shell = nullptr;
                    if(is_shell){
                        const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, env->GetObjectClass(object));
                        Q_ASSERT(infos.size());
                        shell = *reinterpret_cast<QtJambiShellImpl**>( quintptr(qt_object) + infos.at(0).size() );
                    }
                    link->reset(env);
                    link->invalidate(env);
                    link.clear();
                    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, env->GetObjectClass(object));
                    if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                        link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, createdByJava, is_shell, smartPointer, isQThread, *interfaceOffsets);
                    }else{
                        link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, createdByJava, is_shell, smartPointer, isQThread);
                    }
                    if(shell){
                        shell->overrideLink(link);
                    }
                    if (!link) {
                        qCWarning(DebugAPI::internalCategory, "Qt Jambi: Couldn't created wrapper for class %s", className);
                        return nullptr;
                    }
                }else{
                    QtJambiLinkObjectData *p;
                    {
                        auto locker = QtJambiObjectData::readLock();
                        p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
                    }
                    if(p){
                        {
                            auto locker = QtJambiObjectData::writeLock();
                            p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                        }
                        if(p){
                            delete p;
                            link->reset(env);
                            link->invalidate(env);
                            link.clear();
                        }
                    }
                }
            }
        }
    }
    if (!link || !object) {
        const QMetaObject *mo = QtJambiMetaObject::findFirstStaticMetaObject(qt_object->metaObject());

        QByteArray javaClassName(className);

        jclass clazz = nullptr;
        try{
            clazz = resolveClass(env, javaClassName);
        }catch(...){}

        // Search the hierarchy of classes for a class that has been mapped to Java.
        // Prefer the requested class if no other can be found.
        // Only return objects of subclasses of the requested class
        // If the requested class is not in the object's hierarchy, then we prefer
        // the requested class (this means it's basically a proper subclass of the
        // requested class, and thus probably the concrete wrapper, but atleast a
        // more specific version than anything we can find)
        while (mo) {
            QByteArrayView javaName;
            if(const std::type_info* typeId = getTypeByMetaObject(mo)){
                javaName = getJavaName(*typeId);
            }
            if (javaName==javaClassName){
                // Never go further down the hierarchy than the requested class
                break;
            }else if(!javaName.isEmpty()){
                // use the found java class instead
                jclass cls = nullptr;
                try{
                    cls = resolveClass(env, javaName);
                }catch(...){}
                if(cls){
                    javaClassName = javaName.toByteArray();
                    clazz = cls;
                    break;
                }
                javaClassName = javaName.toByteArray();
                break;
            }
            mo = mo->superClass();
        }

        if(!clazz){
            clazz = resolveClass(env, javaClassName);
        }
        if (clazz) {
            if(Java::Runtime::Class::isInterface(env, clazz)){
                javaClassName += "$Impl";
                clazz = resolveClass(env, javaClassName);
            }
        }
        if (clazz) {
            int modifiers = Java::Runtime::Class::getModifiers(env, clazz);
            if(Java::Runtime::Modifier::isAbstract(env, modifiers)){
                javaClassName += "$ConcreteWrapper";
                clazz = resolveClass(env, javaClassName);
            }
        }
        if (clazz) {
            if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
                object = env->NewObject(clazz, constructorId, 0);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
            }
        }

        if (!object)
            return nullptr;

        const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
        bool isQThread = Java::QtCore::QThread::isAssignableFrom(env, clazz);
        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
            link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, false, false, smartPointer, isQThread, *interfaceOffsets);
        }else{
            link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, false, false, smartPointer, isQThread);
        }
        if (!link) {
            qCWarning(DebugAPI::internalCategory, "Qt Jambi: Couldn't created wrapper for class %s", className);
            return nullptr;
        }
    }
    return object;
}

template<template<typename> class SmartPointer>
jobject convertQObjectSmartPointerToJavaObject_notype(JNIEnv *env, jclass clazz,
                             const SmartPointer<QObject>& smartPointer)
{
    QObject* qt_object = smartPointer.get();
    if(!qt_object)
        return nullptr;

    jobject object = nullptr;
    QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qt_object);
    {
        // Since QObjects are created in a class based on virtual function calls,
        // if they at some point during their constructor are converted to Java,
        // the Java object will get the wrong class. In order to fix this as well
        // as possible, we replace the java object if it turns out it has previously
        // been created using a different metaObject than the current. This should
        // at least make the brokeness identical to that of C++, and we can't do this
        // better than C++ since we depend on C++ to do it.
        if(link){
            object = link->getJavaObjectLocalRef(env);
            if(!object && !link->createdByJava()){
                QtJambiLinkObjectData *p;
                {
                    auto locker = QtJambiObjectData::readLock();
                    p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
                }
                if (p && p->metaObject() && p->metaObject() != qt_object->metaObject()) {
                    {
                        auto locker = QtJambiObjectData::writeLock();
                        p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                    }
                    if(p)
                        delete p;
                    // It should already be split ownership, but in case it has been changed, we need to make sure the c++
                    // object isn't deleted.
                    link->reset(env);
                    link.clear();
                }
            }
            if(link && !link->isSmartPointer()){
                if(object){
                    bool createdByJava = link->createdByJava();
                    bool is_shell = link->isShell();
                    bool isQThread = link->isQThread();
                    QtJambiShellImpl* shell = nullptr;
                    if(is_shell){
                        const SuperTypeInfos infos = SuperTypeInfos::fromClass(env, env->GetObjectClass(object));
                        Q_ASSERT(infos.size());
                        shell = *reinterpret_cast<QtJambiShellImpl**>( quintptr(qt_object) + infos.at(0).size() );
                    }
                    link->reset(env);
                    link->invalidate(env);
                    link.clear();
                    const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, env->GetObjectClass(object));
                    if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
                        link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, createdByJava, is_shell, smartPointer, isQThread, *interfaceOffsets);
                    }else{
                        link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, createdByJava, is_shell, smartPointer, isQThread);
                    }
                    if(shell){
                        shell->overrideLink(link);
                    }
                    if (!link) {
                        qCWarning(DebugAPI::internalCategory) << "Qt Jambi: Couldn't created wrapper for class" << QtJambiAPI::getClassNamePrintable(env, clazz);
                        return nullptr;
                    }
                }else{
                    QtJambiLinkObjectData *p;
                    {
                        auto locker = QtJambiObjectData::readLock();
                        p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
                    }
                    if(p){
                        {
                            auto locker = QtJambiObjectData::writeLock();
                            p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                        }
                        if(p){
                            delete p;
                            link->reset(env);
                            link->invalidate(env);
                            link.clear();
                        }
                    }
                }
            }
        }
    }
    if (!link || !object) {
        const QMetaObject *mo = QtJambiMetaObject::findFirstStaticMetaObject(qt_object->metaObject());

        // Search the hierarchy of classes for a class that has been mapped to Java.
        // Prefer the requested class if no other can be found.
        // Only return objects of subclasses of the requested class
        // If the requested class is not in the object's hierarchy, then we prefer
        // the requested class (this means it's basically a proper subclass of the
        // requested class, and thus probably the concrete wrapper, but atleast a
        // more specific version than anything we can find)
        while (mo) {
            jclass _clazz = QtJambiMetaObject::javaClass(env, mo, true);
            if (env->IsSameObject(clazz, _clazz)){
                // Never go further down the hierarchy than the requested class
                break;
            }else if(!_clazz){
                clazz = _clazz;
                break;
            }
            mo = mo->superClass();
        }
        if (clazz) {
            if(Java::Runtime::Class::isInterface(env, clazz)){
                clazz = resolveClass(env, QtJambiAPI::getClassNameJNI(env, clazz)+"$Impl");
            }
        }
        if (clazz) {
            int modifiers = Java::Runtime::Class::getModifiers(env, clazz);
            if(Java::Runtime::Modifier::isAbstract(env, modifiers)){
                clazz = resolveClass(env, QtJambiAPI::getClassNameJNI(env, clazz)+"$ConcreteWrapper");
            }
        }
        if (clazz) {
            if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
                object = env->NewObject(clazz, constructorId, 0);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
            }
        }

        if (!object)
            return nullptr;

        const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
        bool isQThread = Java::QtCore::QThread::isAssignableFrom(env, clazz);
        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
            link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, false, false, smartPointer, isQThread, *interfaceOffsets);
        }else{
            link = QtJambiLink::createLinkForSmartPointerToQObject(env, object, false, false, smartPointer, isQThread);
        }
        if (!link) {
            qCWarning(DebugAPI::internalCategory) << "Qt Jambi: Couldn't created wrapper for class" << QtJambiAPI::getClassNamePrintable(env, clazz);
            return nullptr;
        }
    }
    return object;
}

template<template<typename> class SmartPointer>
jobject convertSmartPointerToJavaInterface(JNIEnv *env, const std::type_info& interfaceType,
                                                    const SmartPointer<char>& smartPointer)
{
    void* qt_object = smartPointer.get();
    if (!qt_object)
        return nullptr;
    bool ok;
    jobject result = convertSmartPointerToJavaObject_impl<SmartPointer>(env, interfaceType, smartPointer, &ok);
    if(ok)
        return result;
    QByteArray className = getJavaName(interfaceType);
    if(!className.isEmpty()){
        return convertSmartPointerToJavaObject_notype<SmartPointer>(env, className, smartPointer);
    }else{
        return nullptr;
    }
}

template<template<typename> class SmartPointer>
jobject convertSmartPointerToJavaObject(JNIEnv *env, const char *className,
                            const SmartPointer<char>& smartPointer)
{
    const std::type_info* typeId = getTypeByJavaName(className);
    if(typeId){
        bool ok;
        jobject result = convertSmartPointerToJavaObject_impl<SmartPointer>(env, *typeId, smartPointer, &ok);
        if(ok)
            return result;
    }
    return convertSmartPointerToJavaObject_notype<SmartPointer>(env, className, smartPointer);
}

jobject convertSmartPointerToJavaObject(JNIEnv *env, jclass clazz,
                                                 const QSharedPointer<char>& smartPointer){
    return convertSmartPointerToJavaObject_notype<QSharedPointer>(env, clazz, smartPointer);
}
jobject convertSmartPointerToJavaInterface(JNIEnv *env, const std::type_info& interfaceType,
                                                    const QSharedPointer<char>& smartPointer){
    return convertSmartPointerToJavaInterface<QSharedPointer>(env, interfaceType, smartPointer);
}

jobject convertSmartPointerToJavaObject(JNIEnv *env, jclass clazz,
                                                 const std::shared_ptr<char>& smartPointer){
    return convertSmartPointerToJavaObject_notype<std::shared_ptr>(env, clazz, smartPointer);
}
jobject convertSmartPointerToJavaInterface(JNIEnv *env, const std::type_info& interfaceType,
                                                    const std::shared_ptr<char>& smartPointer){
    return convertSmartPointerToJavaInterface<std::shared_ptr>(env, interfaceType, smartPointer);
}


jobject convertQObjectToJavaObjectOfTypeId(JNIEnv *env, const QObject *qt_object, const std::type_info& typeId, bool* ok, NativeToJavaConversionMode mode)
{
    if(ok) *ok = true;
    if (!qt_object)
        return nullptr;
    QtJambiTypeEntryPtr typeEntry;
    const std::type_info* typeIdPtr = &typeId;
    if(!typeEntry && typeIdPtr)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId);
    if(!typeEntry)
        typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeid(QObject));
    if(typeEntry){
        jobject result = nullptr;
        const void* ptr = qt_object;
        qintptr offset = 0;
        typeEntry = typeEntry->getFittingTypeEntry(env, ptr, offset);
        if(offset!=0){
            ptr = reinterpret_cast<const char*>(ptr)-offset;
        }
        if(typeEntry->convertToJava(env, ptr, mode, result)){
            return result;
        }else{
            return nullptr;
        }
    }
    if(ok) *ok = false;
    return nullptr;
}

jobject convertQObjectToJavaObjectOfClass(JNIEnv *env, const QObject *const_qt_object, QByteArrayView className, jclass clazz, NativeToJavaConversionMode mode)
{
    if (!const_qt_object)
        return nullptr;
    QObject * qt_object = const_cast<QObject *>(const_qt_object);
    const std::type_info* _typeId = tryGetTypeInfo(RegistryAPI::Private::PolymorphicTypeInfoSupplier<QObject>::value, qt_object);
    if(!_typeId){
        QByteArray java_type;
        if(className.isNull() && clazz){
            java_type = QtJambiAPI::getClassNamePrintable(env, clazz).toUtf8();
        }else{
            java_type = className.toByteArray().replace('/', '.').replace('$', '.');
        }
        if(enabledDanglingPointerCheck()){
            JavaException::raise<Java::QtJambi::QDanglingPointerException>(env, QString::asprintf("Cannot convert dangling pointer %p to object of type %s", qt_object, java_type.constData()) QTJAMBI_STACKTRACEINFO );
        }else{
            qCWarning(DebugAPI::internalCategory, "Trying to convert possible dangling pointer %p to object of type %s", qt_object, java_type.constData());
        }
    }
    QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qt_object);
    {
        // Since QObjects are created in a class based on virtual function calls,
        // if they at some point during their constructor are converted to Java,
        // the Java object will get the wrong class. In order to fix this as well
        // as possible, we replace the java object if it turns out it has previously
        // been created using a different metaObject than the current. This should
        // at least make the brokeness identical to that of C++, and we can't do this
        // better than C++ since we depend on C++ to do it.
        if(link && !link->createdByJava()){
            QtJambiLinkObjectData *p;
            {
                auto locker = QtJambiObjectData::readLock();
                p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
            }
            if (p && p->metaObject() && p->metaObject() != qt_object->metaObject()) {
                {
                    auto locker = QtJambiObjectData::writeLock();
                    p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                }
                if(p)
                    delete p;
                // It should already be split ownership, but in case it has been changed, we need to make sure the c++
                // object isn't deleted.
                link->reset(env);
                link.clear();
            }
        }
    }
    jobject obj = nullptr;
    if(link){
        obj = link->getJavaObjectLocalRef(env);
        if(!obj && link->ownership()==QtJambiLink::Ownership::Split){
            QtJambiLinkObjectData *p;
            {
                auto locker = QtJambiObjectData::readLock();
                p = QtJambiObjectData::userData<QtJambiLinkObjectData>(qt_object);
            }
            if(p){
                {
                    auto locker = QtJambiObjectData::writeLock();
                    p = QtJambiObjectData::setUserData<QtJambiLinkObjectData>(qt_object, nullptr);
                }
                if(p)
                    delete p;
                link->reset(env);
                link->invalidate(env);
                link.clear();
            }
        }
    }
    if (!link || !obj) {
        if(_typeId){
            if(QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, *_typeId)){
                jobject result = nullptr;
                if(typeEntry->convertToJava(env, qt_object, mode, result))
                    return result;
            }
        }
        const QMetaObject *mo = QtJambiMetaObject::findFirstStaticMetaObject(qt_object->metaObject());

        QByteArray java_name;
        if(className.isNull() && clazz){
            java_name = QtJambiAPI::getClassNameJNI(env, clazz);
        }else{
            java_name = className.toByteArray();
        }

        // Search the hierarchy of classes for a class that has been mapped to Java.
        // Prefer the requested class if no other can be found.
        // Only return objects of subclasses of the requested class
        // If the requested class is not in the object's hierarchy, then we prefer
        // the requested class (this means it's basically a proper subclass of the
        // requested class, and thus probably the concrete wrapper, but atleast a
        // more specific version than anything we can find)
        while (mo) {
            QByteArrayView javaName;
            if(const std::type_info* typeId = getTypeByMetaObject(mo)){
                javaName = getJavaName(*typeId);
            }
            if (javaName==java_name){
                // Never go further down the hierarchy than the requested class
                break;
            }else if(!javaName.isEmpty()){
                // use the found java class instead
                jclass cls = nullptr;
                try{
                    cls = resolveClass(env, javaName);
                    JavaException::check(env QTJAMBI_STACKTRACEINFO );
                }catch(...){}
                if(cls){
                    if(!clazz || env->IsAssignableFrom(cls, clazz)){
                        java_name = javaName.toByteArray();
                        clazz = cls;
                        break;
                    }
                }
            }
            mo = mo->superClass();
        }
        if(!java_name.isEmpty()){
            if (!clazz) {
                clazz = resolveClass(env, java_name);
            }
            if (clazz) {
                if(Java::Runtime::Class::isInterface(env, clazz)){
                    java_name += "$Impl";
                    clazz = resolveClass(env, java_name);
                }
            }
            if (clazz) {
                int modifiers = Java::Runtime::Class::getModifiers(env, clazz);
                if(Java::Runtime::Modifier::isAbstract(env, modifiers)){
                    java_name += "$ConcreteWrapper";
                    clazz = resolveClass(env, java_name);
                }
            }
        }
        if (clazz) {
            if(jmethodID constructorId = findInternalPrivateConstructor(env, clazz)){
                obj = env->NewObject(clazz, constructorId, 0);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
                if (!obj){
                    qCWarning(DebugAPI::internalCategory, "Qt Jambi: Couldn't created object of class %s", java_name.constData());
                    return nullptr;
                }
            }
        }else{
            qCWarning(DebugAPI::internalCategory, "Qt Jambi: Couldn't find java class %s", java_name.constData());
            return nullptr;
        }

        const InterfaceOffsetInfo* interfaceOffsets = getInterfaceOffsets(env, clazz);
        bool isQThread = Java::QtCore::QThread::isAssignableFrom(env, clazz);
        if(interfaceOffsets && !interfaceOffsets->offsets.isEmpty()){
            link = QtJambiLink::createLinkForNativeQObject(env, obj, qt_object, isQThread, *interfaceOffsets);
        }else{
            link = QtJambiLink::createLinkForNativeQObject(env, obj, qt_object, isQThread);
        }
        if (!link) {
            qCWarning(DebugAPI::internalCategory, "Qt Jambi: Couldn't created wrapper for class %s", java_name.constData());
            return nullptr;
        }
        if(mode==NativeToJavaConversionMode::CppOwnership)
            link->setCppOwnership(env);
    }
    return obj;
}

template<template<typename> class SmartPointer>
jobject convertQObjectSmartPointerToJavaObject(JNIEnv *env, const std::type_info& typeId,
                             const SmartPointer<QObject>& smartPointer)
{
    bool ok;
    jobject result = convertQObjectSmartPointerToJavaObject_impl<SmartPointer>(env, typeId, smartPointer, &ok);
    if(ok)
        return result;
    QByteArray className = getJavaName(typeId);
    return convertQObjectSmartPointerToJavaObject_notype<SmartPointer>(env, className, smartPointer);
}

jobject QtJambiAPI::convertSmartPointerToJavaObject(JNIEnv *env, const std::type_info& typeId,
                                                    const QSharedPointer<QObject>& smartPointer)
{
    return convertQObjectSmartPointerToJavaObject<QSharedPointer>(env, typeId, smartPointer);
}

jobject QtJambiAPI::convertSmartPointerToJavaObject(JNIEnv *env, const std::type_info& typeId,
                                                    const std::shared_ptr<QObject>& smartPointer)
{
    return convertQObjectSmartPointerToJavaObject<std::shared_ptr>(env, typeId, smartPointer);
}

jobject convertQObjectSmartPointerToJavaObject(JNIEnv *env, jclass clazz,
                                                    const QSharedPointer<QObject>& smartPointer)
{
    return convertQObjectSmartPointerToJavaObject_notype<QSharedPointer>(env, clazz, smartPointer);
}

jobject convertQObjectSmartPointerToJavaObject(JNIEnv *env, jclass clazz,
                                                    const std::shared_ptr<QObject>& smartPointer)
{
    return convertQObjectSmartPointerToJavaObject_notype<std::shared_ptr>(env, clazz, smartPointer);
}

jobject QtJambiAPI::convertSmartPointerToJavaObject(JNIEnv *env, const std::type_info& typeId,
                                                    const QSharedPointer<char>& smartPointer)
{
    bool ok;
    jobject result = convertSmartPointerToJavaObject_impl<QSharedPointer>(env, typeId, smartPointer, &ok);
    if(ok)
        return result;
    const char* java_type_name = getJavaName(typeId);
    if(java_type_name){
        return convertSmartPointerToJavaObject_notype<QSharedPointer>(env, java_type_name, smartPointer);
    }
    return nullptr;
}

jobject QtJambiAPI::convertSmartPointerToJavaObject(JNIEnv *env, const std::type_info& typeId,
                                                    const std::shared_ptr<char>& smartPointer)
{
    bool ok;
    jobject result = convertSmartPointerToJavaObject_impl<std::shared_ptr>(env, typeId, smartPointer, &ok);
    if(ok)
        return result;
    const char* java_type_name = getJavaName(typeId);
    if(java_type_name){
        return convertSmartPointerToJavaObject_notype<std::shared_ptr>(env, java_type_name, smartPointer);
    }
    return nullptr;
}

jobject QtJambiAPI::convertQObjectToJavaObject(JNIEnv *env, const QObject *qt_object, jclass clazz)
{
    if(qt_object){
        const std::type_info* typeId{nullptr};
        try{
            typeId = QtJambiPrivate::CheckPointer<QObject>::trySupplyType(qt_object);
        }catch(...){}
        // check rtti availability:
        if(typeId){
            try{
                if(const QtJambiShellInterface* shell = dynamic_cast<const QtJambiShellInterface*>(qt_object))
                    return QtJambiShellInterface::getJavaObjectLocalRef(env, shell);
            }catch(...){}
        }else{
            QtJambiAPI::checkDanglingPointer(env, qt_object);
        }
        QString className;
        if(clazz){
            className = QtJambiAPI::getClassName(env, clazz).replace(".", "/");
            if(!typeId)
                typeId = getTypeByJavaName(className);
        }else{
            if(!typeId)
                typeId = &typeid(QObject);
        }
        if(typeId){
            bool ok;
            jobject result = convertQObjectToJavaObjectOfTypeId(env, qt_object, *typeId, &ok, NativeToJavaConversionMode::None);
            if(ok)
                return result;
        }
        return convertQObjectToJavaObjectOfClass(env, qt_object, className.toUtf8(), clazz, NativeToJavaConversionMode::None);
    }else{
        return nullptr;
    }
}

jobject QtJambiAPI::convertQObjectToJavaObject(JNIEnv *env, const QObject *qt_object, const std::type_info& typeId)
{
    if(qt_object){
        const std::type_info* typeIdPtr{nullptr};
        try{
            typeIdPtr = QtJambiPrivate::CheckPointer<QObject>::trySupplyType(qt_object);
        }catch(...){}
        // check rtti availability:
        if(typeIdPtr!=nullptr){
            try{
                if(const QtJambiShellInterface* shell = dynamic_cast<const QtJambiShellInterface*>(qt_object))
                    return QtJambiShellInterface::getJavaObjectLocalRef(env, shell);
            }catch(...){}
        }/*else*/{
            QtJambiAPI::checkDanglingPointer(env, qt_object);
        }
        bool ok;
        jobject result = convertQObjectToJavaObjectOfTypeId(env, qt_object, typeId, &ok, NativeToJavaConversionMode::None);
        if(ok)
            return result;
        QByteArrayView className = getJavaName(typeId);
        if(!className.isEmpty())
            return convertQObjectToJavaObjectOfClass(env, qt_object, className, resolveClass(env, className), NativeToJavaConversionMode::None);
        else
            return convertQObjectToJavaObjectOfClass(env, qt_object, className, nullptr, NativeToJavaConversionMode::None);
    }else return nullptr;
}

jobject CoreAPI::convertQObjectToJavaObjectCppOwnership(JNIEnv *env, const QObject *qt_object, const std::type_info& typeId)
{
    bool ok;
    jobject result = convertQObjectToJavaObjectOfTypeId(env, qt_object, typeId, &ok, NativeToJavaConversionMode::CppOwnership);
    if(ok)
        return result;
    QByteArrayView className = getJavaName(typeId);
    if(!className.isEmpty())
        return convertQObjectToJavaObjectOfClass(env, qt_object, className, resolveClass(env, className), NativeToJavaConversionMode::CppOwnership);
    else
        return convertQObjectToJavaObjectOfClass(env, qt_object, className, nullptr, NativeToJavaConversionMode::CppOwnership);
}

#if 0
static QmlAPI::ConvertToVariant fnConvertToVariant = nullptr;

void QmlAPI::setConvertToVariant(ConvertToVariant fct){
    if(!fnConvertToVariant)
        fnConvertToVariant = fct;
}

QVariant CoreAPI::convertVariant(JNIEnv *env, const QObject* context, jobject java_object){
    if(fnConvertToVariant && Java::QtCore::QObject::isInstanceOf(env, java_object)){
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, java_object)){
            QVariant result = fnConvertToVariant(context, link->qobject());
            if(result.isValid()){
                if(isQmlJavaScriptOwnership(link->qobject())){
                    link->setCppOwnership(env);
                }
                return result;
            }
        }
    }
    return QtJambiAPI::convertJavaObjectToQVariant(env, java_object);
}

QMap<int,QVariant> CoreAPI::convertItemData(JNIEnv *env, const QObject* context, jobject java_object){
    QMap<int,QVariant> result = qtjambi_cast<QMap<int, QVariant>>(env, java_object);
    if(fnConvertToVariant){
        for(QMap<int,QVariant>::iterator iter = result.begin(), end = result.end(); iter!=end; ++iter){
            if(::isNativeWrapperMetaType(iter.value().metaType())){
                if(QObject* obj = iter.value().value<QObject*>()){
                    QVariant result = fnConvertToVariant(context, obj);
                    if(result.isValid())
                        iter.value() = result;
                }
            }
        }
    }
    return result;
}

void CoreAPI::manageJSOwnership(JNIEnv *env, const QObject* context, QVariant& variant){
    if(fnConvertToVariant && ::isNativeWrapperMetaType(variant.metaType())){
        if(QObject* obj = variant.value<QObject*>()){
            QVariant result = fnConvertToVariant(context, obj);
            if(result.isValid())
                variant = result;
        }
    }
}
#endif
