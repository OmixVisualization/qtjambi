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
    packageName: "io.qt.test"
    defaultSuperClass: "QtObject"
    qtLibrary: "QtTest"
    module: "qtjambi.test"
    description: "Classes for unit testing Qt applications and libraries."
    CodeTemplate{
        name: "test.stringsupplier.function"
        Text{content: String.raw`
JObjectWrapper %in_wrapper(%env, %in);
qxp::function_ref<const char*()> %out = [%in_wrapper]() -> const char* {
                                        const char* result{nullptr};
                                        if(JniEnvironment env{200}){
                                            QTJAMBI_TRY{
                                                jstring value = jstring(Java::Runtime::Supplier::get(env, %in_wrapper.object(env)));
                                                jsize length = env->GetStringUTFLength(value);
                                                char* c = new char[size_t(length)];
                                                env->GetStringUTFRegion(value, 0, length, c);
                                                result = c;
                                            }QTJAMBI_CATCH(const JavaException& exn){
                                                exn.report(env);
                                            }QTJAMBI_TRY_END
                                        }
                                        return result;
                                    };`}
    }
    
    RequiredLibrary{
        name: "QtDBus"
        mode: RequiredLibrary.Optional
    }
    
    
    Rejection{
        className: "QTestData"
    }
    
    NamespaceType{
        name: "QTest"
        ExtraIncludes{
            Include{
                fileName: "QTest"
                location: Include.Global
            }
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
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }


        Rejection{functionName: "compare_ptr_helper"}
        Rejection{functionName: "compare_3way_helper"}
        Rejection{className: "ThrowOnFailEnabler"}
        Rejection{className: "ThrowOnSkipEnabler"}
        Rejection{className: "ThrowOnFailDisabler"}
        Rejection{className: "ThrowOnSkipDisabler"}

        EnumType{
            name: "ComparisonOperation"
            since: [6, 4]
        }

        EnumType{
            name: "AttributeIndex"
        }

        EnumType{
            name: "KeyAction"
        }

        EnumType{
            name: "LogElementType"
        }

        EnumType{
            name: "MouseAction"
        }

        EnumType{
            name: "QBenchmarkMetric"
        }

        EnumType{
            name: "SkipMode"
        }

        EnumType{
            name: "TestFailMode"
        }
        ModifyFunction{
            signature: "qTest<T>(T,const char*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }

        ModifyField{
            name: "defaultTryTimeout"
            ReplaceType{
                modifiedType: "java.time.temporal.@NonNull TemporalAmount"
            }
            ConversionRule{
                codeClass: CodeClass.NativeGetter
                Text{content: "%out = qtjambi_cast<jobject>(%env, %in.load());"}
            }
            ConversionRule{
                codeClass: CodeClass.NativeSetter
                Text{content: String.raw`std::chrono::milliseconds %out = qtjambi_cast<std::chrono::milliseconds>(%env, %in);`}
            }
            since: [6,11]
        }

        ModifyFunction{
            signature: "qRun()"
            noExcept: true
            blockExceptions: true
        }
        ModifyFunction{
            signature: "qExec(QObject *, QStringList)"
            noExcept: true
            blockExceptions: true
        }
        ModifyFunction{
            signature: "touchEvent(QWindow *, QPointingDevice *, bool)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "touchEvent(QWidget *, QPointingDevice *, bool)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "formatString(const char *, const char *, size_t)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare_helper(bool,const char *,const char *,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "compare_string_helper(const char *,const char *,const char *,const char *,const char *,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toHexRepresentation(const char*,int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "toHexRepresentation(const char*,qsizetype)"
            remove: RemoveFlag.All
            since: [6, 4]
        }

        Rejection{functionName: "toString"}
        Rejection{functionName: "_q_compareSequence"}
        ModifyFunction{
            signature: "qCompare(quint64,quint32,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(qint64,quint32,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(quint32,quint64,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(quint32,qint64,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "toPrettyCString(const char *, int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "toPrettyCString(const char *, qsizetype)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "toPrettyUnicode(QStringView)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qFindTestData(const char*, const char*, int, const char*, const char*)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(QStringView, QLatin1StringView, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "qCompare(QStringView, QLatin1String, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "qCompare(QString, QLatin1StringView, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "qCompare(QString, QLatin1String, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "qCompare(QString, QString, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(QLatin1StringView, QStringView, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "qCompare(QLatin1String, QStringView, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "qCompare(QLatin1StringView, QString, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            since: [6, 4]
        }
        ModifyFunction{
            signature: "qCompare(QLatin1String, QString, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
            until: [6, 3]
        }
        ModifyFunction{
            signature: "qCompare(char *, char *, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(const char *, char *, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(char *, const char *, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(const char *, const char *, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(qfloat16, qfloat16, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare(unsigned, unsigned, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T,N>(QList<T>, std::initializer_list<T>, const char *, const char *, const char *, int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T,N>(const QList<T>&,const T(&)[N],const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T1,T2>(T1*,T2*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T1,T2>(const T1*,const T2*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T1,T2>(const T1*,const T2*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
            since: [6,12]
        }
        ModifyFunction{
            signature: "qCompare<T>(std::nullptr_t,T*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T>(T*,std::nullptr_t,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T>(T*,T*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T>(const T*,const T*,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "qCompare<T1,T2>(T1,T2,const char*,const char*,const char*,int)"
            remove: RemoveFlag.All
        }
        ModifyFunction{
            signature: "createTouchDevice(QInputDevice::DeviceType,QInputDevice::Capabilities)"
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
        ModifyFunction{
            signature: "qInit(QObject *, int, char **)"
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = 0;"}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "char ** %out = nullptr;"}
                }
            }
        }
        ModifyFunction{
            signature: "qExec(QObject *, int, char **)"
            noExcept: true
            blockExceptions: true
            ModifyArgument{
                index: 2
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "int %out = 0;"}
                }
            }
            ModifyArgument{
                index: 3
                RemoveArgument{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "char ** %out = nullptr;"}
                }
            }
        }
        ModifyFunction{
            signature: "qWaitFor<Functor>(Functor,int)"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "java.util.function.BooleanSupplier"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
JObjectWrapper functor(%env, %in);
auto %out = [functor]() -> bool {
                    if(JniEnvironment env{200}){
                        bool result{false};
                        QTJAMBI_TRY{
                            result = Java::Runtime::BooleanSupplier::getAsBoolean(env, functor.object(env));
                        }QTJAMBI_CATCH(const JavaException& exn){
                            exn.report(env);
                        }QTJAMBI_TRY_END
                        return result;
                    }
                    else return false;
                };`}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "qWaitFor<Functor>(Functor,QDeadlineTimer)"
            Instantiation{
                Argument{
                    type: "QVariant"
                    isImplicit: true
                }
                ModifyArgument{
                    index: 1
                    ReplaceType{
                        modifiedType: "java.util.function.BooleanSupplier"
                    }
                    NoNullPointer{}
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: String.raw`
JObjectWrapper functor(%env, %in);
auto %out = [functor]() -> bool {
                    if(JniEnvironment env{200}){
                        bool result{false};
                        QTJAMBI_TRY{
                            result = Java::Runtime::BooleanSupplier::getAsBoolean(env, functor.object(env));
                        }QTJAMBI_CATCH(const JavaException& exn){
                            exn.report(env);
                        }QTJAMBI_TRY_END
                        return result;
                    }
                    else return false;
                };`}
                    }
                }
            }
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new io.qt.core.QDeadlineTimer(java.time.Duration.ofSeconds(5))"
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "qWaitForWindowFocused(QWindow*,QDeadlineTimer)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new io.qt.core.QDeadlineTimer(java.time.Duration.ofSeconds(5))"
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "qWaitForWindowFocused(QWidget*,QDeadlineTimer)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "new io.qt.core.QDeadlineTimer(java.time.Duration.ofSeconds(5))"
                }
            }
            since: 6.7
        }
        ModifyFunction{
            signature: "qWaitForWindowActive(QWindow*,int)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "5000"
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "qWaitForWindowActive(QWidget*,int)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "5000"
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "qWaitForWindowExposed(QWindow*,int)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "5000"
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "qWaitForWindowExposed(QWidget*,int)"
            ModifyArgument{
                index: 2
                ReplaceDefaultExpression{
                    expression: "5000"
                }
            }
            since: [6,10]
        }
        ModifyFunction{
            signature: "addColumn<T>(const char *, T *)"
            Instantiation{
                Argument{
                    type: "int"
                    isImplicit: true
                }
                AddTypeParameter{
                    name: "T"
                }
                AddArgument{
                    name: "type"
                    type: "java.lang.Class<T>"
                }
                AddArgument{
                    name: "instantiations"
                    type: "io.qt.core.QMetaType..."
                }
                ModifyArgument{
                    index: 2
                    RemoveArgument{
                    }
                    ConversionRule{
                        codeClass: CodeClass.Native
                        Text{content: "int %out = CoreAPI::registeredMetaType(%env, type, instantiations).id();"}
                    }
                }
            }
        }
        ModifyFunction{
            signature: "qCompare<T>(const QList<T> &, const QList<T> &, const char *, const char *, const char *, int)"
            Instantiation{
                Argument{
                    type: "QString"
                    isImplicit: true
                }
            }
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
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
                ModifyArgument{
                    index: 2
                    ReplaceType{
                        modifiedType: "io.qt.core.@NonNull QList<T>"
                    }
                }
            }
        }
        ModifyFunction{
            signature: "compare_helper(bool,const char *,char *,char *,const char *,const char *,const char *,int)"
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.lang.String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        jsize %in_length = %env->GetStringUTFLength(%in);
                        char* %out = new char[size_t(%in_length)];
                        %env->GetStringUTFRegion(%in, 0, %in_length, %out);`}
                }
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.lang.String"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        jsize %in_length = %env->GetStringUTFLength(%in);
                        char* %out = new char[size_t(%in_length)];
                        %env->GetStringUTFRegion(%in, 0, %in_length, %out);`}
                }
            }
        }
        ModifyFunction{
            signature: "qData(const char *,int)"
            ModifyArgument{
                index: "return"
                ReplaceType{
                    modifiedType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
if(!QMetaType(%2).iface()->copyCtr
            || (!%in && !QMetaType(%2).iface()->defaultCtr)){
    JavaException::raiseUnsupportedOperationException(%env, QStringLiteral("Unable to create result of type %""1.").arg(QLatin1String(QMetaType::typeName(%2))) QTJAMBI_STACKTRACEINFO );
}
#endif
%out = qtjambi_cast<jobject>(%env, QVariant(QMetaType(%2), %in));`}
                }
            }
        }
        ModifyFunction{
            signature: "qElementData(const char *,int)"
            ModifyArgument{
                index: "return"
                ReplaceType{
                    modifiedType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
if(!QMetaType(%2).iface()->copyCtr
            || (!%in && !QMetaType(%2).iface()->defaultCtr)){
    JavaException::raiseUnsupportedOperationException(%env, QStringLiteral("Unable to create result of type %""1.").arg(QLatin1String(QMetaType::typeName(%2))) QTJAMBI_STACKTRACEINFO );
}
#endif
%out = qtjambi_cast<jobject>(%env, QVariant(QMetaType(%2), %in));`}
                }
            }
        }
        ModifyFunction{
            signature: "qGlobalData(const char *,int)"
            ModifyArgument{
                index: "return"
                ReplaceType{
                    modifiedType: "java.lang.Object"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
#if QT_VERSION < QT_VERSION_CHECK(6, 4, 0)
if(!QMetaType(%2).iface()->copyCtr
            || (!%in && !QMetaType(%2).iface()->defaultCtr)){
    JavaException::raiseUnsupportedOperationException(%env, QStringLiteral("Unable to create result of type %""1.").arg(QLatin1String(QMetaType::typeName(%2))) QTJAMBI_STACKTRACEINFO );
}
#endif
%out = qtjambi_cast<jobject>(%env, QVariant(QMetaType(%2), %in));`}
                }
            }
        }
        ModifyFunction{
            signature: "asciiToKey(char)"
            ModifyArgument{
                index: 1
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyClick(QWindow *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyClick(QWidget *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyPress(QWindow *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyPress(QWidget *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyRelease(QWindow *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyRelease(QWidget *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyEvent(QTest::KeyAction, QWindow *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "keyEvent(QTest::KeyAction, QWidget *, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "sendKeyEvent(QTest::KeyAction, QWidget *, Qt::Key, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "sendKeyEvent(QTest::KeyAction, QWindow *, Qt::Key, char, Qt::KeyboardModifiers, int)"
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "char"
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: String.raw`
                        char %out = QChar(%in).toLatin1();
                        if(%in!=%out)
                            JavaException::raiseIllegalArgumentException(%env, QStringLiteral("Not an ASCII character: '%""1'").arg(QChar(%in)) QTJAMBI_STACKTRACEINFO );`}
                }
            }
        }
        ModifyFunction{
            signature: "compare_helper(bool,const char*,qxp::function_ref<const char*()>,qxp::function_ref<const char*()>,const char*,const char*,const char*,int)"
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            since: [6, 4]
        }
        ModifyFunction{
            signature: "reportResult(bool,qxp::function_ref<const char*()>,qxp::function_ref<const char*()>,const char*,const char*,QTest::ComparisonOperation,const char*,int)"
            ModifyArgument{
                index: 2
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            ModifyArgument{
                index: 3
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            since: [6, 4]
        }
        ModifyFunction{
            signature: "compare_helper(bool,const char*,const void*,const void*,const char*(*)(const void*),const char*(*)(const void*),const char*,const char*,const char*,int)"
            ModifyArgument{
                index: 3
                RemoveArgument{}
            }
            ModifyArgument{
                index: 4
                RemoveArgument{}
            }
            ModifyArgument{
                index: 5
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            ModifyArgument{
                index: 6
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            Remove{}
            since: 6.8
        }
        ModifyFunction{
            signature: "reportResult(bool,const void*,const void*,const char*(*)(const void*),const char*(*)(const void*),const char*,const char*,QTest::ComparisonOperation,const char*,int)"
            ModifyArgument{
                index: 2
                RemoveArgument{}
            }
            ModifyArgument{
                index: 3
                RemoveArgument{}
            }
            ModifyArgument{
                index: 4
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            ModifyArgument{
                index: 5
                ReplaceType{
                    modifiedType: "java.util.function.@Nullable Supplier<@NonNull String>"
                }
                NoNullPointer{
                }
                ConversionRule{
                    codeClass: CodeClass.Native
                    InsertTemplate{
                        name: "test.stringsupplier.function"
                    }
                }
            }
            Remove{}
            since: 6.8
        }
        ModifyFunction{
            signature: "qCompareOp<op,T1,T2>(T1 &&, T2 &&, const char *, const char *,const char *, int)"
            Remove{}
            since: 6.8
        }
        InjectCode{
            target: CodeClass.Java
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiTest.java"
                quoteAfterLine: "class QTest__"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiTest.java"
                quoteAfterLine: "class QTest_64__"
                quoteBeforeLine: "}// class"
                since: 6.4
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiTest.java"
                quoteAfterLine: "class QTest_68__"
                quoteBeforeLine: "}// class"
                since: 6.8
            }
        }

        ModifyFunction{
            signature: "qRegisterTestCase(QString, QTest::TestEntryFunction)"
            ppCondition: "QT_CONFIG(batch_test_support)"
            remove: RemoveFlag.All
            since: [6, 5]
        }
    }

    FunctionalType{
        name: "QTest::TestEntryFunction"
        generate: false
        ppCondition: "QT_CONFIG(batch_test_support)"
        since: [6, 5]
    }
    
    ObjectType{
        name: "QTest::QBenchmarkIterationController"
    }
    
    EnumType{
        name: "QTest::QBenchmarkIterationController::RunMode"
    }
    
    
    ObjectType{
        name: "QSignalSpy"
        Implements{
            interfaces: "List<@NonNull List<@Nullable Object>>"
            until: 6.7
        }

        Rejection{ functionName: "initArgs" }
        Rejection{ functionName: "qt_metacall" }

        DelegateBaseClass{
            baseClass: "QList<QList<QVariant>>"
            delegate: "list"
            until: 6.7
        }
        ExtraIncludes{
            Include{
                fileName: "utils_p.h"
                location: Include.Local
            }
        }
        ModifyFunction{
            signature: "QSignalSpy(const QObject*, const char*)"
            InjectCode{
                target: CodeClass.Java
                position: Position.Beginning
                ArgumentMap{
                    index: 2
                    metaName: "slot"
                }
                ArgumentMap{
                    index: 1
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
            signature: "list()"
            access: Modification.Private
            until: 6.7
        }
        ModifyFunction{
            signature: "wait(int)"
            rename: "waitForTimeout"
        }
        ModifyFunction{
            signature: "wait(std::chrono::milliseconds)"
            rename: "waitForTimeout"
            since: 6.6
        }
        ExtraIncludes{
            Include{
                fileName: "java.util.*"
                location: Include.Java
                until: 6.7
            }
            Include{
                fileName: "java.util.function.*"
                location: Include.Java
                until: 6.7
            }
            Include{
                fileName: "java.util.stream.Stream"
                location: Include.Java
                until: 6.7
            }
            Include{
                fileName: "io.qt.core.*"
                location: Include.Java
            }
        }
        InjectCode{
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiTest.java"
                quoteAfterLine: "class QSignalSpy_fromSignal_"
                quoteBeforeLine: "}// class"
            }
            ImportFile{
                name: ":/io/qtjambi/generator/typesystem/QtJambiTest.java"
                quoteAfterLine: "class QSignalSpy__"
                quoteBeforeLine: "}// class"
                until: 6.7
            }
        }
    }
    
    ObjectType{
        name: "QTestEventLoop"
        ExtraIncludes{
            Include{
                fileName: "QtJambi/CoreAPI"
                location: Include.Global
            }
        }
        ModifyFunction{
            signature: "instance()"
            ModifyArgument{
                index: 0
                ConversionRule{
                    codeClass: CodeClass.Native
                    Text{content: "%out = CoreAPI::convertQObjectToJavaObjectCppOwnership(%env, &%in);"}
                }
            }
        }
    }
    
    ObjectType{
        name: "QAbstractItemModelTester"
        EnumType{
            name: "FailureReportingMode"
        }
    }
    
    ObjectType{
        name: "QSpontaneKeyEvent"
        ModifyField{
            name: "d"
            read: false
            write: false
        }
        ModifyField{
            name: "t"
            read: false
            write: false
        }
        ModifyFunction{
            signature: "setSpontaneous(QEvent*)"
            ModifyArgument{
                index: 1
                ReferenceCount{
                    action: ReferenceCount.Ignore
                }
            }
        }
    }
    
    
    // types and QTest functions depending on QtGui: native bindings in library QtJambiTestGui
    NativeLibrary{
        targetName: "QtJambiTestGui"
        unless: "QTJAMBI_NO_GUI"
        RequiredPackage{
            name: "io.qt.gui"
        }
        // QTest functions using types of QtGui.
        // The QtTest headers of these functions require QtGui (qtest_gui.h defines QT_GUI_LIB).
        NativeFunctions{
            className: "QTest"
            includes: ["QtTest/qtest_gui.h",
                       "QtTest/qtestkeyboard.h",
                       "QtTest/qtestmouse.h",
                       "QtTest/qtesttouch.h",
                       "QtTest/qtestwheel.h",
                       "QtTest/qtestevent.h",
                       "QtTest/qtestaccessible.h"]
            // declared in qtestmouse.h
            fields: ["lastMouseTimestamp",
                     "mouseDoubleClickInterval"]
        }
        // exported by QtGui
        NativeFunctions{
            className: "QTest"
            signatures: ["qt_sendShortcutOverrideEvent(QObject*, ulong, int, Qt::KeyboardModifiers, QString, bool, ushort)"]
        }

        ObjectType{
            name: "QTest::QTouchEventSequence"
            ExtraIncludes{
                Include{
                    fileName: "utils_p.h"
                    location: Include.Local
                }
            }
            ModifyFunction{
                signature: "QTouchEventSequence(QWindow *, QPointingDevice *, bool)"
                access: Modification.Friendly
            }
            ModifyFunction{
                signature: "point(int)"
                ModifyArgument{
                    index: 0
                    DefineOwnership{
                        codeClass: CodeClass.Native
                        ownership: Ownership.Dependent
                    }
                }
            }
            ModifyFunction{
                signature: "pointOrPreviousPoint(int)"
                ModifyArgument{
                    index: 0
                    DefineOwnership{
                        codeClass: CodeClass.Native
                        ownership: Ownership.Dependent
                    }
                }
            }
            ModifyField{
                name: "device"
                ReferenceCount{
                    action: ReferenceCount.Set
                    variableName: "__rcDevice"
                }
            }
            ModifyField{
                name: "targetWindow"
                ReferenceCount{
                    action: ReferenceCount.Set
                    variableName: "__rcTargetWindow"
                }
            }
        }
    }

    // types and QTest functions depending on QtWidgets: native bindings in library QtJambiTestWidgets.
    // All QTestEvent types are located here since the vtable of QTestEvent depends on QT_WIDGETS_LIB (simulate(QWidget*)).
    NativeLibrary{
        targetName: "QtJambiTestWidgets"
        unless: "QTJAMBI_NO_WIDGETS"
        RequiredPackage{
            name: "io.qt.widgets"
        }
        // QTest functions using types of QtWidgets
        NativeFunctions{
            className: "QTest"
            includes: ["QtTest/qtest_widgets.h"]
        }

        ObjectType{
            name: "QTest::QTouchEventWidgetSequence"
            ExtraIncludes{
                Include{
                    fileName: "utils_p.h"
                    location: Include.Local
                }
            }
            ModifyFunction{
                signature: "move(int, QPoint, QWidget *)"
                ModifyArgument{
                    index: 3
                    RemoveDefaultExpression{
                    }
                }
            }
            ModifyFunction{
                signature: "press(int, QPoint, QWidget *)"
                ModifyArgument{
                    index: 3
                    RemoveDefaultExpression{
                    }
                }
            }
            ModifyFunction{
                signature: "release(int, QPoint, QWidget *)"
                ModifyArgument{
                    index: 3
                    RemoveDefaultExpression{
                    }
                }
            }
        }

        ObjectType{
            name: "QTestEvent"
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
            name: "QTestKeyEvent"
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
                name: "_action"
                rename: "action"
            }
            ModifyField{
                name: "_delay"
                rename: "delay"
            }
            ModifyField{
                name: "_delay"
                rename: "delay"
            }
            ModifyField{
                name: "_modifiers"
                rename: "modifiers"
            }
            ModifyField{
                name: "_ascii"
                rename: "ascii"
            }
            ModifyField{
                name: "_key"
                rename: "key"
            }
        }
        
        ObjectType{
            name: "QTestKeyClicksEvent"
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
            name: "QTestMouseEvent"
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
            name: "QTestDelayEvent"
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
        
        ValueType{
            name: "QTestEventList"
            InjectCode{
                target: CodeClass.Native
                Text{content: String.raw`
                    namespace QtJambiPrivate{
                        template<>
                        struct supports_stream_operators<QTestEventList> : std::false_type{};
                    }`}
            }
            ModifyFunction{
                signature: "clear()"
                rename: "purge"
            }
        }
    }
    
    GlobalFunction{
        signature: "qt_handleTouchEventv2(QWindow*, const QPointingDevice*, const QList<QEventPoint>&, Qt::KeyboardModifiers)"
        targetType: "QTest"
    }
    
    GlobalFunction{
        signature: "qt_handleKeyEvent(QWindow*, QEvent::Type, int, Qt::KeyboardModifiers, QString, bool, ushort)"
        targetType: "QTest"
    }
    
    GlobalFunction{
        signature: "qt_handleMouseEvent(QWindow*, QPointF, QPointF, Qt::MouseButtons, Qt::MouseButton, QEvent::Type, Qt::KeyboardModifiers, int)"
        targetType: "QTest"
    }
    
    GlobalFunction{
        signature: "qt_sendShortcutOverrideEvent(QObject*, ulong, int, Qt::KeyboardModifiers, QString, bool, ushort)"
        targetType: "QTest"
    }
    
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'qWaitForWindowShown(QWidget*)' for function modification in 'QTest' not found. Possible candidates:"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'qWarn(const char*)' for function modification in 'QTest' not found. Possible candidates: qWarn(const char*,const char*,int) in QTest"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::newRow', unmatched return type '*QTestData*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::addColumn', unmatched parameter type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::toString*', unmatched parameter type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::qTest', unmatched parameter type '*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: signature 'compare_helper(bool,const char*,const char*,int)' for function modification in 'QTest' not found. Possible candidates: compare_helper(bool,const char*,char*,char*,const char*,const char*,const char*,int) in QTest"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::compare_ptr_helper', unmatched parameter type 'void const volatile*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::addRow', unmatched return type '*QTestData*'"}
    SuppressedWarning{text: "WARNING(MetaJavaBuilder) :: skipping function 'QTest::qCompare*', unmatched parameter type '*'"}
    SuppressedWarning{text: "WARNING(JavaGenerator) :: No ==/!= operator found for value type QTestEventList."}
}
