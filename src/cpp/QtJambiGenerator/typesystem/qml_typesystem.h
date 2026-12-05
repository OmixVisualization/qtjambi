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

#ifndef TS_TYPESYSTEM_H
#define TS_TYPESYSTEM_H

#include "qml_abstractobject.h"

class TypeSystem : public AbstractObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit TypeSystem(QObject *parent = nullptr);
    const QString &getPackageName() const;
    void setPackageName(const QString &newPackageName);

    const QString &getDefaultSuperClass() const;
    void setDefaultSuperClass(const QString &newDefaultSuperClass);

    const QString &getQtLibrary() const;
    void setQtLibrary(const QString &newQtLibrary);

    bool getNoExports() const;
    void setNoExports(bool newNoExports);

    const QString &getModule() const;
    void setModule(const QString &newModule);

    const QString &getDescription() const;
    void setDescription(const QString &newDescription);

    const QString &getTargetName() const;
    void setTargetName(const QString &newTargetName);

    QString getDefaultPPCondition() const;
    void setDefaultPPCondition(const QString &newDefaultPPCondition);

    QString getPrecompiledHeader() const;
    void setPrecompiledHeader(const QString &newPrecompiledHeader);

    bool getNoPackageInfo() const;
    void setNoPackageInfo(bool newNoPackageInfo);

signals:
    void packageNameChanged();

    void defaultSuperClassChanged();

    void qtLibraryChanged();

    void noExportsChanged();

    void moduleChanged();

    void descriptionChanged();

    void targetNameChanged();

    void defaultPPConditionChanged();

    void precompiledHeaderChanged();

    void noPackageInfoChanged();

private:
    QString packageName;
    QString targetName;
    QString defaultSuperClass;
    QString qtLibrary;
    bool noExports = false;
    QString module;
    QString description;
    QString defaultPPCondition;
    QString precompiledHeader;
    bool noPackageInfo = false;
    Q_PROPERTY(QString packageName READ getPackageName WRITE setPackageName NOTIFY packageNameChanged)
    Q_PROPERTY(QString defaultSuperClass READ getDefaultSuperClass WRITE setDefaultSuperClass NOTIFY defaultSuperClassChanged)
    Q_PROPERTY(QString qtLibrary READ getQtLibrary WRITE setQtLibrary NOTIFY qtLibraryChanged)
    Q_PROPERTY(bool noExports READ getNoExports WRITE setNoExports NOTIFY noExportsChanged)
    Q_PROPERTY(QString module READ getModule WRITE setModule NOTIFY moduleChanged)
    Q_PROPERTY(QString description READ getDescription WRITE setDescription NOTIFY descriptionChanged)
    Q_PROPERTY(QString targetName READ getTargetName WRITE setTargetName NOTIFY targetNameChanged)
    Q_PROPERTY(QString defaultPPCondition READ getDefaultPPCondition WRITE setDefaultPPCondition NOTIFY defaultPPConditionChanged FINAL)
    Q_PROPERTY(QString precompiledHeader READ getPrecompiledHeader WRITE setPrecompiledHeader NOTIFY precompiledHeaderChanged FINAL)
    Q_PROPERTY(bool noPackageInfo READ getNoPackageInfo WRITE setNoPackageInfo NOTIFY noPackageInfoChanged FINAL)
};

class Module : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit Module(QObject *parent = nullptr);
    const QString &getName() const;
    void setName(const QString &newName);

signals:
    void nameChanged();

private:
    QString name;
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
};

class Description : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit Description(QObject *parent = nullptr);

    const QString &getText() const;
    void setText(const QString &newText);

signals:
    void textChanged();

private:
    QString text;
    Q_PROPERTY(QString text READ getText WRITE setText NOTIFY textChanged)
};

class RequiredLibrary : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    enum Mode{
        Mandatory,
        Optional,
        ProvideOnly,
        Supressed
    };
    Q_ENUM(Mode)
    explicit RequiredLibrary(QObject *parent = nullptr):AbstractObject(parent){}
    const QString &getName() const;
    void setName(const QString &newText);

    Mode getMode() const;
    void setMode(Mode newMode);

    const QStringList &getPlatforms() const;
    void setPlatforms(const QStringList &newPlatforms);

signals:
    void nameChanged();

    void modeChanged();

    void platformsChanged();

private:
    QString name;
    Mode mode = Mandatory;
    QStringList platforms;
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(RequiredLibrary::Mode mode READ getMode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QStringList platforms READ getPlatforms WRITE setPlatforms NOTIFY platformsChanged)
};

class RequiredPackage : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    // Static: the package is only used by a few functions of the Java API; its dependency
    // derived from the Java API becomes "requires static" in module-info (optional Maven dependency).
    // Inside a NativeLibrary the packages of other modules are always required static.
    enum Mode{
        Mandatory,
        Static
    };
    Q_ENUM(Mode)
    explicit RequiredPackage(QObject* parent = nullptr):AbstractObject(parent){}
    const QString &getName() const;
    void setName(const QString &newName);

    Mode getMode() const;
    void setMode(Mode newMode);

signals:
    void nameChanged();

    void modeChanged();

private:
    QString name;
    Mode mode = Mandatory;
    Q_PROPERTY(QString name READ getName WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(RequiredPackage::Mode mode READ getMode WRITE setMode NOTIFY modeChanged)
};

// Types declared as children of NativeLibrary belong to the Java package of the enclosing TypeSystem
// but their native bindings are generated into a separate native library (targetName).
class NativeLibrary : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit NativeLibrary(QObject* parent = nullptr):AbstractObject(parent){}
    const QString &getTargetName() const;
    void setTargetName(const QString &newTargetName);

signals:
    void targetNameChanged();

private:
    QString targetName;
    Q_PROPERTY(QString targetName READ getTargetName WRITE setTargetName NOTIFY targetNameChanged)
};

// Child of NativeLibrary: functions of a class of the enclosing TypeSystem whose native bindings
// belong to the NativeLibrary. Without signatures the functions are assigned automatically:
// a function belongs to the NativeLibrary providing all type systems of its argument and return types.
class NativeFunctions : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit NativeFunctions(QObject* parent = nullptr):AbstractObject(parent){}
    const QString &getClassName() const;
    void setClassName(const QString &newClassName);
    const QStringList &getSignatures() const;
    void setSignatures(const QStringList &newSignatures);
    const QStringList &getIncludes() const;
    void setIncludes(const QStringList &newIncludes);
    const QStringList &getFields() const;
    void setFields(const QStringList &newFields);

signals:
    void classNameChanged();
    void signaturesChanged();
    void includesChanged();
    void fieldsChanged();

private:
    QString className;
    QStringList signatures;
    // includes of the class (e.g. "QtTest/qtest_gui.h") only to be used in the NativeLibrary;
    // the class' enums declared in these headers are registered by the NativeLibrary
    QStringList includes;
    // fields of the class whose accessors belong to the NativeLibrary
    QStringList fields;
    Q_PROPERTY(QString className READ getClassName WRITE setClassName NOTIFY classNameChanged)
    Q_PROPERTY(QStringList signatures READ getSignatures WRITE setSignatures NOTIFY signaturesChanged)
    Q_PROPERTY(QStringList includes READ getIncludes WRITE setIncludes NOTIFY includesChanged)
    Q_PROPERTY(QStringList fields READ getFields WRITE setFields NOTIFY fieldsChanged)
};

class ForwardDeclaration : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit ForwardDeclaration(QObject *parent = nullptr):AbstractObject(parent){}

    const QString &getClassName() const;
    void setClassName(const QString &newCodeClass);

signals:
    void codeClassChanged();

private:
    QString className;
    Q_PROPERTY(QString className READ getClassName WRITE setClassName NOTIFY codeClassChanged)
};

class NamespacePrefix : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    enum NamingPolicy{
        Cut,
        Preserve
    };
    Q_ENUM(NamingPolicy)
    explicit NamespacePrefix(QObject *parent = nullptr):AbstractObject(parent){}

    const QString &getPrefix() const;
    void setPrefix(const QString &newPrefix);

    const QString &getNamespace() const;
    void setNamespace(const QString &newNamespace);

    NamingPolicy getNamingPolicy() const;
    void setNamingPolicy(NamingPolicy newNamingPolicy);

signals:
    void prefixChanged();

    void namespaceChanged();

    void namingPolicyChanged();

private:
    QString prefix;
    QString m_namespace;
    NamingPolicy namingPolicy = NamingPolicy::Preserve;
    Q_PROPERTY(QString prefix READ getPrefix WRITE setPrefix NOTIFY prefixChanged)
    Q_PROPERTY(QString namespace READ getNamespace WRITE setNamespace NOTIFY namespaceChanged)
    Q_PROPERTY(NamingPolicy namingPolicy READ getNamingPolicy WRITE setNamingPolicy NOTIFY namingPolicyChanged)
};

class Rejection : public AbstractObject{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit Rejection(QObject *parent = nullptr):AbstractObject(parent){}
    const QString &getClassName() const;
    void setClassName(const QString &newClassName);

    const QString &getFunctionName() const;
    void setFunctionName(const QString &newFunctionName);

    const QString &getFieldName() const;
    void setFieldName(const QString &newFieldName);

    const QString &getEnumName() const;
    void setEnumName(const QString &newEnumName);

signals:
    void classNameChanged();

    void functionNameChanged();

    void fieldNameChanged();

    void enumNameChanged();

private:
    QString className = "*";
    QString functionName = "";
    QString fieldName = "";
    QString enumName = "";
    Q_PROPERTY(QString className READ getClassName WRITE setClassName NOTIFY classNameChanged)
    Q_PROPERTY(QString functionName READ getFunctionName WRITE setFunctionName NOTIFY functionNameChanged)
    Q_PROPERTY(QString fieldName READ getFieldName WRITE setFieldName NOTIFY fieldNameChanged)
    Q_PROPERTY(QString enumName READ getEnumName WRITE setEnumName NOTIFY enumNameChanged)
};

QML_DECLARE_TYPE(TypeSystem)
QML_DECLARE_TYPE(Module)
QML_DECLARE_TYPE(NamespacePrefix)
QML_DECLARE_TYPE(Description)
QML_DECLARE_TYPE(ForwardDeclaration)
QML_DECLARE_TYPE(Rejection)
QML_DECLARE_TYPE(RequiredPackage)
QML_DECLARE_TYPE(RequiredLibrary)
QML_DECLARE_TYPE(NativeLibrary)
QML_DECLARE_TYPE(NativeFunctions)

Q_DECLARE_METATYPE(RequiredLibrary::Mode)

#endif // TS_TYPESYSTEM_H
