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

#include "nativecall_p.h"
#include "thunkpool_p.h"
#include <QtCore/QByteArray>
#include <QtCore/qfloat16.h>
#include <cstring>
#include <QtCore/QHash>
#include <QtCore/QMutex>
#include <utility>
#include <type_traits>
#include <vector>
#include <memory>
#include <cstddef>
#include <atomic>
#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#if defined(Q_OS_DARWIN)
#include <pthread.h>
#include <libkern/OSCacheControl.h>
#endif
#endif

/*
 * How the call works
 * ------------------
 * For every ABI the arguments are distributed into a Frame: the integer argument
 * registers (gpr), the floating point argument registers (fpr) and a byte image
 * of the outgoing stack area. The function is then called through a function
 * pointer type that passes all argument registers plus the stack image as
 * trailing machine words, for instance on System V x86-64:
 *
 *     R (*)(u64 rdi, u64 rsi, u64 rdx, u64 rcx, u64 r8, u64 r9, ...)
 *     called with (gpr[0..5], double xmm0..xmm7, word stack[0..N-1])
 *
 * Because all argument registers are occupied by the leading parameters, the
 * trailing words land on the stack exactly in the order of the image. Unused
 * registers and surplus stack words are harmless because all supported
 * conventions are caller-cleanup. The number of stack words is rounded up to a
 * few fixed buckets to limit the number of template instances.
 *
 * Return values are captured with return types that the ABI returns in the
 * required registers: integer (u64), floating point (double), two-register
 * pairs, HFA quads, and "Big<N>" for indirectly returned values. Big<N> makes
 * the compiler pass the hidden result pointer itself (x8 on AArch64, the
 * hidden stack slot on i386, ...). The result is then relocated into the
 * caller's buffer (memcpy or copy-construct + destruct for non-relocatable types).
 * Where the hidden pointer occupies a normal argument register (rdi, rcx, r0)
 * the frame is built with that register reserved and the call drops it from
 * the explicit parameters.
 */

#if defined(Q_PROCESSOR_X86_64) && defined(Q_OS_WIN)
#define QTJAMBI_NATIVECALL_WIN64
#elif defined(Q_PROCESSOR_X86_64)
#define QTJAMBI_NATIVECALL_SYSV_X64
#elif defined(Q_PROCESSOR_ARM_64)
#define QTJAMBI_NATIVECALL_AAPCS64
#elif defined(Q_PROCESSOR_ARM_32) && !defined(Q_OS_WIN) && !defined(__ARM_PCS_VFP)
#define QTJAMBI_NATIVECALL_AAPCS32_SOFTFP
#elif defined(Q_PROCESSOR_X86_32) && !defined(Q_OS_WIN)
#define QTJAMBI_NATIVECALL_I386
#endif

#if defined(_MSC_VER)
// MSVC and clang-cl use the Microsoft C++ ABI, MinGW and llvm-mingw use the Itanium C++ ABI.
#define QTJAMBI_NATIVECALL_MSVC_CXX_ABI
#endif

namespace NativeCall {

namespace {

constexpr size_t MaxStackWords = 128;
constexpr size_t MaxStackBytes = MaxStackWords * sizeof(quintptr);

template<size_t> using Word = quintptr;

inline size_t alignUp(size_t value, size_t alignment){
    return alignment<=1 ? value : (value + alignment - 1) / alignment * alignment;
}

inline double toDouble(quint64 bits){
    double d;
    memcpy(&d, &bits, sizeof(d));
    return d;
}

inline quint64 fromDouble(double d){
    quint64 bits;
    memcpy(&bits, &d, sizeof(bits));
    return bits;
}

// Loads a scalar argument and extends it to 64 bit according to its signedness.
// Floating point values are returned as their bit pattern (zero-extended).
quint64 scalarBits(const Type& type, const void* data){
    switch(type.kind){
    case Kind::SInt8: { qint8 v; memcpy(&v, data, sizeof(v)); return quint64(qint64(v)); }
    case Kind::UInt8: { quint8 v; memcpy(&v, data, sizeof(v)); return v; }
    case Kind::SInt16: { qint16 v; memcpy(&v, data, sizeof(v)); return quint64(qint64(v)); }
    case Kind::UInt16:
    case Kind::Float16: { quint16 v; memcpy(&v, data, sizeof(v)); return v; }
    case Kind::SInt32: { qint32 v; memcpy(&v, data, sizeof(v)); return quint64(qint64(v)); }
    case Kind::UInt32:
    case Kind::Float: { quint32 v; memcpy(&v, data, sizeof(v)); return v; }
    case Kind::SInt64:
    case Kind::UInt64:
    case Kind::Double: { quint64 v; memcpy(&v, data, sizeof(v)); return v; }
    case Kind::Pointer: { quintptr v; memcpy(&v, data, sizeof(v)); return quint64(v); }
    default: return 0;
    }
}

inline quint64 pointerBits(const void* data){
    return quint64(quintptr(data));
}

// Stores the low type.size bytes of bits (little endian targets only).
inline void storeScalar(const Type& type, void* result, quint64 bits){
    if(type.size>0)
        memcpy(result, &bits, type.size);
}

struct Frame {
    quint64 gpr[8];
    quint64 fpr[8];
    alignas(16) unsigned char stack[MaxStackBytes];
    size_t stackSize = 0;
    int ngpr = 0;
    int nfpr = 0;
    // Windows x64: bit i set if register slot i carries a named floating point argument
    unsigned slotMask = 0;

    Frame(){
        memset(gpr, 0, sizeof(gpr));
        memset(fpr, 0, sizeof(fpr));
        memset(stack, 0, sizeof(stack));
    }

    // Places size bytes at the next offset aligned to alignment; the occupied space is rounded up to slot.
    bool push(const void* data, size_t size, size_t alignment, size_t slot){
        size_t offset = alignUp(stackSize, alignment);
        size_t end = offset + alignUp(size, slot);
        if(end > MaxStackBytes)
            return false;
        memcpy(stack + offset, data, size);
        stackSize = end;
        return true;
    }

    bool pushBits(quint64 bits, size_t size, size_t alignment, size_t slot){
        return push(&bits, size, alignment, slot);
    }

    size_t stackWords() const {
        return alignUp(stackSize, sizeof(quintptr)) / sizeof(quintptr);
    }

    const quintptr* words() const {
        return reinterpret_cast<const quintptr*>(stack);
    }
};

template<typename F>
inline auto withStackWords(size_t words, F&& f) -> decltype(f(std::make_index_sequence<0>{})){
    if(words==0)
        return f(std::make_index_sequence<0>{});
    else if(words<=4)
        return f(std::make_index_sequence<4>{});
    else if(words<=8)
        return f(std::make_index_sequence<8>{});
    else if(words<=16)
        return f(std::make_index_sequence<16>{});
    else if(words<=32)
        return f(std::make_index_sequence<32>{});
    else if(words<=64)
        return f(std::make_index_sequence<64>{});
    else
        return f(std::make_index_sequence<MaxStackWords>{});
}

template<typename A, typename B>
struct Pair { A a; B b; };

struct Quad { double d[4]; };

// Return type which every supported ABI returns indirectly through a hidden pointer.
template<size_t N>
struct alignas(64) Big { unsigned char data[N]; };

constexpr size_t MaxIndirectReturnSize = 4096;

void relocate(const Type& type, void* result, void* temporary){
    if(type.metaType.isValid()
            && type.nonTrivialForCalls
            && !(type.metaType.flags() & QMetaType::RelocatableType)){
        if(type.metaType.construct(result, temporary)){
            type.metaType.destruct(temporary);
            return;
        }
    }
    memcpy(result, temporary, type.size);
}

inline void setError(QString* errorMessage, const QString& message){
    if(errorMessage)
        *errorMessage = message;
}

inline bool tooManyArguments(QString* errorMessage){
    setError(errorMessage, QStringLiteral("Too many arguments: the outgoing stack area exceeds %1 bytes.").arg(MaxStackBytes));
    return false;
}

/*
 * ABI specific part. Every block defines:
 *   template<typename R, size_t... I> R invokeDirect(fn, frame, std::index_sequence<I...>)
 *   template<typename R, size_t... I> R invokeHiddenResult(fn, frame, std::index_sequence<I...>)
 *       (only where the hidden result pointer occupies the first argument register)
 *   bool callImpl(fn, returnType, result, arguments, count, fixedCount, errorMessage)
 */

template<typename R, typename Frm, typename Invoker>
inline R invokeWithStack(const Frm& frame, Invoker&& invoker){
    return withStackWords(frame.stackWords(), invoker);
}

#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
// MSVC (x64 and arm64): a class argument follows the C rules only if its copy constructor
// is trivial and either its destructor is trivial as well or the class is small (x64: up to
// 8 bytes, arm64: up to 16 bytes). Otherwise - e.g. QMap, QString, QList: one d-pointer with
// non-trivial copy constructor - the caller passes a pointer to a temporary copy, which the
// callee destroys like any by-value argument.
inline bool msvcPassesByValue(const Type& t, size_t smallSize){
    return !t.nonTrivialCopy && (!t.nonTrivialDestruction || t.size<=smallSize);
}
#endif

#if defined(QTJAMBI_NATIVECALL_SYSV_X64)

const char* const AbiName = "System V x86-64";

template<typename R, size_t... I>
R invokeDirect(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    // The variadic tail makes the compiler set %al (number of vector registers) for variadic callees.
    using Function = R(*)(quint64, quint64, quint64, quint64, quint64, quint64, ...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(f.gpr[0], f.gpr[1], f.gpr[2], f.gpr[3], f.gpr[4], f.gpr[5],
                                          toDouble(f.fpr[0]), toDouble(f.fpr[1]), toDouble(f.fpr[2]), toDouble(f.fpr[3]),
                                          toDouble(f.fpr[4]), toDouble(f.fpr[5]), toDouble(f.fpr[6]), toDouble(f.fpr[7]),
                                          s[I]...);
}

// %rdi carries the hidden result pointer, the frame reserved gpr[0] for it.
template<typename R, size_t... I>
R invokeHiddenResult(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(quint64, quint64, quint64, quint64, quint64, ...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(f.gpr[1], f.gpr[2], f.gpr[3], f.gpr[4], f.gpr[5],
                                          toDouble(f.fpr[0]), toDouble(f.fpr[1]), toDouble(f.fpr[2]), toDouble(f.fpr[3]),
                                          toDouble(f.fpr[4]), toDouble(f.fpr[5]), toDouble(f.fpr[6]), toDouble(f.fpr[7]),
                                          s[I]...);
}

enum class EightbyteClass : quint8 { None, Integer, Sse };

// Returns false if the aggregate is of class MEMORY (or passed by invisible reference).
bool classifyEightbytes(const Type& t, EightbyteClass cls[2]){
    cls[0] = cls[1] = EightbyteClass::None;
    if(t.kind!=Kind::Aggregate || t.nonTrivialForCalls || t.size==0 || t.size>16)
        return false;
    const int count = t.size>8 ? 2 : 1;
    if(t.fieldCount<0){
        for(int k=0; k<count; ++k)
            cls[k] = EightbyteClass::Integer;
        return true;
    }
    for(int i=0; i<t.fieldCount; ++i){
        const Field& field = t.fields[i];
        if(field.size==0 || field.offset % field.size != 0)
            return false; // unaligned member
        int k = field.offset / 8;
        if(k>=count || (field.offset + field.size - 1) / 8 != k)
            return false;
        EightbyteClass c = field.isFloatingPoint ? EightbyteClass::Sse : EightbyteClass::Integer;
        if(cls[k]==EightbyteClass::None)
            cls[k] = c;
        else if(cls[k]!=c)
            cls[k] = EightbyteClass::Integer;
    }
    for(int k=0; k<count; ++k){
        if(cls[k]==EightbyteClass::None)
            cls[k] = EightbyteClass::Sse; // padding only
    }
    return true;
}

bool prepare(Frame& f, const Argument* arguments, int argumentCount, bool hiddenResult, QString* errorMessage){
    f.ngpr = hiddenResult ? 1 : 0;
    auto passInteger = [&f](quint64 bits) -> bool {
        if(f.ngpr<6){
            f.gpr[f.ngpr++] = bits;
            return true;
        }
        return f.pushBits(bits, 8, 8, 8);
    };
    for(int i=0; i<argumentCount; ++i){
        const Type& t = *arguments[i].type;
        const void* data = arguments[i].data;
        bool ok = true;
        if(t.isIntegral() || t.kind==Kind::Pointer){
            ok = passInteger(scalarBits(t, data));
        }else if(t.isFloatingPoint()){
            if(f.nfpr<8){
                f.fpr[f.nfpr++] = scalarBits(t, data);
            }else{
                ok = f.pushBits(scalarBits(t, data), 8, 8, 8);
            }
        }else if(t.kind==Kind::Aggregate){
            if(t.nonTrivialForCalls){
                ok = passInteger(pointerBits(data));
            }else{
                EightbyteClass cls[2];
                bool inRegisters = false;
                if(classifyEightbytes(t, cls)){
                    const int count = t.size>8 ? 2 : 1;
                    int integers = 0, sse = 0;
                    for(int k=0; k<count; ++k)
                        ++(cls[k]==EightbyteClass::Integer ? integers : sse);
                    if(f.ngpr+integers<=6 && f.nfpr+sse<=8){
                        for(int k=0; k<count; ++k){
                            quint64 bits = 0;
                            memcpy(&bits, reinterpret_cast<const char*>(data)+8*k, qMin<size_t>(8, t.size-8*k));
                            if(cls[k]==EightbyteClass::Integer)
                                f.gpr[f.ngpr++] = bits;
                            else
                                f.fpr[f.nfpr++] = bits;
                        }
                        inRegisters = true;
                    }
                }
                if(!inRegisters)
                    ok = f.push(data, t.size, qMax<size_t>(8, t.alignment), 8);
            }
        }else{
            setError(errorMessage, QStringLiteral("Argument %1: void is not a valid argument type.").arg(i+1));
            return false;
        }
        if(!ok)
            return tooManyArguments(errorMessage);
    }
    return true;
}

template<size_t N>
bool callIndirect(QFunctionPointer fn, const Frame& f, const Type& returnType, void* result){
    Big<N> big = invokeWithStack<Big<N>>(f, [&](auto seq){ return invokeHiddenResult<Big<N>>(fn, f, seq); });
    relocate(returnType, result, big.data);
    return true;
}

bool callImpl(QFunctionPointer fn, const Type& returnType, void* result, const Argument* arguments, int argumentCount, int, QString* errorMessage){
    Frame f;
    EightbyteClass cls[2] = {EightbyteClass::None, EightbyteClass::None};
    bool indirect = returnType.kind==Kind::Aggregate && !classifyEightbytes(returnType, cls);
    if(!prepare(f, arguments, argumentCount, indirect, errorMessage))
        return false;
    auto call = [&](auto tag){
        using R = typename decltype(tag)::type;
        return invokeWithStack<R>(f, [&](auto seq){ return invokeDirect<R>(fn, f, seq); });
    };
    if(returnType.isVoid() || returnType.isIntegral() || returnType.kind==Kind::Pointer){
        quint64 r = call(std::common_type<quint64>{});
        storeScalar(returnType, result, r);
    }else if(returnType.isFloatingPoint()){
        double r = call(std::common_type<double>{});
        storeScalar(returnType, result, fromDouble(r));
    }else if(indirect){
        if(returnType.size<=64) return callIndirect<64>(fn, f, returnType, result);
        if(returnType.size<=256) return callIndirect<256>(fn, f, returnType, result);
        if(returnType.size<=1024) return callIndirect<1024>(fn, f, returnType, result);
        if(returnType.size<=MaxIndirectReturnSize) return callIndirect<MaxIndirectReturnSize>(fn, f, returnType, result);
        setError(errorMessage, QStringLiteral("Return type too large (%1 bytes).").arg(returnType.size));
        return false;
    }else{
        quint64 out[2] = {0, 0};
        if(returnType.size<=8){
            if(cls[0]==EightbyteClass::Sse)
                out[0] = fromDouble(call(std::common_type<double>{}));
            else
                out[0] = call(std::common_type<quint64>{});
        }else if(cls[0]==EightbyteClass::Integer && cls[1]==EightbyteClass::Integer){
            auto r = call(std::common_type<Pair<quint64,quint64>>{});
            out[0] = r.a; out[1] = r.b;
        }else if(cls[0]==EightbyteClass::Sse && cls[1]==EightbyteClass::Sse){
            auto r = call(std::common_type<Pair<double,double>>{});
            out[0] = fromDouble(r.a); out[1] = fromDouble(r.b);
        }else if(cls[0]==EightbyteClass::Sse){
            auto r = call(std::common_type<Pair<double,quint64>>{});
            out[0] = fromDouble(r.a); out[1] = r.b;
        }else{
            auto r = call(std::common_type<Pair<quint64,double>>{});
            out[0] = r.a; out[1] = fromDouble(r.b);
        }
        memcpy(result, out, returnType.size);
    }
    return true;
}

#elif defined(QTJAMBI_NATIVECALL_WIN64)

const char* const AbiName = "Windows x64";

/*
 * Every argument occupies one 8 byte slot; the first four slots are passed in
 * rcx/xmm0, rdx/xmm1, r8/xmm2, r9/xmm3, the slot's type decides which one.
 * The call is made through a function type whose first four parameters are double
 * for named floating point arguments and quint64 otherwise (bit 0..3 of the frame's
 * slotMask). Variadic floating point arguments are passed as quint64: the callee
 * reads them from the integer register (va_arg uses the home area of rcx..r9).
 * A purely variadic function type passing everything as double is not an option:
 * MinGW GCC does not duplicate such values into the integer registers.
 */
template<bool FloatingPoint>
using Win64Slot = std::conditional_t<FloatingPoint, double, quint64>;

template<bool FloatingPoint>
inline Win64Slot<FloatingPoint> win64Slot(quint64 bits){
    if constexpr(FloatingPoint)
        return toDouble(bits);
    else
        return bits;
}

template<typename R, unsigned Mask, size_t... I>
R invokeDirectMasked(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(Win64Slot<!!(Mask&1)>, Win64Slot<!!(Mask&2)>, Win64Slot<!!(Mask&4)>, Win64Slot<!!(Mask&8)>, Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(win64Slot<!!(Mask&1)>(f.gpr[0]), win64Slot<!!(Mask&2)>(f.gpr[1]),
                                          win64Slot<!!(Mask&4)>(f.gpr[2]), win64Slot<!!(Mask&8)>(f.gpr[3]),
                                          s[I]...);
}

// rcx carries the hidden result pointer, the frame reserved slot 0 for it.
template<typename R, unsigned Mask, size_t... I>
R invokeHiddenResultMasked(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(Win64Slot<!!(Mask&2)>, Win64Slot<!!(Mask&4)>, Win64Slot<!!(Mask&8)>, Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(win64Slot<!!(Mask&2)>(f.gpr[1]), win64Slot<!!(Mask&4)>(f.gpr[2]),
                                          win64Slot<!!(Mask&8)>(f.gpr[3]),
                                          s[I]...);
}

// Calls f(std::integral_constant<unsigned, mask>) for a runtime mask of four bits.
template<typename F>
inline auto withSlotMask(unsigned mask, F&& f) -> decltype(f(std::integral_constant<unsigned, 0>{})){
    switch(mask & 0xF){
    case 0x1: return f(std::integral_constant<unsigned, 0x1>{});
    case 0x2: return f(std::integral_constant<unsigned, 0x2>{});
    case 0x3: return f(std::integral_constant<unsigned, 0x3>{});
    case 0x4: return f(std::integral_constant<unsigned, 0x4>{});
    case 0x5: return f(std::integral_constant<unsigned, 0x5>{});
    case 0x6: return f(std::integral_constant<unsigned, 0x6>{});
    case 0x7: return f(std::integral_constant<unsigned, 0x7>{});
    case 0x8: return f(std::integral_constant<unsigned, 0x8>{});
    case 0x9: return f(std::integral_constant<unsigned, 0x9>{});
    case 0xA: return f(std::integral_constant<unsigned, 0xA>{});
    case 0xB: return f(std::integral_constant<unsigned, 0xB>{});
    case 0xC: return f(std::integral_constant<unsigned, 0xC>{});
    case 0xD: return f(std::integral_constant<unsigned, 0xD>{});
    case 0xE: return f(std::integral_constant<unsigned, 0xE>{});
    case 0xF: return f(std::integral_constant<unsigned, 0xF>{});
    default: return f(std::integral_constant<unsigned, 0x0>{});
    }
}

template<typename R, size_t... I>
R invokeDirect(QFunctionPointer fn, const Frame& f, std::index_sequence<I...> seq){
    return withSlotMask(f.slotMask, [&](auto mask){ return invokeDirectMasked<R, decltype(mask)::value>(fn, f, seq); });
}

template<typename R, size_t... I>
R invokeHiddenResult(QFunctionPointer fn, const Frame& f, std::index_sequence<I...> seq){
    // slot 0 is the hidden result pointer: only the bits of slot 1..3 matter
    return withSlotMask(f.slotMask & 0xE, [&](auto mask){ return invokeHiddenResultMasked<R, decltype(mask)::value>(fn, f, seq); });
}

inline bool isRegisterSized(size_t size){
    return size==1 || size==2 || size==4 || size==8;
}

bool prepare(Frame& f, const Argument* arguments, int argumentCount, int fixedArgumentCount, bool hiddenResult, QString* errorMessage){
    int slot = hiddenResult ? 1 : 0;
    auto pass = [&f, &slot](quint64 bits) -> bool {
        if(slot<4){
            f.gpr[slot++] = bits;
            return true;
        }
        ++slot;
        return f.pushBits(bits, 8, 8, 8);
    };
    for(int i=0; i<argumentCount; ++i){
        const Type& t = *arguments[i].type;
        const void* data = arguments[i].data;
        bool ok = true;
        if(t.isScalar()){
            // named floating point arguments in xmm, variadic ones in the integer register
            if(slot<4 && t.isFloatingPoint() && (fixedArgumentCount<0 || i<fixedArgumentCount))
                f.slotMask |= 1u << slot;
            ok = pass(scalarBits(t, data));
        }else if(t.kind==Kind::Aggregate){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
            const bool byValue = isRegisterSized(t.size) && msvcPassesByValue(t, 8);
#else
            const bool byValue = isRegisterSized(t.size) && !t.nonTrivialForCalls;
#endif
            if(byValue){
                quint64 bits = 0;
                memcpy(&bits, data, t.size);
                ok = pass(bits);
            }else{
                ok = pass(pointerBits(data));
            }
        }else{
            setError(errorMessage, QStringLiteral("Argument %1: void is not a valid argument type.").arg(i+1));
            return false;
        }
        if(!ok)
            return tooManyArguments(errorMessage);
    }
    return true;
}

template<size_t N>
bool callIndirect(QFunctionPointer fn, const Frame& f, const Type& returnType, void* result){
    Big<N> big = invokeWithStack<Big<N>>(f, [&](auto seq){ return invokeHiddenResult<Big<N>>(fn, f, seq); });
    relocate(returnType, result, big.data);
    return true;
}

bool callImpl(QFunctionPointer fn, const Type& returnType, void* result, const Argument* arguments, int argumentCount, int fixedArgumentCount, QString* errorMessage){
    Frame f;
    bool indirect = false;
    if(returnType.kind==Kind::Aggregate){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
        // MSVC: only C++03 PODs (no user provided constructors) are returned in rax
        indirect = !isRegisterSized(returnType.size) || !returnType.isCxxAggregate || returnType.hasUserConstructors;
#else
        indirect = !isRegisterSized(returnType.size) || returnType.nonTrivialForCalls;
#endif
    }
    if(!prepare(f, arguments, argumentCount, fixedArgumentCount, indirect, errorMessage))
        return false;
    auto call = [&](auto tag){
        using R = typename decltype(tag)::type;
        return invokeWithStack<R>(f, [&](auto seq){ return invokeDirect<R>(fn, f, seq); });
    };
    if(returnType.isFloatingPoint()){
        double r = call(std::common_type<double>{});
        storeScalar(returnType, result, fromDouble(r));
    }else if(indirect){
        if(returnType.size<=64) return callIndirect<64>(fn, f, returnType, result);
        if(returnType.size<=256) return callIndirect<256>(fn, f, returnType, result);
        if(returnType.size<=1024) return callIndirect<1024>(fn, f, returnType, result);
        if(returnType.size<=MaxIndirectReturnSize) return callIndirect<MaxIndirectReturnSize>(fn, f, returnType, result);
        setError(errorMessage, QStringLiteral("Return type too large (%1 bytes).").arg(returnType.size));
        return false;
    }else{
        // void, integers, pointers and register sized aggregates are returned in rax
        quint64 r = call(std::common_type<quint64>{});
        storeScalar(returnType, result, r);
    }
    return true;
}

#elif defined(QTJAMBI_NATIVECALL_AAPCS64)

#if defined(Q_OS_DARWIN)
const char* const AbiName = "Apple arm64";
#define QTJAMBI_NATIVECALL_APPLE_ARM64
#elif defined(Q_OS_WIN)
const char* const AbiName = "Windows arm64";
#define QTJAMBI_NATIVECALL_WINDOWS_ARM64
#else
const char* const AbiName = "AAPCS64";
#endif

template<typename R, size_t... I>
R invokeDirect(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(quint64, quint64, quint64, quint64, quint64, quint64, quint64, quint64,
                          double, double, double, double, double, double, double, double,
                          Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(f.gpr[0], f.gpr[1], f.gpr[2], f.gpr[3], f.gpr[4], f.gpr[5], f.gpr[6], f.gpr[7],
                                          toDouble(f.fpr[0]), toDouble(f.fpr[1]), toDouble(f.fpr[2]), toDouble(f.fpr[3]),
                                          toDouble(f.fpr[4]), toDouble(f.fpr[5]), toDouble(f.fpr[6]), toDouble(f.fpr[7]),
                                          s[I]...);
}

// Number of members of a homogeneous floating point aggregate (1..4) or 0.
int homogeneousFloatCount(const Type& t, quint8& elementSize){
    if(t.kind!=Kind::Aggregate || t.fieldCount<1 || t.fieldCount>4)
        return 0;
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
    // MSVC: HFAs must not have non-trivial constructors, destructors or assignment operators.
    if(!t.isCxxAggregate)
        return 0;
#else
    if(t.nonTrivialForCalls)
        return 0;
#endif
    elementSize = t.fields[0].size;
    for(int i=0; i<t.fieldCount; ++i){
        const Field& field = t.fields[i];
        if(!field.isFloatingPoint || field.size!=elementSize || field.offset!=i*elementSize)
            return 0;
    }
    if(size_t(elementSize) * size_t(t.fieldCount) != t.size)
        return 0;
    return t.fieldCount;
}

bool prepare(Frame& f, const Argument* arguments, int argumentCount, int fixedArgumentCount, bool resultInX0, QString* errorMessage){
    f.ngpr = resultInX0 ? 1 : 0;
    // Apple arm64 packs stack arguments by their natural size and alignment.
#ifdef QTJAMBI_NATIVECALL_APPLE_ARM64
    auto pushScalar = [&f](quint64 bits, size_t size) -> bool { return f.pushBits(bits, size, size, 1); };
#else
    auto pushScalar = [&f](quint64 bits, size_t) -> bool { return f.pushBits(bits, 8, 8, 8); };
#endif
    auto passInteger = [&](quint64 bits, size_t size) -> bool {
        if(f.ngpr<8){
            f.gpr[f.ngpr++] = bits;
            return true;
        }
        return pushScalar(bits, size);
    };
    for(int i=0; i<argumentCount; ++i){
        const Type& t = *arguments[i].type;
        const void* data = arguments[i].data;
        const bool isVariadic = fixedArgumentCount>=0 && i>=fixedArgumentCount;
        bool ok = true;
        if(t.isVoid()){
            setError(errorMessage, QStringLiteral("Argument %1: void is not a valid argument type.").arg(i+1));
            return false;
        }
#ifdef QTJAMBI_NATIVECALL_APPLE_ARM64
        if(isVariadic){
            // Apple: all variadic arguments are passed on the stack in 8 byte slots.
            if(t.isScalar()){
                ok = f.pushBits(scalarBits(t, data), 8, 8, 8);
            }else{
                quint8 elementSize = 0;
                if(t.nonTrivialForCalls || (t.size>16 && homogeneousFloatCount(t, elementSize)==0))
                    ok = f.pushBits(pointerBits(data), 8, 8, 8);
                else
                    ok = f.push(data, t.size, qBound<size_t>(8, t.alignment, 16), 8);
            }
            if(!ok)
                return tooManyArguments(errorMessage);
            continue;
        }
#endif
#ifdef QTJAMBI_NATIVECALL_WINDOWS_ARM64
        // Windows: variadic floating point values and HFAs are passed like integers.
        const bool fpInIntegerRegisters = isVariadic;
#else
        const bool fpInIntegerRegisters = false;
        Q_UNUSED(isVariadic)
#endif
        if(t.isIntegral() || t.kind==Kind::Pointer || (t.isFloatingPoint() && fpInIntegerRegisters)){
            ok = passInteger(scalarBits(t, data), t.size);
        }else if(t.isFloatingPoint()){
            if(f.nfpr<8)
                f.fpr[f.nfpr++] = scalarBits(t, data);
            else
                ok = pushScalar(scalarBits(t, data), t.size);
        }else{
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
            if(!msvcPassesByValue(t, 16)){
#else
            if(t.nonTrivialForCalls){
#endif
                ok = passInteger(pointerBits(data), sizeof(void*));
                if(!ok)
                    return tooManyArguments(errorMessage);
                continue;
            }
            quint8 elementSize = 0;
            const int hfa = fpInIntegerRegisters ? 0 : homogeneousFloatCount(t, elementSize);
            if(hfa>0){
                if(f.nfpr+hfa<=8){
                    for(int k=0; k<hfa; ++k){
                        quint64 bits = 0;
                        memcpy(&bits, reinterpret_cast<const char*>(data)+k*elementSize, elementSize);
                        f.fpr[f.nfpr++] = bits;
                    }
                }else{
                    f.nfpr = 8;
#ifdef QTJAMBI_NATIVECALL_APPLE_ARM64
                    ok = f.push(data, t.size, elementSize, 1);
#else
                    ok = f.push(data, t.size, qBound<size_t>(8, t.alignment, 16), 8);
#endif
                }
            }else if(t.size>16){
                // passed by reference to the caller's copy
                ok = passInteger(pointerBits(data), sizeof(void*));
            }else{
                const int words = int((t.size + 7) / 8);
                if(t.alignment>=16)
                    f.ngpr = int(alignUp(size_t(f.ngpr), 2));
                if(f.ngpr+words<=8){
                    for(int k=0; k<words; ++k){
                        quint64 bits = 0;
                        memcpy(&bits, reinterpret_cast<const char*>(data)+8*k, qMin<size_t>(8, t.size-8*k));
                        f.gpr[f.ngpr++] = bits;
                    }
                }else if(fpInIntegerRegisters && f.ngpr<8){
                    // Windows variadic: composite split between x7 and the stack
                    size_t inRegisters = size_t(8-f.ngpr)*8;
                    for(int k=0; f.ngpr<8; ++k){
                        quint64 bits = 0;
                        memcpy(&bits, reinterpret_cast<const char*>(data)+8*k, 8);
                        f.gpr[f.ngpr++] = bits;
                    }
                    ok = f.push(reinterpret_cast<const char*>(data)+inRegisters, t.size-inRegisters, 8, 8);
                }else{
                    f.ngpr = 8;
                    ok = f.push(data, t.size, qBound<size_t>(8, t.alignment, 16), 8);
                }
            }
        }
        if(!ok)
            return tooManyArguments(errorMessage);
    }
    return true;
}

template<size_t N>
bool callIndirect(QFunctionPointer fn, const Frame& f, const Type& returnType, void* result){
    // x8 carries the hidden result pointer, it is no argument register.
    Big<N> big = invokeWithStack<Big<N>>(f, [&](auto seq){ return invokeDirect<Big<N>>(fn, f, seq); });
    relocate(returnType, result, big.data);
    return true;
}

bool callImpl(QFunctionPointer fn, const Type& returnType, void* result, const Argument* arguments, int argumentCount, int fixedArgumentCount, QString* errorMessage){
    Frame f;
    bool resultInX0 = false;
    bool indirect = false;
    int hfa = 0;
    quint8 elementSize = 0;
    if(returnType.kind==Kind::Aggregate){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
        // MSVC: non-aggregate C++ types are returned through a pointer passed in x0.
        resultInX0 = !returnType.isCxxAggregate || returnType.hasUserConstructors;
#else
        indirect = returnType.nonTrivialForCalls;
#endif
        if(!resultInX0 && !indirect){
            hfa = homogeneousFloatCount(returnType, elementSize);
            indirect = hfa==0 && returnType.size>16;
        }
    }
    if(!prepare(f, arguments, argumentCount, fixedArgumentCount, resultInX0, errorMessage))
        return false;
    auto call = [&](auto tag){
        using R = typename decltype(tag)::type;
        return invokeWithStack<R>(f, [&](auto seq){ return invokeDirect<R>(fn, f, seq); });
    };
    if(resultInX0){
        f.gpr[0] = pointerBits(result);
        (void)call(std::common_type<quint64>{});
    }else if(returnType.isVoid() || returnType.isIntegral() || returnType.kind==Kind::Pointer){
        quint64 r = call(std::common_type<quint64>{});
        storeScalar(returnType, result, r);
    }else if(returnType.isFloatingPoint()){
        double r = call(std::common_type<double>{});
        storeScalar(returnType, result, fromDouble(r));
    }else if(indirect){
        if(returnType.size<=64) return callIndirect<64>(fn, f, returnType, result);
        if(returnType.size<=256) return callIndirect<256>(fn, f, returnType, result);
        if(returnType.size<=1024) return callIndirect<1024>(fn, f, returnType, result);
        if(returnType.size<=MaxIndirectReturnSize) return callIndirect<MaxIndirectReturnSize>(fn, f, returnType, result);
        setError(errorMessage, QStringLiteral("Return type too large (%1 bytes).").arg(returnType.size));
        return false;
    }else if(hfa>0){
        // HFA members are returned in v0..v3, each in the low bits of the register.
        Quad r = call(std::common_type<Quad>{});
        for(int k=0; k<hfa; ++k){
            quint64 bits = fromDouble(r.d[k]);
            memcpy(reinterpret_cast<char*>(result)+k*elementSize, &bits, elementSize);
        }
    }else{
        auto r = call(std::common_type<Pair<quint64,quint64>>{});
        quint64 out[2] = {r.a, r.b};
        memcpy(result, out, returnType.size);
    }
    return true;
}

#elif defined(QTJAMBI_NATIVECALL_AAPCS32_SOFTFP)

const char* const AbiName = "AAPCS32 soft-float";

template<typename R, size_t... I>
R invokeDirect(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(quint32, quint32, quint32, quint32, Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(quint32(f.gpr[0]), quint32(f.gpr[1]), quint32(f.gpr[2]), quint32(f.gpr[3]), s[I]...);
}

// r0 carries the hidden result pointer, the frame reserved r0 for it.
template<typename R, size_t... I>
R invokeHiddenResult(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(quint32, quint32, quint32, Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(quint32(f.gpr[1]), quint32(f.gpr[2]), quint32(f.gpr[3]), s[I]...);
}

bool prepare(Frame& f, const Argument* arguments, int argumentCount, bool hiddenResult, QString* errorMessage){
    f.ngpr = hiddenResult ? 1 : 0;
    for(int i=0; i<argumentCount; ++i){
        const Type& t = *arguments[i].type;
        const void* data = arguments[i].data;
        bool ok = true;
        if(t.isVoid()){
            setError(errorMessage, QStringLiteral("Argument %1: void is not a valid argument type.").arg(i+1));
            return false;
        }
        if(t.isScalar() && t.size<=4){
            quint64 bits = scalarBits(t, data);
            if(f.ngpr<4)
                f.gpr[f.ngpr++] = quint32(bits);
            else
                ok = f.pushBits(bits, 4, 4, 4);
        }else if(t.isScalar()){
            // 64 bit values use an even register pair or 8 byte aligned stack
            quint64 bits = scalarBits(t, data);
            f.ngpr = int(alignUp(size_t(f.ngpr), 2));
            if(f.ngpr<=2){
                f.gpr[f.ngpr++] = quint32(bits);
                f.gpr[f.ngpr++] = quint32(bits >> 32);
            }else{
                f.ngpr = 4;
                ok = f.pushBits(bits, 8, 8, 8);
            }
        }else if(t.nonTrivialForCalls){
            if(f.ngpr<4)
                f.gpr[f.ngpr++] = quint32(quintptr(data));
            else
                ok = f.pushBits(pointerBits(data), 4, 4, 4);
        }else{
            const size_t alignment = t.alignment>=8 ? 8 : 4;
            const size_t size = alignUp(t.size, 4);
            if(alignment==8)
                f.ngpr = int(alignUp(size_t(f.ngpr), 2));
            size_t offset = 0;
            if(f.ngpr<4 && (f.stackSize==0 || f.ngpr + size/4 <= 4)){
                // may be split between core registers and stack as long as no argument is on the stack yet
                while(f.ngpr<4 && offset<t.size){
                    quint32 bits = 0;
                    memcpy(&bits, reinterpret_cast<const char*>(data)+offset, qMin<size_t>(4, t.size-offset));
                    f.gpr[f.ngpr++] = bits;
                    offset += 4;
                }
            }else{
                f.ngpr = 4;
            }
            if(offset<t.size)
                ok = f.push(reinterpret_cast<const char*>(data)+offset, t.size-offset, offset==0 ? alignment : 4, 4);
        }
        if(!ok)
            return tooManyArguments(errorMessage);
    }
    return true;
}

template<size_t N>
bool callIndirect(QFunctionPointer fn, const Frame& f, const Type& returnType, void* result){
    Big<N> big = invokeWithStack<Big<N>>(f, [&](auto seq){ return invokeHiddenResult<Big<N>>(fn, f, seq); });
    relocate(returnType, result, big.data);
    return true;
}

bool callImpl(QFunctionPointer fn, const Type& returnType, void* result, const Argument* arguments, int argumentCount, int, QString* errorMessage){
    Frame f;
    // composite types up to 4 bytes are returned in r0
    bool indirect = returnType.kind==Kind::Aggregate && (returnType.nonTrivialForCalls || returnType.size>4);
    if(!prepare(f, arguments, argumentCount, indirect, errorMessage))
        return false;
    auto call = [&](auto tag){
        using R = typename decltype(tag)::type;
        return invokeWithStack<R>(f, [&](auto seq){ return invokeDirect<R>(fn, f, seq); });
    };
    if(indirect){
        if(returnType.size<=64) return callIndirect<64>(fn, f, returnType, result);
        if(returnType.size<=256) return callIndirect<256>(fn, f, returnType, result);
        if(returnType.size<=1024) return callIndirect<1024>(fn, f, returnType, result);
        if(returnType.size<=MaxIndirectReturnSize) return callIndirect<MaxIndirectReturnSize>(fn, f, returnType, result);
        setError(errorMessage, QStringLiteral("Return type too large (%1 bytes).").arg(returnType.size));
        return false;
    }else if(returnType.size>4){
        // 64 bit integers and doubles in r0:r1
        quint64 r = call(std::common_type<quint64>{});
        storeScalar(returnType, result, r);
    }else{
        quint32 r = call(std::common_type<quint32>{});
        storeScalar(returnType, result, r);
    }
    return true;
}

#elif defined(QTJAMBI_NATIVECALL_I386)

const char* const AbiName = "i386 System V";

template<typename R, size_t... I>
R invokeDirect(QFunctionPointer fn, const Frame& f, std::index_sequence<I...>){
    using Function = R(*)(Word<I>...);
    const quintptr* s = f.words();
    (void)s;
    return reinterpret_cast<Function>(fn)(s[I]...);
}

bool prepare(Frame& f, const Argument* arguments, int argumentCount, QString* errorMessage){
    for(int i=0; i<argumentCount; ++i){
        const Type& t = *arguments[i].type;
        const void* data = arguments[i].data;
        bool ok = true;
        if(t.isVoid()){
            setError(errorMessage, QStringLiteral("Argument %1: void is not a valid argument type.").arg(i+1));
            return false;
        }
        if(t.isScalar()){
            ok = f.pushBits(scalarBits(t, data), qMax<size_t>(4, t.size), 4, 4);
        }else if(t.nonTrivialForCalls){
            ok = f.pushBits(pointerBits(data), 4, 4, 4);
        }else{
            ok = f.push(data, t.size, 4, 4);
        }
        if(!ok)
            return tooManyArguments(errorMessage);
    }
    return true;
}

template<size_t N>
bool callIndirect(QFunctionPointer fn, const Frame& f, const Type& returnType, void* result){
    // the hidden result pointer is pushed (and popped by the callee) by the compiler
    Big<N> big = invokeWithStack<Big<N>>(f, [&](auto seq){ return invokeDirect<Big<N>>(fn, f, seq); });
    relocate(returnType, result, big.data);
    return true;
}

bool callImpl(QFunctionPointer fn, const Type& returnType, void* result, const Argument* arguments, int argumentCount, int, QString* errorMessage){
    Frame f;
    if(!prepare(f, arguments, argumentCount, errorMessage))
        return false;
    auto call = [&](auto tag){
        using R = typename decltype(tag)::type;
        return invokeWithStack<R>(f, [&](auto seq){ return invokeDirect<R>(fn, f, seq); });
    };
    if(returnType.kind==Kind::Aggregate){
        // i386 System V returns all aggregates in memory
        if(returnType.size<=64) return callIndirect<64>(fn, f, returnType, result);
        if(returnType.size<=256) return callIndirect<256>(fn, f, returnType, result);
        if(returnType.size<=1024) return callIndirect<1024>(fn, f, returnType, result);
        if(returnType.size<=MaxIndirectReturnSize) return callIndirect<MaxIndirectReturnSize>(fn, f, returnType, result);
        setError(errorMessage, QStringLiteral("Return type too large (%1 bytes).").arg(returnType.size));
        return false;
    }else if(returnType.kind==Kind::Float || returnType.kind==Kind::Double){
        // returned in st(0); reading it as double is exact for float as well
        double r = call(std::common_type<double>{});
        if(returnType.kind==Kind::Float){
            float fl = float(r);
            memcpy(result, &fl, sizeof(fl));
        }else{
            memcpy(result, &r, sizeof(r));
        }
    }else if(returnType.kind==Kind::Float16){
        setError(errorMessage, QStringLiteral("Half precision return values are not supported on %1.").arg(QLatin1String(AbiName)));
        return false;
    }else if(returnType.size>4){
        quint64 r = call(std::common_type<quint64>{}); // edx:eax
        storeScalar(returnType, result, r);
    }else{
        quint32 r = call(std::common_type<quint32>{}); // eax
        storeScalar(returnType, result, r);
    }
    return true;
}

#else

const char* const AbiName = "unsupported";

#endif

// Natural alignment of a scalar member inside a struct.
size_t memberAlignment(size_t size){
#if defined(Q_PROCESSOR_X86_32) && !defined(Q_OS_WIN)
    return qMin<size_t>(size, 4);
#else
    return size;
#endif
}

struct KnownLayout {
    const char* name;
    const char* layout;
};

/*
 * Member layouts of Qt value types that are typically passed or returned by value.
 * Only types containing floating point members strictly need an entry because
 * aggregates of unknown layout are classified as integers; the remaining entries
 * document the layout and are validated against the meta type's size.
 * Layout characters: b=8 bit, s=16 bit, i=32 bit, l=64 bit integer, p=pointer,
 * h=half, f=float, d=double, r=qreal.
 */
const KnownLayout knownLayouts[] = {
    {"QPoint", "ii"},
    {"QPointF", "rr"},
    {"QSize", "ii"},
    {"QSizeF", "rr"},
    {"QRect", "iiii"},
    {"QRectF", "rrrr"},
    {"QLine", "iiii"},
    {"QLineF", "rrrr"},
    {"QMargins", "iiii"},
    {"QMarginsF", "rrrr"},
    {"QVector2D", "ff"},
    {"QVector3D", "fff"},
    {"QVector4D", "ffff"},
    {"QQuaternion", "ffff"},
    {"QChar", "s"},
    {"QLatin1Char", "b"},
    {"QTime", "i"},
    {"QDate", "l"},
    {"QRgba64", "l"},
#ifdef QFLOAT16_IS_NATIVE
    {"qfloat16", "h"},
#else
    {"qfloat16", "s"},
#endif
};

} // anonymous namespace

Type Type::scalar(Kind kind){
    Type t;
    t.kind = kind;
    t.fieldCount = 0;
    switch(kind){
    case Kind::Void: t.size = 0; t.alignment = 1; break;
    case Kind::SInt8:
    case Kind::UInt8: t.size = 1; t.alignment = 1; break;
    case Kind::SInt16:
    case Kind::UInt16:
    case Kind::Float16: t.size = 2; t.alignment = 2; break;
    case Kind::SInt32:
    case Kind::UInt32:
    case Kind::Float: t.size = 4; t.alignment = 4; break;
    case Kind::SInt64:
    case Kind::UInt64: t.size = 8; t.alignment = alignof(qint64); break;
    case Kind::Double: t.size = 8; t.alignment = alignof(double); break;
    case Kind::Pointer: t.size = sizeof(void*); t.alignment = alignof(void*); break;
    case Kind::Aggregate: t.fieldCount = -1; break;
    }
    return t;
}

Type Type::aggregate(size_t size, size_t alignment){
    Type t;
    t.kind = Kind::Aggregate;
    t.size = quint32(size);
    t.alignment = quint32(alignment==0 ? 1 : alignment);
    t.fieldCount = -1;
    return t;
}

bool Type::setLayout(const char* layout){
    Field parsed[MaxFields];
    int count = 0;
    size_t offset = 0;
    size_t maxAlignment = 1;
    for(const char* c = layout; *c; ++c){
        if(count==MaxFields)
            return false;
        size_t fieldSize = 0;
        bool isFP = false;
        switch(*c){
        case 'b': fieldSize = 1; break;
        case 's': fieldSize = 2; break;
        case 'i': fieldSize = 4; break;
        case 'l': fieldSize = 8; break;
        case 'p': fieldSize = sizeof(void*); break;
        case 'h': fieldSize = 2; isFP = true; break;
        case 'f': fieldSize = 4; isFP = true; break;
        case 'd': fieldSize = 8; isFP = true; break;
        case 'r': fieldSize = sizeof(qreal); isFP = true; break;
        default: return false;
        }
        size_t fieldAlignment = memberAlignment(fieldSize);
        offset = alignUp(offset, fieldAlignment);
        parsed[count].isFloatingPoint = isFP;
        parsed[count].size = quint8(fieldSize);
        parsed[count].offset = quint16(offset);
        ++count;
        offset += fieldSize;
        maxAlignment = qMax(maxAlignment, fieldAlignment);
    }
    offset = alignUp(offset, maxAlignment);
    if(offset!=size)
        return false;
    for(int i=0; i<count; ++i)
        fields[i] = parsed[i];
    fieldCount = count;
    return true;
}

Type Type::fromMetaType(const QMetaType& metaType){
    if(!metaType.isValid())
        return scalar(Kind::Void);
    switch(metaType.id()){
    case QMetaType::Void: return scalar(Kind::Void);
    case QMetaType::Bool: return scalar(Kind::UInt8);
    case QMetaType::Char: return scalar(std::is_signed<char>::value ? Kind::SInt8 : Kind::UInt8);
    case QMetaType::SChar: return scalar(Kind::SInt8);
    case QMetaType::UChar: return scalar(Kind::UInt8);
    case QMetaType::Short: return scalar(Kind::SInt16);
    case QMetaType::UShort:
    case QMetaType::Char16: return scalar(Kind::UInt16);
    case QMetaType::Int: return scalar(Kind::SInt32);
    case QMetaType::UInt:
    case QMetaType::Char32: return scalar(Kind::UInt32);
    case QMetaType::Long: return scalar(sizeof(long)==8 ? Kind::SInt64 : Kind::SInt32);
    case QMetaType::ULong: return scalar(sizeof(long)==8 ? Kind::UInt64 : Kind::UInt32);
    case QMetaType::LongLong: return scalar(Kind::SInt64);
    case QMetaType::ULongLong: return scalar(Kind::UInt64);
    case QMetaType::Float: return scalar(Kind::Float);
    case QMetaType::Double: return scalar(Kind::Double);
    case QMetaType::Nullptr:
    case QMetaType::VoidStar:
    case QMetaType::QObjectStar: return pointer();
    default: break;
    }
    const QMetaType::TypeFlags flags = metaType.flags();
    if(flags & QMetaType::IsPointer)
        return pointer();
    if((flags & QMetaType::IsEnumeration)
            && metaType.name() && qstrncmp(metaType.name(), "QFlags<", 7)==0
            && (metaType.sizeOf()==4 || metaType.sizeOf()==8)){
        // Qt 6 marks QFlags as enumeration, but it is a class: returned in memory on i386,
        // through a hidden pointer on MSVC (user provided constructors); elsewhere like an integer.
        Type t = aggregate(size_t(metaType.sizeOf()), size_t(metaType.alignOf()));
        t.metaType = metaType;
        t.hasUserConstructors = true;
        t.setLayout(metaType.sizeOf()==8 ? "l" : "i");
        return t;
    }
    if(flags & QMetaType::IsEnumeration){
        switch(metaType.sizeOf()){
        case 1: return scalar(Kind::SInt8);
        case 2: return scalar(Kind::SInt16);
        case 4: return scalar(Kind::SInt32);
        case 8: return scalar(Kind::SInt64);
        default: break;
        }
    }
    Type t = aggregate(size_t(metaType.sizeOf()), size_t(metaType.alignOf()));
    t.metaType = metaType;
    // Meta types created at runtime (e.g. QtJambi's containers like QMap<QString,QRect>) do not
    // necessarily carry all Needs* flags; Qt only installs copy constructor / destructor functions
    // for non-trivial ones, so these count as well.
    const QtPrivate::QMetaTypeInterface* iface = metaType.iface();
    t.nonTrivialCopy = !!(flags & QMetaType::NeedsCopyConstruction) || (iface && iface->copyCtr);
    t.nonTrivialDestruction = !!(flags & QMetaType::NeedsDestruction) || (iface && iface->dtor);
    const bool nonTrivialMove = !!(flags & QMetaType::NeedsMoveConstruction) || (iface && iface->moveCtr);
    t.nonTrivialForCalls = t.nonTrivialCopy || t.nonTrivialDestruction || nonTrivialMove;
    t.isCxxAggregate = !(flags & QMetaType::NeedsConstruction) && !t.nonTrivialForCalls;
    // value types with a meta type are C++ classes with constructors (Qt value types, QFlags, containers)
    t.hasUserConstructors = true;
    if(const char* name = metaType.name()){
        for(const KnownLayout& known : knownLayouts){
            if(qstrcmp(known.name, name)==0){
                t.setLayout(known.layout);
                break;
            }
        }
    }
    return t;
}

bool calleeDestroysArguments(){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
    return true;
#else
    return false;
#endif
}

const char* abiName(){
    return AbiName;
}

bool call(QFunctionPointer fn,
          const Type& returnType, void* result,
          const Argument* arguments, int argumentCount,
          int fixedArgumentCount,
          QString* errorMessage){
    if(!fn){
        setError(errorMessage, QStringLiteral("Function pointer is null."));
        return false;
    }
    for(int i=0; i<argumentCount; ++i){
        if(!arguments[i].type || (!arguments[i].data && !arguments[i].type->isVoid())){
            setError(errorMessage, QStringLiteral("Argument %1 is incomplete.").arg(i+1));
            return false;
        }
        if(arguments[i].type->kind==Kind::Aggregate && arguments[i].type->size==0){
            setError(errorMessage, QStringLiteral("Argument %1: empty aggregates are not supported.").arg(i+1));
            return false;
        }
    }
    if(returnType.kind==Kind::Aggregate && returnType.size==0){
        setError(errorMessage, QStringLiteral("Empty aggregates are not supported as return type."));
        return false;
    }
    if(fixedArgumentCount<0 || fixedArgumentCount>argumentCount)
        fixedArgumentCount = -1;
    // C default argument promotions for variadic arguments:
    // float/half become double, integers narrower than int become int.
    std::vector<Argument> promotedArguments;
    std::vector<Type> promotedTypes;
    std::vector<quint64> promotedValues;
    if(fixedArgumentCount>=0 && fixedArgumentCount<argumentCount){
        const size_t variadicCount = size_t(argumentCount - fixedArgumentCount);
        promotedArguments.assign(arguments, arguments + argumentCount);
        promotedTypes.resize(variadicCount);
        promotedValues.resize(variadicCount, 0);
        for(int i=fixedArgumentCount; i<argumentCount; ++i){
            const Type& t = *arguments[i].type;
            const size_t k = size_t(i - fixedArgumentCount);
            switch(t.kind){
            case Kind::Float:
            case Kind::Float16:{
                double d;
                if(t.kind==Kind::Float){
                    float f;
                    memcpy(&f, arguments[i].data, sizeof(f));
                    d = f;
                }else{
                    qfloat16 h;
                    memcpy(&h, arguments[i].data, sizeof(h));
                    d = float(h);
                }
                promotedTypes[k] = Type::scalar(Kind::Double);
                promotedValues[k] = fromDouble(d);
                break;
            }
            case Kind::SInt8:
            case Kind::UInt8:
            case Kind::SInt16:
            case Kind::UInt16:
                // scalarBits extends according to signedness; the value fits into int
                promotedTypes[k] = Type::scalar(Kind::SInt32);
                promotedValues[k] = scalarBits(t, arguments[i].data);
                break;
            default:
                continue;
            }
            promotedArguments[size_t(i)].type = &promotedTypes[k];
            promotedArguments[size_t(i)].data = &promotedValues[k];
        }
        arguments = promotedArguments.data();
    }
#if defined(QTJAMBI_NATIVECALL_SYSV_X64) || defined(QTJAMBI_NATIVECALL_WIN64) || defined(QTJAMBI_NATIVECALL_AAPCS64) || defined(QTJAMBI_NATIVECALL_AAPCS32_SOFTFP) || defined(QTJAMBI_NATIVECALL_I386)
    return callImpl(fn, returnType, result, arguments, argumentCount, fixedArgumentCount, errorMessage);
#else
    Q_UNUSED(returnType)
    Q_UNUSED(result)
    Q_UNUSED(fixedArgumentCount)
    setError(errorMessage, QStringLiteral("Dynamic function pointer invocation is not supported on this platform."));
    return false;
#endif
}

/*
 * Closures
 * --------
 * Closures are entered by a machine code stub of the following form (pseudo code):
 *
 *     stub:  save argument registers into a frame on the stack
 *            frame.stack = address of the caller's stack arguments
 *            dispatch(closure, &frame)
 *            load return registers from frame
 *            return
 *
 * Where the thunk pool (thunkpool_p.h) is available, there is one shared generic
 * stub per ABI (i386: per return convention). Every closure is a thunk of the pool
 * that jumps to this stub with the closure as thunk context; the dispatcher reads
 * it with QtJambiThunks::currentContext() before anything else happens on the
 * thread. Otherwise every closure owns a stub of its own in pages allocated here,
 * with the closure address embedded in the code.
 *
 * The dispatcher locates the arguments in the frame according to the same
 * classification used for outgoing calls, calls the closure's handler and
 * distributes the return value into the frame's return register slots.
 * Indirectly returned values are constructed in the caller's memory directly.
 */

namespace {

struct ClosureData {
    Type returnType;
    std::vector<Type> argumentTypes;
    ClosureHandler handler = nullptr;
    void* userData = nullptr;
    void* code = nullptr;
    size_t codeSize = 0;
    bool isThunk = false; // code is a thunk of the pool, otherwise an own stub
};

// Return conventions needing different stub code (only on i386).
enum class StubKind { Plain, FloatingPoint, HiddenResult, Count };

inline StubKind stubKindOf(const Type& returnType){
#if defined(QTJAMBI_NATIVECALL_I386)
    if(returnType.kind==Kind::Aggregate)
        return StubKind::HiddenResult;
    if(returnType.kind==Kind::Float || returnType.kind==Kind::Double)
        return StubKind::FloatingPoint;
#else
    Q_UNUSED(returnType)
#endif
    return StubKind::Plain;
}

// The closure of the thunk that entered the generic stub.
inline ClosureData* currentClosure(){
    return static_cast<ClosureData*>(QtJambiThunks::currentContext());
}

class CodeBuffer {
public:
    void bytes(std::initializer_list<unsigned char> b){ m_data.insert(m_data.end(), b.begin(), b.end()); }
    void word32(quint32 w){ append(&w, sizeof(w)); }
    void word64(quint64 w){ append(&w, sizeof(w)); }
    void pointer(const void* p){ quintptr v = quintptr(p); append(&v, sizeof(v)); }
    const std::vector<unsigned char>& data() const { return m_data; }
private:
    void append(const void* p, size_t n){
        const unsigned char* c = reinterpret_cast<const unsigned char*>(p);
        m_data.insert(m_data.end(), c, c+n);
    }
    std::vector<unsigned char> m_data;
};

/*
 * Executable memory. Every stub gets pages of its own: they are written while
 * not executable and then switched to read+execute, so that no page is ever
 * writable and executable at the same time (W^X). On Apple platforms MAP_JIT
 * memory is used (per-thread write protection toggle on arm64).
 */
size_t codePageSize(){
#if defined(Q_OS_WIN)
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return size_t(info.dwPageSize);
#else
    long size = sysconf(_SC_PAGESIZE);
    return size>0 ? size_t(size) : 4096;
#endif
}

void* allocateExecutableCode(const std::vector<unsigned char>& code, size_t& allocatedSize, QString* errorMessage){
    const size_t page = codePageSize();
    allocatedSize = alignUp(code.size(), page);
#if defined(Q_OS_WIN)
    void* memory = VirtualAlloc(nullptr, allocatedSize, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if(!memory){
        setError(errorMessage, QStringLiteral("Unable to allocate executable memory (error %1).").arg(GetLastError()));
        return nullptr;
    }
    memcpy(memory, code.data(), code.size());
    DWORD oldProtection = 0;
    if(!VirtualProtect(memory, allocatedSize, PAGE_EXECUTE_READ, &oldProtection)){
        setError(errorMessage, QStringLiteral("Unable to make memory executable (error %1).").arg(GetLastError()));
        VirtualFree(memory, 0, MEM_RELEASE);
        return nullptr;
    }
    FlushInstructionCache(GetCurrentProcess(), memory, allocatedSize);
    return memory;
#elif defined(Q_OS_DARWIN)
    void* memory = mmap(nullptr, allocatedSize, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if(memory==MAP_FAILED){
        setError(errorMessage, QStringLiteral("Unable to allocate executable memory."));
        return nullptr;
    }
#if defined(Q_PROCESSOR_ARM_64)
    pthread_jit_write_protect_np(0);
#endif
    memcpy(memory, code.data(), code.size());
#if defined(Q_PROCESSOR_ARM_64)
    pthread_jit_write_protect_np(1);
#endif
    sys_icache_invalidate(memory, code.size());
    return memory;
#else
    void* memory = mmap(nullptr, allocatedSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if(memory==MAP_FAILED){
        setError(errorMessage, QStringLiteral("Unable to allocate executable memory."));
        return nullptr;
    }
    memcpy(memory, code.data(), code.size());
    if(mprotect(memory, allocatedSize, PROT_READ | PROT_EXEC)!=0){
        setError(errorMessage, QStringLiteral("Unable to make memory executable."));
        munmap(memory, allocatedSize);
        return nullptr;
    }
    __builtin___clear_cache(reinterpret_cast<char*>(memory), reinterpret_cast<char*>(memory)+code.size());
    return memory;
#endif
}

void releaseExecutableCode(void* memory, size_t allocatedSize){
    if(!memory)
        return;
#if defined(Q_OS_WIN)
    Q_UNUSED(allocatedSize)
    VirtualFree(memory, 0, MEM_RELEASE);
#else
    munmap(memory, allocatedSize);
#endif
}

struct ClosureRegistry {
    QMutex mutex;
    QHash<quintptr, ClosureData*> closures;
};

ClosureRegistry& closureRegistry(){
    static ClosureRegistry registry;
    return registry;
}

// Destroys by-value arguments the callee is responsible for (MSVC C++ ABI).
void destroyCalleeArguments(const ClosureData* c, void* const* arguments){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
    for(size_t i=0; i<c->argumentTypes.size(); ++i){
        const Type& t = c->argumentTypes[i];
        if(t.kind==Kind::Aggregate && t.metaType.isValid() && (t.metaType.flags() & QMetaType::NeedsDestruction))
            t.metaType.destruct(arguments[i]);
    }
#else
    Q_UNUSED(c)
    Q_UNUSED(arguments)
#endif
}

// Scratch storage for aggregates assembled from registers: 32 bytes per argument.
struct ClosureScratch {
    explicit ClosureScratch(size_t count) : words(4*count+4, 0) {}
    void* at(size_t i){ return &words[4*i]; }
    std::vector<quint64> words;
};

#if defined(QTJAMBI_NATIVECALL_SYSV_X64)

struct ClosureFrame {
    quint64 gpr[6];
    quint64 fpr[8];
    const unsigned char* stack;
    quint64 retGpr[2];
    quint64 retFpr[2];
};
static_assert(offsetof(ClosureFrame, fpr)==48 && offsetof(ClosureFrame, stack)==112
              && offsetof(ClosureFrame, retGpr)==120 && offsetof(ClosureFrame, retFpr)==136, "closure frame layout");

void dispatchClosure(ClosureData* c, ClosureFrame* f){
    const Type& rt = c->returnType;
    const size_t n = c->argumentTypes.size();
    std::vector<void*> args(n+1, nullptr);
    ClosureScratch scratch(n);
    int ngpr = 0, nfpr = 0;
    size_t sp = 0;
    auto stackAt = [&](size_t size, size_t alignment) -> void* {
        sp = alignUp(sp, alignment);
        void* p = const_cast<unsigned char*>(f->stack + sp);
        sp += alignUp(size, 8);
        return p;
    };
    EightbyteClass rcls[2] = {EightbyteClass::None, EightbyteClass::None};
    const bool indirect = rt.kind==Kind::Aggregate && !classifyEightbytes(rt, rcls);
    void* hiddenResult = nullptr;
    if(indirect){
        hiddenResult = reinterpret_cast<void*>(quintptr(f->gpr[0]));
        ngpr = 1;
    }
    for(size_t i=0; i<n; ++i){
        const Type& t = c->argumentTypes[i];
        if(t.isIntegral() || t.kind==Kind::Pointer){
            args[i] = ngpr<6 ? static_cast<void*>(&f->gpr[ngpr++]) : stackAt(8, 8);
        }else if(t.isFloatingPoint()){
            args[i] = nfpr<8 ? static_cast<void*>(&f->fpr[nfpr++]) : stackAt(8, 8);
        }else if(t.nonTrivialForCalls){
            void* slot = ngpr<6 ? static_cast<void*>(&f->gpr[ngpr++]) : stackAt(8, 8);
            memcpy(&args[i], slot, sizeof(void*));
        }else{
            EightbyteClass cls[2];
            bool inRegisters = false;
            if(classifyEightbytes(t, cls)){
                const int count = t.size>8 ? 2 : 1;
                int integers = 0, sse = 0;
                for(int k=0; k<count; ++k)
                    ++(cls[k]==EightbyteClass::Integer ? integers : sse);
                if(ngpr+integers<=6 && nfpr+sse<=8){
                    quint64* target = reinterpret_cast<quint64*>(scratch.at(i));
                    for(int k=0; k<count; ++k)
                        target[k] = cls[k]==EightbyteClass::Integer ? f->gpr[ngpr++] : f->fpr[nfpr++];
                    args[i] = target;
                    inRegisters = true;
                }
            }
            if(!inRegisters)
                args[i] = stackAt(t.size, qMax<size_t>(8, t.alignment));
        }
    }
    alignas(16) unsigned char buffer[32] = {};
    void* result = indirect ? hiddenResult : buffer;
    c->handler(c->userData, result, args.data());
    destroyCalleeArguments(c, args.data());
    if(indirect){
        f->retGpr[0] = pointerBits(hiddenResult);
    }else if(rt.isIntegral() || rt.kind==Kind::Pointer){
        f->retGpr[0] = scalarBits(rt, buffer);
    }else if(rt.isFloatingPoint()){
        f->retFpr[0] = scalarBits(rt, buffer);
    }else if(rt.kind==Kind::Aggregate){
        const int count = rt.size>8 ? 2 : 1;
        int gi = 0, fi = 0;
        for(int k=0; k<count; ++k){
            quint64 bits;
            memcpy(&bits, buffer+8*k, 8);
            if(rcls[k]==EightbyteClass::Integer)
                f->retGpr[gi++] = bits;
            else
                f->retFpr[fi++] = bits;
        }
    }
}

void dispatchCurrentClosure(ClosureData*, ClosureFrame* f){
    dispatchClosure(currentClosure(), f);
}

void buildStub(CodeBuffer& code, const void* closure, const void* dispatcher, StubKind){
    code.bytes({0xF3, 0x0F, 0x1E, 0xFA});                   // endbr64
    code.bytes({0x55});                                     // push rbp
    code.bytes({0x48, 0x89, 0xE5});                         // mov rbp, rsp
    code.bytes({0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00}); // sub rsp, 160
    code.bytes({0x48, 0x89, 0x3C, 0x24});                   // mov [rsp], rdi
    code.bytes({0x48, 0x89, 0x74, 0x24, 0x08});             // mov [rsp+8], rsi
    code.bytes({0x48, 0x89, 0x54, 0x24, 0x10});             // mov [rsp+16], rdx
    code.bytes({0x48, 0x89, 0x4C, 0x24, 0x18});             // mov [rsp+24], rcx
    code.bytes({0x4C, 0x89, 0x44, 0x24, 0x20});             // mov [rsp+32], r8
    code.bytes({0x4C, 0x89, 0x4C, 0x24, 0x28});             // mov [rsp+40], r9
    code.bytes({0x66, 0x0F, 0xD6, 0x44, 0x24, 0x30});       // movq [rsp+48], xmm0
    code.bytes({0x66, 0x0F, 0xD6, 0x4C, 0x24, 0x38});       // movq [rsp+56], xmm1
    code.bytes({0x66, 0x0F, 0xD6, 0x54, 0x24, 0x40});       // movq [rsp+64], xmm2
    code.bytes({0x66, 0x0F, 0xD6, 0x5C, 0x24, 0x48});       // movq [rsp+72], xmm3
    code.bytes({0x66, 0x0F, 0xD6, 0x64, 0x24, 0x50});       // movq [rsp+80], xmm4
    code.bytes({0x66, 0x0F, 0xD6, 0x6C, 0x24, 0x58});       // movq [rsp+88], xmm5
    code.bytes({0x66, 0x0F, 0xD6, 0x74, 0x24, 0x60});       // movq [rsp+96], xmm6
    code.bytes({0x66, 0x0F, 0xD6, 0x7C, 0x24, 0x68});       // movq [rsp+104], xmm7
    code.bytes({0x48, 0x8D, 0x45, 0x10});                   // lea rax, [rbp+16]
    code.bytes({0x48, 0x89, 0x44, 0x24, 0x70});             // mov [rsp+112], rax
    code.bytes({0x48, 0xBF}); code.pointer(closure);        // mov rdi, closure
    code.bytes({0x48, 0x89, 0xE6});                         // mov rsi, rsp
    code.bytes({0x48, 0xB8}); code.pointer(dispatcher);     // mov rax, dispatcher
    code.bytes({0xFF, 0xD0});                               // call rax
    code.bytes({0x48, 0x8B, 0x44, 0x24, 0x78});             // mov rax, [rsp+120]
    code.bytes({0x48, 0x8B, 0x94, 0x24, 0x80, 0x00, 0x00, 0x00});       // mov rdx, [rsp+128]
    code.bytes({0xF3, 0x0F, 0x7E, 0x84, 0x24, 0x88, 0x00, 0x00, 0x00}); // movq xmm0, [rsp+136]
    code.bytes({0xF3, 0x0F, 0x7E, 0x8C, 0x24, 0x90, 0x00, 0x00, 0x00}); // movq xmm1, [rsp+144]
    code.bytes({0xC9});                                     // leave
    code.bytes({0xC3});                                     // ret
}

#define QTJAMBI_NATIVECALL_CLOSURES

#elif defined(QTJAMBI_NATIVECALL_WIN64)

struct ClosureFrame {
    quint64 gpr[4];
    quint64 fpr[4];
    const unsigned char* stack; // fifth argument slot
    quint64 retGpr;
    quint64 retFpr;
};
static_assert(offsetof(ClosureFrame, fpr)==32 && offsetof(ClosureFrame, stack)==64
              && offsetof(ClosureFrame, retGpr)==72 && offsetof(ClosureFrame, retFpr)==80, "closure frame layout");

void dispatchClosure(ClosureData* c, ClosureFrame* f){
    const Type& rt = c->returnType;
    const size_t n = c->argumentTypes.size();
    std::vector<void*> args(n+1, nullptr);
    bool indirect = false;
    if(rt.kind==Kind::Aggregate){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
        indirect = !isRegisterSized(rt.size) || !rt.isCxxAggregate || rt.hasUserConstructors;
#else
        indirect = !isRegisterSized(rt.size) || rt.nonTrivialForCalls;
#endif
    }
    int slot = 0;
    void* hiddenResult = nullptr;
    if(indirect){
        hiddenResult = reinterpret_cast<void*>(quintptr(f->gpr[0]));
        slot = 1;
    }
    auto slotAt = [&](bool floatingPoint) -> void* {
        int s = slot++;
        if(s<4)
            return floatingPoint ? static_cast<void*>(&f->fpr[s]) : static_cast<void*>(&f->gpr[s]);
        return const_cast<unsigned char*>(f->stack + size_t(s-4)*8);
    };
    for(size_t i=0; i<n; ++i){
        const Type& t = c->argumentTypes[i];
        if(t.isScalar()){
            args[i] = slotAt(t.isFloatingPoint());
        }else{
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
            const bool byValue = isRegisterSized(t.size) && msvcPassesByValue(t, 8);
#else
            const bool byValue = isRegisterSized(t.size) && !t.nonTrivialForCalls;
#endif
            void* p = slotAt(false);
            if(byValue)
                args[i] = p;
            else
                memcpy(&args[i], p, sizeof(void*));
        }
    }
    alignas(16) unsigned char buffer[32] = {};
    void* result = indirect ? hiddenResult : buffer;
    c->handler(c->userData, result, args.data());
    destroyCalleeArguments(c, args.data());
    if(indirect){
        f->retGpr = pointerBits(hiddenResult);
    }else if(rt.isFloatingPoint()){
        f->retFpr = scalarBits(rt, buffer);
    }else if(rt.isScalar()){
        f->retGpr = scalarBits(rt, buffer);
    }else if(rt.kind==Kind::Aggregate){
        quint64 bits = 0;
        memcpy(&bits, buffer, rt.size);
        f->retGpr = bits;
    }
}

void dispatchCurrentClosure(ClosureData*, ClosureFrame* f){
    dispatchClosure(currentClosure(), f);
}

void buildStub(CodeBuffer& code, const void* closure, const void* dispatcher, StubKind){
    code.bytes({0x55});                                     // push rbp
    code.bytes({0x48, 0x89, 0xE5});                         // mov rbp, rsp
    code.bytes({0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00}); // sub rsp, 128 (32 shadow + frame)
    code.bytes({0x48, 0x89, 0x4C, 0x24, 0x20});             // mov [rsp+32], rcx
    code.bytes({0x48, 0x89, 0x54, 0x24, 0x28});             // mov [rsp+40], rdx
    code.bytes({0x4C, 0x89, 0x44, 0x24, 0x30});             // mov [rsp+48], r8
    code.bytes({0x4C, 0x89, 0x4C, 0x24, 0x38});             // mov [rsp+56], r9
    code.bytes({0x66, 0x0F, 0xD6, 0x44, 0x24, 0x40});       // movq [rsp+64], xmm0
    code.bytes({0x66, 0x0F, 0xD6, 0x4C, 0x24, 0x48});       // movq [rsp+72], xmm1
    code.bytes({0x66, 0x0F, 0xD6, 0x54, 0x24, 0x50});       // movq [rsp+80], xmm2
    code.bytes({0x66, 0x0F, 0xD6, 0x5C, 0x24, 0x58});       // movq [rsp+88], xmm3
    code.bytes({0x48, 0x8D, 0x45, 0x30});                   // lea rax, [rbp+48] (fifth argument)
    code.bytes({0x48, 0x89, 0x44, 0x24, 0x60});             // mov [rsp+96], rax
    code.bytes({0x48, 0xB9}); code.pointer(closure);        // mov rcx, closure
    code.bytes({0x48, 0x8D, 0x54, 0x24, 0x20});             // lea rdx, [rsp+32]
    code.bytes({0x48, 0xB8}); code.pointer(dispatcher);     // mov rax, dispatcher
    code.bytes({0xFF, 0xD0});                               // call rax
    code.bytes({0x48, 0x8B, 0x44, 0x24, 0x68});             // mov rax, [rsp+104]
    code.bytes({0xF3, 0x0F, 0x7E, 0x44, 0x24, 0x70});       // movq xmm0, [rsp+112]
    code.bytes({0xC9});                                     // leave
    code.bytes({0xC3});                                     // ret
}

#define QTJAMBI_NATIVECALL_CLOSURES

#elif defined(QTJAMBI_NATIVECALL_AAPCS64)

struct ClosureFrame {
    quint64 gpr[8];
    quint64 fpr[8];
    quint64 x8;
    const unsigned char* stack;
    quint64 retGpr[2];
    quint64 retFpr[4];
};
static_assert(offsetof(ClosureFrame, fpr)==64 && offsetof(ClosureFrame, x8)==128 && offsetof(ClosureFrame, stack)==136
              && offsetof(ClosureFrame, retGpr)==144 && offsetof(ClosureFrame, retFpr)==160 && sizeof(ClosureFrame)==192, "closure frame layout");

void dispatchClosure(ClosureData* c, ClosureFrame* f){
    const Type& rt = c->returnType;
    const size_t n = c->argumentTypes.size();
    std::vector<void*> args(n+1, nullptr);
    ClosureScratch scratch(n);
    int ngpr = 0, nfpr = 0;
    size_t sp = 0;
    auto stackAt = [&](size_t size, size_t alignment, size_t slotSize) -> void* {
        sp = alignUp(sp, alignment);
        void* p = const_cast<unsigned char*>(f->stack + sp);
        sp += alignUp(size, slotSize);
        return p;
    };
#ifdef QTJAMBI_NATIVECALL_APPLE_ARM64
    auto scalarAt = [&](size_t size) -> void* { return stackAt(size, size, 1); };
#else
    auto scalarAt = [&](size_t) -> void* { return stackAt(8, 8, 8); };
#endif
    bool resultInX0 = false;
    bool indirect = false;
    int hfa = 0;
    quint8 elementSize = 0;
    if(rt.kind==Kind::Aggregate){
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
        resultInX0 = !rt.isCxxAggregate || rt.hasUserConstructors;
#else
        indirect = rt.nonTrivialForCalls;
#endif
        if(!resultInX0 && !indirect){
            hfa = homogeneousFloatCount(rt, elementSize);
            indirect = hfa==0 && rt.size>16;
        }
    }
    void* hiddenResult = nullptr;
    if(resultInX0){
        hiddenResult = reinterpret_cast<void*>(quintptr(f->gpr[0]));
        ngpr = 1;
    }else if(indirect){
        hiddenResult = reinterpret_cast<void*>(quintptr(f->x8));
    }
    for(size_t i=0; i<n; ++i){
        const Type& t = c->argumentTypes[i];
        if(t.isIntegral() || t.kind==Kind::Pointer){
            args[i] = ngpr<8 ? static_cast<void*>(&f->gpr[ngpr++]) : scalarAt(t.size);
            continue;
        }
        if(t.isFloatingPoint()){
            args[i] = nfpr<8 ? static_cast<void*>(&f->fpr[nfpr++]) : scalarAt(t.size);
            continue;
        }
#ifdef QTJAMBI_NATIVECALL_MSVC_CXX_ABI
        if(!msvcPassesByValue(t, 16)){
#else
        if(t.nonTrivialForCalls){
#endif
            void* p = ngpr<8 ? static_cast<void*>(&f->gpr[ngpr++]) : scalarAt(sizeof(void*));
            memcpy(&args[i], p, sizeof(void*));
            continue;
        }
        quint8 es = 0;
        const int count = homogeneousFloatCount(t, es);
        if(count>0){
            if(nfpr+count<=8){
                unsigned char* target = reinterpret_cast<unsigned char*>(scratch.at(i));
                for(int k=0; k<count; ++k)
                    memcpy(target+k*es, &f->fpr[nfpr++], es);
                args[i] = target;
            }else{
                nfpr = 8;
#ifdef QTJAMBI_NATIVECALL_APPLE_ARM64
                args[i] = stackAt(t.size, es, 1);
#else
                args[i] = stackAt(t.size, qBound<size_t>(8, t.alignment, 16), 8);
#endif
            }
        }else if(t.size>16){
            void* p = ngpr<8 ? static_cast<void*>(&f->gpr[ngpr++]) : scalarAt(sizeof(void*));
            memcpy(&args[i], p, sizeof(void*));
        }else{
            const int words = int((t.size + 7) / 8);
            if(t.alignment>=16)
                ngpr = int(alignUp(size_t(ngpr), 2));
            if(ngpr+words<=8){
                quint64* target = reinterpret_cast<quint64*>(scratch.at(i));
                for(int k=0; k<words; ++k)
                    target[k] = f->gpr[ngpr++];
                args[i] = target;
            }else{
                ngpr = 8;
                args[i] = stackAt(t.size, qBound<size_t>(8, t.alignment, 16), 8);
            }
        }
    }
    alignas(16) unsigned char buffer[32] = {};
    void* result = hiddenResult ? hiddenResult : buffer;
    c->handler(c->userData, result, args.data());
    destroyCalleeArguments(c, args.data());
    if(hiddenResult){
        f->retGpr[0] = pointerBits(hiddenResult);
    }else if(rt.isIntegral() || rt.kind==Kind::Pointer){
        f->retGpr[0] = scalarBits(rt, buffer);
    }else if(rt.isFloatingPoint()){
        f->retFpr[0] = scalarBits(rt, buffer);
    }else if(hfa>0){
        for(int k=0; k<hfa; ++k){
            quint64 bits = 0;
            memcpy(&bits, buffer+k*elementSize, elementSize);
            f->retFpr[k] = bits;
        }
    }else if(rt.kind==Kind::Aggregate){
        memcpy(f->retGpr, buffer, rt.size);
    }
}

void dispatchCurrentClosure(ClosureData*, ClosureFrame* f){
    dispatchClosure(currentClosure(), f);
}

void buildStub(CodeBuffer& code, const void* closure, const void* dispatcher, StubKind){
    code.word32(0xD50324DF); // bti jc (landing pad on BTI guarded pages, hint elsewhere)
    code.word32(0xA9B37BFD); // stp x29, x30, [sp, #-208]!
    code.word32(0x910003FD); // mov x29, sp
    code.word32(0xA90107E0); // stp x0, x1, [sp, #16]
    code.word32(0xA9020FE2); // stp x2, x3, [sp, #32]
    code.word32(0xA90317E4); // stp x4, x5, [sp, #48]
    code.word32(0xA9041FE6); // stp x6, x7, [sp, #64]
    code.word32(0x6D0507E0); // stp d0, d1, [sp, #80]
    code.word32(0x6D060FE2); // stp d2, d3, [sp, #96]
    code.word32(0x6D0717E4); // stp d4, d5, [sp, #112]
    code.word32(0x6D081FE6); // stp d6, d7, [sp, #128]
    code.word32(0xF9004BE8); // str x8, [sp, #144]
    code.word32(0x910343A9); // add x9, x29, #208 (stack arguments)
    code.word32(0xF9004FE9); // str x9, [sp, #152]
    code.word32(0x58000120); // ldr x0, closure (literal at +36)
    code.word32(0x910043E1); // add x1, sp, #16
    code.word32(0x58000130); // ldr x16, dispatcher (literal at +36)
    code.word32(0xD63F0200); // blr x16
    code.word32(0xA94A07E0); // ldp x0, x1, [sp, #160]
    code.word32(0x6D4B07E0); // ldp d0, d1, [sp, #176]
    code.word32(0x6D4C0FE2); // ldp d2, d3, [sp, #192]
    code.word32(0xA8CD7BFD); // ldp x29, x30, [sp], #208
    code.word32(0xD65F03C0); // ret
    code.pointer(closure);    // offset 92
    code.pointer(dispatcher); // offset 100
}

#define QTJAMBI_NATIVECALL_CLOSURES

#elif defined(QTJAMBI_NATIVECALL_AAPCS32_SOFTFP)

// arguments: r0..r3 as pushed by the stub, directly followed by the stack arguments
void dispatchClosure(ClosureData* c, quint32* arguments, quint32* ret){
    const Type& rt = c->returnType;
    const size_t n = c->argumentTypes.size();
    std::vector<void*> args(n+1, nullptr);
    unsigned char* stack = reinterpret_cast<unsigned char*>(arguments+4);
    int ncrn = 0;
    size_t sp = 0;
    auto stackAt = [&](size_t size, size_t alignment) -> void* {
        sp = alignUp(sp, alignment);
        void* p = stack + sp;
        sp += alignUp(size, 4);
        return p;
    };
    const bool indirect = rt.kind==Kind::Aggregate && (rt.nonTrivialForCalls || rt.size>4);
    void* hiddenResult = nullptr;
    if(indirect){
        hiddenResult = reinterpret_cast<void*>(quintptr(arguments[0]));
        ncrn = 1;
    }
    for(size_t i=0; i<n; ++i){
        const Type& t = c->argumentTypes[i];
        if(t.isScalar() && t.size<=4){
            args[i] = ncrn<4 ? static_cast<void*>(&arguments[ncrn++]) : stackAt(4, 4);
        }else if(t.isScalar()){
            ncrn = int(alignUp(size_t(ncrn), 2));
            if(ncrn<=2){
                args[i] = &arguments[ncrn];
                ncrn += 2;
            }else{
                ncrn = 4;
                args[i] = stackAt(8, 8);
            }
        }else if(t.nonTrivialForCalls){
            void* p = ncrn<4 ? static_cast<void*>(&arguments[ncrn++]) : stackAt(4, 4);
            memcpy(&args[i], p, sizeof(void*));
        }else{
            const size_t alignment = t.alignment>=8 ? 8 : 4;
            const size_t size = alignUp(t.size, 4);
            if(alignment==8)
                ncrn = int(alignUp(size_t(ncrn), 2));
            if(ncrn<4 && (sp==0 || size_t(ncrn) + size/4 <= 4)){
                // registers r[ncrn].. are contiguous with the stack arguments
                args[i] = &arguments[ncrn];
                const size_t inRegisters = qMin<size_t>(size, size_t(4-ncrn)*4);
                ncrn += int(inRegisters/4);
                if(size>inRegisters)
                    sp = size - inRegisters;
            }else{
                ncrn = 4;
                args[i] = stackAt(t.size, alignment);
            }
        }
    }
    alignas(16) unsigned char buffer[32] = {};
    void* result = indirect ? hiddenResult : buffer;
    c->handler(c->userData, result, args.data());
    if(indirect){
        ret[0] = quint32(quintptr(hiddenResult));
    }else if(!rt.isVoid()){
        quint64 bits = rt.isScalar() ? scalarBits(rt, buffer) : 0;
        if(!rt.isScalar())
            memcpy(&bits, buffer, rt.size);
        ret[0] = quint32(bits);
        ret[1] = quint32(bits >> 32);
    }
}

void dispatchCurrentClosure(ClosureData*, quint32* arguments, quint32* ret){
    dispatchClosure(currentClosure(), arguments, ret);
}

// ARM state code: the allocated address is word aligned (bit 0 clear), so callers using
// blx/bx and the thunk pool's branch enter it in ARM state.
void buildStub(CodeBuffer& code, const void* closure, const void* dispatcher, StubKind){
    code.word32(0xE92D000F); // push {r0-r3}
    code.word32(0xE92D4010); // push {r4, lr}
    code.word32(0xE24DD008); // sub sp, sp, #8 (return registers)
    code.word32(0xE59F0024); // ldr r0, closure
    code.word32(0xE28D1010); // add r1, sp, #16 (r0..r3 and stack arguments)
    code.word32(0xE1A0200D); // mov r2, sp
    code.word32(0xE59F301C); // ldr r3, dispatcher
    code.word32(0xE12FFF33); // blx r3
    code.word32(0xE59D0000); // ldr r0, [sp]
    code.word32(0xE59D1004); // ldr r1, [sp, #4]
    code.word32(0xE28DD008); // add sp, sp, #8
    code.word32(0xE8BD4010); // pop {r4, lr}
    code.word32(0xE28DD010); // add sp, sp, #16
    code.word32(0xE12FFF1E); // bx lr
    code.pointer(closure);    // offset 56
    code.pointer(dispatcher); // offset 60
}

#define QTJAMBI_NATIVECALL_CLOSURES

#elif defined(QTJAMBI_NATIVECALL_I386)

struct ClosureReturn {
    quint32 eax;
    quint32 edx;
    double st0;
};

// arguments: the caller's stack arguments
void dispatchClosure(ClosureData* c, unsigned char* arguments, ClosureReturn* ret){
    const Type& rt = c->returnType;
    const size_t n = c->argumentTypes.size();
    std::vector<void*> args(n+1, nullptr);
    size_t sp = 0;
    void* hiddenResult = nullptr;
    if(rt.kind==Kind::Aggregate){
        memcpy(&hiddenResult, arguments, sizeof(void*));
        sp = 4;
    }
    for(size_t i=0; i<n; ++i){
        const Type& t = c->argumentTypes[i];
        if(t.kind==Kind::Aggregate && t.nonTrivialForCalls){
            memcpy(&args[i], arguments+sp, sizeof(void*));
            sp += 4;
        }else{
            args[i] = arguments+sp;
            sp += alignUp(t.size, 4);
        }
    }
    alignas(16) unsigned char buffer[32] = {};
    void* result = hiddenResult ? hiddenResult : buffer;
    c->handler(c->userData, result, args.data());
    if(hiddenResult){
        ret->eax = quint32(quintptr(hiddenResult));
    }else if(rt.kind==Kind::Float){
        float fl;
        memcpy(&fl, buffer, sizeof(fl));
        ret->st0 = fl;
    }else if(rt.kind==Kind::Double){
        memcpy(&ret->st0, buffer, sizeof(double));
    }else if(!rt.isVoid()){
        quint64 bits = scalarBits(rt, buffer);
        ret->eax = quint32(bits);
        ret->edx = quint32(bits >> 32);
    }
}

void dispatchCurrentClosure(ClosureData*, unsigned char* arguments, ClosureReturn* ret){
    dispatchClosure(currentClosure(), arguments, ret);
}

void buildStub(CodeBuffer& code, const void* closure, const void* dispatcher, StubKind kind){
    code.bytes({0x55});                         // push ebp
    code.bytes({0x89, 0xE5});                   // mov ebp, esp
    code.bytes({0x83, 0xEC, 0x28});             // sub esp, 40
    code.bytes({0xC7, 0x04, 0x24}); code.pointer(closure); // mov dword [esp], closure
    code.bytes({0x8D, 0x45, 0x08});             // lea eax, [ebp+8] (stack arguments)
    code.bytes({0x89, 0x44, 0x24, 0x04});       // mov [esp+4], eax
    code.bytes({0x8D, 0x44, 0x24, 0x10});       // lea eax, [esp+16] (return registers)
    code.bytes({0x89, 0x44, 0x24, 0x08});       // mov [esp+8], eax
    code.bytes({0xB8}); code.pointer(dispatcher); // mov eax, dispatcher
    code.bytes({0xFF, 0xD0});                   // call eax
    if(kind==StubKind::FloatingPoint)
        code.bytes({0xDD, 0x44, 0x24, 0x18});   // fld qword [esp+24]
    code.bytes({0x8B, 0x44, 0x24, 0x10});       // mov eax, [esp+16]
    code.bytes({0x8B, 0x54, 0x24, 0x14});       // mov edx, [esp+20]
    code.bytes({0xC9});                         // leave
    if(kind==StubKind::HiddenResult)
        code.bytes({0xC2, 0x04, 0x00});         // ret 4 (callee pops the hidden result pointer)
    else
        code.bytes({0xC3});                     // ret
}

#define QTJAMBI_NATIVECALL_CLOSURES

#endif

// Test switch: false makes every closure use a stub of its own (see setThunkPoolEnabled).
std::atomic<bool> gThunkPoolEnabled{true};

#ifdef QTJAMBI_NATIVECALL_CLOSURES
// The shared generic stub of a return convention, entered by thunks of the pool.
// Allocated on first use and kept for the lifetime of the process; nullptr if the
// thunk pool is unavailable (the caller then falls back to a stub of its own).
void (*genericEntry(StubKind kind))(){
    static QBasicMutex mutex;
    static void* entries[int(StubKind::Count)] = {};
    static bool failed[int(StubKind::Count)] = {};
    if(!gThunkPoolEnabled.load(std::memory_order_relaxed) || !QtJambiThunks::isSupported())
        return nullptr;
    QMutexLocker locker(&mutex);
    void*& entry = entries[int(kind)];
    if(!entry && !failed[int(kind)]){
        CodeBuffer code;
        buildStub(code, nullptr, reinterpret_cast<const void*>(&dispatchCurrentClosure), kind);
        entry = QtJambiThunks::allocateCode(code.data().data(), code.data().size());
        failed[int(kind)] = !entry;
    }
    return reinterpret_cast<void(*)()>(entry);
}
#endif

} // anonymous namespace

void setThunkPoolEnabled(bool enabled){
    gThunkPoolEnabled.store(enabled, std::memory_order_relaxed);
}

QFunctionPointer createClosure(const Type& returnType,
                               const Type* argumentTypes, int argumentCount,
                               ClosureHandler handler, void* userData,
                               QString* errorMessage){
#ifdef QTJAMBI_NATIVECALL_CLOSURES
    if(!handler){
        setError(errorMessage, QStringLiteral("Closure handler is null."));
        return nullptr;
    }
    if(returnType.kind==Kind::Aggregate && returnType.size==0){
        setError(errorMessage, QStringLiteral("Empty aggregates are not supported as return type."));
        return nullptr;
    }
#if defined(QTJAMBI_NATIVECALL_I386)
    if(returnType.kind==Kind::Float16){
        setError(errorMessage, QStringLiteral("Half precision return values are not supported on %1.").arg(QLatin1String(AbiName)));
        return nullptr;
    }
#endif
    std::unique_ptr<ClosureData> c(new ClosureData);
    c->returnType = returnType;
    for(int i=0; i<argumentCount; ++i){
        const Type& t = argumentTypes[i];
        if(t.isVoid() || (t.kind==Kind::Aggregate && t.size==0)){
            setError(errorMessage, QStringLiteral("Argument %1: type not supported.").arg(i+1));
            return nullptr;
        }
        c->argumentTypes.push_back(t);
    }
    c->handler = handler;
    c->userData = userData;
    void* memory = nullptr;
    if(void (*entry)() = genericEntry(stubKindOf(returnType))){
        memory = QtJambiThunks::acquire(c.get(), entry);
        c->isThunk = memory!=nullptr;
    }
    if(!memory){
        // no thunk pool on this platform or it is exhausted: a stub of its own
        CodeBuffer code;
        buildStub(code, c.get(), reinterpret_cast<const void*>(&dispatchClosure), stubKindOf(returnType));
        size_t allocatedSize = 0;
        memory = allocateExecutableCode(code.data(), allocatedSize, errorMessage);
        if(!memory)
            return nullptr;
        c->codeSize = allocatedSize;
    }
    c->code = memory;
    QFunctionPointer fn = reinterpret_cast<QFunctionPointer>(memory);
    {
        ClosureRegistry& registry = closureRegistry();
        QMutexLocker locker(&registry.mutex);
        registry.closures.insert(quintptr(memory), c.release());
    }
    return fn;
#else
    Q_UNUSED(returnType)
    Q_UNUSED(argumentTypes)
    Q_UNUSED(argumentCount)
    Q_UNUSED(handler)
    Q_UNUSED(userData)
    setError(errorMessage, QStringLiteral("Native callbacks are not supported on this platform."));
    return nullptr;
#endif
}

void* closureUserData(QFunctionPointer closure){
#ifdef QTJAMBI_NATIVECALL_CLOSURES
    ClosureRegistry& registry = closureRegistry();
    QMutexLocker locker(&registry.mutex);
    if(ClosureData* c = registry.closures.value(quintptr(closure)))
        return c->userData;
#else
    Q_UNUSED(closure)
#endif
    return nullptr;
}

void destroyClosure(QFunctionPointer closure){
#ifdef QTJAMBI_NATIVECALL_CLOSURES
    ClosureData* c = nullptr;
    {
        ClosureRegistry& registry = closureRegistry();
        QMutexLocker locker(&registry.mutex);
        c = registry.closures.take(quintptr(closure));
    }
    if(c){
        if(c->isThunk)
            QtJambiThunks::release(c->code); // later calls trap instead of running freed code
        else
            releaseExecutableCode(c->code, c->codeSize);
        delete c;
    }
#else
    Q_UNUSED(closure)
#endif
}

} // namespace NativeCall
