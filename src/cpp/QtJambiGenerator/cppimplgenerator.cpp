/****************************************************************************
**
** Copyright (C) 1992-2009 Nokia. All rights reserved.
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
** In addition, as a special exception, Nokia gives you certain
** additional rights. These rights are described in the Nokia Qt LGPL
** Exception version 1.0, included in the file LGPL_EXCEPTION.txt in this
** package.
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

#include "metainfogenerator.h"
#include "cppimplgenerator.h"
#include "reporthandler.h"
#include "metabuilder.h"
#include "cppheadergenerator.h"
#include "bufferedoutputstream.h"
#include "javanativemethods.h"

#include <QDir>
#include <QtDebug>
#include <QVariant>
#include <QBuffer>
#include <QRandomGenerator>
#include <QRegularExpression>

#include "typesystem/typedatabase.h"

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define qAsConst std::as_const
#endif

// one indentation state per thread: generator instances run in parallel (see GeneratorApplication::generate)
static thread_local Indentor INDENT;

namespace QNativePointer{
    enum class Type{
        /** Java Boolean*/ Boolean = 0,
        /** Java Byte*/ Byte,
        /** Java Char*/ Char,
        /** Java Short*/ Short,
        /** Java Int*/ Int,
        /** Java Long*/ Long,
        /** Java Float*/ Float,
        /** Java Double*/ Double,
        /** Another QNativePointer of any type*/ Pointer,
        /** Java String*/ String
    };
}

using namespace QNativePointer;

static const QMap<QString, QString> default_return_table{
    {QStringLiteral(u"boolean"), QStringLiteral(u"false")},
    {QStringLiteral(u"byte"), QStringLiteral(u"0")},
    {QStringLiteral(u"char"), QStringLiteral(u"0")},
    {QStringLiteral(u"short"), QStringLiteral(u"0")},
    {QStringLiteral(u"int"), QStringLiteral(u"0")},
    {QStringLiteral(u"long"), QStringLiteral(u"0")},
    {QStringLiteral(u"float"), QStringLiteral(u"0.0f")},
    {QStringLiteral(u"double"), QStringLiteral(u"0.0")},
    {QStringLiteral(u"java.lang.Object"), QStringLiteral(u"nullptr")}
};

CppImplGenerator::CppImplGenerator(PriGenerator *pri) : CppGenerator(pri) {
}

bool CppImplGenerator::shouldGenerate(const MetaClass *java_class) const {
    return !java_class->isInterface()
           && !java_class->typeEntry()->isQVariant()
           && (java_class->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
           && !java_class->isFake();
}

QString CppImplGenerator::default_return_statement_qt(const MetaType *java_type, AbstractGenerator::Option options) {
    QString returnStr;
    if((options & AbstractGenerator::NoReturnStatement) == 0)
        returnStr += "return";
    if (!java_type)
        return returnStr;
    if((options & AbstractGenerator::NoReturnStatement) == 0)
        returnStr += " ";
    if (!java_type->indirections().isEmpty())
            return returnStr + "nullptr";

    QString signature = default_return_table.value(java_type->typeEntry()->targetLangName());

    if (!signature.isEmpty())
        return returnStr + signature;

    if(const ComplexTypeEntry* ctype = dynamic_cast<const ComplexTypeEntry*>(java_type->typeEntry())){
        if(ctype->hasPublicDefaultConstructor()){
            return returnStr + java_type->cppSignature() + "()";
        }else if(ctype->hasNonPrivateConstructors() && ctype->name()!="QItemSelection"){
            CustomFunction customFunction = ctype->customConstructor(ComplexTypeEntry::DefaultConstructor);
            if(customFunction.hasCode()){
                QTextStream s(&returnStr);
                {
                    s << "*reinterpret_cast<";
                    writeTypeInfo(s, java_type, SkipName);
                    s << "*>(QMetaType::";
                    s << "fromType<";
                    writeTypeInfo(s, java_type, SkipName);
                    s << ">()";
                    s << ".create())";
                }
                return returnStr;
            }
        }
    }

    Q_ASSERT(!java_type->isPrimitive());
    if (java_type->isJObjectWrapper()){
        if (java_type->typeEntry()->isJMapWrapper())
            return returnStr + QStringLiteral(u"JMapWrapper()");
        else if (java_type->typeEntry()->isJCollectionWrapper())
            return returnStr + QStringLiteral(u"JCollectionWrapper()");
        else return returnStr + QStringLiteral(u"JObjectWrapper()");
    }
    if (java_type->isQVariant())
        return returnStr + QStringLiteral(u"QVariant()");
    if (java_type->isCharString())
        return returnStr + QStringLiteral(u"nullptr");
    if (java_type->isQString())
        return returnStr + QStringLiteral(u"QString()");
    if (java_type->isQStringRef())
        return returnStr + QStringLiteral(u"QStringRef()");
    if (java_type->isQStringView())
        return returnStr + QStringLiteral(u"QStringView()");
    if (java_type->isQAnyStringView())
        return returnStr + QStringLiteral(u"QAnyStringView()");
    if (java_type->isQUtf8StringView())
        return returnStr + QStringLiteral(u"QUtf8StringView()");
    if (java_type->isQChar())
        return returnStr + QStringLiteral(u"QChar()");
    else if (java_type->isEnum())
        return returnStr + java_type->typeEntry()->name() + QStringLiteral(u"(0)");
    else if (java_type->isFlags())
        return returnStr + java_type->typeEntry()->name() + QStringLiteral(u"()");
    else if (java_type->isSmartPointer())
        return returnStr + java_type->cppSignature() + QStringLiteral(u"()");
    else if (java_type->isInitializerList())
        return returnStr + java_type->cppSignature() + QStringLiteral(u"()");
    else if (java_type->isQSpan())
        return returnStr + java_type->cppSignature() + QStringLiteral(u"()");
    else if (java_type->isContainer() && static_cast<const ContainerTypeEntry *>(java_type->typeEntry())->type() == ContainerTypeEntry::StringListContainer)
        return returnStr + java_type->typeEntry()->name() + QStringLiteral(u"()");
    else if (java_type->isContainer() && static_cast<const ContainerTypeEntry *>(java_type->typeEntry())->type() == ContainerTypeEntry::ByteArrayListContainer)
        return returnStr + java_type->typeEntry()->name() + QStringLiteral(u"()");
    else if (java_type->isContainer() || java_type->isIterator() || (java_type->typeEntry()->isComplex() && static_cast<const ComplexTypeEntry *>(java_type->typeEntry())->hasPublicDefaultConstructor()))
        return returnStr + java_type->cppSignature() + QStringLiteral(u"()");
    else
        return returnStr + QStringLiteral(u"{}");
}

QString default_return_statement_java(const MetaType *java_type,
                                      AbstractGenerator::Option options = AbstractGenerator::NoOption) {
    QString returnStr = ((options & AbstractGenerator::NoReturnStatement) == 0 ? QStringLiteral(u"return ") : QStringLiteral(u""));
    if (!java_type)
        return QStringLiteral(u"return");
    if (java_type->isArray() || !java_type->indirections().isEmpty())
        return returnStr+QStringLiteral(u"nullptr");

    QString signature = default_return_table.value(java_type->typeEntry()->targetLangName());
    if (!signature.isEmpty())
        return returnStr+signature;

    Q_ASSERT(!java_type->isPrimitive());
    return returnStr+QStringLiteral(u"nullptr");
}

/* Used to decide how which of the Call[Xxx]Method functions to call
 */
QString jniTypeName(const QString &name) {
    // immutable after initialization, so it can be used by several generator threads
    static const QMap<QString, QString> table{
        {QStringLiteral(u"jboolean"), QStringLiteral(u"Boolean")},
        {QStringLiteral(u"jbyte"), QStringLiteral(u"Byte")},
        {QStringLiteral(u"jchar"), QStringLiteral(u"Char")},
        {QStringLiteral(u"jshort"), QStringLiteral(u"Short")},
        {QStringLiteral(u"jint"), QStringLiteral(u"Int")},
        {QStringLiteral(u"jlong"), QStringLiteral(u"Long")},
        {QStringLiteral(u"jfloat"), QStringLiteral(u"Float")},
        {QStringLiteral(u"jdouble"), QStringLiteral(u"Double")},
        {QStringLiteral(u"jobject"), QStringLiteral(u"Object")}
    };
    return table.value(name);
}

QString CppImplGenerator::jniReturnName(const MetaFunction *java_function) const{
    if(java_function->useArgumentAsBuffer(0)){
        return QStringLiteral(u"jobject");
    }else if(java_function->useArgumentAsString(0)){
        return QStringLiteral(u"jstring");
    }else if(java_function->useArgumentAsArray(0)){
        QScopedPointer<MetaType> cpy(java_function->type()->copy());
        cpy->setConstant(false);
        cpy->setReferenceType(MetaType::NoReference);
        QList<bool> indirections = cpy->indirections();
        if(!indirections.isEmpty()){
            indirections.removeLast();
            cpy->setIndirections(indirections);
        }
        MetaBuilder::decideUsagePattern(cpy.get());
        QString singleType = jni_signature(cpy.get(), JNISignatureFormat::ReturnType);
        if(singleType==QStringLiteral(u"jint") || singleType==QStringLiteral(u"int") || singleType==QStringLiteral(u"I")){
            return QStringLiteral(u"jintArray");
        }else if(singleType==QStringLiteral(u"jbyte") || singleType==QStringLiteral(u"byte") || singleType==QStringLiteral(u"B")){
            return QStringLiteral(u"jbyteArray");
        }else if(singleType==QStringLiteral(u"jboolean") || singleType==QStringLiteral(u"bool") || singleType==QStringLiteral(u"Z")){
            return QStringLiteral(u"jbooleanArray");
        }else if(singleType==QStringLiteral(u"jchar") || singleType==QStringLiteral(u"char") || singleType==QStringLiteral(u"C")){
            return QStringLiteral(u"jcharArray");
        }else if(singleType==QStringLiteral(u"jshort") || singleType==QStringLiteral(u"short") || singleType==QStringLiteral(u"S")){
            return QStringLiteral(u"jshortArray");
        }else if(singleType==QStringLiteral(u"jlong") || singleType==QStringLiteral(u"long") || singleType==QStringLiteral(u"J")){
            return QStringLiteral(u"jlongArray");
        }else if(singleType==QStringLiteral(u"jfloat") || singleType==QStringLiteral(u"float") || singleType==QStringLiteral(u"F")){
            return QStringLiteral(u"jfloatArray");
        }else if(singleType==QStringLiteral(u"jdouble") || singleType==QStringLiteral(u"double") || singleType==QStringLiteral(u"D")){
            return QStringLiteral(u"jdoubleArray");
        }else{
            return QStringLiteral(u"jobjectArray");
        }
        return QStringLiteral(u"jobject");
    }
    QString return_type;
    QString javaType;
    QString _jniName;
    QString new_return_type = java_function->typeReplaced(0, &javaType, &_jniName);
    if(!_jniName.isEmpty())
        return_type = _jniName;
    else if (!javaType.isEmpty())
        return_type = jniName(javaType);
    else if (!new_return_type.isEmpty())
        return_type = jniName(annotationFreeTypeName(new_return_type));
    else
        return_type = jniName(java_function->type(), Option(IsReturnType | EnumAsInts));
    return return_type;
}


QString jniTypeName(const MetaType *java_type) {
    if (!java_type) {
        return QStringLiteral(u"Void");
    } else if (java_type->isQChar()) {
        return QStringLiteral(u"Char");
    } else if (java_type->isPrimitive()) {
        return jniTypeName(java_type->typeEntry()->jniName());
    } else if (java_type->isIntegerEnum() || java_type->isIntegerFlags()) {
        return QStringLiteral(u"Int");
    } else {
        return QStringLiteral(u"Object");
    }
}

QString newXxxArray(const MetaType *java_type) {
    return "New" + jniTypeName(java_type) + "Array";
}

QString setXxxArrayElement(const MetaType *java_type) {
    Q_ASSERT(java_type);
    return "Set" + jniTypeName(java_type) + "ArrayElement";
}

QString getXxxArrayElement(const MetaType *java_type) {
    Q_ASSERT(java_type);
    return "Get" + jniTypeName(java_type) + "ArrayElement";
}

QString getXxxArrayRegion(const MetaType *java_type) {
    Q_ASSERT(java_type);
    return "Get" + jniTypeName(java_type) + "ArrayRegion";
}

QString setXxxArrayRegion(const MetaType *java_type) {
    Q_ASSERT(java_type);
    return "Set" + jniTypeName(java_type) + "ArrayRegion";
}

QString CppImplGenerator::callXxxMethod(const MetaType *java_type) const {
    return "Call" + jniTypeName(java_type) + "Method";
}

QString CppImplGenerator::callXxxMethod(const QString &name) const{
    TypeEntry *entry = database()->findType(name);
    if (entry){
        if(entry->isPrimitive() || entry->isQChar())
            return "Call" + jniTypeName(entry->jniName()) + "Method";
        else return QStringLiteral(u"CallObjectMethod");
    }else{
        if(name==QStringLiteral(u"void"))
            return QStringLiteral(u"CallVoidMethod");
        else if(name==QStringLiteral(u"boolean"))
            return QStringLiteral(u"CallBooleanMethod");
        else if(name==QStringLiteral(u"int"))
            return QStringLiteral(u"CallIntMethod");
        else if(name==QStringLiteral(u"long"))
            return QStringLiteral(u"CallLongMethod");
        else if(name==QStringLiteral(u"short"))
            return QStringLiteral(u"CallShortMethod");
        else if(name==QStringLiteral(u"byte"))
            return QStringLiteral(u"CallByteMethod");
        else if(name==QStringLiteral(u"char"))
            return QStringLiteral(u"CallCharMethod");
        else if(name==QStringLiteral(u"float"))
            return QStringLiteral(u"CallFloatMethod");
        else if(name==QStringLiteral(u"double"))
            return QStringLiteral(u"CallDoubleMethod");
        return QStringLiteral(u"CallObjectMethod");
    }
}

QString jni_function_signature(QString package,
                               QString class_name,
                               const QString &function_name,
                               const QString &return_type,
                               const QString &mangled_arguments = QString(),
                               uint options = CppImplGenerator::StandardJNISignature,
                               bool uniqueNativeMethod = false) {
    QString s;

    if (options & CppImplGenerator::ExternC)
        s += "extern \"C\" ";

    if (options & CppImplGenerator::Deprecated)
        s += "QT_DEPRECATED ";

    if (options & CppImplGenerator::JNIExport)
        s += "JNIEXPORT ";

    if (options & CppImplGenerator::ReturnType) {
        s += return_type;
        s += " ";
    }

    if (options & CppImplGenerator::JNIExport)
        s += "JNICALL ";

    // The JVM looks up the short name first. The long name with mangled arguments
    // is only required if the Java class declares several native methods of this name
    // (determined from the meta model by JavaNativeMethods::assignJniNames()).
    const bool useShortName = !mangled_arguments.isEmpty() && uniqueNativeMethod;

    s += "Java_";
    s += package.replace("_", "_1").replace(".", "_");
    s += '_';
    s += class_name.replace("_", "_1").replace("$", "_00024");
    s += '_';
    s += QString(function_name).replace("_", "_1").replace("$", "_00024");
    if(!useShortName)
        s += mangled_arguments;

    return s;
}

const MetaClass* lookupClassWithPublicDestructor(const MetaClass *cls) {
    while (cls != nullptr) {
        if (cls->typeEntry()->isDestructorPublic()) {
            return cls;
        } else {
            cls = cls->baseClass();
        }
    }
    return nullptr;
}

bool hasDeleter(const MetaClass *cls) {
    const ComplexTypeEntry *entry = cls->typeEntry();
    if (   !cls->isFake()
        && cls->typeEntry()->isComplex()
        && !cls->typeEntry()->isQObject()
        && !cls->typeEntry()->isQMetaObjectType()
        && !cls->typeEntry()->isQMessageLogContextType()
        && !cls->typeEntry()->isNamespace()
        && !cls->isInterface()
        && (entry->codeGeneration() & TypeEntry::GenerateCode)
    ) {
        return lookupClassWithPublicDestructor(cls) != nullptr;
    }
    if(entry->skipMetaTypeRegistration()
            && !cls->typeEntry()->isQMetaObjectType()
            && !cls->typeEntry()->isQMessageLogContextType()
            && (entry->codeGeneration() & TypeEntry::GenerateCode)){
        return lookupClassWithPublicDestructor(cls) != nullptr;
    }
    return false;
}

QString CppImplGenerator::fileNameForClass(const MetaClass *java_class) const {
    if(java_class->typeEntry()->designatedInterface()){
        return fileNameForClass(java_class->enclosingClass());
    }
    return QStringLiteral(u"%1_shell.cpp").arg(java_class->name().replace(u'$', u'_'));
}

QString CppImplGenerator::fileNameForFunctional(const MetaFunctional *java_class) const {
    if(java_class->enclosingClass() && !java_class->enclosingClass()->isFake())
        return QStringLiteral(u"%1_%2_shell.cpp").arg(java_class->enclosingClass()->name().replace(u'$', u'_'), java_class->name().replace(u'$', u'_'));
    else
        return QStringLiteral(u"%1_shell.cpp").arg(java_class->name().replace(u'$', u'_'));
}

// Shell argument whose wrapper is invalidated after use and which can be converted by qtjambi_cast with scope:
// pointer or non-const reference to an object or value type, excluding QObject and types with
// a dedicated conversion in writeQtToJava.
// The cast with scope registers the new or existing wrapper for invalidation and applies
// the same exceptions as invalidateJavaObject when invalidating.
static bool canInvalidateArgumentByScope(const MetaType *type){
    if(!type)
        return false;
    // non-const QString&/QString* and QVariant&/QVariant* are passed as io.qt.core.QString/QVariant
    // wrappers (qtjambi_cast<jcoreobject>), whose cast with scope invalidates the wrapper after use
    if((type->isQString() && !type->typeEntry()->isQString())
            || (type->isQVariant() && !type->typeEntry()->isQVariant())){
        if(type->isConstant())
            return false;
        if(type->indirections().size()==1)
            return type->getReferenceType()==MetaType::NoReference;
        return type->indirections().isEmpty()
                && type->getReferenceType()==MetaType::Reference;
    }
    if(!(type->isObject() || type->isValue()) || type->isQObject())
        return false;
    const TypeEntry *entry = type->typeEntry();
    if(!entry
            || entry->isQMetaObjectType()
            || entry->isQMessageLogContextType()
            || entry->isQMetaObjectConnectionType()
            || entry->isStdStringBased()
            || entry->isStdStringViewBased())
        return false;
    if(entry->isComplex()){
        const ComplexTypeEntry *complex = static_cast<const ComplexTypeEntry*>(entry);
        if(complex->isGLsync() || complex->isQModelIndex())
            return false;
    }
    if(type->indirections().size()==1)
        return type->getReferenceType()==MetaType::NoReference;
    if(!type->indirections().isEmpty() || type->getReferenceType()!=MetaType::Reference)
        return false;
    // non-const reference, or const reference to an object type: object types are never copied
    // when converted to Java, so the wrapper refers to the argument and has to be invalidated
    return !type->isConstant() || type->isObject();
}

void CppImplGenerator::write(QTextStream &s, const MetaFunctional *java_functional, int) {
#if 0
    {
        QString fileName("written_classes_cpp.log");
        QFile file(fileName);
        QFile::OpenMode flags(QFile::WriteOnly);
        if(file.exists()){
            flags.setFlag(QFile::Append);
        }
        if (file.open(flags)) {
            QTextStream s(&file);
            s << java_class->typeEntry()->qualifiedCppName() << '\n';
            file.close();
        }
    }
#endif
    const FunctionalTypeEntry *ftype = reinterpret_cast<const FunctionalTypeEntry *>(java_functional->typeEntry());

    // Includes
    QSet<QString> included;
    if(java_functional->hasDeprecation()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/qcompilerdetection.h")), included);
        s << "QT_WARNING_PUSH" << '\n'
          << "QT_WARNING_DISABLE_DEPRECATED" << '\n' << '\n';
    }
    if(!(java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
        if(java_functional->enclosingClass() && !java_functional->enclosingClass()->isFake()){
            writeInclude(s, Include(Include::LocalPath, QString(java_functional->enclosingClass()->name()).replace(u'$', u'_')+u'_'+QString(java_functional->name().replace(u'$', u'_'))+QStringLiteral(u"_shell.h")), included);
        }else{
            writeInclude(s, Include(Include::LocalPath, QString(java_functional->name().replace(u'$', u'_'))+QStringLiteral(u"_shell.h")), included);
        }
    }else{
        bool hasPch = !ftype->precompiledHeader().isEmpty();
        if(hasPch)
            writeInclude(s, Include(Include::LocalPath, ftype->precompiledHeader()), included);
        else
            writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/QtGlobal")), included);
        {
            IncludeList includes = java_functional->typeEntry()->extraIncludes();
            if(java_functional->typeEntry()->designatedInterface()){
                includes << java_functional->typeEntry()->designatedInterface()->extraIncludes();
            }
            std::sort(includes.begin(), includes.end());
            for(const Include& icl : std::as_const(includes)){
                if(icl.suppressed)
                    writeInclude(s, icl, included);
            }
        }
        writeCodeInjections(s, java_functional->typeEntry(), CodeSnip::Position1, TS::NativeCode);
        if(!hasPch){
            if(java_functional->enclosingClass()){
                writeInclude(s, java_functional->enclosingClass()->typeEntry()->include(), included);
            }
            writeInclude(s, java_functional->typeEntry()->include(), included);
        }
    }
    writeExtraIncludes(s, java_functional, java_functional->typeEntry()->extraIncludes(), included, true);
    if(!(java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell))
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QtJambiAPI")), included);
    writeExtraIncludes(s, java_functional, java_functional->typeEntry()->extraIncludes(), included);

    writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/RegistryAPI")), included);
    if(ftype->isFunctionPointer() && java_functional->typeEntry()->getUsing().isEmpty()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/FunctionPointer")), included);
    }
    writeExtraIncludes(s, java_functional, java_functional->typeEntry()->extraImplIncludes(), included);
    //writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/Cast")), included);
    s << '\n';

    if(java_functional->enclosingClass() && !java_functional->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
        s << "#if " << java_functional->enclosingClass()->typeEntry()->ppCondition() << '\n' << '\n';
    }

    writeCodeInjections(s, java_functional->typeEntry(), CodeSnip::Beginning, TS::NativeCode);

    if(!(java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
        s << "// emitting (writeShellConstructor)" << '\n';
        writeShellConstructor(s, java_functional);
        s << "// emitting (writeShellDestructor)" << '\n';
        writeShellDestructor(s, java_functional);

        s << "// construct " << shellClassName(java_functional) << '\n'
          << "void __qt_construct_" << CppGenerator::toIdString(java_functional->typeEntry()->name());
        s << "(void* __qtjambi_ptr, JNIEnv*, jobject, jvalue*, QtJambiAPI::ConstructorOptions)" << '\n'
          << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"construct " << java_functional->typeEntry()->qualifiedCppName() << "\")" << '\n';
            s << INDENT << "new (__qtjambi_ptr) " << shellClassName(java_functional) << "();" << '\n';
        }
        s << "}" << '\n';

        s << "// destruct " << shellClassName(java_functional) << '\n'
          << "void __qt_destruct_" << CppGenerator::toIdString(java_functional->typeEntry()->name());
        s << "(void* ptr)" << '\n'
          << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"destruct " << java_functional->typeEntry()->qualifiedCppName() << "\")" << '\n';
            QString codeInjections;
            {
                QTextStream s2(&codeInjections);
                writeCodeInjections(s2, java_functional->typeEntry(), CodeSnip::Beginning, TS::DestructorFunction);
            }
            if(!codeInjections.isEmpty()){
                s << codeInjections.replace("%this", "ptr");
            }
            s << INDENT << "reinterpret_cast<" << shellClassName(java_functional) << "*>(ptr)->~" << shellClassName(java_functional).split("::").last() << "();" << '\n';
        }
        s << "}" << '\n' << '\n';

        s << "void " << shellClassName(java_functional) << "::operator delete(void * ptr) noexcept {" << '\n';
        s << "    reinterpret_cast<" << shellClassName(java_functional) << "*>(ptr)->" << shellClassName(java_functional) << "::__shell()->tryDeleteShell(typeid(" << java_functional->typeEntry()->qualifiedCppName() << "));" << '\n';
        s << "}" << '\n' << '\n';
        s << "QtJambiShell* " << shellClassName(java_functional) << "::__shell() const { return *reinterpret_cast<QtJambiShell**>( quintptr(this) + sizeof(" << shellClassName(java_functional) << ") ); }" << '\n' << '\n';

        s << shellClassName(java_functional) << "::Functor::Functor(" << shellClassName(java_functional) << "& functional) : FunctorBase(typeid(" << java_functional->typeEntry()->qualifiedCppName() << "), functional) {}" << '\n' << '\n'
          << shellClassName(java_functional) << "::Functor::Functor(const Functor& functor) : FunctorBase(functor) {}" << '\n' << '\n'
          << shellClassName(java_functional) << "::Functor::~Functor() {}" << '\n' << '\n';

        MetaType* originalReferenceFunctionType = nullptr;
        MetaType *function_type = java_functional->type();

        if(function_type){
            if(function_type->getReferenceType()!=MetaType::NoReference){
                originalReferenceFunctionType = function_type;
                function_type = function_type->copy();
                function_type->setReferenceType(MetaType::NoReference);
                function_type->setIndirections({false});
                MetaBuilder::decideUsagePattern(function_type);
            }
            writeTypeInfo(s, function_type, Option());
        }else{
            s << "void";
        }
        s << " " << shellClassName(java_functional) << "::Functor::operator()(";
        int counter = 0;
        for(const MetaArgument *arg : java_functional->arguments()){
            if(counter>0)
                s << ", ";
            writeTypeInfo(s, arg->type(), Option());
            s << arg->indexedName();
            ++counter;
        }
        s << ")" << '\n'
          << "{" << '\n';
        QString javaType;
        QString _jniName;
        QString new_return_type = java_functional->typeReplaced(0, &javaType, &_jniName);
        {
            INDENTATION(INDENT);
            if(function_type){
                s << INDENT;
                writeTypeInfo(s, function_type, Option());
                s << "__qt_return_value = " << default_return_statement_qt(function_type, AbstractGenerator::NoReturnStatement) << ";" << '\n';
            }
            s << INDENT << "if (jmethodID method_id = javaMethod()) {" << '\n';
            bool needsScope = false;
            bool isMessageHandler = java_functional->arguments().size()==3 && java_functional->typeEntry()->qualifiedCppName()=="QtMessageHandler";
            {
                INDENTATION(INDENT);
                QString lines;
                {
                    QTextStream s(&lines);
                    INDENTATION(INDENT);
                    if(isMessageHandler){
                        s << INDENT << "JavaException throwable;" << '\n'
                          << INDENT << "if(env->ExceptionCheck()){" << '\n'
                          << INDENT << "    jthrowable t = env->ExceptionOccurred();" << '\n'
                          << INDENT << "    env->ExceptionClear();" << '\n'
                          << INDENT << "    throwable = JavaException(env, t);" << '\n'
                          << INDENT << "}" << '\n';
                    }
                    s << INDENT << "QTJAMBI_TRY {" << '\n';
                    {
                        INDENTATION(INDENT);
                        {
                            s << INDENT << "if (jobject __java_this = getJavaObjectLocalRef(env)) {" << '\n';
                            QString lines;
                            {
                                QTextStream s(&lines);
                                INDENTATION(INDENT);
                                for(MetaArgument *argument : java_functional->arguments()) {
                                    ArgumentRemove ar = java_functional->argumentRemoved(argument->argumentIndex() + 1);
                                    switch(ar) {
                                    case ArgumentRemove_No:{
                                            const bool invalidateByScope = java_functional->resetObjectAfterUse(argument->argumentIndex() + 1)
                                                    && !java_functional->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)
                                                    && !java_functional->hasConversionRule(TS::ShellCode, argument->argumentIndex() + 1)
                                                    && canInvalidateArgumentByScope(argument->type());
                                            if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                                                    || java_functional->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)
                                            ) {
                                                writeQtToJava(s,
                                                              argument->type(),
                                                              argument->indexedName(),
                                                              "__java_" + argument->indexedName(),
                                                              nullptr,
                                                              java_functional,
                                                              argument->argumentIndex() + 1,
                                                              invalidateByScope ? InvalidateAfterUseByScope : NoOption,
                                                              "env",
                                                              "env.scope()");
                                            }

                                            if (!invalidateByScope && java_functional->resetObjectAfterUse(argument->argumentIndex() + 1)){
                                                if (argument->type()->isContainer()){
                                                    if(static_cast<const ContainerTypeEntry *>(argument->type()->typeEntry())->type()==ContainerTypeEntry::std_array){
                                                        s << INDENT << "QTJAMBI_INVALIDATE_ARRAY_AFTER_USE(env, __java_" << argument->indexedName() << ");" << '\n';
                                                    }else{
                                                        s << INDENT << "QTJAMBI_INVALIDATE_CONTAINER_AFTER_USE(env, __java_" << argument->indexedName() << ");" << '\n';
                                                    }
                                                }else if (argument->type()->isArray()){
                                                    s << INDENT << "QTJAMBI_INVALIDATE_ARRAY_AFTER_USE(env, __java_" << argument->indexedName() << ");" << '\n';
                                                }else{
                                                    s << INDENT << "QTJAMBI_INVALIDATE_AFTER_USE(env, __java_" << argument->indexedName() << ");" << '\n';
                                                }
                                            }
                                        }
                                        break;
                                    case ArgumentRemove_Remove:{
                                            s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                                            if(java_functional->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)){
                                                auto argumentType = argument->type();
                                                std::unique_ptr<MetaType> replaceType;
                                                if(!java_functional->typeReplaced(argument->argumentIndex()+1).isEmpty()){
                                                    if(!argument->type()->isConstant()
                                                            && argument->type()->getReferenceType()==MetaType::RReference){
                                                        if(argument->type()->typeEntry()==TypeDatabase::instance()->qvariantType()){
                                                            replaceType.reset(argument->type()->copy());
                                                            argumentType = replaceType.get();
                                                            argumentType->setTypeEntry(TypeDatabase::instance()->findType("QVariant"));
                                                            argumentType->setConstant(false);
                                                            argumentType->setReferenceType(MetaType::NoReference);
                                                        }
                                                    }
                                                }
                                                writeQtToJava(s,
                                                              argumentType,
                                                              argument->indexedName(),
                                                              "__java_" + argument->indexedName(),
                                                              nullptr,
                                                              java_functional,
                                                              argument->argumentIndex() + 1,
                                                              NoOption,
                                                              "env",
                                                              "env.scope()");
                                            }
                                        }
                                        break;
                                    default: break;
                                    }
                                }
                                for(const MetaArgument* argument : java_functional->arguments()) {
                                    writeOwnership(s, nullptr, java_functional, "__java_" + argument->indexedName(), "__qt_" + argument->indexedName(), argument->argumentIndex() + 1, nullptr, TS::ShellCode, "env", "env.scope()");
                                }

                                s << INDENT;
                                QString typeWrap;
                                if(_jniName.isEmpty()){
                                    if(!javaType.isEmpty()){
                                        _jniName = jniName(javaType);
                                    }else if (function_type) {
                                        if (new_return_type.isEmpty()) {
                                            _jniName = jniName(function_type);
                                        } else {
                                            _jniName = jniName(new_return_type);
                                        }
                                    }else if (!new_return_type.isEmpty()) {
                                        _jniName = jniName(new_return_type);
                                    }
                                }
                                if(!_jniName.isEmpty()){
                                    if(_jniName=="jstring"
                                            || _jniName=="jclass"
                                            || _jniName=="jthrowable"
                                            || _jniName.endsWith("Array"))
                                        typeWrap = _jniName;
                                    s << _jniName << " __java_return_value = ";	// declaration only
                                }

                                if(!typeWrap.isEmpty())
                                    s << typeWrap << "(";
                                s << "env->";
                                if (!new_return_type.isEmpty()) {
                                    s << callXxxMethod(new_return_type);
                                }else if (!function_type) {
                                    s << "CallVoidMethod";
                                }else{
                                    s << callXxxMethod(function_type);
                                }

                                s << "(__java_this, method_id";
                                if (java_functional->arguments().size() > 0)
                                    s << ", ";
                                writeFunctionCallArguments(s, java_functional, "__java_", Option(NoCasts | SkipRemovedArguments));
                                s << ")";
                                if(!typeWrap.isEmpty())
                                    s << ")";
                                s << ";" << '\n';
                                s << INDENT << "JavaException::check(env QTJAMBI_STACKTRACEINFO );" << '\n';

                                if (function_type) {
                                    QString scopeName = java_functional->needsReturnScope() ? QStringLiteral(u"__qtjambi_return_scope") : QStringLiteral(u"env.scope()");
                                    if(java_functional->hasConversionRule(TS::ShellCode, 0)){
                                        QString convert;
                                        {
                                            QTextStream s(&convert);
                                            writeJavaToQt(s, function_type, "´%out´", "__java_return_value",
                                                          nullptr, java_functional, 0, Option(GlobalRefJObject | NoEnumAsInts), "env",
                                                          scopeName);
                                        }
                                        if(convert.trimmed().startsWith("´%out´")){
                                            s << convert.replace("´%out´", "__qt_return_value");
                                        }else{
                                            writeJavaToQt(s, function_type, "__qt_return_value_tmp", "__java_return_value",
                                                          nullptr, java_functional, 0, Option(GlobalRefJObject | NoEnumAsInts), "env",
                                                          scopeName);
                                            if(java_functional->type()){
                                                if(java_functional->type()->indirections().isEmpty())
                                                    s << INDENT << "__qt_return_value = std::move(__qt_return_value_tmp);" << '\n';
                                                else
                                                    s << INDENT << "__qt_return_value = __qt_return_value_tmp;" << '\n';
                                            }
                                        }
                                    }else{
                                        writeJavaToQt(s, function_type, "__qt_return_value", "__java_return_value",
                                                      nullptr, java_functional, 0, Option(NoTmpVariable | GlobalRefJObject | NoEnumAsInts), "env",
                                                      scopeName);
                                    }
                                    writeOwnership(s, nullptr, java_functional, "__java_return_value", "__qt_return_value", 0, nullptr, TS::ShellCode, "env", scopeName);
                                } else if (java_functional->hasConversionRule(TS::ShellCode, 0)) {
                                    writeConversionRule(s, TS::ShellCode, nullptr, java_functional, 0, "<invalid>", "<invalid>", NoOption, "env", "env.scope()");
                                }
                            }
                            if(lines.contains("env.scope()")){
                                needsScope = true;
                            }
                            if(java_functional->needsReturnScope()){
                                if(lines.contains(QStringLiteral(u"__qtjambi_return_scope"))){
                                    s << INDENT << "    QtJambiScope& __qtjambi_return_scope = *shell()->returnScope(env, typeid(" << java_functional->typeEntry()->qualifiedCppName() << "), 0);" << '\n';
                                }
                            }
                            s << lines;
                            s << INDENT << "}" << '\n';
                        }
                        if(function_type){
                            if(java_functional->nullPointersDisabled() || originalReferenceFunctionType){
                                s << INDENT << "if(!__qt_return_value)" << '\n';
                                s << INDENT << "    JavaException::raiseNullPointerException(__jni_env, \"" << java_functional->typeEntry()->qualifiedCppName() << ": Unexpected null pointer returned.\" QTJAMBI_STACKTRACEINFO );" << '\n';
                            }
                        }
                    }
                    s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn) {" << '\n';
                    {
                        INDENTATION(INDENT);
                        if(isMessageHandler){
                            s << INDENT << "throwable.addSuppressed(env, exn);" << '\n';
                        }else{
                            s << INDENT << "env.handleException(exn, this, \"" << java_functional->typeEntry()->qualifiedCppName() << "\");" << '\n';
                        }
                    }
                    s << INDENT << "} QTJAMBI_TRY_END" << '\n';
                    if(isMessageHandler){
                        s << INDENT << "throwable.raiseInJava(env);" << '\n';
                    }
                }
                if(needsScope){
                    if(isMessageHandler){
                        s << INDENT << "if (JniEnvironmentScope env{shell(), " << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }else if(java_functional->isNoExcept()){
                        s << INDENT << "if (JniEnvironmentScopeExceptionInhibitor env{shell(), " << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }else{
                        s << INDENT << "if (JniEnvironmentScopeExceptionHandler env{shell(), " << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }
                }else{
                    if(isMessageHandler){
                        s << INDENT << "if (JniEnvironment env{" << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }else if(java_functional->isNoExcept()){
                        s << INDENT << "if (JniEnvironmentExceptionInhibitor env{" << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }else{
                        s << INDENT << "if (JniEnvironmentExceptionHandler env{" << QString::number( 100*(java_functional->arguments().size()+2) ) << "}) {" << '\n';
                    }
                }
                s << lines;
                if(isMessageHandler){
                    s << INDENT << "}else{" << '\n'
                      << INDENT << "    switch(" << java_functional->arguments().first()->argumentName() << "){" << '\n'
                      << INDENT << "    case QtMsgType::QtCriticalMsg:" << '\n'
                      << INDENT << "        printf(\"CRITICAL: %s\\n\", qPrintable(" << java_functional->arguments().last()->argumentName() << "));" << '\n'
                      << INDENT << "        break;" << '\n'
                      << INDENT << "    case QtMsgType::QtDebugMsg:" << '\n'
                      << INDENT << "        printf(\"DEBUG: %s\\n\", qPrintable(" << java_functional->arguments().last()->argumentName() << "));" << '\n'
                      << INDENT << "        break;" << '\n'
                      << INDENT << "    case QtMsgType::QtInfoMsg:" << '\n'
                      << INDENT << "        printf(\"INFO: %s\\n\", qPrintable(" << java_functional->arguments().last()->argumentName() << "));" << '\n'
                      << INDENT << "        break;" << '\n'
                      << INDENT << "    case QtMsgType::QtWarningMsg:" << '\n'
                      << INDENT << "        printf(\"WARNING: %s\\n\", qPrintable(" << java_functional->arguments().last()->argumentName() << "));" << '\n'
                      << INDENT << "        break;" << '\n'
                      << INDENT << "    case QtMsgType::QtFatalMsg:" << '\n'
                      << INDENT << "        printf(\"FATAL: %s\\n\", qPrintable(" << java_functional->arguments().last()->argumentName() << "));" << '\n'
                      << INDENT << "        break;" << '\n'
                      << INDENT << "    }" << '\n';
                }
                s << INDENT << "}" << '\n';
            }
            s << INDENT << "}" << '\n';
            if(function_type){
                if(originalReferenceFunctionType){
                    delete function_type;
                    function_type = originalReferenceFunctionType;
                    s << "*";
                    s << INDENT << "if(__qt_return_value)" << '\n'
                      << INDENT << "    return *__qt_return_value;" << '\n'
                      << INDENT << "else" << '\n'
                      << INDENT << "    " << default_return_statement_qt(function_type, AbstractGenerator::NoOption) << ";" << '\n';
                }else{
                    s << INDENT << "return __qt_return_value;" << '\n';
                }
            }
        }
        s << INDENT << "}" << '\n' << '\n';


        s << INDENT << "void " << shellClassName(java_functional) << "::getFunctional(JNIEnv *";
        if(ftype->isFunctionPointer())
            s << "env";
        s << ", void* result)" << '\n'
          << INDENT << "{" << '\n';
        {
            INDENTATION(INDENT);
            if(ftype->isFunctionPointer()){
                s << INDENT << "jobject __this = " << shellClassName(java_functional) << "::__shell()->getJavaObjectLocalRef(env);" << '\n';
                s << INDENT << "uint hash = QtJambiAPI::getJavaObjectIdentity(env, __this);" << '\n';
                s << INDENT << "*reinterpret_cast<" << java_functional->typeEntry()->qualifiedCppName() << "*>(result) = qtjambi_function_pointer<";
                if(java_functional->typeEntry()->count()!=0){
                    s << QString::number(java_functional->typeEntry()->count());
                }else{
                    s << "14";
                }
                s << ",";
                if(java_functional->type()){
                    writeTypeInfo(s, java_functional->type(), Option(SkipName));
                }else{
                    s << "void";
                }
                s << "(";
                int counter = 0;
                for(const MetaArgument *arg : java_functional->arguments()){
                    if(counter>0)
                        s << ",";
                    writeTypeInfo(s, arg->type(), Option(SkipName));
                    ++counter;
                }
                s << ")>(Functor(*this), hash, &m_functionPointerDeleter, reverseFunctionGetter ? nullptr : &reverseFunctionGetter);" << '\n';
            }else{
                s << INDENT << "*reinterpret_cast<" << java_functional->typeEntry()->qualifiedCppName() << "*>(result) = Functor(*this);" << '\n';
            }
        }
        s << INDENT << "}" << '\n' << '\n';


        s << INDENT << "bool " << shellClassName(java_functional) << "::isFunctionPointer()" << '\n'
          << INDENT << "{" << '\n';
        if(ftype->isFunctionPointer()){
            s << INDENT << "    return true;" << '\n';
        }else{
            s << INDENT << "    return false;" << '\n';
        }
        s << INDENT << "}" << '\n' << '\n';

        s << INDENT << "jobject " << shellClassName(java_functional) << "::resolveFunctional(JNIEnv * env, const void* functionPtr, bool* ok)" << '\n'
          << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "if(functionPtr";
            if(ftype->isFunctionPointer()){
                s << " && reverseFunctionGetter";
            }
            s << "){" << '\n'
              << INDENT << "    const " << java_functional->typeEntry()->qualifiedCppName() << "& function = *reinterpret_cast<const " << java_functional->typeEntry()->qualifiedCppName() << "*>(functionPtr);" << '\n'
              << INDENT << "    if(const " << shellClassName(java_functional) << "::Functor* functor = ";
            if(ftype->isFunctionPointer()){
                s << "reverseFunctionGetter(function)";
            }else{
                s << "function.target<" << shellClassName(java_functional) << "::Functor>()";
            }
            s << "){" << '\n'
              << INDENT << "        if(ok)" << '\n'
              << INDENT << "            *ok = true;" << '\n'
              << INDENT << "        return functor->getJavaObjectLocalRef(env);" << '\n'
              << INDENT << "    }" << '\n'
              << INDENT << "    if(ok)" << '\n'
              << INDENT << "        *ok = !function;" << '\n'
              << INDENT << "}" << '\n'
              << INDENT << "return nullptr;" << '\n';
        }
        s << INDENT << "}" << '\n' << '\n';
    }

    QString functionalClassPackage = java_functional->package();
    QString functionalClassName = java_functional->name();
    if(!(java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
        functionalClassName += "$Impl";
    }
    if(java_functional->enclosingClass()){
        functionalClassName = java_functional->enclosingClass()->name() + "$" + functionalClassName;
        functionalClassPackage = java_functional->enclosingClass()->package();
    }
    QString return_type = java_functional->type() ? jniName(java_functional->type(), Option(EnumAsInts)) : QLatin1String("void");
    QString functionName = java_functional->typeEntry()->functionName().isEmpty() ? QString("call") : java_functional->typeEntry()->functionName();
    if(java_functional->needsCallThrough())
        functionName = QString("%1_native").arg(functionName);

    QString args = "__";

    JNISignatureFormat format = Underscores;

    if (java_functional->needsCallThrough()){
        if(java_functional->typeEntry()->isNativeIdBased()){
            args += "J";
        }
    }

    if (!java_functional->arguments().isEmpty()) {
        for(const MetaArgument *argument : java_functional->arguments()) {
            switch(java_functional->argumentRemoved(argument->argumentIndex() + 1)) {
            case ArgumentRemove_No:{
                    QString javaType;
                    QString modified_type = java_functional->typeReplaced(argument->argumentIndex()+1, &javaType);
                    if(java_functional->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                        QScopedPointer<MetaType> cpy(argument->type()->copy());
                        cpy->setConstant(false);
                        cpy->setReferenceType(MetaType::NoReference);
                        QList<bool> indirections = cpy->indirections();
                        if(!indirections.isEmpty()){
                            indirections.removeLast();
                            cpy->setIndirections(indirections);
                        }
                        MetaBuilder::decideUsagePattern(cpy.get());
                        QString singleType = jni_signature(cpy.get(), format);
                        if(singleType=="jint" || singleType=="int" || singleType=="I"){
                            args += jni_signature("java.nio.IntBuffer", format);
                        }else if(singleType=="jbyte" || singleType=="byte" || singleType=="B"){
                            args += jni_signature("java.nio.ByteBuffer", format);
                        }else if(singleType=="jchar" || singleType=="char" || singleType=="C"){
                            args += jni_signature("java.nio.CharBuffer", format);
                        }else if(singleType=="jshort" || singleType=="short" || singleType=="S"){
                            args += jni_signature("java.nio.ShortBuffer", format);
                        }else if(singleType=="jlong" || singleType=="long" || singleType=="J"){
                            args += jni_signature("java.nio.LongBuffer", format);
                        }else if(singleType=="jfloat" || singleType=="float" || singleType=="F"){
                            args += jni_signature("java.nio.FloatBuffer", format);
                        }else if(singleType=="jdouble" || singleType=="double" || singleType=="D"){
                            args += jni_signature("java.nio.DoubleBuffer", format);
                        }else{
                            args += jni_signature("java.nio.Buffer", format);
                        }
                    }else if(java_functional->useArgumentAsString(argument->argumentIndex() + 1)){
                        args += jni_signature(QStringLiteral(u"java.lang.String"), format);
                    }else if(java_functional->useArgumentAsArray(argument->argumentIndex() + 1)){
                        QScopedPointer<MetaType> array(argument->type()->copy());
                        array->setConstant(false);
                        array->setReferenceType(MetaType::NoReference);
                        array->setTypeUsagePattern(MetaType::ArrayPattern);
                        QScopedPointer<MetaType> cpy(argument->type()->copy());
                        cpy->setConstant(false);
                        cpy->setReferenceType(MetaType::NoReference);
                        QList<bool> indirections = cpy->indirections();
                        if(!indirections.isEmpty()){
                            indirections.removeLast();
                            cpy->setIndirections(indirections);
                        }
                        MetaBuilder::decideUsagePattern(cpy.get());
                        array->setArrayElementType(cpy.get());
                        args += jni_signature(array.get(), format);
                        int lengthParameter = java_functional->utilArgumentIndex(argument->argumentIndex() + 1);
                        if(lengthParameter>0 && lengthParameter<=java_functional->arguments().size()){
                            const MetaArgument *lengthParam = java_functional->arguments()[lengthParameter - 1];
                            if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                                lengthParam = nullptr;
                                for(const MetaArgument *argument : java_functional->arguments()) {
                                    if(argument && argument->argumentIndex()+1==lengthParameter){
                                        lengthParam = argument;
                                    }
                                }
                            }
                            if(lengthParam && java_functional->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                                QString javaType;
                                QString typeReplaced = java_functional->typeReplaced(lengthParam->argumentIndex() + 1, &javaType);
                                if(!javaType.isEmpty()){
                                    args += jni_signature(javaType, format);
                                }else if(typeReplaced.isEmpty()){
                                    if(isCharSequenceSubstitute(lengthParam->type())){
                                        args += jni_signature("java.lang.CharSequence", format);
                                    }else{
                                        args += jni_signature(lengthParam->type(), format);
                                    }
                                }else{
                                    args += jni_signature(annotationFreeTypeName(typeReplaced), format);
                                }
                            }
                        }
                    }else if (!modified_type.isEmpty() || !argument->type()->hasNativeId()) {
                        if(!javaType.isEmpty()){
                            args += jni_signature(javaType, format);
                        }else if (modified_type.isEmpty()){
                            if(java_functional->useArgumentAsSlotContext(argument->argumentIndex() + 1)){
                                args += jni_signature(QStringLiteral(u"io.qt.core.QObject"), format);
                            }else if(isCharSequenceSubstitute(argument->type())){
                                args += jni_signature("java.lang.CharSequence", format);
                            }else{
                                args += jni_signature(argument->type(), format);
                            }
                        }else{
                            args += jni_signature(annotationFreeTypeName(modified_type), format);
                        }
                    } else {
                        args += "J";
                    }
                }
                break;
            default: break;
            }
        }
    }

    s << jni_function_signature(
               functionalClassPackage,
               (java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell) ? functionalClassName : functionalClassName+"$ConcreteWrapper",
               functionName,
               return_type,
               args,
               StandardJNISignature,
               java_functional->hasUniqueJniMethodName()
        );
    s << '\n' << "(JNIEnv *__jni_env, jobject";
    if(java_functional->typeEntry()->isNativeIdBased()){
        s << ", QtJambiNativeID __this_nativeId";
    }else{
        s << " __this";
    }
    for(const MetaArgument *arg : java_functional->arguments()){
        if(java_functional->argumentRemoved(arg->argumentIndex() +1))
            continue;
        bool addArrayOffset = false;
        s << ", ";
        if(java_functional->useArgumentAsString(arg->argumentIndex() + 1)){
            s << "jstring";
        }else if(java_functional->useArgumentAsBuffer(arg->argumentIndex() + 1)){
            s << "jobject";
        }else if(java_functional->useArgumentAsArray(arg->argumentIndex() + 1)){
            QScopedPointer<MetaType> array(arg->type()->copy());
            array->setConstant(false);
            array->setReferenceType(MetaType::NoReference);
            array->setTypeUsagePattern(MetaType::ArrayPattern);
            QScopedPointer<MetaType> cpy(arg->type()->copy());
            cpy->setConstant(false);
            cpy->setReferenceType(MetaType::NoReference);
            QList<bool> indirections = cpy->indirections();
            if(!indirections.isEmpty()){
                indirections.removeLast();
                cpy->setIndirections(indirections);
            }
            MetaBuilder::decideUsagePattern(cpy.get());
            array->setArrayElementType(cpy.get());
            s << jniName(array.get(), Option(UseNativeIds | EnumAsInts));
            addArrayOffset = java_functional->insertUtilArgument(arg->argumentIndex() + 1);
        }else{
            QString javaType;
            QString jniType;
            QString modified_type = java_functional->typeReplaced(arg->argumentIndex() + 1, &javaType, &jniType);
            if(modified_type.isEmpty() && java_functional->useArgumentAsSlotContext(arg->argumentIndex() + 1)){
                modified_type = "io.qt.core.QObject";
            }
            if(!jniType.isEmpty())
                s << jniType;
            else if(!javaType.isEmpty())
                s << jniName(javaType);
            else if(modified_type.isEmpty())
                s << jniName(arg->type(), Option(UseNativeIds | EnumAsInts));
            else
                s << jniName(modified_type);
        }
        s << " " << arg->indexedName();
        if(addArrayOffset){
            s << ", ";
            int lengthParameter = java_functional->utilArgumentIndex(arg->argumentIndex() + 1);
            if(lengthParameter>0 && lengthParameter<=java_functional->arguments().size()){
                const MetaArgument *lengthParam = java_functional->arguments()[lengthParameter - 1];
                if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                    lengthParam = nullptr;
                    for(const MetaArgument *argument : java_functional->arguments()) {
                        if(argument && argument->argumentIndex()+1==lengthParameter){
                            lengthParam = argument;
                        }
                    }
                }
                if(lengthParam && java_functional->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                    QString javaType;
                    QString jniType;
                    QString typeReplaced = java_functional->typeReplaced(lengthParam->argumentIndex() + 1, &javaType, &jniType);
                    if(!jniType.isEmpty())
                        s << jniType;
                    else if(!javaType.isEmpty())
                        s << jniName(javaType);
                    else if(!typeReplaced.isEmpty())
                        s << jniName(annotationFreeTypeName(typeReplaced));
                    else
                        s << jniName(lengthParam->type(), Option(UseNativeIds | EnumAsInts));
                }
            }
            s << " __qt_offset_of_" << arg->indexedName();
        }

    }
    s << ")" << '\n';
    s << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << java_functional->name() << "(...)\")" << '\n';
        if(java_functional->isRethrowExceptions() || java_functional->isBlockExceptions() || java_functional->isNoExcept())
            s << INDENT << "QtJambiExceptionRaiser __qt_exceptionRaiser;" << '\n';
        if (java_functional->type())
            s << INDENT << return_type << " __java_return_value{0};" << '\n';
        QString lines;
        {
            QTextStream s(&lines);
            s << INDENT << "QTJAMBI_TRY {" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << java_functional->typeEntry()->qualifiedCppName() << "* function = ";
                if(java_functional->typeEntry()->isNativeIdBased()){
                    // the cast to T& already throws on null pointer
                    s << "&qtjambi_cast<" << java_functional->typeEntry()->qualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                }else{
                    s << "QtJambiAPI::convertJavaInterfaceToNative<" << java_functional->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                    s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, function);" << '\n';
                }

                for(const MetaArgument *argument : java_functional->arguments()) {
                    switch(java_functional->argumentRemoved(argument->argumentIndex() +1)){
                    case ArgumentRemove_No:
                        if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                                || java_functional->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
                            writeJavaToQt(s,
                                          argument->type(),
                                          "__qt_" + argument->indexedName(),
                                          argument->indexedName(),
                                          nullptr,
                                          java_functional,
                                          argument->argumentIndex() + 1,
                                          Option(UseNativeIds | EnumAsInts), "__jni_env", "__qtjambi_scope");
                            writeOwnership(s, nullptr, java_functional, argument->indexedName(), "__qt_" + argument->indexedName(), argument->argumentIndex() + 1, nullptr, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        }
                        break;
                    case ArgumentRemove_Remove:{
                        if(java_functional->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)){
                            auto argumentType = argument->type();
                            std::unique_ptr<MetaType> replaceType;
                            if(!java_functional->typeReplaced(argument->argumentIndex()+1).isEmpty()){
                                if(!argument->type()->isConstant()
                                        && argument->type()->getReferenceType()==MetaType::RReference){
                                    if(argument->type()->typeEntry()==TypeDatabase::instance()->qvariantType()){
                                        replaceType.reset(argument->type()->copy());
                                        argumentType = replaceType.get();
                                        argumentType->setTypeEntry(TypeDatabase::instance()->findType("QVariant"));
                                        argumentType->setConstant(false);
                                        argumentType->setReferenceType(MetaType::NoReference);
                                    }
                                }
                            }
                            writeJavaToQt(s,
                                          argumentType,
                                          "__qt_" + argument->indexedName(),
                                          argument->indexedName(),
                                          nullptr,
                                          java_functional,
                                          argument->argumentIndex() + 1,
                                          NoOption, "__jni_env",
                                          "__qtjambi_scope");
                            break;
                        }else{
                            // default value;
                        }
                    }
                    default: break;
                    }
                }

                if (java_functional->type()) {
                    const QString qt_return_value = "__qt_return_value";
                    const QString java_return_value = "__java_return_value";
                    bool noConversion = false;
                    if((java_functional->type()->isPrimitive() || java_functional->type()->isPrimitiveChar())
                            && java_functional->typeReplaced(0).isEmpty()
                            && !java_functional->hasConversionRule(TS::NativeCode, 0)
                             && (java_functional->type()->typeEntry()->qualifiedCppName()=="int"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="double"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="float"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="char"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="short"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="bool"
                                 || java_functional->type()->typeEntry()->qualifiedCppName()=="long long")){
                        s << java_return_value << " = ";
                        noConversion = true;
                    }else {
                        s << INDENT;
                        writeTypeInfo(s, java_functional->type(), EnumAsInts);
                        s << " " << qt_return_value << " = ";
                    }
                    if(java_functional->type()->isEnum()){
                        uint size = static_cast<const EnumTypeEntry*>(java_functional->type()->typeEntry())->size();
                        s << "qint" << size << "(";
                    }

                    s << "(*function)(";
                    writeFunctionCallArguments(s, java_functional, "__qt_");
                    s << ")";
                    if(java_functional->type()->isEnum()){
                        s << ")";
                    }
                    s << ";" << '\n';
                    if(!noConversion){
                        writeQtToJava(s, java_functional->type(), qt_return_value, java_return_value,
                                      nullptr, nullptr, 0, Option(NoTmpVariable | EnumAsInts),
                                      "__jni_env", "__qtjambi_scope");
                        writeOwnership(s, nullptr, java_functional, java_return_value, qt_return_value, 0, nullptr, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    }
                } else {
                    s << INDENT << "(*function)(";
                    writeFunctionCallArguments(s, java_functional, "__qt_");
                    s << ");" << '\n';
                }
                if(java_functional->isRethrowExceptions() || java_functional->isBlockExceptions() || java_functional->isNoExcept())
                    s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
            }
            s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn) {" << '\n';
            s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
            s << INDENT << "} QTJAMBI_TRY_END" << '\n';
        }
        if(lines.contains("__qtjambi_scope")){
            s << INDENT << "QtJambiScope __qtjambi_scope(";
            if(java_functional->typeEntry()->isNativeIdBased()){
                s << "__this_nativeId";
            }else{
                s << "__jni_env, __this";
            }
            s << ");" << '\n';
        }
        s << lines;
        if(return_type!="void")
            s << INDENT << "return __java_return_value;" << '\n';
    }
    s << "}" << '\n' << '\n';

    if(!(java_functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)){
        s << jni_function_signature(
                   functionalClassPackage,
                   functionalClassName,
                   "initialize_native",
                   "void"
            );
        s << '\n' << "(JNIEnv *__jni_env, jclass __jni_class, jobject __jni_object)" << '\n'
          << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << shellClassName(java_functional) << "\")" << '\n';
            s << INDENT << "QTJAMBI_TRY {" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_" << CppGenerator::toIdString(java_functional->typeEntry()->name())
                            << ", sizeof(" << shellClassName(java_functional)
                            << "), alignof(" << shellClassName(java_functional)
                            << "), typeid(" << java_functional->typeEntry()->qualifiedCppName()
                            << "), 0, true, &__qt_delete_" << CppGenerator::toIdString(java_functional->typeEntry()->name()) << ");" << '\n';
            }
            s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn) {" << '\n';
            s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
            s << INDENT << "} QTJAMBI_TRY_END" << '\n';
        }
        s << "}" << '\n' << '\n';

        if(ftype->isFunctionPointer()){
            s << "std::function<const " << shellClassName(java_functional) << "::Functor*(" << java_functional->typeEntry()->qualifiedCppName() << ")> "
              << shellClassName(java_functional) << "::reverseFunctionGetter = std::function<const " << shellClassName(java_functional) << "::Functor*(" << java_functional->typeEntry()->qualifiedCppName() << ")>();" << '\n' << '\n';
        }
    }

    writeMetaInfo(s, java_functional);

    writeCodeInjections(s, java_functional->typeEntry(), CodeSnip::End, TS::NativeCode);

    if(java_functional->enclosingClass() && !java_functional->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
        s << '\n' << "#endif // " << java_functional->enclosingClass()->typeEntry()->ppCondition() << '\n' << '\n';
    }
    if(java_functional->hasDeprecation()){
        s << '\n' << "QT_WARNING_POP" << '\n' << '\n';
    }

    QString pro_file_name = priGenerator->subDirectoryForClass(java_functional, PriGenerator::CppDirectory) + "/generated.pri";
    priGenerator->addSource(pro_file_name, fileNameForFunctional(java_functional));
}

QString CppImplGenerator::filterIncludes(const QString& preamble, const MetaClass *java_class, const TypeSystemTypeEntry* library) const{
    if(!library)
        return preamble;
    const QSet<const TypeSystemTypeEntry*> available = database()->availableTypeSystems(library);
    // includes explicitly assigned to the native libraries of sub type systems
    QHash<QString,const TypeSystemTypeEntry*> assignedIncludes;
    if(const TypeSystemTypeEntry* classTypeSystem = database()->findTypeSystem(java_class->targetTypeSystem())){
        for(const TypeSystemTypeEntry* subTypeSystem : classTypeSystem->packageTypeSystem()->subTypeSystems()){
            for(const TypeSystemTypeEntry::NativeFunctions& nativeFunctions : subTypeSystem->nativeFunctions()){
                if(nativeFunctions.className==java_class->qualifiedCppName()){
                    for(const QString& include : nativeFunctions.includes)
                        assignedIncludes[include] = subTypeSystem;
                }
            }
        }
    }
    // the type system of a Qt (or QtJambi) module
    auto moduleTypeSystem = [this](QString module) -> const TypeSystemTypeEntry* {
        if(module.startsWith(QStringLiteral(u"QtJambi")))
            module = QStringLiteral(u"Qt") + module.mid(7);
        if(module.isEmpty() || module==QStringLiteral(u"Qt"))
            return nullptr;
        if(const TypeSystemTypeEntry* ts = database()->typeSystemsByQtLibrary().value(module))
            return ts;
        // feature configuration headers, e.g. qtgui-config.h
        for(auto iter = database()->typeSystemsByQtLibrary().constKeyValueBegin(); iter!=database()->typeSystemsByQtLibrary().constKeyValueEnd(); ++iter){
            if(iter->first.compare(module, Qt::CaseInsensitive)==0)
                return iter->second;
        }
        return nullptr;
    };
    static const QRegularExpression includeExpression(QStringLiteral(u"^\\s*#\\s*include\\s*[<\"]([^>\"]+)[>\"]"));
    QStringList lines = preamble.split(u'\n');
    for(QString& line : lines){
        QRegularExpressionMatch match = includeExpression.match(line);
        if(!match.hasMatch())
            continue;
        const QString path = match.captured(1);
        bool keep = true;
        if(const TypeSystemTypeEntry* owner = assignedIncludes.value(path)){
            if(owner!=library){
                QSet<const TypeSystemTypeEntry*> required = database()->availableTypeSystems(owner);
                required.remove(owner);
                keep = available.contains(required);
            }
        }else{
            QString module;
            if(path.contains(u'/')){
                module = path.section(u'/', 0, 0);
            }else if(path.endsWith(QStringLiteral(u"-config.h"))){
                module = path.chopped(9);
            }
            if(const TypeSystemTypeEntry* ts = moduleTypeSystem(module))
                keep = available.contains(ts);
        }
        if(!keep)
            line = QStringLiteral(u"// not available in this library: ") + line;
    }
    return lines.join(u'\n');
}

void CppImplGenerator::write(QTextStream &out, const MetaClass *java_class, int) {
    bool shellClass = java_class->generateShellClass();
    bool instantiateShellClass = java_class->instantiateShellClass();
#if 0
    {
        QString fileName("written_classes_cpp.log");
        QFile file(fileName);
        QFile::OpenMode flags(QFile::WriteOnly);
        if(file.exists()){
            flags.setFlag(QFile::Append);
        }
        if (file.open(flags)) {
            QTextStream s(&file);
            s << java_class->typeEntry()->qualifiedCppName() << '\n';
            file.close();
        }
    }
#endif

    QSet<QString> included;
    bool shouldGenerateHeaders = CppHeaderGenerator::shouldGenerateHeaders(java_class);
    // The includes are kept for the files of functions whose native bindings belong to a sub type system (NativeLibrary).
    QString preamble;
    {
    QTextStream s(&preamble);
    if(java_class->hasDeprecation()){
        writeInclude(s, Include(Include::IncludePath, "QtCore/qcompilerdetection.h"), included);
        s << "QT_WARNING_PUSH" << '\n'
          << "QT_WARNING_DISABLE_DEPRECATED" << '\n' << '\n';
    }
    if (shouldGenerateHeaders){
        QString file;
        if(java_class->typeEntry()->designatedInterface() && java_class->enclosingClass()){
            file = java_class->enclosingClass()->name().replace(u'$', u'_');
        }else{
            file = java_class->name().replace(u'$', u'_');
        }
        writeInclude(s, Include(Include::LocalPath, QStringLiteral(u"%1_shell.h").arg(file)), included);
        {
            QString unused;
            QTextStream s(&unused);
            if(!java_class->typeEntry()->precompiledHeader().isEmpty())
                writeInclude(s, Include(Include::LocalPath, java_class->typeEntry()->precompiledHeader()), included);
            writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/QtGlobal")), included);
            if(java_class->enclosingClass()){
                if(!java_class->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
                    if(auto ts = database()->findTypeSystem(java_class->enclosingClass()->typeEntry()->targetTypeSystem())){
                        const QString& lib = ts->qtLibrary();
                        if(!lib.isEmpty())
                            writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"%1/%2").arg(lib, lib)), included);
                    }
                }
                writeInclude(s, java_class->enclosingClass()->typeEntry()->include(), included);
            }
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                if(auto ts = database()->findTypeSystem(java_class->typeEntry()->targetTypeSystem())){
                    const QString& lib = ts->qtLibrary();
                    if(!lib.isEmpty())
                        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"%1/%2").arg(lib, lib)), included);
                }
            }
            writeInclude(s, java_class->typeEntry()->include(), included);
            writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QtJambiAPI")), included);
        }
    }else{
        bool hasPch = !java_class->typeEntry()->precompiledHeader().isEmpty();
        QString nonincludeBase;
        if(hasPch){
            if(auto ts = database()->findTypeSystem(java_class->typeEntry()->targetTypeSystem())){
                nonincludeBase = ts->qtLibrary()+"/";
            }
            writeInclude(s, Include(Include::LocalPath, java_class->typeEntry()->precompiledHeader()), included);
        }
        {
            IncludeList includes = java_class->typeEntry()->extraIncludes();
            if(java_class->typeEntry()->designatedInterface()){
                includes << java_class->typeEntry()->designatedInterface()->extraIncludes();
            }
            std::sort(includes.begin(), includes.end());
            for(const Include& icl : std::as_const(includes)){
                if(icl.suppressed)
                    writeInclude(s, icl, included);
            }
        }
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/QtGlobal")), included);
        CppHeaderGenerator::writeInjectedCode(s, java_class, {CodeSnip::Position1});
        {
            QStringView inc = java_class->typeEntry()->include().name;
            if(!hasPch || nonincludeBase.isEmpty() || !(inc.startsWith(nonincludeBase) && !inc.mid(nonincludeBase.length()).contains('/'))){
                if(!java_class->typeEntry()->ppCondition().isEmpty()){
                    if(auto ts = database()->findTypeSystem(java_class->typeEntry()->targetTypeSystem())){
                        const QString& lib = ts->qtLibrary();
                        if(!lib.isEmpty())
                            writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"%1/%2").arg(lib, lib)), included);
                    }
                }
                writeInclude(s, java_class->typeEntry()->include(), included);
            }
        }
    }
    writeExtraIncludes(s, java_class, java_class->typeEntry()->extraIncludes(), included, true);
    if (!shouldGenerateHeaders){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QtJambiAPI")), included);
    }
    if(java_class->typeEntry()->isNativeInterface() || (java_class->extractInterface() && java_class->extractInterface()->typeEntry()->isNativeInterface())){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/CoreAPI")), included);
    }
    writeExtraIncludes(s, java_class, java_class->typeEntry()->extraIncludes(), included);
    if(java_class->isQWindow()
        || java_class->isQWidget()
        || java_class->isQAction()
        || (java_class->typeEntry()->isThreadAffine() && java_class->typeEntry()->threadAffinity()==QStringLiteral(u"pixmap"))){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/GuiAPI")), included);
    }
    if(java_class->hasPaintMethod()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/AboutToPaint")), included);
    }
    if(java_class->typeEntry()->isQAbstractItemModel()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/ModelAPI")), included);
    }
    if(java_class->isQWindow()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QNativeEvent")), included);
    }
    if(java_class->typeEntry()->isIterator()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/ContainerAPI")), included);
    }
    if(java_class->typeEntry()->isQThread()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/ThreadAPI")), included);
    }
    writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/RegistryAPI")), included);

    writeExtraIncludes(s, java_class, java_class->typeEntry()->extraImplIncludes(), included);
    // writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/Cast")), included);
    s << '\n';
    }
    // classes with functions in native libraries of sub type systems: each file keeps the includes its library is able to use
    bool hasNativeLibraryFunctions = false;
    for(const MetaFunction *function : java_class->functions()){
        if(!function->nativeTypeSystem().isEmpty() && function->implementingClass()==java_class){
            hasNativeLibraryFunctions = true;
            break;
        }
    }
    for(const MetaField *field : java_class->fields()){
        if(!field->nativeTypeSystem().isEmpty())
            hasNativeLibraryFunctions = true;
    }
    for(const MetaEnum *enm : java_class->enums()){
        if(!enm->nativeTypeSystem().isEmpty())
            hasNativeLibraryFunctions = true;
    }
    if(hasNativeLibraryFunctions)
        out << filterIncludes(preamble, java_class, database()->findTypeSystem(java_class->targetTypeSystem()));
    else
        out << preamble;
    QTextStream& s = out;
    // native bindings of functions belonging to sub type systems (NativeLibrary), by type system
    QMap<QString,QString> subTypeSystemFunctions;

    writeClassCodeInjections(s, java_class, CodeSnip::Beginning);
    if(!java_class->isNamespace()
            && !java_class->typeEntry()->isIterator()
            && !java_class->typeEntry()->isDestructorPrivate()
            && !java_class->hasJustPrivateConstructors()
            && !java_class->hasUnimplmentablePureVirtualFunction()
            && (java_class->generateShellClass() || java_class->typeEntry()->isDestructorPublic())
            ){
        s << "// destruct " << (instantiateShellClass ? shellClassName(java_class) : java_class->fullQualifiedCppName()) << '\n'
          << "void __qt_destruct_" << CppGenerator::toIdString(java_class->typeEntry()->qualifiedCppName());
        s << "(void* ptr)" << '\n'
          << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"destruct " << java_class->fullQualifiedCppName() << "\")" << '\n';
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                s << '\n' << "#if " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
            }
            QString codeInjections;
            {
                QTextStream s2(&codeInjections);
                writeCodeInjections(s2, java_class->typeEntry(), CodeSnip::Beginning, TS::DestructorFunction);
            }
            if(instantiateShellClass){
                if(!codeInjections.isEmpty()){
                    s << codeInjections.replace("%this", "ptr");
                    if(QStringView(codeInjections).trimmed().endsWith(QStringView(u"else")))
                        s << "    ";
                }
                s << INDENT << "reinterpret_cast<" << shellClassName(java_class) << "*>(ptr)->~" << shellClassName(java_class).split("::").last() << "();" << '\n';
            }else{
                if(java_class->isTypeAlias() && java_class->templateBaseClass()){
                    if(!codeInjections.isEmpty()){
                        s << codeInjections.replace("%this", "ptr");
                        if(QStringView(codeInjections).trimmed().endsWith(QStringView(u"else")))
                            s << "    ";
                    }
                    s << INDENT << "reinterpret_cast<" << java_class->fullQualifiedCppName() << "*>(ptr)->~" << java_class->templateBaseClass()->qualifiedCppName().split("::").last() << "();" << '\n';
                }else if(java_class->qualifiedCppName().contains("::") && java_class->templateBaseClass()){
                    s << INDENT << "typedef " << java_class->qualifiedCppName() << " DESTRUCTOR;" << '\n';
                    if(!codeInjections.isEmpty()){
                        s << codeInjections.replace("%this", "ptr");
                        if(QStringView(codeInjections).trimmed().endsWith(QStringView(u"else")))
                            s << "    ";
                    }
                    s << INDENT << "reinterpret_cast<" << java_class->qualifiedCppName() << "*>(ptr)->~DESTRUCTOR();" << '\n';
                }else{
                    if(!codeInjections.isEmpty()){
                        s << codeInjections.replace("%this", "ptr");
                        if(QStringView(codeInjections).trimmed().endsWith(QStringView(u"else")))
                            s << "    ";
                    }
                    if(java_class->typeEntry()->isDestructorProtected()){
                        s << INDENT << "reinterpret_cast<" << (java_class->typeEntry()->designatedInterface() ? java_class->extractInterface()->name() : java_class->name()) << "_access*>(ptr)->~" << java_class->fullQualifiedCppName().split("::").last() << "_access();" << '\n';
                    }else{
                        s << INDENT << "reinterpret_cast<" << java_class->fullQualifiedCppName() << "*>(ptr)->~" << java_class->fullQualifiedCppName().split("::").last() << "();" << '\n';
                    }
                }
            }
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                s << '\n' << "#else" << '\n';
                s << INDENT << "Q_UNUSED(ptr)" << '\n';
                s << '\n' << "#endif // " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
            }
        }
        s << "}" << '\n' << '\n';
    }
    writeClassCodeInjections(s, java_class, CodeSnip::Position1);

    if(!java_class->typeEntry()->ppCondition().isEmpty()){
        s << '\n' << "#if " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
    }

    QList<const MetaFunction *> signalsInTargetLang;

    for(const MetaFunction* signal : java_class->cppSignalFunctions()){
        if (!signal->hasUnresolvedTemplateTypes() && signal->declaringClass() == java_class)
            signalsInTargetLang << signal;
    }

    if(!signalsInTargetLang.isEmpty() && java_class->has_Q_OBJECT()){
        for(int i=0; i<signalsInTargetLang.size(); ++i){
            const MetaFunction* f = signalsInTargetLang.at(i);
            QStringList pps = getFunctionPPConditions(f);
            if(!f->declaringClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(f->declaringClass()->typeEntry()->ppCondition())){
                if(pps.isEmpty() || !f->declaringClass()->typeEntry()->ppCondition().contains("|"))
                    pps << f->declaringClass()->typeEntry()->ppCondition();
                else
                    pps << "(" + f->declaringClass()->typeEntry()->ppCondition() + ")";
            }
            pps.removeAll(java_class->typeEntry()->ppCondition());
            QString function_name = f->originalName().replace(' ', '_');
            QString argumentList;
            {
                QTextStream __s(&argumentList);
                writeFunctionArguments(__s, f->arguments(), f, Option(SkipName), int(f->arguments().size()));
            }
            s << "int __signal_method_indexes_" << CppGenerator::toIdString(java_class->qualifiedCppName()) << "_" << i << "(){" << '\n';
            if(!pps.isEmpty()){
                s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
            }
            s << "    static int result = ";
            if(java_class->queryFunctionsByOriginalName(f->originalName()).size()>1){
                if(f->isPrivateSignal()){
                    s << f->declaringClass()->typeEntry()->qualifiedCppName()
                      << "::staticMetaObject.indexOfMethod(\"" << function_name << "("
                      << argumentList << ")\");" << '\n';
                }else{
                    s << "QMetaMethod::fromSignal(";
                    if(java_class->queryFunctionsByOriginalName(f->originalName()).size()>1){
                        s << "QOverload<" << argumentList << ">::of(";
                    }
                    s << "&" << f->declaringClass()->typeEntry()->qualifiedCppName() << "::" << function_name;
                    if(java_class->queryFunctionsByOriginalName(f->originalName()).size()>1){
                        s << ")";
                    }
                    s << ").methodIndex();" << '\n';
                }
            }else{
                s << "QMetaMethod::fromSignal(";
                s << "&" << f->declaringClass()->typeEntry()->qualifiedCppName() << "::" << function_name;
                s << ").methodIndex();" << '\n';
            }
            s << "    return result;" << '\n';
            if(!pps.isEmpty()){
                s << "#else" << '\n';
                s << "        return -1;" << '\n';
                s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
            }
            s << "}" << '\n' << '\n';
        }
    }

    writeDeleteAndOwnerFunction(s, java_class);

    bool isInterface = false;
    for(const MetaClass* iface : java_class->interfaces()){
        ImplementorTypeEntry * origin = static_cast<const InterfaceTypeEntry *>(iface->typeEntry())->origin();
        if(origin==java_class->typeEntry()){
            isInterface = true;
            break;
        }
    }

    MetaFunctionList functionsInTargetLang;

    for(MetaFunction *function : java_class->functionsInTargetLang()) {
        if (
            !function->isConstructor()
            && !function->isEmptyFunction()
            && !function->hasUnresolvedTemplateTypes()
            )
            functionsInTargetLang << function;
    }
    for(MetaFunction *function : java_class->queryFunctions(MetaClass::NormalFunctions
                                                                       | MetaClass::AbstractFunctions
                                                                       | MetaClass::NotRemovedFromTargetLang)) {
        if (function->implementingClass() != java_class &&
                !function->hasUnresolvedTemplateTypes() ) {
            functionsInTargetLang << function;
        }
    }

    writeClassCodeInjections(s, java_class, CodeSnip::Position2);
    if (shellClass) {
        bool has_virtual_functions = !java_class->virtualFunctions().isEmpty();
        if(instantiateShellClass){
            s << "QtJambiShell* " << shellClassName(java_class) << "::__shell() const { return *reinterpret_cast<QtJambiShell**>( quintptr(this) + sizeof(" << shellClassName(java_class) << ") ); }" << '\n' << '\n';
            if(has_virtual_functions){
                if(java_class->hasVirtualDestructor()){
                    s << "jmethodID " << oshellClassName(java_class)
                        << "::__shell_javaMethod(int pos) const { return " << shellClassName(java_class) << "::__shell()->javaMethod(typeid(" << java_class->qualifiedCppName() << "), pos); }" << '\n' << '\n';
                    if(java_class->typeEntry()->isQAbstractItemModel())
                        s << "ModelData* " << oshellClassName(java_class)
                          << "::__shell_modelData() const {" << '\n'
                          << "    QtJambiModelShell* modelShell = dynamic_cast<QtJambiModelShell*>(" << shellClassName(java_class) << "::__shell());" << '\n'
                          << "    return modelShell ? modelShell->modelData() : nullptr;" << '\n'
                          << "}" << '\n' << '\n';
                }else{
                    s << "jmethodID " << shellClassName(java_class)
                        << "::__shell_javaMethod(int pos) const { return " << shellClassName(java_class) << "::__shell()->javaMethod(typeid(" << java_class->qualifiedCppName() << "), pos); }" << '\n' << '\n';
                }
            }
        }

        if(!java_class->typeEntry()->isDestructorPrivate() && instantiateShellClass){
            s << "// emitting (writeShellDestructor)" << '\n';
            writeShellDestructor(s, java_class);
            s << "// emitting (writeShellConstructor)" << '\n';
            for(MetaFunction *function : java_class->functions()) {
                if (function->functionType()==MetaFunction::ConstructorFunction &&
                        !function->isPrivate() &&
                        !function->hasUnresolvedTemplateTypes()){
                    QStringList ppConditions;
                    for(const MetaArgument *argument : function->arguments()) {
                        if(function->argumentRemoved(argument->argumentIndex()+1)!=ArgumentRemove_No){
                            if(!argument->type()->typeEntry()->ppCondition().isEmpty() && !ppConditions.contains(argument->type()->typeEntry()->ppCondition())){
                                ppConditions << argument->type()->typeEntry()->ppCondition();
                            }
                            for(const MetaType* inst : argument->type()->instantiations()){
                                if(!inst->typeEntry()->ppCondition().isEmpty() && !ppConditions.contains(inst->typeEntry()->ppCondition())){
                                    ppConditions << inst->typeEntry()->ppCondition();
                                }
                            }
                        }
                    }
                    if(!java_class->typeEntry()->ppCondition().isEmpty()){
                        ppConditions.removeAll(java_class->typeEntry()->ppCondition());
                    }
                    ppConditions << getFunctionPPConditions(function);
                    if(!ppConditions.isEmpty()){
                        for (int i=0; i<ppConditions.size(); ++i) {
                            if(ppConditions[i].contains(QStringLiteral(u"||"))){
                                ppConditions[i] = QStringLiteral(u"(%1)").arg(ppConditions[i]);
                            }
                        }
                        s << '\n' << "#if " << ppConditions.join(" && ") << '\n' << '\n';
                    }
                    writeShellConstructor(s, isInterface, function, Option(SkipRemovedArguments | PlainShell));
                    if(!ppConditions.isEmpty()){
                        s << '\n' << "#endif //" << ppConditions.join(" && ") << '\n' << '\n';
                    }
                }
            }
        }

        if(instantiateShellClass){
            if(!java_class->isAbstract()){
                s << "void " << shellClassName(java_class) << "::operator delete(void * ptr) noexcept {" << '\n'
                  << "    reinterpret_cast<" << shellClassName(java_class) << "*>(ptr)->" << shellClassName(java_class) << "::__shell()->tryDeleteShell(typeid(" << java_class->typeEntry()->qualifiedCppName() << "));" << '\n'
                  << "}" << '\n' << '\n';
                if(java_class->isQObject()){
                    s << "void " << mshellClassName(java_class) << "::operator delete(void * ptr) noexcept {" << '\n'
                      << "    reinterpret_cast<" << mshellClassName(java_class) << "*>(ptr)->" << mshellClassName(java_class) << "::__shell()->tryDeleteShell(typeid(" << java_class->typeEntry()->qualifiedCppName() << "));" << '\n'
                      << "}" << '\n' << '\n';
                }
            }
            if(has_virtual_functions && java_class->hasVirtualDestructor()){
                s << "void " << oshellClassName(java_class) << "::operator delete(void * ptr) noexcept {" << '\n'
                  << "    reinterpret_cast<" << oshellClassName(java_class) << "*>(ptr)->" << oshellClassName(java_class) << "::__shell()->tryDeleteShell(typeid(" << java_class->typeEntry()->qualifiedCppName() << "));" << '\n'
                  << "}" << '\n' << '\n';
            }

            if (java_class->isQObject() && java_class->qualifiedCppName()!="QDBusInterface") {
                s << "// emitting (writeQObjectFunctions)" << '\n';
                writeQObjectFunctions(s, java_class);
            }
        }

        // Virtual overrides
        s << "// emitting Virtual overrides (virtualFunctions)" << '\n';
        MetaFunctionList virtualFunctions = java_class->virtualFunctions();
        for (int pos = 0; pos < virtualFunctions.size(); ++pos) {
            const MetaFunction *function = virtualFunctions.at(pos);
            if(!function->hasUnresolvedTemplateTypes() && (!function->wasPrivate() || function->isAbstract()))
                writeShellFunction(s, function, java_class, pos);
        }

        // Functions in shell class
        s << "// emitting Functions in shell class (nonVirtualShellFunctions)" << '\n';
        MetaFunctionList shellFunctions = java_class->nonVirtualShellFunctions();
        for (int i = 0; i < shellFunctions.size(); ++i) {
            const MetaFunction *function = shellFunctions.at(i);
            if(!function->hasUnresolvedTemplateTypes())
                writeShellFunction(s, function, java_class, -1);
        }

        // Write public overrides for functions that are protected in the base class
        // so they can be accessed from the native callback
        s << "// emitting Public Override Functions (publicOverrideFunctions)" << '\n';
        for(MetaFunction *function : java_class->publicOverrideFunctions()) {
            if((functionsInTargetLang.contains(function) || signalsInTargetLang.contains(function))
                    && !function->isProxyCall()){
                writePublicFunctionOverride(s, function, java_class);
            }
        }

        // Write virtual function overries used to decide on static/virtual calls
        s << "// emitting Virtual Override Functions (virtualOverrideFunctions)" << '\n';
        for(MetaFunction *function : java_class->virtualOverrideFunctions()) {
            if(!function->hasUnresolvedTemplateTypes()
                    && (function->implementingClass()==java_class
                        || function->implementingClass()==java_class->extractInterface()
                        || ( (java_class->isAbstract() || java_class->isInterface()) && function->isAbstract() ))
                    && !(function->isRemovedFrom(java_class, TS::TargetLangCode)
                         || function->isRemovedFrom(function->declaringClass(), TS::TargetLangCode)
                         )){
                writeVirtualFunctionOverride(s, function, java_class);
            }
        }

        // protected enums are registered by their static type entries via the _access typedefs (see writeMetaInfo)
    }
    writeClassCodeInjections(s, java_class, CodeSnip::Position3);

    if(!java_class->typeEntry()->ppCondition().isEmpty()){
        s << '\n' << "#endif // " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
    }

    if(!java_class->typeEntry()->isIterator()){
        s << "// emitting (writeConstructors)" << '\n';
        if(!java_class->hasUnimplmentablePureVirtualFunction()){
            for(const MetaFunction *function : java_class->queryFunctions(MetaClass::Constructors
                                                                           | MetaClass::Visible
                                                                           | (java_class->isInterface() ? 0 : MetaClass::ClassImplements)
                                                                           | (java_class->isFinal() ? MetaClass::WasPublic : 0))){
                if(!function->isEmptyFunction()
                    && !function->hasUnresolvedTemplateTypes()){
                    writeFinalConstructor(s, function, java_class);
                }
            }
        }

        s << "// emitting  (functionsInTargetLang writeFinalFunction)" << '\n';
        for(const MetaFunction *function : std::as_const(functionsInTargetLang)) {
            if(!function->nativeTypeSystem().isEmpty() && function->implementingClass()==java_class){
                QTextStream fs(&subTypeSystemFunctions[function->nativeTypeSystem()]);
                writeFinalFunction(fs, function, java_class);
                continue;
            }
            writeFinalFunction(s, function, java_class);
        }

        // Field accessors
        {
            bool hasFields = false;
            for(MetaField *field : java_class->fields()) {
                if (field->wasPublic() || (field->wasProtected() && !java_class->isFinal() && java_class->generateShellClass())){
                    if(!field->nativeTypeSystem().isEmpty()){
                        // accessors located in the native library of a sub type system (NativeLibrary)
                        QTextStream fs(&subTypeSystemFunctions[field->nativeTypeSystem()]);
                        writeFieldAccessors(fs, field);
                        continue;
                    }
                    if(!hasFields)
                        s << "// emitting Field accessors (writeFieldAccessors)" << '\n';
                    hasFields = true;
                    writeFieldAccessors(s, field);
                }
            }
        }

        writeCustomStructors(s, java_class->typeEntry());

        s << "// emitting (writeJavaLangObjectOverrideFunctions)" << '\n';
        writeJavaLangObjectOverrideFunctions(s, java_class);

        if (java_class->hasCloneOperator()) {
            s << "// emitting (writeCloneFunction)" << '\n';
            writeCloneFunction(s, java_class);
        }

        QList<const MetaType *> instantiations;
        if(const ContainerTypeEntry* ctype = java_class->findContainerSuperClass(&instantiations)){
            switch(ctype->type()){
            case ContainerTypeEntry::MultiMapContainer:
            case ContainerTypeEntry::MapContainer:
                if(instantiations.size()>1){
                    s << '\n'
                      << INDENT << jni_function_signature(java_class->package(), java_class->name(), "lessThan", "jboolean")
                      << "(JNIEnv *__jni_env, jobject";
                    s << ", " << instantiations.at(0)->typeEntry()->jniName() << " key1";
                    s << ", " << instantiations.at(0)->typeEntry()->jniName() << " key2";
                    s << INDENT << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "bool __java_return_value = false;" << '\n'
                          << INDENT << "QTJAMBI_TRY{" << '\n';
                        {
                            INDENTATION(INDENT);
                            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                                s << '\n' << "#if " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
                            }
                            s << INDENT;
                            writeJavaToQt(s, instantiations.at(0), "_qt_key1", "key1", nullptr, nullptr, 0, Option(), "__jni_env");
                            s << INDENT;
                            writeJavaToQt(s, instantiations.at(0), "_qt_key2", "key2", nullptr, nullptr, 0, Option(), "__jni_env");
                            //s << INDENT << "return qMapLessThanKey<";
                            //writeTypeInfo(s, instantiations.at(0), Option());
                            //s << ">(_qt_key1, _qt_key2);" << '\n';
                            s << INDENT << "__java_return_value = _qt_key1 < _qt_key2;" << '\n';
                            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                                s << "#else" << '\n'
                                  << INDENT << "Q_UNUSED(key1)"
                                  << INDENT << "Q_UNUSED(key2)"
                                  << "#endif //" << java_class->typeEntry()->ppCondition() << '\n' << '\n';
                            }
                        }
                        s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                        s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                        s << INDENT << "}QTJAMBI_TRY_END" << '\n'
                          << INDENT << "return __java_return_value;" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                break;
            default: break;
            }
        }

        for(const MetaEnum *java_enum : java_class->enums()){
            if(!java_enum->isPrivate() && (java_enum->typeEntry()->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)!=TypeEntry::GenerateNothing){
                for(MetaEnumValue *enum_value : java_enum->values()){
                    if (java_enum->typeEntry()->isEnumValueRemoveRejected(enum_value->name()))
                        continue;
                    if(enum_value->value().userType()==QMetaType::QString){
                        QString jtype;
                        switch(java_enum->typeEntry()->size()){
                        case 8:
                            jtype = "jbyte";
                            break;
                        case 16:
                            jtype = "jshort";
                            break;
                        case 64:
                            jtype = "jlong";
                            break;
                        default:
                            jtype = "jint";
                            break;
                        }
                        QString javaQual = java_enum->typeEntry()->javaQualifier();
                        s << "// emitting  (functionsInTargetLang writePlacementConstructor)" << '\n'
                          << jni_function_signature(java_enum->package(),
                                                    javaQual.isEmpty() ? java_enum->typeEntry()->targetLangName() : javaQual + '$' + java_enum->typeEntry()->targetLangName(),
                                                    "value_" + enum_value->name(),
                                                    jtype) << '\n'
                          << "(JNIEnv *, jclass) {" << '\n'
                          << "    return " << jtype << "(";
                        if(!java_enum->typeEntry()->isScopedEnum()){
                            QStringList qname = java_enum->typeEntry()->qualifiedCppName().split("::");
                            qname.takeLast();
                            s << qname.join("::") << "::";
                        }
                        s << enum_value->cppName() << ");" << '\n'
                          << "}" << '\n' << '\n';
                    }
                }
            }
        }
    }else{
        writeFinalIteratorFunctions(s, java_class);
        s << "// emitting  (functionsInTargetLang writeFinalFunction)" << '\n';
        for(const MetaFunction *function : std::as_const(functionsInTargetLang)) {
            if(function->isConstructor())
                continue;
            switch(function->operatorType()){
            case OperatorType::Dec:
            case OperatorType::Inc:
            case OperatorType::MemberOfPointer:
            case OperatorType::Plus:
            case OperatorType::PlusAssign:
            case OperatorType::Minus:
            case OperatorType::MinusAssign:
            case OperatorType::Assign:
            case OperatorType::Subscript:
            case OperatorType::Equals:
            case OperatorType::Less:
            case OperatorType::LessOrEquals:
            case OperatorType::GreaterOrEquals:
            case OperatorType::Greater:
                continue;
            default:
                 break;
            }
            if(java_class->typeAliasType()
                    && java_class->typeAliasType()->typeEntry()->isContainer()
                    && static_cast<const ContainerTypeEntry*>(java_class->typeAliasType()->typeEntry())->type()==ContainerTypeEntry::QKeyValueIterator){
                if(function->operatorType()==OperatorType::Times && function->arguments().isEmpty())
                    continue;
                if(function->arguments().isEmpty()){
                    if(function->name()=="key")
                        continue;
                    if(function->name()=="value")
                        continue;
                }
            }else{
                switch(java_class->iteratorInstantiations().size()){
                case 1:
                    if(function->operatorType()==OperatorType::Times)
                        continue;
                    break;
                case 2:
                    if(function->arguments().isEmpty()){
                        if(function->name()=="key")
                            continue;
                        if(function->name()=="value")
                            continue;
                    }
                    break;
                }
            }
            writeFinalFunction(s, function, java_class);
        }
    }

    writeClassCodeInjections(s, java_class, CodeSnip::End);

    writeMetaInfo(s, java_class, signalsInTargetLang, isInterface);

    if(java_class->hasDeprecation()){
        s << '\n' << "QT_WARNING_POP" << '\n' << '\n';
    }

    QString pro_file_name = priGenerator->subDirectoryForClass(java_class, PriGenerator::CppDirectory) + "/generated.pri";
    priGenerator->addSource(pro_file_name, fileNameForClass(java_class));

    // enums registered by the library of a sub type system (NativeLibrary): the static type entries
    // are no nested entries of the class but registered by the library's metainfo (see MetaBuilder::assignNativeLibraries)
    for(MetaEnum *cpp_enum : java_class->enums()){
        if(cpp_enum->nativeTypeSystem().isEmpty())
            continue;
        QString enumCode;
        QString unusedRefs;
        {
            QTextStream es(&enumCode);
            writeMetaInfo(es, unusedRefs, cpp_enum);
        }
        // external linkage: declared extern before the definition
        static const QRegularExpression staticEntryExpression(QStringLiteral(u"static const RegistryAPI::StaticTypeEntry (static_meta_info_\\w+)\\{"));
        enumCode.replace(staticEntryExpression, QStringLiteral(u"extern const RegistryAPI::StaticTypeEntry \\1;\nconst RegistryAPI::StaticTypeEntry \\1{"));
        QTextStream fs(&subTypeSystemFunctions[cpp_enum->nativeTypeSystem()]);
        fs << "// emitting static type entries of enum " << cpp_enum->typeEntry()->qualifiedCppName() << '\n'
           << enumCode;
    }
    // functions whose native bindings belong to the library of a sub type system (NativeLibrary)
    for(auto iter = subTypeSystemFunctions.constKeyValueBegin(); iter!=subTypeSystemFunctions.constKeyValueEnd(); ++iter){
        const QString subDirectory = subDirectoryForPackage(iter->first);
        const QString fileName = fileNameForClass(java_class);
        BufferedOutputStream fs(QFileInfo(resolveOutputDirectory() + "/" + subDirectory + "/" + fileName));
        QString filePreamble = filterIncludes(preamble, java_class, database()->findTypeSystem(iter->first));
        if (shouldGenerateHeaders){
            // the shell header is located in the directory of the class' library
            QString file;
            if(java_class->typeEntry()->designatedInterface() && java_class->enclosingClass()){
                file = java_class->enclosingClass()->name().replace(u'$', u'_');
            }else{
                file = java_class->name().replace(u'$', u'_');
            }
            file += QStringLiteral(u"_shell.h");
            filePreamble.replace(QStringLiteral(u"#include \"%1\"").arg(file),
                                 QStringLiteral(u"#include \"../%1/%2\"").arg(subDirectoryForClass(java_class), file));
        }
        fs << filePreamble
           << "// emitting functions of native library " << subDirectory << '\n'
           << iter->second;
        if(java_class->hasDeprecation())
            fs << '\n' << "QT_WARNING_POP" << '\n' << '\n';
        if (fs.finish())
            ++m_num_generated_written;
        ++m_num_generated;
        priGenerator->addSource(subDirectory + "/generated.pri", fileName);
    }
    m_nativeConstructorNames.clear();
}

void CppImplGenerator::generateFake(const MetaClass * java_class) {
    for(MetaEnum *_enum : java_class->enums()){
        if(_enum->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp){
            QString fileName = fileNameForClass(java_class);
            BufferedOutputStream s(QFileInfo(resolveOutputDirectory() + "/" + subDirectoryForClass(java_class) + "/" + fileName));
            s << "#include <QtCore/QMetaType>" << '\n'
              << "#include <QtCore/QDataStream>" << '\n'
              << "#include <QtJambi/RegistryAPI>" << '\n';
            QSet<QString> included;
            included << "<QtCore/QMetaType>"
                     << "<QtCore/QDataStream>"
                     << "<QtJambi/RegistryAPI>";
            for(MetaEnum *cpp_enum : java_class->enums()){
                writeInclude(s, cpp_enum->typeEntry()->include(), included);
            }
            s << '\n';
            writeMetaInfo(s, java_class, QList<const MetaFunction *>{}, false);
            QString pro_file_name = priGenerator->subDirectoryForClass(java_class, PriGenerator::CppDirectory) + "/generated.pri";
            priGenerator->addSource(pro_file_name, fileNameForClass(java_class));
            break;
        }
    }
}

void CppImplGenerator::writeJavaLangObjectOverrideFunctions(QTextStream &s, const MetaClass *cls) {
    if (cls->hasHashFunction() && !cls->isNamespace()) {
        MetaFunctionList hashcode_functions = cls->queryFunctionsByName("hashCode");
        bool found = false;
        for(const MetaFunction *function : hashcode_functions) {
            if (function->actualMinimumArgumentCount() == 0) {
                found = true;
                break;
            }
        }

        if (!found) {
            QStringList lines;
            for(const CodeSnip& codeSnip : cls->typeEntry()->codeSnips()){
                if(codeSnip.language==TS::NativeCode && codeSnip.position==CodeSnip::HashCode){
                    lines << codeSnip.code().split(QStringLiteral(u"\n"));
                }
            }
            s << '\n'
              << INDENT;
            if(lines.isEmpty() && !cls->typeEntry()->isNativeIdBased() && !cls->typeEntry()->designatedInterface()){
                s << jni_function_signature(cls->package(), cls->name(), "hashCode", "jint");
            }else{
                s << jni_function_signature(cls->package(), cls->name(), "hashCode_native", "jint");
            }
            s << '\n'
              << INDENT << "(JNIEnv * __jni_env, ";
            if(cls->typeEntry()->isNativeIdBased()){
                s << "jclass, QtJambiNativeID __this_nativeId";
            }else if(cls->typeEntry()->designatedInterface()){
                s << "jclass, jobject __this";
            }else{
                s << "jobject __this";
            }
            s << ")" << '\n'
            << INDENT << "{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "jint __java_return_value = 0;" << '\n'
                  << INDENT << "QTJAMBI_TRY {" << '\n';
                {
                    INDENTATION(INDENT);
                    if(!cls->typeEntry()->ppCondition().isEmpty()){
                        s << '\n' << "#if " << cls->typeEntry()->ppCondition() << '\n' << '\n';
                    }
                    if(!cls->typeEntry()->isDirectLink()){
                        s << INDENT << cls->qualifiedCppName() << " *__qt_this = ";
                        if(cls->typeEntry()->isNativeIdBased()){
                            if(cls->typeEntry()->isIterator()){
                                QString qualified_class_name = cls->typeEntry()->qualifiedCppName();
                                QStringList parts = qualified_class_name.split("::");
                                QString it = parts.takeLast();
                                if(qualified_class_name.endsWith("::const_iterator")
                                        || qualified_class_name.endsWith("::iterator")
                                        || qualified_class_name.endsWith("::const_reverse_iterator")
                                        || qualified_class_name.endsWith("::reverse_iterator")
                                        || qualified_class_name.endsWith("::const_key_value_iterator")
                                        || qualified_class_name.endsWith("::key_value_iterator")
                                        || qualified_class_name.endsWith("::sentinel")){
                                    s << "qtjambi_cast<Iterators::" << it << "<" << parts.join("::") << ">>(__this_nativeId)" << '\n';
                                }else{
                                    s << "qtjambi_cast<ContainerIterator<" << parts.join("::") << "," << qualified_class_name << ">>(__this_nativeId)" << '\n';
                                }
                            }else{
                                // the cast to T& already throws on null pointer
                                s << "&qtjambi_cast<" << cls->typeEntry()->qualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                            }
                        }else{
                            if(cls->typeEntry()->isInterface() || cls->typeEntry()->designatedInterface() || cls->typeEntry()->isFunctional()){
                                s << "QtJambiAPI::convertJavaInterfaceToNative<" << cls->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }else if(cls->isQObject()){
                                s << "QtJambiAPI::convertJavaObjectToQObject<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }else{
                                s << "QtJambiAPI::convertJavaObjectToNative<" << cls->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }
                        }
                    }else{
                        s << INDENT << "Q_UNUSED(__this);" << '\n';
                    }
                    if(cls->typeEntry()->isDirectLink() || !cls->typeEntry()->isNativeIdBased() || cls->typeEntry()->isIterator())
                        s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';
                    s << INDENT << "size_t hashValue = ";
                    if(!cls->qHashScope().isEmpty())
                        s << cls->qHashScope() << "::";
                    s << "qHash(*__qt_this";
                    if(cls->needsHashWorkaround())
                        s << ", QHashDummyValue()";
                    s << ");" << '\n';
                    s << INDENT << "__java_return_value = jint(quint64(hashValue) ^ quint64(hashValue) >> 32);" << '\n';
                    if(!cls->typeEntry()->ppCondition().isEmpty()){
                        s << "#else" << '\n'
                          << INDENT << "Q_UNUSED(";
                        if(cls->typeEntry()->isNativeIdBased()){
                            s << "__this_nativeId";
                        }else{
                            s << "__this";
                        }
                        s << ")" << '\n'
                          << "#endif // " << cls->typeEntry()->ppCondition() << '\n' << '\n';
                    }
                }
                s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn){" << '\n'
                  << INDENT << "    exn.raiseInJava(__jni_env);" << '\n'
                  << INDENT << "} QTJAMBI_TRY_END" << '\n'
                  << INDENT << "return __java_return_value;" << '\n';
            }
            s << INDENT << "}" << '\n';
        }
    }

    // Qt has a standard toString() conversion in QVariant?
    QMetaType metaType = QMetaType::fromName(qPrintable(cls->qualifiedCppName()));
    if (!cls->toStringCapability() && metaType.isValid() && metaType.id()!=QMetaType::QStringList && QMetaType::canConvert(metaType, QMetaType(QMetaType::QString))) {
        MetaFunctionList tostring_functions = cls->queryFunctionsByName("toString");
        bool found = false;
        for(const MetaFunction *function : tostring_functions) {
            if (function->actualMinimumArgumentCount() == 0) {
                found = true;
                break;
            }
        }

        if (!found) {
            QStringList lines;
            for(const CodeSnip& codeSnip : cls->typeEntry()->codeSnips()){
                if(codeSnip.language==TS::NativeCode && codeSnip.position==CodeSnip::ToString){
                    lines << codeSnip.code().split(QStringLiteral(u"\n"));
                }
            }
            s << '\n'
              << INDENT;
            if(lines.isEmpty() && !cls->typeEntry()->isNativeIdBased() && !cls->typeEntry()->designatedInterface()){
                s << jni_function_signature(cls->package(), cls->name(), "toString", "jstring");
            }else{
                s << jni_function_signature(cls->package(), cls->name(), "toString_native", "jstring");
            }
            s << "(JNIEnv *__jni_env, ";
            if(cls->typeEntry()->isNativeIdBased()){
                s << "jclass, QtJambiNativeID __this_nativeId";
            }else if(cls->typeEntry()->designatedInterface()){
                s << "jclass, jobject __this";
            }else{
                s << "jobject __this";
            }
            s << ")" << '\n'
              << INDENT << "{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "jstring __java_return_value = nullptr;" << '\n'
                  << INDENT << "QTJAMBI_TRY {" << '\n';
                {
                    INDENTATION(INDENT);
                    if(!cls->typeEntry()->ppCondition().isEmpty()){
                        s << '\n' << "#if " << cls->typeEntry()->ppCondition() << '\n' << '\n';
                    }
                    if(!cls->typeEntry()->isDirectLink()){
                        s << INDENT << "const " << cls->qualifiedCppName() << " *__qt_this = ";
                        if(cls->typeEntry()->isNativeIdBased()){
                            // the cast to T& already throws on null pointer
                            s << "&qtjambi_cast<" << cls->typeEntry()->qualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                        }else{
                            if(cls->typeEntry()->isInterface() || cls->typeEntry()->designatedInterface() || cls->typeEntry()->isFunctional()){
                                s << "QtJambiAPI::convertJavaInterfaceToNative<" << cls->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }else if(cls->isQObject()){
                                s << "QtJambiAPI::convertJavaObjectToQObject<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }else{
                                s << "QtJambiAPI::convertJavaObjectToNative<" << cls->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }
                        }
                    }else{
                        s << INDENT << "Q_UNUSED(__this);" << '\n';
                    }
                    if(cls->typeEntry()->isDirectLink() || !cls->typeEntry()->isNativeIdBased())
                        s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';
                    if(cls->qualifiedCppName()=="QString")
                        s << INDENT << "__java_return_value = qtjambi_cast<jstring>(__jni_env, *__qt_this);" << '\n';
                    else
                        s << INDENT << "__java_return_value = qtjambi_cast<jstring>(__jni_env, QVariant(*__qt_this).toString());" << '\n';
                    if(!cls->typeEntry()->ppCondition().isEmpty()){
                        s << "#else" << '\n'
                          << INDENT << "Q_UNUSED(";
                        if(cls->typeEntry()->isNativeIdBased()){
                            s << "__this_nativeId";
                        }else{
                            s << "__this";
                        }
                        s << ")" << '\n'
                          << "#endif // " << cls->typeEntry()->ppCondition() << '\n' << '\n';
                    }
                }
                s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                s << INDENT << "} QTJAMBI_TRY_END" << '\n';
                s << INDENT << "return __java_return_value;" << '\n';
            }
            s << INDENT << "}" << '\n';
        }else{
            writeToStringFunction(s, cls);
        }
    }else{
        writeToStringFunction(s, cls);
    }
}

void CppImplGenerator::writeClassCodeInjections(QTextStream &s, const MetaClass *java_class, CodeSnip::Position position) {
    const ComplexTypeEntry *class_type = java_class->typeEntry();
    Q_ASSERT(class_type);

    CodeSnipList code_snips = class_type->codeSnips();
    QStringList lines;
    for(const CodeSnip &snip : code_snips) {
        if (snip.position==position && snip.language == TS::NativeCode) {
            lines << snip.code().replace("%this", "__qt_this").split(QStringLiteral(u"\n"));
        }
    }
    while(!lines.isEmpty()){
        if(lines.last().trimmed().isEmpty()){
            lines.takeLast();
        }else{
            break;
        }
    }
    while(!lines.isEmpty()){
        if(lines.first().trimmed().isEmpty()){
            lines.takeFirst();
        }else{
            break;
        }
    }

    int sp = -1;
    QString spaces;
    if(!lines.isEmpty())
        s << '\n' << "// emitting (writeClassCodeInjections)" << '\n';
    for(QString line : lines) {
        if(!line.isEmpty() && line[0]==QLatin1Char('\r')){
            line = line.mid(1);
        }
        if(sp<0 && line.isEmpty()){
            continue;
        }
        if(sp<0 && !QString(line).trimmed().isEmpty()){
            for(sp=0; sp<line.length(); ++sp){
                if(line[sp]!=QLatin1Char(' ')){
                    break;
                }
            }
            if(sp==0){
                sp = 0;
                for(; sp<lines[0].length(); ++sp){
                    if(lines[0][sp]!=QLatin1Char('\t')){
                        break;
                    }
                }
                spaces.fill(QLatin1Char('\t'), sp);
            }else{
                spaces.fill(QLatin1Char(' '), sp);
            }
        }
        if(line.startsWith(spaces))
            line = line.mid(sp);
        if(!line.startsWith(QLatin1Char('#')))
            s << INDENT;
        s << line << '\n';
    }
}

void CppImplGenerator::writeToStringFunction(QTextStream &s, const MetaClass *java_class) {
    const MetaFunction* toStringFun = java_class->toStringCapability();
    bool isQEvent = java_class->isQEvent() && java_class->qualifiedCppName()=="QEvent";

    if (!java_class->hasDefaultToStringFunction() && toStringFun && !isQEvent) {

        auto indirections = toStringFun->arguments().at(1)->type()->indirections().size();
        QString deref = QLatin1String(indirections == 0 ? "*" : "");

        bool hasInjectedJavaCode = false;
        for(const CodeSnip& codeSnip : java_class->typeEntry()->codeSnips()){
            if(codeSnip.language==TS::TargetLangCode && codeSnip.position==CodeSnip::ToString){
                hasInjectedJavaCode = true;
                break;
            }
        }
        s << '\n'
          << "#include <QtCore/QDebug>" << '\n'
          << INDENT;
        if(!hasInjectedJavaCode && !java_class->typeEntry()->isNativeIdBased() && !java_class->typeEntry()->designatedInterface()){
            s << jni_function_signature(java_class->package(), java_class->name(), "toString", "jstring");
        }else{
            s << jni_function_signature(java_class->package(), java_class->name(), "toString_native", "jstring");
        }
        s << "(JNIEnv *__jni_env, ";
        if(java_class->typeEntry()->designatedInterface()){
            if(java_class->typeEntry()->isNativeIdBased()){
                s << "jclass, QtJambiNativeID __this_nativeId";
            }else{
                s << "jclass, jobject __this";
            }
        }else{
            if(java_class->typeEntry()->isNativeIdBased()){
                s << "jobject, QtJambiNativeID __this_nativeId";
            }else{
                s << "jobject __this";
            }
        }
        s << ")" << '\n'
          << INDENT << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "jstring __java_return_value = nullptr;" << '\n'
              << INDENT << "QTJAMBI_TRY {" << '\n';
            {
                INDENTATION(INDENT);
                if(!java_class->typeEntry()->ppCondition().isEmpty()){
                    s << '\n' << "#if " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
                }
                if(!java_class->typeEntry()->isDirectLink()){
                    s << INDENT << java_class->qualifiedCppName() << " *__qt_this = ";
                    if(java_class->typeEntry()->isNativeIdBased()){
                        // the cast to T& already throws on null pointer
                        s << "&qtjambi_cast<" << java_class->typeEntry()->qualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                    }else{
                        if(java_class->typeEntry()->isInterface() || java_class->typeEntry()->designatedInterface() || java_class->typeEntry()->isFunctional()){
                            s << "QtJambiAPI::convertJavaInterfaceToNative<" << java_class->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                        }else if(java_class->isQObject()){
                            s << "QtJambiAPI::convertJavaObjectToQObject<" << java_class->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                        }else{
                            s << "QtJambiAPI::convertJavaObjectToNative<" << java_class->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                        }
                    }
                }else{
                    s << INDENT << "Q_UNUSED(__this);" << '\n';
                }
                if(java_class->typeEntry()->isDirectLink() || !java_class->typeEntry()->isNativeIdBased())
                    s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';

                s << INDENT << "QString res;" << '\n'
                  << INDENT << "QDebug(&res).noquote() << " << deref << "__qt_this;" << '\n'
                  << INDENT << "if(!res.isEmpty() && res.back().isSpace())" << '\n'
                  << INDENT << "    res = res.trimmed();" << '\n'
                  << INDENT << "__java_return_value = qtjambi_cast<jstring>(__jni_env, res);" << '\n';
                writeClassCodeInjections(s, java_class, CodeSnip::ToString);
                if(!java_class->typeEntry()->ppCondition().isEmpty()){
                    s << '\n' << "#else" << '\n'
                      << INDENT << "Q_UNUSED(";
                    if(java_class->typeEntry()->isNativeIdBased()){
                        s << "__this_nativeId";
                    }else{
                        s << "__this";
                    }
                    s << ")" << '\n'
                      << "#endif // " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
                }
            }
            s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn){" << '\n';
            s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
            s << INDENT << "} QTJAMBI_TRY_END" << '\n';
            s << INDENT << "return __java_return_value;" << '\n';
        }
        s << INDENT << "}" << '\n' << '\n';
    }
}

void CppImplGenerator::writeCloneFunction(QTextStream &s, const MetaClass *java_class) {
    QString name = java_class->name();
    if(java_class->typeEntry() && java_class->typeEntry()->designatedInterface()){
        name = java_class->typeEntry()->designatedInterface()->targetLangName();
    }
    bool hasInjectedJavaCode = false;
    for(const CodeSnip& codeSnip : java_class->typeEntry()->codeSnips()){
        if(codeSnip.language==TS::TargetLangCode && codeSnip.position==CodeSnip::Clone){
            hasInjectedJavaCode = true;
            break;
        }
    }
    QString functionName = "clone";
    if(java_class->typeEntry()->isNativeIdBased() || java_class->typeEntry()->designatedInterface() || hasInjectedJavaCode){
        functionName += "_native";
    }
    s << '\n'
      << jni_function_signature(java_class->package(), java_class->name(), functionName, "jobject") << '\n'
      << "(JNIEnv *__jni_env, ";
    if(java_class->typeEntry()->designatedInterface()){
        if(java_class->typeEntry()->isNativeIdBased()){
            s << "jclass, QtJambiNativeID __this_nativeId";
        }else{
            s << "jclass, jobject __this";
        }
    }else{
        if(java_class->typeEntry()->isNativeIdBased()){
            s << "jobject, QtJambiNativeID __this_nativeId";
        }else{
            s << "jobject __this";
        }
    }
    s << ")" << '\n'
      << INDENT << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "jobject __java_return_value = nullptr;" << '\n'
          << INDENT << "QTJAMBI_TRY {" << '\n';
        {
            INDENTATION(INDENT);
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                s << '\n' << "#if " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
            }
            if(!java_class->typeEntry()->isDirectLink()){
                s << INDENT << "const " << java_class->typeEntry()->qualifiedCppName() << " *__qt_this = ";
                if(java_class->typeEntry()->isNativeIdBased()){
                    // the cast to T& already throws on null pointer
                    s << "&qtjambi_cast<" << java_class->typeEntry()->qualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                }else{
                    if(java_class->typeEntry()->isInterface() || java_class->typeEntry()->designatedInterface() || java_class->typeEntry()->isFunctional()){
                        s << "QtJambiAPI::convertJavaInterfaceToNative<" << java_class->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                    }else if(java_class->isQObject()){
                        s << "QtJambiAPI::convertJavaObjectToQObject<" << java_class->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                    }else{
                        s << "QtJambiAPI::convertJavaObjectToNative<" << java_class->typeEntry()->qualifiedCppName() << ">(__jni_env, __this);" << '\n';
                    }
                }
            }else{
                s << INDENT << "Q_UNUSED(__this);" << '\n';
            }
            if(java_class->typeEntry()->isDirectLink() || !java_class->typeEntry()->isNativeIdBased())
                s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';
            writeClassCodeInjections(s, java_class, CodeSnip::Clone);
            if(java_class->qualifiedCppName()=="QString"){
                s << INDENT << "__java_return_value = qtjambi_cast<jcoreobject>(__jni_env, *__qt_this);" << '\n';
            }else if(java_class->qualifiedCppName()=="QChar"){
                s << INDENT << "__java_return_value = QtJambiAPI::convertQCharToJavaObject(__jni_env, *__qt_this);" << '\n';
            }else{
                bool isMetaTypeRegistered = false;
                if(java_class->isPublic() && !java_class->isAbstract() && !java_class->typeEntry()->skipMetaTypeRegistration()){
                    isMetaTypeRegistered = java_class->typeEntry()->isValue()
                                                || ((java_class->typeEntry()->hasPublicCopyConstructor()
                                                       || java_class->typeEntry()->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                   && (java_class->typeEntry()->hasPublicDefaultConstructor()
                                                       || java_class->typeEntry()->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                   && (java_class->typeEntry()->isDestructorPublic()
                                                       || java_class->typeEntry()->customDestructor().hasCode())
                                                    && !java_class->typeEntry()->skipMetaTypeRegistration());
                }
                if (!isMetaTypeRegistered) {
                    QMetaType metaType = QMetaType::fromName(java_class->typeEntry()->name().toLocal8Bit().constData());
                    if(metaType.isValid() && metaType.id()<QMetaType::HighestInternalId)
                        isMetaTypeRegistered = true;
                }
                if(isMetaTypeRegistered){
                    s << INDENT << "__java_return_value = qtjambi_cast<jobject>(__jni_env, *__qt_this);" << '\n';
                }else{
                    s << INDENT << "__java_return_value = qtjambi_cast<jobject>(__jni_env, " << java_class->fullQualifiedCppName() << "(*__qt_this));" << '\n';
                }
            }
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                s << '\n' << "#else" << '\n'
                  << INDENT << "Q_UNUSED(";
                if(java_class->typeEntry()->isNativeIdBased()){
                    s << "__this_nativeId";
                }else{
                    s << "__this";
                }
                s << ")" << '\n'
                  << "#endif // " << java_class->typeEntry()->ppCondition() << '\n' << '\n';
            }
        }
        s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn){" << '\n';
        s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
        s << INDENT << "} QTJAMBI_TRY_END" << '\n';
        s << INDENT << "return __java_return_value;" << '\n';
    }
    s << INDENT << "}" << '\n' << '\n';
}

void CppImplGenerator::writeQObjectFunctions(QTextStream &s, const MetaClass *java_class) {
    if(!java_class->hasMetaObjectFunction()){
        // QObject::metaObject()
        s << "const QMetaObject *" << mshellClassName(java_class) << "::metaObject() const" << '\n'
          << "{" << '\n'
          << "  return " << shellClassName(java_class) << "::__shell()->metaObject();" << '\n'
          << "}" << '\n' << '\n';
    }

    if(!java_class->hasMetaCastFunction()){
        // QObject::qt_metacast()
        s << "void *" << mshellClassName(java_class) << "::qt_metacast(const char *_clname)" << '\n'
          << "{" << '\n'
          << "    QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL(\"" << mshellClassName(java_class) << "::qt_metacast(const char *_clname)\", this)" << '\n'
          << "    bool ok = false;" << '\n'
          << "    void *rv = " << shellClassName(java_class) << "::__shell()->qt_metacast(_clname, &ok);" << '\n'
          << "    if (!ok)" << '\n'
          << "        rv = " << java_class->qualifiedCppName() << "::qt_metacast(_clname);" << '\n'
          << "    return rv;" << '\n'
          << "}" << '\n' << '\n';
    }

    if(!java_class->hasMetaCallFunction()){
        // QObject::qt_metacall()
        s << "int " << mshellClassName(java_class) << "::qt_metacall(QMetaObject::Call _c, int _id, void **_a)" << '\n'
          << "{" << '\n';

        s << "    QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL(\"" << mshellClassName(java_class) << "::qt_metacall(QMetaObject::Call _c, int _id, void **_a)\", this)" << '\n';

        if (java_class->hasVirtualSlots()) {
            s << "    typedef void(*VirtualSlot)(" << shellClassName(java_class) << " *,void **);" << '\n'
              << "    static QHash<int,VirtualSlot> virtualSlots = []()->QHash<int,VirtualSlot>{" << '\n'
              << "            QHash<int,VirtualSlot> virtualSlots;" << '\n'
              << "            int idx;" << '\n';
            MetaFunctionList virtualFunctions = java_class->virtualFunctions();
            for (int pos = 0; pos < virtualFunctions.size(); ++pos) {
                const MetaFunction *virtualFunction = virtualFunctions.at(pos);
                if (virtualFunction->isVirtualSlot()) {
                    const MetaArgumentList& arguments = virtualFunction->arguments();
                    MetaType *function_type = virtualFunction->type();
                    s << "            idx = " << java_class->qualifiedCppName() << "::staticMetaObject.indexOfMethod(\"" << virtualFunction->minimalSignature() << "\") - " << java_class->qualifiedCppName() << "::staticMetaObject.methodOffset();" << '\n';
                    s << "            if(idx>=0)" << '\n';
                    s << "                virtualSlots[idx] = [](" << shellClassName(java_class) << "*_this, void **";
                    if(function_type || !arguments.isEmpty())
                        s << "_a";
                    s << "){" << '\n';
                    // Set up variable names so the function call works
                    for (int i = 1; i <= arguments.size(); ++i) {
                        MetaArgument *argument = arguments.at(i - 1);

                        s << "                                ";
                        writeTypeInfo(s, argument->type());
                        s << " __qt_" << argument->indexedName() << " = *reinterpret_cast<";
                        writeTypeInfo(s, argument->type());
                        s << " *>(_a[" << i << "]);" << '\n';
                    }

                    // Function call
                    s << "                                ";
                    if (function_type) {
                        writeTypeInfo(s, virtualFunction->type());
                        s << " _r = ";
                    }

                    writeFunctionCall(s, "_this", virtualFunction);
                    s << ";" << '\n';
                    if (function_type) {
                        s << "                                if (_a[0] != nullptr)" << '\n'
                          << "                                    *reinterpret_cast<";
                        writeTypeInfo(s, virtualFunction->type());
                        s << " *>(_a[0]) = _r;" << '\n';
                    }
                    s << "                            };" << '\n';
                }
            }
            s << "            return virtualSlots;" << '\n'
              << "        }();" << '\n'
              << "    if(VirtualSlot virtualSlot = virtualSlots.value(_id, nullptr)) {" << '\n'
              << "        virtualSlot(this, _a);" << '\n'
              << "        return -1;" << '\n'
              << "    }" << '\n';
        }

        s << "    _id = " << java_class->qualifiedCppName() << "::qt_metacall(_c, _id, _a);" << '\n'
          << "    if (_id >= 0)" << '\n'
          << "        _id = " << shellClassName(java_class) << "::__shell()->qt_metacall(_c, _id, _a);" << '\n';
        s << "    return _id;" << '\n'
          << "}" << '\n' << '\n';
    }
}

void CppImplGenerator::writeShellConstructor(QTextStream &s, bool, const MetaFunction *java_function, Option options) {
    if (java_function->isModifiedRemoved(TS::ShellCode))
        return;

    const MetaClass *cls = java_function->ownerClass();

    const MetaArgumentList& arguments = java_function->arguments();

    writeFunctionSignature(s, java_function, cls, /*default-arg*/QString(), java_function->isPublic() ? Option(options) : Option(options | EnumAsInts));

    s << '\n';
    s << "    : ";
    if ((options & PlainShell)){
        s << cls->qualifiedCppName();
    }else if ((options & MShell)){
        s << shellClassName(cls);
    }else{
        if(cls->isQObject()){
            s << mshellClassName(cls);
        }else{
            s << shellClassName(cls);
        }
    }
    s << "(";
    bool needComma = false;
    for (int i = 0; i < arguments.size(); ++i) {
        const MetaArgument* argument = arguments.at(i);
        if ((options & SkipRemovedArguments) == SkipRemovedArguments
                && java_function->argumentRemoved(argument->argumentIndex() + 1)!=ArgumentRemove_No) {
            if(!arguments.at(i)->originalDefaultValueExpression().isEmpty()
                && java_function->conversionRule(TS::NativeCode, argument->argumentIndex() + 1).isEmpty()
                && java_function->conversionRule(TS::TargetLangCode, argument->argumentIndex() + 1).isEmpty()){
                continue;
            }
        }
        if(needComma)
            s << ", ";
        else
            needComma = true;
        if(argument->type()->getReferenceType()==MetaType::RReference){
            s << "std::move(" << argument->indexedName() << ")";
        }else if(!java_function->isPublic() && (argument->type()->typeEntry()->isEnum() || argument->type()->typeEntry()->isFlags()) ){
            s << argument->type()->typeEntry()->qualifiedCppName() << "(" << argument->indexedName() << ")";
        }else{
            s << argument->indexedName();
        }
    }
    s << ")" << '\n';
    s << "{" << '\n';
    if (options & PlainShell){
        INDENTATION(INDENT);

        s << INDENT << "QTJAMBI_IN_CONSTRUCTOR_CALL(\"" << cls->qualifiedCppName() << "::";
        writeFunctionSignature(s, java_function, nullptr, {}, Option(PlainShell | OriginalName));
        s << "\", this)" << '\n';
        s << INDENT << shellClassName(cls) << "::__shell()->constructed(typeid(" << cls->qualifiedCppName() << "));" << '\n';

        writeCodeInjections(s, java_function, cls, CodeSnip::Beginning, TS::ShellCode, "__jni_env", "__qtjambi_scope");
        writeCodeInjections(s, java_function, cls, CodeSnip::End, TS::ShellCode, "__jni_env", "__qtjambi_scope");
    }
    s << "}" << '\n' << '\n';
}

void CppImplGenerator::writeShellConstructor(QTextStream &s, const MetaFunctional *java_class) {
    QString javaName = java_class->name();
    if(java_class->enclosingClass()){
        javaName = java_class->enclosingClass()->fullName() + "$" + javaName;
    }
    javaName = javaName.replace(".", "/");
    const FunctionalTypeEntry *ftype = reinterpret_cast<const FunctionalTypeEntry *>(java_class->typeEntry());
    s << "void __qt_delete_" << CppGenerator::toIdString(java_class->typeEntry()->name()) << "(void *ptr,bool isShell) {" << '\n'
      << "    if(isShell){" << '\n'
      << "        delete reinterpret_cast<" << shellClassName(java_class) << "*>(ptr);" << '\n'
      << "    }else{" << '\n'
      << "        QtJambiAPI::registerNonShellDeletion(ptr);" << '\n'
      << "        delete reinterpret_cast<" << ftype->qualifiedCppName() << "*>(ptr);" << '\n'
      << "    }" << '\n'
      << "}" << '\n' << '\n';
    s << '\n';
    s << shellClassName(java_class) << "::" << shellClassName(java_class)
      << "()" << '\n'
      << "    : FunctionalBase()" << '\n'
      << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "QTJAMBI_IN_CONSTRUCTOR_CALL(\"" << shellClassName(java_class) << "::" << shellClassName(java_class) << "()\", this)" << '\n';
        s << INDENT << shellClassName(java_class) << "::__shell()->constructed(typeid(" << java_class->typeEntry()->qualifiedCppName() << "));" << '\n';
    }
    s << "}" << '\n' << '\n';
}

void CppImplGenerator::writeShellDestructor(QTextStream &s, const MetaClass *java_class) {
    QSet<const ComplexTypeEntry *> classes;
    const MetaClass *_cls = java_class;
    while(_cls){
        classes << (_cls->typeEntry()->designatedInterface() ? _cls->typeEntry()->designatedInterface() : _cls->typeEntry());
        for(const MetaClass *ifc : _cls->interfaces()){
            classes << (ifc->typeEntry()->designatedInterface() ? ifc->typeEntry()->designatedInterface() : ifc->typeEntry());
        }
        _cls = _cls->baseClass();
    }

    QString shellClassName = CppImplGenerator::shellClassName(java_class);
    s << shellClassName << "::~" << shellClassName << "()" << '\n'
      << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "QTJAMBI_IN_DESTRUCTOR_CALL(\""
          << java_class->qualifiedCppName() << "::~"
          << java_class->qualifiedCppName() << "()\", this)" << '\n';
        QString codeInjections;
        {
            QTextStream s2(&codeInjections);
            writeCodeInjections(s2, java_class->typeEntry(), CodeSnip::Position1, TS::DestructorFunction);
        }
        if(!codeInjections.isEmpty()){
            s << codeInjections.replace("%this", "this")
                               .replace("%shellclass", shellClassName)
                               .replace("%mshellclass", shellClassName)
                               .replace("%oshellclass", shellClassName);
        }
        s << INDENT << shellClassName << "::__shell()->destructed(typeid(" << java_class->qualifiedCppName() << "));" << '\n';
    }
    s << "}" << '\n' << '\n';
    if(java_class->needsOShellDestructor()){
        shellClassName = CppImplGenerator::oshellClassName(java_class);
        s << shellClassName << "::~" << shellClassName << "()" << '\n'
          << "{" << '\n';
        INDENTATION(INDENT);
        QString codeInjections;
        {
            QTextStream s2(&codeInjections);
            writeCodeInjections(s2, java_class->typeEntry(), CodeSnip::Position1, TS::DestructorFunction);
        }
        if(codeInjections.contains("%shellclass")
                || codeInjections.contains("%mshellclass")
                || codeInjections.contains("%oshellclass")){
            s << codeInjections.replace("%this", "this")
                                         .replace("%shellclass", shellClassName)
                                         .replace("%mshellclass", shellClassName)
                                         .replace("%oshellclass", shellClassName);
        }
        s << "}" << '\n' << '\n';
    }
}

void CppImplGenerator::writeShellDestructor(QTextStream &s, const MetaFunctional *java_class) {
    QString shellClassName = CppImplGenerator::shellClassName(java_class);
    s << shellClassName << "::~" << shellClassName << "()" << '\n'
      << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "QTJAMBI_IN_DESTRUCTOR_CALL(\""
          << shellClassName << "::~"
          << shellClassName << "()\", this)" << '\n';
        const FunctionalTypeEntry *ftype = reinterpret_cast<const FunctionalTypeEntry *>(java_class->typeEntry());
        if(ftype->isFunctionPointer()){
            s << INDENT << "if(m_functionPointerDeleter)" << '\n';
            s << INDENT << "    m_functionPointerDeleter();" << '\n';
        }
        QString codeInjections;
        {
            QTextStream s2(&codeInjections);
            writeCodeInjections(s2, java_class->typeEntry(), CodeSnip::Position1, TS::DestructorFunction);
        }
        if(!codeInjections.isEmpty()){
            s << INDENT << codeInjections.replace("%this", "this")
                                         .replace("%shellclass", shellClassName)
                                         .replace("%mshellclass", shellClassName)
                                         .replace("%oshellclass", shellClassName);
        }
        s << INDENT << shellClassName << "::__shell()->destructed(typeid(" << java_class->typeEntry()->qualifiedCppName() << "));" << '\n';
    }
    s << "}" << '\n' << '\n';
}

void CppImplGenerator::writeCodeInjections(QTextStream &s,
        const TypeEntry *typeEntry, CodeSnip::Position position,
        TS::Language language) {
    const CodeSnipList* codeSnips = nullptr;
    if(typeEntry->isComplex()){
        codeSnips = &static_cast<const ComplexTypeEntry*>(typeEntry)->codeSnips();
    }else if(typeEntry->isFunctional()){
        codeSnips = &static_cast<const FunctionalTypeEntry*>(typeEntry)->codeSnips();
    }else return;
    for(const CodeSnip& snip : *codeSnips) {
        if (snip.position != position)
            continue ;

        if ((snip.language & language) == false)
            continue ;
        QString code = snip.code();
        ArgumentMap map = snip.argumentMap;
        ArgumentMap::const_iterator it = map.constBegin();
        for (;it != map.constEnd();++it) {
            QString debug = QString("argument map specifies invalid argument index %1"
                                    "for class '%2'")
                            .arg(it.key()).arg(typeEntry->name());
            ReportHandler::warning(debug);
        }
        QStringList lines = code.split(QStringLiteral(u"\n"));
        while(!lines.isEmpty()){
            if(lines.last().trimmed().isEmpty()){
                lines.takeLast();
            }else{
                break;
            }
        }
        while(!lines.isEmpty()){
            if(lines.first().trimmed().isEmpty()){
                lines.takeFirst();
            }else{
                break;
            }
        }

        int sp = -1;
        QString spaces;
        for(QString line : lines) {
            if(!line.isEmpty() && line[0]==QLatin1Char('\r')){
                line = line.mid(1);
            }
            if(sp<0 && line.isEmpty()){
                continue;
            }
            if(sp<0 && !QString(line).trimmed().isEmpty()){
                for(sp=0; sp<line.length(); ++sp){
                    if(line[sp]!=QLatin1Char(' ')){
                        break;
                    }
                }
                if(sp==0){
                    sp = 0;
                    for(; sp<lines[0].length(); ++sp){
                        if(lines[0][sp]!=QLatin1Char('\t')){
                            break;
                        }
                    }
                    spaces.fill(QLatin1Char('\t'), sp);
                }else{
                    spaces.fill(QLatin1Char(' '), sp);
                }
            }
            if(line.startsWith(spaces))
                line = line.mid(sp);
            if(!line.trimmed().startsWith(QLatin1Char('#')))
                s << INDENT;
            s << line << '\n';
        }
    }
}


void CppImplGenerator::writeCodeInjections(QTextStream &s, const MetaFunction *java_function,
        const MetaClass *implementor, CodeSnip::Position position,
        TS::Language language, const QString& __jni_env, const QString& qtjambi_scope, Option option) {

    FunctionModificationList mods;
    const MetaClass *cls = implementor;
    while (cls!= nullptr) {
        mods += java_function->modifications(cls);

        if (cls == cls->baseClass() || java_function->isStatic())
            break;
        cls = cls->baseClass();
    }
    QString def;
    if(java_function->type()){
        switch(language){
        case TS::ShellCode:
            def = default_return_statement_qt(java_function->type(), AbstractGenerator::NoReturnStatement);
            break;
        case TS::NativeCode:
            def = default_return_statement_java(java_function->type(), AbstractGenerator::NoReturnStatement);
            break;
        default:
            break;
        }
    }

    for(const FunctionModification& mod : mods) {
        if (mod.snips.count() <= 0)
            continue ;

        for(const CodeSnip& snip : mod.snips) {
            if (snip.position != position)
                continue ;

            if ((snip.language & language) == false)
                continue ;

            QString code = snip.code();
            if(!def.isEmpty()){
                code = code.replace("$DEFAULT_VALUE_RETURN", def);
            }
            code = code.replace("%shellclass", shellClassName(implementor));
            code = code.replace("%oshellclass", oshellClassName(implementor));
            code = code.replace("%mshellclass", mshellClassName(implementor));
            code = code.replace("%class", implementor->qualifiedCppName());
            code = code.replace("%this", "__qt_this");
            code = code.replace("%env", __jni_env);
            code = code.replace("%scope", (option & OptionalScope) == OptionalScope ? "*"+qtjambi_scope : qtjambi_scope);
            ArgumentMap map = snip.argumentMap;
            ArgumentMap::iterator it = map.begin();
            for (;it != map.end();++it) {
                int pos = it.key() - 1;
                QString meta_name = it.value();

                if(pos == -1){
                    code = code.replace(meta_name, "__qt_return_value");
                }else if (pos >= 0 && pos < java_function->arguments().count()) {
                    code = code.replace(meta_name, java_function->arguments().at(pos)->indexedName());
                } else {
                    QString debug = QString("argument map specifies invalid argument index %1"
                                            "for function '%2'")
                                    .arg(pos + 1).arg(java_function->name());
                    ReportHandler::warning(debug);
                }

            }
            QStringList lines = code.split(QStringLiteral(u"\n"));
            while(!lines.isEmpty()){
                if(lines.last().trimmed().isEmpty()){
                    lines.takeLast();
                }else{
                    break;
                }
            }
            while(!lines.isEmpty()){
                if(lines.first().trimmed().isEmpty()){
                    lines.takeFirst();
                }else{
                    break;
                }
            }

            int sp = -1;
            QString spaces;
            for(QString line : lines) {
                if(!line.isEmpty() && line[0]==QLatin1Char('\r')){
                    line = line.mid(1);
                }
                if(sp<0 && line.isEmpty()){
                    continue;
                }
                if(sp<0 && !QString(line).trimmed().isEmpty()){
                    for(sp=0; sp<line.length(); ++sp){
                        if(line[sp]!=QLatin1Char(' ')){
                            break;
                        }
                    }
                    if(sp==0){
                        sp = 0;
                        for(; sp<lines[0].length(); ++sp){
                            if(lines[0][sp]!=QLatin1Char('\t')){
                                break;
                            }
                        }
                        spaces.fill(QLatin1Char('\t'), sp);
                    }else{
                        spaces.fill(QLatin1Char(' '), sp);
                    }
                }
                if(line.startsWith(spaces))
                    line = line.mid(sp);
                if(!line.startsWith(QLatin1Char('#')))
                    s << INDENT;
                s << line << '\n';
            }
        }
    }
    if(language==TS::NativeCode
            && position==CodeSnip::End
            && !java_function->isStatic()
            && !java_function->isSignal()
            && !java_function->isConstructor()
            && implementor->typeEntry()->isQObject()){
        bool force = false;
        QStringList conditions;
        for (const MetaArgument* argument : java_function->arguments()) {
            cls = implementor;
            while (cls!= nullptr) {
                const QList<ReferenceCount> rcList = java_function->referenceCounts(cls, argument->argumentIndex()+1);
                for(const ReferenceCount& rc : rcList){
                    if(rc.action!=ReferenceCount::Ignore
                            && rc.action!=ReferenceCount::Remove){
                        if(rc.action == ReferenceCount::AddAll
                                || rc.action == ReferenceCount::ClearAddAll){
                            if(argument
                                    && argument->type()->instantiations().size()==1
                                    && !argument->type()->instantiations()[0]->indirections().isEmpty()
                                    && argument->type()->instantiations()[0]->isObject()){
                                QString condition;
                                {
                                    QTextStream s(&condition);
                                    s << "(QtJambiAPI::isSplitOwnership(";
                                    if(implementor->typeEntry()->isNativeIdBased()){
                                        s << "__this_nativeId";
                                    }else{
                                        s << "__jni_env, __this";
                                    }
                                    s << ")" << '\n';
                                    {
                                        INDENTATION(INDENT);
                                        s << INDENT << "&& [](";
                                        writeTypeInfo(s, argument->type(), Option(ForceConstReference));
                                        s << " container)->bool{" << '\n';
                                        {
                                            INDENTATION(INDENT);
                                            {
                                                INDENTATION(INDENT);
                                                s << INDENT << "for(";
                                                writeTypeInfo(s, argument->type()->instantiations()[0], Option(ForceConstReference));
                                                s << "element : container){" << '\n'
                                                  << INDENT << "    if(QtJambiAPI::isJavaOwnership(element))" << '\n'
                                                  << INDENT << "        return true;" << '\n'
                                                  << INDENT << "}" << '\n'
                                                  << INDENT << "return false;" << '\n';
                                            }
                                            s << INDENT << "}(__qt_" << argument->indexedName() << "))";
                                        }
                                    }
                                }
                                conditions << condition;
                            }else{
                                force = true;
                            }
                        }else if(java_function->typeReplaced(argument->argumentIndex()+1).isEmpty()
                                && !java_function->useArgumentAsBuffer(argument->argumentIndex()+1)
                                && !java_function->useArgumentAsArray(argument->argumentIndex()+1)
                                && !java_function->useArgumentAsString(argument->argumentIndex()+1)
                                && !argument->type()->isTargetLangEnum()
                                && !argument->type()->isTargetLangFlags()){
                            force = true;
                        }else{
                            if(!rc.condition.isEmpty()){
                                QString condition = rc.condition;
                                condition = condition.replace(QStringLiteral(u"%in"), QStringLiteral(u"__qt_")+argument->indexedName());
                                condition = condition.replace(QStringLiteral(u"%arg"), QStringLiteral(u"__qt_")+argument->indexedName());
                                condition = condition.replace(QStringLiteral(u"%this"), QStringLiteral(u"__qt_this"));
                                condition = condition.replace(QStringLiteral(u"%0"), QStringLiteral(u"__java_return_value"));
                                condition = condition.replace(QStringLiteral(u"%return"), QStringLiteral(u"__java_return_value"));
                                for(const MetaArgument* argument : java_function->arguments()){
                                    condition = condition.replace(QStringLiteral(u"%")+QString::number(argument->argumentIndex()+1), QStringLiteral(u"__qt_")+argument->indexedName());
                                }
                                if(argument->type()->typeEntry()->isNativeIdBased())
                                    conditions << QStringLiteral(u"(QtJambiAPI::isJavaOwnership(%1) && %2)").arg(argument->indexedName(), condition);
                                else
                                    conditions << QStringLiteral(u"(QtJambiAPI::isJavaOwnership(__jni_env, %1) && %2)").arg(argument->indexedName(), condition);
                            }else{
                                if(argument->type()->typeEntry()->isNativeIdBased())
                                    conditions << QStringLiteral(u"QtJambiAPI::isJavaOwnership(%1)").arg(argument->indexedName());
                                else
                                    conditions << QStringLiteral(u"QtJambiAPI::isJavaOwnership(__jni_env, %1)").arg(argument->indexedName());
                            }
                        }
                        cls = nullptr;
                        break;
                    }
                }
                if(!cls)
                    break;
                if (cls == cls->baseClass())
                    break;
                cls = cls->baseClass();
            }
        }
        if(force){
            if(implementor->typeEntry()->isNativeIdBased()){
                s << INDENT << "QtJambiAPI::changeSplitToCppOwnership(__jni_env, __this_nativeId);" << '\n';
            }else{
                s << INDENT << "QtJambiAPI::changeSplitToCppOwnership(__jni_env, __this);" << '\n';
            }
        }else if(!conditions.isEmpty()){
            if(conditions.size()==1 && conditions[0].startsWith(u'(') && conditions[0].endsWith(u')'))
                s << INDENT << "if" << conditions[0] << "{" << '\n';
            else
                s << INDENT << "if(" << conditions.join(QStringLiteral(u" || ")) << "){" << '\n';
            if(implementor->typeEntry()->isNativeIdBased()){
                s << INDENT << "    QtJambiAPI::changeSplitToCppOwnership(__jni_env, __this_nativeId);" << '\n';
            }else{
                s << INDENT << "    QtJambiAPI::changeSplitToCppOwnership(__jni_env, __this);" << '\n';
            }
            s << INDENT << "}" << '\n';
        }
    }
    if(language==TS::NativeCode
            && position==CodeSnip::Beginning){
        if(java_function->operatorType()==OperatorType::Div || java_function->operatorType()==OperatorType::DivAssign){
            switch(java_function->arguments().size()){
            case 1:
            case 2:{
                auto arg = java_function->arguments().last();
                s << INDENT << "if(";
                if(arg->type()->isPrimitive()){
                    if(arg->type()->typeEntry()->targetLangName()!="float"
                            && arg->type()->typeEntry()->targetLangName()!="double"){
                        s << arg->indexedName() << "==0";
                    }else{
                        s << "qFuzzyIsNull(" << arg->indexedName() << ")";
                    }
                }else
                    s << "qFuzzyIsNull(__qt_" << arg->indexedName() << ")";
                s << ")" << '\n'
                  << INDENT << "    JavaException::raise<Java::Runtime::ArithmeticException>(__jni_env, \"Division by zero\" QTJAMBI_STACKTRACEINFO );" << '\n';
            }
            break;
            default: break;
            }
        }
    }
}

bool CppImplGenerator::hasCodeInjections(const MetaFunction *java_function,
        const MetaClass *implementor, const QSet<CodeSnip::Position>& positions,
        TS::Language language) {

    const MetaClass *cls = implementor;
    while (cls!= nullptr) {
        if(java_function->hasCodeInjections(cls, language, positions))
            return true;
        if(language==TS::NativeCode
                && positions.size()==1
                && positions.contains(CodeSnip::End)
                && !java_function->isSignal()
                && !java_function->isConstructor()
                && !java_function->isStatic()
                && implementor->typeEntry()->isQObject()){
            for (const MetaArgument* argument : java_function->arguments()) {
                const QList<ReferenceCount> rcList = java_function->referenceCounts(cls, argument->argumentIndex()+1);
                for(const ReferenceCount& rc : rcList){
                    if(rc.action!=ReferenceCount::Ignore
                            && rc.action!=ReferenceCount::Remove){
                        return true;
                    }
                }
            }
        }
        if (cls == cls->baseClass())
            break;
        cls = cls->baseClass();
    }
    return false;
}

bool CppImplGenerator::hasCodeInjections(const MetaFunctional *java_function,
        const QSet<CodeSnip::Position>& positions,
        TS::Language language) {
    Q_UNUSED(java_function)
    Q_UNUSED(positions)
    Q_UNUSED(language)
    return false;
}

bool CppImplGenerator::hasOwnership(const MetaFunction *java_function,
                                    const MetaFunctional *java_functional,
                    int var_index,
                    const MetaClass *implementor,
                    TS::Language language)
{
    OwnershipRule ownershipRule = {TS::InvalidOwnership, QString()};
    if(java_functional){
        ownershipRule = java_functional->ownership(language, var_index);
    }else{
        const MetaClass *cls = implementor;
        while (cls!= nullptr && ownershipRule.ownership == TS::InvalidOwnership) {
            ownershipRule = java_function->ownership(cls, language, var_index);
            cls = cls->baseClass();
        }
    }
    return ownershipRule.ownership != TS::InvalidOwnership && ownershipRule.ownership != TS::IgnoreOwnership;
}

void CppImplGenerator::writeOwnership(QTextStream &s,
                                      const MetaFunction *java_function,
                                      const MetaFunctional *java_functional,
                                      const QString &var_name,
                                      const QString &qt_var_name,
                                      int var_index,
                                      const MetaClass *implementor,
                                      TS::Language language,
                                      const QString& __jni_env,
                                      const QString& qtjambi_scope) {
    Q_UNUSED(qtjambi_scope)
    OwnershipRule ownershipRule = {TS::InvalidOwnership, QString()};
    if(java_functional){
        ownershipRule = java_functional->ownership(language, var_index);
    }else{
        const MetaClass *cls = implementor;
        while (cls!= nullptr && ownershipRule.ownership == TS::InvalidOwnership) {
            ownershipRule = java_function->ownership(cls, language, var_index);
            cls = cls->baseClass();
        }
    }

    if (ownershipRule.ownership == TS::InvalidOwnership || ownershipRule.ownership == TS::IgnoreOwnership)
        return;

    if (var_index != -1) {
        const MetaType* type{nullptr};
        if(var_index==0){
            if(java_functional){
                type = java_functional->type();
            }else{
                type = java_function->type();
            }
        }else{
            if(java_functional){
                for(auto arg : java_functional->arguments()){
                    if(arg->argumentIndex()==var_index-1){
                       type = arg->type();
                       break;
                    }
                }
            }else{
                for(auto arg : java_function->arguments()){
                    if(arg->argumentIndex()==var_index-1){
                       type = arg->type();
                       break;
                    }
                }
            }
        }
        if(type){
            switch(ownershipRule.ownership){
            case TS::RegisterDependency:
                if(!ownershipRule.condition.isEmpty()){
                    s << INDENT << "if(" << ownershipRule.condition.replace("%arg", qt_var_name) << ")" << '\n'
                      << INDENT << "    QtJambiAPI::registerDependency(" << __jni_env << ", " << var_name << ", __this_nativeId);" << '\n';
                }else{
                    s << INDENT << "QtJambiAPI::registerDependency(" << __jni_env << ", " << var_name << ", __this_nativeId);" << '\n';
                }
                break;
            default:
                if (type->isContainer() && ownershipRule.ownership != TS::Invalidate){
                    if(type->instantiations().size()==1){
                        bool isQObject = (type->instantiations()[0]->typeEntry()->isComplex()
                                && static_cast<const ComplexTypeEntry*>(type->instantiations()[0]->typeEntry())->isQObject());
                        QString indent;
                        if(!ownershipRule.condition.isEmpty()){
                            s << INDENT << "if(" << ownershipRule.condition.replace("%arg", qt_var_name) << ") {" << '\n';
                            indent = "    ";
                        }
                        s << INDENT << indent << "for(auto __element : " << qt_var_name << "){" << '\n'
                          << INDENT << indent << "    ";
                        switch(ownershipRule.ownership){
                        case TS::TargetLangOwnership:
                            s << "QtJambiAPI::setJavaOwnership"; break;
                        case TS::CppOwnership:
                            s << "QtJambiAPI::setCppOwnership";
                            if(!isQObject && var_index==0 && language==TS::ShellCode)
                                s << "AndInvalidate";
                            break;
                        default:
                            s << "QtJambiAPI::setDefaultOwnership"; break;
                        }
                        if(isQObject)
                            s << "ForTopLevelObject";
                        s << "(" << __jni_env << ", ";
                        if(isQObject && type->instantiations()[0]->indirections().isEmpty())
                            s << "&";
                        s << "__element);" << '\n';
                        s << INDENT << indent << "}" << '\n';
                        if(!ownershipRule.condition.isEmpty())
                            s << INDENT << "}" << '\n';
                    }
                }else if (type->isSmartPointer() && ownershipRule.ownership != TS::Invalidate){
                    if(type->instantiations().size()==1){
                        bool isQObject = (type->instantiations()[0]->typeEntry()->isComplex()
                                && static_cast<const ComplexTypeEntry*>(type->instantiations()[0]->typeEntry())->isQObject());
                        QString indent;
                        if(!ownershipRule.condition.isEmpty()){
                            indent = "    ";
                            s << INDENT << "if(" << ownershipRule.condition.replace("%arg", qt_var_name) << "){" << '\n';
                        }
                        switch(ownershipRule.ownership){
                        case TS::TargetLangOwnership:
                            s << INDENT << indent << "QtJambiAPI::setJavaOwnership"; break;
                        case TS::CppOwnership:
                            s << INDENT << indent << "QtJambiAPI::setCppOwnership";
                            if(!isQObject && var_index==0 && language==TS::ShellCode)
                                s << "AndInvalidate";
                            break;
                        default:
                            s << INDENT << indent << "QtJambiAPI::setDefaultOwnership"; break;
                        }
                        if(isQObject){
                            s << "ForTopLevelObject(" << __jni_env << ", " << qt_var_name;
                            const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(type->typeEntry());
                            switch(pentry->type()){
                            case SmartPointerTypeEntry::QScopedPointer:
                                if(var_index==0 && language==TS::ShellCode)
                                    break;
                                if(var_index>0 && language==TS::NativeCode)
                                    break;
                                Q_FALLTHROUGH();
                            default:
                                s << ".get()";
                                break;
                            }
                            s << ");" << '\n';
                        }else{
                            s << "(" << __jni_env << ", " << var_name << ");" << '\n';
                        }
                        if(ownershipRule.ownership==TS::CppOwnership && !isQObject){
                            // (var_index==0 && language==TS::ShellCode) already done
                            if(var_index>0 && language==TS::NativeCode){
                                if(ownershipRule.condition.isEmpty())
                                    s << INDENT << indent << "QTJAMBI_INVALIDATE_AFTER_USE(" << __jni_env << ", " << var_name << ");" << '\n';
                                else{
                                    s << INDENT << indent << qtjambi_scope << ".addObjectInvalidation(" << __jni_env << ", " << var_name << ");" << '\n';
                                }
                            }
                        }
                        if(!ownershipRule.condition.isEmpty())
                            s << INDENT << "}" << '\n';
                    }
                }else{
                    if(type->isQObject() && ownershipRule.ownership == TS::Invalidate)
                        return;
                    QString indent;
                    if(!ownershipRule.condition.isEmpty()){
                        indent = "    ";
                        s << INDENT << "if(" << ownershipRule.condition.replace("%arg", qt_var_name) << ") {" << '\n';
                    }
                    switch(ownershipRule.ownership){
                    case TS::TargetLangOwnership:
                        s << INDENT << indent << "QtJambiAPI::setJavaOwnership"; break;
                    case TS::CppOwnership:
                        s << INDENT << indent << "QtJambiAPI::setCppOwnership";
                        if(!type->isQObject() && var_index==0 && language==TS::ShellCode)
                            s << "AndInvalidate";
                        break;
                    case TS::Invalidate:
                        if(var_index==0){
                            s << INDENT << indent << "InvalidateAfterUse::invalidate";
                        }else{
                            if(ownershipRule.condition.isEmpty())
                                s << INDENT << indent << "QTJAMBI_INVALIDATE_AFTER_USE";
                            else{
                                s << INDENT << indent << qtjambi_scope << ".addObjectInvalidation";
                            }
                        }
                        break;
                    case TS::ForcedInvalidate:
                        if(var_index==0){
                            s << INDENT << indent << "ForcedInvalidateAfterUse::invalidate";
                        }else{
                            if(ownershipRule.condition.isEmpty())
                                s << INDENT << indent << "QTJAMBI_FORCED_INVALIDATE_AFTER_USE";
                            else{
                                s << INDENT << indent << qtjambi_scope << ".addForcedObjectInvalidation";
                            }
                        }
                        break;
                    default:
                        s << INDENT << indent << "QtJambiAPI::setDefaultOwnership"; break;
                    }
                    if(type->isQObject())
                        s << "ForTopLevelObject";
                    s << "(" << __jni_env << ", ";
                    if(type->isQObject()){
                        if(type->indirections().isEmpty())
                            s << "&";
                        s << qt_var_name << ");" << '\n';
                    }else{
                        s << var_name << ");" << '\n';
                    }
                    if(ownershipRule.ownership==TS::CppOwnership && !type->isQObject()){
                        // (var_index==0 && language==TS::ShellCode) already done
                        if(var_index>0 && language==TS::NativeCode){
                            if(ownershipRule.condition.isEmpty())
                                s << INDENT << indent << "QTJAMBI_INVALIDATE_AFTER_USE(" << __jni_env << ", " << var_name << ");" << '\n';
                            else{
                                s << INDENT << indent << qtjambi_scope << ".addObjectInvalidation(" << __jni_env << ", " << var_name << ");" << '\n';
                            }
                        }
                    }
                    if(!ownershipRule.condition.isEmpty())
                        s << INDENT << "}" << '\n';
                }
                break;
            }
        }
    } else {
        if(implementor->typeEntry()->isQObject() && ownershipRule.ownership == TS::Invalidate)
            return;
        QString indent;
        if(!ownershipRule.condition.isEmpty()){
            indent = "    ";
            s << INDENT << "if(" << ownershipRule.condition.replace("%arg", qt_var_name) << ") {" << '\n';
        }
        QString additionalArgument;
        switch(ownershipRule.ownership){
        case TS::TargetLangOwnership:
            s << INDENT << indent << "QtJambiAPI::setJavaOwnership"; break;
        case TS::CppOwnership:
            s << INDENT << indent<< "QtJambiAPI::setCppOwnership"; break;
        case TS::Invalidate:
            s << INDENT << indent<< "InvalidateAfterUse::invalidate";
            break;
        case TS::ForcedInvalidate:
            s << INDENT << indent<< "ForcedInvalidateAfterUse::invalidate";
            break;
        default:
            s << INDENT << indent<< "QtJambiAPI::setDefaultOwnership"; break;
        }
        if(implementor->typeEntry()->isQObject())
            s << "ForTopLevelObject";
        s << "(" << __jni_env << ", ";
        if(implementor->typeEntry()->isQObject()){
            s << qt_var_name;
        }else{
            s << var_name;
        }
        s << additionalArgument << ");" << '\n';
        if(ownershipRule.ownership==TS::CppOwnership && !implementor->typeEntry()->isQObject()){
            if(var_index==0 && language==TS::ShellCode){
                s << INDENT << indent << "InvalidateAfterUse::invalidate(" << __jni_env << ", " << var_name << ");" << '\n';
            }else if(var_index>0 && language==TS::NativeCode){
                if(ownershipRule.condition.isEmpty())
                    s << INDENT << indent << "QTJAMBI_INVALIDATE_AFTER_USE(" << __jni_env << ", " << var_name << ");" << '\n';
                else{
                    s << INDENT << indent << qtjambi_scope << ".addObjectInvalidation(" << __jni_env << ", " << var_name << ");" << '\n';
                }
            }
        }
        if(!ownershipRule.condition.isEmpty())
            s << INDENT << "}" << '\n';
    }

}

void CppImplGenerator::writeShellFunction(QTextStream &s, const MetaFunction *java_function, const MetaClass *implementor, int id) {
    if (java_function->isFinalInCpp() && !java_function->isVirtualSlot())
        return;
    QStringList pps = getFunctionPPConditions(java_function);
    if(!pps.isEmpty()){
        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
    }

    writeFunctionSignature(s, java_function, implementor, QString(), Option(OriginalName | FunctionOverride));

    s << '\n'
      << "{" << '\n';
    {
        MetaType* originalReferenceFunctionType = nullptr;
        MetaType *function_type = java_function->type();
        const MetaArgumentList& arguments = java_function->arguments();
        INDENTATION(INDENT);
        QString java_function_signature = java_function->originalSignature();
        if(java_function_signature.isEmpty())
            java_function_signature = java_function->minimalSignature();
        bool isRemovedFromTargetLang = java_function->isRemovedFrom(implementor, TS::TargetLangCode)
                                        || java_function->isRemovedFrom(java_function->declaringClass(), TS::TargetLangCode);
        QString returnVariable = "__qt_return_value";

        bool useEventExceptionBlocker = java_function->isNoExcept()
                && java_function->isBlockExceptions()
                && implementor->isQCoreApplication()
                && java_function->name()=="notify";
        // Writes the call of the base class function when Java is not involved
        // (no Java override, or no JVM available). Shell code injections at
        // position BaseCall are placed after the call; the result is available as __qt_return_value.
        auto writeShellBaseCall = [&](){
            const bool hasBaseCallInjections = hasCodeInjections(java_function, implementor, {CodeSnip::BaseCall}, TS::ShellCode);
            if(java_function->isBlockExceptions()){
                if(useEventExceptionBlocker){
                    s << INDENT << "QtJambiExceptionNonRaisingBlocker __qj_exceptionBlocker;" << '\n';
                }else{
                    s << INDENT << "QtJambiExceptionBlocker __qj_exceptionBlocker;" << '\n';
                }
                if(function_type){
                    s << INDENT;
                    writeTypeInfo(s, function_type);
                    s << " __qt_return_value = ";
                    writeBaseClassFunctionCall(s, java_function, implementor, NoReturnStatement);
                    if(hasBaseCallInjections)
                        writeCodeInjections(s, java_function, implementor, CodeSnip::BaseCall, TS::ShellCode, "", "");
                    s << INDENT << "__qj_exceptionBlocker.release();" << '\n'
                      << INDENT << "return " << returnVariable << ";" << '\n';
                }else{
                    writeBaseClassFunctionCall(s, java_function, implementor);
                    if(hasBaseCallInjections)
                        writeCodeInjections(s, java_function, implementor, CodeSnip::BaseCall, TS::ShellCode, "", "");
                    s << INDENT << "__qj_exceptionBlocker.release();" << '\n';
                }
            }else if(hasBaseCallInjections){
                if(function_type){
                    s << INDENT;
                    writeTypeInfo(s, function_type);
                    s << " __qt_return_value = ";
                    writeBaseClassFunctionCall(s, java_function, implementor, NoReturnStatement);
                    writeCodeInjections(s, java_function, implementor, CodeSnip::BaseCall, TS::ShellCode, "", "");
                    s << INDENT << "return " << returnVariable << ";" << '\n';
                }else{
                    writeBaseClassFunctionCall(s, java_function, implementor);
                    writeCodeInjections(s, java_function, implementor, CodeSnip::BaseCall, TS::ShellCode, "", "");
                }
            }else{
                writeBaseClassFunctionCall(s, java_function, implementor);
            }
        };
        if (!isRemovedFromTargetLang && (!java_function->isFinalInCpp() || java_function->isVirtualSlot())) {
            s << INDENT << "if(jmethodID method_id = __shell_javaMethod(" << id << ")){" << '\n';
            {
                INDENTATION(INDENT);
                bool useModelCache = false;
                if(java_function->declaringClass()->typeEntry()->isQAbstractItemModel()
                   && (java_function_signature==QStringLiteral(u"rowCount(QModelIndex)const")
                       || java_function_signature==QStringLiteral(u"columnCount(QModelIndex)const"))){
                    useModelCache = true;
                    s << INDENT << "ModelData* modelData = __shell_modelData();" << '\n'
                      << INDENT << "if(modelData){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "int __qt_return_value = 0;" << '\n';
                        s << INDENT << "if(modelData->get_" << java_function->name() << "(this, __qt_return_value";
                        for(MetaArgument *argument : arguments) {
                            s << ", " << argument->indexedName();
                        }
                        s << "))" << '\n'
                          << INDENT << "    return __qt_return_value;" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                QString lines;
                bool needsScope = false;
                {
                    QTextStream s(&lines);
                    INDENTATION(INDENT);
                    QString _javaName;
                    QString _jniName;
                    QString new_return_type = java_function->typeReplaced(0, &_javaName, &_jniName);
                    bool has_function_type = ((function_type!= nullptr
                                               || !new_return_type.isEmpty())
                                              && new_return_type != "void");
                    if (function_type && !java_function->isSelfReturningFunction()) {
                        s << INDENT;
                        if(function_type->getReferenceType()!=MetaType::NoReference){
                            originalReferenceFunctionType = function_type;
                            function_type = function_type->copy();
                            function_type->setReferenceType(MetaType::NoReference);
                            function_type->setIndirections({false});
                            MetaBuilder::decideUsagePattern(function_type);
                        }
                        bool done = false;
                        if(function_type->isSmartPointer()){
                            const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(function_type->typeEntry());
                            switch(pentry->type()){
                            case SmartPointerTypeEntry::QScopedPointer:
                                if(function_type->instantiations().size()>0){
                                    writeTypeInfo(s, function_type->instantiations()[0], SkipName);
                                    s << " *__qt_return_value{nullptr};" << '\n';
                                    done = true;
                                    returnVariable.clear();
                                    QTextStream s2(&returnVariable);
                                    writeTypeInfo(s2, function_type, SkipName);
                                    s2 << "(__qt_return_value)";
                                }
                                break;
                            default:
                                break;
                            }
                        }
                        if(!done){
                            writeTypeInfo(s, function_type, SkipName);
                            if(function_type && (function_type->isPrimitive() || function_type->isEnum() || !function_type->indirections().isEmpty())){
                                s << " __qt_return_value = " << default_return_statement_qt(function_type, AbstractGenerator::NoReturnStatement) << ";" << '\n';
                            }else{
                                bool finished = false;
                                if(const ComplexTypeEntry* ctype = dynamic_cast<const ComplexTypeEntry*>(function_type->typeEntry())){
                                    if(!ctype->hasPublicDefaultConstructor() && ctype->hasNonPrivateConstructors() && ctype->name()!="QItemSelection"){
                                        CustomFunction customFunction = ctype->customConstructor(ComplexTypeEntry::DefaultConstructor);
                                        if(customFunction.hasCode()){
                                            finished = true;
                                            s << " __qt_return_value = *reinterpret_cast<";
                                            writeTypeInfo(s, function_type, SkipName);
                                            s << "*>(QMetaType::";
                                                s << "fromType<";
                                                writeTypeInfo(s, function_type, SkipName);
                                                s << ">()";
                                            s << ".create());" << '\n';
                                        }
                                    }
                                }
                                if(!finished)
                                    s << " __qt_return_value;" << '\n';	// declaration only
                            }
                        }
                    }
                    s << INDENT << "QTJAMBI_TRY {" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "if(jobject __java_this = " << shellClassName(implementor) << "::__shell()->getJavaObjectLocalRef(__jni_env)){" << '\n';
                        {
                            INDENTATION(INDENT);
                            {
                                QString lines;
                                {
                                    QTextStream s(&lines);
                                    if(java_function->isPaintMethod())
                                        s << INDENT << "AboutToPaint __qj_aboutToPaint(__jni_env, __java_this);" << '\n';
                                    writeCodeInjections(s, java_function, implementor, CodeSnip::Beginning, TS::ShellCode, "__jni_env", "__jni_env.scope()");

                                    for(MetaArgument *argument : arguments) {
                                        if (java_function->argumentRemoved(argument->argumentIndex() + 1)==ArgumentRemove_No) {
                                            const bool invalidateByScope = java_function->resetObjectAfterUse(argument->argumentIndex() + 1)
                                                    && !java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)
                                                    && !java_function->hasConversionRule(TS::ShellCode, argument->argumentIndex() + 1)
                                                    && canInvalidateArgumentByScope(argument->type());
                                            if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                                                    || java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
                                                writeQtToJava(s,
                                                              argument->type(),
                                                              argument->indexedName(),
                                                              "__java_" + argument->indexedName(),
                                                              java_function, nullptr,
                                                              argument->argumentIndex() + 1,
                                                              invalidateByScope ? InvalidateAfterUseByScope : NoOption,
                                                              "__jni_env", "__jni_env.scope()");
                                            }

                                            if (!invalidateByScope && java_function->resetObjectAfterUse(argument->argumentIndex() + 1)){
                                                if (argument->type()->isContainer()){
                                                    if(static_cast<const ContainerTypeEntry *>(argument->type()->typeEntry())->type()==ContainerTypeEntry::std_array){
                                                        s << INDENT << "QTJAMBI_INVALIDATE_ARRAY_AFTER_USE(__jni_env, __java_" << argument->indexedName() << ");" << '\n';
                                                    }else{
                                                        s << INDENT << "QTJAMBI_INVALIDATE_CONTAINER_AFTER_USE(__jni_env, __java_" << argument->indexedName() << ");" << '\n';
                                                    }
                                                }else if (argument->type()->isArray()){
                                                    s << INDENT << "QTJAMBI_INVALIDATE_ARRAY_AFTER_USE(__jni_env, __java_" << argument->indexedName() << ");" << '\n';
                                                }else{
                                                    s << INDENT << "QTJAMBI_INVALIDATE_AFTER_USE(__jni_env, __java_" << argument->indexedName() << ");" << '\n';
                                                }
                                            }
                                        }
                                    }

                                    for (int i = 0; i < arguments.size(); ++i)
                                        writeOwnership(s, java_function, nullptr, "__java_" + arguments.at(i)->indexedName(), arguments.at(i)->indexedName(), i + 1, implementor, TS::ShellCode, "__jni_env", "__jni_env.scope()");

                                    s << INDENT;
                                    QString typeWrap;
                                    if (has_function_type && !java_function->isSelfReturningFunction()) {
                                        if(_jniName.isEmpty()){
                                            if(!_javaName.isEmpty())
                                                _jniName = jniName(_javaName);
                                            else if (new_return_type.isEmpty())
                                                _jniName = jniName(function_type);
                                            else
                                                _jniName = jniName(new_return_type);
                                        }
                                        if(_jniName=="jstring"
                                                || _jniName=="jclass"
                                                || _jniName=="jthrowable"
                                                || _jniName.endsWith("Array"))
                                            typeWrap = _jniName;
                                        s << _jniName << " " << "__java_return_value = ";	// declaration only
                                    }

                                    if(!typeWrap.isEmpty())
                                        s << typeWrap << "(";
                                    s << "__jni_env->";
                                    if (new_return_type.isEmpty()) {
                                        s << callXxxMethod(java_function->type());
                                    } else if (!has_function_type) {
                                        s << "CallVoidMethod";
                                    } else {
                                        s << callXxxMethod(new_return_type);
                                    }

                                    s << "(__java_this, method_id";
                                    for (int i = 0; i < arguments.size(); ++i) {
                                        if (java_function->argumentRemoved(i + 1)!=ArgumentRemove_No) {
                                            continue;
                                        }
                                        s << ", ";
                                        break;
                                    }
                                    writeFunctionCallArguments(s, java_function, "__java_", Option(NoCasts | SkipRemovedArguments));
                                    s << ")";
                                    if(!typeWrap.isEmpty())
                                        s << ")";
                                    s << ";" << '\n';
                                    // We'd like to not emit this line below, if the one just outside the
                                    //  generated brace section is next.
                                    s << INDENT << "__jni_env.checkException( QTJAMBI_STACKTRACEINFO_NOENV );" << '\n';

                                    if (has_function_type && !java_function->isSelfReturningFunction()) {
                                        QString scopeName = java_function->returnScopeIndex()>=0 ? QStringLiteral(u"__qtjambi_return_scope") : QStringLiteral(u"__jni_env.scope()");
                                        if(java_function->hasConversionRule(TS::ShellCode, 0)){
                                            QString convert;
                                            {
                                                QTextStream s(&convert);
                                                writeJavaToQt(s, function_type, "´%out´", "__java_return_value",
                                                              java_function, nullptr, 0, Option(GlobalRefJObject | NoEnumAsInts), "__jni_env",
                                                              scopeName);
                                            }
                                            if(convert.trimmed().startsWith("´%out´")){
                                                s << convert.replace("´%out´", "__qt_return_value");
                                            }else{
                                                writeJavaToQt(s, function_type, "__qt_return_value_tmp", "__java_return_value",
                                                              java_function, nullptr, 0, Option(GlobalRefJObject | NoEnumAsInts), "__jni_env",
                                                              scopeName);
                                                if(java_function->type()){
                                                    if(java_function->type()->indirections().isEmpty())
                                                        s << INDENT << "__qt_return_value = std::move(__qt_return_value_tmp);" << '\n';
                                                    else
                                                        s << INDENT << "__qt_return_value = __qt_return_value_tmp;" << '\n';
                                                }
                                            }
                                        }else{
                                            writeJavaToQt(s, function_type, "__qt_return_value", "__java_return_value",
                                                          java_function, nullptr, 0, Option(NoTmpVariable | GlobalRefJObject | NoEnumAsInts), "__jni_env",
                                                          scopeName);
                                        }
                                        QString defaultValue = java_function->nullPointerDefaultValue();
                                        if (!defaultValue.isEmpty()){
                                            s << INDENT << "if (__java_return_value == nullptr) {" << '\n';
                                            {
                                                INDENTATION(INDENT);
                                                s << INDENT << "__qt_return_value = " << defaultValue << ";";
                                            }
                                            s << INDENT << "}" << '\n';
                                        }
                                        if (java_function->nullPointersDisabled()) {
                                            s << INDENT << "if (__java_return_value == nullptr) {" << '\n';
                                            {
                                                INDENTATION(INDENT);
                                                s << INDENT << "JavaException::raiseNullPointerException(__jni_env, QStringLiteral(\"Method %1." << java_function->name()
                                                  << " must not return null.\").arg(QtJambiAPI::getObjectClassName(__jni_env, __java_this)) QTJAMBI_STACKTRACEINFO );" << '\n';
                                            }

                                            s << INDENT << "}" << '\n';
                                        }
                                    } else if (java_function->hasConversionRule(TS::ShellCode, 0)) {
                                        writeConversionRule(s, TS::ShellCode, java_function, nullptr, 0, "<invalid>", "<invalid>", NoOption, "__jni_env", "__jni_env.scope()");
                                    }

                                    writeOwnership(s, java_function, nullptr, "this", "__java_this", -1, implementor, TS::ShellCode, "__jni_env", "__jni_env.scope()");
                                    writeOwnership(s, java_function, nullptr, "__java_return_value", "__qt_return_value", 0, implementor, TS::ShellCode, "__jni_env", "__jni_env.scope()");
                                    writeCodeInjections(s, java_function, implementor, CodeSnip::End, TS::ShellCode, "__jni_env", "__jni_env.scope()");
                                    if (function_type && !java_function->isSelfReturningFunction()){
                                        if(java_function->nullPointersDisabled() || originalReferenceFunctionType){
                                            s << INDENT << "if(!__qt_return_value)" << '\n';
                                            s << INDENT << "    JavaException::raiseNullPointerException(__jni_env, \"" << implementor->typeEntry()->qualifiedCppName() << "::" << java_function->minimalSignature() << ": Unexpected null pointer returned.\" QTJAMBI_STACKTRACEINFO );" << '\n';
                                        }
                                    }
                                }
                                if(lines.contains(QStringLiteral(u"__jni_env.scope()"))){
                                    needsScope = true;
                                }
                                if(java_function->returnScopeIndex()>=0){
                                    if(lines.contains(QStringLiteral(u"__qtjambi_return_scope"))){
                                        s << INDENT << "QtJambiScope& __qtjambi_return_scope = *" << shellClassName(implementor) << "::__shell()->returnScope(__jni_env, typeid(" << implementor->typeEntry()->qualifiedCppName() << "), "
                                          << java_function->returnScopeIndex() << ");" << '\n';
                                    }
                                }
                                s << lines;
                            }
                        }
                        s << INDENT << "} else {" << '\n';         // !__shell()->getJavaObjectLocalRef(__jni_env)
                        {
                            INDENTATION(INDENT);
                            QSharedPointer<Indentation> needIndent;
                            if(implementor->isQObject()){
                                if(arguments.size()==1
                                        && arguments.at(0)->type()->typeEntry()->qualifiedCppName()=="QEvent"
                                        && java_function->name()=="event"){
                                    s << INDENT << "if(" << arguments.at(0)->indexedName() << "->type()==QEvent::DeferredDelete || " << arguments.at(0)->indexedName() << "->type()==QEvent::ChildRemoved){" << '\n';
                                    {
                                        INDENTATION(INDENT);
                                        s << INDENT << "__qt_return_value = ";
                                        if(java_function->isAbstract()){
                                            s << "QObject::event(" << arguments.at(0)->indexedName() << ");" << '\n';
                                        }else{
                                            writeBaseClassFunctionCall(s, java_function, implementor, NoReturnStatement);
                                        }
                                    }
                                    s << INDENT << "} else {" << '\n';
                                    needIndent.reset(new Indentation(INDENT));
                                }else if(arguments.size()==2
                                         && arguments.at(0)->type()->typeEntry()->qualifiedCppName()=="QObject"
                                         && arguments.at(1)->type()->typeEntry()->qualifiedCppName()=="QEvent"
                                         && java_function->name()=="eventFilter"){
                                     s << INDENT << "if(" << arguments.at(1)->indexedName() << "->type()==QEvent::DeferredDelete || " << arguments.at(1)->indexedName() << "->type()==QEvent::ChildRemoved){" << '\n';
                                     {
                                         INDENTATION(INDENT);
                                         s << INDENT << "__qt_return_value = ";
                                         if(java_function->isAbstract()){
                                             s << "QObject::eventFilter("
                                               << arguments.at(0)->indexedName()
                                               << ", " << arguments.at(1)->indexedName() << ");" << '\n';
                                         }else{
                                             writeBaseClassFunctionCall(s, java_function, implementor, NoReturnStatement);
                                         }
                                     }
                                     s << INDENT << "} else {" << '\n';
                                     needIndent.reset(new Indentation(INDENT));
                                }
                            }
                            // FIXME: Use helper method
                            // Raise exception ?  Maybe this should be QtJambiNoNativeException
                            if(implementor->isQObject()){
                                s << INDENT << shellClassName(implementor) << "::__shell()->warnForMethod(\"" << implementor->typeEntry()->qualifiedCppName() << "::" << java_function_signature << "\", this);" << '\n';
                            }else{
                                s << INDENT << shellClassName(implementor) << "::__shell()->warnForMethod(\"" << implementor->typeEntry()->qualifiedCppName() << "::" << java_function_signature << "\");" << '\n';
                            }
                            QString defaultValue = java_function->nullPointerDefaultValue();
                            if (!defaultValue.isEmpty()){
                                s << INDENT << "__qt_return_value = " << defaultValue << ";";
                            }
                            if(needIndent){
                                needIndent.reset();
                                s << INDENT << "}" << '\n';
                            }
                        }
                        s << INDENT << "}" << '\n';
                    }
                    s << INDENT << "} QTJAMBI_CATCH(const JavaException& exn){" << '\n'
                      << INDENT << "    __jni_env.handleException(exn, this, \"" << implementor->typeEntry()->qualifiedCppName() << "::" << java_function_signature << "\");" << '\n'
                      << INDENT << "} QTJAMBI_TRY_END" << '\n';
                    if(java_function->isBlockExceptions())
                        s << INDENT << "__jni_env.releaseException();" << '\n';
                    if(java_function->isSelfReturningFunction()){
                        s << INDENT << "return *this;" << '\n';
                    }else if (function_type){
                        if(originalReferenceFunctionType){
                            delete function_type;
                            function_type = originalReferenceFunctionType;
                            s << INDENT << "return *__qt_return_value;" << '\n';
                        }else{
                            if(useModelCache){
                                s << INDENT << "if(modelData)" << '\n'
                                  << INDENT << "    modelData->set_" << java_function->name() << "(" << returnVariable;
                                for(MetaArgument *argument : arguments) {
                                    s << ", " << argument->indexedName();
                                }
                                s << ");" << '\n';
                            }
                            s << INDENT << "return " << returnVariable << ";" << '\n';
                        }
                    }
                }
                s << INDENT << "QTJAMBI_JAVA_METHOD_CALL(\"" << implementor->typeEntry()->qualifiedCppName() << "::"
                  << (java_function_signature.isEmpty() ? java_function->minimalSignature() : java_function_signature) << "\", this)" << '\n';
                if(needsScope){
                    lines = lines.replace(shellClassName(implementor)+"::__shell()->getJavaObjectLocalRef(__jni_env)", "__jni_env.getJavaObjectLocalRef()");
                    if(java_function->isNoExcept()){
                        if(java_function->isBlockExceptions()){
                            s << INDENT << "if (JniEnvironmentScopeExceptionInhibitorAndBlocker __jni_env{" << shellClassName(implementor) << "::__shell(), " << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }else{
                            s << INDENT << "if (JniEnvironmentScopeExceptionInhibitor __jni_env{" << shellClassName(implementor) << "::__shell(), " << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }
                    }else{
                        if(java_function->isBlockExceptions()){
                            s << INDENT << "if (JniEnvironmentScopeExceptionHandlerAndBlocker __jni_env{" << shellClassName(implementor) << "::__shell(), " << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }else{
                            s << INDENT << "if (JniEnvironmentScopeExceptionHandler __jni_env{" << shellClassName(implementor) << "::__shell(), " << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }
                    }
                }else{
                    if(java_function->isNoExcept()){
                        if(java_function->isBlockExceptions()){
                            if(useEventExceptionBlocker){
                                s << INDENT << "if (JniEnvironmentExceptionNonRaisingBlocker __jni_env{" << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                            }else{
                                s << INDENT << "if (JniEnvironmentExceptionInhibitorAndBlocker __jni_env{" << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                            }
                        }else{
                            s << INDENT << "if (JniEnvironmentExceptionInhibitor __jni_env{" << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }
                    }else{
                        if(java_function->isBlockExceptions()){
                            s << INDENT << "if (JniEnvironmentExceptionHandlerAndBlocker __jni_env{" << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }else{
                            s << INDENT << "if (JniEnvironmentExceptionHandler __jni_env{" << QString::number( 100*(arguments.size()+2) ) << "}) {" << '\n';
                        }
                    }
                }
                s << lines;
                // no environment
                if(java_function->isAbstract()){
                    if (originalReferenceFunctionType) {
                        s << INDENT << "}else{" << '\n';
                        s << INDENT << "    throw \"Call of java method " << implementor->typeEntry()->qualifiedCppName() << "::" << java_function->minimalSignature() << " without JVM.\";" << '\n';
                    }else if (function_type) {
                        s << INDENT << "}else{" << '\n';
                        s << INDENT << "    " << default_return_statement_qt(function_type, AbstractGenerator::NoOption) << ";" << '\n';
                    }
                }else{
                    s << INDENT << "}else{" << '\n';
                    INDENTATION(INDENT);
                    writeShellBaseCall();
                }
                s << INDENT << "}" << '\n';
            }// no method
            if(java_function->isAbstract()){
                if (originalReferenceFunctionType) {
                    s << INDENT << "}else{" << '\n';
                    s << INDENT << "    throw \"Call of pure virtual method " << implementor->typeEntry()->qualifiedCppName() << "::" << java_function->minimalSignature() << ".\";" << '\n';
                }else if (function_type) {
                    s << INDENT << "}else{" << '\n';
                    s << INDENT << "    " << default_return_statement_qt(function_type, AbstractGenerator::NoOption) << ";" << '\n';
                }
            }else{
                s << INDENT << "}else{" << '\n';
                INDENTATION(INDENT);
                writeShellBaseCall();
            }
            s << INDENT << "}" << '\n';
        } else {
            if (isRemovedFromTargetLang || java_function->isAbstract()) {
                // Avoid compiler warnings for unused parameters
                const MetaArgumentList& arguments = java_function->arguments();

                for(const MetaArgument *argument : arguments) {
                    if(java_function->argumentRemoved(argument->argumentIndex()+1)==ArgumentRemove_No)
                        s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                }
            }
            writeCodeInjections(s, java_function, implementor, CodeSnip::Beginning, TS::ShellCode, "__jni_env", "");
            writeBaseClassFunctionCall(s, java_function, implementor);
            writeCodeInjections(s, java_function, implementor, CodeSnip::End, TS::ShellCode, "__jni_env", "");
            if(java_function->isBlockExceptions())
                s << INDENT << "__qj_exceptionBlocker.release(__jni_env);" << '\n';
        }
    }
    s << "}" << '\n';
    if(!pps.isEmpty())
        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
    s << '\n';
}

// ### kill implementor

void CppImplGenerator::writePublicFunctionOverride(QTextStream &s,
        const MetaFunction *java_function,
        const MetaClass *implementor) {
    Q_ASSERT(java_function->originalAttributes()
             & (MetaAttributes::Protected
                | MetaAttributes::Final));

    QStringList pps = getFunctionPPConditions(java_function);
    if(!pps.isEmpty())
        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
    // The write a public override version of this function to be used by native functions
    writeFunctionSignature(s, java_function, implementor, "__qt_",
                           Option(UnderscoreSpaces | EnumAsInts
                                  | UseNativeIds | JNIProxyFunction | SkipRemovedArguments
                                  | (java_function->isFinal() ? NoOption : VirtualCall)
                                  | (java_function->isAbstract() ? SkipName : NoOption)));
    s << INDENT << '\n'
      << INDENT << "{" << '\n';
    QString lines;
    {
        QTextStream s(&lines);
        INDENTATION(INDENT);
        if(java_function->isBaseClassDelegateFunction()){
            s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
            s << INDENT << "Q_UNUSED(" << ( java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "__this" ) << ")" << '\n';
            s << INDENT;
            writeTypeInfo(s, java_function->type(), NoOption);
            s << "__qt_this = this;" << '\n';
            writeQtToJava(s, java_function->type(), "__qt_this", "",
                          java_function, nullptr, 0, Option(DirectReturn | NoTmpVariable),
                          "__jni_env", "",
                          java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
            s << ";" << '\n';
        }else{
            const MetaClass *cls = implementor ? implementor : java_function->ownerClass();
            const MetaType *function_type = java_function->type();
            QString qt_object_name = java_function->isStatic() ? cls->fullQualifiedCppName() : "this";
            bool hasThisVar = false;
            if(!java_function->isStatic() && !(java_function->isConstructor())){
                hasThisVar = java_function->needsCallThrough() || !java_function->implementingClass()->typeEntry()->isNativeIdBased();
            }
            s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
            if(hasThisVar)
                s << INDENT << "Q_UNUSED(" << ( java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "__this" ) << ")" << '\n';
            writeFinalFunctionSetup(s, java_function, qt_object_name, cls, Option(NoEnumAsInts | JNIProxyFunction));
            writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Beginning, TS::NativeCode, "__jni_env", "__qtjambi_scope");

            // Call the Qt function on the java object

            QString returnTypeReplacement = java_function->typeReplaced(0);
            if ((function_type || !returnTypeReplacement.isEmpty())) {
                const QString qt_return_value = "__qt_return_value";
                const QString java_return_value = "__java_return_value";
                if (function_type) {
                    s << INDENT;
                    writeTypeInfo(s, function_type, NoOption);
                    s << qt_return_value << " = ";
                }

                writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | JNIProxyFunction));

                bool hasReturn = java_function->replacedArgument().isEmpty() && returnTypeReplacement != "void";
                if(!hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::End}, TS::NativeCode)
                        && !hasOwnership(java_function, nullptr, 0, java_function->implementingClass(), TS::NativeCode)
                        && !java_function->hasConversionRule(TS::NativeCode, 0)){
                    if(hasReturn){
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeQtToJava(s, function_type, qt_return_value, "",
                                      java_function, nullptr, 0, Option(EnumAsInts | DirectReturn | NoTmpVariable),
                                      "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                      hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                        s << ";" << '\n';
                    }else if(function_type){
                        s << INDENT << "Q_UNUSED(" << qt_return_value << ")" << '\n';
                    }
                }else{
                    if(hasReturn){
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeQtToJava(s, function_type, qt_return_value, java_return_value,
                                      java_function, nullptr, 0, EnumAsInts,
                                      "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                      hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                    }else if(function_type){
                        s << INDENT << "Q_UNUSED(" << qt_return_value << ")" << '\n';
                    }
                    writeOwnership(s, java_function, nullptr, "__qt_this", "__java_this", -1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeOwnership(s, java_function, nullptr, java_return_value, qt_return_value, 0, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    if(hasReturn)
                        s << INDENT << "return " << java_return_value << ";" << '\n';
                }
            } else {
                s << INDENT;
                writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | JNIProxyFunction));

                writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
            }
        }
    }
    if(lines.contains("__qtjambi_scope")){
        s << INDENT << "    QtJambiScope __qtjambi_scope" << ( java_function->isStatic() ? "" : (java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
        if(!pps.isEmpty()){
            s << INDENT << "    Q_UNUSED(__qtjambi_scope)" << '\n';
        }
    }
    s << lines;
    s << INDENT << "}" << '\n';
    if(!pps.isEmpty())
        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
    s << '\n';
}


void CppImplGenerator::writeVirtualFunctionOverride(QTextStream &s,
        const MetaFunction *java_function,
        const MetaClass *implementor) {
    if (java_function->wasPrivate())
        return ;

    QStringList pps = getFunctionPPConditions(java_function);
    if(!pps.isEmpty())
        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';

    Q_ASSERT(!java_function->isFinalInCpp());

    // The write a public override version of this function to be used by native functions
    writeFunctionSignature(s, java_function, implementor, "__qt_",
                           Option((java_function->isFinal() ? NoOption : VirtualCall) | EnumAsInts | UnderscoreSpaces | JNIProxyFunction | UseNativeIds | SkipRemovedArguments) );
    s << '\n'
      << INDENT << "{" << '\n';
    QString lines;
    {
        QTextStream s(&lines);
        INDENTATION(INDENT);
        const MetaClass *cls = implementor ? implementor : java_function->ownerClass();
        const MetaType *function_type = java_function->type();
        QString qt_object_name = java_function->isStatic() ? cls->fullQualifiedCppName() : "this";
        bool hasThisVar = false;
        if(!java_function->isStatic() && !(java_function->isConstructor())){
            hasThisVar = java_function->needsCallThrough() || !java_function->implementingClass()->typeEntry()->isNativeIdBased();
        }
        if(java_function->implementingClass()->typeEntry()->isNativeIdBased()){
            s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
            s << INDENT << "Q_ASSERT(!!__this_nativeId);" << '\n';
        }
        writeFinalFunctionSetup(s, java_function, qt_object_name, cls, Option(NoEnumAsInts | UseNativeIds | JNIProxyFunction));
        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Beginning, TS::NativeCode, "__jni_env", "__qtjambi_scope");

        // Call the Qt function on the java object
        if(java_function->isBlockExceptions())
            s << INDENT << "QtJambiExceptionBlocker __qj_exceptionBlocker;" << '\n';

        QString typeReplaced = java_function->typeReplaced(0);
        if ((function_type || !typeReplaced.isEmpty()) && !java_function->isSelfReturningFunction()) {
            const QString qt_return_value = "__qt_return_value";
            const QString java_return_value = "__java_return_value";
            if(java_function->implementingClass()->typeEntry()->isNativeIdBased()){
                s << INDENT << "if (QtJambiShell::isShell(__this_nativeId)) {" << '\n';
            }else{
                if(java_function->implementingClass()->typeEntry()->designatedInterface())
                    s << INDENT << "if (QtJambiShell::javaInterfaceHasShell(__jni_env, __this)) {" << '\n';
                else
                    s << INDENT << "if (QtJambiShell::javaObjectHasShell(__jni_env, __this)) {" << '\n';
            }
            {
                INDENTATION(INDENT);
                if(java_function->isAbstract()){
                    s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"Call of pure virtual method " << implementor->qualifiedCppName() << "::" << java_function->signature() << ".\" QTJAMBI_STACKTRACEINFO );" << '\n';
                    s << INDENT << "throw \"Call of pure virtual method " << implementor->qualifiedCppName() << "::" << java_function->signature() << ".\";" << '\n';
                }else{
                    s << INDENT;
                    if (function_type) {
                        writeTypeInfo(s, function_type, NoOption);
                        s << qt_return_value << " = ";
                    }
                    writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | JNIProxyFunction));
                    if(java_function->isBlockExceptions())
                        s << INDENT << "__qj_exceptionBlocker.release(__jni_env);" << '\n';

                    if(!hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::End}, TS::NativeCode)
                            && !hasOwnership(java_function, nullptr, 0, java_function->implementingClass(), TS::NativeCode)
                            && !java_function->hasConversionRule(TS::NativeCode, 0)){
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeQtToJava(s, function_type, qt_return_value, "",
                                      java_function, nullptr, 0, Option(EnumAsInts | DirectReturn | NoTmpVariable),
                                      "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                      hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                        s << ";" << '\n';
                    }else{
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeQtToJava(s, function_type, qt_return_value, java_return_value,
                                      java_function, nullptr, 0, EnumAsInts,
                                      "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                      hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                        writeOwnership(s, java_function, nullptr, "__qt_this", "__java_this", -1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeOwnership(s, java_function, nullptr, java_return_value, qt_return_value, 0, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        s << INDENT << "return " << java_return_value << ";" << '\n';
                    }
                }
            }
            s << INDENT << "} else {" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT;
                if (function_type) {
                    writeTypeInfo(s, function_type, NoOption);
                    s << qt_return_value << " = ";
                }
                writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | VirtualCall | JNIProxyFunction));
                if(java_function->isBlockExceptions())
                    s << INDENT << "__qj_exceptionBlocker.release(__jni_env);" << '\n';

                if(!hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::End}, TS::NativeCode)
                        && !hasOwnership(java_function, nullptr, 0, java_function->implementingClass(), TS::NativeCode)
                        && !java_function->hasConversionRule(TS::NativeCode, 0)){
                    writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeQtToJava(s, function_type, qt_return_value, "",
                                  java_function, nullptr, 0, Option(EnumAsInts | DirectReturn | NoTmpVariable),
                                  "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                  hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                    s << ";" << '\n';
                }else{
                    writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeQtToJava(s, function_type, qt_return_value, java_return_value,
                                  java_function, nullptr, 0, EnumAsInts,
                                  "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                  hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                    writeOwnership(s, java_function, nullptr, "__qt_this", "__java_this", -1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeOwnership(s, java_function, nullptr, java_return_value, qt_return_value, 0, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    s << INDENT << "return " << java_return_value << ";" << '\n';
                }
            }
            s << INDENT << "}" << '\n';
        } else {
            if(java_function->implementingClass()->typeEntry()->isNativeIdBased()){
                s << INDENT << "if (QtJambiShell::isShell(__this_nativeId)) {" << '\n';
            }else{
                if(java_function->implementingClass()->typeEntry()->designatedInterface())
                    s << INDENT << "if (QtJambiShell::javaInterfaceHasShell(__jni_env, __this)) {" << '\n';
                else
                    s << INDENT << "if (QtJambiShell::javaObjectHasShell(__jni_env, __this)) {" << '\n';
            }
            {
                INDENTATION(INDENT);
                if(java_function->isAbstract()){
                    s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"Call of pure virtual method " << implementor->qualifiedCppName() << "::" << java_function->signature() << ".\" QTJAMBI_STACKTRACEINFO );" << '\n';
                    s << INDENT << "throw \"Call of pure virtual method " << implementor->qualifiedCppName() << "::" << java_function->signature() << ".\";" << '\n';
                }else{
                    s << INDENT;
                    writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | JNIProxyFunction));
                }
            }
            s << INDENT << "} else {" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT;
                writeBaseClassFunctionCall(s, java_function, implementor, Option(NoEnumAsInts | NoReturnStatement | VirtualCall | JNIProxyFunction));
            }
            s << INDENT << "}" << '\n';
            if(java_function->isBlockExceptions())
                s << INDENT << "__qj_exceptionBlocker.release(__jni_env);" << '\n';

            writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
            if(java_function->isSelfReturningFunction()){
                s << INDENT << "return nullptr;" << '\n';
            }
        }
    }
    lines = lines.replace("__qt_this", "this");
    if(lines.contains("__qtjambi_scope")){
        s << INDENT << "    QtJambiScope __qtjambi_scope" << ( java_function->isStatic() ? "" : (java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
        if(!pps.isEmpty()){
            s << INDENT << "    Q_UNUSED(__qtjambi_scope)" << '\n';
        }
    }
    s << lines;
    s << INDENT << "}" << '\n';
    if(!pps.isEmpty())
        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
    s << '\n';
}


bool CppImplGenerator::writeBaseClassFunctionCall(QTextStream &s,
        const MetaFunction *java_function,
        const MetaClass *,
        Option options) {
    bool rv = false;    // did we emit a "return"
    if ((options & NoReturnStatement) == 0)
        s << INDENT;
    if (java_function->isAbstract() && !(options & VirtualCall)) {
        s << default_return_statement_qt(java_function->type(), options) << ";" << '\n';
        if ((options & NoReturnStatement) == 0)
            rv = true;
    } else {
        QScopedPointer<Indentation> idt;
        const MetaClass *implementor = java_function->implementingClass();
        if (java_function->isInterfaceFunction())
            implementor = java_function->interfaceClass()->primaryInterfaceImplementor();
        const bool enableInterfaceCast = false;
        if (enableInterfaceCast
                && (options & VirtualCall) == VirtualCall
                && !(options & SuperCall)
                && java_function->isInterfaceFunction()
                && java_function->wasProtected()){
            //create accessor class for protected interface functions
            if((options & NoReturnStatement) && java_function->type()){
                s << "[&]() -> ";
                writeTypeInfo(s, java_function->type(), NoOption);
                s << "{" << '\n';
                idt.reset(new Indentation(INDENT, 2));
            }
            s << INDENT << "struct __qt_ProtectedAccess : public " << implementor->qualifiedCppName() << "{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT;
                writeFunctionSignature(s, java_function, nullptr, "__public_",
                                       Option(UnderscoreSpaces | EnumAsInts));
                s << '\n'
                  << INDENT << "{" << '\n';
                {
                    INDENTATION(INDENT);
                    writeBaseClassFunctionCall(s, java_function, implementor, Option(VirtualCall | SuperCall));
                }
                s << INDENT << "}" << '\n';
            }
            s << INDENT << "};" << '\n'
              << INDENT;
        }
        if (java_function->type() && (options & NoReturnStatement) == 0) {
            s << "return ";
            rv = true;
            if((options & EnumFromInt)==EnumFromInt && java_function->type()->typeEntry()->isScopedEnum()){
                s << "static_cast<";
                writeTypeInfo(s, java_function->type(), EnumAsInts);
                s << ">(";
            }
        }
        if ((options & VirtualCall) == VirtualCall) {
            if(enableInterfaceCast && java_function->isInterfaceFunction() && !(options & SuperCall)){
                if(java_function->wasProtected()){
                    //create accessor class for protected interface functions
                    if((options & NoReturnStatement) && java_function->type())
                        s << "return ";
                    s << "static_cast<";
                    if(java_function->isConstant())
                        s << "const ";
                    s << "__qt_ProtectedAccess *>(static_cast<";
                    if(java_function->isConstant())
                        s << "const ";
                    s << implementor->qualifiedCppName() << " *>(this))->__public_";
                }else{
                    // this is actually not the shell type, thus, cast back to implementor type
                    s << "static_cast<";
                    if(java_function->isConstant())
                        s << "const ";
                    s << implementor->qualifiedCppName() << "*>(this)->";
                }
            }
        }else if(!java_function->superFunction()){
            s << implementor->qualifiedCppName() << "::";
        }
        s << java_function->originalName();
        if(!java_function->templateParameters().isEmpty()){
            QStringList templateParameters;
            for(MetaTemplateParameter* param : java_function->templateParameters()){
                if(!param->isImplicit()){
                    if(!param->instantiation().isEmpty()){
                        if(param->instantiationType()){
                            QString str;
                            QTextStream _s(&str);
                            writeTypeInfo(_s, param->instantiationType());
                            templateParameters << str;
                        }else
                            templateParameters << param->instantiation();
                    }else if(param->type()){
                        if(param->defaultType().isEmpty()){
                            QString str;
                            QTextStream _s(&str);
                            writeTypeInfo(_s, param->type());
                            templateParameters << str;
                        }
                    }else if(param->defaultType().isEmpty()){
                        templateParameters.clear();
                        break;
                    }
                }
            }
            if(!templateParameters.isEmpty()){
                s << '<' << templateParameters.join(QStringLiteral(u"::")) << '>';
            }
        }
        s << "(";
        writeFunctionCallArguments(s, java_function, (options & JNIProxyFunction) ? "__qt_" : "", Option(options & ~JNIProxyFunction));
        s << ")";
        if(java_function->type()
                && (options & NoReturnStatement) == 0
                && (options & EnumFromInt)==EnumFromInt
                && java_function->type()->typeEntry()->isScopedEnum()){
            s << ")";
        }
        s << ";" << '\n';

        if(enableInterfaceCast
                && (options & VirtualCall) == VirtualCall
                && !(options & SuperCall)
                && (options & NoReturnStatement)
                && java_function->type()
                && java_function->isInterfaceFunction()
                && java_function->wasProtected()){
            idt.reset();
            s << INDENT << "    }();" << '\n';
        }
    }
    return rv;
}


void CppImplGenerator::writeFunctionName(QTextStream &s,
        const MetaFunction *java_function,
        const MetaClass *java_class,
        uint options) const{
    const MetaClass *cls = java_class ? java_class : java_function->ownerClass();
    const MetaArgumentList& arguments = java_function->arguments();

    if(java_function->isDeclDeprecated()){
        options |= CppImplGenerator::Deprecated;
    }

    // Function signature
    QString return_type = jniReturnName(java_function);
    QString function_name;

    bool callThrough = java_function->needsCallThrough();
    if (!callThrough)
        function_name = java_function->name();
    else
        function_name = java_function->marshalledName();

    QString args = "__";

    JNISignatureFormat format;
    if(java_function->isConstructor()){
        format = JNISignatureFormat(Underscores | NoModification);
    }else{
        format = Underscores;
    }

    if(java_function->isConstructor()){
        if(java_function->implementingClass()->typeEntry()->designatedInterface())
            args += jni_signature(java_function->implementingClass()->typeEntry()->designatedInterface()->qualifiedTargetLangName(), format);
        else
            args += jni_signature(java_function->implementingClass()->typeEntry()->qualifiedTargetLangName(), format);
    }else if (callThrough && !java_function->isStatic()){
        if(java_function->implementingClass()->typeEntry()->isNativeIdBased()
                || java_function->implementingClass()->typeEntry()->isDirectLink()){
            args += "J";
        }else if(java_function->declaringClass()->typeEntry()->isInterface()){
            args += jni_signature(java_function->declaringClass()->typeEntry()->qualifiedTargetLangName(), format);
        }
    }
    QMap<QString,QString> parameterTypesByName;
    for(const Parameter& parameterType : java_function->addedParameterTypes()){
        parameterTypesByName[parameterType.name] = parameterType.extends.split("&").first().trimmed();
    }
    const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
    int argumentCounter = 1;
    while(addedArguments.first.contains(argumentCounter)){
        const ArgumentModification& mod = addedArguments.first[argumentCounter];
        if(parameterTypesByName.contains(mod.modified_type)){
            QString t = parameterTypesByName[mod.modified_type];
            if(t.isEmpty())
                t = "java.lang.Object";
            args += jni_signature(annotationFreeTypeName(t), format);
        }else if(mod.modified_java_type.isEmpty())
            args += jni_signature(annotationFreeTypeName(mod.modified_type), format);
        else
            args += jni_signature(mod.modified_java_type, format);
        ++argumentCounter;
    }
    if (!arguments.isEmpty()) {
        for(const MetaArgument *argument : arguments) {
            if(argument->type()->typeEntry()->isJNIEnv())
                continue;
            if (java_function->argumentRemoved(argument->argumentIndex() + 1)==ArgumentRemove_No) {
                QString javaType;
                QString modified_type = java_function->typeReplaced(argument->argumentIndex()+1, &javaType);
                if(java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                    QScopedPointer<MetaType> cpy(argument->type()->copy());
                    cpy->setConstant(false);
                    cpy->setReferenceType(MetaType::NoReference);
                    QList<bool> indirections = cpy->indirections();
                    if(!indirections.isEmpty()){
                        indirections.removeLast();
                        cpy->setIndirections(indirections);
                    }
                    MetaBuilder::decideUsagePattern(cpy.get());
                    QString singleType = jni_signature(cpy.get(), format);
                    if(singleType=="jint" || singleType=="int" || singleType=="I"){
                        args += jni_signature("java.nio.IntBuffer", format);
                    }else if(singleType=="jbyte" || singleType=="byte" || singleType=="B"){
                        args += jni_signature("java.nio.ByteBuffer", format);
                    }else if(singleType=="jchar" || singleType=="char" || singleType=="C"){
                        args += jni_signature("java.nio.CharBuffer", format);
                    }else if(singleType=="jshort" || singleType=="short" || singleType=="S"){
                        args += jni_signature("java.nio.ShortBuffer", format);
                    }else if(singleType=="jlong" || singleType=="long" || singleType=="J"){
                        args += jni_signature("java.nio.LongBuffer", format);
                    }else if(singleType=="jfloat" || singleType=="float" || singleType=="F"){
                        args += jni_signature("java.nio.FloatBuffer", format);
                    }else if(singleType=="jdouble" || singleType=="double" || singleType=="D"){
                        args += jni_signature("java.nio.DoubleBuffer", format);
                    }else{
                        args += jni_signature("java.nio.Buffer", format);
                    }
                }else if(java_function->useArgumentAsString(argument->argumentIndex() + 1)){
                    args += jni_signature("java.lang.String", format);
                }else if(java_function->useArgumentAsArray(argument->argumentIndex() + 1)){
                    QScopedPointer<MetaType> array(argument->type()->copy());
                    array->setConstant(false);
                    array->setReferenceType(MetaType::NoReference);
                    array->setTypeUsagePattern(MetaType::ArrayPattern);
                    QScopedPointer<MetaType> cpy(argument->type()->copy());
                    cpy->setConstant(false);
                    cpy->setReferenceType(MetaType::NoReference);
                    QList<bool> indirections = cpy->indirections();
                    if(!indirections.isEmpty()){
                        indirections.removeLast();
                        cpy->setIndirections(indirections);
                    }
                    MetaBuilder::decideUsagePattern(cpy.get());
                    array->setArrayElementType(cpy.get());
                    args += jni_signature(array.get(), format);
                    int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                    if(lengthParameter>0 && lengthParameter<=arguments.size()){
                        const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                        if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                            lengthParam = nullptr;
                            for(const MetaArgument *argument : arguments) {
                                if(argument && argument->argumentIndex()+1==lengthParameter){
                                     lengthParam = argument;
                                }
                            }
                        }
                        if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                            QString javaType;
                            QString typeReplaced = java_function->typeReplaced(lengthParam->argumentIndex() + 1, &javaType);
                            if(!javaType.isEmpty()){
                                args += jni_signature(javaType, format);
                            }else if(typeReplaced.isEmpty()){
                                if(isCharSequenceSubstitute(lengthParam->type())){
                                     args += jni_signature("java.lang.CharSequence", format);
                                }else{
                                     args += jni_signature(lengthParam->type(), format);
                                }
                            }else{
                                if(parameterTypesByName.contains(typeReplaced)){
                                     QString t = parameterTypesByName[typeReplaced];
                                     if(t.isEmpty())
                                         t = "java.lang.Object";
                                     args += jni_signature(annotationFreeTypeName(t), format);
                                }else{
                                     args += jni_signature(annotationFreeTypeName(typeReplaced), format);
                                }
                            }
                        }
                    }
                }else if(java_function->useArgumentAsSlotContext(argument->argumentIndex() + 1)){
                    args += "J";
                }else if (!modified_type.isEmpty() || !argument->type()->hasNativeId() || java_function->isConstructor()) {
                    if (modified_type.isEmpty()){
                        if(isCharSequenceSubstitute(argument->type())){
                            args += jni_signature("java.lang.CharSequence", format);
                        }else{
                            args += jni_signature(argument->type(), format);
                        }
                    }else{
                        if(!javaType.isEmpty()){
                            args += jni_signature(javaType, format);
                        }else if(parameterTypesByName.contains(modified_type)){
                            QString t = parameterTypesByName[modified_type];
                            if(t.isEmpty())
                                t = "java.lang.Object";
                            args += jni_signature(annotationFreeTypeName(t), format);
                        }else{
                            args += jni_signature(annotationFreeTypeName(modified_type), format);
                        }
                    }
                } else {
                    args += "J";
                }
            }
            ++argumentCounter;
            while(addedArguments.first.contains(argumentCounter)){
                const ArgumentModification& mod = addedArguments.first[argumentCounter];
                if(parameterTypesByName.contains(mod.modified_type)){
                    QString t = parameterTypesByName[mod.modified_type];
                    if(t.isEmpty())
                        t = "java.lang.Object";
                    args += jni_signature(annotationFreeTypeName(t), format);
                }else if(mod.modified_java_type.isEmpty())
                    args += jni_signature(annotationFreeTypeName(mod.modified_type), format);
                else
                    args += jni_signature(mod.modified_java_type, format);
                ++argumentCounter;
            }
        }
    }
    for(const ArgumentModification& mod : addedArguments.second){
        if(parameterTypesByName.contains(mod.modified_type)){
            QString t = parameterTypesByName[mod.modified_type];
            if(t.isEmpty())
                t = "java.lang.Object";
            args += jni_signature(annotationFreeTypeName(t), format);
        }else if(mod.modified_java_type.isEmpty())
            args += jni_signature(annotationFreeTypeName(mod.modified_type), format);
        else
            args += jni_signature(mod.modified_java_type, format);
    }

    const bool uniqueNativeMethod = java_function->hasUniqueJniMethodName(cls->name());
    if(java_function->isAbstract()){
        s << jni_function_signature(cls->package(), cls->name()+"$ConcreteWrapper", function_name,
                                    return_type, args, options, uniqueNativeMethod);

    }else{
        s << jni_function_signature(cls->package(), cls->name(), function_name,
                                    return_type, args, options, uniqueNativeMethod);

    }
}

/**
 * The pointer of a direct link class, declared at the beginning of the function body:
 * writeFinalFunctionArguments declares it as jlong __qt_this_directLink, matching the Java long.
 */
void CppImplGenerator::writeDirectLinkThis(QTextStream &s, const MetaFunction *java_function) const {
    if(!java_function->isConstructor()
            && !java_function->isStatic()
            && java_function->needsCallThrough()
            && !java_function->implementingClass()->typeEntry()->isNativeIdBased()
            && java_function->declaringClass()->typeEntry()->isDirectLink()){
        QString type = (java_function->isConstant() ? "const " : "") + java_function->declaringClass()->qualifiedCppName();
        s << "    " << type << " *__qt_this = reinterpret_cast<" << type << "*>(quintptr(__qt_this_directLink));" << '\n';
    }
}

void CppImplGenerator::writeFinalFunctionArguments(QTextStream &s, const MetaFunction *java_function,
        const QString &java_object_name) const {
    s << "(JNIEnv *__jni_env";
    if (java_function->isConstructor()){
        s << "," << '\n' << " jclass __jni_class," << '\n'
          << " jobject " << java_object_name;
    }else if(java_function->isStatic()){
        s << "," << '\n' << " jclass";
    }else{
        if (java_function->needsCallThrough()){
            s << "," << '\n';
            if(java_function->implementingClass()->typeEntry()->isNativeIdBased()){
                if(java_function->implementingClass()->typeEntry()->designatedInterface())
                    s << " jclass," << '\n';
                else
                    s << " jobject __this," << '\n';
                s << " QtJambiNativeID __this_nativeId";
            }else{
                if(java_function->declaringClass()->typeEntry()->isInterface() && !java_function->isAbstract())
                    s << " jclass," << '\n';
                else
                    s << " jobject __this";
                if(java_function->declaringClass()->typeEntry()->isDirectLink()){
                    // Java passes the direct link as long: a pointer parameter would only match it on 64 bit platforms,
                    // on 32 bit ones (Android arm, x86) it shifts all following arguments (see writeDirectLinkThis)
                    s << "," << '\n'
                      << " jlong __qt_this_directLink";
                }
            }
        }else{
            s << "," << '\n' << " jobject __this";
        }
    }

    // the function arguments
    const MetaArgumentList& arguments = java_function->arguments();
    Option options = Option(EnumAsInts | UseNativeIds);
    if(java_function->isConstructor())
        options = NoOption;
    else if(!java_function->isFinal())
        options = Option(options | VirtualCall);
    const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
    int argumentCounter = 1;
    while(addedArguments.first.contains(argumentCounter)){
        const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
        s << "," << '\n'
          << " " << jniName(annotationFreeTypeName(argumentMod.modified_type)) << " " << argumentMod.modified_name;
        ++argumentCounter;
    }
    for(const MetaArgument *argument : arguments) {
        if(argument->type() && argument->type()->isJNIEnv())
            continue;
        if (java_function->argumentRemoved(argument->argumentIndex() + 1)==ArgumentRemove_No) {
            s << "," << '\n';
            QString jniType;
            QString javaType;
            QString modified_type = java_function->typeReplaced(argument->argumentIndex() + 1, &javaType, &jniType);
            bool addOffset = false;
            if(!jniType.isEmpty())
                s << " " << jniType;
            else if(!javaType.isEmpty())
                s << " " << jniName(javaType);
            else if(java_function->useArgumentAsSlotContext(argument->argumentIndex() + 1) && modified_type.isEmpty()){
                s << " QtJambiNativeID";
            }else if(java_function->useArgumentAsString(argument->argumentIndex() + 1)){
                s << " jstring";
            }else if(java_function->useArgumentAsArray(argument->argumentIndex() + 1)
                && !java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                QScopedPointer<MetaType> array(argument->type()->copy());
                array->setConstant(false);
                array->setReferenceType(MetaType::NoReference);
                array->setTypeUsagePattern(MetaType::ArrayPattern);
                QScopedPointer<MetaType> cpy(argument->type()->copy());
                cpy->setConstant(false);
                cpy->setReferenceType(MetaType::NoReference);
                QList<bool> indirections = cpy->indirections();
                if(!indirections.isEmpty()){
                    indirections.removeLast();
                    cpy->setIndirections(indirections);
                }
                MetaBuilder::decideUsagePattern(cpy.get());
                array->setArrayElementType(cpy.get());
                s << " " << jniName(array.get(), options);
                addOffset = true;
            }else if (modified_type.isEmpty())
                s << " " << jniName(argument->type(), options);
            else
                s << " " << jniName(annotationFreeTypeName(modified_type));
            s << " " << argument->indexedName();
            if(addOffset){
                int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                if(lengthParameter>0 && lengthParameter<=arguments.size()){
                    const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                    if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                        lengthParam = nullptr;
                        for(const MetaArgument *argument : arguments) {
                            if(argument && argument->argumentIndex()+1==lengthParameter){
                                lengthParam = argument;
                            }
                        }
                    }
                    if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                        s << "," << '\n';
                        QString jniType;
                        QString javaType;
                        QString typeReplaced = java_function->typeReplaced(lengthParam->argumentIndex() + 1, &javaType, &jniType);
                        if(!jniType.isEmpty())
                            s << " " << jniType;
                        else if(!javaType.isEmpty())
                            s << " " << jniName(javaType);
                        else if(typeReplaced.isEmpty()){
                            s << " " << jniName(lengthParam->type(), options);
                        }else{
                            s << " " << jniName(annotationFreeTypeName(typeReplaced));
                        }
                        s << " __qt_offset_of_" << argument->indexedName();
                    }
                }
            }
            ++argumentCounter;
            while(addedArguments.first.contains(argumentCounter)){
                const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                s << "," << '\n'
                  << " " << jniName(annotationFreeTypeName(argumentMod.modified_type)) << " " << argumentMod.modified_name;
                ++argumentCounter;
            }
        }
    }
    for(const ArgumentModification& argumentMod : addedArguments.second){
        s << "," << '\n'
          << " " << jniName(annotationFreeTypeName(argumentMod.modified_type)) << " " << argumentMod.modified_name;
    }
    s << ")" << '\n';
}


const ComplexTypeEntry* getOwnedType(const MetaClass* classType){
    if(classType){
        if(classType->typeEntry()->isThreadAffine())
            return classType->typeEntry();
        if(classType->typeEntry()->designatedInterface()
                && classType->typeEntry()->designatedInterface()->isThreadAffine())
            return classType->typeEntry()->designatedInterface();
        for(const MetaClass* iface : classType->interfaces()){
            const ComplexTypeEntry* ownedType = getOwnedType(iface);
            if(ownedType)
                return ownedType;
        }
        const ComplexTypeEntry* ownedType = getOwnedType(classType->baseClass());
        if(ownedType)
            return ownedType;
    }
    return nullptr;
}

/*!
    Generates type conversion from Java -> Qt for all the arguments
    that are to be to be passed to the function
*/
void CppImplGenerator::writeFinalFunctionSetup(QTextStream &s, const MetaFunction *java_function,
        const QString &qt_object_name,
        const MetaClass *cls, Option option) {
    // Extract the qt equivalent to the this pointer and name it "qt_object_name"
    bool hasDonePixmapCheck = false;
    bool hasDoneUICheck = false;
    if(java_function->isUIThreadAffine()){
        s << INDENT << "QtJambiAPI::checkMainThread(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
        hasDoneUICheck = true;
    }else if(java_function->isPixmapThreadAffine()){
        s << INDENT << "QtJambiAPI::checkThreadQPixmap(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
        hasDonePixmapCheck = true;
    }else if(!java_function->isStatic() && java_function->isThreadAffine()){
        if(cls->isQObject()){
            s << INDENT << "QtJambiAPI::checkThread(__jni_env, " << qt_object_name << ");" << '\n';
        }else{
            const ComplexTypeEntry *entry = cls->typeEntry();
            const QString& ownerCode = entry->threadAffinity();
            if(ownerCode==QStringLiteral(u"main") || ownerCode==QStringLiteral(u"ui")){
                s << INDENT << "QtJambiAPI::checkMainThread(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
                hasDoneUICheck = true;
            }else if(ownerCode==QLatin1String("pixmap")){
                s << INDENT << "QtJambiAPI::checkThreadQPixmap(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
                hasDonePixmapCheck = true;
            }else{
                QString ownerCode = entry->threadAffinity();
                if(ownerCode.isEmpty())
                    ownerCode = (entry = java_function->declaringClass()->typeEntry())->threadAffinity();
                if(ownerCode==QStringLiteral(u"main") || ownerCode==QStringLiteral(u"ui")){
                    s << INDENT << "QtJambiAPI::checkMainThread(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
                    hasDoneUICheck = true;
                }else if(ownerCode==QLatin1String("pixmap")){
                    s << INDENT << "QtJambiAPI::checkThreadQPixmap(__jni_env, typeid(" << cls->fullQualifiedCppName() << "));" << '\n';
                    hasDonePixmapCheck = true;
                }else if(!ownerCode.isEmpty()){
                    if(entry->targetTypeSystem()==cls->typeEntry()->targetTypeSystem()){
                        if(ownerCode.contains("%1")){
                            ownerCode = ownerCode.arg(qt_object_name);
                        }else if(ownerCode.contains("this->")){
                            ownerCode = ownerCode.replace("this->", qt_object_name+"->");
                        }else{
                            ownerCode = qt_object_name+"->" + ownerCode;
                        }
                        s << INDENT << "QtJambiAPI::checkThread(__jni_env, " << ownerCode << ");" << '\n';
                    }else{
                        s << INDENT << "QtJambiAPI::checkThread(__jni_env, typeid(" << entry->qualifiedCppName() << "), " << qt_object_name << ");" << '\n';
                    }
                }
            }
        }
    }
    // Translate each of the function arguments into qt types
    const MetaArgumentList& arguments = java_function->arguments();
    for(const MetaArgument *argument : arguments) {
        switch(java_function->argumentRemoved(argument->argumentIndex()+1)){
            case ArgumentRemove_UseAsUtilArg:{
            s << INDENT;
            writeTypeInfo(s, argument->type(), option);
            s << argument->indexedName() << "{0};" << '\n';
            }
            break;
        default: break;
        }
    }

    std::unique_ptr<MetaType> scope;
    for(const MetaArgument *argument : arguments) {
        MetaType* argumentType = argument->type();
        if((java_function->attributes() & MetaAttributes::SetterFunction)
                && argumentType->isArray()){
            break;
        }
        if(argumentType->isJNIEnv())
            continue;
        if(argumentType->getReferenceType()==MetaType::RReference){
            argumentType = argumentType->copy();
            /*if(argumentType->isContainer()
                    //&& reinterpret_cast<ContainerTypeEntry*>(argumentType->typeEntry())->type()==ContainerTypeEntry::ListContainer
                    ){
                argumentType->setReferenceType(MetaType::NoReference);
            }else */
            if(argumentType->indirections().isEmpty()){
                argumentType->setReferenceType(MetaType::Reference);
            }else{
                argumentType->setReferenceType(MetaType::NoReference);
            }
            MetaBuilder::decideUsagePattern(argumentType);
            scope.reset(argumentType);
        }
        switch(java_function->argumentRemoved(argument->argumentIndex()+1)){
        case ArgumentRemove_No:{
            if (!(argumentType->isPrimitive() || argumentType->isPrimitiveChar())
                    || java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
                Option _option = Option(option | UseNativeIds);
                if((java_function->isConstructor())
                        && (java_function->declaringClass()->typeEntry()->isInterface() || java_function->declaringClass()->typeEntry()->designatedInterface())){
                    _option = Option(option);
                }
                QString variableName = QLatin1String("__qt_%1").arg(argument->indexedName());
                std::unique_ptr<MetaType> replaceType;
                if(!java_function->typeReplaced(argument->argumentIndex()+1).isEmpty()){
                    _option = Option(_option & ~UseNativeIds);
                    if(!argument->type()->isConstant()
                            && argument->type()->getReferenceType()==MetaType::RReference
                            && ( argument->type()->isQVariant()
                                 || argument->type()->isQString() )){
                        replaceType.reset(argument->type()->copy());
                        argumentType = replaceType.get();
                        argumentType->setTypeEntry(TypeDatabase::instance()->findType("QVariant"));
                        argumentType->setConstant(false);
                        argumentType->setReferenceType(MetaType::NoReference);
                    }
                }
                writeJavaToQt(s,
                              argumentType,
                              variableName,
                              argument->indexedName(),
                              java_function,
                              nullptr,
                              argument->argumentIndex() + 1,
                              _option, "__jni_env",
                              "__qtjambi_scope");
                ThreadAffinity argumentThreadAffinity = java_function->argumentThreadAffinity(argument->argumentIndex() + 1);
                if(argumentThreadAffinity!=ThreadAffinity::None){
                    if(argumentType->typeEntry()->isContainer()){
                        const ContainerTypeEntry* containerType = static_cast<const ContainerTypeEntry*>(argumentType->typeEntry());
                        switch(containerType->type()){
                        case ContainerTypeEntry::ListContainer:
                        case ContainerTypeEntry::QVulkanInfoVectorContainer:
                        case ContainerTypeEntry::SetContainer:
                        case ContainerTypeEntry::VectorContainer:
                        case ContainerTypeEntry::LinkedListContainer:
                        {
                            if(argumentType->instantiations().size()==1){
                                s << INDENT << "for(";
                                writeTypeInfo(s, argumentType->instantiations()[0], Option(ForceConstReference));
                                s << "__elm : " << variableName << "){" << '\n';
                                if(argumentThreadAffinity==ThreadAffinity::Pixmap){
                                    s << INDENT << "    QtJambiAPI::checkThreadOnArgumentQPixmap(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->instantiations()[0]->typeEntry()->qualifiedCppName() << "));" << '\n';
                                }else if(argumentThreadAffinity==ThreadAffinity::UI){
                                    s << INDENT << "    QtJambiAPI::checkMainThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->instantiations()[0]->typeEntry()->qualifiedCppName() << "));" << '\n';
                                }else if(argumentType->instantiations()[0]->isQObject()){
                                    s << INDENT << "    QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", __elm);" << '\n';
                                }else if(const ComplexTypeEntry* ownedType = getOwnedType(m_classes.findClass(argumentType->instantiations()[0]->typeEntry()->qualifiedCppName()))){
                                    INDENTATION(INDENT);
                                    if(ownedType->targetTypeSystem()==cls->typeEntry()->targetTypeSystem()){
                                        QString ownerCode = ownedType->threadAffinity();
                                        if(argumentType->instantiations()[0]->indirections().isEmpty()){
                                            if(ownerCode.contains("%1->")){
                                                ownerCode = ownerCode.replace("%1->", "__elm.");
                                            }else if(ownerCode.contains("%1")){
                                                ownerCode = ownerCode.arg("&__elm");
                                            }else if(ownerCode.contains("this->")){
                                                ownerCode = ownerCode.replace("this->", "__elm.");
                                            }else{
                                                ownerCode = "__elm." + ownerCode;
                                            }
                                            s << INDENT << "const QObject* " << variableName << "_owner = ";
                                        }else{
                                            if(ownerCode.contains("%1")){
                                                ownerCode = ownerCode.arg("__elm");
                                            }else if(ownerCode.contains("this->")){
                                                ownerCode = ownerCode.replace("this->", "__elm->");
                                            }else{
                                                ownerCode = "__elm->" + ownerCode;
                                            }
                                            s << INDENT << "const QObject* " << variableName << "_owner = !__elm ? nullptr : ";
                                        }
                                        bool first = true;
                                        for(const QString& line : ownerCode.split(QStringLiteral(u"\n"))){
                                            if(first)
                                                first = false;
                                            else
                                                s << '\n';
                                            s << line;
                                        }
                                        s << ";" << '\n';
                                        s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << "_owner);" << '\n';
                                    }else{
                                        if(argumentType->instantiations()[0]->indirections().isEmpty()){
                                            s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), &__elm);" << '\n';
                                        }else{
                                            s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), __elm);" << '\n';
                                        }
                                    }
                                }
                                s << INDENT << "}" << '\n';
                            }
                        }
                            break;
                        default: break;
                        }
                    }else{
                        if(argumentThreadAffinity==ThreadAffinity::Pixmap){
                            if(!hasDonePixmapCheck){
                                s << INDENT << "QtJambiAPI::checkThreadOnArgumentQPixmap(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->typeEntry()->qualifiedCppName() << "));" << '\n';
                                hasDonePixmapCheck = true;
                            }
                        }else if(argumentThreadAffinity==ThreadAffinity::UI){
                            if(!hasDoneUICheck){
                                s << INDENT << "QtJambiAPI::checkMainThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->typeEntry()->qualifiedCppName() << "));" << '\n';
                                hasDoneUICheck = true;
                            }
                        }else if(argumentType->isQObject()){
                            s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", " << variableName << ");" << '\n';
                        }else if(const ComplexTypeEntry* ownedType = getOwnedType(m_classes.findClass(argumentType->typeEntry()->qualifiedCppName()))){
                            if(ownedType->targetTypeSystem()==cls->typeEntry()->targetTypeSystem()){
                                QString ownerCode = ownedType->threadAffinity();
                                if(argumentType->indirections().isEmpty()){
                                    if(ownerCode.contains("%1->")){
                                        ownerCode = ownerCode.replace("%1->", variableName+".");
                                    }else if(ownerCode.contains("%1")){
                                        ownerCode = ownerCode.arg("&"+variableName);
                                    }else if(ownerCode.contains("this->")){
                                        ownerCode = ownerCode.replace("this->", variableName+".");
                                    }else{
                                        ownerCode = variableName + "." + ownerCode;
                                    }
                                    s << INDENT << "const QObject* " << variableName << "_owner = ";
                                }else{
                                    if(ownerCode.contains("%1")){
                                        ownerCode = ownerCode.arg(variableName);
                                    }else if(ownerCode.contains("this->")){
                                        ownerCode = ownerCode.replace("this->", variableName+"->");
                                    }else{
                                        ownerCode = variableName + "->" + ownerCode;
                                    }
                                    s << INDENT << "const QObject* " << variableName << "_owner = !" << variableName << " ? nullptr : ";
                                }
                                bool first = true;
                                for(const QString& line : ownerCode.split(QStringLiteral(u"\n"))){
                                    if(first)
                                        first = false;
                                    else
                                        s << '\n';
                                    s << line;
                                }
                                s << ";" << '\n';
                                s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << "_owner);" << '\n';
                            }else{
                                if(argumentType->indirections().isEmpty()){
                                    s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), &" << variableName << ");" << '\n';
                                }else{
                                    s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << ");" << '\n';
                                }
                            }
                        }
                    }
                }
                writeOwnership(s, java_function, nullptr, argument->indexedName(), variableName, argument->argumentIndex()+1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
            }
        }
            break;
            case ArgumentRemove_Remove:{
            if(java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)){
                Option _option = Option(option | UseNativeIds);
                if((java_function->isConstructor())
                        && (java_function->declaringClass()->typeEntry()->isInterface() || java_function->declaringClass()->typeEntry()->designatedInterface())){
                    _option = Option(option);
                }
                std::unique_ptr<MetaType> replaceType;
                if(!java_function->typeReplaced(argument->argumentIndex()+1).isEmpty()){
                    _option = Option(_option & ~UseNativeIds);
                    if(!argument->type()->isConstant()
                            && argument->type()->getReferenceType()==MetaType::RReference){
                        if(argument->type()->typeEntry()==TypeDatabase::instance()->qvariantType()){
                            replaceType.reset(argument->type()->copy());
                            argumentType = replaceType.get();
                            argumentType->setTypeEntry(TypeDatabase::instance()->findType("QVariant"));
                            argumentType->setConstant(false);
                            argumentType->setReferenceType(MetaType::NoReference);
                        }
                    }
                }
                writeJavaToQt(s,
                              argumentType,
                              "__qt_" + argument->indexedName(),
                              argument->indexedName(),
                              java_function,
                              nullptr,
                              argument->argumentIndex() + 1,
                              _option, "__jni_env",
                              "__qtjambi_scope");
            }else{
                // default value
            }
        }
            break;
        default: break;
        }
    }
}

void CppImplGenerator::writeReferenceCount(QTextStream &s, const ReferenceCount &refCount,
                                        const MetaArgument* argument, int argumentIndex, const MetaFunction *java_function, const QString &__jni_env, const QString &thisName) {
    // Clear is done by the Java side of the function only (no native counterpart)
    if (refCount.action == ReferenceCount::Ignore || refCount.action == ReferenceCount::Clear)
        return;

    QString argumentName;
    if(argumentIndex==-1){
        argumentName = thisName;
    }else if(argumentIndex==0){
        argumentName = QStringLiteral(u"__qt_return_value");
    }else if(argument){
        argumentName = argument->indexedName();
    }else{
        return;
    }
    bool nullPointersDisabled = argument && argument->isNullPointerDisabled(java_function);

    QScopedPointer<Indentation> indentation;
    QString condition = refCount.condition;
    condition = condition.replace(QStringLiteral(u"%in"), argumentName);
    condition = condition.replace(QStringLiteral(u"%arg"), argumentName);
    condition = condition.replace(QStringLiteral(u"%this"), thisName);
    condition = condition.replace(QStringLiteral(u"%0"), QStringLiteral(u"__qt_return_value"));
    condition = condition.replace(QStringLiteral(u"%return"), QStringLiteral(u"__qt_return_value"));
    for(const MetaArgument* _argument : java_function->arguments()){
        condition = condition.replace(QStringLiteral(u"%")+QString::number(_argument->argumentIndex()+1), _argument->indexedName());
    }
    if (refCount.action != ReferenceCount::Set) {
        if(nullPointersDisabled){
            if (!refCount.condition.isEmpty()){
                s << INDENT << "if (" << condition << ") {" << '\n';
                indentation.reset(new Indentation(INDENT));
            }
        }else{
            s << INDENT << "if (" << argumentName;
            if (!condition.isEmpty())
                s << " && " << condition;
            s << ") {" << '\n';
            indentation.reset(new Indentation(INDENT));
        }
    } else if (!condition.isEmpty()){
        s << INDENT << "if (" << condition << ") {" << '\n';
        indentation.reset(new Indentation(INDENT));
    }

    QString className = java_function->declaringClass()->typeEntry()->qualifiedTargetLangName().replace(u'.', u'/');
    if(java_function->isAbstract()){
        if(java_function->ownerClass()->typeEntry()->lookupName().endsWith(QStringLiteral(u"$Impl$ConcreteWrapper"))){
            QString lookupName = java_function->ownerClass()->typeEntry()->lookupName();
            lookupName.chop(16);
            className = java_function->ownerClass()->typeEntry()->javaPackage().replace(u'.', u'/') + "/" + lookupName;
        }else if(java_function->ownerClass()->typeEntry()->lookupName().endsWith(QStringLiteral(u"$ConcreteWrapper"))){
            QString lookupName = java_function->declaringClass()->typeEntry()->lookupName();
            if(lookupName.endsWith(QStringLiteral(u"$ConcreteWrapper")))
                lookupName.chop(16);
            className = java_function->declaringClass()->typeEntry()->javaPackage().replace(u'.', u'/') + "/" + lookupName;
        }
    }
    switch (refCount.action) {
    case ReferenceCount::Put:
    {
        QString keyArgumentName = java_function->arguments().at(int(refCount.keyArgument) - 1)->indexedName();
        s << INDENT << "QtJambiAPI::putReferenceCount(" << __jni_env << ", " << thisName << ", ";
        if(java_function->ownerClass()->isInterface() || java_function->ownerClass()->extractInterface()){
            s << "JavaAPI::resolveClass(" << __jni_env << ", \"" << className << "\")";
        }else{
            s << "nullptr";
        }
        s << ", " << __jni_env << "->NewStringUTF(\"" << refCount.variableName << "\"), " << ( refCount.threadSafe ? "true" : "false") << ", " << ( java_function->isStatic() ? "true" : "false") << ", " << keyArgumentName << ", " << argumentName << ");" << '\n';
    }
    break;
    case ReferenceCount::ClearAdd:
    case ReferenceCount::Add:
        s << INDENT << "QtJambiAPI::addReferenceCount(" << __jni_env << ", " << thisName << ", ";
        if(java_function->ownerClass()->isInterface() || java_function->ownerClass()->extractInterface()){
            s << "JavaAPI::resolveClass(" << __jni_env << ", \"" << className << "\")";
        }else{
            s << "nullptr";
        }
        s << ", " << __jni_env << "->NewStringUTF(\"" << refCount.variableName << "\"), " << ( refCount.threadSafe ? "true" : "false") << ", " << ( java_function->isStatic() ? "true" : "false") << ", " << argumentName << ");" << '\n';
        break;
    case ReferenceCount::ClearAddAll:
    case ReferenceCount::AddAll:
        s << INDENT << "QtJambiAPI::addAllReferenceCount(" << __jni_env << ", " << thisName << ", ";
        if(java_function->ownerClass()->isInterface() || java_function->ownerClass()->extractInterface()){
            s << "JavaAPI::resolveClass(" << __jni_env << ", \"" << className << "\")";
        }else{
            s << "nullptr";
        }
        s << ", " << __jni_env << "->NewStringUTF(\"" << refCount.variableName << "\"), " << ( refCount.threadSafe ? "true" : "false") << ", " << ( java_function->isStatic() ? "true" : "false") << ", " << argumentName << ");" << '\n';
        break;
    case ReferenceCount::Set: {
        s << INDENT << "QtJambiAPI::setReferenceCount(" << __jni_env << ", " << thisName << ", ";
        if(java_function->ownerClass()->isInterface() || java_function->ownerClass()->extractInterface()){
            s << "JavaAPI::resolveClass(" << __jni_env << ", \"" << className << "\")";
        }else{
            s << "nullptr";
        }
        s << ", " << __jni_env << "->NewStringUTF(\"" << refCount.variableName << "\"), " << ( refCount.threadSafe ? "true" : "false") << ", " << ( java_function->isStatic() ? "true" : "false") << ", " << argumentName << ");" << '\n';
    }
    break;
    default:
        break;
    }
    if(!indentation.isNull()){
        indentation.reset();
        s << INDENT << "}" << '\n';
    }
}

void CppImplGenerator::writeConstructor(QTextStream &s, const MetaFunction *java_function,
                                        const QList<MetaArgument *>& arguments,
                                        const MetaClass *java_class, bool isDeclarative) {
    Q_ASSERT(java_class);

    const MetaClass *cls = java_class ? java_class : java_function->ownerClass();

    QString java_function_signature = java_function->originalSignature().isEmpty() ? java_function->minimalSignature() : java_function->originalSignature();
    s << "// new " << java_function_signature << '\n'
      << "void __qt_construct_" << CppGenerator::toIdString(cls->qualifiedCppName());
    if(isDeclarative){
        s << "_declarative";
    }else{
        const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
        QString jniSignature;
        {
            QTextStream s2(&jniSignature);
            int argumentCounter = 1;
            while(addedArguments.first.contains(argumentCounter)){
                const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                s2 << jni_signature(annotationFreeTypeName(argumentMod.modified_type), JNISignatureFormat(NoModification | SlashesAndStuff));
                ++argumentCounter;
            }
            for(const MetaArgument *argument : arguments) {
                if (argument && java_function->argumentRemoved(argument->argumentIndex()+1)==ArgumentRemove_No) {
                    if(java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                        QScopedPointer<MetaType> cpy(argument->type()->copy());
                        cpy->setConstant(false);
                        cpy->setReferenceType(MetaType::NoReference);
                        QList<bool> indirections = cpy->indirections();
                        if(!indirections.isEmpty()){
                            indirections.removeLast();
                            cpy->setIndirections(indirections);
                        }
                        MetaBuilder::decideUsagePattern(cpy.get());
                        QString modified_type = jni_signature(cpy.get(), JNISignatureFormat(NoModification | SlashesAndStuff));
                        if(modified_type=="I"){
                            s2 << "Ljava/nio/IntBuffer;";
                        }else if(modified_type=="B"){
                            s2 << "Ljava/nio/ByteBuffer;";
                        }else if(modified_type=="C"){
                            s2 << "Ljava/nio/CharBuffer;";
                        }else if(modified_type=="S"){
                            s2 << "Ljava/nio/ShortBuffer;";
                        }else if(modified_type=="J"){
                            s2 << "Ljava/nio/LongBuffer;";
                        }else if(modified_type=="F"){
                            s2 << "Ljava/nio/FloatBuffer;";
                        }else if(modified_type=="D"){
                            s2 << "Ljava/nio/DoubleBuffer;";
                        }else{
                            s2 << "Ljava/nio/Buffer;";
                        }
                    }else if(java_function->useArgumentAsString(argument->argumentIndex() + 1)){
                        s2 << "Ljava/lang/String;";
                    }else if(java_function->useArgumentAsArray(argument->argumentIndex() + 1)){
                        QScopedPointer<MetaType> cpy(argument->type()->copy());
                        cpy->setConstant(false);
                        cpy->setReferenceType(MetaType::NoReference);
                        QList<bool> indirections = cpy->indirections();
                        if(!indirections.isEmpty()){
                            indirections.removeLast();
                            cpy->setIndirections(indirections);
                        }
                        MetaBuilder::decideUsagePattern(cpy.get());
                        s2 << "[" << jni_signature(cpy.get(), JNISignatureFormat(NoModification | SlashesAndStuff));
                        if(java_function->insertUtilArgument(argument->argumentIndex() + 1)){
                            int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                            if(lengthParameter>0 && lengthParameter<=arguments.size()){
                                const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                                if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                                    lengthParam = nullptr;
                                    for(const MetaArgument *argument : arguments) {
                                        if(argument && argument->argumentIndex()+1==lengthParameter){
                                            lengthParam = argument;
                                        }
                                    }
                                }
                                if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                                    QString javaType;
                                    QString modified_type = java_function->typeReplaced(lengthParam->argumentIndex() + 1, &javaType);
                                    if(!javaType.isEmpty())
                                        s2 << jni_signature(javaType, JNISignatureFormat(NoModification | SlashesAndStuff));
                                    else if (modified_type.isEmpty())
                                        s2 << jni_signature(lengthParam->type(), JNISignatureFormat(NoModification | SlashesAndStuff));
                                    else
                                        s2 << jni_signature(annotationFreeTypeName(modified_type), JNISignatureFormat(NoModification | SlashesAndStuff));
                                }
                            }
                        }
                    }else{
                        QString javaType;
                        QString modified_type = java_function->typeReplaced(argument->argumentIndex() + 1, &javaType);
                        if(java_function->useArgumentAsSlotContext(argument->argumentIndex() + 1) && modified_type.isEmpty()){
                            modified_type = QStringLiteral(u"io.qt.core.QObject");
                        }
                        if(!javaType.isEmpty())
                            s2 << jni_signature(javaType, JNISignatureFormat(NoModification | SlashesAndStuff));
                        else if (modified_type.isEmpty())
                            s2 << jni_signature(argument->type(), JNISignatureFormat(NoModification | SlashesAndStuff));
                        else
                            s2 << jni_signature(annotationFreeTypeName(modified_type), JNISignatureFormat(NoModification | SlashesAndStuff));
                    }
                }
                ++argumentCounter;
                while(addedArguments.first.contains(argumentCounter)){
                    const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                    s2 << jni_signature(annotationFreeTypeName(argumentMod.modified_type), JNISignatureFormat(NoModification | SlashesAndStuff));
                    ++argumentCounter;
                }
            }
            for(const ArgumentModification& mod : addedArguments.second){
                s2 << jni_signature(annotationFreeTypeName(mod.modified_type), JNISignatureFormat(NoModification | SlashesAndStuff));
            }
        }
        QString marshalledArguments = MetaFunction::marshalledArguments(arguments, addedArguments, java_function->isConstant());
        s << marshalledArguments;
        QList<ArgumentList>& argumentLists = m_nativeConstructorNames[java_function];
        argumentLists << ArgumentList{arguments, marshalledArguments, jniSignature};
    }
    s << "(void* __qtjambi_ptr, JNIEnv* __jni_env, jobject __jni_object, jvalue* __java_arguments, QtJambiAPI::ConstructorOptions __qtjambi_constructor_options)" << '\n'
      << "{" << '\n';
    INDENTATION(INDENT);
    s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"construct " << java_function_signature << "\")" << '\n';

    QStringList pps = getFunctionPPConditions(java_function);
    if(!cls->typeEntry()->ppCondition().isEmpty() && !pps.contains(cls->typeEntry()->ppCondition())){
        if(pps.isEmpty() || !cls->typeEntry()->ppCondition().contains("|"))
            pps << cls->typeEntry()->ppCondition();
        else
            pps << "(" + cls->typeEntry()->ppCondition() + ")";
    }
    if(!pps.isEmpty()){
        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
    }

    QString lines;
    {
        QTextStream s(&lines);

        bool has_argument_referenceCounts = false;
        QMap<int,QList<ReferenceCount>> referenceCounts;
        referenceCounts[-1] = java_function->referenceCounts(java_function->implementingClass(), -1);
        for (const MetaArgument* argument : qAsConst(arguments)) {
            if(argument)
                referenceCounts[argument->argumentIndex()+1] = java_function->referenceCounts(java_function->implementingClass(), argument->argumentIndex()+1);
        }
        for(const QList<ReferenceCount>& list : qAsConst(referenceCounts)){
            for(const ReferenceCount& refCount : list) {
                if (refCount.action != ReferenceCount::Ignore) {
                    has_argument_referenceCounts = true;
                    break;
                }
            }
            if(has_argument_referenceCounts)
                break;
        }

        bool hasDonePixmapCheck = false;
        bool hasDoneUICheck = false;
        bool hasDoneConstructorCheck = false;
        Option options = Option(NoOption);
        int counter = 0;
        QScopedPointer<MetaType> scope;
        const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
        for(const MetaArgument *argument : arguments) {
            if(argument){
                switch (java_function->argumentRemoved(argument->argumentIndex()+1)) {
                case ArgumentRemove_UseAsUtilArg:
                    {
                        s << INDENT << "size_t " << argument->indexedName() << " = 0;" << '\n';
                    }
                    break;
                default: break;
                }
            }
        }
        bool hasPos1 = hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::Position1}, TS::NativeCode);
        if(hasPos1){
            s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::IsNativeConstruction){" << '\n';
            {
                INDENTATION(INDENT);
                writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position1, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));
            }
            s << INDENT << "}" << '\n';
        }
        int argumentCounter = 1;
        while(addedArguments.first.contains(argumentCounter)){
            const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
            QString jniType = jniName(argumentMod.modified_type);
            s << INDENT << jniType << " " << argumentMod.modified_name << " = ";
            if(jniType=="jobjectArray"
                    || jniType=="jlongArray"
                    || jniType=="jintArray"
                    || jniType=="jshortArray"
                    || jniType=="jbyteArray"
                    || jniType=="jbooleanArray"
                    || jniType=="jcharArray"
                    || jniType=="jdoubleArray"
                    || jniType=="jfloatArray"
                    || jniType=="jarray"
                    || jniType=="jstring"
                    || jniType=="jthrowable"
                    || jniType=="jclass"){
                s << "static_cast<" << jniType << ">(__java_arguments[" << counter++ << "].l);" << '\n';
            }else{
                s << "__java_arguments[" << counter++ << "].";
                if(jniType=="jlong"){
                    s << 'j';
                }else if(jniType=="jint"){
                    s << 'i';
                }else if(jniType=="jshort"){
                    s << 's';
                }else if(jniType=="jbyte"){
                    s << 'b';
                }else if(jniType=="jboolean"){
                    s << 'z';
                }else if(jniType=="jchar"){
                    s << 'c';
                }else if(jniType=="jfloat"){
                    s << 'f';
                }else if(jniType=="jdouble"){
                    s << 'd';
                }else{
                    s << 'l';
                }
                s << ';' << '\n';
            }
            ++argumentCounter;
        }
        for(const MetaArgument *argument : arguments) {
            if(argument){
                MetaType* argumentType = argument->type();
                if(argumentType->getReferenceType()==MetaType::RReference){
                    argumentType = argumentType->copy();
                    if(argumentType->indirections().isEmpty())
                        argumentType->setReferenceType(MetaType::Reference);
                    else
                        argumentType->setReferenceType(MetaType::NoReference);
                    MetaBuilder::decideUsagePattern(argumentType);
                    scope.reset(argumentType);
                }
                switch (java_function->argumentRemoved(argument->argumentIndex()+1)) {
                case ArgumentRemove_No: {
                    QString javaType;
                    QString jniType;
                    QString typeReplaced = java_function->typeReplaced(argument->argumentIndex()+1, &javaType, &jniType);
                    if(jniType.isEmpty()){
                        if(java_function->useArgumentAsSlotContext(argument->argumentIndex() + 1) && typeReplaced.isEmpty()){
                            typeReplaced = QStringLiteral(u"io.qt.core.QObject");
                        }
                        if(typeReplaced.isEmpty()){
                            if(java_function->useArgumentAsString(argument->argumentIndex()+1)){
                                typeReplaced = QStringLiteral(u"java.lang.String");
                            }else if(java_function->useArgumentAsArray(argument->argumentIndex()+1)
                                && !java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                                QScopedPointer<MetaType> array(argument->type()->copy());
                                array->setConstant(false);
                                array->setReferenceType(MetaType::NoReference);
                                QScopedPointer<MetaType> cpy(argument->type()->copy());
                                cpy->setConstant(false);
                                cpy->setReferenceType(MetaType::NoReference);
                                QList<bool> indirections = cpy->indirections();
                                if(!indirections.isEmpty()){
                                    indirections.removeLast();
                                    cpy->setIndirections(indirections);
                                }
                                MetaBuilder::decideUsagePattern(cpy.get());
                                array->setTypeUsagePattern(MetaType::ArrayPattern);
                                array->setArrayElementType(cpy.get());
                                typeReplaced = jni_signature(array.get(), JNISignatureFormat(ReturnType));
                            }
                        }
                        if(!javaType.isEmpty())
                            jniType = CppGenerator::jniName(javaType);
                        else if(!typeReplaced.isEmpty())
                            jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                        else
                            jniType = jniName(argumentType, options);
                    }
                    s << INDENT << jniType << " " << argument->indexedName() << " = ";
                    if(jniType=="jobjectArray"
                            || jniType=="jlongArray"
                            || jniType=="jintArray"
                            || jniType=="jshortArray"
                            || jniType=="jbyteArray"
                            || jniType=="jbooleanArray"
                            || jniType=="jcharArray"
                            || jniType=="jdoubleArray"
                            || jniType=="jfloatArray"
                            || jniType=="jarray"
                            || jniType=="jstring"
                            || jniType=="jthrowable"
                            || jniType=="jclass"){
                        s << "static_cast<" << jniType << ">(__java_arguments[" << counter++ << "].l);" << '\n';
                    }else{
                        s << "__java_arguments[" << counter++ << "].";
                        if(jniType=="jlong"){
                            s << 'j';
                        }else if(jniType=="jint"){
                            s << 'i';
                        }else if(jniType=="jshort"){
                            s << 's';
                        }else if(jniType=="jbyte"){
                            s << 'b';
                        }else if(jniType=="jboolean"){
                            s << 'z';
                        }else if(jniType=="jchar"){
                            s << 'c';
                        }else if(jniType=="jfloat"){
                            s << 'f';
                        }else if(jniType=="jdouble"){
                            s << 'd';
                        }else{
                            s << 'l';
                        }
                        s << ';' << '\n';
                    }
                    if(!java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)
                        && java_function->useArgumentAsArray(argument->argumentIndex() + 1)
                        && java_function->insertUtilArgument(argument->argumentIndex() + 1)){
                        int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                        if(lengthParameter>0 && lengthParameter<=arguments.size()){
                            const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                            if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                                lengthParam = nullptr;
                                for(const MetaArgument *argument : arguments) {
                                    if(argument && argument->argumentIndex()+1==lengthParameter){
                                        lengthParam = argument;
                                    }
                                }
                            }
                            if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                                ++argumentCounter;
                                javaType.clear();
                                jniType.clear();
                                typeReplaced = java_function->typeReplaced(lengthParam->argumentIndex() + 1, &javaType, &jniType);
                                if(jniType.isEmpty()){
                                    if(!javaType.isEmpty())
                                        jniType = CppGenerator::jniName(javaType);
                                    else if(!typeReplaced.isEmpty())
                                        jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                                    else
                                        jniType = jniName(lengthParam->type(), NoOption);
                                }
                                s << INDENT << jniType << " __qt_offset_of_" << argument->indexedName() << " = ";
                                if(jniType=="jobjectArray"
                                    || jniType=="jlongArray"
                                    || jniType=="jintArray"
                                    || jniType=="jshortArray"
                                    || jniType=="jbyteArray"
                                    || jniType=="jbooleanArray"
                                    || jniType=="jcharArray"
                                    || jniType=="jdoubleArray"
                                    || jniType=="jfloatArray"
                                    || jniType=="jarray"
                                    || jniType=="jstring"
                                    || jniType=="jthrowable"
                                    || jniType=="jclass"){
                                    s << "static_cast<" << jniType << ">(__java_arguments[" << counter++ << "].l);" << '\n';
                                }else{
                                    s << "__java_arguments[" << counter++ << "].";
                                    if(jniType=="jlong"){
                                        s << 'j';
                                    }else if(jniType=="jint"){
                                        s << 'i';
                                    }else if(jniType=="jshort"){
                                        s << 's';
                                    }else if(jniType=="jbyte"){
                                        s << 'b';
                                    }else if(jniType=="jboolean"){
                                        s << 'z';
                                    }else if(jniType=="jchar"){
                                        s << 'c';
                                    }else if(jniType=="jfloat"){
                                        s << 'f';
                                    }else if(jniType=="jdouble"){
                                        s << 'd';
                                    }else{
                                        s << 'l';
                                    }
                                    s << ';' << '\n';
                                }
                            }
                        }
                    }
                }break;
                default: break;
                }
            }
            ++argumentCounter;
            while(addedArguments.first.contains(argumentCounter)){
                const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                QString jniType = jniName(argumentMod.modified_type);
                s << INDENT << jniType << " " << argumentMod.modified_name << " = ";
                if(jniType=="jobjectArray"
                        || jniType=="jlongArray"
                        || jniType=="jintArray"
                        || jniType=="jshortArray"
                        || jniType=="jbyteArray"
                        || jniType=="jbooleanArray"
                        || jniType=="jcharArray"
                        || jniType=="jdoubleArray"
                        || jniType=="jfloatArray"
                        || jniType=="jarray"
                        || jniType=="jstring"
                        || jniType=="jthrowable"
                        || jniType=="jclass"){
                    s << "static_cast<" << jniType << ">(__java_arguments[" << counter++ << "].l);" << '\n';
                }else{
                    s << "__java_arguments[" << counter++ << "].";
                    if(jniType=="jlong"){
                        s << 'j';
                    }else if(jniType=="jint"){
                        s << 'i';
                    }else if(jniType=="jshort"){
                        s << 's';
                    }else if(jniType=="jbyte"){
                        s << 'b';
                    }else if(jniType=="jboolean"){
                        s << 'z';
                    }else if(jniType=="jchar"){
                        s << 'c';
                    }else if(jniType=="jfloat"){
                        s << 'f';
                    }else if(jniType=="jdouble"){
                        s << 'd';
                    }else{
                        s << 'l';
                    }
                    s << ';' << '\n';
                }
                ++argumentCounter;
            }
        }

        for(int i=0; i<addedArguments.second.size(); ++i){
            QString jniType = addedArguments.second[i].modified_jni_type.isEmpty() ? jniName(addedArguments.second[i].modified_type) : addedArguments.second[i].modified_jni_type;
            s << INDENT << jniType << " " << addedArguments.second[i].modified_name << " = ";
            if(jniType=="jobjectArray"
                    || jniType=="jlongArray"
                    || jniType=="jintArray"
                    || jniType=="jshortArray"
                    || jniType=="jbyteArray"
                    || jniType=="jbooleanArray"
                    || jniType=="jcharArray"
                    || jniType=="jdoubleArray"
                    || jniType=="jfloatArray"
                    || jniType=="jarray"
                    || jniType=="jstring"
                    || jniType=="jthrowable"
                    || jniType=="jclass"){
                s << "static_cast<" << jniType << ">(__java_arguments[" << counter++ << "].l);" << '\n';
            }else{
                s << "__java_arguments[" << counter++ << "].";
                if(jniType=="jlong"){
                    s << 'j';
                }else if(jniType=="jint"){
                    s << 'i';
                }else if(jniType=="jshort"){
                    s << 's';
                }else if(jniType=="jbyte"){
                    s << 'b';
                }else if(jniType=="jboolean"){
                    s << 'z';
                }else if(jniType=="jchar"){
                    s << 'c';
                }else if(jniType=="jfloat"){
                    s << 'f';
                }else if(jniType=="jdouble"){
                    s << 'd';
                }else{
                    s << 'l';
                }
                s << ';' << '\n';
            }
            s << INDENT << "Q_UNUSED(" << addedArguments.second[i].modified_name << ')' << '\n';
        }
        if(counter==0)
            s << INDENT << "Q_UNUSED(__java_arguments)" << '\n';

        if(!hasDoneConstructorCheck){
            if(cls->isQObject()){
                if(cls->isQWidget() || cls->isQWindow() || cls->isQAction()){
                    bool hasParent = false;
                    for(const MetaArgument *argument : arguments) {
                        if(argument
                                && argument->argumentName().startsWith(QLatin1String("parent"))
                                && java_function->argumentRemoved(argument->argumentIndex()+1)==ArgumentRemove_No){
                            hasParent = true;
                            break;
                        }
                    }
                    if(!hasParent){
                        if(cls->isQWidget()){
                            s << INDENT << "QtJambiAPI::checkThreadConstructingQWidget(__jni_env, typeid(" << cls->qualifiedCppName() << "), nullptr);" << '\n';
                        }else if(cls->isQWindow() || cls->isQAction()){
                            s << INDENT << "QtJambiAPI::checkThreadConstructingQWindow(__jni_env, typeid(" << cls->qualifiedCppName() << "), nullptr);" << '\n';
                        }
                    }
                }
            }else if(java_function->isUIThreadAffine()){
                s << INDENT << "QtJambiAPI::checkMainThreadConstructing(__jni_env, typeid(" << cls->qualifiedCppName() << "));" << '\n';
            }else if(java_function->isPixmapThreadAffine()){
                s << INDENT << "QtJambiAPI::checkThreadConstructingQPixmap(__jni_env, typeid(" << cls->qualifiedCppName() << "));" << '\n';
            }
        }

        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position4, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));

        for(const MetaArgument *argument : arguments) {
            if(argument){
                MetaType* argumentType = argument->type();
                if(argumentType->getReferenceType()==MetaType::RReference){
                    argumentType = argumentType->copy();
                    if(argumentType->indirections().isEmpty())
                        argumentType->setReferenceType(MetaType::Reference);
                    else
                        argumentType->setReferenceType(MetaType::NoReference);
                    MetaBuilder::decideUsagePattern(argumentType);
                    scope.reset(argumentType);
                }
                switch (java_function->argumentRemoved(argument->argumentIndex()+1)) {
                case ArgumentRemove_No: {
                    QString javaType;
                    QString jniType;
                    QString typeReplaced = java_function->typeReplaced(argument->argumentIndex()+1, &javaType, &jniType);
                    if(jniType.isEmpty()){
                        if(java_function->useArgumentAsSlotContext(argument->argumentIndex() + 1) && typeReplaced.isEmpty()){
                            typeReplaced = QStringLiteral(u"io.qt.core.QObject");
                        }
                        if(typeReplaced.isEmpty()){
                            if(java_function->useArgumentAsString(argument->argumentIndex()+1)){
                                typeReplaced = QStringLiteral(u"java.lang.String");
                            }else if(java_function->useArgumentAsArray(argument->argumentIndex()+1)
                                && !java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                                QScopedPointer<MetaType> array(argument->type()->copy());
                                array->setConstant(false);
                                array->setReferenceType(MetaType::NoReference);
                                QScopedPointer<MetaType> cpy(argument->type()->copy());
                                cpy->setConstant(false);
                                cpy->setReferenceType(MetaType::NoReference);
                                QList<bool> indirections = cpy->indirections();
                                if(!indirections.isEmpty()){
                                    indirections.removeLast();
                                    cpy->setIndirections(indirections);
                                }
                                MetaBuilder::decideUsagePattern(cpy.get());
                                array->setTypeUsagePattern(MetaType::ArrayPattern);
                                array->setArrayElementType(cpy.get());
                                typeReplaced = jni_signature(array.get(), JNISignatureFormat(ReturnType));
                            }
                        }
                        if(!javaType.isEmpty())
                            jniType = CppGenerator::jniName(javaType);
                        else if(!typeReplaced.isEmpty())
                            jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                        else
                            jniType = jniName(argumentType, options);
                    }
                    bool isJObject = jniType!="jlong"
                            && jniType!="jint"
                            && jniType!="jshort"
                            && jniType!="jbyte"
                            && jniType!="jboolean"
                            && jniType!="jchar"
                            && jniType!="jfloat"
                            && jniType!="jdouble";
                    bool hasConversionRule = java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1);
                    if (!(argumentType->isPrimitive() || argumentType->isPrimitiveChar()) || hasConversionRule) {
                        QString variableName = QString("__qt_%1").arg(argument->indexedName());
                        if(hasConversionRule){
                            QString lines;
                            {
                                QTextStream s(&lines);
                                writeJavaToQt(s,
                                              argumentType,
                                              variableName,
                                              argument->indexedName(),
                                              java_function,
                                              nullptr,
                                              argument->argumentIndex() + 1,
                                              options, "__jni_env",
                                              "__qtjambi_scope");
                            }
                            for(MetaArgument *arg : java_function->arguments()){
                                if(!arguments.contains(arg) && lines.contains(arg->indexedName())){
                                    QString javaType;
                                    QString jniType;
                                    QString typeReplaced = java_function->typeReplaced(arg->argumentIndex()+1, &javaType, &jniType);
                                    if(jniType.isEmpty()){
                                        if(java_function->useArgumentAsSlotContext(arg->argumentIndex() + 1) && typeReplaced.isEmpty()){
                                            typeReplaced = QStringLiteral(u"io.qt.core.QObject");
                                        }
                                        if(typeReplaced.isEmpty()){
                                            if(java_function->useArgumentAsString(arg->argumentIndex()+1)){
                                                typeReplaced = QStringLiteral(u"java.lang.String");
                                            }else if(java_function->useArgumentAsArray(arg->argumentIndex()+1)
                                                && !java_function->useArgumentAsBuffer(arg->argumentIndex() + 1)){
                                                QScopedPointer<MetaType> array(arg->type()->copy());
                                                array->setConstant(false);
                                                array->setReferenceType(MetaType::NoReference);
                                                QScopedPointer<MetaType> cpy(arg->type()->copy());
                                                cpy->setConstant(false);
                                                cpy->setReferenceType(MetaType::NoReference);
                                                QList<bool> indirections = cpy->indirections();
                                                if(!indirections.isEmpty()){
                                                    indirections.removeLast();
                                                    cpy->setIndirections(indirections);
                                                }
                                                MetaBuilder::decideUsagePattern(cpy.get());
                                                array->setTypeUsagePattern(MetaType::ArrayPattern);
                                                array->setArrayElementType(cpy.get());
                                                typeReplaced = jni_signature(array.get(), JNISignatureFormat(ReturnType));
                                            }
                                        }
                                        if(!javaType.isEmpty())
                                            jniType = CppGenerator::jniName(javaType);
                                        else if(!typeReplaced.isEmpty())
                                            jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                                        else
                                            jniType = jniName(argumentType, options);
                                    }
                                    s << INDENT << jniType << " " << arg->indexedName() << "{0};" << '\n';
                                }
                            }
                            s << lines;
                        }else{
                            writeJavaToQt(s,
                                          argumentType,
                                          variableName,
                                          argument->indexedName(),
                                          java_function,
                                          nullptr,
                                          argument->argumentIndex() + 1,
                                          options, "__jni_env",
                                          "__qtjambi_scope");
                        }
                        writeOwnership(s, java_function, nullptr, argument->indexedName(), variableName, argument->argumentIndex()+1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        ThreadAffinity argumentThreadAffinity = java_function->argumentThreadAffinity(argument->argumentIndex() + 1);
                        if(isJObject
                                && argumentType->typeEntry()->isComplex()
                                && (
                                    argumentThreadAffinity!=ThreadAffinity::None
                                    || argument->argumentName().startsWith(QLatin1String("parent"))
                                )){
                            if(argumentType->typeEntry()->isContainer()){
                                const ContainerTypeEntry* containerType = static_cast<const ContainerTypeEntry*>(argumentType->typeEntry());
                                switch(containerType->type()){
                                case ContainerTypeEntry::ListContainer:
                                case ContainerTypeEntry::QVulkanInfoVectorContainer:
                                case ContainerTypeEntry::SetContainer:
                                case ContainerTypeEntry::VectorContainer:
                                case ContainerTypeEntry::LinkedListContainer:
                                {
                                    if(argumentType->instantiations().size()==1){
                                        s << INDENT << "for(";
                                        writeTypeInfo(s, argumentType->instantiations()[0], Option(ForceConstReference));
                                        s << "__elm : " << variableName << "){" << '\n';
                                        if(argumentThreadAffinity==ThreadAffinity::Pixmap){
                                            s << INDENT << "    QtJambiAPI::checkThreadOnArgumentQPixmap(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->instantiations()[0]->typeEntry()->qualifiedCppName() << "));" << '\n';
                                        }else if(argumentThreadAffinity==ThreadAffinity::UI){
                                            s << INDENT << "    QtJambiAPI::checkMainThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->instantiations()[0]->typeEntry()->qualifiedCppName() << "));" << '\n';
                                        }else if(argumentType->instantiations()[0]->isQObject()){
                                            s << INDENT << "    QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", __elm);" << '\n';
                                        }else if(const ComplexTypeEntry* ownedType = getOwnedType(m_classes.findClass(argumentType->instantiations()[0]->typeEntry()->qualifiedCppName()))){
                                            INDENTATION(INDENT);
                                            if(ownedType->targetTypeSystem()==cls->typeEntry()->targetTypeSystem()){
                                                QString ownerCode = ownedType->threadAffinity();
                                                if(argumentType->instantiations()[0]->indirections().isEmpty()){
                                                    if(ownerCode.contains("%1->")){
                                                        ownerCode = ownerCode.replace("%1->", "__elm.");
                                                    }else if(ownerCode.contains("%1")){
                                                        ownerCode = ownerCode.arg("&__elm");
                                                    }else if(ownerCode.contains("this->")){
                                                        ownerCode = ownerCode.replace("this->", "__elm.");
                                                    }else{
                                                        ownerCode = "__elm." + ownerCode;
                                                    }
                                                    s << INDENT << "const QObject* " << variableName << "_owner = ";
                                                }else{
                                                    if(ownerCode.contains("%1")){
                                                        ownerCode = ownerCode.arg("__elm");
                                                    }else if(ownerCode.contains("this->")){
                                                        ownerCode = ownerCode.replace("this->", "__elm->");
                                                    }else{
                                                        ownerCode = "__elm->" + ownerCode;
                                                    }
                                                    s << INDENT << "const QObject* " << variableName << "_owner = !__elm ? nullptr : ";
                                                }
                                                bool first = true;
                                                for(const QString& line : ownerCode.split(QStringLiteral(u"\n"))){
                                                    if(first)
                                                        first = false;
                                                    else
                                                        s << '\n';
                                                    s << line;
                                                }
                                                s << ";" << '\n';
                                                s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << "_owner);" << '\n';
                                            }else{
                                                if(argumentType->instantiations()[0]->indirections().isEmpty()){
                                                    s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), &__elm);" << '\n';
                                                }else{
                                                    s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), __elm);" << '\n';
                                                }
                                            }
                                        }
                                        s << INDENT << "}" << '\n';
                                    }
                                }
                                    break;
                                default: break;
                                }
                            }else{
                                if(argumentThreadAffinity==ThreadAffinity::Pixmap){
                                    if(!hasDonePixmapCheck){
                                        s << INDENT << "QtJambiAPI::checkThreadOnArgumentQPixmap(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->typeEntry()->qualifiedCppName() << "));" << '\n';
                                        hasDonePixmapCheck = true;
                                    }
                                }else if(argumentThreadAffinity==ThreadAffinity::UI){
                                    if(!hasDoneUICheck){
                                        s << INDENT << "QtJambiAPI::checkMainThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << argumentType->typeEntry()->qualifiedCppName() << "));" << '\n';
                                        hasDoneUICheck = true;
                                    }
                                }else if(argumentType->isQObject()){
                                    if(!hasDoneConstructorCheck){
                                        if(cls->isQWindow() || cls->isQAction()){
                                            s << INDENT << "QtJambiAPI::checkThreadConstructingQWindow(__jni_env, typeid(" << cls->qualifiedCppName() << "), " << variableName << ");" << '\n';
                                        }else if(cls->isQWidget()){
                                            s << INDENT << "QtJambiAPI::checkThreadConstructingQWidget(__jni_env, typeid(" << cls->qualifiedCppName() << "), " << variableName << ");" << '\n';
                                        }else{
                                            s << INDENT << "QtJambiAPI::checkThreadOnParent(__jni_env, " << variableName << ");" << '\n';
                                        }
                                        hasDoneConstructorCheck = true;
                                    }
                                }else{
                                    if(const ComplexTypeEntry* ownedType = getOwnedType(m_classes.findClass(argumentType->typeEntry()->qualifiedCppName()))){
                                        if(ownedType->targetTypeSystem()==cls->typeEntry()->targetTypeSystem()){
                                            QString ownerCode = ownedType->threadAffinity();
                                            if(argumentType->indirections().isEmpty()){
                                                if(ownerCode.contains("%1->")){
                                                    ownerCode = ownerCode.replace("%1->", variableName+".");
                                                }else if(ownerCode.contains("%1")){
                                                    ownerCode = ownerCode.arg("&"+variableName);
                                                }else if(ownerCode.contains("this->")){
                                                    ownerCode = ownerCode.replace("this->", variableName+".");
                                                }else{
                                                    ownerCode = variableName + "." + ownerCode;
                                                }
                                                s << INDENT << "const QObject* " << variableName << "_owner = ";
                                            }else{
                                                if(ownerCode.contains("%1")){
                                                    ownerCode = ownerCode.arg(variableName);
                                                }else if(ownerCode.contains("this->")){
                                                    ownerCode = ownerCode.replace("this->", variableName+"->");
                                                }else{
                                                    ownerCode = variableName + "->" + ownerCode;
                                                }
                                                s << INDENT << "const QObject* " << variableName << "_owner = !" << variableName << " ? nullptr : ";
                                            }
                                            bool first = true;
                                            for(const QString& line : ownerCode.split(QStringLiteral(u"\n"))){
                                                if(first)
                                                    first = false;
                                                else
                                                    s << '\n';
                                                s << line;
                                            }
                                            s << ";" << '\n';
                                            s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << "_owner);" << '\n';
                                        }else{
                                            if(argumentType->indirections().isEmpty()){
                                                s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), &" << variableName << ");" << '\n';
                                            }else{
                                                s << INDENT << "QtJambiAPI::checkThreadOnArgument(__jni_env, \"" << argument->argumentName() << "\", typeid(" << ownedType->qualifiedCppName() << "), " << variableName << ");" << '\n';
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        //s << INDENT << "Q_UNUSED(__qt_" << argument->indexedName() << ")" << '\n';
                    }else{
                        s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                    }
                }break;
                default: break;
                }
            }
        }
        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Beginning, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));
        bool hasPos2 = hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::Position2}, TS::NativeCode);
        if(hasPos2){
            s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::IsNativeConstruction){" << '\n';
            {
                INDENTATION(INDENT);
                writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position2, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));
            }
            s << INDENT << "}" << '\n';
        }
        bool hasPos5 = hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::Position5}, TS::NativeCode);

        QString argumentCall;
        {
            QTextStream s(&argumentCall);
            if(java_function->attributes() & MetaAttributes::BracketCall){
                s << "{";
            }else{
                s << "(";
            }
            writeFunctionCallArguments(s, java_function, arguments, "__qt_", Option(SkipRemovedArguments));
            if(java_function->attributes() & MetaAttributes::BracketCall){
                s << "}";
            }else{
                s << ")";
            }
        }
        if(java_function->isBlockExceptions())
            s << INDENT << "QtJambiExceptionBlocker __qj_exceptionBlocker;" << '\n';
        QScopedPointer<Indentation> indentation;
        s << INDENT << cls->fullQualifiedCppName() << " *__qt_this;" << '\n';
        if(arguments.isEmpty()
                && java_class->isQObject()
                && java_class->generateShellClass()
                && java_class->instantiateShellClass()){
            s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::IsQmlConstruction){" << '\n';
            {
                INDENTATION(INDENT);
                if(java_class->virtualFunctions().isEmpty() || !java_class->hasVirtualDestructor()){
                    if(java_class->instantiateShellClass()){
                        s << INDENT << "__qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeShellElement<" << shellClassName(cls) << ">";
                    }else{
                        s << INDENT << "__qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeElement<" << shellClassName(cls) << ">";
                    }
                }else if(cls->isAbstract()){
                    if(java_class->instantiateShellClass()){
                        s << INDENT << "__qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeShellElement<" << oshellClassName(cls) << ">";
                    }else{
                        s << INDENT << "__qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeElement<" << oshellClassName(cls) << ">";
                    }
                }else{
                    s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::HasOverrides)" << '\n';
                    if(java_class->instantiateShellClass()){
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeShellElement<" << oshellClassName(cls) << ">";
                    }else{
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeElement<" << oshellClassName(cls) << ">";
                    }
                    s << argumentCall << ";" << '\n'
                      << INDENT << "else if(__qtjambi_constructor_options & QtJambiAPI::HasDerivedMetaObject)" << '\n';
                    if(java_class->instantiateShellClass()){
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeShellElement<" << mshellClassName(cls) << ">";
                    }else{
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeElement<" << mshellClassName(cls) << ">";
                    }
                    s << argumentCall << ";" << '\n'
                      << INDENT << "else" << '\n';
                    if(java_class->instantiateShellClass()){
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeShellElement<" << shellClassName(cls) << ">";
                    }else{
                        s << INDENT << "    __qt_this = new(__qtjambi_ptr) QtJambiAPI::DeclarativeElement<" << shellClassName(cls) << ">";
                    }
                }
                s << argumentCall << ";" << '\n';
            }
            s << INDENT << "}else{" << '\n';
            indentation.reset(new Indentation(INDENT));
        }
        if(!java_class->generateShellClass() || !java_class->instantiateShellClass()){
            s << INDENT << "__qt_this = new(__qtjambi_ptr) ";
            s << cls->fullQualifiedCppName();
            QStringList templateParameters;
            for(MetaTemplateParameter* param : java_function->templateParameters()){
                if(!param->isImplicit()){
                    if(!param->instantiation().isEmpty()){
                        if(param->instantiationType()){
                            QString str;
                            QTextStream _s(&str);
                            writeTypeInfo(_s, param->instantiationType());
                            if(!str.trimmed().isEmpty())
                                templateParameters << str;
                        }else
                            templateParameters << param->instantiation();
                    }else if(param->type()){
                        if(param->defaultType().isEmpty()){
                            QString str;
                            QTextStream _s(&str);
                            writeTypeInfo(_s, param->type());
                            if(!str.trimmed().isEmpty())
                                templateParameters << str;
                        }
                    }else if(param->defaultType().isEmpty()){
                        templateParameters.clear();
                        break;
                    }
                }
            }
            if(!templateParameters.isEmpty() && !cls->fullQualifiedCppName().endsWith(">")){
                s << '<' << templateParameters.join(QStringLiteral(u", ")) << '>';
            }
        }else if(java_class->virtualFunctions().isEmpty() || !java_class->hasVirtualDestructor()){
            s << INDENT << "__qt_this = new(__qtjambi_ptr) ";
            if(isDeclarative){
                if(java_class->instantiateShellClass()){
                    s << "QtJambiAPI::DeclarativeShellElement<" << shellClassName(cls) << ">";
                }else{
                    s << "QtJambiAPI::DeclarativeElement<" << shellClassName(cls) << ">";
                }
            }else{
                s << shellClassName(cls);
            }
        }else if(cls->isAbstract()){
            s << INDENT << "__qt_this = new(__qtjambi_ptr) ";
            if(isDeclarative){
                if(java_class->instantiateShellClass()){
                    s << "QtJambiAPI::DeclarativeShellElement<" << oshellClassName(cls) << ">";
                }else{
                    s << "QtJambiAPI::DeclarativeElement<" << oshellClassName(cls) << ">";
                }
            }else{
                s << oshellClassName(cls);
            }
        }else{
            s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::HasOverrides)" << '\n'
              << INDENT << "    __qt_this = new(__qtjambi_ptr) ";
            if(isDeclarative){
                if(java_class->instantiateShellClass()){
                    s << "QtJambiAPI::DeclarativeShellElement<" << oshellClassName(cls) << ">";
                }else{
                    s << "QtJambiAPI::DeclarativeElement<" << oshellClassName(cls) << ">";
                }
            }else{
                s << oshellClassName(cls);
            }
            s << argumentCall << ";" << '\n';
            if(cls->isQObject()){
                s << INDENT << "else if(__qtjambi_constructor_options & QtJambiAPI::HasDerivedMetaObject)" << '\n'
                  << INDENT << "    __qt_this = new(__qtjambi_ptr) ";
                if(isDeclarative){
                    if(java_class->instantiateShellClass()){
                        s << "QtJambiAPI::DeclarativeShellElement<" << mshellClassName(cls) << ">";
                    }else{
                        s << "QtJambiAPI::DeclarativeElement<" << mshellClassName(cls) << ">";
                    }
                }else{
                    s << mshellClassName(cls);
                }
                s << argumentCall << ";" << '\n';
            }
            s << INDENT << "else" << '\n'
              << INDENT << "    __qt_this = new(__qtjambi_ptr) ";
            if(isDeclarative){
                if(java_class->instantiateShellClass()){
                    s << "QtJambiAPI::DeclarativeShellElement<" << shellClassName(cls) << ">";
                }else{
                    s << "QtJambiAPI::DeclarativeElement<" << shellClassName(cls) << ">";
                }
            }else{
                s << shellClassName(cls);
            }
        }
        s << argumentCall << ";" << '\n';
        if(!indentation.isNull()){
            indentation.reset();
            s << INDENT << "}" << '\n';
        }
        s << INDENT << "Q_UNUSED(__qt_this)" << '\n';

        if(has_argument_referenceCounts || hasPos5){
            s << INDENT << "if(__qtjambi_constructor_options & QtJambiAPI::IsNativeConstruction){" << '\n';
            {
                INDENTATION(INDENT);
                for(const ReferenceCount& refCount : qAsConst(referenceCounts[-1]))
                    writeReferenceCount(s, refCount, nullptr, -1, java_function, QStringLiteral(u"__jni_env"), QStringLiteral(u"__jni_object"));

                // We must ensure we retain a Java hard-reference over the native method call
                // so that the GC will not destroy the C++ object too early.  At this point we
                // have called the native method call so can manage referenceCount issues.
                // First the input arguments
                for (const MetaArgument* argument : qAsConst(arguments)) {
                    if(argument){
                        for(const ReferenceCount& refCount : referenceCounts[argument->argumentIndex()+1])
                            writeReferenceCount(s, refCount, argument, argument->argumentIndex()+1, java_function, QStringLiteral(u"__jni_env"), QStringLiteral(u"__jni_object"));
                    }
                }
                writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position5, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));
            }
            s << INDENT << "}" << '\n';
        }
        if(java_function->isBlockExceptions())
            s << INDENT << "__qj_exceptionBlocker.release(__jni_env);" << '\n';
        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, QStringLiteral(u"__jni_env"), QStringLiteral(u"__qtjambi_scope"));
    }

    if(lines.contains("__qtjambi_scope")){
        s << INDENT << "QtJambiScope __qtjambi_scope;" << '\n';
    }
    s << lines;
    if(!lines.contains("__jni_object")){
        s << INDENT << "Q_UNUSED(__jni_object)" << '\n';
    }
    if(!lines.contains("__jni_env")){
        s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
    }
    if(lines.count("__qt_this")==1){
        s << INDENT << "Q_UNUSED(__qt_this)" << '\n';
    }
    if(!lines.contains("__qtjambi_constructor_options")){
        s << INDENT << "Q_UNUSED(__qtjambi_constructor_options)" << '\n';
    }

    if(!pps.isEmpty()){
        s << "#else" << '\n'
          << INDENT << "Q_UNUSED(__jni_object)" << '\n'
          << INDENT << "Q_UNUSED(__java_arguments)" << '\n'
          << INDENT << "Q_UNUSED(__qtjambi_ptr)" << '\n'
          << INDENT << "Q_UNUSED(__qtjambi_constructor_options)" << '\n';
        s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"The method has no implementation on this platform.\" QTJAMBI_STACKTRACEINFO );" << '\n'
          << "#endif // " << pps.join(QStringLiteral(u" && ")) << '\n';
    }
    s << "}" << '\n' << '\n';
}

void CppImplGenerator::writeFinalConstructor(QTextStream &s, const MetaFunction *java_function, const MetaClass *java_class) {
    Q_ASSERT(java_class);

    if (!(java_function->isConstructor())
            || java_class->hasUnimplmentablePureVirtualFunction()
            || java_function->isModifiedRemoved(TS::NativeCode)
            || (!java_class->generateShellClass() && !(java_function->originalAttributes() & MetaAttributes::Public)))
        return;

    QList<QList<MetaArgument *>> defaultArgumentOverloads;
    if(java_function->arguments().isEmpty()){
        defaultArgumentOverloads << QList<MetaArgument *>();
    }else{
        for(MetaArgument *argument : java_function->arguments()) {
            ArgumentRemove argumentRemoved = java_function->argumentRemoved(argument->argumentIndex()+1);
            bool hasDefault = !argument->originalDefaultValueExpression().isEmpty();
            if(defaultArgumentOverloads.isEmpty()){
                if(argumentRemoved==ArgumentRemove_Remove && hasDefault){
                    defaultArgumentOverloads << QList<MetaArgument *>();
                }else{
                    if(argumentRemoved!=ArgumentRemove_Remove && hasDefault){
                        defaultArgumentOverloads << ( QList<MetaArgument *>() << nullptr);
                    }
                    defaultArgumentOverloads << ( QList<MetaArgument *>() << argument);
                }
            }else{
                if(!hasDefault
                    || argumentRemoved==ArgumentRemove_UseAsUtilArg){
                    for(int i=0; i<defaultArgumentOverloads.size(); ++i){
                        defaultArgumentOverloads[i] << argument;
                    }
                }else if(argumentRemoved!=ArgumentRemove_Remove){
                    QList<QList<MetaArgument *>> copy;
                    for(int i=0; i<defaultArgumentOverloads.size(); ++i){
                        if(defaultArgumentOverloads[i].last()){
                            copy << (QList<MetaArgument *>(defaultArgumentOverloads[i]) << argument);
                        }
                        defaultArgumentOverloads[i] << nullptr;
                    }
                    defaultArgumentOverloads << copy;
                }
            }
        }
    }
    for(int i=0; i<defaultArgumentOverloads.size(); ++i){
        writeConstructor(s, java_function, defaultArgumentOverloads[i], java_class, false);
    }

    if(java_function->isModifiedRemoved(TS::TargetLangCode))
        return;

    const MetaClass *cls = java_class ? java_class : java_function->ownerClass();

    QString java_function_signature = cls->fullQualifiedCppName() + "::" + (java_function->originalSignature().isEmpty() ? java_function->minimalSignature() : java_function->originalSignature());

    s << "// " << java_function_signature << '\n';

    //QString qt_object_name = "__qt_this";
    const QString java_object_name = "__jni_object";
    // function signature...
    uint options = StandardJNISignature;
    writeFunctionName(s, java_function, cls, options);
    s << '\n';
    writeFinalFunctionArguments(s, java_function, java_object_name);
    s << "{" << '\n';
    writeDirectLinkThis(s, java_function);
    INDENTATION(INDENT);
    s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << java_function_signature << "\")" << '\n';

    s << INDENT << "QTJAMBI_TRY {" << '\n';
    {
        INDENTATION(INDENT);
        // Avoid compiler warnings when the variables are unused
        QStringList pps = getFunctionPPConditions(java_function);
        if(!cls->typeEntry()->ppCondition().isEmpty() && !pps.contains(cls->typeEntry()->ppCondition())){
            if(pps.isEmpty() || !cls->typeEntry()->ppCondition().contains("|"))
                pps << cls->typeEntry()->ppCondition();
            else
                pps << "(" + cls->typeEntry()->ppCondition() + ")";
        }
        if(!pps.isEmpty()){
            s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
        }
        if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept())
            s << INDENT << "QtJambiExceptionRaiser __qt_exceptionRaiser;" << '\n';
        const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
        const QList<ArgumentList>& argumentLists = m_nativeConstructorNames[java_function];
        const ArgumentList& argumentList = argumentLists.last();
        QList<MetaArgument *> arguments;
        for(MetaArgument * argument : argumentList.arguments){
            if(argument && java_function->argumentRemoved(argument->argumentIndex()+1)==ArgumentRemove_No)
                arguments << argument;
        }
        int additionalArguments = 0;
        QString argumentRef;
        if(additionalArguments + arguments.size() + addedArguments.first.size() + addedArguments.second.size() == 0){
            //argumentRef = "";
        }else if(additionalArguments + arguments.size() + addedArguments.first.size() + addedArguments.second.size() == 1){
            argumentRef = ", &arguments";
            s << "        jvalue arguments;" << '\n';
            QString javaType;
            QString jniType;
            QString argName;
            if(!arguments.isEmpty()){
                const MetaArgument * argument = arguments[0];
                QString typeReplaced = java_function->typeReplaced(argument->argumentIndex()+1, &javaType, &jniType);
                if(jniType.isEmpty()){
                    if(!javaType.isEmpty())
                        jniType = CppGenerator::jniName(javaType);
                    else if(!typeReplaced.isEmpty())
                        jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                    else
                        jniType = jniName(argument->type(), NoOption);
                }
                argName = argument->indexedName();
            }else if(addedArguments.first.size()==1){
                jniType = addedArguments.first.first().modified_jni_type.isEmpty() ? jniName(
                                                                                         !addedArguments.first.first().modified_java_type.isEmpty()
                                                                                         ? addedArguments.first.first().modified_java_type
                                                                                         : addedArguments.first.first().modified_type
                                                                                    ) : addedArguments.first.first().modified_jni_type;
                argName = addedArguments.first.first().modified_name;
            }else{
                jniType = addedArguments.second.first().modified_jni_type.isEmpty() ? jniName(
                                                                                          !addedArguments.second.first().modified_java_type.isEmpty()
                                                                                          ? addedArguments.second.first().modified_java_type
                                                                                          : addedArguments.second.first().modified_type
                                                                                    ) : addedArguments.second.first().modified_jni_type;
                argName = addedArguments.second.first().modified_name;
            }
            s << "        arguments.";
            if(jniType=="jint")
                s << "i";
            else if(jniType=="jlong")
                s << "j";
            else if(jniType=="jshort")
                s << "s";
            else if(jniType=="jbyte")
                s << "b";
            else if(jniType=="jchar")
                s << "c";
            else if(jniType=="jboolean")
                s << "z";
            else if(jniType=="jfloat")
                s << "f";
            else if(jniType=="jdouble")
                s << "d";
            else
                s << "l";
            s << " = " << argName << ";" << '\n';
        }else{
            argumentRef = ", arguments";
            s << "        jvalue arguments[" << (additionalArguments + arguments.size() + addedArguments.first.size() + addedArguments.second.size()) << "];" << '\n';
            int argumentCounter = 1;
            while(addedArguments.first.contains(argumentCounter)){
                const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                QString jniType = jniName(argumentMod.modified_type);
                s << "        arguments[" << argumentCounter-1 << "].";
                if(jniType=="jint")
                    s << "i";
                else if(jniType=="jlong")
                    s << "j";
                else if(jniType=="jshort")
                    s << "s";
                else if(jniType=="jbyte")
                    s << "b";
                else if(jniType=="jchar")
                    s << "c";
                else if(jniType=="jboolean")
                    s << "z";
                else if(jniType=="jfloat")
                    s << "f";
                else if(jniType=="jdouble")
                    s << "d";
                else
                    s << "l";
                s << " = " << argumentMod.modified_name << ";" << '\n';
                ++argumentCounter;
            }
            for(int i=0; i<arguments.size(); ++i){
                const MetaArgument * argument = arguments[i];
                QString javaType;
                QString jniType;
                QString typeReplaced = java_function->typeReplaced(argument->argumentIndex()+1, &javaType, &jniType);
                if(jniType.isEmpty()){
                    if(!javaType.isEmpty())
                        jniType = CppGenerator::jniName(javaType);
                    else if(!typeReplaced.isEmpty())
                        jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                    else
                        jniType = jniName(argument->type(), NoOption);
                }
                s << "        arguments[" << argumentCounter-1 << "].";
                if(jniType=="jint")
                    s << "i";
                else if(jniType=="jlong")
                    s << "j";
                else if(jniType=="jshort")
                    s << "s";
                else if(jniType=="jbyte")
                    s << "b";
                else if(jniType=="jchar")
                    s << "c";
                else if(jniType=="jboolean")
                    s << "z";
                else if(jniType=="jfloat")
                    s << "f";
                else if(jniType=="jdouble")
                    s << "d";
                else
                    s << "l";
                s << " = " << argument->indexedName() << ";" << '\n';
                if(!java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)
                    && java_function->useArgumentAsArray(argument->argumentIndex() + 1)
                    && java_function->insertUtilArgument(argument->argumentIndex() + 1)){
                    int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                    if(lengthParameter>0 && lengthParameter<=arguments.size()){
                        const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                        if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                            lengthParam = nullptr;
                            for(const MetaArgument *argument : std::as_const(arguments)) {
                                if(argument && argument->argumentIndex()+1==lengthParameter){
                                    lengthParam = argument;
                                }
                            }
                        }
                        if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                            ++argumentCounter;
                            javaType.clear();
                            jniType.clear();
                            typeReplaced = java_function->typeReplaced(lengthParam->argumentIndex() + 1, &javaType, &jniType);
                            if(jniType.isEmpty()){
                                if(!javaType.isEmpty())
                                    jniType = CppGenerator::jniName(javaType);
                                else if(!typeReplaced.isEmpty())
                                    jniType = CppGenerator::jniName(annotationFreeTypeName(typeReplaced));
                                else
                                    jniType = jniName(lengthParam->type(), NoOption);
                            }
                            s << "        arguments[" << argumentCounter-1 << "].";
                            if(jniType=="jint")
                                s << "i";
                            else if(jniType=="jlong")
                                s << "j";
                            else if(jniType=="jshort")
                                s << "s";
                            else if(jniType=="jbyte")
                                s << "b";
                            else if(jniType=="jchar")
                                s << "c";
                            else if(jniType=="jboolean")
                                s << "z";
                            else if(jniType=="jfloat")
                                s << "f";
                            else if(jniType=="jdouble")
                                s << "d";
                            else
                                s << "l";
                            s << " = __qt_offset_of_" << argument->indexedName() << ";" << '\n';
                        }
                    }
                }
                ++argumentCounter;
                while(addedArguments.first.contains(argumentCounter)){
                    const ArgumentModification& argumentMod = addedArguments.first[argumentCounter];
                    QString jniType = jniName(argumentMod.modified_type);
                    s << "        arguments[" << argumentCounter-1 << "].";
                    if(jniType=="jint")
                        s << "i";
                    else if(jniType=="jlong")
                        s << "j";
                    else if(jniType=="jshort")
                        s << "s";
                    else if(jniType=="jbyte")
                        s << "b";
                    else if(jniType=="jchar")
                        s << "c";
                    else if(jniType=="jboolean")
                        s << "z";
                    else if(jniType=="jfloat")
                        s << "f";
                    else if(jniType=="jdouble")
                        s << "d";
                    else
                        s << "l";
                    s << " = " << argumentMod.modified_name << ";" << '\n';
                    ++argumentCounter;
                }
            }
            for(int i=0; i<addedArguments.second.size(); ++i){
                QString jniType = jniName(addedArguments.second[i].modified_type);
                s << "        arguments[" << argumentCounter-1 << "].";
                if(jniType=="jint")
                    s << "i";
                else if(jniType=="jlong")
                    s << "j";
                else if(jniType=="jshort")
                    s << "s";
                else if(jniType=="jbyte")
                    s << "b";
                else if(jniType=="jchar")
                    s << "c";
                else if(jniType=="jboolean")
                    s << "z";
                else if(jniType=="jfloat")
                    s << "f";
                else if(jniType=="jdouble")
                    s << "d";
                else
                    s << "l";
                s << " = " << addedArguments.second[i].modified_name << ";" << '\n';
            }
        }
        if(java_class->isQObject()){
            s << "        ";
            if(java_class->typeEntry()->isQAbstractItemModel()){
                s << "QtJambiModelShell";
            }else if(java_class->typeEntry()->isQThread()){
                s << "QtJambiThreadShell";
            }else{
                s << "QtJambiShell";
            }
            s << "::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_"
                                                            << CppGenerator::toIdString(java_class->qualifiedCppName())
                                                            << argumentList.marshalledArguments
                                                            << ", sizeof(" << shellClassName(java_class)
                                                            << "), alignof(" << shellClassName(java_class)
                                                            << "), typeid(" << java_class->qualifiedCppName() << "), "
                                                            << cls->returnScopeRequired() << ", "
                                                            << java_class->qualifiedCppName() << "::staticMetaObject, "
                                                            << (java_class->generateShellClass() ? "true, " : "false, ")
                                                            << (java_class->hasMetaObjectFunction() ? "true" : "false")
                                                            << argumentRef << ");" << '\n';
        }else{
            QString ownerFunction;
            if (cls->typeEntry()->isThreadAffine()){
                const ComplexTypeEntry *entry = cls->typeEntry();
                const QString& ownerCode = entry->threadAffinity();
                if(ownerCode==QLatin1String("main") || ownerCode==QLatin1String("ui")){
                    ownerFunction = QLatin1String("&QtJambiAPI::mainThreadOwner");
                }else if(ownerCode==QLatin1String("pixmap")){
                    ownerFunction = QLatin1String("&QtJambiAPI::getPixmapOwner");
                }else{
                    ownerFunction = QLatin1String("&owner_function_") + CppGenerator::toIdString(cls->qualifiedCppName());
                }
            }
            QList<const MetaType *> instantiations;
            if(const ContainerTypeEntry* ctype = java_class->findContainerSuperClass(&instantiations)){
                QString accessName = ctype->qualifiedCppName();
                switch(ctype->type()){
                case ContainerTypeEntry::StackContainer:
                case ContainerTypeEntry::QueueContainer:
                    accessName = "QList";
                    break;
                default: break;
                }
                s << "        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_"
                  << CppGenerator::toIdString(java_class->qualifiedCppName())
                  << argumentList.marshalledArguments
                  << ", sizeof(" << shellClassName(java_class) << "), alignof(" << shellClassName(java_class) << "), typeid(" << java_class->qualifiedCppName() << "), "
                  << cls->returnScopeRequired() << ", "
                  << (java_class->generateShellClass() ? "true" : "false")
                  << ", " << accessName << "Access<";
                int i=0;
                for(const MetaType * instantiation : instantiations){
                    if(i>0)
                        s << ", ";
                    writeTypeInfo(s, instantiation, SkipName);
                    ++i;
                }
                s << ">::newInstance()";
                if (hasDeleter(cls)) {
                    s << ", &__qt_delete_" << CppGenerator::toIdString(cls->qualifiedCppName());
                }else if(java_class->generateShellClass()){
                    s << ", &QtJambiAPI::deletePointer<" << shellClassName(cls) << ">";
                }else if(cls->typeEntry()->isDestructorPublic()){
                    s << ", &QtJambiAPI::deletePointer<" << cls->qualifiedCppName() << ">";
                }
                if(!ownerFunction.isEmpty()){
                    s << ", " << ownerFunction;
                }
                s << argumentRef << ");" << '\n';
            }else{
                s << "        QtJambiShell::initialize(__jni_env, __jni_class, __jni_object, &__qt_construct_"
                  << CppGenerator::toIdString(java_class->qualifiedCppName())
                  << argumentList.marshalledArguments
                  << ", sizeof(" << shellClassName(java_class) << "), alignof(" << shellClassName(java_class) << "), typeid(" << java_class->qualifiedCppName() << "), " << cls->returnScopeRequired() << ", " << (java_class->generateShellClass() ? "true" : "false");
                if (hasDeleter(cls)) {
                    s << ", &__qt_delete_" << CppGenerator::toIdString(cls->qualifiedCppName());
                }else if(java_class->generateShellClass()){
                    s << ", &QtJambiAPI::deletePointer<" << shellClassName(cls) << ">";
                }else if(cls->typeEntry()->isDestructorPublic()){
                    s << ", &QtJambiAPI::deletePointer<" << cls->qualifiedCppName() << ">";
                }
                if(!ownerFunction.isEmpty()){
                    s << ", " << ownerFunction;
                }
                s << argumentRef << ");" << '\n';
            }
        }
        if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept())
            s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
        writeOwnership(s, java_function, nullptr, "__jni_object", "__jni_object", -1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
        if(!pps.isEmpty()){
            s << "#else" << '\n';
            s << INDENT << "Q_UNUSED(" << java_object_name << ")" << '\n';
            s << INDENT << "Q_UNUSED(__jni_class)" << '\n';
            for(const MetaArgument *argument : arguments) {
                s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
            }
            s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"The method has no implementation on this platform.\" QTJAMBI_STACKTRACEINFO );" << '\n';
            s << "#endif // " << pps.join(QStringLiteral(u" && ")) << '\n';
        }
    }
    s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
    s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
    s << INDENT << "}QTJAMBI_TRY_END" << '\n';
    s << '\n' << "}";
    s << '\n' << '\n';
}

void CppImplGenerator::writeFinalIteratorFunctions(QTextStream &s, const MetaClass *java_class) {
    if(java_class->typeEntry()->isIterator() && java_class->iteratorInstantiations().size()==1){
        const MetaType* iteratorInstantiation = java_class->iteratorInstantiations()[0];
        if(iteratorInstantiation->isPrimitive() || iteratorInstantiation->isPrimitiveChar()){
            const IteratorTypeEntry* iteratorType = static_cast<const IteratorTypeEntry*>(java_class->typeEntry());
            QString methodName;
            QString javaType = iteratorInstantiation->typeEntry()->targetLangName();
            QString nativeType = iteratorInstantiation->typeEntry()->jniName();
            QString mangledType;
            if(javaType=="int"){
                methodName = "Int";
                mangledType = "I";
            }else if(javaType=="long"){
                methodName = "Long";
                mangledType = "J";
            }else if(javaType=="boolean"){
                methodName = "Boolean";
                mangledType = "Z";
                nativeType = "bool";
            }else if(javaType=="short"){
                methodName = "Short";
                mangledType = "S";
            }else if(javaType=="byte"){
                methodName = "Byte";
                mangledType = "B";
            }else if(javaType=="char"){
                methodName = "Char";
                mangledType = "C";
            }else if(javaType=="double"){
                methodName = "Double";
                mangledType = "D";
            }else if(javaType=="float"){
                methodName = "Float";
                mangledType = "F";
            }
            QString java_function_signature = java_class->fullQualifiedCppName() + "::getAs" + methodName + "()";
            s << "// " << java_function_signature << '\n'
              << jni_function_signature(java_class->package(), java_class->name(), "getAs"+methodName,
                                        iteratorInstantiation->typeEntry()->jniName(), "__J");
            s << '\n' << "(JNIEnv *__jni_env, jclass, QtJambiNativeID __this_nativeId)" << '\n';
            s << "{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << java_function_signature << "\")" << '\n';
                s << INDENT << iteratorInstantiation->typeEntry()->jniName() << " result{0};" << '\n';
                s << INDENT << "QTJAMBI_TRY {" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "QPair<void*,AbstractContainerAccess*> container = ContainerAPI::fromNativeId(__this_nativeId);" << '\n'
                      << INDENT << "Q_ASSERT(container.first);" << '\n'
                      << INDENT << "Q_ASSERT(container.second->isSequentialConstIterator());" << '\n'
                      << INDENT << "AbstractSequentialConstIteratorAccess* containerAccess = static_cast<AbstractSequentialConstIteratorAccess*>(container.second);" << '\n'
                      << INDENT << "if(!containerAccess->isValid(container.first))" << '\n'
                      << INDENT << "    JavaException::raiseNoSuchElementException(__jni_env, \"\" QTJAMBI_STACKTRACEINFO );" << '\n'
                      << INDENT << "std::optional<" << nativeType << "> opt = containerAccess->getValue<" << nativeType << ">(container.first);" << '\n'
                      << INDENT << "if(opt.has_value()){" << '\n'
                      << INDENT << "    result = opt.value();" << '\n'
                      << INDENT << "}else{" << '\n'
                      << INDENT << "    JavaException::raiseUnsupportedOperationException(__jni_env, \"" << java_function_signature << "\" QTJAMBI_STACKTRACEINFO );" << '\n'
                      << INDENT << "}" << '\n';
                }
                s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                s << INDENT << "}QTJAMBI_TRY_END" << '\n';
                s << INDENT << "return result;" << '\n';
            }
            s << '\n' << "}";
            s << '\n' << '\n';
            if(!iteratorType->isConst()){
                java_function_signature = java_class->fullQualifiedCppName() + "::set(" + javaType + ")";
                s << "// " << java_function_signature << '\n'
                  << jni_function_signature(java_class->package(), java_class->name(), "set", "void", "__J"+mangledType, StandardJNISignature,
                                            JavaNativeMethods::isUniqueNativeMethod(java_class->package(), java_class->name(), QStringLiteral(u"set")));
                s << '\n' << "(JNIEnv *__jni_env, jclass, QtJambiNativeID __this_nativeId, "
                  << iteratorInstantiation->typeEntry()->jniName() << " value)" << '\n';
                s << "{" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << java_function_signature << "\")" << '\n';

                    s << INDENT << "QTJAMBI_TRY {" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "QPair<void*,AbstractContainerAccess*> container = ContainerAPI::fromNativeId(__this_nativeId);" << '\n'
                          << INDENT << "Q_ASSERT(container.first);" << '\n'
                          << INDENT << "Q_ASSERT(container.second->isSequentialIterator());" << '\n'
                          << INDENT << "AbstractSequentialIteratorAccess* containerAccess = static_cast<AbstractSequentialIteratorAccess*>(container.second);" << '\n'
                          << INDENT << "if(!containerAccess->isValid(container.first))" << '\n'
                          << INDENT << "    JavaException::raiseNoSuchElementException(__jni_env, \"\" QTJAMBI_STACKTRACEINFO );" << '\n'
                          << INDENT << "if(!containerAccess->setValue(container.first, value)){" << '\n'
                          << INDENT << "    JavaException::raiseUnsupportedOperationException(__jni_env, \"" << java_function_signature << "\" QTJAMBI_STACKTRACEINFO );" << '\n'
                          << INDENT << "}" << '\n';
                    }
                    s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                    s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                    s << INDENT << "}QTJAMBI_TRY_END" << '\n';
                }
                s << '\n' << "}";
                s << '\n' << '\n';
            }
        }
    }
}

void CppImplGenerator::writeFinalFunction(QTextStream &s, const MetaFunction *java_function,
        const MetaClass *java_class) {
    Q_ASSERT(java_class);

    if (java_function->wasPrivate() && !java_function->superFunction())
        return;

    //if(java_function->superFunction() && !java_function->superFunction()->wasPublic())
    //    return;

    if (java_function->isModifiedRemoved(TS::NativeCode))
        return;

    if (java_function->isSignal())
        return;

    if (java_function->isPrivateSignal())
        return;

//    if (!java_class->generateShellClass() && (!(java_function->originalAttributes() & AbstractMetaAttributes::Public) || java_function->isAbstract()))
//        return;
    if (!java_class->generateShellClass() && !(java_function->originalAttributes() & MetaAttributes::Public))
        return;

    const MetaClass *cls = java_class ? java_class : java_function->ownerClass();

    QString java_function_signature = cls->fullQualifiedCppName() + "::" + (java_function->originalSignature().isEmpty() ? java_function->minimalSignature() : java_function->originalSignature());
    if(java_function->isTextStreamFormat()){
        java_function_signature = cls->fullQualifiedCppName() + " << ";
        if(java_function->functionType()==MetaFunction::FunctionType::GlobalScopeFunction){
            java_function_signature += (java_function->originalSignature().isEmpty() ? java_function->minimalSignature() : java_function->originalSignature());
        }else{
            java_function_signature += java_function->declaringClass()->qualifiedCppName() + "::" + java_function->name();
        }
    }

    s << "// " << java_function_signature << '\n';

    const MetaType *function_type = java_function->type();

    QString qt_object_name = java_function->isStatic() ? cls->fullQualifiedCppName() : "__qt_this";
    const QString java_object_name = java_function->isStatic() ? "__jni_class" : "__jni_object";
    // function signature...
    uint options = StandardJNISignature;
    writeFunctionName(s, java_function, cls, options);
    s << '\n';
    writeFinalFunctionArguments(s, java_function, java_object_name);
    s << "{" << '\n';
    writeDirectLinkThis(s, java_function);
    INDENTATION(INDENT);
    if(java_function->isStatic())
        s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"" << java_function_signature << "\")" << '\n';

    QStringList pps = getFunctionPPConditions(java_function);
    if(!cls->typeEntry()->ppCondition().isEmpty() && !pps.contains(cls->typeEntry()->ppCondition())){
        if(pps.isEmpty() || !cls->typeEntry()->ppCondition().contains("|"))
            pps << cls->typeEntry()->ppCondition();
        else
            pps << "(" + cls->typeEntry()->ppCondition() + ")";
    }

    const MetaArgumentList& arguments = java_function->arguments();

    QString lines;
    {
        QTextStream s(&lines);
        QString return_type = jniReturnName(java_function);
        if(return_type!="void"){
            s << INDENT << return_type << " __java_return_value{0};" << '\n';
            if(return_type=="jint"){

            }
        }
        s << INDENT << "QTJAMBI_TRY {" << '\n';
        {
            INDENTATION(INDENT);
            // Avoid compiler warnings when the variables are unused
            bool hasThisVar = false;
            if(!java_function->isStatic() && !(java_function->isConstructor())){
                hasThisVar = java_function->needsCallThrough() || !(java_function->implementingClass()->typeEntry()->isNativeIdBased()
                                                                    || java_function->implementingClass()->typeEntry()->isDirectLink());
            }
            if(!pps.isEmpty()){
                s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
            }
            if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept())
                s << INDENT << "QtJambiExceptionRaiser __qt_exceptionRaiser;" << '\n';
            if (cls->isFinal() && (!java_function->isAbstract() || !java_function->isFinalInTargetLang()) && !java_function->wasPublic()) {
                QString debug = QString("protected function '%1' in final class '%2'")
                                .arg(java_function->signature(),java_class->name());
                ReportHandler::warning(debug);
                // Avoid compiler warnings for unused parameters

                for(const MetaArgument *argument : arguments) {
                    ArgumentRemove ar = java_function->argumentRemoved(argument->argumentIndex()+1);
                    if(ar==ArgumentRemove_UseAsUtilArg){
                        s << INDENT;
                        writeTypeInfo(s, argument->type(), NoOption);
                        s << argument->indexedName() << "{0};" << '\n';
                    }
                    if(ar!=ArgumentRemove_Remove)
                        s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                }
                s << INDENT << "return;";
            } else {
                bool hasShell = cls->generateShellClass();
                if (!java_function->isStatic() && !(java_function->isConstructor())) {
                    if(!cls->typeEntry()->isDirectLink()){
                        if(cls->typeEntry()->isInterface() || cls->typeEntry()->designatedInterface() || cls->typeEntry()->isFunctional()){
                            s << INDENT;
                            if(java_function->isConstant())
                                s << "const ";
                            s << cls->fullQualifiedCppName() << " *" << qt_object_name << " = ";
                            if(cls->typeEntry()->isNativeIdBased()){
                                // the cast to T& already throws on null pointer
                                s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                            }else{
                                s << "QtJambiAPI::convertJavaInterfaceToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }
                        }else{
                            s << INDENT;
                            if(java_function->isConstant())
                                s << "const ";
                            s << cls->fullQualifiedCppName() << " *" << qt_object_name << " = ";
                            if(cls->typeEntry()->isNativeIdBased()){
                                // the cast to T& already throws on null pointer
                                s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                            }else if(cls->isQObject()){
                                s << "QtJambiAPI::convertJavaObjectToQObject<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }else{
                                s << "QtJambiAPI::convertJavaObjectToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                            }
                        }
                    }
                    if(cls->typeEntry()->isDirectLink() || !cls->typeEntry()->isNativeIdBased())
                        s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, " << qt_object_name << ");" << '\n';
                    s << INDENT << "QTJAMBI_NATIVE_INSTANCE_METHOD_CALL(\"" << java_function_signature << "\", ";
                    if(cls->typeEntry()->isNativeIdBased()){
                        s << "__this_nativeId";
                    }else{
                        s << qt_object_name;
                    }
                    s << ")" << '\n';
                }
                if (java_function->isFinalInCpp() && !java_function->isProxyCall() && (!java_function->wasPublic() && (!java_function->superFunction() || !java_function->superFunction()->wasPublic())) && hasShell) {
                    const MetaClass *callClass = cls;
                    if (java_function->wasPrivate() && java_function->superFunction() && java_function->superFunction()->wasPublic()){
                        callClass = java_function->superFunction()->implementingClass();
                    }
                    const QString& name = callClass->typeEntry()->designatedInterface() ? callClass->extractInterface()->name() : callClass->name();
                    if(java_function->isStatic()){
                        qt_object_name = name + "_access";
                    }else if(java_function->superFunction() && !java_function->superFunction()->wasPublic()){
                        Q_ASSERT(java_function->superFunction());
                        if(java_function->isConstant())
                            qt_object_name = QString("static_cast<const %1_%2_access*>(static_cast<const %3*>(%4))").arg(name,
                                                                                                                         java_function->superFunction()->implementingClass()->name(),
                                                                                                                         java_function->superFunction()->implementingClass()->qualifiedCppName(),
                                                                                                                         qt_object_name);
                        else
                            qt_object_name = QString("static_cast<%1_%2_access*>(static_cast<%3*>(%4))").arg(name,
                                                                                                             java_function->superFunction()->implementingClass()->name(),
                                                                                                             java_function->superFunction()->implementingClass()->qualifiedCppName(),
                                                                                                             qt_object_name);
                    }else{
                        if(java_function->isConstant())
                            qt_object_name = QString("static_cast<const %1_access*>(%2)").arg(name,qt_object_name);
                        else
                            qt_object_name = QString("static_cast<%1_access*>(%2)").arg(name,qt_object_name);
                    }
                    s << INDENT;
                    if(return_type!="void")
                        s << "__java_return_value = ";
                    writeFunctionCall(s, qt_object_name, java_function, "__qt_", Option(EnumAsInts | NoCasts | JNIProxyFunction | SkipRemovedArguments));
                    s << ";" << '\n';
                    if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept()){
                        s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
                    }
                } else if (!java_function->isFinalInCpp() && !java_function->isStatic() && hasShell) {
                    const QString& name = cls->typeEntry()->designatedInterface() ? cls->extractInterface()->name() : cls->name();
                    if(java_function->isStatic())
                        qt_object_name = name + "_access";
                    else if(java_function->isConstant())
                        qt_object_name = QString("static_cast<const %1_access*>(%2)").arg(name,qt_object_name);
                    else
                        qt_object_name = QString("static_cast<%1_access*>(%2)").arg(name,qt_object_name);
                    s << INDENT;
                    if(return_type!="void" && !java_function->isSelfReturningFunction())
                        s << "__java_return_value = ";
                    writeFunctionCall(s, qt_object_name, java_function, "__qt_", Option(EnumAsInts | NoCasts | JNIProxyFunction | SkipRemovedArguments));
                    s << ";" << '\n';
                    if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept()){
                        s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
                    }
                }else{
                    writeFinalFunctionSetup(s, java_function, qt_object_name, cls);
                    writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Beginning, TS::NativeCode, "__jni_env", "__qtjambi_scope");

                    if (java_function->wasPrivate() && java_function->superFunction() && java_function->superFunction()->wasPublic()){
                        if(java_function->isConstant())
                            qt_object_name = QString("static_cast<const %1*>(%2)").arg(java_function->superFunction()->implementingClass()->qualifiedCppName(), qt_object_name);
                        else
                            qt_object_name = QString("static_cast<%1*>(%2)").arg(java_function->superFunction()->implementingClass()->qualifiedCppName(), qt_object_name);
                    }else if(!java_function->isStatic() && !java_function->isInGlobalScope() && java_function->declaringClass()!=cls && !java_function->declaringClass()->isNamespace()){
                        if(java_function->isConstant())
                            qt_object_name = QString("static_cast<const %1*>(%2)").arg(java_function->declaringClass()->qualifiedCppName(), qt_object_name);
                        else
                            qt_object_name = QString("static_cast<%1*>(%2)").arg(java_function->declaringClass()->qualifiedCppName(), qt_object_name);
                    }

                    QStringList extra_param;
                    Option option = EnumAsInts;

                    if (java_function->isFinalOverload()) {
                        // otherwise no prefix
                    } else {
                        option = OriginalName;
                    }

                    // Call the Qt function on the java object
                    QString returnTypeReplacement = java_function->typeReplaced(0);
                    if ((function_type || !returnTypeReplacement.isEmpty()) && !java_function->isSelfReturningFunction()) {
                        const QString qt_return_value = "__qt_return_value";
                        const QString java_return_value = "__java_return_value";
                        bool paren = false;
                        bool noConversion = false;
                        bool hasReturn = false;
                        if(java_function->proxyCall()!="//"){
                            s << INDENT;
                            if (function_type) {
                                if(!java_function->proxyCall().isEmpty()
                                        || function_type->typeEntry()->isUnknown()
                                        || java_function->isAutoType(0) // the real type differs from the parsed one (typesystem: autoType)
                                        || (function_type->typeEntry()->isContainer() && static_cast<const ContainerTypeEntry *>(function_type->typeEntry())->type() == ContainerTypeEntry::std_array)){
                                    if(returnTypeReplacement!="void"){
                                        s << "auto " << qt_return_value << " = ";
                                        hasReturn = true;
                                    }
                                }else if(function_type->isEnum() && !static_cast<const EnumTypeEntry*>(function_type->typeEntry())->isPublic()){
                                    writeTypeInfo(s, function_type, EnumAsInts);
                                    s << qt_return_value << " = ";
                                    uint size = static_cast<const EnumTypeEntry*>(function_type->typeEntry())->size();
                                    s << "qint" << size << "(";
                                    paren = true;
                                    hasReturn = true;
                                }else if((function_type->isPrimitive() || function_type->isPrimitiveChar())
                                         && returnTypeReplacement.isEmpty()
                                         && !java_function->hasConversionRule(TS::NativeCode, 0)
                                         && (function_type->typeEntry()->qualifiedCppName()=="int"
                                             || function_type->typeEntry()->qualifiedCppName()=="double"
                                             || function_type->typeEntry()->qualifiedCppName()=="float"
                                             || function_type->typeEntry()->qualifiedCppName()=="char"
                                             || function_type->typeEntry()->qualifiedCppName()=="short"
                                             || function_type->typeEntry()->qualifiedCppName()=="bool"
                                             || function_type->typeEntry()->qualifiedCppName()=="long long")){
                                    s << java_return_value << " = ";
                                    noConversion = true;
                                    hasReturn = true;
                                }else{
                                    writeTypeInfo(s, function_type, NoOption);
                                    s << qt_return_value << " = ";
                                    hasReturn = true;
                                }
                            }

                            writeFunctionCall(s, qt_object_name, java_function, {}, option, extra_param);
                            if(paren)
                                s << ")";
                            s << ";" << '\n';
                            if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept())
                                s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
                        }

                        if(!noConversion){
                            if(!java_function->isSelfReturningFunction() && returnTypeReplacement != "void"){
                                writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::Position3, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                                writeQtToJava(s, function_type, qt_return_value, java_return_value,
                                              java_function, nullptr, 0, Option(IsReturnType | EnumAsInts | NoTmpVariable),
                                              "__jni_env", hasThisVar ? "__qtjambi_scope" : "",
                                              hasThisVar && java_function->implementingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                            }else if(hasReturn){
                                s << INDENT << "Q_UNUSED(" << qt_return_value << ")" << '\n';
                            }
                        }
                        if(hasCodeInjections(java_function, java_function->implementingClass(), {CodeSnip::End}, TS::NativeCode)
                                || hasOwnership(java_function, nullptr, 0, java_function->implementingClass(), TS::NativeCode)
                                || java_function->hasConversionRule(TS::NativeCode, 0)){
                            writeOwnership(s, java_function, nullptr, "__qt_this", "__java_this", -1, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                            writeOwnership(s, java_function, nullptr, java_return_value, qt_return_value, 0, cls, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                            writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                        }
                    } else {
                        if(java_function->proxyCall()!="//"){
                            s << INDENT;
                            if(java_function->type()
                                    && java_function->isSelfReturningFunction()
                                    && !java_function->isTextStreamFormat()
                                    && java_function->operatorType()==OperatorType::None
                                    && java_function->proxyCall().isEmpty())
                                s << "(void)";
                            writeFunctionCall(s, qt_object_name, java_function, {}, option, extra_param);
                            s << ";" << '\n';
                            if(java_function->isRethrowExceptions() || java_function->isBlockExceptions() || java_function->isNoExcept())
                                s << INDENT << "__qt_exceptionRaiser.raise(__jni_env);" << '\n';
                        }
                        writeCodeInjections(s, java_function, java_function->implementingClass(), CodeSnip::End, TS::NativeCode, "__jni_env", "__qtjambi_scope");
                    }
                }
            }

            if(!pps.isEmpty()){
                s << "#else" << '\n';
                if (java_function->isConstructor()){
                    s << INDENT << "Q_UNUSED(" << java_object_name << ")" << '\n';
                }else if(!java_function->isStatic()){
                    if(java_function->implementingClass()->typeEntry()->isNativeIdBased()
                            && !java_function->implementingClass()->typeEntry()->designatedInterface())
                        s << INDENT << "Q_UNUSED(__this)" << '\n';
                    if (hasThisVar){
                        if(cls->typeEntry()->isNativeIdBased()){
                            s << INDENT << "Q_UNUSED(__this_nativeId)" << '\n';
                        }else if(cls->typeEntry()->isDirectLink()){
                            s << INDENT << "Q_UNUSED(__this)" << '\n';
                        }
                    }
                }
                for(const MetaArgument *argument : arguments) {
                    if(java_function->argumentRemoved(argument->argumentIndex()+1)==ArgumentRemove_No)
                        s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                }
                s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"The method has no implementation on this platform.\" QTJAMBI_STACKTRACEINFO );" << '\n';
                s << "#endif // " << pps.join(QStringLiteral(u" && ")) << '\n';
            }
            if(java_function->isSelfReturningFunction()){
                if(!java_function->implementingClass()->typeEntry()->designatedInterface())
                    s << INDENT << "__java_return_value = __this;" << '\n';
            }
        }
        s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
        s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
        s << INDENT << "}QTJAMBI_TRY_END" << '\n';
        if(return_type!="void")
            s << INDENT << "return __java_return_value;" << '\n';
    }
    if(lines.contains("__qtjambi_scope")){
        s << INDENT << "QtJambiScope __qtjambi_scope" << ( java_function->isStatic() ? "" : (cls->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
        if(!pps.isEmpty()){
            s << INDENT << "Q_UNUSED(__qtjambi_scope)" << '\n';
        }
    }
    if(!java_function->isStatic()){
        if(!lines.contains("__qtjambi_scope")){
            if(java_function->implementingClass()->typeEntry()->isDirectLink()
                    || (java_function->implementingClass()->typeEntry()->isNativeIdBased()
                        && !java_function->implementingClass()->typeEntry()->designatedInterface()))
                s << INDENT << "Q_UNUSED(__this)" << '\n';
            if(!lines.contains("__this_nativeId") && cls->typeEntry()->isNativeIdBased())
                s << INDENT << "Q_UNUSED(__this_nativeId)" << '\n';
        }else if(cls->typeEntry()->isNativeIdBased()
                 && !java_function->implementingClass()->typeEntry()->designatedInterface())
            s << INDENT << "Q_UNUSED(__this)" << '\n';
    }
    s << lines;
    s << '\n' << "}";
    s << '\n' << '\n';
}

void CppImplGenerator::writeAssignment(QTextStream &s, const QString &destName, const QString &srcName,
                                       const MetaFunction *java_function,
                                       const MetaType *java_type) {
    if (java_function->hasConversionRule(TS::NativeCode, 1)){
        s << INDENT << destName << " = " << srcName << ";" << '\n';
    }else if (java_type->isArray()) {
        const QMap<QString,QString>& arrayConversions = m_arrayConversions[quintptr(java_function)];
        QList<QList<int>> allEntries;
        for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
            const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
            if(allEntries.isEmpty()){
                for(int j=0; j<pair.first; ++j){
                    allEntries << QList<int>({j});
                }
            }else{
                QList<QList<int>> nextEntries;
                for(const QList<int>& entries : std::as_const(allEntries)){
                    for(int j=0; j<pair.first; ++j){
                        nextEntries << (QList<int>(entries) << j);
                    }
                }
                allEntries = nextEntries;
            }
        }
        for(const QList<int>& entries : std::as_const(allEntries)){
            QString braces;
            for(int idx : entries){
                braces += "[" + QString::number(idx) + "]";
            }
            if(arrayConversions.contains(srcName + braces))
                s << INDENT << destName << braces << " = " << arrayConversions[srcName + braces] << ";" << '\n';
        }
    } else if(java_type->isContainer() && static_cast<const ContainerTypeEntry *>(java_type->typeEntry())->type()==ContainerTypeEntry::std_array){
        const QMap<QString,QString>& arrayConversions = m_arrayConversions[quintptr(java_function)];
        QList<QList<int>> allEntries;
        {
            int arrayElementCounts = java_type->instantiations()[1]->typeEntry()->name().toInt();
            const QPair<int,QString>& pair = {arrayElementCounts, java_type->instantiations()[1]->typeEntry()->name()};
            if(allEntries.isEmpty()){
                for(int j=0; j<pair.first; ++j){
                    allEntries << QList<int>({j});
                }
            }else{
                QList<QList<int>> nextEntries;
                for(const QList<int>& entries : std::as_const(allEntries)){
                    for(int j=0; j<pair.first; ++j){
                        nextEntries << (QList<int>(entries) << j);
                    }
                }
                allEntries = nextEntries;
            }
        }
        for(const QList<int>& entries : std::as_const(allEntries)){
            QString braces;
            for(int idx : entries){
                braces += "[" + QString::number(idx) + "]";
            }
            if(arrayConversions.contains(srcName + braces))
                s << INDENT << destName << braces << " = " << arrayConversions[srcName + braces] << ";" << '\n';
        }
    } else {
        s << INDENT << destName << " = ";
        if(java_type->isEnum() || java_type->isFlags()){
            s << java_type->typeEntry()->qualifiedCppName() << "(" << srcName << ");" << '\n';
        }else if(java_type->isPrimitive()){
            s << "static_cast<" << java_type->typeEntry()->qualifiedCppName() << ">(" << srcName << ");" << '\n';
        }else if(java_type->isPrimitiveChar()){
            s << java_type->typeEntry()->qualifiedCppName() << "(" << srcName << ");" << '\n';
        }else{
            s << srcName << ";" << '\n';
        }
    }
}

void CppImplGenerator::writeFieldAccessors(QTextStream &s, const MetaField *java_field) {
    Q_ASSERT(java_field && (java_field->isPublic() || java_field->isProtected()));

    const MetaFunction *setter = java_field->setter();
    const MetaFunction *getter = java_field->getter();

    const MetaClass *cls = java_field->enclosingClass();
    FieldModification mod = cls->typeEntry()->fieldModification(java_field->name());

    QStringList pps;
    if(!java_field->enclosingClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(java_field->enclosingClass()->typeEntry()->ppCondition())){
        pps << java_field->enclosingClass()->typeEntry()->ppCondition();
    }
    if(!java_field->type()->typeEntry()->ppCondition().isEmpty() && !pps.contains(java_field->type()->typeEntry()->ppCondition())){
        pps << java_field->type()->typeEntry()->ppCondition();
    }
    for(const MetaType* inst : java_field->type()->instantiations()){
        if(!inst->typeEntry()->ppCondition().isEmpty() && !pps.contains(inst->typeEntry()->ppCondition())){
            pps << inst->typeEntry()->ppCondition();
        }
    }
    if(!pps.isEmpty()){
        for (int i=0; i<pps.size(); ++i) {
            if(pps[i].contains("|")){
                pps[i] = "(" + pps[i] + ")";
            }
        }
    }

    // Setter
    bool isWritable = true;
    if(java_field->type()->isConstant()){
        if(java_field->type()->indirections().isEmpty()){
            isWritable = false;
        }else if(java_field->type()->indirections()[0]){
            isWritable = false;
        }
    }else if(!java_field->type()->indirections().isEmpty()
             && java_field->type()->indirections()[0]){
        isWritable = false;
    }
    if (mod.isWritable() && isWritable) {
        // Write public override for protected fields
        if (!setter->wasPublic()) {
            writeFunctionSignature(s, setter, setter->ownerClass(), {}, Option(EnumAsInts | UseNativeIds | JNIProxyFunction));
            s << '\n'
            << "{" << '\n';
            {
                INDENTATION(INDENT);
                Q_ASSERT(setter->arguments().count() > 0);
                QString lines;
                {
                    QTextStream s(&lines);
                    writeFinalFunctionSetup(s, setter, "this", setter->ownerClass(), NoOption);
                    const MetaArgument *argument = setter->arguments().at(0);
                    QString thisRef = java_field->isStatic()
                                      ? QString("%1::").arg(java_field->enclosingClass()->qualifiedCppName())
                                      : QString("this->%1::").arg(java_field->enclosingClass()->qualifiedCppName());
                    QString src;
                    if ((argument->type()->isPrimitive() || argument->type()->isPrimitiveChar()) && !setter->hasConversionRule(TS::NativeCode, 1))
                        src = argument->indexedName();
                    else
                        src = "__qt_" + argument->indexedName();
                    if(argument->type()->isArray()){
                        s << INDENT << "QtJambiAPI::copyArrayInto(__jni_env, " << argument->indexedName() << ", " << thisRef << java_field->name() << ");" << '\n';
                    }else{
                        writeAssignment(s, thisRef + java_field->name(), src, setter, argument->type());
                    }
                }
                if(lines.contains("__qtjambi_scope")){
                    s << INDENT << "QtJambiScope __qtjambi_scope" << (setter->isStatic() ? "" : (cls->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
                    if(!setter->isStatic()){
                        if(cls->typeEntry()->isNativeIdBased()){
                            if(!lines.contains("__jni_env"))
                                s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
                        }
                    }
                }else{
                    if (!java_field->isStatic()) {
                        if(cls->typeEntry()->isNativeIdBased()){
                            if(!lines.contains("__this_nativeId"))
                                s << INDENT << "Q_UNUSED(__this_nativeId)" << '\n';
                        }else{
                            if(!lines.contains("__this"))
                                s << INDENT << "Q_UNUSED(__this)" << '\n';
                        }
                        if(!lines.contains("__jni_env"))
                            s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
                    }
                }
                s << lines;
            }
            s << "}" << '\n' << '\n';
        }

        writeFunctionName(s, setter, setter->ownerClass());
        s << '\n';
        writeFinalFunctionArguments(s, setter, "__java_object");
        s  << "{" << '\n';
        writeDirectLinkThis(s, setter);

        {
            INDENTATION(INDENT);
            QString lines;
            {
                QTextStream s(&lines);
                s << INDENT << "QTJAMBI_TRY {" << '\n';
                {
                    INDENTATION(INDENT);
                    if(!setter->isStatic()){
                        if(setter->implementingClass()->typeEntry()->isNativeIdBased()
                                && !setter->implementingClass()->typeEntry()->designatedInterface())
                            s << INDENT << "Q_UNUSED(__this)" << '\n';
                    }
                    if(!pps.isEmpty())
                        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                    if (!setter->isStatic()) {
                        if(!cls->typeEntry()->isDirectLink()){
                            if(cls->typeEntry()->isInterface() || cls->typeEntry()->designatedInterface() || cls->typeEntry()->isFunctional()){
                                s << INDENT;
                                if(setter->isConstant())
                                    s << "const ";
                                s << cls->fullQualifiedCppName() << " *__qt_this = ";
                                if(cls->typeEntry()->isNativeIdBased()){
                                    // the cast to T& already throws on null pointer
                                    s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                                }else{
                                    s << "QtJambiAPI::convertJavaInterfaceToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }
                            }else{
                                s << INDENT;
                                if(setter->isConstant())
                                    s << "const ";
                                s << cls->fullQualifiedCppName() << " *__qt_this = ";
                                if(cls->typeEntry()->isNativeIdBased()){
                                    // the cast to T& already throws on null pointer
                                    s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                                }else if(cls->isQObject()){
                                    s << "QtJambiAPI::convertJavaObjectToQObject<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }else{
                                    s << "QtJambiAPI::convertJavaObjectToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }
                            }
                        }else{
                            s << INDENT << "Q_UNUSED(__this);" << '\n';
                        }
                        if(cls->typeEntry()->isDirectLink() || !cls->typeEntry()->isNativeIdBased())
                            s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';
                    }
                    if (setter->wasPublic()) {
                        writeFinalFunctionSetup(s, setter, "__qt_this", setter->ownerClass());

                        Q_ASSERT(setter->arguments().count() == 1);
                        const MetaArgument *argument = setter->arguments().at(0);

                        QString dest;
                        if (setter->isStatic())
                            dest = shellClassName(setter->ownerClass()) + "::";
                        else
                            dest = "__qt_this->";
                        QString src;
                        if ((argument->type()->isPrimitive() || argument->type()->isPrimitiveChar()) && !setter->hasConversionRule(TS::NativeCode, 1))
                            src = argument->indexedName();
                        else
                            src = "__qt_" + argument->indexedName();
                        if(argument->type()->isArray()){
                            s << INDENT << "QtJambiAPI::copyArrayInto(__jni_env, " << argument->indexedName() << ", " << dest << java_field->name() << ");" << '\n';
                        }else{
                            writeAssignment(s, dest + java_field->name(), src, setter, argument->type());
                        }
                    }else{
                        s << INDENT;
                        const QString& name = setter->ownerClass()->typeEntry()->designatedInterface() ? setter->ownerClass()->extractInterface()->name() : cls->name();
                        if (setter->isStatic())
                            s << name << "_access::";
                        else{
                            if(setter->isConstant())
                                s << "static_cast<const " << name << "_access*>(__qt_this)->";
                            else
                                s << "static_cast<" << name << "_access*>(__qt_this)->";
                        }
                        s << setter->name() << marshalledArguments(setter)
                          << "(__jni_env";
                        if (!setter->isStatic()){
                            s << ", __this";
                            if(cls->typeEntry()->isNativeIdBased())
                                s << "_nativeId";
                        }
                        s << ", " << setter->arguments().at(0)->indexedName() << ");" << '\n';
                    }
                    if(!pps.isEmpty()){
                        s << "#else" << '\n';
                        if(!setter->isStatic() && cls->typeEntry()->isNativeIdBased())
                            s << INDENT << "Q_UNUSED(__this_nativeId)" << '\n';
                        for(const MetaArgument *argument : setter->arguments()) {
                            s << INDENT << "Q_UNUSED(" << argument->indexedName() << ")" << '\n';
                        }
                        s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"The method has no implementation on this platform.\" QTJAMBI_STACKTRACEINFO );" << '\n';
                        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                    }
                }
                s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                s << INDENT << "}QTJAMBI_TRY_END" << '\n';
            }
            if(lines.contains("__qtjambi_scope")){
                s << INDENT << "QtJambiScope __qtjambi_scope" << (setter->isStatic() ? "" : (cls->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
                if(!pps.isEmpty()){
                    s << INDENT << "Q_UNUSED(__qtjambi_scope)" << '\n';
                }
            }
            s << lines;
        }
        s << "}" << '\n' << '\n';
    }

    if (mod.isReadable()) {
        // Getter
        if (!getter->wasPublic()) {
            if(!pps.isEmpty())
                s << '\n' << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
            writeFunctionSignature(s, getter, getter->ownerClass(), "", Option(EnumAsInts | UseNativeIds | JNIProxyFunction));
            s << '\n'
            << "{" << '\n';
            {
                INDENTATION(INDENT);
                QString lines;
                {
                    QTextStream s(&lines);
                    QString thisRef = java_field->isStatic()
                                      ? QString("%1::").arg(java_field->enclosingClass()->qualifiedCppName())
                                      : QString("this->%1::").arg(java_field->enclosingClass()->qualifiedCppName());
                    writeQtToJava(s, getter->type(), thisRef+java_field->name(), "", getter, nullptr, 0, Option(EnumAsInts | DirectReturn | NoTmpVariable),
                                  "__jni_env", "__qtjambi_scope",
                                  !java_field->isStatic() && java_field->enclosingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                    s << ";" << '\n';
                }
                if(lines.contains("__qtjambi_scope")){
                    s << INDENT << "QtJambiScope __qtjambi_scope" << (setter->isStatic() ? "" : (cls->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
                    if(!setter->isStatic()){
                        if(cls->typeEntry()->isNativeIdBased()){
                            if(!lines.contains("__jni_env"))
                                s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
                        }
                    }
                }else{
                    if (!java_field->isStatic()) {
                        if(cls->typeEntry()->isNativeIdBased()){
                            if(!lines.contains("__this_nativeId"))
                                s << INDENT << "Q_UNUSED(__this_nativeId)" << '\n';
                        }else{
                            if(!lines.contains("__this"))
                                s << INDENT << "Q_UNUSED(__this)" << '\n';
                        }
                        if(!lines.contains("__jni_env"))
                            s << INDENT << "Q_UNUSED(__jni_env)" << '\n';
                    }
                }
                s << lines;
            }
            s << "}" << '\n' << '\n';
            if(!pps.isEmpty()){
                s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n' << '\n';
            }
        }


        writeFunctionName(s, getter, getter->ownerClass());
        s << '\n';
        writeFinalFunctionArguments(s, getter, "__java_object");
        s << "{" << '\n';
        writeDirectLinkThis(s, getter);
        {
            INDENTATION(INDENT);
            QString lines;
            {
                QTextStream s(&lines);
                QString return_type = jniReturnName(getter);
                s << INDENT << return_type << " __java_return_value{0};" << '\n';
                s << INDENT << "QTJAMBI_TRY {" << '\n';
                {
                    INDENTATION(INDENT);
                    if(!getter->isStatic()){
                        if(getter->implementingClass()->typeEntry()->isNativeIdBased()
                                && !getter->implementingClass()->typeEntry()->designatedInterface())
                            s << INDENT << "Q_UNUSED(__this)" << '\n';
                    }
                    if(!pps.isEmpty())
                        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                    if (!getter->isStatic()) {
                        if(!cls->typeEntry()->isDirectLink()){
                            if(cls->typeEntry()->isInterface() || cls->typeEntry()->designatedInterface() || cls->typeEntry()->isFunctional()){
                                s << INDENT;
                                if(getter->isConstant())
                                    s << "const ";
                                s << cls->fullQualifiedCppName() << " *__qt_this = ";
                                if(cls->typeEntry()->isNativeIdBased()){
                                    // the cast to T& already throws on null pointer
                                    s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                                }else{
                                    s << "QtJambiAPI::convertJavaInterfaceToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }
                            }else{
                                s << INDENT;
                                if(getter->isConstant())
                                    s << "const ";
                                s << cls->fullQualifiedCppName() << " *__qt_this = ";
                                if(cls->typeEntry()->isNativeIdBased()){
                                    // the cast to T& already throws on null pointer
                                    s << "&qtjambi_cast<" << cls->fullQualifiedCppName() << "&>(__jni_env, __this_nativeId);" << '\n';
                                }else if(cls->isQObject()){
                                    s << "QtJambiAPI::convertJavaObjectToQObject<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }else{
                                    s << "QtJambiAPI::convertJavaObjectToNative<" << cls->fullQualifiedCppName() << ">(__jni_env, __this);" << '\n';
                                }
                            }
                        }else{
                            s << INDENT << "Q_UNUSED(__this);" << '\n';
                        }
                        if(cls->typeEntry()->isDirectLink() || !cls->typeEntry()->isNativeIdBased())
                            s << INDENT << "QtJambiAPI::checkNullPointer(__jni_env, __qt_this);" << '\n';
                    }
                    if (getter->wasPublic()) {
                        writeFinalFunctionSetup(s, getter, "__qt_this", getter->ownerClass());

                        //const QString java_return_value = "__java_return_value";
                        QString qt_return_value;
                        if (getter->isStatic())
                            qt_return_value = java_field->enclosingClass()->qualifiedCppName() + "::";
                        else
                            qt_return_value = "__qt_this->";
                        qt_return_value += java_field->name();
                        writeQtToJava(s, getter->type(), qt_return_value, "__java_return_value", getter, nullptr, 0, Option(EnumAsInts | NoTmpVariable),
                                      "__jni_env", "__qtjambi_scope",
                                      !java_field->isStatic() && java_field->enclosingClass()->typeEntry()->isNativeIdBased() ? "__this_nativeId" : "");
                    }else{
                        s << INDENT << "__java_return_value = ";
                        const QString& name = getter->ownerClass()->typeEntry()->designatedInterface() ? getter->ownerClass()->extractInterface()->name() : cls->name();
                        if (getter->isStatic())
                            s << name << "_access::";
                        else{
                            if(getter->isConstant())
                                s << "static_cast<const " << name << "_access*>(__qt_this)->";
                            else
                                s << "static_cast<" << name << "_access*>(__qt_this)->";
                        }
                        s << getter->name() << marshalledArguments(getter)
                          << "(__jni_env";
                        if (!getter->isStatic()){
                            s << ", __this";
                            if(cls->typeEntry()->isNativeIdBased())
                                s << "_nativeId";
                        }
                        s << ");" << '\n';
                    }
                    if(!pps.isEmpty()){
                        s << "#else" << '\n';
                        if(!getter->isStatic())
                            s << INDENT << "Q_UNUSED(__this" << (cls->typeEntry()->isNativeIdBased() ? "_nativeId)" : ")") << '\n';
                        s << INDENT << "JavaException::raiseQNoImplementationException(__jni_env, \"The method has no implementation on this platform.\" QTJAMBI_STACKTRACEINFO );" << '\n';
                        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                    }
                }
                s << INDENT << "}QTJAMBI_CATCH(const JavaException& exn){" << '\n';
                s << INDENT << "    exn.raiseInJava(__jni_env);" << '\n';
                s << INDENT << "}QTJAMBI_TRY_END" << '\n';
                s << INDENT << "return __java_return_value;" << '\n';
            }
            if(lines.contains("__qtjambi_scope")){
                s << INDENT << "QtJambiScope __qtjambi_scope" << (getter->isStatic() ? "" : (cls->typeEntry()->isNativeIdBased() ? "(__this_nativeId)" : "(__jni_env, __this)" ) ) << ";" << '\n';
                if(!pps.isEmpty()){
                    s << INDENT << "Q_UNUSED(__qtjambi_scope)" << '\n';
                }
            }
            s << lines;
        }
        s << "}" << '\n' << '\n';
    }
}

void CppImplGenerator::writeDeleteAndOwnerFunction(QTextStream &s, const MetaClass *cls) {
    if(!cls->typeEntry()->isIterator() && hasDeleter(cls)){
        const MetaClass *clsWithPublicDestructor = lookupClassWithPublicDestructor(cls);
        {
            if (clsWithPublicDestructor) {
                QSet<const ComplexTypeEntry *> classes;
                const MetaClass *_cls = cls;
                while(_cls){
                    classes << (_cls->typeEntry()->designatedInterface() ? _cls->typeEntry()->designatedInterface() : _cls->typeEntry());
                    for(const MetaClass *ifc : _cls->interfaces()){
                        classes << (ifc->typeEntry()->designatedInterface() ? ifc->typeEntry()->designatedInterface() : ifc->typeEntry());
                    }
                    _cls = _cls->baseClass();
                }
                s << '\n' << "void __qt_delete_" << CppGenerator::toIdString(cls->qualifiedCppName()) << "(void *ptr, bool isShell)" << '\n' << "{" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "QTJAMBI_NATIVE_METHOD_CALL(\"qtjambi_deleter for " << cls->qualifiedCppName() << "\")" << '\n';
                    QString beginCodeInjections;
                    {
                        QTextStream s2(&beginCodeInjections);
                        writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Beginning, TS::DeleterFunction);
                    }
                    if(!beginCodeInjections.isEmpty()){
                        s << beginCodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                    }
                    s << INDENT << clsWithPublicDestructor->qualifiedCppName() << " *_ptr = reinterpret_cast<" << clsWithPublicDestructor->qualifiedCppName() << " *>(ptr);" << '\n';
                    QString position2CodeInjections;
                    {
                        QTextStream s2(&position2CodeInjections);
                        writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position2, TS::DeleterFunction);
                    }
                    if(!position2CodeInjections.isEmpty()){
                        s << position2CodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                    }
                    if(cls->generateShellClass()){
                        if(cls==clsWithPublicDestructor && !clsWithPublicDestructor->hasVirtualDestructor()){
                            s << INDENT << "if(isShell){" << '\n';
                            QString position3CodeInjections;
                            {
                                QTextStream s2(&position3CodeInjections);
                                writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position3, TS::DeleterFunction);
                            }
                            if(!position3CodeInjections.isEmpty()){
                                s << position3CodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                if(QStringView(position3CodeInjections).trimmed().endsWith(QStringView(u"else")))
                                    s << "    ";
                            }
                            s << INDENT << "    delete static_cast<" << shellClassName(clsWithPublicDestructor) << "*>(_ptr);" << '\n';
                            s << INDENT << "}else{" << '\n';
                            {
                                INDENTATION(INDENT);

                                QString destructorCodeInjections;
                                {
                                    QTextStream s2(&destructorCodeInjections);
                                    writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position1, TS::DeleterFunction);
                                }
                                if(!destructorCodeInjections.isEmpty()){
                                    s << destructorCodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                }
                                s << INDENT << "QtJambiAPI::registerNonShellDeletion(ptr);" << '\n';
                                QString position3CodeInjections;
                                {
                                    QTextStream s2(&position3CodeInjections);
                                    writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position3, TS::DeleterFunction);
                                }
                                if(!position3CodeInjections.isEmpty()){
                                    s << position3CodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                    if(QStringView(position3CodeInjections).trimmed().endsWith(QStringView(u"else")))
                                        s << "    ";
                                }
                                s << INDENT << "delete _ptr;" << '\n';
                            }
                            s << INDENT << "}" << '\n';
                        }else{
                            if(!cls->isQObject()){
                                s << INDENT << "if(!isShell){" << '\n';
                                {
                                    INDENTATION(INDENT);
                                    QString destructorCodeInjections;
                                    {
                                        QTextStream s2(&destructorCodeInjections);
                                        writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position1, TS::DeleterFunction);
                                    }
                                    if(!destructorCodeInjections.isEmpty()){
                                        s << destructorCodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                    }
                                    s << INDENT << "QtJambiAPI::registerNonShellDeletion(ptr);" << '\n';
                                }
                                s << INDENT << "}" << '\n';
                            }else{
                                s << INDENT << "Q_UNUSED(isShell)" << '\n';
                            }
                            QString position3CodeInjections;
                            {
                                QTextStream s2(&position3CodeInjections);
                                writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position3, TS::DeleterFunction);
                            }
                            if(!position3CodeInjections.isEmpty()){
                                s << position3CodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                if(QStringView(position3CodeInjections).trimmed().endsWith(QStringView(u"else")))
                                    s << "    ";
                            }
                            s << INDENT << "delete _ptr;" << '\n';
                        }
                    }else{
                        if(!cls->isQObject()){
                            s << INDENT << "if(!isShell){" << '\n';
                            {
                                INDENTATION(INDENT);
                                QString destructorCodeInjections;
                                {
                                    QTextStream s2(&destructorCodeInjections);
                                    writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position1, TS::DeleterFunction);
                                }
                                if(!destructorCodeInjections.isEmpty()){
                                    s << destructorCodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                                }
                                s << INDENT << "QtJambiAPI::registerNonShellDeletion(ptr);" << '\n';
                            }
                            s << INDENT << "}" << '\n';
                        }else{
                            s << INDENT << "Q_UNUSED(isShell)" << '\n';
                        }
                        QString position3CodeInjections;
                        {
                            QTextStream s2(&position3CodeInjections);
                            writeCodeInjections(s2, cls->typeEntry(), CodeSnip::Position3, TS::DeleterFunction);
                        }
                        if(!position3CodeInjections.isEmpty()){
                            s << position3CodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                            if(QStringView(position3CodeInjections).trimmed().endsWith(QStringView(u"else")))
                                s << "    ";
                        }
                        s << INDENT << "delete _ptr;" << '\n';
                    }
                    QString endCodeInjections;
                    {
                        QTextStream s2(&endCodeInjections);
                        writeCodeInjections(s2, cls->typeEntry(), CodeSnip::End, TS::DeleterFunction);
                    }
                    if(!endCodeInjections.isEmpty()){
                        s << endCodeInjections.replace("%this", "_ptr").replace("%class", cls->qualifiedCppName());
                    }
                }
            }
            s   << "}" << '\n';
        }
    }
    if (cls->typeEntry()->isThreadAffine()){
        const ComplexTypeEntry *entry = cls->typeEntry();
        QString ownerCode = entry->threadAffinity();
        if (!ownerCode.isEmpty() && ownerCode!=QLatin1String("main") && ownerCode!=QLatin1String("ui") && ownerCode!=QLatin1String("pixmap")) {
            s << '\n' << "const QObject* owner_function_" << CppGenerator::toIdString(cls->qualifiedCppName()) << "(const void *ptr)" << '\n'
              << "{" << '\n'
              << "    const " << cls->qualifiedCppName() << "* __qt_this = reinterpret_cast<const " << cls->qualifiedCppName() << " *>(ptr);" << '\n';
            if(ownerCode.contains("%1")){
                ownerCode = ownerCode.arg("__qt_this");
            }else if(ownerCode.contains("this->")){
                ownerCode = ownerCode.replace("this->", "__qt_this->");
            }else{
                ownerCode = "__qt_this->" + ownerCode;
            }
            s << "    return ";
            bool first = true;
            for(const QString& line : ownerCode.split(QStringLiteral(u"\n"))){
                if(first)
                    first = false;
                else
                    s << '\n';
                s << line;
            }
            s << ";" << '\n';
            s   << "}" << '\n';
        }
    }
    s << '\n';
}

void writeCodeBlock(QTextStream &s, const QString &code) {
    QStringList lines = code.split('\n');
    QString indent = "    ";
    for(const QString& str : lines) {
        if(str.startsWith("#")){
            s << str << '\n';
        }else{
            s << indent << str << '\n';
        }
    }
}

void CppImplGenerator::writeCustomStructors(QTextStream &s, const ComplexTypeEntry *entry) {
    if (!entry->preferredConversion())
        return ;

    CustomFunction customLegacyConstructor = entry->customConstructor(ComplexTypeEntry::LegacyCopyConstructor);
    CustomFunction customCopyConstructor = entry->customConstructor(ComplexTypeEntry::CopyConstructor);
    CustomFunction customMoveConstructor = entry->customConstructor(ComplexTypeEntry::MoveConstructor);
    CustomFunction customDefaultConstructor = entry->customConstructor(ComplexTypeEntry::DefaultConstructor);
    CustomFunction customDestructor = entry->customDestructor();

    if(!customDestructor.name.isEmpty()
            || !customCopyConstructor.name.isEmpty()
            || !customDefaultConstructor.name.isEmpty()
            || !customMoveConstructor.name.isEmpty()){
        s << "// emitting (writeCustomStructors)" << '\n';
    }
    if(!customCopyConstructor.name.isEmpty()){
        QString placement_name = customCopyConstructor.placement_name.isEmpty() ? QLatin1String("placement") : customCopyConstructor.placement_name;
        QString param_name = customCopyConstructor.param_name.isEmpty() ? QLatin1String("copy") : customCopyConstructor.param_name;
        s << "void custom_copy_constructor_" << CppGenerator::toIdString(entry->qualifiedCppName()) << "(const QtPrivate::QMetaTypeInterface *metaTypeInterface, void* " << placement_name << ", const void * __in_var)" << '\n'
          << "{" << '\n'
          << "    Q_UNUSED(metaTypeInterface)" << '\n'
          << "    Q_UNUSED(" << placement_name << ")" << '\n'
          << "    const " << entry->qualifiedCppName() << "* " << param_name << " = static_cast<const " << entry->qualifiedCppName() << "*>(__in_var);" << '\n'
          << "    Q_UNUSED(" << param_name << ")" << '\n';
        writeCodeBlock(s, customCopyConstructor.code());
        s << "}" << '\n' << '\n';
    }
    if(!customDefaultConstructor.name.isEmpty()){
        QString placement_name = customDefaultConstructor.placement_name.isEmpty() ? QLatin1String("placement") : customDefaultConstructor.placement_name;
        s << "void custom_default_constructor_" << CppGenerator::toIdString(entry->qualifiedCppName()) << "(const QtPrivate::QMetaTypeInterface *metaTypeInterface, void* " << placement_name << ")" << '\n'
          << "{" << '\n'
          << "    Q_UNUSED(metaTypeInterface)" << '\n'
          << "    Q_UNUSED(" << placement_name << ")" << '\n';
        writeCodeBlock(s, customDefaultConstructor.code());
        s << "}" << '\n' << '\n';
    }
    if(!customMoveConstructor.name.isEmpty()){
        QString placement_name = customMoveConstructor.placement_name.isEmpty() ? QLatin1String("placement") : customMoveConstructor.placement_name;
        QString param_name = customMoveConstructor.param_name.isEmpty() ? QLatin1String("copy") : customMoveConstructor.param_name;
        s << "void custom_move_constructor_" << CppGenerator::toIdString(entry->qualifiedCppName()) << "(const QtPrivate::QMetaTypeInterface * metaTypeInterface, void* " << placement_name << ", void * __in_var)" << '\n'
          << "{" << '\n'
          << "    Q_UNUSED(metaTypeInterface)" << '\n'
          << "    Q_UNUSED(" << placement_name << ")" << '\n'
          << "    " << entry->qualifiedCppName() << "* " << param_name << " = static_cast<" << entry->qualifiedCppName() << "*>(__in_var);" << '\n'
          << "    Q_UNUSED(" << param_name << ")" << '\n';
        writeCodeBlock(s, customMoveConstructor.code());
        s << "}" << '\n';
    }
    if (!customDestructor.name.isEmpty()) {
        s << "void custom_destructor_" << CppGenerator::toIdString(entry->qualifiedCppName()) << "(" << '\n';
        s << "                                                   const QtPrivate::QMetaTypeInterface * metaTypeInterface, " << '\n';
        s << "                                                   void * __in_var)" << '\n'
          << "{" << '\n';
            s << "    Q_UNUSED(metaTypeInterface)" << '\n';
        s << "    " << entry->qualifiedCppName() << "* " << customDestructor.param_name << " = static_cast<" << entry->qualifiedCppName() << "*>(__in_var);" << '\n'
          << "    Q_UNUSED(" << customDestructor.param_name << ")" << '\n';
        writeCodeBlock(s, customDestructor.code());
        s << "}" << '\n' << '\n';
    }
}

bool CppImplGenerator::writeConversionRule(QTextStream &s,
        TS::Language target_language,
        const MetaFunction *java_function,
        const MetaFunctional *java_functional,
        int argument_index,
        const QString &qt_name,
        const QString &java_name,
        Option option,
        const QString& __jni_env,
        const QString& qtjambi_scope) {
    Q_UNUSED(option)
    if (argument_index < 0 || (!java_function && !java_functional))
        return false;

    QString replacedType;
    QString replacedJavaType;
    QString replacedJniType;
    const MetaType *java_type{nullptr};
    const MetaArgumentList& arguments = java_function ? java_function->arguments() : java_functional->arguments();
    if(argument_index==0){
        if(java_function){
            java_type = java_function->type();
        }else{
            java_type = java_functional->type();
        }
    }else{
        for(MetaArgument* arg : arguments){
            if(arg->argumentIndex()==argument_index-1){
                java_type = arg->type();
                break;
            }
        }
        if(!java_type)
            return false;
    }

    const MetaArgument* argumentTypeArrayLength = nullptr;
    QString argumentTypeArrayExpression;
    bool useArgumentAsArray = false;
    bool useArgumentAsBuffer = false;
    bool useArgumentAsString = false;
    bool useArgumentAsSlotContext = false;
    bool argumentTypeString = false;
    bool argumentTypeArrayDeref = false;
    bool insertUtilArgument = false;
    int argumentTypeArrayMinLength = -1;
    int argumentTypeArrayMaxLength = -1;
    if(java_function){
        useArgumentAsBuffer = java_function->useArgumentAsBuffer(argument_index);
        useArgumentAsString = !useArgumentAsBuffer && java_function->useArgumentAsString(argument_index);
        useArgumentAsArray = !useArgumentAsBuffer && java_function->useArgumentAsArray(argument_index);
        useArgumentAsSlotContext = java_function->useArgumentAsSlotContext(argument_index);
        if(useArgumentAsArray || useArgumentAsBuffer){
            argumentTypeArrayDeref = java_function->useArgumentAsDerefPointer(argument_index);
            int utilArgumentIndex = java_function->utilArgumentIndex(argument_index);
            if(utilArgumentIndex>0){
                for(const MetaArgument *argument : arguments) {
                    if(argument->argumentIndex()+1==utilArgumentIndex){
                        argumentTypeArrayLength = argument;
                    }
                }
            }
            if(argumentTypeArrayLength){
                insertUtilArgument = java_function->insertUtilArgument(argument_index);
            }else{
                argumentTypeArrayMinLength = java_function->arrayOrBufferLengthMinValue(argument_index);
                argumentTypeArrayMaxLength = java_function->arrayOrBufferLengthMaxValue(argument_index);
                if(argumentTypeArrayMinLength<0){
                    argumentTypeArrayExpression = java_function->arrayOrBufferLengthExpression(argument_index);
                }
            }
        }else if(!useArgumentAsString){
            replacedType = java_function->typeReplaced(argument_index, &replacedJavaType, &replacedJniType);
        }
    }else{
        useArgumentAsBuffer = java_functional->useArgumentAsBuffer(argument_index);
        useArgumentAsString = !useArgumentAsBuffer && java_functional->useArgumentAsString(argument_index);
        useArgumentAsArray = !useArgumentAsBuffer && java_functional->useArgumentAsArray(argument_index);
        useArgumentAsString = !useArgumentAsBuffer && java_functional->useArgumentAsString(argument_index);
        useArgumentAsSlotContext = java_functional->useArgumentAsSlotContext(argument_index);
        if(useArgumentAsBuffer || useArgumentAsArray){
            argumentTypeArrayDeref = java_functional->useArgumentAsDerefPointer(argument_index);
            int utilArgumentIndex = java_functional->utilArgumentIndex(argument_index);
            if(utilArgumentIndex>0){
                for(const MetaArgument *argument : arguments) {
                    if(argument->argumentIndex()+1==utilArgumentIndex){
                        argumentTypeArrayLength = argument;
                    }
                }
            }
            if(argumentTypeArrayLength){
                insertUtilArgument = java_functional->insertUtilArgument(argument_index);
            }else{
                argumentTypeArrayMinLength = java_functional->arrayOrBufferLengthMinValue(argument_index);
                argumentTypeArrayMaxLength = java_functional->arrayOrBufferLengthMaxValue(argument_index);
                if(argumentTypeArrayMinLength<0){
                    argumentTypeArrayExpression = java_functional->arrayOrBufferLengthExpression(argument_index);
                }
            }
        }else if(!useArgumentAsString){
            replacedType = java_functional->typeReplaced(argument_index, &replacedJavaType, &replacedJniType);
        }
    }
    Q_UNUSED(argumentTypeArrayMaxLength)

    QString conversion_rule;
    if(!argumentTypeArrayLength && argumentTypeArrayMinLength<0){
        if(java_function){
            conversion_rule = java_function->conversionRule(target_language, argument_index);
        }else{
            conversion_rule = java_functional->conversionRule(target_language, argument_index);
        }
    }
    if(java_type
            && conversion_rule.isEmpty()
            && java_type->isConstant()
            && java_type->indirections().size()==1
            && java_type->typeEntry()->targetLangName()=="byte"
            && (replacedType=="java.lang.String" || replacedJavaType=="java.lang.String")){
        argumentTypeString = true;
    }

    if (!conversion_rule.isEmpty() || useArgumentAsString || useArgumentAsArray || useArgumentAsBuffer || argumentTypeString || useArgumentAsSlotContext) {
        QScopedPointer<Indentation> indentationPointer;
        bool needLambda = false;
        if(!useArgumentAsBuffer && !argumentTypeString && !useArgumentAsString){
            if((option & DirectReturn) == DirectReturn){
                needLambda = true;
            //}else if((option & NoTmpVariable) == NoTmpVariable){
            //    needLambda = true;
            }
        }

        QString _qt_name = qt_name;
        if(((option & OptionalScope) == OptionalScope) && target_language==TS::NativeCode && argument_index>0){
            _qt_name = qt_name + "_tmp";
        }

        QString out_name = _qt_name;
        QString in_name = java_name;
        QString tmp_out_name = _qt_name;
        QString tmp_in_name = java_name;
        QString lambdaOutType;
        if ((argument_index == 0 && target_language == TS::NativeCode)
                || (argument_index != 0 && target_language == TS::ShellCode)) {
            tmp_out_name = java_name;
            tmp_in_name = _qt_name;
            out_name = java_name;
            in_name = _qt_name;
            if(!replacedJniType.isEmpty())
                lambdaOutType = replacedJniType;
            else if(!replacedJavaType.isEmpty())
                lambdaOutType = jniName(replacedJavaType);
            else if(!replacedType.isEmpty())
                lambdaOutType = jniName(replacedType);
            else
                lambdaOutType = jniName(java_type, option);
        } else {
            tmp_out_name = _qt_name;
            tmp_in_name = java_name;
            out_name = _qt_name;
            in_name = java_name;
            if(java_type){
                QTextStream _s(&lambdaOutType);
                writeTypeInfo(_s, java_type, option);
            }
        }
        if(!useArgumentAsBuffer && !argumentTypeString && !useArgumentAsString){
            if(out_name.isEmpty()){
               needLambda = true;
            }
        }

        if(needLambda && java_type){
            tmp_out_name = "_lambda_out";
        }

        QString convertCode;
        {
            INDENTATIONRESET(INDENT);
            QTextStream s(&convertCode);
            if (!conversion_rule.isEmpty()){
                conversion_rule  = conversion_rule
                                    .replace("%out", tmp_out_name)
                                    .replace("%in", tmp_in_name)
                                    .replace("%env", __jni_env)
                                    .replace("%scope", (option & OptionalScope) == OptionalScope ? "*"+qtjambi_scope : qtjambi_scope);

                if(target_language == TS::ShellCode)
                    conversion_rule  = conversion_rule.replace("%this", "this");
                else
                    conversion_rule  = conversion_rule.replace("%this", "__qt_this");

                if(java_function && java_function->implementingClass()){
                    conversion_rule  = conversion_rule.replace("%class", java_function->implementingClass()->qualifiedCppName());
                    conversion_rule = conversion_rule.replace("%shellclass", shellClassName(java_function->implementingClass()));
                    conversion_rule = conversion_rule.replace("%oshellclass", oshellClassName(java_function->implementingClass()));
                    conversion_rule = conversion_rule.replace("%mshellclass", mshellClassName(java_function->implementingClass()));

                }

                for (int i = 0; i < arguments.size(); ++i) {
                    conversion_rule = conversion_rule.replace("%" + QString::number(i + 1),
                                      arguments.at(i)->indexedName());
                }
                conversion_rule  = conversion_rule.replace("%\"\"", "%");
                QStringList lines = conversion_rule.split(QStringLiteral(u"\n"));
                while(!lines.isEmpty()){
                    if(lines.last().trimmed().isEmpty()){
                        lines.takeLast();
                    }else{
                        break;
                    }
                }
                while(!lines.isEmpty()){
                    if(lines.first().trimmed().isEmpty()){
                        lines.takeFirst();
                    }else{
                        break;
                    }
                }

                int sp = -1;
                QString spaces;
                if(!lines.isEmpty() && !needLambda && !java_type)
                    s << '\n';
                for(QString line : std::as_const(lines)) {
                    if(sp<0 && line.trimmed().isEmpty()){
                        continue;
                    }
                    if(sp<0 && !QString(line).trimmed().isEmpty()){
                        for(sp=0; sp<line.length(); ++sp){
                            if(line[sp]!=QLatin1Char(' ')){
                                break;
                            }
                        }
                        if(sp==0){
                            sp = 0;
                            for(; sp<lines[0].length(); ++sp){
                                if(lines[0][sp]!=QLatin1Char('\t')){
                                    break;
                                }
                            }
                            spaces.fill(QLatin1Char('\t'), sp);
                        }else{
                            spaces.fill(QLatin1Char(' '), sp);
                        }
                    }
                    if(line.startsWith(spaces))
                        line = line.mid(sp);
                    if(!line.startsWith(QLatin1Char('#')))
                        s << INDENT;
                    s << line << '\n';
                }
                if(((option & OptionalScope) == OptionalScope) && target_language==TS::NativeCode && argument_index>0){
                    const ComplexTypeEntry *complexType = dynamic_cast<const ImplementorTypeEntry *>(java_type->typeEntry());
                    if(java_type->indirections().isEmpty()
                            && (java_type->getReferenceType()==MetaType::Reference
                                || (complexType && (complexType->isObject() || complexType->isInterface()) && !complexType->hasPublicDefaultAssignment())
                                )){
                        if(argument_index==0){
                            s << INDENT << "if(" << qt_name << "){" << '\n';
                            {
                                INDENTATION(INDENT);
                                if(java_type->isConstant()){
                                    s << INDENT << "*reinterpret_cast<";
                                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                    s << "*(" << qt_name << ") = const_cast<";
                                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                    s << "*>(&" << _qt_name << ");" << '\n';
                                }else{
                                    s << INDENT << "*reinterpret_cast<";
                                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                    s << "*(" << qt_name << ") = &" << _qt_name << ";" << '\n';
                                }
                            }
                            s << INDENT << "}else{" << '\n';
                            {
                                INDENTATION(INDENT);
                                if(java_type->isConstant()){
                                    s << INDENT << qt_name << " = const_cast<";
                                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                    s << "*>(&" << _qt_name << ");" << '\n';
                                }else{
                                    s << INDENT << qt_name << " = &" << _qt_name << ";" << '\n';
                                }
                            }
                            s << INDENT << "}" << '\n';
                        }else{
                            if(java_type->isConstant()){
                                s << INDENT << qt_name << " = const_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "*>(&" << _qt_name << ");" << '\n';
                            }else{
                                s << INDENT << qt_name << " = &" << _qt_name << ";" << '\n';
                            }
                        }
                    }else{
                        s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                        s << INDENT << "    ";
                        if(java_type->indirections().isEmpty()){
                            writeTypeInfo(s, java_type, Option(SkipName | ExcludeReference));
                            s << "* _" << qt_name << " = new ";
                            writeTypeInfo(s, java_type, Option(SkipName | ExcludeReference));
                            s << ";" << '\n';
                        }else{
                            s << "void** _" << qt_name << " = new void*;" << '\n';
                        }
                        s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                        s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                        s << INDENT << "}" << '\n';
                        s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                        s << INDENT << "*reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ExcludeReference));
                        s << "*>(" << qt_name << ") = " << _qt_name << ";" << '\n';
                    }
                }
            }else if(useArgumentAsArray && java_type){
                //if(!argumentTypeArrayLength && argumentTypeArrayMinLength<0 && argumentTypeArrayExpression.isEmpty())
                //    ReportHandler::warning(QString("ArrayLength expected at argument %1 of %2").arg(QString::number(argument_index), java_function ? (java_function->declaringClass() ? java_function->declaringClass()->qualifiedCppName()+"::" : QString()) + java_function->minimalSignature() : java_functional->name()));
                QScopedPointer<MetaType> _java_type(java_type->copy());
                _java_type->setConstant(false);
                _java_type->setReferenceType(MetaType::NoReference);
                //if(argumentTypeArrayDeref)
                {
                    QList<bool> indirections = _java_type->indirections();
                    if(!indirections.isEmpty()){
                        indirections.takeLast();
                        _java_type->setIndirections(indirections);
                    }
                }
                MetaBuilder::decideUsagePattern(_java_type.get());
                if((argument_index==0 && target_language==TS::ShellCode)
                    || (argument_index>0 && target_language==TS::NativeCode)){
                    if(_java_type->typeEntry()->isPrimitive() || _java_type->isQChar()){
                        QString arrayPointerType = _java_type->typeEntry()->targetLangName();
                        arrayPointerType[0] = arrayPointerType[0].toUpper();
                        if(insertUtilArgument || qtjambi_scope.isEmpty()){
                            s << INDENT << "J";
                            if(java_type->isConstant()){
                                s << "Const";
                            }
                            s << arrayPointerType << "ArrayPointer " << out_name << "_buffer(" << __jni_env << ", " << in_name << ");" << '\n';
                            if(insertUtilArgument){
                                s << INDENT;
                                if(target_language==TS::NativeCode){
                                    writeTypeInfo(s, java_type, option);
                                }
                                s << qt_name << " = " << out_name << "_buffer;" << '\n'
                                  << INDENT << "if(" << qt_name << "){" << '\n';
                                if(argumentTypeArrayLength){
                                    s << INDENT << "    if(" << argumentTypeArrayLength->indexedName() << "<0)" << '\n'
                                      << INDENT << "        " << argumentTypeArrayLength->indexedName() << " = decltype(" << argumentTypeArrayLength->indexedName() << ")(" << out_name << "_buffer.size());" << '\n';
                                }
                                s << INDENT << "    if(__qt_offset_of_" << in_name << ">0)" << '\n'
                                  << INDENT << "        " << qt_name << " += __qt_offset_of_" << in_name << ";" << '\n'
                                  << INDENT << "    if(" << out_name << "_buffer.size() - __qt_offset_of_" << in_name << " < ";
                                if(argumentTypeArrayLength){
                                    s << argumentTypeArrayLength->indexedName();
                                }else if(argumentTypeArrayMinLength>0){
                                    s << QString::number(argumentTypeArrayMinLength);
                                }else if(!argumentTypeArrayExpression.isEmpty()){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                    for(const MetaArgument* arg : arguments){
                                        argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                    }
                                    s << argumentTypeArrayExpression;
                                }else{
                                    s << "INT_MAX";
                                }
                                s << ")" << '\n'
                                  << INDENT << "        JavaException::raiseIndexOutOfBoundsException(" << __jni_env << ", \"Given offset and length exceed actual array length.\" QTJAMBI_STACKTRACEINFO );" << '\n'
                                  << INDENT << "}else{" << '\n'
                                  << INDENT << "    " << argumentTypeArrayLength->indexedName() << " = 0;" << '\n'
                                  << INDENT << "}" << '\n';
                            }
                        }else{
                            if((option & OptionalScope) == OptionalScope && qt_name!=out_name)
                                s << INDENT << "if(!" << qtjambi_scope << ")" << '\n' << INDENT << "    return false;" << '\n';
                            if(argumentTypeArrayLength
                                && (
                                    (java_function && java_function->argumentRemoved(argumentTypeArrayLength->argumentIndex()+1)==ArgumentRemove_Remove)
                                    || (java_functional && java_functional->argumentRemoved(argumentTypeArrayLength->argumentIndex()+1)==ArgumentRemove_Remove)
                                    )){
                                s << INDENT;
                                writeTypeInfo(s, argumentTypeArrayLength->type(), option);
                                s << argumentTypeArrayLength->indexedName() << "{0};" << '\n';
                            }
                            s << INDENT;
                            if(qt_name==out_name){
                                if(target_language==TS::NativeCode)
                                    writeTypeInfo(s, java_type, option);
                                s << out_name;
                            }else{
                                if((option & OptionalScope) == OptionalScope){
                                    s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                                    s << INDENT << "    void** _" << qt_name << " = new void*;" << '\n';
                                    s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                                    s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                                    s << INDENT << "}" << '\n';
                                    s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                                    s << INDENT << "*reinterpret_cast<void**>(" << qt_name << ")";
                                }else
                                    s << qt_name;
                            }
                            bool noLength = false;
                            s << " = qtjambi_cast<";
                            if(!argumentTypeArrayLength){
                                if(argumentTypeArrayMinLength>0){
                                    auto indirections = java_type->indirections();
                                    indirections.takeFirst();
                                    std::unique_ptr<MetaType> copy{java_type->copy()};
                                    copy->setIndirections(indirections);
                                    writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                    s << "[" << QString::number(argumentTypeArrayMinLength) << "]";
                                    noLength = true;
                                }else if(!argumentTypeArrayExpression.isEmpty()){
                                    uint argumentTypeArrayLength = argumentTypeArrayExpression.toUInt(&noLength);
                                    if(noLength && argumentTypeArrayLength>0){
                                        auto indirections = java_type->indirections();
                                        indirections.takeFirst();
                                        std::unique_ptr<MetaType> copy{java_type->copy()};
                                        copy->setIndirections(indirections);
                                        writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                        s << "[" << QString::number(argumentTypeArrayLength) << "]";
                                    }else noLength = false;
                                }else{
                                    if( (java_function && java_function->nullPointersDisabled(nullptr, argument_index))
                                        || (java_functional && java_functional->nullPointersDisabled(argument_index)) ){
                                        auto indirections = java_type->indirections();
                                        indirections.takeFirst();
                                        std::unique_ptr<MetaType> copy{java_type->copy()};
                                        copy->setIndirections(indirections);
                                        writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                        s << "[1]";
                                        noLength = true;
                                    }
                                }
                            }
                            if(!noLength){
                                writeTypeInfo(s, java_type, Option(option | SkipName));
                            }
                            s << ">(" << __jni_env << ", ";
                            if((option & OptionalScope) == OptionalScope)
                                s << "*";
                            s << qtjambi_scope << ", " << (argumentTypeArrayDeref ? "*" : "") << in_name;
                            if(!noLength){
                                if(argumentTypeArrayLength){
                                    s << ", " << argumentTypeArrayLength->indexedName();
                                }else if(argumentTypeArrayMinLength>0){
                                    s << ", " << QString::number(argumentTypeArrayMinLength);
                                }else if(!argumentTypeArrayExpression.isEmpty()){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                    for(const MetaArgument* arg : arguments){
                                        argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                    }
                                    bool ok = false;
                                    uint argumentTypeArrayLength = argumentTypeArrayExpression.toUInt(&ok);
                                    if(!ok || argumentTypeArrayLength>0)
                                        s << ", " << argumentTypeArrayExpression;
                                }
                            }
                            s << ");" << '\n';
                        }
                    }else{
                        if(insertUtilArgument || qtjambi_scope.isEmpty()){
                            if(java_type->isConstant()){
                                s << INDENT << "JConstObjectArrayPointer<";
                            }else{
                                s << INDENT << "JObjectArrayPointer<";
                            }
                            writeTypeInfo(s, _java_type.get(), option);
                            s << "> " << out_name <<  "_buffer(" << __jni_env << ", " << in_name << "," << '\n';
                            {
                                INDENTATION(INDENT);
                                {
                                    INDENTATION(INDENT);
                                    {
                                        INDENTATION(INDENT);
                                        QString text;
                                        {
                                            QTextStream s(&text);
                                            INDENTATION(INDENT);
                                            writeJavaToQt(s, _java_type.get(), "p", "o", nullptr, nullptr, 0, Option((option | NoTmpVariable) & ~UseNativeIds), "env", qtjambi_scope);
                                        }
                                        s << INDENT << "[";
                                        if(!qtjambi_scope.isEmpty() && text.contains(qtjambi_scope))
                                            s << qtjambi_scope;
                                        s << "](";
                                        writeTypeInfo(s, _java_type.get(), option);
                                        s << "& p,JNIEnv * env, jobject o){" << '\n'
                                          << text
                                          << INDENT << "}";
                                    }
                                }
                            }
                            if(!java_type->isConstant()){
                                s << "," << '\n';
                                {
                                    INDENTATION(INDENT);
                                    {
                                        INDENTATION(INDENT);
                                        {
                                            INDENTATION(INDENT);
                                            QString text;
                                            {
                                                QTextStream s(&text);
                                                INDENTATION(INDENT);
                                                writeQtToJava(s, _java_type.get(), "p", "o", nullptr, nullptr, 0, Option(option | DirectReturn), "env", qtjambi_scope);
                                            }
                                            s << INDENT << "[";
                                            if(!qtjambi_scope.isEmpty() && text.contains(qtjambi_scope))
                                                s << qtjambi_scope;
                                            s << "](JNIEnv * env, ";
                                            writeTypeInfo(s, _java_type.get(), Option(option | ExcludeConst));
                                            s << " const& p) -> jobject {" << '\n';
                                            s << INDENT << "}";
                                        }
                                    }
                                }
                            }
                            s << ");" << '\n';
                            if(insertUtilArgument){
                                s << INDENT;
                                if(target_language==TS::NativeCode){
                                    writeTypeInfo(s, java_type, option);
                                }
                                s << qt_name << " = " << out_name << "_buffer;" << '\n'
                                  << INDENT << "if(" << qt_name << "){" << '\n';
                                if(argumentTypeArrayLength){
                                    s << INDENT << "    if(" << argumentTypeArrayLength->indexedName() << "<0)" << '\n'
                                      << INDENT << "        " << argumentTypeArrayLength->indexedName() << " = decltype(" << argumentTypeArrayLength->indexedName() << ")(" << out_name << "_buffer.size());" << '\n';
                                }
                                s << INDENT << "    if(__qt_offset_of_" << in_name << ">0)" << '\n'
                                  << INDENT << "        " << qt_name << " += __qt_offset_of_" << in_name << ";" << '\n'
                                  << INDENT << "    if(" << out_name << "_buffer.size() - __qt_offset_of_" << in_name << " < ";
                                if(argumentTypeArrayLength){
                                    s << argumentTypeArrayLength->indexedName();
                                }else if(argumentTypeArrayMinLength>0){
                                    s << QString::number(argumentTypeArrayMinLength);
                                }else if(!argumentTypeArrayExpression.isEmpty()){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                    for(const MetaArgument* arg : arguments){
                                        argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                    }
                                    s << argumentTypeArrayExpression;
                                }else{
                                    s << "INT_MAX";
                                }
                                s << ")" << '\n'
                                  << INDENT << "        JavaException::raiseIndexOutOfBoundsException(" << __jni_env << ", \"Given offset and length exceed actual array length.\" QTJAMBI_STACKTRACEINFO );" << '\n'
                                  << INDENT << "}else{" << '\n'
                                  << INDENT << "    " << argumentTypeArrayLength->indexedName() << " = 0;" << '\n'
                                  << INDENT << "}" << '\n';
                            }
                        }else{
                            if((option & OptionalScope) == OptionalScope && qt_name!=out_name)
                                s << INDENT << "if(!" << qtjambi_scope << ")" << '\n' << INDENT << "    return false;" << '\n';
                            if(argumentTypeArrayLength
                                && (
                                    (java_function && java_function->argumentRemoved(argumentTypeArrayLength->argumentIndex()+1)==ArgumentRemove_Remove)
                                    || (java_functional && java_functional->argumentRemoved(argumentTypeArrayLength->argumentIndex()+1)==ArgumentRemove_Remove)
                                    )){
                                s << INDENT;
                                writeTypeInfo(s, argumentTypeArrayLength->type(), option);
                                s << argumentTypeArrayLength->indexedName() << "{0};" << '\n';
                            }
                            s << INDENT;
                            if(qt_name==out_name){
                                if(target_language==TS::NativeCode)
                                    writeTypeInfo(s, java_type, option);
                                s << out_name;
                            }else{
                                if((option & OptionalScope) == OptionalScope){
                                    s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                                    s << INDENT << "    void** _" << qt_name << " = new void*;" << '\n';
                                    s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                                    s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                                    s << INDENT << "}" << '\n';
                                    s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                                    s << INDENT << "*reinterpret_cast<void**>(" << qt_name << ")";
                                }else
                                    s << qt_name;
                            }
                            s << " = ";
                            bool noLength = false;
                            if(java_type->instantiations().isEmpty() && java_type->getReferenceType()==MetaType::Reference && !java_type->isConstant()){
                                s << "*qtjambi_cast<";
                                writeTypeInfo(s, java_type, Option(option | ExcludeReference | SkipName));
                                s << "*";
                            }else{
                                if(!argumentTypeArrayLength){
                                    if(argumentTypeArrayMinLength>0){
                                        auto indirections = java_type->indirections();
                                        indirections.takeFirst();
                                        std::unique_ptr<MetaType> copy{java_type->copy()};
                                        copy->setIndirections(indirections);
                                        s << "qtjambi_cast<";
                                        writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                        s << "[" << QString::number(argumentTypeArrayMinLength) << "]";
                                        noLength = true;
                                    }else if(!argumentTypeArrayExpression.isEmpty()){
                                        uint argumentTypeArrayLength = argumentTypeArrayExpression.toUInt(&noLength);
                                        if(noLength && argumentTypeArrayLength>0){
                                            auto indirections = java_type->indirections();
                                            indirections.takeFirst();
                                            std::unique_ptr<MetaType> copy{java_type->copy()};
                                            copy->setIndirections(indirections);
                                            s << "qtjambi_cast<";
                                            writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                            s << "[" << QString::number(argumentTypeArrayLength) << "]";
                                        }else noLength = false;
                                    }else{
                                        if( (java_function && java_function->nullPointersDisabled(nullptr, argument_index))
                                            || (java_functional && java_functional->nullPointersDisabled(argument_index)) ){
                                            auto indirections = java_type->indirections();
                                            indirections.takeFirst();
                                            std::unique_ptr<MetaType> copy{java_type->copy()};
                                            copy->setIndirections(indirections);
                                            s << "qtjambi_cast<";
                                            writeTypeInfo(s, copy.get(), Option(option | SkipName));
                                            s << "[1]";
                                            noLength = true;
                                        }
                                    }
                                }
                                if(!noLength){
                                    s << "qtjambi_cast<";
                                    writeTypeInfo(s, java_type, Option(option | SkipName));
                                }
                            }
                            s << ">(" << __jni_env << ", ";
                            if((option & OptionalScope) == OptionalScope)
                                    s << "*";
                            s << qtjambi_scope << ", " << (argumentTypeArrayDeref ? "*" : "") << in_name;
                            if(!noLength){
                                if(argumentTypeArrayLength){
                                    s << ", " << argumentTypeArrayLength->indexedName();
                                }else if(argumentTypeArrayMinLength>0){
                                    s << ", " << QString::number(argumentTypeArrayMinLength);
                                }else if(!argumentTypeArrayExpression.isEmpty()){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                    for(const MetaArgument* arg : arguments){
                                        argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                    }
                                    bool ok = false;
                                    uint argumentTypeArrayLength = argumentTypeArrayExpression.toUInt(&ok);
                                    if(!ok || argumentTypeArrayLength>0)
                                        s << ", " << argumentTypeArrayExpression;
                                }
                            }
                            s << ");" << '\n';
                        }
                    }
                    if(qtjambi_scope.isEmpty() && argumentTypeArrayLength){
                            s << INDENT << (argumentTypeArrayDeref ? "*" : "") << argumentTypeArrayLength->indexedName() << " = " << out_name << ".size();" << '\n';
                    }
                }else{
                    if(_java_type->typeEntry()->isPrimitive() || _java_type->isQChar()){
                        QString pointerConverterType;
                        if(_java_type->typeEntry()->targetLangName()=="int"){
                            pointerConverterType = "Int32";
                        }else if(_java_type->typeEntry()->targetLangName()=="short"){
                            pointerConverterType = "Int16";
                        }else if(_java_type->typeEntry()->targetLangName()=="byte"){
                            if(_java_type->typeEntry()->qualifiedCppName()=="char")
                                pointerConverterType = "Char";
                            else
                                pointerConverterType = "Int8";
                        }else if(_java_type->typeEntry()->targetLangName()=="long"){
                            pointerConverterType = "Int64";
                        }else if(_java_type->typeEntry()->targetLangName()=="double"){
                            pointerConverterType = "Double";
                        }else if(_java_type->typeEntry()->targetLangName()=="float"){
                            pointerConverterType = "Float";
                        }else if(_java_type->typeEntry()->targetLangName()=="boolean"){
                            pointerConverterType = "Bool";
                        }else if(_java_type->typeEntry()->targetLangName()=="char"){
                            pointerConverterType = "WChar";
                        }
                        if(insertUtilArgument || qtjambi_scope.isEmpty()){
                            s << INDENT;
                            if(java_type->isConstant())
                                s << "Const";
                            s << INDENT << pointerConverterType << "PointerArray " << out_name << "_array(" << __jni_env << ", " << in_name << ", ";
                            if(argumentTypeArrayLength){
                                s << (argumentTypeArrayDeref ? "jsize(*" : "jsize(") << argumentTypeArrayLength->indexedName() << ")";
                            }else if(argumentTypeArrayMinLength>0){
                                s << QString::number(argumentTypeArrayMinLength);
                            }else if(!argumentTypeArrayExpression.isEmpty()){
                                argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                for(const MetaArgument* arg : arguments){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                }
                                s << argumentTypeArrayExpression;
                            }else{
                                s << "1";
                            }
                            s << ");" << '\n';
                            s << INDENT;
                            if((option & NoTmpVariable) != NoTmpVariable)
                                s << _java_type->typeEntry()->jniName() << "Array ";
                            s << tmp_out_name << " = " << out_name << "_array;" << '\n';
                            if(insertUtilArgument){
                                QString javaType;
                                QString jniType;
                                QString typeReplaced = java_function ? java_function->typeReplaced(argumentTypeArrayLength->argumentIndex() + 1, &javaType, &jniType)
                                                                     : java_functional->typeReplaced(argumentTypeArrayLength->argumentIndex() + 1, &javaType, &jniType);
                                if(!jniType.isEmpty())
                                    s << INDENT << jniType;
                                if(!javaType.isEmpty())
                                    s << INDENT << jniName(javaType);
                                else if(!typeReplaced.isEmpty())
                                    s << INDENT << jniName(annotationFreeTypeName(typeReplaced));
                                else
                                    s << INDENT << jniName(argumentTypeArrayLength->type(), NoOption);
                                s << " __qt_offset_of_" << in_name << "{0};" << '\n';
                            }
                        }else{
                            //if((option & OptionalScope) == OptionalScope)
                            //    s << INDENT << "if(!" << qtjambi_scope << ")" << '\n' << INDENT << "    return false;" << '\n';
                            s << INDENT;
                            if((option & NoTmpVariable) != NoTmpVariable)
                                s << _java_type->typeEntry()->jniName() << "Array ";
                            s  << tmp_out_name << " = qtjambi_cast<" << _java_type->typeEntry()->jniName() << "Array>(" << __jni_env << ", ";
                            if(!_java_type->isConstant()){
                                if((option & OptionalScope) == OptionalScope)
                                    s << "*";
                                s << qtjambi_scope << ", ";
                            }
                            s << (argumentTypeArrayDeref ? "*" : "") << in_name << ", ";
                            if(argumentTypeArrayLength){
                                s << argumentTypeArrayLength->indexedName();
                            }else if(argumentTypeArrayMinLength>0){
                                s << QString::number(argumentTypeArrayMinLength);
                            }else if(!argumentTypeArrayExpression.isEmpty()){
                                argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                for(const MetaArgument* arg : arguments){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                }
                                s << argumentTypeArrayExpression;
                            }else{
                                s << "1";
                            }
                            s << ");" << '\n';
                        }
                        lambdaOutType = _java_type->typeEntry()->jniName() + QLatin1String("Array");
                    }else{
                        if(insertUtilArgument || qtjambi_scope.isEmpty()){
                            s << INDENT << "ObjectPointerArray<false," << (java_type->isConstant() ? "true, " : "false, ");
                            writeTypeInfo(s, _java_type.get(), Option(SkipName | option));
                            s << ">" << out_name << "_array(" << __jni_env << ", " << in_name << ", ";
                            if(argumentTypeArrayLength){
                                s << (argumentTypeArrayDeref ? "jsize(*" : "jsize(") << argumentTypeArrayLength->indexedName() << ")";
                            }else if(argumentTypeArrayMinLength>0){
                                s << QString::number(argumentTypeArrayMinLength);
                            }else if(!argumentTypeArrayExpression.isEmpty()){
                                argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                for(const MetaArgument* arg : arguments){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                }
                                s << argumentTypeArrayExpression;
                            }else{
                                s << "1";
                            }
                            s << ", " << '\n';
                            {
                                INDENTATION(INDENT);
                                {
                                    INDENTATION(INDENT);
                                    {
                                        INDENTATION(INDENT);
                                        s << INDENT << "[](JNIEnv * env, ";
                                        writeTypeInfo(s, _java_type.get(), Option(ForceConstReference | option));
                                        s << "in) -> jobject {" << '\n';
                                        {
                                            INDENTATION(INDENT);
                                            writeQtToJava(s, _java_type.get(), "in", "out", nullptr, nullptr, 0, Option(option | DirectReturn), "env", "");
                                        }
                                        s << INDENT << "}";
                                    }
                                }
                            }
                            if(!java_type->isConstant()){
                                s << "," << '\n';
                                {
                                    INDENTATION(INDENT);
                                    {
                                        INDENTATION(INDENT);
                                        {
                                            INDENTATION(INDENT);
                                            s << INDENT << "[](";
                                            writeTypeInfo(s, _java_type.get(), option);
                                            s << "& p,JNIEnv * env, jobject o){" << '\n';
                                            {
                                                INDENTATION(INDENT);
                                                writeJavaToQt(s, _java_type.get(), "p", "o", nullptr, nullptr, 0, Option((option | NoTmpVariable) & ~UseNativeIds), "env", "");
                                            }
                                            s << INDENT << "}";
                                        }
                                    }
                                }
                            }
                            s << ");" << '\n';
                            s << INDENT << "jobjectArray " << tmp_out_name << " = " << out_name << "_array;" << '\n';
                        }else{
                            //if((option & OptionalScope) == OptionalScope)
                            //    s << INDENT << "if(!" << qtjambi_scope << ")" << '\n' << INDENT << "    return false;" << '\n';
                            s << INDENT;
                            if((option & NoTmpVariable) != NoTmpVariable)
                                s << "jobjectArray ";
                            s  << tmp_out_name << " = qtjambi_cast<jobjectArray>(" << __jni_env << ", ";
                            if((option & OptionalScope) == OptionalScope)
                                    s << "*";
                            s << qtjambi_scope << ", ";
                            if(java_type->instantiations().isEmpty() && java_type->getReferenceType()==MetaType::Reference && !java_type->isConstant())
                                s << "&";
                            s << in_name << ", ";
                            if(argumentTypeArrayLength){
                                s << (argumentTypeArrayDeref ? "*" : "") << argumentTypeArrayLength->indexedName();
                            }else if(argumentTypeArrayMinLength>0){
                                s << QString::number(argumentTypeArrayMinLength);
                            }else if(!argumentTypeArrayExpression.isEmpty()){
                                argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                                for(const MetaArgument* arg : arguments){
                                    argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                                }
                                s << argumentTypeArrayExpression;
                            }else{
                                s << "1";
                            }
                            s << ");" << '\n';
                        }
                        lambdaOutType = QLatin1String("jobjectArray");
                    }
                }
            }else if(argumentTypeString || useArgumentAsString){
                if((argument_index==0 && target_language==TS::ShellCode)
                    || (argument_index>0 && target_language==TS::NativeCode)){
                    if(qtjambi_scope.isEmpty() || !(option & OptionalScope)){
                        if(!qtjambi_scope.isEmpty()){
                            if(qt_name==out_name && (target_language==TS::NativeCode)){
                                if(java_type && java_type->isArray()){
                                    writeTypeInfo(s, java_type, option);
                                }else{
                                    if(java_type && java_type->isConstant())
                                        s << "const char*";
                                    else
                                        s << "char*";
                                }
                                s << " ";
                            }
                            s << qt_name << " = qtjambi_cast<";
                            if(java_type && java_type->isArray()){
                                writeTypeInfo(s, java_type, option);
                            }else if(java_type && java_type->isConstant()){
                                s << "const char*";
                            }else{
                                s << "char*";
                            }
                            s << ">(" << __jni_env << ", " << qtjambi_scope << ", " << in_name << ");";
                        }else{
                            s << INDENT << "J2CStringBuffer " << out_name << "_buffer(" << __jni_env << ", jstring(" << in_name << "));" << '\n'
                              << INDENT << "JavaException::check(" << __jni_env << " QTJAMBI_STACKTRACEINFO );" << '\n'
                              << INDENT;
                            if(qt_name==out_name && (target_language==TS::NativeCode)){
                                if(java_type && java_type->isConstant())
                                    s << "const ";
                                s << "char* " << out_name;
                            }else
                                s << qt_name;
                            s << " = " << out_name << "_buffer;" << '\n';
                        }
                    }else{
                        if(qt_name==out_name){
                            if(java_type && java_type->isArray()){
                                writeTypeInfo(s, java_type, option);
                            }else{
                                if(java_type && java_type->isConstant())
                                    s << "const char*";
                                else
                                    s << "char*";
                            }
                            s << " " << out_name;
                        }else{
                            s << INDENT << "if(!" << qt_name << "){" << '\n'
                              << INDENT << "    void** _" << qt_name << " = new void*;" << '\n'
                              << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n'
                              << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n'
                              << INDENT << "}" << '\n'
                              << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n'
                              << INDENT << "*reinterpret_cast<void**>(" << qt_name << ")";
                        }
                        s << " = qtjambi_cast<";
                        if(java_type && java_type->isArray()){
                            writeTypeInfo(s, java_type, option);
                        }else if(java_type && java_type->isConstant()){
                            s << "const char*";
                        }else{
                            s << "char*";
                        }
                        s << ">(" << __jni_env << ", " << qtjambi_scope << ", " << in_name << ");";
                    }
                }else{
                    if((option & DirectReturn) == DirectReturn){
                        s << INDENT << "return ";
                    }else if((option & NoTmpVariable) == NoTmpVariable){
                        s << INDENT << out_name << " = ";
                    }else{
                        s << INDENT << "jstring " << out_name << " = ";
                    }
                    if(java_type->typeEntry()->name()=="char")
                        s << "qtjambi_cast<jstring>(" << __jni_env << ", " << in_name << ")";
                    else
                        s << "qtjambi_cast<jstring>(" << __jni_env << ", reinterpret_cast<const char*>(" << in_name << "))";
                    if((option & DirectReturn) == 0)
                        s  << ";" << '\n';
                }
            }else if(useArgumentAsBuffer){
                //Q_ASSERT(java_type->typeEntry()->isPrimitive());
                //Q_ASSERT(java_type->indirections().size()==1);
                //Q_ASSERT(java_type->typeEntry()->targetLangName()!="boolean");
                std::unique_ptr<MetaType> typeCopy{java_type->copy()};
                {
                    QList<bool> indirections = java_type->indirections();
                    indirections.removeLast();
//                    if(indirections.isEmpty() && typeCopy->typeEntry()->targetLangName()=="void"){
//                        typeCopy.reset();
//                    }else
                    {
                        typeCopy->setIndirections(indirections);
                        typeCopy->setConstant(false);
                    }
                }
                if((argument_index==0 && target_language==TS::ShellCode)
                    || (argument_index>0 && target_language==TS::NativeCode)){
                    if(qtjambi_scope.isEmpty() || !(option & OptionalScope)){
                        s << INDENT << "JBuffer";
                        if(java_type->isConstant())
                            s << "Const";
                        s << "Data " << out_name << "_buffer(" << __jni_env << ", " << in_name << ");" << '\n'
                          << INDENT;
                        if(qt_name==out_name && (target_language==TS::NativeCode)){
                            writeTypeInfo(s, java_type, option);
                            s << out_name;
                        }else
                            s << qt_name;
                        s << " = " << out_name << "_buffer.data<";
                        writeTypeInfo(s, typeCopy.get(), Option(option | SkipName));
                        s << ">();" << '\n';
                        if(argumentTypeArrayLength){
                            if(typeCopy->typeEntry()->isVoid()){
                                s << INDENT << argumentTypeArrayLength->indexedName() << " = " << out_name << "_buffer.size();" << '\n';
                            }else{
                                s << INDENT << argumentTypeArrayLength->indexedName() << " = " << out_name << "_buffer.size<";
                                writeTypeInfo(s, typeCopy.get(), Option(option | SkipName));
                                s << ">();" << '\n';
                            }
                        }
                        if(argument_index==0){
                            s << INDENT << out_name << "_buffer.take();" << '\n';
                        }
                    }else{
                        s << INDENT << "if(!" << qtjambi_scope << ")" << '\n' << INDENT << "    return false;" << '\n'
                          << INDENT << "JBuffer";
                        if(java_type->isConstant())
                            s << "Const";
                        s << "Data* " << out_name << "_buffer = new JBuffer";
                        if(java_type->isConstant())
                            s << "Const";
                        s << "Data(" << __jni_env << ", " << in_name << ");" << '\n'
                          << INDENT << qtjambi_scope << "->addFinally([" << out_name << "_buffer](){ delete " << out_name << "_buffer; });" << '\n'
                          << INDENT;
                        if(qt_name==out_name){
                            if(target_language==TS::NativeCode)
                                writeTypeInfo(s, java_type, option);
                            s << out_name << " = " << out_name << "_buffer->data<";
                            writeTypeInfo(s, typeCopy.get(), option);
                            s << ">();" << '\n';
                        }else{
                            s << INDENT << "if(!" << qt_name << "){" << '\n'
                              << INDENT << "    void** _" << qt_name << " = new void*;" << '\n'
                              << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n'
                              << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n'
                              << INDENT << "}" << '\n'
                              << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n'
                              << INDENT << "*reinterpret_cast<void**>(" << qt_name << ") = " << out_name << "_buffer->data<";
                            writeTypeInfo(s, typeCopy.get(), option);
                            s << ">();" << '\n';
                        }
                        if(argumentTypeArrayLength)
                            s << INDENT << "" << argumentTypeArrayLength->indexedName() << " = " << out_name << "_buffer->size();" << '\n';
                    }
                }else{
                    if(out_name.isEmpty()){
                        out_name = java_name;
                    }
                    s << INDENT << "DataJBuffer " << out_name << "_buffer(" << __jni_env << ", " << in_name << ", ";
                    if(argumentTypeArrayLength){
                        s << argumentTypeArrayLength->indexedName();
                    }else if(argumentTypeArrayMinLength>0){
                        s << QString::number(argumentTypeArrayMinLength);
                    }else if(!argumentTypeArrayExpression.isEmpty()){
                        argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%env", __jni_env).replace("%this", "__qt_this").replace("%scope", qtjambi_scope);
                        for(const MetaArgument* arg : arguments){
                            argumentTypeArrayExpression = argumentTypeArrayExpression.replace("%"+QString::number(arg->argumentIndex()+1), arg->indexedName());
                        }
                        s << argumentTypeArrayExpression;
                    }else{
                        s << "INT_MAX";
                    }
                    s << ");" << '\n'
                      << INDENT;
                    if((option & DirectReturn) == DirectReturn){
                        s << INDENT << "return ";
                    }else if((option & NoTmpVariable) == NoTmpVariable){
                        s << INDENT << out_name << " = ";
                    }else{
                        s << INDENT << "jobject " << out_name << " = ";
                    }
                    s << out_name << "_buffer." << (argument_index==0 ? "take" : "buffer") << "();" << '\n';
                }
            }else if(useArgumentAsSlotContext){
                s << "QObject* " << out_name << " = qtjambi_cast<QObject*>(" << in_name << ");" << '\n';
            }
        }

        QStringList lines = convertCode.split(QStringLiteral(u"\n"));
        while(!lines.isEmpty()){
            if(lines.last().trimmed().isEmpty()){
                lines.takeLast();
            }else{
                break;
            }
        }
        while(!lines.isEmpty()){
            if(lines.first().trimmed().isEmpty()){
                lines.takeFirst();
            }else{
                break;
            }
        }
        if(needLambda && java_type){
            QString expectedBegin = QString("%1 _lambda_out = ").arg(lambdaOutType);
            convertCode = convertCode.trimmed();
            bool isOneExpression = true;
            if(convertCode.startsWith(expectedBegin)
                    && convertCode.endsWith(";")){
                QString code = convertCode.chopped(1).mid(expectedBegin.length());
                while(!code.isEmpty()){
                    auto idx1 = code.indexOf("[](");
                    if(idx1>=0){
                        auto idx2 = code.indexOf("{", idx1);
                        if(idx2>=0){
                            QString prefix = code.mid(0, idx1).trimmed();
                            if(prefix.contains(";")){
                                isOneExpression = false;
                                break;
                            }
                            qWarning("%s", qPrintable(prefix));
                            code = code.mid(idx2+1).trimmed();
                            int openCounter = 0;
                            auto idxReopen = code.indexOf("{");
                            auto idxClose = code.indexOf("}");
                            if(idxClose>=0){
                                if(idxReopen>=0 && idxReopen<idxClose){
                                    while(idxReopen>=0 || idxClose>=0){
                                        if(idxReopen>=0 && idxReopen<idxClose){
                                            ++openCounter;
                                            code = code.mid(idxReopen+1).trimmed();
                                        }else{
                                            --openCounter;
                                            code = code.mid(idxClose+1).trimmed();
                                        }
                                        idxReopen = code.indexOf("{");
                                        idxClose = code.indexOf("}");
                                        if(openCounter==0)
                                            break;
                                    }
                                    if(idxClose>=0){
                                        code = code.mid(idxClose+1).trimmed();
                                    }else{
                                        isOneExpression = false;
                                        break;
                                    }
                                }else{
                                    code = code.mid(idxClose+1).trimmed();
                                }
                            }else{
                                isOneExpression = false;
                                break;
                            }
                        }
                    }else{
                        isOneExpression = !code.contains(";");
                        break;
                    }
                }
            }
            if(convertCode.startsWith(expectedBegin)
                    && convertCode.endsWith(";")
                    && isOneExpression){
                convertCode = convertCode.mid(expectedBegin.length());
                if((option & DirectReturn) == DirectReturn){
                    convertCode.chop(1);
                    s << INDENT << "return ";
                }
                if((option & NoTmpVariable) == NoTmpVariable && !java_name.isEmpty()){
                    convertCode.chop(1);
                    s << INDENT << out_name << " = ";
                }
                s << convertCode;
            }else{
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return ";
                }
                if((option & NoTmpVariable) == NoTmpVariable && !java_name.isEmpty()){
                    s << INDENT << out_name << " = ";
                }
                s << "[&]()";
                if(!lambdaOutType.isEmpty())
                    s << " -> " << lambdaOutType;
                s << " {" << '\n';
                indentationPointer.reset(new Indentation(INDENT));

                for(const QString& line : lines){
                    if(!line.startsWith(QLatin1Char('#')))
                        s << INDENT;
                    s << line << '\n';
                }

                s << INDENT << "return " << tmp_out_name << ";" << '\n';
                indentationPointer.reset();
                s << INDENT << "}()";
            }
            if((option & NoTmpVariable) == NoTmpVariable && !java_name.isEmpty()){
                s << ";" << '\n';
            }
        }else{
            bool first = true;
            for(const QString& line : lines){
                if(!first){
                    s << '\n';
                }
                first = false;
                if(!line.startsWith(QLatin1Char('#')))
                    s << INDENT;
                s << line;
            }
            if((option & DirectReturn) == 0){
                s << '\n';
            }
        }

        return true;
    } else {
        return false;
    }
}

bool CppImplGenerator::writeJavaToQt(QTextStream &s,
                                     const MetaType *java_type,
                                     const QString &qt_name,
                                     const QString &java_name,
                                     const MetaFunction *java_function,
                                     const MetaFunctional *java_functional,
                                     int argument_index,
                                     Option option,
                                     const QString& __jni_env,
                                     const QString& qtjambi_scope) {
    // Conversion to C++: Shell code for return values, native code for arguments
    TS::Language lang = argument_index == 0 ? TS::ShellCode : TS::NativeCode;
    if(writeConversionRule(s, lang, java_function, java_functional, argument_index, qt_name, java_name, option, __jni_env, qtjambi_scope))
        return true;

    if (!java_type) {
        QString functionName;
        if(java_function){
            functionName = java_function->implementingClass()->qualifiedCppName()+"::"+java_function->name();
        }else if(java_functional){
            if(java_functional->enclosingClass())
                functionName = java_functional->enclosingClass()->name();
            functionName += java_functional->name();
        }else{
            functionName = "unknown";
        }
        QString warn = QString("no conversion possible for argument '%1' in function '%2' for "
                               "language '%3'")
                       .arg(argument_index)
                       .arg(functionName)
                       .arg(int(lang));
        ReportHandler::warning(warn);
        return true;
    }

    bool invalidate = false;
    bool parenRequired = false;
    bool semiRequired = (option & NoTmpVariable) != NoTmpVariable || !java_name.isEmpty();

    if (java_type->isJObjectWrapper()) {
        QString wrapperType;
        if (java_type->typeEntry()->isJMapWrapper()) {
            wrapperType = "JMapWrapper";
        } else if (java_type->typeEntry()->isJCollectionWrapper()) {
            wrapperType = "JCollectionWrapper";
        }else{
            wrapperType = "JObjectWrapper";
        }
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    " << wrapperType << "* _" << qt_name << " = new " << wrapperType << "();" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<" << wrapperType << "*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT << wrapperType << ' ' << qt_name << " = ";
        }
        s << "qtjambi_cast<" << wrapperType << ">(" << __jni_env << ", " << java_name << ")";
    } else if (java_type->isQVariant()) {
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    QVariant* _" << qt_name << " = new QVariant();" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<QVariant*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? Option(ForceValueType | SkipName) : SkipName);
            s << ' ' << qt_name << " = ";
        }
        s << "qtjambi_cast<";
        writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? Option(ForceValueType | SkipName) : SkipName);
        s << ">(" << __jni_env << ", ";
        if((java_type->isConstant() && !java_type->indirections().isEmpty())
                || (!java_type->isConstant() && java_type->actualIndirections()>0))
            s << qtjambi_scope << ", ";
        s << java_name << ")";
    } else if (java_type->isArray() && java_type->arrayElementCounts().size()>0) {
        MetaType *elementType = java_type->arrayElementType();
        Q_ASSERT(elementType);
        QString argumentName = java_name;
        if(argument_index>0){
            if(java_function){
                for(MetaArgument* arg : java_function->arguments()){
                    if(arg->argumentIndex()==argument_index-1){
                        argumentName = arg->argumentName();
                        break;
                    }
                }
            }else if(java_functional){
                for(MetaArgument* arg : java_functional->arguments()){
                    if(arg->argumentIndex()==argument_index-1){
                        argumentName = arg->argumentName();
                        break;
                    }
                }
            }
        }
        if(java_type->getReferenceType()==MetaType::Reference && java_type->arrayElementCounts().size()==1){
            if(elementType->isNativePointer()){
                s << INDENT << "int " << java_name << "_array_size{0};" << '\n'
                  << INDENT;
                writeTypeInfo(s, elementType);
                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                    s << "*";
                }
                s << " " << java_name << "_array = reinterpret_cast<";
                writeTypeInfo(s, elementType, Option(option | SkipName));
                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                    s << "*";
                }
                s << ">(QtJambiAPI::convertQNativePointerToNative(" << __jni_env << ", " << java_name << ", &" << java_name << "_array_size)));" << '\n'
                  << INDENT << "if(" << java_name << "_array_size > 0 && " << java_name << "_array_size != " << java_type->arrayElementCounts()[0].first << ")" << '\n'
                  << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << "': Wrong number of elements in array. Found: %1, expected: " << java_type->arrayElementCounts()[0].first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n';
            }else{
                s << INDENT << "jsize " << java_name << "_array_size{0};" << '\n'
                  << INDENT << "if((" << java_name << "_array_size = " << __jni_env << "->GetArrayLength(jarray(" << java_name << "))) != " << java_type->arrayElementCounts()[0].first << ")" << '\n'
                  << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << "': Wrong number of elements in array. Found: %1, expected: " << java_type->arrayElementCounts()[0].first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n'
                  << INDENT;
                writeTypeInfo(s, elementType);
                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                    s << "*";
                }
                s << " " << java_name << "_array = qtjambi_cast<";
                writeTypeInfo(s, elementType, Option(option | SkipName));
                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                    s << "*";
                }
                s << ">(" << __jni_env << ", ";
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", " << java_name << ", " << java_type->arrayElementCounts()[0].first << ");" << '\n';
            }
            s << INDENT;
            writeTypeInfo(s, elementType);
            s << " (&" << qt_name << ")";
            for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
                if(pair.second.isEmpty())
                    s << "[" << pair.first << "]";
                else
                    s << "[" << pair.second << "]";
            }
            s << " = *reinterpret_cast<";
            writeTypeInfo(s, elementType, Option(option | SkipName));
            s << "(*)";
            for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
                if(pair.second.isEmpty())
                    s << "[" << pair.first << "]";
                else
                    s << "[" << pair.second << "]";
            }
            s << ">(" << java_name << "_array);" << '\n';
        }else{
            bool isArrayConversion = false;
            QMap<QString,QString> arrayElements;
            {
                QList<QPair<QString,QList<int>>> ids{{java_name,{}}};
                for(int i=0, l=java_type->arrayElementCounts().size(); i<l; ++i){
                    const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
                    QList<QPair<QString,QList<int>>> oldIDs = ids;
                    ids.clear();
                    if(i<l-1){
                        for(int m=0; m<oldIDs.size(); ++m){
                            const QString& id = oldIDs[m].first;
                            QString braces;
                            for(int idx : oldIDs[m].second){
                                braces += "[" + QString::number(idx) + "]";
                            }
                            s << INDENT << "jsize " << java_name << "_array_size{0};" << '\n'
                              << INDENT << "if((" << java_name << "_array_size = " << __jni_env << "->GetArrayLength(jarray(" << id << "))) != " << pair.first << ")" << '\n'
                              << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << braces << "': Wrong number of elements in array. Found: %1, expected: " << pair.first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n';
                            for(int j=0; j<pair.first; ++j){
                                s << INDENT << "jobjectArray " << id << "_" << QString::number(j) << " = " << __jni_env << "->GetObjectArrayElement(" << id << ", " << QString::number(j) << ");" << '\n';
                                ids << QPair<QString,QList<int>>(id + "_" + QString::number(j), QList<int>() << oldIDs[m].second << j);
                            }
                        }
                    }else{
                        for(int m=0; m<oldIDs.size(); ++m){
                            const QString& id = oldIDs[m].first;
                            QString braces;
                            for(int idx : oldIDs[m].second){
                                braces += "[" + QString::number(idx) + "]";
                            }
                            if(elementType->isNativePointer()){
                                s << INDENT << "int " << java_name << "_array_size{0};" << '\n'
                                  << INDENT;
                                writeTypeInfo(s, elementType);
                                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                                    s << "*";
                                }
                                s << " " << java_name << "_array = reinterpret_cast<";
                                writeTypeInfo(s, elementType, Option(option | SkipName));
                                for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                                    s << "*";
                                }
                                s << ">(QtJambiAPI::convertQNativePointerToNative(" << __jni_env << ", " << java_name << ", " << oldIDs[m].second.size() << ", &" << java_name << "_array_size));" << '\n'
                                  << INDENT << "if(" << java_name << "_array_size > 0 && " << java_name << "_array_size != " << pair.first << ")" << '\n'
                                  << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << braces << "': Wrong number of elements in array. Found: %1, expected: " << pair.first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n';
                            }else{
                                s << INDENT << "jsize " << java_name << "_array_size{0};" << '\n'
                                  << INDENT << "if((" << java_name << "_array_size = " << __jni_env << "->GetArrayLength(jarray(" << java_name << "))) != " << pair.first << ")" << '\n'
                                  << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << braces << "': Wrong number of elements in array. Found: %1, expected: " << pair.first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n'
                                  << INDENT;
                                if(l==1 && (!java_function || !java_function->isConstructor())){
                                    isArrayConversion = true;
                                    s << "auto " << qt_name << " = qtjambi_cast<";
                                    writeTypeInfo(s, elementType, Option(option | SkipName));
                                    s << "[" << QString::number(pair.first) << "]>(" << __jni_env << ", ";
                                    if((option & OptionalScope) == OptionalScope)
                                        s << "*";
                                    s << qtjambi_scope << ", " << id << ");" << '\n';
                                }else{
                                    writeTypeInfo(s, elementType);
                                    s << "* " << id << "_array = qtjambi_cast<";
                                    writeTypeInfo(s, elementType, Option(option | SkipName));
                                    s << "*>(" << __jni_env << ", ";
                                    if((option & OptionalScope) == OptionalScope)
                                        s << "*";
                                    s << qtjambi_scope << ", " << id << ", " << QString::number(pair.first) << ");" << '\n';
                                }
                            }
                            if(!isArrayConversion){
                                for(int j=0; j<pair.first; ++j){
                                    arrayElements[qt_name + braces + QChar(u'[') + QString::number(j) + QChar(u']')] = id + QStringLiteral(u"_array[") + QString::number(j) + QChar(u']');
                                }
                            }
                        }
                    }
                }
                if(!isArrayConversion){
                    struct Appender{
                        static QVariantList append(const QString& variable, int number){
                            QVariantList result;
                            for(int i=0; i<number; ++i){
                                result.append(QVariant::fromValue<QString>(variable+"["+QString::number(i)+"]"));
                            }
                            return result;
                        }

                        static QVariantList append(const QVariantList& variable, int number){
                            QVariantList result;
                            for(int i=0; i<variable.size(); ++i){
                                const QVariant& variant = variable.at(i);
                                QVariantList vlist;
                                if(variant.userType()==QMetaType::QString){
                                    vlist = append(variant.toString(), number);
                                }else if(variant.userType()==QMetaType::QVariantList){
                                    vlist = append(variant.toList(), number);
                                }
                                if(!vlist.isEmpty())
                                    result.append(QVariant::fromValue<QVariantList>(vlist));
                            }
                            return result;
                        }

                        static void stream(QTextStream& s, const QMap<QString,QString> &arrayElements, const QVariantList& variable){
                            s << "{";
                            for(int i=0; i<variable.size(); ++i){
                                if(i>0)
                                    s << ", ";
                                const QVariant& variant = variable.at(i);
                                if(variant.userType()==QMetaType::QString){
                                    s << arrayElements[variant.toString()];
                                }else if(variant.userType()==QMetaType::QVariantList){
                                    stream(s, arrayElements, variant.toList());
                                }
                            }
                            s << "}";
                        }
                    };

                    QVariantList entries = Appender::append(qt_name, java_type->arrayElementCounts()[0].first);
                    for(int i=1, l=java_type->arrayElementCounts().size(); i<l; ++i){
                        const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
                        QVariantList oldEntries = entries;
                        entries = Appender::append(oldEntries, pair.first);
                    }
                    if(java_function && (java_function->attributes() & MetaAttributes::SetterFunction) == MetaAttributes::SetterFunction){
                        m_arrayConversions[quintptr(java_function)] = arrayElements;
                    }else{
                        QTextStream s(&m_arrayConversions[java_function ? quintptr(java_function) : quintptr(java_functional)][qt_name]);
                        Appender::stream(s, arrayElements, entries);
                    }
                }
            }
        }
        semiRequired = false;
    } else if(java_type->isContainer() && static_cast<const ContainerTypeEntry *>(java_type->typeEntry())->type()==ContainerTypeEntry::std_array){
        const MetaType *elementType = java_type->instantiations()[0];
        Q_ASSERT(elementType);
        QString argumentName = java_name;
        if(argument_index>0){
            if(java_function){
                for(MetaArgument* arg : java_function->arguments()){
                    if(arg->argumentIndex()==argument_index-1){
                        argumentName = arg->argumentName();
                        break;
                    }
                }
            }else if(java_functional){
                for(MetaArgument* arg : java_functional->arguments()){
                    if(arg->argumentIndex()==argument_index-1){
                        argumentName = arg->argumentName();
                        break;
                    }
                }
            }
        }
        QMap<QString,QString> arrayElements;
        {
            QList<QPair<QString,QList<int>>> ids{{java_name,{}}};
            {
                int arrayElementCounts = java_type->instantiations()[1]->typeEntry()->name().toInt();
                const QPair<int,QString>& pair = {arrayElementCounts, java_type->instantiations()[1]->typeEntry()->name()};
                QList<QPair<QString,QList<int>>> oldIDs = ids;
                ids.clear();
                for(int m=0; m<oldIDs.size(); ++m){
                    const QString& id = oldIDs[m].first;
                    QString braces;
                    for(int idx : oldIDs[m].second){
                        braces += "[" + QString::number(idx) + "]";
                    }
                    if(elementType->isNativePointer()){
                        s << INDENT << "int " << java_name << "_array_size{0};" << '\n'
                          << INDENT;
                        writeTypeInfo(s, elementType);
                        for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                            s << "*";
                        }
                        s << " " << java_name << "_array = reinterpret_cast<";
                        writeTypeInfo(s, elementType, Option(option | SkipName));
                        for(int i=0; i<java_type->arrayElementCounts().size(); ++i){
                            s << "*";
                        }
                        s << ">(QtJambiAPI::convertQNativePointerToNative(" << __jni_env << ", " << java_name << ", " << oldIDs[m].second.size() << ", &" << java_name << "_array_size));" << '\n'
                          << INDENT << "if(" << java_name << "_array_size > 0 && " << java_name << "_array_size != " << pair.first << ")" << '\n'
                          << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << braces << "': Wrong number of elements in array. Found: %1, expected: " << pair.first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n';
                    }else{
                        s << INDENT << "jsize " << java_name << "_array_size{0};" << '\n'
                          << INDENT << "if((" << java_name << "_array_size = " << __jni_env << "->GetArrayLength(jarray(" << java_name << "))) != " << pair.first << ")" << '\n'
                          << INDENT << "    JavaException::raiseIllegalArgumentException(" << __jni_env << ", QString(\"Argument '" << argumentName << braces << "': Wrong number of elements in array. Found: %1, expected: " << pair.first << "\").arg(" << java_name << "_array_size) QTJAMBI_STACKTRACEINFO);" << '\n'
                          << INDENT;
                        writeTypeInfo(s, elementType);
                        s << "* " << id << "_array = qtjambi_cast<";
                        writeTypeInfo(s, elementType, Option(option | SkipName));
                        s << "*>(" << __jni_env << ", ";
                        if((option & OptionalScope) == OptionalScope)
                            s << "*";
                        s << qtjambi_scope << ", " << id << ", " << QString::number(pair.first) << ");" << '\n';
                    }
                    for(int j=0; j<pair.first; ++j){
                        arrayElements[qt_name + braces + QChar(u'[') + QString::number(j) + QChar(u']')] = id + QStringLiteral(u"_array[") + QString::number(j) + QChar(u']');
                    }
                }
            }
            struct Appender{
                static QVariantList append(const QString& variable, int number){
                    QVariantList result;
                    for(int i=0; i<number; ++i){
                        result.append(QVariant::fromValue<QString>(variable+"["+QString::number(i)+"]"));
                    }
                    return result;
                }

                static QVariantList append(const QVariantList& variable, int number){
                    QVariantList result;
                    for(int i=0; i<variable.size(); ++i){
                        const QVariant& variant = variable.at(i);
                        QVariantList vlist;
                        if(variant.userType()==QMetaType::QString){
                            vlist = append(variant.toString(), number);
                        }else if(variant.userType()==QMetaType::QVariantList){
                            vlist = append(variant.toList(), number);
                        }
                        if(!vlist.isEmpty())
                            result.append(QVariant::fromValue<QVariantList>(vlist));
                    }
                    return result;
                }

                static void stream(QTextStream& s, const QMap<QString,QString> &arrayElements, const QVariantList& variable){
                    s << "{";
                    for(int i=0; i<variable.size(); ++i){
                        if(i>0)
                            s << ", ";
                        const QVariant& variant = variable.at(i);
                        if(variant.userType()==QMetaType::QString){
                            s << arrayElements[variant.toString()];
                        }else if(variant.userType()==QMetaType::QVariantList){
                            stream(s, arrayElements, variant.toList());
                        }
                    }
                    s << "}";
                }
            };

            QVariantList entries = Appender::append(qt_name, java_type->arrayElementCounts()[0].first);
            for(int i=1, l=java_type->arrayElementCounts().size(); i<l; ++i){
                const QPair<int,QString>& pair = java_type->arrayElementCounts()[i];
                QVariantList oldEntries = entries;
                entries = Appender::append(oldEntries, pair.first);
            }
            if(java_function && (java_function->attributes() & MetaAttributes::SetterFunction) == MetaAttributes::SetterFunction){
                m_arrayConversions[quintptr(java_function)] = arrayElements;
            }else{
                QTextStream s(&m_arrayConversions[java_function ? quintptr(java_function) : quintptr(java_functional)][qt_name]);
                Appender::stream(s, arrayElements, entries);
            }
        }
        semiRequired = false;
#if defined(QTJAMBI_LIGHTWEIGHT_MODELINDEX)
    } else if(java_type->typeEntry()->isComplex()
              && static_cast<const ComplexTypeEntry*>(java_type->typeEntry())->isQModelIndex()){
        if(java_type->indirections().isEmpty() && ((java_type->isConstant() && java_type->getReferenceType()==MetaType::Reference) || java_type->getReferenceType()==MetaType::NoReference)){
            if((option & OptionalScope) == OptionalScope){
                s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                s << INDENT << "    QModelIndex* _" << qt_name << " = new QModelIndex;" << '\n';
                s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                s << INDENT << "}" << '\n';
                s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                s << INDENT << "*reinterpret_cast<QModelIndex*>(" << qt_name << ") = ";
            }else if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, Option(ForceValueType));
                s << qt_name << " = ";
            }
            s << "qtjambi_cast<";
            writeTypeInfo(s, java_type, Option(ForceValueType | SkipName));
            s << ">(" << __jni_env << ", " << java_name << ")";
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, NoOption);
                s << qt_name << " = ";
            }
            s << "qtjambi_cast<";
            writeTypeInfo(s, java_type, SkipName);
            s << ">(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
#endif
    } else if (java_type->isCharString()) {
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    char** _" << qt_name << " = new char*(nullptr);" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<char**>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, NoOption); //ForceConstReference
            s << qt_name << " = ";
        }
        s << "qtjambi_cast<";
        writeTypeInfo(s, java_type, SkipName);
        s << ">(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
    } else if (java_type->isQString()) {
        if((option & OptionalScope) == OptionalScope){
            QString type;
            {
                QTextStream s(&type);
                writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && java_type->getReferenceType()!=MetaType::NoReference ? Option(ForceValueType | SkipName) : SkipName);
            }
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    " << type << "* _" << qt_name << " = new " << type << "();" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<" << type << "*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? ForceValueType : NoOption);
            s << qt_name << " = ";
        }
        s << "qtjambi_cast<";
        writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? Option(ForceValueType | SkipName) : SkipName);
        s << ">(" << __jni_env << ", ";
        if(java_type->isConstant() && !java_type->indirections().isEmpty())
            s << qtjambi_scope << ", ";
        s << java_name << ")";
    } else if (java_type->isQStringRef()) {
        if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? ForceValueType : NoOption); //ForceConstReference
            s << ' ' << qt_name << " = ";
        }
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QString " << qt_name << "_qstring = qtjambi_cast<QString>(" << __jni_env << ", " << java_name << ");" << '\n';
            s << INDENT;
            writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
            s << qt_name << " = QStringRef(&" << qt_name << "_qstring);" << '\n';
            semiRequired = false;
        }else{
            s << "qtjambi_cast<QStringRef>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
    } else if (java_type->isQLatin1String()) {
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QByteArray " << qt_name << "_qByteArray = qtjambi_cast<QString>(" << __jni_env << ", " << java_name << ").toLatin1();" << '\n';
            if((option & DirectReturn) == DirectReturn){
              s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
              if(!qt_name.isEmpty())
                  s << INDENT << qt_name << " = ";
            }else{
              s << INDENT;
              writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
              s << qt_name << " = ";
            }
            s << "QLatin1String(" << qt_name << "_qByteArray);" << '\n';
            semiRequired = false;
        }else{
          if((option & DirectReturn) == DirectReturn){
              s << INDENT << "return ";
          }else if((option & NoTmpVariable) == NoTmpVariable){
              if(!qt_name.isEmpty())
                  s << INDENT << qt_name << " = ";
          }else{
              s << INDENT;
              writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? ForceValueType : NoOption); //ForceConstReference
              s << qt_name << " = ";
          }
            s << "qtjambi_cast<QLatin1String>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
    } else if (java_type->isQLatin1StringView()) {
        if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? ForceValueType : NoOption); //ForceConstReference
            s << qt_name << " = ";
        }
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QByteArray " << qt_name << "_qByteArray = qtjambi_cast<QString>(" << __jni_env << ", " << java_name << ").toLatin1();" << '\n';
            s << INDENT;
            writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
            s << qt_name << " = QLatin1StringView(" << qt_name << "_qByteArray);" << '\n';
            semiRequired = false;
        }else{
            s << "qtjambi_cast<QLatin1StringView>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
    } else if (java_type->isQStringView()) {
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QString " << qt_name << "_qstring = qtjambi_cast<QString>(" << __jni_env << ", " << java_name << ");" << '\n';
            if(java_type->indirections().isEmpty()){
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return QStringView(" << qt_name << "_qstring);";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = QStringView(" << qt_name << "_qstring);";
                }else{
                    s << INDENT << "QStringView " << qt_name << "(" << qt_name << "_qstring);";
                }
            }else{
                s << INDENT << "QStringView " << qt_name << "_qstringview(" << qt_name << "_qstring);";
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return &" << qt_name << "_qstringview;";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = &" << qt_name << "_qstringview;";
                }else{
                    s << INDENT;
                    writeTypeInfo(s, java_type, NoOption);
                    s << qt_name << " = &" << qt_name << "_qstringview;";
                }
            }
            semiRequired = false;
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, java_type->indirections().isEmpty() && (java_type->isConstant() || java_type->getReferenceType()!=MetaType::Reference) ? ForceValueType : NoOption); //ForceConstReference
                s << qt_name << " = ";
            }
            s << "qtjambi_cast<QStringView>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
    } else if (java_type->isQAnyStringView()) {
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QString " << qt_name << "_qstring = qtjambi_cast<QString>(" << __jni_env << ", " << java_name << ");";
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
                s << qt_name << " = ";
            }
            s << "QAnyStringView(" << qt_name << "_qstring);";
            semiRequired = false;
        }else{
            if((option & OptionalScope) == OptionalScope){
                s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "if(" << qt_name << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "*reinterpret_cast<QAnyStringView*>(" << qt_name << ") = qtjambi_cast<QAnyStringView>(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                    }
                    s << INDENT << "}else{" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << qt_name << " = &qtjambi_cast<QAnyStringView&>(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                s << INDENT << "}else{" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "return false;" << '\n';
                }
                s << INDENT << "}" << '\n';
                semiRequired = false;
            }else{
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return ";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = ";
                }else{
                    s << INDENT;
                    writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
                    s << qt_name << " = ";
                }
                s << "qtjambi_cast<QAnyStringView>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
            }
        }
    } else if (java_type->isQUtf8StringView()) {
        if(qtjambi_scope.isEmpty()){
            s << INDENT << "QByteArray " << qt_name << "_qstring = qtjambi_cast<QByteArray>(" << __jni_env << ", " << java_name << ");";
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
                s << qt_name << " = ";
            }
            s << "QUtf8StringView(" << qt_name << "_qstring);";
            semiRequired = false;
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, ForceValueType); //ForceConstReference
                s << qt_name << " = ";
            }
            s << "qtjambi_cast<QUtf8StringView>(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
        }
    } else if (java_type->isQChar()) {
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    QChar* _" << qt_name << " = new QChar;" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<QChar*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT << "QChar " << qt_name << " = ";
        }
        s << "qtjambi_cast<QChar>(" << __jni_env << ", " << java_name << ")";

    } else if (java_type->isEnum() || java_type->isFlags()) {

        bool written = false;
        if (java_type->isEnum()
                && java_type->indirections().isEmpty()
                && (java_type->getReferenceType()!=MetaType::Reference || java_type->isConstant())) {
            const EnumTypeEntry * enumType = static_cast<const EnumTypeEntry *>(java_type->typeEntry());
            if ((!enumType->isPublic() && (option & NoEnumAsInts)==0) ||
                        (option & EnumAsInts)==EnumAsInts) {
                if((option & OptionalScope) == OptionalScope){
                    s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                    s << INDENT << "    qint" << enumType->size() << "* _" << qt_name << " = new qint" << enumType->size() << ";" << '\n';
                    s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                    s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                    s << INDENT << "}" << '\n';
                    s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                    s << INDENT << "*reinterpret_cast<qint" << enumType->size() << "*>(" << qt_name << ") = ";
                }else if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return ";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = ";
                }else{
                    s << INDENT << "qint" << enumType->size() << " " << qt_name << " = ";
                }
                if(!enumType->isPublic() && (option & NoEnumAsInts)==0){
                    s << "QtJambiAPI::enumValue<qint" << enumType->size() << ">(" << __jni_env << ", " << java_name << ")";
                }else{
                    s << "qtjambi_cast<qint" << enumType->size() << ">(" << __jni_env << ", " << java_name << ")";
                }
                written = true;
            }
        }

        if (!written) {
            QString qualified_name = java_type->typeEntry()->qualifiedCppName();
            if((option & OptionalScope) == OptionalScope){
                s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                s << INDENT << "    " << qualified_name << "* _" << qt_name << " = new " << qualified_name << ";" << '\n';
                s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                s << INDENT << "}" << '\n';
                s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                s << INDENT << "*reinterpret_cast<" << qualified_name << "*>(" << qt_name << ") = ";
            }else if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT << qualified_name << " " << qt_name << " = ";
            }
            s << "qtjambi_cast<" << qualified_name << ">(" << __jni_env << ", " << java_name << ")";
        }

    } else if (java_type->isContainer()) {
        const ContainerTypeEntry *type =
            static_cast<const ContainerTypeEntry *>(java_type->typeEntry());
        if(!qtjambi_scope.isEmpty()
                && type->type() != ContainerTypeEntry::QArrayDataContainer
                && type->type() != ContainerTypeEntry::QTypedArrayDataContainer){
            if((option & OptionalScope) == OptionalScope){
                if(java_type->indirections().isEmpty()
                        && java_type->getReferenceType()==MetaType::Reference
                        && ! (type->type() == ContainerTypeEntry::PairContainer
                              //|| type->type() == ContainerTypeEntry::QQmlListPropertyContainer
                              || type->type() == ContainerTypeEntry::QDBusReplyContainer
                              )){
                    s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        if(type->type() == ContainerTypeEntry::PairContainer
                                || type->type() == ContainerTypeEntry::QDBusReplyContainer){
                            s << INDENT << "if(!" << qt_name << "){" << '\n';
                            s << INDENT << "    ";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << "* _" << qt_name << " = new ";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << ";" << '\n';
                            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                            s << INDENT << "}" << '\n';
                            s << INDENT << "*reinterpret_cast<";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << "*>(" << qt_name << ") = qtjambi_cast<";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                        }else{
                            s << INDENT << "if(" << qt_name << "){" << '\n';
                            {
                                INDENTATION(INDENT);
                                s << INDENT << "*reinterpret_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "*>(" << qt_name << ") = qtjambi_cast<";
                                writeTypeInfo(s, java_type, SkipName);
                                s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                            }
                            s << INDENT << "}else{" << '\n';
                            {
                                INDENTATION(INDENT);
                                s << INDENT << qt_name << " = &qtjambi_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "&>(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                            }
                            s << INDENT << "}" << '\n';
                        }
                    }
                    s << INDENT << "}else{" << '\n';
                    {
                        INDENTATION(INDENT);
                        writeJavaToQtContainer(s, java_type, qt_name, java_name, java_function, java_functional, -1, __jni_env, qtjambi_scope, option);
                    }
                    s << INDENT << "}" << '\n';
                }else{
                    //s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                    {
                        //INDENTATION(INDENT);
                        s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                        {
                            INDENTATION(INDENT);
                            s << INDENT;
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << "* _" << qt_name << " = new ";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << ";" << '\n';
                            s << INDENT << qt_name << " = _" << qt_name << ";" << '\n';
                            s << INDENT << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                        }
                        s << INDENT << "}" << '\n';
                        s << INDENT << "if(!out)" << '\n';
                        s << INDENT << "    return false;" << '\n';
                        s << INDENT << "*reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "*>(" << qt_name << ") = qtjambi_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << ">(" << __jni_env << ", " << java_name << ");" << '\n';
                    }
                }
                semiRequired = false;
            }else{
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return ";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = ";
                }else{
                    s << INDENT;
                    writeTypeInfo(s, java_type, NoOption); //ForceConstReference
                    s << qt_name << " = ";
                }
                s << "qtjambi_cast<";
                if (type->type() == ContainerTypeEntry::PairContainer
                        || type->type() == ContainerTypeEntry::QQmlListPropertyContainer
                        || type->type() == ContainerTypeEntry::QDBusReplyContainer) {
                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                }else{
                    writeTypeInfo(s, java_type, SkipName);
                }
                s << ">(" << __jni_env;
                if (type->type() == ContainerTypeEntry::PairContainer
                              || type->type() == ContainerTypeEntry::QModelRoleDataSpanContainer
                              || java_type->actualIndirections()>0)
                    s << ", " << qtjambi_scope;
                s << ", " << java_name << ")";
            }
        }else{
            writeJavaToQtContainer(s, java_type, qt_name, java_name, java_function, java_functional, -1, __jni_env, qtjambi_scope, option);
            semiRequired = false;
        }
    } else if (java_type->isInitializerList()) {
        if(!qtjambi_scope.isEmpty()){
            if((option & OptionalScope) == OptionalScope){
                if(java_type->indirections().isEmpty() && java_type->getReferenceType()==MetaType::Reference){
                    s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "if(" << qt_name << "){" << '\n';
                        {
                            INDENTATION(INDENT);
                            if(java_type->isConstant()){
                                s << INDENT << "*reinterpret_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "*>(" << qt_name << ") = qtjambi_cast<";
                                writeTypeInfo(s, java_type, SkipName);
                                s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                            }else{
                                s << INDENT << "*reinterpret_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "*>(" << qt_name << ") = qtjambi_cast<";
                                writeTypeInfo(s, java_type, SkipName);
                                s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                            }
                        }
                        s << INDENT << "}else{" << '\n';
                        {
                            INDENTATION(INDENT);
                            if(java_type->isConstant()){
                                s << INDENT << qt_name << " = const_cast<";
                                writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                                s << "*>(&qtjambi_cast<";
                                writeTypeInfo(s, java_type, SkipName);
                                s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << "));" << '\n';
                            }else{
                                s << INDENT << qt_name << " = &qtjambi_cast<";
                                writeTypeInfo(s, java_type, SkipName);
                                s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                            }
                        }
                        s << INDENT << "}" << '\n';
                    }
                    s << INDENT << "}else{" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "return false;" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }else{
                    s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "if(!" << qt_name << "){" << '\n';
                        s << INDENT << "    ";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "* _" << qt_name << " = new ";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << ";" << '\n';
                        s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                        s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                        s << INDENT << "}" << '\n';
                        s << INDENT << "*reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ExcludeReference));
                        s << "*>(" << qt_name << ") = qtjambi_cast<";
                        writeTypeInfo(s, java_type, SkipName);
                        s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                    }
                    s << INDENT << "}else{" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "return false;" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                semiRequired = false;
            }else{
                if((option & DirectReturn) == DirectReturn){
                    s << INDENT << "return ";
                }else if((option & NoTmpVariable) == NoTmpVariable){
                    if(!qt_name.isEmpty())
                        s << INDENT << qt_name << " = ";
                }else{
                    s << INDENT;
                    writeTypeInfo(s, java_type, NoOption); //ForceConstReference
                    s << qt_name << " = ";
                }
                s << "qtjambi_cast<";
                writeTypeInfo(s, java_type, SkipName);
                s << ">(" << __jni_env << ", " << qtjambi_scope << ", " << java_name << ")";
            }
        }else{
            writeJavaToQtInitializerList(s, java_type, qt_name, java_name, java_function, java_functional, -1, __jni_env, qtjambi_scope, option);
            semiRequired = false;
        }
    } else if (java_type->isQSpan()) {
        if ((option & UseNativeIds) == 0 || !java_type->hasNativeId()){
          if((option & OptionalScope) == OptionalScope){
              if(java_type->indirections().isEmpty() && java_type->getReferenceType()==MetaType::Reference){
                  s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                  {
                      INDENTATION(INDENT);
                      s << INDENT << "if(" << qt_name << "){" << '\n';
                      {
                          INDENTATION(INDENT);
                          if(java_type->isConstant()){
                              s << INDENT << "*reinterpret_cast<";
                              writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                              s << "*>(" << qt_name << ") = qtjambi_cast<";
                              writeTypeInfo(s, java_type, SkipName);
                              s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                          }else{
                              s << INDENT << "*reinterpret_cast<";
                              writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                              s << "*>(" << qt_name << ") = qtjambi_cast<";
                              writeTypeInfo(s, java_type, SkipName);
                              s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                          }
                      }
                      s << INDENT << "}else{" << '\n';
                      {
                          INDENTATION(INDENT);
                          if(java_type->isConstant()){
                              s << INDENT << qt_name << " = const_cast<";
                              writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                              s << "*>(&qtjambi_cast<";
                              writeTypeInfo(s, java_type, SkipName);
                              s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << "));" << '\n';
                          }else{
                              s << INDENT << qt_name << " = &qtjambi_cast<";
                              writeTypeInfo(s, java_type, SkipName);
                              s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                          }
                      }
                      s << INDENT << "}" << '\n';
                  }
                  s << INDENT << "}else{" << '\n';
                  {
                      INDENTATION(INDENT);
                      s << INDENT << "return false;" << '\n';
                  }
                  s << INDENT << "}" << '\n';
              }else{
                  s << INDENT << "if(" << qtjambi_scope << "){" << '\n';
                  {
                      INDENTATION(INDENT);
                      s << INDENT << "if(!" << qt_name << "){" << '\n';
                      s << INDENT << "    ";
                      writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                      s << "* _" << qt_name << " = new ";
                      writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                      s << ";" << '\n';
                      s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                      s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                      s << INDENT << "}" << '\n';
                      s << INDENT << "*reinterpret_cast<";
                      writeTypeInfo(s, java_type, Option(SkipName | ExcludeReference));
                      s << "*>(" << qt_name << ") = qtjambi_cast<";
                      writeTypeInfo(s, java_type, SkipName);
                      s << ">(" << __jni_env << ", *" << qtjambi_scope << ", " << java_name << ");" << '\n';
                  }
                  s << INDENT << "}else{" << '\n';
                  {
                      INDENTATION(INDENT);
                      s << INDENT << "return false;" << '\n';
                  }
                  s << INDENT << "}" << '\n';
              }
              semiRequired = false;
          }else{
              if((option & DirectReturn) == DirectReturn){
                  s << INDENT << "return ";
              }else if((option & NoTmpVariable) == NoTmpVariable){
                  if(!qt_name.isEmpty())
                      s << INDENT << qt_name << " = ";
              }else{
                  s << INDENT;
                  writeTypeInfo(s, java_type, NoOption); //ForceConstReference
                  s << qt_name << " = ";
              }
              s << "qtjambi_cast<";

              Q_ASSERT(java_type->instantiations().size()>0);
              const MetaType *elementType = java_type->instantiations().at(0);
              writeTypeInfo(s, java_type, SkipName);
              s << ">(" << __jni_env;
              if(!elementType->isConstant() && argument_index>0)
                  s << ", " << qtjambi_scope;
              s << ", " << java_name << ")";
          }
        } else {
          if((option & DirectReturn) == DirectReturn){
              s << INDENT << "return ";
          }else if((option & NoTmpVariable) == NoTmpVariable){
              if(!qt_name.isEmpty())
                  s << INDENT << qt_name << " = ";
          }else{
              s << INDENT;
              writeTypeInfo(s, java_type, NoOption); //ForceConstReference
              s << qt_name << " = ";
          }
          if(java_type->indirections().size()==0 && (java_type->isConstant() || java_type->getReferenceType()==MetaType::NoReference)){
              s << "qtjambi_cast<";
              if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference){
                  s << "const ";
              }
              writeTypeInfo(s, java_type, SkipName);
              if(java_type->indirections().size()>1){
                  s << " " << QString(java_type->indirections().size()-1, '*');
              }else if(java_type->getReferenceType()==MetaType::Reference){
                  s << "&";
              }
              s << ">(" << java_name << ")";
          } else {
              s << "qtjambi_cast<";
              writeTypeInfo(s, java_type, SkipName);
              if(java_type->indirections().size()>1){
                  s << " " << QString(java_type->indirections().size()-1, '*');
              }else{
                  s << "&";
              }
              s << ">(" << __jni_env << ", " << java_name << ")";
          }
        }
    } else if (java_type->typeEntry()->isQMessageLogContextType()) {
        if((option & OptionalScope) == OptionalScope){
            if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference){
                s << qt_name << " = &qtjambi_cast<const QMessageLogContext&>(" << __jni_env << ", " << java_name << ")";
            }else{
                s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                s << INDENT << "    QMessageLogContext*const* _" << qt_name << " = new QMessageLogContext*;" << '\n';
                s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                s << INDENT << "}" << '\n';
                s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                s << INDENT << "*reinterpret_cast<QMessageLogContext*const*>(" << qt_name << ") = qtjambi_cast<const QMessageLogContext*>(" << __jni_env << ", " << java_name << ")";
            }
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, NoOption); //ForceConstReference
                s << qt_name << " = ";
            }
            if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference)
                s << "qtjambi_cast<const QMessageLogContext&>(" << __jni_env << ", " << java_name << ")";
            else
                s << "qtjambi_cast<const QMessageLogContext*>(" << __jni_env << ", " << java_name << ")";
        }
    } else if (java_type->typeEntry()->isQMetaObjectType()) {
        if((option & OptionalScope) == OptionalScope){
            if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference){
                s << qt_name << " = &qtjambi_cast<const QMetaObject&>(" << __jni_env << ", " << java_name << ")";
            }else{
                s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                s << INDENT << "    QMetaObject*const* _" << qt_name << " = new QMetaObject*;" << '\n';
                s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
                s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                s << INDENT << "}" << '\n';
                s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                s << INDENT << "*reinterpret_cast<QMetaObject*const*>(" << qt_name << ") = qtjambi_cast<const QMetaObject*>(" << __jni_env << ", " << java_name << ")";
            }
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                s << INDENT;
                writeTypeInfo(s, java_type, NoOption); //ForceConstReference
                s << qt_name << " = ";
            }
            if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference)
                s << "qtjambi_cast<const QMetaObject&>(" << __jni_env << ", " << java_name << ")";
            else
                s << "qtjambi_cast<const QMetaObject*>(" << __jni_env << ", " << java_name << ")";
        }
    } else if(java_type->isException()){
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    std::exception_ptr* _" << qt_name << " = new std::exception_ptr;" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<std::exception_ptr*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, NoOption); //ForceConstReference
            s << qt_name << " = ";
        }
        s << "std::make_exception_ptr(JavaException(" << __jni_env << ", " << java_name << "))";
    } else if (java_type->typeEntry()->isQMetaObjectConnectionType()) {
        if((option & OptionalScope) == OptionalScope){
            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
            s << INDENT << "    QMetaObject::Connection* _" << qt_name << " = new QMetaObject::Connection;" << '\n';
            s << INDENT << "    " << qt_name << " = _" << qt_name << ";" << '\n';
            s << INDENT << "    " << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
            s << INDENT << "}" << '\n';
            s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
            s << INDENT << "*reinterpret_cast<QMetaObject::Connection*>(" << qt_name << ") = ";
        }else if((option & DirectReturn) == DirectReturn){
            s << INDENT << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!qt_name.isEmpty())
                s << INDENT << qt_name << " = ";
        }else{
            s << INDENT;
            writeTypeInfo(s, java_type, NoOption); //ForceConstReference
            s << qt_name << " = ";
        }
        s << "qtjambi_cast<QMetaObject::Connection>(" << __jni_env << ", " << java_name << ")";
    } else {
        const TypeEntry *type = java_type->typeEntry();
        const ComplexTypeEntry *complexType = dynamic_cast<const ImplementorTypeEntry *>(java_type->typeEntry());
        QString qualified_class_name = type->qualifiedCppName();
        if(!java_type->instantiations().isEmpty()){
            qualified_class_name += "<";
            for(int i=0; i<java_type->instantiations().size(); ++i){
                if(i!=0)
                    qualified_class_name += ",";
                QString tp;
                {
                    QTextStream s(&tp);
                    writeTypeInfo(s, java_type->instantiations()[i], SkipName);
                }
                qualified_class_name += tp;
            }
            qualified_class_name += ">";
        }

        QString convertLine;
        {
            QTextStream s(&convertLine);
            const ImplementorTypeEntry * imptype;
            if (java_type->isFunctional()) {
                //const FunctionalTypeEntry* funEntry = static_cast<const FunctionalTypeEntry*>(java_type->typeEntry());
                //QString registeredName;
                //if(funEntry->getUsing().isEmpty()){
                //    registeredName = funEntry->normalizedSignature();
                //}else{
                //    registeredName = funEntry->name();
                //}
                s << "qtjambi_cast<" << qualified_class_name << ">(" << __jni_env << ", " << java_name << ")";
            }else if (java_type->isIterator()) {
                if(qualified_class_name.endsWith("::const_iterator")
                        || qualified_class_name.endsWith("::iterator")
                        || qualified_class_name.endsWith("::const_reverse_iterator")
                        || qualified_class_name.endsWith("::reverse_iterator")
                        || qualified_class_name.endsWith("::const_key_value_iterator")
                        || qualified_class_name.endsWith("::key_value_iterator")
                        || qualified_class_name.endsWith("::sentinel")){
                    QStringList parts = qualified_class_name.split("::");
                    QString it = parts.takeLast();
                    s << "qtjambi_cast<Iterators::" << it << "<" << parts.join("::") << ">>(" << __jni_env << ", " << java_name << ")";
                }else{
                    s << "qtjambi_cast<" << qualified_class_name << ">(" << __jni_env << ", " << java_name << ")";
                }
            } else if (java_type->isPrimitive() || java_type->isPrimitiveChar()) {
                if (option & BoxedPrimitive) {
                    if(java_type->isPrimitiveChar()){
                        s << "QtJambiAPI::fromJavaCharacterObject";
                    }else{
                        const PrimitiveTypeEntry *pentry = static_cast<const PrimitiveTypeEntry *>(type);

                        if (!pentry->preferredConversion())
                            pentry = database()->findTargetLangPrimitiveType(pentry->targetLangName());
                        Q_ASSERT(pentry);

                        if(pentry->targetLangName()=="int"){
                            s << "qtjambi_cast<jint>";
                        }else if(pentry->targetLangName()=="short"){
                            s << "qtjambi_cast<jshort>";
                        }else if(pentry->targetLangName()=="byte"){
                            s << "qtjambi_cast<jbyte>";
                        }else if(pentry->targetLangName()=="long"){
                            s << "qtjambi_cast<jlong>";
                        }else if(pentry->targetLangName()=="float"){
                            s << "qtjambi_cast<float>";
                        }else if(pentry->targetLangName()=="double"){
                            s << "qtjambi_cast<double>";
                        }else if(pentry->targetLangName()=="boolean"){
                            s << "qtjambi_cast<jboolean>";
                        }else if(pentry->targetLangName()=="char"){
                            s << "qtjambi_cast<jchar>";
                        }
                    }
                    s << "(" << __jni_env << ", " << java_name << ")";

                } else if ((option & GlobalRefJObject) && type->jniName() == QLatin1String("jobject")) {
                    s << __jni_env << "->NewGlobalRef(" << java_name << ")";
                } else if(java_type->isQChar()){
                    s << "QChar(";
                    s << java_name;
                    s << ")";
                } else {
                    s << "static_cast<";
                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                    s << ">(";
                    s << java_name;
                    s << ")";
                }

            } else if (java_type->isNativePointer()) {
                if (java_type->getReferenceType()==MetaType::Reference) {
                    s << "reinterpret_deref_cast<"
                      << qualified_class_name;
                    if(java_type->indirections().size()>1){
                        s << " " << QString(java_type->indirections().size()-1, '*');
                    }
                    s << ">(" << __jni_env << ", ";
                }else{
                    s << "reinterpret_cast<";
                    writeTypeInfo(s, java_type, SkipName);
                    s << ">(";
                }
                s << "QtJambiAPI::convertQNativePointerToNative("
                  << __jni_env << ", "
                  << java_name << "))";
            } else if (java_type->isSmartPointer()) {
                bool done = false;
                const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(java_type->typeEntry());
                switch(pentry->type()){
                //case SmartPointerTypeEntry::unique_ptr:
                case SmartPointerTypeEntry::QScopedPointer:
                    if(java_type->instantiations().size()>0){
                        s << "qtjambi_cast<";
                        writeTypeInfo(s, java_type->instantiations()[0]);
                        s << "*>(" << __jni_env << ", " << java_name << ")";
                        done = true;
                    }
                    break;
                default:
                    break;
                }
                if(!done){
                    s << "qtjambi_cast<";
                    writeTypeInfo(s, java_type, SkipName);
                    s << ">(" << __jni_env << ", ";
                    if(!qtjambi_scope.isEmpty()){
                        s << qtjambi_scope << ", ";
                    }
                    s << java_name << ")";
                }
            } else if ((imptype = dynamic_cast<const ImplementorTypeEntry *>(type)) && imptype->designatedInterface() && java_type->actualIndirections()<=1) {
                const InterfaceTypeEntry *ie = imptype->designatedInterface();
                if ((option & UseNativeIds) == 0 || !ie->isNativeIdBased()){
                    s << "qtjambi_cast<";
                    writeTypeInfo(s, java_type, SkipName);
                    s << ">(" << __jni_env << ", " << java_name << ")";
                }else{
                    if(java_type->indirections().size()==0){
                        s << "qtjambi_cast<" << qualified_class_name << "&>(" << __jni_env << ", ";
                    }else{
                        s << "qtjambi_cast<" << qualified_class_name << "*>(";
                    }
                    s << java_name << ")";
                }
            } else if (java_type->isObject() || java_type->isQObject()) {
                if (java_type->isQObject()) {
                    if ((option & UseNativeIds) == 0 || !java_type->typeEntry()->isNativeIdBased()){
                        s << "qtjambi_cast<";
                        writeTypeInfo(s, java_type, SkipName);
                        s << ">(" << __jni_env << ", ";
                        if (java_type->getReferenceType()==MetaType::Reference
                                && !qtjambi_scope.isEmpty()
                                && !java_type->typeEntry()->isNativeIdBased()){
                            if((option & OptionalScope) == OptionalScope)
                                s << "*";
                            s << qtjambi_scope << ", ";
                        }
                        s << java_name << ")";
                    }else{
                        if (java_type->getReferenceType()!=MetaType::NoReference) {
                            s << "qtjambi_cast<" << qualified_class_name << "&>(" << __jni_env << ", " << java_name << ")";
                        }else{
                            s << "qtjambi_cast<" << qualified_class_name << "*>(" << java_name << ")";
                        }
                    }
                } else {
                    if ((option & UseNativeIds) == 0 || !java_type->typeEntry()->isNativeIdBased()){
                        if(complexType && complexType->isGLsync()){
                            s << "QtJambiAPI::convertJavaObjectToNative<__GLsync>(" << __jni_env << ", " << java_name << ")";
                        }else{
                            s << "qtjambi_cast<";
                            writeTypeInfo(s, java_type, SkipName);
                            s << ">(" << __jni_env << ", ";
                            if (java_type->getReferenceType()==MetaType::Reference
                                    && !qtjambi_scope.isEmpty()
                                    && !java_type->typeEntry()->isNativeIdBased()){
                                if((option & OptionalScope) == OptionalScope)
                                    s << "*";
                                s << qtjambi_scope << ", ";
                            }
                            s << java_name << ")";
                        }
                    }else{
                        if (java_type->getReferenceType()!=MetaType::NoReference) {
                            if(java_type->isConstant() && java_type->typeEntry()->qualifiedCppName()=="QMessageLogContext"){
                                s << "qtjambi_cast<const " << qualified_class_name << "&>(" << java_name << ")";
                            }else{
                                s << "qtjambi_cast<" << qualified_class_name << "&>(" << __jni_env << ", " << java_name << ")";
                            }
                        }else{
                            s << "qtjambi_cast<" << qualified_class_name << "*>(" << java_name << ")";
                        }
                    }
                }

            } else {
                // Return values...
                if(!java_type->isConstant() && java_type->getReferenceType()==MetaType::RReference
                        && (java_type->typeEntry()->isQVariant() || java_type->typeEntry()->isQString())){
                    s << "qtjambi_cast<";
                    writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                    s << ">(" << __jni_env << ", " << java_name << ")";
                }else if(!java_type->isConstant() && java_type->getReferenceType()!=MetaType::NoReference){
                    if ((option & UseNativeIds) == 0 || !java_type->typeEntry()->isNativeIdBased()){
                        if(java_type->typeEntry()==TypeDatabase::instance()->qvariantType()){
                            s << "QtJambiAPI::convertJavaObjectToNativeReference<QVariant>(" << __jni_env << ", " << java_name << ")";
                        }else if(java_type->typeEntry()==TypeDatabase::instance()->qstringType()){
                            s << "QtJambiAPI::convertJavaObjectToNativeReference<QString>(" << __jni_env << ", " << java_name << ")";
                        }else if(java_type->typeEntry()==TypeDatabase::instance()->qcharType()){
                            s << "QtJambiAPI::convertJavaObjectToNativeReference<QChar>(" << __jni_env << ", " << java_name << ")";
                        }else{
                            s << "qtjambi_cast<";
                            writeTypeInfo(s, java_type, SkipName);
                            s << ">(" << __jni_env << ", " << java_name << ")";
                        }
                    }else{
                        s << "qtjambi_cast<" << qualified_class_name << "&>(" << __jni_env << ", " << java_name << ")";
                    }
                }else if (argument_index == 0) {
                    if ((option & UseNativeIds) == 0 || !java_type->typeEntry()->isNativeIdBased()){
                        //s << "QtJambiAPI::convertJavaObjectToNative(" << __jni_env << ", " << java_name << ")";
                        s << "qtjambi_cast<";
                        writeTypeInfo(s, java_type, SkipName);
                        s << ">(" << __jni_env << ", " << java_name << ")";
                    }else{
                        s << "reinterpret_value_cast<"
                          << qualified_class_name;
                        if(java_type->indirections().size()>1){
                            s << " " << QString(java_type->indirections().size()-1, '*');
                        }
                        s << ">(qtjambi_cast<" << qualified_class_name << "*>(" << java_name << "))";
                    }
                } else {
                    if ((option & UseNativeIds) == 0 || !java_type->typeEntry()->isNativeIdBased()) {
                        s << "qtjambi_cast<";
                        writeTypeInfo(s, java_type, SkipName);
                        s << ">(" << __jni_env << ", " << java_name << ")";
                    } else if(java_type->indirections().size()==0 && (java_type->isConstant() || java_type->getReferenceType()==MetaType::NoReference) && hasPublicDefaultConstructor(java_type)){
                        s << "qtjambi_cast<";
                        if(java_type->indirections().size()==0 && java_type->getReferenceType()==MetaType::Reference){
                            s << "const ";
                        }
                        s << qualified_class_name;
                        if(java_type->indirections().size()>1){
                            s << " " << QString(java_type->indirections().size()-1, '*');
                        }else if(java_type->getReferenceType()==MetaType::Reference){
                            s << "&";
                        }
                        s << ">(" << java_name << ")";
                    } else {
                        s << "qtjambi_cast<" << qualified_class_name << "&>(" << __jni_env << ", " << java_name << ")";
                    }
                }
            }
        }

        if((option & OptionalScope) == OptionalScope){
            Option _option = Option(SkipName | ExcludeReference);
            if (java_type->isPrimitive() || java_type->isPrimitiveChar()) {
                _option = Option(_option | ExcludeConst);
            }
            if(java_type->indirections().isEmpty() &&
                    (java_type->getReferenceType()==MetaType::Reference
                     || (complexType && (complexType->isObject() || complexType->isInterface()) && !complexType->hasPublicDefaultAssignment()))){
                if(java_type->isQObject() || !complexType || (!complexType->hasPublicDefaultAssignment()
                                                              && !(complexType->hasPublicMoveAssignment() && complexType->hasPublicCopyConstructor())
                                                              && !(complexType->isDestructorPublic() && complexType->hasPublicCopyConstructor()))){
                    if(java_type->isConstant()){
                        s << INDENT << qt_name << " = const_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "*>(&" << convertLine << ");" << '\n';
                    }else{
                        s << INDENT << qt_name << " = &" << convertLine << ";" << '\n';
                    }
                }else{
                    s << INDENT << "if(" << qt_name << "){" << '\n';
                    if(complexType->hasPublicDefaultAssignment()){
                        INDENTATION(INDENT);
                        s << INDENT << "*reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "*>(" << qt_name << ") = " << convertLine << ";" << '\n';
                    }else if(complexType->hasPublicMoveAssignment() && complexType->hasPublicCopyConstructor()){
                        INDENTATION(INDENT);
                        s << INDENT << "*reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "*>(" << qt_name << ") = " << java_type->typeEntry()->qualifiedCppName() << "(" << convertLine << ");" << '\n';
                    }else /*if(complexType->isDestructorPublic() && complexType->hasPublicCopyConstructor())*/ {
                        INDENTATION(INDENT);
                        s << INDENT << "reinterpret_cast<";
                        writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                        s << "*>(" << qt_name << ")->~" << java_type->typeEntry()->qualifiedCppName().split("::").last() << "();" << '\n';
                        s << INDENT << "new (" << qt_name << ") " << java_type->typeEntry()->qualifiedCppName() << "(" << convertLine << ");" << '\n';
                    }
                    s << INDENT << "}else{" << '\n';
                    {
                        INDENTATION(INDENT);
                        if(java_type->isConstant()){
                            s << INDENT << qt_name << " = const_cast<";
                            writeTypeInfo(s, java_type, Option(SkipName | ForceValueType));
                            s << "*>(&" << convertLine << ");" << '\n';
                        }else{
                            s << INDENT << qt_name << " = &" << convertLine << ";" << '\n';
                        }
                    }
                    s << INDENT << "}" << '\n';
                }
                semiRequired = false;
            }else{
                if(java_type->indirections().isEmpty()){
                    if((java_type->typeEntry()->isComplex() && dynamic_cast<const ComplexTypeEntry*>(java_type->typeEntry())->hasPublicDefaultConstructor())
                            || java_type->isContainer()
                            || java_type->isPrimitive()
                            || java_type->isPrimitiveChar()
                            || java_type->isEnum()
                            || java_type->isFlags()
                            || java_type->isQString()
                            || java_type->isQVariant()){
                        s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                        {
                            INDENTATION(INDENT);
                            s << INDENT;
                            writeTypeInfo(s, java_type, _option);
                            s << "* _" << qt_name << " = new ";
                            writeTypeInfo(s, java_type, _option);
                            s << ";" << '\n';
                            s << INDENT << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                            s << INDENT << qt_name << " = _" << qt_name << ";" << '\n';
                        }
                        s << INDENT << "}" << '\n';
                    }else{
                        bool isMetaTypeRegistered = false;
                        if(java_type->typeEntry()->isComplex()){
                            const ComplexTypeEntry* ctype = dynamic_cast<const ComplexTypeEntry*>(java_type->typeEntry());
                            if(ctype->isInterface()){
                                const ComplexTypeEntry* original = static_cast<const InterfaceTypeEntry*>(ctype)->origin();
                                if(!original->skipMetaTypeRegistration() && !original->hasPureVirtualFunctions()){
                                    isMetaTypeRegistered = original->isValue()
                                                            || ((original->hasPublicCopyConstructor()
                                                                   || original->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                               && (original->hasPublicDefaultConstructor()
                                                                   || original->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                               && (original->isDestructorPublic()
                                                                   || original->customDestructor().hasCode())
                                                                && !original->skipMetaTypeRegistration());
                                }
                            }else if(!ctype->skipMetaTypeRegistration() && !ctype->hasPureVirtualFunctions()){
                                isMetaTypeRegistered = ctype->isValue()
                                                            || ((ctype->hasPublicCopyConstructor()
                                                                   || ctype->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                               && (ctype->hasPublicDefaultConstructor()
                                                                   || ctype->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                               && (ctype->isDestructorPublic()
                                                                   || ctype->customDestructor().hasCode())
                                                                && !ctype->skipMetaTypeRegistration());
                            }
                        }
                        if(isMetaTypeRegistered){
                            s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                            {
                                INDENTATION(INDENT);
                                {
                                    s << INDENT << "QMetaType metaType = QMetaType::fromType<" << qualified_class_name << ">();" << '\n';
                                    s << INDENT << "if(metaType.iface() && metaType.iface()->defaultCtr){" << '\n';
                                    {
                                        INDENTATION(INDENT);
                                        s << INDENT << "void* _" << qt_name << " = metaType.create();" << '\n';
                                        s << INDENT << qtjambi_scope << "->addDeletion(metaType, _" << qt_name << ");" << '\n';
                                        s << INDENT << qt_name << " = _" << qt_name << ";" << '\n';
                                    }
                                    s << INDENT << "}" << '\n';
                                }
                            }
                            s << INDENT << "}" << '\n';
                        }else{
                            s << INDENT << "Q_UNUSED(" << qtjambi_scope << ")" << '\n';
                        }
                    }
                }else{
                    s << INDENT << "if(" << qtjambi_scope << " && !" << qt_name << "){" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "void** _" << qt_name << " = new void*;" << '\n';
                        s << INDENT << qtjambi_scope << "->addDeletion(_" << qt_name << ");" << '\n';
                        s << INDENT << qt_name << " = _" << qt_name << ";" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                s << INDENT << "if(!" << qt_name << ")" << '\n' << INDENT << "    return false;" << '\n';
                s << INDENT << "*reinterpret_cast<";
                writeTypeInfo(s, java_type, _option);
                s << "*>(" << qt_name << ") = " << convertLine;
            }
        }else{
            if((option & DirectReturn) == DirectReturn){
                s << INDENT << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!qt_name.isEmpty())
                    s << INDENT << qt_name << " = ";
            }else{
                bool done = false;
                if (java_type->isSmartPointer()) {
                    const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(java_type->typeEntry());
                    switch(pentry->type()){
                    //case SmartPointerTypeEntry::unique_ptr:
                    case SmartPointerTypeEntry::QScopedPointer:
                    if(java_type->instantiations().size()>0){
                        s << INDENT;
                        writeTypeInfo(s, java_type->instantiations()[0], SkipName);
                        s << "* " << qt_name << " = ";
                        done = true;
                        invalidate = lang==TS::ShellCode;
                    }
                        break;
                    default:
                        break;
                    }
                }
                if(!done){
                    s << INDENT;
                    if(java_type->isFunctional()){
                        writeTypeInfo(s, java_type, Option(ExcludeReference | SkipName));
                    }else if(java_type->getReferenceType()==MetaType::RReference && java_type->hasNativeId()){
                        writeTypeInfo(s, java_type, Option(ExcludeReference | SkipName));
                        if(java_type->indirections().isEmpty())
                            s << "&";
                    }else{
                        writeTypeInfo(s, java_type, SkipName); //ForceConstReference
                    }
                    s << ' ' << qt_name << " = ";
                }
            }
            s << convertLine;
        }
    }
    if(parenRequired){
        s << ")";
    }
    if(semiRequired){
        s << ";" << '\n';
    }
    if(invalidate){
        s << INDENT << "QTJAMBI_FORCED_INVALIDATE_AFTER_USE(" << __jni_env << ", " << java_name << ");" << '\n';
    }
    return false;
}

static int nativePointerType(const MetaType *java_type) {
    Q_ASSERT(java_type);
    Q_ASSERT(java_type->isNativePointer());

    if (!java_type->typeEntry()->isPrimitive() && !java_type->typeEntry()->isQChar())
        return int(QNativePointer::Type::Pointer);

    if (java_type->indirections().size() > 1)
        return int(QNativePointer::Type::Pointer);

    static const QMap<QString, int> types{
        {QLatin1String("boolean"), int(QNativePointer::Type::Boolean)},
        {QLatin1String("byte"),    int(QNativePointer::Type::Byte)},
        {QLatin1String("char"),    int(QNativePointer::Type::Char)},
        {QLatin1String("short"),   int(QNativePointer::Type::Short)},
        {QLatin1String("int"),     int(QNativePointer::Type::Int)},
        {QLatin1String("long"),    int(QNativePointer::Type::Long)},
        {QLatin1String("float"),   int(QNativePointer::Type::Float)},
        {QLatin1String("double"),  int(QNativePointer::Type::Double)}
    };

    QString targetLangName = java_type->typeEntry()->targetLangName();
    if (!types.contains(targetLangName))
        return int(QNativePointer::Type::Pointer);

    return types[targetLangName];
}

static const QString nativePointerTypeString(const MetaType *java_type) {
    int type = nativePointerType(java_type);

    static const QHash<int, QString> macrodef{
        {int(QNativePointer::Type::Boolean), QLatin1String("QNativePointer::Type::Boolean")},
        {int(QNativePointer::Type::Byte),    QLatin1String("QNativePointer::Type::Byte")},
        {int(QNativePointer::Type::Char),    QLatin1String("QNativePointer::Type::Char")},
        {int(QNativePointer::Type::Short),   QLatin1String("QNativePointer::Type::Short")},
        {int(QNativePointer::Type::Int),     QLatin1String("QNativePointer::Type::Int")},
        {int(QNativePointer::Type::Long),    QLatin1String("QNativePointer::Type::Long")},
        {int(QNativePointer::Type::Float),   QLatin1String("QNativePointer::Type::Float")},
        {int(QNativePointer::Type::Double),  QLatin1String("QNativePointer::Type::Double")},
        {int(QNativePointer::Type::Pointer), QLatin1String("QNativePointer::Type::Pointer")},
        {int(QNativePointer::Type::String),  QLatin1String("QNativePointer::Type::String")}
    };

    if(macrodef.contains(type))
        return macrodef[type];

    return QString("%1").arg(type);
}

bool CppImplGenerator::writeQtToJava(QTextStream &s,
                                     const MetaType *java_type,
                                     const QString &qt_name,
                                     const QString &java_name,
                                     const MetaFunction *java_function,
                                     const MetaFunctional *java_functional,
                                     int argument_index,
                                     Option option,
                                     const QString& __jni_env,
                                     const QString& qtjambi_scope,
                                     const QString& this_nativeId) {
    // Conversion to Java: Native code for return values, shell code for arguments
    TS::Language lang = argument_index == 0 ? TS::NativeCode : TS::ShellCode;
    if(writeConversionRule(s, lang, java_function, java_functional, argument_index, qt_name, java_name, option, __jni_env, qtjambi_scope))
        return true;

    QScopedPointer<Indentation> indentationPointer;
    bool semiRequired = (option & NoTmpVariable) != NoTmpVariable || !java_name.isEmpty();
    if (!java_type) {
        QString functionName;
        if(java_function){
            functionName = java_function->implementingClass()->qualifiedCppName()+"::"+java_function->name();
        }else if(java_functional){
            if(java_functional->enclosingClass())
                functionName = java_functional->enclosingClass()->name();
            functionName += java_functional->name();
        }else{
            functionName = "unknown";
        }
        QString warn = QString("no conversion possible for argument '%1' in function '%2' for "
                               "language '%3'")
                       .arg(argument_index)
                       .arg(functionName)
                       .arg(int(lang));
        ReportHandler::warning(warn);
        return true;
    }
    if(java_type->isNativePointer()){
        QString functionName;
        if(java_function){
            functionName = java_function->implementingClass()->qualifiedCppName()+"::"+java_function->name();
        }else if(java_functional){
            if(java_functional->enclosingClass())
                functionName = java_functional->enclosingClass()->name();
            functionName += java_functional->name();
        }else{
            functionName = "unknown";
        }
        ReportHandler::debugFull(QString("native pointer pattern for '%1'  %2")
                                 .arg(java_type->cppSignature(), functionName));
    }

    if (java_type->isArray()) { // jniTypeName(java_type)
        MetaType *elementType = java_type->arrayElementType();
        Q_ASSERT(elementType);
        if(elementType->isNativePointer()){
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << jniName(elementType, option) << " " << java_name << " = ";
            }
            s << "QtJambiAPI::convertNativeToQNativePointer(" << __jni_env << ", ";
            if (elementType->getReferenceType()==MetaType::Reference)
                s << "&";
            int actualIndirections = elementType->actualIndirections() + java_type->arrayElementCounts().size();
            if(actualIndirections==0 && elementType->typeEntry()->isAlias() && static_cast<const TS::AliasTypeEntry*>(elementType->typeEntry())->getHasIndirections()){
                ++actualIndirections;
            }
            s << qt_name << ", " << nativePointerTypeString(elementType) << ", ";
            if(java_type->arrayElementCounts()[0].first==0)
                s << java_type->arrayElementCounts()[0].second;
            else
                s << java_type->arrayElementCounts()[0].first;
            s << ", " << actualIndirections << ")";
        }else if((elementType->isPrimitive() || elementType->isPrimitiveChar()) && java_type->arrayElementCounts().size()==1){
            s << INDENT;
            QString arrayType = jniName(java_type, option);
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << arrayType << " " << java_name << " = ";
            }
            s << "qtjambi_cast<" << arrayType << ">(" << __jni_env << ", " << qt_name << ")";
        }else{
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jobjectArray " << java_name << " = ";
            }
            s << "qtjambi_cast<jobjectArray>(" << __jni_env << ", " << qt_name << ")";
        }
        // end of (java_type->isArray())
    } else if(java_type->isContainer() && static_cast<const ContainerTypeEntry *>(java_type->typeEntry())->type()==ContainerTypeEntry::std_array){
        const MetaType *elementType = java_type->instantiations()[0];
        QString sizeExpression = java_type->instantiations()[1]->typeEntry()->name();
        Q_ASSERT(elementType);
        if(elementType->isNativePointer()){
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << jniName(elementType, option) << " " << java_name << " = ";
            }
            s << "QtJambiAPI::convertNativeToQNativePointer(" << __jni_env << ", ";
            int actualIndirections = elementType->actualIndirections() + 1;
            if(actualIndirections==0 && elementType->typeEntry()->isAlias() && static_cast<const TS::AliasTypeEntry*>(elementType->typeEntry())->getHasIndirections()){
                ++actualIndirections;
            }
            s << qt_name << ".data(), " << nativePointerTypeString(elementType) << ", " << sizeExpression << ", " << actualIndirections << ")";
        }else if(elementType->isPrimitive() || elementType->isPrimitiveChar()){
            s << INDENT;
            QString jniElementType = jniName(elementType, option);
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << jniElementType << "Array " << java_name << " = ";
            }
            s << "qtjambi_cast<" << jniElementType << "Array>(" << __jni_env << ", " << qt_name << ")";
        }else{
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jobjectArray " << java_name << " = ";
            }
            s << "qtjambi_cast<jobjectArray>(" << __jni_env << ", " << qt_name << ")";
        }
        // end of std::array
    } else if (java_type->isInitializerList()) {
        Q_ASSERT(java_type->instantiations().size()>0);
        const MetaType *elementType = java_type->instantiations().at(0);
        if(elementType->isPrimitive() || elementType->isPrimitiveChar()){
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << jniName(java_type, option) << " " << java_name << " = ";
            }
            s << "qtjambi_cast<" << jniName(java_type, option) << ">(" << __jni_env << ", ";
            if(!qtjambi_scope.isEmpty() && !elementType->isConstant()){
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", ";
            }
            s << qt_name << ")";
        }else{
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jobjectArray " << java_name << " = ";
            }
            s << "qtjambi_cast<jobjectArray>(" << __jni_env << ", ";
            if(!qtjambi_scope.isEmpty()){
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", ";
            }
            s << qt_name << ")";
        }
        // end of std::initializer_list
    } else if (java_type->isQSpan()) {
        s << INDENT;
        QString jtype = jniName(java_type, option);
        if((option & DirectReturn) == DirectReturn){
            s << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!java_name.isEmpty())
                s << java_name << " = ";
        }else{
            s << jtype << " " << java_name << " = ";
        }
        Q_ASSERT(java_type->instantiations().size()>0);
        const MetaType *elementType = java_type->instantiations().at(0);
        if(elementType->isConstant() && argument_index==0){
            s << "qtjambi_cast<" << jtype << ">(" << __jni_env << ", std::move(" << qt_name << "))";
        }else{
            s << "qtjambi_cast<" << jtype << ">(" << __jni_env << ", ";
            if(argument_index==0 && !elementType->isConstant() && !qtjambi_scope.isEmpty()){
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", ";
            }
            s << qt_name << ")";
        }
        // end of QSpan
    } else if (java_type->isPrimitive()) {
        const PrimitiveTypeEntry *type =
            static_cast<const PrimitiveTypeEntry *>(java_type->typeEntry());
        Q_ASSERT(type);
        s << INDENT;
        if((option & DirectReturn) == DirectReturn){
            s << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!java_name.isEmpty())
                s << java_name << " = ";
        }else{
            if (option & BoxedPrimitive) {
                s << "jobject " << java_name << " = ";
            }else{
                s << type->jniName() <<  " " << java_name << " = ";
            }
        }
        if (option & BoxedPrimitive) {
            s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
        } else {
            QString javaType;
            QString jniType;
            QString newType;
            if(java_function)
                newType = java_function->typeReplaced(0, &javaType, &jniType);
            if(!jniType.isEmpty())
                s << jniType << "(" << qt_name << ")";
            else if(newType.isEmpty()){
                s << type->jniName() << "(" << qt_name << ")";
            }else{
                if(!javaType.isEmpty())
                    newType = jniName(javaType);
                else
                    newType = jniName(newType);
                if(newType=="jboolean"
                        || newType=="jint"
                        || newType=="jdouble"
                        || newType=="jfloat"
                        || newType=="jchar"
                        || newType=="jlong"
                        || newType=="jbyte"
                        || newType=="jshort")
                    s << newType << "(" << qt_name << ")";
            }
        }
        // end of primitive types
    } else if (java_type->isQString()
               || java_type->isCharString()
               || java_type->isQStringRef()
               || java_type->isQStringView()
               || java_type->isQAnyStringView()
               || java_type->isQUtf8StringView()
               || java_type->isQLatin1String()
               || java_type->isQLatin1StringView()
               || java_type->typeEntry()->isStdStringBased()
               || java_type->typeEntry()->isStdStringViewBased()) {
        if(java_type->isQString() && !java_type->typeEntry()->isQString()){
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jobject " << java_name << " = ";
            }
            s << "qtjambi_cast<jcoreobject>(" << __jni_env << ", ";
            if(!java_type->isConstant()
                   && java_type->getReferenceType()==MetaType::NoReference
                   && java_type->indirections().isEmpty()){
                s << "std::move(" << qt_name << "))";
            }else{
                if((option & InvalidateAfterUseByScope) == InvalidateAfterUseByScope && !qtjambi_scope.isEmpty()){
                    // QString&/QString* invalidated after use: the cast with scope registers the wrapper
                    if((option & OptionalScope) == OptionalScope)
                        s << "*";
                    s << qtjambi_scope << ", ";
                }
                s << qt_name << ")";
            }
        }else{
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jstring " << java_name << " = ";
            }
            s << "qtjambi_cast<jstring>(" << __jni_env << ", " << qt_name << ")";
        }
        // end of strings
    } else if (java_type->isQChar()) {
        if(java_type->typeEntry()->isQChar()){
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                if (option & BoxedPrimitive) {
                    s << "jobject " << java_name << " = ";
                }else{
                    s << "jchar " << java_name << " = ";
                }
            }
            if (option & BoxedPrimitive) {
                s << "QtJambiAPI::toJavaCharacterObject("
                    << __jni_env
                    << qt_name << ".unicode())";
            }else{
                s << qt_name << ".unicode()";
            }
        }else{
            s << INDENT;
            if((option & DirectReturn) == DirectReturn){
                s << "return ";
            }else if((option & NoTmpVariable) == NoTmpVariable){
                if(!java_name.isEmpty())
                    s << java_name << " = ";
            }else{
                s << "jobject " << java_name << " = ";
            }
            s << "QtJambiAPI::convertQCharToJavaObject(" << __jni_env << ", " << qt_name << ")";
        }
        // end of QChar
    } else if (java_type->isIntegerFlags()
               || ((option & EnumAsInts)
                   && java_type->isFlags()
                   && java_type->indirections().isEmpty()
                   && (java_type->getReferenceType()!=MetaType::Reference || java_type->isConstant()))) {
        s << INDENT;
        if((option & DirectReturn) == DirectReturn){
            s << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!java_name.isEmpty())
                s << java_name << " = ";
        }else{
            if (option & BoxedPrimitive) {
                s << "jobject " << java_name << " = ";
            }else if((option & EnumAsInts)){
                s << "jint " << java_name << " = ";
            }else{
                s << java_type->typeEntry()->jniName() << " " << java_name << " = ";
            }
        }
        if (option & BoxedPrimitive) {
            s << "QtJambiAPI::toJavaIntegerObject(" << __jni_env << ", " << qt_name << ")";
        } else {
            s << qt_name;
        }
        // end of QFlags to int
    } else if (java_type->isIntegerEnum()
               || ((option & EnumAsInts)
                   && java_type->isEnum()
                   && java_type->indirections().isEmpty()
                   && (java_type->getReferenceType()!=MetaType::Reference || java_type->isConstant()))) {
        s << INDENT;
        if((option & DirectReturn) == DirectReturn){
            s << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!java_name.isEmpty())
                s << java_name << " = ";
        }else{
            if (option & BoxedPrimitive) {
                s << "jobject " << java_name << " = ";
            }else{
                if((option & EnumAsInts)){
                    switch(reinterpret_cast<const EnumTypeEntry*>(java_type->typeEntry())->size()){
                    case 8:  s << "jbyte " << java_name << " = "; break;
                    case 16: s << "jshort " << java_name << " = "; break;
                    case 64: s << "jlong " << java_name << " = "; break;
                    default: s << "jint " << java_name << " = "; break;
                    }
                }else{
                    s << java_type->typeEntry()->jniName() << " " << java_name << " = ";
                }
            }
        }
        if (option & BoxedPrimitive) {
            s << "qtjambi_from_";
            switch(reinterpret_cast<const EnumTypeEntry*>(java_type->typeEntry())->size()){
            case 8:  s << "byte"; break;
            case 16: s << "short"; break;
            case 64: s << "long"; break;
            default: s << "int"; break;
            }
            s << "(" << __jni_env << ", " << qt_name << ")";
        } else {
            if(java_type->typeEntry()->isScopedEnum()){
                switch(reinterpret_cast<const EnumTypeEntry*>(java_type->typeEntry())->size()){
                case 8:  s << "jbyte"; break;
                case 16: s << "jshort"; break;
                case 64: s << "jlong"; break;
                default: s << "jint"; break;
                }
                s << "(" << qt_name << ")";
            }else{
                s << qt_name;
            }
        }

        // end of enum to int
    } else {
        s << INDENT;
        if((option & DirectReturn) == DirectReturn){
            s << "return ";
        }else if((option & NoTmpVariable) == NoTmpVariable){
            if(!java_name.isEmpty())
                s << java_name << " = ";
        }else{
            s << "jobject " << java_name << " = ";
        }
        if (java_type->isContainer()) {
            const ContainerTypeEntry *type = static_cast<const ContainerTypeEntry *>(java_type->typeEntry());
            if (type->type() == ContainerTypeEntry::ListContainer
                    || type->type() == ContainerTypeEntry::std_vector
                    || type->type() == ContainerTypeEntry::ByteArrayListContainer
                    || type->type() == ContainerTypeEntry::QVulkanInfoVectorContainer
                    || type->type() == ContainerTypeEntry::VectorContainer
                    || type->type() == ContainerTypeEntry::QTypedArrayDataContainer
                    || type->type() == ContainerTypeEntry::QArrayDataContainer
                    || type->type() == ContainerTypeEntry::StringListContainer
                    || type->type() == ContainerTypeEntry::LinkedListContainer
                    || type->type() == ContainerTypeEntry::StackContainer
                    || type->type() == ContainerTypeEntry::SetContainer
                    || type->type() == ContainerTypeEntry::QueueContainer
                ) {
                s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
                if(!qtjambi_scope.isEmpty()
                        && !java_type->isConstant()
                        && java_type->getReferenceType()==MetaType::Reference){
                    if((option & OptionalScope) == OptionalScope)
                        s << "*";
                    s << qtjambi_scope << ", &" << qt_name << ")";
                }else if(!java_type->isConstant()
                       && java_type->getReferenceType()==MetaType::NoReference
                       && java_type->indirections().isEmpty()){
                    s << "std::move(" << qt_name << "))";
                }else{
                    s << qt_name << ")";
                }
            } else if (type->type() == ContainerTypeEntry::MultiMapContainer
                       || type->type() == ContainerTypeEntry::MultiHashContainer
                       || type->type() == ContainerTypeEntry::MapContainer
                       || type->type() == ContainerTypeEntry::HashContainer) {
                s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
                if(!qtjambi_scope.isEmpty()
                        && !java_type->isConstant()
                        && java_type->getReferenceType()==MetaType::Reference){
                    if((option & OptionalScope) == OptionalScope)
                        s << "*";
                    s << qtjambi_scope << ", &" << qt_name << ")";
                }else if(!java_type->isConstant()
                       && java_type->getReferenceType()==MetaType::NoReference
                       && java_type->indirections().isEmpty()){
                    s << "std::move(" << qt_name << "))";
                }else{
                    s << qt_name << ")";
                }
            } else if (type->type() == ContainerTypeEntry::std_atomic
                       || type->type() == ContainerTypeEntry::std_optional
                       || type->type() == ContainerTypeEntry::PairContainer
                       || type->type() == ContainerTypeEntry::QDBusReplyContainer
                       || type->type() == ContainerTypeEntry::QQmlListPropertyContainer
                       || type->type() == ContainerTypeEntry::QPropertyBindingContainer
                       || type->type() == ContainerTypeEntry::QBindableContainer
                       || type->type() == ContainerTypeEntry::QModelRoleDataSpanContainer) {
                if(!java_type->isConstant()
                                     && java_type->getReferenceType()==MetaType::NoReference
                                     && java_type->indirections().isEmpty()){
                    s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "))";
                }else{
                    s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
                }
            } else if (type->type() == ContainerTypeEntry::std_chrono
                       || type->type() == ContainerTypeEntry::std_chrono_template){
                if(!java_type->isConstant()
                                     && java_type->getReferenceType()==MetaType::NoReference
                                     && java_type->indirections().isEmpty()){
                    s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "))";
                }else{
                    s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
                }
            } else {
                s << "0";
                ReportHandler::warning(QString("unable to generate container type %1, type=%2")
                                       .arg(java_type->name()).arg(type->type()));
            }
            // end of containers
        } else if (java_type->isQVariant()) {
            if(!java_type->typeEntry()->isQVariant()){
                s << "qtjambi_cast<jcoreobject>(" << __jni_env << ", ";
                if(!java_type->isConstant()
                       && java_type->getReferenceType()==MetaType::NoReference
                       && java_type->indirections().isEmpty()){
                    s << "std::move(" << qt_name << "))";
                }else{
                    if((option & InvalidateAfterUseByScope) == InvalidateAfterUseByScope && !qtjambi_scope.isEmpty()){
                        // QVariant&/QVariant* invalidated after use: the cast with scope registers the wrapper
                        if((option & OptionalScope) == OptionalScope)
                            s << "*";
                        s << qtjambi_scope << ", ";
                    }
                    s << qt_name << ")";
                }
            }else if(!java_type->isConstant()
                     && java_type->getReferenceType()==MetaType::NoReference
                     && java_type->indirections().isEmpty()){
                s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "))";
            }else{
                s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
            }
            // end of QVariant
        } else if (java_type->isFunctional()) {
            const FunctionalTypeEntry* funEntry = static_cast<const FunctionalTypeEntry*>(java_type->typeEntry());
            QString registeredName;
            if(funEntry->getUsing().isEmpty()){
                registeredName = funEntry->normalizedSignature();
            }else{
                registeredName = funEntry->name();
            }
            if(funEntry->isFunctionPointer() || java_type->actualIndirections()>0)
                s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ", \"" << registeredName << "\")";
            else
                s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "), \"" << registeredName << "\")";
            // end of functional
        } else if (java_type->isSmartPointer() && java_type->instantiations().size()==1) {
            s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
            // end of smart pointers
        } else if (java_type->isJObjectWrapper()
                   || java_type->isTargetLangEnum()
                   || java_type->isTargetLangFlags()
                   || java_type->typeEntry()->isQMetaObjectType()
                   || java_type->typeEntry()->isQMessageLogContextType()) {
            s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
            // end of enums and flags and QMetaObject
        }else if (java_type->typeEntry()->isQMetaObjectConnectionType()) {
            if(!java_type->isConstant()
                                   && java_type->getReferenceType()==MetaType::NoReference
                                   && java_type->indirections().isEmpty()){
                s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "))";
            }else{
                s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
            }
            // end of QMetaObject::Connection
        } else if(java_type->typeEntry()->isComplex() && static_cast<const ComplexTypeEntry*>(java_type->typeEntry())->isGLsync()){
            s << "QtJambiAPI::convertNativeToJavaObjectAsWrapper(" << __jni_env << ", static_cast<const void *>(" << (java_type->getReferenceType()==MetaType::Reference ? "&" : "")
              << qt_name << "), Java::QtGui::GLsync::getClass(" << __jni_env << "))";
            // end of GLsync
        } else if(java_type->typeEntry()->isComplex()
                  && static_cast<const ComplexTypeEntry*>(java_type->typeEntry())->isQModelIndex()
                  && java_type->getReferenceType()==MetaType::Reference
                  && argument_index > 0
                  && !(option & NoTmpVariable)){
            s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
            if((option & OptionalScope) == OptionalScope)
                s << "*";
            s << qtjambi_scope;
            s << ", " << qt_name << ")";
            // end of QModelIndex
        } else if (java_type->isNativePointer()) {
            s << "QtJambiAPI::convertNativeToQNativePointer(" << __jni_env << ", ";
            if (java_type->getReferenceType()==MetaType::Reference)
                s << "&";
            s << qt_name << ", " << nativePointerTypeString(java_type);
            int actualIndirections = java_type->actualIndirections();
            if(actualIndirections==0 && java_type->typeEntry()->isAlias() && static_cast<const TS::AliasTypeEntry*>(java_type->typeEntry())->getHasIndirections()){
                ++actualIndirections;
            }
            s << ", 1, " << actualIndirections << ")";
            // end of native pointer
        } else if (java_type->isIterator()) {
            const IteratorTypeEntry* iteratorType = static_cast<const IteratorTypeEntry*>(java_type->typeEntry());
            bool found = false;
            if(java_type->iteratorInstantiations().size()==2){
                writeQAssociativeIteratorFunction(s, java_type,
                                       java_type->iteratorInstantiations().at(0),
                                       java_type->iteratorInstantiations().at(1),
                                       qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                found = true;
            }else if(java_type->iteratorInstantiations().size()==1){
                writeQSequentialIteratorFunction(s, java_type,
                                       java_type->iteratorInstantiations().at(0),
                                       qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                found = true;
            }
            if(!found && java_function && java_function->declaringClass()){
                if(MetaClass * iteratorClass = java_function->declaringClass()->findIterator(iteratorType)){
                    if(iteratorClass->templateBaseClassInstantiations().size()==1){
                        QScopedPointer<MetaType> copy(java_type->copy());
                        copy->setConstant(false);
                        copy->setReferenceType(MetaType::NoReference);
                        copy->setIndirections(QList<bool>());
                        if(iteratorClass->enclosingClass())
                            copy->setTypeEntry(iteratorClass->enclosingClass()->typeEntry());
                        if(java_function->declaringClass()->templateBaseClass())
                            copy->setTypeEntry(java_function->declaringClass()->templateBaseClass()->typeEntry());
                        copy->setInstantiations(iteratorClass->templateBaseClassInstantiations());
                        copy->setArrayElementCounts({});
                        copy->setArrayElementType(nullptr);
                        copy->setForceBoxedPrimitives(true);
                        MetaBuilder::decideUsagePattern(copy.data());
                        writeQSequentialIteratorFunction(s, copy.data(), java_function->declaringClass()->templateBaseClassInstantiations().at(0), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                        found = true;
                    }else{
                        for(const MetaFunction *function : iteratorClass->functions()){
                            if(function->operatorType()==OperatorType::Times && function->type() && function->arguments().isEmpty() && function->isConstant()){
                                writeQSequentialIteratorFunction(s, java_type, function->type(), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                                found = true;
                                break;
                            }
                        }
                    }
                }
            }
            if(!found && iteratorType->containerType()){
                if(MetaClass * containerClass = m_classes.findClass(iteratorType->containerType()->qualifiedCppName())){
                    if(containerClass->templateBaseClass() && containerClass->templateBaseClass()->typeEntry()->isContainer()){
                        const ContainerTypeEntry* containerType = static_cast<const ContainerTypeEntry*>(containerClass->templateBaseClass()->typeEntry());
                        if(containerType->type()==ContainerTypeEntry::MapContainer
                            || containerType->type()==ContainerTypeEntry::MultiMapContainer
                            || containerType->type()==ContainerTypeEntry::HashContainer
                                || containerType->type()==ContainerTypeEntry::MultiHashContainer){
                            if(containerClass->templateBaseClassInstantiations().size()==2){
                                QScopedPointer<MetaType> copy(java_type->copy());
                                copy->setConstant(false);
                                copy->setReferenceType(MetaType::NoReference);
                                copy->setIndirections(QList<bool>());
                                copy->setTypeEntry(containerClass->templateBaseClass()->typeEntry());
                                copy->setInstantiations(containerClass->templateBaseClassInstantiations());
                                copy->setArrayElementCounts({});
                                copy->setArrayElementType(nullptr);
                                copy->setForceBoxedPrimitives(true);
                                MetaBuilder::decideUsagePattern(copy.data());
                                writeQAssociativeIteratorFunction(s, copy.data(),
                                                       containerClass->templateBaseClassInstantiations().at(0),
                                                       containerClass->templateBaseClassInstantiations().at(1),
                                                       qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                                found = true;
                            }
                        }else{
                            if(containerClass->templateBaseClassInstantiations().size()==1){
                                QScopedPointer<MetaType> copy(java_type->copy());
                                copy->setConstant(false);
                                copy->setReferenceType(MetaType::NoReference);
                                copy->setIndirections(QList<bool>());
                                copy->setTypeEntry(containerClass->templateBaseClass()->typeEntry());
                                copy->setInstantiations(containerClass->templateBaseClassInstantiations());
                                copy->setArrayElementCounts({});
                                copy->setArrayElementType(nullptr);
                                copy->setForceBoxedPrimitives(true);
                                MetaBuilder::decideUsagePattern(copy.data());
                                writeQSequentialIteratorFunction(s, copy.data(), containerClass->templateBaseClassInstantiations().at(0), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                                found = true;
                            }
                        }
                    }
                }else{
                    if(java_function
                            && java_function->declaringClass()
                            && java_type->originalTypeDescription()==java_function->declaringClass()->baseClassName()+"::"+iteratorType->name()){
                        if(java_function->declaringClass()->templateBaseClassInstantiations().size()==1){
                            QScopedPointer<MetaType> copy(java_type->copy());
                            copy->setConstant(false);
                            copy->setReferenceType(MetaType::NoReference);
                            copy->setIndirections(QList<bool>());
                            if(java_function->declaringClass()->templateBaseClass())
                                copy->setTypeEntry(java_function->declaringClass()->templateBaseClass()->typeEntry());
                            copy->setInstantiations(java_function->declaringClass()->templateBaseClassInstantiations());
                            copy->setArrayElementCounts({});
                            copy->setArrayElementType(nullptr);
                            copy->setForceBoxedPrimitives(true);
                            MetaBuilder::decideUsagePattern(copy.data());
                            writeQSequentialIteratorFunction(s, copy.data(), java_function->declaringClass()->templateBaseClassInstantiations().at(0), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                            found = true;
                        }
                    }
                }
            }
            if(!found){
                if(MetaClass * iteratorClass = m_classes.findClass(iteratorType->qualifiedCppName(), MetaClassList::QualifiedCppName)){
                    if(iteratorClass->typeAliasType()){
                        QScopedPointer<MetaType> typeAliasType(iteratorClass->typeAliasType()->copy());
                        if(typeAliasType->indirections().size()==1 && typeAliasType->getReferenceType()==MetaType::NoReference){
                            QList<bool> indirections = typeAliasType->indirections();
                            if(!indirections.isEmpty()){
                                indirections.takeFirst();
                                typeAliasType->setIndirections(indirections);
                            }
                            typeAliasType->setReferenceType(MetaType::Reference);
                            MetaBuilder::decideUsagePattern(typeAliasType.data());
                        }
                        writeQSequentialIteratorFunction(s, java_type, typeAliasType.data(), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                        found = true;
                    }else{
                        for(const MetaFunction *function : iteratorClass->functions()){
                            if(function->operatorType()==OperatorType::Times && function->type() && function->arguments().isEmpty() && function->isConstant()){
                                writeQSequentialIteratorFunction(s, java_type, function->type(), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                                found = true;
                                break;
                            }
                        }
                    }
                }
                if(!found && iteratorType->qualifiedCppName().endsWith("::sentinel")){
                    if(MetaClass * iteratorClass = m_classes.findClass(iteratorType->qualifiedCppName().chopped(8)+"const_iterator", MetaClassList::QualifiedCppName)){
                        if(iteratorClass->typeAliasType()){
                            QScopedPointer<MetaType> typeAliasType(iteratorClass->typeAliasType()->copy());
                            if(typeAliasType->indirections().size()==1 && typeAliasType->getReferenceType()==MetaType::NoReference){
                                QList<bool> indirections = typeAliasType->indirections();
                                if(!indirections.isEmpty()){
                                    indirections.takeFirst();
                                    typeAliasType->setIndirections(indirections);
                                }
                                typeAliasType->setReferenceType(MetaType::Reference);
                                MetaBuilder::decideUsagePattern(typeAliasType.data());
                            }
                            writeQSequentialIteratorFunction(s, java_type, typeAliasType.data(), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                            found = true;
                        }else{
                            for(const MetaFunction *function : iteratorClass->functions()){
                                if(function->operatorType()==OperatorType::Times && function->type() && function->arguments().isEmpty() && function->isConstant()){
                                    writeQSequentialIteratorFunction(s, java_type, function->type(), qt_name, option, __jni_env, qtjambi_scope, this_nativeId);
                                    found = true;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if(!found){
                s << "nullptr /""*unable to create iterator*""/";
            }
            // end of iterator
        } else if (java_type->indirections().isEmpty() && java_type->getReferenceType()!=MetaType::NoReference && !java_type->isConstant()) {
            s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
            if((option & InvalidateAfterUseByScope) == InvalidateAfterUseByScope && !qtjambi_scope.isEmpty()){
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", ";
            }
            s << "&" << qt_name << ")";
            // end of references
        } else {
            bool isMetaTypeRegistered = false;
            if(java_type->typeEntry()->isInterface()){
                const ComplexTypeEntry* original = static_cast<const InterfaceTypeEntry*>(java_type->typeEntry())->origin();
                if(!original->skipMetaTypeRegistration()){
                    isMetaTypeRegistered = original->isValue()
                                                || ((original->hasPublicCopyConstructor()
                                                       || original->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                   && (original->hasPublicDefaultConstructor()
                                                       || original->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                   && (original->isDestructorPublic()
                                                       || original->customDestructor().hasCode())
                                                    && !original->skipMetaTypeRegistration());
                }
            }else if(const ComplexTypeEntry* ctype = dynamic_cast<const ComplexTypeEntry*>(java_type->typeEntry())){
                if(!ctype->skipMetaTypeRegistration()){
                    isMetaTypeRegistered = ctype->isValue()
                                                || ((ctype->hasPublicCopyConstructor()
                                                       || ctype->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                   && (ctype->hasPublicDefaultConstructor()
                                                       || ctype->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                   && (ctype->isDestructorPublic()
                                                       || ctype->customDestructor().hasCode())
                                                    && !ctype->skipMetaTypeRegistration());
                }
            }
            if((option & InvalidateAfterUseByScope) == InvalidateAfterUseByScope
                     && !qtjambi_scope.isEmpty()
                     && java_type->indirections().isEmpty()
                     && java_type->getReferenceType()==MetaType::Reference
                     && java_type->isConstant()){
                // const reference to an object type invalidated after use: pass it as pointer,
                // because the cast with scope only invalidates pointers and non-const references
                s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", &" << qt_name << ")";
            }else if (java_type->indirections().isEmpty() && java_type->getReferenceType()!=MetaType::NoReference && java_type->isConstant() && !isMetaTypeRegistered) {
                s << "qtjambi_cast<jobject>(" << __jni_env << ", &" << qt_name << ")";
            }else if(!java_type->isConstant()
                     && java_type->indirections().isEmpty()
                     && java_type->getReferenceType()==MetaType::NoReference){
                s << "qtjambi_cast<jobject>(" << __jni_env << ", std::move(" << qt_name << "))";
            }else if((option & InvalidateAfterUseByScope) == InvalidateAfterUseByScope
                     && !qtjambi_scope.isEmpty()
                     && java_type->indirections().size()==1
                     && java_type->getReferenceType()==MetaType::NoReference){
                // pointer argument invalidated after use: the cast with scope registers
                // the wrapper for invalidation itself (no QTJAMBI_INVALIDATE_AFTER_USE needed).
                s << "qtjambi_cast<jobject>(" << __jni_env << ", ";
                if((option & OptionalScope) == OptionalScope)
                    s << "*";
                s << qtjambi_scope << ", " << qt_name << ")";
            }else{
                s << "qtjambi_cast<jobject>(" << __jni_env << ", " << qt_name << ")";
            }
            // end of all other types
        }
    }
    if(semiRequired){
        s << ";" << '\n';
    }
    return false;
}

void CppImplGenerator::writeQSequentialIteratorFunction(QTextStream &s,
                              const MetaType *java_type,
                              const MetaType *elementType,
                              const QString& variable,
                              Option option,
                              const QString& __jni_env,
                              const QString& qtjambi_scope,
                              const QString& this_nativeId)
{
    s << "qtjambi_cast<jobject>(" << __jni_env << ", ContainerIterator(std::move(" << variable << "), *__qt_this, " << (this_nativeId.isEmpty() ? "__this" : this_nativeId) << "))";
    Q_UNUSED(java_type)
    Q_UNUSED(elementType)
    Q_UNUSED(option)
    Q_UNUSED(qtjambi_scope)
}

void CppImplGenerator::writeQAssociativeIteratorFunction(QTextStream &s,
                              const MetaType *java_type,
                              const MetaType *keyType,
                              const MetaType *valueType,
                              const QString& variable,
                              Option option,
                              const QString& __jni_env,
                              const QString& qtjambi_scope,
                              const QString& this_nativeId)
{
    s << "qtjambi_cast<jobject>(" << __jni_env << ", ContainerIterator(std::move(" << variable << "), *__qt_this, " << (this_nativeId.isEmpty() ? "__this" : this_nativeId) << "))";
    Q_UNUSED(java_type)
    Q_UNUSED(keyType)
    Q_UNUSED(valueType)
    Q_UNUSED(option)
    Q_UNUSED(qtjambi_scope)
}

void CppImplGenerator::writeJavaToQtContainer(QTextStream &s,
        const MetaType *java_type,
        const QString &qt_name,
        const QString &java_name,
        const MetaFunction *java_function,
        const MetaFunctional *java_functional,
        int argument_index,
        const QString& __jni_env,
        const QString& qtjambi_scope,
        Option option) {
    Q_UNUSED(qtjambi_scope)
    // Conversion to C++: Shell code for return value, native code for arguments
    TS::Language lang = argument_index == 0 ? TS::ShellCode : TS::NativeCode;
    //if(writeConversionRule(s, lang, java_function, java_functional, argument_index, qt_name, java_name, option, __jni_env, qtjambi_scope))
    //    return;

    if (!java_type) {
        QString functionName;
        if(java_function){
            functionName = java_function->implementingClass()->name()+"::"+java_function->name();
        }else if(java_functional){
            if(java_functional->enclosingClass())
                functionName = java_functional->enclosingClass()->name();
            functionName += java_functional->name();
        }else{
            functionName = "unknown";
        }
        QString warn = QString("no conversion possible for argument '%1' in function '%2' for "
                               "language '%3'")
                       .arg(argument_index)
                       .arg(functionName)
                       .arg(int(lang));
        ReportHandler::warning(warn);
        return;
    }
    QString shared_pointer = "__qt_scoped_pointer_0x"+QString::number(QRandomGenerator().generate(), 16);

    /*bool needLambda = false;
    if((option & DirectReturn) == DirectReturn){
        needLambda = true;
    }else if((option & NoTmpVariable) == NoTmpVariable){
        if(java_name.isEmpty())
            needLambda = true;
    }*/

    Q_ASSERT(java_type->isContainer());
    const ContainerTypeEntry *type =
        static_cast<const ContainerTypeEntry *>(java_type->typeEntry());

    QScopedPointer<MetaType> scopedPointer;
    const MetaType *container_type = java_type;
    if(java_type->indirections().size()==1){
        scopedPointer.reset(container_type->copy());
        container_type = scopedPointer.data();
        scopedPointer->setIndirections(QList<bool>());
        scopedPointer->setReferenceType(MetaType::Reference);
    }

    if (type->type() == ContainerTypeEntry::ListContainer
            || type->type() == ContainerTypeEntry::ByteArrayListContainer
            || type->type() == ContainerTypeEntry::VectorContainer
            || type->type() == ContainerTypeEntry::StackContainer
            || type->type() == ContainerTypeEntry::QVulkanInfoVectorContainer
            || type->type() == ContainerTypeEntry::StringListContainer
            || type->type() == ContainerTypeEntry::LinkedListContainer
            || type->type() == ContainerTypeEntry::StackContainer
            || type->type() == ContainerTypeEntry::SetContainer
            || type->type() == ContainerTypeEntry::QueueContainer
        ) {
        // the QArray type can have two template arguments
        const MetaType *targ;
        QScopedPointer<MetaType> instantiation;
        if(type->type() == ContainerTypeEntry::ByteArrayListContainer
                 || type->type() == ContainerTypeEntry::StringListContainer){
            Q_ASSERT_X(!java_type->hasInstantiationInCpp() || java_type->instantiations().size() == 0, qPrintable(java_type->cppSignature()), qPrintable(QString("instantiations: %1, [0] = %2").arg(java_type->instantiations().size()).arg(java_type->instantiations().at(0)->typeEntry()->qualifiedCppName())));
            instantiation.reset(java_type->copy());
            targ = instantiation.data();
            instantiation->setReferenceType(MetaType::NoReference);
            instantiation->setConstant(false);
            instantiation->setIndirections(QList<bool>());
            instantiation->setArrayElementCounts({});
            instantiation->setArrayElementType(nullptr);
            instantiation->setForceBoxedPrimitives(false);
            instantiation->setInstantiationInCpp(false);
            instantiation->setInstantiations(QList<const MetaType *>());
            instantiation->setOriginalTemplateType(nullptr);
            switch (type->type()) {
            case ContainerTypeEntry::ByteArrayListContainer:
                {
                    ComplexTypeEntry * qByteArrayTypeEntry = database()->findComplexType("QByteArray");
                    Q_ASSERT(qByteArrayTypeEntry);
                    instantiation->setTypeEntry(qByteArrayTypeEntry);
                    instantiation->setOriginalTypeDescription("QByteArray");
                    instantiation->setTypeUsagePattern(MetaType::ValuePattern);
                }
                break;
            case ContainerTypeEntry::StringListContainer:
                {
                    ComplexTypeEntry * qStringTypeEntry = database()->findComplexType("QString");
                    Q_ASSERT(qStringTypeEntry);
                    instantiation->setTypeEntry(qStringTypeEntry);
                    instantiation->setOriginalTypeDescription("QString");
                    instantiation->setTypeUsagePattern(MetaType::QStringPattern);
                }
                break;
            default:
                break;
            }
        }else{
            Q_ASSERT(java_type->instantiations().size() == 1);
            targ = java_type->instantiations().first();
        }

        bool needScope = (java_type->indirections().size()==1
                          || java_type->getReferenceType()==MetaType::Reference)
                         && ((option & OptionalScope) == 0);
        bool needIntermadiate = needScope && !java_type->isConstant();
        QString internediateName;
        if(needIntermadiate){
            internediateName = QString::number(qHash(java_type), 16);
            s << '\n'
              << INDENT << "class IntermediateContainer_" << internediateName << " : public ";
            writeTypeInfo(s, container_type, ForceValueType);
            s << "{" << '\n';
            s << INDENT << "public:" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "IntermediateContainer_" << internediateName << "(JNIEnv *env, jobject object)" << '\n';
                s << INDENT << "      : ";
                writeTypeInfo(s, container_type, Option(ForceValueType | SkipName));
                s << "()," << '\n';
                s << INDENT << "        m_env(env), " << '\n';
                s << INDENT << "        m_object(object){" << '\n';
                s << INDENT << "}" << '\n' << '\n';
                s << INDENT << "virtual ~IntermediateContainer_" << internediateName << "(){" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "QtJambiAPI::clearJavaCollection(m_env, m_object);" << '\n';
                    s << INDENT << "for(";
                    writeTypeInfo(s, container_type, Option(ForceValueType | SkipName));
                    s << "::const_iterator i = constBegin(); i!=constEnd(); i++){" << '\n';
                    {
                        INDENTATION(INDENT);
                        writeQtToJava(s, targ, "*i", "val", nullptr, nullptr, -1, Option(BoxedPrimitive), "m_env", "");
                        s << INDENT << "QtJambiAPI::addToJavaCollection(m_env, m_object, val);" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                s << INDENT << "}" << '\n' << '\n';
                s << INDENT << "JNIEnv *m_env;" << '\n';
                s << INDENT << "jobject m_object;" << '\n';
            }
            s << INDENT << "};" << '\n' << '\n';
        }
        QString qt_pointer = qt_name;
        if(needScope){
            s << INDENT << "QScopedPointer<";
            if(needIntermadiate){
                s << "IntermediateContainer_" << internediateName;
            }else {
                writeTypeInfo(s, container_type, ForceValueType);
            }
            if(java_type->indirections().isEmpty()){
                qt_pointer = qt_name + "_pointer";
            }
            s << "> " << shared_pointer << ";" << '\n';
            s << INDENT;
            writeTypeInfo(s, container_type, Option(ForceValueType | SkipName));
            s << "* " << qt_pointer << " = nullptr;" << '\n';
        }else if((option & OptionalScope) == 0){
            s << INDENT;
            writeTypeInfo(s, container_type, ForceValueType);
            s << qt_name << ";" << '\n';
        }

        s << INDENT << "if (" << java_name << ") {" << '\n';
        {
            INDENTATION(INDENT);
            {
                QScopedPointer<Indentation> specialIndentation;
                if(type->type() == ContainerTypeEntry::VectorContainer
                        || type->type() == ContainerTypeEntry::QVulkanInfoVectorContainer
                        || type->type() == ContainerTypeEntry::StackContainer
                        || type->type() == ContainerTypeEntry::ListContainer
                        || type->type() == ContainerTypeEntry::LinkedListContainer
                        || type->type() == ContainerTypeEntry::ByteArrayListContainer
                        || type->type() == ContainerTypeEntry::StringListContainer
                        || type->type() == ContainerTypeEntry::SetContainer
                        || type->type() == ContainerTypeEntry::QueueContainer){
                    s << INDENT;
                    writeTypeInfo(s, container_type, ForceValueType);
                    s << "* __tmp_pointer_" << qt_name << "{nullptr};" << '\n'
                      << INDENT << "if (ContainerAPI::getAsQ";
                    switch(type->type()){
                    case ContainerTypeEntry::StackContainer: s << "Stack"; break;
                    case ContainerTypeEntry::LinkedListContainer: s << "LinkedList"; break;
                    case ContainerTypeEntry::ByteArrayListContainer:
                    case ContainerTypeEntry::StringListContainer:
                    case ContainerTypeEntry::VectorContainer:
                    case ContainerTypeEntry::QVulkanInfoVectorContainer:
                    case ContainerTypeEntry::ListContainer:s << "List"; break;
                    case ContainerTypeEntry::SetContainer: s << "Set"; break;
                    default: s << "Queue"; break;
                    }
                    s << "<";
                    writeTypeInfo(s, targ, Option(ForceValueType | SkipName));
                    s << ">(" << __jni_env << ", " << java_name << ", __tmp_pointer_" << qt_name << ")) {" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "if(" << qt_name << "){" << '\n';
                        {
                            INDENTATION(INDENT);
                            s << INDENT << "*reinterpret_cast<";
                            writeTypeInfo(s, container_type, ForceValueType);
                            s << "*>(" << qt_name << ") = *__tmp_pointer_" << qt_name << ";" << '\n';
                        }
                        s << INDENT << "}else{" << '\n';
                        {
                            INDENTATION(INDENT);
                            s << INDENT << qt_name << " = " << "__tmp_pointer_" << qt_name << ";" << '\n';
                        }
                        s << INDENT << "}" << '\n';
                    }
                    s << INDENT << "} else {" << '\n';
                    specialIndentation.reset(new Indentation(INDENT));
                }
                if(needScope){
                    s << INDENT << shared_pointer << ".reset(new ";
                    if(needIntermadiate){
                        s << "IntermediateContainer_" << internediateName << "(" << __jni_env << ", " << java_name << ")";
                    }else{
                        writeTypeInfo(s, container_type, ForceValueType);
                        s << "()";
                    }
                    s << ");" << '\n';
                    s << INDENT << qt_pointer << " = " << shared_pointer << ".data();" << '\n';
                }
                s << INDENT << "jobject __qt__iterator = QtJambiAPI::iteratorOfJavaIterable(" << __jni_env << ", "
                  << java_name << ");" << '\n';
                if((option & OptionalScope) == OptionalScope){
                    s << INDENT << "if(!" << qt_name << ") " << '\n'
                      << INDENT << "    return false;" << '\n';
                }

                if (type->type() == ContainerTypeEntry::VectorContainer
                        || type->type() == ContainerTypeEntry::StackContainer){
                    s << INDENT;
                    if(needScope){
                        s << qt_pointer << "->";
                    }else if((option & OptionalScope) == OptionalScope){
                        s << "reinterpret_cast<";
                        writeTypeInfo(s, container_type, ForceValueType);
                        s << "*>(" << qt_name << ")->";
                    }else{
                        s << qt_name << ".";
                    }
                    s << "reserve(QtJambiAPI::sizeOfJavaCollection(" << __jni_env << ", " << java_name << "));" << '\n';
                }

                s << INDENT << "while(QtJambiAPI::hasJavaIteratorNext(" << __jni_env << ", __qt__iterator)) {" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT <<
                    "jobject __java_element = QtJambiAPI::nextOfJavaIterator(" << __jni_env << ", __qt__iterator);"
                      << '\n';
                    QString element_name = "__qt_element_"+qt_name;
                    writeJavaToQt(s, targ, element_name, "__java_element", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);
                    s << INDENT;
                    if(needScope){
                        s  << qt_pointer << "->";
                    }else if((option & OptionalScope) == OptionalScope){
                        s << "reinterpret_cast<";
                        writeTypeInfo(s, container_type, ForceValueType);
                        s << "*>(" << qt_name << ")->";
                    }else{
                        s << qt_name  << ".";
                    }
                    switch(type->type()){
                    case ContainerTypeEntry::SetContainer: s << "insert"; break;
                    default: s << "append"; break;
                    }
                    s  << "(" << element_name << ");" << '\n';
                }
                s << INDENT << "}" << '\n';
            }
            if(type->type() == ContainerTypeEntry::VectorContainer
                    || type->type() == ContainerTypeEntry::StackContainer
                    || type->type() == ContainerTypeEntry::QVulkanInfoVectorContainer
                    || type->type() == ContainerTypeEntry::ListContainer
                    || type->type() == ContainerTypeEntry::LinkedListContainer
                    || type->type() == ContainerTypeEntry::ByteArrayListContainer
                    || type->type() == ContainerTypeEntry::StringListContainer
                    || type->type() == ContainerTypeEntry::SetContainer
                    || type->type() == ContainerTypeEntry::QueueContainer){
                s << INDENT << "}" << '\n';
            }
        }
        if(needScope){
            s << INDENT << "}else{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << shared_pointer << ".reset(new ";
                if(needIntermadiate){
                    s << "IntermediateContainer_" << internediateName << "(" << __jni_env << ", " << java_name << ")";
                }else{
                    writeTypeInfo(s, container_type, ForceValueType);
                    s << "()";
                }
                s << ");" << '\n';
                s << INDENT << qt_pointer << " = " << shared_pointer << ".data();" << '\n';
            }
        }
        s << INDENT << "}" << '\n';
        if(qt_pointer != qt_name){
            s << INDENT;
            if((option & NoTmpVariable) == 0)
                writeTypeInfo(s, container_type, Option());
            s << qt_name << " = *" <<qt_name << "_pointer;" << '\n';
        }
    } else if (type->type() == ContainerTypeEntry::PairContainer) {
        const QList<const MetaType *>& targs = java_type->instantiations();
        Q_ASSERT(targs.size() == 2);

        if((option & NoTmpVariable) == 0 && (option & OptionalScope) == 0){
            s << INDENT;
            writeTypeInfo(s, java_type, ForceValueType);
            s << " " << qt_name << ";" << '\n';
        }
        s << INDENT << "if (" << java_name << ") {" << '\n';
        {
            // separate scope required just in case function takes two QPair's.
            INDENTATION(INDENT);
            if((option & OptionalScope) == OptionalScope){
                s << INDENT << "if(!" << qt_name << ") " << '\n'
                  << INDENT << "    return false;" << '\n';
            }
            s << INDENT << "jobject __java_first = QtJambiAPI::getQPairFirst(" << __jni_env << ", " << java_name << ");" << '\n';
            writeJavaToQt(s, targs.at(0), "__qt_first", "__java_first", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);

            s << INDENT << "jobject __java_second = QtJambiAPI::getQPairSecond(" << __jni_env << ", " << java_name << ");" << '\n';
            writeJavaToQt(s, targs.at(1), "__qt_second", "__java_second", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);

            if((option & OptionalScope) == OptionalScope){
                s << INDENT << "reinterpret_cast<";
                writeTypeInfo(s, java_type, ForceValueType);
                s << "*>(" << qt_name << ")->first = __qt_first;" << '\n'
                  << INDENT << "reinterpret_cast<";
                writeTypeInfo(s, java_type, ForceValueType);
                s << "*>(" << qt_name << ")->second = __qt_second;" << '\n';
            }else{
                s << INDENT << qt_name << ".first = __qt_first;" << '\n'
                  << INDENT << qt_name << ".second = __qt_second;" << '\n';
            }
        }
        s << INDENT << "}" << '\n';
    } else if (type->type() == ContainerTypeEntry::MapContainer
               || type->type() == ContainerTypeEntry::HashContainer
               || type->type() == ContainerTypeEntry::MultiMapContainer
               || type->type() == ContainerTypeEntry::MultiHashContainer) {
        Q_ASSERT(java_type->instantiations().size() == 2);
        const MetaType *targ_key = java_type->instantiations().at(0);
        const MetaType *targ_val = java_type->instantiations().at(1);

        bool needScope = (java_type->indirections().size()==1
                          || java_type->getReferenceType()==MetaType::Reference)
                         && ((option & OptionalScope) == 0);
        bool needIntermadiate = needScope && !java_type->isConstant();
        QString internediateName;
        if(needIntermadiate){
            internediateName = QString::number(qHash(java_type), 16);
            s << '\n' << INDENT << "class IntermediateContainer_" << internediateName << " : public ";
            writeTypeInfo(s, container_type, ForceValueType);
            s << "{" << '\n';
            s << INDENT << "public:" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "IntermediateContainer_" << internediateName << "(JNIEnv *env, jobject object)" << '\n';
                s << INDENT << "      : ";
                writeTypeInfo(s, container_type, Option(ForceValueType | SkipName));
                s << "()," << '\n';
                s << INDENT << "        m_env(env)," << '\n';
                s << INDENT << "        m_object(object){" << '\n';
                s << INDENT << "}" << '\n' << '\n';
                s << INDENT << "virtual ~IntermediateContainer_" << java_name << "(){" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "QtJambiAPI::clearJavaMap(m_env, m_object);" << '\n';
                    s << INDENT << "for(";
                    writeTypeInfo(s, container_type, Option(ForceValueType | SkipName));
                    s << "::const_iterator i = constBegin(); i!=constEnd(); i++){" << '\n';
                    {
                        INDENTATION(INDENT);
                        writeQtToJava(s, targ_key, "i.key()", "key", nullptr, nullptr, -1, Option(BoxedPrimitive), "m_env", "");
                        writeQtToJava(s, targ_val, "i.value()", "val", nullptr, nullptr, -1, Option(BoxedPrimitive), "m_env", "");
                        s << INDENT << "QtJambiAPI::putJavaMap(m_env, m_object, key, val);" << '\n';
                    }
                    s << INDENT << "}" << '\n';
                }
                s << INDENT << "}" << '\n' << '\n';
                s << INDENT << "JNIEnv *m_env;" << '\n';
                s << INDENT << "jobject m_object;" << '\n';
            }
            s << INDENT << "};" << '\n' << '\n';
        }
        QString qt_pointer = qt_name;
        if(needScope){
            s << INDENT << "QScopedPointer<";
            if(needIntermadiate){
                s << "IntermediateContainer_" << internediateName;
            }else{
                writeTypeInfo(s, container_type, ForceValueType);
            }
            if(java_type->indirections().isEmpty()){
                qt_pointer = qt_name + "_pointer";
            }
            s << "> " << shared_pointer << ";" << '\n';
            s << INDENT;
            writeTypeInfo(s, container_type, ForceValueType);
            s << "*" << qt_pointer << " = nullptr;" << '\n';
        }else if((option & OptionalScope) == 0){
            s << INDENT;
            writeTypeInfo(s, container_type, ForceValueType);
            s << qt_name << ";" << '\n';
        }
        s << INDENT << "if (" << java_name << ") {" << '\n';
        {
            INDENTATION(INDENT);

            s << INDENT;
            writeTypeInfo(s, container_type, ForceValueType);
            s << "* __tmp_pointer_" << qt_name << "{nullptr};" << '\n'
              << INDENT << "if (ContainerAPI::getAsQ";
            switch(type->type()){
            case ContainerTypeEntry::MapContainer: s << "Map"; break;
            case ContainerTypeEntry::MultiMapContainer: s << "MultiMap"; break;
            case ContainerTypeEntry::MultiHashContainer: s << "MultiHash"; break;
            default: s << "Hash"; break;
            }
            s << "<";
            writeTypeInfo(s, targ_key, Option(ForceValueType | SkipName));
            s << ",";
            writeTypeInfo(s, targ_val, Option(ForceValueType | SkipName));
            s << ">(" << __jni_env << ", " << java_name << ", __tmp_pointer_" << qt_name << ")) {" << '\n';
            if((option & OptionalScope) == OptionalScope){
                INDENTATION(INDENT);
                s << INDENT << "if(" << qt_name << "){" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "*reinterpret_cast<";
                    writeTypeInfo(s, container_type, ForceValueType);
                    s << "*>(" << qt_name << ") = *__tmp_pointer_" << qt_name << ";" << '\n';
                }
                s << INDENT << "}else{" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << qt_name << " = __tmp_pointer_" << qt_name << ";" << '\n';
                }
                s << INDENT << "}" << '\n';
            }else{
                INDENTATION(INDENT);
                s << INDENT << qt_name << " = qtjambi_cast<";
                writeTypeInfo(s, container_type, ForceValueType);
                s << ">(" << __jni_env << ", " << java_name << ");" << '\n';
            }

            s << INDENT << "} else {" << '\n';
            {
                INDENTATION(INDENT);
                if(needScope){
                    s << INDENT << shared_pointer << ".reset(new ";
                    if(needIntermadiate){
                        s << "IntermediateContainer_" << internediateName << "(" << __jni_env << ", " << java_name << ")";
                    }else{
                        writeTypeInfo(s, container_type, ForceValueType);
                        s << "()";
                    }
                    s << ");" << '\n';
                    s << INDENT << qt_pointer << " = " << shared_pointer << ".data();" << '\n';
                }
                if((option & OptionalScope) == OptionalScope){
                    s << INDENT << "if(!" << qt_name << ") " << '\n'
                      << INDENT << "    return false;" << '\n';
                }
                s << INDENT
                  << "jobject __java_entry_set_iterator = QtJambiAPI::entrySetIteratorOfJavaMap(" << __jni_env << ", " << java_name
                  << ");" << '\n';

                s << INDENT << "while(QtJambiAPI::hasJavaIteratorNext(" << __jni_env << ", __java_entry_set_iterator)) {" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT
                      << "jobject __java_entry = "
                      << "QtJambiAPI::nextOfJavaIterator(" << __jni_env << ", __java_entry_set_iterator);"
                      << '\n'
                      << INDENT << "jobject __java_key = QtJambiAPI::keyOfJavaMapEntry(" << __jni_env << ", __java_entry);" << '\n'
                      << INDENT << "jobject __java_val = QtJambiAPI::valueOfJavaMapEntry(" << __jni_env << ", __java_entry);" << '\n';
                    writeJavaToQt(s, targ_key, "__qt_"+qt_name+"_key", "__java_key", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);
                    writeJavaToQt(s, targ_val, "__qt_"+qt_name+"_val", "__java_val", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);
                    s << INDENT;
                    if(needScope){
                        s << qt_pointer << "->";
                    }else if((option & OptionalScope) == OptionalScope){
                        s << "reinterpret_cast<";
                        writeTypeInfo(s, container_type, ForceValueType);
                        s << "*>(" << qt_name << ")->";
                    }else{
                        s << qt_name << ".";
                    }
                    s << "insert(__qt_" << qt_name << "_key, __qt_" << qt_name << "_val);" << '\n';
                }
                s << INDENT << "}" << '\n';
            }
            s << INDENT << "}" << '\n';
        }
        if(needScope){
            s << INDENT << "}else{" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << shared_pointer << ".reset(new ";
                if(needIntermadiate){
                    s << "IntermediateContainer_" << internediateName << "(" << __jni_env << ", " << java_name << ")";
                }else{
                    writeTypeInfo(s, container_type, ForceValueType);
                    s << "()";
                }
                s << ");" << '\n';
                s << INDENT << qt_pointer << " = " << shared_pointer << ".data();" << '\n';
            }
        }
        s << INDENT << "}" << '\n';
        if(qt_pointer != qt_name){
            s << INDENT;
            if((option & NoTmpVariable) == 0)
                writeTypeInfo(s, container_type, Option());
            s << qt_name << " = *" << qt_pointer << ";" << '\n';
        }

    } else {
        ReportHandler::warning(QString("unable to generate container type %1, %2")
                               .arg(java_type->name()).arg(type->type()));
    }
}

void CppImplGenerator::writeJavaToQtInitializerList(QTextStream &s,
        const MetaType *java_type,
        const QString &qt_name,
        const QString &java_name,
        const MetaFunction *java_function,
        const MetaFunctional *java_functional,
        int argument_index,
        const QString& __jni_env,
        const QString& qtjambi_scope,
        Option option) {
    Q_UNUSED(qtjambi_scope)
    // Conversion to C++: Shell code for return value, native code for arguments
    TS::Language lang = argument_index == 0 ? TS::ShellCode : TS::NativeCode;
    //if(writeConversionRule(s, lang, java_function, java_functional, argument_index, qt_name, java_name, option, __jni_env, qtjambi_scope))
    //    return;

    if (!java_type) {
        QString functionName;
        if(java_function){
            functionName = java_function->implementingClass()->qualifiedCppName()+"::"+java_function->name();
        }else if(java_functional){
            if(java_functional->enclosingClass())
                functionName = java_functional->enclosingClass()->name();
            functionName += java_functional->name();
        }else{
            functionName = "unknown";
        }
        QString warn = QString("no conversion possible for argument '%1' in function '%2' for "
                               "language '%3'")
                       .arg(argument_index)
                       .arg(functionName)
                       .arg(int(lang));
        ReportHandler::warning(warn);
        return;
    }

    Q_ASSERT(java_type->isInitializerList());
    Q_ASSERT(java_type->instantiations().size() == 1);

    const MetaType *targ = java_type->instantiations().first();

    QString vectorName = "tmp_list_" + QString::number(qHash(java_name), 16);
    s << INDENT << "QVector<";
    writeTypeInfo(s, targ, ForceValueType);
    s << "> " << vectorName << ";" << '\n';

    s << INDENT << "if (" << java_name << "!= nullptr) {" << '\n';
    {
        INDENTATION(INDENT);

        s << INDENT << "jsize __qt__size = " << __jni_env << "->GetArrayLength(jarray(" << java_name << "));" << '\n';
        s << INDENT << "JavaException::check(" << __jni_env << " QTJAMBI_STACKTRACEINFO );" << '\n';

        s << INDENT << "if(__qt__size>0){" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << vectorName << ".reserve(__qt__size);" << '\n';

            if(targ->isPrimitive() || targ->isPrimitiveChar()){
                s << INDENT << "jboolean isCopy = false;" << '\n';
                s << INDENT << targ->typeEntry()->jniName() << "* __native_array = " << __jni_env;
                s << "->Get" << jniTypeName(targ->typeEntry()->jniName()) << "ArrayElements(" << targ->typeEntry()->jniName() << "Array(" << java_name << "), &isCopy);" << '\n';
                s << INDENT << "JavaException::check(" << __jni_env << " QTJAMBI_STACKTRACEINFO );" << '\n';
            }
            s << INDENT << "for (int i=0; i<__qt__size; ++i) {" << '\n';
            {
                INDENTATION(INDENT);
                QString element_name = (qt_name == "__qt_element") ? "__qt_element2" : "__qt_element";
                if(targ->isPrimitive()){
                    s << INDENT << vectorName << " << static_cast<" << targ->typeEntry()->qualifiedCppName() << ">(__native_array[i]);" << '\n';
                }else if(targ->isPrimitiveChar()){
                    s << INDENT << vectorName << " << " << targ->typeEntry()->qualifiedCppName() << "(__native_array[i]);" << '\n';
                }else{
                    s << INDENT << "jobject __java_element = " << __jni_env << "->GetObjectArrayElement(jobjectArray(" << java_name << "), i);" << '\n';
                    s << INDENT << "JavaException::check(" << __jni_env << " QTJAMBI_STACKTRACEINFO );" << '\n';
                    writeJavaToQt(s, targ, element_name, "__java_element", nullptr, nullptr, -1, BoxedPrimitive, __jni_env);
                    s << INDENT << vectorName << " << " << element_name << ";" << '\n';
                }
            }
            s << INDENT << "}" << '\n';
            if(targ->isPrimitive() || targ->isPrimitiveChar()){
                s << INDENT << __jni_env << "->Release" << jniTypeName(targ->typeEntry()->jniName()) << "ArrayElements(" << targ->typeEntry()->jniName() << "Array(" << java_name << "), __native_array, JNI_ABORT);" << '\n';
            }
        }

        s << INDENT << "}" << '\n';
    }

    s << INDENT << "}" << '\n';

    if((option & NoTmpVariable) == 0){
        s << INDENT;
        writeTypeInfo(s, java_type, ForceValueType);
        s << qt_name << ";" << '\n';
    }
    s << INDENT << "if (!" << vectorName << ".isEmpty()) {" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << qt_name << " = QtJambiAPI::initializer_list<";
        writeTypeInfo(s, targ, ForceValueType);
        s << ">(" << vectorName << ".begin(), " << vectorName << ".size());" << '\n';
    }
    s << INDENT << "}" << '\n';
}

void CppImplGenerator::writeFunctionCall(QTextStream &s, const QString &object_name,
        const MetaFunction *java_function,
        QString prefix,
        Option option,
        const QStringList &extra_arguments) {
    if(java_function->isBaseClassDelegateFunction() && java_function->wasPublic()){
        s << object_name;
        return;
    }
    QString proxyCall;
    QString function_name = option & OriginalName ? java_function->originalName() : java_function->name();
    if(option & JNIProxyFunction){
        function_name += marshalledArguments(java_function);
    }else{
        proxyCall = java_function->proxyCall();
    }

    QStringList templateParameters;
    if(!proxyCall.isEmpty() && proxyCall!="//"){
        s << proxyCall << "(";
        writeFunctionCallArguments(s, java_function, "__qt_", Option(option | JNIProxyFunction));
        s << ")";
    }else{
        for(MetaTemplateParameter* param : java_function->templateParameters()){
            if(!param->isImplicit()){
                if(!param->instantiation().isEmpty()){
                    if(param->instantiationType()){
                        QString str;
                        QTextStream _s(&str);
                        writeTypeInfo(_s, param->instantiationType());
                        if(!str.trimmed().isEmpty())
                            templateParameters << str;
                    }else
                        templateParameters << param->instantiation();
                }else if(param->type()){
                    if(param->defaultType().isEmpty() && !param->isVaradic()){
                        QString str;
                        QTextStream _s(&str);
                        writeTypeInfo(_s, param->type());
                        if(!str.trimmed().isEmpty())
                            templateParameters << str;
                    }
                }else if(param->defaultType().isEmpty()){
                    templateParameters.clear();
                    break;
                }
            }
        }

        // Global scope stream operators need the arguments to be reordered (this ref at end)
        // so we special case them in order to simplify this code
        if (!java_function->type()
                && java_function->arguments().size()==1
                && ((java_function->operatorType()==OperatorType::ShiftLeft && java_function->name()==QLatin1String("writeTo"))
                || (java_function->operatorType()==OperatorType::ShiftRight && java_function->name()==QLatin1String("readFrom")))) {
            writeFunctionCallArguments(s, java_function, "__qt_", option);
            if(java_function->operatorType()==OperatorType::ShiftLeft)
                s << " << (*" << object_name << ")";
            else
                s << " >> (*" << object_name << ")";
        } else {
            bool operatorCall = false;
            bool additionalClosingPar = false;
            bool additionalClosingBracket = false;
            if(java_function->isTextStreamFormat()){
                if(prefix.isEmpty() && java_function->declaringClass()!=java_function->implementingClass())
                    prefix = java_function->declaringClass()->qualifiedCppName() + "::";
                s << "(*" << object_name << ") << " << prefix << function_name;
                if(java_function->arguments().size()!=1 || java_function->arguments()[0]->type()->typeEntry()->qualifiedCppName()!="QTextStream"){
                    s << "(";
                    writeFunctionCallArguments(s, java_function, prefix, option);
                    s << ")";
                }
            }else{
                if(prefix.isEmpty()
                        && !java_function->isDeclExplicit()
                        && !java_function->isStatic()){
                    operatorCall = true;
                    switch(java_function->operatorType()){
                    case OperatorType::Plus:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            s << "+(*" << object_name << ")";
                        else if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") + ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Minus:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            s << "-(*" << object_name << ")";
                        else if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") - ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Times:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            s << "*(*" << object_name << ")";
                        else if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") * ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Div:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") / ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Rem:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") % ";
                        else operatorCall = true;
                        break;
                    case OperatorType::And:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            s << "&(*" << object_name << ")";
                        else if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") & ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Or:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") | ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Xor:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") ^ ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Not:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            s << "~(*" << object_name << ")";
                        else if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") ~ ";
                        else operatorCall = true;
                        break;
                    case OperatorType::ShiftLeft:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") << ";
                        else operatorCall = true;
                        break;
                    case OperatorType::ShiftRight:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") >> ";
                        else operatorCall = true;
                        break;

                    // assigments
                    case OperatorType::Assign:
                        if(java_function->arguments().size()==1){
                            if(java_function->type()){
                                s << "(";
                                additionalClosingPar = true;
                            }
                            s << "(*" << object_name << ") = ";
                        }else operatorCall = true;
                        break;
                    case OperatorType::PlusAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") += ";
                        else operatorCall = true;
                        break;
                    case OperatorType::MinusAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") -= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::TimesAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") *= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::DivAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") /= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::RemAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") %= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::AndAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") &= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::OrAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") |= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::XorAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") ^= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::ShiftLeftAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") <<= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::ShiftRightAssign:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") >>= ";
                        else operatorCall = true;
                        break;

                    // Logical
                    case OperatorType::ExclusiveAnd:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") && ";
                        else operatorCall = true;
                        break;
                    case OperatorType::ExclusiveOr:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") || ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Negation:
                        if(java_function->arguments().size()==0)
                            s << "!(*" << object_name << ")";
                        else operatorCall = true;
                        break;

                    // incr/decr
                    case OperatorType::Inc:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            if(java_function->type() && java_function->type()->getReferenceType()==MetaType::NoReference){
                                s << "*" << object_name << ";" << '\n'
                                  << INDENT << "++__qt_return_value";
                            }else{
                                s << "++(*" << object_name << ")";
                            }
                        else if((extra_arguments.size() + java_function->arguments().size())==1){
                            s << "(*" << object_name << ")++";
                            return;
                        }
                        else operatorCall = true;
                        break;
                    case OperatorType::Dec:
                        if((extra_arguments.size() + java_function->arguments().size())==0)
                            if(java_function->type() && java_function->type()->getReferenceType()==MetaType::NoReference){
                                s << "*" << object_name << ";" << '\n'
                                  << INDENT << "--__qt_return_value";
                            }else{
                                s << "--(*" << object_name << ")";
                            }
                        else if((extra_arguments.size() + java_function->arguments().size())==1){
                            s << "(*" << object_name << ")--";
                            return;
                        }
                        else operatorCall = true;
                        break;

                    // compare
                    case OperatorType::Less:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") < ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Greater:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") > ";
                        else operatorCall = true;
                        break;
                    case OperatorType::LessOrEquals:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") <= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Compare:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") <=> ";
                        else operatorCall = true;
                        break;
                    case OperatorType::GreaterOrEquals:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") >= ";
                        else operatorCall = true;
                        break;
                    case OperatorType::NotEquals:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") != ";
                        else operatorCall = true;
                        break;
                    case OperatorType::Equals:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") == ";
                        else operatorCall = true;
                        break;

                    // other
                    case OperatorType::Subscript:
                        s << "(*" << object_name << ")[";
                        additionalClosingBracket = true;
                        break;
                    case OperatorType::PointerToMemberOfPointer:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ")->*";
                        else operatorCall = true;
                        break;
                    case OperatorType::Comma:
                        if(java_function->arguments().size()==1)
                            s << "(*" << object_name << ") , ";
                        else operatorCall = true;
                        break;
                    case OperatorType::FunctionCall:
                        s << "(*" << object_name << ")(";
                        additionalClosingPar = true;
                        break;
                    case OperatorType::TypeCast:
                        if(java_function->arguments().size()==0)
                            s << "*" << object_name;
                        else operatorCall = true;
                        break;
                    default:
                        operatorCall = false;
                        break;
                    }
                }
                if(!operatorCall){
                    if(java_function->isInGlobalScope()){
                        s << function_name;
                        if(!templateParameters.isEmpty())
                            s << '<' << templateParameters.join(QStringLiteral(u", ")) << '>';
                        s << "(";
                        if(!java_function->isStatic())
                            s << "*" << object_name << ", ";
                    }else{
                        s << object_name;
                        if(java_function->isStatic())
                            s << "::" << prefix;
                        else
                            s << "->" << prefix;
                        s << function_name;
                        if(!templateParameters.isEmpty())
                            s << '<' << templateParameters.join(QStringLiteral(u", ")) << '>';
                        if(java_function->arguments().isEmpty()
                                && java_function->declaringClass()->isNamespace()
                                && java_function->declaringClass()->qualifiedCppName().startsWith("QColorConstants")){
                            return;
                        }
                        s << "(";
                    }
                }
                prefix.clear();
                if(!(option & JNIProxyFunction))
                    prefix = "__qt_";
                if(additionalClosingBracket && !java_function->type() && !java_function->arguments().isEmpty()){
                    QList<MetaArgument*> result;
                    const MetaArgumentList& arguments = java_function->arguments();
                    for (int i = 0; i < arguments.size(); ++i) {
                        MetaArgument *argument = arguments.at(i);
                        if ((option & SkipRemovedArguments) == SkipRemovedArguments
                                && java_function->argumentRemoved(argument->argumentIndex() + 1)!=ArgumentRemove_No) {
                            if(!(java_function->isConstructor())
                                    || ( !argument->originalDefaultValueExpression().isEmpty()
                                         && java_function->conversionRule(TS::NativeCode, argument->argumentIndex() + 1).isEmpty()
                                         && java_function->conversionRule(TS::TargetLangCode, argument->argumentIndex() + 1).isEmpty() )){
                                continue;
                            }
                        }
                        result << argument;
                    }
                    MetaArgument* assignment = result.takeLast();
                    writeFunctionCallArguments(s, java_function, result, prefix, option);
                    s << "] = ";
                    writeFunctionCallArguments(s, java_function, {assignment}, prefix, option);
                }else{
                    writeFunctionCallArguments(s, java_function, prefix, option);
                    // The extra arguments...
                    bool hasArgs = java_function->arguments().size() != 0;
                    for (int i = 0; i < extra_arguments.size(); ++i) {
                        if (i > 0 || hasArgs)
                            s << ", ";
                        s << extra_arguments.at(i);
                    }
                    if(additionalClosingBracket)
                        s << "]";
                }
                if(!operatorCall || additionalClosingPar){
                    s << ")";
                }
            }
        }
    }
}

void CppImplGenerator::writeFunctionCallArguments(QTextStream &s, const MetaFunction *java_function,
                                const QString &prefix, Option options){
    writeFunctionCallArguments(s, java_function,
                                [=]()->QList<MetaArgument*> {
                                    QList<MetaArgument*> result;
                                    const MetaArgumentList& arguments = java_function->arguments();
                                    for (int i = 0; i < arguments.size(); ++i) {
                                        MetaArgument *argument = arguments.at(i);
                                        if ((options & SkipRemovedArguments) == SkipRemovedArguments
                                                && java_function->argumentRemoved(argument->argumentIndex() + 1)!=ArgumentRemove_No) {
                                            if(!(java_function->isConstructor())
                                                    || ( !argument->originalDefaultValueExpression().isEmpty()
                                                         && java_function->conversionRule(TS::NativeCode, argument->argumentIndex() + 1).isEmpty()
                                                         && java_function->conversionRule(TS::TargetLangCode, argument->argumentIndex() + 1).isEmpty() )){
                                                continue;
                                            }
                                        }
                                        result << argument;
                                    }
                                    return result;
                                }(),
                                prefix, options);
}

void CppImplGenerator::writeFunctionCallArguments(QTextStream &s,
        const MetaFunction *java_function,
        const QList<MetaArgument*>& arguments,
        const QString &prefix,
        Option options) {
    Q_ASSERT(java_function);
    int written_arguments = 0;
    if(options & JNIProxyFunction){
        s << "__jni_env";
        ++written_arguments;
        if(!java_function->isStatic()){
            if(!java_function->proxyCall().isEmpty())
                s << ", __qt_this";
            else if(java_function->implementingClass()->typeEntry()->isNativeIdBased())
                s << ", __this_nativeId";
            else if(java_function->implementingClass()->typeEntry()->isDirectLink())
                s << ", __qt_this";
            else
                s << ", __this";
            ++written_arguments;
        }
        const QPair<QMap<int,ArgumentModification>,QList<ArgumentModification>> addedArguments = java_function->addedArguments();
        for(const ArgumentModification& argumentMod : addedArguments.first.values()){
            s << ", " << argumentMod.modified_name;
            ++written_arguments;
        }
        for(const ArgumentModification& argumentMod : addedArguments.second){
            s << ", " << argumentMod.modified_name;
            ++written_arguments;
        }
    }
    for (int i = 0; i < arguments.size(); ++i) {
        if(const MetaArgument *argument = arguments.at(i)){
            bool removed = java_function->argumentRemoved(argument->argumentIndex() + 1)==ArgumentRemove_Remove;
            bool hasConversionRule = java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1);
            if ((options & SkipRemovedArguments) == SkipRemovedArguments
                    && removed
                    && !hasConversionRule
                    && !argument->originalDefaultValueExpression().isEmpty()) {
                continue;
            }
            if(argument->type()->isNativePointer()){
                ReportHandler::debugFull(QString("native pointer pattern for '%1'  %2::%3")
                                         .arg(argument->type()->cppSignature(), java_function->ownerClass()->fullName(),java_function->signature()));
            }

            if (written_arguments++ > 0) {
                s << ", ";
            }
//            if(java_function->attributes() & MetaAttributes::BracketCall){
//                s << "." << argument->argumentName() << "=";
//            }
            bool enum_as_int = (options & EnumAsInts)
                                && (argument->type()->typeEntry()->isEnum()
                                        || argument->type()->typeEntry()->isFlags())
                                && argument->type()->indirections().isEmpty()
                                && argument->type()->getReferenceType()!=MetaType::RReference
                                && (argument->type()->getReferenceType()!=MetaType::Reference || argument->type()->isConstant());
            bool enum_from_int = (options & EnumFromInt)
                                && (argument->type()->typeEntry()->isEnum()
                                        || argument->type()->typeEntry()->isFlags())
                                && argument->type()->indirections().isEmpty()
                                && argument->type()->getReferenceType()!=MetaType::RReference
                                && (argument->type()->getReferenceType()!=MetaType::Reference || argument->type()->isConstant());
            if (argument->type()->isEnum()) {
                enum_as_int |= !static_cast<const EnumTypeEntry *>(argument->type()->typeEntry())->isPublic();
            }
            uint paren = 0;
            if(enum_from_int && argument->type()->indirections().isEmpty()){
                writeTypeInfo(s, argument->type(), Option(SkipName | ForceValueType));
                s << "(";
                paren++;
            }else if ((!(options & NoCasts) && !enum_as_int) || ((options & ForceEnumCast) && argument->type()->isEnum())) {

                // If the type in the signature is specified without template instantiation, but the
                // class is actually a template class, then we have troubles.
                if ( argument->type()->indirections().isEmpty()
                     && (argument->type()->getReferenceType()!=MetaType::Reference || argument->type()->isConstant())
                     && (
                         ((options & NoEnumAsInts)==0 && (argument->type()->isEnum() || argument->type()->isFlags()))
                         || (argument->type()->isPrimitive()
                             && argument->type()->typeEntry()->qualifiedCppName()!="jobject"
                             && argument->type()->typeEntry()->qualifiedCppName()!="jclass"
                             && argument->type()->typeEntry()->qualifiedCppName()!="jstring"
                             && argument->type()->typeEntry()->qualifiedCppName()!="jthrowable")
                         || argument->type()->isPrimitiveChar()
                      )
                     && !hasConversionRule
                    ) {
                    if(argument->type()->isPrimitive()){
                        const PrimitiveTypeEntry* ptype = static_cast<const PrimitiveTypeEntry*>(argument->type()->typeEntry());
                        if(!ptype->getCast().isEmpty())
                            s << ptype->getCast() << "_cast<";
                    }
                    writeTypeInfo(s, argument->type(), Option(SkipName | ForceValueType));
                    if(argument->type()->isPrimitive()){
                        const PrimitiveTypeEntry* ptype = static_cast<const PrimitiveTypeEntry*>(argument->type()->typeEntry());
                        if(!ptype->getCast().isEmpty())
                            s << ">";
                    }
                    s << "(";
                    paren++;
                }else if(argument->type()->getReferenceType()==MetaType::RReference){
                    s << "std::move(";
                    paren++;
                }
            }
            if (argument->type()->isSmartPointer() && prefix=="__qt_") {
                const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(argument->type()->typeEntry());
                switch(pentry->type()){
                case SmartPointerTypeEntry::unique_ptr:
                    s << "std::move(";
                    ++paren;
                    break;
                case SmartPointerTypeEntry::QScopedPointer:
                    Q_ASSERT(argument->type()->instantiations().size()>0);
                    s << "QScopedPointer<";
                    writeTypeInfo(s, argument->type()->instantiations()[0], SkipName);
                    s << ">(";
                    ++paren;
                    break;
                default:
                    break;
                }
            }

            if(argument->type() && argument->type()->isJNIEnv()){
                s << "__jni_env";
            }else if(removed && argument->modifiedArgumentName()=="%env"){
                s << "__jni_env";
            }else if(removed && argument->modifiedArgumentName()=="%this"){
                s << "__this";
            }else if(argument->type()->isArray()
                && argument->type()->arrayElementCounts().size()>0
                && argument->type()->getReferenceType()==MetaType::NoReference){
                QString qtName;
                if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                    || java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
                    qtName += prefix;
                }
                qtName += argument->indexedName();
                if(m_arrayConversions.contains(quintptr(java_function)) && m_arrayConversions[quintptr(java_function)].contains(qtName)){
                    s << m_arrayConversions[quintptr(java_function)].take(qtName);
                    if(m_arrayConversions[quintptr(java_function)].isEmpty())
                        m_arrayConversions.remove(quintptr(java_function));
                }else{
                    s << qtName;
                }
            }else{
                if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                        || java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
                    s << prefix;
                }
                s << argument->indexedName();
            }
            for(uint i=0; i<paren; ++i)
                s << ")";
            if(java_function->useArgumentAsArray(argument->argumentIndex() + 1)
                && !java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
                if(java_function->insertUtilArgument(argument->argumentIndex() + 1) && (options & SkipRemovedArguments)){
                    int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                    if(lengthParameter>0 && lengthParameter<=arguments.size()){
                        const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                        if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                            lengthParam = nullptr;
                            for(const MetaArgument *argument : arguments) {
                                if(argument && argument->argumentIndex()+1==lengthParameter){
                                    lengthParam = argument;
                                }
                            }
                        }
                        if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                            s << ", __qt_offset_of_" << argument->indexedName();
                        }
                    }
                }
            }
        }
    }
}

void CppImplGenerator::writeFunctionCallArguments(QTextStream &s,
        const MetaFunctional *java_function,
        const QString &prefix,
        Option options) {
    const MetaArgumentList& arguments = java_function->arguments();

    int written_arguments = 0;
    for (int i = 0; i < arguments.size(); ++i) {
        const MetaArgument *argument = arguments.at(i);
        bool hasConversionRule = java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1);

        if ((options & SkipRemovedArguments) == SkipRemovedArguments
                && !hasConversionRule
                && java_function->argumentRemoved(i + 1)!=ArgumentRemove_No) {
            continue;
        }

        /*if (argument->type()->typeEntry()->isObject() && argument->type()->actualIndirections() == 0
                && !java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)) {
            ReportHandler::warning(QString("Object type '%1' passed as value. Resulting code will not compile.  %2")
                                   .arg(argument->type()->cppSignature())
                                   .arg(java_function->fullName()));
        }*/
        if(argument->type()->isNativePointer()){
            ReportHandler::debugFull(QString("native pointer pattern for '%1'  %2")
                                     .arg(argument->type()->cppSignature(), java_function->fullName()));
        }

        if (written_arguments++ > 0) {
            s << ", ";
        }

        bool enum_as_int = (options & EnumAsInts)
                            && (argument->type()->typeEntry()->isEnum()
                                    || argument->type()->typeEntry()->isFlags())
                            && argument->type()->indirections().isEmpty()
                            && (argument->type()->getReferenceType()!=MetaType::Reference || argument->type()->isConstant());
        if (argument->type()->isEnum()) {
            enum_as_int |= !static_cast<const EnumTypeEntry *>(argument->type()->typeEntry())->isPublic();
        }

        int paren = 0;
        if ((!(options & NoCasts) && !enum_as_int) || ((options & ForceEnumCast) && argument->type()->isEnum())) {

            // If the type in the signature is specified without template instantiation, but the
            // class is actually a template class, then we have troubles.
            if ( argument->type()->indirections().isEmpty()
                 && (argument->type()->getReferenceType()!=MetaType::Reference || argument->type()->isConstant())
                 && (argument->type()->isEnum()
                  || argument->type()->isPrimitive()
                  || argument->type()->isPrimitiveChar()
                  || argument->type()->isFlags())
                ) {
                if(argument->type()->isPrimitive() && !hasConversionRule)
                    s << "static_cast<";
                writeTypeInfo(s, argument->type(), Option(SkipName | ForceValueType));
                if(argument->type()->isPrimitive() && !hasConversionRule)
                    s << ">";
                s << "(";
                ++paren;
            }
        }
        if (argument->type()->isSmartPointer() && prefix=="__qt_") {
            const SmartPointerTypeEntry* pentry = static_cast<const SmartPointerTypeEntry*>(argument->type()->typeEntry());
            switch(pentry->type()){
            case SmartPointerTypeEntry::unique_ptr:
                s << "std::move(";
                ++paren;
                break;
            case SmartPointerTypeEntry::QScopedPointer:
                Q_ASSERT(argument->type()->instantiations().size()>0);
                s << "QScopedPointer<";
                writeTypeInfo(s, argument->type()->instantiations()[0], SkipName);
                s << ">(";
                ++paren;
                break;
            default:
                break;
            }
        }
        if(argument->type()->getReferenceType()==MetaType::RReference){
            s << "std::move(";
            ++paren;
        }

        if (!(argument->type()->isPrimitive() || argument->type()->isPrimitiveChar())
                || java_function->hasConversionRule(TS::NativeCode, argument->argumentIndex() + 1)
            ) {
            s << prefix;
        }
        s << argument->indexedName();
        for(int i=0; i<paren; ++i)
            s << ")";
        if(java_function->useArgumentAsArray(argument->argumentIndex() + 1)
            && !java_function->useArgumentAsBuffer(argument->argumentIndex() + 1)){
            if(java_function->insertUtilArgument(argument->argumentIndex() + 1) && (options & SkipRemovedArguments)){
                int lengthParameter = java_function->utilArgumentIndex(argument->argumentIndex() + 1);
                if(lengthParameter>0 && lengthParameter<=arguments.size()){
                    const MetaArgument *lengthParam = arguments[lengthParameter - 1];
                    if(!lengthParam || lengthParam->argumentIndex()+1!=lengthParameter){
                        lengthParam = nullptr;
                        for(const MetaArgument *argument : arguments) {
                            if(argument && argument->argumentIndex()+1==lengthParameter){
                                lengthParam = argument;
                            }
                        }
                    }
                    if(lengthParam && java_function->argumentRemoved(lengthParam->argumentIndex() + 1)==ArgumentRemove_No){
                        s << ", __qt_offset_of_" << argument->indexedName();
                    }
                }
            }
        }
    }
}

void CppImplGenerator::writeExtraIncludes(QTextStream &s, const MetaClass *java_class, IncludeList includes, QSet<QString>& dedupe, bool skipQtJambi) {
    if(java_class->typeEntry()->designatedInterface()){
        includes << java_class->typeEntry()->designatedInterface()->extraIncludes();
    }
    QSet<const MetaClass *> classes;
    const MetaClass *_cls = java_class;
    while(_cls){
        classes << _cls;
        for(const MetaClass *ifc : _cls->interfaces()){
            classes << ifc;
        }
        _cls = _cls->baseClass();
    }
    classes.remove(java_class);
    QList<const MetaClass *> _classes = classes.values();
    std::sort(_classes.begin(), _classes.end(), [](const MetaClass *a, const MetaClass *b) -> bool {
        return a->name() < b->name();
    });
    for(const MetaClass *cls : std::as_const(_classes)){
        for(const Include& inc : cls->typeEntry()->extraIncludes()){
            if(inc.type==Include::IncludePath && inc.inherited){
                includes << inc;
            }
        }
        if(cls->typeEntry()->designatedInterface()){
            for(const Include& inc : cls->typeEntry()->designatedInterface()->extraIncludes()){
                if(inc.type==Include::IncludePath && inc.inherited){
                    includes << inc;
                }
            }
        }
    }

    std::sort(includes.begin(), includes.end());
    auto used = dedupe.size();
    bool hasPch = !java_class->typeEntry()->precompiledHeader().isEmpty();
    QString nonincludeBase;
    if(hasPch){
        if(auto ts = database()->findTypeSystem(java_class->typeEntry()->targetTypeSystem())){
            nonincludeBase = ts->qtLibrary()+"/";
        }
    }
    for(const Include &i : std::as_const(includes)) {
        QStringView inc = i.name;
        if (i.type != Include::TargetLangImport
                && !(hasPch && inc.startsWith(nonincludeBase) && !inc.mid(nonincludeBase.length()).contains('/'))) {
            if(skipQtJambi){
                if(!i.name.startsWith("QtJambi")){
                    writeInclude(s, i, dedupe);
                }
            }else{
                writeInclude(s, i, dedupe);
            }
        }
    }

    if (used<dedupe.size())
        s << '\n';
}

void CppImplGenerator::writeExtraIncludes(QTextStream &s, const MetaFunctional *functional, IncludeList includes, QSet<QString>& dedupe, bool skipQtJambi) {
    std::sort(includes.begin(), includes.end());

    bool hasPch = !functional->typeEntry()->precompiledHeader().isEmpty();
    QString nonincludeBase;
    if(hasPch){
        if(auto ts = database()->findTypeSystem(functional->typeEntry()->targetTypeSystem())){
            nonincludeBase = ts->qtLibrary()+"/";
        }
    }

    auto used = dedupe.size();
    for(const Include &i : std::as_const(includes)) {
        QStringView inc = i.name;
        if (i.type != Include::TargetLangImport
                && !(hasPch && inc.startsWith(nonincludeBase) && !inc.mid(nonincludeBase.length()).contains('/'))) {
            if(skipQtJambi){
                if(!i.name.startsWith("QtJambi")){
                    writeInclude(s, i, dedupe);
                }
            }else{
                writeInclude(s, i, dedupe);
            }
        }
    }

    if (used<dedupe.size())
        s << '\n';
}

QString computeMangledTypeName(const MetaType *type){
    QString mangledTypeName;
    if(type->typeEntry()->isFunctional()){
        mangledTypeName = type->typeEntry()->name();
    }else{
        mangledTypeName = type->typeEntry()->qualifiedCppName();
    }
    if(mangledTypeName=="qtjamireal")
        mangledTypeName = "double";
    mangledTypeName = CppGenerator::toIdString(mangledTypeName);
    if(!type->instantiations().isEmpty()){
        mangledTypeName += "_lt";
        for(const MetaType* inst : type->instantiations()){
            mangledTypeName += "_" + computeMangledTypeName(inst);
        }
        mangledTypeName += "_gt";
    }
    for(bool ind : type->indirections()){
        mangledTypeName += ind ? "_cptr" : "_ptr";
    }
    if(type->getReferenceType()==MetaType::Reference){
        if(type->isConstant()){
            mangledTypeName += "_cref";
        }else{
            mangledTypeName += "_ref";
        }
    }else if(type->getReferenceType()==MetaType::RReference){
        if(type->isConstant()){
            mangledTypeName += "_crval";
        }else{
            mangledTypeName += "_rval";
        }
    }else{
        if(type->isConstant()){
            mangledTypeName += "_const";
        }
    }
    return mangledTypeName;
}

void CppImplGenerator::writeTypeConversion(QTextStream &s, const MetaFunction *function, MetaType *type, int index, const QString& metaTypeId, QStringList& converterFunctions, QSet<QString> &forwardDeclarations){
    if(!type){
        s << "{QMetaType::Void}";
        return;
    }
    switch(QMetaType::fromName(qPrintable(type->normalizedSignature())).id()){
    case QMetaType::UChar:       s << "{QMetaType::UChar}"; return;
    case QMetaType::Char:        s << "{QMetaType::Char}"; return;
    case QMetaType::SChar:       s << "{QMetaType::SChar}"; return;
    case QMetaType::Char32:      s << "{QMetaType::Char32}"; return;
    case QMetaType::UShort:      s << "{QMetaType::UShort}"; return;
    case QMetaType::Short:       s << "{QMetaType::Short}"; return;
    case QMetaType::UInt:        s << "{QMetaType::UInt}"; return;
    case QMetaType::Int:         s << "{QMetaType::Int}"; return;
    case QMetaType::ULongLong:   s << "{QMetaType::ULongLong}"; return;
    case QMetaType::LongLong:    s << "{QMetaType::LongLong}"; return;
    case QMetaType::ULong:       s << "{QMetaType::ULong}"; return;
    case QMetaType::Long:        s << "{QMetaType::Long}"; return;
    case QMetaType::Char16:      s << "{QMetaType::Char16}"; return;
    case QMetaType::QChar:       s << "{QMetaType::QChar}"; return;
    case QMetaType::Float:       s << "{QMetaType::Float}"; return;
    case QMetaType::Double:      s << "{QMetaType::Double}"; return;
    case QMetaType::Bool:        s << "{QMetaType::Bool}"; return;
    case QMetaType::QString:     s << "{QMetaType::QString}"; return;
    case QMetaType::QVariant:    s << "{QMetaType::QVariant}"; return;
    case QMetaType::QByteArray:  s << "{QMetaType::QByteArray}"; return;
    default: break;
    }

    const QString mangledTypeName = computeMangledTypeName(type);
    {
        s << "{ // ";
        writeTypeInfo(s, type, Option(SkipName));
        s << '\n';
        {
            s << INDENT << "  " << metaTypeId << "," << '\n';
            s << INDENT << "  \"";
            if(function->useArgumentAsString(index)){
                s << "java/lang/String";
            }else if(function->useArgumentAsArray(index)){
                if(function->useArgumentAsBuffer(index)){
                    if(type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()){
                        if(type->typeEntry()->targetLangName()=="int"){
                            s << "java/nio/IntBuffer";
                        }else if(type->typeEntry()->targetLangName()=="long"){
                            s << "java/nio/LongBuffer";
                        }else if(type->typeEntry()->targetLangName()=="short"){
                            s << "java/nio/ShortBuffer";
                        }else if(type->typeEntry()->targetLangName()=="byte"){
                            s << "java/nio/ByteBuffer";
                        }else if(type->typeEntry()->targetLangName()=="char"){
                            s << "java/nio/CharBuffer";
                        }else if(type->typeEntry()->targetLangName()=="float"){
                            s << "java/nio/FloatBuffer";
                        }else if(type->typeEntry()->targetLangName()=="double"){
                            s << "java/nio/DoubleBuffer";
                        }else{
                            s << "java/nio/Buffer";
                        }
                    }else{
                        s << "java/nio/Buffer";
                    }
                }else if(type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()){
                    if(type->typeEntry()->targetLangName()=="int"){
                        s << "[I";
                    }else if(type->typeEntry()->targetLangName()=="long"){
                        s << "[J";
                    }else if(type->typeEntry()->targetLangName()=="short"){
                        s << "[S";
                    }else if(type->typeEntry()->targetLangName()=="byte"){
                        s << "[B";
                    }else if(type->typeEntry()->targetLangName()=="boolean"){
                        s << "[Z";
                    }else if(type->typeEntry()->targetLangName()=="char"){
                        s << "[C";
                    }else if(type->typeEntry()->targetLangName()=="float"){
                        s << "[F";
                    }else if(type->typeEntry()->targetLangName()=="double"){
                        s << "[D";
                    }
                }else{
                    s << "[L" << type->typeEntry()->qualifiedTargetLangJNIName() << ";";
                }
            }else{
                QString replacedJavaType;
                QString replacedJniType;
                QString replacedType = function->typeReplaced(index, &replacedJavaType, &replacedJniType);
                if(!replacedJavaType.isEmpty()){
                    s << replacedJavaType.replace('.', '/');
                }else if(!replacedType.isEmpty()){
                    s << annotationFreeTypeName(replacedType).replace('.', '/');
                }else if(type->typeEntry()->isVoid() || type->isNativePointer())
                    s << "io/qt/QNativePointer";
                else
                    s << type->typeEntry()->qualifiedTargetLangJNIName();
            }
            s << "\"," << '\n';

            QStringList pps = getFunctionPPConditions(function);
            if(!function->declaringClass()->typeEntry()->ppCondition().isEmpty()){
                pps.append(function->declaringClass()->typeEntry()->ppCondition());
                pps.removeDuplicates();
            }
            QString tsId = priGenerator->subDirectoryForClass(function->declaringClass(), PriGenerator::CppDirectory);
            bool resetObjectAfterUse = function->resetObjectAfterUse(index);
            QString _mangledTypeName = mangledTypeName;
            if(resetObjectAfterUse)
                _mangledTypeName += QLatin1String("_InvalidateAfterUse");
            if(nativeToJavaConverterInfos[tsId].contains(_mangledTypeName)){
                if(!type->typeEntry()->ppCondition().isEmpty()){
                    QString strg;
                    QTextStream stream(&strg);
                    stream << "#if " << type->typeEntry()->ppCondition()
                           << '\n'
                           << QString("bool nativeToJavaConverter_%1(JNIEnv*, QtJambiScope*, const void*, jvalue&, bool); // declared in %2").arg(_mangledTypeName, nativeToJavaConverterInfos[tsId][_mangledTypeName]->qualifiedCppName())
                           << '\n' << "#endif // " << type->typeEntry()->ppCondition() << '\n';
                    forwardDeclarations.insert(strg);
                }else{
                    forwardDeclarations.insert(QString("bool nativeToJavaConverter_%1(JNIEnv*, QtJambiScope*, const void*, jvalue&, bool); // declared in %2").arg(_mangledTypeName, nativeToJavaConverterInfos[tsId][_mangledTypeName]->qualifiedCppName()));
                }
                s << INDENT << "  &nativeToJavaConverter_" << _mangledTypeName << "," << '\n';
            }else{
                QString nativeToJavaConverter;
                bool isCustomized = false;
                {
                    INDENTATIONRESET(INDENT);
                    QTextStream s(&nativeToJavaConverter);
                    s << INDENT << "Q_UNUSED(env)" << '\n';
                    QString _in;
                    {
                        QTextStream s(&_in);
                        s << "*reinterpret_cast<";
                        writeTypeInfo(s, type, Option(SkipName | ExcludeReference | ExcludeConst));
                        s << " const*>(in)";
                    }
                    QString outArg;
                    QString outBoxing;
                    if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                        QString qualifiedTargetLangName = type->typeEntry()->qualifiedTargetLangName();
                        if(qualifiedTargetLangName=="boolean"){
                            outArg = "out.z";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.z);";
                        }else if(qualifiedTargetLangName=="byte"){
                            outArg = "out.b";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.b);";
                        }else if(qualifiedTargetLangName=="short"){
                            outArg = "out.s";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.s);";
                        }else if(qualifiedTargetLangName=="int"){
                            outArg = "out.i";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.i);";
                        }else if(qualifiedTargetLangName=="long"){
                            outArg = "out.j";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.j);";
                        }else if(qualifiedTargetLangName=="char"){
                            outArg = "out.c";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.c);";
                        }else if(qualifiedTargetLangName=="float"){
                            outArg = "out.f";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.f);";
                        }else if(qualifiedTargetLangName=="double"){
                            outArg = "out.d";
                            outBoxing = "out.l = qtjambi_cast<jobject>(env, out.d);";
                        }else{
                            outArg = "out.l";
                        }
                    }else{
                        outArg = "out.l";
                    }
                    QString scopedConvert1;
                    bool isCustomized1 = false;
                    {
                        QTextStream _s(&scopedConvert1);
                        isCustomized1 = writeQtToJava(_s,
                                                      type,
                                                      _in.trimmed(),
                                                      outArg,
                                                      function, nullptr,
                                                      index,
                                                      Option(NoTmpVariable | OptionalScope),
                                                      "env",
                                                      "scope");
                    }
                    QString scopedConvert2;
                    bool isCustomized2 = false;
                    {
                        QTextStream _s(&scopedConvert2);
                        isCustomized2 = writeQtToJava(_s,
                                                      type,
                                                      _in.trimmed(),
                                                      outArg,
                                                      function, nullptr,
                                                      index,
                                                      Option(NoTmpVariable),
                                                      "env",
                                                      "");
                    }
                    bool checkedScope = false;
                    if (resetObjectAfterUse){
                        s << INDENT << "if(!scope)" << '\n'
                          << INDENT << "    return false;" << '\n';
                        checkedScope = true;
                    }
                    if(scopedConvert1==scopedConvert2){
                        if(!checkedScope){
                            if((scopedConvert1.contains("*scope") || scopedConvert1.contains("scope->"))
                                    && (!scopedConvert1.contains("if(scope)") || !scopedConvert1.contains("if(!scope)"))){
                                s << INDENT << "if(!scope)" << '\n'
                                  << INDENT << "    return false;" << '\n';
                                checkedScope = true;
                            }else if(!resetObjectAfterUse){
                                s << INDENT << "Q_UNUSED(scope)" << '\n';
                            }
                        }
                        s << scopedConvert1;
                        isCustomized |= isCustomized1;
                    }else if(!checkedScope && (scopedConvert1.contains("*scope") || scopedConvert1.contains("scope->"))
                             && (!scopedConvert1.contains("if(scope)") || !scopedConvert1.contains("if(!scope)"))){
                        s << INDENT << "if(!scope)" << '\n'
                          << INDENT << "    return false;" << '\n';
                        checkedScope = true;
                        s << scopedConvert1;
                        isCustomized |= isCustomized1;
                    }else{
                        if(checkedScope){
                            for(const QString& line : scopedConvert1.split(QStringLiteral(u"\n"))){
                                if(!line.trimmed().isEmpty()){
                                    s << '\n';
                                    if(!line.startsWith(QLatin1Char('#')))
                                        s << "    ";
                                    s << line;
                                }
                            }
                        }else{
                            s << INDENT << "if(scope){";
                            for(const QString& line : scopedConvert1.split(QStringLiteral(u"\n"))){
                                if(!line.trimmed().isEmpty()){
                                    s << '\n';
                                    if(!line.startsWith(QLatin1Char('#')))
                                        s << "    ";
                                    s << line;
                                }
                            }
                            s << '\n' << INDENT << "}else{";
                            for(const QString& line : scopedConvert2.split(QStringLiteral(u"\n"))){
                                if(!line.trimmed().isEmpty()){
                                    s << '\n';
                                    if(!line.startsWith(QLatin1Char('#')))
                                        s << "    ";
                                    s << line;
                                }
                            }
                            s << '\n' << INDENT << "}" << '\n';
                        }
                        isCustomized |= isCustomized1;
                        isCustomized |= isCustomized2;
                    }
                    if(!outBoxing.isEmpty()){
                        s << INDENT << "if(forceBoxedType)" << '\n';
                        s << INDENT << "    " << outBoxing << '\n';
                    }
                    if (resetObjectAfterUse){
                        //isCustomized = true;
                        if (type->isContainer()){
                            if(static_cast<const ContainerTypeEntry *>(type->typeEntry())->type()==ContainerTypeEntry::std_array){
                                s << INDENT << "scope->addArrayInvalidation(env, out.l);" << '\n';
                            }else{
                                s << INDENT << "scope->addContainerInvalidation(env, out.l);" << '\n';
                            }
                        }else if (type->isArray()){
                            s << INDENT << "scope->addArrayInvalidation(env, out.l);" << '\n';
                        }else{
                            s << INDENT << "scope->addObjectInvalidation(env, out.l);" << '\n';
                        }
                    }
                    s << INDENT << "return true;" << '\n';
                }
                if(isCustomized){
                    s << INDENT << "  [](JNIEnv* env, QtJambiScope* scope, const void* in, jvalue& out, bool";
                    if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                        s << " forceBoxedType";
                    }
                    s << ")->bool{";
                    for(const QString& line : nativeToJavaConverter.split(QStringLiteral(u"\n"))){
                        if(!line.isEmpty()){
                            s << '\n';
                            if(!line.startsWith(QLatin1Char('#')))
                                s << INDENT << "      ";
                            s << line;
                        }
                    }
                    s << '\n' << INDENT << "  }," << '\n';
                }else{
                    if(!type->typeEntry()->ppCondition().isEmpty()){
                        QString strg;
                        QTextStream stream(&strg);
                        stream << "#if " << type->typeEntry()->ppCondition()
                               << '\n'
                               << QString("bool nativeToJavaConverter_%1(JNIEnv*, QtJambiScope*, const void*, jvalue&, bool);").arg(_mangledTypeName)
                               << '\n' << "#endif // " << type->typeEntry()->ppCondition() << '\n';
                        forwardDeclarations.insert(strg);
                    }else{
                        forwardDeclarations.insert(QString("bool nativeToJavaConverter_%1(JNIEnv*, QtJambiScope*, const void*, jvalue&, bool);").arg(_mangledTypeName));
                    }
                    QString functionCode;
                    {
                        QTextStream s(&functionCode);
                        if(!type->typeEntry()->ppCondition().isEmpty())
                            s << "#if " << type->typeEntry()->ppCondition() << '\n';
                        s << "bool nativeToJavaConverter_" << _mangledTypeName << "(JNIEnv* env, QtJambiScope* scope, const void* in, jvalue& out, bool";
                        if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                            s << " forceBoxedType";
                        }
                        s << ") {";
                        for(const QString& line : nativeToJavaConverter.split(QStringLiteral(u"\n"))){
                            if(!line.isEmpty()){
                                s << '\n';
                                if(!line.startsWith(QLatin1Char('#')))
                                    s << "    ";
                                s << line;
                            }
                        }
                        s << '\n' << "}" << '\n';
                        if(!type->typeEntry()->ppCondition().isEmpty())
                            s << "#endif // " << type->typeEntry()->ppCondition() << '\n';
                    }
                    converterFunctions << functionCode;
                    s << INDENT << "  &nativeToJavaConverter_" << _mangledTypeName << "," << '\n';
                    nativeToJavaConverterInfos[tsId].insert(_mangledTypeName, function->ownerClass());
                }
            }

            if(javaToNativeConverterInfos[tsId].contains(mangledTypeName)){
                if(type->typeEntry()->ppCondition().isEmpty()){
                    forwardDeclarations.insert(QString("bool javaToNativeConverter_%1(JNIEnv*, QtJambiScope*, jvalue, void* &, jValueType); // declared in %2").arg(mangledTypeName, javaToNativeConverterInfos[tsId][mangledTypeName]->qualifiedCppName()));
                }else{
                    QString strg;
                    QTextStream stream(&strg);
                    stream << "#if " << type->typeEntry()->ppCondition()
                           << '\n'
                           << QString("bool javaToNativeConverter_%1(JNIEnv*, QtJambiScope*, jvalue, void* &, jValueType); // declared in %2").arg(mangledTypeName, javaToNativeConverterInfos[tsId][mangledTypeName]->qualifiedCppName())
                           << '\n' << "#endif // " << type->typeEntry()->ppCondition() << '\n';
                    forwardDeclarations.insert(strg);
                }
                s << INDENT << "  &javaToNativeConverter_" << mangledTypeName;
            }else{
                QString javaToNativeConverter;
                bool isCustomized = false;
                {
                    QTextStream s(&javaToNativeConverter);
                    INDENTATIONRESET(INDENT);
                    s << INDENT << "Q_UNUSED(env)" << '\n';
                    QString javaIn = QLatin1String("in.l");
                    if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                        QString qualifiedTargetLangName = type->typeEntry()->qualifiedTargetLangName();
                        s << INDENT << jniName(type) << " _in;" << '\n';
                        s << INDENT << "switch(valueType){" << '\n';
                        s << INDENT << "case jValueType::l:" << '\n';
                        if(qualifiedTargetLangName=="int"){
                            s << INDENT << "    _in = qtjambi_cast<jint>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="short"){
                            s << INDENT << "    _in = qtjambi_cast<jshort>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="byte"){
                            s << INDENT << "    _in = qtjambi_cast<jbyte>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="long"){
                            s << INDENT << "    _in = qtjambi_cast<jlong>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="float"){
                            s << INDENT << "    _in = qtjambi_cast<float>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="double"){
                            s << INDENT << "    _in = qtjambi_cast<double>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="boolean"){
                            s << INDENT << "    _in = qtjambi_cast<jboolean>(env, in.l);" << '\n';
                        }else if(qualifiedTargetLangName=="char"){
                            s << INDENT << "    _in = qtjambi_cast<jchar>(env, in.l);" << '\n';
                        }
                        s << INDENT << "break;" << '\n';
                        s << INDENT << "default:" << '\n';
                        if(qualifiedTargetLangName=="boolean"){
                            s << INDENT << "    _in = in.z;" << '\n';
                        }else if(qualifiedTargetLangName=="byte"){
                            s << INDENT << "    _in = in.b;" << '\n';
                        }else if(qualifiedTargetLangName=="short"){
                            s << INDENT << "    _in = in.s;" << '\n';
                        }else if(qualifiedTargetLangName=="int"){
                            s << INDENT << "    _in = in.i;" << '\n';
                        }else if(qualifiedTargetLangName=="long"){
                            s << INDENT << "    _in = in.j;" << '\n';
                        }else if(qualifiedTargetLangName=="char"){
                            s << INDENT << "    _in = in.c;" << '\n';
                        }else if(qualifiedTargetLangName=="float"){
                            s << INDENT << "    _in = in.f;" << '\n';
                        }else if(qualifiedTargetLangName=="double"){
                            s << INDENT << "    _in = in.d;" << '\n';
                        }else{
                            s << INDENT << "    _in = in.j;" << '\n';
                        }
                        s << INDENT << "break;" << '\n';
                        s << INDENT << "}" << '\n';
                        javaIn = QLatin1String("_in");
                    }
                    QScopedPointer<MetaType> argumentType(type->copy());
                    QScopedPointer<MetaType> ptrToArgumentType(type->copy());
                    {
                        QList<bool> indirections = ptrToArgumentType->indirections();
                        indirections << false;
                        ptrToArgumentType->setIndirections( indirections );
                    }

                    QString scopedConvert;
                    {
                        QTextStream _s(&scopedConvert);
                        if(function->useArgumentAsString(index)){
                            javaIn = "jstring(in.l)";
                        }else if(function->useArgumentAsArray(index)
                            && !function->useArgumentAsBuffer(index)){
                            if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar())){
                                if(type->typeEntry()->targetLangName()=="int"){
                                    javaIn = "jintArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="long"){
                                    javaIn = "jlongArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="short"){
                                    javaIn = "jshortArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="byte"){
                                    javaIn = "jbyteArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="boolean"){
                                    javaIn = "jbooleanArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="char"){
                                    javaIn = "jcharArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="float"){
                                    javaIn = "jfloatArray(in.l)";
                                }else if(type->typeEntry()->targetLangName()=="double"){
                                    javaIn = "jdoubleArray(in.l)";
                                }
                            }else{
                                javaIn = "jobjectArray(in.l)";
                            }
                        }
                        isCustomized |= writeJavaToQt(_s,
                                                      type,
                                                      "out",
                                                      javaIn,
                                                      function,
                                                      nullptr,
                                                      index,
                                                      Option(OptionalScope),
                                                      "env",
                                                      "scope");
                    }
                    if(!scopedConvert.contains("scope"))
                        s << INDENT << "Q_UNUSED(scope)" << '\n';
                    s << scopedConvert;
                    s << INDENT << "return true;" << '\n';
                }
                if(isCustomized){
                    s << INDENT << "  [](JNIEnv* env, QtJambiScope* scope, jvalue in, void* &out, jValueType";
                    if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                        s << " valueType";
                    }
                    s << ") -> bool {";
                    {
                        INDENTATION(INDENT);
                        for(const QString& line : javaToNativeConverter.split(QStringLiteral(u"\n"))){
                            if(!line.isEmpty()){
                                s << '\n';
                                if(!line.startsWith(QLatin1Char('#')))
                                    s << INDENT;
                                s << "  " << line;
                            }
                        }
                    }
                    s << '\n' << INDENT << "  }";
                }else{
                    if(type->typeEntry()->ppCondition().isEmpty()){
                        forwardDeclarations.insert(QString("bool javaToNativeConverter_%1(JNIEnv*, QtJambiScope*, jvalue, void* &, jValueType);").arg(mangledTypeName));
                    }else{
                        QString strg;
                        QTextStream stream(&strg);
                        stream << "#if " << type->typeEntry()->ppCondition()
                               << '\n'
                               << QString("bool javaToNativeConverter_%1(JNIEnv*, QtJambiScope*, jvalue, void* &, jValueType);").arg(mangledTypeName)
                               << '\n' << "#endif // " << type->typeEntry()->ppCondition() << '\n';
                        forwardDeclarations.insert(strg);
                    }
                    QString functionCode;
                    {
                        QTextStream s(&functionCode);
                        if(!type->typeEntry()->ppCondition().isEmpty())
                            s << "#if " << type->typeEntry()->ppCondition() << '\n';
                        s << "bool javaToNativeConverter_" << mangledTypeName << "(JNIEnv* env, QtJambiScope* scope, jvalue in, void* &out, jValueType";
                        if((type->typeEntry()->isPrimitive() || type->typeEntry()->isQChar()) && type->indirections().isEmpty()){
                            s << " valueType";
                        }
                        s << ") {";
                        for(const QString& line : javaToNativeConverter.split(QStringLiteral(u"\n"))){
                            if(!line.isEmpty()){
                                s << '\n';
                                if(!line.startsWith(QLatin1Char('#')))
                                    s << "    ";
                                s << line;
                            }
                        }
                        s << '\n' << "}" << '\n';
                        if(!type->typeEntry()->ppCondition().isEmpty())
                            s << "#endif //" << type->typeEntry()->ppCondition() << '\n';
                    }
                    converterFunctions << functionCode;
                    s << INDENT << "  &javaToNativeConverter_" << mangledTypeName;
                    javaToNativeConverterInfos[tsId].insert(mangledTypeName, function->ownerClass());
                }
            }
        }
        s << "}";
    }
}

void CppImplGenerator::writeArgumentConversion(QTextStream &s, const MetaFunction *function, QStringList& converterFunctions, QSet<QString> &forwardDeclarations){
    MetaArgumentList arguments;
    for (int i = 0; i < function->arguments().size(); ++i) {
        if(function->argumentRemoved(i+1)==ArgumentRemove_No){
            arguments << function->arguments()[i];
        }
    }
    {
        INDENTATION(INDENT);
        writeTypeConversion(s,
                            function,
                            function->type(),
                            0,
                            "method.returnType()",
                            converterFunctions,
                            forwardDeclarations
                        );
        if(!arguments.isEmpty())
            s << "," << '\n';
        for(int i=0; i<arguments.size(); ++i){
            MetaArgument* argument = arguments[i];
            s << INDENT;
            writeTypeConversion(s,
                                function,
                                argument->type(),
                                argument->argumentIndex()+1,
                                "method.parameterType(" + QString::number(i) + ")",
                                converterFunctions,
                                forwardDeclarations
                            );
            if(i+1<arguments.size())
                s << "," << '\n';
        }
    }
}

void CppImplGenerator::writeMetaInfo(QTextStream &s, const MetaClass *cls,
                                     const QList<const MetaFunction *> &signalsInTargetLang,
                                     bool isInterface){
    Q_UNUSED(isInterface)
    if (!cls)
        return;
    const ComplexTypeEntry *entry = cls->typeEntry();
    if ((entry->codeGeneration() & ~TypeEntry::InheritedByTypeSystem) == TypeEntry::GenerateForSubclass)
        return;

    QSet<QString> forwardDeclarations;
    QStringList converterFunctions;
    QString code;
    // The meta info of a class is generated in three parts:
    // - static_meta_info_<cls>: a constant RegistryAPI::StaticTypeEntry making the type known immediately,
    // - initialize_meta_info_<cls>(): registrations to be done immediately (meta types, enums, polymorphy, code injections...),
    // - load_meta_info_<cls>(TypeRegistry&): details loaded on demand (functions, constructors, signals, shell size, deleter...).
    const QString metaInfoId = CppGenerator::toIdString(cls->typeEntry()->qualifiedCppName());
    QString eagerCode;
    QString detailCode;
    QString staticEntryKind = QStringLiteral(u"None");
    bool staticEntryHasSize = false;
    bool staticEntryHasMetaObject = false;
    bool staticEntryIsValueOwner = false;
    bool staticEntryIsIterator = false;
    QString staticEntryContainerName;
    QString staticEntryJavaName;
    QString staticEntryMetaType; // MetaTypeGetter of the class, empty if none
    QString staticEntryContainerAccess; // NewContainerAccessFunction of a class inheriting a container, empty if none
    bool staticEntryIsNativeInterface = false;
    QString polymorphyCode;              // polymorphy handler functions
    QStringList polymorphyHandlerRows;   // rows of the StaticPolymorphyHandler table
    QStringList interfaceOffsetRows;     // rows of the StaticInterfaceOffset table
    // returns the name of a new polymorphy handler function and adds its table row
    // otherTypeId is the base type (isBaseConverter) or the target type of the handler, the other one is the class itself
    auto newPolymorphyHandler = [&polymorphyHandlerRows, &metaInfoId](const QString& otherTypeId, bool isBaseConverter) -> QString {
        QString name = QStringLiteral(u"polymorphy_handler_%1_%2").arg(metaInfoId).arg(polymorphyHandlerRows.size());
        polymorphyHandlerRows << QStringLiteral(u"RegistryAPI::StaticPolymorphyHandler{%1, &%2, RegistryAPI::StaticPolymorphyHandler::%3}")
                                    .arg(otherTypeId, name, isBaseConverter ? QStringLiteral(u"BaseConverter") : QStringLiteral(u"TargetConverter"));
        return name;
    };
    QString nativeInterfaceElseJavaName; // native interface with preprocessor condition: entry in the #else branch
    QString enumCode;   // static type entries of the enums
    QString nestedRefs; // references to the enums' entries
    {
        QTextStream s(&eagerCode);
        QTextStream d(&detailCode);

        {
            INDENTATION(INDENT);
            writeCodeInjections(s, cls->typeEntry(), CodeSnip::Beginning, TS::MetaInfo);

            const QString qtName = entry->qualifiedCppName();
            const QString javaTypeName = [entry]()->QString{
                    QString javaPackage = entry->javaPackage();
                    QString javaName =  entry->lookupName();
                    if (!javaPackage.isEmpty()) {
                        javaName.prepend(javaPackage.replace(".", "/") + "/");
                    }
                    if(javaName.endsWith("$ConcreteWrapper")){
                        javaName.chop(16);
                    }
                    if(javaName.endsWith("$Impl")){
                        javaName.chop(5);
                    }
                    return javaName;
            }();
            staticEntryJavaName = javaTypeName;
            if(cls->typeEntry()->isIterator()){
                staticEntryKind = QStringLiteral(u"IteratorType");
                staticEntryIsIterator = true;
                staticEntryContainerName = cls->enclosingClass()->typeEntry()->qualifiedCppName();
            }else if(!cls->isNamespace()
                    && !cls->isFake()
                    && cls->typeEntry()!=database()->qvariantType()
                    && cls->typeEntry()!=database()->qcharType()
                    && cls->typeEntry()!=database()->qstringType()){

                // the type's own meta type is registered by the static type entry (staticEntryMetaType)
                {
                    CustomFunction customLegacyConstructor = entry->customConstructor(ComplexTypeEntry::LegacyCopyConstructor);
                    CustomFunction customCopyConstructor = entry->customConstructor(ComplexTypeEntry::CopyConstructor);
                    CustomFunction customMoveConstructor = entry->customConstructor(ComplexTypeEntry::MoveConstructor);
                    CustomFunction customDefaultConstructor = entry->customConstructor(ComplexTypeEntry::DefaultConstructor);
                    CustomFunction customDestructor = entry->customDestructor();
                    QString constructorCopyName;
                    QString constructorDefaultName;
                    QString constructorMoveName;
                    QString destructorName;
                    if(!customDestructor.name.isEmpty()){
                        destructorName = "&custom_destructor_" + CppGenerator::toIdString(entry->qualifiedCppName());
                    }
                    if(!customCopyConstructor.name.isEmpty()
                            || !customMoveConstructor.name.isEmpty()
                            || !customDefaultConstructor.name.isEmpty()
                            || !customDestructor.name.isEmpty()){
                        if(!customCopyConstructor.name.isEmpty()){
                            constructorCopyName = "&custom_copy_constructor_" + CppGenerator::toIdString(entry->qualifiedCppName());
                        }else{
                            constructorCopyName = "QtJambiPrivate::QMetaTypeInterfaceFunctions<" + entry->qualifiedCppName() + ">::copyCtr";
                        }
                        if(!customMoveConstructor.name.isEmpty()){
                            constructorMoveName = "&custom_move_constructor_" + CppGenerator::toIdString(entry->qualifiedCppName());
                        }else{
                            constructorMoveName = "QtJambiPrivate::QMetaTypeInterfaceFunctions<" + entry->qualifiedCppName() + ">::moveCtr";
                        }
                        if(!customDefaultConstructor.name.isEmpty()){
                            constructorDefaultName = "&custom_default_constructor_" + CppGenerator::toIdString(entry->qualifiedCppName());
                        }else{
                            constructorDefaultName = "QtJambiPrivate::QMetaTypeInterfaceFunctions<" + entry->qualifiedCppName() + ">::defaultCtr";
                        }
                        if(!customDestructor.name.isEmpty()){
                            destructorName = "&custom_destructor_" + CppGenerator::toIdString(entry->qualifiedCppName());
                        }
                    }
                    QMetaType metaType = QMetaType::fromName(entry->name().toLocal8Bit().constData());
                    if (!metaType.isValid() || metaType.id()>=QMetaType::HighestInternalId){
                        bool hiddenMetaObject = false;

                        Q_UNUSED(hiddenMetaObject)
                        bool emittedRegisterType = false;
                        if (!constructorCopyName.isEmpty()){
                            // the meta type is registered by the static type entry
                            staticEntryMetaType = QStringLiteral(u"&RegistryAPI::Private::customMetaTypeOf<%1, %2, %3, %4%5>")
                                                    .arg(qtName, constructorDefaultName, constructorCopyName, constructorMoveName,
                                                         destructorName.isEmpty() ? QString() : QStringLiteral(u", ") + destructorName);
                            emittedRegisterType = true;
                        }


                        if(!emittedRegisterType) {
                            // Look for default constructor, required for qRegisterMetaType
                            bool canRegister = false;
                            if(cls->isPublic() && !cls->isAbstract() && !cls->typeEntry()->skipMetaTypeRegistration()){
                                canRegister = cls->typeEntry()->isValue()
                                                || ((cls->typeEntry()->hasPublicCopyConstructor()
                                                       || cls->typeEntry()->customConstructor(ComplexTypeEntry::CopyConstructor).hasCode())
                                                   && (cls->typeEntry()->hasPublicDefaultConstructor()
                                                       || cls->typeEntry()->customConstructor(ComplexTypeEntry::DefaultConstructor).hasCode())
                                                   && (cls->typeEntry()->isDestructorPublic()
                                                       || cls->typeEntry()->customDestructor().hasCode())
                                                    && !cls->typeEntry()->skipMetaTypeRegistration());
                            }

                            if(canRegister){
                                staticEntryMetaType = QStringLiteral(u"&RegistryAPI::Private::registeredMetaTypeOf<%1>").arg(qtName);
                            }
                        }
                    }else{
                        staticEntryMetaType = QStringLiteral(u"&RegistryAPI::Private::registeredMetaTypeOf<%1>").arg(qtName);
                    }
                }

                bool isInterface = false;
                if (!entry->isInterface()){ //  ?? && cls->hasStandardConstructor() ??
                    for(MetaClass *iface : cls->interfaces()){
                        const InterfaceTypeEntry *ientry = static_cast<const InterfaceTypeEntry *>(iface->typeEntry());
                        if(ientry->origin()==cls->typeEntry()){
                            if(ientry->origin()->isContainer() || ientry->origin()->isValue() || !staticEntryMetaType.isEmpty()){
                                staticEntryKind = QStringLiteral(u"InterfaceValueType");
                            }else{
                                staticEntryKind = QStringLiteral(u"InterfaceType");
                            }
                            staticEntryHasSize = true;
                            if(ientry->isNativeInterface() || cls->typeEntry()->isNativeInterface()){
                                staticEntryIsNativeInterface = true; // registered by the static type entry
                            }
                            isInterface = true;
                            break;
                        }
                    }
                }
                if(!isInterface){
                    staticEntryHasSize = true;
                    if(cls->isQObject()){
                        staticEntryKind = QStringLiteral(u"QObjectType");
                    }else if(cls->typeEntry()->isContainer() || cls->typeEntry()->isValue() || !staticEntryMetaType.isEmpty()){
                        staticEntryKind = QStringLiteral(u"ValueType");
                    }else{
                        staticEntryKind = QStringLiteral(u"ObjectType");
                    }
                }
                writeCodeInjections(s, cls->typeEntry(), CodeSnip::Position1, TS::MetaInfo);

                QString javaPackage = entry->javaPackage();

                QString javaName =  entry->lookupName();

                if (!javaPackage.isEmpty()) {
                    javaName.prepend(javaPackage.replace(u'.', u'/') + u'/');
                }

                bool usedTypeID = false;
                if (!cls->isQObject() && cls->typeEntry()->isThreadAffine()){
                    const ComplexTypeEntry *entry = cls->typeEntry();
                    const QString& ownerCode = entry->threadAffinity();
                    if(ownerCode==QStringLiteral(u"main") || ownerCode==QStringLiteral(u"ui")){
                        d << INDENT << "registry.setOwnerFunction(&QtJambiAPI::mainThreadOwner);" << '\n';
                    }else if(ownerCode==QLatin1String("pixmap")){
                        d << INDENT << "registry.setOwnerFunction(&QtJambiAPI::getPixmapOwner);" << '\n';
                    }else{
                        d << INDENT << "registry.setOwnerFunction(&owner_function_" << CppGenerator::toIdString(entry->qualifiedCppName()).replace(u'(', u'_').replace(u')', u'_') << ");" << '\n';
                    }
                    usedTypeID = true;
                }

                if(!cls->isInterface()){
                    MetaFunctionList virtual_functions = cls->implementableFunctions();
                    if (!virtual_functions.isEmpty() && (entry->codeGeneration() & TypeEntry::GenerateNoShell)==0 && !cls->isFinal()){
                        usedTypeID = true;
                        d << INDENT << "registry.setFunctionInfos({";
                        if (!virtual_functions.isEmpty()) {
                            int digits = 4;
                            if(virtual_functions.size()>99)
                                digits = 3;
                            else if(virtual_functions.size()>9)
                                digits = 2;
                            else
                                digits = 1;
                            INDENTATION(INDENT);
                            for (int i = 0; i < virtual_functions.size(); ++i) {
                                d << '\n' << INDENT << "FunctionInfo{/* " << QStringLiteral(u"%1").arg(QString::number(i), digits) << " */ \"" << virtual_functions.at(i)->name() << "\", \""
                                   << jni_signature(virtual_functions.at(i), JNISignatureFormat(NoModification | SlashesAndStuff))
                                   << "\"";
                                if(virtual_functions.at(i)->wasPrivate() && virtual_functions.at(i)->isAbstract()){
                                    d << ", FunctionInfo::Flags(FunctionInfo::Private | FunctionInfo::Abstract)";
                                }else if(virtual_functions.at(i)->isAbstract()){
                                    d << ", FunctionInfo::Abstract";
                                }
                                d << "}";
                                if(i < virtual_functions.size()-1)
                                    d << ",";
                            }
                        }
                        d << "});" << '\n';
                    }
                    if(!cls->typeEntry()->isDestructorPrivate() && !cls->hasJustPrivateConstructors() && !cls->hasUnimplmentablePureVirtualFunction()){
                        bool hasDestructor = false;
                        if(!cls->isNamespace()
                                && !cls->typeEntry()->isDestructorPrivate()
                                && !cls->hasJustPrivateConstructors()
                                && !cls->hasUnimplmentablePureVirtualFunction()
                                && (cls->generateShellClass() || cls->typeEntry()->isDestructorPublic())
                                ){
                            hasDestructor = true;
                        }
                        usedTypeID = true;
                        if(cls->returnScopeRequired()>0)
                            d << INDENT << "registry.setReturnScopes(" << cls->returnScopeRequired() << ");" << '\n';
                        d << INDENT << "registry.setConstructorInfos(";
                        if(hasDestructor)
                            d << "&__qt_destruct_" << CppGenerator::toIdString(cls->qualifiedCppName());
                        else
                            d << "nullptr";
                        d << ", {";
                        int counter = 0;
                        const MetaFunction *standardConstructor = nullptr;
                        for(const MetaFunction *function : cls->functions()) {
                            if (function->functionType()==MetaFunction::ConstructorFunction
                                    && !function->isModifiedRemoved(TS::NativeCode)
                                    && !function->isModifiedRemoved(TS::TargetLangCode)
                                    && !function->isPrivate()
                                    && !function->hasUnresolvedTemplateTypes()){
                                if (function->actualMinimumArgumentCount()==0) {
                                    standardConstructor = function;
                                }
                                QStringList pps = getFunctionPPConditions(function);
                                if(!cls->typeEntry()->ppCondition().isEmpty()){
                                    pps.removeAll(cls->typeEntry()->ppCondition());
                                }
                                if(!pps.isEmpty()){
                                    d << '\n' << "#if " << pps.join(QStringLiteral(u" && "));
                                }
                                const QList<ArgumentList>& argumentLists = m_nativeConstructorNames[function];
                                for(const ArgumentList& argumentList : argumentLists){
                                    d << '\n' << INDENT << "   ";
                                    if(counter++>0){
                                        d << ",";
                                    }else{
                                        d << " ";
                                    }
                                    d << "ConstructorInfo{&__qt_construct_" << CppGenerator::toIdString(cls->qualifiedCppName()) << argumentList.marshalledArguments << ", ";
                                    if(argumentList.jniSignature.isEmpty())
                                        d << "nullptr}";
                                    else
                                        d << "\"" << argumentList.jniSignature << "\"}";
                                }
                                if(!pps.isEmpty()){
                                    d << '\n' << "#endif // " << pps.join(QStringLiteral(u" && "));
                                }
                            }
                        }
                        if(cls->isQObject() && !cls->isFinal() && standardConstructor){
                            QStringList pps = getFunctionPPConditions(standardConstructor);
                            if(!cls->typeEntry()->ppCondition().isEmpty()){
                                pps.removeAll(cls->typeEntry()->ppCondition());
                            }
                            if(!pps.isEmpty()){
                                d << '\n' << "#if " << pps.join(QStringLiteral(u" && "));
                            }
                            d << '\n' << INDENT << "   ";
                            if(counter>0)
                                d << ",";
                            else
                                d << " ";
                            d << "ConstructorInfo{&__qt_construct_" << CppGenerator::toIdString(cls->qualifiedCppName()) << ", \"Lio/qt/core/QObject$QDeclarativeConstructor;\"}";
                            if(!pps.isEmpty()){
                                d << '\n' << "#endif // " << pps.join(QStringLiteral(u" && ")) << '\n';
                            }
                        }
                        d << '\n' << INDENT << "});" << '\n';
                    }
                }

                if(entry->isQObject() || cls->has_Q_GADGET()){
                    QString renamedMethods;
                    {
                        QTextStream s(&renamedMethods);
                        for (int i = 0; i < signalsInTargetLang.size(); ++i) {
                            const MetaFunction *signal = signalsInTargetLang.at(i);
                            if(signal->originalName()!=signal->name()){
                                QStringList pps = getFunctionPPConditions(signal);
                                if(!signal->declaringClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(signal->declaringClass()->typeEntry()->ppCondition())){
                                    if(pps.isEmpty() || !signal->declaringClass()->typeEntry()->ppCondition().contains(QStringLiteral(u"|")))
                                        pps << signal->declaringClass()->typeEntry()->ppCondition();
                                    else
                                        pps << "(" + signal->declaringClass()->typeEntry()->ppCondition() + ")";
                                }
                                pps.removeAll(cls->typeEntry()->ppCondition());
                                if(!pps.isEmpty())
                                    s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                                s << "if(methodIndex==__signal_method_indexes_" << CppGenerator::toIdString(cls->qualifiedCppName()) << "_" << i << "()){ // " << signal->signature() << '\n'
                                  << "    return \"" << signal->name() << "\";" << '\n'
                                  << "}"<< '\n';
                                if(!pps.isEmpty())
                                    s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                            }
                        }
                        const auto functionsInTargetLang = cls->functionsInTargetLang();
                        for(const MetaFunction *function : functionsInTargetLang) {
                            if((function->isSlot() || function->isInvokable()) && !function->isSignal()){
                                if(function->originalName()!=function->name()){
                                    QStringList pps = getFunctionPPConditions(function);
                                    if(!function->declaringClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(function->declaringClass()->typeEntry()->ppCondition())){
                                        if(pps.isEmpty() || !function->declaringClass()->typeEntry()->ppCondition().contains("|"))
                                            pps << function->declaringClass()->typeEntry()->ppCondition();
                                        else
                                            pps << "(" + function->declaringClass()->typeEntry()->ppCondition() + ")";
                                    }
                                    pps.removeAll(cls->typeEntry()->ppCondition());
                                    if(!pps.isEmpty())
                                        s << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                                    s << "if(methodIndex==" << qtName << "::staticMetaObject.indexOfMethod(\""
                                      << QMetaObject::normalizedSignature(qPrintable(function->signature(true))) << "\")){" << '\n'
                                      << "    return \"" << function->name() << "\";" << '\n'
                                      << "}" << '\n';
                                    if(!pps.isEmpty())
                                        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                                }
                            }
                        }
                    }
                    const ObjectTypeEntry *oentry = entry->isQObject() ? static_cast<const ObjectTypeEntry *>(entry) : nullptr;
                    bool hasInvokables = false;
                    const auto functionsInTargetLang = cls->functionsInTargetLang();
                    for(const MetaFunction *function : functionsInTargetLang) {
                        if((function->isSlot() || function->isInvokable()) && !function->isSignal()){
                            hasInvokables = true;
                            break;
                        }
                    }
                    if((signalsInTargetLang.size()>0 || hasInvokables) && (cls->has_Q_OBJECT() || cls->has_Q_GADGET())){
                        int digits = 4;
                        if(signalsInTargetLang.size()>99)
                            digits = 3;
                        else if(signalsInTargetLang.size()>9)
                            digits = 2;
                        else
                            digits = 1;
                        usedTypeID = true;
                        staticEntryHasMetaObject = true;
                        staticEntryIsValueOwner = oentry && oentry->isValueOwner();
                        // value owners are registered by the static type entry (StaticTypeEntry::IsValueOwner)
                        d << INDENT << "registry.setSignalMetaInfos(";
                        {
                            INDENTATION(INDENT);
                            if(signalsInTargetLang.size()==0){
                                d << "{});" << '\n';
                            }else{
                                INDENTATION(INDENT);
                                d << "{";
                                int signalCounter = 0;


                                QList<QString> signalNames;
                                QMap<QString,QList<const MetaFunction*>> sortedSignals;
                                for(const MetaFunction *function : signalsInTargetLang){
                                    QString key = function->declaringClass()->typeEntry()->qualifiedCppName() + "::" + function->name();
                                    if(!signalNames.contains(key))
                                        signalNames.append(key);
                                    sortedSignals[key].append(function);
                                }
                                for(const QString& key : signalNames){
                                    const QList<const MetaFunction *>& list = sortedSignals[key];
                                    for (int i = 0; i < list.size(); ++i) {
                                        const MetaFunction *f = list.at(i);
                                        if(f->isRemovedFrom(cls, TS::NativeCode))
                                            continue;
                                        MetaArgumentList arguments;
                                        for (MetaArgument* arg : f->arguments()) {
                                            if(!f->argumentRemoved(arg->argumentIndex()+1)){
                                                arguments << arg;
                                            }
                                        }

                                        QString signalSignature;
                                        if(f->isPrivateSignal()){
                                            signalSignature = "Lio/qt/core/QObject$PrivateSignal" + QString::number(arguments.size()) + ";";
                                        }else{
                                            signalSignature = "Lio/qt/core/QObject$Signal" + QString::number(arguments.size());
                                            int defaultCounter = 0;
                                            for (MetaArgument* arg : qAsConst(arguments)) {
                                                if(!arg->defaultValueExpression().isEmpty()){
                                                    defaultCounter++;
                                                }
                                            }
                                            if(defaultCounter>0){
                                                signalSignature += "Default" + QString::number(defaultCounter);
                                            }

                                            signalSignature += ";";
                                        }

                                        QString cppOriginalSignature;
                                        {
                                            QTextStream qtNameStream(&cppOriginalSignature);
                                            CppGenerator::writeFunctionSignature(qtNameStream, f, nullptr, QString(),
                                                                                 Option(SkipReturnType | SkipName | OriginalName | NormalizeAndFixTypeSignature | OriginalTypeDescription),
                                                                                 QString(), QStringList(), int(f->arguments().size()));
                                        }
                                        if(signalCounter>0)
                                            d << ",";
                                        {
                                            INDENTATION(INDENT);
                                            d << '\n' << INDENT << "SignalMetaInfo{/* "
                                               << QString("%1").arg(QString::number(signalCounter), digits) << " */ \"" << f->name() << "\", \""
                                               << signalSignature << "\", " << arguments.size() << ", __signal_method_indexes_" << CppGenerator::toIdString(cls->qualifiedCppName()) << "_" << signalsInTargetLang.indexOf(f) << "}";
                                        }
                                        signalCounter++;
                                    }
                                }
                                d << '\n';
                                d << INDENT << "});" << '\n';
                            }
                        }

                        {
                            d << INDENT << "registry.setParameterInfoProvider([](const QMetaMethod& method) -> ParameterInfos {" << '\n';
                            {
                                {
                                    INDENTATION(INDENT);
                                    d << INDENT << "int methodIndex = method.methodIndex();" << '\n';
                                    for (int i = 0; i < signalsInTargetLang.size(); ++i) {
                                        const MetaFunction *signal = signalsInTargetLang.at(i);
                                        if(signal->isRemovedFrom(cls, TS::NativeCode))
                                            continue;
                                        QStringList pps = getFunctionPPConditions(signal);
                                        if(!signal->declaringClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(signal->declaringClass()->typeEntry()->ppCondition())){
                                            if(pps.isEmpty() || !signal->declaringClass()->typeEntry()->ppCondition().contains("|"))
                                                pps << signal->declaringClass()->typeEntry()->ppCondition();
                                            else
                                                pps << "(" + signal->declaringClass()->typeEntry()->ppCondition() + ")";
                                        }
                                        pps.removeAll(cls->typeEntry()->ppCondition());
                                        if(!pps.isEmpty())
                                            d << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                                        d << INDENT << "if(methodIndex==__signal_method_indexes_" << CppGenerator::toIdString(cls->qualifiedCppName()) << "_" << i << "()){ // " << signal->signature() << '\n';
                                        {
                                            INDENTATION(INDENT);
                                            d << INDENT << "return {";
                                            {
                                                INDENTATION(INDENT);
                                                writeArgumentConversion(d, signal, converterFunctions, forwardDeclarations);
                                            }
                                            d << "};" << '\n';
                                        }
                                        d << INDENT << "}" << '\n';
                                        if(!pps.isEmpty())
                                            d << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                                    }
                                    for(const MetaFunction *function : cls->functionsInTargetLang()) {
                                        if((function->isSlot() || function->isInvokable()) && !function->isSignal()){
                                            QStringList pps = getFunctionPPConditions(function);
                                            if(!function->declaringClass()->typeEntry()->ppCondition().isEmpty() && !pps.contains(function->declaringClass()->typeEntry()->ppCondition())){
                                                if(pps.isEmpty() || !function->declaringClass()->typeEntry()->ppCondition().contains("|"))
                                                    pps << function->declaringClass()->typeEntry()->ppCondition();
                                                else
                                                    pps << "(" + function->declaringClass()->typeEntry()->ppCondition() + ")";
                                            }
                                            pps.removeAll(cls->typeEntry()->ppCondition());
                                            if(!pps.isEmpty())
                                                d << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
                                            d << INDENT << "if(methodIndex==" << qtName << "::staticMetaObject.indexOfMethod(\"";
                                            d << QMetaObject::normalizedSignature(qPrintable(function->signature(true))) << "\")){" << '\n';
                                            {
                                                INDENTATION(INDENT);
                                                d << INDENT << "return {";
                                                {
                                                    INDENTATION(INDENT);
                                                    writeArgumentConversion(d, function, converterFunctions, forwardDeclarations);
                                                }
                                                d << "};" << '\n';
                                            }
                                            d << INDENT << "}" << '\n';
                                            if(!pps.isEmpty())
                                                d << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n';
                                        }
                                    }
                                    d << INDENT << "return {};" << '\n';
                                }
                                d << INDENT << "});" << '\n';
                            }
                        }
                        if(!renamedMethods.isEmpty()){
                            {
                                d << INDENT << "registry.setMethodRenamer([](int methodIndex) -> const char* {" << '\n';
                                {
                                    INDENTATION(INDENT);
                                    for(const QString& line : renamedMethods.split(QStringLiteral(u"\n"))){
                                        if(!line.startsWith("#"))
                                            d << INDENT;
                                        d << line << '\n';
                                    }
                                    d << INDENT << "return nullptr;" << '\n';
                                }
                                d << INDENT << "});" << '\n';
                            }
                        }
                    }else if(cls->has_Q_OBJECT() || cls->has_Q_GADGET()){
                        usedTypeID = true;
                        staticEntryHasMetaObject = true;
                        staticEntryIsValueOwner = oentry && oentry->isValueOwner();
                        // value owners are registered by the static type entry (StaticTypeEntry::IsValueOwner)
                        if(!renamedMethods.isEmpty()){
                            {
                                d << INDENT << "registry.setMethodRenamer([](int methodIndex) -> const char* {" << '\n';
                                {
                                    INDENTATION(INDENT);
                                    for(const QString& line : renamedMethods.split(QStringLiteral(u"\n"))){
                                        if(!line.startsWith("#"))
                                            d << INDENT;
                                        d << line << '\n';
                                    }
                                    d << INDENT << "return nullptr;" << '\n';
                                }
                                d << INDENT << "});" << '\n';
                            }
                        }
                    }else if(entry->isQObject() && cls->hasMetaObjectFunction()){
                        usedTypeID = true;
                        d << INDENT << "registry.setCustomMetaObject(" << qtName << "::staticMetaObject);" << '\n';
                    }
                }

                if (hasDeleter(cls)){
                    usedTypeID = true;
                    d << INDENT << "registry.setDeleter(&__qt_delete_" << CppGenerator::toIdString(entry->qualifiedCppName()).replace(u'(', u'_').replace(u')', u'_') << ");" << '\n';
                }
                if(cls->instantiateShellClass()){
                    usedTypeID = true;
                    d << INDENT << "registry.setSizeOfShell(sizeof(" << shellClassName(cls) << "), alignof(" << shellClassName(cls) << "));" << '\n';
                }

                QSet<QString> registeredTypes;
                registeredTypes << QStringLiteral(u"QMap<QString, QVariant>");
                registeredTypes << QStringLiteral(u"QHash<QString, QVariant>");
                registeredTypes << QStringLiteral(u"QList<QString>");
                for(const MetaFunction *function : cls->functions()) {
                    if(function->declaringClass()==cls){
                        if(function->isSlot() || function->isInvokable() || function->isSignal()){
                            if(function->type()){
                                if((function->type()->isContainer() || function->type()->isSmartPointer())
                                        && !function->type()->instantiations().isEmpty()
                                        && function->type()->indirections().isEmpty()){
                                    QString qtName;
                                    QTextStream _s(&qtName);
                                    writeTypeInfo(_s, function->type(), Option(ForceValueType | NoSpace));
                                    if(!registeredTypes.contains(qtName)){
                                        registeredTypes.insert(qtName);
                                        d << INDENT << "registry.addMetaType<" << qtName << ">(\"" << qtName << "\");" << '\n';
                                    }
                                }
                            }
                            for(MetaArgument* argument : function->arguments()){
                                if(!function->argumentRemoved(argument->argumentIndex()+1)){
                                    if((argument->type()->isContainer() || argument->type()->isSmartPointer())
                                            && !argument->type()->instantiations().isEmpty()
                                            && argument->type()->indirections().isEmpty()){
                                        QString qtName;
                                        QTextStream _s(&qtName);
                                        writeTypeInfo(_s, argument->type(), Option(ForceValueType | NoSpace));
                                        if(!registeredTypes.contains(qtName)){
                                            registeredTypes.insert(qtName);
                                            d << INDENT << "registry.addMetaType<" << qtName << ">(\"" << qtName << "\");" << '\n';
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                QList<const MetaType *> instantiations;
                if(const ContainerTypeEntry* ctype = cls->findContainerSuperClass(&instantiations)){
                    QString accessName = ctype->qualifiedCppName();
                    switch(ctype->type()){
                    case ContainerTypeEntry::StackContainer:
                    case ContainerTypeEntry::QueueContainer:
                        accessName = QStringLiteral(u"QList");
                        break;
                    default: break;
                    }
                    // registered by the static type entry
                    QTextStream ca(&staticEntryContainerAccess);
                    ca << "&RegistryAPI::Private::newContainerAccess<" << accessName << "Access<";
                    int i=0;
                    for(const MetaType * instantiation : instantiations){
                        if(i>0)
                            ca << ", ";
                        writeTypeInfo(ca, instantiation, SkipName);
                        ++i;
                    }
                    ca << ">>";
                }
                for(MetaFunction * function : cls->functions()){
                    if (
                        !function->isEmptyFunction()
                        && !function->hasUnresolvedTemplateTypes()
                        && !function->isRemovedFromAllLanguages(cls)
                    ){
                        QList<const MetaType*> types;
                        if(!function->isConstructor() && function->type())
                            types << function->type();
                        for(MetaArgument* arg : function->arguments()){
                            types << arg->type();
                        }
                        while(!types.isEmpty()){
                            const MetaType* type = types.takeFirst();
                            for(const MetaType* instantiation : type->instantiations()){
                                types << instantiation;
                            }
                            if(type->typeEntry()->isContainer()){
                                const ContainerTypeEntry* ctype = reinterpret_cast<const ContainerTypeEntry*>(type->typeEntry());
                                static const QHash<ContainerTypeEntry::Type, QPair<int,QString>> containerTypes{
                                    {ContainerTypeEntry::QVulkanInfoVectorContainer,{1,QStringLiteral(u"QVulkanInfoVector")}},
                                    {ContainerTypeEntry::ListContainer,{1,QStringLiteral(u"QList")}},
                                    {ContainerTypeEntry::LinkedListContainer,{1,QStringLiteral(u"QLinkedList")}},
                                    {ContainerTypeEntry::SetContainer,{1,QStringLiteral(u"QSet")}},
                                    {ContainerTypeEntry::VectorContainer,{1,QStringLiteral(u"QVector")}},
                                    {ContainerTypeEntry::MapContainer,{2,QStringLiteral(u"QMap")}},
                                    {ContainerTypeEntry::HashContainer,{2,QStringLiteral(u"QHash")}},
                                    {ContainerTypeEntry::MultiMapContainer,{2,QStringLiteral(u"QMultiMap")}},
                                    {ContainerTypeEntry::MultiHashContainer,{2,QStringLiteral(u"QMultiHash")}}
                                };
                                if(containerTypes.contains(ctype->type())){
                                    const QPair<int,QString>& data = containerTypes[ctype->type()];
                                    if(type->instantiations().size()==data.first){
                                        bool onlyPointers = true;
                                        for(const MetaType* instantiation : type->instantiations()){
                                            onlyPointers &= !instantiation->indirections().isEmpty();
                                        }
                                        if(onlyPointers){

                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                QTextStream p(&polymorphyCode);
                if(cls->isQObject()){
                    if(!cls->has_Q_OBJECT()){
                        MetaClass *baseClass = cls->baseClass();
                        /*while(baseClass && !baseClass->has_Q_OBJECT()){
                            baseClass = baseClass->baseClass();
                        }*/
                        if(baseClass){
                            usedTypeID = true;
                            p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(%1)").arg(baseClass->qualifiedCppName()), true) << "(void *ptr, qintptr& offset){" << '\n'
                              << INDENT << "        " << baseClass->qualifiedCppName() << " *object = reinterpret_cast<" << baseClass->qualifiedCppName() << " *>(ptr);" << '\n'
                              << INDENT << "        Q_ASSERT(object);" << '\n'
                              << INDENT << "        offset = 0;" << '\n'
                              << INDENT << "        bool _result = false;" << '\n'
                              << INDENT << "        QTJAMBI_TRY_ANY { // cast from baseclass" << '\n'
                              << INDENT << "            _result = dynamic_cast<" << cls->qualifiedCppName() << "*>(object);" << '\n'
                              << INDENT << "        } QTJAMBI_CATCH_ANY{" << '\n'
                              << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                              << INDENT << "        return _result;" << '\n'
                              << "}" << '\n' << '\n';
                        }
                    }
                }else if(!entry->polymorphicIdValue().isEmpty()) {
                    MetaClass *baseClass = cls->baseClass();
                    while(baseClass && !baseClass->typeEntry()->isPolymorphicBase()){
                        baseClass = baseClass->baseClass();
                    }
                    if(baseClass && baseClass->typeEntry()->isPolymorphicBase()){
                        MetaClass *polymorphicBaseClass = baseClass;
                        usedTypeID = true;
                        baseClass = cls->baseClass();
                        while(baseClass){
                            p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(%1)").arg(baseClass->qualifiedCppName()), true) << "(void *ptr, qintptr& offset){" << '\n'
                              << INDENT << "        " << baseClass->qualifiedCppName() << " *object = reinterpret_cast<" << baseClass->qualifiedCppName() << " *>(ptr);" << '\n'
                              << INDENT << "        Q_ASSERT(object);" << '\n'
                              << INDENT << "        offset = 0;" << '\n'
                              << INDENT << "        bool _result = false;" << '\n'
                              << INDENT << "        QTJAMBI_TRY_ANY { // cast from baseclass" << '\n'
                              << INDENT << "            _result = " << QString(entry->polymorphicIdValue()).replace("%1", "object") << ";" << '\n'
                              << INDENT << "        } QTJAMBI_CATCH_ANY{" << '\n'
                              << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                              << INDENT << "        return _result;" << '\n'
                              << "}" << '\n' << '\n';
                            if(baseClass==polymorphicBaseClass)
                                break;
                            baseClass = baseClass->baseClass();
                        }
                    }
                }else {
                    MetaClass * baseClass = cls->baseClass();
                    bool hasBaseClassVirtuals = false;
                    while(baseClass){
                        if(baseClass->hasVirtuals()){
                            hasBaseClassVirtuals = true;
                            break;
                        }
                        baseClass = baseClass->baseClass();
                    }
                    if(hasBaseClassVirtuals){
                        polymorphyHandlerRows << QStringLiteral(u"RegistryAPI::StaticPolymorphyHandler{&typeid(%1), &RegistryAPI::Private::defaultPolymorphyHandler<%1, %2>, RegistryAPI::StaticPolymorphyHandler::BaseConverter}").arg(cls->baseClass()->qualifiedCppName(), cls->qualifiedCppName());
                    }else{
                        baseClass = cls->baseClass();
                        while(baseClass){
                            if(baseClass->typeEntry()->isPolymorphicBase()){
                                QString warning = QString("class '%1' inherits from polymorphic class '%2', but has no polymorphic id set")
                                                  .arg(cls->name(), baseClass->name());
                                ReportHandler::warning(warning);
                                break;
                            }
                            baseClass = baseClass->baseClass();
                        }
                    }
                }

                for(MetaClass *interface : cls->interfaces()) {
                    bool hasBaseClassVirtuals = false;
                    {
                        MetaClass * baseClass = interface;
                        while(baseClass){
                            if(baseClass->hasVirtuals()){
                                hasBaseClassVirtuals = true;
                                break;
                            }
                            baseClass = baseClass->baseClass();
                        }
                    }
                    if(interface->primaryInterfaceImplementor()==cls){ // make interface convertible to QObject
                        if(hasBaseClassVirtuals){
                            usedTypeID = true;
                            p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(QObject)"), true) << "(void *ptr, qintptr& offset){" << '\n'
                              << INDENT << "        QObject *object = reinterpret_cast<QObject *>(ptr);" << '\n'
                              << INDENT << "        Q_ASSERT(object);" << '\n'
                              << INDENT << "        bool _result = false;" << '\n'
                              << INDENT << "        QTJAMBI_TRY_ANY {" << '\n'
                              << INDENT << "            if(" << cls->qualifiedCppName() << "* _object = dynamic_cast<" << cls->qualifiedCppName() << "*>(object)){" << '\n'
                              << INDENT << "                offset = qintptr(object)-qintptr(_object);" << '\n'
                              << INDENT << "                _result = true;" << '\n'
                              << INDENT << "            }" << '\n'
                              << INDENT << "        } QTJAMBI_CATCH_ANY{" << '\n'
                              << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                              << INDENT << "        return _result;" << '\n'
                              << "}" << '\n' << '\n';
                            p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(QObject)"), false) << "(void *ptr, qintptr& offset){" << '\n'
                              << INDENT << "        " << cls->qualifiedCppName() << " *object = reinterpret_cast<" << cls->qualifiedCppName() << " *>(ptr);" << '\n'
                              << INDENT << "        Q_ASSERT(object);" << '\n'
                              << INDENT << "        bool _result = false;" << '\n'
                              << INDENT << "        QTJAMBI_TRY_ANY {" << '\n'
                              << INDENT << "            if(QObject* _object = dynamic_cast<QObject*>(object)){" << '\n'
                              << INDENT << "                offset = qintptr(object)-qintptr(_object);" << '\n'
                              << INDENT << "                _result = true;" << '\n'
                              << INDENT << "            }" << '\n'
                              << INDENT << "        } QTJAMBI_CATCH_ANY{" << '\n'
                              << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                              << INDENT << "        return _result;" << '\n'
                              << "}" << '\n' << '\n';
                            if(!(cls->typeEntry()->isThreadAffine())){
                                d << INDENT << "registry.setOwnerFunction([](const void *ptr)->const QObject*{" << '\n'
                                  << INDENT << "    const " << cls->qualifiedCppName() << " *object = reinterpret_cast<const " << cls->qualifiedCppName() << " *>(ptr);" << '\n'
                                  << INDENT << "    const QObject* _result = nullptr;" << '\n'
                                  << INDENT << "    QTJAMBI_TRY_ANY {" << '\n'
                                  << INDENT << "        _result = dynamic_cast<const QObject*>(object);" << '\n'
                                  << INDENT << "    } QTJAMBI_CATCH_ANY{" << '\n'
                                  << INDENT << "    } QTJAMBI_TRY_END" << '\n'
                                  << INDENT << "    return _result;" << '\n'
                                  << INDENT << "});" << '\n';
                            }
                        }
                    }else{
                        QString polymorphicId = entry->interfacePolymorphicIdValues().value(interface->qualifiedCppName());
                        if (polymorphicId.isEmpty()) {
                            if(hasBaseClassVirtuals){
                                usedTypeID = true;
                                p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(%1)").arg(interface->qualifiedCppName()), true) << "(void *ptr, qintptr& offset){" << '\n'
                                  << INDENT << "        " << interface->qualifiedCppName() << " *object = reinterpret_cast<" << interface->qualifiedCppName() << " *>(ptr);" << '\n'
                                  << INDENT << "        Q_ASSERT(object);" << '\n'
                                  << INDENT << "        bool _result = false;" << '\n'
                                  << INDENT << "        QTJAMBI_TRY_ANY {" << '\n'
                                  << INDENT << "            if(" << cls->qualifiedCppName() << "* _object = dynamic_cast<" << cls->qualifiedCppName() << "*>(object)){" << '\n'
                                  << INDENT << "                offset = qintptr(object)-qintptr(_object);" << '\n'
                                  << INDENT << "                _result = true;" << '\n'
                                  << INDENT << "            }" << '\n'
                                  << INDENT << "        } QTJAMBI_CATCH_ANY{" << '\n'
                                  << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                                  << INDENT << "        return _result;" << '\n'
                                  << "}" << '\n' << '\n';
                            }else if(!cls->isAbstract()
                                    && (!cls->baseClass() || !cls->baseClass()->inheritsFromInterface(interface))
                                    && cls->name()!=interface->name()+"$Impl"){
                                QString warning = QString("class '%1' inherits from interface '%2', but has no polymorphic id set")
                                                          .arg(cls->qualifiedCppName(), interface->qualifiedCppName());
                                ReportHandler::warning(warning);
                            }
                        }else{
                            if(QString(polymorphicId).trimmed()!="false"){
                                usedTypeID = true;
                                // On first find, open the function
                                p << "static bool " << newPolymorphyHandler(QStringLiteral(u"&typeid(%1)").arg(interface->qualifiedCppName()), true) << "(void *ptr, qintptr& offset){" << '\n'
                                  << INDENT << "        " << interface->qualifiedCppName() << " *object = reinterpret_cast<" << interface->qualifiedCppName() << " *>(ptr);" << '\n'
                                  << INDENT << "        Q_ASSERT(object);" << '\n'
                                  << INDENT << "        bool _result = false;" << '\n'
                                  << INDENT << "        QTJAMBI_TRY_ANY {" << '\n'
                                  << INDENT << "            if(" << polymorphicId.replace("%1", "object") << "){" << '\n';
                                if(hasBaseClassVirtuals){
                                    p << INDENT << "                offset = qintptr(object)-qintptr(dynamic_cast<" << cls->qualifiedCppName() << "*>(object));" << '\n';
                                }else{
                                    p << INDENT << "                offset = qintptr(object);" << '\n';
                                }
                                p << INDENT << "                _result = true;" << '\n'
                                  << INDENT << "            }" << '\n'
                                  << INDENT << "        }QTJAMBI_CATCH_ANY{" << '\n'
                                  << INDENT << "        } QTJAMBI_TRY_END" << '\n'
                                  << INDENT << "        return _result;" << '\n'
                                  << "}" << '\n' << '\n';
                            }
                        }
                    }
                }

                {
                    const MetaClass *parent = cls;
                    while(parent){
                        for(MetaClass *interface : parent->interfaces()) {
                            if(entry->designatedInterface()!=interface->typeEntry()){
                                usedTypeID = true;
                                interfaceOffsetRows << QStringLiteral(u"RegistryAPI::StaticInterfaceOffset{&typeid(%1), &RegistryAPI::Private::interfaceOffsetOf<%2, %1>}").arg(interface->qualifiedCppName(), qtName);
                            }
                        }
                        parent = parent->baseClass();
                    }
                }
                Q_UNUSED(usedTypeID)
            }else if(cls->isNamespace() && !cls->isFake()){
                staticEntryKind = QStringLiteral(u"NamespaceType");
                staticEntryJavaName = javaTypeName;
                staticEntryHasMetaObject = reinterpret_cast<const NamespaceTypeEntry*>(cls->typeEntry())->hasMetaObject();
            }

            for(MetaEnum *cpp_enum : cls->enums()){
                // enums of a sub type system (NativeLibrary) are registered by its native library
                if(!cpp_enum->nativeTypeSystem().isEmpty())
                    continue;
                QTextStream es(&enumCode);
                writeMetaInfo(es, nestedRefs, cpp_enum);
            }
            if(entry->designatedInterface()){
                for(MetaClass* interface : cls->interfaces()){
                    if(entry->designatedInterface()==interface->typeEntry()){
                        for(MetaEnum *cpp_enum : interface->enums()){
                            QTextStream es(&enumCode);
                            writeMetaInfo(es, nestedRefs, cpp_enum);
                        }
                        break;
                    }
                }
            }
            writeCodeInjections(s, cls->typeEntry(), CodeSnip::End, TS::MetaInfo);
            if(!cls->typeEntry()->ppCondition().isEmpty() && cls->typeEntry()->isNativeInterface()){
                nativeInterfaceElseJavaName = javaTypeName;
            }
        }
    }
    {
        const QString qtName = entry->qualifiedCppName();
        const QString& ppCondition = cls->typeEntry()->ppCondition();
        const bool isNamespaceEntry = staticEntryKind==QLatin1String("NamespaceType");
        const bool hasTypeId = staticEntryKind!=QLatin1String("None") && !isNamespaceEntry;
        const bool hasEagerCode = !eagerCode.trimmed().isEmpty();
        const bool hasDetailCode = hasTypeId && !detailCode.trimmed().isEmpty();
        const QString initializerRef = hasEagerCode ? QStringLiteral(u"&initialize_meta_info_") + metaInfoId : QStringLiteral(u"RegistryAPI::no_initializer");
        QTextStream s(&code);
        // initializer, detail loader and static entry exist only if the type's preprocessor condition holds;
        // MetaInfoGenerator wraps the declaration and the table entry in the same condition.
        if(!ppCondition.isEmpty()){
            s << "#if " << ppCondition << '\n' << '\n';
        }
        if(hasEagerCode){
            s << "void initialize_meta_info_" << metaInfoId << "(){" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "using namespace RegistryAPI;" << '\n';
                if(hasTypeId){
                    s << INDENT << "const std::type_info& typeId = typeid(" << qtName << ");" << '\n'
                      << INDENT << "Q_UNUSED(typeId)" << '\n';
                }
                s << eagerCode;
            }
            s << "}" << '\n' << '\n';
        }
        if(hasDetailCode){
            s << "void load_meta_info_" << metaInfoId << "(RegistryAPI::TypeRegistry& registry){" << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "using namespace RegistryAPI;" << '\n';
                s << detailCode;
            }
            s << "}" << '\n' << '\n';
        }
        if(hasTypeId && !polymorphyHandlerRows.isEmpty()){
            s << polymorphyCode
              << "static const RegistryAPI::StaticPolymorphyHandler static_polymorphy_handlers_" << metaInfoId << "[] = {" << '\n';
            for(const QString& row : std::as_const(polymorphyHandlerRows))
                s << "    " << row << "," << '\n';
            s << "};" << '\n' << '\n';
        }
        if(hasTypeId && !interfaceOffsetRows.isEmpty()){
            s << "static const RegistryAPI::StaticInterfaceOffset static_interface_offsets_" << metaInfoId << "[] = {" << '\n';
            for(const QString& row : std::as_const(interfaceOffsetRows))
                s << "    " << row << "," << '\n';
            s << "};" << '\n' << '\n';
        }
        if(!nestedRefs.isEmpty()){
            s << enumCode
              << "static const RegistryAPI::StaticTypeEntry* const static_meta_info_nested_" << metaInfoId << "[] = {" << '\n'
              << nestedRefs;
            if(nestedRefs.contains(QLatin1String("#if "))){
                // all entries might be excluded by preprocessor conditions
                INDENTATION(INDENT);
                s << INDENT << "nullptr" << '\n';
            }
            s << "};" << '\n' << '\n';
        }
        // condition under which the namespace's staticMetaObject exists (e.g. !defined(QT_OPCUA_NO_NS0IDNAMES))
        const QString namespaceMetaObjectCondition = isNamespaceEntry && staticEntryHasMetaObject
                ? reinterpret_cast<const NamespaceTypeEntry*>(cls->typeEntry())->metaObjectPpCondition()
                : QString();
        if(isNamespaceEntry && staticEntryHasMetaObject){
            // a namespace is no type: its meta object needs a getter function of its own
            if(!namespaceMetaObjectCondition.isEmpty())
                s << "#if " << namespaceMetaObjectCondition << '\n';
            s << "static const QMetaObject* namespace_meta_object_" << metaInfoId << "(const QtPrivate::QMetaTypeInterface*){ return &" << qtName << "::staticMetaObject; }" << '\n';
            if(!namespaceMetaObjectCondition.isEmpty())
                s << "#endif" << '\n';
            s << '\n';
        }
        s << "extern const RegistryAPI::StaticTypeEntry static_meta_info_" << metaInfoId << "{" << '\n';
        {
            INDENTATION(INDENT);
            if(isNamespaceEntry){
                s << INDENT << "RegistryAPI::no_typeId, \"" << qtName << "\", \"" << staticEntryJavaName << "\", RegistryAPI::StaticTypeKind::NamespaceType," << '\n'
                  << INDENT << "RegistryAPI::StaticTypeEntry::NoFlags," << '\n'
                  << INDENT << "0, 0," << '\n';
                if(!namespaceMetaObjectCondition.isEmpty()){
                    s << "#if " << namespaceMetaObjectCondition << '\n'
                      << INDENT << "&namespace_meta_object_" << metaInfoId << "," << '\n'
                      << "#else" << '\n'
                      << INDENT << "RegistryAPI::no_metaObject," << '\n'
                      << "#endif" << '\n';
                }else{
                    s << INDENT << (staticEntryHasMetaObject ? QStringLiteral(u"&namespace_meta_object_") + metaInfoId : QStringLiteral(u"RegistryAPI::no_metaObject")) << "," << '\n';
                }
                s
                  << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
                  << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
                  << INDENT << "RegistryAPI::no_relatedTypeId," << '\n';
            }else if(hasTypeId){
                s << INDENT << "&typeid(" << qtName << "), \"" << qtName << "\", \"" << staticEntryJavaName << "\", RegistryAPI::StaticTypeKind::" << staticEntryKind << "," << '\n';
                {
                    QStringList flags;
                    if(staticEntryIsValueOwner)
                        flags << QStringLiteral(u"RegistryAPI::StaticTypeEntry::IsValueOwner");
                    if(staticEntryIsNativeInterface)
                        flags << QStringLiteral(u"RegistryAPI::StaticTypeEntry::IsNativeInterface");
                    if(flags.isEmpty())
                        flags << QStringLiteral(u"RegistryAPI::StaticTypeEntry::NoFlags");
                    s << INDENT << (flags.size()==1 ? flags.first() : QStringLiteral(u"quint32(%1)").arg(flags.join(QStringLiteral(u" | ")))) << "," << '\n';
                }
                if(staticEntryHasSize)
                    s << INDENT << "sizeof(" << qtName << "), alignof(" << qtName << ")," << '\n';
                else
                    s << INDENT << "0, 0," << '\n';
                if(staticEntryHasMetaObject)
                    s << INDENT << "&RegistryAPI::Private::staticMetaObjectOf<" << qtName << ">," << '\n';
                else
                    s << INDENT << "RegistryAPI::no_metaObject," << '\n';
                if(staticEntryHasSize)
                    s << INDENT << "RegistryAPI::Private::PolymorphicTypeInfoSupplier<" << qtName << ">::value," << '\n';
                else
                    s << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n';
                if(!staticEntryIsIterator) // interfaces and classes with qobject_interface_iid (e.g. plugins, see hashes.h)
                    s << INDENT << "QtJambiPrivate::interfaceIID<" << qtName << ">()," << '\n';
                else
                    s << INDENT << "RegistryAPI::no_interfaceIID," << '\n';
                if(staticEntryIsIterator)
                    s << INDENT << "&typeid(" << staticEntryContainerName << ")," << '\n';
                else
                    s << INDENT << "RegistryAPI::no_relatedTypeId," << '\n';
            }else{
                s << INDENT << "RegistryAPI::no_typeId, RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::None," << '\n'
                  << INDENT << "RegistryAPI::StaticTypeEntry::NoFlags," << '\n'
                  << INDENT << "0, 0," << '\n'
                  << INDENT << "RegistryAPI::no_metaObject," << '\n'
                  << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
                  << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
                  << INDENT << "RegistryAPI::no_relatedTypeId," << '\n';
            }
            s << INDENT << initializerRef << "," << '\n';
            if(hasDetailCode)
                s << INDENT << "&load_meta_info_" << metaInfoId;
            else
                s << INDENT << "RegistryAPI::no_detailLoader";
            {
                // optional members: written up to the last one differing from its default
                QStringList optionals;
                optionals << QStringLiteral(u"RegistryAPI::no_qtNameAlias");
                if(!staticEntryMetaType.isEmpty() && hasTypeId){
                    optionals << staticEntryMetaType
                              << QStringLiteral(u"RegistryAPI::Private::hashFunctionOf<%1>()").arg(qtName);
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_metaType")
                              << QStringLiteral(u"RegistryAPI::no_hashFunction");
                }
                if(!nestedRefs.isEmpty()){
                    optionals << QStringLiteral(u"static_meta_info_nested_%1, sizeof(static_meta_info_nested_%1)/sizeof(static_meta_info_nested_%1[0])").arg(metaInfoId);
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_nestedEntries, 0");
                }
                if(!polymorphyHandlerRows.isEmpty() && hasTypeId){
                    optionals << QStringLiteral(u"static_polymorphy_handlers_%1, sizeof(static_polymorphy_handlers_%1)/sizeof(static_polymorphy_handlers_%1[0])").arg(metaInfoId);
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_polymorphyHandlers, 0");
                }
                if(!interfaceOffsetRows.isEmpty() && hasTypeId){
                    optionals << QStringLiteral(u"static_interface_offsets_%1, sizeof(static_interface_offsets_%1)/sizeof(static_interface_offsets_%1[0])").arg(metaInfoId);
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_interfaceOffsets, 0");
                }
                if(!staticEntryContainerAccess.isEmpty() && hasTypeId){
                    optionals << staticEntryContainerAccess;
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_containerAccessFactory");
                }
                if(staticEntryIsNativeInterface && hasTypeId){
                    optionals << QStringLiteral(u"QNativeInterface::Private::TypeInfo<%1>::name(), QNativeInterface::Private::TypeInfo<%1>::revision()").arg(qtName);
                }else{
                    optionals << QStringLiteral(u"RegistryAPI::no_nativeInterfaceName, 0");
                }
                int used = 0;
                if(!staticEntryMetaType.isEmpty() && hasTypeId)
                    used = 3;
                if(!nestedRefs.isEmpty())
                    used = 4;
                if(!polymorphyHandlerRows.isEmpty() && hasTypeId)
                    used = 5;
                if(!interfaceOffsetRows.isEmpty() && hasTypeId)
                    used = 6;
                if(!staticEntryContainerAccess.isEmpty() && hasTypeId)
                    used = 7;
                if(staticEntryIsNativeInterface && hasTypeId)
                    used = 8;
                for(int i=0; i<used; ++i){
                    s << "," << '\n' << INDENT << optionals[i];
                }
            }
            s << '\n';
        }
        s << "};" << '\n';
        if(!ppCondition.isEmpty()){
            if(!nativeInterfaceElseJavaName.isEmpty()){
                // the native interface is known by its Java name even if the condition does not hold
                s << '\n' << "#else //" << ppCondition << '\n' << '\n'
                  << "extern const RegistryAPI::StaticTypeEntry static_meta_info_" << metaInfoId << "{" << '\n';
                {
                    INDENTATION(INDENT);
                    s << INDENT << "RegistryAPI::no_typeId, RegistryAPI::no_qtName, \"" << nativeInterfaceElseJavaName << "\", RegistryAPI::StaticTypeKind::None," << '\n'
                      << INDENT << "RegistryAPI::StaticTypeEntry::IsNativeInterface," << '\n'
                      << INDENT << "0, 0," << '\n'
                      << INDENT << "RegistryAPI::no_metaObject," << '\n'
                      << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
                      << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
                      << INDENT << "RegistryAPI::no_relatedTypeId," << '\n'
                      << INDENT << "RegistryAPI::no_initializer," << '\n'
                      << INDENT << "RegistryAPI::no_detailLoader" << '\n';
                }
                s << "};" << '\n';
            }
            s << '\n' << "#endif //" << ppCondition << '\n';
        }
    }
    s << '\n';
    if(!forwardDeclarations.isEmpty()){
        QList<QString> _forwardDeclarations = forwardDeclarations.values();
        std::sort(_forwardDeclarations.begin(), _forwardDeclarations.end());
        for(const QString& forwardDeclaration : std::as_const(_forwardDeclarations)){
            s << forwardDeclaration << '\n';
        }
        s << '\n';
    }
    if(!converterFunctions.isEmpty()){
        std::sort(converterFunctions.begin(), converterFunctions.end());
        for(const QString& converterFunction : std::as_const(converterFunctions)){
            s << converterFunction << '\n';
        }
        s << '\n';
    }
    s << code;
}

// writes the static type entries of an enum (and its flags) into s and appends their references to nestedRefs
void CppImplGenerator::writeMetaInfo(QTextStream &s, QString& nestedRefs, const MetaEnum *enm){
    if (!enm)
        return;
    const EnumTypeEntry *entry = enm->typeEntry();
    if ((entry->codeGeneration() & ~TypeEntry::InheritedByTypeSystem) == TypeEntry::GenerateForSubclass)
        return;
    const MetaClass *owner = enm->enclosingClass();
    if(!owner)
        return;

    const QString qtEnumName = entry->qualifiedCppName();
    const QString javaEnumName = [owner,entry]()->QString{
        if(owner){
            if(owner->typeEntry()->isGlobal()){
                return entry->qualifiedTargetLangName().replace(".", "/");
            }else{
                if(owner->typeEntry()->javaPackage().isEmpty()){
                    return owner->typeEntry()->targetLangName() + "$" + entry->targetLangName();
                }else{
                    return owner->typeEntry()->javaPackage().replace(".", "/") + "/" + owner->typeEntry()->targetLangName() + "$" + entry->targetLangName();
                }
            }
        }else{
            return entry->targetLangName();
        }
    }();
    // the C++ type: protected enums are accessible by a public typedef in the owner's _access class
    const QString cppType = [owner,enm,&qtEnumName]()->QString{
        if(enm->isProtected() || !owner->isPublic()){
            return (owner->typeEntry()->designatedInterface() ? owner->extractInterface()->name() : owner->name())
                    + "_access::__enum_" + QString(enm->name()).replace("::", "_");
        }
        return qtEnumName;
    }();
    const QString enumId = CppGenerator::toIdString(qtEnumName);
    const QString metaTypeGetter = entry->isHiddenMetaObject() ? QStringLiteral(u"RegistryAPI::Private::metaTypeWithoutMetaObjectOf") : QStringLiteral(u"RegistryAPI::Private::metaTypeOf");
    const QString& ppCondition = enm->typeEntry()->ppCondition();
    QTextStream refs(&nestedRefs);
    if(!ppCondition.isEmpty()){
        s << "#if " << ppCondition << '\n' << '\n';
        refs << "#if " << ppCondition << '\n';
    }
    const FlagsTypeEntry * fentry = entry->flags();
    const QString flagsCppType = QStringLiteral(u"QFlags<%1>").arg(cppType);
    s << "static const RegistryAPI::StaticTypeEntry static_meta_info_enum_" << enumId << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "&typeid(" << cppType << "), \"" << qtEnumName << "\", \"" << javaEnumName << "\", RegistryAPI::StaticTypeKind::EnumType," << '\n'
          << INDENT << "RegistryAPI::StaticTypeEntry::NoFlags," << '\n'
          << INDENT << "sizeof(" << cppType << "), alignof(" << cppType << ")," << '\n'
          << INDENT << "RegistryAPI::no_metaObject," << '\n'
          << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
          << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
          << INDENT << (fentry ? QStringLiteral(u"&typeid(%1),").arg(flagsCppType) : QStringLiteral(u"RegistryAPI::no_relatedTypeId,")) << '\n'
          << INDENT << "RegistryAPI::no_initializer," << '\n'
          << INDENT << "RegistryAPI::no_detailLoader," << '\n'
          << INDENT << "RegistryAPI::no_qtNameAlias," << '\n'
          << INDENT << "&" << metaTypeGetter << "<" << cppType << ">," << '\n'
          << INDENT << "RegistryAPI::Private::hashFunctionOf<" << cppType << ">()" << '\n';
    }
    s << "};" << '\n' << '\n';
    refs << INDENT << "&static_meta_info_enum_" << enumId << "," << '\n';
    if(fentry){
        const QString qtFlagName = fentry->qualifiedCppName();
        const QString javaFlagName = [owner,fentry]()->QString{
            if(owner->typeEntry()->isGlobal()){
                return fentry->qualifiedTargetLangName().replace(".", "/");
            }else{
                if(owner->typeEntry()->javaPackage().isEmpty()){
                    return owner->typeEntry()->targetLangName() + "$" + fentry->targetLangName();
                }else{
                    return owner->typeEntry()->javaPackage().replace(".", "/") + "/" + owner->typeEntry()->targetLangName() + "$" + fentry->targetLangName();
                }
            }
        }();
        s << "static const RegistryAPI::StaticTypeEntry static_meta_info_flags_" << enumId << "{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "&typeid(" << flagsCppType << "), \"" << qtFlagName << "\", \"" << javaFlagName << "\", RegistryAPI::StaticTypeKind::FlagsType," << '\n'
              << INDENT << "RegistryAPI::StaticTypeEntry::NoFlags," << '\n'
              << INDENT << "sizeof(" << flagsCppType << "), alignof(" << flagsCppType << ")," << '\n'
              << INDENT << "RegistryAPI::no_metaObject," << '\n'
              << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
              << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
              << INDENT << "&typeid(" << cppType << ")," << '\n'
              << INDENT << "RegistryAPI::no_initializer," << '\n'
              << INDENT << "RegistryAPI::no_detailLoader," << '\n'
              << INDENT << "\"" << fentry->flagsTemplate() << "\"," << '\n'
              << INDENT << "&" << metaTypeGetter << "<" << flagsCppType << ">," << '\n'
              << INDENT << "RegistryAPI::Private::hashFunctionOf<" << flagsCppType << ">()" << '\n';
        }
        s << "};" << '\n' << '\n';
        refs << INDENT << "&static_meta_info_flags_" << enumId << "," << '\n';
    }
    if(!ppCondition.isEmpty()){
        s << "#endif //" << ppCondition << '\n' << '\n';
        refs << "#endif //" << ppCondition << '\n';
    }
}

void CppImplGenerator::writeMetaInfo(QTextStream &s, const MetaFunctional *functional){
    const QString qtName = functional->typeEntry()->qualifiedCppName();
    const QString javaName = [functional]()->QString{
        QString javaName = functional->name();
        if(functional->enclosingClass() && !functional->enclosingClass()->isFake()){
            if(functional->enclosingClass()->typeEntry()->designatedInterface()){
                javaName = functional->enclosingClass()->typeEntry()->designatedInterface()->javaPackage().replace(".", "/")
                        + "/"
                        + functional->enclosingClass()->typeEntry()->designatedInterface()->lookupName() + "$" + javaName;
            }else{
                javaName = functional->enclosingClass()->fullName() + "$" + javaName;
            }
        }else{
            javaName = functional->package().replace(".", "/")+"."+javaName;
        }
        javaName = javaName.replace(".", "/");
        return javaName;
    }();
    QString id = CppGenerator::toIdString(functional->typeEntry()->name());
    const QString& ppCondition = functional->typeEntry()->ppCondition();
    const bool hasShell = !(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell);
    QString registeredName;
    if(functional->typeEntry()->getUsing().isEmpty()){
        registeredName = functional->typeEntry()->normalizedSignature();
    }else{
        registeredName = functional->typeEntry()->name();
    }
    // code injections remain in the initializer
    QString injectedCode;
    {
        QTextStream is(&injectedCode);
        INDENTATION(INDENT);
        writeCodeInjections(is, functional->typeEntry(), CodeSnip::Beginning, TS::MetaInfo);
        writeCodeInjections(is, functional->typeEntry(), CodeSnip::Position1, TS::MetaInfo);
        writeCodeInjections(is, functional->typeEntry(), CodeSnip::End, TS::MetaInfo);
    }
    const bool hasInitializer = !injectedCode.trimmed().isEmpty();
    if(!ppCondition.isEmpty()){
        s << '\n' << "#if " << ppCondition << '\n' << '\n';
    }
    if(hasInitializer){
        s << "void initialize_meta_info_" << id << "(){" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "using namespace RegistryAPI;" << '\n'
              << INDENT << "const std::type_info& typeId = typeid(" << qtName << ");" << '\n'
              << INDENT << "Q_UNUSED(typeId)" << '\n'
              << injectedCode;
        }
        s << "}" << '\n' << '\n';
    }
    if(hasShell){
        s << "void load_meta_info_" << id << "(RegistryAPI::TypeRegistry& registry){" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "using namespace RegistryAPI;" << '\n';
            if(functional->needsReturnScope())
                s << INDENT << "registry.setReturnScopes(1);" << '\n';
            s << INDENT << "registry.setConstructorInfos(&__qt_destruct_" << id << ", {ConstructorInfo{&__qt_construct_" << id << ", nullptr}});" << '\n'
              << INDENT << "registry.setDeleter(&__qt_delete_" << id << ");" << '\n'
              << INDENT << "registry.setSizeOfShell(sizeof(" << shellClassName(functional) << "), alignof(" << shellClassName(functional) << "));" << '\n'
              << INDENT << "registry.setFunctionInfos({FunctionInfo{\""
                        << (functional->typeEntry()->functionName().isEmpty() ? QString("call") : functional->typeEntry()->functionName())
                        << "\", \"" << jni_signature(functional, JNISignatureFormat(NoModification | SlashesAndStuff)) << "\", FunctionInfo::Abstract}});" << '\n';
        }
        s << "}" << '\n' << '\n';
    }
    s << "extern const RegistryAPI::StaticTypeEntry static_meta_info_" << id << "{" << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "&typeid(" << qtName << "), \"" << registeredName << "\", \"" << javaName << "\", RegistryAPI::Private::functionalKindOf<" << qtName << ">()," << '\n'
          << INDENT << "RegistryAPI::StaticTypeEntry::NoFlags," << '\n'
          << INDENT << "sizeof(" << qtName << "), alignof(" << qtName << ")," << '\n'
          << INDENT << "RegistryAPI::no_metaObject," << '\n'
          << INDENT << "RegistryAPI::no_typeInfoSupplier," << '\n'
          << INDENT << "RegistryAPI::no_interfaceIID," << '\n'
          << INDENT << "RegistryAPI::no_relatedTypeId," << '\n'
          << INDENT << (hasInitializer ? QStringLiteral(u"&initialize_meta_info_") + id : QStringLiteral(u"RegistryAPI::no_initializer")) << "," << '\n'
          << INDENT << (hasShell ? QStringLiteral(u"&load_meta_info_") + id : QStringLiteral(u"RegistryAPI::no_detailLoader")) << "," << '\n'
          << INDENT << "RegistryAPI::no_qtNameAlias," << '\n'
          << INDENT << "&RegistryAPI::Private::metaTypeOf<" << qtName << ">, // renamed to the Qt name by registerModuleTypes if necessary" << '\n'
          << INDENT << "RegistryAPI::no_hashFunction," << '\n'
          << INDENT << "RegistryAPI::no_nestedEntries, 0," << '\n'
          << INDENT << "RegistryAPI::no_polymorphyHandlers, 0," << '\n'
          << INDENT << "RegistryAPI::no_interfaceOffsets, 0," << '\n'
          << INDENT << "RegistryAPI::no_containerAccessFactory," << '\n'
          << INDENT << "RegistryAPI::no_nativeInterfaceName, 0," << '\n'
          << INDENT << (hasShell ? QStringLiteral(u"&%1::resolveFunctional").arg(shellClassName(functional)) : QStringLiteral(u"RegistryAPI::no_functionalResolver")) << '\n';
    }
    s << "};" << '\n';
    if(!ppCondition.isEmpty()){
        s << '\n' << "#endif //" << ppCondition << '\n' << '\n';
    }
}
