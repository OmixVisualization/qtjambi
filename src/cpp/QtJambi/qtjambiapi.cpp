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
#include "qtjambi_cast_time.h"
#include "qtjambi_cast_array.h"
#include "qtjambi_cast_future.h"

// type name helpers...


void splitClassName(QString& className, QString& package, const QString &qualifiedName, QChar separator = QLatin1Char('/')){
    auto idx = qualifiedName.lastIndexOf(separator);
    if (idx >= 0){
        className = qualifiedName.mid(idx + 1);
        package = qualifiedName.left(idx + 1);
    }else{
        className = qualifiedName;
        package = QString();
    }
}

QString QtJambiAPI::getClassName(JNIEnv *env, jclass java_class)
{
    Q_ASSERT(java_class);
    //Q_ASSERT(Java::Runtime::Class::isInstanceOf(env, java_class));  // check the java object is right type
    jstring name = Java::Runtime::Class::getName(env,java_class);
    QString fullJavaName = qtjambi_cast<QString>(env, name);
    if(Java::Runtime::Class::isSynthetic(env,java_class)){
        jobjectArray interfaces = Java::Runtime::Class::getInterfaces(env, java_class);
        QString strClassName;
        QString strPackage;
        splitClassName(strClassName, strPackage, fullJavaName, QLatin1Char('.'));
        if(interfaces && env->GetArrayLength(interfaces)>0){
            registerLambdaClass(env, java_class, qPrintable(fullJavaName.replace(QLatin1Char('.'), QLatin1Char('/'))));
            java_class = jclass( env->GetObjectArrayElement(interfaces, 0) );
            fullJavaName = QtJambiAPI::getClassName(env, java_class);
            splitClassName(strClassName, strPackage, fullJavaName, QLatin1Char('.'));
        }
    }
    return fullJavaName;
}

QString QtJambiAPI::getClassNamePrintable(JNIEnv *env, jclass java_class){
    return QtJambiAPI::getClassName(env, java_class).replace(QLatin1Char('$'), QLatin1Char('.'));
}

QString QtJambiAPI::getObjectClassNamePrintable(JNIEnv *env, jobject java_object){
    return QtJambiAPI::getObjectClassName(env, java_object).replace(QLatin1Char('$'), QLatin1Char('.'));
}

void splitClassName(QByteArray& className, QByteArray& package, const QByteArray &qualifiedName, char separator = '/'){
    auto idx = qualifiedName.lastIndexOf(separator);
    if (idx >= 0){
        className = qualifiedName.mid(idx + 1);
        package = qualifiedName.left(idx + 1);
    }else{
        className = qualifiedName;
        package = QByteArray();
    }
}

QByteArray QtJambiAPI::getClassNameJNI(JNIEnv *env, jclass java_class)
{
    Q_ASSERT(java_class);
    //Q_ASSERT(Java::Runtime::Class::isInstanceOf(env, java_class));  // check the java object is right type
    J2CStringBuffer name(env, Java::Runtime::Class::getName(env,java_class));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    QByteArray fullJavaName = name.toByteArray();
    if(Java::Runtime::Class::isSynthetic(env,java_class)){
        jobjectArray interfaces = Java::Runtime::Class::getInterfaces(env, java_class);
        QByteArray strClassName;
        QByteArray strPackage;
        splitClassName(strClassName, strPackage, fullJavaName, '.');
        if(interfaces && env->GetArrayLength(interfaces)>0){
            registerLambdaClass(env, java_class, qPrintable(fullJavaName.replace('.', '/')));
            java_class = jclass( env->GetObjectArrayElement(interfaces, 0) );
            fullJavaName = QtJambiAPI::getClassNameJNI(env, java_class);
            splitClassName(strClassName, strPackage, fullJavaName, '.');
        }
    }
    return fullJavaName.replace('.', '/');
}

QByteArray QtJambiAPI::getObjectClassNameJNI(JNIEnv *env, jobject java_object)
{
    return java_object ? QtJambiAPI::getClassNameJNI(env, env->GetObjectClass(java_object)) : QByteArray{};
}

QString QtJambiAPI::getObjectClassName(JNIEnv *env, jobject java_object)
{
    return java_object ? QtJambiAPI::getClassName(env, env->GetObjectClass(java_object)) : QString{};
}

#ifndef Q_CC_MSVC
// Simplified demangler for the type names of std::type_info::name() (Itanium C++ ABI).
// types is the substitution table: every substitutable component in the order of its completion,
// i.e. names, nested name prefixes, template names and instantiations, cv-qualified types,
// pointers, references and function types (builtin types and substitutions themselves are no candidates).
// S_ refers to the first entry, S<seq-id>_ (base 36) to the entry seq-id+1.
QByteArray analyze_type_name(QByteArray& typeName, QList<QByteArray>& types);
QByteArray analyze_nested_name(QByteArray& typeName, QList<QByteArray>& types);
QByteArrayList analyze_instantiations(QByteArray& typeName, QList<QByteArray>& types);
bool analyze_function(QByteArray& typeName, QList<QByteArray>& types, QByteArray& returnType, QByteArray& arguments);

namespace{
// skips everything up to and including the next 'E' (unsupported part of a name)
void skip_to_end(QByteArray& typeName){
    auto idx = typeName.indexOf('E');
    if(idx<0)
        typeName.clear();
    else
        typeName = typeName.mid(idx+1);
}

// <source-name> ::= <length> <identifier>
QByteArray analyze_source_name(QByteArray& typeName){
    int length = 0;
    int i = 0;
    while(i<typeName.size() && typeName[i]>='0' && typeName[i]<='9'){
        length = length*10 + (typeName[i]-'0');
        ++i;
    }
    QByteArray name = typeName.mid(i, length);
    typeName = typeName.mid(i+length);
    return name;
}

// Consumes a substitution (S_, S<seq-id>_ or a standard abbreviation like Sa) and stores it in result.
// Returns false if typeName does not start with a substitution. St (std:: prefix) is no substitution.
bool analyze_substitution(QByteArray& typeName, const QList<QByteArray>& types, QByteArray& result){
    if(typeName.size()<2 || typeName[0]!='S')
        return false;
    switch(typeName[1]){
    case 'a': result = "std::allocator"; typeName = typeName.mid(2); return true;
    case 'b': result = "std::basic_string"; typeName = typeName.mid(2); return true;
    case 's': result = "std::string"; typeName = typeName.mid(2); return true;
    case 'i': result = "std::istream"; typeName = typeName.mid(2); return true;
    case 'o': result = "std::ostream"; typeName = typeName.mid(2); return true;
    case 'd': result = "std::iostream"; typeName = typeName.mid(2); return true;
    case 't': return false;
    default: break;
    }
    auto idx = typeName.indexOf('_');
    if(idx<1)
        return false;
    QByteArray number = typeName.mid(1, idx-1);
    for(char c : number){
        if(!((c>='0' && c<='9') || (c>='A' && c<='Z')))
            return false;
    }
    typeName = typeName.mid(idx+1);
    qsizetype n = 0;
    if(!number.isEmpty()){
        bool ok = false;
        n = number.toInt(&ok, 36) + 1;
        if(!ok)
            n = -1;
    }
    result = n>=0 && n<types.size() ? types[n] : QByteArray();
    return true;
}

QByteArray function_type_name(const QByteArray& returnType, const QByteArray& arguments, bool pointer){
    return returnType + (pointer ? "(*)(" : "(") + arguments + ")";
}
}

QByteArray analyze_type_name(QByteArray& typeName, QList<QByteArray>& types){
    if(typeName.isEmpty())
        return typeName;
    QByteArray result;
    switch(typeName[0]){
    case 'P':
        typeName = typeName.mid(1);
        if(typeName.startsWith('F')){
            QByteArray returnType, arguments;
            if(!analyze_function(typeName, types, returnType, arguments))
                return typeName;
            // the function type is a candidate before the pointer to it
            types << function_type_name(returnType, arguments, false);
            result = function_type_name(returnType, arguments, true);
        }else{
            result = analyze_type_name(typeName, types) + "*";
        }
        types << result;
        return result;
    case 'R':
        typeName = typeName.mid(1);
        result = analyze_type_name(typeName, types) + "&";
        types << result;
        return result;
    case 'O':
        typeName = typeName.mid(1);
        result = analyze_type_name(typeName, types) + "&&";
        types << result;
        return result;
    case 'K':
        typeName = typeName.mid(1);
        result = analyze_type_name(typeName, types) + " const";
        types << result;
        return result;
    case 'F':{
            QByteArray returnType, arguments;
            if(!analyze_function(typeName, types, returnType, arguments))
                return typeName;
            result = function_type_name(returnType, arguments, false);
            types << result;
            return result;
        }
    case 'N':
        result = analyze_nested_name(typeName, types);
        return result;
    case 'S':
        if(typeName.startsWith("St")){
            typeName = typeName.mid(2);
            if(typeName.startsWith("3__1"))
                typeName = typeName.mid(4);
            if(typeName.isEmpty() || typeName[0]<'1' || typeName[0]>'9')
                return typeName;
            result = "std::" + analyze_source_name(typeName);
            types << result;
        }else if(analyze_substitution(typeName, types, result)){
            // a substitution is no new candidate, but its template instantiation is
            if(!typeName.isEmpty() && typeName[0]=='I'){
                QByteArrayList instantiations = analyze_instantiations(typeName, types);
                if(!instantiations.isEmpty()){
                    result += "<" + instantiations.join(",") + ">";
                    types << result;
                }
            }
            return result;
        }else{
            return typeName;
        }
        break;
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
        result = analyze_source_name(typeName);
        types << result;
        break;
    // builtin types are no substitution candidates
    case 'b': typeName = typeName.mid(1); return "bool";
    case 'a': typeName = typeName.mid(1); return "signed char";
    case 'c': typeName = typeName.mid(1); return "char";
    case 'h': typeName = typeName.mid(1); return "unsigned char";
    case 'w': typeName = typeName.mid(1); return "wchar_t";
    case 'f': typeName = typeName.mid(1); return "float";
    case 'd': typeName = typeName.mid(1); return "double";
    case 'e': typeName = typeName.mid(1); return "long double";
    case 'i': typeName = typeName.mid(1); return "int";
    case 'j': typeName = typeName.mid(1); return "unsigned int";
    case 'l': typeName = typeName.mid(1); return "long";
    case 'm': typeName = typeName.mid(1); return "unsigned long";
    case 'x': typeName = typeName.mid(1); return "long long";
    case 'y': typeName = typeName.mid(1); return "unsigned long long";
    case 's': typeName = typeName.mid(1); return "short";
    case 't': typeName = typeName.mid(1); return "unsigned short";
    case 'v': typeName = typeName.mid(1); return "void";
    default:
        return typeName;
    }
    // unscoped template: the template name is a candidate (added above), then its instantiation
    if(!typeName.isEmpty() && typeName[0]=='I'){
        QByteArrayList instantiations = analyze_instantiations(typeName, types);
        if(!instantiations.isEmpty()){
            result += "<" + instantiations.join(",") + ">";
            types << result;
        }
    }
    return result;
}

// <function-type> ::= F <return type> <parameter types> E
bool analyze_function(QByteArray& typeName, QList<QByteArray>& types, QByteArray& returnType, QByteArray& arguments){
    QByteArrayList funtypes;
    typeName = typeName.mid(1);//F
    while(!typeName.isEmpty()){
        if(typeName[0]=='E'){
            typeName = typeName.mid(1);
            break;
        }else{
            auto size1 = typeName.size();
            funtypes << analyze_type_name(typeName, types);
            auto size2 = typeName.size();
            if(size1==size2)
                skip_to_end(typeName);
        }
    }
    if(funtypes.isEmpty())
        return false;
    returnType = funtypes.takeFirst();
    if(funtypes.size()>1 || (funtypes.size()==1 && funtypes[0]!="void"))
        arguments = funtypes.join(",");
    else
        arguments.clear();
    return true;
}

// <nested-name> ::= N <prefix> <unqualified-name> E; every prefix is a candidate
QByteArray analyze_nested_name(QByteArray& typeName, QList<QByteArray>& types){
    QByteArray prefix;
    typeName = typeName.mid(1);//N
    // cv-qualifiers of member functions
    while(!typeName.isEmpty() && (typeName[0]=='K' || typeName[0]=='V' || typeName[0]=='r'))
        typeName = typeName.mid(1);
    while(!typeName.isEmpty()){
        char c = typeName[0];
        if(c=='E'){
            typeName = typeName.mid(1);
            break;
        }else if(c=='I'){
            QByteArrayList instantiations = analyze_instantiations(typeName, types);
            prefix += "<" + instantiations.join(",") + ">";
            types << prefix;
        }else if(c>='1' && c<='9'){
            QByteArray name = analyze_source_name(typeName);
            prefix = prefix.isEmpty() ? name : prefix + "::" + name;
            types << prefix;
        }else if(typeName.startsWith("St")){
            // std:: itself is no candidate
            typeName = typeName.mid(2);
            prefix = "std";
            if(typeName.startsWith("3__1")){
                // libc++'s inline namespace std::__1 is a candidate but it is not displayed
                typeName = typeName.mid(4);
                types << prefix;
            }
        }else if(c=='S' && analyze_substitution(typeName, types, prefix)){
        }else{
            skip_to_end(typeName);
            break;
        }
    }
    return prefix;
}

QByteArrayList analyze_instantiations(QByteArray& typeName, QList<QByteArray>& types){
    QByteArrayList result;
    typeName = typeName.mid(1);//I
    while(!typeName.isEmpty()){
        if(typeName[0]=='I'){
            typeName = typeName.mid(1);
            result << "jlong";
        }else if(typeName[0]=='E'){
            typeName = typeName.mid(1);
            break;
        }else{
            auto size1 = typeName.size();
            result << analyze_type_name(typeName, types);
            auto size2 = typeName.size();
            if(size1==size2){
                auto idx = typeName.indexOf('E');
                if(idx<0)
                    typeName.clear();
                else
                    typeName = typeName.mid(idx+1);
            }
        }
    }
    return result;
}
#endif

QByteArray QtJambiAPI::typeName(const std::type_info* typeId){
    if(!typeId)
        return "<unknown>";
    else
        return typeName(*typeId);
}

QByteArray QtJambiAPI::typeName(const std::type_info& typeId){
    QByteArray typeName = typeId.name();
#ifdef Q_CC_MSVC
    typeName = typeName.replace(" (__cdecl*)", "(*)");
    typeName = typeName.replace(" __cdecl(", "(");
    typeName = typeName.replace("class ", "");
    typeName = typeName.replace("struct ", "");
    typeName = typeName.replace("union ", "");
    typeName = typeName.replace("enum ", "");
    typeName = typeName.replace(" & __ptr64", "&");
//    typeName = typeName.replace(" const * __ptr64", "*");
    typeName = typeName.replace(" * __ptr64", "*");
    typeName = typeName.replace("(void)", "()");
    typeName = typeName.replace("__int64", "long long");
#else
    QList<QByteArray> types;
    typeName = analyze_type_name(typeName, types);
#endif
    return typeName;
}

void QtJambiAPI::setJavaOwnershipForTopLevelObject(JNIEnv *env, QObject* qobject)
{
    if(qobject && !qobject->parent() && !isQmlJavaScriptOwnership(qobject)){
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qobject)){
            link->setJavaOwnership(env);
        }
    }
}

void QtJambiAPI::setDefaultOwnershipForTopLevelObject(JNIEnv *env, QObject* qobject)
{
    if(qobject && !qobject->parent() && !isQmlJavaScriptOwnership(qobject)){
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qobject)){
            link->setDefaultOwnership(env);
        }
    }
}

void QtJambiAPI::setCppOwnershipForTopLevelObject(JNIEnv *env, QObject* qobject)
{
    if(qobject && !qobject->parent()){
        if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(qobject)){
            link->setCppOwnership(env);
        }
    }
}

void QtJambiAPI::setJavaOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        if(link->isQObject()){
            if(link->qobject() && !link->qobject()->parent() && !isQmlJavaScriptOwnership(link->qobject())){
                link->setJavaOwnership(env);
            }
        }else{
            link->setJavaOwnership(env);
        }
    }
}

void QtJambiAPI::setDefaultOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        link->setDefaultOwnership(env);
    }
}

void QtJambiAPI::setCppOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        link->setCppOwnership(env);
    }
}

bool QtJambiAPI::isSplitOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        return link->ownership()==QtJambiLink::Ownership::Split;
    }
    return false;
}

bool QtJambiAPI::isJavaOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        return link->ownership()==QtJambiLink::Ownership::Java;
    }
    return false;
}

bool QtJambiAPI::isCppOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        return link->ownership()==QtJambiLink::Ownership::Cpp;
    }
    return false;
}

bool QtJambiAPI::isSplitOwnership(QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        return link->ownership()==QtJambiLink::Ownership::Split;
    }
    return false;
}

bool QtJambiAPI::isJavaOwnership(QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        return link->ownership()==QtJambiLink::Ownership::Java;
    }
    return false;
}

bool QtJambiAPI::isCppOwnership(QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        return link->ownership()==QtJambiLink::Ownership::Cpp;
    }
    return false;
}

bool QtJambiAPI::isSplitOwnership(const QObject* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(object)){
        return link->ownership()==QtJambiLink::Ownership::Split;
    }
    return false;
}

bool QtJambiAPI::isJavaOwnership(const QObject* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(object)){
        return link->ownership()==QtJambiLink::Ownership::Java;
    }
    return false;
}

bool QtJambiAPI::isCppOwnership(const QObject* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(object)){
        return link->ownership()==QtJambiLink::Ownership::Cpp;
    }
    return false;
}

bool QtJambiAPI::isSplitOwnership(const void* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(object))
        return link->ownership()==QtJambiLink::Ownership::Split;
    return false;
}

bool QtJambiAPI::isJavaOwnership(const void* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(object))
        return link->ownership()==QtJambiLink::Ownership::Java;
    return false;
}

bool QtJambiAPI::isCppOwnership(const void* object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(object))
        return link->ownership()==QtJambiLink::Ownership::Cpp;
    return false;
}

void QtJambiAPI::setCppOwnershipAndInvalidate(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        link->setCppOwnership(env);
        if(!link->isShell() && !link->isQObject()){
            link->invalidate(env);
        }
    }
}

void QtJambiAPI::setJavaOwnership(JNIEnv *env, QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        if(link->isQObject()){
            if(link->qobject() && !link->qobject()->parent()){
                link->setJavaOwnership(env);
            }
        }else{
            link->setJavaOwnership(env);
        }
    }
}

void QtJambiAPI::setDefaultOwnership(JNIEnv *env, QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        link->setDefaultOwnership(env);
    }
}

void QtJambiAPI::setCppOwnership(JNIEnv *env, QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        link->setCppOwnership(env);
    }
}

void QtJambiAPI::changeSplitToCppOwnership(JNIEnv *env, QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        if(link->ownership()==QtJambiLink::Ownership::Split)
            link->setCppOwnership(env);
    }
}

void QtJambiAPI::changeSplitToCppOwnership(JNIEnv *env, jobject object)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaInterface(env, object)){
        if(link->ownership()==QtJambiLink::Ownership::Split)
            link->setCppOwnership(env);
    }
}

void QtJambiAPI::setCppOwnershipAndInvalidate(JNIEnv *env, QtJambiNativeID objectId)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(objectId)){
        link->setCppOwnership(env);
        if(!link->isShell() && !link->isQObject()){
            link->invalidate(env);
        }
    }
}

void QtJambiAPI::registerNonShellDeletion(void* ptr)
{
    for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(ptr)){
        if(link && !link->isQObject() && !link->isShell()){
            if(JniEnvironment env = link->isQThread() ? JniEnvironment{300} : DefaultJniEnvironment{300}){
                QTJAMBI_TRY{
                    link->invalidate(env);
                }QTJAMBI_CATCH(const JavaException& exn){
                    exn.report(env);
                }QTJAMBI_TRY_END
            }else{
                link->invalidate(nullptr);
            }
        }
    }
}

QtJambiNativeID QtJambiAPI::javaObjectToNativeId(JNIEnv *env, jobject object){
    return QtJambiNativeID(Java::QtJambi::NativeUtility::nativeId(env, object));
}

QtJambiNativeID QtJambiAPI::javaInterfaceToNativeId(JNIEnv *env, jobject object){
    return QtJambiNativeID(Java::QtJambi::NativeUtility::nativeIdInterface(env, object));
}

void *QtJambiAPI::fromNativeId(QtJambiNativeID nativeId)
{
    if(!nativeId)
        return nullptr;
    QtJambiLink * link = reinterpret_cast<QtJambiLink *>(nativeId);
    QtJambiAPI::checkDanglingPointer(nullptr, link);
    return link->pointer();
}

void *QtJambiAPI::fromNativeId(QtJambiNativeID nativeId, const std::type_info& typeId)
{
    if(!nativeId)
        return nullptr;
    QtJambiLink * link = reinterpret_cast<QtJambiLink *>(nativeId);
    QtJambiAPI::checkDanglingPointer(nullptr, link);
    // if(Q_UNLIKELY(link->containerAccess() && link->containerAccess()->isSequentialConstIterator())){
    //     AbstractSequentialConstIteratorAccess* access = static_cast<AbstractSequentialConstIteratorAccess*>(link->containerAccess());
    //     return access->asIterator(link->pointer());
    // }
    void* ptr = link->typedPointer(typeId);
    Q_ASSERT(!link->fastPointer() || link->fastPointer()==ptr);
    return ptr;
}

uint QtJambiAPI::getJavaObjectIdentity(JNIEnv *env, jobject object){
    return uint(Java::Runtime::System::identityHashCode(env, object));
}

uint QtJambiAPI::getJavaObjectHashCode(JNIEnv *env, jobject object){
    return uint(Java::Runtime::Object::hashCode(env, object));
}

bool enabledDanglingPointerCheck(JNIEnv * env){
    static ResettableBoolFlag b(env, "io.qt.enable-dangling-pointer-check");
    return b;
}

#if (defined(Q_OS_LINUX) || defined(Q_OS_MACOS) || defined(Q_OS_FREEBSD) || defined(Q_OS_NETBSD) || defined(Q_OS_OPENBSD) || defined(Q_OS_SOLARIS)) && !defined(Q_OS_ANDROID) //&& !defined(Q_PROCESSOR_ARM)
#define DO_TYPECHECK_BY_CATCHING_SIGNAL
#include <signal.h>
#include <csetjmp>
#endif

const std::type_info* checkedGetTypeInfo(TypeInfoSupplier typeInfoSupplier, const void* ptr){
    Q_ASSERT(typeInfoSupplier);
#if defined(DO_TYPECHECK_BY_CATCHING_SIGNAL)
    struct SigData{
        struct sigaction sa_old;
        bool isRegistered = false;
        bool isSigSegv = false;
        sigjmp_buf jump_env;
    };
    static thread_local SigData sigData;
    struct sigaction sa;
    struct sigaction &sa_old = sigData.sa_old;
    memset(&sa, 0, sizeof(sa));
    memset(&sa_old, 0, sizeof(sa_old));
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_NODEFER | SA_SIGINFO;
    sa.sa_sigaction = [](int, siginfo_t *, void *){
        sigData.isSigSegv = true;
        if(sigData.isRegistered)
            sigaction(SIGSEGV, &sigData.sa_old, nullptr);
        sigData.isRegistered = false;
        siglongjmp(sigData.jump_env, 1);
        //throw std::bad_typeid();
    };
    sigData.isSigSegv = false;
    sigData.isRegistered = sigaction(SIGSEGV, &sa, &sa_old)==0;
    try{
        const std::type_info* typeId{nullptr};
        if(sigData.isRegistered){
            auto sc = qScopeGuard([](){
                if(sigData.isRegistered)
                    sigaction(SIGSEGV, &sigData.sa_old, nullptr);
            });
            if (sigsetjmp(sigData.jump_env, 1) == 0) {
                typeId = typeInfoSupplier(ptr);
            }
        }else{
            if (sigsetjmp(sigData.jump_env, 1) == 0) {
                typeId = typeInfoSupplier(ptr);
            }
        }
        if(typeId){
            const char* typeName = typeId->name();
            if(typeName && std::strlen(typeName)>1){
                switch(typeName[0]){
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    break;
                case 'N':
                    switch(typeName[1]){
                    case '1':
                    case '2':
                    case '3':
                    case '4':
                    case '5':
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                        break;
                    default: // not valid name of class
                        return nullptr;
                    }
                    break;
                default: // not valid name of class
                    return nullptr;
                }
            }
        }
        if(sigData.isSigSegv)
            return nullptr;
        return typeId;
    }catch(const std::bad_typeid&){
        return nullptr;
    }catch(...){
        return nullptr;
    }
#else
    try{
        const std::type_info* typeId = typeInfoSupplier(ptr);
#if !defined(Q_CC_MSVC)
        if(typeId){
            const char* typeName = typeId->name();
            if(typeName && std::strlen(typeName)>1){
                switch(typeName[0]){
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    break;
                case 'N':
                    switch(typeName[1]){
                    case '1':
                    case '2':
                    case '3':
                    case '4':
                    case '5':
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                        break;
                    default: // not valid name of class
                        return nullptr;
                    }
                    break;
                default: // not valid name of class
                    return nullptr;
                }
            }
        }
#endif
        return typeId;
    }catch(...){
        return nullptr;
    }
#endif
}

const std::type_info* tryGetTypeInfo(TypeInfoSupplier typeInfoSupplier, const void* ptr){
    Q_ASSERT(typeInfoSupplier);
#if defined(DO_TYPECHECK_BY_CATCHING_SIGNAL)
    if(enabledDanglingPointerCheck()){
        return checkedGetTypeInfo(typeInfoSupplier, ptr);
    }
#endif
    try{
        const std::type_info* typeId = typeInfoSupplier(ptr);
#if !defined(Q_CC_MSVC)
        if(typeId && enabledDanglingPointerCheck()){
            const char* typeName = typeId->name();
            if(typeName && std::strlen(typeName)>1){
                switch(typeName[0]){
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                case '8':
                case '9':
                    break;
                case 'N':
                    switch(typeName[1]){
                    case '1':
                    case '2':
                    case '3':
                    case '4':
                    case '5':
                    case '6':
                    case '7':
                    case '8':
                    case '9':
                        break;
                    default: // not valid name of class
                        return nullptr;
                    }
                    break;
                default: // not valid name of class
                    return nullptr;
                }
            }
        }
#endif
        return typeId;
    }catch(...){
        return nullptr;
    }
}

void QtJambiAPI::checkDanglingPointer(JNIEnv *env, const void* ptr, const std::type_info& typeId, TypeInfoSupplier typeInfoSupplier){
    if(enabledDanglingPointerCheck() && ptr && typeInfoSupplier){
        const std::type_info* _typeId = nullptr;
        _typeId = checkedGetTypeInfo(typeInfoSupplier, ptr);
        if(!_typeId){
            QLatin1String java_type(getJavaName(typeId));
            QString msg = QStringLiteral("Dangling pointer to object of type %1");
            if(!java_type.isEmpty()){
                msg = msg.arg(QString(java_type).replace(u'/', u'.').replace(u'$', u'.'));
            }else{
                QLatin1String qt_type(getQtName(typeId));
                if(!qt_type.isEmpty()){
                    msg = msg.arg(qt_type);
                }else{
                    msg = msg.arg(QLatin1String(QtJambiAPI::typeName(typeId)));
                }
            }
            if(env){
                JavaException::raise<Java::QtJambi::QDanglingPointerException>(env, msg QTJAMBI_STACKTRACEINFO );
            }else if(JniEnvironment _env{16}){
                JavaException::raise<Java::QtJambi::QDanglingPointerException>(_env, msg QTJAMBI_STACKTRACEINFO );
            }
        }
    }
}

void QtJambiAPI::checkNullPointer(JNIEnv *env, const void* ptr, const std::type_info& typeId){
    if(!ptr){
        QLatin1String java_type(getJavaName(typeId));
        QString msg = QLatin1String("Function call on incomplete object of type: %1");
        if(!java_type.isEmpty()){
            msg = msg.arg(QString(QLatin1String(java_type)).replace(QLatin1Char('/'), QLatin1Char('.')).replace(QLatin1Char('$'), QLatin1Char('.')));
        }else{
            QLatin1String qt_type(getQtName(typeId));
            if(!qt_type.isEmpty()){
                msg = msg.arg(qt_type);
            }else{
                msg = msg.arg(QLatin1String(QtJambiAPI::typeName(typeId)));
            }
        }
        JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, msg QTJAMBI_STACKTRACEINFO );
    }
}

void QtJambiAPI::checkNullPointer(JNIEnv *env, const void* ptr, const std::type_info& typeId, TypeInfoSupplier typeInfoSupplier){
    checkNullPointer(env, ptr, typeId);
    checkDanglingPointer(env, ptr, typeId, typeInfoSupplier);
}

// array helpers...

jobjectArray QtJambiAPI::createObjectArray(JNIEnv *env, const std::type_info& componentType, jsize size){
    jclass arrayElementType = JavaAPI::resolveClass(env, getJavaInterfaceName(componentType));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    if(Java::Runtime::Class::isPrimitive(env, arrayElementType)){
        if(Java::Runtime::Integer::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Integer::getClass(env);
        else if(Java::Runtime::Short::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Short::getClass(env);
        else if(Java::Runtime::Byte::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Byte::getClass(env);
        else if(Java::Runtime::Long::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Long::getClass(env);
        else if(Java::Runtime::Float::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Float::getClass(env);
        else if(Java::Runtime::Double::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Double::getClass(env);
        else if(Java::Runtime::Character::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Character::getClass(env);
        else if(Java::Runtime::Boolean::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Boolean::getClass(env);
        else if(Java::Runtime::Void::isPrimitiveType(env, arrayElementType))
            arrayElementType = Java::Runtime::Void::getClass(env);
    }
    jobjectArray array = env->NewObjectArray(jsize(size), arrayElementType, nullptr);
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    return array;
}

jintArray QtJambiAPI::toJIntArray(JNIEnv *__jni_env, const jint* in, jsize length) {
    jintArray out = __jni_env->NewIntArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetIntArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jshortArray QtJambiAPI::toJShortArray(JNIEnv *__jni_env, const jshort* in, jsize length) {
    jshortArray out = __jni_env->NewShortArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetShortArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jbyteArray QtJambiAPI::toJByteArray(JNIEnv *__jni_env, const jbyte* in, jsize length) {
    jbyteArray out = __jni_env->NewByteArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetByteArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jlongArray QtJambiAPI::toJLongArray(JNIEnv *__jni_env, const jlong* in, jsize length) {
    jlongArray out = __jni_env->NewLongArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetLongArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jfloatArray QtJambiAPI::toJFloatArray(JNIEnv *__jni_env, const jfloat* in, jsize length) {
    jfloatArray out = __jni_env->NewFloatArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetFloatArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jdoubleArray QtJambiAPI::toJDoubleArray(JNIEnv *__jni_env, const jdouble* in, jsize length) {
    jdoubleArray out = __jni_env->NewDoubleArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetDoubleArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jcharArray QtJambiAPI::toJCharArray(JNIEnv *__jni_env, const jchar* in, jsize length) {
    jcharArray out = __jni_env->NewCharArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetCharArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

jbooleanArray QtJambiAPI::toJBooleanArray(JNIEnv *__jni_env, const jboolean* in, jsize length) {
    jbooleanArray out = __jni_env->NewBooleanArray(in ? length : 0);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    if(in)__jni_env->SetBooleanArrayRegion(out, 0, length, in);
    JavaException::check(__jni_env QTJAMBI_STACKTRACEINFO );
    return out;
}

bool QtJambiAPI::isValidArray(JNIEnv *env, jobject object, const std::type_info& typeId){
    if(object){
        jclass arrayClass = env->GetObjectClass(object);
        if(Java::Runtime::Class::isArray(env, arrayClass)){
            jclass componentType = Java::Runtime::Class::getComponentType(env, arrayClass);
            const char* javaName = getJavaInterfaceName(typeId);
            if(jclass contentType = JavaAPI::resolveClass(env, javaName)){
                if(env->IsAssignableFrom(componentType, contentType)){
                    return true;
                }else if(Java::Runtime::List::isSameClass(env, contentType)
                           || Java::Runtime::Queue::isSameClass(env, contentType)
                           || Java::Runtime::Deque::isSameClass(env, contentType)
                           || Java::Runtime::Set::isSameClass(env, contentType)){
                    if(env->IsAssignableFrom(componentType, Java::Runtime::Collection::getClass(env)))
                        return true;
                    javaName = getJavaName(typeId);
                    contentType = JavaAPI::resolveClass(env, javaName);
                    return contentType && env->IsAssignableFrom(componentType, contentType);
                }else if(Java::Runtime::NavigableMap::isSameClass(env, contentType)){
                    if(env->IsAssignableFrom(componentType, Java::Runtime::Map::getClass(env)))
                        return true;
                    javaName = getJavaName(typeId);
                    contentType = JavaAPI::resolveClass(env, javaName);
                    return contentType && env->IsAssignableFrom(componentType, contentType);
                }else if(Java::Runtime::Map::isSameClass(env, contentType)){
                    javaName = getJavaName(typeId);
                    contentType = JavaAPI::resolveClass(env, javaName);
                    return contentType && env->IsAssignableFrom(componentType, contentType);
                }else if(typeid_equals(typeId, typeid(QString))){
                    return env->IsAssignableFrom(componentType, Java::Runtime::CharSequence::getClass(env))
                        || env->IsAssignableFrom(componentType, Java::QtCore::QString::getClass(env));
                }
            }
        }
    }
    return false;
}

jobjectArray QtJambiAPI::toJObjectArray(JNIEnv *env, const std::type_info& typeInfo, const void* iterable, jsize length, std::function<jobject(JNIEnv *,const void*,jsize)> convertFunction) {
    jclass elementClass = JavaAPI::resolveClass(env, getJavaInterfaceName(typeInfo));
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    if(!elementClass){
        elementClass = Java::Runtime::Object::getClass(env);
    }

    Q_ASSERT(elementClass);
    jobjectArray out = nullptr;
    if(length>=0){
        out = env->NewObjectArray(length, elementClass, nullptr);
        JavaException::check(env QTJAMBI_STACKTRACEINFO );
        for (jsize i = 0; i < length; ++i) {
            env->SetObjectArrayElement(out, i, convertFunction(env, iterable, i));
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }
    }
    return out;
}

jobjectArray QtJambiAPI::createObjectArray(JNIEnv *env, const char* componentClass, jsize size){
    jclass arrayElementType = JavaAPI::resolveClass(env, componentClass);
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    Q_ASSERT(arrayElementType);
    jobjectArray array = env->NewObjectArray(jsize(size), arrayElementType, nullptr);
    JavaException::check(env QTJAMBI_STACKTRACEINFO );
    return array;
}

// Java container helpers...

jobject QtJambiAPI::newQPair(JNIEnv *env, jobject first, jobject second) {
    return Java::QtCore::QPair::newInstance(env, first, second);
}

jobject QtJambiAPI::getQPairFirst(JNIEnv *env, jobject pair) {
    return Java::QtCore::QPair::first(env, pair);
}

jobject QtJambiAPI::getQPairSecond(JNIEnv *env, jobject pair) {
    return Java::QtCore::QPair::second(env, pair);
}

jobject QtJambiAPI::newJavaHashSet(JNIEnv *env) {
    return Java::Runtime::HashSet::newInstance(env);
}

jobject QtJambiAPI::newJavaHashMap(JNIEnv *env, int size) {
    return Java::Runtime::HashMap::newInstance(env, size);
}

jobject QtJambiAPI::newJavaTreeMap(JNIEnv *env) {
    return Java::Runtime::TreeMap::newInstance(env);
}

void QtJambiAPI::putJavaMap(JNIEnv *env, jobject map, jobject key, jobject val)
{
    (void)Java::Runtime::Map::put(env, map, key, val);
}

void QtJambiAPI::putJavaMultiMap(JNIEnv *env, jobject map, jobject key, jobject val)
{
    Java::QtJambi::AbstractMultiAssociativeContainer::putMultiMap(env, map, key, val);
}

void QtJambiAPI::clearJavaMap(JNIEnv *env, jobject map)
{
    Java::Runtime::Map::clear(env, map);
}

jobject QtJambiAPI::entrySetIteratorOfJavaMap(JNIEnv *env, jobject map)
{
    jobject set = Java::Runtime::Map::entrySet(env,map);
    return Java::Runtime::Iterable::iterator(env,set);
}

jobject QtJambiAPI::keyOfJavaMapEntry(JNIEnv *env, jobject entry)
{
    return Java::Runtime::Map$Entry::getKey(env, entry);
}

jobject QtJambiAPI::valueOfJavaMapEntry(JNIEnv *env, jobject entry)
{
    return Java::Runtime::Map$Entry::getValue(env,entry);
}

jobject QtJambiAPI::findObject(JNIEnv *env, const void * pointer)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(pointer))
        return link->getJavaObjectLocalRef(env);
    return nullptr;
}

jobject QtJambiAPI::findObject(JNIEnv *env, const void * pointer, const std::type_info& typeId)
{
    if(typeid_equals(typeId, typeid(QString))){
        for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(pointer)){
            if(link){
                jobject o = link->getJavaObjectLocalRef(env);
                if(Java::QtCore::QString::isInstanceOf(env, o)){
                    return o;
                }
            }
        }
    }else if(typeid_equals(typeId, typeid(QVariant))){
        for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(pointer)){
            if(link){
                jobject o = link->getJavaObjectLocalRef(env);
                if(Java::QtCore::QVariant::isInstanceOf(env, o)){
                    return o;
                }
            }
        }
    }else if(QtJambiTypeEntryPtr typeEntry = QtJambiTypeEntry::getTypeEntry(env, typeId)){
        for(const QSharedPointer<QtJambiLink>& link : QtJambiLink::findLinksForPointer(pointer)){
            if(link){
                jobject o = link->getJavaObjectLocalRef(env);
                if(env->IsInstanceOf(o, typeEntry->javaClass())){
                    return o;
                }
            }
        }
    }
    return nullptr;
}

jobject QtJambiAPI::findObject(JNIEnv *env, const QObject* pointer)
{
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(pointer)){
        return link->getJavaObjectLocalRef(env);
    }
    return nullptr;
}

jobject QtJambiPrivate::findFunctionPointerObject(JNIEnv *env, const void * pointer, const std::type_info& typeId){
    if(FunctionalResolver resolver = registeredFunctionalResolver(typeId)){
        bool success = false;
        return resolver(env, &pointer, &success);
    }else{
        return QtJambiAPI::findObject(env, pointer);
    }
}

jobject QtJambiAPI::newJavaArrayList(JNIEnv *env, int size) {
    return Java::Runtime::ArrayList::newInstance(env, size);
}

void QtJambiAPI::addToJavaCollection(JNIEnv *env, jobject list, jobject obj) {
    Java::Runtime::Collection::add(env, list, obj);
}

void QtJambiAPI::addAllToJavaCollection(JNIEnv *env, jobject list, jobject obj) {
    Java::Runtime::Collection::addAll(env, list, obj);
}

void QtJambiAPI::setAtJavaList(JNIEnv *env, jobject list, int index, jobject obj){
    Java::Runtime::List::set(env, list, index, obj);
}

jobject QtJambiAPI::getAtJavaList(JNIEnv *env, jobject list, int index){
    return Java::Runtime::List::get(env, list, index);
}

void QtJambiAPI::clearJavaCollection(JNIEnv *env, jobject collection)
{
    Java::Runtime::Collection::clear(env,collection);
}

int QtJambiAPI::sizeOfJavaCollection(JNIEnv *env, jobject col)
{
    return int(Java::Runtime::Collection::size(env, col));
}

jobject QtJambiAPI::iteratorOfJavaIterable(JNIEnv *env, jobject col)
{
    return Java::Runtime::Iterable::iterator(env, col);
}

jobject QtJambiAPI::nextOfJavaIterator(JNIEnv *env, jobject col)
{
    return Java::Runtime::Iterator::next(env, col);
}

bool QtJambiAPI::hasJavaIteratorNext(JNIEnv *env, jobject col)
{
    return Java::Runtime::Iterator::hasNext(env, col);
}

jobject QtJambiAPI::newJavaOptional(JNIEnv *env, bool hasValue, jobject object){
    if(hasValue){
        return Java::Runtime::Optional::ofNullable(env, object);
    }else{
        return Java::Runtime::Optional::empty(env);
    }
}

jobject QtJambiAPI::newJavaOptionalInt(JNIEnv *env, bool hasValue, jint value){
    if(hasValue){
        return Java::Runtime::OptionalInt::of(env, value);
    }else{
        return Java::Runtime::OptionalInt::empty(env);
    }
}

jobject QtJambiAPI::newJavaOptionalLong(JNIEnv *env, bool hasValue, jlong value){
    if(hasValue){
        return Java::Runtime::OptionalLong::of(env, value);
    }else{
        return Java::Runtime::OptionalLong::empty(env);
    }
}

jobject QtJambiAPI::newJavaOptionalDouble(JNIEnv *env, bool hasValue, jdouble value){
    if(hasValue){
        return Java::Runtime::OptionalDouble::of(env, value);
    }else{
        return Java::Runtime::OptionalDouble::empty(env);
    }
}

jobject QtJambiAPI::readJavaOptional(JNIEnv *env, jobject object, bool& isPresent){
    if((isPresent = object && Java::Runtime::Optional::isPresent(env, object))){
        Java::Runtime::Optional::get(env, object);
    }
    return nullptr;
}

jint QtJambiAPI::readJavaOptionalInt(JNIEnv *env, jobject object, bool& isPresent){
    if((isPresent = object && Java::Runtime::OptionalInt::isPresent(env, object))){
        Java::Runtime::OptionalInt::getAsInt(env, object);
    }
    return 0;
}

jlong QtJambiAPI::readJavaOptionalLong(JNIEnv *env, jobject object, bool& isPresent){
    if((isPresent = object && Java::Runtime::OptionalLong::isPresent(env, object))){
        Java::Runtime::OptionalLong::getAsLong(env, object);
    }
    return 0;
}

jdouble QtJambiAPI::readJavaOptionalDouble(JNIEnv *env, jobject object, bool& isPresent){
    if((isPresent = object && Java::Runtime::OptionalDouble::isPresent(env, object))){
        Java::Runtime::OptionalDouble::getAsDouble(env, object);
    }
    return 0;
}

// Boxing functions


jint QtJambiAPI::fromJavaIntegerObject(JNIEnv *env, jobject int_object)
{
    return int_object ? Java::Runtime::Number::intValue(env, int_object) : 0;
}

jobject QtJambiAPI::toJavaIntegerObject(JNIEnv *env, jint int_value)
{
    return Java::Runtime::Integer::valueOf(env, int_value);
}

jobject QtJambiAPI::toJavaDoubleObject(JNIEnv *env, jdouble double_value) {
    return Java::Runtime::Double::valueOf(env, double_value);
}


jdouble QtJambiAPI::fromJavaDoubleObject(JNIEnv *env, jobject double_object) {
    return double_object ? Java::Runtime::Number::doubleValue(env, double_object) : 0;
}

jobject QtJambiAPI::toJavaBooleanObject(JNIEnv *env, jboolean bool_value)
{
    return Java::Runtime::Boolean::valueOf(env, bool_value);
}

bool QtJambiAPI::fromJavaBooleanObject(JNIEnv *env, jobject bool_object)
{
    return bool_object && Java::Runtime::Boolean::booleanValue(env, bool_object);
}

jlong QtJambiAPI::fromJavaLongObject(JNIEnv *env, jobject long_object)
{
    return long_object ? Java::Runtime::Number::longValue(env, long_object) : 0;
}

jobject QtJambiAPI::toJavaLongObject(JNIEnv *env, jlong long_value)
{
    return Java::Runtime::Long::valueOf(env,long_value);
}

jobject QtJambiAPI::toJavaShortObject(JNIEnv *env, jshort short_value)
{
    return Java::Runtime::Short::valueOf(env, short_value);
}

jobject QtJambiAPI::toJavaFloatObject(JNIEnv *env, jfloat float_value)
{
    return Java::Runtime::Float::valueOf(env, double(float_value));
}

jobject QtJambiAPI::toJavaByteObject(JNIEnv *env, jbyte byte_value)
{
    return Java::Runtime::Byte::valueOf(env, byte_value);
}


jchar QtJambiAPI::fromJavaCharacterObject(JNIEnv *env, jobject char_object)
{
    return char_object ? Java::Runtime::Character::charValue(env, char_object) : 0;
}

jobject QtJambiAPI::toJavaCharacterObject(JNIEnv *env, jchar char_value)
{
    return Java::Runtime::Character::valueOf(env, char_value);
}

jfloat QtJambiAPI::fromJavaFloatObject(JNIEnv *env, jobject float_object)
{
    return float_object ? Java::Runtime::Number::floatValue(env, float_object) : 0;
}

jshort QtJambiAPI::fromJavaShortObject(JNIEnv *env, jobject short_object)
{
    return short_object ? Java::Runtime::Number::shortValue(env, short_object) : 0;
}

jbyte QtJambiAPI::fromJavaByteObject(JNIEnv *env, jobject byte_object)
{
    return byte_object ? Java::Runtime::Number::byteValue(env, byte_object) : 0;
}

jobject QtJambiAPI::convertDuration(JNIEnv *env, std::chrono::nanoseconds t){
    return Java::Runtime::Time::Duration::ofSeconds(env, 0, t.count());
}

jobject QtJambiAPI::convertDuration(JNIEnv *env, std::chrono::seconds t){
    return Java::Runtime::Time::Duration::ofSeconds(env, t.count(), 0);
}

jobject QtJambiAPI::convertDuration(JNIEnv *env, std::chrono::milliseconds t){
    return Java::Runtime::Time::Duration::ofMillis(env, t.count());
}

std::chrono::nanoseconds QtJambiAPI::convertDuration(JNIEnv *env, jobject t, std::chrono::nanoseconds defaultValue){
    if(t){
        if(!Java::Runtime::Time::Duration::isInstanceOf(env, t))
            t = Java::Runtime::Time::Duration::from(env, t);
        std::chrono::nanoseconds nanos{Java::Runtime::Time::Duration::getNano(env, t)};
        std::chrono::seconds seconds{Java::Runtime::Time::Duration::getSeconds(env, t)};
        return std::chrono::duration_cast<std::chrono::nanoseconds>(seconds + nanos);
    }
    return defaultValue;
}

std::chrono::seconds QtJambiAPI::convertDuration(JNIEnv *env, jobject t, std::chrono::seconds defaultValue){
    if(t){
        if(!Java::Runtime::Time::Duration::isInstanceOf(env, t))
            t = Java::Runtime::Time::Duration::from(env, t);
        std::chrono::nanoseconds nanos{Java::Runtime::Time::Duration::getNano(env, t)};
        std::chrono::seconds seconds{Java::Runtime::Time::Duration::getSeconds(env, t)};
        return std::chrono::duration_cast<std::chrono::seconds>(seconds + nanos);
    }
    return defaultValue;
}

std::chrono::milliseconds QtJambiAPI::convertDuration(JNIEnv *env, jobject t, std::chrono::milliseconds defaultValue){
    if(t){
        if(!Java::Runtime::Time::Duration::isInstanceOf(env, t))
            t = Java::Runtime::Time::Duration::from(env, t);
        std::chrono::nanoseconds nanos{Java::Runtime::Time::Duration::getNano(env, t)};
        std::chrono::seconds seconds{Java::Runtime::Time::Duration::getSeconds(env, t)};
        return std::chrono::duration_cast<std::chrono::milliseconds>(seconds + nanos);
    }
    return defaultValue;
}

jobject QtJambiAPI::convertTimePointFromEpoch(JNIEnv *env, std::chrono::nanoseconds t){
    return Java::Runtime::Time::Instant::ofEpochSecond(env, 0, t.count());
}

jobject QtJambiAPI::convertTimePointFromEpoch(JNIEnv *env, std::chrono::seconds t){
    return Java::Runtime::Time::Instant::ofEpochSecond(env, t.count(), 0);
}

jobject QtJambiAPI::convertTimePointFromEpoch(JNIEnv *env, std::chrono::milliseconds t){
    return Java::Runtime::Time::Instant::ofEpochMilli(env, t.count());
}

QPair<std::chrono::seconds, std::chrono::nanoseconds> QtJambiAPI::readDuration(JNIEnv *env, jobject t){
    if(t){
        if(!Java::Runtime::Time::Duration::isInstanceOf(env, t))
            t = Java::Runtime::Time::Duration::from(env, t);
        std::chrono::nanoseconds nanos{Java::Runtime::Time::Duration::getNano(env, t)};
        std::chrono::seconds seconds{Java::Runtime::Time::Duration::getSeconds(env, t)};
        return {seconds, nanos};
    }
    return {std::chrono::seconds::zero(), std::chrono::nanoseconds::zero()};
}

QPair<std::chrono::seconds, std::chrono::nanoseconds> QtJambiAPI::readTimePoint(JNIEnv *env, jobject t){
    if(t){
        if(!Java::Runtime::Time::Instant::isInstanceOf(env, t))
            t = Java::Runtime::Time::Instant::from(env, t);
        std::chrono::nanoseconds nanos{Java::Runtime::Time::Instant::getNano(env, t)};
        std::chrono::seconds seconds{Java::Runtime::Time::Instant::getEpochSecond(env, t)};
        return {seconds, nanos};
    }
    return {std::chrono::seconds::zero(), std::chrono::nanoseconds::zero()};
}

const void* QtJambiAPI::getDefaultValue(const std::type_info& type_info, DefaultValueCreator creator)
{
    size_t uid = unique_id(type_info);
    const void* result{nullptr};
    QtJambiStorage* storage = getQtJambiStorage();
    {
        QReadLocker locker(storage->registryLock());
        result = storage->defaultValueHash().value(uid, nullptr);
    }
    if(!result){
        result = creator();
        QWriteLocker wlocker(storage->registryLock());
        storage->defaultValueHash().insert(uid, result);
    }
    return result;
}

bool QtJambiAPI::isQStringObject(JNIEnv *env, jobject obj){
    return Java::QtCore::QString::isInstanceOf(env, obj);
}

bool QtJambiAPI::isQByteArrayViewObject(JNIEnv *env, jobject obj){
    return Java::QtCore::QByteArrayView::isInstanceOf(env, obj);
}

bool QtJambiAPI::isQByteArrayObject(JNIEnv *env, jobject obj){
    return Java::QtCore::QByteArray::isInstanceOf(env, obj);
}

bool QtJambiAPI::isQVariantObject(JNIEnv *env, jobject obj){
    return Java::QtCore::QVariant::isInstanceOf(env, obj);
}

bool QtJambiAPI::isQCharObject(JNIEnv *env, jobject obj){
    return Java::QtCore::QChar::isInstanceOf(env, obj);
}

#if QT_VERSION >= QT_VERSION_CHECK(6,7,0)
bool QtJambiAPI::isQSpanObject(JNIEnv *env, jobject obj){
    return Java::QtCore::AbstractSpan::isInstanceOf(env, obj);
}

void QtJambiAPI::commitQSpanObject(JNIEnv *env, jobject obj){
    if(obj)
        Java::QtCore::AbstractSpan::commit(env, obj);
}

QPair<void*,jlong> QtJambiAPI::fromQSpanObject(JNIEnv *env, jobject obj, bool isConst, const QMetaType& metaType){
    if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForJavaObject(env, obj)){
        auto containerAccess = link->containerAccess();
        if(containerAccess && containerAccess->isSpan()){
            AbstractSpanAccess* access = static_cast<AbstractSpanAccess*>(containerAccess);
            bool constBreach = false;
            if(!isConst)
                constBreach = access->isConst();
            QtJambiSpan* span = reinterpret_cast<QtJambiSpan*>(link->pointer());
            if(span->size>=0){
                if(compareMetaTypes(metaType, access->elementMetaType()) && !constBreach){
                    return {const_cast<void*>(span->begin), span->size};
                }else{
                    JavaException::raiseIllegalArgumentException(env, QStringLiteral(u"Types mismatch. Expected: QSpan<%1%2>, given: QSpan<%3%4>").arg(isConst ? "const " : "", metaType.name(), access->isConst() ? "const " : "", access->elementMetaType().name()) QTJAMBI_STACKTRACEINFO );
                }
            }
        }else if(!Java::QtCore::AbstractSpan::isInstanceOf(env, obj)){
            JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast object of type %1 to QSpan<%2%3>").arg(getObjectClassName(env, obj).replace('$', '.'), isConst ? "const " : "", metaType.name()) QTJAMBI_STACKTRACEINFO );
        }
    }else{
        JavaException::raise<Java::QtJambi::QNoNativeResourcesException>(env, QStringLiteral(u"Function call on incomplete object of type: QSpan") QTJAMBI_STACKTRACEINFO );
    }
    return {};
}
#endif //QT_VERSION >= QT_VERSION_CHECK(6,7,0)

jstring QtJambiAPI::toJavaString(JNIEnv *env, jobject object)
{
    jstring java_string = nullptr;
    if (object){
        if(Java::Runtime::String::isInstanceOf(env, object)){
            java_string = jstring(object);
        }else if(Java::Runtime::CharSequence::isInstanceOf(env, object)){
            java_string = Java::Runtime::Object::toString(env, object);
            JavaException::check(env QTJAMBI_STACKTRACEINFO );
        }else{
            JavaException::raiseIllegalArgumentException(env, QStringLiteral("Cannot cast object of type %1 to String").arg(getObjectClassName(env, object).replace('$', '.')) QTJAMBI_STACKTRACEINFO );
        }
    }
    return java_string;
}

bool QtJambiAPI::enumValue(JNIEnv *env, jobject java_object, void* ptr, size_t size)
{
    switch(size){
    case sizeof(qint8):
        if(Java::Runtime::Number::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = QtJambiAPI::fromJavaByteObject(env, java_object);
        }else if(Java::QtJambi::QFlags::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::QtJambi::QFlags::toInt(env, java_object));
        }else if(Java::QtJambi::QtEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::QtJambi::QtEnumerator::value(env,java_object));
        }else if(Java::QtJambi::QtByteEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::QtJambi::QtByteEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtShortEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::QtJambi::QtShortEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtLongEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::QtJambi::QtLongEnumerator::value(env, java_object));
        }else if(Java::Runtime::Enum::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint8*>(ptr) = qint8(Java::Runtime::Enum::ordinal(env, java_object));
        }else{
            *reinterpret_cast<qint8*>(ptr) = 0;
            return false;
        }
        return true;
    case sizeof(qint16):
        if(Java::Runtime::Number::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = QtJambiAPI::fromJavaByteObject(env, java_object);
        }else if(Java::QtJambi::QFlags::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::QtJambi::QFlags::toInt(env, java_object));
        }else if(Java::QtJambi::QtEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::QtJambi::QtEnumerator::value(env,java_object));
        }else if(Java::QtJambi::QtByteEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::QtJambi::QtByteEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtShortEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::QtJambi::QtShortEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtLongEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::QtJambi::QtLongEnumerator::value(env, java_object));
        }else if(Java::Runtime::Enum::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint16*>(ptr) = qint16(Java::Runtime::Enum::ordinal(env, java_object));
        }else{
            *reinterpret_cast<qint16*>(ptr) = 0;
            return false;
        }
        return true;
    case sizeof(qint32):
        if(Java::Runtime::Number::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = QtJambiAPI::fromJavaByteObject(env, java_object);
        }else if(Java::QtJambi::QFlags::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::QtJambi::QFlags::toInt(env, java_object));
        }else if(Java::QtJambi::QtEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::QtJambi::QtEnumerator::value(env,java_object));
        }else if(Java::QtJambi::QtByteEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::QtJambi::QtByteEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtShortEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::QtJambi::QtShortEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtLongEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::QtJambi::QtLongEnumerator::value(env, java_object));
        }else if(Java::Runtime::Enum::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint32*>(ptr) = qint32(Java::Runtime::Enum::ordinal(env, java_object));
        }else{
            *reinterpret_cast<qint32*>(ptr) = 0;
            return false;
        }
        return true;
    case sizeof(qint64):
        if(Java::Runtime::Number::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = QtJambiAPI::fromJavaByteObject(env, java_object);
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
        }else if(Java::QtJambi::QLongFlags::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QLongFlags::value(env, java_object));
#endif
        }else if(Java::QtJambi::QFlags::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QFlags::toInt(env, java_object));
        }else if(Java::QtJambi::QtEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QtEnumerator::value(env,java_object));
        }else if(Java::QtJambi::QtByteEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QtByteEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtShortEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QtShortEnumerator::value(env, java_object));
        }else if(Java::QtJambi::QtLongEnumerator::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::QtJambi::QtLongEnumerator::value(env, java_object));
        }else if(Java::Runtime::Enum::isInstanceOf(env, java_object)){
            *reinterpret_cast<qint64*>(ptr) = qint64(Java::Runtime::Enum::ordinal(env, java_object));
        }else{
            *reinterpret_cast<qint64*>(ptr) = 0;
            return false;
        }
        return true;
    default:
        return false;
    }
}

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
#define CONCAT(a, b, c) STR(a) "." STR(b) "." STR(c)


#if defined(Q_CC_CLANG)
#  define COMPILERS_NAME __VERSION__
#elif defined(Q_CC_GHS)
#  define COMPILER_STRING "GHS " QT_STRINGIFY(__GHS_VERSION_NUMBER)
#elif defined(Q_CC_GNU)
#  define COMPILERS_NAME "GCC " __VERSION__
#elif defined(Q_CC_MSVC)
#  if _MSC_VER < 1910
#    define COMPILERS_NAME "MSVC 2015"
#  elif _MSC_VER < 1917
#    define COMPILERS_NAME "MSVC 2017"
#  elif _MSC_VER < 1930
#    define COMPILERS_NAME "MSVC 2019"
#  elif _MSC_VER < 2000
#    define COMPILERS_NAME "MSVC 2022"
#  else
#    define COMPILERS_NAME "MSVC _MSC_VER " QT_STRINGIFY(_MSC_VER)
#  endif
#else
#  define COMPILERS_NAME "<unknown compiler>"
#endif
#ifdef QT_NO_DEBUG
#  define DEBUG_STRING "release"
#else
#  define DEBUG_STRING "debug"
#endif

#if defined(Q_PROCESSOR_ARM_64)
#  define ARCH_PROCESSOR "arm64"
#elif defined(Q_PROCESSOR_ARM_32)
#  define ARCH_PROCESSOR "arm"
#elif defined(Q_PROCESSOR_X86_32)
#  define ARCH_PROCESSOR "i386"
#elif defined(Q_PROCESSOR_X86_64)
#  define ARCH_PROCESSOR "x86_64"
#else
#  define ARCH_PROCESSOR "unknown"
#endif

#if Q_BYTE_ORDER == Q_LITTLE_ENDIAN
#  define ARCH_ENDIANNESS "little_endian"
#elif Q_BYTE_ORDER == Q_BIG_ENDIAN
#  define ARCH_ENDIANNESS "big_endian"
#endif

#if defined(Q_OS_WIN64)
#  define ARCH_POINTER "llp64"
#elif defined(__LP64__) || QT_POINTER_SIZE - 0 == 8
#  define ARCH_POINTER "lp64"
#else
#  define ARCH_POINTER "ilp32"
#endif

#ifdef QT_COORD_TYPE_STRING
#  define ARCH_COORD_TYPE   "-qreal_" QT_COORD_TYPE_STRING
#else
#  define ARCH_COORD_TYPE  ""
#endif

#if defined(__ARM_EABI__) || defined(__mips_eabi)
#  define ARCH_ABI1 "-eabi"
#elif defined(_MIPS_SIM)
#  if _MIPS_SIM == _ABIO32
#    define ARCH_ABI1 "-o32"
#  elif _MIPS_SIM == _ABIN32
#    define ARCH_ABI1 "-n32"
#  elif _MIPS_SIM == _ABI64
#    define ARCH_ABI1 "-n64"
#  elif _MIPS_SIM == _ABIO64
#    define ARCH_ABI1 "-o64"
#  endif
#else
#  define ARCH_ABI1 ""
#endif
#if defined(__ARM_PCS_VFP) || defined(__mips_hard_float)
// Use "-hardfloat" for platforms that usually have no FPUs
// (and for the platforms which had "-hardfloat" before we established the rule)
#  define ARCH_ABI2 "-hardfloat"
#elif defined(_SOFT_FLOAT)
// Use "-softfloat" for architectures that usually have FPUs
#  define ARCH_ABI2 "-softfloat"
#else
#  define ARCH_ABI2 ""
#endif

#define ARCH_ABI ARCH_ABI1 ARCH_ABI2

#define ARCH_FULL ARCH_PROCESSOR "-" ARCH_ENDIANNESS "-" ARCH_POINTER ARCH_COORD_TYPE ARCH_ABI

QTJAMBI_EXPORT const char* qtjambi_build(){
    return "QtJambi " CONCAT(QT_VERSION_MAJOR, QT_VERSION_MINOR, QTJAMBI_PATCH_VERSION) " (" ARCH_FULL " " DEBUG_STRING " build; by " COMPILERS_NAME ")";
}

namespace PrivateMethods{
QTJAMBI_REPOSITORY_DECLARE_CLASS(Buffer,
                                 QTJAMBI_REPOSITORY_DECLARE_VOID_METHOD(truncate)
                                 inline static jmethodID truncate_method(JNIEnv* env){
                                     auto _this = __qt_get_this(env);
                                     return _this.__truncate;
                                 }
                                 )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,Buffer,
                                QTJAMBI_REPOSITORY_DEFINE_METHOD(truncate,()V)
                                )
}

namespace PrivateFields{
QTJAMBI_REPOSITORY_DECLARE_CLASS(Buffer,
    QTJAMBI_REPOSITORY_DECLARE_INT_WRITABLE_FIELD(capacity)
    inline static jfieldID capacity_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__capacity;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectByteBuffer,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectShortBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectShortBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectIntBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectIntBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectLongBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectLongBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectCharBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectCharBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectFloatBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectFloatBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectDoubleBufferS,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DECLARE_CLASS(DirectDoubleBufferU,
    QTJAMBI_REPOSITORY_DECLARE_OBJECT_WRITABLE_FIELD(att)
    inline static jfieldID att_field(JNIEnv* env){
        auto _this = __qt_get_this(env);
        return _this.__att;
    }
    )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,Buffer,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(capacity,I)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectByteBuffer,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectShortBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectShortBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectIntBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectIntBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectLongBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectLongBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectCharBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectCharBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectFloatBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectFloatBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectDoubleBufferS,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
QTJAMBI_REPOSITORY_DEFINE_CLASS(java/nio,DirectDoubleBufferU,
                                QTJAMBI_REPOSITORY_DEFINE_FIELD(att,Ljava/lang/Object;)
                                )
}

void truncateBuffer(JNIEnv *env, jobject buffer){
    typedef void(*BufferTruncator)(JNIEnv *, jobject);
    static BufferTruncator bufferTruncator = [](JNIEnv *env)->BufferTruncator{
        try{
            if(PrivateMethods::Buffer::truncate_method(env))
                return [](JNIEnv *env, jobject buffer){
                    Java::Runtime::Internal::Buffer::clear(env, buffer);
                    PrivateMethods::Buffer::truncate(env, buffer);
                };
        }catch(const JavaException&){
        }
        try{
            if(PrivateFields::Buffer::capacity_field(env))
                return [](JNIEnv *env, jobject buffer){
                    Java::Runtime::Internal::Buffer::clear(env, buffer);
                    Java::Runtime::Internal::Buffer::setLimit(env, buffer, 0);
                    PrivateFields::Buffer::set_capacity(env, buffer, 0);
                };
        }catch(const JavaException&){
        }
        return [](JNIEnv *env, jobject buffer){
            Java::Runtime::Internal::Buffer::clear(env, buffer);
            Java::Runtime::Internal::Buffer::setLimit(env, buffer, 0);
        };
    }(env);
    bufferTruncator(env, buffer);
}

void QtJambiAPI::registerDependency(JNIEnv *env, jobject dependentObject, QtJambiNativeID nativeId){
    if(QSharedPointer<QtJambiLink> _ownerLink = QtJambiLink::fromNativeId(nativeId)){
        if(QSharedPointer<QtJambiLink> _dependentLink = QtJambiLink::findLinkForJavaInterface(env, dependentObject)){
            _ownerLink->registerDependentObject(_dependentLink);
        }else if(Java::Runtime::Buffer::isInstanceOf(env, dependentObject)){
            typedef bool(*DirectByteBufferConnector)(JNIEnv *, jobject, const QSharedPointer<QtJambiLink>&);
            static DirectByteBufferConnector directByteBufferConnector = [](JNIEnv *env)->DirectByteBufferConnector{
                try{
                    if(PrivateFields::DirectByteBuffer::att_field(env)
                        && PrivateFields::DirectShortBufferU::att_field(env)
                        && PrivateFields::DirectShortBufferS::att_field(env)
                        && PrivateFields::DirectIntBufferU::att_field(env)
                        && PrivateFields::DirectIntBufferS::att_field(env)
                        && PrivateFields::DirectLongBufferU::att_field(env)
                        && PrivateFields::DirectLongBufferS::att_field(env)
                        && PrivateFields::DirectFloatBufferU::att_field(env)
                        && PrivateFields::DirectFloatBufferS::att_field(env)
                        && PrivateFields::DirectDoubleBufferU::att_field(env)
                        && PrivateFields::DirectDoubleBufferS::att_field(env)
                        && PrivateFields::DirectCharBufferU::att_field(env)
                        && PrivateFields::DirectCharBufferS::att_field(env))
                        return [](JNIEnv *env, jobject dependentObject, const QSharedPointer<QtJambiLink>& _ownerLink) -> bool {
                            jobject ownerObject = _ownerLink->getJavaObjectLocalRef(env);
                            if(PrivateFields::DirectByteBuffer::isInstanceOf(env, dependentObject)
                                && !PrivateFields::DirectByteBuffer::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject) || Java::QtCore::QByteArray::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectByteBuffer::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectByteBuffer::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectShortBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectShortBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject) || Java::QtCore::QByteArray::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectShortBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectShortBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectShortBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectShortBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectShortBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectShortBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectIntBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectIntBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectIntBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectIntBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectIntBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectIntBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectIntBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectIntBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectLongBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectLongBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectLongBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectLongBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectLongBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectLongBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectLongBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectLongBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectCharBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectCharBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject) || Java::QtCore::QString::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectCharBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectCharBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectCharBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectCharBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject) || Java::QtCore::QString::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectCharBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectCharBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectFloatBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectFloatBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectFloatBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectFloatBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectFloatBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectFloatBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectFloatBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectFloatBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectDoubleBufferU::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectDoubleBufferU::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectDoubleBufferU::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectDoubleBufferU::set_att(env, dependentObject, ownerObject);
                                }
                            }else if(PrivateFields::DirectDoubleBufferS::isInstanceOf(env, dependentObject)
                                       && !PrivateFields::DirectDoubleBufferS::att(env, dependentObject)){
                                if(Java::QtCore::QList::isInstanceOf(env, ownerObject)){
                                    PrivateFields::DirectDoubleBufferS::set_att(env, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                                    return true;
                                }else{
                                    PrivateFields::DirectDoubleBufferS::set_att(env, dependentObject, ownerObject);
                                }
                            }
                            return false;
                        };
                }catch(const JavaException&){
                }
                // no attachment field (e.g. Android's DirectByteBuffer): a copy of a container sharing its data
                // stays reachable as long as the buffer is reachable, like the attachment does.
                // NativeUtility.keepAliveWhileReachable is resolved here and not in the class repository: only
                // needed without attachment field, and a missing method (older qtjambi jar) keeps the former behavior.
                jclass nativeUtility = Java::QtJambi::NativeUtility::getClass(env);
                jmethodID keepAliveWhileReachable = env->GetStaticMethodID(nativeUtility, "keepAliveWhileReachable", "(Ljava/lang/Object;Ljava/lang/Object;)V");
                if(env->ExceptionCheck())
                    env->ExceptionClear();
                if(keepAliveWhileReachable){
                    static jclass _nativeUtility;
                    static jmethodID _keepAliveWhileReachable;
                    // getClass may return a local reference, which is invalid in later calls
                    _nativeUtility = getGlobalClassRef(env, nativeUtility);
                    _keepAliveWhileReachable = keepAliveWhileReachable;
                    return [](JNIEnv *env, jobject dependentObject, const QSharedPointer<QtJambiLink>& _ownerLink) -> bool {
                        jobject ownerObject = _ownerLink->getJavaObjectLocalRef(env);
                        if(ownerObject
                            && (Java::QtCore::QList::isInstanceOf(env, ownerObject)
                                || Java::QtCore::QByteArray::isInstanceOf(env, ownerObject)
                                || Java::QtCore::QString::isInstanceOf(env, ownerObject))){
                            env->CallStaticVoidMethod(_nativeUtility, _keepAliveWhileReachable, dependentObject, Java::Runtime::Object::clone(env, ownerObject));
                            JavaException::check(env QTJAMBI_STACKTRACEINFO );
                            return true;
                        }
                        return false;
                    };
                }
                return [](JNIEnv *, jobject, const QSharedPointer<QtJambiLink>&) -> bool {return false;};
            }(env);
            bool skip = directByteBufferConnector(env, dependentObject, _ownerLink);
            if(!skip)
                _ownerLink->addFinalization(env->NewWeakGlobalRef(dependentObject),
                                                            [](JNIEnv* _env, void* data){
                                                                jobject buffer = _env->NewLocalRef(reinterpret_cast<jweak>(data));
                                                                if(!_env->IsSameObject(buffer, nullptr)){
                                                                    truncateBuffer(_env, buffer);
                                                                    _env->DeleteLocalRef(buffer);
                                                                }
                                                            }, [](JNIEnv* _env, void* data){
                                                                _env->DeleteWeakGlobalRef(reinterpret_cast<jweak>(data));
                                                            });
        }
    }
}

void QtJambiAPI::putReferenceCount(JNIEnv *__jni_env, jobject owner, jclass declaringClass, jstring fieldName, bool isThreadSafe, bool isStatic, jobject key, jobject value){
    Java::QtJambi::ReferenceUtility::putReferenceCount(__jni_env, owner, declaringClass, fieldName, isThreadSafe, isStatic, key, value);
}

void QtJambiAPI::setReferenceCount(JNIEnv *__jni_env, jobject owner, jclass declaringClass, jstring fieldName, bool isThreadSafe, bool isStatic, jobject value){
    Java::QtJambi::ReferenceUtility::setReferenceCount(__jni_env, owner, declaringClass, fieldName, isThreadSafe, isStatic, value);
}

void QtJambiAPI::addAllReferenceCount(JNIEnv *__jni_env, jobject owner, jclass declaringClass, jstring fieldName, bool isThreadSafe, bool isStatic, jobject values){
    Java::QtJambi::ReferenceUtility::addAllReferenceCount(__jni_env, owner, declaringClass, fieldName, isThreadSafe, isStatic, values);
}

void QtJambiAPI::addReferenceCount(JNIEnv *__jni_env, jobject owner, jclass declaringClass, jstring fieldName, bool isThreadSafe, bool isStatic, jobject value){
    Java::QtJambi::ReferenceUtility::addReferenceCount(__jni_env, owner, declaringClass, fieldName, isThreadSafe, isStatic, value);
}

void QtJambiAPI::copyReferenceCount(JNIEnv *__jni_env, jobject owner, jclass declaringClass, jstring fieldName, jobject value){
    Java::QtJambi::ReferenceUtility::copyReferenceCount(__jni_env, owner, declaringClass, fieldName, value);
}
