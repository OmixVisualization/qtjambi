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
#include "reporthandler.h"
#include "cppimplgenerator.h"
#include "bufferedoutputstream.h"

#include <QDir>
#include <QMetaType>
#include "typesystem/typedatabase.h"

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define qAsConst std::as_const
#endif

#define SKIP_MAP_ACCESS

MetaInfoGenerator::MetaInfoGenerator(PriGenerator *pri):
        AbstractGenerator(),
        priGenerator(pri), m_database(pri->database())

{
    setFilenameStub("metainfo");
}

void MetaInfoGenerator::generate() {
    buildSkipList();
    writeCppFile();
}

bool MetaInfoGenerator::shouldGenerate(const TypeEntry *entry) const {
    return entry != nullptr && !entry->isNamespace() && !entry->isEnum() && (entry->codeGeneration() & TypeEntry::GenerateCpp);
}

bool MetaInfoGenerator::shouldGenerate(const MetaClass *) const {
    return true;
}

QString MetaInfoGenerator::fileNameForClass(const MetaClass *) const {
    return filenameStub() + ".cpp";
}

void MetaInfoGenerator::write(QTextStream &, const MetaClass *, int) {
    // not used
}

/**
 * Builds a skip list of classes that shouldn't be built.
 */
void MetaInfoGenerator::buildSkipList() {
    for(MetaClass *cls : m_classes) {
        if(cls->isFake()){
            for(MetaEnum* _cls : cls->enums()){
                if (!m_packageGenerationPolicies.contains(_cls->targetTypeSystem()))
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] = 0x0;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedMetaInfo;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateTargetLang){
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedJavaClasses;
                    if(_cls->targetTypeSystem()!=_cls->package()){
                        if (!m_packageGenerationPolicies.contains(_cls->package()))
                            m_packageGenerationPolicies[_cls->package()] = 0x0;
                        m_packageGenerationPolicies[_cls->package()] |= GeneratedJavaClasses;
                        // the package of a sub type system belongs to its parent type system
                        if(!isSubTypeSystem(_cls->targetTypeSystem()))
                            m_typeSystemByPackage[_cls->package()] = _cls->targetTypeSystem();
                    }
                }
            }
            for(MetaFunctional* _cls : cls->functionals()){
                if (!m_packageGenerationPolicies.contains(_cls->targetTypeSystem()))
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] = 0x0;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedMetaInfo;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateTargetLang){
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedJavaClasses;
                    if(_cls->targetTypeSystem()!=_cls->package()){
                        if (!m_packageGenerationPolicies.contains(_cls->package()))
                            m_packageGenerationPolicies[_cls->package()] = 0x0;
                        m_packageGenerationPolicies[_cls->package()] |= GeneratedJavaClasses;
                        // the package of a sub type system belongs to its parent type system
                        if(!isSubTypeSystem(_cls->targetTypeSystem()))
                            m_typeSystemByPackage[_cls->package()] = _cls->targetTypeSystem();
                    }
                }
            }
            for(MetaClass *_cls : cls->enclosedClasses()) {
                if (!m_packageGenerationPolicies.contains(_cls->targetTypeSystem()))
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] = 0x0;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedMetaInfo;

                if (_cls->typeEntry()->codeGeneration() & TypeEntry::GenerateTargetLang){
                    m_packageGenerationPolicies[_cls->targetTypeSystem()] |= GeneratedJavaClasses;
                    if(_cls->targetTypeSystem()!=_cls->package()){
                        if (!m_packageGenerationPolicies.contains(_cls->package()))
                            m_packageGenerationPolicies[_cls->package()] = 0x0;
                        m_packageGenerationPolicies[_cls->package()] |= GeneratedJavaClasses;
                        // the package of a sub type system belongs to its parent type system
                        if(!isSubTypeSystem(_cls->targetTypeSystem()))
                            m_typeSystemByPackage[_cls->package()] = _cls->targetTypeSystem();
                    }
                }
            }
        }
        if (!m_packageGenerationPolicies.contains(cls->targetTypeSystem()))
            m_packageGenerationPolicies[cls->targetTypeSystem()] = 0x0;

        if (cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp)
            m_packageGenerationPolicies[cls->targetTypeSystem()] |= GeneratedMetaInfo;

        if (cls->typeEntry()->codeGeneration() & TypeEntry::GenerateTargetLang){
            m_packageGenerationPolicies[cls->targetTypeSystem()] |= GeneratedJavaClasses;
            if(cls->targetTypeSystem()!=cls->package()){
                if (!m_packageGenerationPolicies.contains(cls->package()))
                    m_packageGenerationPolicies[cls->package()] = 0x0;
                m_packageGenerationPolicies[cls->package()] |= GeneratedJavaClasses;
                // the package of a sub type system belongs to its parent type system
                if(!isSubTypeSystem(cls->targetTypeSystem()))
                    m_typeSystemByPackage[cls->package()] = cls->targetTypeSystem();
            }
            // Java functions calling the initializer of a sub type system's native library
            for(const MetaFunction* function : cls->functions()){
                if(!function->nativeTypeSystem().isEmpty() && function->implementingClass()==cls)
                    m_packageGenerationPolicies[function->nativeTypeSystem()] |= GeneratedJavaClasses;
            }
            for(const MetaField* field : cls->fields()){
                if(!field->nativeTypeSystem().isEmpty())
                    m_packageGenerationPolicies[field->nativeTypeSystem()] |= GeneratedJavaClasses;
            }
        }
    }
}

static void generateInitializer(QTextStream &s, const TypeSystemTypeEntry * typeSystemEntry, const QString& package, TS::Language language, CodeSnip::Position pos, Indentor indent);

void MetaInfoGenerator::writeContainerAccess(){
    //FileOut qtjambi_summary_h(QString("%1/QtJambi/containeraccess_all_p.h").arg(cppOutputDirectory()));
    //FileOut qtjambi_summary_cpp(QString("%1/QtJambi/containeraccess_all.cpp").arg(cppOutputDirectory()));
    BufferedOutputStream qtjambicore_summary_h(QFileInfo(QString("%1/QtJambiCore/containeraccess_core.h").arg(cppOutputDirectory())));
    BufferedOutputStream qtjambicore_summary_cpp(QFileInfo(QString("%1/QtJambiCore/containeraccess_core.cpp").arg(cppOutputDirectory())));
    //priGenerator->addHeader("QtJambi/generated.pri", "containeraccess_all_p.h");
    //priGenerator->addSource("QtJambi/generated.pri", "containeraccess_all.cpp");
    priGenerator->addHeader("QtJambiCore/generated.pri", "containeraccess_core.h");
    priGenerator->addSource("QtJambiCore/generated.pri", "containeraccess_core.cpp");
    //qtjambi_summary_h << "#include <QtCore/QtGlobal>" << '\n';
    //qtjambi_summary_cpp << "#include \"containeraccess_all_p.h\"" << '\n' << '\n'
    //                           << "void register_containeraccess_all(){" << '\n';
    qtjambicore_summary_h << "#include <QtCore/QtGlobal>" << '\n';
    qtjambicore_summary_cpp << "#include \"containeraccess_core.h\"" << '\n' << '\n'
                               << "void register_containeraccess_core(){" << '\n';

    auto insertUnique = [](QList<QPair<uint,uint>>& sizeAligns, QPair<uint,uint>&& pair){
        if(!sizeAligns.contains(pair))
            sizeAligns.append(pair);
    };

    QList<QPair<uint,uint>> sizeAligns;
    insertUnique(sizeAligns, {24,4});
    insertUnique(sizeAligns, {24,8});
    insertUnique(sizeAligns, {88,8});
    insertUnique(sizeAligns, {16,4});
    insertUnique(sizeAligns, {16,8});
    insertUnique(sizeAligns, {80,8});
    insertUnique(sizeAligns, {12,4});
    insertUnique(sizeAligns, {8,4});
    insertUnique(sizeAligns, {8,8});
    insertUnique(sizeAligns, {72,8});
    insertUnique(sizeAligns, {4,4});
    insertUnique(sizeAligns, {1,1});
    insertUnique(sizeAligns, {2,2});
    insertUnique(sizeAligns, {68,4});
    insertUnique(sizeAligns, {64,8});
    insertUnique(sizeAligns, {48,4});
    insertUnique(sizeAligns, {48,8});
    insertUnique(sizeAligns, {36,4});
    insertUnique(sizeAligns, {32,4});
    insertUnique(sizeAligns, {32,8});
    insertUnique(sizeAligns, {24,8});
    insertUnique(sizeAligns, {1,1});
    insertUnique(sizeAligns, {2,2});
    insertUnique(sizeAligns, {4,4});
    insertUnique(sizeAligns, {8,8});

    {
        QList<QString> containerTypes{"QMap", "QMultiMap"};
        for(const QString& container : containerTypes){
            QString flatTypeName = container.toLower().mid(1);
            for(QPair<uint,uint> key : sizeAligns){
                QString targetDir("QtJambiCore");
                BufferedOutputStream& h = //bit1<=1 ? qtjambi_summary_h :
                                       qtjambicore_summary_h;
                BufferedOutputStream& cpp = //bit1<=1 ? qtjambi_summary_cpp :
                                         qtjambicore_summary_cpp;
                QString fileName = QString("containeraccess_%1_%2_%3.cpp").arg(flatTypeName).arg(key.first).arg(key.second);
                BufferedOutputStream f(QFileInfo(QString("%1/%2/%3").arg(cppOutputDirectory(), targetDir, fileName)));
                priGenerator->addSource(QString("%1/generated.pri").arg(targetDir), fileName);
                f << "#include <QtCore/QtGlobal>" << '\n';
                f << "#include <QtCore/qcompilerdetection.h>" << '\n'
                         << "QT_WARNING_DISABLE_DEPRECATED" << '\n'
                         << "QT_WARNING_DISABLE_GCC(\"-Wdeprecated-declarations\")" << '\n'
                         << "#include <QtJambi/containeraccess_" << flatTypeName << ".h>" << '\n' << '\n'
                         << "void register_" << flatTypeName << "_access_" << key.first << "_" << key.second << "(){" << '\n';
                for(QPair<uint,uint> mapped : sizeAligns){
                    f << "    ContainerAccessAPI::AssociativeContainerAccessFactoryHelper<" << container << "," << key.second << ", " << key.first << ", " << mapped.second << ", " << mapped.first << ">::registerContainerAccessFactory();" << '\n';
                }
                f << "}" << '\n';
                h << "void register_" << flatTypeName << "_access_" << key.first << "_" << key.second << "();" << '\n';
                cpp << "    register_" << flatTypeName << "_access_" << key.first << "_" << key.second << "();" << '\n';
            }
        }
    }
    qtjambicore_summary_cpp << "}" << '\n';
    //qtjambi_summary_cpp << "}" << '\n';
}

void MetaInfoGenerator::setIncludeDirectories(const QStringList &newIncludeDirectories)
{
    m_includeDirectories = newIncludeDirectories;
}

void MetaInfoGenerator::writeCppFile() {
    QMap<QString, BufferedOutputStream *> buffers;
    QMap<QString, QSet<QString>> writtenClasses;

    Indentor INDENT;

    // includes written per metainfo.cpp (per type system)
    QMap<QString,QSet<QString>> writtenIncludes;
    // preprocessor condition of a functional's static type entry: its own and its enclosing class' condition
    auto functionalCondition = [](const MetaFunctional* functional) -> QString {
        QStringList conditions;
        if(functional->enclosingClass() && !functional->enclosingClass()->typeEntry()->ppCondition().isEmpty())
            conditions << functional->enclosingClass()->typeEntry()->ppCondition();
        if(!functional->typeEntry()->ppCondition().isEmpty() && !conditions.contains(functional->typeEntry()->ppCondition()))
            conditions << functional->typeEntry()->ppCondition();
        if(conditions.size()>1){
            for(QString& c : conditions)
                c = QStringLiteral(u"(%1)").arg(c);
        }
        return conditions.join(QStringLiteral(u" && "));
    };
    // Seems continue is not supported by our foreach loop, so
    for(MetaClass *cls : qAsConst(m_classes)) {

        BufferedOutputStream *buffer = buffers.value(cls->targetTypeSystem(), nullptr);
        if (buffer == nullptr && (m_packageGenerationPolicies.value(cls->targetTypeSystem(), 0x0) & GeneratedMetaInfo)) {
            buffer = new BufferedOutputStream(QFileInfo(cppOutputDirectory() + "/" + priGenerator->subDirectoryForClass(cls, PriGenerator::CppDirectory) + "/" + cppFilename()));
            QTextStream& stream  = *buffer;
            buffers.insert(cls->targetTypeSystem(), buffer);

            QSet<QString>& includes = writtenIncludes[cls->targetTypeSystem()];
            writeInclude(stream, Include(Include::IncludePath, "QtJambi/MetaInfo"), includes);
            writeInclude(stream, Include(Include::IncludePath, "QtJambi/RegistryAPI"), includes);
            //QString typeSystemName = cls->targetTypeSystem();
            TypeSystemTypeEntry * typeSystemEntry = static_cast<TypeSystemTypeEntry *>(m_database->findType(cls->targetTypeSystem()));
            if(typeSystemEntry){
                if(typeSystemEntry->include().type!=Include::TargetLangImport){
                    writeInclude(stream, typeSystemEntry->include(), includes);
                }
                for(const Include& incl : typeSystemEntry->extraIncludes()){
                    if(incl.type!=Include::TargetLangImport){
                        writeInclude(stream, incl, includes);
                    }
                }
            }
            stream << '\n';
            if(typeSystemEntry){
                // static type entries of hand written code
                for(const QPair<QString,QString>& injected : typeSystemEntry->staticTypeEntries()){
                    if(!injected.second.isEmpty()){
                        writeFeatureIncludes(stream, injected.second, includes);
                        stream << "#if " << injected.second << '\n';
                    }
                    stream << "extern const RegistryAPI::StaticTypeEntry " << injected.first << ";" << '\n';
                    if(!injected.second.isEmpty())
                        stream << "#endif" << '\n';
                }
            }
            if(typeSystemEntry)
                generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::Position1, INDENT);
#ifndef SKIP_MAP_ACCESS
            if(cls->targetTypeSystem()=="io.qt.core" && m_qtVersionMajor>5){
                stream << INDENT << "void register_containeraccess_core();" << '\n';
            }
#endif

            QString pro_file_name = priGenerator->subDirectoryForClass(cls, PriGenerator::CppDirectory) + "/generated.pri";
            priGenerator->addSource(pro_file_name, cppFilename());
        }

        if (buffer != nullptr) {
            QTextStream& stream  = *buffer;
            if((!cls->isFake() && (cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp) != 0)
                    || (cls->isFake() && !cls->enums().isEmpty())){
                if(!writtenClasses[cls->targetTypeSystem()].contains(cls->typeEntry()->qualifiedCppName())){
                    writtenClasses[cls->targetTypeSystem()] << cls->typeEntry()->qualifiedCppName();
                    const QString& ppCondition = cls->typeEntry()->ppCondition();
                    const QString metaInfoId = CppGenerator::toIdString(cls->typeEntry()->qualifiedCppName());
                    // a native interface has an entry in both branches of its condition (see CppImplGenerator::writeMetaInfo)
                    const bool isConditional = !ppCondition.isEmpty() && !cls->typeEntry()->isNativeInterface();
                    if(isConditional){
                        // the condition's QT_CONFIG(feature) expressions require the configuration headers of the features.
                        // The type's own header is not needed, a __has_include is part of the condition.
                        writeFeatureIncludes(stream, ppCondition, writtenIncludes[cls->targetTypeSystem()]);
                        stream << "#if " << ppCondition << '\n';
                    }
                    stream << INDENT << "extern const RegistryAPI::StaticTypeEntry static_meta_info_" << metaInfoId << ";" << '\n';
                    if(isConditional)
                        stream << "#endif" << '\n';
                }
            }
            for(MetaFunctional* functional : cls->functionals()){
                if(functional->enclosingClass()){
                    if(!(!functional->enclosingClass()->isFake()
                         && functional->enclosingClass()->typeEntry()
                         && (functional->enclosingClass()->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp))){
                        continue;
                    }
                }
                if(!(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp))
                    continue;
                if(!writtenClasses[cls->targetTypeSystem()].contains(functional->typeEntry()->name())){
                    writtenClasses[cls->targetTypeSystem()] << functional->typeEntry()->name();
                    const QString ppCondition = functionalCondition(functional);
                    if(!ppCondition.isEmpty()){
                        writeFeatureIncludes(stream, ppCondition, writtenIncludes[cls->targetTypeSystem()]);
                        stream << "#if " << ppCondition << '\n';
                    }
                    stream << INDENT << "extern const RegistryAPI::StaticTypeEntry static_meta_info_" << CppGenerator::toIdString(functional->typeEntry()->name()) << ";" << '\n';
                    if(!ppCondition.isEmpty())
                        stream << "#endif" << '\n';
                }
            }
        }
    }

    // Primitive types must be added to all packages, in case the other packages are
    // not referenced from the generated code.
    for(QMap<QString, BufferedOutputStream *>::const_key_value_iterator iter = buffers.constKeyValueBegin(); iter!=buffers.constKeyValueEnd(); ++iter) {
        const QString& package = iter->first;
        BufferedOutputStream *f = iter->second;
        if (f != nullptr) {
            QTextStream& stream  = *f;
            TypeSystemTypeEntry * typeSystemEntry = static_cast<TypeSystemTypeEntry *>(m_database->findType(package));
            if(typeSystemEntry)
                generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::Position2, INDENT);

            QString begin;
            if(typeSystemEntry){
                QTextStream stream(&begin);
                generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::Beginning, INDENT);
            }
            // Initialization function: Registers meta types
            stream << '\n'
                      << INDENT << "extern \"C\" Q_DECL_EXPORT jint JNICALL JNI_ONLOAD(JavaVM *";
            if(begin.contains("%javaVM")){
                stream << "javaVM";
                begin = begin.replace("%javaVM", "javaVM");
            }
            stream << ", void *)" << '\n'
                      << INDENT << "{" << '\n';
            INDENTATION(INDENT);
            stream << INDENT << "QTJAMBI_LIBRARY_INITIALIZATION_METHOD_CALL(\"" << package << "\")" << '\n';
            if(!begin.isEmpty()){
                stream << begin;
            }
        }
    }

    {
        INDENTATION(INDENT);
        writtenClasses.clear();
        // per type system: the static type table (classes, their enums and the functionals)
        QMap<QString,QString> typeTables;
        // a table consisting of conditional entries only might be empty
        QSet<QString> hasUnconditionalEntry;
        for(MetaClass *cls : qAsConst(m_classes)) {
            if (buffers.value(cls->targetTypeSystem(), nullptr)) {
                if((!cls->isFake() && (cls->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp) != 0)
                        || (cls->isFake() && !cls->enums().isEmpty())){
                    if(!writtenClasses[cls->targetTypeSystem()].contains(cls->typeEntry()->qualifiedCppName())){
                        writtenClasses[cls->targetTypeSystem()] << cls->typeEntry()->qualifiedCppName();
                        const QString& ppCondition = cls->typeEntry()->ppCondition();
                        const QString metaInfoId = CppGenerator::toIdString(cls->typeEntry()->qualifiedCppName());
                        QTextStream stream(&typeTables[cls->targetTypeSystem()]);
                        INDENTATION(INDENT);
                        if(ppCondition.isEmpty() || cls->typeEntry()->isNativeInterface()){
                            hasUnconditionalEntry << cls->targetTypeSystem();
                            stream << INDENT << "&static_meta_info_" << metaInfoId << "," << '\n';
                        }else{
                            stream << "#if " << ppCondition << '\n'
                                   << INDENT << "&static_meta_info_" << metaInfoId << "," << '\n'
                                   << "#endif" << '\n';
                        }
                    }
                    for(MetaFunctional* functional : cls->functionals()){
                        if(functional->enclosingClass()){
                            if(!(!functional->enclosingClass()->isFake()
                                 && functional->enclosingClass()->typeEntry()
                                 && (functional->enclosingClass()->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp))){
                                continue;
                            }
                        }
                        if(!(functional->typeEntry()->codeGeneration() & TypeEntry::GenerateCpp))
                            continue;
                        if(!writtenClasses[cls->targetTypeSystem()].contains(functional->typeEntry()->name())){
                            writtenClasses[cls->targetTypeSystem()] << functional->typeEntry()->name();
                            // functionals are part of the static type table
                            const QString ppCondition = functionalCondition(functional);
                            QTextStream stream(&typeTables[cls->targetTypeSystem()]);
                            INDENTATION(INDENT);
                            if(ppCondition.isEmpty()){
                                hasUnconditionalEntry << cls->targetTypeSystem();
                                stream << INDENT << "&static_meta_info_" << CppGenerator::toIdString(functional->typeEntry()->name()) << "," << '\n';
                            }else{
                                stream << "#if " << ppCondition << '\n'
                                       << INDENT << "&static_meta_info_" << CppGenerator::toIdString(functional->typeEntry()->name()) << "," << '\n'
                                       << "#endif" << '\n';
                            }
                        }
                    }
                }
            }
        }
        // static type entries of hand written code
        for(QMap<QString, BufferedOutputStream *>::const_key_value_iterator iter = buffers.constKeyValueBegin(); iter!=buffers.constKeyValueEnd(); ++iter) {
            if(TypeSystemTypeEntry * typeSystemEntry = m_database->findTypeSystem(iter->first)){
                QTextStream stream(&typeTables[iter->first]);
                INDENTATION(INDENT);
                for(const QPair<QString,QString>& injected : typeSystemEntry->staticTypeEntries()){
                    if(injected.second.isEmpty()){
                        hasUnconditionalEntry << iter->first;
                        stream << INDENT << "&" << injected.first << "," << '\n';
                    }else{
                        stream << "#if " << injected.second << '\n'
                               << INDENT << "&" << injected.first << "," << '\n'
                               << "#endif" << '\n';
                    }
                }
            }
        }
        for(QMap<QString, BufferedOutputStream *>::const_key_value_iterator iter = buffers.constKeyValueBegin(); iter!=buffers.constKeyValueEnd(); ++iter) {
            if (BufferedOutputStream *f = iter->second) {
                QTextStream& stream  = *f;
                const QString& typeTable = typeTables[iter->first];
                if(!typeTable.isEmpty()){
                    stream << INDENT << "{" << '\n';
                    {
                        INDENTATION(INDENT);
                        stream << INDENT << "static const RegistryAPI::StaticTypeEntry* const types[] = {" << '\n'
                               << typeTable;
                        if(!hasUnconditionalEntry.contains(iter->first)){
                            // all entries are conditional: avoid an empty array (null entries are skipped)
                            INDENTATION(INDENT);
                            stream << INDENT << "nullptr" << '\n';
                        }
                        stream << INDENT << "};" << '\n'
                               << INDENT << "RegistryAPI::registerModuleTypes(\"" << iter->first << "\", types, sizeof(types)/sizeof(types[0]));" << '\n';
                    }
                    stream << INDENT << "}" << '\n';
                }
            }
        }
    }

    for(QMap<QString, BufferedOutputStream *>::const_key_value_iterator iter = buffers.constKeyValueBegin(); iter!=buffers.constKeyValueEnd(); ++iter) {
        const QString& package = iter->first;
        BufferedOutputStream *f = iter->second;
        if (f != nullptr) {
            QTextStream& stream  = *f;
            {
                INDENTATION(INDENT);
                TypeSystemTypeEntry * typeSystemEntry = m_database->findTypeSystem(package);
                if(typeSystemEntry){
                    generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::Position3, INDENT);
                    generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::Position4, INDENT);
                    generateInitializer(stream, typeSystemEntry, {}, TS::MetaInfo, CodeSnip::End, INDENT);
                }
#ifndef SKIP_MAP_ACCESS
                if(package=="io.qt.core" && m_qtVersionMajor>5){
                    stream << INDENT << "register_containeraccess_core();" << '\n';
                    writeContainerAccess();
                }
#endif
                stream << INDENT << "return QTJAMBI_ONLOAD_RETURN;" << '\n';
            }
            stream << "}" << '\n' << '\n';

            // the library of a sub type system has no QtJambi_LibraryUtilities of its own:
            // its classes belong to the package of the parent type system
            if(isSubTypeSystem(package))
                continue;
            stream << INDENT << "extern \"C\" Q_DECL_EXPORT jobject JNICALL Java_"
                      << QString(package).replace("_", "_1").replace(".", "_") << "_QtJambi_1LibraryUtilities_internalAccess(JNIEnv *env, jclass cls){" << '\n'
                      << "    jobject result{0};" << '\n'
                      << "    QTJAMBI_TRY{" << '\n'
                      << "        result = MetaInfoAPI::internalAccess(env, cls);" << '\n'
                      << "    }QTJAMBI_CATCH(const JavaException& exn){" << '\n'
                      << "        exn.raiseInJava(env);" << '\n'
                      << "    }QTJAMBI_TRY_END" << '\n'
                      << "    return result;" << '\n'
                      << "}" << '\n' << '\n';
            for(const QString& pkg : m_typeSystemByPackage.keys(package)){
                if(pkg!="io.qt.internal"){
                    stream << INDENT << "extern \"C\" Q_DECL_EXPORT jobject JNICALL Java_"
                              << QString(pkg).replace("_", "_1").replace(".", "_") << "_QtJambi_1LibraryUtilities_internalAccess(JNIEnv *env, jclass cls){" << '\n'
                              << "    jobject result{0};" << '\n'
                              << "    QTJAMBI_TRY{" << '\n'
                              << "        result = MetaInfoAPI::internalAccess(env, cls);" << '\n'
                              << "    }QTJAMBI_CATCH(const JavaException& exn){" << '\n'
                              << "        exn.raiseInJava(env);" << '\n'
                              << "    }QTJAMBI_TRY_END" << '\n'
                              << "    return result;" << '\n'
                              << "}" << '\n' << '\n';
                }
            }
        }
    }

    for(QMap<QString, BufferedOutputStream *>::const_key_value_iterator iter = buffers.constKeyValueBegin(); iter!=buffers.constKeyValueEnd(); ++iter) {
        if (BufferedOutputStream *f = iter->second) {
            if (f->finish())
                ++m_num_generated_written;
            ++m_num_generated;
            delete f;
        }
    }
}

static void generateInitializer(QTextStream &s, const TypeSystemTypeEntry * typeSystemEntry, const QString& package, TS::Language language, CodeSnip::Position pos, Indentor indent) {
    if(typeSystemEntry){
        QStringList lines;
        for(const CodeSnip &snip : typeSystemEntry->snips(package)) {
            if (snip.position == pos && snip.language == language)
                lines << snip.code().split("\n");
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
            s << '\n';
        for(QString line : qAsConst(lines)) {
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
                s << indent;
            s << line << '\n';
        }
    }
}

bool MetaInfoGenerator::isSubTypeSystem(const QString& typeSystem) const{
    if(TypeSystemTypeEntry* entry = m_database->findTypeSystem(typeSystem))
        return entry->isSubTypeSystem();
    return false;
}

QList<const TypeSystemTypeEntry*> MetaInfoGenerator::generatedSubTypeSystems(const TypeSystemTypeEntry* typeSystem) const{
    QList<const TypeSystemTypeEntry*> result;
    if(typeSystem){
        for(const TypeSystemTypeEntry* subTypeSystem : typeSystem->subTypeSystems()){
            // the Java classes of a sub type system call its initializer
            if(m_packageGenerationPolicies.value(subTypeSystem->name(), 0x0) & GeneratedJavaClasses)
                result << subTypeSystem;
        }
    }
    return result;
}

/**
 * Writes the initializer class of a sub type system's native library (NativeLibrary)
 * into the package directory of the parent type system.
 * The initializer is a subclass of the package's QtJambi_LibraryUtilities:
 * class initialization initializes the parent package first (superclass) and then loads the native library.
 * The library loader takes the version information from the initializer's ModuleVersion annotation.
 * The Java classes of the sub type system call its initialize() in their static initializer.
 */
void MetaInfoGenerator::writeSubTypeSystemInitializer(const QString& directory, const QString& package, const TypeSystemTypeEntry* subTypeSystem){
    const TypeSystemTypeEntry* parentTypeSystem = subTypeSystem->parentTypeSystem();
    const QString className = subTypeSystem->javaInitializerClass();
    BufferedOutputStream s(QFileInfo(directory + "/" + className + ".java"));
    Indentor INDENT;
    s << INDENT << "package " << package << ";" << '\n' << '\n'
      << INDENT << "import io.qt.*;" << '\n'
      << INDENT << "import static io.qt.QtUtilities.*;" << '\n' << '\n'
      << INDENT << "/**" << '\n'
      << INDENT << " * @hidden" << '\n'
      << INDENT << " */" << '\n'
      << INDENT << "@ModuleVersion(major=QtJambi_LibraryUtilities.qtMajorVersion, minor=QtJambi_LibraryUtilities.qtMinorVersion, patch=QtJambi_LibraryUtilities.qtJambiPatch)" << '\n'
      << INDENT << "final class " << className << " extends QtJambi_LibraryUtilities {" << '\n' << '\n';
    {
        INDENTATION(INDENT);
        s << INDENT << "static{" << '\n';
        {
            INDENTATION(INDENT);
            s << INDENT << "try {" << '\n';
            {
                INDENTATION(INDENT);
                // packages required by the sub type system but not by its parent
                QSet<QString> initializedPackages{"io.qt.core", "io.qt.internal"};
                for(const TypeSystemTypeEntry* entry : subTypeSystem->requiredTypeSystems()){
                    const TypeSystemTypeEntry* ts = entry->packageTypeSystem();
                    if(ts==parentTypeSystem
                            || ts->module().isEmpty()
                            || (ts->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)==TypeEntry::GenerateNothing
                            || (parentTypeSystem && parentTypeSystem->requiredTypeSystems().contains(ts))
                            || initializedPackages.contains(ts->name()))
                        continue;
                    initializedPackages.insert(ts->name());
                    s << INDENT << "initializePackage(\"" << ts->name() << "\");" << '\n';
                }
                for(const Dependency& dep : subTypeSystem->requiredQtLibraries()){
                    if(dep.entry.isEmpty() || m_staticLibraries.contains(dep.entry))
                        continue;
                    QString append;
                    switch(dep.mode){
                    case Dependency::Supressed:
                        continue;
                    case Dependency::Mandatory:
                        append = dep.entry.startsWith("Qt") ? ", LibraryRequirementMode.Mandatory" : ", LibraryRequirementMode.Optional";
                        break;
                    case Dependency::Optional: append = ", LibraryRequirementMode.Optional"; break;
                    case Dependency::ProvideOnly: append = ", LibraryRequirementMode.ProvideOnly"; break;
                    }
                    for(const QString& pl : dep.platforms){
                        if(!pl.isEmpty())
                            append += ", \"" + pl + "\"";
                    }
                    if(dep.entry.startsWith("Qt")){
                        s << INDENT << "loadQtLibrary(\"" << dep.entry.mid(2) << "\"" << append << ");" << '\n';
                    }else{
                        s << INDENT << "loadUtilityLibrary(\"" << dep.entry << "\"" << append << ");" << '\n';
                    }
                }
                if(subTypeSystem->targetName().startsWith("QtJambi"))
                    s << INDENT << "loadQtJambiLibrary(\"" << subTypeSystem->targetName().mid(7) << "\");" << '\n';
                else
                    s << INDENT << "loadJambiLibrary(\"" << subTypeSystem->targetName() << "\");" << '\n';
            }
            s << INDENT << "} catch(Error t) {" << '\n'
              << INDENT << "    throw t;" << '\n'
              << INDENT << "} catch(Throwable t) {" << '\n'
              << INDENT << "    throw new ExceptionInInitializerError(t);" << '\n'
              << INDENT << "}" << '\n';
        }
        s << INDENT << "}" << '\n' << '\n'
          // hides QtJambi_LibraryUtilities.initialize(): calling it initializes this class
          << INDENT << "static void initialize() { };" << '\n' << '\n'
          << INDENT << "private " << className << "() throws InstantiationError { super(); }" << '\n';
    }
    s << INDENT << "}" << '\n' << '\n';
    if (s.finish())
        ++m_num_generated_written;
    ++m_num_generated;
}

void MetaInfoGenerator::writeLibraryInitializers() {
    // We need to generate a library initializer in Java for all packages
    // that have generated classes in Java, and in C++ for all packages
    // that have generated metainfo.
    QMap<QString,QSet<const TypeSystemTypeEntry*>> allTypeSystems;
    QHash<const TypeSystemTypeEntry*,QList<QString>> exports;
    QHash<const TypeSystemTypeEntry*,QList<QString>> requiredTypeSystems;
    // required modules whose types appear in the module's Java API
    QHash<const TypeSystemTypeEntry*,QSet<QString>> transitiveTypeSystems;
    // required modules declared with RequiredPackage.Static
    QHash<const TypeSystemTypeEntry*,QSet<QString>> staticTypeSystems;
    QHash<const TypeSystemTypeEntry*,QList<QString>> nativeLibs;
    for(auto iter = m_packageGenerationPolicies.constKeyValueBegin(); iter!=m_packageGenerationPolicies.constKeyValueEnd(); ++iter) {

        if (iter->second & GeneratedJavaClasses) {
            const QString& package = iter->first;
            // a sub type system is initialized by QtJambi_LibraryUtilities of its parent type system's package
            if(isSubTypeSystem(package))
                continue;
            TypeSystemTypeEntry * typeSystemEntry = static_cast<TypeSystemTypeEntry *>(m_database->findType(package));
            // the type system owning the package (typeSystemEntry might be replaced by the one of typeSystemByPackage)
            const TypeSystemTypeEntry * packageTypeSystem = typeSystemEntry && typeSystemEntry->isTypeSystem() ? typeSystemEntry : nullptr;
            QString subDir;
            QString typeSystemByPackage;
            if(typeSystemEntry)
                subDir = priGenerator->subDirectoryForPackage(typeSystemEntry->name(), package, PriGenerator::JavaDirectory);
            else if(!(typeSystemByPackage = m_typeSystemByPackage[package]).isEmpty())
                subDir = priGenerator->subDirectoryForPackage(typeSystemByPackage, package, PriGenerator::JavaDirectory);
            else
                continue;
            BufferedOutputStream s(QFileInfo(javaOutputDirectory() + "/" + subDir + "/QtJambi_LibraryUtilities.java"));

            Indentor INDENT;
            s << INDENT << "package " << package << ";" << '\n' << '\n';

            QSet<QString> imports;
            imports.insert("io.qt.*");
            s << "import io.qt.*;" << '\n';
            imports.insert("static io.qt.QtUtilities.*");
            s << "import static io.qt.QtUtilities.*;" << '\n';
            if(package=="io.qt.internal"){
                imports.insert("java.util.*");
                s << "import java.util.*;" << '\n';
                imports.insert("static java.util.Arrays.*");
                s << "import static java.util.Arrays.*;" << '\n';
                imports.insert("static java.util.Collections.*");
                s << "import static java.util.Collections.*;" << '\n';
            }

            if(typeSystemEntry){
                allTypeSystems[typeSystemEntry->module()].insert(typeSystemEntry);
                //allTypeSystems[typeSystemEntry->module().isEmpty() ? typeSystemEntry->qtLibrary() : typeSystemEntry->module()].insert(typeSystemEntry);
                if(typeSystemEntry->include().type==Include::TargetLangImport){
                    writeInclude(s, typeSystemEntry->include(), imports);
                }
                for(const Include& incl : typeSystemEntry->extraIncludes()){
                    if(incl.type==Include::TargetLangImport){
                        writeInclude(s, incl, imports);
                    }
                }
            }
            if(!imports.isEmpty()){
                s << '\n';
            }
            // the initializers of the sub type systems' native libraries are subclasses of QtJambi_LibraryUtilities
            const QList<const TypeSystemTypeEntry*> subTypeSystems = generatedSubTypeSystems(packageTypeSystem);
            s << INDENT << "/**" << '\n'
              << INDENT << " * @hidden" << '\n'
              << INDENT << " */" << '\n'
              << INDENT << "@ModuleVersion(major=QtJambi_LibraryUtilities.qtMajorVersion, minor=QtJambi_LibraryUtilities.qtMinorVersion, patch=QtJambi_LibraryUtilities.qtJambiPatch)" << '\n'
              << INDENT << (subTypeSystems.isEmpty() ? "final " : "") << "class QtJambi_LibraryUtilities {" << '\n' << '\n';
            {
                INDENTATION(INDENT);
                s << INDENT << "final static int qtMajorVersion = " << m_qtVersionMajor << ";" << '\n' << '\n'
                  << INDENT << "final static int qtMinorVersion = " << m_qtVersionMinor << ";" << '\n' << '\n'
                  << INDENT << "final static int qtJambiPatch = " << m_qtjambiVersionPatch << ";" << '\n';
                if(typeSystemEntry){
                    generateInitializer(s, typeSystemEntry, {}, TS::PackageInitializer, CodeSnip::Beginning, INDENT);
                    s << '\n' << INDENT << "final static InternalAccess internal;" << '\n'
                      << '\n' << INDENT << "static{" << '\n';
                    {
                        INDENTATION(INDENT);
                        s << INDENT << "try {" << '\n';
                        {
                            INDENTATION(INDENT);
                            QString typeSystemID = typeSystemEntry->module();
                            if(typeSystemID.isEmpty())
                                typeSystemID = typeSystemEntry->qtLibrary();
                            if(!typeSystemID.isEmpty() && (!exports.contains(typeSystemEntry) || !exports[typeSystemEntry].contains(package)))
                                exports[typeSystemEntry] << package;
                            if(!typeSystemID.isEmpty() && !typeSystemEntry->qtLibrary().isEmpty() && (!nativeLibs.contains(typeSystemEntry) || !nativeLibs[typeSystemEntry].contains(typeSystemEntry->qtLibrary())))
                                nativeLibs[typeSystemEntry] << typeSystemEntry->qtLibrary();
                            if(typeSystemID!="qtjambi")
                                requiredTypeSystems[typeSystemEntry] << "qtjambi";

                            QSet<QString> alreadyInitializedPackages;

                            struct Analyzer{
                                static void analyzeRequiredQtLibraries(TypeDatabase* typeDatabase, QSet<QString>& alreadyInitializedPackages,
                                    QMap<QString,QStringList>& expandedQtLibraries, QList<Dependency>& requiredQtLibraries,
                                    bool &needGuiImport, bool &needWidgetsImport,
                                    const TypeSystemTypeEntry* ts, Dependency::Mode mode = Dependency::Mandatory, const QStringList& platforms = {}, bool isRoot = false){
                                    if(ts && !alreadyInitializedPackages.contains(ts->name())){
                                        alreadyInitializedPackages.insert(ts->name());
                                        // dependencies of io.qt.gui/io.qt.widgets are loaded by initializePackage(...), but not for the package itself
                                        if(!isRoot && ts->name()=="io.qt.gui"){
                                            needGuiImport = true;
                                        }else if(!isRoot && ts->name()=="io.qt.widgets"){
                                            needWidgetsImport = true;
                                        }else{
                                            for(const TypeSystemTypeEntry* entry : ts->requiredTypeSystems()){
                                                analyzeRequiredQtLibraries(typeDatabase, alreadyInitializedPackages,
                                                                           expandedQtLibraries, requiredQtLibraries,
                                                                           needGuiImport,
                                                                           needWidgetsImport, entry, mode, platforms);
                                            }
                                            for(const Dependency& dep : ts->requiredQtLibraries()){
                                                if(dep.mode==Dependency::Supressed)
                                                    continue;
                                                if(!platforms.isEmpty() && !dep.platforms.isEmpty()){
                                                    if(!QSet<QString>(platforms.begin(), platforms.end()).intersects(QSet<QString>(dep.platforms.begin(), dep.platforms.end()))){
                                                        continue;
                                                    }
                                                }
                                                Dependency::Mode newMode;
                                                if(mode==Dependency::ProvideOnly){
                                                    newMode = Dependency::ProvideOnly;
                                                }else if(dep.mode==Dependency::Mandatory && mode==Dependency::Mandatory){
                                                    newMode = Dependency::Mandatory;
                                                }else{
                                                    newMode = dep.mode;
                                                }
                                                QStringList _platforms;
                                                _platforms << platforms << dep.platforms;
                                                if(!_platforms.isEmpty())
                                                    _platforms.removeDuplicates();
                                                QSet<QString> _alreadyInitializedPackages = alreadyInitializedPackages;
                                                analyzeRequiredQtLibraries(typeDatabase, _alreadyInitializedPackages,
                                                                           expandedQtLibraries, requiredQtLibraries,
                                                                           needGuiImport, needWidgetsImport,
                                                                           dep.entry, newMode, _platforms);
                                            }
                                            if(mode==Dependency::ProvideOnly){
                                                if(!expandedQtLibraries.contains(ts->qtLibrary())){
                                                    expandedQtLibraries[ts->qtLibrary()] = platforms;
                                                }else{
                                                    QStringList& _platforms = expandedQtLibraries[ts->qtLibrary()];
                                                    if(!_platforms.isEmpty()){
                                                        if(platforms.isEmpty()){
                                                            _platforms.clear();
                                                        }else{
                                                            _platforms << platforms;
                                                            _platforms.removeDuplicates();
                                                        }
                                                    }
                                                }
                                            }else{
                                                bool found = false;
                                                for(Dependency& dep : requiredQtLibraries){
                                                    if(dep.entry==ts->qtLibrary()){
                                                        if(mode==Dependency::Mandatory){
                                                            dep.mode = Dependency::Mandatory;
                                                        }
                                                        if(!dep.platforms.isEmpty()){
                                                            if(platforms.isEmpty())
                                                                dep.platforms.clear();
                                                            else{
                                                                QStringList _platforms;
                                                                _platforms << platforms << dep.platforms;
                                                                if(!_platforms.isEmpty())
                                                                    _platforms.removeDuplicates();
                                                                dep.platforms = _platforms;
                                                            }
                                                        }
                                                        found = true;
                                                        break;
                                                    }
                                                }
                                                if(!found)
                                                    requiredQtLibraries.append(Dependency(QString(ts->qtLibrary()), mode, QStringList(platforms)));
                                            }
                                        }
                                    }
                                }

                                static void analyzeRequiredQtLibraries(TypeDatabase* typeDatabase,
                                                                       QSet<QString>& alreadyInitializedPackages, QMap<QString,QStringList>& expandedQtLibraries,
                                                                       QList<Dependency>& requiredQtLibraries,
                                                                       bool &needGuiImport,
                                                                       bool &needWidgetsImport,
                                                                       const QString& lib, Dependency::Mode mode,
                                                                       const QStringList& platforms = {}){
                                    if(TypeSystemTypeEntry* ts = typeDatabase->typeSystemsByQtLibrary()[lib]){
                                        if(ts && !alreadyInitializedPackages.contains(ts->name())){
                                            alreadyInitializedPackages.insert(ts->name());
                                            if(ts->name()=="io.qt.gui"){
                                                needGuiImport = true;
                                            }else if(ts->name()=="io.qt.widgets"){
                                                needWidgetsImport = true;
                                            }else{
                                                for(const TypeSystemTypeEntry* entry : ts->requiredTypeSystems()){
                                                    analyzeRequiredQtLibraries(typeDatabase, alreadyInitializedPackages,
                                                                               expandedQtLibraries, requiredQtLibraries,
                                                                               needGuiImport, needWidgetsImport,
                                                                               entry, mode, platforms);
                                                }
                                                for(const Dependency& dep : ts->requiredQtLibraries()){
                                                    if(dep.mode==Dependency::Supressed)
                                                        continue;
                                                    if(!platforms.isEmpty() && !dep.platforms.isEmpty()){
                                                        if(!QSet<QString>(platforms.begin(), platforms.end()).intersects(QSet<QString>(dep.platforms.begin(), dep.platforms.end()))){
                                                            continue;
                                                        }
                                                    }
                                                    Dependency::Mode newMode;
                                                    if(mode==Dependency::ProvideOnly){
                                                        newMode = Dependency::ProvideOnly;
                                                    }else if(dep.mode==Dependency::Mandatory && mode==Dependency::Mandatory){
                                                        newMode = Dependency::Mandatory;
                                                    }else{
                                                        newMode = dep.mode;
                                                    }
                                                    QStringList _platforms;
                                                    _platforms << platforms << dep.platforms;
                                                    if(!_platforms.isEmpty())
                                                        _platforms.removeDuplicates();
                                                    QSet<QString> _alreadyInitializedPackages = alreadyInitializedPackages;
                                                    analyzeRequiredQtLibraries(typeDatabase,
                                                                               _alreadyInitializedPackages, expandedQtLibraries,
                                                                               requiredQtLibraries,
                                                                               needGuiImport, needWidgetsImport,
                                                                               dep.entry, newMode, _platforms);
                                                }
                                                if(mode==Dependency::ProvideOnly){
                                                    if(!expandedQtLibraries.contains(ts->qtLibrary())){
                                                        expandedQtLibraries[ts->qtLibrary()] = platforms;
                                                    }else{
                                                        QStringList& _platforms = expandedQtLibraries[ts->qtLibrary()];
                                                        if(!_platforms.isEmpty()){
                                                            if(platforms.isEmpty()){
                                                                _platforms.clear();
                                                            }else{
                                                                _platforms << platforms;
                                                                _platforms.removeDuplicates();
                                                            }
                                                        }
                                                    }
                                                }else{
                                                    bool found = false;
                                                    for(Dependency& dep : requiredQtLibraries){
                                                        if(dep.entry==ts->qtLibrary()){
                                                            if(mode==Dependency::Mandatory){
                                                                dep.mode = Dependency::Mandatory;
                                                            }
                                                            if(!dep.platforms.isEmpty()){
                                                                if(platforms.isEmpty())
                                                                    dep.platforms.clear();
                                                                else{
                                                                    QStringList _platforms;
                                                                    _platforms << platforms << dep.platforms;
                                                                    if(!_platforms.isEmpty())
                                                                        _platforms.removeDuplicates();
                                                                    dep.platforms = _platforms;
                                                                }
                                                            }
                                                            found = true;
                                                            break;
                                                        }
                                                    }
                                                    if(!found)
                                                        requiredQtLibraries.append(Dependency(QString(ts->qtLibrary()), mode, QStringList(platforms)));
                                                }
                                            }
                                        }
                                    }else if(mode==Dependency::ProvideOnly){
                                        if(!expandedQtLibraries.contains(lib)){
                                            expandedQtLibraries[lib] = platforms;
                                        }else{
                                            QStringList& _platforms = expandedQtLibraries[lib];
                                            if(!_platforms.isEmpty()){
                                                if(platforms.isEmpty()){
                                                    _platforms.clear();
                                                }else{
                                                    _platforms << platforms;
                                                    _platforms.removeDuplicates();
                                                }
                                            }
                                        }
                                    }else{
                                        bool found = false;
                                        for(Dependency& dep : requiredQtLibraries){
                                            if(dep.entry==lib){
                                                if(mode==Dependency::Mandatory){
                                                    dep.mode = Dependency::Mandatory;
                                                }
                                                if(!dep.platforms.isEmpty()){
                                                    if(platforms.isEmpty())
                                                        dep.platforms.clear();
                                                    else{
                                                        QStringList _platforms;
                                                        _platforms << platforms << dep.platforms;
                                                        if(!_platforms.isEmpty())
                                                            _platforms.removeDuplicates();
                                                        dep.platforms = _platforms;
                                                    }
                                                }
                                                found = true;
                                                break;
                                            }
                                        }
                                        if(!found)
                                            requiredQtLibraries.append(Dependency(QString(lib), Dependency::Mandatory, QStringList(platforms)));
                                    }
                                }
                            };

                            bool needGuiImport = false;
                            bool needWidgetsImport = false;
                            for(const TypeSystemTypeEntry* entry : typeSystemEntry->requiredTypeSystems()){
                                if(!entry || alreadyInitializedPackages.contains(entry->name()))
                                    continue;
                                alreadyInitializedPackages.insert(entry->name());
                                if(entry->name()=="io.qt.gui"){
                                    needGuiImport = true;
                                }else if(entry->name()=="io.qt.widgets"){
                                    needWidgetsImport = true;
                                }else{
                                    if(!entry->module().isEmpty()){
                                        requiredTypeSystems[typeSystemEntry] << entry->module();
                                        if(typeSystemEntry->isStaticTypeSystem(entry))
                                            staticTypeSystems[typeSystemEntry] << entry->module();
                                        else if(typeSystemEntry->isApiTypeSystem(entry))
                                            transitiveTypeSystems[typeSystemEntry] << entry->module();
                                    }
                                }
                            }
                            alreadyInitializedPackages.clear();
                            requiredTypeSystems[typeSystemEntry].removeAll(typeSystemEntry->module());
                            // modules only required by the sub type systems (NativeLibrary): requires static,
                            // unless they are required by the type system itself
                            for(const TypeSystemTypeEntry* entry : typeSystemEntry->staticTypeSystems()){
                                if(!entry || entry->module().isEmpty() || entry->module()=="qtjambi" || entry->module()==typeSystemEntry->module())
                                    continue;
                                if(!requiredTypeSystems[typeSystemEntry].contains(entry->module())){
                                    requiredTypeSystems[typeSystemEntry] << entry->module();
                                    staticTypeSystems[typeSystemEntry] << entry->module();
                                }
                            }
                            QList<Dependency> requiredQtLibraries;
                            QMap<QString,QStringList> expandedQtLibraries;
                            Analyzer::analyzeRequiredQtLibraries(m_database, alreadyInitializedPackages,
                                                                 expandedQtLibraries, requiredQtLibraries,
                                                                 needGuiImport, needWidgetsImport,
                                                                 typeSystemEntry, Dependency::Mandatory, {}, true);
                            expandedQtLibraries.take(typeSystemEntry->qtLibrary());
                            expandedQtLibraries.take("QtCore");
                            expandedQtLibraries.take("QtUiPlugin");
                            expandedQtLibraries.take("QtQmlIntegration");

                            generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::Beginning, INDENT);
                            if(package=="io.qt.core"){
                                s << INDENT << "initializePackage(\"io.qt.internal\");" << '\n';
                            }else if(needWidgetsImport){
                                if(package=="io.qt.widgets")
                                    s << INDENT << "initializePackage(\"io.qt.gui\");" << '\n';
                                else
                                    s << INDENT << "initializePackage(\"io.qt.widgets\");" << '\n';
                            }else if(needGuiImport){
                                if(package=="io.qt.gui")
                                    s << INDENT << "initializePackage(\"io.qt.core\");" << '\n';
                                else
                                    s << INDENT << "initializePackage(\"io.qt.gui\");" << '\n';
                            }else{
                                s << INDENT << "initializePackage(\"io.qt.core\");" << '\n';
                            }
                            generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::Position1, INDENT);

                            generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::Position2, INDENT);

                            for(const QString& key : expandedQtLibraries.keys()){
                                if(key.startsWith("Qt")){
                                    s << INDENT << "loadQtLibrary(\"" << key.mid(2);
                                }else{
                                    s << INDENT << "loadUtilityLibrary(\"" << key;
                                }
                                s << "\", LibraryRequirementMode.ProvideOnly";
                                for(const QString& pl : expandedQtLibraries[key]){
                                    if(!pl.isEmpty()){
                                        s << ", \"" << pl << "\"";
                                    }
                                }
                                s << ");" << '\n';
                            }

                            QSet<QString> loaded{"QtCore", typeSystemEntry->qtLibrary(), "QtUiPlugin", "QtQmlIntegration"};
                            for(const Dependency& dep : qAsConst(requiredQtLibraries)){
                                if(loaded.contains(dep.entry) || m_staticLibraries.contains(dep.entry))
                                    continue;
                                QString append;
                                switch(dep.mode){
                                case Dependency::Supressed:
                                    continue;
                                case Dependency::Mandatory:
                                    if(dep.entry.startsWith("Qt")){
                                        append = ", LibraryRequirementMode.Mandatory";
                                    }else{
                                        append = ", LibraryRequirementMode.Optional";
                                    }
                                    break;
                                case Dependency::Optional: append = ", LibraryRequirementMode.Optional"; break;
                                case Dependency::ProvideOnly: append = ", LibraryRequirementMode.ProvideOnly"; break;
                                }
                                bool isPlatformDependent = false;
                                for(const QString& pl : dep.platforms){
                                    if(!pl.isEmpty()){
                                        isPlatformDependent = true;
                                        append += ", \"" + pl + "\"";
                                    }
                                }
                                if(!isPlatformDependent && dep.mode==Dependency::Mandatory){
                                    loaded.insert(dep.entry);
                                }
                                if(dep.entry.startsWith("Qt")){
                                    s << INDENT << "loadQtLibrary(\"" << dep.entry.mid(2) << "\"" << append << ");" << '\n';
                                }else{
                                    s << INDENT << "loadUtilityLibrary(\"" << dep.entry << "\"" << append << ");" << '\n';
                                }
                            }
                            generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::Position3, INDENT);
                            if(!typeSystemEntry->qtLibrary().isEmpty()
                                    && typeSystemEntry->qtLibrary()!="QtCore"
                                    && !m_staticLibraries.contains(typeSystemEntry->qtLibrary())){
                                if(typeSystemEntry->qtLibrary().startsWith("Qt")){
                                    s << INDENT << "loadQtLibrary(\"" << typeSystemEntry->qtLibrary().mid(2) << "\", LibraryRequirementMode.Mandatory);" << '\n';
                                }else{
                                    s << INDENT << "loadUtilityLibrary(\"" << typeSystemEntry->qtLibrary() << "\", LibraryRequirementMode.Mandatory);" << '\n';
                                }
                            }
                            generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::Position4, INDENT);
                            if(typeSystemEntry->qtLibrary().startsWith("Qt")){
                                QString libName = typeSystemEntry->qtLibrary();
                                s << INDENT << "loadQtJambiLibrary(\"" << libName.mid(2) << "\");" << '\n';
                            }else if(!typeSystemEntry->targetName().isEmpty()){
                                if(typeSystemEntry->targetName().startsWith("QtJambi"))
                                    s << INDENT << "loadQtJambiLibrary(\"" << typeSystemEntry->targetName().mid(7) << "\");" << '\n';
                                else
                                    s << INDENT << "loadJambiLibrary(\"" << typeSystemEntry->targetName() << "\");" << '\n';
                            }else{
                                s << INDENT << "loadJambiLibrary(\"" << QString(package).replace(".", "_") << "\");" << '\n';
                            }
                            generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position5, INDENT);
                        }
                        s << INDENT << "} catch(Error t) {" << '\n'
                          << INDENT << "    throw t;" << '\n'
                          << INDENT << "} catch(Throwable t) {" << '\n'
                          << INDENT << "    throw new ExceptionInInitializerError(t);" << '\n'
                          << INDENT << "}" << '\n';
                        if(package!="io.qt.internal")
                            s << INDENT << "internal = internalAccess();" << '\n';
                        generateInitializer(s, typeSystemEntry, {}, TS::TargetLangCode, CodeSnip::End, INDENT);
                    }
                    s << INDENT << "}" << '\n';
                    generateInitializer(s, typeSystemEntry, {}, TS::PackageInitializer, CodeSnip::End, INDENT);
                }else{
                    if((typeSystemEntry = static_cast<TypeSystemTypeEntry *>(m_database->findType(typeSystemByPackage)))){
                        QString typeSystemID = typeSystemEntry->module();
                        if(typeSystemID.isEmpty())
                            typeSystemID = typeSystemEntry->qtLibrary();
                        if(!typeSystemID.isEmpty()
                                && (!exports.contains(typeSystemEntry) || !exports[typeSystemEntry].contains(package))
                                && package!="io.qt.internal")
                            exports[typeSystemEntry] << package;
                        if(!typeSystemID.isEmpty() && !typeSystemEntry->qtLibrary().isEmpty() && (!nativeLibs.contains(typeSystemEntry) || !nativeLibs[typeSystemEntry].contains(typeSystemEntry->qtLibrary())))
                            nativeLibs[typeSystemEntry] << typeSystemEntry->qtLibrary();

                        if(package=="io.qt.internal"){
                            s << '\n'
                              << INDENT << "final static Map<String,List<Dependency>> dependencies;" << '\n' << '\n';
                        }else{
                            s << INDENT << "final static InternalAccess internal;" << '\n' << '\n';
                        }

                        generateInitializer(s, typeSystemEntry, package, TS::PackageInitializer, CodeSnip::Beginning, INDENT);
                        s << '\n' << INDENT << "static{" << '\n';
                        {
                            INDENTATION(INDENT);
                            generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Beginning, INDENT);
                            if(package=="io.qt.internal"){
                                s << INDENT << "Map<String,List<Dependency>> _dependencies = new TreeMap<>();" << '\n';
                                const QList<TypeSystemTypeEntry*> typeSystems = m_database->typeSystems();
                                for(TypeSystemTypeEntry* ts : typeSystems){
                                    if((ts->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)!=TypeEntry::GenerateNothing
                                        && !ts->qtLibrary().isEmpty()
                                        && !m_staticLibraries.contains(ts->qtLibrary())){
                                        QString dependencyString;
                                        QSet<QString> deps{"QtCore"};
                                        {
                                            QTextStream s(&dependencyString);
                                            s << INDENT << "_dependencies.put(\"" << ts->qtLibrary() << "\", unmodifiableList(asList(";
                                            bool isFirst = true;
                                            for(const TypeSystemTypeEntry* entry : ts->requiredTypeSystems()){
                                                if(entry->qtLibrary().isEmpty() || deps.contains(entry->qtLibrary()))
                                                    continue;
                                                deps.insert(entry->qtLibrary());
                                                s << '\n' << INDENT << "                                  ";
                                                if(!isFirst){
                                                    s << ",";
                                                }else{
                                                    s << " ";
                                                    isFirst = false;
                                                }
                                                s << "new Dependency(\"" << entry->qtLibrary() << "\")";
                                            }
                                            for(const Dependency& dep : ts->requiredQtLibraries()){
                                                if(dep.mode==Dependency::Supressed || dep.entry.isEmpty() || deps.contains(dep.entry))
                                                    continue;
                                                deps.insert(dep.entry);
                                                s << '\n' << INDENT << "                                  ";
                                                if(!isFirst){
                                                    s << ",";
                                                }else{
                                                    s << " ";
                                                    isFirst = false;
                                                }
                                                QString append;
                                                switch(dep.mode){
                                                case Dependency::Mandatory: append = ", LibraryRequirementMode.Mandatory"; break;
                                                case Dependency::Optional: append = ", LibraryRequirementMode.Optional"; break;
                                                case Dependency::ProvideOnly: append = ", LibraryRequirementMode.ProvideOnly"; break;
                                                default: break;
                                                }
                                                for(const QString& pl : dep.platforms){
                                                    if(!pl.isEmpty())
                                                        append += ", \"" + pl + "\"";
                                                }
                                                s << "new Dependency(\"" << dep.entry << "\"" << append << ")";
                                            }
                                            s << ")));" << '\n';
                                        }
                                        if(deps.size()>1)
                                            s << dependencyString;
                                    }
                                }
                                s << '\n' << INDENT << "dependencies = unmodifiableMap(_dependencies);" << '\n';
                            }
                            generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position1, INDENT);
                            s << INDENT << "try {" << '\n';
                            {
                                INDENTATION(INDENT);
                                generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position2, INDENT);
                                if(package!="io.qt.internal")
                                    s << INDENT << "initializePackage(\"" << typeSystemByPackage << "\");" << '\n';
                                generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position3, INDENT);
                            }
                            s << INDENT << "} catch(Error t) {" << '\n';
                            {
                                INDENTATION(INDENT);
                                generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position4, INDENT);
                                s << INDENT << "throw t;" << '\n';
                            }
                            s << INDENT << "} catch(Throwable t) {" << '\n';
                            {
                                INDENTATION(INDENT);
                                generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position4, INDENT);
                                s << INDENT << "throw new ExceptionInInitializerError(t);" << '\n';
                            }
                            s << INDENT << "}" << '\n';
                        }
                        if(package!="io.qt.internal")
                            s << INDENT << "    internal = internalAccess();" << '\n';
                        generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::Position5, INDENT);
                        s << INDENT << "}" << '\n';
                        generateInitializer(s, typeSystemEntry, package, TS::TargetLangCode, CodeSnip::End, INDENT);
                        generateInitializer(s, typeSystemEntry, {}, TS::PackageInitializer, CodeSnip::End, INDENT);
                    }else if(package!="io.qt.internal"){
                        s << INDENT << "static final InternalAccess internal;" << '\n' << '\n'
                          << INDENT << "static{" << '\n'
                          << INDENT << "    initializePackage(\"" << typeSystemByPackage << "\");" << '\n'
                          << INDENT << "    internal = internalAccess();" << '\n'
                          << INDENT << "}" << '\n';
                    }
                }
                if(package!="io.qt.internal"){
                    s << INDENT << "private static native InternalAccess internalAccess();" << '\n' << '\n';
                }
                s << INDENT << "static void initialize() { };" << '\n' << '\n'
                  << INDENT << (subTypeSystems.isEmpty() ? "private " : "") << "QtJambi_LibraryUtilities() throws InstantiationError { throw new InstantiationError(\"Cannot instantiate QtJambi_LibraryUtilities.\"); }" << '\n';
            }
            s << INDENT << "}" << '\n' << '\n';

            if (s.finish())
                ++m_num_generated_written;
            ++m_num_generated;

            for(const TypeSystemTypeEntry* subTypeSystem : subTypeSystems){
                writeSubTypeSystemInitializer(javaOutputDirectory() + "/" + subDir, package, subTypeSystem);
            }
        }
    }

    // The module files are written once, after all packages have been collected.
    const TypeSystemTypeEntry* baseTypeSystem = m_database->typeSystemsByQtLibrary()["QtCore"];
    if(baseTypeSystem && nativeLibs.contains(baseTypeSystem) && !nativeLibs[baseTypeSystem].contains("QtJambi")){
        nativeLibs[baseTypeSystem].insert(0, "QtJambi");
    }

    bool hasModules = false;
    for(const QString& moduleName : allTypeSystems.keys()){
        if(!moduleName.isEmpty() && !allTypeSystems[moduleName].isEmpty()){
            hasModules = true;
            QStringList dependentModules;
            QStringList bundledLibraries;
            QString description;
            QStringList moduleExcludes;
            BufferedOutputStream stream(QFileInfo(javaOutputDirectory() + "/" + moduleName + "/module-info.java"));
            QList<const TypeSystemTypeEntry*> sortedTypeSystems;
            for(const TypeSystemTypeEntry* typeSystem : qAsConst(allTypeSystems[moduleName]))
                sortedTypeSystems << typeSystem;
            std::sort(sortedTypeSystems.begin(), sortedTypeSystems.end(), [](const TypeSystemTypeEntry*a, const TypeSystemTypeEntry*b)->bool{return a->name()<b->name();});
            QString comment;
            QTextStream sc(&comment);
            bool isDeprecated = false;
            for(const TypeSystemTypeEntry* typeSystem : qAsConst(sortedTypeSystems)){
                for(const QString& forwardDeclaration : typeSystem->forwardDeclarations()){
                    auto idx = forwardDeclaration.lastIndexOf('/');
                    QString pkg;
                    if(idx > 0){
                        pkg = forwardDeclaration.mid(0, idx);
                    }
                    moduleExcludes << forwardDeclaration+".java";
                    moduleExcludes << forwardDeclaration+".class";
                    moduleExcludes << pkg;
                }
                if(sortedTypeSystems.size()==1){
                    if(!typeSystem->brief().isEmpty())
                        sc << "<p>" << typeSystem->brief() << "</p>" << '\n';
                    else if(!typeSystem->description().isEmpty())
                        sc << "<p>" << typeSystem->description() << "</p>" << '\n';
                    if(!typeSystem->since().isEmpty())
                        sc << "<p>This module is available since Qt " << typeSystem->since() << ".</p>" << '\n';
                    if(!typeSystem->href().isEmpty())
                        sc << "@see <a href=\"" << m_docsUrl << typeSystem->href() << "\">" << typeSystem->docName() << "</a>" << '\n';
                    isDeprecated = typeSystem->deprecated() || typeSystem->isDeclDeprecated();
                }else{
                    if(!typeSystem->description().isEmpty())
                        sc << typeSystem->description() << '\n';
                }
                if(!typeSystem->noPackageInfo()){
                    BufferedOutputStream pi(QFileInfo(javaOutputDirectory() + "/" + moduleName + "/" + QString(typeSystem->name()).replace('.', '/') + "/package-info.java"));
                    pi << "/**" << '\n';
                    if(!typeSystem->brief().isEmpty())
                        pi << " * <p>" << typeSystem->brief() << "</p>" << '\n';
                    else if(!typeSystem->description().isEmpty())
                        pi << " * <p>" << typeSystem->description() << "</p>" << '\n';
                    if(!typeSystem->since().isEmpty())
                        pi << " * <p>This package is available since Qt " << typeSystem->since() << ".</p>" << '\n';
                    if(!typeSystem->href().isEmpty())
                        pi << " * @see <a href=\"" << m_docsUrl << typeSystem->href() << "\">" << typeSystem->docName() << "</a>" << '\n';
                    pi << " */" << '\n';
                    if(isDeprecated)
                        pi << "@Deprecated" << '\n';
                    pi << "package " << typeSystem->name() << ";" << '\n';
                }
            }
            if(!comment.isEmpty()){
                stream << "/**" << '\n';
                for(const QString& line : comment.trimmed().split("\n")){
                    stream << " * " << line.trimmed() << '\n';
                }
                stream << " */" << '\n';
            }
            Indentor INDENT;
            for(const TypeSystemTypeEntry* typeSystem : qAsConst(sortedTypeSystems)){
                generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::Position1, INDENT);
            }
            if(isDeprecated)
                stream << "@Deprecated" << '\n';
            stream << "module " << moduleName << " {" << '\n';
            {
                INDENTATION(INDENT);
                for(const TypeSystemTypeEntry* typeSystem : qAsConst(sortedTypeSystems)){
                    generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::Beginning, INDENT);
                }
                stream << "    requires java.base;" << '\n';
                QStringList myExports;
                for(const TypeSystemTypeEntry* typeSystem : qAsConst(sortedTypeSystems)){
                    QList<QString>& entries = requiredTypeSystems[typeSystem];
                    entries.removeDuplicates();
                    const QSet<QString> transitiveEntries = transitiveTypeSystems.value(typeSystem);
                    const QSet<QString> staticEntries = staticTypeSystems.value(typeSystem);
                    generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::Position2, INDENT);
                    for(const QString& e : qAsConst(entries)){
                        // qtjambi and the modules of the Java API are readable by the users of this module,
                        // static modules are only resolved at runtime when required elsewhere
                        if(e!="qtjambi" && staticEntries.contains(e))
                            stream << "    requires static " << e << ";" << '\n';
                        else if(e=="qtjambi" || transitiveEntries.contains(e))
                            stream << "    requires transitive " << e << ";" << '\n';
                        else
                            stream << "    requires " << e << ";" << '\n';
                        dependentModules << e;
                    }
                    generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::Position3, INDENT);
                    generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::End, INDENT);
                    if(!typeSystem->isNoExports())
                        myExports << exports[typeSystem];
                }
                std::sort(myExports.begin(), myExports.end());
                for(const QString& e : qAsConst(myExports))
                    stream << "    exports " << e << ";" << '\n';
            }
            stream << "}" << '\n';
            for(const TypeSystemTypeEntry* typeSystem : qAsConst(sortedTypeSystems)){
                generateInitializer(stream, typeSystem, {}, TS::ModuleInfo, CodeSnip::Position4, INDENT);
                if(!nativeLibs[typeSystem].isEmpty()){
                    QSet<QString> libraries;
                    for(const QString& e : qAsConst(nativeLibs[typeSystem])){
                        if(e.isEmpty() || libraries.contains(e))
                            continue;
                        libraries << e;
                        if(e.startsWith("QtJambi"))
                            bundledLibraries << e;
                        else if(!e.startsWith("Qt"))
                            bundledLibraries << "QtJambi" + e;
                        else
                            bundledLibraries << "QtJambi" + e.mid(2);
                    }
                }
                if(!typeSystem->targetName().isEmpty()){
                    bundledLibraries << typeSystem->targetName();
                    bundledLibraries.removeDuplicates();
                }
                // the native libraries of the sub type systems are part of the module's native bundle
                for(const TypeSystemTypeEntry* subTypeSystem : generatedSubTypeSystems(typeSystem)){
                    if(!subTypeSystem->targetName().isEmpty() && !bundledLibraries.contains(subTypeSystem->targetName()))
                        bundledLibraries << subTypeSystem->targetName();
                }
            }
            QSettings settings(javaOutputDirectory() + "/" + moduleName + "/build.properties", QSettings::IniFormat);
            settings.clear();
            settings.setValue("qtjambi.module.description", description);
            if(!dependentModules.isEmpty())
                settings.setValue("qtjambi.required.modules", dependentModules);
            else
                settings.setValue("qtjambi.required.modules", "");
            if(!bundledLibraries.isEmpty())
                settings.setValue("qtjambi.bundle.libraries", bundledLibraries);
            else
                settings.setValue("qtjambi.bundle.libraries", "");
            if(!moduleExcludes.isEmpty())
                settings.setValue("qtjambi.jar.excludes", moduleExcludes);
            else
                settings.setValue("qtjambi.jar.excludes", "");

        }
    }

    // The library headers do not depend on the module, they are written once as well.
    if(hasModules){
        const QList<TypeSystemTypeEntry*> typeSystems = m_database->typeSystems();
        for(TypeSystemTypeEntry* ts : typeSystems){
            if(ts
                && (ts->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)!=TypeEntry::GenerateForSubclass
                && (ts->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)!=TypeEntry::GenerateNothing){
                QString qtJambiLibrary;
                if(ts->qtLibrary().isEmpty()){
                    qtJambiLibrary = ts->targetName();
                }else{
                    qtJambiLibrary = ts->qtLibrary();
                    if(qtJambiLibrary.startsWith("Qt") && !qtJambiLibrary.startsWith("QtJambi")){
                        qtJambiLibrary = "QtJambi" + qtJambiLibrary.mid(2);
                    }
                }
                if(!qtJambiLibrary.isEmpty()){
                    {
                        BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/" + qtJambiLibrary + "/" + qtJambiLibrary + "Depends"));
                        stream << "/* This file was generated by QtJambiGenerator. */" << '\n'
                               << "#ifdef __cplusplus" << '\n';
                        QSet<QString> deps;
                        for(const TypeSystemTypeEntry* entry : ts->requiredTypeSystems()){
                            if(entry->qtLibrary().isEmpty() || deps.contains(entry->qtLibrary()))
                                continue;
                            deps.insert(entry->qtLibrary());
                            stream << "#include <" << entry->qtLibrary() << "/" << entry->qtLibrary() << ">" << '\n';
                        }
                        for(const QString& lib : qAsConst(nativeLibs[ts])){
                            if(lib.isEmpty() || deps.contains(lib))
                                continue;
                            deps.insert(lib);
                            stream << "#include <" << lib << "/" << lib << ">" << '\n';
                        }
                        stream << "#include <QtJambi/QtJambi>" << '\n'
                               << "#endif" << '\n';
                    }
                    {
                        BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/" + qtJambiLibrary + "/" + qtJambiLibrary + "Version"));
                        stream << "#include \"version.h\"" << '\n';
                    }
                    {
                        priGenerator->addHeader(qtJambiLibrary + "/generated.pri", "version.h");
                        BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/" + qtJambiLibrary + "/version.h"));
                        uint v = ((0x0FF & m_qtVersionMajor) << 16) | ((0x0FF & m_qtVersionMinor) << 8) | (0x0FF & m_qtjambiVersionPatch);
                        QString version = QString::number(v, 16);
                        while(version.length()<6)
                            version.prepend('0');
                        stream << "/* This file was generated by QtJambiGenerator. */" << '\n'
                               << "#ifndef " << qtJambiLibrary.toUpper() << "_VERSION_H" << '\n'
                               << "#define " << qtJambiLibrary.toUpper() << "_VERSION_H" << '\n'
                               << '\n'
                               << "#define " << qtJambiLibrary.toUpper() << "_VERSION_STR \"" << QVersionNumber(m_qtVersionMajor, m_qtVersionMinor, m_qtjambiVersionPatch).toString() << "\"" << '\n'
                               << '\n'
                               << "#define " << qtJambiLibrary.toUpper() << "_VERSION 0x" << version << '\n'
                               << '\n'
                               << "#endif // " << qtJambiLibrary.toUpper() << "_VERSION_H" << '\n';
                    }
                    {
                        BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/" + qtJambiLibrary + "/" + qtJambiLibrary));
                        stream << "/* This file was generated by QtJambiGenerator. */" << '\n'
                               << "#ifndef " << qtJambiLibrary.toUpper() << "_MODULE_H" << '\n'
                               << "#define " << qtJambiLibrary.toUpper() << "_MODULE_H" << '\n'
                               << '\n'
                               << "#include \"version.h\"" << '\n';
                        for(const QString& directory : m_includeDirectories){
                            QDir dir(directory);
                            if(dir.exists(qtJambiLibrary) && dir.cd(qtJambiLibrary)){
                                for(const QString& entry : dir.entryList(QDir::Files)){
                                    if(entry.endsWith(".h") && !entry.endsWith("_p.h") && !entry.endsWith("_shell.h")){
                                        stream << "#include \"" << entry << "\"" << '\n';
                                    }
                                }
                            }
                        }
                        stream << "#include <" << qtJambiLibrary << "/" << qtJambiLibrary << "Depends>" << '\n'
                               << '\n'
                               << "#endif // " << qtJambiLibrary.toUpper() << "_MODULE_H" << '\n';
                    }
                }
            }
        }

        if(baseTypeSystem && (baseTypeSystem->codeGeneration() & ~TypeEntry::InheritedByTypeSystem)!=TypeEntry::GenerateNothing){
            {
                BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/QtJambi/QtJambiDepends"));
                stream << "/* This file was generated by QtJambiGenerator. */" << '\n'
                       << "#ifdef __cplusplus" << '\n'
                       << "#include <QtCore/QtCore>" << '\n'
                       << "#endif" << '\n';
            }
            {
                BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/QtJambi/QtJambiVersion"));
                stream << "#include \"version.h\"" << '\n';
            }
            {
                priGenerator->addHeader("QtJambi/generated.pri", "version.h");
                BufferedOutputStream stream(QFileInfo(cppOutputDirectory() + "/QtJambi/version.h"));
                uint v = ((0x0FF & m_qtVersionMajor) << 16) | ((0x0FF & m_qtVersionMinor) << 8) | (0x0FF & m_qtjambiVersionPatch);
                QString version = QString::number(v, 16);
                while(version.length()<6)
                    version.prepend('0');
                stream << "/* This file was generated by QtJambiGenerator. */" << '\n'
                       << "#ifndef QTJAMBI_VERSION_H" << '\n'
                       << "#define QTJAMBI_VERSION_H" << '\n'
                       << '\n'
                       << "#define QTJAMBI_VERSION_STR \"" << QVersionNumber(m_qtVersionMajor, m_qtVersionMinor, m_qtjambiVersionPatch).toString() << "\"" << '\n'
                       << '\n'
                       << "#define QTJAMBI_VERSION 0x" << version << "\n" << '\n'
                       << '\n'
                       << "#endif // QTJAMBI_VERSION_H" << '\n';
            }
        }
    }
}
