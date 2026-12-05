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

bool isClassExtensible(JNIEnv *env, jint hashCode, jclass enumClass){
    QtJambiStorage* storage = getQtJambiStorage();
    {
        QReadLocker locker(storage->lock());
        if(storage->enumClassExtensible().contains(hashCode)){
            return storage->enumClassExtensible()[hashCode];
        }
    }
    bool result = Java::Runtime::Class::isAnnotationPresent(env, enumClass, Java::QtJambi::QtExtensibleEnum::getClass(env));
    QWriteLocker locker(storage->lock());
    storage->enumClassExtensible()[hashCode] = result;
    return storage->enumClassExtensible()[hashCode];
}

jfieldID findValueField(jthrowable& t, JNIEnv *env, jint hashCode, jclass enumClass){
    jfieldID valuesField{nullptr};
    QtJambiStorage* storage = getQtJambiStorage();
    {
        QReadLocker locker(storage->lock());
        valuesField = storage->enumClassValuesFields().value(hashCode, nullptr);
    }
    if(!valuesField){
        QByteArray signature = "[L"+QtJambiAPI::getClassNameJNI(env, enumClass)+";";
        valuesField = resolveField(env, "$VALUES", signature, enumClass, true);
        if(!valuesField){
            if(env->ExceptionCheck()){
                t = env->ExceptionOccurred();
                env->ExceptionClear();
            }
        }
        if(jfieldID enumValuesField = resolveField(env, "ENUM$VALUES", signature, enumClass, true)){
            valuesField = enumValuesField;
        }else if(env->ExceptionCheck()){
            env->ExceptionClear();
        }
        for (int i=0; true; ++i) {
            if(jfieldID enumValuesNField = resolveField(env, qPrintable(QString("ENUM$VALUES_%1").arg(i)), signature, enumClass, true)){
                valuesField = enumValuesNField;
            }else{
                if(env->ExceptionCheck())
                    env->ExceptionClear();
                break;
            }
        }
        if(valuesField){
            QWriteLocker locker(storage->lock());
            storage->enumClassValuesFields()[hashCode] = valuesField;
        }
    }
    return valuesField;
}

jobjectArray extendEnumValues(JNIEnv *env, jclass enumClass, jobjectArray values, int length, jobject newEntry){
    values = Java::Runtime::Arrays::copyOf(env, values, length+1);
    env->SetObjectArrayElement(values, length, newEntry);
    static std::function<void(JNIEnv *, jclass, jobjectArray, jobject)> extendEnumFn = [](JNIEnv *env) -> std::function<void(JNIEnv *, jclass, jobjectArray, jobject)>{
#if defined(Q_OS_ANDROID)
        // this is Android JDK: Enum.valueOf takes the constants from the static Enum.sharedConstantsCache
        // (libcore.util.BasicLruCache, an anonymous subclass computing the entries by values()); evicting it
        // makes valueOf see the extended values. Both are hidden APIs: without access the lookups fail.
        // JNI lookups instead of getDeclaredFields/getDeclaredMethods: evictAll is declared in the superclass.
        jfieldID sharedConstantsCache = env->GetStaticFieldID(Java::Runtime::Enum::getClass(env), "sharedConstantsCache", "Llibcore/util/BasicLruCache;");
        if(env->ExceptionCheck())
            env->ExceptionClear();
        if(sharedConstantsCache){
            if(jobject cache = env->GetStaticObjectField(Java::Runtime::Enum::getClass(env), sharedConstantsCache)){
                jmethodID evictAll = env->GetMethodID(env->GetObjectClass(cache), "evictAll", "()V");
                if(env->ExceptionCheck())
                    env->ExceptionClear();
                if(evictAll){
                    return [cacheWrapper = JObjectWrapper(env, cache), evictAll](JNIEnv *env, jclass, jobjectArray, jobject){
                        env->CallVoidMethod(cacheWrapper.object(env), evictAll);
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    };
                }
            }else if(env->ExceptionCheck()){
                env->ExceptionClear();
            }
        }
#endif
        // this is OpenJDK
        jobject enumConstantsField = Java::QtJambi::ClassAnalyzerUtility::findDeclaredField(env, Java::Runtime::Class::getClass(env), false, env->NewStringUTF("enumConstants"), nullptr);
        jfieldID enumConstants{nullptr};
        if(enumConstantsField){
            enumConstants = env->FromReflectedField(enumConstantsField);
        }
        jobject enumConstantDirectoryField = Java::QtJambi::ClassAnalyzerUtility::findDeclaredField(env, Java::Runtime::Class::getClass(env), false, env->NewStringUTF("enumConstantDirectory"), nullptr);
        jfieldID enumConstantDirectory{nullptr};
        if(enumConstantDirectoryField){
            enumConstantDirectory = env->FromReflectedField(enumConstantDirectoryField);
        }
        if(enumConstants && enumConstantDirectory){
            return [enumConstants, enumConstantDirectory](JNIEnv *env, jclass enumClass, jobjectArray values, jobject newEntry){
                env->SetObjectField(enumClass, enumConstants, values);
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                }
                jobject directory = env->GetObjectField(enumClass, enumConstantDirectory);
                if(env->ExceptionCheck()){
                    env->ExceptionDescribe();
                    env->ExceptionClear();
                }
                if(directory){
                    Java::Runtime::Map::put(env, directory, Java::Runtime::Enum::name(env, newEntry), newEntry);
                }
            };
        }
        // this is openj9 JDK
        jmethodID getEnumVars{nullptr};
        jclass enumVarsClass{nullptr};
        jobject getEnumVarsMethod = Java::QtJambi::ClassAnalyzerUtility::findDeclaredMethod0(env, Java::Runtime::Class::getClass(env), false, env->NewStringUTF("getEnumVars"), nullptr);
        if(getEnumVarsMethod){
            getEnumVars = env->FromReflectedMethod(getEnumVarsMethod);
            enumVarsClass = Java::Runtime::Method::getReturnType(env, getEnumVarsMethod);
        }
        if(getEnumVars && enumVarsClass){
            jobject cachedEnumConstantsField = Java::QtJambi::ClassAnalyzerUtility::findDeclaredField(env, enumVarsClass, false, env->NewStringUTF("cachedEnumConstants"), nullptr);
            jobject cachedEnumConstantDirectoryField = Java::QtJambi::ClassAnalyzerUtility::findDeclaredField(env, enumVarsClass, false, env->NewStringUTF("cachedEnumConstantDirectory"), nullptr);
            if(cachedEnumConstantsField && cachedEnumConstantDirectoryField){
                jfieldID cachedEnumConstants = env->FromReflectedField(cachedEnumConstantsField);
                jfieldID cachedEnumConstantDirectory = env->FromReflectedField(cachedEnumConstantDirectoryField);
                return [getEnumVars, cachedEnumConstants, cachedEnumConstantDirectory](JNIEnv *env, jclass enumClass, jobjectArray values, jobject newEntry){
                    jobject enumVarsObject = env->CallObjectMethod(enumClass, getEnumVars);
                    if(env->ExceptionCheck()){
                        env->ExceptionDescribe();
                        env->ExceptionClear();
                    }
                    if(enumVarsObject){
                        env->SetObjectField(enumVarsObject, cachedEnumConstants, values);
                        if(env->ExceptionCheck()){
                            env->ExceptionDescribe();
                            env->ExceptionClear();
                        }
                        jobject directory = env->GetObjectField(enumVarsObject, cachedEnumConstantDirectory);
                        if(env->ExceptionCheck()){
                            env->ExceptionDescribe();
                            env->ExceptionClear();
                        }
                        if(directory){
                            Java::Runtime::Map::put(env, directory, Java::Runtime::Enum::name(env, newEntry), newEntry);
                        }
                    }
                };
            }
        }
        return [](JNIEnv *, jclass, jobjectArray, jobject){};
    }(env);
    extendEnumFn(env, enumClass, values, newEntry);
    return values;
}

jobject getRejectedEntries(JNIEnv *env, jclass enumClass){
    jobject rejectedEntries = nullptr;
    if(jobject qtRejectedEntries = Java::Runtime::Class::getAnnotation(env, enumClass, Java::QtJambi::QtRejectedEntries::getClass(env))){
        jobjectArray rejectedValues = Java::QtJambi::QtRejectedEntries::value(env, qtRejectedEntries);
        jobject set = Java::Runtime::HashSet::newInstance(env);
        jsize arrayLength = env->GetArrayLength(rejectedValues);
        for(jsize i=0; i<arrayLength; ++i){
            QtJambiAPI::addToJavaCollection(env, set, env->GetObjectArrayElement(rejectedValues, i));
        }
        rejectedEntries = set;
    }
    return rejectedEntries;
}

template<size_t>
struct EnumResolver{
};

template<>
struct EnumResolver<1>{
    constexpr static const char* SIGNATURE = "(Ljava/lang/String;IB)V";
    static jbyte value(JNIEnv *env, jobject entry){
        return Java::QtJambi::QtByteEnumerator::value(env, entry);
    }
};

template<>
struct EnumResolver<2>{
    constexpr static const char* SIGNATURE = "(Ljava/lang/String;IS)V";
    static jshort value(JNIEnv *env, jobject entry){
        return Java::QtJambi::QtShortEnumerator::value(env, entry);
    }
};

template<>
struct EnumResolver<4>{
    constexpr static const char* SIGNATURE = "(Ljava/lang/String;II)V";
    static jint value(JNIEnv *env, jobject entry){
        return Java::QtJambi::QtEnumerator::value(env, entry);
    }
};

template<>
struct EnumResolver<8>{
    constexpr static const char* SIGNATURE = "(Ljava/lang/String;IJ)V";
    static jlong value(JNIEnv *env, jobject entry){
        return Java::QtJambi::QtLongEnumerator::value(env, entry);
    }
};

template<class jtype, template <typename,typename> class Map>
jobject resolveEnum(JNIEnv *env, jint hashCode, jclass enumClass, jtype value, jstring entryName){
    if(Java::Runtime::Enum::isAssignableFrom(env, enumClass)){
        static QHash<jint, Map<jtype,jsize> > cachesByEnum = QHash<jint, Map<jtype,jsize> >();
        jobject object = nullptr;
        jthrowable t = nullptr;
        jfieldID valuesField = findValueField(t, env, hashCode, enumClass);
        if(valuesField){
            jobjectArray values = jobjectArray(env->GetStaticObjectField(enumClass, valuesField));
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
            jsize length = env->GetArrayLength(values);

            if(!cachesByEnum.contains(hashCode)){
                Map<jtype,jsize> indexesByValue;
                jobject rejectedEntries = getRejectedEntries(env, enumClass);
                for(jsize i=0; i<length; ++i){
                    jobject entry = env->GetObjectArrayElement(values, i);
                    if(!rejectedEntries || ![env,rejectedEntries,entry]()->jboolean{
                            jstring entry_name = Java::Runtime::Enum::name(env,entry);
                            return Java::Runtime::Collection::contains(env, rejectedEntries, entry_name);
                        }()){
                        jtype v = EnumResolver<sizeof(jtype)>::value(env,entry);
                        if(!indexesByValue.contains(v))
                            indexesByValue.insert(v, i);
                    }
                }
                cachesByEnum.insert(hashCode, indexesByValue);
            }
            Map<jtype,jsize> &indexesByValue = cachesByEnum[hashCode];
            jsize index = indexesByValue.value(value, -1);
            if(index<0 && isClassExtensible(env, hashCode, enumClass)){
                t = nullptr;
                jmethodID methodId = JavaAPI::resolveMethod(env, "<init>", EnumResolver<sizeof(jtype)>::SIGNATURE, enumClass, false, &t);
                if(t)
                    JavaException(env, t).raise();
                Q_ASSERT(methodId);
                QString className = QtJambiAPI::getClassName(env, enumClass);
                auto idx = className.lastIndexOf('$');
                QString simpleClassName = className;
                if(idx>=0){
                    simpleClassName = simpleClassName.mid(idx+1);
                }
                object = env->NewObject(enumClass, methodId, entryName ? entryName : qtjambi_cast<jstring>(env, QString("Custom%1(%2)").arg(simpleClassName).arg(value)), length, value);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
                values = extendEnumValues(env, enumClass, values, length, object);
                indexesByValue.insert(value, length);
                index = length;
                ++length;
                env->SetStaticObjectField(enumClass, valuesField, values);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
                className = className.replace(".", "$").replace("/", "$");
                QtJambiStorage* storage = getQtJambiStorage();
                QList<EnumSwitchTable> switchTables1;
                QList<EnumSwitchTable> switchTables2;
                {
                    QReadLocker locker(storage->lock());
                    switchTables1 = storage->switchTableFields()[className];
                    switchTables2 = storage->switchTableFields()[QStringLiteral(u"$EnumSwitchMapping$")];
                }
                for(const EnumSwitchTable& st : switchTables1){
                    jintArray array = jintArray(env->GetStaticObjectField(st.clazz, st.field));
                    if(array){
                        array = Java::Runtime::Arrays::copyOfIntArray(env, array, length);
                        /*if(st.isSwitchTable){
                                JIntArrayWrapper wrapper(env, array);
                                wrapper[length] = index + 1;
                            }*/
                        env->SetStaticObjectField(st.clazz, st.field, array);
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }
                }
                for(const EnumSwitchTable& st : switchTables2){
                    jintArray array = jintArray(env->GetStaticObjectField(st.clazz, st.field));
                    if(array && env->GetArrayLength(array)==length-1){
                        array = Java::Runtime::Arrays::copyOfIntArray(env, array, length);
                        env->SetStaticObjectField(st.clazz, st.field, array);
                        JavaException::check(env QTJAMBI_STACKTRACEINFO );
                    }
                }
            }
            if(index>=0 && index<length){
                object = env->GetObjectArrayElement(values, index);
                JavaException::check(env QTJAMBI_STACKTRACEINFO );
            }
        }else if(t){
            JavaException(env, t).raise();
        }
        return object;
    }else{
        return nullptr;
    }
}

jobject resolveLongEnum(JNIEnv *env, jint hashCode, jclass enumClass, jlong value, jstring entryName){
    return resolveEnum<jlong,QMap>(env, hashCode, enumClass, value, entryName);
}

jobject resolveByteEnum(JNIEnv *env, jint hashCode, jclass enumClass, jbyte value, jstring entryName){
    return resolveEnum<jbyte,QHash>(env, hashCode, enumClass, value, entryName);
}

jobject resolveShortEnum(JNIEnv *env, jint hashCode, jclass enumClass, jshort value, jstring entryName){
    return resolveEnum<jshort,QHash>(env, hashCode, enumClass, value, entryName);
}

jobject resolveIntEnum(JNIEnv *env, jint hashCode, jclass enumClass, jint value, jstring entryName){
    return resolveEnum<jint,QHash>(env, hashCode, enumClass, value, entryName);
}

void registerSwitchTableFields(JNIEnv *env, jobject switchTableFields){
    for(int i=0, l = QtJambiAPI::sizeOfJavaCollection(env, switchTableFields); i<l; ++i){
        jobject field = QtJambiAPI::getAtJavaList(env, switchTableFields, i);
        QString name = qtjambi_cast<QString>(env, Java::Runtime::Field::getName(env, field));
        bool table = false;
        bool isEnumSwitchMapping = false;
        if((table = name.startsWith(QStringLiteral(u"$SWITCH_TABLE$")))
            || name.startsWith(QStringLiteral(u"$SwitchMap$"))
            || (isEnumSwitchMapping = name.startsWith(QStringLiteral(u"$EnumSwitchMapping$")))){
            jclass declaringClass = Java::Runtime::Field::getDeclaringClass(env, field);
            declaringClass = getGlobalClassRef(env, declaringClass);
            QtJambiStorage* storage = getQtJambiStorage();
            EnumSwitchTable switchTable{env->FromReflectedField(field), declaringClass, table};
            QString key = isEnumSwitchMapping ? QStringLiteral(u"$EnumSwitchMapping$") : name.mid(table ? 14 : 11);
            QWriteLocker locker(storage->lock());
            storage->switchTableFields()[key] << std::move(switchTable);
        }
    }
}
