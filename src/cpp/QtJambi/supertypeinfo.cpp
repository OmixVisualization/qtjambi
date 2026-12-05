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

void resolveClasses(JNIEnv *env, QByteArrayView signature, QList<jclass> &argumentTypes){
    int arrayDepth = 0;
    while(!signature.isEmpty()){
        QChar c = signature.front();
        if(c==QLatin1Char('[')){
            ++arrayDepth;
            signature = signature.mid(1);
        }else{
            jclass cls;
            if(c==QLatin1Char('L')){
                signature = signature.mid(1);
                auto idx = signature.indexOf(';');
                Q_ASSERT(idx>0);
                QByteArrayView className = signature.mid(0, idx);
                cls = resolveClass(env, className);
                signature = signature.mid(idx+1);
            }else{
                signature = signature.mid(1);
                if(c==QLatin1Char('I')){
                    cls = JavaAPI::resolveClass(env, "int");
                }else if(c==QLatin1Char('J')){
                    cls = JavaAPI::resolveClass(env, "long");
                }else if(c==QLatin1Char('S')){
                    cls = JavaAPI::resolveClass(env, "short");
                }else if(c==QLatin1Char('B')){
                    cls = JavaAPI::resolveClass(env, "byte");
                }else if(c==QLatin1Char('D')){
                    cls = JavaAPI::resolveClass(env, "double");
                }else if(c==QLatin1Char('F')){
                    cls = JavaAPI::resolveClass(env, "float");
                }else if(c==QLatin1Char('Z')){
                    cls = JavaAPI::resolveClass(env, "boolean");
                }else if(c==QLatin1Char('C')){
                    cls = JavaAPI::resolveClass(env, "char");
                }else{
                    cls = nullptr;
                    Q_ASSERT(false);
                }
            }
            if(arrayDepth>0){
                cls = getArrayClass(env, cls, arrayDepth);
                arrayDepth = 0;
            }
            argumentTypes << cls;
        }
    }
}

SuperTypeInfo::SuperTypeInfo(  const char* _qtName,
                jclass _javaClass,
                size_t _size,
                size_t _alignment,
                bool _hasShell,
                size_t _offset,
                const QVector<ResolvedConstructorInfo>& _constructorInfos,
                RegistryAPI::DestructorFn _destructor,
                PtrOwnerFunction _ownerFunction,
                const std::type_info& typeId,
                char const* _iid)
    : m_qtName(_qtName),
      m_javaClass(_javaClass),
      m_size(_size),
      m_alignment(_alignment),
      m_hasShell(_hasShell),
      m_offset(_offset),
      m_constructorInfos(_constructorInfos),
      m_destructor(_destructor),
      m_ownerFunction(_ownerFunction),
      m_typeId(&typeId),
      m_iid(_iid)
{}

SuperTypeInfo::SuperTypeInfo()
    : m_qtName(nullptr),
      m_javaClass(nullptr),
      m_size(0),
      m_alignment(0),
      m_hasShell(false),
      m_offset(0),
      m_constructorInfos(),
      m_destructor(nullptr),
      m_ownerFunction(nullptr),
      m_typeId(nullptr),
      m_iid(nullptr)
{}

SuperTypeInfo::SuperTypeInfo(  const SuperTypeInfo& other )
    : m_qtName(other.m_qtName),
      m_javaClass(other.m_javaClass),
      m_size(other.m_size),
      m_alignment(other.m_alignment),
      m_hasShell(other.m_hasShell),
      m_offset(other.m_offset),
      m_constructorInfos(other.m_constructorInfos),
      m_destructor(other.m_destructor),
      m_ownerFunction(other.m_ownerFunction),
      m_typeId(other.m_typeId),
      m_iid(other.m_iid)
{}

SuperTypeInfo& SuperTypeInfo::operator=(  const SuperTypeInfo& other )
{
      m_qtName = other.m_qtName;
      m_javaClass = other.m_javaClass;
      m_size = other.m_size;
      m_alignment = other.m_alignment;
      m_hasShell = other.m_hasShell;
      m_offset = other.m_offset;
      m_constructorInfos = other.m_constructorInfos;
      m_destructor = other.m_destructor;
      m_ownerFunction = other.m_ownerFunction;
      m_typeId = other.m_typeId;
      m_iid = other.m_iid;
      return *this;
}

SuperTypeInfo& SuperTypeInfo::operator=(  SuperTypeInfo&& other ) noexcept
{
    if(this!=&other){
      m_qtName = std::exchange(other.m_qtName, nullptr);
      m_javaClass = std::exchange(other.m_javaClass, nullptr);
      m_size = std::move(other.m_size);
      m_alignment = std::move(other.m_alignment);
      m_hasShell = std::move(other.m_hasShell);
      m_offset = std::move(other.m_offset);
      m_constructorInfos = std::move(other.m_constructorInfos);
      m_destructor = std::exchange(other.m_destructor, nullptr);
      m_ownerFunction = std::exchange(other.m_ownerFunction, nullptr);
      m_typeId = std::exchange(other.m_typeId, nullptr);
      m_iid = std::exchange(other.m_iid, nullptr);
    }
    return *this;
}

SuperTypeInfo::SuperTypeInfo(  SuperTypeInfo&& other ) noexcept
    : m_qtName(std::exchange(other.m_qtName, nullptr)),
      m_javaClass(std::exchange(other.m_javaClass, nullptr)),
      m_size(std::move(other.m_size)),
      m_alignment(std::move(other.m_alignment)),
      m_hasShell(std::move(other.m_hasShell)),
      m_offset(std::move(other.m_offset)),
      m_constructorInfos(std::move(other.m_constructorInfos)),
      m_destructor(std::exchange(other.m_destructor, nullptr)),
      m_ownerFunction(std::exchange(other.m_ownerFunction, nullptr)),
      m_typeId(std::exchange(other.m_typeId, nullptr)),
      m_iid(std::exchange(other.m_iid, nullptr))
{}

void SuperTypeInfo::swap(SuperTypeInfo& other) noexcept {
    qSwap(m_qtName, other.m_qtName);
    qSwap(m_javaClass, other.m_javaClass);
    qSwap(m_size, other.m_size);
    qSwap(m_alignment, other.m_alignment);
    qSwap(m_hasShell, other.m_hasShell);
    qSwap(m_offset, other.m_offset);
    m_constructorInfos.swap(other.m_constructorInfos);
    qSwap(m_destructor, other.m_destructor);
    qSwap(m_ownerFunction, other.m_ownerFunction);
    qSwap(m_typeId, other.m_typeId);
}

void swap(SuperTypeInfo& a, SuperTypeInfo& b) noexcept {
    a.swap(b);
}

const std::type_info& SuperTypeInfo::typeId() const {
    Q_ASSERT(m_typeId);
    return *m_typeId;
}

const char* SuperTypeInfo::qtName() const {
    return m_qtName;
}

const char* SuperTypeInfo::interfaceID() const {
    return m_iid;
}

jclass SuperTypeInfo::javaClass() const {
    return m_javaClass;
}

size_t SuperTypeInfo::size() const {
    return m_size;
}

size_t SuperTypeInfo::alignment() const {
    return m_alignment;
}

bool SuperTypeInfo::hasShell() const {
    return m_hasShell;
}

size_t SuperTypeInfo::offset() const {
    return m_offset;
}

const QVector<ResolvedConstructorInfo>& SuperTypeInfo::constructorInfos() const {
    return m_constructorInfos;
}

RegistryAPI::DestructorFn SuperTypeInfo::destructor() const {
    return m_destructor;
}

PtrOwnerFunction SuperTypeInfo::ownerFunction() const {
    return m_ownerFunction;
}


SuperTypeInfos::SuperTypeInfos(JNIEnv *env, jobject interfaceInfos) : QVector<SuperTypeInfo>(), m_interfaceInfos(env, interfaceInfos){}

SuperTypeInfos::SuperTypeInfos(const SuperTypeInfos& other) : QVector<SuperTypeInfo>(other), m_interfaceInfos(other.m_interfaceInfos){
}

SuperTypeInfos::SuperTypeInfos(SuperTypeInfos&& other) noexcept : QVector<SuperTypeInfo>(std::move(other)), m_interfaceInfos(std::move(other.m_interfaceInfos)){
}

SuperTypeInfos& SuperTypeInfos::operator=(const SuperTypeInfos& other){
    if(this!=&other){
        QVector<SuperTypeInfo>& _this = *this;
        _this = other;
        m_interfaceInfos = other.m_interfaceInfos;
    }
    return *this;
}

SuperTypeInfos& SuperTypeInfos::operator=(SuperTypeInfos&& other) noexcept {
    if(this!=&other){
        QVector<SuperTypeInfo>& _this = *this;
        _this = std::move(other);
        m_interfaceInfos = std::move(other.m_interfaceInfos);
    }
    return *this;
}

void SuperTypeInfos::assign(const SuperTypeInfos& other){
    if(this!=&other){
        QVector<SuperTypeInfo>& _this = *this;
        _this = std::move(other);
        m_interfaceInfos.assign(other.m_interfaceInfos);
    }
}

void SuperTypeInfos::assign(SuperTypeInfos&& other){
    if(this!=&other){
        QVector<SuperTypeInfo>& _this = *this;
        _this = std::move(other);
        m_interfaceInfos.assign(std::move(other.m_interfaceInfos));
    }
}

SuperTypeInfos::~SuperTypeInfos(){
}

jobject SuperTypeInfos::interfaceInfos() const{
    return m_interfaceInfos;
}

SuperTypeInfos SuperTypeInfos::fromClass(JNIEnv *env, jclass clazz)
{
    if(clazz && !Java::Runtime::Class::isPrimitive(env, clazz)){
        QtJambiStorage* storage = getQtJambiStorage();
        //QString classNameStrg = qtjambi_cast<QString>(env, Java::Runtime::Class::getName(env, clazz));
        //key = qHash(qPrintable(classNameStrg));
        jint hashCode = Java::Runtime::Object::hashCode(env, Java::Runtime::Class::getName(env, clazz));
        {
            QReadLocker locker(storage->lock());
            if(storage->superTypeInfos().contains(hashCode)){
                return storage->superTypeInfos()[hashCode];
            }
        }
        {
            QTJAMBI_JNI_LOCAL_FRAME(env, 512);
            jobject interfaceInfos = Java::QtJambi::ClassAnalyzerUtility::getImplementedInterfaceInfo(env, clazz);
            SuperTypeInfos superTypeInfos(env, interfaceInfos);
            size_t offset = 0;
            if(jclass closestQtClass = JavaAPI::resolveClosestQtSuperclass(env, clazz, nullptr)){
                Q_ASSERT(env->GetObjectRefType(closestQtClass)==JNIGlobalRefType);
                QByteArray className = QtJambiAPI::getClassNameJNI(env, closestQtClass);
                if(const std::type_info* typeId = getTypeByJavaName(className)){
                    const char* qtName = getQtName(*typeId);
                    const char* iid = registeredInterfaceIDForClassName(className);
                    auto sizeAlign = getShellSizeAndAlignment(*typeId);
                    //size_t align = getali
                    bool hasShell = true;
                    if(sizeAlign.first==0){
                        hasShell = false;
                        sizeAlign = getValueSizeAndAlignment(*typeId);
                    }
                    const QVector<const RegistryAPI::ConstructorInfo>* constructorInfos = registeredConstructorInfos(*typeId);
                    RegistryAPI::DestructorFn destructor = registeredDestructor(*typeId);
                    QVector<ResolvedConstructorInfo> resolvedConstructorInfos;
                    if(constructorInfos && destructor){
                        resolvedConstructorInfos.resize(constructorInfos->size());
                        for (int i=0; i<constructorInfos->size(); ++i) {
                            const RegistryAPI::ConstructorInfo& info = constructorInfos->at(i);
                            resolvedConstructorInfos[i].constructorFunction = info.constructorFunction;
                            if(info.signature){
                                resolveClasses(env, info.signature, resolvedConstructorInfos[i].argumentTypes);
                            }
                        }
                    }
                    Java::QtJambi::ClassAnalyzerUtility::checkImplementation(env, closestQtClass, clazz);
                    if(Java::QtCore::QObject::isAssignableFrom(env, closestQtClass)){
                        superTypeInfos << SuperTypeInfo(qtName, closestQtClass, sizeAlign.first, sizeAlign.second, hasShell, offset, resolvedConstructorInfos, destructor, [](const void* ptr) -> const QObject* { return reinterpret_cast<const QObject*>(ptr); }, *typeId, iid);
                    }else{
                        superTypeInfos << SuperTypeInfo(qtName, closestQtClass, sizeAlign.first, sizeAlign.second, hasShell, offset, resolvedConstructorInfos, destructor, registeredOwnerFunction(*typeId), *typeId, iid);
                    }
                    offset += sizeAlign.first + sizeof(void*);
                }
            }

            if(interfaceInfos && Java::Runtime::Map::size(env, interfaceInfos)!=0){
                jobject keySet = Java::Runtime::Map::keySet(env, interfaceInfos);
                jobject iterator = QtJambiAPI::iteratorOfJavaIterable(env, keySet);
                while(QtJambiAPI::hasJavaIteratorNext(env, iterator)) {
                    jclass interfaceClass = jclass(QtJambiAPI::nextOfJavaIterator(env, iterator));
                    QByteArray className = QtJambiAPI::getClassNameJNI(env, interfaceClass);
                    if(const std::type_info* typeId = getTypeByJavaName(className)){
                        const char* qtName = getQtName(*typeId);
                        const char* iid = registeredInterfaceIDForClassName(className);
                        auto sizeAlign = getShellSizeAndAlignment(*typeId);
                        bool hasShell = true;
                        if(sizeAlign.first==0){
                            hasShell = false;
                            sizeAlign = getValueSizeAndAlignment(*typeId);
                        }
                        const QVector<const RegistryAPI::ConstructorInfo>* constructorInfos = registeredConstructorInfos(*typeId);
                        RegistryAPI::DestructorFn destructor = registeredDestructor(*typeId);
                        if(qtName && sizeAlign.first>0 && constructorInfos && !constructorInfos->isEmpty() && destructor){
                            Java::QtJambi::ClassAnalyzerUtility::checkImplementation(env, interfaceClass, clazz);
                            QVector<ResolvedConstructorInfo> resolvedConstructorInfos(constructorInfos->size());
                            for (int i=0; i<constructorInfos->size(); ++i) {
                                const RegistryAPI::ConstructorInfo& info = constructorInfos->at(i);
                                resolvedConstructorInfos[i].constructorFunction = info.constructorFunction;
                                if(info.signature){
                                    resolveClasses(env, info.signature, resolvedConstructorInfos[i].argumentTypes);
                                }
                            }
                            superTypeInfos << SuperTypeInfo(qtName, getGlobalClassRef(env, interfaceClass, className), sizeAlign.first, sizeAlign.second, hasShell, offset, resolvedConstructorInfos, destructor, registeredOwnerFunction(*typeId), *typeId, iid);
                            offset += sizeAlign.first + sizeof(void*);
                        }else{
                            jthrowable t = Java::QtJambi::QInterfaceCannotBeSubclassedException::newInstance(env, interfaceClass);
                            JavaException(env, t).raise( QTJAMBI_STACKTRACEINFO_ENV(env) );
                        }
                    }else{
                        jthrowable t = Java::QtJambi::QInterfaceCannotBeSubclassedException::newInstance(env, interfaceClass);
                        JavaException(env, t).raise( QTJAMBI_STACKTRACEINFO_ENV(env) );
                    }
                }
            }
            QWriteLocker locker(storage->lock());
            if(storage->superTypeInfos().contains(hashCode)) // if it has been inserted meanwhile by other thread
                return storage->superTypeInfos()[hashCode];
            storage->superTypeInfos()[hashCode].assign(std::move(superTypeInfos));
            return storage->superTypeInfos()[hashCode];
        }
    }
    return {};
}
