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

#ifndef QTJAMBI_DEBUGAPI_H
#define QTJAMBI_DEBUGAPI_H

#include "global.h"

QTJAMBI_EXPORT void qtjambi_assert(const char *assertion, const char *file, int line, const char *function);

class QtJambiShell;
class QtJambiShellInterface;
enum class QtJambiNativeID : jlong;

#ifdef QT_NO_DEBUG
#if defined(Q_ASSERT) && defined(QT_FORCE_ASSERTS)
#  undef Q_ASSERT
#  define Q_ASSERT(cond) ((cond) ? static_cast<void>(0) : qtjambi_assert(#cond, __FILE__, __LINE__, Q_FUNC_INFO))
#endif
#endif

#ifdef QTJAMBI_NO_METHOD_TRACE
#  define QTJAMBI_DEBUG_PRINT(...)
#  define QTJAMBI_INTERNAL_METHOD_CALL(...)
#  define QTJAMBI_NATIVE_METHOD_CALL(...)
#  define QTJAMBI_LIBRARY_INITIALIZATION_METHOD_CALL(...)
#  define QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL(...)
#  define QTJAMBI_JAVA_METHOD_CALL(...)
#  define QTJAMBI_IN_DESTRUCTOR_CALL(...)
#  define QTJAMBI_IN_CONSTRUCTOR_CALL(...)
#  define QTJAMBI_NATIVE_INSTANCE_METHOD_CALL(...)
#else
#include <atomic>

namespace DebugAPI{

QTJAMBI_EXPORT void print(const char *location, const char *file, int line, const char *function);

class MethodPrintPrivate;

// Used by the QTJAMBI_*_CALL macros. The class itself is not exported:
// constructors and destructor are inline, so if method trace is disabled
// a call costs one load and one branch. Only begin() and end() are exported.
class MethodPrint {
public:
    enum Type{
        Disabled,
        JavaToNativeCall,
        NativeToJavaCall,
        LibraryInitialization,
        Internal,
        ConstructorCall,
        DestructorCall,
    };
    inline MethodPrint(Type callType, const QtJambiShellInterface* shellInterface, const char* method, const char* file, int line, const char *function)
        : d(Q_UNLIKELY(methodTraceState.load(std::memory_order_relaxed)) ? begin(callType, shellInterface, method, file, line, function) : nullptr) {}
    inline MethodPrint(Type callType, const QtJambiShell* shell, const char* method, const char* file, int line, const char *function)
        : d(Q_UNLIKELY(methodTraceState.load(std::memory_order_relaxed)) ? begin(callType, shell, method, file, line, function) : nullptr) {}
    inline MethodPrint(Type callType, QtJambiNativeID nativeID, const char* method, const char* file, int line, const char *function)
        : d(Q_UNLIKELY(methodTraceState.load(std::memory_order_relaxed)) ? begin(callType, nativeID, method, file, line, function) : nullptr) {}
    inline MethodPrint(Type callType, const char* method, const char* file, int line, const char *function)
        : d(Q_UNLIKELY(methodTraceState.load(std::memory_order_relaxed)) ? begin(callType, method, file, line, function) : nullptr) {}
    inline MethodPrint(Type callType, const void* pointer, const char* method, const char* file, int line, const char *function)
        : d(Q_UNLIKELY(methodTraceState.load(std::memory_order_relaxed)) ? begin(callType, pointer, method, file, line, function) : nullptr) {}
    inline ~MethodPrint(){
        if(Q_UNLIKELY(d))
            end(d);
    }
protected:
    // QtJambi-internal: defined in debug.cpp and not exported, so only usable by QtJambi's own subclasses.
    MethodPrint(MethodPrintPrivate* _d);
private:
    // Out-of-line slow path. Returns nullptr unless method trace is enabled.
    QTJAMBI_EXPORT static MethodPrintPrivate* begin(Type callType, const QtJambiShellInterface* shellInterface, const char* method, const char* file, int line, const char *function);
    QTJAMBI_EXPORT static MethodPrintPrivate* begin(Type callType, const QtJambiShell* shell, const char* method, const char* file, int line, const char *function);
    QTJAMBI_EXPORT static MethodPrintPrivate* begin(Type callType, QtJambiNativeID nativeID, const char* method, const char* file, int line, const char *function);
    QTJAMBI_EXPORT static MethodPrintPrivate* begin(Type callType, const char* method, const char* file, int line, const char *function);
    QTJAMBI_EXPORT static MethodPrintPrivate* begin(Type callType, const void* pointer, const char* method, const char* file, int line, const char *function);
    QTJAMBI_EXPORT static void end(MethodPrintPrivate* d);
    // true if method trace is enabled.
    // Set by QtJambi (via MethodPrintPrivate) at startup and by QtUtilities.setMethodLogsEnabled;
    // read inline by the constructors.
    QTJAMBI_EXPORT static std::atomic<bool> methodTraceState;
    friend MethodPrintPrivate;
    Q_DISABLE_COPY_MOVE(MethodPrint)
    MethodPrintPrivate* d;
};

}
#  define QTJAMBI_DEBUG_PRINT(message) DebugAPI::print(message, __FILE__, __LINE__, Q_FUNC_INFO);

#if defined(Q_ASSERT)
#  undef Q_ASSERT
#  if defined(QT_NO_DEBUG) && !defined(QT_FORCE_ASSERTS)
#    define Q_ASSERT(cond) static_cast<void>(false && (cond))
#  else
#    define Q_ASSERT(cond) ((cond) ? static_cast<void>(0) : qtjambi_assert(#cond, __FILE__, __LINE__, Q_FUNC_INFO))
#  endif
#endif

#define QTJAMBI_NATIVE_METHOD_CALL(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::JavaToNativeCall, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_NATIVE_INSTANCE_METHOD_CALL(methodname, _this)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::JavaToNativeCall, _this, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_LIBRARY_INITIALIZATION_METHOD_CALL(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::LibraryInitialization, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL_1(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::Internal, this, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_JAVA_METHOD_CALL_1(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::NativeToJavaCall, this, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_IN_DESTRUCTOR_CALL_1(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::DestructorCall, this, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_IN_CONSTRUCTOR_CALL_1(methodname)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::ConstructorCall, this, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL_2(methodname, shell)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::Internal, shell, methodname, __FILE__, __LINE__, Q_FUNC_INFO);
#define QTJAMBI_JAVA_METHOD_CALL_2(methodname, shell)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::NativeToJavaCall, shell, methodname, __FILE__, __LINE__, Q_FUNC_INFO);
#define QTJAMBI_IN_DESTRUCTOR_CALL_2(methodname, shell)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::DestructorCall, shell, methodname, __FILE__, __LINE__, Q_FUNC_INFO);
#define QTJAMBI_IN_CONSTRUCTOR_CALL_2(methodname, shell)\
DebugAPI::MethodPrint __debug_method_print(DebugAPI::MethodPrint::ConstructorCall, shell, methodname, __FILE__, __LINE__, Q_FUNC_INFO);

#define QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL(...) QTJAMBI_OVERLOADED_MACRO(QTJAMBI_INTERNAL_INSTANCE_METHOD_CALL, __VA_ARGS__)
#define QTJAMBI_JAVA_METHOD_CALL(...) QTJAMBI_OVERLOADED_MACRO(QTJAMBI_JAVA_METHOD_CALL, __VA_ARGS__)
#define QTJAMBI_IN_DESTRUCTOR_CALL(...) QTJAMBI_OVERLOADED_MACRO(QTJAMBI_IN_DESTRUCTOR_CALL, __VA_ARGS__)
#define QTJAMBI_IN_CONSTRUCTOR_CALL(...) QTJAMBI_OVERLOADED_MACRO(QTJAMBI_IN_CONSTRUCTOR_CALL, __VA_ARGS__)

#endif

#endif // QTJAMBI_DEBUGAPI_H
