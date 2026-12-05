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

#if QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
void __qt_destruct_QVulkanLayers(void* ptr)
{
    QTJAMBI_NATIVE_METHOD_CALL("destruct QVulkanInfoVector<QVulkanLayer>")
    reinterpret_cast<QVulkanInfoVector<QVulkanLayer>*>(ptr)->~QVulkanInfoVector();
}

void __qt_delete_QVulkanLayers(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QVulkanInfoVector<QVulkanLayer>")
    QVulkanInfoVector<QVulkanLayer> *_ptr = reinterpret_cast<QVulkanInfoVector<QVulkanLayer> *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}

void __qt_destruct_QVulkanExtensions(void* ptr)
{
    QTJAMBI_NATIVE_METHOD_CALL("destruct QVulkanInfoVector<QVulkanExtension>")
    reinterpret_cast<QVulkanInfoVector<QVulkanExtension>*>(ptr)->~QVulkanInfoVector();
}

void __qt_delete_QVulkanExtensions(void *ptr, bool isShell)
{
    QTJAMBI_NATIVE_METHOD_CALL("qtjambi_deleter for QVulkanInfoVector<QVulkanExtension>")
    QVulkanInfoVector<QVulkanExtension> *_ptr = reinterpret_cast<QVulkanInfoVector<QVulkanExtension> *>(ptr);
    if(!isShell){
        QtJambiAPI::registerNonShellDeletion(ptr);
    }
    delete _ptr;
}
#endif

#if QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
#include <QtJambi/RegistryAPI>

// details of QVulkanInfoVector<QVulkanLayer>, loaded on demand
static void load_meta_info_impl_QVulkanLayers(RegistryAPI::TypeRegistry& registry){
    registry.setConstructorInfos(&__qt_destruct_QVulkanLayers, {});
    registry.setDeleter(&__qt_delete_QVulkanLayers);
}

// static type entry of the hand written type QVulkanInfoVector<QVulkanLayer>, injected into metainfo.cpp (see InjectStaticTypeEntry in the type system)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QVulkanLayers{
    &typeid(QVulkanInfoVector<QVulkanLayer>), "QVulkanInfoVector<QVulkanLayer>", "io/qt/gui/vulkan/QVulkanInfoVector", RegistryAPI::StaticTypeKind::ObjectType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QVulkanInfoVector<QVulkanLayer>), alignof(QVulkanInfoVector<QVulkanLayer>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QVulkanInfoVector<QVulkanLayer>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QVulkanLayers,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QListAccess<QVulkanLayer>>
};

// details of QVulkanInfoVector<QVulkanExtension>, loaded on demand
static void load_meta_info_impl_QVulkanExtensions(RegistryAPI::TypeRegistry& registry){
    registry.setConstructorInfos(&__qt_destruct_QVulkanExtensions, {});
    registry.setDeleter(&__qt_delete_QVulkanExtensions);
}

// static type entry of the hand written type QVulkanInfoVector<QVulkanExtension>, injected into metainfo.cpp (see InjectStaticTypeEntry in the type system)
extern const RegistryAPI::StaticTypeEntry static_meta_info_impl_QVulkanExtensions{
    &typeid(QVulkanInfoVector<QVulkanExtension>), "QVulkanInfoVector<QVulkanExtension>", "io/qt/gui/vulkan/QVulkanInfoVector", RegistryAPI::StaticTypeKind::ObjectType,
    RegistryAPI::StaticTypeEntry::NoFlags,
    sizeof(QVulkanInfoVector<QVulkanExtension>), alignof(QVulkanInfoVector<QVulkanExtension>),
    RegistryAPI::no_metaObject,
    RegistryAPI::Private::PolymorphicTypeInfoSupplier<QVulkanInfoVector<QVulkanExtension>>::value,
    RegistryAPI::no_interfaceIID,
    RegistryAPI::no_relatedTypeId,
    RegistryAPI::no_initializer,
    &load_meta_info_impl_QVulkanExtensions,
    RegistryAPI::no_qtNameAlias,
    RegistryAPI::no_metaType,
    RegistryAPI::no_hashFunction,
    RegistryAPI::no_nestedEntries, 0,
    RegistryAPI::no_polymorphyHandlers, 0,
    RegistryAPI::no_interfaceOffsets, 0,
    &RegistryAPI::Private::newContainerAccess<QListAccess<QVulkanExtension>>
};
#endif // QT_CONFIG(vulkan) && __has_include(<vulkan/vulkan.h>)
