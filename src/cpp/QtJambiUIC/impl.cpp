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

#include <QtDesigner/private/ui4_p.h>
#include <QtJambi/QtJambiAPI>
#include <QtJambi/CoreAPI>
#include <QtJambi/RegistryAPI>
#include <QtJambi/Template2Cast>
#include <QtJambi/ContainerCast>
#include <QtJambi/QList>
#include <QtJambi/QStringList>
#include <QtJambi/ArithmeticCast>
#include <QtJambiWidgets/Cast>

extern "C" JNIEXPORT jstring JNICALL Java_io_qt_uic_java_WriteClass_getExternalTypeName(JNIEnv *env, jclass, jstring externalName){
    jstring result = nullptr;
    QTJAMBI_TRY{
        QString internalName = CoreAPI::externalTypeTame(env, qtjambi_cast<QString>(env, externalName));
        result = qtjambi_cast<jstring>(env, internalName);
    }QTJAMBI_CATCH(const JavaException& exn){
        exn.raiseInJava(env);
    }QTJAMBI_TRY_END
    return result;
}

// container access factories of the UIC module, injected into metainfo.cpp (see InjectStaticTypeEntry in ui4.qml)
#if !defined(__GLIBCXX__) || !defined(Q_OS_WIN)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomWidget{
    &typeid(QHash<DomWidget*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomWidget*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomSpacer{
    &typeid(QHash<DomSpacer*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomSpacer*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomLayout{
    &typeid(QHash<DomLayout*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomLayout*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomActionGroup{
    &typeid(QHash<DomActionGroup*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomActionGroup*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomButtonGroup{
    &typeid(QHash<DomButtonGroup*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomButtonGroup*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_DomAction{
    &typeid(QHash<DomAction*,QString>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<DomAction*,QString>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_QString_bool{
    &typeid(QHash<QString,bool>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<QString,bool>>
};

extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_UIC_QString_DomProperty{
    &typeid(QHash<QString,DomProperty*>), RegistryAPI::no_qtName, RegistryAPI::no_javaName, RegistryAPI::StaticTypeKind::Supplement,
    RegistryAPI::StaticTypeEntry::NoFlags,
    0, 0,
    RegistryAPI::no_metaObject,
    RegistryAPI::no_typeInfoSupplier,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    RegistryAPI::no_detailLoader,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QHashAccess<QString,DomProperty*>>
};

#endif // !defined(__GLIBCXX__) || !defined(Q_OS_WIN)

