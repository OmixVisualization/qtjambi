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

#ifndef QTJAMBI_NATIVECALL_P_H
#define QTJAMBI_NATIVECALL_P_H

#include <QtCore/QtGlobal>
#include <QtCore/QMetaType>
#include <QtCore/QString>

/*
 * Dynamic invocation of arbitrary native function pointers without libffi/JNA.
 *
 * The caller describes the C/C++ signature at runtime (NativeCall::Type for the
 * return value and every argument). The implementation classifies every value
 * according to the calling convention of the target platform and builds a
 * "register image" (general purpose registers, floating point registers and
 * the outgoing stack area). The call itself is performed through a function
 * pointer type that is chosen such that the compiler loads exactly this image:
 * all integer and floating point argument registers are always passed and the
 * stack area is passed as trailing machine words. Return values are captured
 * through return types that the ABI returns in the same registers.
 * No assembler sources are needed, so the code builds with MSVC, MinGW,
 * clang/llvm-mingw, gcc, Android NDK and Apple clang alike.
 * Closures (see createClosure) use small machine code stubs generated at runtime
 * and therefore require executable memory (not available on iOS).
 *
 * Supported calling conventions:
 *  - Windows x64 (MSVC, clang-cl, MinGW, llvm-mingw)
 *  - System V x86-64 (Linux, macOS, Android x86_64, BSD)
 *  - AAPCS64 (Linux, Android arm64), Apple arm64 (macOS, iOS) and Windows arm64
 *  - AAPCS32 soft-float/softfp (Android armeabi-v7a)
 *  - i386 System V (Android x86, Linux i386)
 */
namespace NativeCall {

enum class Kind : quint8 {
    Void,
    SInt8, UInt8,
    SInt16, UInt16,
    SInt32, UInt32,
    SInt64, UInt64,
    Float16,
    Float,
    Double,
    Pointer,
    Aggregate // struct/class passed by value
};

// Flattened scalar member of an aggregate. Only used to classify aggregates
// (System V eightbyte classes, AAPCS64 homogeneous floating point aggregates).
struct Field {
    bool isFloatingPoint = false;
    quint8 size = 0;
    quint16 offset = 0;
};

struct Type {
    static constexpr int MaxFields = 16;

    Kind kind = Kind::Void;
    quint32 size = 0;
    quint32 alignment = 1;
    // Itanium C++ ABI: type with non-trivial copy/move constructor or destructor.
    // Such types are always passed and returned indirectly (by invisible reference).
    bool nonTrivialForCalls = false;
    // Type has a non-trivial copy constructor / destructor (MSVC argument passing rules).
    bool nonTrivialCopy = false;
    bool nonTrivialDestruction = false;
    // MSVC C++ ABI: type is a C++03-like POD/aggregate (no user provided constructors,
    // trivial copy and destruction). Only such types may be returned in registers.
    bool isCxxAggregate = true;
    // C++ class with user provided constructors (all value types known by a meta type, e.g. QFlags,
    // QPoint, QRect). The meta type flags cannot tell; MSVC returns such classes indirectly even
    // if they are trivially copyable and register sized.
    bool hasUserConstructors = false;
    // Number of valid entries in fields. -1 means the member layout is unknown:
    // such an aggregate is classified as if it contained integers only.
    int fieldCount = -1;
    Field fields[MaxFields];
    // Used to relocate indirectly returned values (copy-construct + destruct for non-relocatable types).
    QMetaType metaType;

    static Type scalar(Kind kind);
    static Type pointer() { return scalar(Kind::Pointer); }
    // An aggregate of unknown member layout.
    static Type aggregate(size_t size, size_t alignment);
    // Classifies a meta type: arithmetic types, enums and pointers become scalars,
    // everything else becomes an aggregate. Known Qt value types get their member layout.
    static Type fromMetaType(const QMetaType& metaType);
    // Describes the member layout with a type string (see nativecall.cpp).
    // Returns false if the computed layout does not match size/alignment.
    bool setLayout(const char* layout);

    bool isVoid() const { return kind==Kind::Void; }
    bool isScalar() const { return kind!=Kind::Void && kind!=Kind::Aggregate; }
    bool isIntegral() const { return kind>=Kind::SInt8 && kind<=Kind::UInt64; }
    bool isFloatingPoint() const { return kind==Kind::Float16 || kind==Kind::Float || kind==Kind::Double; }
    bool isSigned() const { return kind==Kind::SInt8 || kind==Kind::SInt16 || kind==Kind::SInt32 || kind==Kind::SInt64; }
};

struct Argument {
    const Type* type = nullptr;
    // Points to the value. Aggregates must point to a private copy of the value
    // owned by the caller because it may be passed by reference and modified by the callee.
    const void* data = nullptr;
};

// True if the C++ ABI lets the callee destroy by-value arguments (MSVC).
// Otherwise (Itanium C++ ABI) the caller destroys its argument copies after the call.
bool calleeDestroysArguments();

// Name of the calling convention used by call(), for diagnostics.
const char* abiName();

/**
 * Calls fn with the given arguments.
 * @param result storage for the return value, at least max(returnType.size, 8) bytes,
 *        aligned to returnType.alignment. Aggregates are constructed in place.
 * @param fixedArgumentCount number of named arguments of a variadic function or -1
 *        for a function without variadic arguments. Variadic arguments are subject to
 *        the C default argument promotions (float to double, small integers to int).
 * @return false and an error message if the signature cannot be called on this platform.
 */
bool call(QFunctionPointer fn,
          const Type& returnType, void* result,
          const Argument* arguments, int argumentCount,
          int fixedArgumentCount = -1,
          QString* errorMessage = nullptr);

/*
 * Closures: native function pointers of arbitrary (non-variadic) signature calling a handler.
 *
 * For every closure a small machine code stub is generated in executable memory. The stub
 * stores all argument registers and the address of the stack arguments into a frame and calls
 * an ABI specific dispatcher which locates every argument according to the calling convention,
 * calls the handler and loads the return value into the return registers.
 */

/**
 * Called when a closure is invoked; runs on the calling thread and must not throw.
 * @param arguments arguments[i] points to the value of argument i (for arguments passed by
 *        invisible reference it points to the caller's object)
 * @param result storage the handler constructs the return value in (at least max(size, 16)
 *        bytes); not used for void
 */
typedef void (*ClosureHandler)(void* userData, void* result, void* const* arguments);

QFunctionPointer createClosure(const Type& returnType,
                               const Type* argumentTypes, int argumentCount,
                               ClosureHandler handler, void* userData,
                               QString* errorMessage = nullptr);

// userData of a closure created by createClosure() or nullptr.
void* closureUserData(QFunctionPointer closure);

// Releases the closure's code. The function pointer must not be called afterwards.
void destroyClosure(QFunctionPointer closure);

// Test switch: false makes closures created afterwards use a stub of their own instead of
// a thunk of the pool (the fallback path). Default: true.
void setThunkPoolEnabled(bool enabled);

} // namespace NativeCall

#endif // QTJAMBI_NATIVECALL_P_H
