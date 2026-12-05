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

#include <QtCore/qcompilerdetection.h>
QT_WARNING_DISABLE_DEPRECATED

#include "pch_p.h"

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_hasDeleteLaterEvents(JNIEnv *, jclass){
#if defined(QTJAMBI_DEBUG_TOOLS)
    return QtJambiLink::hasDeleteLaterEvents();
#else
    return false;
#endif
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_hasDebugTools(JNIEnv *, jclass){
#if defined(QTJAMBI_DEBUG_TOOLS)
    return true;
#else
    return false;
#endif
}

extern "C" JNIEXPORT jint JNICALL Java_io_qt_internal_TestUtility_pointerCacheSize(JNIEnv *, jclass){
    QtJambiStorageOptional storage;
    return storage ? jint(storage->pointerCacheSize()) : 0;
}

extern "C" JNIEXPORT jint JNICALL Java_io_qt_internal_TestUtility_objectCount(JNIEnv * env, jclass){
#if defined(QTJAMBI_DEBUG_TOOLS)
    return QtJambiLink::dumpLinks(env);
#else
    Q_UNUSED(env)
    return 0;
#endif
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_internal_TestUtility_flushOut(JNIEnv *, jclass){
    fflush(stdout);
}

extern "C" JNIEXPORT void JNICALL Java_io_qt_internal_TestUtility_flushErr(JNIEnv *, jclass){
    fflush(stderr);
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_isSharedPointer(JNIEnv *__jni_env, jclass, QtJambiNativeID nativeId){
    try{
        QSharedPointer<QtJambiLink> link = QtJambiLink::fromNativeId(nativeId);
        return link && link->isSmartPointer();
    }catch(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }
    return false;

}

#include "thunkpool_p.h"

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_useAllocatedFunctionPointers(JNIEnv *, jclass){
    return FunctionPointerPrivate::useAllocatedFunctions();
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_functionPointerThunksSupported(JNIEnv *, jclass){
    return QtJambiThunks::isSupported();
}

extern "C" JNIEXPORT jboolean JNICALL Java_io_qt_internal_TestUtility_isFunctionPointerThunk(JNIEnv *, jclass, jlong address){
    return QtJambiThunks::isThunk(reinterpret_cast<const void*>(quintptr(address)));
}

// size of qintptr, the argument type of the Generic*Function libraries
extern "C" JNIEXPORT jint JNICALL Java_io_qt_internal_TestUtility_functionPointerSlotSize(JNIEnv *, jclass){
    return jint(sizeof(qintptr));
}

namespace{

// Small count of compiled functions, so that the old mode overflows into the
// function pointer libraries after a few pointers.
constexpr ushort TestFunctionCount = 4;

// Disposes the created function pointers also if a JavaException is thrown.
struct FunctionPointerDeleters{
    QList<std::function<void()>> deleters;
    ~FunctionPointerDeleters(){ disposeAll(); }
    void disposeAll(){
        QList<std::function<void()>> d;
        d.swap(deleters);
        for(const std::function<void()>& deleter : std::as_const(d)){
            if(deleter)
                deleter();
        }
    }
};

// Creates `count` function pointers with the hashes hashBase+i, calls each of them
// and checks the result. Every function pointer has to be a thunk if allocated
// function pointers are enabled. Returns an error description or an empty string.
template<typename Fn, typename Factory, typename Invoke>
QString checkFunctionPointers(const char* signature, int count, int rounds, size_t hashBase, Factory factory, Invoke invoke){
    for(int round = 0; round < rounds; ++round){
        FunctionPointerDeleters deleters;
        QList<Fn> functions;
        for(int i = 0; i < count; ++i){
            std::function<void()> deleter;
            Fn fn = factory(i, hashBase + size_t(i), &deleter);
            if(!fn)
                return QStringLiteral("%1: no function pointer #%2 in round %3").arg(QLatin1String(signature)).arg(i).arg(round);
            deleters.deleters << deleter;
            if(functions.contains(fn))
                return QStringLiteral("%1: function pointer #%2 in round %3 is handed out twice").arg(QLatin1String(signature)).arg(i).arg(round);
            functions << fn;
            if(FunctionPointerPrivate::useAllocatedFunctions() && !QtJambiThunks::isThunk(reinterpret_cast<const void*>(fn)))
                return QStringLiteral("%1: function pointer #%2 in round %3 is not an allocated thunk").arg(QLatin1String(signature)).arg(i).arg(round);
        }
        // call all of them after creation so that every pointer has to keep its own callable
        for(int i = 0; i < count; ++i){
            QString error = invoke(functions[i], i);
            if(!error.isEmpty())
                return QStringLiteral("%1: function pointer #%2 in round %3: %4").arg(QLatin1String(signature)).arg(i).arg(round).arg(error);
        }
        deleters.disposeAll();
    }
    return {};
}

typedef qintptr(*IntPtrFunction)(void*, qintptr);
typedef double(*DoubleFunction)(void*, double);
typedef QVariant(*InterpolatorFunction)(const void*, const void*, qreal);
typedef qint64(*Int64Function)(int, qint64, int);

QString checkFunctionPointers(int signature, int count, int rounds, size_t hashBase){
    switch(signature){
    case 0: // integers and pointers only: Generic2Function in the old mode
        return checkFunctionPointers<IntPtrFunction>("qintptr(void*,qintptr)", count, rounds, hashBase,
            [](int i, size_t hash, std::function<void()>* deleter) -> IntPtrFunction {
                return qtjambi_function_pointer<TestFunctionCount, qintptr(void*, qintptr)>(
                    [i](void* p, qintptr v) -> qintptr { return qintptr(p) + v * 3 + i; }, hash, deleter);
            },
            [](IntPtrFunction fn, int i) -> QString {
                char dummy = 0;
                void* p = &dummy;
                qintptr expected = qintptr(p) + 7 * 3 + i;
                qintptr result = fn(p, 7);
                return result==expected ? QString() : QStringLiteral("returned %1 instead of %2").arg(result).arg(expected);
            });
    case 1: // floating point: no function pointer library in the old mode
        return checkFunctionPointers<DoubleFunction>("double(void*,double)", count, rounds, hashBase,
            [](int i, size_t hash, std::function<void()>* deleter) -> DoubleFunction {
                return qtjambi_function_pointer<TestFunctionCount, double(void*, double)>(
                    [i](void* p, double v) -> double { return (p ? v * 2.5 : -1.) + i; }, hash, deleter);
            },
            [](DoubleFunction fn, int i) -> QString {
                char dummy = 0;
                double expected = 1.25 * 2.5 + i;
                double result = fn(&dummy, 1.25);
                return result==expected ? QString() : QStringLiteral("returned %1 instead of %2").arg(result).arg(expected);
            });
    case 2: // QVariantAnimation::Interpolator: VariantInterpolatorFunction in the old mode
        return checkFunctionPointers<InterpolatorFunction>("QVariant(const void*,const void*,qreal)", count, rounds, hashBase,
            [](int i, size_t hash, std::function<void()>* deleter) -> InterpolatorFunction {
                return qtjambi_function_pointer<TestFunctionCount, QVariant(const void*, const void*, qreal)>(
                    [i](const void* from, const void* to, qreal progress) -> QVariant {
                        double f = *reinterpret_cast<const double*>(from);
                        double t = *reinterpret_cast<const double*>(to);
                        return QVariant(f + (t - f) * double(progress) + i);
                    }, hash, deleter);
            },
            [](InterpolatorFunction fn, int i) -> QString {
                double from = 2, to = 6;
                double expected = 2 + 4 * 0.25 + i;
                QVariant result = fn(&from, &to, qreal(0.25));
                bool ok = false;
                double value = result.toDouble(&ok);
                return ok && value==expected ? QString() : QStringLiteral("returned %1 instead of %2").arg(result.toString()).arg(expected);
            });
    case 3: // 64-bit integer between 32-bit ints: two slots and register pair alignment on 32-bit platforms,
            // Generic3Function in the old mode on 64-bit platforms, no library on 32-bit platforms
        return checkFunctionPointers<Int64Function>("qint64(int,qint64,int)", count, rounds, hashBase,
            [](int i, size_t hash, std::function<void()>* deleter) -> Int64Function {
                return qtjambi_function_pointer<TestFunctionCount, qint64(int, qint64, int)>(
                    [i](int a, qint64 b, int c) -> qint64 { return b * 3 + qint64(a) * 0x100000000LL + c + i; }, hash, deleter);
            },
            [](Int64Function fn, int i) -> QString {
                const qint64 b = Q_INT64_C(0x123456789A);
                qint64 expected = b * 3 + qint64(-7) * 0x100000000LL + 11 + i;
                qint64 result = fn(-7, b, 11);
                return result==expected ? QString() : QStringLiteral("returned %1 instead of %2").arg(result).arg(expected);
            });
    default:
        return QStringLiteral("unknown signature %1").arg(signature);
    }
}

} // namespace

namespace FunctionPointerPrivate{
// functionpointer.cpp
void simulateAllocationFailure(bool fail);
}

namespace{

typedef qintptr(*FallbackFunction)(qintptr, qintptr);

struct FallbackPointer{
    FallbackFunction fn;
    std::function<void()> deleter;
    int index;
};

FallbackPointer createFallbackPointer(int i, size_t hash){
    FallbackPointer p{nullptr, {}, i};
    // its own callable type: this CallableHash is created in allocated mode without compiled functions
    p.fn = qtjambi_function_pointer<TestFunctionCount, qintptr(qintptr, qintptr)>(
        [i](qintptr a, qintptr b) -> qintptr { return a * 5 + b + i; }, hash, &p.deleter);
    return p;
}

QString callFallbackPointers(const QList<FallbackPointer>& pointers, const char* phase){
    for(const FallbackPointer& p : pointers){
        qintptr expected = 3 * 5 + 4 + p.index;
        qintptr result = p.fn(3, 4);
        if(result!=expected)
            return QStringLiteral("%1: function pointer #%2 returned %3 instead of %4").arg(QLatin1String(phase)).arg(p.index).arg(result).arg(expected);
    }
    return {};
}

void disposeFallbackPointers(QList<FallbackPointer>& pointers){
    for(FallbackPointer& p : pointers){
        if(p.deleter)
            p.deleter();
    }
    pointers.clear();
}

// Thunks first, then every allocation fails: allocated function pointers have to switch off,
// existing thunks keep working and new function pointers come from the compiled functions
// and the function pointer libraries.
QString checkAllocationFallback(int count, size_t hashBase){
    using namespace FunctionPointerPrivate;
    if(!useAllocatedFunctions())
        return QStringLiteral("allocated function pointers are not active");
    QList<FallbackPointer> thunks;
    QList<FallbackPointer> fallbacks;
    struct Cleanup{
        QList<FallbackPointer>& a;
        QList<FallbackPointer>& b;
        ~Cleanup(){
            simulateAllocationFailure(false);
            disposeFallbackPointers(a);
            disposeFallbackPointers(b);
        }
    } cleanup{thunks, fallbacks};
    for(int i = 0; i < count; ++i){
        FallbackPointer p = createFallbackPointer(i, hashBase + size_t(i));
        if(!p.fn || !QtJambiThunks::isThunk(reinterpret_cast<const void*>(p.fn)))
            return QStringLiteral("before failure: function pointer #%1 is not an allocated thunk").arg(i);
        thunks << p;
    }
    simulateAllocationFailure(true);
    for(int i = count; i < 2*count; ++i){
        FallbackPointer p = createFallbackPointer(i, hashBase + size_t(i));
        if(!p.fn)
            return QStringLiteral("after failure: no function pointer #%1").arg(i);
        if(QtJambiThunks::isThunk(reinterpret_cast<const void*>(p.fn)))
            return QStringLiteral("after failure: function pointer #%1 is an allocated thunk").arg(i);
        fallbacks << p;
    }
    if(useAllocatedFunctions())
        return QStringLiteral("allocated function pointers are still active after a failed allocation");
    simulateAllocationFailure(false);
    QString error = callFallbackPointers(thunks, "thunks created before failure");
    if(error.isEmpty())
        error = callFallbackPointers(fallbacks, "function pointers created after failure");
    if(!error.isEmpty())
        return error;
    // release both kinds and create again: allocation stays switched off, released thunks
    // and compiled functions are reused, more pointers come from the libraries (no new thunk)
    const int releasedThunks = int(thunks.size());
    disposeFallbackPointers(thunks);
    disposeFallbackPointers(fallbacks);
    int reusedThunks = 0;
    for(int i = 0; i < 3*count; ++i){
        FallbackPointer p = createFallbackPointer(i, hashBase + size_t(i));
        if(!p.fn)
            return QStringLiteral("after release: no function pointer #%1").arg(i);
        if(QtJambiThunks::isThunk(reinterpret_cast<const void*>(p.fn)))
            ++reusedThunks;
        fallbacks << p;
    }
    if(useAllocatedFunctions())
        return QStringLiteral("allocated function pointers are active again after release");
    if(reusedThunks>releasedThunks)
        return QStringLiteral("after release: %1 thunks handed out, only %2 were released").arg(reusedThunks).arg(releasedThunks);
    return callFallbackPointers(fallbacks, "function pointers created after release");
}

} // namespace

extern "C" JNIEXPORT jstring JNICALL Java_io_qt_internal_TestUtility_checkFunctionPointerAllocationFallback(JNIEnv *__jni_env, jclass, jint count, jlong hashBase){
    try{
        QString error = checkAllocationFallback(int(count), size_t(hashBase));
        return error.isEmpty() ? nullptr : qtjambi_cast<jstring>(__jni_env, error);
    }catch(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }
    return nullptr;
}

extern "C" JNIEXPORT jstring JNICALL Java_io_qt_internal_TestUtility_checkFunctionPointers(JNIEnv *__jni_env, jclass, jint signature, jint count, jint rounds, jlong hashBase){
    try{
        QString error = checkFunctionPointers(int(signature), int(count), int(rounds), size_t(hashBase));
        return error.isEmpty() ? nullptr : qtjambi_cast<jstring>(__jni_env, error);
    }catch(const JavaException& exn){
        exn.raiseInJava(__jni_env);
    }
    return nullptr;
}
