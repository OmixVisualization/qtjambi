/****************************************************************************
**
** Copyright (C) 2009-2026 Dr. Peter Droste, Omix Visualization GmbH & Co. KG. All rights reserved.
**
** This file is part of QtJambi.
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

#include "javanativemethods.h"
#include "metalang.h"

#include <QHash>
#include <QSet>
#include <QRegularExpression>

namespace JavaNativeMethods {

namespace {

// Java file (qualified top-level class name) -> native method name -> distinct declarations.
// Written by assignJniNames() before the generators start, read-only afterwards.
QHash<QString,QHash<QString,QSet<QString>>> gNativeMethods;

QString fileKey(const QString& package, QString className){
    qsizetype idx = className.indexOf(QLatin1Char('$'));
    if(idx>=0)
        className.truncate(idx);
    return package.isEmpty() ? className : package + QLatin1Char('.') + className;
}

void addDeclaration(const QString& file, const QString& methodName, const QString& identity){
    gNativeMethods[file][methodName].insert(identity);
}

// The Java class name and the native method name the C++ generator uses for a functional
// (see CppImplGenerator::write(QTextStream&, const MetaFunctional*, int)).
void functionalNames(const MetaFunctional* functional, QString& package, QString& className, QString& methodName){
    package = functional->package();
    className = functional->name();
    if(!(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
        className += QLatin1String("$Impl");
    }
    if(functional->enclosingClass()){
        className = functional->enclosingClass()->name() + QLatin1Char('$') + className;
        package = functional->enclosingClass()->package();
    }
    methodName = functional->typeEntry()->functionName().isEmpty() ? QStringLiteral(u"call") : functional->typeEntry()->functionName();
    if(functional->needsCallThrough())
        methodName += QLatin1String("_native");
}

// The native method name the C++ generator uses for a function (see CppImplGenerator::writeFunctionName).
QString functionNativeName(const MetaFunction* function){
    return function->needsCallThrough() ? function->marshalledName() : function->name();
}

// False for functions CppImplGenerator never implements as JNI function (see CppImplGenerator::writeFinalFunction).
// Every native Java method needs a C++ implementation, so these functions cannot have a native declaration
// that is bound by this function's JNI name.
bool hasNativeImplementation(const MetaFunction* function, const MetaClass* cls){
    if(function->isConstructor())
        return true;
    if(function->wasPrivate() && !function->superFunction())
        return false;
    if(function->isModifiedRemoved(TS::NativeCode))
        return false;
    if(!cls->generateShellClass() && !(function->originalAttributes() & MetaAttributes::Public))
        return false;
    return true;
}

// Counts the native declarations found in injected code. False matches (e.g. "native" in comments)
// only make the decision more conservative.
void addInjectedDeclarations(const QString& file, const QString& owner, const CodeSnipList& snips){
    static const QRegularExpression nativeExp(QStringLiteral(u"\\bnative\\b[^;{}()=]*?(\\w+)\\s*\\("));
    int counter = 0;
    for(const CodeSnip& snip : snips){
        const QString code = snip.code();
        if(!code.contains(QLatin1String("native")))
            continue;
        QRegularExpressionMatchIterator iter = nativeExp.globalMatch(code);
        while(iter.hasNext()){
            addDeclaration(file, iter.next().captured(1), owner + QLatin1String("|injected") + QString::number(++counter));
        }
    }
}

bool isUnique(const QString& file, const QString& methodName){
    auto i = gNativeMethods.constFind(file);
    if(i==gNativeMethods.constEnd())
        return false;
    auto j = i->constFind(methodName);
    return j!=i->constEnd() && j->size()==1;
}

}

QString escapeJniName(QString name){
    return name.replace(QLatin1String("_"), QLatin1String("_1")).replace(QLatin1String("$"), QLatin1String("_00024"));
}

void assignJniNames(const MetaClassList& classes){
    gNativeMethods.clear();
    // helper natives the Java generator may add to a class (hashCode/toString/clone/comparison/iterator access)
    static const QStringList helperNatives{
        QStringLiteral(u"hashCode"),
        QStringLiteral(u"hashCode_native"),
        QStringLiteral(u"toString"),
        QStringLiteral(u"toString_native"),
        QStringLiteral(u"clone_native"),
        QStringLiteral(u"lessThan"),
        QStringLiteral(u"set")
    };

    // 1. count all native declarations per Java file
    for(const MetaClass *cls : classes){
        const QString file = fileKey(cls->package(), cls->name());
        const QString owner = cls->name();
        for(const MetaFunction *function : cls->functions()){
            if(!hasNativeImplementation(function, cls))
                continue;
            const QString identity = QString::number(quintptr(function), 16);
            addDeclaration(file, functionNativeName(function), owner + QLatin1Char('|') + identity);
            if(function->isAbstract()){
                // declared native in the class and in its nested class $ConcreteWrapper
                addDeclaration(file, functionNativeName(function), owner + QLatin1String("$ConcreteWrapper|") + identity);
            }
        }
        for(const MetaField *field : cls->fields()){
            for(const MetaFunction *accessor : {field->getter(), field->setter()}){
                if(accessor){
                    const MetaClass* accessorOwner = accessor->ownerClass() ? accessor->ownerClass() : cls;
                    addDeclaration(fileKey(accessorOwner->package(), accessorOwner->name()), functionNativeName(accessor),
                                   accessorOwner->name() + QLatin1String("|field|") + QString::number(quintptr(accessor), 16));
                }
            }
        }
        for(const QString& helper : helperNatives){
            addDeclaration(file, helper, owner + QLatin1String("|helper"));
        }
        addInjectedDeclarations(file, owner, cls->typeEntry()->codeSnips());
        for(const FunctionModification& mod : cls->typeEntry()->functionModifications()){
            addInjectedDeclarations(file, owner + QLatin1Char('|') + mod.signature, mod.snips);
        }
        for(const MetaFunctional *functional : cls->functionals()){
            QString package, className, methodName;
            functionalNames(functional, package, className, methodName);
            const QString functionalFile = fileKey(package, className);
            addDeclaration(functionalFile, methodName, className + QLatin1String("|functional"));
            if(!(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
                addDeclaration(functionalFile, QStringLiteral(u"initialize_native"), className + QLatin1String("|functional-init"));
            }
            addInjectedDeclarations(functionalFile, className, functional->typeEntry()->codeSnips());
        }
    }

    // 2. assign the JNI names
    for(const MetaClass *cls : classes){
        const QString file = fileKey(cls->package(), cls->name());
        for(MetaFunction *function : cls->functions()){
            const QString methodName = functionNativeName(function);
            function->setJniMethodName(escapeJniName(methodName));
            if(hasNativeImplementation(function, cls) && isUnique(file, methodName))
                function->addUniqueJniMethodNameClass(cls->name());
        }
        for(const MetaField *field : cls->fields()){
            for(const MetaFunction *accessor : {field->getter(), field->setter()}){
                if(accessor){
                    const MetaClass* accessorOwner = accessor->ownerClass() ? accessor->ownerClass() : cls;
                    const QString methodName = functionNativeName(accessor);
                    MetaFunction* _accessor = const_cast<MetaFunction*>(accessor);
                    _accessor->setJniMethodName(escapeJniName(methodName));
                    if(isUnique(fileKey(accessorOwner->package(), accessorOwner->name()), methodName))
                        _accessor->addUniqueJniMethodNameClass(accessorOwner->name());
                }
            }
        }
        for(MetaFunctional *functional : cls->functionals()){
            QString package, className, methodName;
            functionalNames(functional, package, className, methodName);
            functional->setJniMethodName(escapeJniName(methodName), isUnique(fileKey(package, className), methodName));
        }
    }
}

bool isUniqueNativeMethod(const QString& package, const QString& className, const QString& methodName){
    if(methodName.startsWith(QLatin1String("getAs")))
        return false; // iterator access natives are not counted
    return isUnique(fileKey(package, className), methodName);
}

}
