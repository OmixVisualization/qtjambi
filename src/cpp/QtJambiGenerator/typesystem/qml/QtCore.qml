/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of QtJambi.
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

import QtJambiGenerator 1.0

TypeSystem{
    packageName: "io.qt.core"
    noPackageInfo: true
    defaultSuperClass: "QtObject"
    qtLibrary: "QtCore"
    module: "qtjambi"
    precompiledHeader: "pch_p.h"
    description: String.raw
`<p>QtJambi base module containing QtCore, QtGui and QtWidgets.</p>
<ul>
<li><a href="https://doc.qt.io/qt/qtcore-index.html"><b>QtCore</b></a> - Core non-graphical classes used by other modules.</li>
<li><a href="https://doc.qt.io/qt/qtgui-index.html"><b>QtGui</b></a> - Base classes for graphical user interface (GUI) components. Includes OpenGL.</li>
<li><a href="https://doc.qt.io/qt/qtwidgets-index.html"><b>QtWidgets</b></a> - Classes to extend Qt GUI with C++ widgets.</li>
</ul>`
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_bool"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_qint8"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_QChar"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_char16_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_qint16"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_qint32"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_qint64"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_char32_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_float"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_double"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QBindable_QVariant"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_bool"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_qint8"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_QChar"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_qint16"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_qint32"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_qint64"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_float"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_double"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_QVariant"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_char32_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyBinding_char16_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_bool"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_qint8"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_qint16"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_qint32"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_char32_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_qint64"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_float"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_double"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_QChar"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_char16_t"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyAlias_QVariant"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyChangeHandler"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPropertyNotifier"
        ppCondition: "QT_VERSION >= QT_VERSION_CHECK(6,2,0)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QOperatingSystemVersionBase"
        ppCondition: "QT_VERSION >= QT_VERSION_CHECK(6, 3, 0) && !((QT_VERSION >= QT_VERSION_CHECK(6, 5, 5) && QT_VERSION < QT_VERSION_CHECK(6, 6, 0)) || QT_VERSION >= QT_VERSION_CHECK(6, 6, 3))"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QFutureWatcher_QVariant"
        ppCondition: "QT_CONFIG(future)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QFuture_QVariant_const_iterator"
        ppCondition: "QT_CONFIG(future)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QFutureInterface_void"
        ppCondition: "QT_CONFIG(future)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QFuture_void"
        ppCondition: "QT_CONFIG(future)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QPromise_void"
        ppCondition: "QT_CONFIG(future)"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QMutexLocker_QRecursiveMutex"
    }
    InjectStaticTypeEntry{
        name: "static_meta_info_impl_QOperatingSystemVersion"
        ppCondition: "(QT_VERSION >= QT_VERSION_CHECK(6, 5, 5) && QT_VERSION < QT_VERSION_CHECK(6, 6, 0)) || QT_VERSION >= QT_VERSION_CHECK(6, 6, 3)"
    }

    InjectCode{
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: String.raw`@QtUninvokable private static native void initializeCurrentThread();`}
    }

    InjectCode{
        target: CodeClass.Java
        position: Position.End
        Text{content: String.raw`
QLogging.initialize();
initializeCurrentThread();`}
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: "final static Class<?> TreeRowInterfaceClass = null;"}
        until: 6.9
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: "final static Class<?> TreeRowInterfaceClass = io.qt.core.QRangeModel.TreeRowInterface.class;"}
        since: [6,10]
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: String.raw
`final static Class<?> QSpanClass = null;
final static Class<?> QConstSpanClass = null;`
        }
        until: 6.6
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: String.raw
`final static Class<?> QSpanClass = io.qt.core.QSpan.class;
final static Class<?> QConstSpanClass = io.qt.core.QConstSpan.class;`
        }
        since: 6.7
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.PackageInitializer
        position: Position.Beginning
        Text{content: String.raw
`final static Properties properties = new Properties();

@QtUninvokable private static native void shutdown();`
        }
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.Java
        position: Position.Position1
        Text{content: "Thread shutdownHook = null;"}
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.Java
        position: Position.Position2
        Text{content: String.raw
`if(!Boolean.getBoolean("io.qt.no-library-shutdown-hook")) {
    shutdownHook = RetroHelper.newShutdownThread(QtJambi_LibraryUtilities::shutdown, "QtJambi_LibraryShutdown");
    shutdownHook.setContextClassLoader(null);
    Runtime.getRuntime().addShutdownHook(shutdownHook);
}
LibraryUtility.loadQtJambiLibrary();`
        }
    }

    InjectCode{
        packageName: "io.qt.internal"
        target: CodeClass.Java
        position: Position.Position4
        Text{content: String.raw
`if(shutdownHook!=null)
    Runtime.getRuntime().removeShutdownHook(shutdownHook);
LibraryUtility.clear();`
        }
    }

    InjectCode{
        target: CodeClass.ModuleInfo
        position: Position.End
        Text{content: String.raw
`requires java.logging;
requires java.xml;
requires java.prefs;
opens io.qt.internal to qtjambi.autotests;
exports io.qt.internal to qtjambi.deployer, qtjambi.generator, qtjambi.autotests;
exports io.qt;`
            }
    }

    CodeTemplate{
        name: "core.unclonable"
        Text{content: String.raw`
            /**
             * Operation not supported
             */
            @QtUninvokable
            @Override
            @Deprecated(forRemoval=false)
            public %TYPE clone() throws QNoImplementationException {
                throw new QNoImplementationException();
            }
            `
            }
    }

    CodeTemplate{
        name: "core.consumer.function"
        Text{content: String.raw`
std::function<void(%TYPE)> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)](%TYPE value){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::Runtime::Consumer::accept(env, wrapper.object(env), qtjambi_cast<jobject>(env, std::move(value)));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        };
}`
            }
    }

    CodeTemplate{
        name: "core.non-nullable.consumer.function"
        Text{content: String.raw`
            Q_ASSERT(%in);
            auto %out = [wrapper = JObjectWrapper(%env, %in)](%TYPE value){
                            if(JniEnvironment env{200}){
                                QTJAMBI_TRY{
                                    Java::Runtime::Consumer::accept(env, wrapper.object(env), qtjambi_cast<jobject>(env, std::move(value)));
                                }QTJAMBI_CATCH(const JavaException& exn){
                                    exn.report(env);
                                }QTJAMBI_TRY_END
                            }
                        };`}
    }

    CodeTemplate{
        name: "core.bicomsumer.function"
        Text{content: String.raw`
std::function<void(%TYPE1,%TYPE2)> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)](%TYPE1 value1, %TYPE2 value2){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::Runtime::BiConsumer::accept(env, wrapper.object(env), qtjambi_cast<jobject>(env, std::move(value1)), qtjambi_cast<jobject>(env, std::move(value2)));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        };
}`
            }
    }

    CodeTemplate{
        name: "core.runnable.function"
        Text{content: String.raw`
std::function<void()> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)](){
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    Java::Runtime::Runnable::run(env, wrapper.object(env));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
        };
}`
        }
    }

    CodeTemplate{
        name: "core.monofunction.function"
        Text{content: String.raw`
std::function<%RTYPE(%ATYPE)> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)](%ATYPE value) -> %RTYPE {
            %TYPE result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    result = qtjambi_cast<%RTYPE>(env, Java::Runtime::Function::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, value)));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
}`
        }
    }

    CodeTemplate{
        name: "core.bifunction.function"
        Text{content: String.raw`
std::function<%RTYPE(%ATYPE1,%ATYPE2)> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)](%ATYPE1 value1, %ATYPE2 value2) -> %RTYPE {
            %TYPE result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    result = qtjambi_cast<%RTYPE>(env, Java::Runtime::BiFunction::apply(env, wrapper.object(env), qtjambi_cast<jobject>(env, value1), qtjambi_cast<jobject>(env, value2)));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
}`
        }
    }

    CodeTemplate{
        name: "core.supplier.function"
        Text{content: String.raw
`std::function<%TYPE()> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)]() -> %TYPE {
            %TYPE result{};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    jobject value = Java::Runtime::Supplier::get(env, wrapper.object(env));
                    result = qtjambi_cast<%TYPE>(env, value);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
}`
        }
    }

    CodeTemplate{
        name: "core.boolsupplier.function"
        Text{content: String.raw
`std::function<bool()> %out;
if(%in){
    %out = [wrapper = JObjectWrapper(%env, %in)]() -> bool {
            bool result{false};
            if(JniEnvironment env{200}){
                QTJAMBI_TRY{
                    result = Java::Runtime::BooleanSupplier::getAsBoolean(env, wrapper.object(env));
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }
            return result;
        };
}`
        }
    }

    CodeTemplate{
        name: "core.self_iterator"
        Text{content: String.raw
`@Override
@QtUninvokable
public final java.util.@NonNull Iterator<%ELEMENT_TYPE> iterator() {
    return this;
}`
        }
    }

    CodeTemplate{
        name: "core.to_iterator"
        Text{content: String.raw
`@Override
@QtUninvokable
public final %ITERATOR_TYPE iterator() {
    return new %ITERATOR_TYPE(this);
}`
        }
    }

    Rejection{
        className: "QScopedPropertyUpdateGroup"
        since: 6.6
    }

    Rejection{
        className: "QHashHeterogeneousSearch"
        since: 6.8
    }

    PrimitiveType{
        name: "bool"
        javaName: "boolean"
        jniName: "jboolean"
    }

    PrimitiveType{
        name: "double"
        jniName: "jdouble"
    }

    PrimitiveType{
        name: "float"
        jniName: "jfloat"
    }

    PrimitiveType{
        name: "qfloat16"
        javaName: "float"
        jniName: "jfloat"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qreal"
        javaName: "double"
        jniName: "jdouble"
    }

    PrimitiveType{
        name: "__int64"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned __int64"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qulonglong"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qlonglong"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qint64"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "quint64"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "size_t"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned long long"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "long long"
        javaName: "long"
        jniName: "jlong"
    }

    PrimitiveType{
        name: "quintptr"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qintptr"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qsizetype"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "short"
        javaName: "char"
        jniName: "jchar"
        preferredConversion: false
        preferredJavaType: false
    }

    PrimitiveType{
        name: "short"
        javaName: "short"
        jniName: "jshort"
    }

    PrimitiveType{
        name: "uint16_t"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "signed short"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "ushort"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qint16"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "quint16"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned short"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned short int"
        javaName: "short"
        jniName: "jshort"
        preferredConversion: false
    }

    PrimitiveType{
        name: "char"
        javaName: "byte"
        jniName: "jbyte"
    }

    PrimitiveType{
        name: "signed char"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned char"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "schar"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "uchar"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qint8"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "quint8"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "std::byte"
        javaName: "byte"
        jniName: "jbyte"
        preferredConversion: false
    }

    PrimitiveType{
        name: "int"
        jniName: "jint"
    }

    PrimitiveType{
        name: "signed int"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "uint"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "ulong"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned int"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "signed long"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "long"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "unsigned long"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "qint32"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "quint32"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "uint32_t"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "WId"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "QSocketDescriptor"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    PrimitiveType{
        name: "QBool"
        javaName: "boolean"
        jniName: "jboolean"
        preferredConversion: false
    }

    PrimitiveType{
        name: "char16_t"
        javaName: "char"
        jniName: "jchar"
        preferredConversion: false
    }

    PrimitiveType{
        name: "char32_t"
        javaName: "int"
        jniName: "jint"
        preferredConversion: false
    }

    PrimitiveType{
        name: "jclass"
        javaName: "java.lang.Class"
        jniName: "jobject"
        preferredConversion: false
    }

    PrimitiveType{
        name: "jthrowable"
        javaName: "java.lang.Throwable"
        jniName: "jthrowable"
        preferredConversion: false
    }

    PrimitiveType{
        name: "jobject"
        javaName: "java.lang.Object"
        jniName: "jobject"
        preferredConversion: false
    }

    PrimitiveType{
        name: "jstring"
        javaName: "java.lang.String"
        jniName: "jstring"
        preferredConversion: false
    }

    PrimitiveType{
        name: "_jobject"
        javaName: "java.lang.Object"
        jniName: "jobject"
        preferredConversion: false
    }

    PrimitiveType{
        name: "_jstring"
        javaName: "java.lang.String"
        jniName: "jstring"
        preferredConversion: false
    }

    PrimitiveType{
        name: "std::nullptr_t"
        javaName: "java.lang.Void"
        jniName: "jobject"
        preferredConversion: false
    }

    PrimitiveType{
        name: "size_t"
        javaName: "long"
        jniName: "jlong"
        preferredConversion: false
    }

    TypeTemplate{
        name: "Stream"
        ModifyFunction{
            signature: "operator<<(float)"
            rename: "append"
            Delegate{
                name: "writeFloat"
            }
        }
        ModifyFunction{
            signature: "operator<<(double)"
            rename: "append"
            Delegate{
                name: "writeDouble"
            }
        }
        ModifyFunction{
            signature: "operator>>(float&)"
            Rename{
                to: "readFloat"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "float"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
Q_UNUSED(__qt_return_value)
%out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "float %out = 0.f;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(double&)"
            Rename{
                to: "readDouble"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "double"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
Q_UNUSED(__qt_return_value)
%out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "double %out = 0.0;"}
                }
            }
        }
    }

    GlobalFunction{
        signature: "operator==<T>(QFuture<T>,QFuture<T>)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qRegisterMetaType<T>(const char*)"
        remove: RemoveFlag.All
    }

    Rejection{
        className: "QSequentialConstIterator"
    }

    Rejection{
        className: "QAtomicScopedValueRollback"
    }

    Rejection{
        className: "QStaticLatin1StringMatcher"
    }

    Rejection{
        className: "QIntegerForSize"
    }

    Rejection{
        className: ""
        fieldName: "qConstOverload"
    }

    Rejection{
        className: ""
        fieldName: "qNonConstOverload"
    }

    Rejection{
        className: ""
        fieldName: "qOverload"
    }

    Rejection{
        className: ""
        fieldName: "qt_incomplete_metaTypeArray"
    }

    Rejection{
        className: ""
        fieldName: "qt_metaTypeArray"
    }

    Rejection{
        className: ""
        fieldName: "static_assert"
    }

    Rejection{
        className: ""
        enumName: "QtJambiNativeID"
    }

    Rejection{
        className: "function_ref"
    }

    Rejection{
        className: "QJniEnvironment"
    }

    Rejection{
        className: "QJniObject"
    }

    Rejection{
        className: "JNIInvokeInterface_"
    }

    Rejection{
        className: "ProcessOpenModeResult"
    }

    Rejection{
        className: "QAtomicOpsSupport"
    }

    Rejection{
        className: "JavaVM_"
    }

    Rejection{
        className: "qt_clang_builtin_available_os_version_data"
    }

    Rejection{
        className: "_jthrowable"
    }

    Rejection{
        className: "_jstring"
    }

    Rejection{
        className: "_jshortArray"
    }

    Rejection{
        className: "_jobjectArray"
    }

    Rejection{
        className: "_jobject"
    }

    Rejection{
        className: "_jlongArray"
    }

    Rejection{
        className: "_jintArray"
    }

    Rejection{
        className: "_jfloatArray"
    }

    Rejection{
        className: "_jdoubleArray"
    }

    Rejection{
        className: "_jclass"
    }

    Rejection{
        className: "_jcharArray"
    }

    Rejection{
        className: "_jbyteArray"
    }

    Rejection{
        className: "_jbooleanArray"
    }

    Rejection{
        className: "_jarray"
    }

    Rejection{
        className: "QArgumentType"
    }

    Rejection{
        className: "QMetaObjectPrivate"
    }

    Rejection{
        className: "QStringView"
    }

    Rejection{
        className: "QMatrix"
    }

    Rejection{
        className: "QArrayData"
    }

    Rejection{
        className: "QTypedArrayData"
    }

    Rejection{
        className: "QArrayDataOps"
    }

    Rejection{
        className: "QArrayDataPointer"
    }

    Rejection{
        className: "QArrayDataPointerRef"
    }

    Rejection{
        className: "QStaticArrayData"
    }

    Rejection{
        className: "QStaticByteArrayData"
    }

    Rejection{
        className: "QStaticByteArrayMatcher"
    }

    Rejection{
        className: "QStaticByteArrayMatcherBase"
    }

    Rejection{
        className: "QStaticStringData"
    }

    Rejection{
        className: "QStringBuilderBase"
    }

    Rejection{
        className: "QStringBuilderCommon"
    }

    Rejection{
        className: "QStringDataPtr"
    }

    Rejection{
        className: "QKeyValueIterator"
    }

    Rejection{
        className: "QAtomicAdditiveType"
    }

    Rejection{
        className: "QBasicAtomicInteger"
    }

    Rejection{
        className: "QBigEndianStorageType"
    }

    Rejection{
        className: "QFileSystemEntry"
    }

    Rejection{
        className: "QFileSystemMetaData"
    }

    Rejection{
        className: "QMapDataBase"
    }

    Rejection{
        className: "QAnyStringView"
    }

    Rejection{
        className: "QUtf8StringView"
    }

    Rejection{
        className: "QMapNodeBase"
    }

    Rejection{
        className: "QPalette::Data"
    }

    Rejection{
        className: "QFactoryLoader"
        functionName: "library"
    }

    Rejection{
        className: "Qt::has_qt_compare_three_way"
    }

    Rejection{
        className: "QTypedArrayAllocationResult"
    }

    Rejection{
        className: "QMultiHash::const_iterator"
    }
    Rejection{
        className: "QMultiHash::iterator"
    }

    Rejection{
        className: "QMultiMap::const_iterator"
    }
    Rejection{
        className: "QMultiMap::iterator"
    }

    Rejection{
        className: "QHash::const_iterator"
    }
    Rejection{
        className: "QHash::iterator"
    }

    Rejection{
        className: "QSet::const_iterator"
    }
    Rejection{
        className: "QSet::iterator"
    }

    Rejection{
        className: "QMap::const_iterator"
    }
    Rejection{
        className: "QMap::iterator"
    }

    Rejection{
        className: "QList::const_iterator"
    }
    Rejection{
        className: "QList::iterator"
    }

    Rejection{
        className: "QList::MemoryLayout"
    }

    Rejection{
        className: "QList"
        enumName: "MemoryLayout"
    }

    Rejection{
        className: "QList"
        functionName: "empty"
    }

    Rejection{
        className: "QList"
        functionName: "front"
    }

    Rejection{
        className: "QList"
        functionName: "pop_back"
    }

    Rejection{
        className: "QList"
        functionName: "pop_front"
    }

    Rejection{
        className: "QList"
        functionName: "push_back"
    }

    Rejection{
        className: "QList"
        functionName: "push_front"
    }

    Rejection{
        className: "QList"
        functionName: "back"
    }

    Rejection{
        className: "QList"
        functionName: "shrink_to_fit"
    }

    Rejection{
        className: "QQueue"
        functionName: "empty"
    }

    Rejection{
        className: "QQueue"
        functionName: "front"
    }

    Rejection{
        className: "QQueue"
        functionName: "pop_back"
    }

    Rejection{
        className: "QQueue"
        functionName: "pop_front"
    }

    Rejection{
        className: "QQueue"
        functionName: "push_back"
    }

    Rejection{
        className: "QQueue"
        functionName: "push_front"
    }

    Rejection{
        className: "QQueue"
        functionName: "back"
    }

    Rejection{
        className: "QQueue"
        functionName: "shrink_to_fit"
    }

    Rejection{
        className: "QCborNegativeInteger"
    }

    Rejection{
        className: "QSet"
        functionName: "empty"
    }

    Rejection{
        className: "QHash::key_iterator"
    }

    Rejection{
        className: "QHash::TryEmplaceResult"
    }

    Rejection{
        className: "QHash"
        functionName: "empty"
    }

    Rejection{
        className: "QObjectPrivate"
    }

    Rejection{
        className: "QAbstractItemModelPrivate"
    }

    Rejection{
        className: "FILE"
    }

    Rejection{
        className: "QMap::key_iterator"
    }

    Rejection{
        className: "QMap"
        functionName: "empty"
    }

    Rejection{
        className: "QSpecialInteger"
    }

    Rejection{
        className: "QScopeGuard"
    }

    Rejection{
        className: ""
        enumName: "QCborNegativeInteger"
    }

    Rejection{
        className: "QListSpecialMethods"
    }

    Rejection{
        className: "QLittleEndianStorageType"
    }

    Rejection{
        className: "QMetaTypeIdQObject"
    }

    Rejection{
        className: "QGenericAtomicOps"
    }

    Rejection{
        className: "QVector::AlignmentDummy"
    }

    Rejection{
        className: "QVector"
        functionName: "back"
    }

    Rejection{
        className: "QVector"
        functionName: "empty"
    }

    Rejection{
        className: "QVector"
        functionName: "front"
    }

    Rejection{
        className: "QVector"
        functionName: "push_back"
    }

    Rejection{
        className: "QVector"
        functionName: "push_front"
    }

    Rejection{
        className: "QVector"
        functionName: "pop_back"
    }

    Rejection{
        className: "QVector"
        functionName: "pop_front"
    }

    Rejection{
        className: "QVector"
        functionName: "freeData"
    }

    Rejection{
        className: "QVector"
        functionName: "shrink_to_fit"
    }

    Rejection{
        className: "QStack"
        functionName: "back"
    }

    Rejection{
        className: "QStack"
        functionName: "empty"
    }

    Rejection{
        className: "QStack"
        functionName: "front"
    }

    Rejection{
        className: "QStack"
        functionName: "push_back"
    }

    Rejection{
        className: "QStack"
        functionName: "push_front"
    }

    Rejection{
        className: "QStack"
        functionName: "pop_back"
    }

    Rejection{
        className: "QStack"
        functionName: "pop_front"
    }

    Rejection{
        className: "QStack"
        functionName: "shrink_to_fit"
    }

    Rejection{
        className: "QAbstractAnimationPrivate"
    }

    Rejection{
        className: "QAbstractButtonPrivate"
    }

    Rejection{
        className: "QAbstractEventDispatcherPrivate"
    }

    Rejection{
        className: "*"
        functionName: "d_func"
    }

    Rejection{
        className: "*"
        functionName: "data_ptr"
    }

    Rejection{
        className: "*"
        fieldName: "d_ptr"
    }

    Rejection{
        className: "*"
        fieldName: "d"
    }

    Rejection{
        className: "*"
        fieldName: "m_reserved"
    }

    Rejection{
        className: "*"
        functionName: "qt_getEnumMetaObject"
    }

    Rejection{
        className: "*"
        functionName: "qt_getEnumName"
    }

    Rejection{
        className: "*"
        functionName: "operator typename *"
    }

    Rejection{
        className: "*"
        functionName: "operator QVariant"
    }

    Rejection{
        className: "*"
        functionName: "operator_cast_QVariant"
    }

    Rejection{
        className: "QVector"
        functionName: "operator="
    }

    Rejection{
        className: "QStack"
        functionName: "operator="
    }

    Rejection{
        className: "QMap"
        functionName: "operator="
    }

    Rejection{
        className: "QMap"
        functionName: "operator[]"
    }

    Rejection{
        className: "QHash"
        functionName: "operator="
    }

    Rejection{
        className: "QHash"
        functionName: "operator[]"
    }

    Rejection{
        className: "QHash"
        functionName: "load_factor"
    }

    Rejection{
        className: "QHash"
        functionName: "max_load_factor"
    }

    Rejection{
        className: "QHash"
        functionName: "bucket_count"
    }

    Rejection{
        className: "QHash"
        functionName: "max_bucket_count"
    }

    Rejection{
        className: "QMultiMap"
        functionName: "constFind"
    }

    Rejection{
        className: "QMultiMap"
        functionName: "operator[]"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "operator="
    }

    Rejection{
        className: "QMultiHash"
        functionName: "operator[]"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "constFind"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "load_factor"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "max_load_factor"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "bucket_count"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "max_bucket_count"
    }

    Rejection{
        className: "QMultiHash"
        functionName: "equal_range"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForTestModule"
    }

    Rejection{
        className: "QTextCodecPlugin"
        functionName: "create(const QString &)"
    }

    Rejection{
        className: "QTextCodecPlugin"
        functionName: "keys()const"
    }

    Rejection{
        className: "*"
        enumName: "__codecvt_result"
    }

    Rejection{
        className: "*"
        enumName: "enum_1"
    }

    Rejection{
        className: "*"
        enumName: "enum_2"
    }

    Rejection{
        className: "*"
        enumName: "enum_3"
    }

    Rejection{
        className: "*"
        enumName: "enum_4"
    }

    Rejection{
        className: "*"
        enumName: "enum_5"
    }

    Rejection{
        className: "*"
        enumName: "enum_6"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForDBusModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForSqlModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForOpenGLModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForXmlModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForXmlPatternsModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForActiveQtModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForCoreModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForQt3SupportLightModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForQt3SupportModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForNetworkModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForSvgModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForGuiModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForScriptModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForHelpModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForScriptToolsModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForMultimediaModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForOpenVGModule"
    }

    Rejection{
        className: ""
        enumName: "QtValidLicenseForDeclarativeModule"
    }

    Rejection{
        className: ""
        functionName: "qJsonFromRawLibraryMetaData"
    }

    Rejection{
        className: "*"
        functionName: "qRegisterAnimationInterpolator"
    }

    Rejection{
        className: "QLocalePrivate"
    }

    Rejection{
        className: "*"
        functionName: "Q_STATIC_ASSERT"
    }

    Rejection{
        className: "QLoggingCategoryMacroHolder"
        since: [6, 3]
    }

    Rejection{
        className: "QVLABase"
        since: [6, 3]
    }

    Rejection{
        className: "QVLABaseBase"
        since: [6, 3]
    }

    Rejection{
        className: "QVLAStorage"
        since: [6, 3]
    }

    Rejection{
        className: "QEnableSharedFromThis"
    }

    Rejection{
        className: "QGenericArgument"
    }

    Rejection{
        className: "QGenericReturnArgument"
    }

    Rejection{
        className: "QWeakPointer"
    }

    Rejection{
        className: "QMdi"
    }

    Rejection{
        className: "stdext"
    }

    Rejection{
        className: "QAlgorithmsPrivate"
    }

    Rejection{
        className: "QAtomic"
    }

    Rejection{
        className: "QAtomicInteger"
    }

    Rejection{
        className: "QAtomicPointer"
    }

    Rejection{
        className: "QAtomicInt"
    }

    Rejection{
        className: "QBasicAtomicInt"
    }

    Rejection{
        className: "QBasicAtomic"
    }

    Rejection{
        className: "QBasicAtomicPointer"
    }

    Rejection{
        className: "QScopedPointer"
    }

    Rejection{
        className: "QScopedArrayPointer"
    }

    Rejection{
        className: "QScopedPointerObjectDeleteLater"
    }

    Rejection{
        className: "QScopedPointerArrayDeleter"
    }

    Rejection{
        className: "QScopedPointerDeleter"
    }

    Rejection{
        className: "QScopedPointerPodDeleter"
    }

    Rejection{
        className: "QScopedPointerSharedDeleter"
    }

    Rejection{
        className: "QScopedSharedPointer"
    }

    Rejection{
        className: "QScopedValueRollback"
    }

    Rejection{
        className: "QCustomScopedPointer"
    }

    Rejection{
        className: "QStringBuilder"
    }

    Rejection{
        className: "QOverload"
    }

    Rejection{
        className: "QNonConstOverload"
    }

    Rejection{
        className: "QConstOverload"
    }

    Rejection{
        className: "Null"
    }

    Rejection{
        className: "std::filesystem::path"
    }

    Rejection{
        className: "std::u32string"
    }

    Rejection{
        className: "std::wstring"
    }

    Rejection{
        className: "std::u32string_view"
    }

    Rejection{
        className: "std::wstring_view"
    }

    Rejection{
        className: "QPropertyBindingPrivate"
    }

    Rejection{
        className: "QAbstractConcatenable"
    }

    Rejection{
        className: "QCache"
    }

    Rejection{
        className: "QContiguousCache"
    }

    Rejection{
        className: "QContiguousCacheData"
    }

    Rejection{
        className: "QContiguousCacheTypedData"
    }

    Rejection{
        className: "QNoDebug"
    }

    Rejection{
        className: "QExplicitlySharedDataPointer"
    }

    Rejection{
        className: "QFlag"
    }

    Rejection{
        className: "QFlags"
    }

    Rejection{
        className: "QForeachContainer"
    }

    Rejection{
        className: "QForeachContainerBase"
    }

    Rejection{
        className: "QGlobalStatic"
    }

    Rejection{
        className: "QHashData"
    }

    Rejection{
        className: "QHashDummyNode"
    }

    Rejection{
        className: "QHashIterator"
    }

    Rejection{
        className: "QHashNode"
    }

    Rejection{
        className: "QInternal"
    }

    Rejection{
        className: "QIncompatibleFlag"
    }

    Rejection{
        className: "QLinkedListData"
    }

    Rejection{
        className: "QLinkedListIterator"
    }

    Rejection{
        className: "QLinkedListNode"
    }

    Rejection{
        className: "QListData"
    }

    Rejection{
        className: "QListIterator"
    }

    Rejection{
        className: "QMapNode"
    }

    Rejection{
        className: "QMapPayloadNode"
    }

    Rejection{
        className: "QMapData"
    }

    Rejection{
        className: "QMapIterator"
    }

    Rejection{
        className: "QMetaTypeId"
    }

    Rejection{
        className: "QMutableHashIterator"
    }

    Rejection{
        className: "QMutableLinkedListIterator"
    }

    Rejection{
        className: "QMutableListIterator"
    }

    Rejection{
        className: "QMutableMapIterator"
    }

    Rejection{
        className: "QMutableVectorIterator"
    }

    Rejection{
        className: "QNoImplicitBoolCast"
    }

    Rejection{
        className: "QObjectData"
    }

    Rejection{
        className: "QObjectUserData"
    }

    Rejection{
        className: "QPointer"
    }

    Rejection{
        className: "QSetIterator"
    }

    Rejection{
        className: "QSharedData"
    }

    Rejection{
        className: "QSharedDataPointer"
    }

    Rejection{
        className: "QTextStreamFunction"
    }

    Rejection{
        className: "QTSMFI"
    }

    Rejection{
        className: "QTSMFC"
    }

    Rejection{
        className: "QtCleanUpFunction"
    }

    Rejection{
        className: "qInternalCallback"
    }

    Rejection{
        className: "QtStartUpFunction"
    }

    Rejection{
        className: "QtPluginInstanceFunction"
    }

    Rejection{
        className: "QtPluginMetaDataFunction"
    }

    Rejection{
        className: "QThreadStorageData"
    }

    Rejection{
        className: "QTypeInfo"
    }

    Rejection{
        className: "QTypeInfoQuery"
    }

    Rejection{
        className: "QTypeInfoMerger"
    }

    Rejection{
        className: "QTypeInfo"
        enumName: "enum_1"
    }

    Rejection{
        className: "QTypeInfo"
        enumName: "enum_2"
    }

    Rejection{
        className: "QArrayData"
        enumName: "AllocationOption"
    }

    Rejection{
        className: "QVFbKeyData"
    }

    Rejection{
        className: "QVariantComparisonHelper"
    }

    Rejection{
        className: "QVectorData"
    }

    Rejection{
        className: "QVectorIterator"
    }

    Rejection{
        className: "QVectorTypedData"
    }

    Rejection{
        className: "qGreater"
    }

    Rejection{
        className: "qLess"
    }

    Rejection{
        className: "std"
    }

    Rejection{
        className: "QIntForType"
    }

    Rejection{
        className: "QList::Node"
    }

    Rejection{
        className: "QList::Data"
    }

    Rejection{
        className: "QMetaTypeId2"
    }

    Rejection{
        className: "QMutableSetIterator"
    }

    Rejection{
        className: "QSubString"
    }

    Rejection{
        className: "QUintForType"
    }

    Rejection{
        className: "QLatin1StringMatcher"
    }

    Rejection{
        className: "StringBuilder"
    }

    Rejection{
        className: "QConcatenable"
    }

    Rejection{
        className: "QLatin1Literal"
    }

    Rejection{
        className: "QIntegerForSizeof"
    }

    Rejection{
        className: "QMetaMethod::Data"
    }

    Rejection{
        className: "QGlobalStaticDeleter"
    }

    Rejection{
        className: "QVarLengthArray"
    }

    Rejection{
        className: "_Revbidit"
    }

    Rejection{
        className: "_complex"
    }

    Rejection{
        className: "_exception"
    }

    Rejection{
        className: "_iobuf"
    }

    Rejection{
        className: "_stat"
    }

    Rejection{
        className: "_wfinddata_t"
    }

    Rejection{
        className: "exception"
    }

    Rejection{
        className: "istreambuf_iterator"
    }

    Rejection{
        className: "ostreambuf_iterator"
    }

    Rejection{
        className: "reverse_bidirectional_iterator"
    }

    Rejection{
        className: "reverse_iterator"
    }

    Rejection{
        className: "stat"
    }

    Rejection{
        className: "tm"
    }

    Rejection{
        className: "_IO_FILE"
    }

    Rejection{
        className: "_IO_marker"
    }

    Rejection{
        className: "__exception"
    }

    Rejection{
        className: "drand48_data"
    }

    Rejection{
        className: "random_data"
    }

    Rejection{
        className: "timespec"
    }

    Rejection{
        className: "timeval"
    }

    Rejection{
        className: "QJsonPrivate::Data"
    }

    Rejection{
        className: "QByteArrayDataPtr"
    }

    Rejection{
        className: "Data::AllocationOptions"
    }

    Rejection{
        className: "QJsonValuePtr"
    }

    Rejection{
        className: "QJsonValueRefPtr"
    }

    Rejection{
        className: "QMimeTypePrivate"
    }

    Rejection{
        className: "QCalendar::SystemId"
        since: [6, 2]
    }

    Rejection{
        className: "QHash"
        functionName: "equal_range"
    }

    Rejection{
        className: "QMap"
        functionName: "equal_range"
    }

    Rejection{
        className: "QFile"
        functionName: "setDecodingFunction"
    }

    Rejection{
        className: "QFile"
        functionName: "setEncodingFunction"
    }

    Rejection{
        className: "QPluginParsedMetaData"
        functionName: "parse"
        since: [6, 3]
    }

    Rejection{
        className: "QPluginParsedMetaData"
        functionName: "value"
        since: [6, 3]
    }

    Rejection{
        className: "QCborContainerPrivate"
    }

    Rejection{
        className: "QMessageLogger"
    }

    Rejection{
        className: "QFSFileEnginePrivate"
    }

    Rejection{
        className: "QSharedPointer"
    }

    Rejection{
        className: "QWeakPointer"
    }

    Rejection{
        className: "QModelRoleData"
        functionName: "setData"
    }

    Rejection{
        className: "QAtomicOps"
    }

    Rejection{
        className: "QAtomicTraits"
    }

    Rejection{
        className: "QtJambiNativeID"
    }

    Rejection{
        className: "QFutureIterator"
    }


    Rejection{
        className: "QAudioEngineFactoryInterface"
    }

    Rejection{
        className: "QAudioEnginePlugin"
    }

    Rejection{
        className: "QHelpGlobal"
    }

    Rejection{
        className: "QWinEventNotifier"
    }

    Rejection{
        className: "QModelRoleDataSpan"
    }

    Rejection{
        className: "QTypeRevision"
    }

    Rejection{
        className: "QAdoptSharedDataTag"
    }

    Rejection{
        className: "QAssociativeConstIterator"
    }

    Rejection{
        className: "QAssociativeIterator"
    }

    Rejection{
        className: "QBaseIterator"
    }

    Rejection{
        className: "QBasicUtf8StringView"
    }

    Rejection{
        className: "QBindingStatus"
    }

    Rejection{
        className: "QConstIterator"
    }

    Rejection{
        className: "QIterator"
    }

    Rejection{
        className: "QListSpecialMethodsBase"
    }

    Rejection{
        className: "QMetaAssociation"
    }

    Rejection{
        className: "QMetaContainer"
    }

    Rejection{
        className: "QMetaSequence"
    }

    Rejection{
        className: "QModelRoleData"
    }

    Rejection{
        className: "QMultiHash::iterator"
    }

    Rejection{
        className: "QMultiHash::key_iterator"
    }

    Rejection{
        className: "QMultiHashIterator"
    }

    Rejection{
        className: "QMultiMap::iterator"
    }

    Rejection{
        className: "QMultiMap::key_iterator"
    }

    Rejection{
        className: "QMultiMapIterator"
    }

    Rejection{
        className: "QMutableMultiHashIterator"
    }

    Rejection{
        className: "QMutableMultiMapIterator"
    }

    Rejection{
        className: "TypeInfo"
    }

    Rejection{
        className: "QPropertyProxyBindingData"
    }

    Rejection{
        className: "QObjectBindableProperty"
    }

    Rejection{
        className: "QObjectComputedProperty"
    }

    Rejection{
        className: "QPluginMetaData"
    }

    Rejection{
        className: "QPluginMetaDataV2"
    }

    Rejection{
        className: "QProperty"
    }

    Rejection{
        className: "QPropertyAlias"
    }

    Rejection{
        className: "QPropertyBindingPrivatePtr"
    }

    Rejection{
        className: "QPropertyChangeHandler"
    }

    Rejection{
        className: "QPropertyNotifier"
    }

    Rejection{
        className: "QPropertyData"
    }

    Rejection{
        className: "QSequentialIterator"
    }

    Rejection{
        className: "QStringTokenizer"
    }

    Rejection{
        className: "QStringTokenizerBase"
    }

    Rejection{
        className: "QStringTokenizerBaseBase"
    }

    Rejection{
        className: "QTaggedIterator"
    }

    Rejection{
        className: "QTaggedPointer"
    }

    Rejection{
        className: "QVariantConstPointer"
    }

    Rejection{
        className: "QVariantPointer"
    }

    Rejection{
        className: "QSpan"
        since: 6.7
    }

    ValueType{
        name: "QVariantRef"
        generate: false
        until: [6, 10]
    }

    ValueType{
        name: "QHashDummyValue"
        generate: false
    }

    NamespaceType{
        name: "Qt"
        hasMetaObject: true
        ExtraIncludes{
            Include{
                fileName: "QtCore/QProperty"
                location: Include.Global
            }
        }

        Rejection{enumName: "Initialization"}
        Rejection{enumName: "Modifier"}
        Rejection{className: "Modifiers"}
        Rejection{enumName: "Modifiers"}
        Rejection{functionName: "codecForHtml"}
        Rejection{functionName: "mightBeRichText"}
        Rejection{functionName: "escape"}
        Rejection{functionName: "convertFromPlainText"}
        Rejection{functionName: "makePropertyBinding"}
        Rejection{functionName: "compareThreeWay"}
        Rejection{fieldName: "Disambiguated"}
        Rejection{className: "totally_ordered_wrapper"}

        ModifyFunction{
            signature: "bin(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "oct(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "dec(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "hex(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "showbase(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "forcesign(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "forcepoint(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "noshowbase(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "noforcesign(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "noforcepoint(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "uppercasebase(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "uppercasedigits(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "lowercasebase(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "lowercasedigits(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "fixed(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "scientific(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "left(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "right(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "center(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "endl(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "flush(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "reset(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "bom(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }
        ModifyFunction{
            signature: "ws(QTextStream &)"
            remove: RemoveFlag.All
            isTextStreamFunction: true
        }

        EnumType{
            name: "InputMethodQuery"
            RejectEnumValue{
                name: "ImMicroFocus"
            }
        }

        ValueType{
            name: "Disambiguated_t"
            generate: false
            since: 6.4
        }

        EnumType{
            name: "TimerId"
            extensible: true
            since: 6.8
        }

        EnumType{
            name: "AnchorPoint"
        }

        EnumType{
            name: "CoordinateSystem"
        }

        EnumType{
            name: "CursorMoveStyle"
        }

        EnumType{
            name: "GestureState"
        }

        EnumType{
            name: "InputMethodHint"
        }

        EnumType{
            name: "NavigationMode"
        }

        EnumType{
            name: "TileRule"
        }

        EnumType{
            name: "TimerType"
        }

        EnumType{
            name: "EnterKeyType"
        }

        EnumType{
            name: "ChecksumType"
        }

        EnumType{
            name: "HighDpiScaleFactorRoundingPolicy"
        }

        EnumType{
            name: "TouchPointState"
        }

        EnumType{
            name: "ApplicationState"
        }

        EnumType{
            name: "FindChildOption"
        }

        EnumType{
            name: "ScreenOrientation"
        }

        EnumType{
            name: "PermissionStatus"
            since: [6, 5]
        }

        EnumType{
            name: "ColorScheme"
            since: [6, 5]
        }

        EnumType{
            name: "ContrastPreference"
            since: [6, 10]
        }

        EnumType{
            name: "DockWidgetArea"
            RejectEnumValue{
                name: "AllDockWidgetAreas"
            }
        }

        EnumType{
            name: "ImageConversionFlag"
            RejectEnumValue{
                name: "AutoDither"
            }
            RejectEnumValue{
                name: "ColorOnly"
            }
            RejectEnumValue{
                name: "DiffuseDither"
            }
            RejectEnumValue{
                name: "NoAlpha"
            }
            RejectEnumValue{
                name: "ThresholdAlphaDither"
            }
        }

        EnumType{
            name: "Key"
            RejectEnumValue{
                name: "Key_Any"
            }
            RejectEnumValue{
                name: "Key_micro"
                since: 6.7
            }
        }

        EnumType{
            name: "SizeHint"
        }

        EnumType{
            name: "SizeMode"
        }

        EnumType{
            name: "WindowFrameSection"
        }

        EnumType{
            name: "Axis"
        }

        EnumType{
            name: "ApplicationAttribute"
            RejectEnumValue{
                name: "AA_MacPluginApplication"
            }
        }

        EnumType{
            name: "ArrowType"
        }

        EnumType{
            name: "AspectRatioMode"
        }

        EnumType{
            name: "BGMode"
        }

        EnumType{
            name: "BrushStyle"
        }

        EnumType{
            name: "CaseSensitivity"
        }

        EnumType{
            name: "CheckState"
        }

        EnumType{
            name: "ClipOperation"
        }

        EnumType{
            name: "ConnectionType"
        }

        EnumType{
            name: "ContextMenuPolicy"
        }

        EnumType{
            name: "Corner"
        }

        EnumType{
            name: "DayOfWeek"
        }

        EnumType{
            name: "DockWidgetAreaSizes"
        }

        EnumType{
            name: "DropAction"
        }

        EnumType{
            name: "FillRule"
        }

        EnumType{
            name: "FocusPolicy"
        }

        EnumType{
            name: "FocusReason"
        }

        EnumType{
            name: "GlobalColor"
        }

        EnumType{
            name: "HitTestAccuracy"
        }

        EnumType{
            name: "ItemFlag"
            RejectEnumValue{
                name: "ItemIsTristate"
            }
        }

        EnumType{
            name: "ItemSelectionMode"
        }

        EnumType{
            name: "KeyboardModifier"
        }

        EnumType{
            name: "LayoutDirection"
        }

        EnumType{
            name: "MatchFlag"
            RejectEnumValue{
                name: "MatchRegExp"
            }
        }

        EnumType{
            name: "Orientation"
        }

        EnumType{
            name: "PenCapStyle"
        }

        EnumType{
            name: "PenJoinStyle"
        }

        EnumType{
            name: "PenStyle"
        }

        EnumType{
            name: "ScrollBarPolicy"
        }

        EnumType{
            name: "ShortcutContext"
        }

        EnumType{
            name: "SortOrder"
        }

        EnumType{
            name: "TextElideMode"
        }

        EnumType{
            name: "TextFlag"
        }

        EnumType{
            name: "TextFormat"
        }

        EnumType{
            name: "TextInteractionFlag"
        }

        EnumType{
            name: "TimeSpec"
        }

        EnumType{
            name: "ToolBarAreaSizes"
        }

        EnumType{
            name: "ToolButtonStyle"
        }

        EnumType{
            name: "TransformationMode"
        }

        EnumType{
            name: "UIEffect"
        }

        EnumType{
            name: "WhiteSpaceMode"
        }

        EnumType{
            name: "WindowModality"
        }

        EnumType{
            name: "GestureType"
        }

        EnumType{
            name: "NativeGestureType"
        }

        EnumType{
            name: "GestureFlag"
        }

        EnumType{
            name: "MouseEventFlag"
        }

        EnumType{
            name: "MouseEventSource"
        }

        EnumType{
            name: "WindowState"
        }

        EnumType{
            name: "WindowType"
            RejectEnumValue{
                name: "X11BypassWindowManagerHint"
            }
            RejectEnumValue{
                name: "WindowOkButtonHint"
            }
            RejectEnumValue{
                name: "WindowCancelButtonHint"
            }
            RejectEnumValue{
                name: "ExpandedClientAreaHint"
                since: 6.9
            }
        }

        EnumType{
            name: "EventPriority"
        }

        EnumType{
            name: "MaskMode"
        }

        EnumType{
            name: "ToolBarArea"
            RejectEnumValue{
                name: "AllToolBarAreas"
            }
        }

        EnumType{
            name: "WidgetAttribute"
            RejectEnumValue{
                name: "WA_ForceAcceptDrops"
            }
            RejectEnumValue{
                name: "WA_NoBackground"
            }
            RejectEnumValue{
                name: "WA_MacMetalStyle"
            }
        }

        EnumType{
            name: "ReturnByValueConstant"
            generate: false
        }

        EnumType{
            name: "SplitBehaviorFlags"
        }

        EnumType{
            name: "Appearance"
            since: [6, 5]
        }

        EnumType{
            name: "AlignmentFlag"
            RejectEnumValue{
                name: "AlignLeading"
            }
            RejectEnumValue{
                name: "AlignTrailing"
            }
        }

        EnumType{
            name: "CursorShape"
            RejectEnumValue{
                name: "LastCursor"
            }
        }

        EnumType{
            name: "DateFormat"
            RejectEnumValue{
                name: "LocalDate"
            }
        }

        EnumType{
            name: "ItemSelectionOperation"
        }

        EnumType{
            name: "TabFocusBehavior"
        }

        EnumType{
            name: "Edge"
        }

        EnumType{
            name: "ScrollPhase"
        }

        EnumType{
            name: "ItemDataRole"
            forceInteger: true
            RejectEnumValue{
                name: "BackgroundColorRole"
            }
            RejectEnumValue{
                name: "TextColorRole"
            }
        }

        EnumType{
            name: "MouseButton"
            RejectEnumValue{
                name: "XButton1"
            }
            RejectEnumValue{
                name: "BackButton"
            }
            RejectEnumValue{
                name: "ForwardButton"
            }
            RejectEnumValue{
                name: "XButton2"
            }
            RejectEnumValue{
                name: "TaskButton"
            }
            RejectEnumValue{
                name: "MaxMouseButton"
            }
        }

        Rejection{
            className: "QtMsgType"
        }

        Rejection{
            className: "Initialization"
        }

        PrimitiveType{
            name: "HANDLE"
            javaName: "long"
            jniName: "jlong"
            preferredConversion: false
            cast: "reinterpret"
        }

        ObjectType{
            name: "partial_ordering"
            forceFinal: true
            generate: "no-shell"
            ModifyFunction{
                signature: "partial_ordering(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyField{
                name: "less"
                read: false
                write: false
            }
            ModifyField{
                name: "equivalent"
                read: false
                write: false
            }
            ModifyField{
                name: "greater"
                read: false
                write: false
            }
            ModifyField{
                name: "unordered"
                read: false
                write: false
            }
            InjectCode{
                ImportFile{
                    name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                    quoteAfterLine: "class partial_ordering___"
                    quoteBeforeLine: "}// class"
                }
            }
            since: 6.7
        }

        ObjectType{
            name: "strong_ordering"
            forceFinal: true
            generate: "no-shell"
            /*ModifyFunction{
                signature: "strong_ordering()"
                remove: RemoveFlag.All
            }*/
            ModifyFunction{
                signature: "strong_ordering(Qt::strong_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::strong_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::strong_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::weak_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::weak_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator weak_ordering()const"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator partial_ordering()const"
                remove: RemoveFlag.All
            }
            ModifyField{
                name: "less"
                read: false
                write: false
            }
            ModifyField{
                name: "equivalent"
                read: false
                write: false
            }
            ModifyField{
                name: "greater"
                read: false
                write: false
            }
            ModifyField{
                name: "equal"
                read: false
                write: false
            }
            InjectCode{
                ImportFile{
                    name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                    quoteAfterLine: "class strong_ordering___"
                    quoteBeforeLine: "}// class"
                }
            }
            since: 6.7
        }

        ObjectType{
            name: "weak_ordering"
            forceFinal: true
            generate: "no-shell"
            /*ModifyFunction{
                signature: "weak_ordering()"
                remove: RemoveFlag.All
            }*/
            ModifyFunction{
                signature: "weak_ordering(Qt::weak_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::weak_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::weak_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator==(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator!=(Qt::partial_ordering)"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator partial_ordering()const"
                remove: RemoveFlag.All
            }
            ModifyField{
                name: "less"
                read: false
                write: false
            }
            ModifyField{
                name: "equivalent"
                read: false
                write: false
            }
            ModifyField{
                name: "greater"
                read: false
                write: false
            }
            InjectCode{
                ImportFile{
                    name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                    quoteAfterLine: "class weak_ordering___"
                    quoteBeforeLine: "}// class"
                }
            }
            since: 6.7
        }
    }// namespace Qt

    Rejection{
        functionName: "is_eq"
    }
    Rejection{
        functionName: "is_gt"
    }
    Rejection{
        functionName: "is_gteq"
    }
    Rejection{
        functionName: "is_lt"
    }
    Rejection{
        functionName: "is_lteq"
    }
    Rejection{
        functionName: "is_neq"
    }

    GlobalFunction{
        signature: "is_eq(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_eq(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_eq(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gteq(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gteq(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gteq(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_neq(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_neq(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_neq(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lteq(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lteq(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lteq(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lt(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lt(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lt(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gt(Qt::partial_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gt(Qt::strong_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gt(Qt::weak_ordering)"
        targetType: "Qt"
        since: 6.7
        remove: RemoveFlag.All
    }

    NamespaceType{
        name: "QtPrivate"
        generate: false
        Rejection{enumName: "Ordering"}
        Rejection{enumName: "Deprecated_t"}
        Rejection{enumName: "Uncomparable"}
        Rejection{enumName: "LegacyUncomparable"}
        Rejection{className: "ExceptionStore"}
        Rejection{functionName: "qTryMetaTypeInterfaceForType"}
        Rejection{functionName: "qMetaTypeInterfaceForType"}
        Rejection{functionName: "qMakeStringPrivate"}
        Rejection{functionName: "qMakeForeachContainer"}
        Rejection{functionName: "checkTypeIsSuitableForMetaType"}
        Rejection{className: "BindingEvaluationState"}
        Rejection{className: "Deprecated_t"}
        Rejection{functionName: "fulfillPromise"}
        Rejection{functionName: "warnIfContainerIsNotShared"}
        Rejection{className: "BindingFunctionVTable"}
        Rejection{className: "QMetaTypeInterface"}

        ObjectType{
            name: "QPropertyBindingData"
            javaName: "QPropertyBindingData"
            forceFriendly: true
            ModifyField{
                name: "BindingBit"
                read: false
                write: false
            }
            ModifyField{
                name: "DelayedNotificationBit"
                read: false
                write: false
                since: [6, 2]
            }
            ExtraIncludes{
                Include{
                    fileName: "utils_p.h"
                    location: Include.Local
                }
            }
            ModifyFunction{
                signature: "setBinding(QUntypedPropertyBinding, QUntypedPropertyData *, QtPrivate::QPropertyObserverCallback, QtPrivate::QPropertyBindingWrapper)"
                ModifyArgument{
                    index: 2
                    ReferenceCount{
                        action: ReferenceCount.Ignore
                    }
                }
                ModifyArgument{
                    index: 3
                    RemoveArgument{
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QtPrivate::QPropertyObserverCallback %out = qtjambi_get_signal_callback(%env, __qt_%2);"}
                    }
                }
                ModifyArgument{
                    index: 4
                    RemoveArgument{
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QtPrivate::QPropertyBindingWrapper %out = nullptr;"}
                    }
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
@QtUninvokable
final void notifyObservers(io.qt.core.@Nullable QUntypedPropertyData propertyDataPtr, io.qt.core.@Nullable QBindingStorage storage){
    notifyObservers(propertyDataPtr);
}`
                }
                until: 6.1
            }
        }

        ObjectType{
            name: "QBindableInterface"
            javaName: "QBindableInterface"
            forceFriendly: true
            Rejection{fieldName: "getter"}
            Rejection{fieldName: "setter"}
            Rejection{fieldName: "makeBinding"}
            Rejection{fieldName: "setBinding"}
            Rejection{fieldName: "getBinding"}
            Rejection{fieldName: "setObserver"}
            Rejection{fieldName: "metaType"}
            Rejection{fieldName: "MetaTypeAccessorFlag"
                since: [6, 2]
            }
            ModifyFunction{
                signature: "QBindableInterface()"
                remove: RemoveFlag.All
            }
            InjectCode{
                ImportFile{
                    name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                    quoteAfterLine: "class QBindableInterface__"
                    quoteBeforeLine: "}// class"
                }
            }
        }

        FunctionalType{
            name: "QPropertyObserverCallback"
            generate: false
            javaName: "QPropertyObserverCallback"
        }

        FunctionalType{
            name: "QPropertyBindingWrapper"
            generate: false
            javaName: "QPropertyBindingWrapper"
        }
    } // namespace QtPrivate

    EnumType{
        name: "PropertyFlags"
        javaScope: "QtMocConstants"
        until: 6.8
    }

    EnumType{
        name: "MethodFlags"
        javaScope: "QtMocConstants"
        RejectEnumValue{
            name: "MethodMethod"
        }
        RejectEnumValue{
            name: "MethodTypeMask"
        }
        until: 6.8
    }

    EnumType{
        name: "EnumFlags"
        javaScope: "QtMocConstants"
        until: 6.8
    }

    EnumType{
        name: "MetaObjectFlag"
        javaScope: "QtMocConstants"
        until: 6.8
    }

    EnumType{
        name: "MetaDataFlags"
        javaScope: "QtMocConstants"
        until: 6.8
    }

    NamespaceType{
        name: "QtMocConstants"
        forceFriendly: true
        packageName: "io.qt.internal"
        ExtraIncludes{
            Include{
                fileName: "QtCore/private/qmetaobject_p.h"
                location: Include.Global
            }
            until: 6.8
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Comment
            Text{content: "@hidden"}
        }
        EnumType{
            name: "PropertyFlags"
            since: 6.9
        }

        EnumType{
            name: "MethodFlags"
            RejectEnumValue{
                name: "MethodMethod"
            }
            RejectEnumValue{
                name: "MethodTypeMask"
            }
            since: 6.9
        }

        EnumType{
            name: "EnumFlags"
            since: 6.9
        }

        EnumType{
            name: "MetaObjectFlag"
            since: 6.9
        }

        EnumType{
            name: "MetaDataFlags"
            since: 6.9
        }
    }

    EnumType{
        name: "QtMsgType"
        RejectEnumValue{
            name: "QtSystemMsg"
        }
    }

    EnumType{
        name: "QtPluginMetaDataKeys"
        packageName: "io.qt.core.internal"
        since: [6, 3]
    }

    NamespaceType{
        name: "QSysInfo"

        Rejection{enumName: "Sizes"}
        Rejection{enumName: "MacVersion"}
        Rejection{enumName: "WinVersion"}
        Rejection{fieldName: "WindowsVersion"}
        Rejection{fieldName: "MacintoshVersion"}

        EnumType{
            name: "Endian"
            RejectEnumValue{
                name: "ByteOrder"
            }
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: String.raw`
private native static int byteOrder();
private native static int wordSize();

public static final Endian ByteOrder = Endian.resolve(byteOrder());

public static final int WordSize = wordSize();`}
        }
        InjectCode{
            target: CodeClass.Native
            Text{content: String.raw`
extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_core_QSysInfo_byteOrder
(JNIEnv *, jclass)
{
    return jint(QSysInfo::ByteOrder);
}
extern "C" Q_DECL_EXPORT jint JNICALL Java_io_qt_core_QSysInfo_wordSize
(JNIEnv *, jclass)
{
    return jint(QSysInfo::WordSize);
}`}
        }
        ModifyField{
            name: "ByteOrder"
            read: false
            write: false
        }
    }

    ValueType{
        name: "QLine"
        ModifyFunction{
            signature: "operator*(QLine,QTransform)"
            remove: RemoveFlag.All
        }
    }

    ValueType{
        name: "QLineF"

        EnumType{
            name: "IntersectionType"
        }
        ModifyFunction{
            signature: "operator*(QLineF,QTransform)"
            remove: RemoveFlag.All
        }
    }

    ValueType{
        name: "QElapsedTimer"
        Rejection{className: "Duration";  since: 6.6}
        Rejection{className: "TimePoint"; since: 6.6}

        EnumType{
            name: "ClockType"
        }
    }

    ValueType{
        name: "QProcessEnvironment"
        noImplicitConstructors: true
        EnumType{
            name: "Initialization"
            since: [6, 3]
        }
    }

    ObjectType{
        name: "QBasicTimer"
    }

    ValueType{
        name: "QByteArrayMatcher"
        Rejection{
            className: "Data"
        }
        ModifyFunction{
            signature: "QByteArrayMatcher(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
                ReferenceCount{
                    variableName: "__rcData"
                    action: ReferenceCount.Set
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
                RemoveDefaultExpression{}
            }
        }
        ModifyFunction{
            signature: "QByteArrayMatcher(QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                ReferenceCount{
                    variableName: "__rcData"
                    action: ReferenceCount.Set
                }
            }
            since: 6.3
        }
        ModifyFunction{
            signature: "QByteArrayMatcher(QByteArray)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "QByteArrayMatcher(QByteArrayMatcher)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: "__rcData = %1.__rcData;"}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Position5
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`QtJambiAPI::copyReferenceCount(__jni_env, __jni_object, nullptr, __jni_env->NewStringUTF("__rcData"), %1);`}
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Clone
            Text{content: "clone.__rcData = __rcData;"}
        }
        ModifyFunction{
            signature: "indexIn(const char*,qsizetype,qsizetype)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "indexIn(QByteArrayView,qsizetype)const"
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
            }
            since: 6.3
        }
        ModifyFunction{
            signature: "indexIn<>(QByteArray,qsizetype)const"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
            since: 6.3
        }
    }

    ValueType{
        name: "QDate"
        EnumType{
            name: "MonthNameType"
        }
        ModifyFunction{
            signature: "toString(QStringView,QCalendar)const"
            remove: RemoveFlag.All
            until: 6.6
        }
        ModifyFunction{
            signature: "toString(QString)const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "toString(QString,QCalendar)const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,Qt::DateFormat)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QStringView,QStringView,QCalendar)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QString,QString,QCalendar)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QString,QStringView,int)"
            ModifyArgument{
                index: 3
                ReplaceDefaultExpression{
                    expression: "QLocale.DefaultTwoDigitBaseYear"
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,QStringView,int,QCalendar)"
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QStringView,QStringView,int)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QStringView,QStringView,int,QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(const QString &, QStringView, QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,QString,int,QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,QString,int)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QDate___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "weekNumber(int*)const"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QDate$Week"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = Java::QtCore::QDate$Week::newInstance(%env, %in, yearNumber);"}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        int yearNumber(0);
                        int* %out = &yearNumber;`}
                }
            }
        }
        ModifyFunction{
            signature: "getDate(int*,int*,int*) const"
            remove: RemoveFlag.All
        }
    }
    GlobalFunction{
        signature: "operator++(QDate&)"
        remove: RemoveFlag.All
        since: [6,11]
    }
    GlobalFunction{
        signature: "operator--(QDate&)"
        remove: RemoveFlag.All
        since: [6,11]
    }
    GlobalFunction{
        signature: "operator++(QDate&,int)"
        remove: RemoveFlag.All
        since: [6,11]
    }
    GlobalFunction{
        signature: "operator--(QDate&,int)"
        remove: RemoveFlag.All
        since: [6,11]
    }

    ValueType{
        name: "QDateTime"
        EnumType{
            name: "YearRange"
        }
        EnumType{
            name: "TransitionResolution"
            RejectEnumValue{
                name: "LegacyBehavior"
            }
            since: 6.7
        }

        Rejection{
            className: "Data"
        }

        Rejection{
            className: "ShortData"
        }
        ModifyFunction{
            signature: "toString(QStringView,QCalendar) const"
            remove: RemoveFlag.All
            until: 6.6
        }
        ModifyFunction{
            signature: "toString(QString)const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "toString(QString,QCalendar)const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(const QString &, Qt::DateFormat)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(const QString &, const QString &, QCalendar)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QStringView, QStringView, QCalendar)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(const QString &, QStringView, QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(const QString &, const QString &, int, QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QStringView, QStringView, int, QCalendar)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(const QString &, const QString &, int)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QStringView, QStringView, int)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,QStringView,int,QCalendar)"
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QString,QStringView,int)"
            ModifyArgument{
                index: 3
                ReplaceDefaultExpression{
                    expression: "QLocale.DefaultTwoDigitBaseYear"
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "operator+=(std::chrono::milliseconds)"
            remove: RemoveFlag.All
            since: 6.4
        }
        ModifyFunction{
            signature: "operator-=(std::chrono::milliseconds)"
            remove: RemoveFlag.All
            since: 6.4
        }
    }

    ValueType{
        name: "QDir"
        EnumType{
            name: "Filter"
        }
        EnumType{
            name: "SortFlag"
            RejectEnumValue{
                name: "Unsorted"
            }
        }
        ModifyFunction{
            signature: "QDir(QString,QString,QDir::SortFlags,QDir::Filters)"
            ModifyArgument{
                index: 3
                ReplaceDefaultExpression{
                    expression: "SortFlag.Name, SortFlag.IgnoreCase"
                }
            }
        }
        ModifyFunction{
            signature: "operator[](int)const"
            Delegate{name: "at"}
            until: [6,4]
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            Delegate{name: "at"}
            since: [6,5]
        }
        ModifyFunction{
            signature: "count(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: [6,5]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QDir__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QDirListing"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/IteratorCast"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "constEnd()const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QDirListing.@NonNull Sentinel"
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        int yearNumber(0);
                        int* %out = &yearNumber;`}
                }
            }
            Delegate{name: "end"}
            Delegate{name: "cend"}
        }
        EnumType{
            name: "IteratorFlag"
            RejectEnumValue{name: "ExcludeSpecial"; since: [6,10]}
        }
        ObjectType{
            name: "DirEntry"
        }
        IteratorType{
            name: "const_iterator"
            javaName: "QDirListing$ConstIterator"
        }
        IteratorType{
            name: "sentinel"
            javaName: "QDirListing$Sentinel"
        }
        InjectCode{
            target: CodeClass.Native
            Text{content: String.raw`
                namespace QtJambiPrivate{
                template<>
                struct iter_value_type<QDirListing,QDirListing::sentinel,false,false>{
                    using value_type = typename QDirListing::const_iterator::value_type;
                };
                template<>
                struct InitialItersContainer<QDirListing,false>{
                    InitialItersContainer(const QDirListing&){}
                };
                template<>
                struct IteratorSequentialValue<ContainerIterator<QDirListing,QDirListing::const_iterator,QtJambiPrivate::ContainerRef<QDirListing>>,true,true>{
                    using Iterator = ContainerIterator<QDirListing,QDirListing::const_iterator,QtJambiPrivate::ContainerRef<QDirListing>>;
                    static jobject function(JNIEnv *env, const void* ptr) {
                        const Iterator& iterator = *static_cast<const Iterator*>(ptr);
                        QtJambiNativeID nativeId = iterator.storage().nativeId();
                        jobject object = ::qtjambi_cast<jobject>(env, *iterator);
                        QtJambiAPI::registerDependency(env, object, nativeId);
                        return object;
                    }
                };
                }
                bool operator==(const QDirListing::const_iterator &lhs, const QDirListing::const_iterator &rhs) noexcept {
                    return lhs==QDirListing::sentinel{} && rhs==QDirListing::sentinel{};
                }`}
        }
        since: 6.8
    }

    ValueType{
        name: "QPoint"
        ModifyFunction{// don't provide assignment operator in favor to operator+
            signature: "operator*=(int)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator*=(double)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator*=(float)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator+=(QPoint)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator-=(QPoint)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator*(QPoint,QTransform)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator*(QPoint,QMatrix4x4)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rx()"
            Remove{
            }
        }
        ModifyFunction{
            signature: "ry()"
            Remove{
            }
        }
    }

    ValueType{
        name: "QPointF"
        ModifyFunction{
            signature: "operator*=(qreal)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator+=(QPointF)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator-=(QPointF)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator*(QPointF,QTransform)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator*(QPointF,QMatrix4x4)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rx()"
            Remove{
            }
        }
        ModifyFunction{
            signature: "ry()"
            Remove{
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            since: [6, 2]
            Text{content: String.raw`
namespace RegistryAPI::Private {
template<>
constexpr qHashFn hashFunctionOf<QPointF>(){
    return [](const void* ptr, size_t seed)->size_t{ return !ptr ? 0 : qHash(*reinterpret_cast<const QPointF*>(ptr), QHashDummyValue(), seed); };
}
}`}
        }
    }

    ValueType{
        name: "QRect"
        ModifyFunction{
            signature: "getCoords(int*,int*,int*,int*)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "getRect(int*,int*,int*,int*)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator&=(QRect)"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator|=(QRect)"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator&(QRect)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator|(QRect)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator-=(const QMargins &)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(const QMargins &)"
            rename: "add"
        }
    }

    ValueType{
        name: "QRectF"
        ModifyFunction{
            signature: "getCoords(qreal*,qreal*,qreal*,qreal*)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "getRect(qreal*,qreal*,qreal*,qreal*)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator&=(QRectF)"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator|=(QRectF)"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator&(QRectF)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator|(QRectF)const"
            Remove{
            }
        }
        ModifyFunction{
            signature: "operator-=(const QMarginsF &)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(const QMarginsF &)"
            rename: "add"
        }
    }

    ValueType{
        name: "QSize"
        ModifyFunction{
            signature: "operator*=(qreal)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator+=(QSize)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator-=(QSize)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "rheight()"
            Remove{
            }
        }
        ModifyFunction{
            signature: "rwidth()"
            Remove{
            }
        }
    }

    ValueType{
        name: "QSizeF"
        ModifyFunction{
            signature: "operator*=(qreal)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator+=(QSizeF)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator-=(QSizeF)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "rheight()"
            Remove{
            }
        }
        ModifyFunction{
            signature: "rwidth()"
            Remove{
            }
        }
    }

    ValueType{
        name: "QStringMatcher"
        Rejection{
            className: "Data"
        }
        ModifyFunction{
            signature: "QStringMatcher(QStringMatcher)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: "__rcData = %1.__rcData;"}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Position5
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`QtJambiAPI::copyReferenceCount(__jni_env, __jni_object, nullptr, __jni_env->NewStringUTF("__rcData"), %1);`}
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Clone
            Text{content: "clone.__rcData = __rcData;"}
        }
        ModifyFunction{
            signature: "QStringMatcher(const QChar*,qsizetype,Qt::CaseSensitivity)"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
                ReferenceCount{
                    variableName: "__rcData"
                    action: ReferenceCount.Set
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
                RemoveDefaultExpression{}
            }
        }
        ModifyFunction{
            signature: "indexIn(const QChar*,qsizetype,qsizetype)const"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
            }
        }
        ModifyFunction{
            signature: "QStringMatcher(QString,Qt::CaseSensitivity)"
            ModifyArgument{
                index: 1
                replaceType: "java.lang.@NonNull CharSequence"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QString& %out = qtjambi_cast<const QString&>(%env, %scope, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "indexIn(const QString &, qsizetype)const"
            ModifyArgument{
                index: 1
                replaceType: "java.lang.@NonNull CharSequence"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QString& %out = qtjambi_cast<const QString&>(%env, %scope, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "indexIn(QStringView,qsizetype)const"
            ModifyArgument{
                index: 2
                RemoveDefaultExpression{}
            }
        }
        ModifyFunction{
            signature: "pattern()const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "patternView()const"
            rename: "pattern"
            Delegate{
                name: "patternView"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                rename: "subject"
            }
            since: 6.7
        }
    }

    ValueType{
        name: "QTime"
        ModifyFunction{
            signature: "toString(QStringView) const"
            remove: RemoveFlag.All
            until: 6.6
        }
        ModifyFunction{
            signature: "toString(QString) const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "fromString(QStringView,QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QString,Qt::DateFormat)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromString(QString,QString)"
            remove: RemoveFlag.All
        }
    }

    ObjectType{
        name: "QMetaObject"
        ExtraIncludes{
            Include{
                fileName: "java.io.*"
                location: Include.Java
            }
            Include{
                fileName: "java.lang.reflect.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.function.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.logging.*"
                location: Include.Java
            }
            Include{
                fileName: "QtCore/private/qmetaobject_p.h"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/ArrayAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        forceFinal: true
        noMetaType: true
        notCloneable: true
        notAssignable: true
        disableNativeIdUsage: true
        defaultSuperClass: "java.lang.Object"
        EnumType{
            name: "Call"
        }
        Rejection{className: "Data"}
        Rejection{className: "SuperData"}
        ModifyFunction{
            signature: "cast(const QObject*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "staticMetaObject<MO>()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "activate<Ret,Args...>(QObject*,const QMetaObject*,int,Ret*,Args)"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "connect(const QObject*,int,const QObject*,int,int,int*)"
            ModifyArgument{
                index: 6
                ReplaceType{
                    modifiedType: "int[]"
                }
            }
        }
        ModifyFunction{
            signature: "metacall(QObject*,QMetaObject::Call,int,void**)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.lang.@NonNull Object[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        JObjectArrayPointer<QVariant> %in_javaArray{%env, %in, [](QVariant& out, JNIEnv *env, jobject o){
                                                                     out = qtjambi_cast<QVariant>(env, o);
                                                                }, [](JNIEnv *env,const QVariant& v)->jobject{
                                                                    return qtjambi_cast<jobject>(env, v);
                                                                }};
                        QtJambiScope scope;
                        switch(__qt_%2){
#if QT_VERSION >= QT_VERSION_CHECK(6,5,0)
                        case QMetaObject::CustomCall:{
                            if(%in_javaArray.size()!=1)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::QObjectStar))
                                %in_javaArray[0] = QVariant::fromValue<QUntypedBindable>(QUntypedBindable());
                            break;
                        }
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6,8,0)
                        case QMetaObject::ConstructInPlace:{
                            JavaException::raiseIllegalArgumentException(%env, u"ConstructInPlace call not allowed from Java" QTJAMBI_STACKTRACEINFO);
                            break;
                        }
#endif
                        case QMetaObject::CreateInstance: {
                            if(__qt_%1){
                                QMetaMethod method = __qt_%1->metaObject()->constructor(%3);
                                if(method.isValid()){
                                    if(%in_javaArray.size()!=method.parameterCount()+1){
                                        if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0)
                                            break;
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                    }
                                    if(!__qt_%1->metaObject()->metaType().isValid()){
                                        if(__qt_%1->metaObject()->inherits(&QObject::staticMetaObject)){
                                            %in_javaArray[0] = QVariant::fromValue<QObject*>(nullptr);
                                        }else{
                                            %in_javaArray[0] = QVariant::fromValue<void*>(nullptr);
                                        }
                                    }else if(%in_javaArray[0].metaType()!=__qt_%1->metaObject()->metaType())
                                        %in_javaArray[0] = QVariant(__qt_%1->metaObject()->metaType(), nullptr);
                                    scope.addFinalAction([%env, result = reinterpret_cast<QObject**>(%in_javaArray[0].data())](){
                                        if(*result)
                                            QtJambiAPI::setJavaOwnershipForTopLevelObject(%env, *result);
                                    });
                                    for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                        if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                            && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                        }
                                    }
                                }
                            }
                            break;
                        }
                        case QMetaObject::InvokeMetaMethod:{
                            if(__qt_%1){
                                QMetaMethod method = __qt_%1->metaObject()->method(%3);
                                if(method.isValid()){
                                    if(%in_javaArray.size()!=method.parameterCount()+1){
                                        if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0)
                                            break;
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                    }
                                    if(%in_javaArray[0].metaType()!=method.returnMetaType())
                                        %in_javaArray[0] = QVariant(method.returnMetaType(), nullptr);
                                    for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                        if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                            && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                        }
                                    }
                                }
                            }
                            break;
                        }
                        case QMetaObject::ReadProperty: {
                            QMetaProperty property = __qt_%1->metaObject()->property(%3);
                            if(property.isValid()){
                                if(%in_javaArray.size()!=1)
                                    JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                                if(%in_javaArray[0].metaType()!=property.metaType())
                                    %in_javaArray[0] = QVariant(property.metaType(), nullptr);
                            }
                            break;
                        }
                        case QMetaObject::WriteProperty: {
                            QMetaProperty property = __qt_%1->metaObject()->property(%3);
                            if(property.isValid()){
                                if(%in_javaArray.size()!=1)
                                    JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                                if(%in_javaArray[0].metaType()!=property.metaType()
                                    && !%in_javaArray[0].convert(property.metaType())){
                                    JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument 1. Expected: %1").arg(property.typeName()) QTJAMBI_STACKTRACEINFO);
                                }
                            }
                            break;
                        }
                        case QMetaObject::BindableProperty: {
                            if(%in_javaArray.size()!=1)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType::fromType<QUntypedBindable>())
                                %in_javaArray[0] = QVariant::fromValue<QUntypedBindable>(QUntypedBindable());
                            break;
                        }
                        case QMetaObject::RegisterPropertyMetaType: {
                            if(%in_javaArray.size()!=1)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::Int))
                                %in_javaArray[0] = QVariant::fromValue<int>(0);
                            break;
                        }
                        case QMetaObject::RegisterMethodArgumentMetaType: {
                            if(%in_javaArray.size()!=2)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 2" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType::fromType<QMetaType>())
                                %in_javaArray[0] = QVariant::fromValue<QMetaType>(QMetaType());
                            if(%in_javaArray[1].metaType()!=QMetaType(QMetaType::Int)
                                && !%in_javaArray[1].convert(QMetaType(QMetaType::Int))){
                                JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument 2. Expected: int") QTJAMBI_STACKTRACEINFO);
                            }
                            break;
                        }
                        case QMetaObject::IndexOfMethod: {
                            if(%in_javaArray.size()!=2)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 2" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::Int))
                                %in_javaArray[0] = QVariant::fromValue<int>(0);
                            break;
                        }
                        default: break;
                        }
                        QScopedArrayPointer<void*> %in_arrayPointer;
                        if(%in_javaArray.size()>0){
                            %in_arrayPointer.reset(new void*[%in_javaArray.size()]);
                            for(jsize l=%in_javaArray.size(), i=0; i<l; ++i){
                                %in_arrayPointer[i] = %in_javaArray[i].data();
                            }
                        }
                        void** %out = %in_arrayPointer.data();
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "static_metacall(QMetaObject::Call,int,void**)const"
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.lang.@NonNull Object[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        JObjectArrayPointer<QVariant> %in_javaArray{%env, %in, [](QVariant& out, JNIEnv *env, jobject o){
                                                                     out = qtjambi_cast<QVariant>(env, o);
                                                                }, [](JNIEnv *env,const QVariant& v)->jobject{
                                                                    return qtjambi_cast<jobject>(env, v);
                                                                }};
                        QtJambiScope scope;
                        switch(__qt_%1){
#if QT_VERSION >= QT_VERSION_CHECK(6,5,0)
                        case QMetaObject::CustomCall:{
                            if(%in_javaArray.size()!=1)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::QObjectStar))
                                %in_javaArray[0] = QVariant::fromValue<QUntypedBindable>(QUntypedBindable());
                            break;
                        }
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6,8,0)
                        case QMetaObject::ConstructInPlace:{
                            JavaException::raiseIllegalArgumentException(%env, u"ConstructInPlace call not allowed from Java" QTJAMBI_STACKTRACEINFO);
                            break;
                        }
#endif
                        case QMetaObject::CreateInstance: {
                            QMetaMethod method = __qt_this->constructor(%2);
                            if(method.isValid()){
                                if(%in_javaArray.size()!=method.parameterCount()+1){
                                    if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0)
                                        break;
                                    JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                }
                                if(__qt_this->inherits(&QObject::staticMetaObject)){
                                    %in_javaArray[0] = QVariant::fromValue<QObject*>(nullptr);
                                    scope.addFinalAction([%env, result = reinterpret_cast<QObject**>(%in_javaArray[0].data())](){
                                        if(*result)
                                            QtJambiAPI::setJavaOwnershipForTopLevelObject(%env, *result);
                                    });
                                }else if(!__qt_this->metaType().isValid()){
                                    if(Java::QtJambi::QtObjectInterface::isAssignableFrom(%env, CoreAPI::getMetaObjectJavaType(%env, __qt_this))){
                                        %in_javaArray[0] = QVariant::fromValue<void*>(nullptr);
                                        scope.addFinalAction([%env, result = &%in_javaArray[0]]() mutable {
                                            const void* _result = *reinterpret_cast<void**>(result->data());
                                            if(_result){
                                                if(jobject obj = QtJambiAPI::findObject(%env, _result)){
                                                    QtJambiAPI::setDefaultOwnership(%env, obj);
                                                    *result = QVariant::fromValue(JObjectWrapper(%env, obj));
                                                }
                                            }
                                        });
                                    }else{
                                        %in_javaArray[0] = QVariant::fromValue(JObjectWrapper());
                                    }
                                }else{
                                    %in_javaArray[0] = QVariant(__qt_this->metaType(), nullptr);
                                    if(__qt_this->metaType().flags() & QMetaType::IsPointer){
                                        scope.addFinalAction([%env, result = reinterpret_cast<void*const*>(%in_javaArray[0].data())](){
                                            if(*result)
                                                QtJambiAPI::setDefaultOwnership(%env, QtJambiAPI::findObject(%env, *result));
                                        });
                                    }
                                }
                                for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                    if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                        && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                    }
                                }
                            }
                            break;
                        }
                        case QMetaObject::InvokeMetaMethod: {
                        QMetaMethod method = __qt_this->method(%2);
                        if(method.isValid()){
                            if(%in_javaArray.size()!=method.parameterCount()+1){
                                if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0)
                                    break;
                                JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                            }
                            if(%in_javaArray[0].metaType()!=method.returnMetaType())
                                %in_javaArray[0] = QVariant(method.returnMetaType(), nullptr);
                            for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                    && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                    JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                }
                            }
                        }
                        break;
                        }
                        case QMetaObject::ReadProperty:{
                            JavaException::raiseIllegalArgumentException(%env, "QMetaObject::ReadProperty forbidden as static call." QTJAMBI_STACKTRACEINFO);
                            break;
                        }
                        case QMetaObject::WriteProperty:{
                            JavaException::raiseIllegalArgumentException(%env, "QMetaObject::WriteProperty forbidden as static call." QTJAMBI_STACKTRACEINFO);
                            break;
                        }
                        case QMetaObject::BindableProperty: {
                            JavaException::raiseIllegalArgumentException(%env, "QMetaObject::BindableProperty forbidden as static call." QTJAMBI_STACKTRACEINFO);
                            break;
                        }
                        case QMetaObject::RegisterPropertyMetaType: {
                            if(%in_javaArray.size()!=1)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 1" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::Int))
                                %in_javaArray[0] = QVariant::fromValue<int>(0);
                            break;
                        }
                        case QMetaObject::RegisterMethodArgumentMetaType: {
                            if(%in_javaArray.size()!=2)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 2" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType::fromType<QMetaType>())
                                %in_javaArray[0] = QVariant::fromValue<QMetaType>(QMetaType());
                            if(%in_javaArray[1].metaType()!=QMetaType(QMetaType::Int)
                                && !%in_javaArray[1].convert(QMetaType(QMetaType::Int))){
                                JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument 2. Expected: int") QTJAMBI_STACKTRACEINFO);
                            }
                            break;
                        }
                        case QMetaObject::IndexOfMethod: {
                            if(%in_javaArray.size()!=2)
                                JavaException::raiseIllegalArgumentException(%env, "Number of arguments mismatch. Expected: 2" QTJAMBI_STACKTRACEINFO);
                            if(%in_javaArray[0].metaType()!=QMetaType(QMetaType::Int))
                                %in_javaArray[0] = QVariant::fromValue<int>(0);
                            break;
                        }
                        default: break;
                        }
                        QScopedArrayPointer<void*> %in_arrayPointer;
                        if(%in_javaArray.size()>0){
                            %in_arrayPointer.reset(new void*[%in_javaArray.size()]);
                            for(jsize l=%in_javaArray.size(), i=0; i<l; ++i){
                                %in_arrayPointer[i] = %in_javaArray[i].data();
                            }
                        }
                        void** %out = %in_arrayPointer.data();
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "activate(QObject*,int,int,void**)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.lang.@NonNull Object[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        JObjectArrayPointer<QVariant> %in_javaArray{%env, %in, [](QVariant& out, JNIEnv *env, jobject o){
                                                                     out = qtjambi_cast<QVariant>(env, o);
                                                                }, [](JNIEnv *env,const QVariant& v)->jobject{
                                                                    return qtjambi_cast<jobject>(env, v);
                                                                }};
                        if(__qt_%1){
                            QMetaMethod method = QMetaObjectPrivate::signal(__qt_%1->metaObject(), %2+%3);
                            if(method.isValid()){
                                bool checkArguments = true;
                                if(%in_javaArray.size()!=method.parameterCount()+1){
                                    if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0){
                                        checkArguments = false;
                                    }else{
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                    }
                                }
                                if(checkArguments){
                                    for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                        if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                            && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                        }
                                    }
                                }
                            }
                        }
                        QScopedArrayPointer<void*> %in_arrayPointer;
                        if(%in_javaArray.size()>0){
                            %in_arrayPointer.reset(new void*[%in_javaArray.size()]);
                            for(jsize l=%in_javaArray.size(), i=0; i<l; ++i){
                                %in_arrayPointer[i] = %in_javaArray[i].data();
                            }
                        }
                        void** %out = %in_arrayPointer.data();
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "activate(QObject*,const QMetaObject*,int,void**)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.lang.@NonNull Object[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        JObjectArrayPointer<QVariant> %in_javaArray{%env, %in, [](QVariant& out, JNIEnv *env, jobject o){
                                                                     out = qtjambi_cast<QVariant>(env, o);
                                                                }, [](JNIEnv *env,const QVariant& v)->jobject{
                                                                    return qtjambi_cast<jobject>(env, v);
                                                                }};
                        if(__qt_%1){
                            QMetaMethod method = QMetaObjectPrivate::signal(__qt_%2, %3);
                            if(method.isValid()){
                                bool checkArguments = true;
                                if(%in_javaArray.size()!=method.parameterCount()+1){
                                    if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0){
                                        checkArguments = false;
                                    }else{
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                    }
                                }
                                if(checkArguments){
                                    for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                        if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                            && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                        }
                                    }
                                }
                            }
                        }
                        QScopedArrayPointer<void*> %in_arrayPointer;
                        if(%in_javaArray.size()>0){
                            %in_arrayPointer.reset(new void*[%in_javaArray.size()]);
                            for(jsize l=%in_javaArray.size(), i=0; i<l; ++i){
                                %in_arrayPointer[i] = %in_javaArray[i].data();
                            }
                        }
                        void** %out = %in_arrayPointer.data();
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "activate(QObject*,int,void**)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
            }
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.lang.@NonNull Object[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        JObjectArrayPointer<QVariant> %in_javaArray{%env, %in, [](QVariant& out, JNIEnv *env, jobject o){
                                                                     out = qtjambi_cast<QVariant>(env, o);
                                                                }, [](JNIEnv *env,const QVariant& v)->jobject{
                                                                    return qtjambi_cast<jobject>(env, v);
                                                                }};
                        if(__qt_%1){
                            QMetaMethod method = QMetaObjectPrivate::signal(__qt_%1->metaObject(), %2);
                            if(method.isValid()){
                                bool checkArguments = true;
                                if(%in_javaArray.size()!=method.parameterCount()+1){
                                    if(%in_javaArray.size()==0 && method.methodType()!=QMetaMethod::Constructor && method.parameterCount()==0){
                                        checkArguments = false;
                                    }else{
                                        JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Number of arguments mismatch. Expected: %""1").arg(method.parameterCount()+1) QTJAMBI_STACKTRACEINFO);
                                    }
                                }
                                if(checkArguments){
                                    for(jsize l=%in_javaArray.size(), i=1; i<l; ++i){
                                        if(%in_javaArray[i].metaType()!=method.parameterMetaType(i-1)
                                            && !%in_javaArray[i].convert(method.parameterMetaType(i-1))){
                                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral(u"Type mismatch of argument %""1. Expected: %""2").arg(QString::number(i), method.parameterTypeName(i-1)) QTJAMBI_STACKTRACEINFO);
                                        }
                                    }
                                }
                            }
                        }
                        QScopedArrayPointer<void*> %in_arrayPointer;
                        if(%in_javaArray.size()>0){
                            %in_arrayPointer.reset(new void*[%in_javaArray.size()]);
                            for(jsize l=%in_javaArray.size(), i=0; i<l; ++i){
                                %in_arrayPointer[i] = %in_javaArray[i].data();
                            }
                        }
                        void** %out = %in_arrayPointer.data();
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "checkConnectArgs(const char *,const char *)"
            InjectCode{
                target: CodeClass.Java
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                    %1 = SignalPrefix+cppNormalizedSignature(%1, null);
                    %2 = SlotPrefix+cppNormalizedSignature(%2, null);
                    `}
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaObject___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaObject_610__"
                quoteBeforeLine: "}// class"
                since: [6,10]
            }
        }
    }
    Rejection{className: "QArgument"}
    Rejection{className: "QMetaMethodArgument"}
    Rejection{className: "QMetaMethodReturnArgument"}
    Rejection{className: "QReturnArgument"}
    Rejection{className: "QTemplatedMetaMethodReturnArgument"}
    Rejection{className: "QMethodRawArguments"}

    ValueType{
        name: "QMetaClassInfo"
        Rejection{className: "Data"}
    }

    ValueType{
        name: "QMetaMethod"

        Rejection{className: "Data"}
        Rejection{fieldName: "data"}
        Rejection{fieldName: "mobj"}

        EnumType{
            name: "MethodType"
        }

        EnumType{
            name: "Attributes"
        }

        EnumType{
            name: "Access"
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }

        Rejection{functionName: "invoke"}
        Rejection{functionName: "invokeOnGadget"}
        Rejection{functionName: "getParameterTypes"}
        Rejection{functionName: "fromSignal"}
        ModifyFunction{
            signature: "methodSignature()const"
            rename: "cppMethodSignature"
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaMethod___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "name()const"
            InjectCode{
                target: CodeClass.Native
                Text{content: String.raw`
bool solved = false;
if(const QHash<int,const char*>* _renamedMethods = CoreAPI::renamedMethods(__qt_this->enclosingMetaObject())){
    if(const char* newName = (*_renamedMethods)[__qt_this->methodIndex()]){
        __java_return_value = qtjambi_cast<jobject>(__jni_env, QByteArray(newName));
        solved = true;
    }
}
if(!solved){`}
            }
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
    %in.detach();
    %out = qtjambi_cast<jobject>(%env, std::move(%in));
}`}
                }
            }
        }
    }

    ValueType{
        name: "QMetaProperty"
        Rejection{functionName: "resetOnGadget"}
        Rejection{functionName: "readOnGadget"}
        Rejection{functionName: "writeOnGadget"}
        ModifyFunction{
            signature: "write(QObject*,QVariant&&)const"
            ModifyArgument{
                index: 2
                replaceType: "java.lang.Object"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant %out = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_this->metaType());
                        if(!%out.isValid())
                            return false;`}
                }
            }
            since: 6.6
        }
        ModifyFunction{
            signature: "write(QObject*,QVariant)const"
            Remove{since: 6.6}
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant %out = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_this->metaType());
                        if(!%out.isValid())
                            return false;`}
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaProperty___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaProperty_6__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QMetaEnum"
        ModifyFunction{
            signature: "fromType<T>()"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaEnum___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaEnum_69__"
                quoteBeforeLine: "}// class"
                since: 6.9
            }
        }
        ModifyFunction{
            signature: "keyToValue(const char *, bool *)const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Integer"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = ok ? qtjambi_cast<jobject>(%env, %in) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
        }
        ModifyFunction{
            signature: "keysToValue(const char *, bool *)const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Integer"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = ok ? qtjambi_cast<jobject>(%env, %in) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
        }
    }

    ValueType{
        name: "QModelIndex"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "internalPointer() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constInternalPointer() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "model() const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "parent() const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "sibling(int,int) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "siblingAtColumn(int) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "siblingAtRow(int) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "data(int) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "multiData(QModelRoleDataSpan) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "flags() const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::ckeckLinkExtension(__jni_env, __this_nativeId);"}
            }
        }
    }

    ValueType{
        name: "QPersistentModelIndex"
        threadAffinity: "model()"
        ModifyFunction{
            signature: "internalPointer()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constInternalPointer()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator QModelIndex() const"
            rename: "toIndex"
            noImplicitArguments: true
        }
    }

    ValueType{
        name: "QUuid"

        EnumType{
            name: "StringFormat"
        }

        EnumType{
            name: "Variant"
        }

        EnumType{
            name: "Version"
            RejectEnumValue{
                name: "Name"
            }
        }
        ValueType{
            name: "Id128Bytes"
            ModifyFunction{
                signature: "operator QByteArrayView()const"
                noImplicitArguments: true
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
/**
 * Create instance from set of bytes.
 * @param data
 * @throws IllegalArgumentException if number of bytes is not 16
 */
public Id128Bytes(byte... data) throws IllegalArgumentException{
    this();
    setData(data);
}

/**
 * Create instance from set of short values.
 * @param data
 * @throws IllegalArgumentException if number of short values is not 8
 */
public Id128Bytes(short... data) throws IllegalArgumentException{
    this();
    setData16(data);
}

/**
 * Create instance from set of int values.
 * @param data
 * @throws IllegalArgumentException if number of int values is not 4
 */
public Id128Bytes(int... data) throws IllegalArgumentException{
    this();
    setData32(data);
}

/**
 * Create instance from set of long values.
 * @param data
 * @throws IllegalArgumentException if number of long values is not 2
 */
public Id128Bytes(long... data) throws IllegalArgumentException{
    this();
    setData64(data);
}

/**
 * Create instance from set of bytes.
 * @param data
 * @throws IllegalArgumentException if number of bytes is not 16
 */
public static Id128Bytes of(byte... data) throws IllegalArgumentException{
    return new Id128Bytes(data);
}

/**
 * Create instance from set of short values.
 * @param data
 * @throws IllegalArgumentException if number of short values is not 8
 */
public static Id128Bytes of(short... data) throws IllegalArgumentException{
    return new Id128Bytes(data);
}

/**
 * Create instance from set of int values.
 * @param data
 * @throws IllegalArgumentException if number of int values is not 4
 */
public static Id128Bytes of(int... data) throws IllegalArgumentException{
    return new Id128Bytes(data);
}

/**
 * Create instance from set of long values.
 * @param data
 * @throws IllegalArgumentException if number of long values is not 2
 */
public static Id128Bytes of(long... data) throws IllegalArgumentException{
    return new Id128Bytes(data);
}
                    `}
            }
            since: 6.6
        }

        ModifyFunction{
            signature: "QUuid(const char*)"
            remove: RemoveFlag.All
            until: [6, 2]
        }
        ModifyFunction{
            signature: "fromString(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 2]
        }
        ModifyFunction{
            signature: "operator>>(QDataStream &,QUuid &)"
            access: Modification.NonFinal
        }
        ModifyFunction{
            signature: "operator<<(QDataStream &,QUuid)"
            access: Modification.NonFinal
        }
        ModifyFunction{
            signature: "operator>=(const QUuid&,const QUuid&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromBytes(const void*,QSysInfo::Endian)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QUuid$Id128Bytes"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const void* %out = qtjambi_cast<QUuid::Id128Bytes*>(%env, %in);"}
                }
            }
            since: 6.6
        }
        ModifyFunction{
            signature: "fromRfc4122(QByteArrayView)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
            since: 6.3
        }
        ModifyFunction{
            signature: "isNull(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.9
            until: 6
        }
        ModifyFunction{
            signature: "version(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.9
            until: 6
        }
        ModifyFunction{
            signature: "variant(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.9
            until: 6
        }
    }

    ObjectType{
        name: "QNativeIpcKey"
        noImplicitConstructors: true
        EnumType{
            name: "Type"
        }
        since: 6.6
    }

    ValueType{
        name: "QLocale"

        Rejection{
            className: "Data"
        }

        Rejection{
            functionName: "d"
        }

        EnumType{
            name: "Language"
            RejectEnumValue{
                name: "Afan"
            }
            RejectEnumValue{
                name: "Bengali"
            }
            RejectEnumValue{
                name: "Bhutani"
            }
            RejectEnumValue{
                name: "Byelorussian"
            }
            RejectEnumValue{
                name: "Cambodian"
            }
            RejectEnumValue{
                name: "CentralMoroccoTamazight"
            }
            RejectEnumValue{
                name: "Chewa"
            }
            RejectEnumValue{
                name: "Frisian"
            }
            RejectEnumValue{
                name: "Greenlandic"
            }
            RejectEnumValue{
                name: "Inupiak"
            }
            RejectEnumValue{
                name: "Kirghiz"
            }
            RejectEnumValue{
                name: "Kwanyama"
            }
            RejectEnumValue{
                name: "Navaho"
            }
            RejectEnumValue{
                name: "Oriya"
            }
            RejectEnumValue{
                name: "Uighur"
            }
            RejectEnumValue{
                name: "Walamo"
            }
            RejectEnumValue{
                name: "Kurundi"
            }
            RejectEnumValue{
                name: "Moldavian"
            }
            RejectEnumValue{
                name: "Norwegian"
            }
            RejectEnumValue{
                name: "RhaetoRomance"
            }
            RejectEnumValue{
                name: "SerboCroatian"
            }
            RejectEnumValue{
                name: "Tagalog"
            }
            RejectEnumValue{
                name: "Twi"
            }
            RejectEnumValue{
                name: "Uigur"
            }
            RejectEnumValue{
                name: "LastLanguage"
            }
        }

        EnumType{
            name: "Country"
            RejectEnumValue{
                name: "DemocraticRepublicOfCongo"
            }
            RejectEnumValue{
                name: "PeoplesRepublicOfCongo"
            }
            RejectEnumValue{
                name: "DemocraticRepublicOfKorea"
            }
            RejectEnumValue{
                name: "RepublicOfKorea"
            }
            RejectEnumValue{
                name: "RussianFederation"
            }
            RejectEnumValue{
                name: "SyrianArabRepublic"
            }
            RejectEnumValue{
                name: "Tokelau"
            }
            RejectEnumValue{
                name: "Tuvalu"
            }
            RejectEnumValue{
                name: "LastCountry"
            }
            RejectEnumValue{
                name: "LatinAmericaAndTheCaribbean"
            }
            RejectEnumValue{
                name: "Bonaire"
            }
            RejectEnumValue{
                name: "BosniaAndHerzegowina"
            }
            RejectEnumValue{
                name: "CuraSao"
            }
            RejectEnumValue{
                name: "CzechRepublic"
            }
            RejectEnumValue{
                name: "EastTimor"
            }
            RejectEnumValue{
                name: "Macau"
            }
            RejectEnumValue{
                name: "SaintVincentAndTheGrenadines"
            }
            RejectEnumValue{
                name: "SouthGeorgiaAndTheSouthSandwichIslands"
            }
            RejectEnumValue{
                name: "SvalbardAndJanMayenIslands"
            }
            RejectEnumValue{
                name: "UnitedStatesMinorOutlyingIslands"
            }
            RejectEnumValue{
                name: "VaticanCityState"
            }
            RejectEnumValue{
                name: "WallisAndFutunaIslands"
            }
            RejectEnumValue{
                name: "Swaziland"
            }
            RejectEnumValue{
                name: "AnyTerritory"
                since: [6, 2]
            }
            RejectEnumValue{
                name: "NauruTerritory"
                since: [6, 2]
            }
            RejectEnumValue{
                name: "TokelauTerritory"
                since: [6, 2]
            }
            RejectEnumValue{
                name: "TuvaluTerritory"
                since: [6, 2]
            }
            RejectEnumValue{
                name: "LastTerritory"
                since: [6, 2]
            }
        }

        EnumType{
            name: "Script"
            RejectEnumValue{
                name: "SimplifiedChineseScript"
            }
            RejectEnumValue{
                name: "TraditionalChineseScript"
            }
            RejectEnumValue{
                name: "LastScript"
            }
            RejectEnumValue{
                name: "BengaliScript"
            }
            RejectEnumValue{
                name: "MendeKikakuiScript"
            }
            RejectEnumValue{
                name: "OriyaScript"
            }
        }

        EnumType{
            name: "CurrencySymbolFormat"
        }


        EnumType{
            name: "FormatType"
        }

        EnumType{
            name: "NumberOption"
        }

        EnumType{
            name: "MeasurementSystem"
            RejectEnumValue{
                name: "ImperialSystem"
            }
        }

        EnumType{
            name: "DataSizeFormat"
            RejectEnumValue{
                name: "DataSizeTraditionalFormat"
            }
        }

        EnumType{
            name: "LanguageCodeType"
            RejectEnumValue{
                name: "ISO639Alpha2"
            }
            since: [6, 3]
        }

        EnumType{
            name: "QuotationStyle"
        }


        EnumType{
            name: "FloatingPointPrecisionOption"
        }

        EnumType{
            name: "TagSeparator"
            since: [6, 7]
        }
        ModifyFunction{
            signature: "toDouble(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toFloat(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toInt(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUInt(QString,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUInt(QStringView,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLongLong(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLong(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLong(const QString &, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULongLong(QString,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULongLong(QStringView,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toShort(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUShort(QStringView, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUShort(QString, bool *) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(qulonglong) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(unsigned long) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(long) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(ushort) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(uint) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULong(QString,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULong(QStringView,bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toCurrencyString(ushort,const QString&)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toCurrencyString(uint,const QString&)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toCurrencyString(qulonglong,const QString&)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "quoteString(QStringView, QLocale::QuotationStyle) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(const QDate &, QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(const QTime &, QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(const QDateTime &, QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toString(qulonglong,int,char32_t) const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "toString(long,int,char32_t) const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "toString(ulong,int,char32_t) const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "toString(ushort,int,char32_t) const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "toString(uint,int,char32_t) const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "QLocale(QStringView)"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "toDouble(QString,bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toFloat(QString,bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toInt(QString,bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toLongLong(QString,bool*) const"
            rename: "toLong"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toShort(QString,bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
    }

    ValueType{
        name: "QBitRef"
        generate: false
    }

    ValueType{
        name: "QBitArray"
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                        if(index<0 || index>size())
                            throw new IndexOutOfBoundsException(""+index);`}
            }
        }
        ModifyFunction{
            signature: "operator[](qsizetype)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                        if(index<0 || index>size())
                            throw new IndexOutOfBoundsException(""+index);`}
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QBitArray___"
                quoteBeforeLine: "}// class"
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "operator&=(QBitArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(QBitArray)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "operator^=(QBitArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator|=(QBitArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator&(QBitArray,QBitArray)"
            rename: "and"
        }
        ModifyFunction{
            signature: "operator^(QBitArray,QBitArray)"
            rename: "xor"
        }
        ModifyFunction{
            signature: "operator|(QBitArray,QBitArray)"
            rename: "or"
        }
        ModifyFunction{
            signature: "operator&(QBitArray&&)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator|(QBitArray&&)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator^(QBitArray&&)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator~()const"
            rename: "inverted"
            until: 6.6
        }
        ModifyFunction{
            signature: "operator~(QBitArray)"
            rename: "inverted"
            since: 6.7
        }
        ModifyFunction{
            signature: "bits()const"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->size()/8 + ( %this->size() % 8 == 0 ? 0 : 1 )"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "fromBits(const char *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "toUInt32(QSysInfo::Endian,bool *)const"
            rename: "toInteger"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Integer"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = ok ? qtjambi_cast<jobject>(%env, %in) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
        }
    }

    ValueType{
        name: "QCborError"
        EnumType{
            name: "Code"
        }
        ModifyField{
            name: "c"
            rename: "code"
        }
        ModifyFunction{
            signature: "operator Code() const"
            remove: RemoveFlag.All
        }
    }

    ValueType{
        name: "QCborParserError"
    }

    ValueType{
        name: "QCborValueConstRef"
        javaName: "QCborValue"
        generate: false
        since: [6, 4]
    }

    ValueType{
        name: "QCborValueRef"
        javaName: "QCborValue"
        generate: false
    }

    ValueType{
        name: "QCborValue"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Global
            }
        }

        EnumType{
            name: "EncodingOption"
        }

        EnumType{
            name: "DiagnosticNotationOption"
        }

        EnumType{
            name: "Type"
        }
        ModifyFunction{
            signature: "QCborValue(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "QCborValue(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "QCborValue(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QCborValue(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QCborValue(std::nullptr_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QCborValue(unsigned)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator[](QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "toStringView(QAnyStringView)const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "fromCbor(const char *, qsizetype, QCborParserError *)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromCbor(const quint8 *, qsizetype, QCborParserError *)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(const QCborValue &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "QCborValue(const QRegularExpression &)"
            ppCondition: "QT_CONFIG(regularexpression)"
        }
        ModifyFunction{
            signature: "toRegularExpression(const QRegularExpression &)const"
            ppCondition: "QT_CONFIG(regularexpression)"
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCborValue_java__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "operator[](QString)const"
            Delegate{name: "value"}
        }
        ModifyFunction{
            signature: "operator[](qint64)const"
            Delegate{name: "value"}
        }
        ModifyFunction{
            signature: "operator[](const QString &)"
            Delegate{name: "setValue"}
        }
        ModifyFunction{
            signature: "operator[](qint64)"
            Delegate{name: "setValue"}
        }
        ModifyFunction{
            signature: "tag(QCborTag) const"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "QCborTag.resolve(-1)"
                }
            }
        }
        ModifyFunction{
            signature: "fromCbor(const QByteArray &, QCborParserError *)"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QCborParserError %in;
                            QCborParserError* %out = &%in;`}
                }
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QCborValue$FromCborResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = Java::QtCore::QCborValue$FromCborResult::newInstance(%env, qtjambi_cast<jobject>(%env, std::move(%in)), qtjambi_cast<jobject>(%env, std::move(%2)));"}
                }
            }
        }
    }

    ValueType{
        name: "QCborArray"
        ExtraIncludes{
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }
        Rejection{functionName: "empty"}
        Rejection{functionName: "pop_back"}
        Rejection{functionName: "pop_front"}
        Rejection{functionName: "push_back"}
        Rejection{functionName: "push_front"}

        IteratorType{
            name: "ConstIterator"
        }
        IteratorType{
            name: "Iterator"
            isConst: false
        }
        ModifyFunction{
            signature: "first()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "last()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "begin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constBegin() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constEnd() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "constEnd"}
        }
        ModifyFunction{//in favor of operator+
            signature: "operator+=(QCborValue)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(const QCborArray &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "operator<<(QCborValue)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            Delegate{name: "value"}
        }
        ModifyFunction{
            signature: "operator[](qsizetype)"
            Delegate{name: "setValueAt"}
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCborArray___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    EnumType{
        name: "QCborSimpleType"
    }

    EnumType{
        name: "QCborTag"
        extensible: true
    }

    EnumType{
        name: "QCborKnownTags"
    }

    ValueType{
        name: "QCborMap"
        ExtraIncludes{
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }
        IteratorType{
            name: "ConstIterator"
            ModifyFunction{
                signature: "keyRef()const"
                remove: RemoveFlag.All
                since: [6,10]
            }
        }
        IteratorType{
            name: "Iterator"
            ModifyFunction{
                signature: "keyRef()const"
                remove: RemoveFlag.All
                since: [6,10]
            }
            isConst: false
        }
        IteratorType{
            name: "const_key_value_iterator"
            javaName: "QCborMap$ConstKeyValueIterator"
            since: [6,10]
        }
        IteratorType{
            name: "key_value_iterator"
            isConst: false
            javaName: "QCborMap$KeyValueIterator"
            since: [6,10]
        }
        Rejection{
            functionName: "asKeyValueRange"
            since: [6,10]
        }
        ModifyFunction{
            signature: "erase(QCborMap::ConstIterator)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Position3
                Text{content: String.raw`QtJambiPrivate::adapt(__qt_return_value, *%this);`}
            }
        }
        ModifyFunction{
            signature: "end()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "begin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "keyValueBegin()const"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "keyValueEnd()const"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "constBegin() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constEnd() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "constEnd"}
        }
        ModifyFunction{
            signature: "contains(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "contains(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "constFind(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "constFind(QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "find(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "find(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "find(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "find(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "find(QCborValue)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "find(QString)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "find(qint64)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "insert(QLatin1StringView,QCborValue)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "insert(QLatin1String,QCborValue)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "remove(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "remove(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "take(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "take(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "value(QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "value(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator=(const QCborMap &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "insert(QString,QCborValue)"
            ModifyArgument{
                index: "return"
                replaceValue: "this"
            }
        }
        ModifyFunction{
            signature: "insert(qint64,QCborValue)"
            ModifyArgument{
                index: "return"
                replaceValue: "this"
            }
        }
        ModifyFunction{
            signature: "insert(QCborValue,QCborValue)"
            ModifyArgument{
                index: "return"
                replaceValue: "this"
            }
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                AddImplicitCall{type: "QCborArray"}
                AddImplicitCall{type: "QCborMap"}
            }
        }
        ModifyFunction{
            signature: "insert(QPair<QCborValue,QCborValue>)"
            ModifyArgument{
                index: "return"
                replaceValue: "this"
            }
        }
        ModifyFunction{
            signature: "operator[](QCborValue)"
            Delegate{name: "setValue"}
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                AddImplicitCall{type: "QCborArray"}
                AddImplicitCall{type: "QCborMap"}
            }
        }
        ModifyFunction{
            signature: "operator[](const QString &)"
            Delegate{name: "setValue"}
        }
        ModifyFunction{
            signature: "operator[](qint64)"
            Delegate{name: "setValue"}
        }
        ModifyFunction{
            signature: "operator<(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QCborValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        InjectCode{
            Text{
                content: String.raw`
                /**
                 * Returns a range object that allows iteration over this container as key/value pairs.
                 */
                @QtUninvokable
                public final @NonNull QKeyVaueRange<QCborValue, QCborValue> asConstKeyValueRange(){
                    return new QKeyVaueRange<>(this::constKeyValueBegin);
                }

                /**
                 * Returns a range object that allows iteration over this container as key/value pairs.
                 */
                @QtUninvokable
                public final @NonNull QKeyVaueRange<QCborValue, QCborValue> asKeyValueRange(){
                    return new QKeyVaueRange<>(this::keyValueBegin);
                }`
                since: [6,10]
            }
            since: [6,10]
        }
    }

    ObjectType{
        name: "QCborStreamReader"

        EnumType{
            name: "Type"
            RejectEnumValue{
                name: "ByteString"
            }
            RejectEnumValue{
                name: "TextString"
            }
            RejectEnumValue{
                name: "HalfFloat"
            }
        }

        EnumType{
            name: "StringResultCode"
        }

        ObjectType{
            name: "StringResult"
            template: true
            TemplateArguments{
                arguments: ["QVariant"]
            }
        }

        ObjectType{
            name: "StringResult<QVariant>"
            forceFinal: true
            isGeneric: true
            ExtraIncludes{
                Include{
                    fileName: "QtJambi/Template1Cast"
                    location: Include.Global
                }
                Include{
                    fileName: "qtjambi_cast.h"
                    location: Include.Local
                }
            }
            ModifyFunction{
                signature: "StringResult(QCborStreamReader::StringResult<QVariant>)"
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QCborStreamReader$@NonNull StringResult<Container>"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "const QCborStreamReader::StringResult<QVariant>& %out = qtjambi_cast<const QCborStreamReader::StringResult<QVariant>&>(%env, %in);"}
                    }
                }
            }
        }

        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
            Include{
                fileName: "QtJambi/Template1Cast"
                location: Include.Global
            }
            Include{
                fileName: "qtjambi_cast.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "QCborStreamReader(const quint8*, qsizetype)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "isNegativeInteger()const"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCborStreamReader_java__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QCborStreamReader(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "isFloat16()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toFloat16()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "isBool()const"
            rename: "isBoolean"
        }
        ModifyFunction{
            signature: "toBool()const"
            rename: "toBoolean"
        }
        ModifyFunction{
            signature: "setDevice(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QCborStreamReader(const char *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            InjectCode{
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
if(!%1.isDirect()) {
    throw new IllegalArgumentException("Can only read from direct buffers.");
}
__rcDevice = %1;`}
            }
        }
        ModifyFunction{
            signature: "addData(const quint8*, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            InjectCode{
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
if(!%1.isDirect()) {
    throw new IllegalArgumentException("Can only read from direct buffers.");
}
__rcDevice = new QPair<>(__rcDevice, %1);`}
            }
        }
        ModifyFunction{
            signature: "addData(const char *, qsizetype)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "isUnsignedInteger()const"
            rename: "isBigInteger"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
if(__qt_this->isNegativeInteger())
    __java_return_value = true;
else`}
            }
        }
        ModifyFunction{
            signature: "toFloat()const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
if(__qt_this->isFloat16())
    __java_return_value = jfloat(__qt_this->toFloat16());
else`}
            }
        }
        ModifyFunction{
            signature: "isFloat()const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
if(__qt_this->isFloat16())
    __java_return_value = true;
else`}
            }
        }
        ModifyFunction{
            signature: "toUnsignedInteger()const"
            rename: "toBigInteger"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "java.math.BigInteger"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
    %out = toBigInteger(%env, %in, false);
}`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
if(__qt_this->isNegativeInteger()){
    __java_return_value = toBigInteger(%env, quint64(__qt_this->toNegativeInteger()), true);
}else{`}
            }
        }
        ModifyFunction{
            signature: "readStringChunk(char *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            InjectCode{
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
if(!%1.isDirect()) {
    throw new IllegalArgumentException("Can only read from direct buffers.");
}`}
            }
        }
    }

    ObjectType{
        name: "QCborStreamWriter"
        ModifyFunction{
            signature: "QCborStreamWriter(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setDevice(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "append(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "append(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "append(QUtf8StringView)"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "append(uint)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(qfloat16)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(std::nullptr_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(QByteArray)"
            noImplicitArguments: true
            until: 6.9
        }
        ModifyFunction{
            signature: "append<>(QByteArray)"
            noImplicitArguments: true
            since: [6,10]
        }
        ModifyFunction{
            signature: "append(QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "appendTextString(const char *, qsizetype)"
            remove: RemoveFlag.All
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "append(const char *, qsizetype)"
            ModifyArgument{
                index: 1
                AsArray{
                    lengthParameter: 2
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
                RemoveDefaultExpression{}
            }
        }
        ModifyFunction{
            signature: "append(quint64)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.math.@NonNull BigInteger"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
BigIntegerValue bigIntegerValue = fromBigInteger(%env, %in);
if(bigIntegerValue.outOfRange){
    JavaException::raise<Java::Runtime::ArithmeticException>(__jni_env, "BigInteger is out of range of 64 Bit." QTJAMBI_STACKTRACEINFO );
    return;
}
if(bigIntegerValue.isNegative){
    __qt_this->append(QCborNegativeInteger(bigIntegerValue.value));
    return;
}
quint64 %out = bigIntegerValue.value;`}
                }
            }
        }
        ModifyFunction{
            signature: "appendByteString(const char *, qsizetype)"
            rename: "append"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
        }
        ModifyFunction{
            signature: "QCborStreamWriter(QByteArray *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    ValueType{
        name: "QJsonArray"
        ExtraIncludes{
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }
        Rejection{functionName: "empty"}
        Rejection{functionName: "pop_back"}
        Rejection{functionName: "pop_front"}
        Rejection{functionName: "push_back"}
        Rejection{functionName: "push_front"}

        IteratorType{
            name: "const_iterator"
            javaName: "QJsonArray$ConstIterator"
        }
        IteratorType{
            name: "iterator"
            javaName: "QJsonArray$Iterator"
            isConst: false
        }
        ModifyFunction{
            signature: "insert(QJsonArray::iterator,QJsonValue)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(const QJsonValue &)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toVariantList()const"
            rename: "toList"
        }
        ModifyFunction{
            signature: "begin() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constBegin() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constEnd() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "constEnd"}
        }
        ModifyFunction{// in favor to operator+
            signature: "operator+=(QJsonValue)"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QJsonArray___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QJsonDocument"
        EnumType{
            name: "JsonFormat"
        }
        ModifyFunction{
            signature: "operator[](QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](const QString &)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator[](QStringView)const"
            Delegate{name: "getObjectValue"}
        }
        ModifyFunction{
            signature: "operator[](qsizetype) const"
            Delegate{name: "getArrayValue"}
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QJsonDocument___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "fromJson(const QByteArray &, QJsonParseError *)"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QJsonParseError error;
                            QJsonParseError* %out = &error;`}
                }
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QJsonDocument$FromJsonResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = Java::QtCore::QJsonDocument$FromJsonResult::newInstance(%env, qtjambi_cast<jobject>(%env, std::move(%in)), qtjambi_cast<jobject>(%env, std::move(error)));"}
                }
            }
        }
    }

    ValueType{
        name: "QJsonObject"
        ExtraIncludes{
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }
        Rejection{
            functionName: "empty"
        }
        Rejection{
            functionName: "asKeyValueRange"
            since: [6,10]
        }
        InjectCode{
            Text{
                content: String.raw`
                /**
                 * Returns a range object that allows iteration over this container as key/value pairs.
                 */
                @QtUninvokable
                public final @NonNull QKeyVaueRange<String, QJsonValue> asConstKeyValueRange(){
                    return new QKeyVaueRange<>(this::constKeyValueBegin);
                }

                /**
                 * Returns a range object that allows iteration over this container as key/value pairs.
                 */
                @QtUninvokable
                public final @NonNull QKeyVaueRange<String, QJsonValue> asKeyValueRange(){
                    return new QKeyVaueRange<>(this::keyValueBegin);
                }`
                since: [6,10]
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "insert(QLatin1String,QJsonValue)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "insert(QLatin1StringView,QJsonValue)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "insert(QStringView,QJsonValue)"
            ModifyArgument{
                index: 0
                replaceValue: "this"
            }
        }
        ModifyFunction{
            signature: "insert(QString,QJsonValue)"
            ModifyArgument{
                index: 0
                replaceValue: "this"
            }
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "value(QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "value(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "value(QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "contains(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "contains(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "constFind(const QString &) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constFind(QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "constFind(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "find(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "find(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "find(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "find(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "find(QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "find(QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "find(QStringView) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "remove(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "remove(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "remove(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "contains(QString) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "take(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "take(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "take(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "keyValueBegin() const"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "keyValueEnd() const"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "begin() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator[](QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](QStringView)"
            Delegate{name: "setValue"; deprecated: true}
        }
        ModifyFunction{
            signature: "operator[](QString)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator[](QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromVariantMap(const QMap<QString,QVariant> &)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.util.@Nullable NavigableMap<java.lang.@NonNull String, java.lang.@Nullable Object>"
                }
            }
        }
        ModifyFunction{
            signature: "operator==(QJsonValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QJsonValueConstRef)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "constBegin()const"
            Delegate{name: "cbegin"}
        }
        ModifyFunction{
            signature: "constEnd()const"
            Delegate{name: "cend"}
        }

        IteratorType{
            name: "const_iterator"
            javaName: "QJsonObject$ConstIterator"
            ModifyFunction{
                signature: "keyView()const"
                remove: RemoveFlag.All
                since: [6,10]
            }
        }

        IteratorType{
            name: "iterator"
            javaName: "QJsonObject$Iterator"
            isConst: false
            ModifyFunction{
                signature: "keyView()const"
                remove: RemoveFlag.All
                since: [6,10]
            }
        }
        IteratorType{
            name: "const_key_value_iterator"
            javaName: "QJsonObject$ConstKeyValueIterator"
            since: [6,10]
        }
        IteratorType{
            name: "key_value_iterator"
            isConst: false
            javaName: "QJsonObject$KeyValueIterator"
            since: [6,10]
        }
    }

    ValueType{
        name: "QJsonParseError"

        EnumType{
            name: "ParseError"
        }
        ModifyField{
            name: "offset"
            ReplaceType{
                modifiedType: "int"
                until: 6
            }
            ReplaceType{
                modifiedType: "long"
                since: 7
            }
            ConversionRule{
                codeClass: CodeClass.NativeGetter
                Text{content: "%out = %in;"}
            }
            ConversionRule{
                codeClass: CodeClass.NativeSetter
                Text{content: String.raw`
                    #ifndef %out
                    #    define %out %in
                    #endif`}
            }
            since: [6, 10, 1]
        }
    }

    ValueType{
        name: "QJsonValueConstRef"
        javaName: "QJsonValue"
        generate: false
        since: [6, 4]
    }

    ValueType{
        name: "QJsonValueRef"
        javaName: "QJsonValue"
        generate: false
    }

    ValueType{
        name: "QJsonValue"
        ExtraIncludes{
            Include{
                fileName: "io.qt.core.QJsonDocument.JsonFormat"
                location: Include.Java
            }
            since: 6.9
        }
        EnumType{
            name: "Type"
        }
        EnumType{
            name: "JsonFormat"
            since: 7
        }
        ModifyFunction{
            signature: "QJsonValue(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "QJsonValue(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "QJsonValue(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toStringView(QAnyStringView)const"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "toBool(bool)const"
            rename: "toBoolean"
        }
        ModifyFunction{
            signature: "operator[](QLatin1String) const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator[](QLatin1StringView) const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator[](const QString &)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator[](QStringView)const"
            Delegate{name: "getObjectValue"}
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            Delegate{name: "getArrayValue"}
        }
        ModifyFunction{
            signature: "operator=(QJsonValue)"
        }
        ModifyFunction{
            signature: "operator==(QJsonValue)const"
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(QJsonValue,QJsonValue)"
            since: 6.8
        }
    }

    ValueType{
        name: "QMimeType"
    }

    ValueType{
        name: "QRegularExpression"

        EnumType{
            name: "WildcardConversionOption"
        }

        EnumType{
            name: "MatchOption"
            RejectEnumValue{
                name: "AnchoredMatchOption"
            }
        }

        EnumType{
            name: "MatchType"
        }

        EnumType{
            name: "PatternOption"
        }

        ModifyFunction{
            signature: "anchoredPattern(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "wildcardToRegularExpression(QStringView,QRegularExpression::WildcardConversionOptions)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "escape(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "globalMatch(QString, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "match(QString, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "globalMatch(QStringView, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            remove: RemoveFlag.All
            since: 6.5
        }
        ModifyFunction{
            signature: "match(QStringView, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            remove: RemoveFlag.All
            since: 6.5
        }
        ModifyFunction{
            signature: "globalMatchView(QStringView, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            rename: "globalMatch"
            Delegate{
                name: "globalMatchView"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                rename: "subject"
            }
            since: 6.5
        }
        ModifyFunction{
            signature: "matchView(QStringView, qsizetype, QRegularExpression::MatchType, QRegularExpression::MatchOptions) const"
            rename: "match"
            Delegate{
                name: "matchView"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                rename: "subject"
            }
            since: 6.5
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QRegularExpression___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QRegularExpressionMatch"
        ModifyFunction{
            signature: "QRegularExpressionMatch(QRegularExpressionMatch)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "captured(QStringView) const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "capturedEnd(QStringView) const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "capturedLength(QStringView) const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "capturedStart(QStringView) const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "capturedView(QStringView) const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "hasCaptured(QStringView) const"
            remove: RemoveFlag.All
            since: [6, 3]
            until: 6.7
        }
        ModifyFunction{
            signature: "captured(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "capturedEnd(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "capturedLength(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "capturedStart(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "capturedView(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hasCaptured(QAnyStringView) const"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "capturedView(int) const"
            remove: RemoveFlag.All
        }
    }

    ValueType{
        name: "QRegularExpressionMatchIterator"

        Rejection{
            functionName: "begin"
        }

        Rejection{
            functionName: "end"
        }
        implementing: "Iterable<@NonNull QRegularExpressionMatch>, java.util.Iterator<@NonNull QRegularExpressionMatch>"
        ModifyFunction{
            signature: "QRegularExpressionMatchIterator(QRegularExpressionMatchIterator)"
            remove: RemoveFlag.All
        }
        InjectCode{
            InsertTemplate{
                name: "core.self_iterator"
                Replace{
                    from: "%ELEMENT_TYPE"
                    to: "@NonNull QRegularExpressionMatch"
                }
            }
        }
    }

    ValueType{
        name: "QUrlQuery"
    }

    ValueType{
        name: "QTimeZone"
        noImplicitConstructors: true

        Rejection{
            enumName: "enum_1"
        }

        EnumType{
            name: "TimeType"
        }

        EnumType{
            name: "NameType"
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: String.raw`// No known zone > 12 hrs West of Greenwich (Baker Island, USA)
public static final int MinUtcOffsetSecs = -14 * 3600;
// No known zone > 14 hrs East of Greenwich (Kiritimati, Christmas Island, Kiribati)
public static final int MaxUtcOffsetSecs = +14 * 3600;`}
            until: 6.5
        }

        ValueType{
            name: "OffsetData"
        }

        EnumType{
            name: "Initialization"
            since: [6,5]
        }
    }


    ObjectType{
        name: "QStandardPaths"

        EnumType{
            name: "LocateOption"
        }

        EnumType{
            name: "StandardLocation"
            RejectEnumValue{
                name: "DataLocation"
            }
        }
        ModifyFunction{
            signature: "findExecutable(const QString &, const QStringList &)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new java.util.ArrayList<String>()"
                }
            }
        }
    }

    ObjectType{
        name: "QSaveFile"
        ModifyFunction{
            signature: "close()"
            throwing: "QNoImplementationException"
        }
    }


    ObjectType{
        name: "QMimeDatabase"

        EnumType{
            name: "MatchMode"
        }
        ModifyFunction{
            signature: "mimeTypeForFile(QFileInfo,QMimeDatabase::MatchMode)const"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
    }

    ObjectType{
        name: "QEventLoopLocker"
        implementing: "java.lang.AutoCloseable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QEventLoopLocker(QEventLoop*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcWatched"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QEventLoopLocker(QThread*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcWatched"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "swap(QEventLoopLocker&)"
            InjectCode{
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                        Object __rcWatched = this.__rcWatched;
                        this.__rcWatched = %1.__rcWatched;
                        %1.__rcWatched = __rcWatched;`}
            }
            since: 6.7
        }
    }

    ObjectType{
        name: "QDirIterator"
        EnumType{
            name: "IteratorFlag"
        }
        ModifyFunction{
            signature: "QDirIterator(QDir,QDirIterator::IteratorFlags)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
        implementing: "Iterable<@NonNull String>, java.util.Iterator<@NonNull String>"
        InjectCode{
            InsertTemplate{
                name: "core.self_iterator"
                Replace{
                    from: "%ELEMENT_TYPE"
                    to: "@NonNull String"
                }
            }
        }
    }


    ObjectType{
        name: "QAbstractItemModel"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        EnumType{
            name: "LayoutChangeHint"
        }
        EnumType{
            name: "CheckIndexOption"
        }
        isValueOwner: true
        /*ModifyFunction{
            signature: "data(const QModelIndex&, int) const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = CoreAPI::convertVariant(%env, this, %in);"}
                }
            }
            since: [6, 12]
        }
        ModifyFunction{
            signature: "itemData(const QModelIndex&) const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = CoreAPI::convertItemData(%env, this, %in);"}
                }
            }
            since: [6, 12]
        }
        ModifyFunction{
            signature: "headerData(int, Qt::Orientation, int) const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = CoreAPI::convertVariant(%env, this, %in);"}
                }
            }
            since: [6, 12]
        }*/
        ModifyFunction{
            signature: "beginInsertColumns(const QModelIndex &, int, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "parentV"}
                ArgumentMap{index: 2; metaName: "firstV"}
                ArgumentMap{index: 3; metaName: "lastV"}
                Text{content: String.raw`if(firstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first>=0 expected: first=%1").arg(firstV) QTJAMBI_STACKTRACEINFO );
if(lastV < firstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last >= first expected: first=%1, last=%2").arg(firstV).arg(lastV) QTJAMBI_STACKTRACEINFO );
int count = columnCount(__qt_parentV);
if(firstV > count)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first <= columnCount(parent) expected: first=%1, columnCount=%2").arg(firstV, count) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginInsertRows(const QModelIndex &, int, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "parentV"}
                ArgumentMap{index: 2; metaName: "firstV"}
                ArgumentMap{index: 3; metaName: "lastV"}
                Text{content: String.raw`if(firstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first>=0 expected: first=%1").arg(firstV) QTJAMBI_STACKTRACEINFO );
if(lastV < firstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last >= first expected: first=%1, last=%2").arg(firstV).arg(lastV) QTJAMBI_STACKTRACEINFO );
int count = rowCount(__qt_parentV);
if(firstV > count)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first <= rowCount(parent) expected: first=%1, rowCount=%2").arg(firstV).arg(count) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginRemoveColumns(const QModelIndex &, int, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "parentV"}
                ArgumentMap{index: 2; metaName: "firstV"}
                ArgumentMap{index: 3; metaName: "lastV"}
                Text{content: String.raw`if(firstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first>=0 expected: first=%1").arg(firstV) QTJAMBI_STACKTRACEINFO );
if(lastV < firstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last >= first expected: first=%1, last=%2").arg(firstV).arg(lastV) QTJAMBI_STACKTRACEINFO );
int count = columnCount(__qt_parentV);
if(lastV >= count)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last <= columnCount(parent) expected: last=%1, columnCount=%2").arg(firstV).arg(count) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginRemoveRows(const QModelIndex &, int, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "parentV"}
                ArgumentMap{index: 2; metaName: "firstV"}
                ArgumentMap{index: 3; metaName: "lastV"}
                Text{content: String.raw`if(firstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("first>=0 expected: first=%1").arg(firstV) QTJAMBI_STACKTRACEINFO );
if(lastV < firstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last >= first expected: first=%1, last=%2").arg(firstV).arg(lastV) QTJAMBI_STACKTRACEINFO );
int count = rowCount(__qt_parentV);
if(lastV >= count)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("last < rowCount(parent) expected: last=%1, rowCount=%2").arg(lastV).arg(count) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginMoveColumns(const QModelIndex &, int, int, const QModelIndex &, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "sourceParentV"}
                ArgumentMap{index: 2; metaName: "sourceFirstV"}
                ArgumentMap{index: 3; metaName: "sourceLastV"}
                ArgumentMap{index: 4; metaName: "destinationParentV"}
                ArgumentMap{index: 5; metaName: "destinationChildV"}
                Text{content: String.raw`if(sourceFirstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("sourceFirst>=0 expected: sourceFirst=%1").arg(sourceFirstV) QTJAMBI_STACKTRACEINFO );
if(sourceLastV < sourceFirstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("sourceLast >= sourceFirst expected: sourceFirst=%1, sourceLast=%2").arg(sourceFirstV).arg(sourceLastV) QTJAMBI_STACKTRACEINFO );
if(destinationChildV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("destinationChild>=0 expected: destinationChild=%1").arg(destinationChildV) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginMoveRows(const QModelIndex &, int, int, const QModelIndex &, int)"
            access: Modification.NonFinal
            threadAffinity: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "sourceParentV"}
                ArgumentMap{index: 2; metaName: "sourceFirstV"}
                ArgumentMap{index: 3; metaName: "sourceLastV"}
                ArgumentMap{index: 4; metaName: "destinationParentV"}
                ArgumentMap{index: 5; metaName: "destinationChildV"}
                Text{content: String.raw`if(sourceFirstV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("sourceFirst>=0 expected: sourceFirst=%1").arg(sourceFirstV) QTJAMBI_STACKTRACEINFO );
if(sourceLastV < sourceFirstV)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("sourceLast >= sourceFirst expected: sourceFirst=%1, sourceLast=%2").arg(sourceFirstV).arg(sourceLastV) QTJAMBI_STACKTRACEINFO );
if(destinationChildV<0)
    JavaException::raiseIndexOutOfBoundsException(%env, QString("destinationChild>=0 expected: destinationChild=%1").arg(destinationChildV) QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "beginResetModel()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "endInsertColumns()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "endInsertRows()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "endRemoveColumns()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "endRemoveRows()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "endResetModel()"
            access: Modification.NonFinal
            threadAffinity: true
        }
        ModifyFunction{
            signature: "parent()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "createIndex(int, int, const void*) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "multiData(const QModelIndex &, QModelRoleDataSpan) const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "idx"}
                Text{content: String.raw`if(!%this->checkIndex(__qt_idx, QAbstractItemModel::CheckIndexOption::IndexIsValid))
    JavaException::raiseIllegalArgumentException(%env, "Index not allowed." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "match(QModelIndex,int,QVariant,int,Qt::MatchFlags)const"
            ModifyArgument{
                index: 5
                ReplaceDefaultExpression{
                    expression: "Qt.MatchFlag.MatchStartsWith, Qt.MatchFlag.MatchWrap"
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QAbstractItemModel___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "mimeData(QList<QModelIndex>)const"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
        ModifyFunction{
            signature: "canDropMimeData(const QMimeData *, Qt::DropAction,int, int, const QModelIndex &)const"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
            }
        }
        ModifyFunction{
            signature: "dataChanged(QModelIndex, QModelIndex, QList<int>)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "topLeftV"}
                ArgumentMap{index: 2; metaName: "bottomRightV"}
                Text{content: String.raw`
    QModelIndex topLeftParent = topLeftV!=null ? topLeftV.parent() : new QModelIndex();
    QModelIndex bottomRightParent = bottomRightV!=null ? bottomRightV.parent() : new QModelIndex();
    if(!topLeftParent.equals(bottomRightParent))
        throw new IllegalArgumentException("topLeft and bottomRight must not have different parent indexes.");`}
            }
        }
        ModifyFunction{
            signature: "compareData(QVariant,QVariant,QCollator)"
            ModifyArgument{
                index: 0
                replaceType: "int"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "jint %out = QtOrderingPrivate::toUnderlying(%in);"}
                }
            }
            since: [6,12]
        }
    }

    ObjectType{
        name: "QAbstractListModel"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "parent()const"
            remove: RemoveFlag.All
        }
    }

    ObjectType{
        name: "QAbstractTableModel"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "parent()const"
            remove: RemoveFlag.All
        }
    }

    ObjectType{
        name: "QStringListModel"
    }

//    ValueType{
//        name: "QUrlTwoFlags"
//        disableNativeIdUsage: true
//        generate: false
//    }
    Rejection{className: "QUrlTwoFlags"}

    ValueType{
        name: "QUrl"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/Template2Cast"
                location: Include.Global
            }
            Include{
                fileName: "qtjambi_cast.h"
                location: Include.Local
            }
        }

        ValueType{
            name: "FormattingOptions"
            disableNativeIdUsage: true
            generate: false
        }

        EnumType{
            name: "UserInputResolutionOption"
        }

        EnumType{
            name: "UrlFormattingOption"
            implementing: "FormattingOption"
        }

        EnumType{
            name: "ComponentFormattingOption"
            implementing: "FormattingOption"
        }

        EnumType{
            name: "ParsingMode"
        }

        EnumType{
            name: "AceProcessingOption"
            since: [6, 3]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QUrl___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "toStringList(const QList<QUrl> &,QUrl::FormattingOptions)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new FormattingOptions(ComponentFormattingOption.PrettyDecoded)"
                }
            }
        }
        ModifyFunction{
            signature: "toDisplayString(QUrl::FormattingOptions) const"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "new FormattingOptions(ComponentFormattingOption.PrettyDecoded)"
                }
            }
        }
        ModifyFunction{
            signature: "toEncoded(QUrl::FormattingOptions) const"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "new FormattingOptions(ComponentFormattingOption.PrettyDecoded)"
                }
            }
        }
        ModifyFunction{
            signature: "url(QUrl::FormattingOptions) const"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "new FormattingOptions(ComponentFormattingOption.PrettyDecoded)"
                }
            }
        }
        ModifyFunction{
            signature: "toString(QUrl::FormattingOptions) const"
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "new FormattingOptions(ComponentFormattingOption.PrettyDecoded)"
                }
            }
        }
    }

    GlobalFunction{
        signature: "operator|=(QUrl::FormattingOptions&,QUrl::ComponentFormattingOptions)"
        remove: RemoveFlag.All
    }

    ValueType{
        name: "QFileInfo"
        ExtraIncludes{
            Include{
                fileName: "QDateTime"
                location: Include.Global
            }
            Include{
                fileName: "QDir"
                location: Include.Global
            }
        }
    }

    InterfaceType{
        name: "QFactoryInterface"
    }

    ValueType{
        name: "QByteArrayView"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/BufferAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/StringAPI"
                location: Include.Global
            }
        }
        Rejection{functionName: "back"}
        Rejection{functionName: "front"}
        Rejection{functionName: "empty"}

        IteratorType{
            name: "const_iterator"
            javaName: "QByteArrayView$ConstIterator"
        }
        IteratorType{
            name: "const_reverse_iterator"
            javaName: "QByteArrayView$ConstReverseIterator"
        }
        TypeAliasType{
            name: "pointer"
        }
        TypeAliasType{
            name: "const_pointer"
        }
        TypeAliasType{
            name: "value_type"
        }
        ImplicitCast{from: "io.qt.core.@NonNull QByteArray"}
        ImplicitCast{from: "java.nio.@NonNull ByteBuffer"}
        ImplicitCast{from: "byte @NonNull[]"}
        ModifyFunction{
            signature: "begin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rbegin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rend()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "crbegin()const"
            Delegate{name: "rbegin"}
            Delegate{name: "reverseBegin"}
            Delegate{name: "constReverseBegin"}
        }
        ModifyFunction{
            signature: "crend()const"
            Delegate{name: "rend"}
            Delegate{name: "reverseEnd"}
            Delegate{name: "constReverseEnd"}
        }
        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "begin"}
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "end"}
            Delegate{name: "constEnd"}
        }
        ModifyFunction{
            signature: "QByteArrayView(QByteArrayView)"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    __rcSource = %1==null ? null : %1.__rcSource;
                    if(__rcSource instanceof Purger)
                        ((Purger)__rcSource).register(this);`}
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Clone
            Text{content: String.raw`
                clone.__rcSource = __rcSource;
                if(clone.__rcSource instanceof Purger)
                    ((Purger)clone.__rcSource).register(clone);`}
        }
        ModifyFunction{
            signature: "operator std::string_view()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView(std::nullptr_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView<Byte,true>(const Byte*)"
            remove: RemoveFlag.All
            since: 6.9
            until: [6,10,2]
        }
        ModifyFunction{
            signature: "QByteArrayView<Byte,true>(const Byte*,qsizetype)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView<Byte,true>(const Byte*,const Byte*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView<Pointer,true>(Pointer)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView<ByteArray,true>(ByteArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QByteArrayView<Container,true>(Container)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromArray<Byte,Size,true>(const Byte(&)[Size])"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare(QByteArrayView,Qt::CaseSensitivity)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
            since: 6.2
        }
        ModifyFunction{
            signature: "endsWith(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "startsWith(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "count(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "indexOf(QByteArrayView,qsizetype)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "lastIndexOf(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
            since: 6.2
        }
        ModifyFunction{
            signature: "lastIndexOf(QByteArrayView,qsizetype)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "operator==(QByteArrayView,QByteArrayView)"
            ModifyArgument{
                index: 2
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "operator<(QByteArrayView,QByteArrayView)"
            ModifyArgument{
                index: 2
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }

        ModifyFunction{
            signature: "constData()const"
            rename: "toArray"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                AsArray{
                    lengthExpression: "%this->size()"
                }
            }
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                        if(index<0 || index>size())
                            throw new IndexOutOfBoundsException(""+index);`}
            }
        }
        ModifyFunction{
            signature: "toLong(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toLongLong(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toUInt(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toULong(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toULongLong(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toUShort(bool*, int) const"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "data() const"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->size()"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QByteArrayView___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "toShort(bool*, int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toInt(bool*, int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toDouble(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
            since: [6, 3]
        }
        ModifyFunction{
            signature: "toFloat(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
            since: [6, 3]
        }
        ModifyFunction{
            signature: "operator==(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator!=(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator<(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator>(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator<=(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator>=(QByteArrayView,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator==(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QByteArrayView,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
    }

    ValueType{
        name: "QByteArray"
        Rejection{functionName: "empty"}
        Rejection{functionName: "fromStdString"}
        Rejection{functionName: "reallocData"}
        Rejection{functionName: "reallocGrowData"}
        Rejection{functionName: "toStdString"}
        Rejection{className: "Data"}
        Rejection{className: "DataPointer"}

        ImplicitCast{from: "byte @NonNull[]"}

        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/StringAPI"
                location: Include.Global
            }
        }

        EnumType{
            name: "Base64Option"
            RejectEnumValue{
                name: "KeepTrailingEquals"
            }
            RejectEnumValue{
                name: "IgnoreBase64DecodingErrors"
            }
        }

        EnumType{
            name: "Base64DecodingStatus"
        }

        ValueType{
            name: "FromBase64Result"
            ModifyFunction{
                signature: "operator bool() const"
                rename: "isOk"
            }
            ModifyFunction{
                signature: "operator*()"
                remove: RemoveFlag.All
            }
            ModifyFunction{
                signature: "operator*()const"
                remove: RemoveFlag.All
            }
        }
        ModifyFunction{
            signature: "isSharedWith(QByteArray)const"
            ModifyArgument{
                index: 1
                NoNullPointer{}
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "operator std::string_view()const"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "front()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "back()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(ulong, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(long, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(ulong, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(qulonglong, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(long, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(long, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "begin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "count()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "data()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(uint,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(qulonglong,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator const char *()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator const void *()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator==(QByteArray,std::nullptr_t)"
            access: Modification.Private
        }
        ModifyFunction{
            signature: "operator<(QByteArray,const char*)"
            ModifyArgument{
                index: 2
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QByteArrayView"
                }
                AddImplicitCall{type: "byte @NonNull[]"}
                AddImplicitCall{type: "java.nio.@NonNull ByteBuffer"}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QByteArrayView& %out = qtjambi_cast<const QByteArrayView&>(%env, %in);"}
                }
            }
            Remove{
                since: 6.8
                until: 6.9
            }
        }
        ModifyFunction{
            signature: "operator<(QByteArray,QByteArray)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "operator=(QByteArray)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "append(QByteArray)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "append(QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "prepend(QByteArray)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "prepend(QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "insert(qsizetype,QByteArray)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "insert(qsizetype,QByteArrayView)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "replace(QByteArrayView,QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
            ModifyArgument{
                index: 2
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "replace(qsizetype,qsizetype,QByteArrayView)"
            ModifyArgument{
                index: 3
                noImplicitCalls: true
                AddImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "compare(QByteArrayView,Qt::CaseSensitivity)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "contains(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "count(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "indexOf(QByteArrayView,qsizetype)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "lastIndexOf(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
            since: 6.2
        }
        ModifyFunction{
            signature: "lastIndexOf(QByteArrayView,qsizetype)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "endsWith(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "startsWith(QByteArrayView)const"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "operator==(QByteArray,const char*)"
            ModifyArgument{
                index: 2
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QByteArrayView"
                }
                AddImplicitCall{type: "byte @NonNull[]"}
                AddImplicitCall{type: "java.nio.@NonNull ByteBuffer"}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QByteArrayView& %out = qtjambi_cast<const QByteArrayView&>(%env, %in);"}
                }
            }
            Remove{
                since: 6.8
                until: 6.9
            }
        }
        ModifyFunction{
            signature: "operator==(QByteArray,QByteArrayView)"
            ModifyArgument{
                index: 2
                AddImplicitCall{
                    type: "java.lang.@NonNull String"
                }
            }
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator!=(QByteArray,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QByteArray,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator<=(QByteArray,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator>=(QByteArray,const char*)"
            remove: RemoveFlag.All
            since: 6.8
            until: 6.9
        }
        ModifyFunction{
            signature: "operator!=(const char*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(QByteArray,QByteArray)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
            }
        }
        ModifyFunction{
            signature: "operator==(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QByteArray,char16_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "push_back(char)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "push_back(const QByteArray&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "push_back(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "push_front(char)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "push_front(const QByteArray&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "push_front(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(uint,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(qulonglong,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(ushort,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLong(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLongLong(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUInt(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULong(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULongLong(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUShort(bool*, int) const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{// in favor of operator+
            signature: "operator+=(QByteArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{// in favor of operator+
            signature: "operator+=(QByteArrayView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+<>(QByteArrayView)"
            remove: RemoveFlag.All
            since: 6.9
        }
        ModifyFunction{// in favor of operator+
            signature: "operator+=(char)"
            remove: RemoveFlag.All
        }
        ModifyFunction{// in favor of operator+
            signature: "operator+=(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "simplified_helper(const QByteArray &)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toLower_helper(const QByteArray &)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUpper_helper(const QByteArray &)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "trimmed_helper(const QByteArray &)"
            remove: RemoveFlag.All
        }
        FunctionalType{
            name: "Predicate"
            generate: false
            using: "std::function<bool(char)>"
        }
        ModifyFunction{
            signature: "removeIf<Predicate>(Predicate)"
            Instantiation{
                Argument{
                    type: "std::function<bool(char)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = std::bind(Java::QtCore::QByteArray$Predicate::test, %env, %in, std::placeholders::_1);"}
                    }
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QByteArray___"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.Java
            since: [6, 3]
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QByteArray_63__"
                quoteBeforeLine: "}// class"
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/BufferAPI"
                location: Include.Global
            }
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "toShort(bool*, int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toInt(bool*, int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toDouble(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toFloat(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "QByteArray(QByteArrayView)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
            since: 6.8
        }
        ModifyFunction{
            signature: "QByteArray(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "append(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "prepend(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "prepend(const char*, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "replace(qsizetype, qsizetype, const char *, qsizetype)"
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "insert(qsizetype, const char *, qsizetype)"
            ModifyArgument{
                index: 2
                AsBuffer{
                    lengthParameter: 3
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "replace(const char*,qsizetype,const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "setNum(float,char,int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
            }
        }
        ModifyFunction{
            signature: "setNum(double,char,int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
            }
        }
        ModifyFunction{
            signature: "fromRawData(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "setRawData(const char*,qsizetype)"
            access: Modification.Protected
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "data() const"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->capacity()"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(%this->size()<%this->capacity())
                            PersistentDataJBuffer::setLimit(%env, __java_return_value, jsize(%this->size()));`}
            }
        }
        ModifyFunction{
            signature: "constData()const"
            rename: "toArray"
            Delegate{
                name: "toByteArray"
                deprecated: true
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                AsArray{
                    lengthExpression: "%this->size()"
                }
            }
        }
        ModifyFunction{
            signature: "operator=(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(QByteArray)"
            Delegate{
                name: "set"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                InhibitImplicitCall{
                    type: "byte[]"
                    since: 6.6
                }
                AddImplicitCall{
                    type: "java.nio.@Nullable ByteBuffer"
                    until: 6.5
                }
                AddImplicitCall{
                    type: "java.lang.@NonNull String"
                }
            }
        }
        ModifyFunction{
            signature: "fromBase64(const QByteArray &, QByteArray::Base64Options)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
                AddImplicitCall{type: "java.nio.@Nullable ByteBuffer"}
            }
        }
        ModifyFunction{
            signature: "fromBase64Encoding(const QByteArray &, QByteArray::Base64Options)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
                AddImplicitCall{type: "java.nio.@Nullable ByteBuffer"}
            }
        }
        ModifyFunction{
            signature: "operator[](qsizetype)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                        if(index<0 || index>size())
                            throw new IndexOutOfBoundsException(""+index);`}
            }
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                        if(index<0 || index>size())
                            throw new IndexOutOfBoundsException(""+index);`}
            }
        }

        IteratorType{
            name: "const_iterator"
            javaName: "QByteArray$ConstIterator"
        }
        IteratorType{
            name: "iterator"
            javaName: "QByteArray$Iterator"
            isConst: false
        }
        IteratorType{
            name: "reverse_iterator"
            javaName: "QByteArray$ReverseIterator"
        }
        IteratorType{
            name: "const_reverse_iterator"
            javaName: "QByteArray$ConstReverseIterator"
        }

        ModifyFunction{
            signature: "constBegin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constEnd()const"
            remove: RemoveFlag.All
        }

        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "constEnd"}
        }

        ModifyFunction{
            signature: "rbegin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rend()const"
            remove: RemoveFlag.All
        }

        ModifyFunction{
            signature: "rbegin()"
            Delegate{name: "reverseBegin"}
        }
        ModifyFunction{
            signature: "rend()"
            Delegate{name: "reverseEnd"}
        }

        ModifyFunction{
            signature: "crbegin()const"
            Delegate{name: "constReverseBegin"}
        }
        ModifyFunction{
            signature: "crend()const"
            Delegate{name: "constReverseEnd"}
        }
    }

    GlobalFunction{
        signature: "qCompress(QByteArray, int)"
        targetType: "QByteArray"
        ModifyArgument{
            index: 1
            noImplicitCalls: true
        }
    }

    GlobalFunction{
        signature: "qUncompress(QByteArray)"
        targetType: "QByteArray"
        ModifyArgument{
            index: 1
            noImplicitCalls: true
        }
    }

    GlobalFunction{
        signature: "qChecksum(QByteArrayView, Qt::ChecksumType)"
        targetType: "QByteArrayView"
    }

    GlobalFunction{
        signature: "qChecksum(const char*, qsizetype, Qt::ChecksumType)"
        targetType: "QByteArray"
        ModifyArgument{
            index: 1
            AsBuffer{
                lengthParameter: 2
                AsArray{}
            }
        }
    }

    GlobalFunction{
        signature: "qUncompress(const uchar*, qsizetype)"
        targetType: "QByteArray"
        ModifyArgument{
            index: 1
            AsBuffer{
                lengthParameter: 2
                AsArray{}
            }
        }
    }

    GlobalFunction{
        signature: "qCompress(const uchar*, qsizetype, int)"
        targetType: "QByteArray"
        ModifyArgument{
            index: 1
            AsBuffer{
                lengthParameter: 2
                AsArray{}
            }
        }
    }

    ValueType{
        name: "QTextBoundaryFinder"
        EnumType{
            name: "BoundaryReason"
        }

        EnumType{
            name: "BoundaryType"
        }
        ModifyFunction{
            signature: "QTextBoundaryFinder(QTextBoundaryFinder::BoundaryType,const QChar*,qsizetype,unsigned char*,qsizetype)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QTextBoundaryFinder(QTextBoundaryFinder::BoundaryType, QStringView, unsigned char *, qsizetype)"
            remove: RemoveFlag.All
        }
    }

    ValueType{
        name: "QEasingCurve"
        FunctionalType{
            name: "EasingFunction"
        }

        EnumType{
            name: "Type"
        }
        ModifyFunction{
            signature: "setCustomType(QEasingCurve::EasingFunction)"
            ModifyArgument{
                index: 1
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Cpp
                }
            }
        }
    }

    ValueType{
        name: "QItemSelection"
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
namespace QtJambiPrivate{
    template<>
    struct supports_less_than<QItemSelection> : std::false_type{};
    template<>
    struct supports_stream_operators<QItemSelection> : std::false_type{};
    template<>
    struct supports_streamin<QDebug&,QItemSelection> : std::false_type{};
}`}
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QItemSelection___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QItemSelection(QItemSelection)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "split(QItemSelectionRange,QItemSelectionRange,QItemSelection*)"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QItemSelection"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jobject>(%env, std::move(result));"}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QItemSelection result;
                            QItemSelection * %out = &result;`}
                }
            }
        }
    }

    ValueType{
        name: "QItemSelectionRange"
        threadAffinity: "model()"
    }

    ObjectType{
        name: "QItemSelectionModel"
        EnumType{
            name: "SelectionFlag"
        }
        ModifyFunction{
            signature: "model()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setModel(QAbstractItemModel*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
    }

    ObjectType{
        name: "QAbstractAnimation"

        EnumType{
            name: "State"
        }

        EnumType{
            name: "DeletionPolicy"
        }

        EnumType{
            name: "Direction"
        }
    }

    ObjectType{
        name: "QVariantAnimation"
        Rejection{className: "Interpolator"}
        Rejection{functionName: "qRegisterAnimationInterpolator"}
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QVariantAnimation__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QAnimationGroup"
        ModifyFunction{
            signature: "addAnimation(QAbstractAnimation*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "removeAnimation(QAbstractAnimation*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "insertAnimation(int,QAbstractAnimation*)"
            ModifyArgument{
                index: 2
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "takeAnimation(int)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
    }

    ObjectType{
        name: "QPauseAnimation"
    }

    ObjectType{
        name: "QParallelAnimationGroup"
    }

    ObjectType{
        name: "QSequentialAnimationGroup"
    }

    ObjectType{
        name: "QPropertyAnimation"
        ModifyFunction{
            signature: "setTargetObject(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPropertyAnimation__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QAbstractProxyModel"
        ExtraIncludes{
            Include{
                fileName: "QItemSelection"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "setSourceModel(QAbstractItemModel *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "createSourceIndex(int,int,void*)const"
            remove: RemoveFlag.All
            since: [6, 2]
        }
    }

    ObjectType{
        name: "QSortFilterProxyModel"
        ModifyFunction{
            signature: "parent()const"
            remove: RemoveFlag.All
        }
        ExtraIncludes{
            Include{
                fileName: "QItemSelection"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "setSourceModel(QAbstractItemModel *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    ObjectType{
        name: "QIdentityProxyModel"
        ExtraIncludes{
            Include{
                fileName: "QItemSelection"
                location: Include.Global
            }
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QSize"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "setSourceModel(QAbstractItemModel *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "match(QModelIndex, int, QVariant, int, Qt::MatchFlags) const"
            ModifyArgument{
                index: 5
                RemoveDefaultExpression{
                }
            }
        }
    }

    ValueType{
        name: "QMargins"
        ModifyFunction{// don't provide assignment operator in favor to operator-
            signature: "operator-=(int)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(int)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator*=(int)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(int)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator*=(qreal)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator-=(const QMargins &)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(const QMargins &)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator|(const QMargins &,const QMargins &)"
            rename: "maximum"
        }
    }

    ValueType{
        name: "QMarginsF"
        ModifyFunction{// don't provide assignment operator in favor to operator-
            signature: "operator-=(qreal)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(qreal)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator*=(qreal)"
            rename: "multiply"
        }
        ModifyFunction{
            signature: "operator/=(qreal)"
            rename: "divide"
        }
        ModifyFunction{
            signature: "operator-=(const QMarginsF &)"
            rename: "subtract"
        }
        ModifyFunction{
            signature: "operator+=(const QMarginsF &)"
            rename: "add"
        }
        ModifyFunction{
            signature: "operator|(const QMarginsF &,const QMarginsF &)"
            rename: "maximum"
        }
    }

    ObjectType{
        name: "QXmlStreamEntityResolver"
    }

    ObjectType{
        name: "QAbstractEventDispatcherV2"
        since: 6.8
    }
    CodeTemplate{
        name: "nativeevent.message.property"
        Text{content: String.raw`
            @QtUninvokable
            public TYPE METHOD() {
                return METHOD(ne.__qt_directLink);
            }
            @QtUninvokable
            private static native TYPE METHOD(long __this__directLink);
            `}
    }
    CodeTemplate{
        name: "nativeevent.message.static.property"
        Text{content: String.raw`
            @QtUninvokable
            public static native TYPE METHOD();
            `}
    }
    ObjectType{
        name: "QNativeEvent"
        forceFinal: true
        noMetaType: true
        notCloneable: true
        notAssignable: true
        asDirectLink: true
        defaultSuperClass: "java.lang.Object"
        InjectCode{
            position: Position.CommentIntro
            Text{content: String.raw`<p>Class representing arguments of <a href="https://doc.qt.io/qt/qabstractnativeeventfilter.html#nativeEventFilter"><code>QAbstractNativeEventFilter::<wbr/>nativeEventFilter(QByteArray,<wbr/>void*,<wbr/>qintptr*)</code></a></p>`}
        }
        ModifyFunction{
            signature: "eventType()const"
            InjectCode{
                position: Position.Beginning
                Text{content: String.raw`
                    if(_qt_eventType!=null && !_qt_eventType.isDisposed())
                        return _qt_eventType;`}
            }
            InjectCode{
                position: Position.End
                Text{content: String.raw`_qt_eventType = __qt_return_value;`}
            }
            InjectCode{
                position: Position.CommentIntro
                Text{content: String.raw`<p>See first argument of <a href="https://doc.qt.io/qt/qabstractnativeeventfilter.html#nativeEventFilter"><code>QAbstractNativeEventFilter::<wbr/>nativeEventFilter(QByteArray,<wbr/>void*,<wbr/>qintptr*)</code></a></p>`}
            }
        }
        ModifyFunction{
            signature: "setResult(qintptr)"
            InjectCode{
                position: Position.CommentIntro
                Text{content: String.raw`<p>See third argument of <a href="https://doc.qt.io/qt/qabstractnativeeventfilter.html#nativeEventFilter"><code>QAbstractNativeEventFilter::<wbr/>nativeEventFilter(QByteArray,<wbr/>void*,<wbr/>qintptr*)</code></a></p>`}
            }
        }
        ModifyFunction{
            signature: "acceptsResult()const"
            InjectCode{
                position: Position.CommentIntro
                Text{content: String.raw`<p>See third argument of <a href="https://doc.qt.io/qt/qabstractnativeeventfilter.html#nativeEventFilter"><code>QAbstractNativeEventFilter::<wbr/>nativeEventFilter(QByteArray,<wbr/>void*,<wbr/>qintptr*)</code></a></p>`}
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QNativeEvent__"
                quoteBeforeLine: "}// class"
            }
            Text{content: String.raw`
/**
 * <p>Java wrapper for <a href="https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-msg"><code>Windows MSG</code></a> structure</p>
 * @see QNativeEvent#message()
 */
public static final class MSG{
    private final QNativeEvent ne;
    private MSG(QNativeEvent ne){this.ne = ne;}
    @Override
    public int hashCode() {
        return ne.hashCode();
    }
    @Override
    public boolean equals(Object obj) {
        if (obj instanceof MSG){
            MSG other = (MSG) obj;
            return ne.equals(other.ne);
        }
        return false;
    }
`}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "long"} Replace{from: "METHOD"; to: "hwnd"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "message"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "long"} Replace{from: "METHOD"; to: "wParam"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "long"} Replace{from: "METHOD"; to: "lParam"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "time"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "@NonNull QPoint"} Replace{from: "METHOD"; to: "point"}}
            Text{content: String.raw`
    @QtUninvokable
    private static native java.nio.ByteBuffer asBuffer(long __this__directLink);
    @QtUninvokable
    public java.nio.@NonNull ByteBuffer asBuffer(){
         if(ne._rc_buffer==null)
              ne._rc_buffer = asBuffer(ne.__qt_directLink);
         return ne._rc_buffer;
    }
}

/**
 * <p>Java wrapper for <a href="https://developer.apple.com/documentation/appkit/nsevent"><code>MacOS NSEvent</code></a> structure</p>
 * @see QNativeEvent#message()
 */
public static final class NSEvent{
    private final QNativeEvent ne;
    private NSEvent(QNativeEvent ne){this.ne = ne;}
    @Override
    public int hashCode() {
        return ne.hashCode();
    }
    @Override
    public boolean equals(Object obj) {
        if (obj instanceof MSG){
            MSG other = (MSG) obj;
            return ne.equals(other.ne);
        }
        return false;
    }
`}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "buttonNumber"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "clickCount"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "long"} Replace{from: "METHOD"; to: "associatedEventsMask"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "modifierFlags"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "type"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "short"} Replace{from: "METHOD"; to: "subtype"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "@Nullable String"} Replace{from: "METHOD"; to: "characters"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "@Nullable String"} Replace{from: "METHOD"; to: "charactersIgnoringModifiers"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "@NonNull QPointF"} Replace{from: "METHOD"; to: "locationInWindow"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "timestamp"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "long"} Replace{from: "METHOD"; to: "window"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "short"} Replace{from: "METHOD"; to: "keyCode"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "deltaX"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "deltaY"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "deltaZ"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "boolean"} Replace{from: "METHOD"; to: "hasPreciseScrollingDeltas"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "scrollingDeltaX"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "scrollingDeltaY"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "momentumPhase"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "boolean"} Replace{from: "METHOD"; to: "isDirectionInvertedFromDevice"}}
            InsertTemplate{name: "nativeevent.message.property"; indents: 1; Replace{from: "TYPE"; to: "boolean"} Replace{from: "METHOD"; to: "isARepeat"}}
            InsertTemplate{name: "nativeevent.message.static.property"; indents: 1; Replace{from: "TYPE"; to: "int"} Replace{from: "METHOD"; to: "doubleClickInterval"}}
            InsertTemplate{name: "nativeevent.message.static.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "keyRepeatInterval"}}
            InsertTemplate{name: "nativeevent.message.static.property"; indents: 1; Replace{from: "TYPE"; to: "double"} Replace{from: "METHOD"; to: "keyRepeatDelay"}}
            InsertTemplate{name: "nativeevent.message.static.property"; indents: 1; Replace{from: "TYPE"; to: "@NonNull QPointF"} Replace{from: "METHOD"; to: "mouseLocation"}}
            Text{content: String.raw`
    @QtUninvokable
    private static native java.nio.ByteBuffer asBuffer(long __this__directLink);
    @QtUninvokable
    public java.nio.@NonNull ByteBuffer asBuffer(){
         if(ne._rc_buffer==null)
              ne._rc_buffer = asBuffer(ne.__qt_directLink);
         return ne._rc_buffer;
    }
}`}
        }
    }

    ObjectType{
        name: "QAbstractNativeEventFilter"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/QNativeEvent"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "nativeEventFilter(QByteArray, void *, qintptr *)"
            noExcept: true
            blockExceptions: true
            ModifyArgument{
                index: 1
                rename: "event"
                ReplaceType{
                    modifiedType: "io.qt.core.QNativeEvent"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: String.raw`
                        QNativeEvent nativeEvent(%env, %in, %2, %3);
                        jobject %out = nativeEvent;`}
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        const QNativeEvent& nativeEvent = QNativeEvent::fromJavaObject(%env, %in);
                        const QByteArray & %out = nativeEvent.m_eventType;`}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`void *%out = nativeEvent.m_message;`}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`qintptr *%out = nativeEvent.m_result;`}
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QAbstractNativeEventFilter__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.JavaConctreteWrapper
            Text{content: String.raw`private Object _rc_filter;`}
        }
    }

    ObjectType{
        name: "QAbstractEventDispatcher"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "filterNativeEvent(QByteArray,void*,qintptr*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "instance(QThread*)"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = CoreAPI::convertQObjectToJavaObjectCppOwnership(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "interrupt()"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "wakeUp()"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "installNativeEventFilter(QAbstractNativeEventFilter *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcNativeEventFilters"
                    action: ReferenceCount.Add
                }
            }
        }
        ModifyFunction{
            signature: "removeNativeEventFilter(QAbstractNativeEventFilter *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcNativeEventFilters"
                    action: ReferenceCount.Take
                }
            }
        }
        ModifyFunction{
            signature: "registerSocketNotifier(QSocketNotifier *)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                threadAffinity: true
                NoNullPointer{
                }
                ReferenceCount{
                    variableName: "__rcSocketNotifier"
                    action: ReferenceCount.Add
                }
            }
        }
        ModifyFunction{
            signature: "unregisterSocketNotifier(QSocketNotifier *)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                threadAffinity: true
                NoNullPointer{
                }
                ReferenceCount{
                    variableName: "__rcSocketNotifier"
                    action: ReferenceCount.Take
                }
            }
        }
        ModifyFunction{
            signature: "unregisterTimer(int)"
            threadAffinity: true
        }
        ModifyFunction{
            signature: "unregisterTimers(QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                threadAffinity: true
            }
        }
        ModifyFunction{
            signature: "registerTimer(qint64, Qt::TimerType, QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 3
                threadAffinity: true
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                        if(%1 < 0){
                            throw new IllegalArgumentException("Timers cannot have negative intervals.");
                        }`}
            }
        }
        ModifyFunction{
            signature: "registerTimer(int, qint64, Qt::TimerType, QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 4
                threadAffinity: true
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                    if(%2 < 0){
                        throw new IllegalArgumentException("Timers cannot have negative intervals.");
                    }`}
            }
        }

        ValueType{
            name: "TimerInfo"
            CustomConstructor{
                type: CustomConstructor.Default
                Text{content: "new(placement) QAbstractEventDispatcher::TimerInfo{0, 0, Qt::PreciseTimer};"}
            }
            CustomConstructor{
                type: CustomConstructor.Copy
                Text{content: "new(placement) QAbstractEventDispatcher::TimerInfo{copy->timerId, copy->interval, copy->timerType};"}
            }
        }
        ValueType{
            name: "TimerInfoV2"
            CustomConstructor{
                type: CustomConstructor.Default
                Text{content: "new(placement) QAbstractEventDispatcher::TimerInfoV2{QAbstractEventDispatcher::Duration(0), Qt::TimerId::Invalid, Qt::PreciseTimer};"}
            }
            CustomConstructor{
                type: CustomConstructor.Copy
                Text{content: "new(placement) QAbstractEventDispatcher::TimerInfoV2{copy->interval, copy->timerId, copy->timerType};"}
            }
            since: 6.8
        }

        ModifyFunction{
            signature: "registerTimer(Qt::TimerId, QAbstractEventDispatcher::Duration, Qt::TimerType, QObject *)"
            access: Modification.NonFinal
            since: 6.8
        }
        ModifyFunction{
            signature: "unregisterTimer(Qt::TimerId)"
            access: Modification.NonFinal
            since: 6.8
        }
        ModifyFunction{
            signature: "timersForObject(QObject *) const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull List<io.qt.core.QAbstractEventDispatcher.@NonNull TimerInfoV2>"
                }
            }
            access: Modification.NonFinal
            since: 6.8
        }
        ModifyFunction{
            signature: "remainingTime(Qt::TimerId) const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.time.temporal.@NonNull TemporalAmount"
                }
            }
            access: Modification.NonFinal
            since: 6.8
        }
    }

    ValueType{
        name: "QVersionNumber"
        ExtraIncludes{
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "QVersionNumber<>(QList<int>&&)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "QVersionNumber<>(QList<int>)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "QVersionNumber(std::initializer_list<int>)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ImplicitCast{
            from: "int@NonNull []"
            since: 6.8
        }
        ValueType{
            name: "It"
            generate: false
        }
        IteratorType{
            name: "const_iterator"
            javaName: "QVersionNumber$ConstIterator"
        }
        IteratorType{
            name: "const_reverse_iterator"
            javaName: "QVersionNumber$ConstReverseIterator"
        }

        EnumType{
            name: "SegmentStorage"
        }
        CustomConstructor{
            type: CustomConstructor.Copy
            until: [6, 0]
            Text{content: "new(placement) QVersionNumber(copy->majorVersion(), copy->minorVersion(), copy->microVersion());"}
        }
        CustomConstructor{
            type: CustomConstructor.Copy
            since: [6, 1]
            Text{content: "new(placement) QVersionNumber(copy->segments());"}
        }

        ModifyFunction{
            signature: "crbegin()const"
            Delegate{name: "constReverseBegin"}
        }
        ModifyFunction{
            signature: "crend()const"
            Delegate{name: "constReverseEnd"}
        }

        ModifyFunction{
            signature: "fromString(QLatin1String, int *)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "fromString(QStringView, int *)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "fromString(const QString &, int *)"
            ModifyArgument{
                index: 2
                AsArray{
                    minLength: 1
                }
            }
            until: [6, 3]
        }
        ModifyFunction{
            signature: "fromString(QAnyStringView, qsizetype *)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "int @Nullable[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "qsizetype* %out = qtjambi_cast<qsizetype[1]>(%env, %scope, %in);"}
                }
            }
            since: [6, 4]
        }
    }

    ObjectType{
        name: "QEventLoop"
        EnumType{
            name: "ProcessEventsFlag"
        }
        ModifyFunction{
            signature: "wakeUp()"
            threadAffinity: false
        }
    }

    ObjectType{
        name: "QFile"
        ModifyFunction{
            signature: "rename(const QString &)"
            access: Modification.NonFinal
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
            Include{
                fileName: "QtJambi/ArrayAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/StringAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "open(int, QIODeviceBase::OpenMode, QFileDevice::FileHandleFlags)"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
                ReplaceType{
                    modifiedType: "java.io.FileDescriptor"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = Java::Runtime::FileDescriptor::fd(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "moveToTrash(const QString &, QString *)"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QString %in;
                        QString* %out = &%in;`}
                }
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QFile$TrashResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = Java::QtCore::QFile$TrashResult::newInstance(%env, jboolean(%in), qtjambi_cast<jstring>(%env, %2));"}
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFile__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QFileDevice"

        EnumType{
            name: "FileError"
        }

        EnumType{
            name: "FileTime"
        }

        EnumType{
            name: "FileHandleFlag"
        }

        EnumType{
            name: "Permission"
        }

        EnumType{
            name: "MemoryMapFlag"
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "map(qint64, qint64, QFileDevice::MemoryMapFlags)"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "qMin<qsizetype>(%2, %this->size()-%1)"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "unmap(uchar*)"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "result"
                }
                ArgumentMap{
                    index: 1
                    metaName: "buffer"
                }
                Text{content: "if(result && buffer!=null)\n    ((java.nio.Buffer)buffer).limit(0);"}
            }
        }
    }

    InterfaceType{
        name: "QIODeviceBase"
        noImpl: true

        EnumType{
            name: "OpenModeFlag"
        }
        ModifyFunction{
            signature: "QIODeviceBase()"
            remove: RemoveFlag.All
        }
    }

    ObjectType{
        name: "QIODevice"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        CodeTemplate{
            name: "QIODevice_toStream"
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QIODevice_template__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            InsertTemplate{
                name: "QIODevice_toStream"
                Replace{
                    from: "%SKIP1"
                    to: String.raw`
        @Override
        protected long skipData(long maxSize) {
            try {
                stream.skip(maxSize);
            } catch (java.io.IOException e) {
                return 0;
            }
            return super.skipData(maxSize);
        }`
                }
                Replace{
                    from: "%SKIP2"
                    to: String.raw`
        @Override
        protected long skipData(long maxSize) {
            return 0;
        }`
                }
            }
        }
        ModifyFunction{
            signature: "putChar(char)"
            rename: "putByte"
        }
        ModifyFunction{
            signature: "ungetChar(char)"
            rename: "ungetByte"
        }
        ModifyFunction{
            signature: "getChar(char*)"
            rename: "getByte"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Byte"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = %in ? qtjambi_cast<jobject>(%env, c) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            char c(0);
                            char * %out = &c;`}
                }
            }
        }
        ModifyFunction{
            signature: "write(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "peek(char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "read(char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "readLine(char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "write(const char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "readData(char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
        }
        ModifyFunction{
            signature: "writeData(const char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
        }
        ModifyFunction{
            signature: "readLineData(char*,qint64)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
        }
        ModifyFunction{
            signature: "write(QByteArray)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "readLineInto(QSpan<char>)"
            // attach result object to span argument
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "io.qt.core.@StrictNonNull QByteArray"}
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "%0"
                }
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: "%0.assignSource(%1);"}
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "readLineInto(QSpan<uchar>)"
            remove: RemoveFlag.All
            since: 6.9
        }
        ModifyFunction{
            signature: "readLineInto(QSpan<std::byte>)"
            remove: RemoveFlag.All
            since: 6.9
        }
    }

    ObjectType{
        name: "QCryptographicHash"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/BufferAPI"
                location: Include.Global
            }
        }

        EnumType{
            name: "Algorithm"
            RejectEnumValue{
                name: "RealSha3_224"
            }
            RejectEnumValue{
                name: "RealSha3_256"
            }
            RejectEnumValue{
                name: "RealSha3_384"
            }
            RejectEnumValue{
                name: "RealSha3_512"
            }
        }
        ModifyFunction{
            signature: "addData(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "addData(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "addData(QByteArray)"
            noImplicitArguments: true
            until: 6.2
        }
        ModifyFunction{
            signature: "addData(QByteArrayView)"
            noImplicitArguments: true
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "QByteArray"}
            }
            since: 6.3
        }
        ModifyFunction{
            signature: "hashInto(QSpan<std::byte>, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<uchar>, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<std::byte>, QSpan<const QByteArrayView>, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<uchar>, QSpan<const QByteArrayView>, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
    }

    ObjectType{
        name: "QSocketNotifier"

        EnumType{
            name: "Type"
        }
        ModifyFunction{
            signature: "setEnabled(bool)"
            threadAffinity: true
        }
        ModifyFunction{
            signature: "setEnabled(bool)"
            threadAffinity: true
        }
    }

    ObjectType{
        name: "QTemporaryFile"
        ModifyFunction{
            signature: "fileName()const"
            rename: "uniqueFilename"
        }
        ModifyFunction{
            signature: "createNativeFile(QFile &)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
        ModifyFunction{
            signature: "createNativeFile(const QString &)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
    }

    ObjectType{
        name: "QTemporaryDir"
    }

    ObjectType{
        name: "QMimeData"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QUrl"
                location: Include.Global
            }
        }
    }

    ObjectType{
        name: "QStringConverterBase"
        EnumType{
            name: "Flag"
        }
        ObjectType{
            name: "State"
            Rejection{fieldName: "clearFn"}
            Rejection{className: "ClearDataFn"}
            ModifyField{
                name: "flags"
                read: true
                write: false
            }
            ModifyFunction{
                signature: "State(QStringConverterBase::Flags)"
                ModifyArgument{
                    index: 1
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                                QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                                %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                    }
                }
                since: 6.4
            }
        }
        ModifyFunction{
            signature: "QStringConverterBase()"
            remove: RemoveFlag.All
            since: [6, 4]
        }
    }

    ObjectType{
        name: "QStringConverter"

        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QStringConverter___"
                quoteBeforeLine: "}// class"
            }
            since: [6, 11]
        }
        Rejection{
            className: "Interface"
        }
        Rejection{
            className: "Interface"
        }
        EnumType{
            name: "Encoding"
            RejectEnumValue{
                name: "LastEncoding"
            }
        }
        EnumType{
            name: "FinalizeResultError"
            since: [6,11]
        }
        Rejection{
            className: "FinalizeResultChar"
            since: [6,11]
        }
        ModifyFunction{
            signature: "QStringConverter(QStringConverter::Encoding,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
        }
        ModifyFunction{
            signature: "QStringConverter(const char*,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
            until: 6.7
        }
        ModifyFunction{
            signature: "QStringConverter(QAnyStringView,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.8
        }
        ModifyField{
            name: "state"
            read: true
            write: false
            ConversionRule{
                codeClass: CodeClass.NativeGetter
                Text{content: "jobject %out = qtjambi_cast<jobject>(%env, const_cast<QStringConverterBase::State*>(&%in));\n"
                            + "QtJambiAPI::registerDependency(%env, %out, __this_nativeId);"}
            }
        }
        ModifyFunction{
            signature: "encodingForHtml(QByteArrayView)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "encodingForData(QByteArrayView,char16_t)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
    }

    ObjectType{
        name: "QStringDecoder"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
            since: [6,11]
        }
        ObjectType{
            name: "EncodedData"
            template: true
            generate: false
        }
        ModifyFunction{
            signature: "QStringDecoder(QStringConverter::Encoding,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
        }
        ModifyFunction{
            signature: "QStringDecoder(const char*,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
            until: 6.7
        }
        ModifyFunction{
            signature: "QStringDecoder(QAnyStringView,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.8
        }
        ModifyFunction{
            signature: "decode<>(QByteArray)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@NonNull String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jstring>(%env, QString(%in));"}
                }
            }
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "byte @NonNull[]"}
            }
        }
        ModifyFunction{
            signature: "decode(QByteArrayView)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@NonNull String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jstring>(%env, QString(%in));"}
                }
            }
        }
        ModifyFunction{
            signature: "operator()<>(QByteArray)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@NonNull String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jstring>(%env, QString(%in));"}
                }
            }
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "byte @NonNull[]"}
            }
        }
        ModifyFunction{
            signature: "operator()(QByteArrayView)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@NonNull String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jstring>(%env, QString(%in));"}
                }
            }
        }
        ModifyFunction{
            signature: "appendToBuffer(char16_t *, QByteArrayView)"
            InjectCode{
                target: CodeClass.Native
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{
                    content: String.raw`if(__qt_%1_buffer.size()<__qt_this->requiredSpace(__qt_%2.size()))
    JavaException::raiseIndexOutOfBoundsException(%env, "Buffer size is less than required space." QTJAMBI_STACKTRACEINFO);`}
            }
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "void"
                }
            }
            since: 6.6
        }
        ModifyFunction{
            signature: "appendToBuffer(QChar *, QByteArrayView)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "appendToBuffer(QChar *, QByteArrayView)"
            InjectCode{
                target: CodeClass.Native
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{
                    content: String.raw`if(__qt_%1_buffer.size()<__qt_this->requiredSpace(__qt_%2.size()))
    JavaException::raiseIndexOutOfBoundsException(%env, "Buffer size is less than required space." QTJAMBI_STACKTRACEINFO);`}
            }
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "void"
                }
            }
            until: 6.5
        }
        Rejection{
            className: "FinalizeResultQChar"
            since: [6,11]
        }
        ModifyFunction{
            signature: "finalize(char16_t *, qsizetype)"
            rename: "finalizeDecoder"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QStringConverter.@NonNull FinalizeResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        if(%1){
                            size_t position = %in.next - __qt_%1;
                            Java::Runtime::Private::Buffer::setPosition(%env, %1, Java::Runtime::Private::Buffer::position(%env, %1)+jint(position));
                        }
                        %out = Java::QtCore::QStringConverter$FinalizeResult::newInstance(%env, %in.invalidChars, jbyte(%in.error));
                        `}
                }
            }
            since: [6,11]
        }
        ModifyFunction{
            signature: "finalize()"
            rename: "finalizeDecoder"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QStringConverter.@NonNull FinalizeResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`%out = Java::QtCore::QStringConverter$FinalizeResult::newInstance(%env, %in.invalidChars, jbyte(%in.error));`}
                }
            }
            since: [6,11]
        }
    }

    ObjectType{
        name: "QStringEncoder"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
            since: [6,11]
        }
        ObjectType{
            name: "DecodedData"
            template: true
            generate: false
        }
        ModifyFunction{
            signature: "QStringEncoder(QStringConverter::Encoding,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
        }
        ModifyFunction{
            signature: "QStringEncoder(const char*,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.4
            until: 6.7
        }
        ModifyFunction{
            signature: "QStringEncoder(QAnyStringView,QStringConverterBase::Flags)"
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QStringConverterBase::Flags %out = qtjambi_cast<QStringConverterBase::Flags>(%env, %in);
                            %out.setFlag(QStringConverterBase::Flag::UsesIcu, false);`}
                }
            }
            since: 6.8
        }
        ModifyFunction{
            signature: "encode<>(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator()<>(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator()(QStringView)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QByteArray"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jobject>(%env, QByteArray(%in));"}
                }
            }
        }
        ModifyFunction{
            signature: "encode(QStringView)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QByteArray"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jobject>(%env, QByteArray(%in));"}
                }
            }
        }
        ModifyFunction{
            signature: "appendToBuffer(char *, QStringView)"
            InjectCode{
                target: CodeClass.Native
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{
                    content: String.raw`if(__qt_%1_buffer.size()<__qt_this->requiredSpace(__qt_%2.size()))
    JavaException::raiseIndexOutOfBoundsException(%env, "Buffer size is less than required space." QTJAMBI_STACKTRACEINFO);`}
            }
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "void"
                }
            }
        }
        ModifyFunction{
            signature: "finalize(char *, qsizetype)"
            rename: "finalizeEncoder"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QStringConverter.@NonNull FinalizeResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        if(%1){
                            size_t position = %in.next - __qt_%1;
                            Java::Runtime::Private::Buffer::setPosition(%env, %1, Java::Runtime::Private::Buffer::position(%env, %1)+jint(position));
                        }
                        %out = Java::QtCore::QStringConverter$FinalizeResult::newInstance(%env, %in.invalidChars, jbyte(%in.error));
                        `}
                }
            }
            since: [6,11]
        }
        ModifyFunction{
            signature: "finalize()"
            rename: "finalizeEncoder"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QStringConverter.@NonNull FinalizeResult"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`%out = Java::QtCore::QStringConverter$FinalizeResult::newInstance(%env, %in.invalidChars, jbyte(%in.error));`}
                }
            }
            since: [6,11]
        }
    }

    ObjectType{
        name: "QTimeLine"

        EnumType{
            name: "CurveShape"
        }

        EnumType{
            name: "Direction"
        }

        EnumType{
            name: "State"
        }
    }

    ObjectType{
        name: "QTranslator"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtCore/QSharedPointer"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/ArrayAPI"
                location: Include.Global
            }
            Include{
                fileName: "memory"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "load(const uchar*,int,QString)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "byte @Nullable[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
struct ObjectUserData : QtJambiObjectData{
    ObjectUserData(JNIEnv *env, jbyteArray data) : QtJambiObjectData(), array(env, data) {
    }
    PersistentJConstByteArrayPointer array;
};
std::unique_ptr<ObjectUserData> userData(new ObjectUserData(%env, %in));
const unsigned char* %out = reinterpret_cast<const unsigned char*>(userData->array.pointer());
int %2 = userData->array.size();`}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
            }
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
%out = %in;
if(%out){
    auto locker = QtJambiObjectData::writeLock();
    userData.reset(QtJambiObjectData::setUserData<ObjectUserData>(__qt_this, userData.release()));
}`}
                }
            }
        }
        ModifyFunction{
            signature: "load(QLocale,QString,QString,QString,QString)"
            ModifyArgument{
                index: 1
                noImplicitCalls: true
            }
        }
    }

    ObjectType{
        name: "QFileSystemWatcher"
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
        }
    }

    ObjectType{
        name: "QBuffer"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "buffer()"
            Remove{
            }
        }
        ModifyFunction{
            signature: "QBuffer(QByteArray*,QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "strongDataReference"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setBuffer(QByteArray*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "strongDataReference"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setData(QByteArray)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "setData(const char*,int)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            until: [6,4]
        }
        ModifyFunction{
            signature: "setData(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: [6,5]
        }
    }

    ObjectType{
        name: "QTimer"

        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }

        ModifyFunction{
            signature: "callOnTimeout<Args...>(Args&&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "singleShot(int, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 3
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 2
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
        }
        ModifyFunction{
            signature: "singleShot(int, Qt::TimerType, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 4
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 3
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
        }
        ModifyFunction{
            signature: "singleShot(std::chrono::milliseconds, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 3
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 2
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
            ppCondition: "__has_include(<chrono>)"
            until: 6.7
        }
        ModifyFunction{
            signature: "singleShot(std::chrono::milliseconds, Qt::TimerType, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 4
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 3
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
            ppCondition: "__has_include(<chrono>)"
            until: 6.7
        }
        ModifyFunction{
            signature: "singleShot(std::chrono::nanoseconds, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 3
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 2
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
            ppCondition: "__has_include(<chrono>)"
            since: 6.8
        }
        ModifyFunction{
            signature: "singleShot(std::chrono::nanoseconds, Qt::TimerType, const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 4
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 3
                    metaName: "dest"
                }
                Text{content: String.raw`
if(slot!=null && !slot.startsWith("1") && !slot.startsWith("2")) {
    io.qt.core.QMetaMethod method = dest.metaObject().method(slot);
    if(method!=null && method.isValid()) {
        if(method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal)
            slot = "2" + method.cppMethodSignature();
        else
            slot = "1" + method.cppMethodSignature();
    }else slot = "1" + slot;
}`}
            }
            ppCondition: "__has_include(<chrono>)"
            since: 6.8
        }

        FunctionalType{
            name: "Slot"
            using: "std::function<void()>"
            generate: false
        }

        FunctionalType{
            name: "ObjectSlot"
            using: "std::function<void(QVariant)>"
            generate: false
        }

        FunctionalType{
            name: "QObjectSlot"
            using: "std::function<void(QObject*)>"
            generate: false
        }

        ModifyFunction{
            signature: "singleShot<Duration,Functor>(Duration,const QtPrivate::ContextTypeForFunctor::ContextType<Functor>*,Functor&&)"
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%2, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%2, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    switch(metaMethod.methodType()) {
    case Signal:
        singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
        return;
    case Method:
    case Slot:
        singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
        return;
    default:
        break;
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            since: 6.6
        }

        ModifyFunction{
            signature: "singleShot<Duration,Functor>(Duration,Qt::TimerType,const QtPrivate::ContextTypeForFunctor::ContextType<Functor>*,Functor&&)"
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 3
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 3
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            since: 6.6
        }
        ModifyFunction{
            signature: "singleShot<Duration,Functor>(Duration,Functor&&)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "singleShot<Duration,Functor>(Duration,Qt::TimerType,Functor&&)"
            remove: RemoveFlag.All
            since: 6.6
        }

        ModifyFunction{
            signature: "singleShot<Duration,Func1>(Duration,const QObject*,Func1)"
            ModifyArgument{
                index: 0
                replaceType: "void"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 2
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%2, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%2, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    switch(metaMethod.methodType()) {
    case Signal:
        singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
        return;
    case Method:
    case Slot:
        singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
        return;
    default:
        break;
    }
}
`
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    extending: "io.qt.core.QObject"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 2
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %2, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    switch(metaMethod.methodType()) {
    case Signal:
        singleShot(dur, context, "2"+metaMethod.cppMethodSignature());
        return;
    case Method:
    case Slot:
        singleShot(dur, context, "1"+metaMethod.cppMethodSignature());
        return;
    default:
        break;
    }
}
`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            until: 6.5
        }

        ModifyFunction{
            signature: "singleShot<Duration,Func1>(Duration,Qt::TimerType,const QObject*,Func1)"
            ModifyArgument{
                index: 0
                replaceType: "void"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 3
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    AsSlot{
                        targetType: "io.qt.core.QMetaObject$Slot0"
                        contextParameter: 3
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    io.qt.core.QObject object = QtJambi_LibraryUtilities.internal.lambdaContext(slot);
    if(context!=null && context==object) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%3, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out{nullptr};"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, __qt_%3, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    if(context instanceof QObject) {
        switch(metaMethod.methodType()) {
        case Signal:
            singleShot(dur, tt, (QObject)context, "2"+metaMethod.cppMethodSignature());
            return;
        case Method:
        case Slot:
            singleShot(dur, tt, (QObject)context, "1"+metaMethod.cppMethodSignature());
            return;
        default:
            break;
        }
    }
}`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    switch(metaMethod.methodType()) {
    case Signal:
        singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
        return;
    case Method:
    case Slot:
        singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
        return;
    default:
        break;
    }
}
`}
                }
            }
            Instantiation{
                Argument{
                    type: "std::chrono::milliseconds"
                    isImplicit: true
                }
                Argument{
                    type: "std::function<void(QObject*)>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "Receiver"
                    extending: "io.qt.core.QObject"
                }
                ModifyArgument{
                    index: 3
                    NoNullPointer{}
                    replaceType: "Receiver"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QObject* %out = qtjambi_cast<QObject*>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 4
                    NoNullPointer{}
                    replaceType: "io.qt.core.QMetaObject$Slot1<@NonNull Receiver>"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = convertSlot(%env, %3, %in);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    ArgumentMap{
                        index: 1
                        metaName: "dur"
                    }
                    ArgumentMap{
                        index: 2
                        metaName: "tt"
                    }
                    ArgumentMap{
                        index: 3
                        metaName: "context"
                    }
                    ArgumentMap{
                        index: 4
                        metaName: "slot"
                    }
                    Text{content: String.raw`
io.qt.core.QMetaMethod metaMethod = io.qt.core.QMetaMethod.fromMethod(java.util.Objects.requireNonNull(slot, "Argument 'slot': null not expected."));
if(metaMethod!=null && metaMethod.isValid()) {
    switch(metaMethod.methodType()) {
    case Signal:
        singleShot(dur, tt, context, "2"+metaMethod.cppMethodSignature());
        return;
    case Method:
    case Slot:
        singleShot(dur, tt, context, "1"+metaMethod.cppMethodSignature());
        return;
    default:
        break;
    }
}
`}
                }
                ppCondition: "__has_include(<chrono>)"
            }
            until: 6.5
        }

        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
inline auto convertSlot(JNIEnv* _env, jobject _slot){
    return [slot = JObjectWrapper(_env, _slot)](){
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                Java::QtCore::QMetaObject$Slot0::invoke(env, slot.object(env));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    };
}

inline auto convertSlot(JNIEnv* _env, jobject _receiver, jobject _slot){
    return [slot = JObjectWrapper(_env, _slot), receiver = JObjectWrapper(_env, _receiver)](){
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                Java::QtCore::QMetaObject$Slot1::invoke(env, slot.object(env), receiver.object(env));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    };
}

inline auto convertSlot(JNIEnv* _env, QObject*& qobject, jobject _receiver, jobject _slot){
    if(Java::QtCore::QObject::isInstanceOf(_env, _receiver)){
        qobject = qtjambi_cast<QObject*>(_env, _receiver);
    }
    return [slot = JObjectWrapper(_env, _slot), receiver = JObjectWrapper(_env, _receiver)](){
        if(JniEnvironment env{200}){
            QTJAMBI_TRY{
                Java::QtCore::QMetaObject$Slot1::invoke(env, slot.object(env), receiver.object(env));
            }QTJAMBI_CATCH(const JavaException& exn){
                exn.report(env);
            }QTJAMBI_TRY_END
        }
    };
}
                `}
        }

        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QTimer___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QChronoTimer"
        ppCondition: "__has_include(<chrono>)"
        ModifyFunction{
            signature: "callOnTimeout<Args...>(Args&&)"
            remove: RemoveFlag.All
        }

        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QChronoTimer___"
                quoteBeforeLine: "}// class"
            }
        }
        since: 6.8
    }

    ObjectType{
        name: "QProcess"
        ppCondition: "QT_CONFIG(process)"
        Rejection{
            className: "CreateProcessArguments"
        }
        Rejection{
            functionName: "setupChildProcess"
        }
        Rejection{
            functionName: "pid"
        }
        Rejection{
            functionName: "childProcessModifier"
        }
        Rejection{
            functionName: "setChildProcessModifier"
        }
        Rejection{
            functionName: "failChildProcessModifier"
            since: 6.7
        }
        Rejection{
            functionName: "createProcessArgumentsModifier"
        }
        Rejection{
            functionName: "setCreateProcessArgumentsModifier"
        }
        Rejection{
            functionName: "nativeArguments"
        }
        Rejection{
            functionName: "setNativeArguments"
        }
        Rejection{
            enumName: "UnixProcessFlag"
            since: 6.6
        }
        Rejection{
            className: "UnixProcessParameters"
            since: 6.6
        }
        Rejection{
            functionName: "setUnixProcessParameters"
            since: 6.6
        }
        Rejection{
            functionName: "unixProcessParameters"
            since: 6.6
        }
        Rejection{
            functionName: "setUnixProcessParameters"
            since: 6.6
        }

        EnumType{
            name: "ExitStatus"
        }
        EnumType{
            name: "ProcessChannel"
        }
        EnumType{
            name: "ProcessChannelMode"
        }
        EnumType{
            name: "ProcessError"
        }
        EnumType{
            name: "ProcessState"
        }
        EnumType{
            name: "InputChannelMode"
        }
        ModifyFunction{
            signature: "setStandardOutputProcess(QProcess*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcStandardOutputProcess"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setStandardOutputFile(QString,QIODeviceBase::OpenMode)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                        if(%2.value()!=io.qt.core.QIODeviceBase.OpenModeFlag.Append.value() && %2.value()!=io.qt.core.QIODeviceBase.OpenModeFlag.Truncate.value())
                            throw new IllegalArgumentException("Argument %2: Append or Truncate expected");`}
            }
        }
        ModifyFunction{
            signature: "setStandardErrorFile(QString,QIODeviceBase::OpenMode)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                        if(%2.value()!=io.qt.core.QIODeviceBase.OpenModeFlag.Append.value() && %2.value()!=io.qt.core.QIODeviceBase.OpenModeFlag.Truncate.value())
                            throw new IllegalArgumentException("Argument %2: Append or Truncate expected");`}
            }
        }
        ModifyFunction{
            signature: "start(const QString &, const QStringList &,QIODeviceBase::OpenMode)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "java.util.Collections.emptyList()"
                }
            }
        }
        ModifyFunction{
            signature: "execute(const QString &, const QStringList &)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "java.util.Collections.emptyList()"
                }
            }
        }
        ModifyFunction{
            signature: "startDetached(QString,QStringList,QString,qint64*)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "java.util.Collections.emptyList()"
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Long"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = %in ? qtjambi_cast<jobject>(%env, pid) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 4
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            long long pid(0);
                            long long * %out = &pid;`}
                }
            }
        }
        ModifyFunction{
            signature: "startDetached(qint64*)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Long"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = %in ? qtjambi_cast<jobject>(%env, pid) : nullptr;"}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            long long pid(0);
                            long long * %out = &pid;`}
                }
            }
        }
    }


    ObjectType{
        name: "QSignalMapper"
        ExtraIncludes{
            Include{
                fileName: "qwidget.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "hashes.h"
                location: Include.Local
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "removeMappings(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcObjectForObject"
                    action: ReferenceCount.Take
                }
            }
        }
        ModifyFunction{
            signature: "setMapping(QObject*,QObject*)"
            ModifyArgument{
                index: 2
                ReferenceCount{
                    variableName: "__rcObjectForObject"
                    keyArgument: 1
                    action: ReferenceCount.Put
                }
            }
        }
        ModifyFunction{
            signature: "setMapping(QObject*,QString)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcObjectForObject"
                    keyArgument: 1
                    action: ReferenceCount.Put
                }
            }
        }
        ModifyFunction{
            signature: "setMapping(QObject*,int)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcObjectForObject"
                    keyArgument: 1
                    action: ReferenceCount.Put
                }
            }
        }
    }

    ObjectType{
        name: "QThreadStorage"
        template: true
        TemplateArguments{
            arguments: ["JObjectWrapper"]
        }
    }

    ObjectType{
        name: "QThreadStorage<JObjectWrapper>"
        isGeneric: true
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "localData()"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Ignore
                }
            }
        }
    }

    ObjectType{
        name: "QThread"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        EnumType{
            name: "Priority"
        }
        ModifyFunction{
            signature: "create<Function,Args...>(Function&&,Args&&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "wait(ulong)"
            rename: "join"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "isRunning()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "terminate()"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "isInterruptionRequested()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "isFinished()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "setStackSize(uint)"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "stackSize()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "exec()"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "exit(int)"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "quit()"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "run()"
            noExcept: true
            blockExceptions: true
            threadAffinity: false
        }
        ModifyFunction{
            signature: "setPriority(QThread::Priority)"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "priority()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "eventDispatcher()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "setEventDispatcher(QAbstractEventDispatcher*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcEventDispatcher"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QThread(QObject*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: "initializeQThread(QtJambi_LibraryUtilities.internal.nativeId(this), Thread.currentThread().getThreadGroup());"}
            }
        }
        ModifyFunction{
            signature: "wait(QDeadlineTimer)"
            rename: "join"
            threadAffinity: false
            ModifyArgument{
                index: 1
                ReplaceDefaultExpression{
                    expression: "new QDeadlineTimer(QDeadlineTimer.ForeverConstant.Forever)"
                }
            }
        }
        ModifyFunction{
            signature: "start(QThread::Priority)"
            threadAffinity: false
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
if(!Java::QtCore::QThread::javaThread(%env, __this) && !__qt_this->isRunning() && !__qt_this->isFinished())
    QObject::connect(__qt_this, &QThread::started,
                     __qt_this, [thisWrapper = JObjectWrapper(%env, __this)]() mutable {
                                    if(JniEnvironment env{0}){
                                        QTJAMBI_TRY{
                                            thisWrapper.clear(env);
                                        }QTJAMBI_CATCH(const JavaException& exn){
                                            exn.report(env);
                                        }QTJAMBI_TRY_END
                                    }
                                }, Qt::DirectConnection);
                    `}
            }
        }
        ModifyFunction{
            signature: "requestInterruption()"
            threadAffinity: false
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                        Thread t = javaThread();
                        if(t!=null && !t.isInterrupted())
                            t.interrupt();`}
            }
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QThread___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QThread_67__"
                quoteBeforeLine: "}// class"
                until: 6.7
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QThread_68__"
                quoteBeforeLine: "}// class"
                since: 6.8
            }
        }
    }

    ObjectType{
        name: "QObjectCleanupHandler"
        ModifyFunction{
            signature: "add(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "remove(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
    }

    ObjectType{
        name: "QObject"
        implementing: "QtSignalEmitterInterface, QtSignalBlockerInterface, QtThreadAffineInterface"
        ExtraIncludes{
            Include{
                fileName: "QtCore/QRegularExpression"
                location: Include.Global
            }
            Include{
                fileName: "QtCore/QThread"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }

        Rejection{functionName: "setUserData"}
        Rejection{functionName: "userData"}
        Rejection{functionName: "connect"}
        Rejection{functionName: "disconnect"}
        Rejection{functionName: "registerUserData"}
        Rejection{functionName: "connectImpl"}
        Rejection{functionName: "connect_functor"}
        Rejection{functionName: "disconnectImpl"}
        Rejection{fieldName: "staticQtMetaObject"}

        ModifyFunction{
            signature: "destroyed(QObject *)"
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = CoreAPI::fromDestroyedQObject(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "setObjectName(QAnyStringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "bindingStorage() const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "event(QEvent*)"
            InjectCode{
                target: CodeClass.Java
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`java.util.Objects.requireNonNull(%1, "Argument '%1': null not expected.");`}
            }
        }
        ModifyFunction{
            signature: "eventFilter(QObject*,QEvent*)"
            noExcept: true
            blockExceptions: true
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: String.raw`
jobject %out;
try{
    %out = qtjambi_cast<jobject>(%env, %in);
    if(!%out && %in)
        return %class::eventFilter(%in, %2);
}catch(const JavaException&){
    return %class::eventFilter(%in, %2);
}
                        `}
                }
            }
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: String.raw`
jobject %out;
try{
    %out = qtjambi_cast<jobject>(%env, %scope, %in);
}catch(const JavaException&){
    return %class::eventFilter(%1, %in);
}
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "installEventFilter(QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                threadAffinity: true
                ReferenceCount{
                    variableName: "__rcEventFilters"
                    action: ReferenceCount.Add
                }
            }
        }
        ModifyFunction{
            signature: "removeEventFilter(QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcEventFilters"
                    action: ReferenceCount.Take
                }
            }
        }
        ModifyFunction{
            signature: "setParent(QObject*)"
            threadAffinity: true
            ModifyArgument{
                index: 1
                threadAffinity: true
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "thread()const"
            threadAffinity: false
        }
        ModifyFunction{
            signature: "deleteLater()"
            threadAffinity: false
            Rename{
                to: "disposeLater"
            }
        }
        ExtraIncludes{
            Include{
                fileName: "java.util.function.Supplier"
                location: Include.Java
            }
        }
        ModifyFunction{
            signature: "bindingStorage()"
            access: Modification.Private
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QObject___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "startTimer(int, Qt::TimerType)"
            threadAffinity: true
            InjectCode{
                target: CodeClass.Java
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
if(%1 < 0)
    throw new IllegalArgumentException("Timers cannot have negative intervals.");
if(QAbstractEventDispatcher.instance()==null)
    throw new RuntimeException("Timers can only be used with threads providing an event dispatcher.");`}
            }
        }
        ModifyFunction{
            signature: "killTimer(int)"
            threadAffinity: true
        }
        ModifyFunction{
            signature: "setParent(QObject*)"
            InjectCode{
                target: CodeClass.Native
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
if(__qt_this->isWidgetType()) {
    if(!__qt_%1 || __qt_%1->isWidgetType()) {
        Java::QtWidgets::QWidget::setParent(%env, qtjambi_cast<jobject>(%env, __qt_this), qtjambi_cast<jobject>(%env, __qt_%1));
        return;
    }else {
        JavaException::raiseIllegalArgumentException(%env, "Cannot set non-widget object as widget's parent." QTJAMBI_STACKTRACEINFO );
    }
}`}
            }
        }
        ModifyFunction{
            signature: "moveToThread(QThread*)"
            threadAffinity: false
            InjectCode{
                target: CodeClass.Native
                Text{content: String.raw`
QThread* objectThread = __qt_this->thread();
if (objectThread == __qt_thread0) {
    return;
}
if (objectThread &&
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    !objectThread->isCurrentThread()) {
#else
    objectThread != QThread::currentThread()) {
#endif
    JavaException::raiseQThreadAffinityException(%env, "QObject::moveToThread: Current thread is not the object's thread" QTJAMBI_STACKTRACEINFO,
                                                __this,
                                                objectThread, QThread::currentThread());
    return;
}`}
            }
            until: 6.6
        }
        ModifyFunction{
            signature: "moveToThread(QThread*)"
            threadAffinity: false
            since: 7
        }
        ModifyFunction{
            signature: "moveToThread(QThread*,Qt::Disambiguated_t)"
            threadAffinity: false
            ModifyArgument{
                index: 2
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.7
            until: 6
        }
        ModifyFunction{
            signature: "receivers(const char*)const"
            InjectCode{
                target: CodeClass.Java
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
if(%1==null || %1.isEmpty())
    return 0;
if(!%1.startsWith("2")){
    io.qt.core.QMetaMethod method = metaObject().method(%1);
    if(method!=null && method.methodType()==io.qt.core.QMetaMethod.MethodType.Signal) {
        %1 = "2" + method.cppMethodSignature();
    }
}`}
            }
        }
        ModifyFunction{
            signature: "property(const char*)const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 0
                    metaName: "%0"
                }
                Text{content: String.raw`
if(QtJambiObjectData::isRejectedUserProperty(__qt_this, __qt_%1)){
    QTJAMBI_TRY_RETURN(__java_return_value,nullptr);
}`}
            }
        }
        ModifyFunction{
            signature: "setProperty(const char*,QVariant&&)"
            threadAffinity: true
            ModifyArgument{
                index: 2
                replaceType: "java.lang.Object"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        auto metaObject = __qt_this->metaObject();
                        int pindex = metaObject->indexOfProperty(__qt_%1);
                        if(pindex>=0){
                            QMetaProperty property = metaObject->property(pindex);
                            QVariant %out = CoreAPI::convertCheckedObjectToQVariant(%env, %in, property.metaType());
                            bool result = %out.isValid() && property.write(__qt_this, std::move(%out));
                            QTJAMBI_TRY_RETURN(__java_return_value,result);
                        }
                        if(QtJambiObjectData::isRejectedUserProperty(__qt_this, __qt_%1)){
                            QTJAMBI_TRY_RETURN(__java_return_value,false);
                        }
                        QVariant %out = QtJambiAPI::convertJavaObjectToQVariant(%env, %in);`}
                }
            }
            since: 6.6
        }
        ModifyFunction{
            signature: "setProperty(const char*,QVariant)"
            threadAffinity: true
            Remove{since: 6.6}
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        auto metaObject = __qt_this->metaObject();
                        int pindex = metaObject->indexOfProperty(__qt_%1);
                        if(pindex>=0){
                            QMetaProperty property = metaObject->property(pindex);
                            QVariant %out = CoreAPI::convertCheckedObjectToQVariant(%env, %in, property.metaType());
                            bool result = %out.isValid() && property.write(__qt_this, std::move(%out));
                            QTJAMBI_TRY_RETURN(__java_return_value,result);
                        }
                        if(QtJambiObjectData::isRejectedUserProperty(__qt_this, __qt_%1)){
                            QTJAMBI_TRY_RETURN(__java_return_value,false);
                        }
                        QVariant %out = QtJambiAPI::convertJavaObjectToQVariant(%env, %in);`}
                }
            }
        }
        ModifyFunction{
            signature: "dynamicPropertyNames() const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
for(QByteArray name : QList<QByteArray>(%in)){
    if(QtJambiObjectData::isRejectedUserProperty(__qt_this, name))
        %in.removeAll(name);
}
%out = qtjambi_cast<jobject>(%env, std::move(%in));`}
                }
            }
        }
        ModifyFunction{
            signature: "findChild<T>(QString, Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "io.qt.core.QObject"
                        modifiedJniType: "jobject"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    defaultExpression: "io.qt.core.QObject.class"
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@Nullable QObject"
                    }
                }
            }
            until: 6.6
        }
        ModifyFunction{
            signature: "findChildren<T>(QString, Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    defaultExpression: "io.qt.core.QObject.class"
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<io.qt.core.@Nullable QObject>"
                    }
                }
            }
            until: 6.6
        }
        ModifyFunction{
            signature: "findChild<T>(QAnyStringView, Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "io.qt.core.QObject"
                        modifiedJniType: "jobject"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    defaultExpression: "io.qt.core.QObject.class"
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@Nullable QObject"
                    }
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "findChildren<T>(QAnyStringView, Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    defaultExpression: "io.qt.core.QObject.class"
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<io.qt.core.@Nullable QObject>"
                    }
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "findChildren<T>(QRegularExpression, Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<io.qt.core.@Nullable QObject>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "findChildren<T>(Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChildren"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<io.qt.core.@Nullable QObject>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "findChild<T>(Qt::FindChildOptions) const"
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QTimer*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "io.qt.core.QObject"
                        modifiedJniType: "jobject"
                    }
                }
                AddTypeParameter{
                    name: "T"
                    extending: "io.qt.core.@Nullable QObject"
                }
                AddArgument{
                    index: 1
                    name: "type"
                    type: "java.lang.Class<T>"
                }
            }
            Instantiation{
                proxyCall: "qtjambi_findChild"
                Argument{
                    type: "QObject*"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@Nullable QObject"
                    }
                }
            }
            since: 6.7
        }
    }

    ObjectType{
        name: "QSignalBlocker"
        ModifyFunction{
            signature: "QSignalBlocker(QObject&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QSignalBlocker(QObject*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSender"
                    action: ReferenceCount.Set
                }
            }
        }
        implementing: "java.lang.AutoCloseable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QCoreApplication"
        isValueOwner: true
        Rejection{functionName: "compressEvent"}
        Rejection{functionName: "nativeInterface"}
        Rejection{enumName: "enum_1"}
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "qtcore-config.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "QtCore/private/qthread_p.h"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.ShellDeclaration
            position: Position.Beginning
            Text{content: String.raw`public:
    bool notify(QObject* receiver, QEvent* event) override;`}
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
bool QCoreApplication_shell::notify(QObject* receiver, QEvent* event)
{
    QtJambiExceptionNonRaisingBlocker __qj_exceptionBlocker;
    bool  __qt_return_value = QCoreApplication::notify(receiver, event);
    __qj_exceptionBlocker.release();
    return __qt_return_value;
}`}
        }
        ModifyFunction{
            signature: "notify(QObject*,QEvent*)"
            noExcept: true
            blockExceptions: true
            ModifyArgument{
                index: 1
                threadAffinity: true
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: String.raw`
jobject %out;
try{
    %out = qtjambi_cast<jobject>(%env, %in);
    if(!%out && %in)
        return %class::notify(%in, %2);
}catch(const JavaException&){
    return %class::notify(%in, %2);
}
                        `}
                }
            }
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: String.raw`
jobject %out;
try{
    %out = qtjambi_cast<jobject>(%env, %scope, %in);
}catch(const JavaException&){
    return %class::notify(%1, %in);
}
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "removePostedEvents(QObject*,int)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "sendEvent(QObject *, QEvent *)"
            rethrowExceptions: true
            ModifyArgument{
                index: 1
                threadAffinity: true
            }
        }
        ModifyFunction{
            signature: "installTranslator(QTranslator *)"
            threadAffinity: Affinity.UI
            ModifyArgument{
                index: 1
                threadAffinity: true
                ReferenceCount{
                    variableName: "__rcTranslators"
                    action: ReferenceCount.Add
                }
            }
        }
        ModifyFunction{
            signature: "removeTranslator(QTranslator *)"
            threadAffinity: Affinity.UI
            ModifyArgument{
                index: 1
                threadAffinity: true
                ReferenceCount{
                    variableName: "__rcTranslators"
                    action: ReferenceCount.Take
                }
            }
        }
        ModifyFunction{
            signature: "sendPostedEvents(QObject*, int)"
            rethrowExceptions: true
        }
        ModifyFunction{
            signature: "postEvent(QObject*,QEvent*,int)"
            rethrowExceptions: true
            ModifyArgument{
                index: 2
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Cpp
                }
            }
        }
        ModifyFunction{
            signature: "instance()"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = CoreAPI::convertQObjectToJavaObjectCppOwnership(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "setLibraryPaths(const QStringList &)"
            ppCondition: "QT_CONFIG(library)"
        }
        ModifyFunction{
            signature: "addLibraryPath(const QString &)"
            ppCondition: "QT_CONFIG(library)"
        }
        ModifyFunction{
            signature: "removeLibraryPath(const QString &)"
            ppCondition: "QT_CONFIG(library)"
        }
        ModifyFunction{
            signature: "libraryPaths()"
            ppCondition: "QT_CONFIG(library)"
        }
        ModifyFunction{
            signature: "setEventDispatcher(QAbstractEventDispatcher*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
            InjectCode{
                position: Position.End
                Text{content: String.raw`QtJambi_LibraryUtilities.internal.setReferenceCount(instance().thread(), QThread.class, "__rcEventDispatcher", false, false, eventDispatcher);`}
            }
        }
        ModifyFunction{
            signature: "installNativeEventFilter(QAbstractNativeEventFilter *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
            InjectCode{
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                    QAbstractEventDispatcher eventDispatcher = eventDispatcher();
                    if(eventDispatcher!=null && !QCoreApplication.testAttribute(Qt.ApplicationAttribute.AA_PluginApplication))
                        QtJambi_LibraryUtilities.internal.addReferenceCount(eventDispatcher, QAbstractEventDispatcher.class, "__rcNativeEventFilters", false, false, %1);
                    `}
            }
        }
        ModifyFunction{
            signature: "removeNativeEventFilter(QAbstractNativeEventFilter *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
            InjectCode{
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                    QAbstractEventDispatcher eventDispatcher = eventDispatcher();
                    if(eventDispatcher!=null)
                        QtJambi_LibraryUtilities.internal.removeFromCollectionReferenceCount(eventDispatcher, QAbstractEventDispatcher.class, "__rcNativeEventFilters", false, %1);
                    `}
            }
        }
        ModifyFunction{
            signature: "QCoreApplication(int &, char **, int)"
            Access{
                modifiers: Modification.Protected
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "// nothing to do"}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable String @Nullable[]"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
std::unique_ptr<ApplicationData> applicationData(ApplicationData::initialize<QCoreApplication>(%env, %in));
char** %out = applicationData->chars();
int& __qt_%1 = applicationData->size();`}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
            }
            InjectCode{
                target: CodeClass.Java
                Text{content: String.raw`
if(!__qt_isInitializing){
    throw new IllegalAccessError("Not allowed to instantiate QCoreApplication. Please use QCoreApplication.initialize() instead.");
}`}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
applicationData->update(%env);
{
    auto locker = QtJambiObjectData::writeLock();
    applicationData.reset(QtJambiObjectData::setUserData<ApplicationData>(__qt_this, applicationData.release()));
}
`}
            }
        }
        ModifyFunction{
            signature: "exec()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
bool useQGuiApplicationExec = false;
QCoreApplication* instance = QCoreApplication::instance();
QThread* objectThread;
if (!instance)
    JavaException::raiseRuntimeException(%env, "QCoreApplication has not been initialized with QCoreApplication.initialize()" QTJAMBI_STACKTRACEINFO );
else if(instance->inherits("QGuiApplication")){
    useQGuiApplicationExec = true;
    QTJAMBI_TRY_ANY{
        Java::QtGui::QGuiApplication::getClass(%env);
    }QTJAMBI_CATCH_ANY{
        useQGuiApplicationExec = false;
    }QTJAMBI_TRY_END
    if(useQGuiApplicationExec)
        __java_return_value = Java::QtGui::QGuiApplication::exec(%env);
}else if((objectThread = instance->thread()) &&
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
                    !objectThread->isCurrentThread())
#else
                    objectThread!=QThread::currentThread())
#endif
    JavaException::raiseRuntimeException(%env, "exec() must be called from the main thread." QTJAMBI_STACKTRACEINFO );
else if(QThreadData::get2(objectThread)->eventLoops.size()>0)
    JavaException::raiseRuntimeException(%env, "The event loop is already running." QTJAMBI_STACKTRACEINFO );
if(!useQGuiApplicationExec){`}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "}"}
            }
        }
        ModifyFunction{
            signature: "sendPostedEvents(QObject *, int)"
            ModifyArgument{
                index: 1
                threadAffinity: true
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCoreApplication___"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            since: [6, 2]
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCoreApplication__62_"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            since: [6, 5]
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCoreApplication__65_"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "resolveInterface(const char *, int)const"
            access: Modification.Private
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "<QNativeInterface extends io.qt.@Nullable QtObjectInterface> QNativeInterface"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "jobject %out = QtJambiAPI::convertNativeToJavaObjectAsWrapper(%env, %in, %1);"}
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.Class<QNativeInterface>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
if(inherits("QGuiApplication")){
    bool classNotFound = false;
    QTJAMBI_TRY_ANY{
        Java::QtGui::QGuiApplication::getClass(%env);
    }QTJAMBI_CATCH_ANY{
        classNotFound = true;
    }QTJAMBI_TRY_END
    if(!classNotFound)
        return Java::QtGui::QGuiApplication::resolveInterface(%env, CoreAPI::javaObject(__this_nativeId, %env), %in);
}
CoreAPI::NITypeInfo info = CoreAPI::getNativeInterfaceInfo(%env, %in);
const char* %out = info.name;
                        `}
                }
            }
            ModifyArgument{
                index: 2
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = info.revision;"}
                }
                RemoveArgument{
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "checkPermission(QPermission)"
            ppCondition: "QT_CONFIG(permissions)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QPermission"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
struct{
    Qt::PermissionStatus status = Qt::PermissionStatus::Undetermined;
    QVariant data;
}permission;
permission.data = qtjambi_cast<QVariant>(%env, %in);
const QPermission& %out = *reinterpret_cast<const QPermission*>(&permission);`}
                }
            }
            since: [6, 5]
        }
        Rejection{
            functionName: "requestPermission"
            since: [6, 5]
        }
    }

    ValueType{
        name: "QPermission"
        generate: false
        since: [6, 5]
    }

    ValueType{
        name: "QLocationPermission"

        EnumType{
            name: "Accuracy"
        }

        EnumType{
            name: "Availability"
        }
        defaultSuperClass: "QPermission"
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ValueType{
        name: "QCalendarPermission"
        EnumType{
            name: "AccessMode"
        }
        defaultSuperClass: "QPermission"
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ValueType{
        name: "QContactsPermission"
        EnumType{
            name: "AccessMode"
        }
        defaultSuperClass: "QPermission"
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ValueType{
        name: "QCameraPermission"
        defaultSuperClass: "QPermission"
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ValueType{
        name: "QMicrophonePermission"
        defaultSuperClass: "QPermission"
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ValueType{
        name: "QBluetoothPermission"
        defaultSuperClass: "QPermission"
        EnumType{
            name: "CommunicationMode"
        }
        unless: "QTJAMBI_NO_HEADER_qpermissions"
        since: [6, 5]
    }

    ObjectType{
        name: "QSettings"

        EnumType{
            name: "Format"
        }

        EnumType{
            name: "Scope"
        }

        EnumType{
            name: "Status"
        }

        FunctionalType{
            name: "ReadFunc"
            ExtraIncludes{
                Include{
                    fileName: "QtCore/QIODevice"
                    location: Include.Global
                }
            }
        }

        FunctionalType{
            name: "WriteFunc"
            ExtraIncludes{
                Include{
                    fileName: "QtCore/QIODevice"
                    location: Include.Global
                }
            }
            ModifyArgument{
                index: 2
                invalidateAfterUse: true
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QStringList"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "setValue(const QString &, const QVariant &)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QVariant %out = qtjambi_cast<QVariant>(%env, %in);
if(__qt_value1.type()==QVariant::UserType){
    if(%out.userType()==qMetaTypeId<JCollectionWrapper>()){
        bool ok = false;
        QStringList stringList = %out.value<JCollectionWrapper>().toStringList(&ok);
        if(ok){
            %out.setValue(stringList);
        }else{
            QList<QVariant> variantList = %out.value<JCollectionWrapper>().toList();
            %out.setValue(variantList);
        }
    }else if(%out.userType()==qMetaTypeId<JMapWrapper>()){
        bool ok = false;
        QVariantMap stringMap = %out.value<JMapWrapper>().toStringMap(&ok);
        if(ok){
            %out.setValue(stringMap);
        }
    }
}`}
                }
            }
            until: [6, 3]
        }
        ModifyFunction{
            signature: "setValue(QAnyStringView, const QVariant &)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QVariant %out = qtjambi_cast<QVariant>(%env, %in);
if(__qt_value1.type()==QVariant::UserType){
    if(%out.userType()==qMetaTypeId<JCollectionWrapper>()){
        bool ok = false;
        QStringList stringList = %out.value<JCollectionWrapper>().toStringList(&ok);
        if(ok){
            %out.setValue(stringList);
        }else{
            QList<QVariant> variantList = %out.value<JCollectionWrapper>().toList();
            %out.setValue(variantList);
        }
    }else if(%out.userType()==qMetaTypeId<JMapWrapper>()){
        bool ok = false;
        QVariantMap stringMap = %out.value<JMapWrapper>().toStringMap(&ok);
        if(ok){
            %out.setValue(stringMap);
        }
    }
}`}
                }
            }
            since: [6, 4]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QSettings__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QSettings(QObject*)"
            blockExceptions: true
        }
        ModifyFunction{
            signature: "QSettings(QSettings::Format, QSettings::Scope, const QString&, const QString&, QObject*)"
            blockExceptions: true
        }
        ModifyFunction{
            signature: "QSettings(QSettings::Scope, const QString&, const QString&, QObject*)"
            blockExceptions: true
        }
        ModifyFunction{
            signature: "QSettings(const QString&, QSettings::Format, QObject*)"
            blockExceptions: true
        }
        ModifyFunction{
            signature: "QSettings(const QString&, const QString&, QObject*)"
            blockExceptions: true
        }
        ModifyFunction{
            signature: "registerFormat(QString,QSettings::ReadFunc,QSettings::WriteFunc,Qt::CaseSensitivity)"
            ModifyArgument{
                index: 2
                ReferenceCount{
                    action: ReferenceCount.Put
                    keyArgument: 1
                    variableName: "__rcReadFunc"
                }
            }
            ModifyArgument{
                index: 3
                ReferenceCount{
                    action: ReferenceCount.Put
                    keyArgument: 1
                    variableName: "__rcWriteFunc"
                }
            }
        }
    }


    ObjectType{
        name: "QEvent"

        Rejection{
            className: "PointerEventTag"
        }

        Rejection{
            className: "InputEventTag"
        }

        Rejection{
            className: "SinglePointEventTag"
        }

        EnumType{
            name: "Type"
            extensible: true
            RejectEnumValue{
                name: "ApplicationActivated"
            }
            RejectEnumValue{
                name: "ApplicationDeactivated"
            }
            RenameEnumValue{
                name: "DeferredDelete"
                rename: "DeferredDispose"
            }
        }
        ModifyFunction{
            signature: "operator=(const QEvent &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "clone()const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
            }
        }
        ModifyField{
            name: "t"
            read: false
            write: false
        }
    }

    ObjectType{
        name: "QChildEvent"
        ModifyField{
            name: "c"
            read: false
            write: false
        }
        ModifyFunction{
            signature: "operator=(const QChildEvent &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "clone()const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
            }
        }
    }

    ObjectType{
        name: "QTimerEvent"
        ModifyField{
            name: "id"
            read: false
            write: true
            rename: "timerId"
        }
        ModifyFunction{
            signature: "operator=(const QTimerEvent &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "clone()const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
            }
        }
    }

    ObjectType{
        name: "QDeferredDeleteEvent"
        javaName: "QDeferredDisposeEvent"
        ModifyFunction{
            signature: "operator=(const QDeferredDeleteEvent &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "clone()const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
            }
        }
    }

    ObjectType{
        name: "QDynamicPropertyChangeEvent"
        ModifyFunction{
            signature: "operator=(const QDynamicPropertyChangeEvent &)"
            Delegate{name: "set"; deprecated: true}
        }
        ModifyFunction{
            signature: "clone()const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
            }
        }
    }

    ObjectType{
        name: "QDataStream"
        ExtraIncludes{
            Include{
                fileName: "QtCore/QFloat16"
                location: Include.Global
            }
        }

        EnumType{
            name: "FloatingPointPrecision"
        }

        EnumType{
            name: "ByteOrder"
        }

        EnumType{
            name: "Status"
        }

        EnumType{
            name: "Version"
            RejectEnumValue{
                name: "Qt_4_1"
            }
            RejectEnumValue{
                name: "Qt_4_7"
            }
            RejectEnumValue{
                name: "Qt_4_8"
            }
            RejectEnumValue{
                name: "Qt_4_9"
            }
            RejectEnumValue{
                name: "Qt_5_3"
            }
            RejectEnumValue{
                name: "Qt_5_5"
            }
            RejectEnumValue{
                name: "Qt_5_7"
            }
            RejectEnumValue{
                name: "Qt_5_8"
            }
            RejectEnumValue{
                name: "Qt_5_9"
            }
            RejectEnumValue{
                name: "Qt_5_10"
            }
            RejectEnumValue{
                name: "Qt_5_11"
            }
            RejectEnumValue{
                name: "Qt_5_14"
            }
            RejectEnumValue{
                name: "Qt_5_15"
            }
            RejectEnumValue{
                name: "Qt_6_1"
                since: 6.1
            }
            RejectEnumValue{
                name: "Qt_6_2"
                since: 6.2
            }
            RejectEnumValue{
                name: "Qt_6_3"
                since: 6.3
            }
            RejectEnumValue{
                name: "Qt_6_4"
                since: 6.4
            }
            RejectEnumValue{
                name: "Qt_6_5"
                since: 6.5
            }
            RejectEnumValue{
                name: "Qt_6_8"
                since: 6.8
            }
            RejectEnumValue{
                name: "Qt_6_9"
                since: 6.9
            }
            RejectEnumValue{
                name: "Qt_6_12"
                since: [6, 12]
            }
            RejectEnumValue{
                name: "Qt_DefaultCompiledVersion"
            }
        }
        ModifyFunction{
            signature: "QDataStream(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setDevice(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "operator bool()const"
            rename: "isOk"
            since: [6,10]
        }
        ModifyFunction{
            signature: "operator<<(char)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(std::nullptr_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(quint32)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(quint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(quint8)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(char16_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(char32_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(char&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(quint32&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(quint8&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(char16_t&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(char32_t&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(quint64&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(std::nullptr_t&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "readBytes(char&*,uint&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "readBytes(char&*,qint64&)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "writeBytes(const char*,uint)"
            remove: RemoveFlag.All
            until: 6.6
        }
        ModifyFunction{
            signature: "writeBytes(const char*,qint64)"
            remove: RemoveFlag.All
            since: 6.7
        }
        Import{
            template: "Stream"
        }
        ModifyFunction{
            signature: "operator<<(quint16)"
            rename: "append"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "char"
                }
            }
            Delegate{
                name: "writeChar"
            }
        }
        ModifyFunction{
            signature: "operator>>(quint16&)"
            Rename{
                to: "readChar"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "unsigned short %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(qfloat16)"
            rename: "writeFloat16"
        }
        ModifyFunction{
            signature: "operator>>(qfloat16&)"
            Rename{
                to: "readFloat16"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "float"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "qfloat16 %out;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(bool)"
            rename: "append"
            Delegate{
                name: "writeBoolean"
            }
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<<<T,true>(T)"
            Instantiation{
                Argument{
                    type: "bool"
                }
                rename: "append"
                Delegate{
                    name: "writeBoolean"
                }
            }
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>>(bool&)"
            Rename{
                to: "readBoolean"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "boolean"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "bool %out = false;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(qint8)"
            rename: "append"
            Delegate{
                name: "writeByte"
            }
        }
        ModifyFunction{
            signature: "operator<<(qint32)"
            rename: "append"
            Delegate{
                name: "writeInt"
            }
        }
        ModifyFunction{
            signature: "operator<<(qint16)"
            rename: "append"
            Delegate{
                name: "writeShort"
            }
        }
        ModifyFunction{
            signature: "operator>>(qint32&)"
            Rename{
                to: "readInt"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(qint8&)"
            Rename{
                to: "readByte"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "byte"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "signed char %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(qint16&)"
            Rename{
                to: "readShort"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "short"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "short %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(qint64)"
            rename: "append"
            Delegate{
                name: "writeLong"
            }
        }
        ModifyFunction{
            signature: "operator>>(qint64&)"
            Rename{
                to: "readLong"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "long"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "qint64 %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(char &*)"
            Rename{
                to: "readString"
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            if(__qt_%1){
                                %out = %env->NewStringUTF(__qt_%1);
                                delete[] __qt_%1;
                            }`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "char* %out = nullptr;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(const char*)"
            rename: "append"
            Delegate{
                name: "writeString"
            }
        }
        ModifyFunction{
            signature: "QDataStream(QByteArray*,QIODeviceBase::OpenMode)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "readRawData(char*,int)"
            Delegate{
                name: "readBytes"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            until: 6.6
        }
        ModifyFunction{
            signature: "writeRawData(const char*,int)"
            Delegate{
                name: "writeBytes"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            until: 6.6
        }
        ModifyFunction{
            signature: "readRawData(char*,qint64)"
            Delegate{
                name: "readBytes"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "writeRawData(const char*,qint64)"
            Delegate{
                name: "writeBytes"
                deprecated: true
            }
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: 6.7
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QDataStream___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QTextStream"
        addTextStreamFunctions: true

        EnumType{
            name: "FieldAlignment"
        }

        EnumType{
            name: "NumberFlag"
        }

        EnumType{
            name: "RealNumberNotation"
        }

        EnumType{
            name: "Status"
        }
        implementing: "java.lang.Appendable"
        ModifyFunction{
            signature: "QTextStream(const QByteArray&, QIODeviceBase::OpenMode)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QTextStream(QString*,QIODeviceBase::OpenMode)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator bool()const"
            rename: "isOk"
            since: [6,10]
        }
        ModifyFunction{
            signature: "device() const"
            rename: "device_private"
            access: Modification.Private
        }
        ModifyFunction{
            signature: "readLineInto(QString *, qint64)"
            remove: RemoveFlag.All
        }
        /*ModifyFunction{
            signature: "operator<<(QTextStreamManipulator)"
            remove: RemoveFlag.All
        }*/
        ModifyFunction{
            signature: "operator<<(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator<<(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator<<(char16_t)"
            remove: RemoveFlag.All
            since: [6, 3]
        }
        ModifyFunction{
            signature: "operator>>(char16_t&)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator<<(signed long)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(uint)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(ulong&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(signed long&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(qulonglong&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(unsigned short&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(ulong)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(const void*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(qulonglong)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(unsigned short)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator>>(uint&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setString(QString*,QIODeviceBase::OpenMode)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "string()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "reset()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "flush()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QTextStream(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setDevice(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        Import{
            template: "Stream"
        }
        ModifyFunction{
            signature: "operator<<(char)"
            rename: "append"
            Delegate{
                name: "writeByte"
            }
        }
        ModifyFunction{
            signature: "operator<<(signed int)"
            rename: "append"
            Delegate{
                name: "writeInt"
            }
        }
        ModifyFunction{
            signature: "operator<<(signed short)"
            rename: "append"
            Delegate{
                name: "writeShort"
            }
        }
        ModifyFunction{
            signature: "operator<<(qlonglong)"
            rename: "append"
            Delegate{
                name: "writeLong"
            }
        }
        ModifyFunction{
            signature: "operator<<(QChar)"
            rename: "append"
            Delegate{
                name: "writeChar"
            }
        }
        ModifyFunction{
            signature: "operator<<(const QByteArray&)"
            rename: "append"
            Delegate{
                name: "writeBytes"
            }
        }
        ModifyFunction{
            signature: "operator<<(const char*)"
            rename: "append"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@NonNull CharSequence"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QStringView %out = qtjambi_cast<QStringView>(%env, %scope, %in);"}
                }
            }
            Delegate{
                name: "writeString"
            }
        }
        ModifyFunction{
            signature: "operator<<(QStringView)"
            rename: "append"
            Delegate{
                name: "writeString"
            }
        }
        ModifyFunction{
            signature: "operator<<(QString)"
            rename: "append"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QString"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QString& %out = qtjambi_cast<const QString&>(%env, %in);"}
                }
            }
            Delegate{
                name: "writeString"
            }
        }
        ModifyFunction{
            signature: "operator>>(qlonglong&)"
            rename: "readLong"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "long"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "qlonglong %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(QChar&)"
            rename: "readChar"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = qtjambi_cast<jchar>(%env, __qt_%1);`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QChar %out;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(signed int&)"
            rename: "readInt"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(char&)"
            rename: "readByte"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "byte"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "char %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(signed short&)"
            rename: "readShort"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "short"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = __qt_%1;`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "short %out = 0;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(QByteArray&)"
            rename: "readBytes"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QByteArray"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = qtjambi_cast<jobject>(%env, __qt_%1);`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QByteArray %out;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(QString&)"
            rename: "readQString"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QString"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = qtjambi_cast<jcoreobject>(%env, std::move(__qt_%1));`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QString %out;"}
                }
            }
        }
        ModifyFunction{
            signature: "operator>>(char*)"
            rename: "readString"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            Q_UNUSED(__qt_return_value)
                            %out = qtjambi_cast<jstring>(%env, __qt_%1);`}
                }
            }
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QString %out;"}
                }
            }
        }
        ModifyFunction{
            signature: "QTextStream(QByteArray*,QIODeviceBase::OpenMode)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QTextStream___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    NamespaceType{
        name: "QtFuture"
        ExtraIncludes{
            Include{
                fileName: "QtCore/QFuture"
                location: Include.Global
            }
            Include{
                fileName: "qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "QtCore/qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
        }

        Rejection{
            className: "WhenAnyResult"
            since: [6, 3]
        }

        /*ModifyFunction{
            signature: "makeExceptionalFuture<T>(QException)"
            remove: RemoveFlag.All
        }*/
        ModifyFunction{
            signature: "makeExceptionalFuture<T>(std::exception_ptr)"
            Instantiation{
                Argument{
                    type: "void"
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ReplaceType{
                        modifiedType: "java.lang.Throwable"
                        modifiedJniType: "jthrowable"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "std::exception_ptr %out = std::make_exception_ptr(JavaException(%env, %in));"}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyFuture<T,QtPrivate::EnableForNonVoid<T>>(T&&)"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "java.lang.Object"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QVariant %out = qtjambi_cast<QVariant>(%env, %in);"}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyFuture<T>(QList<T>)"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "java.util.@NonNull Collection<T>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyFuture<T>()"
            Instantiation{
                Argument{
                    type: "void"
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyValueFuture<T>(T&&)"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "T"
                        modifiedJavaType: "java.lang.Object"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QVariant %out = qtjambi_cast<QVariant>(%env, %in);"}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyRangeFuture<Container,true>(Container&&)"
            Instantiation{
                Argument{
                    type: "QList<QVariant>"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "java.util.@NonNull Collection<T>"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QList<QVariant> %out = qtjambi_cast<QList<QVariant>>(%env, %in);"}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "makeReadyRangeFuture<ValueType>(std::initializer_list<ValueType>)"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "T @NonNull..."
                        modifiedJavaType: "java.lang.Object[]"
                    }
                }
            }
        }

        EnumType{
            name: "Launch"
        }

        ModifyFunction{
            signature: "connect<Sender,Signal,QtPrivate::EnableIfInvocable<Sender,Signal>>(Sender*,Signal)"
            remove: RemoveFlag.All
        }

        ModifyFunction{
            signature: "whenAll<OutputSequence,InputIt,ValueType,0>(InputIt,InputIt)"
            remove: RemoveFlag.All
            since: 6.3
        }

        ModifyFunction{
            signature: "whenAll<OutputSequence,Futures...,0>(Futures&&)"
            remove: RemoveFlag.All
            since: 6.3
        }

        ModifyFunction{
            signature: "whenAny<InputIt,ValueType,0>(InputIt,InputIt)"
            remove: RemoveFlag.All
            since: 6.3
        }

        ModifyFunction{
            signature: "whenAny<Futures...,0>(Futures&&)"
            remove: RemoveFlag.All
            since: 6.3
        }

        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QtFuture___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QtFuture_6_3to5__"
                quoteBeforeLine: "}// class"
                since: [6, 3]
                until: [6, 5]
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QtFuture_6_6__"
                quoteBeforeLine: "}// class"
                since: [6, 6]
            }
        }
    }

    Rejection{
        className: "QException"
    }
    Rejection{
        className: "QUnhandledException"
    }

    PrimitiveType{
        name: "std::exception_ptr"
        javaName: "java.lang.Throwable"
        jniName: "jthrowable"
    }

    ValueType{
        name: "QFutureInterfaceBase"
        noImplicitConstructors: true
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
            Include{
                fileName: "future_p.h"
                location: Include.Local
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
        }
        Rejection{
            functionName: "resultStoreBase"
        }

        Rejection{
            functionName: "exceptionStore"
        }

        EnumType{
            name: "CancelMode"
            since: [6, 3]
        }

        EnumType{
            name: "ContinuationType"
            since: [6, 10]
        }

        EnumType{
            name: "State"
            extensible: true
        }

        FunctionalType{
            name: "Continuation"
            generate: false
            using: "std::function<void(const QFutureInterfaceBase&)>"
        }
        ModifyFunction{
            signature: "get<T>(const QFuture<T>&)"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<T>"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            const QFuture<void>& %out = QtJambiAPI::convertJavaObjectToNativeReference<QFuture<void>>(%env, %in);
                            if(const QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(&CoreAPI::futureInterface(%out))){
                                __java_return_value = qtjambi_cast<jobject>(%env, *fiv);
                            }else{`
                        }
                    }
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.End
                    Text{content: "}"}
                }
            }
            since: [6, 3]
        }
        ModifyFunction{
            // in Qt6.4.0 this was removed but re-added in 6.4.1 leading to undefined symbol exception
            signature: "cleanContinuation()"
            proxyCall: "CoreAPI::cleanContinuation"
            since: 6.4
            until: 6.4
        }
        ModifyFunction{
            signature: "waitForFinished()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    CoreAPI::invokeAndCatch(%env, __qt_this, [](void* ptr){
                    QFutureInterfaceBase *__qt_this = reinterpret_cast<QFutureInterfaceBase *>(ptr);`
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "});"}
            }
        }
        ModifyFunction{
            signature: "setContinuation(std::function<void(const QFutureInterfaceBase&)>)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.util.function.Consumer<QFutureInterfaceBase>"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "core.consumer.function"
                        Replace{
                            from: "%TYPE"
                            to: "const QFutureInterfaceBase &"
                        }
                    }
                }
            }
            until: 6.9
        }
        ModifyFunction{
            signature: "setContinuation(std::function<void(const QFutureInterfaceBase&)>,void*,QFutureInterfaceBase::ContinuationType)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.util.function.Consumer<QFutureInterfaceBase>"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "core.consumer.function"
                        Replace{
                            from: "%TYPE"
                            to: "const QFutureInterfaceBase &"
                        }
                    }
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant continuationFuture = qtjambi_cast<QVariant>(%env, %in);
                        void *%out = nullptr;
                        if (continuationFuture.isValid()) {
                            Q_ASSERT(QLatin1StringView(continuationFuture.typeName())
                                             .startsWith(QLatin1StringView("QFutureInterface")));
                            const auto continuationPtr =
                                    static_cast<const QFutureInterfaceBase *>(continuationFuture.constData());
                            %out = CoreAPI::futurePrivate(continuationPtr);
                        }`
                    }
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "setContinuation(const QObject*,std::function<void()>,QVariant,QFutureInterfaceBase::ContinuationType)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.Runnable"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "core.runnable.function"
                    }
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "setThreadPool(QThreadPool*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcThreadPool"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setRunnable(QRunnable*)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull Runnable"}
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                    if(%1!=null){
                        if(%1.autoDelete()){
                            QtJambi_LibraryUtilities.internal.setCppOwnership(%1);
                        }else{
                            __rcRunnable = %1;
                        }
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "reportException(std::exception_ptr)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        std::exception_ptr %out = std::make_exception_ptr(JavaException(%env, %in));
                        if(QFutureInterface<QVariant>* fi = QtJambiAPI::asVariantFutureInterface(__qt_this))
                            fi->reportException(%out);
                        else if(QFutureInterface<void>* fi = QtJambiAPI::asVoidFutureInterface(__qt_this))
                            fi->reportException(%out);
                        else{
                            QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(__qt_this)));
                            if(baseType==QLatin1String("QFutureInterface_vshell")
                                || baseType==QLatin1String("QFutureInterface<void>")){
                                static_cast<QFutureInterface<void>*>(__qt_this)->reportException(%out);
                                return;
                            }else if(baseType==QLatin1String("QFutureInterface_shell")
                                || baseType==QLatin1String("QFutureInterface<QVariant>")){
                                static_cast<QFutureInterface<QVariant>*>(__qt_this)->reportException(%out);
                                return;
                            }
                        }`
                    }
                }
            }
        }
        ModifyFunction{
            signature: "reportFinished()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    if(QFutureInterface<QVariant>* fi = QtJambiAPI::asVariantFutureInterface(__qt_this))
                        fi->reportFinished();
                    else if(QFutureInterface<void>* fi = QtJambiAPI::asVoidFutureInterface(__qt_this))
                        fi->reportFinished();
                    else{
                        QString baseType = QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(__qt_this)));
                        if(baseType==QLatin1String("QFutureInterface_vshell")
                            || baseType==QLatin1String("QFutureInterface<void>")){
                            static_cast<QFutureInterface<void>*>(__qt_this)->reportFinished();
                            return;
                        }else if(baseType==QLatin1String("QFutureInterface_shell")
                            || baseType==QLatin1String("QFutureInterface<QVariant>")){
                            static_cast<QFutureInterface<QVariant>*>(__qt_this)->reportFinished();
                            return;
                        }
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "isPaused()const"
            deprecated: true
        }
        ModifyFunction{
            signature: "mutex()const"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "swap(QFutureInterfaceBase&)"
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QFutureInterfaceBase& %out = qtjambi_cast<QFutureInterfaceBase&>(%env, %in);
                        if(QFutureInterface<void>* fiv = QtJambiAPI::asVoidFutureInterface(__qt_this)){
                            if(!QtJambiAPI::isVariantFutureInterface(&%out)){
                                swap(*fiv, %out);
                            }else{
                                JavaException::raiseIllegalArgumentException(%env, "Cannot swap QFutureInterface<T> and QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                            }
                        }else if(QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(__qt_this)){
                            if(!QtJambiAPI::isVoidFutureInterface(&%out)){
                                swap(*fiv, %out);
                            }else{
                                JavaException::raiseIllegalArgumentException(%env, "Cannot swap QFutureInterface<void> and QFutureInterface<T>." QTJAMBI_STACKTRACEINFO );
                            }
                        }else`
                    }
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: "private Object __rcRunnable;"}
        }
        InjectCode{
            target: CodeClass.Native
            Text{content: String.raw`
                const std::type_info& typeid_QFutureInterfaceBase_shell(){
                    return typeid(QFutureInterfaceBase_shell);
                }`
            }
        }
    }

    ValueType{
        name: "QFutureInterface"
        disableNativeIdUsage: true
        template: true
        noImplicitConstructors: true
        TemplateArguments{
            arguments: ["QVariant"]
        }
        ModifyFunction{
            signature: "QFutureInterface(QFutureInterface)"
            remove: RemoveFlag.All
        }
    }
    Rejection{className: "QFutureInterface<void>"}

    ValueType{
        name: "QFutureInterface<QVariant>"
        InjectCode{
            target: CodeClass.Native
            position: Position.End
            Text{content: String.raw`
                #if QT_CONFIG(future)
                // QFutureInterface<void> shares the generated functions of QFutureInterface<QVariant> (injected into metainfo.cpp, see InjectStaticTypeEntry)
                static void load_meta_info_impl_QFutureInterface_void(RegistryAPI::TypeRegistry& registry){
                    registry.setConstructorInfos(&__qt_destruct_QFutureInterface_ltQVariant_gt, {});
                    registry.setDeleter(&__qt_delete_QFutureInterface_ltQVariant_gt);
                    registry.setSizeOfShell(sizeof(QFutureInterface_vshell), alignof(QFutureInterface_vshell));
                }

                static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_impl_QFutureInterface_void[] = {
                    RegistryAPI::StaticPolymorphyHandler{&typeid(QFutureInterfaceBase), &RegistryAPI::Private::defaultPolymorphyHandler<QFutureInterfaceBase, QFutureInterface<void>>, RegistryAPI::StaticPolymorphyHandler::BaseConverter},
                };

                extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QFutureInterface_void{
                    &typeid(QFutureInterface<void>), "QFutureInterface<void>", "io/qt/core/QFutureInterface", RegistryAPI::StaticTypeKind::ValueType,
                    RegistryAPI::StaticTypeEntry::NoFlags,
                    sizeof(QFutureInterface<void>), alignof(QFutureInterface<void>),
                    RegistryAPI::no_metaObject,
                    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QFutureInterface<void>>::value,
                    RegistryAPI::no_interfaceIID,
                    RegistryAPI::no_relatedTypeId,
                    RegistryAPI::no_initializer,
                    &load_meta_info_impl_QFutureInterface_void,
                    RegistryAPI::no_qtNameAlias,
                    &RegistryAPI::Private::registeredMetaTypeOf<QFutureInterface<void>>,
                    RegistryAPI::Private::hashFunctionOf<QFutureInterface<void>>(),
                    RegistryAPI::no_nestedEntries, 0,
                    static_polymorphy_handlers_impl_QFutureInterface_void, sizeof(static_polymorphy_handlers_impl_QFutureInterface_void)/sizeof(static_polymorphy_handlers_impl_QFutureInterface_void[0])
                };
                #endif // QT_CONFIG(future)
            `}
        }
        disableNativeIdUsage: true
        isGeneric: true
        noImplicitConstructors: true
        ExtraIncludes{
            Include{
                fileName: "qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "QtCore/qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "future_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "reportAndMoveResult(T&&,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "reportResult(const T*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "reportFinished()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "reportException(std::exception_ptr)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "resultPointer(int)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QFutureInterface(QFutureInterfaceBase)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QFutureInterface<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        const QFutureInterfaceBase& %out = qtjambi_cast<const QFutureInterfaceBase&>(%env, %in);
                        if(!QtJambiAPI::isVariantFutureInterface(&%out)){
                            new(__qtjambi_ptr) QFutureInterface_vshell(%out);
                            return;
                        }`
                    }
                }
            }
        }
        ModifyFunction{
            signature: "QFutureInterface(QFutureInterface<QVariant>)"
            access: Modification.Private
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        if(Java::QtCore::QFutureInterfaceBase$State::isInstanceOf(%env, %in)){
                            new(__qtjambi_ptr) QFutureInterface_vshell(qtjambi_cast<QFutureInterfaceBase::State>(%env, %in));
                        }else if(Java::QtCore::QFutureInterfaceBase::isInstanceOf(%env, %in)){
                            new(__qtjambi_ptr) QFutureInterface_vshell(qtjambi_cast<const QFutureInterfaceBase&>(%env, %in));
                        }else{
                            new(__qtjambi_ptr) QFutureInterface_vshell();
                        }
                        return;
                        QFutureInterfaceBase::State %out = QFutureInterfaceBase::NoState;`
                    }
                }
            }
        }

        ModifyFunction{
            signature: "operator=(QFutureInterface<QVariant>)"
            noImplicitArguments: true
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QFutureInterface<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QFutureInterfaceBase* base = __qt_this;
                        const QFutureInterfaceBase& %out = qtjambi_cast<const QFutureInterfaceBase&>(%env, %in);
                        if(QFutureInterface<void>* fiv = QtJambiAPI::asVoidFutureInterface(base)){
                            if(!QtJambiAPI::isVariantFutureInterface(&%out)){
                                *fiv = %out;
                            }else{
                                JavaException::raiseIllegalArgumentException(%env, "Cannot assign QFutureInterface<T> to QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                            }
                        }else if(QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(base)){
                            if(!QtJambiAPI::isVoidFutureInterface(&%out)){
                                *fiv = %out;
                            }else{
                                JavaException::raiseIllegalArgumentException(%env, "Cannot assign QFutureInterface<void> to QFutureInterface<T>." QTJAMBI_STACKTRACEINFO );
                            }
                        }
                        if constexpr(false)`
                    }
                }
            }
        }
        ModifyFunction{
            signature: "reportFinished(const T *)"
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QFutureInterfaceBase* base = __qt_this;
                        if(QtJambiAPI::isVoidFutureInterface(base)){
                            JavaException::raiseQNoImplementationException(%env, "reportFinished() not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                        }else if(!QtJambiAPI::isVariantFutureInterface(base)){
                            JavaException::raiseQNoImplementationException(%env, "reportFinished() not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                        }
                        QVariant __%in = qtjambi_cast<QVariant>(%env, %in);
                        const QVariant* %out = &__%in;`
                    }
                }
            }
        }
        ModifyFunction{
            signature: "reportResults(QList<T>,int,int)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = __qt_this;
                    if(QtJambiAPI::isVoidFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "reportResults(QList<T>,int,int) not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                    }else if(!QtJambiAPI::isVariantFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "reportResults(QList<T>,int,int) not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "reportResult(QVariant,int)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = __qt_this;
                    if(QtJambiAPI::isVoidFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "reportResult(T, int) not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                    }else if(!QtJambiAPI::isVariantFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "reportResult(T, int) not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "resultReference(int) const"
            rename: "result"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                    const QFutureInterfaceBase* base = __qt_this;
                    if(QtJambiAPI::isVoidFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "result(int) not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                    }else if(const QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(base)){
                        if(!fiv->isValid())
                            JavaException::raiseRuntimeException(%env, "QFutureInterface<T> is invalid." QTJAMBI_STACKTRACEINFO );
                        if(fiv->hasException())
                            JavaException::raiseRuntimeException(%env, "QFutureInterface<T> has exception." QTJAMBI_STACKTRACEINFO );
                        if(%1<0 || %1>=fiv->resultCount())
                            JavaException::raiseIndexOutOfBoundsException(%env, QString::number(%1) QTJAMBI_STACKTRACEINFO );
                    }else{
                        JavaException::raiseQNoImplementationException(%env, "result(int) not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "results()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    const QFutureInterfaceBase* base = __qt_this;
                    if(QtJambiAPI::isVoidFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "results() not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                    }else if(!QtJambiAPI::isVariantFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "results() not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "takeResult()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = __qt_this;
                    if(QtJambiAPI::isVoidFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "takeResult() not available for QFutureInterface<void>." QTJAMBI_STACKTRACEINFO );
                    }else if(QtJambiAPI::isVariantFutureInterface(base)){
                        CoreAPI::invokeAndCatch(%env, base, [](void* ptr){
                            reinterpret_cast<QFutureInterfaceBase*>(ptr)->waitForResult(-1);
                        });
                        if(!__qt_this->isValid())
                            JavaException::raiseRuntimeException(%env, "QFutureInterface<T> is invalid." QTJAMBI_STACKTRACEINFO );
                        if(__qt_this->hasException())
                            JavaException::raiseRuntimeException(%env, "QFutureInterface<T> has exception." QTJAMBI_STACKTRACEINFO );
                        if(__qt_this->resultCount()>0)
                            JavaException::raiseIndexOutOfBoundsException(%env, "0" QTJAMBI_STACKTRACEINFO );
                    }else{
                        JavaException::raiseQNoImplementationException(%env, "takeResult() not available for QFutureInterfaceBase." QTJAMBI_STACKTRACEINFO );
                    }`
                }
            }
        }
        ModifyFunction{
            signature: "future()"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QFuture<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jobject>(%env, std::move(%in));"}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = __qt_this;
                    if(QFutureInterface<void>* fiv = QtJambiAPI::asVoidFutureInterface(base)){
                        __java_return_value = qtjambi_cast<jobject>(__jni_env, fiv->future());
                    }else if(!QtJambiAPI::isVariantFutureInterface(base)){
                        __java_return_value = qtjambi_cast<jobject>(__jni_env, QFuture<void>(base));
                    }else{`
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "}"}
            }
        }
        ModifyFunction{
            signature: "operator==<T>(QFutureInterface<QVariant>,QFutureInterface<T>)"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.Beginning
                    ArgumentMap{index: 1; metaName: "%1"}
                    Text{content: String.raw`
                        const QFutureInterfaceBase* base1 = __qt_this;
                        const QFutureInterfaceBase* base2 = &__qt_%1;
                        if(const QFutureInterface<void>* vbase1 = QtJambiAPI::asVoidFutureInterface(base1))
                            __java_return_value = vbase1 == QtJambiAPI::asVoidFutureInterface(base2);
                        else if(!QtJambiAPI::isVariantFutureInterface(base1) && !QtJambiAPI::isVariantFutureInterface(base2))
                            __java_return_value = false;
                        else
                        `}
                }
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Clone
            Text{content: String.raw`
                const QFutureInterfaceBase* base = __qt_this;
                if(const QFutureInterface<void>* fiv = QtJambiAPI::asVoidFutureInterface(base))
                    __java_return_value = qtjambi_cast<jobject>(__jni_env, *fiv);
                else if(!QtJambiAPI::isVariantFutureInterface(base))
                    __java_return_value = qtjambi_cast<jobject>(__jni_env, *base);
                else`
            }
        }
        InjectCode{
            target: CodeClass.ShellDeclaration
            position: Position.Position2
            Text{ content: String.raw`
                class QFutureInterface_vshell : public QFutureInterface<void>, public QtJambiShellInterface
                {
                public:
                    QFutureInterface_vshell(const QFutureInterfaceBase& dd0);
                    QFutureInterface_vshell(QFutureInterfaceBase::State initialState0 = QFutureInterfaceBase::NoState);
                    ~QFutureInterface_vshell() override;
                    static void operator delete(void * ptr) noexcept;
                private:
                    QtJambiShell* __shell() const override final;
                };`
            }
        }
        InjectCode{
            target: CodeClass.Deleter
            position: Position.Beginning
            Text{content: String.raw`
                QFutureInterfaceBase *_ptr = reinterpret_cast<QFutureInterfaceBase *>(ptr);
                #if 0
                `
            }
        }
        InjectCode{
            target: CodeClass.Deleter
            position: Position.Position2
            Text{content: String.raw`#endif`
            }
        }
        InjectCode{
            target: CodeClass.Destructor
            position: Position.Beginning
            Text{content: String.raw`
                QFutureInterfaceBase* base = reinterpret_cast<QFutureInterfaceBase*>(%this);
                if(QFutureInterface_vshell* fiv = dynamic_cast<QFutureInterface_vshell*>(base))
                    fiv->~QFutureInterface_vshell();
                else if(QLatin1String(QtJambiAPI::typeName(QtJambiPrivate::CheckPointer<QFutureInterfaceBase>::trySupplyType(base)))==QLatin1String("QFutureInterface_vshell"))
                    static_cast<QFutureInterface_vshell*>(base)->~QFutureInterface_vshell();
                else`
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Position2
            Text{ content: String.raw`
                QtJambiShell* QFutureInterface_vshell::__shell() const { return *reinterpret_cast<QtJambiShell**>( quintptr(this) + sizeof(QFutureInterface_vshell) ); }
                QFutureInterface_vshell::QFutureInterface_vshell(const QFutureInterfaceBase& dd0)
                    : QFutureInterface<void>(dd0)
                {
                    QTJAMBI_IN_CONSTRUCTOR_CALL("QFutureInterface<void>::QFutureInterface_vshell(const QFutureInterfaceBase& dd0)", this)
                    QFutureInterface_vshell::__shell()->constructed(typeid(QFutureInterface<void>));
                }
                QFutureInterface_vshell::QFutureInterface_vshell(QFutureInterfaceBase::State initialState0)
                    : QFutureInterface<void>(initialState0)
                {
                    QTJAMBI_IN_CONSTRUCTOR_CALL("QFutureInterface<void>::QFutureInterface_vshell(QFutureInterfaceBase::State initialState0)", this)
                    QFutureInterface_vshell::__shell()->constructed(typeid(QFutureInterface<void>));
                }
                QFutureInterface_vshell::~QFutureInterface_vshell() {
                    QTJAMBI_IN_DESTRUCTOR_CALL("QFutureInterface<void>::~QFutureInterface<void>()", this)
                    QFutureInterface_vshell::__shell()->destructed(typeid(QFutureInterface<void>));
                }
                void QFutureInterface_vshell::operator delete(void * ptr) noexcept {
                    reinterpret_cast<QFutureInterface_vshell*>(ptr)->QFutureInterface_vshell::__shell()->tryDeleteShell(typeid(QFutureInterface<void>));
                }`
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFutureInterface__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QPromise"
        disableNativeIdUsage: true
        template: true
        TemplateArguments{
            arguments: ["QVariant"]
        }
        Rejection{
            functionName: "emplaceResultAt"
        }
        Rejection{
            functionName: "emplaceResult"
        }
    }

    ObjectType{
        name: "QPromise<QVariant>"
        InjectCode{
            target: CodeClass.Native
            position: Position.End
            Text{content: String.raw`
                #if QT_CONFIG(future)
                // QPromise<void> shares the generated functions of QPromise<QVariant> (injected into metainfo.cpp, see InjectStaticTypeEntry)
                static void load_meta_info_impl_QPromise_void(RegistryAPI::TypeRegistry& registry){
                    registry.setConstructorInfos(&__qt_destruct_QPromise_ltQVariant_gt, {});
                    registry.setDeleter(&__qt_delete_QPromise_ltQVariant_gt);
                }

                extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QPromise_void{
                    &typeid(QPromise<void>), "QPromise<void>", "io/qt/core/QPromise", RegistryAPI::StaticTypeKind::ObjectType,
                    RegistryAPI::StaticTypeEntry::NoFlags,
                    sizeof(QPromise<void>), alignof(QPromise<void>),
                    RegistryAPI::no_metaObject,
                    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QPromise<void>>::value,
                    RegistryAPI::no_interfaceIID,
                    RegistryAPI::no_relatedTypeId,
                    RegistryAPI::no_initializer,
                    &load_meta_info_impl_QPromise_void
                };
                #endif // QT_CONFIG(future)
            `}
        }
        isGeneric: true
        forceFinal: true
        disableNativeIdUsage: true
        ExtraIncludes{
            Include{
                fileName: "qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "QtCore/qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "future_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "QPromise(const QFutureInterface<T>&)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@Nullable QFutureInterface<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`QFutureInterfaceBase* base = QtJambiAPI::convertJavaObjectToNative<QFutureInterfaceBase>(%env, %in);
                        QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(base);
                        if(!fiv){
                            new(__qtjambi_ptr) QPromise<void>(*base);
                            return;
                        }
                        const QFutureInterface<QVariant>& %out = *fiv;
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "future() const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QFuture<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jobject>(%env, std::move(%in));"}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    const QFutureInterfaceBase* base = reinterpret_cast<const QFutureInterfaceBase*>(__qt_this);
                    if(!QtJambiAPI::isVariantFutureInterface(base)){
                        __java_return_value = qtjambi_cast<jobject>(__jni_env, reinterpret_cast<const QPromise<void>*>(__qt_this)->future());
                    }else{
                    `}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "}"}
            }
        }
        ModifyFunction{
            signature: "addResult<U,QtPrivate::EnableIfSameOrConvertible<U, T>>(U&&,int)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "T"
                    modifiedJavaType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QFutureInterfaceBase* base = reinterpret_cast<QFutureInterfaceBase*>(__qt_this);
                        if(!QtJambiAPI::isVariantFutureInterface(base)){
                            JavaException::raiseQNoImplementationException(%env, "addResult(T,int) not available for QPromise<void>." QTJAMBI_STACKTRACEINFO );
                        }
                        QVariant %out = qtjambi_cast<QVariant>(%env, %in);`}
                }
            }
        }
        ModifyFunction{
            signature: "addResults(const QList<T> &)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = reinterpret_cast<QFutureInterfaceBase*>(__qt_this);
                    if(!QtJambiAPI::isVariantFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "addResults(QList<T>) not available for QPromise<void>." QTJAMBI_STACKTRACEINFO );
                    }
                    `}
            }
        }
        ModifyFunction{
            signature: "setException(std::exception_ptr)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
            }
        }
        ModifyFunction{
            signature: "swap(QPromise<T>&)"
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QPromise<QVariant>& %out = QtJambiAPI::convertJavaObjectToNativeReference<QPromise<QVariant>>(%env, %in);
                        QFutureInterfaceBase* base = reinterpret_cast<QFutureInterfaceBase*>(__qt_this);
                        QFutureInterfaceBase* %in_base = reinterpret_cast<QFutureInterfaceBase*>(&%out);
                        if(!QtJambiAPI::isVariantFutureInterface(base)){
                            if(QtJambiAPI::isVariantFutureInterface(%in_base)){
                                JavaException::raiseQNoImplementationException(%env, "swap(QPromise<QVariant>&) not available for QPromise<void>." QTJAMBI_STACKTRACEINFO );
                            }else{
                                reinterpret_cast<QPromise<void>*>(__qt_this)->swap(reinterpret_cast<QPromise<void>&>(%out));
                            }
                        }else if(!QtJambiAPI::isVariantFutureInterface(%in_base)){
                            JavaException::raiseQNoImplementationException(%env, "swap(QPromise<void>&) not available for QPromise<QVariant>." QTJAMBI_STACKTRACEINFO );
                        }else
                        `}
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            Text{content: String.raw`
                public static @NonNull QPromise<Void> createVoidPromise() {
                    return new QPromise<>(QFutureInterface.createVoidFutureInterface());
                }
                `}
        }
        InjectCode{
            target: CodeClass.Deleter
            position: Position.Position3
            Text{content: String.raw`
                QFutureInterfaceBase *base = reinterpret_cast<QFutureInterfaceBase *>(ptr);
                if(!QtJambiAPI::isVariantFutureInterface(base))
                    delete reinterpret_cast<QPromise<void> *>(ptr);
                else
                `
            }
        }
        InjectCode{
            target: CodeClass.Destructor
            position: Position.Beginning
            Text{content: String.raw`
                QFutureInterfaceBase* base = reinterpret_cast<QFutureInterfaceBase*>(%this);
                if(!QtJambiAPI::isVariantFutureInterface(base))
                    reinterpret_cast<QPromise<void>*>(ptr)->~QPromise<void>();
                else`
            }
        }
    }
    Rejection{className: "QPromise<void>"}

    ValueType{
        name: "QFuture"
        Rejection{
            functionName: "unwrap"
        }
        Rejection{
            functionName: "d"
        }
        disableNativeIdUsage: true
        template: true
        TemplateArguments{
            arguments: ["QVariant"]
        }
        IteratorType{
            name: "const_iterator"
            javaName: "QFuture$ConstIterator<T>"
            template: true
            isGeneric: true
        }
        IteratorType{
            name: "const_iterator<QVariant>"
            javaName: "QFuture$ConstIterator<T>"
            isGeneric: true
        }
    }
    Rejection{className: "QFuture<void>"}

    ValueType{
        name: "QFuture<QVariant>"
        InjectCode{
            target: CodeClass.Native
            position: Position.End
            Text{content: String.raw`
                #if QT_CONFIG(future)
                // QFuture<void> shares the generated functions of QFuture<QVariant> (injected into metainfo.cpp, see InjectStaticTypeEntry)
                static void load_meta_info_impl_QFuture_void(RegistryAPI::TypeRegistry& registry){
                    registry.setConstructorInfos(&__qt_destruct_QFuture_ltQVariant_gt, {});
                    registry.setDeleter(&__qt_delete_QFuture_ltQVariant_gt);
                }

                extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QFuture_void{
                    &typeid(QFuture<void>), "QFuture<void>", "io/qt/core/QFuture", RegistryAPI::StaticTypeKind::ValueType,
                    RegistryAPI::StaticTypeEntry::NoFlags,
                    sizeof(QFuture<void>), alignof(QFuture<void>),
                    RegistryAPI::no_metaObject,
                    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QFuture<void>>::value,
                    RegistryAPI::no_interfaceIID,
                    RegistryAPI::no_relatedTypeId,
                    RegistryAPI::no_initializer,
                    &load_meta_info_impl_QFuture_void,
                    RegistryAPI::no_qtNameAlias,
                    &RegistryAPI::Private::registeredMetaTypeOf<QFuture<void>>,
                    RegistryAPI::Private::hashFunctionOf<QFuture<void>>()
                };
                #endif // QT_CONFIG(future)
            `}
        }
        disableNativeIdUsage: true
        isGeneric: true
        ExtraIncludes{
            Include{
                fileName: "future_p.h"
                location: Include.Local
            }
            Include{
                fileName: "qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
            Include{
                fileName: "QtCore/qfuture_impl.h"
                suppressed: true
                location: Include.Global
            }
        }
        FunctionalType{
            name: "QFutureRunnable"
            using: "std::function<void()>"
            generate: false
        }
        FunctionalType{
            name: "QFutureSupplier"
            using: "std::function<QVariant()>"
            generate: false
        }
        FunctionalType{
            name: "QFutureConsumer"
            using: "std::function<void(QVariant)>"
            generate: false
        }
        FunctionalType{
            name: "QFutureFutureConsumer"
            using: "std::function<void(QFuture<QVariant>)>"
            generate: false
        }
        FunctionalType{
            name: "QFutureFunction"
            using: "std::function<QVariant(QVariant)>"
            generate: false
        }
        FunctionalType{
            name: "QFutureFutureFunction"
            using: "std::function<QVariant(QFuture<QVariant>)>"
            generate: false
        }
        ModifyFunction{
            signature: "QFuture<U,QtPrivate::EnableForNonVoid<U>>(QFutureInterface<T>*)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@Nullable QFutureInterface<T>"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`QFutureInterfaceBase* base = QtJambiAPI::convertJavaObjectToNative<QFutureInterfaceBase>(%env, %in);
                        QFutureInterface<QVariant>* %out = QtJambiAPI::asVariantFutureInterface(base);
                        if(!%out){
                            new(__qtjambi_ptr) QFuture<void>(base);
                            return;
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "QFuture<U,V,QtPrivate::EnableForVoid<V>>(QFuture<U>)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QFuture<T>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QFuture<QVariant>* _%in = QtJambiAPI::convertJavaObjectToNative<QFuture<QVariant>>(%env, %in);
                        if(!_%in){
                            new(__qtjambi_ptr) QFuture<QVariant>();
                            return;
                        }else{
                            QFutureInterfaceBase* base = CoreAPI::futureInterface(_%in);
                            if(!QtJambiAPI::isVariantFutureInterface(base)){
                                new(__qtjambi_ptr) QFuture<void>(base);
                                return;
                            }
                        }
                        const QFuture<QVariant>& %out = *_%in;
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "QFuture(QFuture<QVariant>)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "begin<U,QtPrivate::EnableForNonVoid<U>>()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end<U,QtPrivate::EnableForNonVoid<U>>()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "waitForFinished()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
CoreAPI::invokeAndCatch(%env, __qt_this, [](void* ptr){
    QFuture<QVariant> *__qt_this = reinterpret_cast<QFuture<QVariant> *>(ptr);`
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "});"}
            }
        }
        ModifyFunction{
            signature: "constBegin<U,QtPrivate::EnableForNonVoid<U>>()const"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
            }
        }
        ModifyFunction{
            signature: "constEnd<U,QtPrivate::EnableForNonVoid<U>>()const"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
            }
        }
        ModifyFunction{
            signature: "QFuture<U,QtPrivate::EnableForVoid<U>>(QFutureInterfaceBase*)"
            ModifyArgument{
                index: 1
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`QFutureInterfaceBase* base = QtJambiAPI::convertJavaObjectToNative<QFutureInterfaceBase>(%env, %in);
                        QFutureInterface<QVariant>* %out = QtJambiAPI::asVariantFutureInterface(base);
                        if(!%out){
                            new(__qtjambi_ptr) QFuture<void>(base);
                            return;
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "resultAt<U,QtPrivate::EnableForNonVoid<U>>(int) const"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.Beginning
                    ArgumentMap{index: 1; metaName: "%1"}
                    Text{content: String.raw`
                        const QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                        if(const QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(base)){
                            QPair<QFutureInterface<QVariant>*,int> data{const_cast<QFutureInterface<QVariant>*>(fiv), %1};
                            CoreAPI::invokeAndCatch(%env, &data, [](void* ptr){
                                QPair<QFutureInterface<QVariant>*,int>* data = reinterpret_cast<QPair<QFutureInterface<QVariant>*,int>*>(ptr);
                                data->first->waitForResult(data->second);
                            });
                            if(%1<0 || %1>=__qt_this->resultCount())
                                JavaException::raiseIndexOutOfBoundsException(%env, QString::number(%1) QTJAMBI_STACKTRACEINFO );
                        }else{
                            JavaException::raiseQNoImplementationException(%env, "resultAt(int) not available for QFuture<void>." QTJAMBI_STACKTRACEINFO );
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "isResultReadyAt<U,QtPrivate::EnableForNonVoid<U>>(int) const"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.Beginning
                    Text{content: String.raw`
                        const QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                        if(!QtJambiAPI::isVariantFutureInterface(base)){
                            JavaException::raiseQNoImplementationException(%env, "isResultReadyAt(int) not available for QFuture<void>." QTJAMBI_STACKTRACEINFO );
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "result<U,QtPrivate::EnableForNonVoid<U>>() const"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.Beginning
                    Text{content: String.raw`
                        const QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                        if(const QFutureInterface<QVariant>* fiv = QtJambiAPI::asVariantFutureInterface(base)){
                            CoreAPI::invokeAndCatch(%env, const_cast<QFutureInterface<QVariant>*>(fiv), [](void* ptr){
                                reinterpret_cast<QFutureInterface<QVariant>*>(ptr)->waitForResult(0);
                            });
                            if(__qt_this->resultCount()<1)
                                JavaException::raiseIndexOutOfBoundsException(%env, "1" QTJAMBI_STACKTRACEINFO );
                        }else{
                            JavaException::raiseQNoImplementationException(%env, "result() not available for QFuture<void>." QTJAMBI_STACKTRACEINFO );
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "results<U,QtPrivate::EnableForNonVoid<U>>() const"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    const QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                    if(!QtJambiAPI::isVariantFutureInterface(base)){
                        JavaException::raiseQNoImplementationException(%env, "results() not available for QFuture<void>." QTJAMBI_STACKTRACEINFO );
                    }
                    `}
            }
        }
        ModifyFunction{
            signature: "takeResult<U,QtPrivate::EnableForNonVoid<U>>()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                    if(QtJambiAPI::isVariantFutureInterface(base)){
                        CoreAPI::invokeAndCatch(%env, base, [](void* ptr){
                            reinterpret_cast<QFutureInterfaceBase*>(ptr)->waitForResult(-1);
                        });
                        if(__qt_this->resultCount()<1)
                            JavaException::raiseIndexOutOfBoundsException(%env, "1" QTJAMBI_STACKTRACEINFO );
                    }else{
                        JavaException::raiseQNoImplementationException(%env, "takeResult() not available for QFuture<void>." QTJAMBI_STACKTRACEINFO );
                    }
                    `}
            }
        }
        ModifyFunction{
            signature: "operator=<U,V,QtPrivate::EnableForVoid<V>>(QFuture<U>)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
                    QFutureInterfaceBase* thisbase = CoreAPI::futureInterface(__qt_this);
                    const QFutureInterfaceBase* base2 = &CoreAPI::futureInterface(__qt_%1);
                    if(!QtJambiAPI::isVariantFutureInterface(thisbase)){
                        if(!QtJambiAPI::isVariantFutureInterface(base2)){
                            *reinterpret_cast<QFuture<void>*>(__qt_this) = *reinterpret_cast<const QFuture<void>*>(&__qt_%1);
                        }else{
                            *reinterpret_cast<QFuture<void>*>(__qt_this) = __qt_%1;
                        }
                    }else{
                        if(!QtJambiAPI::isVariantFutureInterface(base2)){
                            JavaException::raiseQNoImplementationException(%env, "assign(QFuture<void>) not available for QFuture<T>." QTJAMBI_STACKTRACEINFO );
                        }else{
                            *__qt_this = __qt_%1;
                        }
                    }
                    if constexpr(false)
                    `}
            }
        }
        ModifyFunction{
            signature: "operator==<T>(QFuture<QVariant>,QFuture<T>)"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.Beginning
                    ArgumentMap{index: 1; metaName: "%1"}
                    Text{content: String.raw`
                        const QFutureInterfaceBase* base1 = CoreAPI::futureInterface(__qt_this);
                        const QFutureInterfaceBase* base2 = &CoreAPI::futureInterface(__qt_%1);
                        if(const QFutureInterface<void>* vbase1 = QtJambiAPI::asVoidFutureInterface(base1))
                            __java_return_value = vbase1 == QtJambiAPI::asVoidFutureInterface(base2);
                        else if(!QtJambiAPI::isVariantFutureInterface(base1) && !QtJambiAPI::isVariantFutureInterface(base2))
                            __java_return_value = false;
                        else
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "onFailed<Function,std::enable_if_t<!QtPrivate::ArgResolver<Function>::HasExtraArgs>>(QObject*,Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(__qt_%1, futurevoid_createExceptionHandlerRunnable(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(__qt_%1, future_createExceptionHandlerSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(__qt_%1, future_createExceptionHandlerSupplier(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<@NonNull Throwable>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(__qt_%1, futurevoid_createExceptionHandlerConsumer(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<@NonNull Throwable, R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(__qt_%1, future_createExceptionHandlerFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(__qt_%1, future_createExceptionHandlerFunction(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddArgument{
                    index: 2
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(__qt_%1, futurevoid_createTypedExceptionHandlerRunnable(%env, exceptionType, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddArgument{
                    index: 2
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(__qt_%1, future_createTypedExceptionHandlerSupplier(%env, exceptionType, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createTypedExceptionHandlerSupplier(%env, exceptionType, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddArgument{
                    index: 2
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<@NonNull Failure>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(__qt_%1, futurevoid_createTypedExceptionHandlerConsumer(%env, exceptionType, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddTypeParameter{name: "R"}
                AddArgument{
                    index: 2
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<@NonNull Failure, R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(__qt_%1, future_createTypedExceptionHandlerFunction(%env, exceptionType, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createTypedExceptionHandlerFunction(%env, exceptionType, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "onFailed<Function,std::enable_if_t<!QtPrivate::ArgResolver<Function>::HasExtraArgs>>(Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(futurevoid_createExceptionHandlerRunnable(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(future_createExceptionHandlerSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createExceptionHandlerSupplier(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<@NonNull Throwable>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(futurevoid_createExceptionHandlerConsumer(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<@NonNull Throwable, R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(future_createExceptionHandlerFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createExceptionHandlerFunction(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddArgument{
                    index: 1
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(futurevoid_createTypedExceptionHandlerRunnable(%env, exceptionType, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddTypeParameter{name: "R"}
                AddArgument{
                    index: 1
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(future_createTypedExceptionHandlerSupplier(%env, exceptionType, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createTypedExceptionHandlerSupplier(%env, exceptionType, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddArgument{
                    index: 1
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<@NonNull Failure>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onFailed(futurevoid_createTypedExceptionHandlerConsumer(%env, exceptionType, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "Failure"; extending: "java.lang.Throwable"}
                AddTypeParameter{name: "R"}
                AddArgument{
                    index: 1
                    name: "exceptionType"
                    comment: "type of caught exception"
                    type: "java.lang.@StrictNonNull Class<Failure>"
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`java.util.Objects.requireNonNull(exceptionType, "Argument 'exceptionType': null not expected.");`}
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<@NonNull Failure, R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onFailed(future_createTypedExceptionHandlerFunction(%env, exceptionType, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onFailed(future_createTypedExceptionHandlerFunction(%env, exceptionType, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "onCanceled<Function,std::enable_if_t<std::is_invocable_r_v<T, Function>>>(QObject*,Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onCanceled(__qt_%1, futurevoid_createCancelHandlerRunnable(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onCanceled(__qt_%1, future_createCancelHandlerSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onCanceled(__qt_%1, future_createCancelHandlerSupplier(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "onCanceled<Function,std::enable_if_t<std::is_invocable_r_v<T, Function>>>(Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`auto __qt_return_value = QFuture<void>(*__qt_this).onCanceled(futurevoid_createCancelHandlerRunnable(%env, %in));`}
                    }
                }
                ModifyArgument{
                    index: 0

                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).onCanceled(future_createCancelHandlerSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->onCanceled(future_createCancelHandlerSupplier(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "then<Function>(Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createVoidRunnable(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createValueRunnable(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createVoidSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createValueSupplier(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createVoidConsumer(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createValueConsumer(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureConsumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createFutureConsumer<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createFutureConsumer<QVariant>(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createVoidFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createValueFunction(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureFunction<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(future_createFutureFunction<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(future_createFutureFunction<QVariant>(%env, %1)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "then<Function>(QThreadPool*,Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidRunnable(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueRunnable(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueSupplier(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidConsumer(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueConsumer(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureConsumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureConsumer<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureConsumer<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueFunction(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureFunction<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureFunction<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureFunction<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "then<Function>(QtFuture::Launch,Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidRunnable(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueRunnable(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueSupplier(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidConsumer(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueConsumer(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureConsumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureConsumer<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureConsumer<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueFunction(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureFunction<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureFunction<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureFunction<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "then<Function>(QObject*,Function&&)"
            Instantiation{
                Argument{
                    type: "std::function<void()>"
                    isImplicit: true
                }
                proxyCall: "//"
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Runnable"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidRunnable(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueRunnable(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant()>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Supplier<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidSupplier(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueSupplier(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Consumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidConsumer(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueConsumer(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<void(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureConsumer<R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureConsumer<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureConsumer<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<Void>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QVariant)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$Function<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createVoidFunction(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createValueFunction(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "std::function<QVariant(QFuture<QVariant>)>"
                    isImplicit: true
                }
                proxyCall: "//"
                AddTypeParameter{name: "R"}
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.QFuture$FutureFunction<T,R>"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            if(!QtJambiAPI::isVariantFutureInterface(CoreAPI::futureInterface(__qt_this)))
                                __java_return_value = qtjambi_cast<jobject>(%env, QFuture<void>(*__qt_this).then(__qt_%1, future_createFutureFunction<void>(%env, %in)));`}
                    }
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            else
                                __java_return_value = qtjambi_cast<jobject>(%env, __qt_this->then(__qt_%1, future_createFutureFunction<QVariant>(%env, %2)));`}
                    }
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QFuture<R>"
                    }
                }
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Clone
            Text{content: String.raw`
                const QFutureInterfaceBase* base = CoreAPI::futureInterface(__qt_this);
                if(!QtJambiAPI::isVariantFutureInterface(base))
                    __java_return_value = qtjambi_cast<jobject>(__jni_env, QFuture<void>(*__qt_this));
                else
                `}
        }
        InjectCode{
            target: CodeClass.Deleter
            position: Position.Position3
            Text{content: String.raw`
                QFutureInterfaceBase* base = CoreAPI::futureInterface(reinterpret_cast<QFuture<QVariant> *>(%this));
                if(!QtJambiAPI::isVariantFutureInterface(base))
                    delete reinterpret_cast<QFuture<void> *>(%this);
                else`
            }
        }
        InjectCode{
            target: CodeClass.Destructor
            position: Position.Beginning
            Text{content: String.raw`
                QFutureInterfaceBase* base = CoreAPI::futureInterface(reinterpret_cast<QFuture<QVariant> *>(%this));
                if(!QtJambiAPI::isVariantFutureInterface(base))
                    reinterpret_cast<QFuture<void>*>(%this)->~QFuture<void>();
                else`
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFuture__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QFutureWatcherBase"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "waitForFinished()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                        CoreAPI::invokeAndCatch(%env, __qt_this, [](void* ptr){
                        QFutureWatcherBase *__qt_this = reinterpret_cast<QFutureWatcherBase *>(ptr);`}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: "});"}
            }
        }
        ModifyFunction{
            signature: "futureInterface()"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QFutureInterfaceBase"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = qtjambi_cast<QFutureInterfaceBase*>(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "futureInterface() const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "io.qt.core.QFutureInterfaceBase"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Shell
                    Text{content: "%out = qtjambi_cast<const QFutureInterfaceBase*>(%env, %in);"}
                }
            }
        }
    }

    ObjectType{
        name: "QFutureWatcher"
        disableNativeIdUsage: true
        template: true
        TemplateArguments{
            arguments: ["QVariant"]
        }
    }

    ObjectType{
        name: "QFutureWatcher<QVariant>"
        isGeneric: true
        disableNativeIdUsage: true
        generate: false
    }

    ObjectType{
        name: "QFutureSynchronizer"
        disableNativeIdUsage: true
        template: true
        TemplateArguments{
            arguments: ["QVariant"]
        }
    }

    ObjectType{
        name: "QFutureSynchronizer<QVariant>"
        isGeneric: true
        disableNativeIdUsage: true
        generate: false
    }

    ObjectType{
        name: "QThreadPool"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "utils_p.h"
                location: Include.Global
            }
        }
        FunctionalType{
            name: "Callable"
            using: "std::function<void()>"
            generate: false
        }
        ModifyFunction{
            signature: "start(std::function<void()>,int)"
            remove: RemoveFlag.All
            until: 6.5
        }
        ModifyFunction{
            signature: "tryStart(std::function<void()>)"
            remove: RemoveFlag.All
            until: 6.5
        }
        ModifyFunction{
            signature: "startOnReservedThread(std::function<void()>)"
            remove: RemoveFlag.All
            since: 6.3
            until: 6.5
        }
        ModifyFunction{
            signature: "start<Callable,true>(Callable&&,int)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "tryStart<Callable,true>(Callable&&)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "startOnReservedThread<Callable,true>(Callable&&)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "start(QRunnable *, int)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Runnable"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QRunnable* %out = nullptr;
if(Java::QtCore::QRunnable::isInstanceOf(%env, %in)){
    %out = qtjambi_cast<QRunnable*>(%env, %in);
    QtJambiAPI::setCppOwnership(%env, %in);
}else if(%in){
    JObjectWrapper __wrapper_%in(%env, %in);
    %out = QRunnable::create([__wrapper_%in](){
            QTJAMBI_TRY_ANY{
                // report the exception immediately on the pool thread; at thread exit there may be no JNI environment left
                QtJambiExceptionBlocker __blocker;
                if(JniEnvironmentExceptionInhibitor env{300}){
                    jobject object = env->NewLocalRef(__wrapper_runnable0.object(env));
                    QTJAMBI_TRY{
                        Java::Runtime::Runnable::run(env, object);
                    }QTJAMBI_CATCH(const JavaException& exn){
                        env.handleException(exn, "QRunnable::run()");
                    }QTJAMBI_TRY_END
                }
            }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
        });
}`}
                }
            }
        }
        ModifyFunction{
            signature: "startOnReservedThread(QRunnable *)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Runnable"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QRunnable* %out = nullptr;
if(Java::QtCore::QRunnable::isInstanceOf(%env, %in)){
    %out = qtjambi_cast<QRunnable*>(%env, %in);
    QtJambiAPI::setCppOwnership(%env, %in);
}else if(%in){
    JObjectWrapper __wrapper_%in(%env, %in);
    %out = QRunnable::create([__wrapper_%in](){
            QTJAMBI_TRY_ANY{
                // report the exception immediately on the pool thread; at thread exit there may be no JNI environment left
                QtJambiExceptionBlocker __blocker;
                if(JniEnvironmentExceptionInhibitor env{300}){
                    jobject object = env->NewLocalRef(__wrapper_runnable0.object(env));
                    QTJAMBI_TRY{
                        Java::Runtime::Runnable::run(env, object);
                    }QTJAMBI_CATCH(const JavaException& exn){
                        env.handleException(exn, "QRunnable::run()");
                    }QTJAMBI_TRY_END
                }
            }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
        });
}`}
                }
            }
            since: [6, 3]
        }
        ModifyFunction{
            signature: "tryStart(QRunnable *)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.Runnable"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QRunnable* %out = nullptr;
QtJambiScope scope;
if(Java::QtCore::QRunnable::isInstanceOf(%env, %in)){
    %out = qtjambi_cast<QRunnable*>(%env, %in);
    QtJambiAPI::setCppOwnership(%env, %in);
}else{
    JObjectWrapper __wrapper_%in(%env, %in);
    %out = QRunnable::create([__wrapper_%in](){
            QTJAMBI_TRY_ANY{
                // report the exception immediately on the pool thread; at thread exit there may be no JNI environment left
                QtJambiExceptionBlocker __blocker;
                if(JniEnvironmentExceptionInhibitor env{300}){
                    jobject object = env->NewLocalRef(__wrapper_runnable0.object(env));
                    QTJAMBI_TRY{
                        Java::Runtime::Runnable::run(env, object);
                    }QTJAMBI_CATCH(const JavaException& exn){
                        env.handleException(exn, "QRunnable::run()");
                    }QTJAMBI_TRY_END
                }
            }QTJAMBI_CATCH_ANY{}QTJAMBI_TRY_END
        });
    scope.addFinalAction([&](){
        if(!__java_return_value)
            delete %out;
        });
}`}
                }
            }
        }
    }

    InterfaceType{
        name: "QRunnable"
        implementing: "Runnable"

        Rejection{functionName: "create"}
        ModifyFunction{
            signature: "run()"
            noExcept: true
            blockExceptions: true
        }
        InjectCode{
            target: CodeClass.JavaInterface
            Text{content: String.raw`
public static QRunnable of(Runnable runnable) {
    if(runnable instanceof QRunnable) {
        return (QRunnable)runnable;
    }else if(runnable==null){
        return null;
    }else {
        return runnable::run;
    }
}`}
        }
        Rejection{
            className: "QGenericRunnable"
            since: 6.6
        }
    }


    ValueType{
        name: "QXmlStreamAttribute"
    }

    ValueType{
        name: "QXmlStreamAttributes"
        ModifyFunction{
            signature: "value(const QString &, const QLatin1String &)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "value(const QString &, const QLatin1StringView &)const"
            remove: RemoveFlag.All
            since: [6, 4]
            until: [6, 5]
        }
        ModifyFunction{
            signature: "value(QLatin1String, QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "value(QLatin1StringView, QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
            until: [6, 5]
        }
        ModifyFunction{
            signature: "value(QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "value(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
            until: [6, 5]
        }
        ModifyFunction{
            signature: "hasAttribute(QLatin1String)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "hasAttribute(QLatin1StringView)const"
            remove: RemoveFlag.All
            since: [6, 4]
            until: [6, 5]
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QXmlStreamAttributes___"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
bool operator<(const QXmlStreamAttribute& lhs, const QXmlStreamAttribute& rhs)
{
    return qHash(lhs) < qHash(rhs);
}
namespace QtJambiPrivate{
    template<>
    struct supports_less_than<QXmlStreamAttributes> : std::false_type{};
    template<>
    struct supports_stream_operators<QXmlStreamAttributes> : std::false_type{};
    template<>
    struct supports_debugstream<QXmlStreamAttributes> : std::false_type{};
}`}
        }
    }

    ValueType{
        name: "QXmlStreamNamespaceDeclaration"
    }

    ValueType{
        name: "QXmlStreamNotationDeclaration"
    }

    ValueType{
        name: "QXmlStreamEntityDeclaration"
    }

    ObjectType{
        name: "QXmlStreamReader"

        EnumType{
            name: "Error"
        }

        EnumType{
            name: "TokenType"
        }

        EnumType{
            name: "ReadElementTextBehaviour"
        }
        ModifyFunction{
            signature: "QXmlStreamReader(const char*)"
            remove: RemoveFlag.All
            until: [6,4]
        }
        ModifyFunction{
            signature: "addData(const char*)"
            remove: RemoveFlag.All
            until: [6,4]
        }
        ModifyFunction{
            signature: "setEntityResolver(QXmlStreamEntityResolver*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcEntityResolver"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setDevice(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QXmlStreamReader(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "clear()"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: "__rcDevice = null; // clear() call removes device from stream"}
            }
        }
    }

    ObjectType{
        name: "QXmlStreamWriter"
        ModifyFunction{
            signature: "QXmlStreamWriter(QString *)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QXmlStreamWriter(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QXmlStreamWriter(QByteArray *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "setDevice(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    ObjectType{
        name: "QLockFile"
        EnumType{
            name: "LockError"
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QLockFile__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "getLockInfo(qint64*, QString *, QString *) const"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            long long pid(0);
                            long long* %out = &pid;`}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QString hostname;
                            QString* %out = &hostname;`}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QString appname;
                            QString* %out = &appname;`}
                }
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "io.qt.core.QLockFile$LockInfo"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = %in ? Java::QtCore::QLockFile$LockInfo::newInstance(%env, jlong(pid), qtjambi_cast<jstring>(%env, hostname), qtjambi_cast<jstring>(%env, appname)) : nullptr;"}
                }
            }
        }
    }

    ObjectType{
        name: "QMessageAuthenticationCode"
        ModifyFunction{
            signature: "addData(QIODevice*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "addData(const char *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
            }
        }
        ModifyFunction{
            signature: "hashInto(QSpan<std::byte>, QByteArrayView, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<uchar>, QByteArrayView, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<std::byte>, QSpan<const QByteArrayView>, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "hashInto(QSpan<uchar>, QSpan<const QByteArrayView>, QByteArrayView, QCryptographicHash::Algorithm)"
            remove: RemoveFlag.All
            since: 6.8
        }
    }

    Rejection{
        className: "QAbstractFileEnginePrivate"
    }

    ObjectType{
        name: "QAbstractFileEngineIterator"
        EnumType{
            name: "EntryInfoType"
            extensible: true
        }
        packageName: "io.qt.core.internal"
        Implements{
            interfaces: "Iterable<@NonNull String>, java.util.Iterator<@NonNull String>"
            until: 6.7
        }
        ModifyFunction{
            signature: "QAbstractFileEngineIterator(const QString&, QDir::Filters, const QStringList&)"
            remove: RemoveFlag.All
            since: 6.8
        }
        InjectCode{
            InsertTemplate{
                name: "core.self_iterator"
                Replace{
                    from: "%ELEMENT_TYPE"
                    to: "@NonNull String"
                }
            }
            until: 6.7
        }
    }

    ObjectType{
        name: "QAbstractFileEngineHandler"
        InjectCode{
            target: CodeClass.Java
            position: Position.CommentIntro
            Text{
                content: String.raw`
<p>Java wrapper for Qt class <code>QAbstractFileEngineHandler</code></p>
<p>The handler object is immediately installed during creation. Every instance is owned by native library and is ignored by garbage collection.</p>
<p>By calling <code>dispose()</code>, this file engine handler is uninstalled.</p>
                `
            }
        }
        packageName: "io.qt.core.internal"
        ModifyFunction{
            signature: "QAbstractFileEngineHandler()"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: "QtJambi_LibraryUtilities.internal.setCppOwnership(this);"}
            }
        }
        ModifyFunction{
            signature: "create(const QString &) const"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
            until: 6.7 // unique_ptr as of 6.8
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QAbstractFileEngineHandler___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QAbstractFileEngine"

        Rejection{
            functionName: "extension"
        }
        Rejection{
            functionName: "supportsExtension"
        }
        Rejection{
            className: "ExtensionOption"
        }
        Rejection{
            className: "ExtensionReturn"
        }
        Rejection{
            className: "MapExtensionOption"
        }
        Rejection{
            className: "MapExtensionReturn"
        }
        Rejection{
            className: "UnMapExtensionOption"
        }
        Rejection{
            enumName: "Extension"
        }
        /*EnumType{
            name: "Extension"
            extensible: true
        }*/
        EnumType{
            name: "FileFlag"
        }
        EnumType{
            name: "FileName"
        }
        EnumType{
            name: "FileOwner"
        }
        EnumType{
            name: "FileTime"
        }
        packageName: "io.qt.core.internal"
        ModifyFunction{
            signature: "create(const QString &)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
        }
        ModifyFunction{
            signature: "cloneTo(QAbstractFileEngine *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "beginEntryList(QDir::Filters,const QStringList)"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
            until: 6.7 // since 6.8 unique_ptr
        }
        ModifyFunction{
            signature: "beginEntryList(const QString&, QDir::Filters, const QStringList&)"
            remove: RemoveFlag.All
            since: "6.8.0"
            until: "6.8.0"
            // this method is legacy in 6.8.0 and removed in 6.8.1
        }
        ModifyFunction{
            signature: "endEntryList()"
            ModifyArgument{
                index: "return"
                DefineOwnership{
                    codeClass: CodeClass.Shell
                    ownership: Ownership.Cpp
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Java
                }
            }
            until: 6.7 // since 6.8 unique_ptr
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "map(qint64, qint64, QFileDevice::MemoryMapFlags)"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "qMin<qsizetype>(%2, %this->size()-%1)"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "unmap(uchar*)"
            ModifyArgument{
                index: 1
                AsBuffer{}
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "result"
                }
                ArgumentMap{
                    index: 1
                    metaName: "buffer"
                }
                Text{content: "if(result && buffer!=null)\n    ((java.nio.Buffer)buffer).limit(0);"}
            }
        }
        ModifyFunction{
            signature: "read(char *, qint64)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
        }
        ModifyFunction{
            signature: "readLine(char *, qint64)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
        }
        ModifyFunction{
            signature: "write(const char *, qint64)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
        }
    }

    ObjectType{
        name: "QFSFileEngine"
        packageName: "io.qt.core.internal"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        Rejection{
            functionName: "extension"
        }
        Rejection{
            functionName: "supportsExtension"
        }
        ModifyFunction{
            signature: "beginEntryList(const QString&, QDir::Filters, const QStringList&)"
            remove: RemoveFlag.All
            since: "6.8.0"
            until: "6.8.0"
            // this method is legacy in 6.8.0 and removed in 6.8.1
        }
        ModifyFunction{
            signature: "open(QIODeviceBase::OpenMode, int)"
            remove: RemoveFlag.All
            // this method is removed in Qt 6.8.5
        }
        ModifyFunction{
            signature: "open(QIODeviceBase::OpenMode, int, QFileDevice::FileHandleFlags)"
            ModifyArgument{
                index: 2
                NoNullPointer{
                }
                ReplaceType{
                    modifiedType: "java.io.FileDescriptor"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = Java::Runtime::FileDescriptor::fd(%env, %in);"}
                }
            }
        }
    }

    ObjectType{
        name: "QCommandLineParser"
        Rejection{
            functionName: "tr"
        }

        Rejection{
            functionName: "trUtf8"
        }

        EnumType{
            name: "SingleDashWordOptionMode"
        }

        EnumType{
            name: "OptionsAfterPositionalArgumentsMode"
        }
        ExtraIncludes{
            Include{
                fileName: "QtCore/QScopeGuard"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "process(const QCoreApplication &)"
            rethrowExceptions: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    CoreAPI::preExit();
                    auto _qtjambi_unexit = qScopeGuard(&CoreAPI::unexit);`}
            }
        }
        ModifyFunction{
            signature: "process(QStringList)"
            rethrowExceptions: true
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: String.raw`
                    CoreAPI::preExit();
                    auto _qtjambi_unexit = qScopeGuard(&CoreAPI::unexit);`}
            }
        }
        ModifyFunction{
            signature: "showVersion()"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::preExit();"}
            }
        }
        ModifyFunction{
            signature: "showHelp(int)"
            InjectCode{
                target: CodeClass.Native
                position: Position.Beginning
                Text{content: "CoreAPI::preExit();"}
            }
        }
    }

    ObjectType{
        name: "QFileSelector"
    }

    ValueType{
        name: "QCommandLineOption"
        EnumType{
            name: "Flag"
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: String.raw`new(placement) QCommandLineOption(QLatin1String(" "));`}
        }
    }

    ValueType{
        name: "QCollator"
        implementing: "java.util.Comparator<@StrictNonNull String>"
        ModifyFunction{
            signature: "operator()(const QString &, const QString &)const"
            Delegate{name: "isLessThan"}
            ModifyArgument{
                index: 1
                replaceType: "java.lang.@NonNull CharSequence"
            }
            ModifyArgument{
                index: 2
                replaceType: "java.lang.@NonNull CharSequence"
            }
        }
        ModifyFunction{
            signature: "operator()(QStringView, QStringView)const"
            Delegate{name: "isLessThan"}
        }
        ModifyFunction{
            signature: "compare(const QString &, const QString &) const"
            ModifyArgument{
                index: 1
                replaceType: "java.lang.@NonNull CharSequence"
            }
            ModifyArgument{
                index: 2
                replaceType: "java.lang.@NonNull CharSequence"
            }
        }
        ModifyFunction{
            signature: "compare(const QChar *, int, const QChar *, int) const"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
            until: [6, 3]
        }
        ModifyFunction{
            signature: "compare(const QChar *, qsizetype, const QChar *, qsizetype) const"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
            since: [6, 4]
        }
        ModifyFunction{
            signature: "sortKey(const QString &) const"
        }
    }

    ValueType{
        name: "QCollatorSortKey"
        ModifyFunction{
            signature: "compare(QCollatorSortKey) const"
            remove: RemoveFlag.All
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: String.raw`new(placement) QCollatorSortKey(QCollator().sortKey(""));`}
        }
    }

    ValueType{
        name: "QStorageInfo"
    }

    ValueType{
        name: "QOperatingSystemVersion"
        EnumType{
            name: "OSType"
        }
        defaultSuperClass: "QtObject"
        ModifyFunction{
            signature: "QOperatingSystemVersion(QOperatingSystemVersionBase)"
            remove: RemoveFlag.All
            since: 6.3
        }
        CustomConstructor{
            type: CustomConstructor.Copy
            Text{content: "new(placement) QOperatingSystemVersion(copy->type(), copy->majorVersion(), copy->minorVersion(), copy->microVersion());"}
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: "new(placement) QOperatingSystemVersion(QOperatingSystemVersion::Unknown, -1);"}
        }
        until: "6.5.4"
    }
    ValueType{
        name: "QOperatingSystemVersion"
        generate: false
        EnumType{
            name: "OSType"
        }
        pushUpStatics: true
        since: "6.5.5"
        until: 6.5
    }
    ValueType{
        name: "QOperatingSystemVersion"
        EnumType{
            name: "OSType"
        }
        defaultSuperClass: "QtObject"
        ModifyFunction{
            signature: "QOperatingSystemVersion(QOperatingSystemVersionBase)"
            remove: RemoveFlag.All
            since: 6.3
        }
        CustomConstructor{
            type: CustomConstructor.Copy
            Text{content: "new(placement) QOperatingSystemVersion(copy->type(), copy->majorVersion(), copy->minorVersion(), copy->microVersion());"}
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: "new(placement) QOperatingSystemVersion(QOperatingSystemVersion::Unknown, -1);"}
        }
        since: 6.6
        until: "6.6.2"
    }
    ValueType{
        name: "QOperatingSystemVersion"
        generate: false
        EnumType{
            name: "OSType"
        }
        pushUpStatics: true
        since: "6.6.3"
    }

    ValueType{
        name: "QOperatingSystemVersionBase"
        javaName: "QOperatingSystemVersion"
        EnumType{
            name: "OSType"
        }
        generate: false
        since: 6.3
        until: "6.5.4"
    }
    ValueType{
        name: "QOperatingSystemVersionBase"
        javaName: "QOperatingSystemVersion"
        forceFinal: true
        generate: "no-shell"
        EnumType{
            name: "OSType"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                    /**
                     * <p>See <code>QOperatingSystemVersionBase::<wbr/>isAnyOfType(std::initializer_list&lt;QOperatingSystemVersionBase::OSType&gt;,<wbr/>QOperatingSystemVersionBase::OSType)</code></p>
                     */
                    public boolean isAnyOfType(@NonNull OSType@NonNull ... types){
                        return isAnyOfTypePrivate(types, this);
                    }
                    `
                }
            }
        }
        ModifyFunction{
            signature: "isAnyOfType(std::initializer_list<QOperatingSystemVersionBase::OSType>, QOperatingSystemVersionBase::OSType)"
            rename: "isAnyOfTypePrivate"
            access: Modification.Private
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: "new(placement) QOperatingSystemVersionBase(QOperatingSystemVersionBase::Unknown, -1);"}
        }
        since: "6.5.5"
        until: 6.5
    }
    ValueType{
        name: "QOperatingSystemVersionBase"
        javaName: "QOperatingSystemVersion"
        EnumType{
            name: "OSType"
        }
        generate: false
        since: 6.6
        until: "6.6.2"
    }
    ValueType{
        name: "QOperatingSystemVersionBase"
        javaName: "QOperatingSystemVersion"
        forceFinal: true
        generate: "no-shell"
        EnumType{
            name: "OSType"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                    /**
                     * <p>See <code>QOperatingSystemVersionBase::<wbr/>isAnyOfType(std::initializer_list&lt;QOperatingSystemVersionBase::OSType&gt;,<wbr/>QOperatingSystemVersionBase::OSType)</code></p>
                     */
                    public boolean isAnyOfType(@NonNull OSType@NonNull ... types){
                        return isAnyOfTypePrivate(types, this);
                    }
                    `
                }
            }
        }
        ModifyFunction{
            signature: "isAnyOfType(std::initializer_list<QOperatingSystemVersionBase::OSType>, QOperatingSystemVersionBase::OSType)"
            rename: "isAnyOfTypePrivate"
            access: Modification.Private
        }
        CustomConstructor{
            type: CustomConstructor.Default
            Text{content: "new(placement) QOperatingSystemVersionBase(QOperatingSystemVersionBase::Unknown, -1);"}
        }
        since: "6.6.3"
    }

    ValueType{
        name: "QOperatingSystemVersionUnexported"
        javaName: "QOperatingSystemVersion"
        generate: false
        since: 6.6
        until: "6.6.2"
    }

    ValueType{
        name: "QOperatingSystemVersionUnexported"
        javaName: "QOperatingSystemVersion"
        generate: false
        pushUpStatics: true
        since: "6.6.3"
    }

    ObjectType{
        name: "QLibraryInfo"

        EnumType{
            name: "LibraryPath"
            RejectEnumValue{
                name: "Qml2ImportsPath"
                since: [6, 2]
            }
        }
    }

    ObjectType{
        name: "QAnimationDriver"
    }

    ValueType{
        name: "QDeadlineTimer"
        ModifyFunction{
            signature: "QDeadlineTimer(QDeadlineTimer::ForeverConstant,Qt::TimerType)"
            noImplicitArguments: true
        }

        EnumType{
            name: "ForeverConstant"
        }
        Rejection{
            functionName: "_q_data"
        }
        CustomConstructor{
            type: CustomConstructor.Copy
            Text{content: String.raw`
                QDeadlineTimer* pointer = new(placement) QDeadlineTimer(copy->timerType());
                pointer->setPreciseDeadline(0, copy->deadlineNSecs(), copy->timerType());
                pointer->setPreciseRemainingTime(0, copy->remainingTimeNSecs(), copy->timerType());`}
        }
        ModifyFunction{
            signature: "operator+=(qint64)"
            rename: "addMSecs"
        }
        ModifyFunction{
            signature: "operator-=(qint64)"
            rename: "subtractMSecs"
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QDeadlineTimer__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QConcatenateTablesProxyModel"
        ModifyFunction{
            signature: "addSourceModel(QAbstractItemModel*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Add
                }
            }
        }
        ModifyFunction{
            signature: "removeSourceModel(QAbstractItemModel*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Take
                }
            }
        }
    }

    ObjectType{
        name: "QTransposeProxyModel"
        ModifyFunction{
            signature: "setSourceModel(QAbstractItemModel*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSourceModel"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    FunctionalType{
        name: "QFunctionPointer"
        generate: "no-shell"
        functionName: "invoke"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFunctionPointer__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QLibrary"
        EnumType{
            name: "LoadHint"
        }
    }

    ObjectType{
        name: "QChar"
        noInstance: true

        EnumType{
            name: "SpecialCharacter"
        }
        EnumType{
            name: "Script"
        }
        EnumType{
            name: "Category"
        }
        EnumType{
            name: "Direction"
        }
        EnumType{
            name: "Decomposition"
        }
        EnumType{
            name: "JoiningType"
        }
        EnumType{
            name: "CombiningClass"
        }
        EnumType{
            name: "UnicodeVersion"
        }
        ModifyFunction{
            signature: "surrogateToUcs4(char16_t,char16_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromUcs2(char16_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromUcs4(char32_t)"
            Instantiation{
                Argument{
                    type: "auto"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 0
                    replaceType: "java.lang.@NonNull String"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "%out = qtjambi_cast<jstring>(__jni_env, QStringView(__qt_return_value));"}
                    }
                }
            }
        }
    }

    ValueType{
        name: "QString"
        noImplicitConstructors: true
        implementing: "Appendable, CharSequence"
        forceFinal: true

        Rejection{enumName: "NormalizationForm"}
        Rejection{className: "DataPointer"}
        Rejection{functionName: "rightRef"}
        Rejection{functionName: "leftRef"}
        Rejection{functionName: "midRef"}
        Rejection{functionName: "splitRef"}
        Rejection{functionName: "sprintf"}
        Rejection{functionName: "asprintf"}
        Rejection{functionName: "vasprintf"}
        Rejection{functionName: "fromStdU32String"}
        Rejection{functionName: "normalized"}
        Rejection{functionName: "fromStdU16String"}
        Rejection{functionName: "fromWCharArray"}
        Rejection{functionName: "fromStdWString"}
        Rejection{functionName: "tokenize"}
        Rejection{functionName: "fromStdString"}
        Rejection{functionName: "toWCharArray"}
        Rejection{functionName: "toUInt"}
        Rejection{functionName: "toUShort"}
        Rejection{functionName: "toULong"}
        Rejection{functionName: "toULongLong"}
        Rejection{functionName: "toStdU16String"}
        Rejection{functionName: "toStdU32String"}
        Rejection{functionName: "toStdWString"}
        Rejection{functionName: "u16string_view"}
        Rejection{functionName: "toStdString"}
        Rejection{functionName: "toLong"}
        Rejection{functionName: "push_back"}
        Rejection{functionName: "push_front"}

        IteratorType{
            name: "const_iterator"
            javaName: "QString$ConstIterator"
        }

        IteratorType{
            name: "iterator"
            javaName: "QString$Iterator"
            isConst: false
        }
        IteratorType{
            name: "reverse_iterator"
            javaName: "QString$ReverseIterator"
        }
        IteratorType{
            name: "const_reverse_iterator"
            javaName: "QString$ConstReverseIterator"
        }

        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "utils.h"
                location: Include.Local
            }
            Include{
                fileName: "iterators_p.h"
                location: Include.Local
            }
        }

        EnumType{
            name: "SectionFlag"
        }

        ModifyFunction{
            signature: "rbegin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "rend()const"
            remove: RemoveFlag.All
        }

        ModifyFunction{
            signature: "rbegin()"
            Delegate{name: "reverseBegin"}
        }
        ModifyFunction{
            signature: "rend()"
            Delegate{name: "reverseEnd"}
        }

        ModifyFunction{
            signature: "crbegin()const"
            Delegate{name: "constReverseBegin"}
        }
        ModifyFunction{
            signature: "crend()const"
            Delegate{name: "constReverseEnd"}
        }

        ModifyFunction{
            signature: "constBegin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constEnd()const"
            remove: RemoveFlag.All
        }

        ModifyFunction{
            signature: "cbegin()const"
            Delegate{name: "constBegin"}
        }
        ModifyFunction{
            signature: "cend()const"
            Delegate{name: "constEnd"}
        }

        ModifyFunction{
            signature: "QString(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator std::u16string_view()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "prepend(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QString(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "QString(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "prepend(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "prepend(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "prepend(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "append(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "append(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "append(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "lastIndexOf(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: 6.2
        }
        ModifyFunction{
            signature: "lastIndexOf(QStringView,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "indexOf(QStringView,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "startsWith(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "endsWith(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "count(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "contains(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare(QStringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare(QStringView,QString,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare(QString,QStringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "lastIndexOf(QLatin1StringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "lastIndexOf(QLatin1StringView,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "indexOf(QLatin1StringView,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "startsWith(QLatin1StringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "endsWith(QLatin1StringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "contains(QLatin1StringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "lastIndexOf(QLatin1String,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "lastIndexOf(QLatin1String,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: 6.2
            until: [6, 3]
        }
        ModifyFunction{
            signature: "indexOf(QLatin1String,qsizetype,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "startsWith(QLatin1String,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "endsWith(QLatin1String,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "contains(QLatin1String,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "compare(QLatin1StringView,QString,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "compare(QLatin1String,QString,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "compare(QLatin1StringView,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "compare(QString,QLatin1StringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "compare(QString,QLatin1String,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "compare(QLatin1String,Qt::CaseSensitivity)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "insert(qsizetype,QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "replace(QChar,QLatin1StringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "replace(QLatin1StringView,QLatin1StringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "replace(QString,QLatin1StringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "replace(QLatin1StringView,QString,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "remove(QLatin1StringView,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "insert(qsizetype,QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "replace(QChar,QLatin1String,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "replace(QLatin1String,QLatin1String,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "replace(QString,QLatin1String,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "replace(QLatin1String,QString,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "remove(QLatin1String,Qt::CaseSensitivity)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "localeAwareCompare(QStringView,QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "insert(qsizetype,QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "insert(qsizetype,const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(long,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(ulong,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(uint,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "number(qulonglong,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "arg(long,int,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "arg(ulong,int,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "arg(qulonglong,int,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "arg(uint,int,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "arg(ushort,int,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "front()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "back()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "end()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "begin()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "data()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromRawData(const char16_t*,qsizetype)"
            remove: RemoveFlag.All
            since: [6, 10]
        }
        ModifyFunction{
            signature: "data() const"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->capacity()"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                    if(%this->size()<%this->capacity())
                        PersistentDataJBuffer::setLimit(%env, __java_return_value, jsize(%this->size()));`}
            }
        }
        ModifyFunction{
            signature: "constData() const"
            rename: "toArray"
            ModifyArgument{
                index: 0
                NoNullPointer{}
                AsArray{
                    lengthExpression: "%this->size()"
                }
            }
        }
        ModifyFunction{
            signature: "localeAwareCompare(QStringView)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "arg(QLatin1StringView,int,QChar)const"
            remove: RemoveFlag.All
            since: [6, 4]
            until: 6.8
        }
        ModifyFunction{
            signature: "arg(QLatin1String,int,QChar)const"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "arg(QStringView,int,QChar)const"
            remove: RemoveFlag.All
            until: 6.8
        }
        ModifyFunction{
            signature: "setNum(long, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(qulonglong, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(ulong, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(uint, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setNum(ushort, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+=(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator+=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator+=(QUtf8StringView)"
            remove: RemoveFlag.All
            since: [6, 5]
        }
        ModifyFunction{
            signature: "operator+=(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{//in favor to operator+
            signature: "operator+=(QString)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+=(QChar)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+=(QByteArray)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator+=(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator>(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>=(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<=(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator!=(const char16_t*)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator[](qsizetype)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "i"
                }
                Text{content: String.raw`
                    if(i<0 || i>size())
                        throw new IndexOutOfBoundsException(""+i);`}
            }
        }
        ModifyFunction{
            signature: "operator[](qsizetype)const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "index"
                }
                Text{content: String.raw`
                    if(index<0 || index>size())
                        throw new IndexOutOfBoundsException(""+index);`}
            }
        }
        ModifyFunction{
            signature: "operator<(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<(std::nullptr_t)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<=(std::nullptr_t)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>=(std::nullptr_t)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>(std::nullptr_t)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(std::nullptr_t)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator!=(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>=(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<=(const char*)const"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator<(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
            until: 6.7
        }
        ModifyFunction{
            signature: "operator<=(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator<=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
            until: 6.7
        }
        ModifyFunction{
            signature: "operator>(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator>(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator>=(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator>=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
            until: 6.7
        }
        ModifyFunction{
            signature: "operator==(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator==(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
            until: 6.7
        }
        ModifyFunction{
            signature: "assign(QAnyStringView)"
            remove: RemoveFlag.All
            since: [6, 6]
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "QString(const QChar*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "fromLatin1<>(QByteArray)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromUtf8<>(QByteArray)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromLocal8Bit<>(QByteArray)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromLatin1(QByteArrayView)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromUtf8(QByteArrayView)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromLocal8Bit(QByteArrayView)"
            noImplicitArguments: true
        }
        ModifyFunction{
            signature: "fromLatin1(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "fromLocal8Bit(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "fromRawData(const QChar*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
            }
        }
        ModifyFunction{
            signature: "fromUcs4(const char32_t*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "fromUcs4(const uint*,qsizetype)"
            remove: RemoveFlag.All
            since: [6, 2]
        }
        ModifyFunction{
            signature: "fromUcs4(const uint*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            until: [6, 2]
        }
        ModifyFunction{
            signature: "fromUtf16(const char16_t*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "fromUtf16(const ushort*,qsizetype)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "fromUtf16(const ushort*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
            }
            until: [6, 3]
        }
        ModifyFunction{
            signature: "fromUtf8(const char*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
            }
        }
        ModifyFunction{
            signature: "append(const QChar*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 2
                replaceType: "int"
            }
        }
        ModifyFunction{
            signature: "insert(qsizetype,const QChar*,qsizetype)"
            ModifyArgument{
                index: 2
                AsBuffer{
                    lengthParameter: 3
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "replace(qsizetype, qsizetype, const QChar*, qsizetype)"
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "swap(QString&)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.QString"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QString& %out = *QtJambiAPI::convertJavaObjectToNative<QString>(%env, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "prepend(const QChar*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "replace(const QChar*,qsizetype,const QChar*,qsizetype,Qt::CaseSensitivity)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            ModifyArgument{
                index: 3
                AsBuffer{
                    lengthParameter: 4
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "prepend(const QChar*,qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "toInt(bool*,int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toLongLong(bool*,int) const"
            rename: "toLong"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toShort(bool*,int) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toDouble(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "toFloat(bool*) const"
            throwing: "NumberFormatException"
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        bool ok(false);
                        bool* %out = &ok;`}
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                Text{content: String.raw`
                        if(!ok)
                            JavaException::raise<Java::Runtime::NumberFormatException>(%env, "Unable to parse number." QTJAMBI_STACKTRACEINFO );`}
            }
        }
        ModifyFunction{
            signature: "setRawData(const QChar *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "setUnicode(const QChar *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "setUnicode<>(const char16_t *, qsizetype)"
            remove: RemoveFlag.All
            since: 6.9
        }
        ModifyFunction{
            signature: "setUtf16(const ushort *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            until: 6.8
        }
        ModifyFunction{
            signature: "setUtf16<>(const ushort *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "setUtf16(const char16_t *, qsizetype)"
            ModifyArgument{
                index: 1
                AsBuffer{
                    lengthParameter: 2
                    AsArray{}
                }
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "isSharedWith(QString) const"
            ModifyArgument{
                index: 1
                NoNullPointer{
                }
                ReplaceType{
                    modifiedType: "io.qt.core.QString"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QString& %out = *qtjambi_cast<QString*>(%env, %scope, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "unicode() const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "char[]"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        jint size = jint(__qt_this->size());
                        %out = qtjambi_cast<jcharArray>(%env, %scope, %in, size);`}
                }
            }
        }
        ModifyFunction{
            signature: "utf16() const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "short[]"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        jint size = 0;
                        while(%in[size]!=0)
                            ++size;
                        %out = qtjambi_cast<jshortArray>(%env, %scope, %in, size);`}
                }
            }
        }
        ModifyFunction{
            signature: "length()const"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
            }
        }
        ModifyFunction{
            signature: "append(QUtf8StringView)"
            remove: RemoveFlag.All
            since: [6,5]
        }
        ModifyFunction{
            signature: "prepend(QUtf8StringView)"
            remove: RemoveFlag.All
            since: [6,5]
        }
        ModifyFunction{
            signature: "insert(qsizetype,QUtf8StringView)"
            remove: RemoveFlag.All
            since: [6,5]
        }
        ModifyFunction{
            signature: "operator>(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QString,const char16_t*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QString,const char*)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator><>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=<>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=<>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<<>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==<>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=<>(QUtf8StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QLatin1StringView)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator>=(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<=(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator!=(QString,std::nullptr_t)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "operator==(QString,QByteArray)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
            }
            since: 6.8
        }
        ModifyFunction{
            signature: "operator<(QString,QByteArray)"
            ModifyArgument{
                index: 2
                noImplicitCalls: true
            }
            since: 6.8
        }
        FunctionalType{
            name: "Predicate"
            generate: false
            using: "std::function<bool(QChar)>"
        }
        ModifyFunction{
            signature: "removeIf<Predicate>(Predicate)"
            Instantiation{
                Argument{
                    type: "std::function<bool(QChar)>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "auto %out = std::bind(Java::QtCore::QString$Predicate::test, %env, %in, std::placeholders::_1);"}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "arg<T,true>(T,int,int,QChar)const"
            Instantiation{
                Argument{
                    type: "qint32"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "qint64"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "qint16"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "qint8"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "bool"
                    isImplicit: true
                }
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "arg<T,true>(T,int,char,int,QChar)const"
            Instantiation{
                Argument{
                    type: "double"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "float"
                    isImplicit: true
                }
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "arg<T,true>(T,int,QChar)const"
            Instantiation{
                Argument{
                    type: "QStringView"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "char16_t"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "QString"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "java.lang.@NonNull CharSequence"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QStringView %out = qtjambi_cast<QStringView>(%env, %scope, %in);"}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "QtJambiString"
                    isImplicit: true
                }
            }
            Instantiation{
                Argument{
                    type: "QByteArrayView"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    InhibitImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
                }
            }
            Instantiation{
                Argument{
                    type: "QByteArray"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    InhibitImplicitCall{type: "byte @NonNull[]"}
                }
            }
            since: 6.9
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QString__"
                quoteBeforeLine: "}// class"
            }
        }
    }
    GlobalFunction{
        signature: "operator+(QString,const char*)"
        remove: RemoveFlag.All
    }
    GlobalFunction{
        signature: "operator+(QString&&,const char*)"
        remove: RemoveFlag.All
        since: 6.9
    }
    EnumType{
        name: "StringComparison"
        javaScope: "QString"
        Rename{
            to: "Comparison"
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.CommentIntro
            Text{content: String.raw`
Enum entries for string comparison.
@see io.qt.core.QString#compare(CharSequence, io.qt.core.Qt.CaseSensitivity)
@see io.qt.core.QString#contains(CharSequence, io.qt.core.Qt.CaseSensitivity)
@see io.qt.core.QString#startsWith(CharSequence, io.qt.core.Qt.CaseSensitivity)
@see io.qt.core.QString#endsWith(CharSequence, io.qt.core.Qt.CaseSensitivity)
`}
        }
    }

    ObjectType{
        name: "QtJambiStringList"
        extendType: "QStringList"
        ModifyFunction{
            signature: "QtJambiStringList(QList<QString>)"
            AddTypeParameter{
                name: "Stringable"
                extending: "CharSequence"
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.util.@NonNull Collection<@NonNull Stringable>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QList<QString>& %out = qtjambi_cast<const QList<QString>&>(%env, %scope, %in);"}
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QStringList__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QtJambiItemSelection"
        extendType: "QItemSelection"
    }

    ObjectType{
        name: "QPluginLoader"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "java.io.*"
                location: Include.Java
            }
            Include{
                fileName: "java.net.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.function.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.logging.*"
                location: Include.Java
            }
            Include{
                fileName: "io.qt.core.internal.*"
                location: Include.Java
            }
        }
        ModifyFunction{
            signature: "metaData() const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QJsonValue iid = %in.value("IID");
if(iid.isString()){
    if(jclass iface = CoreAPI::getInterfaceByIID(%env, iid.toString().toUtf8())){
        %in.insert("interface", QtJambiAPI::getClassName(%env, iface));
    }
}
%out = qtjambi_cast<jobject>(%env, std::move(%in));`}
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPluginLoader_java__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    GlobalFunction{
        signature: "qRegisterStaticPluginFunction(QStaticPlugin)"
        remove: RemoveFlag.All
    }

    ObjectType{
        name: "QFactoryLoader"
        packageName: "io.qt.core.internal"
        ExtraIncludes{
            Include{
                fileName: "io.qt.core.*"
                location: Include.Java
            }
            Include{
                fileName: "java.io.*"
                location: Include.Java
            }
            Include{
                fileName: "java.lang.reflect.*"
                location: Include.Java
            }
            Include{
                fileName: "java.util.logging.*"
                location: Include.Java
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/ArrayAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "QFactoryLoader(QFactoryLoader)"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "QFactoryLoader(const char *, const QString &, Qt::CaseSensitivity)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.Class<? extends QtObjectInterface>"
                }
                NoNullPointer{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        const char* %out = CoreAPI::getInterfaceIID(%env, %in);
                        if(!%out){
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Class %""1 is not registered as plugin interface.").arg(QtJambiAPI::getClassNamePrintable(%env, %in)) QTJAMBI_STACKTRACEINFO);
                        }`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: String.raw`"/"`
                }
            }
            InjectCode{
                target: CodeClass.Java
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: "QtUtilities.initializePackage(%1);"}
            }
            InjectCode{
                target: CodeClass.Java
                since: [6, 3]
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                    if(%2==null || !%2.startsWith("/"))
                        throw new IllegalArgumentException("For historical reasons, the suffix must start with '/' (and it can't be empty)");`}
            }
        }
        ModifyFunction{
            signature: "metaData() const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
for(QJsonObject& obj : %in){
    if(obj[QStringLiteral("IID")].isString()){
        if(jclass iface = CoreAPI::getInterfaceByIID(%env, obj[QStringLiteral("IID")].toString().toUtf8())){
            obj["interface"] = QtJambiAPI::getClassName(%env, iface);
        }
    }
}
%out = qtjambi_cast<jobject>(%env, std::move(%in));`}
                    until: [6, 2]
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
for(QPluginParsedMetaData& obj : __qt_return_value){
    QCborMap map = obj.toCbor();
    QCborValue iid = map.value(QStringLiteral("IID"));
    if(iid.isString()){
        if(jclass iface = CoreAPI::getInterfaceByIID(__jni_env, iid.toString().toUtf8())){
            map.insert(QStringLiteral("interface"), QtJambiAPI::getClassName(__jni_env, iface));
        }
    }
    obj.~QPluginParsedMetaData();
    new (&obj) QCborValue(map);
}
%out = qtjambi_cast<jobject>(%env, std::move(%in));`}
                    since: [6, 3]
                }
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFactoryLoader__"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFactoryLoader_62_"
                quoteBeforeLine: "}// class"
                until: [6, 2]
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QFactoryLoader_63_"
                quoteBeforeLine: "}// class"
                since: [6, 3]
            }
        }
    }

    ValueType{
        name: "QPluginParsedMetaData"
        packageName: "io.qt.core.internal"
        CustomConstructor{
            type: CustomConstructor.Copy
            Text{content: "new(placement) QCborValue(copy->toCbor());"}
        }
        ModifyFunction{
            signature: "QPluginParsedMetaData(QByteArrayView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toJson() const"
            remove: RemoveFlag.All
        }
        since: [6, 3]
    }

    ValueType{
        name: "QStaticPlugin"
        forceFinal: true
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JObjectWrapper"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QStaticPlugin_java__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "metaData() const"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
QJsonValue iid = %in.value("IID");
if(iid.isString()){
    if(jclass iface = CoreAPI::getInterfaceByIID(%env, iid.toString().toUtf8())){
        %in.take("IID");
        %in.insert("interface", QJsonValue::fromVariant(QVariant::fromValue<JObjectWrapper>(JObjectWrapper(%env, iface))));
    }
}
%out = qtjambi_cast<jobject>(%env, std::move(%in));`}
                }
            }
        }
    }

    ValueType{
        name: "QMetaType"
        //implementing: "java.util.Comparator<@Nullable Object>"

        Rejection{functionName: "destroy"}
        Rejection{functionName: "construct"}
        Rejection{functionName: "destruct"}
        Rejection{functionName: "registerDebugStreamOperator"}
        Rejection{functionName: "registerConverter"}
        Rejection{functionName: "registerComparators"}
        Rejection{functionName: "registerEqualsComparator"}
        Rejection{functionName: "registerNormalizedTypedef"}
        Rejection{functionName: "registerTypedef"}
        Rejection{className: "ConverterFunction"}
        Rejection{className: "Constructor"}
        Rejection{className: "Creator"}
        Rejection{className: "Deleter"}
        Rejection{className: "Destructor"}
        Rejection{className: "LoadOperator"}
        Rejection{className: "SaveOperator"}
        Rejection{className: "TypedConstructor"}
        Rejection{className: "TypedDestructor"}
        Rejection{className: "MutableViewFunction"}

        Rejection{
            functionName: "registerConverterFunction"
        }

        Rejection{
            functionName: "registerMutableViewFunction"
        }

        Rejection{
            functionName: "registerMutableView"
        }

        Rejection{
            functionName: "unregisterMutableViewFunction"
        }

        Rejection{
            functionName: "view"
        }

        Rejection{
            functionName: "iface"
        }

        EnumType{
            name: "TypeFlag"
            RejectEnumValue{
                name: "MovableType"
            }
        }

        EnumType{
            name: "Type"
            extensible: true
            RejectEnumValue{
                name: "QReal"
                remove: true
            }
            RejectEnumValue{
                name: "FirstCoreType"
            }
            RejectEnumValue{
                name: "LastCoreType"
            }
            RejectEnumValue{
                name: "FirstGuiType"
            }
            RejectEnumValue{
                name: "LastGuiType"
            }
            RejectEnumValue{
                name: "FirstWidgetsType"
            }
            RejectEnumValue{
                name: "LastWidgetsType"
            }
            RejectEnumValue{
                name: "HighestInternalId"
            }
        }

        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "hasRegisteredConverterFunction<From,To>()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "hasRegisteredMutableViewFunction<From,To>()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "canView(QMetaType,QMetaType)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "hasRegisteredMutableViewFunction(QMetaType,QMetaType)"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaType___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaType_toString__"
                quoteBeforeLine: "}// class"
                until: 6.4
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMetaType_69__"
                quoteBeforeLine: "}// class"
                since: 6.9
            }
        }
        ModifyFunction{
            signature: "fromType<T>()"
            Instantiation{
                proxyCall: "CoreAPI::registerMetaType"
                Argument{
                    type: "QObject"
                }
                AddArgument{
                    index: 1
                    name: "clazz"
                    type: "java.lang.@Nullable Class<?>"
                    comment: "Java class of the meta type"
                }
                AddArgument{
                    index: 2
                    name: "instantiations"
                    type: "io.qt.core.@NonNull QMetaType @NonNull..."
                    comment: "only required for generic container types"
                }
                ModifyArgument{
                    index: 0
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "%out = qtjambi_cast<jobject>(%env, QMetaType(%in));"}
                    }
                    comment: "meta type instance representing the class"
                }
                InjectCode{
                    target: CodeClass.Java
                    Text{content: String.raw`
if(instantiations==null || instantiations.length==0){
    instantiations = CoreUtility.findSuperInstantiations(clazz);
}`}
                }
            }
        }
        ModifyFunction{
            signature: "hasRegisteredDebugStreamOperator<T>()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare(const void *, const void *) const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                    %1 = cast(javaType(), %1);
                    %2 = cast(javaType(), %2);`}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
if(%in==QPartialOrdering::Less){
    %out = -1;
}else if(%in==QPartialOrdering::Greater){
    %out = 1;
}else if(%in==QPartialOrdering::Unordered){
    %out = -127;
}else{
    %out = 0;
}`}
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QVariant var1 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                            const void* %out = var1.data();`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var2 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        const void* %out = var2.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "compare(const void *, const void *, int, int *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                ArgumentMap{
                    index: 3
                    metaName: "%3"
                }
                Text{content: String.raw`
                    %1 = cast(javaType(%3), %1);
                    %2 = cast(javaType(%3), %2);`}
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "java.util.OptionalInt"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptionalInt(%env, %in, %4);"}
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var1 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%3));
                        const void* %out = var1.data();`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var2 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%3));
                        const void* %out = var2.data();`}
                }
            }
            ModifyArgument{
                index: 4
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        int %in = 0;
                        int* %out = &%in;`}
                }
            }
        }
        ModifyFunction{
            signature: "equals(const void *, const void *) const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: String.raw`
                    %1 = cast(javaType(), %1);
                    %2 = cast(javaType(), %2);`}
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var1 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        const void* %out = var1.data();`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var2 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        const void* %out = var2.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "equals(const void *, const void *, int, int *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                ArgumentMap{
                    index: 3
                    metaName: "%3"
                }
                Text{content: String.raw`
                    %1 = cast(javaType(%3), %1);
                    %2 = cast(javaType(%3), %2);`}
            }
            ModifyArgument{
                index: 0
                NoNullPointer{}
                ReplaceType{
                    modifiedType: "java.util.OptionalInt"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptionalInt(%env, %in, %4);"}
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var1 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%3));
                        const void* %out = var1.data();`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant var2 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%3));
                        const void* %out = var2.data();`}
                }
            }
            ModifyArgument{
                index: 4
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        int %in = 0;
                        int* %out = &%in;`}
                }
            }
        }
        ModifyFunction{
            signature: "create(const void *) const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: "%1 = cast(javaType(), %1);"}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Ignore
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            */
                            %out = qtjambi_cast<jobject>(%env, variant);`}
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        /*`}
                }
            }
        }
        ModifyFunction{
            signature: "create(int,const void *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: "%2 = cast(javaType(%1), %2);"}
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Ignore
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        */
                        %out = qtjambi_cast<jobject>(%env, variant);`}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%1));
                        /*`}
                }
            }
        }
        ModifyFunction{
            signature: "load(QDataStream &, void *) const"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant outVariant(*__qt_this, nullptr);
                        void *%out = outVariant.data();`}
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull Optional<@Nullable Object>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptional(%env, %in, %in ? qtjambi_cast<jobject>(%env, outVariant) : nullptr);"}
                }
            }
        }
        ModifyFunction{
            signature: "load(QDataStream &, int, void *)"
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant outVariant(QMetaType(%2), nullptr);
                        void *%out = outVariant.data();`}
                }
            }
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull Optional<@Nullable Object>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptional(%env, %in, %in ? qtjambi_cast<jobject>(%env, outVariant) : nullptr);"}
                }
            }
        }
        ModifyFunction{
            signature: "save(QDataStream &, const void *) const"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: "%2 = cast(javaType(), %2);"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        if(!variant.isValid())
                            return false;
                        const void* %out = variant.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "save(QDataStream &, int, const void *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                ArgumentMap{
                    index: 3
                    metaName: "%3"
                }
                Text{content: "%3 = cast(javaType(%2), %3);"}
            }
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%2));
                        if(!variant.isValid())
                            return false;
                        const void* %out = variant.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "debugStream(QDebug &, const void *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: "%2 = cast(javaType(), %2);"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, *__qt_this);
                        if(!variant.isValid())
                            return false;
                        const void* %out = variant.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "debugStream(QDebug &, const void *, int)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                ArgumentMap{
                    index: 3
                    metaName: "%3"
                }
                Text{content: "%2 = cast(javaType(%3), %2);"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%3));
                        if(!variant.isValid())
                            return false;
                        const void* %out = variant.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "convert(QMetaType, const void *, QMetaType, void *)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull Optional<@Nullable Object>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptional(%env, %in, %in ? qtjambi_cast<jobject>(%env, %4) : nullptr);"}
                }
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant2 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_%1);
                        if(!variant2.isValid())
                            return QtJambiAPI::newJavaOptional(%env, false, nullptr);
                        const void* %out = variant2.data();`}
                }
            }
            ModifyArgument{
                index: 4
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant %in(__qt_%3, nullptr);
                        void * %out = %in.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "convert(const void *, int, void *, int)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull Optional<@Nullable Object>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = QtJambiAPI::newJavaOptional(%env, %in, %in ? qtjambi_cast<jobject>(%env, %3) : nullptr);"}
                }
            }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant1 = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%2));
                        if(!variant1.isValid())
                            return QtJambiAPI::newJavaOptional(%env, false, nullptr);
                        const void* %out = variant1.data();`}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant %in(QMetaType(%4), nullptr);
                        void * %out = %in.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "fromName(QByteArrayView)"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "java.lang.@NonNull String"}
            }
        }
        ModifyFunction{
            signature: "isValid(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.9
        }
        ModifyFunction{
            signature: "isRegistered(Qt::Disambiguated_t)const"
            ModifyArgument{
                index: 1
                RemoveArgument{}
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "constexpr Qt::Disambiguated_t %out = Qt::Disambiguated;"}
                }
            }
            since: 6.9
            until: 6
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Equals
            Text{content: "if(other instanceof Type) return id()==((Type)other).value();"}
        }
    }

    GlobalFunction{
        signature: "qRegisterMetaType<T>()"
        targetType: "QMetaType"
        Instantiation{
            proxyCall: "CoreAPI::registerMetaType"
            Delegate{
                name: "registerMetaType"
                deprecated: true
            }
            Argument{
                type: "QObject"
            }
            AddArgument{
                index: 1
                name: "clazz"
                type: "java.lang.@Nullable Class<?>"
                comment: "Java class to be registered"
            }
            AddArgument{
                index: 2
                name: "instantiations"
                type: "io.qt.core.@NonNull QMetaType @NonNull..."
                comment: "only required for generic container types"
            }
            ModifyArgument{
                index: 0
                comment: "found meta type id"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = jint(%in.id());"}
                }
            }
            InjectCode{
                target: CodeClass.Java
                Text{content: String.raw`
if(instantiations==null || instantiations.length==0){
    instantiations = CoreUtility.findSuperInstantiations(clazz);
}`}
            }
        }
    }

    GlobalFunction{
        signature: "qMetaTypeId<T>()"
        targetType: "QMetaType"
        Instantiation{
            proxyCall: "CoreAPI::registeredMetaType"
            Delegate{
                name: "metaTypeId"
                deprecated: true
            }
            Argument{
                type: "QObject"
            }
            AddArgument{
                index: 1
                name: "clazz"
                type: "java.lang.@Nullable Class<?>"
                comment: " Java class of the meta type"
            }
            AddArgument{
                index: 2
                name: "instantiations"
                type: "io.qt.core.@NonNull QMetaType @NonNull..."
                comment: "only required for generic container types"
            }
            ModifyArgument{
                index: 0
                comment: "found meta type id"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = jint(%in.id());"}
                }
            }
            InjectCode{
                target: CodeClass.Java
                Text{content: String.raw`
if(instantiations==null || instantiations.length==0){
    instantiations = CoreUtility.findSuperInstantiations(clazz);
}`}
            }
        }
    }

    ValueType{
        name: "QVariant"
        noImplicitConstructors: true
        ExtraIncludes{
            Include{
                fileName: "QtCore/QScopeGuard"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        Rejection{functionName: "view"}
        Rejection{functionName: "view<T>"}
        Rejection{functionName: "canView"}
        Rejection{functionName: "canView<T>"}
        Rejection{functionName: "emplace"}
        Rejection{className: "Handler"}
        Rejection{className: "Private"}
        Rejection{className: "PrivateShared"}
        Rejection{className: "f_canConvert"}
        Rejection{className: "f_clear"}
        Rejection{className: "f_compare"}
        Rejection{className: "f_convert"}
        Rejection{className: "f_construct"}
        Rejection{className: "f_debugStream"}
        Rejection{className: "f_load"}
        Rejection{className: "f_null"}
        Rejection{className: "f_save"}
        Rejection{className: "ConstPointer"}
        Rejection{className: "ConstReference"}
        Rejection{className: "Pointer"}
        Rejection{className: "Reference"}

        ModifyFunction{
            signature: "QVariant(QMap<QString,QVariant>)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.util.@Nullable NavigableMap<@NonNull String,? extends @Nullable Object>"
                }
            }
        }
        ModifyFunction{
            signature: "QVariant(qulonglong)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QVariant(uint)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QVariant(QStringList)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QVariant(const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QVariant(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "QVariant(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "data()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "equals(QVariant)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constData()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toReal(bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toUInt(bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toULongLong(bool*)const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "canConvert<T>()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "setValue<T,std::enable_if_t<!std::is_same_v<std::decay_t<T>,QVariant>>>(T&&)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "fromValue<T>(const T&)"
            remove: RemoveFlag.All
            until: 6.4
        }
        ModifyFunction{
            signature: "fromValue<T,true>(T&&)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "fromValue(QVariant)"
            remove: RemoveFlag.All
            until: 6.5
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QVariant___"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QVariant(QVariant)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QVariant variant = %in ? qtjambi_cast<QVariant>(%env, %in) : QVariant(QMetaType(QMetaType::Nullptr), nullptr);
                            auto __scope = qScopeGuard([&](){reinterpret_cast<QVariant*>(__qtjambi_ptr)->swap(variant);});
                            QMetaType %out(QMetaType::UnknownType);`}
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{content: "<p>CAUTION: argument <code>null</code> will convert to <code>QVariant(nullptr)</code>.</p>"}
            }
        }
        ModifyFunction{
            signature: "QVariant(QMetaType,const void*)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                            QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_%1);
                            auto __scope = qScopeGuard([&](){reinterpret_cast<QVariant*>(__qtjambi_ptr)->swap(variant);});
                            __qt_%1 = QMetaType(QMetaType::UnknownType);
                            const void * %out = nullptr;`}
                }
            }
        }
        ModifyFunction{
            signature: "fromMetaType(QMetaType,const void*)"
            proxyCall: "//"
            ModifyArgument{
                index: 1
                AddImplicitCall{type: "io.qt.core.QMetaType.@NonNull Type"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant __qt_return_value = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_%1);`}
                }
            }
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = qtjambi_cast<jcoreobject>(%env, std::move(%in));"}
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "toBool()const"
            rename: "toBoolean"
        }
        ModifyFunction{
            signature: "toInt(bool*)const"
            ModifyArgument{
                index: 1
                AsArray{
                    minLength: 1
                }
            }
        }
        ModifyFunction{
            signature: "toDouble(bool*)const"
            ModifyArgument{
                index: 1
                AsArray{
                    minLength: 1
                }
            }
        }
        ModifyFunction{
            signature: "toLongLong(bool*)const"
            rename: "toLong"
            ModifyArgument{
                index: 1
                AsArray{
                    minLength: 1
                }
            }
        }
        ModifyFunction{
            signature: "toFloat(bool*)const"
            ModifyArgument{
                index: 1
                AsArray{
                    minLength: 1
                }
            }
        }
        ModifyFunction{
            signature: "operator=(QVariant)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                AddImplicitCall{
                    type: "io.qt.core.@NonNull QVariant"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QVariant %out = %1 ? qtjambi_cast<QVariant>(%env, %in) : QVariant(QMetaType(QMetaType::Nullptr), nullptr);"}
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{content: "<p>CAUTION <code>null</code> will convert to <code>QVariant(nullptr)</code>.</p>"}
            }
        }
        ModifyFunction{
            signature: "setValue(QVariant)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QVariant %out = %in ? qtjambi_cast<QVariant>(%env, %in) : QVariant(QMetaType(QMetaType::Nullptr));"}
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{content: "<p>CAUTION: argument <code>null</code> will convert to <code>QVariant(nullptr)</code>.</p>"}
            }
        }
        ModifyFunction{
            signature: "compare(QVariant,QVariant)"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "int"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
if(%in==QPartialOrdering::Less){
    %out = -1;
}else if(%in==QPartialOrdering::Greater){
    %out = 1;
}else if(%in==QPartialOrdering::Unordered){
    %out = -127;
}else{
    %out = 0;
}`}
                }
            }
        }
        ModifyFunction{
            signature: "data()const"
            rename: "value"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
Q_UNUSED(%in)
int mtid = __qt_this->metaType().id();
if(mtid==QMetaType::Nullptr || mtid==QMetaType::Void)
    %out = nullptr;
else
    %out = qtjambi_cast<jobject>(%env, *__qt_this);`}
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.Comment
                Text{content: "<p>CAUTION: This method returns <code>null</code> in case the variant stores a null pointer and in case it is invalid.</p>"}
            }
        }
        ModifyFunction{
            signature: "convert(int, void *)const"
            rename: "convertTo"
            ModifyArgument{
                index: 0
                ReplaceType{
                    modifiedType: "java.util.@NonNull Optional<@Nullable Object>"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "jobject %out = QtJambiAPI::newJavaOptional(%env, %in, %in ? qtjambi_cast<jobject>(%env, %2) : nullptr);"}
                }
            }
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant %in(QMetaType(%1), nullptr);
                        void * %out = %in.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "create(int,const void *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: "%2 = QMetaType.cast(QMetaType.javaType(%1), %2);"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, QMetaType(%1));
                        const void* %out = variant.data();`}
                }
            }
        }
        ModifyFunction{
            signature: "create(QMetaType,const void *)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                ArgumentMap{
                    index: 2
                    metaName: "%2"
                }
                Text{content: "%2 = QMetaType.cast(%1.javaType(), %2);"}
            }
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.lang.@Nullable Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QVariant variant = CoreAPI::convertCheckedObjectToQVariant(%env, %in, __qt_%1);
                        const void* %out = variant.data();`}
                }
            }
            since: 6.1
        }
        ModifyFunction{
            signature: "fromValue<T>(T)"
            Instantiation{
                proxyCall: "//"
                Argument{
                    type: "QVariant"
                }
                AddTypeParameter{
                    name: "T"
                }
                ModifyArgument{
                    index: 0
                    resolvedType: "QVariant"
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QVariant"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`%out = qtjambi_cast<jcoreobject>(%env, std::move(%in));`}
                    }
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "T"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "QVariant __qt_return_value = %1 ? qtjambi_cast<QVariant>(%env, %1) : QVariant(QMetaType(QMetaType::Nullptr), nullptr);"}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Comment
                    Text{content: "<p>CAUTION: argument <code>null</code> will convert to <code>QVariant(nullptr)</code>.</p>"}
                }
            }
        }
        ModifyFunction{
            signature: "value<T>()const"
            Instantiation{
                Argument{
                    type: "QVariant"
                }
                AddArgument{
                    name: "clazz"
                    type: "java.lang.@Nullable Class<T>"
                    comment: "target Java class the variant is converted into"
                }
                AddArgument{
                    name: "instantiations"
                    type: "io.qt.core.@NonNull QMetaType @NonNull..."
                    comment: "instantiations only required for generic container types"
                }
                AddTypeParameter{
                    name: "T"
                    comment: "type of the value"
                }
                ModifyArgument{
                    index: 0
                    ReplaceType{
                        modifiedType: "T"
                    }
                    comment: "value of the variant (converted to target class if necessary)"
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
                            QByteArray variantTypeName = %in.metaType().name();
                            if(variantTypeName.startsWith("QSharedPointer<")
                                || variantTypeName.startsWith("QWeakPointer<")
                                || variantTypeName.startsWith("QPointer<")
                                || variantTypeName.startsWith("QScopedPointer<")
                                || variantTypeName.startsWith("QScopedArrayPointer<")
                                || variantTypeName.startsWith("std::shared_ptr<")
                                || variantTypeName.startsWith("std::weak_ptr<")
                                || variantTypeName.startsWith("std::unique_ptr<")
                                || variantTypeName.startsWith("std::initializer_list<")){
                                %out = qtjambi_cast<jobject>(%env, %in);
                            }else{
                                QMetaType typeId(CoreAPI::registeredMetaType(%env, clazz, instantiations));
                                if(!typeId.isValid() || (%in.metaType()!=typeId && !%in.convert(typeId)))
                                    %in = QVariant(typeId, nullptr);
                                %out = qtjambi_cast<jobject>(%env, std::move(%in));
                            }
                            if(%out && !%env->IsInstanceOf(%out, clazz)){
                                if(Java::Runtime::String::isSameClass(%env, clazz))
                                    %out = Java::Runtime::Object::toString(%env, %out);
                                else
                                    %out = nullptr;
                            }
                            `}
                    }
                }
                InjectCode{
                    target: CodeClass.Java
                    position: Position.Beginning
                    Text{content: String.raw`
                        if(clazz==QSharedPointer.class
                                        || clazz==QWeakPointer.class
                                        || clazz==QScopedPointer.class
                                        || clazz==QScopedArrayPointer.class)
                                    throw new IllegalArgumentException("Cannot convert variant to smart pointer class "+clazz.getSimpleName());
                        if(instantiations==null || instantiations.length==0){
                            instantiations = CoreUtility.findSuperInstantiations(clazz);
                        }
                        `}
                }
            }
        }
        ModifyFunction{
            signature: "swap(QVariant&)"
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QVariant& %out = QtJambiAPI::convertJavaObjectToNativeReference<QVariant>(%env, %in);"}
                }
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Equals
            Text{content: "if (other instanceof Null) other = fromValue(other);"}
        }

        EnumType{
            name: "Type"
            extensible: true
        }
    }

    ObjectType{
        name: "QPartialOrdering"
        forceFinal: true
        generate: "no-shell"
        ModifyFunction{
            signature: "QPartialOrdering()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QPartialOrdering(QPartialOrdering)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QPartialOrdering(Qt::partial_ordering)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "QPartialOrdering(Qt::strong_ordering)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "QPartialOrdering(Qt::weak_ordering)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator Qt::partial_ordering()const"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator==(QPartialOrdering)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator==(Qt::partial_ordering)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator!=(Qt::partial_ordering)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "operator!=(QPartialOrdering)"
            remove: RemoveFlag.All
        }
        ModifyField{
            name: "Equivalent"
            read: false
            write: false
        }
        ModifyField{
            name: "Greater"
            read: false
            write: false
        }
        ModifyField{
            name: "Less"
            read: false
            write: false
        }
        ModifyField{
            name: "Unordered"
            read: false
            write: false
        }
        ModifyField{
            name: "equivalent"
            read: false
            write: false
            since: 6.7
        }
        ModifyField{
            name: "greater"
            read: false
            write: false
            since: 6.7
        }
        ModifyField{
            name: "less"
            read: false
            write: false
            since: 6.7
        }
        ModifyField{
            name: "unordered"
            read: false
            write: false
            since: 6.7
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPartialOrdering___"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPartialOrdering_67__"
                quoteBeforeLine: "}// class"
                since: 6.7
            }
        }
    }

    GlobalFunction{
        signature: "is_eq(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gteq(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lteq(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_gt(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_lt(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "is_geq(QPartialOrdering)"
        targetType: "Qt"
        remove: RemoveFlag.All
    }

    ObjectType{
        name: "QResource"
        EnumType{
            name: "Compression"
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QResource__"
                quoteBeforeLine: "}// class"
            }
        }
        ExtraIncludes{
            Include{
                fileName: "QtJambi/JavaAPI"
                location: Include.Global
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Beginning
            Text{content: "private static final java.util.List<java.nio.ByteBuffer> registeredBuffers = new java.util.ArrayList<>();"}
        }
        ModifyFunction{
            signature: "data()const"
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->size()"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "registerResource(const uchar*, const QString &)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    if(!%1.isDirect()){
                        throw new IllegalArgumentException("Only direct buffers allowed.");
                    }`}
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "%0"
                }
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    if(%0){
                        registeredBuffers.add(%1);
                    }`}
            }
            ModifyArgument{
                index: 1
                NoNullPointer{}
                AsBuffer{
                    AsArray{}
                }
            }
        }
        ModifyFunction{
            signature: "unregisterResource(const uchar*, const QString &)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    if(!%1.isDirect()){
                        throw new IllegalArgumentException("Only direct buffers allowed.");
                    }`}
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "%0"
                }
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    if(%0){
                        registeredBuffers.remove(%1);
                    }`}
            }
            ModifyArgument{
                index: 1
                NoNullPointer{}
                AsBuffer{
                    AsArray{}
                }
            }
        }
    }

    ObjectType{
        name: "QSharedMemory"
        ppCondition: "QT_CONFIG(sharedmemory)"

        EnumType{
            name: "AccessMode"
        }

        EnumType{
            name: "SharedMemoryError"
        }
        ModifyFunction{
            signature: "data()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "constData()const"
            remove: RemoveFlag.All
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "lock()"
            access: Modification.Private
            threadAffinity: false
        }
        ModifyFunction{
            signature: "unlock()"
            access: Modification.Private
            threadAffinity: false
        }
        ModifyFunction{
            signature: "data()"
            access: Modification.Private
            ModifyArgument{
                index: 0
                AsBuffer{
                    lengthExpression: "%this->size()"
                }
                DefineOwnership{
                    codeClass: CodeClass.Native
                    ownership: Ownership.Dependent
                }
            }
        }
        ModifyFunction{
            signature: "create(qsizetype, QSharedMemory::AccessMode)"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                    if(__qt_return_value){
                        __qt_accessMode = mode;
                    }`}
            }
        }
        ModifyFunction{
            signature: "attach(QSharedMemory::AccessMode)"
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                Text{content: String.raw`
                    if(__qt_return_value){
                        __qt_accessMode = mode;
                    }`}
            }
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.Beginning
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QSharedMemory_java__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QCalendar"

        ValueType{
            name: "YearMonthDay"
            noImplicitConstructors: true
        }

        EnumType{
            name: "System"
            RejectEnumValue{
                name: "Last"
            }
        }
        ModifyFunction{
            signature: "QCalendar(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QCalendar___"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QBasicMutex"
        defaultSuperClass: "AbstractMutex"
        noMetaType: true
        Rejection{
            functionName: "try_lock"
        }
        Rejection{
            functionName: "fastTryUnlock"
        }
        Rejection{
            functionName: "fastTryLock"
        }
        Rejection{
            functionName: "dummyLocked"
        }
        Rejection{
            fieldName: "FutexAlwaysAvailable"
            since: 6.9
        }
    }

    ObjectType{
        name: "QRecursiveMutex"
        defaultSuperClass: "AbstractMutex"
        Rejection{
            functionName: "try_lock"
        }
        noMetaType: true
    }

    ObjectType{
        name: "QMutex"
        EnumType{
            name: "RecursionMode"
        }
        noMetaType: true
        Rejection{
            functionName: "try_lock_for"
        }
        Rejection{
            functionName: "try_lock_until"
        }
        Rejection{
            functionName: "try_lock"
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMutex___"
                quoteBeforeLine: "}// class"
            }
            since: 6.6
        }
    }

    ObjectType{
        name: "QMutexLocker"
        template: true
        TemplateArguments{
            arguments: ["QBasicMutex"]
        }
    }

    ObjectType{
        name: "QMutexLocker<QBasicMutex>"
        InjectCode{
            target: CodeClass.Native
            position: Position.End
            Text{content: String.raw`
                // QMutexLocker<QRecursiveMutex> (functions injected above, entry injected into metainfo.cpp, see InjectStaticTypeEntry)
                static void load_meta_info_impl_QMutexLocker_QRecursiveMutex(RegistryAPI::TypeRegistry& registry){
                    using namespace RegistryAPI;
                    registry.setDeleter(&__qt_delete_QMutexLocker_QRecursiveMutex_);
                    registry.setConstructorInfos(&__qt_destruct_QMutexLocker_QRecursiveMutex_, {
                        ConstructorInfo{&__qt_construct_QMutexLocker_QRecursiveMutex__QRecursiveMutex_ptr, "Lio/qt/core/QRecursiveMutex;"}
                    });
                }

                extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QMutexLocker_QRecursiveMutex{
                    &typeid(QMutexLocker<QRecursiveMutex>), "QMutexLocker<QRecursiveMutex>", "io/qt/core/QMutexLocker", RegistryAPI::StaticTypeKind::ObjectType,
                    RegistryAPI::StaticTypeEntry::NoFlags,
                    sizeof(QMutexLocker<QRecursiveMutex>), alignof(QMutexLocker<QRecursiveMutex>),
                    RegistryAPI::no_metaObject,
                    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QMutexLocker<QRecursiveMutex>>::value,
                    RegistryAPI::no_interfaceIID,
                    RegistryAPI::no_relatedTypeId,
                    RegistryAPI::no_initializer,
                    &load_meta_info_impl_QMutexLocker_QRecursiveMutex
                };
            `}
        }
        Implements{ interfaces: "java.lang.AutoCloseable" }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMutexLocker___"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMutexLocker_cpp__"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QMutexLocker(QBasicMutex*)"
            InjectCode{
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`__rcMutex = %1;`}
            }
        }
        ModifyFunction{
            signature: "mutex()const"
            AddTypeParameter{
                name: "T"
                extending: "@Nullable AbstractMutex"
            }
            ModifyArgument{
                index: 0
                replaceType: "T"
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{
                        content: "%out = Java::QtCore::QMutexLocker::isRecursive(%env, __this) ? qtjambi_cast<jobject>(%env, reinterpret_cast<QRecursiveMutex*>(%in)) : qtjambi_cast<jobject>(%env, %in);"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "relock()"
            InjectCode{
                target: CodeClass.Native
                Text{content: String.raw`
                    if(Java::QtCore::QMutexLocker::isRecursive(%env, __this)){
                        qtjambi_cast<QMutexLocker<QRecursiveMutex>&>(%env, __this_nativeId).relock();
                        return;
                    }`}
            }
        }
        ModifyFunction{
            signature: "unlock()"
            InjectCode{
                target: CodeClass.Native
                Text{content: String.raw`
                    if(Java::QtCore::QMutexLocker::isRecursive(%env, __this)){
                        qtjambi_cast<QMutexLocker<QRecursiveMutex>&>(%env, __this_nativeId).unlock();
                        return;
                    }`}
            }
        }
        ModifyFunction{
            signature: "swap(QMutexLocker&)"
            InjectCode{
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
AbstractMutex rcMutex = this.__rcMutex;
this.__rcMutex = %1.__rcMutex;
%1.__rcMutex = rcMutex;`}
            }
        }
    }

    ObjectType{
        name: "QSemaphore"
    }

    ObjectType{
        name: "QSemaphoreReleaser"
        noMetaType: true
        implementing: "java.lang.AutoCloseable"
        ModifyFunction{
            signature: "QSemaphoreReleaser(QSemaphoreReleaser)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QSemaphoreReleaser(QSemaphore&,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QSemaphoreReleaser(QSemaphore*,int)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcSemaphore"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "swap(QSemaphoreReleaser&)"
            InjectCode{
                position: Position.End
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`
Object __rcSemaphore = this.__rcSemaphore;
this.__rcSemaphore = %1.__rcSemaphore;
%1.__rcSemaphore = __rcSemaphore;`}
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
    }
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QSemaphoreReleaser(QSemaphoreReleaser)'*"}

    ObjectType{
        name: "QSystemSemaphore"
        EnumType{
            name: "AccessMode"
        }

        EnumType{
            name: "SystemSemaphoreError"
        }
        ModifyFunction{
            signature: "tr(const char *, const char *, int)"
            remove: RemoveFlag.All
            since: [6, 1]
        }
    }

    ObjectType{
        name: "QBasicReadWriteLock"
        Rejection{functionName: "fastTryLockForRead"}
        Rejection{functionName: "fastTryLockForWrite"}
        Rejection{functionName: "contendedTryLockForRead"}
        Rejection{functionName: "contendedTryLockForWrite"}
        Rejection{functionName: "contendedUnlock"}
        Rejection{functionName: "isContendedLockForRead"}
        Rejection{functionName: "lock"}
        Rejection{functionName: "lock_shared"}
        Rejection{functionName: "try_lock"}
        Rejection{functionName: "try_lock_shared"}
        Rejection{functionName: "unlock_shared"}
        Rejection{functionName: "describeLockInternal"}
        Rejection{fieldName: "StateLockedForRead"}
        Rejection{fieldName: "StateLockedForWrite"}
        Rejection{fieldName: "StateMask"}
        Rejection{fieldName: "Counter"}
        since: [6,11]
    }

    ObjectType{
        name: "QReadWriteLock"

        Rejection{
            functionName: "stateForWaitCondition"
        }
        EnumType{
            name: "RecursionMode"
        }
    }

    ObjectType{
        name: "QReadLocker"
        implementing: "java.lang.AutoCloseable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QReadLocker(QReadWriteLock*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcReadWriteLock"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    ObjectType{
        name: "QWriteLocker"
        implementing: "java.lang.AutoCloseable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
        ModifyFunction{
            signature: "QWriteLocker(QReadWriteLock*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcReadWriteLock"
                    action: ReferenceCount.Set
                }
            }
        }
    }

    ObjectType{
        name: "QWaitCondition"
        ModifyFunction{
            signature: "notify_all()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "notify_one()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "wait(QReadWriteLock *, QDeadlineTimer)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new QDeadlineTimer(QDeadlineTimer.ForeverConstant.Forever)"
                }
            }
        }
        ModifyFunction{
            signature: "wait(QMutex *, QDeadlineTimer)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new QDeadlineTimer(QDeadlineTimer.ForeverConstant.Forever)"
                }
            }
        }
    }

    ObjectType{
        name: "QUntypedPropertyData"
    }

    ValueType{
        name: "QUntypedBindable"
        ModifyFunction{
            signature: "QUntypedBindable(QUntypedPropertyData *, const QtPrivate::QBindableInterface *)"
            remove: RemoveFlag.JavaOnly
        }
        ModifyFunction{
            signature: "QUntypedBindable<Property>(Property*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QUntypedBindable(QObject*,const char*,const QtPrivate::QBindableInterface *)"
            remove: RemoveFlag.All
            since: [6, 5]
        }
        ModifyFunction{
            signature: "QUntypedBindable(QObject*,QMetaProperty,const QtPrivate::QBindableInterface *)"
            remove: RemoveFlag.JavaOnly
            since: [6, 5]
        }
        ModifyFunction{
            signature: "takeBinding()"
            access: Modification.NonFinal
            since: [6, 1]
        }
        ModifyField{
            name: "data"
            ReferenceCount{
                action: ReferenceCount.Ignore
            }
        }
        ModifyField{
            name: "iface"
            ReferenceCount{
                action: ReferenceCount.Ignore
            }
        }
        ModifyFunction{
            signature: "setBinding(QUntypedPropertyBinding)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: String.raw`
                    if(iface()!=null && %1!=null && !io.qt.core.QProperty.checkType(iface().metaType(), %1.valueMetaType()))
                        return false;`}
            }
        }
        ModifyFunction{
            signature: "makeBinding(QPropertyBindingSourceLocation)"
            access: Modification.NonFinal
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QPropertyBindingSourceLocation %out = QT_PROPERTY_DEFAULT_BINDING_LOCATION;"}
                }
            }
            until: [6, 1]
        }
        ModifyFunction{
            signature: "makeBinding(QPropertyBindingSourceLocation)const"
            access: Modification.NonFinal
            ModifyArgument{
                index: 1
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QPropertyBindingSourceLocation %out = QT_PROPERTY_DEFAULT_BINDING_LOCATION;"}
                }
            }
            since: [6, 2]
        }
        ModifyFunction{
            signature: "binding()const"
            access: Modification.NonFinal
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QUntypedBindable_java__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QUntypedBindable_java_60_"
                quoteBeforeLine: "}// class"
            }
            until: 6.1
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QUntypedBindable_java_65_"
                quoteBeforeLine: "}// class"
            }
            since: 6.5
        }
    }

    ObjectType{
        name: "QPropertyObserverBase"
        ModifyFunction{
            signature: "QPropertyObserverBase()"
            remove: RemoveFlag.All
        }

        Rejection{className: "ChangeHandler"}
        Rejection{enumName: "ObserverTag"}
    }

    ObjectType{
        name: "QPropertyObserver"
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "setSource<Property,typename Property::InheritsQUntypedPropertyData>(Property)"
            remove: RemoveFlag.All
            until: 6.6
        }
        ModifyFunction{
            signature: "setSource<Property,true>(Property)"
            remove: RemoveFlag.All
            since: 6.7
        }
        ModifyFunction{
            signature: "setSource(QtPrivate::QPropertyBindingData)"
            access: Modification.Friendly
        }
        InjectCode{
            target: CodeClass.Native
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPropertyObserver_native__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.ShellDeclaration
            position: Position.End
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QPropertyObserver_shell__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QPropertyBindingError"
        EnumType{
            name: "Type"
        }
    }

    ValueType{
        name: "QUntypedPropertyBinding"
        ModifyFunction{
            signature: "QUntypedPropertyBinding(const QUntypedPropertyBinding&)"
            remove: RemoveFlag.JavaOnly
        }
        ModifyFunction{
            signature: "QUntypedPropertyBinding<Functor>(QMetaType,Functor&&,QPropertyBindingSourceLocation)"
            remove: RemoveFlag.All
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QUntypedPropertyBinding_java__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ValueType{
        name: "QPropertyBindingSourceLocation"
        generate: false
    }

    ObjectType{
        name: "QBindingStorage"
        forceFriendly: true
        Rejection{functionName: "status"}
        InjectCode{
            target: CodeClass.Java
            position: Position.End
            Text{content: String.raw`
@QtUninvokable
final void registerDependency(io.qt.core.@Nullable QUntypedPropertyData data){
    maybeUpdateBindingAndRegister(data);
}`
            }
            until: 6.1
        }
    }

    ObjectType{
        name: "QLoggingCategory"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/FunctionPointer"
                location: Include.Global
            }
        }
        FunctionalType{
            name: "CategoryFilter"
        }
        ModifyFunction{
            signature: "operator()()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator()()const"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "defaultCategory()"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    ownership: Ownership.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "QLoggingCategory(const char *, QtMsgType)"
            access: Modification.Private
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.QByteArray"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        QByteArray* _byte_%out = qtjambi_cast<QByteArray*>(%env, %in);
                        const char* %out = _byte_%out ? _byte_%out->data() : nullptr;`}
                }
            }
            InjectCode{
                target: CodeClass.Java
                position: Position.End
                ArgumentMap{
                    index: 1
                    metaName: "%1"
                }
                Text{content: "__rcCategory = %1;"}
            }
        }
        ModifyFunction{
            signature: "installFilter(QLoggingCategory::CategoryFilter)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Set
                    variableName: "__rcCategoryFilter"
                }
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.End
                ArgumentMap{
                    index: 0
                    metaName: "%0"
                }
                Text{content: String.raw`
struct FilterResetter{
    QLoggingCategory::CategoryFilter m_filter;
    FilterResetter(QLoggingCategory::CategoryFilter filter) : m_filter(filter) {
        FunctionPointerPrivate::registerFunctionPointerCleanup(this, [](void* ptr){QLoggingCategory::installFilter(reinterpret_cast<FilterResetter*>(ptr)->m_filter);});
    }
    ~FilterResetter(){FunctionPointerPrivate::unregisterFunctionPointerCleanup(this);}
};
static FilterResetter resetter(%0);
                    `}
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QLoggingCategory__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QMessageLogContext"
        forceFinal: true
        noMetaType: true
        notCloneable: true
        notAssignable: true
        disableNativeIdUsage: true
        defaultSuperClass: "java.lang.Object"
        ModifyFunction{
            signature: "QMessageLogContext()"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QMessageLogContext(const char *, int, const char *, const char *)"
            remove: RemoveFlag.All
        }
        ModifyField{
            name: "file"
            write: false
        }
        ModifyField{
            name: "function"
            write: false
        }
        ModifyField{
            name: "category"
            write: false
        }
        ModifyField{
            name: "line"
            write: false
        }
        Rejection{fieldName: "CurrentVersion"}
        Rejection{fieldName: "version"}
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QMessageLogContext__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QDebugStateSaver"
        implementing: "java.lang.AutoCloseable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
        }
    }

    ObjectType{
        name: "QDebug"
        addTextStreamFunctions: true
        InjectCode{
            target: CodeClass.Native
            Text{content: String.raw`
                #undef QTJAMBI_NATIVE_METHOD_CALL
                #define QTJAMBI_NATIVE_METHOD_CALL(...)
                #undef QTJAMBI_IN_CONSTRUCTOR_CALL
                #define QTJAMBI_IN_CONSTRUCTOR_CALL(...)
                #undef QTJAMBI_IN_DESTRUCTOR_CALL
                #define QTJAMBI_IN_DESTRUCTOR_CALL(...)
                `}
        }
        ModifyFunction{
            signature: "QTextStreamFunction"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        Rejection{
            enumName: "Latin1Content"
        }
        Rejection{
            className: "Stream"
        }
        EnumType{
            name: "VerbosityLevel"
            forceInteger: true
        }
        implementing: "java.lang.AutoCloseable, java.lang.Appendable"
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class autoclosedelete"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QDebug___"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            position: Position.Clone
            Text{content: "clone.__rcDevice = this.__rcDevice;\n"
                        + "clone.disabled = this.disabled;"}
        }
        ModifyFunction{
            signature: "QDebug(QString *)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator=(QDebug)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: "this.__rcDevice = %1.__rcDevice;\n"
                            + "this.disabled = %1.disabled;"}
            }
        }
        ModifyFunction{
            signature: "operator<<(QTextStreamManipulator)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(QLatin1StringView)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "operator<<(QLatin1String)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "operator<<(QUtf8StringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(const void*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(uint)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(ulong)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(unsigned short)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(signed long)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(quint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(std::nullptr_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(char16_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(const char16_t*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<(qfloat16)"
            remove: RemoveFlag.All
            since: [6,5]
        }
        ModifyFunction{
            signature: "operator<<(char32_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "operator<<<Rep,Period>(std::chrono::duration<Rep,Period>)"
            remove: RemoveFlag.All
            since: 6.6
        }
        ModifyFunction{
            signature: "operator<<<T,true>(std::optional<T>)"
            remove: RemoveFlag.All
            since: [6,10]
        }
        ModifyFunction{
            signature: "toString<T>(T&&)"
            remove: RemoveFlag.All
            until: 6.7
        }
        ModifyFunction{
            signature: "toString<T>(T)"
            remove: RemoveFlag.All
            since: 6.8
        }
        ModifyFunction{
            signature: "toBytes<T>(T)"
            remove: RemoveFlag.All
            since: 6.9
        }
        ModifyFunction{
            signature: "QDebug(QIODevice *)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    variableName: "__rcDevice"
                    action: ReferenceCount.Set
                }
            }
        }
        ModifyFunction{
            signature: "QDebug(QDebug)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: "this.__rcDevice = %1.__rcDevice;\n"
                            + "this.disabled = %1.disabled;"}
            }
            InjectCode{
                target: CodeClass.Native
                position: Position.Position5
                ArgumentMap{index: 1; metaName: "%1"}
                Text{content: String.raw`QtJambiAPI::copyReferenceCount(__jni_env, __jni_object, nullptr, __jni_env->NewStringUTF("__rcDevice"), %1);`}
            }
        }
        ModifyFunction{
            signature: "swap(QDebug&)"
            InjectCode{
                Text{content: String.raw`
                    Object __rcDevice = this.__rcDevice;
                    this.__rcDevice = other.__rcDevice;
                    other.__rcDevice = __rcDevice;
                    boolean disabled = this.disabled;
                    this.disabled = other.disabled;
                    other.disabled = disabled;`}
            }
        }
        ModifyFunction{
            signature: "operator<<(QChar)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(const char*)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "java.lang.@NonNull CharSequence"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "QStringView %out = qtjambi_cast<QStringView>(%env, %scope, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(QStringView)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
            ModifyArgument{
                index: 1
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const char* %out = qtjambi_cast<const char*>(%env, %scope, %in);"}
                }
            }
        }
        ModifyFunction{
            signature: "operator<<(QString)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "io.qt.core.@NonNull QString"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "const QString& %out = qtjambi_cast<const QString&>(%env, %in);"}
                }
            }
            Delegate{
                name: "writeString"
            }
        }
        ModifyFunction{
            signature: "operator<<(bool)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(char)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(QByteArray)"
            rename: "append"
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "byte @NonNull[]"}
            }
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(QByteArrayView)"
            rename: "append"
            ModifyArgument{
                index: 1
                InhibitImplicitCall{type: "io.qt.core.@NonNull QByteArray"}
            }
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(double)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(float)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(qint64)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(signed short)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "operator<<(signed int)"
            rename: "append"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "maybeQuote(char)"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        ModifyFunction{
            signature: "maybeSpace()"
            InjectCode{ Text{content: "if(disabled) return this;"} }
        }
        /*ModifyFunction{
            signature: "operator<<(QDebug, const QQuickWindow*)"
            remove: RemoveFlag.All
        }*/
    }

    ValueType{
        name: "std::seed_seq"
        generate: false
    }

    Rejection{
        className: "QRandomGenerator64"
    }

    ValueType{
        name: "QRandomGenerator"
        implementing: "java.util.function.LongSupplier, java.util.function.DoubleSupplier"
        InjectCode{
            target: CodeClass.Native
            position: Position.Beginning
            Text{content: String.raw`
                template <typename ForwardIterator>
                void generate64(JNIEnv *, QRandomGenerator *__qt_this, ForwardIterator begin, ForwardIterator end){
                    std::generate(begin, end, [__qt_this]() { return __qt_this->generate64(); });
                }
                template <typename ForwardIterator>
                void generateDouble(JNIEnv *, QRandomGenerator *__qt_this, ForwardIterator begin, ForwardIterator end){
                    std::generate(begin, end, [__qt_this]() { return __qt_this->generateDouble(); });
                }`}
        }
        InjectCode{
            target: CodeClass.Java
            position: Position.End
            Text{content: String.raw`
                @QtUninvokable
                public final long getAsLong() {
                    return generate64();
                }

                @QtUninvokable
                public final double getAsDouble() {
                    return generateDouble();
                }
                `}
        }
        Rejection{
            enumName: "System"
        }
        ModifyFunction{
            signature: "QRandomGenerator(const quint32*, const quint32*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QRandomGenerator<N>(quint32()[N])"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QRandomGenerator(const quint32*, qsizetype)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "QRandomGenerator(std::seed_seq&)"
            ModifyArgument{
                index: 1
                replaceType: "int @NonNull..."
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        size_t length = 0;
                        uint* seed = qtjambi_cast<uint*>(%env, %scope, %in, length);
                        std::seed_seq %out(seed, seed+length);`}
                }
            }
        }
        ModifyFunction{
            signature: "generate<ForwardIterator>(ForwardIterator,ForwardIterator)"
            Instantiation{
                Argument{
                    type: "QList<quint32>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QList<quint32>& list = qtjambi_cast<QList<quint32>&>(%env, %scope, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
            }
            Instantiation{
                Argument{
                    type: "QSpan<quint32>"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QSpan<quint32> list = qtjambi_cast<QSpan<quint32>>(%env, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
                since: 6.8
            }
            Instantiation{
                Argument{
                    type: "QList<quint64>"
                    isImplicit: true
                }
                rename: "generate64"
                proxyCall: "generate64"
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QList<quint64>& list = qtjambi_cast<QList<quint64>&>(%env, %scope, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
            }
            Instantiation{
                Argument{
                    type: "QSpan<quint64>"
                    isImplicit: true
                }
                rename: "generate64"
                proxyCall: "generate64"
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QSpan<quint64> list = qtjambi_cast<QSpan<quint64>>(%env, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
                since: 6.8
            }
            Instantiation{
                Argument{
                    type: "QList<double>"
                    isImplicit: true
                }
                rename: "generateDouble"
                proxyCall: "generateDouble"
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QList<double>& list = qtjambi_cast<QList<double>&>(%env, %scope, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
            }
            Instantiation{
                Argument{
                    type: "QSpan<double>"
                    isImplicit: true
                }
                rename: "generateDouble"
                proxyCall: "generateDouble"
                ModifyArgument{
                    index: 1
                    rename: "buffer"
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content:
                                String.raw`
                            QSpan<double> list = qtjambi_cast<QSpan<double>>(%env, %in);
                            auto %out = list.begin();
                            auto __qt_%2 = list.end();`
                        }
                    }
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{}
                }
                since: 6.8
            }
        }
        ModifyFunction{
            signature: "fillRange<UInt,true>(UInt*,qsizetype)"
            Instantiation{
                Argument{
                    type: "quint32"
                }
                ModifyArgument{
                    index: 1
                    AsBuffer{
                        lengthParameter: 2
                        AsArray{}
                    }
                }
            }
            Instantiation{
                Argument{
                    type: "quint64"
                }
                ModifyArgument{
                    index: 1
                    AsBuffer{
                        lengthParameter: 2
                        AsArray{}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "generate(quint32*, quint32*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(quint32)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(quint32, quint32)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(quint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(quint64, quint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(int, qint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(qint64, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(unsigned, quint64)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "bounded(quint64, unsigned)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "seed(std::seed_seq&)"
            ModifyArgument{
                index: 1
                replaceType: "int @NonNull..."
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        size_t length = 0;
                        uint* seed = qtjambi_cast<uint*>(%env, %scope, %in, length);
                        std::seed_seq %out(seed, seed+length);`}
                }
            }
        }
        ModifyFunction{
            signature: "system()"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    ownership: Ownership.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "global()"
            ModifyArgument{
                index: 0
                DefineOwnership{
                    ownership: Ownership.Ignore
                }
            }
        }
        ModifyFunction{
            signature: "operator()()"
            rename: "getAsInt"
            Delegate{
                name: "invoke"
                deprecated: true
            }
        }
    }

    FunctionalType{
        name: "QtMessageHandler"
        InjectCode{
            target: CodeClass.Native
            Text{content: String.raw`
                #undef QTJAMBI_NATIVE_METHOD_CALL
                #define QTJAMBI_NATIVE_METHOD_CALL(...)
                #undef QTJAMBI_IN_CONSTRUCTOR_CALL
                #define QTJAMBI_IN_CONSTRUCTOR_CALL(...)
                #undef QTJAMBI_IN_DESTRUCTOR_CALL
                #define QTJAMBI_IN_DESTRUCTOR_CALL(...)
                `}
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyArgument{
            index: 1
            ConversionRule{
                codeClass: CodeClass.Shell
                Text{content: String.raw`jobject %out = Java::QtCore::QtMsgType::resolve(%env, int(%in));`}
            }
        }
        ModifyArgument{
            index: 2
            ConversionRule{
                codeClass: CodeClass.Shell
                Text{content: String.raw`
                    jobject %out = Java::QtCore::QMessageLogContext::newInstance(%env, &%in);`}
            }
            ConversionRule{
                codeClass: CodeClass.Native
                Text{content: String.raw`const QMessageLogContext& %out = reinterpret_value_cast<QMessageLogContext>(reinterpret_cast<const void*>(%in ? Java::QtCore::QMessageLogContext::__qt_directLink(%env, %in) : 0));`}
            }
        }
        ModifyArgument{
            index: 3
            ConversionRule{
                codeClass: CodeClass.Shell
                Text{content: String.raw`
                    jstring %out = %env->NewString(reinterpret_cast<const jchar *>(%in.data()), jsize(%in.length()));
                    JavaException::check(%env QTJAMBI_STACKTRACEINFO );
                    auto guard = qScopeGuard([&](){
                        QTJAMBI_TRY {
                            Java::QtCore::QMessageLogContext::set___qt_directLink(%env, __java_%2, 0);
                        } QTJAMBI_CATCH(const JavaException& exn) {
                            throwable.addSuppressed(%env, exn);
                        } QTJAMBI_TRY_END
                    });`}
            }
            ConversionRule{
                codeClass: CodeClass.Native
                Text{content: String.raw`QString %out = qtjambi_cast<QString>(%env, %in);`}
            }
        }
    }

    Rejection{
        className: "QUntypedPropertyData::InheritsQUntypedPropertyData"
    }

    Rejection{
        className: "QPropertyData::DisableRValueRefs"
    }

    Rejection{
        className: "QUntypedPropertyBinding::BindingFunctionVTable"
    }

    NamespaceType{
        name: "QNativeInterface"
        generate: false
        Rejection{className: "NativeInterface"}
        Rejection{className: "has_type_info"}

        NamespaceType{
            name: "Private"
            Rejection{functionName: "hasTypeInfo"}
            Rejection{className: "NativeInterface"}
            Rejection{className: "TypeInfo"}
            Rejection{className: "has_type_info"}
            generate: false
        }
    }

    InterfaceType{
        name: "QNativeInterface::QAndroidApplication"
        packageName: "io.qt.core.nativeinterface"
        javaName: "QAndroidApplication"
        ppCondition: "defined(Q_OS_ANDROID) && !defined(Q_OS_ANDROID_EMBEDDED)"
        isNativeInterface: true
        generate: "no-shell"
        Rejection{ className: "TypeInfo" }
        Rejection{ functionName: "runOnAndroidMainThread" }
        ModifyFunction{
            signature: "QAndroidApplication()"
            remove: RemoveFlag.All
        }
        since: [6, 2]
    }

    ValueType{
        name: "QHashSeed"
        ModifyFunction{
            signature: "operator size_t() const"
            rename: "seed"
        }
        since: [6, 2]
    }

    Rejection{
        className: ""
        functionName: "JNI_CreateJavaVM"
    }

    Rejection{
        className: ""
        functionName: "JNI_GetCreatedJavaVMs"
    }

    Rejection{
        className: ""
        functionName: "JNI_GetDefaultJavaVMInitArgs"
    }

    Rejection{
        className: ""
        functionName: "JNI_OnLoad"
    }

    Rejection{
        className: ""
        functionName: "JNI_OnUnload"
    }

    Rejection{
        className: ""
        functionName: "qAddPostRoutine"
    }

    Rejection{
        className: ""
        functionName: "qAddPreRoutine"
    }

    Rejection{
        className: ""
        functionName: "qAppName"
    }

    Rejection{
        className: ""
        functionName: "decodeVersion0ArchRequirements"
    }

    Rejection{
        className: ""
        functionName: "decodeVersion1ArchRequirements"
    }

    Rejection{
        className: ""
        functionName: "is_ident_char"
    }

    Rejection{
        className: ""
        functionName: "is_space"
    }

    Rejection{
        className: ""
        functionName: "processOpenModeFlags"
    }

    Rejection{
        className: ""
        functionName: "qAbort"
    }

    Rejection{
        className: ""
        functionName: "qBadAlloc"
    }

    Rejection{
        functionName: "static_assert"
    }

    Rejection{
        className: ""
        functionName: "qvsnprintf"
    }

    Rejection{
        className: ""
        functionName: "qunsetenv"
    }

    Rejection{
        className: ""
        functionName: "qt_qnan"
    }

    Rejection{
        className: ""
        functionName: "qt_qFindChildren_helper"
    }

    Rejection{
        className: ""
        functionName: "qt_qFindChild_helper"
    }

    Rejection{
        className: ""
        functionName: "qt_noop"
    }

    Rejection{
        className: ""
        functionName: "qt_message_output"
    }

    Rejection{
        className: ""
        functionName: "qt_is_nan"
    }

    Rejection{
        className: ""
        functionName: "qt_is_inf"
    }

    Rejection{
        className: ""
        functionName: "qt_is_finite"
    }

    Rejection{
        className: ""
        functionName: "qt_inf"
    }

    Rejection{
        className: ""
        functionName: "qt_hash"
    }

    Rejection{
        className: ""
        functionName: "qt_fpclassify"
    }

    Rejection{
        className: ""
        functionName: "qt_error_string"
    }

    Rejection{
        className: ""
        functionName: "qt_custom_file_engine_handler_create"
    }

    Rejection{
        className: ""
        functionName: "qt_clang_builtin_available"
    }

    Rejection{
        className: ""
        functionName: "qt_check_pointer"
    }

    Rejection{
        className: ""
        functionName: "qt_assert"
    }

    Rejection{
        className: ""
        functionName: "qt_assert_x"
    }

    Rejection{
        className: ""
        functionName: "qt_QMetaEnum_flagDebugOperator"
    }

    Rejection{
        className: ""
        functionName: "qt_QMetaEnum_debugOperator"
    }

    Rejection{
        className: ""
        functionName: "qtTrId"
    }

    Rejection{
        className: ""
        functionName: "qstrnlen"
    }

    Rejection{
        className: ""
        functionName: "qstrnicmp"
    }

    Rejection{
        className: ""
        functionName: "qstrncpy"
    }

    Rejection{
        className: ""
        functionName: "qstrncmp"
    }

    Rejection{
        className: ""
        functionName: "qstrlen"
    }

    Rejection{
        className: ""
        functionName: "qstricmp"
    }

    Rejection{
        className: ""
        functionName: "qstrdup"
    }

    Rejection{
        className: ""
        functionName: "qstrcpy"
    }

    Rejection{
        className: ""
        functionName: "qstrcmp"
    }

    Rejection{
        className: ""
        functionName: "qsnprintf"
    }

    Rejection{
        className: ""
        functionName: "qputenv"
    }

    Rejection{
        className: ""
        functionName: "qbswap_helper"
    }

    Rejection{
        className: ""
        functionName: "qgetenv"
    }

    Rejection{
        className: ""
        functionName: "qVersion"
    }

    Rejection{
        className: ""
        functionName: "qTzSet"
    }

    Rejection{
        className: ""
        functionName: "qTerminate"
    }

    Rejection{
        className: ""
        functionName: "qSharedBuild"
    }

    Rejection{
        className: ""
        functionName: "qEnvironmentVariable"
    }

    Rejection{
        className: ""
        functionName: "qEnvironmentVariableIntValue"
    }

    Rejection{
        className: ""
        functionName: "qEnvironmentVariableIsEmpty"
    }

    Rejection{
        className: ""
        functionName: "qEnvironmentVariableIsSet"
    }

    Rejection{
        className: ""
        functionName: "qobject_cast"
    }

    Rejection{
        className: ""
        functionName: "qobject_iid_cast"
    }

    Rejection{
        className: ""
        functionName: "qobject_interface_iid"
    }

    Rejection{
        className: ""
        functionName: "qobject_pointer_cast"
    }

    Rejection{
        className: ""
        functionName: "qvariant_cast"
    }

    Rejection{
        className: ""
        functionName: "qSubOverflow"
    }

    Rejection{
        className: ""
        functionName: "qt_ptr_swap"
    }

    Rejection{
        className: ""
        functionName: "qt_QMetaEnum_flagDebugOperator_helper"
    }

    Rejection{
        className: ""
        functionName: "qbswapFloatHelper"
    }

    Rejection{
        className: ""
        functionName: "q_check_ptr"
    }

    Rejection{
        className: ""
        functionName: "qWeakPointerFromVariant"
    }

    Rejection{
        className: ""
        functionName: "qWeakPointerCast"
    }

    Rejection{
        className: ""
        functionName: "qTokenize"
    }

    Rejection{
        className: ""
        functionName: "qToUnderlying"
    }

    Rejection{
        className: ""
        functionName: "qToUnaligned"
    }

    Rejection{
        className: ""
        functionName: "qToStringViewIgnoringNull"
    }

    Rejection{
        className: ""
        functionName: "qThreadStorage_setLocalData"
    }

    Rejection{
        className: ""
        functionName: "qThreadStorage_localData_const"
    }

    Rejection{
        className: ""
        functionName: "qThreadStorage_localData"
    }

    Rejection{
        className: ""
        functionName: "qThreadStorage_deleteData"
    }

    Rejection{
        className: ""
        functionName: "qSharedPointerObjectCast"
    }

    Rejection{
        className: ""
        functionName: "qSharedPointerFromVariant"
    }

    Rejection{
        className: ""
        functionName: "qSharedPointerDynamicCast"
    }

    Rejection{
        className: ""
        functionName: "qSharedPointerConstCast"
    }

    Rejection{
        className: ""
        functionName: "qSharedPointerCast"
    }

    Rejection{
        className: ""
        functionName: "qScopeGuard"
    }

    Rejection{
        className: ""
        functionName: "qMulOverflow"
    }

    Rejection{
        className: ""
        functionName: "qPointerFromVariant"
    }

    Rejection{
        className: ""
        functionName: "qMakeStaticByteArrayMatcher"
    }

    Rejection{
        className: ""
        functionName: "qMakePair"
    }

    Rejection{
        className: ""
        functionName: "qLoadPlugin"
    }

    Rejection{
        className: ""
        functionName: "qLoadPlugin1"
    }

    Rejection{
        className: ""
        functionName: "qHashRangeCommutative"
    }

    Rejection{
        className: ""
        functionName: "qHashRange"
    }

    Rejection{
        className: ""
        functionName: "qHashMultiCommutative"
    }

    Rejection{
        className: ""
        functionName: "qHashMulti"
    }

    Rejection{
        className: ""
        functionName: "qHashEquals"
    }

    Rejection{
        className: ""
        functionName: "qGetPtrHelper"
    }

    Rejection{
        className: ""
        functionName: "qFromUnaligned"
    }

    Rejection{
        className: ""
        functionName: "qAddOverflow"
    }

    Rejection{
        className: ""
        functionName: "qAsConst"
    }

    Rejection{
        className: ""
        functionName: "genericHash"
    }

    Rejection{
        className: ""
        functionName: "erase_if"
    }

    Rejection{
        className: ""
        functionName: "erase"
    }

    Rejection{
        className: ""
        functionName: "qDeleteInEventHandler"
    }

    Rejection{
        className: ""
        functionName: "qFloatFromFloat16"
    }

    Rejection{
        className: ""
        functionName: "qFloatToFloat16"
    }

    Rejection{
        className: ""
        functionName: "qGetBindingStorage"
    }

    Rejection{
        className: ""
        functionName: "qHashBits"
    }

    Rejection{
        className: ""
        functionName: "qInstallMessageHandler"
    }

    Rejection{
        className: ""
        functionName: "qMallocAligned"
    }

    Rejection{
        className: ""
        functionName: "qMetaTypeTypeInternal"
    }

    Rejection{
        className: ""
        functionName: "qMkTime"
    }

    Rejection{
        className: ""
        functionName: "qReallocAligned"
    }

    Rejection{
        className: ""
        functionName: "qRemovePostRoutine"
    }

    Rejection{
        className: ""
        functionName: "qAtomicAssign"
    }

    Rejection{
        className: ""
        functionName: "qAtomicDetach"
    }

    Rejection{
        className: ""
        functionName: "qDeleteAll"
    }

    Rejection{
        className: ""
        functionName: "qExchange"
    }

    Rejection{
        className: ""
        functionName: "qPluginArchRequirements"
    }

    Rejection{
        className: ""
        functionName: "qFreeAligned"
    }

    Rejection{
        className: ""
        functionName: "qt_register_signal_spy_callbacks"
    }

    Rejection{
        className: ""
        functionName: "qSwap"
    }

    Rejection{
        className: ""
        functionName: "qErrnoWarning"
    }

    Rejection{
        className: ""
        functionName: "qSetMessagePattern"
    }

    Rejection{
        className: ""
        functionName: "qFormatLogMessage"
    }

    ValueType{
        name: "QTextStreamManipulator"
        generate: false
    }

    GlobalFunction{
        signature: "qSetFieldWidth(int)"
        remove: RemoveFlag.All
        isTextStreamFunction: true
    }
    GlobalFunction{
        signature: "qSetPadChar(QChar)"
        remove: RemoveFlag.All
        isTextStreamFunction: true
    }
    GlobalFunction{
        signature: "qSetRealNumberPrecision(int)"
        remove: RemoveFlag.All
        isTextStreamFunction: true
    }

    GlobalFunction{
        signature: "qFuzzyIsNull(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qFuzzyCompare(qfloat16, qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qFpClassify(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qIntCast(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qIsFinite(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qIsInf(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qIsNaN(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qSqrt(qfloat16)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qHypot(qfloat16, qfloat16)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qIsNull(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qRound(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qbswap(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qRound64(qfloat16)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator*=(qfloat16&,double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator*=(qfloat16&,float)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator+=(qfloat16&,double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator+=(qfloat16&,float)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator-=(qfloat16&,double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator-=(qfloat16&,float)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator/=(qfloat16&,double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "operator/=(qfloat16&,float)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qPopulationCount(long unsigned int)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qPopulationCount(quint8)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qPopulationCount(quint16)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qPopulationCount(quint32)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qPopulationCount(quint64)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountLeadingZeroBits(unsigned long)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qCountLeadingZeroBits(quint16)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountLeadingZeroBits(quint32)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountLeadingZeroBits(quint8)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountLeadingZeroBits(quint64)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountTrailingZeroBits(unsigned long)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qCountTrailingZeroBits(quint16)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountTrailingZeroBits(quint32)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountTrailingZeroBits(quint8)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qCountTrailingZeroBits(quint64)"
        targetType: "QtAlgorithms"
    }

    GlobalFunction{
        signature: "qFastCos(qreal)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qFastSin(qreal)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(qint32)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(qint64)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qDegreesToRadians(double)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qDegreesToRadians(float)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qRadiansToDegrees(double)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qRadiansToDegrees(float)"
        targetType: "QtMath"
    }

    GlobalFunction{
        signature: "qIsNaN(double)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsInf(double)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsFinite(double)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qFpClassify(double)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qFloatDistance(double,double)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsNaN(float)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsInf(float)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsFinite(float)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qFpClassify(float)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qFloatDistance(float,float)"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qInf()"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qQNaN()"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qt_snan()"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qSNaN()"
        targetType: "QtNumeric"
    }

    GlobalFunction{
        signature: "qIsFinite<T>(T)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qRegisterMetaType(QMetaType)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qIsInf<T>(T)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qIsNaN<T>(T)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qFuzzyCompare(double, double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qFuzzyIsNull(double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qFuzzyCompare(float, float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qFuzzyIsNull(float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qIntCast(float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qIsNull(float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qIntCast(double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qIsNull(double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qRound64(float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qRound(float)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qRound(double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qRound64(double)"
        targetType: "QtGlobal"
    }

    GlobalFunction{
        signature: "qMin<T,U>(T, U)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qMax<T,U>(T, U)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qBound<T, U>(const T&, const T&, const U&)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qBound<T, U>(const T&, const U&, const T&)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qBound<T, U>(const U&, const T&, const T&)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "convertDoubleTo<T>(double, T*, bool)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qt_saturate<To, From>(From)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "add_overflow<T, V2>(T, std::integral_constant<T,V2>, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "add_overflow<T>(T, T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "add_overflow<V2, T>(T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "mul_overflow<T, V2>(T, std::integral_constant<T,V2>, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "mul_overflow<T>(T, T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "mul_overflow<V2, T>(T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "sub_overflow<T, V2>(T, std::integral_constant<T,V2>, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "sub_overflow<T>(T, T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "sub_overflow<V2, T>(T, T*)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qBound<T>(T, T, T)"
        targetType: "QtGlobal"
        Instantiation{
            Argument{
                type: "qint8"
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
            }
        }
        Instantiation{
            Argument{
                type: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qMin<T>(T, T)"
        targetType: "QtGlobal"
        Instantiation{
            Argument{
                type: "qint8"
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
            }
        }
        Instantiation{
            Argument{
                type: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qMax<T>(T, T)"
        targetType: "QtGlobal"
        Instantiation{
            Argument{
                type: "qint8"
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
            }
        }
        Instantiation{
            Argument{
                type: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qAbs<T>(T)"
        targetType: "QtGlobal"
        Instantiation{
            Argument{
                type: "qint8"
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
            }
        }
        Instantiation{
            Argument{
                type: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qAcos<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qAsin<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qAtan2<T1,T2>(T1,T2)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qPow<T1,T2>(T1,T2)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qAtan<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qCos<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qSin<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qTan<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qSqrt<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qExp<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qFabs<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qCeil<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qFloor<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qLn<T>(T)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qHypot<F,Fs...>(F, Fs...)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qHypot<Tx,Ty,Tz>(Tx, Ty, Tz)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qHypot<T>(T, qfloat16)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qHypot<T>(qfloat16, T)"
        remove: RemoveFlag.All
        since: [6,5]
    }

    GlobalFunction{
        signature: "qHypot<Tx,Ty>(Tx, Ty)"
        targetType: "QtMath"
        Instantiation{
            Argument{
                type: "double"
            }
            Argument{
                type: "double"
            }
            ModifyArgument{
                index: 0
                resolvedType: "double"
            }
        }
        Instantiation{
            Argument{
                type: "float"
            }
            Argument{
                type: "float"
            }
            ModifyArgument{
                index: 0
                resolvedType: "float"
            }
        }
    }

    GlobalFunction{
        signature: "qGlobalQHashSeed()"
        targetType: "Qt"
    }

    GlobalFunction{
        signature: "qSetGlobalQHashSeed(int)"
        targetType: "Qt"
    }

    GlobalFunction{
        signature: "qDegreesToRadians(long double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qRadiansToDegrees(long double)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(long)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(unsigned long)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(quint32)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qNextPowerOfTwo(quint64)"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qbswap<T,std::enable_if_t<std::is_integral_v<T>>>(T)"
        targetType: "QtEndian"
        Instantiation{
            Argument{
                type: "qint8"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
                isImplicit: true
            }
        }
    }

    GlobalFunction{
        signature: "qbswap(QUuid::Id128Bytes)"
        targetType: "QtEndian"
        since: 6.6
    }

    GlobalFunction{
        signature: "qbswap(float)"
        targetType: "QtEndian"
    }

    GlobalFunction{
        signature: "qbswap(double)"
        targetType: "QtEndian"
    }

    GlobalFunction{
        signature: "qToBigEndian<T>(T)"
        targetType: "QtEndian"
        Instantiation{
            Argument{
                type: "qint8"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "double"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "float"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "QUuid::Id128Bytes"
                isImplicit: true
            }
            since: 6.6
        }
    }

    GlobalFunction{
        signature: "qFromBigEndian<T>(T)"
        targetType: "QtEndian"
        Instantiation{
            Argument{
                type: "qint8"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "double"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "float"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "QUuid::Id128Bytes"
                isImplicit: true
            }
            since: 6.6
        }
    }

    GlobalFunction{
        signature: "qToLittleEndian<T>(T)"
        targetType: "QtEndian"
        Instantiation{
            Argument{
                type: "qint8"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "double"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "float"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "QUuid::Id128Bytes"
                isImplicit: true
            }
            since: 6.6
        }
    }

    GlobalFunction{
        signature: "qFromLittleEndian<T>(T)"
        targetType: "QtEndian"
        Instantiation{
            Argument{
                type: "qint8"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint16"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint32"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "qint64"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "double"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "float"
                isImplicit: true
            }
        }
        Instantiation{
            Argument{
                type: "QUuid::Id128Bytes"
                isImplicit: true
            }
            since: 6.6
        }
    }

    GlobalFunction{
        signature: "qYieldCpu()"
        targetType: "QtGlobal"
        since: 6.7
    }

    HeaderType{
        name: "QtAlgorithms"
    }

    HeaderType{
        name: "QtEndian"
    }

    HeaderType{
        name: "QtGlobal"
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QtGlobal__"
                quoteBeforeLine: "}// class"
            }
        }
    }

    HeaderType{
        name: "QtNumeric"
    }

    HeaderType{
        name: "QtMath"
    }

    Rejection{
        className: "QIterable"
    }

    Rejection{
        className: "QSequentialIterable"
    }

    Rejection{
        className: "QAssociativeIterable"
    }

    GlobalFunction{
        signature: "comparesEqual(const QDate&,const QDate&)"
        targetType: "QDate"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "comparesEqual(const QDateTime&,const QDateTime&)"
        targetType: "QDateTime"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "comparesEqual(const QTime&,const QTime&)"
        targetType: "QTime"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "comparesEqual(const QTimeZone&,const QTimeZone&)"
        targetType: "QTimeZone"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "compareThreeWay(const QDate&,const QDate&)"
        targetType: "QDate"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "compareThreeWay(const QDateTime&,const QDateTime&)"
        targetType: "QDateTime"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "compareThreeWay(const QTime&,const QTime&)"
        targetType: "QTime"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "compareThreeWay(const QTimeZone&,const QTimeZone&)"
        targetType: "QTimeZone"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qHashEquals(const QPersistentModelIndex&,const QPersistentModelIndex&)"
        targetType: "QPersistentModelIndex"
        remove: RemoveFlag.All
    }

    GlobalFunction{
        signature: "qt_assume_is_deprecated(bool)"
        remove: RemoveFlag.All
    }

    Rejection{className: "QRangeModelDetails::QRangeModelRowOptions"}
    Rejection{className: "QRangeModelAdapter"}
    ObjectType{
        name: "QRangeModel"
        ExtraIncludes{
            Include{
                fileName: "range_p.h"
                location: Include.Local
            }
        }
        EnumType{name: "RowCategory"}
        Rejection{className: "RowOptions"}
        Rejection{className: "ItemAccess"}
        InjectCode{
            target: CodeClass.ShellDeclaration
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QRangeModel_h__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.Native
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QRangeModel_cpp__"
                quoteBeforeLine: "}// class"
            }
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QRangeModel__"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiCore.java"
                quoteAfterLine: "class QRangeModel_611__"
                quoteBeforeLine: "}// class"
                since: [6,10]
            }
        }
        ModifyFunction{
            signature: "QRangeModel<Range,true>(Range&&,QObject*)"
            Instantiation{
                Remove{codeClass: RemoveFlag.Shell}
                Argument{
                    type: "QSpan<QVariant>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "T"
                }
                AddArgument{
                    type: "io.qt.core.QRangeModel$@NonNull RowCategory"
                    name: "rowCategory"
                    index: 2
                }
                ModifyArgument{
                    index: 1
                    replaceType: "io.qt.core.QSpan<T>"
                    NoNullPointer{}
                    ReferenceCount{
                        action: ReferenceCount.Set
                        variableName: "__rcRange"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`initializeModelBySpanPointer(%env, __jni_object, %in, false, rowCategory, [&](auto&& %out){`}
                    }
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.End
                    Text{content: String.raw`});`}
                }
                noImplicitArguments: true
            }
            Instantiation{
                Remove{codeClass: RemoveFlag.Shell}
                Argument{
                    type: "QSpan<const QVariant>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "T"
                }
                AddArgument{
                    type: "io.qt.core.QRangeModel$@NonNull RowCategory"
                    name: "rowCategory"
                    index: 2
                }
                ModifyArgument{
                    index: 1
                    replaceType: "io.qt.core.QConstSpan<T>"
                    NoNullPointer{}
                    ReferenceCount{
                        action: ReferenceCount.Set
                        variableName: "__rcRange"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`initializeModelBySpanPointer(%env, __jni_object, %in, true, rowCategory, [&](auto&& %out){`}
                    }
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.End
                    Text{content: String.raw`});`}
                }
                noImplicitArguments: true
            }
            Instantiation{
                Remove{codeClass: RemoveFlag.Shell}
                Argument{
                    type: "QList<QVariant>"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "T"
                }
                AddArgument{
                    type: "io.qt.core.QRangeModel$@NonNull RowCategory"
                    name: "rowCategory"
                    index: 2
                }
                ModifyArgument{
                    index: 1
                    replaceType: "io.qt.core.QList<T>"
                    NoNullPointer{}
                    ReferenceCount{
                        action: ReferenceCount.Set
                        variableName: "__rcRange"
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`initializeModelByListPointer(%env, __jni_object, %in, rowCategory, [&](auto&& %out){`}
                    }
                }
                InjectCode{
                    target: CodeClass.Native
                    position: Position.End
                    Text{content: String.raw`});`}
                }
                noImplicitArguments: true
            }
        }
        ModifyFunction{
            signature: "QRangeModel<Range,Protocol,true>(Range&&,Protocol&&,QObject*)"
            remove: RemoveFlag.All
        }
        since: [6,10]
    }
    Rejection{
        className: "QGenericTableItemModelImpl"
        since: [6,10]
    }
    Rejection{
        className: "QGenericTreeItemModelImpl"
        since: [6,10]
    }
    Rejection{
        className: "QRangeModelImpl"
        since: [6,10]
    }
    Rejection{
        className: "QRangeModelImplBase"
        since: [6,10]
    }
    Rejection{
        className: "QThreadStorageTraits"
        since: [6,10]
    }

    SuppressedWarning{text: "WARNING(Preprocessor) :: No such file or directory: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator<<(char16_t)' for function modification in 'QDebug' not found.*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator<<(char32_t)' for function modification in 'QDebug' not found.*"}
    // the legacy overload exists in Qt 6.8.0 only; since/until do not distinguish patch versions, so 6.8.1+ report it
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'beginEntryList(const QString&, QDir::Filters, const QStringList&)' for function modification in '*' not found.*"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QHashSeed."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QDebug."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QUtf8StringView'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QAnyStringView'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QLatin1StringView'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QTextStreamFunction'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QDebug::Latin1Content'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QAbstractFileEngine::ExtensionOption const\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QAbstractFileEngine::Iterator\\*'"}

    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QVariantAnimation::registerInterpolator', unmatched parameter type '*Interpolator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'Qt::Initialization'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'std::*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*Private\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*Private const\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*Private&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QMetaObject'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'const QMetaMethod&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'FILE\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QByteArray::Data\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QByteArrayDataPtr'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QTSMFC'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QTSMFI'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QDataStream::ByteOrder'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'Data::AllocationOptions'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QJsonValueRef'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QJsonArray::const_iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QJsonArray::iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping 'QJsonArray::*' unmatched *type '*iterator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QJsonObject::const_iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QJsonObject::iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QJsonPrivate::Data\\*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'const QMimeTypePrivate&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: visibility of function '*' modified in class '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: hiding of function '*' in class '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QPointer<*>'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type 'QVector<*>'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QAbstractListModel'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QAbstractTableModel'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QListWidget'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QTreeWidget'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QFontDialog'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QTableWidget'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QTextCodecPlugin'"}
    SuppressedWarning{text: "* private virtual function '*' in 'QSaveFile'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFutureWatcherBase::futureInterface', unmatched return type 'QFutureInterfaceBase&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFutureWatcherBase::futureInterface', unmatched return type 'const QFutureInterfaceBase&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFutureWatcher::futureInterface', unmatched return type 'QFutureInterfaceBase&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFutureWatcher::futureInterface', unmatched return type 'const QFutureInterfaceBase&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: unknown operator 'T'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::constBegin*', unmatched return type 'const_iterator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::end*', unmatched return type 'const_iterator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::constEnd*', unmatched return type 'const_iterator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::QFuture', unmatched parameter type 'QFutureInterface<T>*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::begin*', unmatched return type 'const_iterator'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: unmatched enum ~0u"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: unhandled enum value: ~0u in Qt::GestureType"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'mapped(QWidget*)' for function modification in 'QSignalMapper' not found. Possible candidates: mapped(QObject*) in QSignalMapper, mapped(QString) in QSignalMapper, mapped(int) in QSignalMapper"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'mapping(QWidget*)const' for function modification in 'QSignalMapper' not found. Possible candidates: mapping(QObject*)const in QSignalMapper, mapping(QString)const in QSignalMapper, mapping(int)const in QSignalMapper"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'setMapping(QObject*,QWidget*)' for function modification in 'QSignalMapper' not found. Possible candidates: setMapping(QObject*,QObject*) in QSignalMapper, setMapping(QObject*,QString) in QSignalMapper, setMapping(QObject*,int) in QSignalMapper"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function *, unmatched parameter type 'QWidget*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace '*' does not have a type entry"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: type 'JObjectWrapper' is specified in typesystem, but not defined. This could potentially lead to compilation errors."}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamReader::Error'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamReader::TokenType'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamReader::ReadElementTextBehaviour'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamAttribute'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamAttributes'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamNamespaceDeclaration'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamNotationDeclaration'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamEntityDeclaration'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamReader'"}
    SuppressedWarning{text: "WARNING() :: Duplicate type entry: 'QXmlStreamWriter'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QJsonDocument::QJsonDocument', unmatched parameter type '*QJsonPrivate::Data*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QJsonValue::QJsonValue', unmatched parameter type '*QJsonPrivate::Data*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QJsonArray::QJsonArray', unmatched parameter type '*QJsonPrivate::Data*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: type * is specified in typesystem, but not defined. This could potentially lead to compilation errors."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum * is specified in typesystem, but not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type '*QListData::*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type '*QtPrivate::*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QPair::*', unmatched parameter type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: isFunctionPointer: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QListSpecialMethods<T>' of 'List' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'parent()const' for function modification in '*' not found. Possible candidates: parent(QModelIndex)const in *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator<(QCollatorSortKey,QCollatorSortKey)' for function modification in 'QCollatorSortKey' not found. Possible candidates: operator<(QCollatorSortKey) in QCollatorSortKey"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'ObjectDeletionPolicy' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'InternalFunction' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMap::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QHash::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMultiMap::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMultiHash::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QVector::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QSet::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QLinkedList::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QList::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'LinkedList$Iterator::i' with unmatched type 'Node'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'List$Iterator::i' with unmatched type 'Node'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QDBusReply::*', unmatched *type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QIterator::i' with unmatched type 'Node'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator*()' for function modification in '*::const_iterator' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator++()' for function modification in '*::const_iterator' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator--()' for function modification in '*::const_iterator' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature '*::iterator()' for function modification in '*::iterator' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature '*::iterator(*::iterator)' for function modification in '*::iterator' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(Preprocessor) :: qtjambi_masterinclude.h:*  <*/*>: No such file or directory"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Final class 'QAbstractAnimation' set to non-final, as it is extended by other classes"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QCborMap::Iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QCborArray::iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QCborArray::Iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QJsonArray::iterator*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QPair*', unmatched *type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QCborNegativeInteger' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'QCborNegativeInteger*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMetaType::*', unmatched *type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QMetaType::TypeFlag' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'QJsonValuePtr'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'const QJsonObject::iterator&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * 'QSysInfo::*', *type 'QSysInfo::WinVersion'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * 'QSysInfo::*', *type 'QSysInfo::MacVersion'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QSysInfo::*' with unmatched type 'QSysInfo::MacVersion'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QSysInfo::*' with unmatched type 'QSysInfo::WinVersion'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QSysInfo::*' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: unknown operator 'Code'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'Qt::operator|', unmatched return type 'QIncompatibleFlag'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'unsigned'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QCborMap::*', unmatched parameter type 'const char[N]'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Something has happened when trying to read array initialization: N"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace 'java.util.Collection' for enum 'AllocationOption' is not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: unhandled enum value: sizeof(qreal)==sizeof(double)?Double:Float in QMetaType::Type"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: possible compilation error in enum value sizeof(qreal)==sizeof(double)?Double:Float"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Cannot find enum constant for value 'QCborTag(-1)' in 'QCborValue' or any of its super classes"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'operator=(QFuture)' for function modification in 'QFuture' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QStaticPlugin::*' with unmatched type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'ConvertResponse' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'jValueType' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'readStringChunk(char*,qsizetype)' for function modification in 'QCborStreamReader' not found. Possible candidates:*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace 'QMetaObject' for enum 'Call' is not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace 'io.qt.core.QMetaObject' for enum 'Call' is not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QCborValue' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QFuture' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace 'io.qt.core.QVariant' for enum 'Type' is not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTransform::asAffineMatrix', unmatched return type 'auto'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QDataStream::operator*', unmatched parameter type '*char32_t*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QDataStream::operator*', unmatched parameter type '*char16_t*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QStaticPlugin::QStaticPlugin', unmatched parameter type 'QtPluginInstanceFunction'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QByteArray::QByteArray', unmatched parameter type '*QByteArray::DataPointer*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMetaMethod::QMetaMethod', unmatched parameter type '*QMetaMethod::Data*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type 'QGenericArgument'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type 'QGenericReturnArgument'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QStringConverter::Interface*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QFutureInterfaceBase*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*::static_assert'*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QStringConverterBase$State::clearFn' with unmatched type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QtJambiNativeID' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QListSpecialMethods<T>' of 'QList' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Something has happened when trying to read array initialization: Size"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QByteArrayView::QByteArrayView*', unmatched parameter type 'const char[Size]'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QIODeviceBase()' for function modification in 'QIODeviceBase' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type 'QEvent::*EventTag'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*QtPrivate::*', *"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QtPrivate::Deprecated_t' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QKeyCombination::QKeyCombination', unmatched parameter type 'Qt::Modifiers'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QException*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QtPrivate::Uncomparable' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Operator type unknown: QList::const_iterator::operator const T*()const"}
    SuppressedWarning{text: "WARNING(CppImplGenerator) :: class '*' inherits from interface 'QIODeviceBase', but has no polymorphic id set"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QCollatorSortKey."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QCommandLineOption."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QJsonParseError."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QTimeZone::OffsetData."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QStringMatcher."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QStaticPlugin."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QRegularExpressionMatch."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QRegularExpressionMatchIterator."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QPropertyBindingError."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QUntypedBindable."}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QUntypedPropertyBinding."}
    SuppressedWarning{text: "WARNING(CppImplGenerator) :: Value type 'QItemSelection' is missing a default constructor.*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*BindingFunctionVTable*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*std::chrono*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QPropertyChangeHandler*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type '*QPropertyNotifier*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: function 'QtMessageHandler' is specified in typesystem, but not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QtFuture::makeReadyFuture*'*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QtFuture::makeReadyValueFuture*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'reportFinished(const JObjectWrapper*)' for function modification in 'QtJambiFutureInterface' not found.*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QFuture::*', unmatched parameter type '*QFuture*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QCalendar::QCalendar', unmatched parameter type 'QCalendar::SystemId'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMetaProperty::getMetaPropertyData', unmatched return type 'QMetaProperty::Data'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QPropertyObserverBase()' for function modification in 'QPropertyObserverBase' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Operator type unknown: QFuture::operator T()const"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Shadowing: QOperatingSystemVersionBase::isAnyOfType(std::initializer_list* types) const and QOperatingSystemVersion::isAnyOfType(std::initializer_list* types) const; Java code will not compile"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QtPrivate::Deprecated' with unmatched type 'QtPrivate::Deprecated_t'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Shadowing: QOperatingSystemVersionBase::* and QOperatingSystemVersion::* Java code will not compile"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature '*qfloat16*' for function modification in '*' not found.*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping *, unmatched *type '*std::exception_ptr*'"}
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: signature 'QStringConverterBase()' for function modification in 'QStringConverterBase' not found. Possible candidates:"
        since: [6, 4]
    }
    SuppressedWarning{
        text: "WARNING(MetaJavaBuilder) :: skipping function 'QVersionNumber::QVersionNumber*', unmatched parameter type '*QVarLengthArray*'"
        since: [6, 4]
    }
    SuppressedWarning{
        text: "WARNING(Parser) :: scope not found for symbol: q23::invoke_r*"
        since: [6, 4]
    }
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature '*char32_t*' for *modification in '*' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QString::NormalizationForm' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QString::QString', unmatched parameter type 'QString::DataPointer*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'QCharRef'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'va_list'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping * unmatched *type '*QString::Null*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'QStringDataPtr'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched *type 'QString::SplitBehavior'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: enum 'QString::SplitBehavior' does not have a type entry or is not an enum"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QPromise*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QFuture*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QUrlTwoFlags*' of 'QUrl$FormattingOptions' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*', unmatched parameter type '*std::variant*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QVariant' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QPartialOrdering()' for function modification in 'QPartialOrdering' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'qHash(QPartialOrdering)' for function modification in 'QPartialOrdering' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: class 'QSequentialConstIterator' inherits from unknown base class 'QByteArrayView::pointer'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QList<QString>' of 'QStringList' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QVariant::fromValue<>*', unmatched parameter type 'const std::monostate&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method operator<<<T1,T2>(std::pair<T1,T2>)"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method operator>><T1,T2>(std::pair<T1,T2>&)"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QSequentialConstIterator::i' with unmatched type '*::Node*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QCoreApplication::requestPermission<*>', unmatched parameter type 'const QPermission&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: namespace 'io.qt.core.Q*Permission' for enum '*' is not declared"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QDebug::operator<<<Args...>*', unmatched parameter type 'const std::basic_string<*>&'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QPartialOrdering(QPartialOrdering)' for function modification in 'QPartialOrdering' not found. Possible candidates: "}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QShortcut::QShortcut<Func1>(QKeySequence,QWidget*,Func1,Qt::ShortcutContext)"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QBasicMutex(QBasicMutex)' for function modification in 'QBasicMutex' not found. Possible candidates: QBasicMutex() in QBasicMutex"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QString*coder::*', unmatched return type 'QString*coder::*codedData<*>'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: class '' inherits from unknown base class 'QByteArrayView::value_type*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: class 'QSequentialConstIterator' inherits from unknown base class 'QByteArrayView::const_pointer'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature '*_ordering(Qt::*_ordering)' for function modification in 'Qt::*_ordering' not found. Possible candidates: "}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function '*::get<*, true, true>', unmatched return type 'DECL_TYPE'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QFile::*<T,0>*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QFileInfo::*<T,0>*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QDir::*<T,0>*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method *::assign<InputIterator,true>(InputIterator,InputIterator)"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method *::nativeInterface<NativeInterface,TypeInfo,BaseType,true>()const"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method *::nativeInterface<QNativeInterface>()const"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QStringList::QStringList<InputIterator,true>(InputIterator,InputIterator)"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QtPrivate::ContextTypeForFunctor::ContextType<Functor>' of '' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: class '' inherits from unknown base class 'objc_object'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QDebug::operator<<<Ts...,true>(const std::tuple<Ts>&)*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'QFactoryLoader(QFactoryLoader)' for function modification in 'QFactoryLoader' not found.*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: horribly broken type '<T>'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QSequentialConstIterator::static_assert' with unmatched type '<T>'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method *std::chrono::time_point<Clock,Duration>*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method *std::chrono::duration<Rep,Period>*"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QDeadlineTimer::deadline<Clock,Duration>()const"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: Cloneable class QFuture*<QVariant> is missing an explicit copy constructor"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'open*' for function modification in 'QFSFileEngine' not found. Possible candidates: *"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: Cloneable class QCborStreamReader::StringResult<QVariant> is missing an explicit copy constructor"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QRandomGenerator' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Missing instantiations for template method QRandomGenerator::fillRange<UInt,N,true>(UInt(&)[N])"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping field 'QFuture$ConstIterator<T>::static_assert' with unmatched type '<T>'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class '*terator' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'std::reverse_iterator<*>' of '*' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: template baseclass 'QKeyValueIterator<*>' of '*' is not known"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: Class 'QCollatorSortKey' has equals operators but no qHash() function. Hashcode of objects will consistently be 0."}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: horribly broken type in QMetaObject::Connection() return type "}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QMetaObject::Connection() -> ', unmatched return type ''"}
}
