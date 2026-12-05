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

#include "cppheadergenerator.h"

#include <QtCore/QDir>

#include <qdebug.h>

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define qAsConst std::as_const
#endif

// one indentation state per thread: generator instances run in parallel (see GeneratorApplication::generate)
static thread_local Indentor INDENT;

CppHeaderGenerator::CppHeaderGenerator(PriGenerator *pri)
    : CppGenerator(pri){
}

QString CppHeaderGenerator::fileNameForClass(const MetaClass *java_class) const {
    if(java_class->typeEntry()->designatedInterface()){
        return fileNameForClass(java_class->enclosingClass());
    }
    return QStringLiteral(u"%1_shell.h").arg(java_class->name().replace(u'$', u'_'));
}

QString CppHeaderGenerator::fileNameForFunctional(const MetaFunctional *java_class) const {
    if(java_class->enclosingClass() && !java_class->enclosingClass()->isFake())
        return QStringLiteral(u"%1_%2_shell.h").arg(java_class->enclosingClass()->name().replace(u'$', u'_')).arg(java_class->name().replace(u'$', u'_'));
    else
        return QStringLiteral(u"%1_shell.h").arg(java_class->name().replace(u'$', u'_'));
}

void CppHeaderGenerator::writeFieldAccessors(QTextStream &s, const MetaField *java_field) {
    Q_ASSERT(java_field->isProtected());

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
            if(pps[i].contains(QStringLiteral(u"|"))){
                pps[i] = QStringLiteral(u"(%1)").arg(pps[i]);
            }
        }
    }

    bool hasPPS = false;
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
    if (mod.isWritable() && isWritable && setter->wasProtected()){
        if((hasPPS = !pps.isEmpty()))
            s << '\n' << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
        writeFunction(s, setter, Option(EnumAsInts | UseNativeIds | JNIProxyFunction));
    }

    if (mod.isReadable() && getter->wasProtected()) {
        if(!hasPPS && (hasPPS = !pps.isEmpty()))
            s << '\n' << "#if " << pps.join(QStringLiteral(u" && ")) << '\n';
        writeFunction(s, getter, Option(EnumAsInts | UseNativeIds | JNIProxyFunction));
    }
    if(hasPPS)
        s << "#endif //" << pps.join(QStringLiteral(u" && ")) << '\n' << '\n';
}

void CppHeaderGenerator::write(QTextStream &s, const MetaFunctional *java_class, int) {
#if 0
    {
        QString fileName(QStringLiteral(u"written_classes_h.log"));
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
    QString include_block = QStringLiteral(u"%1_SHELL_H").arg(java_class->name().replace(u'$', u'_').toUpper());
    const FunctionalTypeEntry *ftype = reinterpret_cast<const FunctionalTypeEntry *>(java_class->typeEntry());
    s << "#ifndef " << include_block << '\n'
      << "#define " << include_block << '\n' << '\n';

    QSet<QString> included;
    if(java_class->hasDeprecation()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/qcompilerdetection.h")), included);
        s << '\n' << "QT_WARNING_DISABLE_DEPRECATED" << '\n'
          << "QT_WARNING_DISABLE_GCC(\"-Wdeprecated-declarations\")" << '\n' << '\n';
    }
    bool hasPch = !ftype->precompiledHeader().isEmpty();
    if(hasPch)
        writeInclude(s, Include(Include::LocalPath, ftype->precompiledHeader()), included);
    else
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/QtGlobal")), included);
    {
        IncludeList includes = java_class->typeEntry()->extraIncludes();
        if(java_class->typeEntry()->designatedInterface()){
            includes << java_class->typeEntry()->designatedInterface()->extraIncludes();
        }
        for(const Include& icl : std::as_const(includes)){
            if(icl.suppressed)
                writeInclude(s, icl, included);
        }
    }
    writeInjectedCode(s, java_class, {CodeSnip::Position1});
    if(!hasPch){
        if(java_class->enclosingClass()){
            writeInclude(s, java_class->enclosingClass()->typeEntry()->include(), included);
        }
        writeInclude(s, java_class->typeEntry()->include(), included);
    }
    writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QtJambiAPI")), included);
    writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/FunctionalBase")), included);
    if(ftype->isFunctionPointer() && !java_class->typeEntry()->getUsing().isEmpty()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/FunctionPointer")), included);
    }
    s << '\n';

    if(java_class->enclosingClass() && !java_class->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
        s << '\n' << "#if " << java_class->enclosingClass()->typeEntry()->ppCondition() << '\n';
    }
    writeForwardDeclareSection(s, java_class);
    writeInjectedCode(s, java_class, {CodeSnip::Position2, CodeSnip::Beginning});

    s << '\n'
      << "class " << shellClassName(java_class) << " final : public FunctionalBase" << '\n'
      << "{" << '\n';
    writeInjectedCode(s, java_class, {CodeSnip::Beginning});
    s << "public:" << '\n'
      << "    " << shellClassName(java_class) << "();" << '\n'
      << "    ~" << shellClassName(java_class) << "() override;" << '\n'
      << "    void getFunctional(JNIEnv*, void*) override;" << '\n'
      << "    bool isFunctionPointer() override;" << '\n'
      << "    static void operator delete(void * ptr) noexcept;" << '\n' << '\n'
      << "    class Functor final : private FunctorBase{" << '\n'
      << "    public:" << '\n'
      << "        Functor(const Functor& functor);" << '\n'
      << "        ~Functor() override;" << '\n'
      << "        ";
    if(java_class->type()){
        writeTypeInfo(s, java_class->type(), Option());
    }else{
        s << "void";
    }
    s << " operator()(";
    int counter = 0;
    for(MetaArgument * arg : java_class->arguments()){
        if(counter>0)
            s << ", ";
        writeTypeInfo(s, arg->type(), Option());
        s << arg->indexedName();
        ++counter;
    }
    s << ");" << '\n'
      << "    private:" << '\n'
      << "        Functor(" << shellClassName(java_class) << "& functional);" << '\n'
      << "        friend class " << shellClassName(java_class) << ";" << '\n'
      << "    };" << '\n' << '\n'
      << "    static jobject resolveFunctional(JNIEnv *, const void*, bool* ok);" << '\n' << '\n'
      << "private:" << '\n'
      << "    QtJambiShell* __shell() const override final;" << '\n'
      << "    friend class " << shellClassName(java_class) << "::Functor;" << '\n';
    if(ftype->isFunctionPointer()){
        s << "    std::function<void()> m_functionPointerDeleter;" << '\n'
          << "    static std::function<const Functor*(" << java_class->typeEntry()->qualifiedCppName() << ")> reverseFunctionGetter;" << '\n';
    }
    writeInjectedCode(s, java_class, {CodeSnip::Position3, CodeSnip::End});

    s  << "};" << '\n' << '\n';

    writeInjectedCode(s, java_class, {CodeSnip::Position4});


    if(java_class->enclosingClass() && !java_class->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
        s << "#endif // " << java_class->enclosingClass()->typeEntry()->ppCondition() << '\n';
    }
    s  << "#endif // " << include_block << '\n';

    QString pro_file_name = QStringLiteral(u"%1/generated.pri").arg(priGenerator->subDirectoryForClass(java_class, PriGenerator::CppDirectory));

    priGenerator->addHeader(pro_file_name, fileNameForFunctional(java_class));
}

void CppHeaderGenerator::write(QTextStream &s, const MetaClass *java_class, int) {
#if 0
    {
        QString fileName("written_classes_h.log");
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
    QString include_block = QStringLiteral(u"%1_SHELL_H").arg(java_class->name().replace(u'$', u'_').toUpper());

    s << "#ifndef " << include_block << '\n'
      << "#define " << include_block << '\n' << '\n';

    QSet<QString> included;
    {
        IncludeList includes = java_class->typeEntry()->extraIncludes();
        if(java_class->typeEntry()->designatedInterface()){
            includes << java_class->typeEntry()->designatedInterface()->extraIncludes();
        }
        for(const Include& icl : qAsConst(includes)){
            if(icl.suppressed)
                writeInclude(s, icl, included);
        }
    }

    if(java_class->hasDeprecation()){
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/qcompilerdetection.h")), included);
        s << '\n' << "QT_WARNING_DISABLE_DEPRECATED" << '\n' << '\n';
    }
    bool hasPch = !java_class->typeEntry()->precompiledHeader().isEmpty();
    QString nonincludeBase;
    if(hasPch){
        writeInclude(s, Include(Include::LocalPath, java_class->typeEntry()->precompiledHeader()), included);
        if(auto ts = database()->findTypeSystem(java_class->typeEntry()->targetTypeSystem())){
            nonincludeBase = ts->qtLibrary()+"/";
        }
    }else{
        writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtCore/QtGlobal")), included);
    }
    writeInjectedCode(s, java_class, {CodeSnip::Position1});

    if(java_class->enclosingClass()){
        QStringView inc = java_class->enclosingClass()->typeEntry()->include().name;
        if(!hasPch || nonincludeBase.isEmpty() || !(inc.startsWith(nonincludeBase) && !inc.mid(nonincludeBase.length()).contains('/'))){
            if(!java_class->enclosingClass()->typeEntry()->ppCondition().isEmpty()){
                writeFeatureIncludes(s, java_class->enclosingClass()->typeEntry()->ppCondition(), included);
            }
            writeInclude(s, java_class->enclosingClass()->typeEntry()->include(), included);
        }
    }
    {
        QStringView inc = java_class->typeEntry()->include().name;
        if(!hasPch || nonincludeBase.isEmpty() || !(inc.startsWith(nonincludeBase) && !inc.mid(nonincludeBase.length()).contains('/'))){
            if(!java_class->typeEntry()->ppCondition().isEmpty()){
                writeFeatureIncludes(s, java_class->typeEntry()->ppCondition(), included);
            }
            writeInclude(s, java_class->typeEntry()->include(), included);
        }
    }

    writeInclude(s, Include(Include::IncludePath, QStringLiteral(u"QtJambi/QtJambiAPI")), included);
    s << '\n';

    if(!java_class->typeEntry()->ppCondition().isEmpty()){
        s << "#if " << java_class->typeEntry()->ppCondition() << '\n';
    }

    writeForwardDeclareSection(s, java_class);
    writeInjectedCode(s, java_class, {CodeSnip::Position2});

    if(java_class->typeEntry()->isQAbstractItemModel())
        s << "class ModelData;" << '\n';

    if (java_class->generateShellClass()) {
        bool has_virtual_functions = !java_class->virtualFunctions().isEmpty();
        if(java_class->hasVirtualDestructor()){
            s << '\n'
              << "class " << shellClassName(java_class)
              << " : public " << java_class->qualifiedCppName()
              << ", public QtJambiShellInterface"
              << '\n'
              << "{" << '\n';
            writeInjectedCode(s, java_class, {CodeSnip::Beginning});
            s << "public:" << '\n';
            if(!java_class->typeEntry()->isDestructorPrivate() && java_class->instantiateShellClass()){
                for(const MetaFunction *function : java_class->functions()) {
                    if (function->isConstructor() && !function->wasPrivate()){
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
                        if(!ppConditions.isEmpty()){
                            for (int i=0; i<ppConditions.size(); ++i) {
                                if(ppConditions[i].contains(QStringLiteral(u"||"))){
                                    ppConditions[i] = QStringLiteral(u"(%1)").arg(ppConditions[i]);
                                }
                            }
                            s << '\n' << "#if " << ppConditions.join(" && ") << '\n' << '\n';
                        }
                        Option option = Option(SkipRemovedArguments | PlainShell);
                        //if(java_class->isQObject()){
                        option = Option(option | IncludeDefaultExpression);
                        //}
                        if(!function->isPublic())
                            option = Option(option | EnumAsInts);
                        writeFunction(s, function, option);
                        if(!ppConditions.isEmpty()){
                            s << '\n' << "#endif //" << ppConditions.join(" && ") << '\n' << '\n';
                        }
                    }
                }

                s << "    ";
                if(java_class->needsOShellDestructor() && !java_class->hasVirtualDestructor())
                    s << "virtual ";
                s << "~" << shellClassName(java_class) << "()";
                if(java_class->hasVirtualDestructor()){
                    s << " override";
                }
                s << ";" << '\n';
            }
            if(java_class->instantiateShellClass()){
                if(!java_class->isAbstract())
                    s << "    static void operator delete(void * ptr) noexcept;" << '\n';
                s << "private:" << '\n'
                  << "    QtJambiShell* __shell() const override final;" << '\n';
                if(java_class->isQObject()){
                    s << "    friend class " << mshellClassName(java_class) << ";" << '\n';
                }
                if(has_virtual_functions){
                    s << "    friend class " << oshellClassName(java_class) << ";" << '\n';
                }
            }
            writeInjectedCode(s, java_class, {CodeSnip::Position3, CodeSnip::End});
            s  << "};" << '\n' << '\n';

            if(java_class->isQObject()){
                s << '\n'
                  << "class " << mshellClassName(java_class)
                  << " : public " << shellClassName(java_class)
                  << '\n'
                  << "{" << '\n'
                  << "public:" << '\n'
                  << "    using " << shellClassName(java_class)<< "::" << shellClassName(java_class) << ";" << '\n';
                if(!java_class->isAbstract())
                    s << "    static void operator delete(void * ptr) noexcept;" << '\n';
                if(java_class->instantiateShellClass()) {
                    if(!java_class->hasMetaObjectFunction())
                        s << "    const QMetaObject *metaObject() const override final;" << '\n';
                    if(!java_class->hasMetaCastFunction())
                        s << "    void *qt_metacast(const char *) override final;" << '\n';
                    if(!java_class->hasMetaCallFunction())
                        s << "    int qt_metacall(QMetaObject::Call, int, void **) override final;" << '\n';
                }
                s  << "};" << '\n' << '\n';
            }
        }

        const MetaClass* interfaceClass = nullptr;
        for(const MetaClass* iface : java_class->interfaces()){
            ImplementorTypeEntry * origin = static_cast<const InterfaceTypeEntry *>(iface->typeEntry())->origin();
            if(origin==java_class->typeEntry()){
                interfaceClass = iface;
                break;
            }
        }

        QList<const MetaFunction *> functionsInTargetLang;
        QList<const MetaFunction *> signalsInTargetLang;

        for(MetaFunction* signal : java_class->cppSignalFunctions()){
            if (signal->declaringClass() == java_class && !signal->hasUnresolvedTemplateTypes())
                signalsInTargetLang << signal;
        }

        for(MetaFunction *function : java_class->functionsInTargetLang()) {
            if (
                (!function->isConstructor() ||
                 !java_class->hasUnimplmentablePureVirtualFunction()) &&
                !function->isEmptyFunction() &&
                !function->hasUnresolvedTemplateTypes()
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

        if(has_virtual_functions || !java_class->hasVirtualDestructor()){
            s << '\n'
              << "class ";
            if(has_virtual_functions){
                s << oshellClassName(java_class);
                if(java_class->isQObject())
                    s << " : public " << mshellClassName(java_class);
                else
                    s << " : public " << shellClassName(java_class);
            }else{
                s << shellClassName(java_class)
                  << " : public " << java_class->qualifiedCppName();
            }
            s << '\n'
              << "{" << '\n';
            if(!has_virtual_functions){
                writeInjectedCode(s, java_class, {CodeSnip::Beginning});
            }
            s << "public:" << '\n';
            if(has_virtual_functions){
                if(java_class->isQObject())
                    s << "    using " << mshellClassName(java_class)<< "::" << mshellClassName(java_class) << ";" << '\n';
                else
                    s << "    using " << shellClassName(java_class)<< "::" << shellClassName(java_class) << ";" << '\n';
                if(java_class->needsOShellDestructor()){
                    s << "    ~" << oshellClassName(java_class) << "() override;" << '\n';
                }
            }else if(!java_class->typeEntry()->isDestructorPrivate() && java_class->instantiateShellClass()){
                for(const MetaFunction *function : java_class->functions()) {
                    if (function->functionType()==MetaFunction::ConstructorFunction && !function->wasPrivate()){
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
                        if(!ppConditions.isEmpty()){
                            for (int i=0; i<ppConditions.size(); ++i) {
                                if(ppConditions[i].contains(QStringLiteral(u"||"))){
                                    ppConditions[i] = QStringLiteral(u"(%1)").arg(ppConditions[i]);
                                }
                            }
                            s << '\n' << "#if " << ppConditions.join(" && ") << '\n' << '\n';
                        }
                        Option option = Option(SkipRemovedArguments);
                        if(!has_virtual_functions){
                            option = Option(option | PlainShell);
                        }
                        //if(java_class->isQObject()){
                            option = Option(option | IncludeDefaultExpression);
                        //}
                        if(!function->isPublic())
                            option = Option(option | EnumAsInts);
                        writeFunction(s, function, option);
                        if(!ppConditions.isEmpty()){
                            s << '\n' << "#endif //" << ppConditions.join(" && ") << '\n' << '\n';
                        }
                    }
                }
                s << "    ~" << shellClassName(java_class) << "();" << '\n';
            }else{
                s << '\n';
            }

            // All functions in original class that should be reimplemented in shell class
            QList<const MetaFunction *> privatePureVirtuals;
            for(const MetaFunction *function : java_class->functionsInShellClass()) {
                if(function->isFinalInCpp() && !function->isVirtualSlot())
                    continue;
                if(function->wasPrivate()){
                    if(function->isAbstract())
                        privatePureVirtuals << function;
                }else{
                    writeFunction(s, function);
                }
            }
            if(java_class->instantiateShellClass()){
                s << "    static void operator delete(void * ptr) noexcept;" << '\n';
            }

            s << "private:" << '\n';
            for(const MetaFunction *function : qAsConst(privatePureVirtuals)) {
                writeFunction(s, function);
            }
            if(!has_virtual_functions){
                if(java_class->instantiateShellClass()){
                    s << "    QtJambiShell* __shell() const;" << '\n';
                }
            }
            if(has_virtual_functions){
                s << "    jmethodID __shell_javaMethod(int pos) const;" << '\n';
                if(java_class->typeEntry()->isQAbstractItemModel())
                    s << "    ModelData* __shell_modelData() const;" << '\n';
            }
            if(!has_virtual_functions){
                //writeVariablesSection(s, java_class, interfaceClass!=nullptr);
                writeInjectedCode(s, java_class, {CodeSnip::Position3, CodeSnip::End});
            }

            s  << "};" << '\n' << '\n';
        }

        bool needsAccess = java_class->typeEntry()->isDestructorProtected();
        QList<MetaEnum *> protectedEnums;
        QList<const MetaFunction *> publicOverrideFunctions;
        QMap<const MetaClass*,QList<const MetaFunction *>> privateOverrideFunctions;
        QList<const MetaFunction *> virtualOverrideFunctions;
        if(java_class->generateShellClass()){
            for(MetaEnum *cpp_enum : java_class->enums()){
                if(cpp_enum->isProtected() || !java_class->isPublic()){
                    protectedEnums << cpp_enum;
                }
            }
            if(interfaceClass){
                for(MetaEnum *cpp_enum : interfaceClass->enums()){
                    if(cpp_enum->isProtected() || !interfaceClass->isPublic()){
                        protectedEnums << cpp_enum;
                    }
                }
            }
            for(const MetaFunction *function : java_class->publicOverrideFunctions()) {
                if(function->wasPrivate() && function->superFunction() && !function->superFunction()->wasPublic()){
                    privateOverrideFunctions[function->superFunction()->implementingClass()] << function->superFunction();
                }else if((functionsInTargetLang.contains(function) || signalsInTargetLang.contains(function))
                           && !function->isProxyCall()){
                    publicOverrideFunctions << function;
                }
            }

            // Override all virtual functions to get the decision on static/virtual call
            for(const MetaFunction *function : java_class->virtualOverrideFunctions()) {
                if(function->wasPrivate() && function->superFunction() && !function->superFunction()->wasPublic()){
                    privateOverrideFunctions[function->superFunction()->implementingClass()] << function->superFunction();
                }else if(!function->hasUnresolvedTemplateTypes()
                    && !function->isRemovedFrom(java_class, TS::TargetLangCode)
                    && !function->isRemovedFrom(function->declaringClass(), TS::TargetLangCode)
                    && !function->isModifiedRemoved(TS::NativeCode)
                    && !function->wasPrivate()
                    && (function->implementingClass()==java_class
                        || function->implementingClass()==java_class->extractInterface()
                        || ( (java_class->isAbstract() || java_class->isInterface()) && function->isAbstract() ))
                    ){
                    virtualOverrideFunctions << function;
                }
            }
            needsAccess = !protectedEnums.isEmpty() || !publicOverrideFunctions.isEmpty() || !virtualOverrideFunctions.isEmpty();
            if(!needsAccess){
                for(const MetaField *field : java_class->fields()) {
                    if (field->wasProtected()){
                        FieldModification mod = java_class->typeEntry()->fieldModification(field->name());
                        if(mod.isReadable()){
                            needsAccess = true;
                            break;
                        }
                        bool isWritable = true;
                        if(field->type()->isConstant()){
                            if(field->type()->indirections().isEmpty()){
                                isWritable = false;
                            }else if(field->type()->indirections()[0]){
                                isWritable = false;
                            }
                        }else if(!field->type()->indirections().isEmpty()
                                   && field->type()->indirections()[0]){
                            isWritable = false;
                        }
                        if (mod.isWritable() && isWritable) {
                            needsAccess = true;
                            break;
                        }
                    }
                }
            }
        }

        if(needsAccess){
            s << "struct " << (java_class->typeEntry()->designatedInterface() ? java_class->extractInterface()->name() : java_class->name()) << "_access"
              << " : public " << java_class->qualifiedCppName() << '\n'
              << "{" << '\n';
            {
                INDENTATION(INDENT);
                // Public call throughs for protected functions
                for(const MetaFunction *function : qAsConst(publicOverrideFunctions)) {
                    writeFunctionOverride(s, function, "__qt_");
                }

                // Override all virtual functions to get the decision on static/virtual call
                for(const MetaFunction *function : qAsConst(virtualOverrideFunctions)) {
                    writeFunctionOverride(s, function, "__qt_");
                }

                // Field accessors
                for(const MetaField *field : java_class->fields()) {
                    if (field->wasProtected())
                        writeFieldAccessors(s, field);
                }

                // public aliases of protected enums for their static type entries
                for(MetaEnum * cpp_enum : protectedEnums){
                    s << INDENT << "typedef " << cpp_enum->typeEntry()->qualifiedCppName() << " __enum_" << cpp_enum->name().replace("::", "_") << ";" << '\n';
                }
            }
            s  << "};" << '\n' << '\n';
        }
        for(auto iter = privateOverrideFunctions.constKeyValueBegin(), end = privateOverrideFunctions.constKeyValueEnd(); iter!=end; ++iter){
            s << "struct " << (java_class->typeEntry()->designatedInterface() ? java_class->extractInterface()->name() : java_class->name())
              << "_" << (iter->first->typeEntry()->designatedInterface() ? iter->first->extractInterface()->name() : iter->first->name()) << "_access"
              << " : public " << iter->first->qualifiedCppName() << '\n'
              << "{" << '\n';
            {
                INDENTATION(INDENT);
                // Public call throughs for protected functions
                for(const MetaFunction *function : iter->second) {
                    writeFunctionOverride(s, function, "__qt_");
                }
            }
            s  << "};" << '\n' << '\n';
        }

        writeInjectedCode(s, java_class, {CodeSnip::Position4});
    }

    if(!java_class->typeEntry()->ppCondition().isEmpty()){
        s << "#endif // " << java_class->typeEntry()->ppCondition() << '\n';
    }

    s  << "#endif // " << include_block << '\n';

    QString pro_file_name = priGenerator->subDirectoryForClass(java_class, PriGenerator::CppDirectory) + "/generated.pri";

    priGenerator->addHeader(pro_file_name, fileNameForClass(java_class));
}


/*!
    Writes out declarations of virtual C++ functions so that they
    can be reimplemented from the java side.
*/
void CppHeaderGenerator::writeFunction(QTextStream &s, const MetaFunction *java_function, Option options) {
    if (java_function->isModifiedRemoved(TS::ShellCode))
        return;
    if (java_function->hasUnresolvedTemplateTypes())
        return;
    QStringList pps = getFunctionPPConditions(java_function);
    if(!pps.isEmpty()){
        s << '\n' << "#if " << pps.join(" && ") << '\n';
    }
    s << "    ";
    writeFunctionSignature(s, java_function, nullptr, QString(), Option(OriginalName | ShowStatic | ShowOverride | FunctionOverride | options));
    s << ";" << '\n';
    if(!pps.isEmpty()){
        s << "#endif //" << pps.join(" && ") << '\n' << '\n';
    }
}

void CppHeaderGenerator::writeFunctionOverride(QTextStream &s,
        const MetaFunction *java_function, const QString& prefix) {
    QStringList pps = getFunctionPPConditions(java_function);
    if(!pps.isEmpty()){
        s << '\n' << "#if " << pps.join(" && ") << '\n';
    }
    s << "    ";
    writeFunctionSignature(s, java_function, nullptr, prefix, Option((java_function->isFinal() ? NoOption : VirtualCall) | EnumAsInts | JNIProxyFunction | ShowStatic | UseNativeIds | UnderscoreSpaces | SkipRemovedArguments));
    s << ";" << '\n';
    if(!pps.isEmpty()){
        s << "#endif //" << pps.join(" && ") << '\n' << '\n';
    }
}


void CppHeaderGenerator::writeForwardDeclareSection(QTextStream &s, const MetaClass *java_class) {
    CodeSnipList code_snips = java_class->typeEntry()->codeSnips();
    for(const CodeSnip &cs : code_snips) {
        if (cs.language == TS::ShellCode) {
            s << cs.code() << '\n';
        }
    }
}

void CppHeaderGenerator::writeForwardDeclareSection(QTextStream &s, const MetaFunctional *java_class) {
    CodeSnipList code_snips = java_class->typeEntry()->codeSnips();
    for(const CodeSnip &cs : code_snips) {
        if (cs.language == TS::ShellCode) {
            s << cs.code() << '\n';
        }
    }
}


void CppHeaderGenerator::writeVariablesSection(QTextStream &, const MetaClass *, bool) {
}

void CppHeaderGenerator::writeInjectedCode(QTextStream &s, const MetaClass *java_class, const QList<CodeSnip::Position>& positions) {
    CodeSnipList code_snips = java_class->typeEntry()->codeSnips();
    for(const CodeSnip &cs : code_snips) {
        if (positions.contains(cs.position) && cs.language == TS::ShellDeclaration) {
            s << cs.code() << '\n';
        }
    }
}

void CppHeaderGenerator::writeInjectedCode(QTextStream &s, const MetaFunctional *java_class, const QList<CodeSnip::Position>& positions) {
    CodeSnipList code_snips = java_class->typeEntry()->codeSnips();
    for(const CodeSnip &cs : code_snips) {
        if (positions.contains(cs.position) && cs.language == TS::ShellDeclaration) {
            s << cs.code() << '\n';
        }
    }
}

bool CppHeaderGenerator::shouldGenerateHeaders(const MetaClass *java_class){
    return (java_class->generateShellClass()
            && shouldGenerateCpp(java_class)
            && !(java_class->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell))
           /*|| (  !java_class->isFake()
               && !java_class->isInterface()
               && (java_class->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
                 && !(java_class->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell))*/;
}

bool CppHeaderGenerator::shouldGenerate(const MetaClass *java_class) const {
    return shouldGenerateHeaders(java_class);
}

bool CppHeaderGenerator::shouldGenerate(const MetaFunctional *functional) const {
    return (!(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateNoShell)
                && CppGenerator::shouldGenerate(functional));
}
