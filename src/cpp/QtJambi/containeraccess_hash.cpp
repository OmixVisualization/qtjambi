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
#include "qtjambi_cast.h"
#include "containeraccess_export_hash.h"
#include "containeraccess_export_list.h"
#include "containeraccess_export_bytearraylist.h"
#include "containeraccess_export_stringlist.h"
#include "qtjambi_cast_container.h"

QT_WARNING_DISABLE_GCC("-Winaccessible-base")
QT_WARNING_DISABLE_CLANG("-Winaccessible-base")

QSharedPointer<AutoHashAccess> getHashAccess(const QtPrivate::QMetaTypeInterface *iface){
    return findContainerAccess(QMetaType(iface)).staticCast<AutoHashAccess>();
}
void AutoHashAccess::defaultCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->constructContainer(ptr);
    }
}
void AutoHashAccess::copyCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr, const void *other){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->constructContainer(ptr, other);
    }
}
void AutoHashAccess::moveCtr(const QtPrivate::QMetaTypeInterface *iface, void *ptr, void *other){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->constructContainer(ptr, other);
    }
}
void AutoHashAccess::dtor(const QtPrivate::QMetaTypeInterface *iface, void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->destructContainer(ptr);
    }
}
bool AutoHashAccess::equalsFn(const QtPrivate::QMetaTypeInterface *iface, const void *ptr1, const void *ptr2){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        return access->equal(ptr1, ptr2);
    }
    return false;
}
void AutoHashAccess::debugStreamFn(const QtPrivate::QMetaTypeInterface *iface, QDebug &s, const void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->debugStream(s, ptr);
    }
}
void AutoHashAccess::dataStreamOutFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, const void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->dataStreamOut(s, ptr);
    }
}
void AutoHashAccess::dataStreamInFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        access->dataStreamIn(s, ptr);
    }
}
void AutoHashAccess::debugStreamSetFn(const QtPrivate::QMetaTypeInterface *iface, QDebug &dbg, const void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        QtPrivate::printSequentialContainer(dbg, "QSet", SetConstContainer{ptr, access.data()});
    }
}
void AutoHashAccess::dataStreamOutSetFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, const void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        QtPrivate::writeSequentialContainer(s, SetConstContainer{ptr, access.data()});
    }
}
void AutoHashAccess::dataStreamInSetFn(const QtPrivate::QMetaTypeInterface *iface, QDataStream &s, void *ptr){
    if(QSharedPointer<class AutoHashAccess> access = getHashAccess(iface)){
        SetContainer container(ptr, access.data());
        QtPrivate::readListBasedContainer(s, container);
    }
}

void AutoHashAccess::debugStream(QDebug &dbg, const void *ptr){
    QtPrivate::printAssociativeContainer(dbg, "QHash", ConstContainer{ptr, this});
}

void AutoHashAccess::dataStreamOut(QDataStream &s, const void *ptr){
    QtPrivate::writeAssociativeContainer(s, ConstContainer{ptr, this});
}

void AutoHashAccess::dataStreamIn(QDataStream &s, void *ptr){
    Container container(ptr, this);
    QtPrivate::readAssociativeContainer(s, container);
}

void* AutoHashAccess::constructContainer(JNIEnv*, void* result, const ContainerAndAccessInfo& container) {
    return constructContainer(result, container.container);
}

void* AutoHashAccess::constructContainer(void* result, void* container) {
    QHashData*& d = *reinterpret_cast<QHashData**>(container);
    result = new(result) const QHashData*(d);
    d = nullptr;
    return result;
}

std::pair<const QtPrivate::QMetaTypeInterface *,const QtPrivate::QMetaTypeInterface *> AutoHashAccess::metaTypes(){
    return {m_keyMetaType.iface(), m_valueMetaType.iface()};
}

AutoHashAccess::key_iterator AutoHashAccess::keyBegin(const void* container) {
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return key_iterator(d ? d->begin(*this) : QHashData::iterator{*this});
}

AutoHashAccess::key_iterator AutoHashAccess::keyEnd(const void* container) {
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return key_iterator(d ? d->end(*this) : QHashData::iterator{*this});
}

AutoHashAccess::const_key_value_iterator AutoHashAccess::keyValueBegin(const void* container) {
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return const_key_value_iterator(d ? d->begin(*this) : QHashData::iterator{*this});
}

AutoHashAccess::const_key_value_iterator AutoHashAccess::keyValueEnd(const void* container) {
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return const_key_value_iterator(d ? d->end(*this) : QHashData::iterator{*this});
}

AutoHashAccess::key_value_iterator AutoHashAccess::keyValueBegin(void* container) {
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData* d = *map;
    if (d && d->size>0){
        detach(map);
        d = *map;
    }
    return key_value_iterator(d ? d->begin(*this) : QHashData::iterator{*this});
}

AutoHashAccess::key_value_iterator AutoHashAccess::keyValueEnd(void* container) {
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData* d = *map;
    if (d && d->size>0){
        detach(map);
        d = *map;
    }
    return key_value_iterator(d ? d->end(*this) : QHashData::iterator{*this});
}

AutoHashAccess::const_iterator AutoHashAccess::begin(const void* container){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return const_iterator(d ? d->begin(*this) : QHashData::iterator{*this});
}

AutoHashAccess::const_iterator AutoHashAccess::end(const void* container){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    return const_iterator(d ? d->end(*this) : QHashData::iterator{*this});
}

AutoHashAccess::iterator AutoHashAccess::begin(void* container){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData* d = *map;
    if (d && d->size>0){
        detach(map);
        d = *map;
    }
    return iterator(d ? d->begin(*this) : QHashData::iterator{*this});
}

AutoHashAccess::iterator AutoHashAccess::end(void* container){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData* d = *map;
    if (d && d->size>0){
        detach(map);
        d = *map;
    }
    return iterator(d ? d->end(*this) : QHashData::iterator{*this});
}

AutoHashAccess::AutoHashAccess(const AutoHashAccess & other)
    :AbstractHashAccess(), AbstractNestedAssociativeAccess(),
      m_keyMetaType(other.m_keyMetaType),
      m_keyHashFunction(other.m_keyHashFunction),
      m_keyInternalToExternalConverter(other.m_keyInternalToExternalConverter),
      m_keyExternalToInternalConverter(other.m_keyExternalToInternalConverter),
      m_keyNestedContainerAccess(other.m_keyNestedContainerAccess),
      m_valueMetaType(other.m_valueMetaType),
      m_valueHashFunction(other.m_valueHashFunction),
      m_valueInternalToExternalConverter(other.m_valueInternalToExternalConverter),
      m_valueExternalToInternalConverter(other.m_valueExternalToInternalConverter),
      m_valueNestedContainerAccess(other.m_valueNestedContainerAccess),
      m_align(other.m_align),
      m_offset2(other.m_offset2),
      m_size(other.m_size),
      m_keyOwnerFunction(other.m_keyOwnerFunction),
      m_valueOwnerFunction(other.m_valueOwnerFunction),
      m_keyDataType(other.m_keyDataType),
      m_valueDataType(other.m_valueDataType),
# ifdef QT_SHAREDPOINTER_TRACK_POINTERS
      m_refCount(ExternalRefCountData::create(this, {}, &ExternalRefCountData::safetyCheckDeleter))
# else
      m_refCount(ExternalRefCountData::create(this, {}, &ExternalRefCountData::deleter))
# endif
{
}

AutoHashAccess::~AutoHashAccess(){
    if (!m_refCount->weakref.deref())
        delete m_refCount;
}

std::unique_ptr<AbstractHashAccess::KeyValueIterator> AutoHashAccess::keyValueIterator(const void* container) {
    class KeyValueIterator : public AbstractHashAccess::KeyValueIterator{
        AutoHashAccess* m_access;
        const_iterator current;
        const_iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(AutoHashAccess* _access, QHashData* container)
            :m_access(_access),
            current(container ? const_iterator(container->begin(*_access)) : const_iterator(*_access)), end(container ? const_iterator(container->end(*_access)) : const_iterator(*_access))
        {}
        bool hasNext() override{
            return current!=end;
        }
        QPair<jobject,jobject> next(JNIEnv * env) override{
            jvalue k;
            k.l = nullptr;
            jvalue v;
            v.l = nullptr;
            m_access->m_keyInternalToExternalConverter(env, nullptr, &current.key(), k, true);
            if(m_access->m_offset2!=0)
                m_access->m_valueInternalToExternalConverter(env, nullptr, &current.value(), v, true);
            ++current;
            return {k.l, v.l};
        }
        QPair<const void*,const void*> next() override {
            const void* key = &current.key();
            const void* value = &current.value();
            ++current;
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                key = *reinterpret_cast<void*const*>(key);
            }
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                value = *reinterpret_cast<void*const*>(value);
            }
            return {key, value};
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        bool isConst() override{
            return true;
        }
        QPair<const void*,const void*> constNext() override {
            const void* key = &current.key();
            const void* value = &current.value();
            ++current;
            return {key, value};
        }
        QPair<const void*,void*> mutableNext() override {
            return {nullptr, nullptr};
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_keyMetaType)
                       || isNativeWrapperMetaType(m_access->m_keyMetaType)
                       || isJObjectWrappedMetaType(m_access->m_keyMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_valueMetaType)
                       || isNativeWrapperMetaType(m_access->m_valueMetaType)
                       || isJObjectWrappedMetaType(m_access->m_valueMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
    };
    return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator(this, *reinterpret_cast<QHashData *const*>(container)));
}

std::unique_ptr<AbstractHashAccess::KeyValueIterator> AutoHashAccess::keyValueIterator(void* container) {
    class KeyValueIterator : public AbstractHashAccess::KeyValueIterator{
        AutoHashAccess* m_access;
        iterator current;
        iterator end;
        KeyValueIterator(const KeyValueIterator& other)
            :m_access(other.m_access),
            current(other.current),
            end(other.end) {}
    protected:
        AbstractAssociativeAccess* access() override {return m_access;}
    public:
        KeyValueIterator(AutoHashAccess* _access, QHashData* container)
            :m_access(_access),
            current(container ? iterator(container->begin(*_access)) : iterator(*_access)), end(container ? iterator(container->end(*_access)) : iterator(*_access))
        {}
        bool hasNext() override{
            return current!=end;
        }
        QPair<jobject,jobject> next(JNIEnv * env) override{
            jvalue k;
            k.l = nullptr;
            jvalue v;
            v.l = nullptr;
            m_access->m_keyInternalToExternalConverter(env, nullptr, &current.key(), k, true);
            if(m_access->m_offset2!=0)
                m_access->m_valueInternalToExternalConverter(env, nullptr, &current.value(), v, true);
            ++current;
            return {k.l, v.l};
        }
        QPair<const void*,const void*> next() override {
            const void* key = &current.key();
            void* value = &current.value();
            ++current;
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                key = *reinterpret_cast<void*const*>(key);
            }
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                value = *reinterpret_cast<void**>(value);
            }
            return {key, value};
        }
        bool operator==(const AbstractMapAccess::KeyValueIterator& other) const override {
            return current==reinterpret_cast<const KeyValueIterator&>(other).current;
        }
        std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator> clone() const override {
            return std::unique_ptr<AbstractAssociativeAccess::KeyValueIterator>(new KeyValueIterator(*this));
        }
        bool isConst() override{
            return false;
        }
        QPair<const void*,const void*> constNext() override {
            const void* key = &current.key();
            void* value = &current.value();
            ++current;
            return {key, value};
        }
        QPair<const void*,void*> mutableNext() override {
            const void* key = &current.key();
            void* value = &current.value();
            ++current;
            return {key, value};
        }
        std::function<jobject(JNIEnv*,const void*)> keyConverter() const override {
            if(m_access->m_keyDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_keyMetaType)
                       || isNativeWrapperMetaType(m_access->m_keyMetaType)
                       || isJObjectWrappedMetaType(m_access->m_keyMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_keyInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
        std::function<jobject(JNIEnv*,const void*)> valueConverter() const override {
            if(m_access->m_valueDataType & AbstractContainerAccess::PointersMask){
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, &pointer, _value, true);
                    return _value.l;
                };
            }else if (JObjectValueWrapper::isValueType(m_access->m_valueMetaType)
                       || isNativeWrapperMetaType(m_access->m_valueMetaType)
                       || isJObjectWrappedMetaType(m_access->m_valueMetaType)) {
                return [](JNIEnv* env,const void* pointer) -> jobject{
                    return reinterpret_cast<const JObjectWrapper*>(pointer)->object(env);
                };
            }else{
                return [internalToExternalConverter = m_access->m_valueInternalToExternalConverter](JNIEnv* env,const void* pointer) -> jobject{
                    jvalue _value;
                    _value.l = nullptr;
                    internalToExternalConverter(env, nullptr, pointer, _value, true);
                    return _value.l;
                };
            }
        }
    };
    return std::unique_ptr<AbstractHashAccess::KeyValueIterator>(new KeyValueIterator(this, *reinterpret_cast<QHashData **>(container)));
}

AutoHashAccess::AutoHashAccess(
                const QMetaType& keyMetaType,
                const QtJambiUtils::QHashFunction& keyHashFunction,
                const QtJambiUtils::InternalToExternalConverter& keyInternalToExternalConverter,
                const QtJambiUtils::ExternalToInternalConverter& keyExternalToInternalConverter,
                const QSharedPointer<AbstractContainerAccess>& keyNestedContainerAccess,
                PtrOwnerFunction keyOwnerFunction,
                AbstractContainerAccess::DataType keyDataType,
                const QMetaType& valueMetaType,
                const QtJambiUtils::QHashFunction& valueHashFunction,
                const QtJambiUtils::InternalToExternalConverter& valueInternalToExternalConverter,
                const QtJambiUtils::ExternalToInternalConverter& valueExternalToInternalConverter,
                const QSharedPointer<AbstractContainerAccess>& valueNestedContainerAccess,
                PtrOwnerFunction valueOwnerFunction,
                AbstractContainerAccess::DataType valueDataType
        )
    : AbstractHashAccess(), AbstractNestedAssociativeAccess(),
      m_keyMetaType(keyMetaType),
      m_keyHashFunction(keyHashFunction),
      m_keyInternalToExternalConverter(keyInternalToExternalConverter),
      m_keyExternalToInternalConverter(keyExternalToInternalConverter),
      m_keyNestedContainerAccess(keyNestedContainerAccess),
      m_valueMetaType(valueMetaType),
      m_valueHashFunction(valueHashFunction),
      m_valueInternalToExternalConverter(valueInternalToExternalConverter),
      m_valueExternalToInternalConverter(valueExternalToInternalConverter),
      m_valueNestedContainerAccess(valueNestedContainerAccess),
      m_align(m_valueMetaType.id()!=QMetaType::Void ? qMax(m_keyMetaType.alignOf(), m_valueMetaType.alignOf()) : m_keyMetaType.alignOf()),
      m_offset2(0),
      m_size(0),
      m_keyOwnerFunction(keyOwnerFunction),
      m_valueOwnerFunction(valueOwnerFunction),
      m_keyDataType(keyDataType),
      m_valueDataType(valueDataType),
# ifdef QT_SHAREDPOINTER_TRACK_POINTERS
      m_refCount(ExternalRefCountData::create(this, {}, &ExternalRefCountData::safetyCheckDeleter))
# else
      m_refCount(ExternalRefCountData::create(this, {}, &ExternalRefCountData::deleter))
# endif
{
    Q_ASSERT(m_keyInternalToExternalConverter);
    Q_ASSERT(m_keyExternalToInternalConverter);
    Q_ASSERT(m_keyMetaType.id()!=QMetaType::UnknownType
            && m_keyMetaType.id()!=QMetaType::Void);
    Q_ASSERT(m_valueMetaType.id()!=QMetaType::UnknownType);
    if(m_valueMetaType.id()!=QMetaType::Void){
        Q_ASSERT(m_valueInternalToExternalConverter);
        Q_ASSERT(m_valueExternalToInternalConverter);
        m_offset2 = m_keyMetaType.sizeOf();
        if(m_offset2%m_valueMetaType.alignOf()>0)
            m_offset2 += m_valueMetaType.alignOf()-m_offset2%m_valueMetaType.alignOf();
        m_size = m_offset2 + m_valueMetaType.sizeOf();
        if(m_size%m_align>0)
            m_size += m_align-m_size%m_align;
    }else{
        m_size = m_keyMetaType.sizeOf();
        if(m_size%m_align>0)
            m_size += m_align-m_size%m_align;
        m_offset2 = 0;
    }
}

void AutoHashAccess::LinkDeleter::operator()(AutoHashAccess* access){
    delete access;
}

namespace QtSharedPointer{
ExternalRefCountData* ExternalRefCountWithCustomDeleter<AutoHashAccess, NormalDeleter>::create(AutoHashAccess * access, QtSharedPointer::NormalDeleter, DestroyerFn){
    access->m_refCount->strongref.ref();
    access->m_refCount->weakref.ref();
    return access->m_refCount;
}

ExternalRefCountData* ExternalRefCountWithCustomDeleter<const AutoHashAccess, NormalDeleter>::create(const AutoHashAccess * access, QtSharedPointer::NormalDeleter, DestroyerFn){
    access->m_refCount->strongref.ref();
    access->m_refCount->weakref.ref();
    return access->m_refCount;
}

template<>
struct ExternalRefCountWithCustomDeleter<AutoHashAccess, ExternalRefCountData*>{
    typedef const void* DestroyerFn;
    static constexpr char safetyCheckDeleter = 0;
    static constexpr char deleter = 0;
    static constexpr inline ExternalRefCountData* create(AutoHashAccess *, ExternalRefCountData* result, DestroyerFn){
        return result;
    }
};

template<>
struct ExternalRefCountWithCustomDeleter<const AutoHashAccess, ExternalRefCountData*>{
    typedef const void* DestroyerFn;
    static constexpr char safetyCheckDeleter = 0;
    static constexpr char deleter = 0;
    static constexpr inline ExternalRefCountData* create(const AutoHashAccess *, ExternalRefCountData* result, DestroyerFn){
        return result;
    }
};
}

AbstractNestedAssociativeAccess* AutoHashAccess::asNested() { return this; }

void AutoHashAccess::dispose(){
    if (!m_refCount->strongref.deref()) {
        m_refCount->destroy();
    }
}
AbstractHashAccess* AutoHashAccess::clone(){ return new AutoHashAccess(*this); }

const QObject* AutoHashAccess::getOwner(const void* container){
    if(hasOwnerFunction() && size(container)>0){
        auto iter = constKeyValueIterator(container);
        while(iter->hasNext()){
            auto current = iter->next();
            if(m_keyOwnerFunction){
                if(const QObject* owner = m_keyOwnerFunction(current.first))
                    return owner;
            }else if(m_valueOwnerFunction){
                if(const QObject* owner = m_valueOwnerFunction(current.second))
                    return owner;
            }else if(m_keyNestedContainerAccess){
                if(const QObject* owner = m_keyNestedContainerAccess->getOwner(current.first))
                    return owner;
            }else if(m_valueNestedContainerAccess){
                if(const QObject* owner = m_valueNestedContainerAccess->getOwner(current.second))
                    return owner;
            }
        }
    }
    return nullptr;
}

bool AutoHashAccess::hasOwnerFunction(){
    if(m_keyOwnerFunction && !(keyType() & PointersMask))
        return true;
    if(m_valueOwnerFunction && !(valueType() & PointersMask))
        return true;
    if(!(keyType() & PointersMask) && m_keyNestedContainerAccess && m_keyNestedContainerAccess->hasOwnerFunction())
        return true;
    if(!(valueType() & PointersMask) && m_valueNestedContainerAccess && m_valueNestedContainerAccess->hasOwnerFunction())
        return true;
    return false;
}

const QMetaType& AutoHashAccess::keyMetaType(){ return m_keyMetaType; }
const QMetaType& AutoHashAccess::valueMetaType(){ return m_valueMetaType; }

AbstractContainerAccess::DataType AutoHashAccess::keyType() {return m_keyDataType;}
AbstractContainerAccess::DataType AutoHashAccess::valueType() {return m_valueDataType;}

AbstractContainerAccess* AutoHashAccess::keyNestedContainerAccess() {
    return m_keyNestedContainerAccess ? m_keyNestedContainerAccess->clone() : nullptr;
}

AbstractContainerAccess* AutoHashAccess::valueNestedContainerAccess() {
    return m_valueNestedContainerAccess ? m_valueNestedContainerAccess->clone() : nullptr;
}

const QSharedPointer<AbstractContainerAccess>& AutoHashAccess::sharedKeyNestedContainerAccess(){
    return m_keyNestedContainerAccess;
}
const QSharedPointer<AbstractContainerAccess>& AutoHashAccess::sharedValueNestedContainerAccess(){
    return m_valueNestedContainerAccess;
}
bool AutoHashAccess::hasKeyNestedContainerAccess() {
    return !m_keyNestedContainerAccess.isNull();
}
bool AutoHashAccess::hasKeyNestedPointers() {
    if(hasKeyNestedContainerAccess()){
        if(m_keyNestedContainerAccess->isSequential()){
            auto daccess = static_cast<AbstractSequentialAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->elementType() & PointersMask) || daccess->hasNestedPointers();
        }else if(m_keyNestedContainerAccess->isAssociative()){
            auto daccess = static_cast<AbstractAssociativeAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->keyType() & PointersMask) || daccess->hasKeyNestedPointers() || (daccess->valueType() & PointersMask) || daccess->hasValueNestedPointers();
        }else if(m_keyNestedContainerAccess->isPair()){
            auto daccess = static_cast<AbstractPairAccess*>(m_keyNestedContainerAccess.data());
            return (daccess->firstType() & PointersMask) || daccess->hasFirstNestedPointers() || (daccess->secondType() & PointersMask) || daccess->hasSecondNestedPointers();
        }
    }
    return false;
}
bool AutoHashAccess::hasValueNestedContainerAccess() {
    return !m_valueNestedContainerAccess.isNull();
}
bool AutoHashAccess::hasValueNestedPointers() {
    if(hasValueNestedContainerAccess()){
        if(m_valueNestedContainerAccess->isSequential()){
            auto daccess = static_cast<AbstractSequentialAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->elementType() & PointersMask) || daccess->hasNestedPointers();
        }else if(m_valueNestedContainerAccess->isAssociative()){
            auto daccess = static_cast<AbstractAssociativeAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->keyType() & PointersMask) || daccess->hasKeyNestedPointers() || (daccess->valueType() & PointersMask) || daccess->hasValueNestedPointers();
        }else if(m_valueNestedContainerAccess->isPair()){
            auto daccess = static_cast<AbstractPairAccess*>(m_valueNestedContainerAccess.data());
            return (daccess->firstType() & PointersMask) || daccess->hasFirstNestedPointers() || (daccess->secondType() & PointersMask) || daccess->hasSecondNestedPointers();
        }
    }
    return false;
}

qsizetype AutoHashAccess::size(JNIEnv *,const void* container){
    return size(container);
}

qsizetype AutoHashAccess::size(const void* container){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    return map && *map ? (*map)->size : 0;
}

void AutoHashAccess::detach(QHashData ** map){
    QHashData*& d = *map;
    if (!d || d->ref.isShared()) d = QHashData::detached(*this, d);
}

char* AutoHashAccess::Span::at(const AutoHashAccess& access, size_t i) noexcept
{
    Q_ASSERT(i < NEntries);
    Q_ASSERT(offsets[i] != UnusedEntry);

    return entries + access.m_size * offsets[i];
}

char* AutoHashAccess::Span::at(const AutoHashAccess& access, size_t i) const noexcept
{
    Q_ASSERT(i < NEntries);
    Q_ASSERT(offsets[i] != UnusedEntry);

    return entries + access.m_size * offsets[i];
}

char* AutoHashAccess::Span::atOffset(const AutoHashAccess& access, size_t o) noexcept
{
    Q_ASSERT(o < allocated);

    return entries+access.m_size * o;
}
char* AutoHashAccess::Span::atOffset(const AutoHashAccess& access, size_t o) const noexcept
{
    Q_ASSERT(o < allocated);

    return entries+access.m_size * o;
}

void AutoHashAccess::Span::freeData(const AutoHashAccess& access){
    if (entries) {
        for (auto o : offsets) {
            if (o != UnusedEntry){
                char* entry = entries + access.m_size * o;
                access.m_keyMetaType.destruct(entry);
                if(access.m_offset2>0)
                    access.eraseSpanEntry(entry + access.m_offset2);
            }
        }
#ifdef __cpp_sized_deallocation
        // entries holds exactly 'allocated' nodes (see addStorage)
        size_t alloc = allocated;
#endif
        if (access.m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
#ifdef __cpp_sized_deallocation
            operator delete(entries, alloc * access.m_size, std::align_val_t(access.m_align));
#else
            operator delete(entries, std::align_val_t(access.m_align));
#endif
        } else {
#ifdef __cpp_sized_deallocation
            operator delete(entries, alloc * access.m_size);
#else
            operator delete(entries);
#endif
        }
        entries = nullptr;
    }
}

void AutoHashAccess::Span::addStorage(const AutoHashAccess& access){
    Q_ASSERT(allocated < NEntries);
    Q_ASSERT(nextFree == allocated);
    // the hash table should always be between 25 and 50% full
    // this implies that we on average have between 32 and 64 entries
    // in here. The likelihood of having below 16 entries is very small,
    // so start with that and increment by 16 each time we need to add
    // some more space
    const size_t increment = NEntries / 8;
    size_t alloc = allocated + increment;
    char *newEntries;
    if (access.m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
        newEntries = reinterpret_cast<char *>(operator new(alloc * access.m_size, std::align_val_t(access.m_align)));
    else
        newEntries = reinterpret_cast<char *>(operator new(alloc * access.m_size));

    // we only add storage if the previous storage was fully filled, so
    // simply copy the old data over
    for (size_t i = 0; i < allocated; ++i) {
        access.m_keyMetaType.construct(newEntries + i * access.m_size, entries + i * access.m_size);
        if(access.m_offset2>0)
            access.copySpanEntry(newEntries + i * access.m_size + access.m_offset2, entries + i * access.m_size +access.m_offset2);
        access.m_keyMetaType.destruct(entries + i * access.m_size);
        if(access.m_offset2>0)
            access.eraseSpanEntry(entries + i * access.m_size + access.m_offset2);
    }
    for (size_t i = allocated; i < allocated + increment; ++i) {
        *reinterpret_cast<unsigned char *>(newEntries + i * access.m_size) = uchar(i + 1);
    }
    if (entries) {
        // the old storage holds 'allocated' nodes
        if (access.m_align > __STDCPP_DEFAULT_NEW_ALIGNMENT__) {
#ifdef __cpp_sized_deallocation
            operator delete(entries, size_t(allocated) * access.m_size, std::align_val_t(access.m_align));
#else
            operator delete(entries, std::align_val_t(access.m_align));
#endif
        } else {
#ifdef __cpp_sized_deallocation
            operator delete(entries, size_t(allocated) * access.m_size);
#else
            operator delete(entries);
#endif
        }
    }
    entries = newEntries;
    allocated = uchar(alloc);
}

char* AutoHashAccess::Span::insert(const AutoHashAccess& access, size_t i)
{
    Q_ASSERT(i < NEntries);
    Q_ASSERT(offsets[i] == UnusedEntry);
    if (nextFree == allocated)
        addStorage(access);
    unsigned char entry = nextFree;
    Q_ASSERT(entry < allocated);
    nextFree = *reinterpret_cast<unsigned char*>(entries + entry * access.m_size);
    offsets[i] = entry;
    return entries + entry * access.m_size;
}

size_t AutoHashAccess::Span::offset(size_t i) const noexcept{
    return offsets[i];
}

bool AutoHashAccess::Span::hasNode(size_t i) const noexcept
{
    return (offsets[i] != UnusedEntry);
}

void AutoHashAccess::Span::erase(const AutoHashAccess& access, size_t bucket, qsizetype* count)
{
    Q_ASSERT(bucket < NEntries);
    Q_ASSERT(offsets[bucket] != UnusedEntry);

    unsigned char entry = offsets[bucket];
    offsets[bucket] = UnusedEntry;

    access.m_keyMetaType.destruct(entries + entry * access.m_size);
    if(access.m_offset2)
        access.eraseSpanEntry(entries + entry * access.m_size + access.m_offset2, count);
    *reinterpret_cast<unsigned char*>(entries + entry * access.m_size) = nextFree;
    nextFree = entry;
}

void AutoHashAccess::Span::moveLocal(size_t from, size_t to) noexcept
{
    Q_ASSERT(offsets[from] != UnusedEntry);
    Q_ASSERT(offsets[to] == UnusedEntry);
    offsets[to] = offsets[from];
    offsets[from] = UnusedEntry;
}
void AutoHashAccess::Span::moveFromSpan(const AutoHashAccess& access, Span &fromSpan, size_t fromIndex, size_t to)
{
    Q_ASSERT(to < NEntries);
    Q_ASSERT(offsets[to] == UnusedEntry);
    Q_ASSERT(fromIndex < NEntries);
    Q_ASSERT(fromSpan.offsets[fromIndex] != UnusedEntry);
    if (nextFree == allocated)
        addStorage(access);
    Q_ASSERT(nextFree < allocated);
    offsets[to] = nextFree;
    char* toEntry = entries + nextFree * access.m_size;
    nextFree = *toEntry;

    size_t fromOffset = fromSpan.offsets[fromIndex];
    fromSpan.offsets[fromIndex] = UnusedEntry;
    char* fromEntry = fromSpan.entries + fromOffset * access.m_size;

    access.m_keyMetaType.construct(toEntry, fromEntry);
    if(access.m_offset2)
        access.copySpanEntry(toEntry + access.m_offset2, fromEntry + access.m_offset2);
    access.m_keyMetaType.destruct(fromEntry);
    if(access.m_offset2)
        access.eraseSpanEntry(fromEntry + access.m_offset2);
    *fromEntry = fromSpan.nextFree;
    fromSpan.nextFree = static_cast<unsigned char>(fromOffset);
}

void AutoHashAccess::QHashData::destroy(const AutoHashAccess& access){
    size_t nSpans = (numBuckets + Span::LocalBucketMask) / Span::NEntries;
    for(size_t i = 0 ; i<nSpans; ++i){
        spans[i].freeData(access);
    }
    delete[] spans;
    spans = nullptr;
    size = 0;
    delete this;
}

AutoHashAccess::QHashData::QHashData(const AutoHashAccess&, size_t reserve)
{
    numBuckets = QHashPrivate::GrowthPolicy::bucketsForCapacity(reserve);
    size_t nSpans = (numBuckets + Span::LocalBucketMask) / Span::NEntries;
    spans = new Span[nSpans];
#if QT_VERSION < QT_VERSION_CHECK(6, 2, 0)
    seed = qGlobalQHashSeed();
#else
    seed = QHashSeed::globalSeed();
#endif
}

AutoHashAccess::QHashData::QHashData(const AutoHashAccess& access, const QHashData &other, size_t reserved)
    : size(other.size),
      numBuckets(other.numBuckets),
      seed(other.seed)
{
    if (reserved)
        numBuckets = QHashPrivate::GrowthPolicy::bucketsForCapacity(qMax(size, reserved));
    bool resized = numBuckets != other.numBuckets;
    size_t nSpans = (numBuckets + Span::LocalBucketMask) / Span::NEntries;
    spans = new Span[nSpans];
    size_t otherNSpans = (other.numBuckets + Span::LocalBucketMask) / Span::NEntries;

    for (size_t s = 0; s < otherNSpans; ++s) {
        const Span &span = other.spans[s];
        for (size_t index = 0; index < Span::NEntries; ++index) {
            if (!span.hasNode(index))
                continue;
            const char* n = span.at(access, index);
            iterator it = resized ? find(access, n) : iterator{ access, this, s*Span::NEntries + index };
            Q_ASSERT(it.isUnused());
            char* newNode = spans[it.span()].insert(access, it.index());
            access.m_keyMetaType.construct(newNode, n);
            if(access.m_offset2>0){
                access.copySpanEntry(reinterpret_cast<char*>(newNode)+access.m_offset2, n+access.m_offset2);
            }
        }
    }
}

AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::find(const AutoHashAccess& access, const void* key) const noexcept
{
    Q_ASSERT(numBuckets > 0);
    size_t hash = access.m_keyHashFunction(key, seed);
    size_t bucket = QHashPrivate::GrowthPolicy::bucketForHash(numBuckets, hash);
    // loop over the buckets until we find the entry we search for
    // or an empty slot, in which case we know the entry doesn't exist
    while (true) {
        // Split the bucket into the indexex of span array, and the local
        // offset inside the span
        size_t span = bucket / Span::NEntries;
        size_t index = bucket & Span::LocalBucketMask;
        Span &s = spans[span];
        size_t offset = s.offset(index);
        if (offset == Span::UnusedEntry) {
            return iterator{ access, this, bucket };
        } else {
            char *n = s.atOffset(access, offset);
            if (access.m_keyMetaType.equals(n, key))
                return iterator{ access, this, bucket };
        }
        bucket = nextBucket(bucket);
    }
}

AutoHashAccess::QHashData::iterator::iterator(const AutoHashAccess& _access, struct QHashData const* _d, size_t _bucket)
    : access(&_access), d(_d), bucket(_bucket) {}
AutoHashAccess::QHashData::iterator::iterator(const iterator& iter) : access(iter.access), d(iter.d), bucket(iter.bucket) {}

AutoHashAccess::QHashData::iterator& AutoHashAccess::QHashData::iterator::operator=(const iterator& iter) {
    access = iter.access;
    d = iter.d;
    bucket = iter.bucket;
    return *this;
}

size_t AutoHashAccess::QHashData::iterator::span() const noexcept { return bucket / Span::NEntries; }
size_t AutoHashAccess::QHashData::iterator::index() const noexcept { return bucket & Span::LocalBucketMask; }
bool AutoHashAccess::QHashData::iterator::isUnused() const noexcept { return !d->spans[span()].hasNode(index()); }

char*AutoHashAccess::QHashData::iterator::node() const noexcept
{
    Q_ASSERT(!isUnused());
    return d->spans[span()].at(*access, index());
}

char* AutoHashAccess::QHashData::iterator::key() const noexcept { return node(); };
char* AutoHashAccess::QHashData::iterator::value() const noexcept { return node() + access->m_offset2; };
bool AutoHashAccess::QHashData::iterator::atEnd() const noexcept { return !d; }


AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::iterator::operator++() noexcept
{
    while (true) {
        ++bucket;
        if (bucket == d->numBuckets) {
            d = nullptr;
            bucket = 0;
            break;
        }
        if (!isUnused())
            break;
    }
    return *this;
}

AutoHashAccess::abstract_iterator::abstract_iterator(const QHashData::iterator& _i)
    : i(_i) {
    i.access->initializeIterator(*this);
}

AutoHashAccess::iterator::iterator(const QHashData::iterator& _i)
    : abstract_iterator(_i) {
}

bool AutoHashAccess::QHashData::iterator::operator==(const iterator& other) const noexcept{
    return d == other.d && bucket == other.bucket;
}

AutoHashAccess::key_iterator::key_iterator(const QHashData::iterator& _i)
    : abstract_iterator(_i) {
}

AutoHashAccess::key_iterator& AutoHashAccess::key_iterator::operator++() noexcept{
    i.access->incrementIterator(*this);
    return *this;
}

AutoHashAccess::key_iterator AutoHashAccess::key_iterator::operator++(int) noexcept{
    AutoHashAccess::key_iterator result{i};
    i.access->incrementIterator(*this);
    return result;
}

bool AutoHashAccess::key_iterator::operator==(const iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

bool AutoHashAccess::key_iterator::operator==(const const_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_iterator::operator==(const key_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_iterator::operator==(const key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_iterator::operator==(const const_key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

AutoHashAccess::const_key_value_iterator::const_key_value_iterator(const QHashData::iterator& _i)
    : abstract_iterator(_i) {
}
AutoHashAccess::const_key_value_iterator::const_key_value_iterator(const key_value_iterator& _i)
    : abstract_iterator(_i) {
}

AutoHashAccess::const_key_value_iterator& AutoHashAccess::const_key_value_iterator::operator++() noexcept{
    i.access->incrementIterator(*this);
    return *this;
}

AutoHashAccess::const_key_value_iterator AutoHashAccess::const_key_value_iterator::operator++(int) noexcept{
    AutoHashAccess::const_key_value_iterator result{i};
    i.access->incrementIterator(*this);
    return result;
}

bool AutoHashAccess::const_key_value_iterator::operator==(const iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

bool AutoHashAccess::const_key_value_iterator::operator==(const const_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_key_value_iterator::operator==(const key_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_key_value_iterator::operator==(const key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_key_value_iterator::operator==(const const_key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

std::pair<const char&,const char&> AutoHashAccess::const_key_value_iterator::operator*() const noexcept{
    return {*i.key(), i.access->iteratorValue(*this)};
}

AutoHashAccess::key_value_iterator::key_value_iterator(const QHashData::iterator& _i)
    : abstract_iterator(_i) {
}

AutoHashAccess::key_value_iterator& AutoHashAccess::key_value_iterator::operator++() noexcept{
    i.access->incrementIterator(*this);
    return *this;
}

AutoHashAccess::key_value_iterator AutoHashAccess::key_value_iterator::operator++(int) noexcept{
    AutoHashAccess::key_value_iterator result{i};
    i.access->incrementIterator(*this);
    return result;
}

bool AutoHashAccess::key_value_iterator::operator==(const iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

bool AutoHashAccess::key_value_iterator::operator==(const const_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_value_iterator::operator==(const key_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_value_iterator::operator==(const key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::key_value_iterator::operator==(const const_key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

std::pair<const char&,char&> AutoHashAccess::key_value_iterator::operator*() const noexcept{
    return {*i.key(), i.access->iteratorValue(*this)};
}

AutoHashAccess::iterator& AutoHashAccess::iterator::operator++() noexcept{
    i.access->incrementIterator(*this);
    return *this;
}

AutoHashAccess::iterator AutoHashAccess::iterator::operator++(int) noexcept{
    AutoHashAccess::iterator result{i};
    i.access->incrementIterator(*this);
    return result;
}

char& AutoHashAccess::iterator::value() const noexcept{
    return i.access->iteratorValue(*this);
}

bool AutoHashAccess::iterator::operator==(const iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

bool AutoHashAccess::iterator::operator==(const const_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::iterator::operator==(const key_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::iterator::operator==(const key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::iterator::operator==(const const_key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

AutoHashAccess::const_iterator::const_iterator(const QHashData::iterator& _i)
    : abstract_iterator(_i) {
}

AutoHashAccess::const_iterator::const_iterator(const iterator& other)
    : abstract_iterator(other) {
}

AutoHashAccess::const_iterator& AutoHashAccess::const_iterator::operator++() noexcept{
    i.access->incrementIterator(*this);
    return *this;
}

AutoHashAccess::const_iterator AutoHashAccess::const_iterator::operator++(int) noexcept{
    AutoHashAccess::const_iterator result{i};
    i.access->incrementIterator(*this);
    return result;
}

const char& AutoHashAccess::const_iterator::value() const noexcept{
    return i.access->iteratorValue(*this);
}

bool AutoHashAccess::const_iterator::operator==(const const_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_iterator::operator==(const iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_iterator::operator==(const key_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_iterator::operator==(const key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }
bool AutoHashAccess::const_iterator::operator==(const const_key_value_iterator& other) const noexcept
{ return i.access->iteratorEquals(*this, other); }

void AutoHashAccess::initializeIterator(abstract_iterator&) const{}

bool AutoHashAccess::iteratorEquals(const abstract_iterator& it1, const abstract_iterator& it2) const{
    return it1.i==it2.i;
}

AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::detachedIterator(const AutoHashAccess& access, iterator other) const noexcept
{
    return iterator{access, this, other.bucket};
}

AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::begin(const AutoHashAccess& access) const noexcept
{
    iterator it{ access, this, 0 };
    if (it.isUnused())
        ++it;
    return it;
}

AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::end(const AutoHashAccess& access) const noexcept
{
    return iterator(access);
}

AutoHashAccess::QHashData::iterator AutoHashAccess::QHashData::erase(const AutoHashAccess& access, iterator it, qsizetype* count)
{
    size_t bucket = it.bucket;
    size_t span = bucket / Span::NEntries;
    size_t index = bucket & Span::LocalBucketMask;
    Q_ASSERT(spans[span].hasNode(index));
    spans[span].erase(access, index, count);
    --size;

    // re-insert the following entries to avoid holes
    size_t hole = bucket;
    size_t next = bucket;
    while (true) {
        next = nextBucket(next);
        size_t nextSpan = next / Span::NEntries;
        size_t nextIndex = next & Span::LocalBucketMask;
        if (!spans[nextSpan].hasNode(nextIndex))
            break;
        size_t hash = access.m_keyHashFunction(spans[nextSpan].at(access, nextIndex), seed);
        size_t newBucket = QHashPrivate::GrowthPolicy::bucketForHash(numBuckets, hash);
        while (true) {
            if (newBucket == next) {
                // nothing to do, item is at the right plae
                break;
            } else if (newBucket == hole) {
                // move into hole
                size_t holeSpan = hole / Span::NEntries;
                size_t holeIndex = hole & Span::LocalBucketMask;
                if (nextSpan == holeSpan) {
                    spans[holeSpan].moveLocal(nextIndex, holeIndex);
                } else {
                    // move between spans, more expensive
                    spans[holeSpan].moveFromSpan(access, spans[nextSpan], nextIndex, holeIndex);
                }
                hole = next;
                break;
            }
            newBucket = nextBucket(newBucket);
        }
    }

    // return correct position of the next element
    if (bucket == numBuckets - 1 || !spans[span].hasNode(index))
        ++it;
    return it;
}

AutoHashAccess::QHashData* AutoHashAccess::QHashData::detached(const AutoHashAccess& access, QHashData* d, size_t size){
    if (!d)
        return new QHashData(access, size);
    QHashData *dd = new QHashData(access, *d, size);
    // QHashData has no destructor freeing the spans; destroy does
    if (!d->ref.deref())
        d->destroy(access);
    return dd;
}

void AutoHashAccess::QHashData::rehash(const AutoHashAccess& access, size_t sizeHint)
{
    if (sizeHint == 0)
        sizeHint = size;
    size_t newBucketCount = QHashPrivate::GrowthPolicy::bucketsForCapacity(sizeHint);

    Span *oldSpans = spans;
    size_t oldBucketCount = numBuckets;
    size_t nSpans = (newBucketCount + Span::LocalBucketMask) / Span::NEntries;
    spans = new Span[nSpans];
    numBuckets = newBucketCount;
    size_t oldNSpans = (oldBucketCount + Span::LocalBucketMask) / Span::NEntries;

    for (size_t s = 0; s < oldNSpans; ++s) {
        Span &span = oldSpans[s];
        for (size_t index = 0; index < Span::NEntries; ++index) {
            if (!span.hasNode(index))
                continue;
            char* n = span.at(access, index);
            iterator it = find(access, n);
            Q_ASSERT(it.isUnused());
            void *newNode = spans[it.span()].insert(access, it.index());
            access.m_keyMetaType.construct(newNode, n);
            if(access.m_offset2)
                access.copySpanEntry(reinterpret_cast<char*>(newNode) + access.m_offset2, n + access.m_offset2);
        }
        span.freeData(access);
    }
    delete[] oldSpans;
}

AutoHashAccess::QHashData::InsertionResult AutoHashAccess::QHashData::findOrInsert(const AutoHashAccess& access, const void*key) noexcept
{
    iterator it{access};
    if (numBuckets > 0) {
        it = find(access, key);
        if (!it.isUnused())
            return { it, true };
    }
    if (shouldGrow()) {
        rehash(access, size + 1);
        it = find(access, key); // need to get a new iterator after rehashing
    }
    Q_ASSERT(it.d);
    Q_ASSERT(it.isUnused());
    spans[it.span()].insert(access, it.index());
    ++size;
    return { it, false };
}

char& AutoHashAccess::iteratorValue(const abstract_iterator& it) const{
    return *it.i.value();
}

void AutoHashAccess::incrementIterator(abstract_iterator& it) const{
    ++it.i;
}

void AutoHashAccess::insert(void* container, const void* key, const void* value){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    detach(map);
    emplace(container, key, value);
}

void AutoHashAccess::emplace(void* container, const void* akey, JNIEnv *env, jobject value){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData*& d = *map;
    if(d){
        auto result = d->findOrInsert(*this, akey);
        jvalue jv;
        jv.l = value;
        if (!result.initialized){
            m_keyMetaType.construct(result.it.key(), akey);
            if(m_offset2){
                void* avalue = result.it.value();
                m_valueMetaType.construct(avalue);
                m_valueExternalToInternalConverter(env, nullptr, jv, avalue, jValueType::l);
            }
        }else if(m_offset2){
            void* avalue = result.it.value();
            m_valueExternalToInternalConverter(env, nullptr, jv, avalue, jValueType::l);
        }
    }
}

void AutoHashAccess::emplace(void* container, const void* akey, const void* value){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData*& d = *map;
    if(d){
        auto result = d->findOrInsert(*this, akey);
        if (!result.initialized){
            m_keyMetaType.construct(result.it.key(), akey);
            if(m_offset2){
                void* avalue = result.it.value();
                m_valueMetaType.construct(avalue, value);
            }
        }else if(m_offset2){
            void* avalue = result.it.value();
            m_valueMetaType.destruct(avalue);
            m_valueMetaType.construct(avalue, value);
        }
    }
}

char* AutoHashAccess::QHashData::findNode(const AutoHashAccess& access, const void *key) const noexcept
{
    if (!size)
        return nullptr;
    iterator it = find(access, key);
    if (it.isUnused())
        return nullptr;
    return it.node();
}

void AutoHashAccess::insert(JNIEnv *env, const ContainerInfo& container, jobject key, jobject value){
    QHashData ** map = reinterpret_cast<QHashData **>(container.container);
    jvalue jv;
    jv.l = key;
    void* akey = nullptr;
    QtJambiScope scope;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        detach(map);
        emplace(container.container, akey, env, value);
    }
}

bool AutoHashAccess::contains(const void* container, const void* key)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    if(d && d->size>0){
        return d->findNode(*this, key) != nullptr;
    }
    return false;
}

jboolean AutoHashAccess::contains(JNIEnv *env, const void* container, jobject key)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    if(d && d->size>0){
        jvalue jv;
        jv.l = key;
        void* akey = nullptr;
        QtJambiScope scope;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            return d->findNode(*this, akey) != nullptr;
        }
    }
    return false;
}

jobject AutoHashAccess::keyBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    key_iterator iter = keyBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::keyEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    key_iterator iter = keyEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::keyValueBegin(JNIEnv * env, const ExtendedContainerInfo& container)
{
    key_value_iterator iter = keyValueBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::keyValueEnd(JNIEnv * env, const ExtendedContainerInfo& container)
{
    key_value_iterator iter = keyValueEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::constKeyValueBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_key_value_iterator iter = constKeyValueBegin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::constKeyValueEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_key_value_iterator iter = constKeyValueEnd(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::begin(JNIEnv * env, const ExtendedContainerInfo& container)
{
    iterator iter = begin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::end(JNIEnv * env, const ExtendedContainerInfo& container)
{
    iterator iter = end(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::find(JNIEnv * env, const ExtendedContainerInfo& container, jobject key)
{
    QHashData ** map = reinterpret_cast<QHashData **>(container.container);
    QHashData* d = *map;
    if (d && d->size>0){
        detach(map);
        d = *map;
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            auto it = d->find(*this, akey);
            if (it.isUnused())
                it = d->end(*this);
            iterator iter(it);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return end(env, container);
}

jobject AutoHashAccess::constBegin(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_iterator iter = begin(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::constEnd(JNIEnv * env, const ConstExtendedContainerInfo& container)
{
    const_iterator iter = end(container.container);
    return createIterator(env, ContainerIterator(std::move(iter), this, container));
}

jobject AutoHashAccess::constFind(JNIEnv * env, const ConstExtendedContainerInfo& container, jobject key)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container.container);
    QHashData* d = *map;
    if (d && d->size>0){
        jvalue jv;
        jv.l = key;
        QtJambiScope scope;
        void* akey = nullptr;
        if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
            auto it = d->find(*this, akey);
            if (it.isUnused())
                it = d->end(*this);
            const_iterator iter(it);
            return createIterator(env, ContainerIterator(std::move(iter), this, container));
        }
    }
    return constEnd(env, container);
}

void AutoHashAccess::clear(JNIEnv *, const ContainerInfo& container)
{
    clear(container.container);
}

bool AutoHashAccess::isDetached(const void* container){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    return map && *map && !(*map)->ref.isShared();
}

void AutoHashAccess::detach(const ContainerInfo& container){
    QHashData ** map = reinterpret_cast<QHashData **>(container.container);
    detach(map);
}

bool AutoHashAccess::isSharedWith(const void* container, const void* container2){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData *const* map2 = reinterpret_cast<QHashData *const*>(container2);
    if(map && map2){
        return (*map)==(*map2);
    }
    return false;
}

void AutoHashAccess::swap(JNIEnv *, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    QHashData *& map = *reinterpret_cast<QHashData **>(container.container);
    QHashData *& map2 = *reinterpret_cast<QHashData **>(container2.container);
    qt_ptr_swap(map, map2);
}

void AutoHashAccess::clear(void* container)
{
    // assign is virtual: AutoMultiHashAccess::assign also reads the size stored behind the data pointer
    struct{
        const QHashData* d = nullptr;
        qsizetype size = 0;
    } empty;
    assign(container, &empty);
}

void* AutoHashAccess::constructContainer(JNIEnv*, void* result, const ConstContainerAndAccessInfo& container) {
    return constructContainer(result, container.container);
}

void* AutoHashAccess::constructContainer(void* result){
    return new(result) const QHashData*(nullptr);
}

void* AutoHashAccess::constructContainer(void* result, const void* container) {
    result = constructContainer(result);
    assign(result, container);
    return result;
}

bool AutoHashAccess::destructContainer(void* container){
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData*& d = *map;
    if (d && !d->ref.deref()){
        d->destroy(*this);
        d = nullptr;
    }
    return true;
}

qsizetype AutoHashAccess::count(JNIEnv *env, const void* container, jobject key)
{
    return contains(env, container, key) ? 1 : 0;
}

jobject AutoHashAccess::key(JNIEnv *env, const void* container, jobject value, jobject defaultKey)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    if(!d || d->size==0)
        return defaultKey;
    jvalue jv;
    jv.l = value;
    QtJambiScope scope;
    void* avalue = nullptr;
    if(m_valueExternalToInternalConverter(env, &scope, jv, avalue, jValueType::l)){
        iterator i{d->begin(*this)};
        while (i != iterator(d->end(*this))) {
            if (m_valueMetaType.equals(&i.value(), avalue)){
                jvalue jv;
                jv.l = nullptr;
                m_keyInternalToExternalConverter(env, nullptr, &i.key(), jv, true);
                return jv.l;
            }
            ++i;
        }
    }
    return defaultKey;
}

const void* AutoHashAccess::value(const void* container, const void* key, const void* defaultValue)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    if(!d || d->size==0)
        return defaultValue;
    QHashData::iterator iter = d->find(*this, key);
    if (!iter.isUnused()){
        return &iterator(iter).value();
    }
    return defaultValue;
}

jobject AutoHashAccess::value(JNIEnv *env, const void* container, jobject key, jobject defaultValue)
{
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    if(!d || d->size==0)
        return defaultValue;
    jvalue jv;
    jv.l = key;
    QtJambiScope scope;
    void* akey = nullptr;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        QHashData::iterator iter = d->find(*this, akey);
        if (!iter.isUnused()){
            jvalue jv;
            jv.l = nullptr;
            m_valueInternalToExternalConverter(env, nullptr, &iterator(iter).value(), jv, true);
            return jv.l;
        }
    }
    return defaultValue;
}

void AutoHashAccess::assign(JNIEnv *, const ContainerInfo& container, const ConstContainerAndAccessInfo& other){
    assign(container.container, other.container);
}

void AutoHashAccess::assign(void* container, const void* other)
{
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData*& d = *map;
    QHashData *const* map2 = reinterpret_cast<QHashData *const*>(other);
    QHashData* d2 = *map2;
    if (d != d2) {
        QHashData *o = d2;
        if (o)
            o->ref.ref();
        if (d && !d->ref.deref()){
            d->destroy(*this);
            d = nullptr;
        }
        d = o;
    }
}

IsBiContainerFunction AutoHashAccess::getIsBiContainerFunction(){
    return ContainerAPI::getAsQHash;
}

size_t AutoHashAccess::sizeOf()const{
    return sizeof(QHash<char,char>);
}

size_t AutoHashAccess::alignOf() const{
    return alignof(QHash<char,char>);
}

bool AutoHashAccess::equal(const void* a, const void* b){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(a);
    QHashData* d = *map;
    QHashData *const* map2 = reinterpret_cast<QHashData *const*>(b);
    QHashData* d2 = *map2;
    if(d==d2)
        return true;
    if(!d && d2)
        return d2->size==0;
    if(!d2 && d)
        return d->size==0;
    if(d->size!=d2->size)
        return false;
    QHashData::iterator end = d->end(*this);
    QHashData::iterator end2 = d2->end(*this);
    for (QHashData::iterator it = d2->begin(*this); it != end2; ++it) {
        QHashData::iterator i = d->find(*this, it.key());
        if (i == end || i.isUnused() || (m_offset2>0 && !equalSpanEntries(i.value(), it.value())))
            return false;
    }
    return true;
}

jboolean AutoHashAccess::equal(JNIEnv *env, const void* container, jobject other)
{
    void* ptr{nullptr};
    // temporary container: QHash is {d}, QMultiHash is {d, size}
    struct{
        QHashData* d = nullptr;
        qsizetype size = 0;
    } tmp;
    bool deleteSet = false;
    if (!(*getIsBiContainerFunction())(env, other, keyMetaType(), valueMetaType(), ptr)) {
        deleteSet = true;
        ptr = &tmp;
        constructContainer(ptr);
        jobject iterator = QtJambiAPI::entrySetIteratorOfJavaMap(env, other);
        while(QtJambiAPI::hasJavaIteratorNext(env, iterator)){
            jobject entry = QtJambiAPI::nextOfJavaIterator(env, iterator);
            jobject key = QtJambiAPI::keyOfJavaMapEntry(env, entry);
            jobject value = QtJambiAPI::valueOfJavaMapEntry(env, entry);
            if(isMulti() && Java::Runtime::Collection::isInstanceOf(env, value)){
                // a Java representation of a multi hash maps each key to a collection of values
                jobject iterator2 = QtJambiAPI::iteratorOfJavaIterable(env, value);
                while(QtJambiAPI::hasJavaIteratorNext(env, iterator2)){
                    insert(env, ContainerInfo{nullptr, ptr}, key, QtJambiAPI::nextOfJavaIterator(env, iterator2));
                }
            }else{
                insert(env, ContainerInfo{nullptr, ptr}, key, value);
            }
        }
    }
    bool result = equal(container, ptr);
    if(deleteSet){
        destructContainer(ptr);
    }
    return result;
}

QMetaType AutoHashAccess::registerContainer(QByteArrayView typeName)
{
    QMetaType newMetaType = QMetaType::fromName(typeName);
    if(!newMetaType.isValid()){
        QSharedPointer<AutoHashAccess> access(dynamic_cast<AutoHashAccess*>(this->clone()), &containerDisposer);
        auto kiface = m_keyMetaType.iface();
        auto viface = m_valueMetaType.iface();
        newMetaType = registerContainerMetaType(typeName,
                                                AutoHashAccess::defaultCtr,
                                                AutoHashAccess::copyCtr,
                                                AutoHashAccess::moveCtr,
                                                AutoHashAccess::dtor,
                                                (kiface->equals
                                                 || (kiface->flags & QMetaType::IsPointer)
                                                 || (kiface->flags & QMetaType::IsEnumeration))
                                                        && (viface->equals
                                                            || (viface->flags & QMetaType::IsPointer)
                                                            || (viface->flags & QMetaType::IsEnumeration)) ? AutoHashAccess::equalsFn : nullptr,
                                                nullptr,
                                                (kiface->debugStream
                                                 || (kiface->flags & QMetaType::IsPointer)
                                                 || (kiface->flags & QMetaType::IsEnumeration))
                                                        && (viface->debugStream
                                                            || (viface->flags & QMetaType::IsPointer)
                                                            || (viface->flags & QMetaType::IsEnumeration)) ? AutoHashAccess::debugStreamFn : nullptr,
                                                (kiface->dataStreamOut
                                                 || (kiface->flags & QMetaType::IsEnumeration))
                                                        && (viface->dataStreamOut
                                                            || (viface->flags & QMetaType::IsEnumeration)) ? AutoHashAccess::dataStreamOutFn : nullptr,
                                                (kiface->dataStreamIn
                                                 || (kiface->flags & QMetaType::IsEnumeration))
                                                        && (viface->dataStreamIn
                                                            || (viface->flags & QMetaType::IsEnumeration)) ? AutoHashAccess::dataStreamInFn : nullptr,
                                                nullptr,
                                                uint(sizeOf()),
                                                ushort(alignOf()),
                                                QMetaType::UnknownType,
                                                QMetaType::NeedsConstruction
                                                   | QMetaType::NeedsDestruction
#if QT_VERSION < QT_VERSION_CHECK(6, 5, 0)
                                                    | QMetaType::MovableType,
#else
                                                    | QMetaType::RelocatableType,
#endif
                                       nullptr,
                                       nullptr,
                                       access);
        if(m_keyHashFunction && m_valueHashFunction){
            insertHashFunctionByMetaType(newMetaType.iface(),
                                            [access]
                                            (const void* ptr, size_t seed)->size_t{
                                                if(ptr){
                                                    QHashData *const* map = reinterpret_cast<QHashData *const*>(ptr);
                                                    QHashData* d = *map;
                                                    size_t hashCode = 0;
                                                    if(d){
                                                        iterator e{d->end(*access)};
                                                        iterator n{d->begin(*access)};
                                                        while (n != e) {
                                                            size_t h = seed ^ (access->m_keyHashFunction(&n.key(), 0) + 0x9e3779b9 + (seed << 6) + (seed >> 2));
                                                            hashCode += h ^ (access->m_valueHashFunction(&n.value(), 0) + 0x9e3779b9 + (h << 6) + (h >> 2));
                                                            ++n;
                                                        }
                                                    }
                                                    return hashCode;
                                                }else{
                                                    return 0;
                                                }
                                            });
        }
#if QT_VERSION >= QT_VERSION_CHECK(6,11,0)
        typedef QMetaAssociation::Iterable AssociativeIterable;
#else
        typedef QAssociativeIterable AssociativeIterable;
#endif
        const QMetaType to = QMetaType::fromType<AssociativeIterable>();
        QMetaType::registerMutableViewFunction([newMetaType](void *src, void *target)->bool{
            new(target) AssociativeIterable(QMetaAssociation(createMetaAssociationInterface(newMetaType)), reinterpret_cast<void **>(src));
            return true;
        }, QMetaType(newMetaType), to);
        QMetaType::registerConverterFunction([newMetaType](const void *src, void *target)->bool{
            new(target) AssociativeIterable(QMetaAssociation(createMetaAssociationInterface(newMetaType)), reinterpret_cast<void const*const*>(src));
            return true;
        }, QMetaType(newMetaType), to);
    }else{
        registerContainerAccess(newMetaType, this);
    }
    return newMetaType;
}

bool AutoHashAccess::isMulti() const{
    return false;
}

QtMetaContainerPrivate::QMetaAssociationInterface* AutoHashAccess::createMetaAssociationInterface(QMetaType newMetaType){
    using namespace QtMetaContainerPrivate;
    QMetaAssociationInterface* metaAssociationInterface{nullptr};
    QtJambiStorage* storage = getQtJambiStorage();
    {
        QReadLocker locker(storage->lock());
        if(storage->metaAssociationsByMetaType().contains(newMetaType.iface()))
            return &storage->metaAssociationsByMetaType()[newMetaType.iface()];
    }
    {
        QWriteLocker locker(storage->lock());
        metaAssociationInterface = &storage->metaAssociationsByMetaType()[newMetaType.iface()];
    }
    QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
    metaAssociationInterface->keyMetaType = access->m_keyMetaType.iface();
    metaAssociationInterface->mappedMetaType = access->m_valueMetaType.iface();
    metaAssociationInterface->iteratorCapabilities = InputCapability | ForwardCapability;
    if(access->isMulti()){
        metaAssociationInterface->sizeFn = [](const void *c) -> qsizetype {
            if(!c)
                return 0;
            AutoMultiHashAccess::MultiHashData const* map = reinterpret_cast<AutoMultiHashAccess::MultiHashData const*>(c);
            return map->m_size;
        };
    }else{
        metaAssociationInterface->sizeFn = [](const void *c) -> qsizetype {
            if(!c)
                return 0;
            QHashData *const* map = reinterpret_cast<QHashData *const*>(c);
            QHashData* d = *map;
            return !d ? 0 : d->size;
        };
    }

    metaAssociationInterface->clearFn = qtjambi_function_pointer<16,void(void *)>([newMetaType](void *c) {
        if(!c)
            return;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return;
        access->clear(c);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createIteratorFn = qtjambi_function_pointer<16,void*(void *,QMetaContainerInterface::Position)>(
                [newMetaType](void *c, QMetaContainerInterface::Position p) -> void* {
                        if(!c)
                            return nullptr;
                        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
                        if(!access)
                            return nullptr;
                        QHashData ** map = reinterpret_cast<QHashData **>(c);
                        access->detach(map);
                        QHashData*& d = *map;
                        switch (p) {
                        case QMetaContainerInterface::AtBegin:
                            return new iterator(d->begin(*access));
                        default:
                            return new iterator(d->end(*access));
                        }
                        return nullptr;
                    }, size_t(newMetaType.iface())
                );
    metaAssociationInterface->destroyConstIteratorFn = [](const void *i) {
                    delete static_cast<const iterator *>(i);
                };
    metaAssociationInterface->compareConstIteratorFn = [](const void *i, const void *j) {
                    return *static_cast<const iterator *>(i) == *static_cast<const iterator *>(j);
                };
    metaAssociationInterface->copyConstIteratorFn = [](void *i, const void *j) {
                    *static_cast<iterator *>(i) = *static_cast<const iterator *>(j);
                };
    metaAssociationInterface->advanceConstIteratorFn = [](void *i, qsizetype step) {
                    iterator& it = *reinterpret_cast<iterator*>(i);
                    if(step>0){
                        for(;step>0; --step)
                            ++it;
                    }
                };
    metaAssociationInterface->diffConstIteratorFn = [](const void *i, const void *j) -> qsizetype {
                    iterator it = *reinterpret_cast<const iterator*>(i);
                    iterator jt = *reinterpret_cast<const iterator*>(j);
                    iterator end(*it.i.access);
                    if(it==jt || it==end)
                        return 0;
                    int counter = 0;
                    while(it!=jt){
                        ++counter;
                        ++it;
                        if(it==end && jt!=end)
                            return 0;
                    }
                    return counter;
                };
    metaAssociationInterface->createConstIteratorFn = qtjambi_function_pointer<16,void*(const void *,QMetaContainerInterface::Position)>(
                [newMetaType](const void *c, QMetaContainerInterface::Position p) -> void* {
                        if(!c)
                            return nullptr;
                        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
                        if(!access)
                            return nullptr;
                        QHashData *const* map = reinterpret_cast<QHashData *const*>(c);
                        QHashData* d = *map;
                        if(d){
                            switch (p) {
                            case QMetaContainerInterface::AtBegin:
                                return new iterator(d->begin(*access));
                            default:
                                return new iterator(d->end(*access));
                            }
                        }
                        return new iterator(*access);
                    }, size_t(newMetaType.iface())
                );
    metaAssociationInterface->destroyIteratorFn = metaAssociationInterface->destroyConstIteratorFn;
    metaAssociationInterface->compareIteratorFn = metaAssociationInterface->compareConstIteratorFn;
    metaAssociationInterface->copyIteratorFn = metaAssociationInterface->copyConstIteratorFn;
    metaAssociationInterface->advanceIteratorFn = metaAssociationInterface->advanceConstIteratorFn;
    metaAssociationInterface->diffIteratorFn = metaAssociationInterface->diffConstIteratorFn;
    metaAssociationInterface->insertKeyFn = qtjambi_function_pointer<16,void(void *, const void *)>([newMetaType](void *c, const void *k) {
        if(!c)
            return;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return;
        QHashData ** map = reinterpret_cast<QHashData **>(c);
        access->detach(map);
        access->emplace(c, k, nullptr);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->removeKeyFn = qtjambi_function_pointer<16,void(void *, const void *)>([newMetaType](void *c, const void *k) {
        if(!c)
            return;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return;
        QHashData ** map = reinterpret_cast<QHashData **>(c);
        QHashData*& d = *map;
        if(!d || d->size==0)
            return;
        auto it = d->find(*access, k);
        access->detach(map);
        it = d->detachedIterator(*access, it);

        if (!it.isUnused()){
            qsizetype count = 0;
            d->erase(*access, it, &count);
            if(access->isMulti())
                reinterpret_cast<AutoMultiHashAccess::MultiHashData*>(c)->m_size -= count;
        }
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->containsKeyFn = qtjambi_function_pointer<16,bool(const void *, const void*)>([newMetaType](const void *c, const void* k) -> bool {
        if(!c)
            return false;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return false;
        QHashData *const* map = reinterpret_cast<QHashData *const*>(c);
        QHashData* d = *map;
        return d && d->findNode(*access, k) != nullptr;
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->mappedAtKeyFn = access->isMulti() ? QMetaAssociationInterface::MappedAtKeyFn(nullptr) : qtjambi_function_pointer<16,void(const void *, const void *, void *)>([newMetaType](const void *c, const void *k, void *r) {
        if(!c)
            return;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return;
        QHashData *const* map = reinterpret_cast<QHashData *const*>(c);
        QHashData* d = *map;
        if(!d || d->size==0)
            return;
        QHashData::iterator iter = d->find(*access, k);
        if (!iter.isUnused()){
            access->m_valueMetaType.destruct(r);
            access->m_valueMetaType.construct(r, &iterator(iter).value());
        }
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->setMappedAtKeyFn = access->isMulti() ? QMetaAssociationInterface::SetMappedAtKeyFn(nullptr) : qtjambi_function_pointer<16,void(void *, const void *, const void *)>([newMetaType](void *c, const void *k, const void *r) {
        if(!c)
            return;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return;
        QHashData ** map = reinterpret_cast<QHashData **>(c);
        access->detach(map);
        access->emplace(c, k, r);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createIteratorAtKeyFn = qtjambi_function_pointer<16,void*(void *, const void *)>([newMetaType](void *c, const void *k) ->void* {
        if(!c)
            return nullptr;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return nullptr;
        QHashData ** map = reinterpret_cast<QHashData **>(c);
        access->detach(map);
        QHashData*& d = *map;
        // find returns an unused bucket for a missing key; return end() instead
        QHashData::iterator it = d->find(*access, k);
        return new iterator(it.isUnused() ? d->end(*access) : it);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->createConstIteratorAtKeyFn = qtjambi_function_pointer<16,void*(const void *, const void *)>([newMetaType](const void *c, const void *k) ->void* {
        if(!c)
            return nullptr;
        QSharedPointer<class AutoHashAccess> access = getHashAccess(newMetaType.iface());
        if(!access)
            return nullptr;
        QHashData *const* map = reinterpret_cast<QHashData *const*>(c);
        QHashData* d = *map;
        if(!d || d->size==0)
            return new iterator(*access);
        // find returns an unused bucket for a missing key; return end() instead
        QHashData::iterator it = d->find(*access, k);
        return new iterator(it.isUnused() ? d->end(*access) : it);
    }, size_t(newMetaType.iface()));
    metaAssociationInterface->keyAtIteratorFn = [](const void *i, void *k) {
        const iterator* it = reinterpret_cast<const iterator*>(i);
        it->i.access->m_keyMetaType.destruct(k);
        it->i.access->m_keyMetaType.construct(k, &it->key());
    };
    metaAssociationInterface->keyAtConstIteratorFn = metaAssociationInterface->keyAtIteratorFn;
    metaAssociationInterface->mappedAtIteratorFn = [](const void *i, void *k) {
        const iterator* it = reinterpret_cast<const iterator*>(i);
        it->i.access->m_valueMetaType.destruct(k);
        it->i.access->m_valueMetaType.construct(k, &it->value());
    };
    metaAssociationInterface->mappedAtConstIteratorFn = metaAssociationInterface->mappedAtIteratorFn;
    metaAssociationInterface->setMappedAtIteratorFn = [](const void *i, const void *v) {
        const iterator* it = reinterpret_cast<const iterator*>(i);
        it->i.access->m_valueMetaType.destruct(&it->value());
        it->i.access->m_valueMetaType.construct(&it->value(), v);
    };
    metaAssociationInterface->eraseKeyAtIteratorFn = [](void *c, const void *i) {
        const iterator* it = reinterpret_cast<const iterator*>(i);
        AutoHashAccess* access = const_cast<AutoHashAccess*>(it->i.access.get());
        QHashData ** map = reinterpret_cast<QHashData **>(c);
        QHashData*& d = *map;
        access->detach(map);
        QHashData::iterator _i = d->detachedIterator(*access, it->i);
        if (!_i.isUnused()){
            qsizetype count = 0;
            d->erase(*access, _i, &count);
            if(access->isMulti())
                reinterpret_cast<AutoMultiHashAccess::MultiHashData*>(c)->m_size -= count;
        }
    };
    return metaAssociationInterface;
}


ContainerAndAccessInfo AutoHashAccess::keys(JNIEnv *env, const ConstContainerInfo& container)
{
    ContainerAndAccessInfo result;
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container.container);
    QHashData* d = *map;
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_keyMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_keyMetaType,
                m_keyMetaType.alignOf(),
                m_keyMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_keyMetaType),
                m_keyHashFunction,
                m_keyInternalToExternalConverter,
                m_keyExternalToInternalConverter,
                m_keyNestedContainerAccess,
                m_keyOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        qsizetype idx = listAccess->size(env, result.container);
        if(d && d->size>0){
            iterator e{d->end(*this)};
            iterator n{d->begin(*this)};
            while (n != e) {
                if(listAccess->append(result.container, &n.key())){
                    idx++;
                }else{
                    jvalue jv;
                    jv.l = nullptr;
                    m_keyInternalToExternalConverter(env, nullptr, &n.key(), jv, true);
                    listAccess->insert(env, result, idx++, 1, jv.l);
                }
                ++n;
            }
        }
    }
    return result;
}

ContainerAndAccessInfo AutoHashAccess::keys(JNIEnv *env, const ConstContainerInfo& container, jobject value)
{
    ContainerAndAccessInfo result;
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container.container);
    QHashData* d = *map;
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_keyMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_keyMetaType,
                m_keyMetaType.alignOf(),
                m_keyMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_keyMetaType),
                m_keyHashFunction,
                m_keyInternalToExternalConverter,
                m_keyExternalToInternalConverter,
                m_keyNestedContainerAccess,
                m_keyOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        QtJambiScope scope;
        jvalue _value;
        void *_qvaluePtr;
        _value.l = value;
        _qvaluePtr = nullptr;
        qsizetype idx = listAccess->size(env, result.container);
        if(d && d->size>0 && m_valueExternalToInternalConverter(env, &scope, _value, _qvaluePtr, jValueType::l)){
            iterator e{d->end(*this)};
            iterator n{d->begin(*this)};
            while (n != e) {
                if(m_valueMetaType.equals(&n.value(), _qvaluePtr)){
                    if(listAccess->append(result.container, &n.key())){
                        idx++;
                    }else{
                        jvalue jv;
                        jv.l = nullptr;
                        m_keyInternalToExternalConverter(env, nullptr, &n.key(), jv, true);
                        listAccess->insert(env, result, idx++, 1, jv.l);
                    }
                }
                ++n;
            }
        }
    }
    return result;
}

qsizetype AutoHashAccess::remove(JNIEnv *env, const ContainerInfo& container, jobject key)
{
    QHashData ** map = reinterpret_cast<QHashData **>(container.container);
    QHashData*& d = *map;
    if(!d || d->size==0)
        return 0;
    jvalue jv;
    jv.l = key;
    QtJambiScope scope;
    void* akey = nullptr;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        auto oldSize = d->size;
        auto it = d->find(*this, akey);
        detach(map);
        it = d->detachedIterator(*this, it);

        if (!it.isUnused()){
            d->erase(*this, it);
        }
        return oldSize - d->size;
    }
    return 0;
}

jobject AutoHashAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key)
{
    QHashData ** map = reinterpret_cast<QHashData **>(container.container);
    QHashData*& d = *map;
    jvalue jv;
    jv.l = key;
    QtJambiScope scope;
    void* akey = nullptr;
    if(m_keyExternalToInternalConverter(env, &scope, jv, akey, jValueType::l)){
        detach(map);
        auto it = d->find(*this, akey);
        detach(map);
        it = d->detachedIterator(*this, it);

        if (!it.isUnused()){
            jvalue jv;
            jv.l = nullptr;
            m_valueInternalToExternalConverter(env, nullptr, it.value(), jv, true);
            d->erase(*this, it);
            return jv.l;
        }
    }
    return nullptr;
}

ContainerAndAccessInfo AutoHashAccess::values(JNIEnv *env, const ConstContainerInfo& container)
{
    ContainerAndAccessInfo result;
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container.container);
    AbstractListAccess* listAccess{nullptr};
    {
        auto containerAccess = createContainerAccess(SequentialContainerType::QList, m_valueMetaType);
        if(containerAccess && containerAccess->isList())
            listAccess = static_cast<AbstractListAccess*>(containerAccess);
        else{
            containerAccess = createContainerAccess(
                env,
                SequentialContainerType::QList,
                m_valueMetaType,
                m_valueMetaType.alignOf(),
                m_valueMetaType.sizeOf(),
                AbstractContainerAccess::isPointerType(m_valueMetaType),
                m_valueHashFunction,
                m_valueInternalToExternalConverter,
                m_valueExternalToInternalConverter,
                m_valueNestedContainerAccess,
                m_valueOwnerFunction
                );
            if(containerAccess && containerAccess->isList())
                listAccess = static_cast<AbstractListAccess*>(containerAccess);
        }
    }
    if(listAccess){
        result.container = listAccess->createContainer();
        result.object = ContainerAPI::objectFromQList(env, result.container, listAccess);
        result.access = listAccess;
        QHashData* d = *map;
        qsizetype idx = listAccess->size(env, result.container);
        if(d && d->size>0){
            iterator e{d->end(*this)};
            iterator n{d->begin(*this)};
            while (n != e) {
                if(listAccess->append(result.container, &n.value())){
                    idx++;
                }else{
                    jvalue jv;
                    jv.l = nullptr;
                    m_valueInternalToExternalConverter(env, nullptr, &n.value(), jv, true);
                    listAccess->insert(env, result, idx++, 1, jv.l);
                }
                ++n;
            }
        }
    }
    return result;
}

jobject AutoHashAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    if(m_offset2){
        return QtJambiAPI::convertHashIteratorToJavaObject(env,
                                                           new Iter(std::move(iter)),
                                                           QtJambiAPI::deletePointer<Iter>,
                                                           new AutoAssociativeConstIteratorAccess<AutoHashAccess,Iter>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
    }else{
        return QtJambiAPI::convertSetIteratorToJavaObject(env,
                                                          new Iter(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iter>,
                                                          new AutoSequentialConstIteratorAccess<AutoHashAccess,Iter>(m_keyInternalToExternalConverter,
                                                                      m_keyMetaType,
                                                                      m_keyHashFunction,
                                                                      m_keyNestedContainerAccess,
                                                                      m_keyOwnerFunction,
                                                                      m_keyDataType));
    }
}

jobject AutoHashAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    QSharedPointer<QtJambiLink> link = iter.storage().link();
    if(m_offset2){
        return QtJambiPrivate::convertHashIteratorToJavaObject(env, link,
                                                               new Iter(std::move(iter)),
                                                               QtJambiAPI::deletePointer<Iter>,
                                                               new AutoAssociativeIteratorAccess<AutoHashAccess,Iter>(m_valueInternalToExternalConverter,m_valueExternalToInternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
    }else{
        return QtJambiPrivate::convertSetIteratorToJavaObject(env, link,
                                                              new Iter(std::move(iter)),
                                                              QtJambiAPI::deletePointer<Iter>,
                                                              new AutoSequentialIteratorAccess<AutoHashAccess,Iter>(m_keyInternalToExternalConverter,
                                                                 m_keyExternalToInternalConverter,
                                                                 m_keyMetaType,
                                                                 m_keyHashFunction,
                                                                 m_keyNestedContainerAccess,
                                                                 m_keyOwnerFunction,
                                                                 m_keyDataType));
    }
}

jobject AutoHashAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    QSharedPointer<QtJambiLink> link = iter.storage().link();
    return QtJambiPrivate::convertHashKeyValueIteratorToJavaObject(env, link,
                                                                   new Iter(std::move(iter)),
                                                                   QtJambiAPI::deletePointer<Iter>,
                                                                   new AutoAssociativeIteratorAccess<AutoHashAccess,Iter,AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator>(m_valueInternalToExternalConverter,m_valueExternalToInternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoHashAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    return QtJambiAPI::convertHashKeyValueIteratorToJavaObject(env,
                                                               new Iter(std::move(iter)),
                                                               QtJambiAPI::deletePointer<Iter>,
                                                               new AutoAssociativeConstIteratorAccess<AutoHashAccess,Iter,AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jobject AutoHashAccess::createIterator(JNIEnv * env, ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, key_iterator>&& iter)
{
    using Iter = std::remove_reference_t<decltype(iter)>;
    return QtJambiAPI::convertHashKeyIteratorToJavaObject(env,
                                                          new Iter(std::move(iter)),
                                                          QtJambiAPI::deletePointer<Iter>,
                                                          new AutoAssociativeConstIteratorAccess<AutoHashAccess,Iter,AbstractSequentialConstIteratorAccess::IteratorType::key_iterator>(m_valueInternalToExternalConverter,m_keyInternalToExternalConverter,m_keyMetaType,m_valueMetaType));
}

jboolean AutoHashAccess::iteratorEquals(JNIEnv *, const void* ptr, AbstractSequentialConstIteratorAccess::IteratorType iteratorType, const ConstContainerAndAccessInfo& ptr2){
    if(ptr2.access->isSequentialConstIterator() && ptr2.access->isAutoAccess()){
        AbstractSequentialConstIteratorAccess::IteratorType iteratorType2 = static_cast<AbstractSequentialConstIteratorAccess*>(ptr2.access)->iteratorType();
        switch(iteratorType){
        case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
            using Iter1 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
            switch(iteratorType2){
            case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
                using Iter2 = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
                return *reinterpret_cast<const Iter1*>(ptr)==*reinterpret_cast<const Iter2*>(ptr2.container);
            }break;
            default:
                break;
            }
        }break;
        default:
            break;
        }
    }
    return false;
}

void* AutoHashAccess::asIterator(void* iter, AbstractSequentialConstIteratorAccess::IteratorType iteratorType){
    switch(iteratorType){
    case AbstractSequentialConstIteratorAccess::IteratorType::const_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::const_key_value_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerClone<AutoHashAccess>, const_key_value_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    case AbstractSequentialConstIteratorAccess::IteratorType::key_value_iterator: {
        using Iterator = ContainerIterator<QtJambiPrivate::ContainerAccessLink<AutoHashAccess>, key_value_iterator>;
        return &reinterpret_cast<Iterator*>(iter)->iterator();
    }break;
    default:
        return nullptr;
    }
}

bool AutoHashAccess::findIterator(const void* iter, AbstractSequentialConstIteratorAccess::IteratorType iteratorType, const std::type_info& typeId, void* output){
    Q_UNUSED(iter)
    Q_UNUSED(iteratorType)
    Q_UNUSED(typeId)
    Q_UNUSED(output)
    return false;
}

qsizetype AutoHashAccess::capacity(JNIEnv *, const void* container){
    QHashData *const* map = reinterpret_cast<QHashData *const*>(container);
    QHashData* d = *map;
    // like QHash::capacity
    return d ? qsizetype(d->numBuckets >> 1) : 0;
}
void AutoHashAccess::reserve(JNIEnv *env, const ContainerInfo& container, qsizetype asize){
    Q_UNUSED(env)
    reserve(container.container, asize);
}

void AutoHashAccess::reserve(void* container, qsizetype size) {
    QHashData ** map = reinterpret_cast<QHashData **>(container);
    QHashData*& d = *map;
    // like QHash::reserve; reserve(0) is used by squeeze
    if (size && d && qsizetype(d->numBuckets >> 1) >= size)
        return;
    if (isDetached(container))
        d->rehash(*this, size_t(size));
    else
        d = QHashData::detached(*this, d, size_t(size));
}

void AutoHashAccess::eraseSpanEntry(char* value, qsizetype*) const{
    m_valueMetaType.destruct(value);
}

void AutoHashAccess::copySpanEntry(char* value1, const char* value2) const{
    m_valueMetaType.construct(value1, value2);
}

bool AutoHashAccess::equalSpanEntries(const char* value1, const char* value2) const{
    return m_valueMetaType.equals(value1, value2);
}

KeyPointerRCAutoHashAccess::KeyPointerRCAutoHashAccess(KeyPointerRCAutoHashAccess& other)
    : AutoHashAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* KeyPointerRCAutoHashAccess::asRC() {return this;}

KeyPointerRCAutoHashAccess* KeyPointerRCAutoHashAccess::clone(){
    return new KeyPointerRCAutoHashAccess(*this);
}

void KeyPointerRCAutoHashAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject set = Java::Runtime::HashSet::newInstance(env);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        auto content = iterator->next();
        jobject obj{nullptr};
        switch(keyType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.first))){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(keyMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    obj = resolver(env, content.first, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.first)){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        if(obj)
            QtJambiAPI::addToJavaCollection(env, set, obj);
    }
    clearRC(env, container.object);
    addAllRC(env, container.object, set);
}

void KeyPointerRCAutoHashAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoHashAccess::swap(env, container, container2);
    if(KeyPointerRCAutoHashAccess* access = dynamic_cast<KeyPointerRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void KeyPointerRCAutoHashAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoHashAccess::assign(env, container, container2);
    if(KeyPointerRCAutoHashAccess* access = dynamic_cast<KeyPointerRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void KeyPointerRCAutoHashAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoHashAccess::clear(env, container);
    clearRC(env, container.object);
}

void KeyPointerRCAutoHashAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoHashAccess::insert(env, container, key, value);
    addUniqueRC(env, container.object, key);
}

qsizetype KeyPointerRCAutoHashAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoHashAccess::remove(env, container, key);
    removeRC(env, container.object, key, result);
    return result;
}

jobject KeyPointerRCAutoHashAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoHashAccess::take(env, container, key);
    removeRC(env, container.object, key);
    return result;
}

ValuePointerRCAutoHashAccess::ValuePointerRCAutoHashAccess(ValuePointerRCAutoHashAccess& other)
    : AutoHashAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* ValuePointerRCAutoHashAccess::asRC() {return this;}

ValuePointerRCAutoHashAccess* ValuePointerRCAutoHashAccess::clone(){
    return new ValuePointerRCAutoHashAccess(*this);
}

void ValuePointerRCAutoHashAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject set = Java::Runtime::HashSet::newInstance(env);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        auto content = iterator->next();
        jobject obj{nullptr};
        switch(valueType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.second))){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(valueMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    obj = resolver(env, content.second, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.second)){
                obj = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        if(obj)
            QtJambiAPI::addToJavaCollection(env, set, obj);
    }
    clearRC(env, container.object);
    addAllRC(env, container.object, set);
}

void ValuePointerRCAutoHashAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoHashAccess::swap(env, container, container2);
    if(ValuePointerRCAutoHashAccess* access = dynamic_cast<ValuePointerRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void ValuePointerRCAutoHashAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoHashAccess::assign(env, container, container2);
    if(ValuePointerRCAutoHashAccess* access = dynamic_cast<ValuePointerRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void ValuePointerRCAutoHashAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoHashAccess::clear(env, container);
    clearRC(env, container.object);
}

void ValuePointerRCAutoHashAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    jobject oldValue = AutoHashAccess::value(env, container.container, key, nullptr);
    AutoHashAccess::insert(env, container, key, value);
    removeRC(env, container.object, oldValue);
    addRC(env, container.object, value);
}

qsizetype ValuePointerRCAutoHashAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    jobject oldValue = AutoHashAccess::value(env, container.container, key, nullptr);
    qsizetype result = AutoHashAccess::remove(env, container, key);
    if(result>0){
        removeRC(env, container.object, oldValue);
    }
    return result;
}

jobject ValuePointerRCAutoHashAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoHashAccess::take(env, container, key);
    removeRC(env, container.object, result);
    return result;
}

PointersRCAutoHashAccess::PointersRCAutoHashAccess(PointersRCAutoHashAccess& other)
    : AutoHashAccess(other), ReferenceCountingMapContainer(other) {}

AbstractReferenceCountingContainer* PointersRCAutoHashAccess::asRC() {return this;}

PointersRCAutoHashAccess* PointersRCAutoHashAccess::clone(){
    return new PointersRCAutoHashAccess(*this);
}

void PointersRCAutoHashAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    JniLocalFrame frame(env, 200);
    jobject map = Java::QtJambi::ReferenceUtility$RCMap::newInstance(env);
    auto iterator = constKeyValueIterator(container.container);
    while(iterator->hasNext()){
        auto content = iterator->next();
        jobject key{nullptr};
        switch(keyType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.first))){
                key = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(keyMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    key = resolver(env, content.first, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.first)){
                key = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        jobject value{nullptr};
        switch(valueType()){
        case PointerToQObject:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findLinkForQObject(reinterpret_cast<const QObject*>(content.second))){
                value = link->getJavaObjectLocalRef(env);
            }
            break;
        case FunctionPointer:
            if(const std::type_info* typeId = getTypeByMetaType(valueMetaType())){
                if(FunctionalResolver resolver = registeredFunctionalResolver(*typeId)){
                    bool success = false;
                    value = resolver(env, content.second, &success);
                    break;
                }
            }
            Q_FALLTHROUGH();
        case Pointer:
            if(QSharedPointer<QtJambiLink> link = QtJambiLink::findFirstLinkForPointer(content.second)){
                value = link->getJavaObjectLocalRef(env);
            }
            break;
        default:
            break;
        }
        Java::Runtime::Map::put(env, map, key, value);
    }
    clearRC(env, container.object);
    putAllRC(env, container.object, map);
}

void PointersRCAutoHashAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoHashAccess::swap(env, container, container2);
    if(PointersRCAutoHashAccess* access = dynamic_cast<PointersRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void PointersRCAutoHashAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoHashAccess::assign(env, container, container2);
    if(PointersRCAutoHashAccess* access = dynamic_cast<PointersRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void PointersRCAutoHashAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoHashAccess::clear(env, container);
    clearRC(env, container.object);
}

void PointersRCAutoHashAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoHashAccess::insert(env, container, key, value);
    putRC(env, container.object, key, value);
}

qsizetype PointersRCAutoHashAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoHashAccess::remove(env, container, key);
    if(result>0){
        removeRC(env, container.object, key);
    }
    return result;
}

jobject PointersRCAutoHashAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoHashAccess::take(env, container, key);
    removeRC(env, container.object, key);
    return result;
}

NestedPointersRCAutoHashAccess::NestedPointersRCAutoHashAccess(NestedPointersRCAutoHashAccess& other)
    : AutoHashAccess(other), ReferenceCountingSetContainer() {}

AbstractReferenceCountingContainer* NestedPointersRCAutoHashAccess::asRC() {return this;}

NestedPointersRCAutoHashAccess* NestedPointersRCAutoHashAccess::clone(){
    return new NestedPointersRCAutoHashAccess(*this);
}

void NestedPointersRCAutoHashAccess::updateRC(JNIEnv * env, const ContainerInfo& container){
    if(size(env, container.container)==0){
        clearRC(env, container.object);
    }else{
        JniLocalFrame frame(env, 200);
        jobject set = Java::Runtime::HashSet::newInstance(env);
        auto access1 = keyNestedContainerAccess();
        auto access2 = valueNestedContainerAccess();
        auto iterator = constKeyValueIterator(container.container);
        while(iterator->hasNext()){
            auto current = iterator->next();
            unfoldAndAddContainer(env, set, current.first, keyType(), keyMetaType(), access1);
            unfoldAndAddContainer(env, set, current.second, valueType(), valueMetaType(), access2);
        }
        if(access1)
            access1->dispose();
        if(access2)
            access2->dispose();
        addAllRC(env, container.object, set);
    }
}

void NestedPointersRCAutoHashAccess::swap(JNIEnv * env, const ContainerInfo& container, const ContainerAndAccessInfo& container2){
    AutoHashAccess::swap(env, container, container2);
    if(NestedPointersRCAutoHashAccess* access = dynamic_cast<NestedPointersRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            swapRC(env, container, container2);
    }else{
        updateRC(env, container);
    }
}

void NestedPointersRCAutoHashAccess::assign(JNIEnv * env, const ContainerInfo& container, const ConstContainerAndAccessInfo& container2){
    AutoHashAccess::assign(env, container, container2);
    if(NestedPointersRCAutoHashAccess* access = dynamic_cast<NestedPointersRCAutoHashAccess*>(container2.access)){
        if(access!=this)
            assignRC(env, container.object, container2.object);
    }else{
        updateRC(env, container);
    }
}

void NestedPointersRCAutoHashAccess::clear(JNIEnv * env, const ContainerInfo& container) {
    AutoHashAccess::clear(env, container);
    clearRC(env, container.object);
}

void NestedPointersRCAutoHashAccess::insert(JNIEnv * env, const ContainerInfo& container, jobject key, jobject value) {
    AutoHashAccess::insert(env, container, key, value);
    addNestedValueRC(env, container.object, keyType(), hasKeyNestedPointers(), key);
    addNestedValueRC(env, container.object, valueType(), hasValueNestedPointers(), value);
}

qsizetype NestedPointersRCAutoHashAccess::remove(JNIEnv * env, const ContainerInfo& container, jobject key) {
    qsizetype result = AutoHashAccess::remove(env, container, key);
    if(result>0){
        removeRC(env, container.object, key);
    }
    return result;
}

jobject NestedPointersRCAutoHashAccess::take(JNIEnv *env, const ContainerInfo& container, jobject key) {
    jobject result = AutoHashAccess::take(env, container, key);
    removeRC(env, container.object, key);
    return result;
}

template QTJAMBI_EXPORT QHashAccess<qint32,QByteArray>* QHashAccess<qint32,QByteArray>::newInstance();
template QTJAMBI_EXPORT QHashAccess<QByteArray,QByteArray>* QHashAccess<QByteArray,QByteArray>::newInstance();

AbstractHashAccess* createHashAccess(const QMetaType& memberMetaType1, const QMetaType& memberMetaType2){
#if defined(Q_CC_MSVC) || defined(_LIBCPP_VERSION) || !defined(Q_OS_WIN)
    switch(memberMetaType1.id()){
    case QMetaType::Type::Bool:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char:
    case QMetaType::SChar:
    case QMetaType::UChar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Short:
    case QMetaType::UShort:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Int:
    case QMetaType::UInt:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            return QHashAccess<qint32,QByteArray>::newInstance();
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Double:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Float:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QChar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char16:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::Char32:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QString:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            return QHashAccess<QString,QVariant>::newInstance();
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QByteArray:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            return QHashAccess<QByteArray,QByteArray>::newInstance();
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QVariant:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    case QMetaType::QObjectStar:
        switch(memberMetaType2.id()){
        case QMetaType::Type::Bool:
            break;
        case QMetaType::Char:
        case QMetaType::SChar:
        case QMetaType::UChar:
            break;
        case QMetaType::Short:
        case QMetaType::UShort:
            break;
        case QMetaType::Int:
        case QMetaType::UInt:
            break;
        case QMetaType::LongLong:
        case QMetaType::ULongLong:
            break;
        case QMetaType::Double:
            break;
        case QMetaType::Float:
            break;
        case QMetaType::QChar:
            break;
        case QMetaType::Char16:
            break;
        case QMetaType::Char32:
            break;
        case QMetaType::QString:
            break;
        case QMetaType::QByteArray:
            break;
        case QMetaType::QVariant:
            break;
        case QMetaType::QObjectStar:
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
#else
    Q_UNUSED(memberMetaType1)
    Q_UNUSED(memberMetaType2)
#endif
    return nullptr;
}