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
#include "thunkpool_p.h"

#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
#define qAsConst std::as_const
#endif

typedef decltype(std::declval<QVector<int>>().size()) size_type;

#if Q_CC_MSVC && !defined(QT_DEBUG)
QFunctionPointer template_keep_dummy(QFunctionPointer ptr, ushort){
    return ptr;
}
#endif

void on_null_ptr(){
    if(JniEnvironment env{100}){
        JavaException::raiseNullPointerException(env, "Function pointer is null." QTJAMBI_STACKTRACEINFO );
    }
}

struct LibraryFunction{
private:
    QFunctionPointer* caller;
    FunctionPointerPrivate::FunctionPointerDisposer disposer;
    void enable(FunctionPointerPrivate::FunctionPointerDisposer _disposer, QFunctionPointer _caller){
        *caller = _caller;
        disposer = _disposer;
    }
    void disable(){
        *caller = nullptr;
        disposer = nullptr;
    }
public:
    QFunctionPointer fn;
    LibraryFunction()
        : caller(nullptr), disposer(nullptr), fn(nullptr) {}
    LibraryFunction(const LibraryFunction& f) : caller(f.caller), disposer(f.disposer), fn(f.fn) {}
    LibraryFunction(LibraryFunction&& f) noexcept : caller(std::exchange(f.caller, nullptr)), disposer(std::exchange(f.disposer, nullptr)), fn(std::exchange(f.fn, nullptr)) {}
    ~LibraryFunction()
    {
        if(disposer)
            disposer(fn);
    }
    LibraryFunction& operator=(const LibraryFunction& f) {
        caller = f.caller;
        disposer = f.disposer;
        fn = f.fn;
        return *this;
    }
    LibraryFunction& operator=(LibraryFunction&& f) noexcept {
        if(this!=&f){
            if(disposer)
                disposer(fn);
            caller = std::exchange(f.caller, nullptr);
            disposer = std::exchange(f.disposer, nullptr);
            fn = std::exchange(f.fn, nullptr);
        }
        return *this;
    }

    void initialize(QFunctionPointer* _caller, QFunctionPointer _fn){
        caller = _caller;
        fn = _fn;
    }
    friend struct LibraryFile;
};

void register_file_by_function(struct LibraryFile* libFile, QFunctionPointer fn);
void unregister_file_by_function(QFunctionPointer fn);

typedef std::vector<QFunctionPointer>::size_type index_type;

struct LibraryFile : public QSharedData{
    LibraryFile(const QString& _name,
                std::vector<LibraryFunction>&& _libFunctions,
                QSet<index_type>&& _freeIndexes,
                std::unique_ptr<QLibrary>& _library):
        name(_name),
        libFunctions(std::move(_libFunctions)),
        freeIndexes(std::move(_freeIndexes)),
        usedIndexes(),
        library(_library.release()){
    }
    ~LibraryFile(){
        QString tmpFile = library->fileName();
        library->unload();
        delete library;
        QFile::remove(tmpFile);
    }
    QFunctionPointer nextFunction(FunctionPointerPrivate::FunctionPointerDisposer disposer,
                                  QFunctionPointer caller){
        if(freeIndexes.isEmpty())
            return nullptr;
        index_type freeIndex = *freeIndexes.cbegin();
        freeIndexes.erase(freeIndexes.cbegin());
        LibraryFunction& lf = libFunctions[freeIndex];
        lf.enable(disposer, caller);
        usedIndexes[quintptr(lf.fn)] = freeIndex;
        register_file_by_function(this, lf.fn);
        return lf.fn;
    }
    bool disposeFunction(QFunctionPointer fn){
        if(usedIndexes.contains(quintptr(fn))){
            index_type usedIndex = usedIndexes.take(quintptr(fn));
            LibraryFunction& lf = libFunctions[usedIndex];
            lf.disable();
            freeIndexes << usedIndex;
            unregister_file_by_function(fn);
        }
        return usedIndexes.isEmpty();
    }
    const QString name;
private:
    std::vector<LibraryFunction> libFunctions;
    QSet<index_type> freeIndexes;
    QHash<quintptr,index_type> usedIndexes;
    QLibrary* library;
    Q_DISABLE_COPY_MOVE(LibraryFile);
};

Q_GLOBAL_STATIC(QRecursiveMutex, gMutex)

struct Libraries{
    typedef QHash<void*,void(*)(void*)> FunctionPointerCleanupHash;
    Libraries():dir(nullptr){}
    ~Libraries(){
        QHash<QString,QVector<QExplicitlySharedDataPointer<LibraryFile>>> libraries;
        QHash<quintptr,QExplicitlySharedDataPointer<LibraryFile>> filesByFunction;
        FunctionPointerCleanupHash _functionPointerCleanups;
        {
            QMutexLocker locker(gMutex());
            this->libraries.swap(libraries);
            this->filesByFunction.swap(filesByFunction);
            this->functionPointerCleanups.swap(_functionPointerCleanups);
        }
        filesByFunction.clear();
        libraries.clear();
        _functionPointerCleanups.clear();
    }
    Libraries& swap(Libraries& other){
        libraries.swap(other.libraries);
        filesByFunction.swap(other.filesByFunction);
        dir.swap(other.dir);
        functionPointerCleanups.swap(other.functionPointerCleanups);
        return *this;
    }
    QFunctionPointer nextFunction(const QString& typeName,
                                  FunctionPointerPrivate::FunctionPointerDisposer disposer,
                                  QFunctionPointer caller) const{
        QFunctionPointer result = nullptr;
        for(QExplicitlySharedDataPointer<LibraryFile> availableFile : libraries[typeName]){
            if(availableFile){
                result = availableFile->nextFunction(disposer, caller);
                if(result)
                    break;
            }
        }
        return result;
    }
    void insertLibraryFile(LibraryFile* libFile){
        libraries[libFile->name] << QExplicitlySharedDataPointer<LibraryFile>(libFile);
    }
    QString nextTempFilePath(QString* dirErrorString = nullptr){
        if(!dir){
            dir.reset(new QTemporaryDir(QStringLiteral(u"%1/qtjambi.fp.%2.XXXXXX").arg(QDir::tempPath()).arg(QCoreApplication::applicationPid())));
            if(!dir->isValid() && dirErrorString)
                *dirErrorString = dir->errorString();
        }
        QString tmpFile = dir->filePath(QUuid::createUuid().toString(QUuid::Id128)+".tmp");
        while(QFileInfo::exists(tmpFile)){
            tmpFile = dir->filePath(QUuid::createUuid().toString(QUuid::Id128)+".tmp");
        }
        return tmpFile;
    }
    bool disposeFunction(QFunctionPointer fn){
        QExplicitlySharedDataPointer<LibraryFile> libFile = filesByFunction[quintptr(fn)];
        if(libFile){
            bool notInUse = libFile->disposeFunction(fn);
            if(notInUse){
                QVector<QExplicitlySharedDataPointer<LibraryFile>>& files = libraries[libFile->name];
                if(files.size()>1){
                    files.removeAll(libFile);
                }
            }
            libFile.reset();
            return true;
        }
        return false;
    }
    FunctionPointerCleanupHash functionPointerCleanups;
private:
    QHash<QString,QVector<QExplicitlySharedDataPointer<LibraryFile>>> libraries;
    QHash<quintptr,QExplicitlySharedDataPointer<LibraryFile>> filesByFunction;
    std::unique_ptr<QTemporaryDir> dir;
    Q_DISABLE_COPY_MOVE(Libraries);
    friend void register_file_by_function(LibraryFile* libFile, QFunctionPointer fn);
    friend void unregister_file_by_function(QFunctionPointer fn);
};

Q_GLOBAL_STATIC(Libraries, gLibraries)

void register_file_by_function(LibraryFile* libFile, QFunctionPointer fn){
    if(Q_LIKELY(!gLibraries.isDestroyed())){
        QMutexLocker locker(gMutex());
        gLibraries->filesByFunction[quintptr(fn)] = libFile;
    }
}

void unregister_file_by_function(QFunctionPointer fn){
    if(Q_LIKELY(!gLibraries.isDestroyed())){
        QMutexLocker locker(gMutex());
        gLibraries->filesByFunction.remove(quintptr(fn));
    }
}

void clearFunctionPointersAtShutdown(){
    Libraries libraries;
    if(Q_LIKELY(!gLibraries.isDestroyed())){
        QMutexLocker locker(gMutex());
        gLibraries->swap(libraries);
    }
    for(auto iter = libraries.functionPointerCleanups.constKeyValueBegin(); iter!=libraries.functionPointerCleanups.constKeyValueEnd(); ++iter){
        if(iter->second && iter->first)
            iter->second(iter->first);
    }
}

namespace{
// allocated function pointers (default) or function pointer libraries (legacy), set at startup
std::atomic<bool> gUseAllocatedFunctions{false};
// test hook (TestUtility.simulateFunctionPointerAllocationFailure): every allocation fails
std::atomic<bool> gSimulateAllocationFailure{false};
}

// Called at startup (setup) and on Android before running the application's pre-routines.
// Allocated function pointers (thunks) are the default wherever the platform supports them.
// The compiled functions and function pointer libraries remain as legacy option:
// -Dio.qt.legacy-function-pointers=true or the environment variable QTJAMBI_LEGACY_FUNCTION_POINTERS.
// The former start flag -Dio.qt.experimental.allocated-function-pointers=false is still accepted.
void initializeFunctionPointerMode(JNIEnv *env){
    bool legacy = Java::Runtime::Boolean::getBoolean(env, env->NewStringUTF("io.qt.legacy-function-pointers"))
                  || qEnvironmentVariableIsSet("QTJAMBI_LEGACY_FUNCTION_POINTERS");
    if(!legacy){
        if(jstring value = Java::Runtime::System::getProperty(env, env->NewStringUTF("io.qt.experimental.allocated-function-pointers"), nullptr)){
            if(const char* chars = env->GetStringUTFChars(value, nullptr)){
                legacy = qstricmp(chars, "false")==0;
                env->ReleaseStringUTFChars(value, chars);
            }
        }
    }
    bool enabled = !legacy;
    if(enabled && !QtJambiThunks::isSupported()){
        // not a warning: this is the regular mode of platforms without thunk pool
        qCDebug(DebugAPI::internalCategory) << "Allocated function pointers are not supported on this platform. Using function pointer libraries instead.";
        enabled = false;
    }
    gUseAllocatedFunctions.store(enabled, std::memory_order_relaxed);
}

namespace FunctionPointerPrivate{

bool useAllocatedFunctions(){
    return gUseAllocatedFunctions.load(std::memory_order_relaxed);
}

void simulateAllocationFailure(bool fail){
    gSimulateAllocationFailure.store(fail, std::memory_order_relaxed);
}

QFunctionPointer allocateFunction(QFunctionPointer invoker){
    QFunctionPointer fn = gSimulateAllocationFailure.load(std::memory_order_relaxed)
                            ? nullptr
                            : QFunctionPointer(QtJambiThunks::acquireSelf(invoker));
    // disable allocation for all further function pointers; existing thunks stay valid
    if(!fn && gUseAllocatedFunctions.exchange(false)){
        qCWarning(DebugAPI::internalCategory) << "Unable to allocate function pointer. Using function pointer libraries instead.";
    }
    return fn;
}

QFunctionPointer currentAllocatedFunction() noexcept{
    return QFunctionPointer(QtJambiThunks::currentContext());
}

QRecursiveMutex* functionPointerLock(){
    return gMutex();
}

void registerFunctionPointerCleanup(void* ptr, void(*cleanup)(void*)){
    QMutexLocker locker(gMutex());
    gLibraries->functionPointerCleanups[ptr] = cleanup;
}

void unregisterFunctionPointerCleanup(void* ptr){
    if(Q_LIKELY(!gLibraries.isDestroyed())){
        QMutexLocker locker(gMutex());
        gLibraries->functionPointerCleanups.remove(ptr);
    }
}

typedef QFunctionPointer* (*Initialize)(QFunctionPointer onNull, std::vector<QFunctionPointer>& functions);

// name of the function pointer library for the signature (resource :/io/qt/qtjambi/functionpointers/<name>)
static QString functionLibraryName(const QVector<FunctionParamTypeInfo>& functionParamTypeInfos, const std::type_info& functionTypeId){
    Q_ASSERT(functionParamTypeInfos.size()>0);
    QString typeName = functionParamTypeInfos.size()==1 || functionParamTypeInfos.size()>7
            ? QString(QLatin1String("GenericFunction"))
            : QString(QLatin1String("Generic%1Function")).arg(functionParamTypeInfos.size()-1);
    QString funTypeName = QtJambiAPI::typeName(functionTypeId);
    //qCDebug(DebugAPI::internalCategory) << "trying to find function " << funTypeName;
    if(!QFileInfo::exists(":/io/qt/qtjambi/functionpointers/"+funTypeName)){
        for(const FunctionParamTypeInfo& info : functionParamTypeInfos){
            if(!info.isPointer
                    && !info.isReference
                    && !info.isArithmetic
                    && !info.isEnum
                    && info.sizeOfType>0){
                typeName = funTypeName;
                break;
            }
            // Generic*Function passes every argument and the return value as qintptr.
            // Floating point values use different registers and values wider than qintptr
            // (e.g. 64-bit integers on 32-bit platforms) use two slots, so such signatures
            // need an exact library. Without one, raising an error is better than corrupting values.
            if(!info.isPointer
                    && !info.isReference
                    && (info.isArithmetic || info.isEnum)
                    && (info.sizeOfType>sizeof(qintptr)
                        || typeid_equals(info.plainTypeId, typeid(double))
                        || typeid_equals(info.plainTypeId, typeid(float))
                        || typeid_equals(info.plainTypeId, typeid(long double)))){
                typeName = funTypeName;
                break;
            }
        }
    }else{
        typeName = funTypeName;
    }
    return typeName;
}

bool hasFunctionLibrary(const QVector<FunctionParamTypeInfo>& functionParamTypeInfos, const std::type_info& functionTypeId){
    return QFileInfo::exists(":/io/qt/qtjambi/functionpointers/"+functionLibraryName(functionParamTypeInfos, functionTypeId));
}

QFunctionPointer allocateFallbackFunction(QFunctionPointer invoker){
    // also in legacy mode (io.qt.legacy-function-pointers); a failure does not change the mode
    if(!QtJambiThunks::isSupported() || gSimulateAllocationFailure.load(std::memory_order_relaxed))
        return nullptr;
    return QFunctionPointer(QtJambiThunks::acquireSelf(invoker));
}

QFunctionPointer extractFunction(
        QVector<FunctionParamTypeInfo> functionParamTypeInfos,
        const std::type_info& functionTypeId,
        FunctionPointerDisposer disposer,
        QFunctionPointer caller){
    QFunctionPointer result = nullptr;
    const QString typeName = functionLibraryName(functionParamTypeInfos, functionTypeId);
    {
        QMutexLocker locker(gMutex());
        result = gLibraries->nextFunction(typeName, disposer, caller);
    }
    if(result)
        return result;

    //qCDebug(DebugAPI::internalCategory) << "found: " << typeName;
    QString dirErrorString;
    QString tmpFile;
    {
        QMutexLocker locker(gMutex());
        tmpFile = gLibraries->nextTempFilePath(&dirErrorString);
    }
    QFile file(":/io/qt/qtjambi/functionpointers/"+typeName);
    file.copy(tmpFile);
    if(QFileInfo::exists(tmpFile)){
        std::unique_ptr<QLibrary> library(new QLibrary(tmpFile));
        bool loaded = library->load();
#ifdef Q_OS_WIN
        // A virus scanner may still keep the freshly copied library open for checking it,
        // then loading fails with a sharing violation. Retry for a short while.
        for(int attempt = 0; !loaded && attempt < 20 && QFileInfo::exists(tmpFile); ++attempt){
            QThread::msleep(50);
            library.reset(new QLibrary(tmpFile));
            loaded = library->load();
        }
#endif
        if(loaded){
            if(Initialize initialize = Initialize(library->resolve("initialize"))){
                std::vector<QFunctionPointer> functions;
                QFunctionPointer* callers = initialize(on_null_ptr, functions);
                Q_ASSERT(callers);
                QSet<index_type> freeIndexes;
                std::vector<LibraryFunction> libFunctions;
                libFunctions.resize(functions.size());
                for(index_type i=0; i<functions.size(); ++i){
                    freeIndexes << i;
                    LibraryFunction& lf = libFunctions[i];
                    lf.initialize(callers + i, functions[i]);
                }
                LibraryFile* libFile = new LibraryFile(typeName, std::move(libFunctions), std::move(freeIndexes), library);
                result = libFile->nextFunction(disposer, caller);
                {
                    QMutexLocker locker(gMutex());
                    gLibraries->insertLibraryFile(libFile);
                }
            }else{
                library->unload();
                if(JniEnvironment env{300}) {
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to find 'initialize' function for %1.").arg(typeName) QTJAMBI_STACKTRACEINFO );
                }
                qCCritical(DebugAPI::internalCategory) << "Unable to find 'initialize' function for " << typeName << ".";
            }
        }else{
            if(JniEnvironment env{300}) {
                JavaException::raiseRuntimeException(env, QStringLiteral("Unable to create function pointer. %1").arg(library->errorString()) QTJAMBI_STACKTRACEINFO );
            }
            qCCritical(DebugAPI::internalCategory) << "Unable to create function pointer. " << library->errorString();
        }
    }else{
        if(QFileInfo::exists(":/io/qt/qtjambi/functionpointers/"+typeName)){
            if(JniEnvironment env{300}) {
                if(!dirErrorString.isEmpty())
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to copy function pointer library :/io/qt/qtjambi/functionpointers/%1 to %2: %3 %4").arg(typeName, tmpFile, dirErrorString, file.errorString()) QTJAMBI_STACKTRACEINFO );
                if(!QFileInfo(tmpFile).dir().exists()){
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to copy function pointer library :/io/qt/qtjambi/functionpointers/%1 to %2: directory %3 does not exist. %4").arg(typeName, tmpFile, QFileInfo(tmpFile).dir().absolutePath(), file.errorString()) QTJAMBI_STACKTRACEINFO );
                }else{
                    JavaException::raiseRuntimeException(env, QStringLiteral("Unable to copy function pointer library :/io/qt/qtjambi/functionpointers/%1 to %2: %3").arg(typeName, tmpFile, file.errorString()) QTJAMBI_STACKTRACEINFO );
                }
            }
            qCCritical(DebugAPI::internalCategory) << "Unable to copy function pointer library to " << tmpFile;
        }else{
            if(JniEnvironment env{300}) {
                JavaException::raiseRuntimeException(env, QStringLiteral("Unable to find function pointer library :/io/qt/qtjambi/functionpointers/%1").arg(typeName) QTJAMBI_STACKTRACEINFO );
            }
            qCCritical(DebugAPI::internalCategory) << "Unable to find function pointer library " << typeName;
        }
    }
    return result;
}

bool disposeFunction(QFunctionPointer fn){
    // Allocated function pointer: keep the thunk, the caller enqueues it for reuse like a
    // compiled function. C++ may still hold the pointer after its Java side was disposed
    // (e.g. QEasingCurve::setCustomType); a call then has to reach caller() and raise a
    // NullPointerException. A released thunk would end the process (fast fail / trap).
    if(QtJambiThunks::isThunk(reinterpret_cast<const void*>(fn)))
        return false;
    if(Q_LIKELY(!gLibraries.isDestroyed())){
        QMutexLocker locker(gMutex());
        return gLibraries->disposeFunction(fn);
    }
    return false;
}

void noFunctionAvailable(const std::type_info& functionTypeId){
    if(typeid_not_equals(functionTypeId, typeid(QtMessageHandler))){
        if(DefaultJniEnvironment env{100}){
            JavaException::raiseNullPointerException(env, QStringLiteral("Function pointer %1 is null.").arg(QLatin1String(QtJambiAPI::typeName(functionTypeId))) QTJAMBI_STACKTRACEINFO );
        }
    }
}

} // namespace FunctionPointerPrivate
