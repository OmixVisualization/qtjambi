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

#pragma once

// QtJambi: copy of DynamicFunctionPointer.h from the DynamicFunctionPointer
// project, used privately by thunkpool.cpp (built with DFP_STATIC). Keep in
// sync with the original; QtJambi changes are marked "QtJambi:".
// Only include it from thunkpool.cpp; the rest of QtJambi uses thunkpool_p.h.

// DynamicFunctionPointer - public API of the DynamicFunctionPointer library.
//
// Turns any (capturing) callable into a plain C function pointer of the same
// signature, e.g. std::function<int(int, double)> -> int(*)(int, double):
//
//     DynamicFunctionPointer<int(int)> cb([&](int v) { return v + offset; });
//     registerCallback(cb);              // converts to int(*)(int)
//
// Supported: Windows x64, Windows ARM64 (MSVC, MinGW GCC, llvm-mingw Clang;
// not ARM64EC); Linux x64, Linux ARM64 (GCC/Clang, glibc or a libc with the
// usual static TLS layout); Android arm64-v8a, x86_64, armeabi-v7a and x86
// (NDK Clang);
// macOS x86_64 and arm64 (Apple Clang; with the
// hardened runtime the process needs com.apple.security.cs.allow-jit, which
// the JDK's java launcher has).
//
// macOS arm64 with the hardened runtime and without
// com.apple.security.cs.allow-unsigned-executable-memory: thunk code then
// lives in MAP_JIT memory, which a thread can only execute while its JIT
// write protection is on (pthread_jit_write_protect_np(1), the normal state;
// the library restores it after writing code). Like any JIT code, thunks
// fault on a thread that left write protection off. HotSpot does that to the
// thread that calls DestroyJavaVM: a program embedding a JVM calls
// pthread_jit_write_protect_np(1) afterwards before using thunks there.
//
// How it works
// ------------
// Every instance gets one 32-byte thunk slot from a process-wide pool inside
// the library. The thunk stores a context pointer (the heap-allocated
// std::function) in a thread-local slot and tail-jumps to invoke(), a static
// function of the same signature that reads the slot and calls the
// std::function. The thunk only touches a scratch register that never
// carries an argument (RAX on x64, x16/x17 on ARM64), so the compiler handles
// the complete calling convention. Calls through a thunk never touch the
// pool; nested calls and calls from several threads at once are safe.
//
// The pool (see DynamicFunctionPointer.cpp) keeps thunk code strictly W^X,
// is lock-free, makes dangling pointers crash deterministically (released
// slots trap, are reused only after DFP_REUSE_DELAY newer releases, retired
// blocks keep their address range reserved) and supports hardware control
// flow protection: Control Flow Guard on Windows (/guard:cf), BTI-guarded
// thunk pages on Linux ARM64 (each thunk starts with "bti jc").
//
// The returned pointer is valid as long as the DynamicFunctionPointer (or the
// object it was moved into) lives. Instances are move-only.
//
// Library and modules
// -------------------
// The pool, the thread-local slot and the per-signature lists used by find()
// live in the library, so all modules of a process (executable, DLLs, shared
// objects) share them. The templates below are instantiated in every module
// that uses them and call into the library. All modules must use the same
// compiler and standard library (std::function crosses module boundaries).

// --- platform ----------------------------------------------------------------

// Windows: MSVC (_M_X64 / _M_ARM64) or MinGW GCC / llvm-mingw Clang
// (__x86_64__ / __aarch64__).
#if defined(_WIN32) && (defined(_M_ARM64EC) || defined(__arm64ec__))
#error "DynamicFunctionPointer does not support ARM64EC"
#elif defined(_WIN32) && (defined(_M_X64) || defined(__x86_64__))
#define DFP_WINDOWS 1
#define DFP_X64 1
#elif defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
#define DFP_WINDOWS 1
#define DFP_ARM64 1
#elif defined(__linux__) && defined(__x86_64__)
#define DFP_LINUX 1
#define DFP_X64 1
#elif defined(__linux__) && defined(__aarch64__)
#define DFP_LINUX 1
#define DFP_ARM64 1
#elif defined(__ANDROID__) && defined(__i386__)
#define DFP_LINUX 1
#define DFP_X86 1 // 32-bit
#define DFP_32BIT 1
#elif defined(__ANDROID__) && defined(__arm__)
#define DFP_LINUX 1
#define DFP_ARM32 1 // armeabi-v7a
#define DFP_32BIT 1
#elif defined(__APPLE__) && defined(__x86_64__)
#define DFP_MACOS 1
#define DFP_X64 1
#elif defined(__APPLE__) && defined(__aarch64__)
#define DFP_MACOS 1
#define DFP_ARM64 1
#else
#error "DynamicFunctionPointer supports Windows, Linux and macOS on x64 and ARM64 (not ARM64EC), and Android also on x86 and armeabi-v7a"
#endif
#if DFP_LINUX && defined(__ANDROID__)
#define DFP_ANDROID 1 // Linux kernel, Bionic libc
#endif
#if DFP_LINUX || DFP_MACOS
#define DFP_POSIX 1
#endif

// DFP_API: exported from the shared library, imported by its users. Define
// DFP_STATIC when building or using the library as a static library (CMake
// does that). A static library gives every module (EXE, DLL, .so) that links
// it its own pool and own find() lists; use it only if one module uses it.
#if DFP_WINDOWS
#if defined(DFP_STATIC)
#define DFP_API
#elif defined(DFP_BUILDING_LIBRARY)
#define DFP_API __declspec(dllexport)
#else
#define DFP_API __declspec(dllimport)
#endif
#if defined(_MSC_VER)
#include <intrin.h> // __readgsqword / __readx18qword
#endif
#elif defined(DFP_STATIC)
// QtJambi: internal to libQtJambi, so that a process that also loads the
// DynamicFunctionPointer library (or another copy) does not interpose symbols.
#define DFP_API __attribute__((visibility("hidden")))
#else
#define DFP_API __attribute__((visibility("default")))
#endif
#if DFP_MACOS
#include <pthread.h> // the context slot is a pthread key slot
#endif

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>

// --- library interface (used by the templates) ---------------------------------

namespace dfp_detail {

// Process-wide list of the living thunks of one signature.
struct SignatureList;

// What a thunk passes to its invoker. The library reads these fields itself
// (find() never runs code of the module that created a context, which may be
// unloaded already when its instance was leaked).
struct ThunkContext
{
    const void *type = nullptr;   // internType() key of the stored callable, nullptr: not findable
    const void *object = nullptr; // the stored callable
    void (*destroy)(ThunkContext *) noexcept = nullptr; // set by releaseThunk()
};

// Returns the list for a signature name; the same name gives the same list
// in every module. Called once per module and signature.
DFP_API SignatureList *signatureList(const char *key);

// Returns a key for a type name, the same for the same name in every module.
DFP_API const void *internType(const char *name);

// Hands out a thunk that stores `context` in the thread-local slot and jumps
// to `invoke`, and adds it to `list`. Throws std::bad_alloc or
// std::runtime_error.
DFP_API void *acquireThunk(ThunkContext *context, void (*invoke)(), SignatureList *list);

// Disarms the thunk at once (calls trap), removes it from find(), destroys
// the context with `destroy` on this thread before returning (waiting for a
// concurrent find() that is just comparing it) and recycles the slot. If
// operator== on this thread releases the instance it is comparing, the
// context is destroyed when that comparison returns.
DFP_API void releaseThunk(void *code, ThunkContext *context,
                          void (*destroy)(ThunkContext *) noexcept) noexcept;

// Newest living thunk in `list` whose context has the type key `type` and
// whose object satisfies match(object, key), or nullptr. Lock-free; match()
// runs while the context is protected.
DFP_API void *findThunk(SignatureList *list, const void *type,
                        bool (*match)(const void *object, const void *key), const void *key);

// Offset of the thread-local context slot: from the TEB on Windows (gs on
// x64, x18 on ARM64), from the thread pointer on Linux, from the pthread
// TSD base on macOS (gs on x64, tpidrro_el0 on ARM64).
DFP_API std::int32_t contextSlotOffset();

#if DFP_MACOS
// macOS: the context slot is the TSD slot of this pthread key (macOS has no
// thread_local at a fixed offset); pthread_getspecific() reads it.
DFP_API pthread_key_t contextTlsKey();
#endif

#if DFP_ANDROID
// Android: Bionic refuses initial-exec TLS in libraries loaded with dlopen
// (System.loadLibrary). The thunk goes through a trampoline that stores the
// context with a normal function call; this reads it.
DFP_API void *androidTakeContext() noexcept;
#elif DFP_LINUX
// The thread-local context slot (initial-exec: fixed offset from the thread
// pointer in every thread, which is what the thunk writes to).
DFP_API extern __thread void *t_context __attribute__((tls_model("initial-exec")));
#endif

// Reads the context the thunk has just stored. Must be the first thing an
// invoker does: the next thunk call on this thread overwrites the slot.
inline void *takeContext() noexcept
{
#if DFP_WINDOWS
    static const unsigned long offset = static_cast<unsigned long>(contextSlotOffset());
#if defined(_MSC_VER) && DFP_X64
    return reinterpret_cast<void *>(__readgsqword(offset));
#elif defined(_MSC_VER)
    return reinterpret_cast<void *>(__readx18qword(offset));
#elif DFP_X64
    void *value;
    __asm__ __volatile__("movq %%gs:(%1), %0" : "=r"(value) : "r"(static_cast<std::uintptr_t>(offset)));
    return value;
#else
    void *value;
    __asm__ __volatile__("ldr %0, [x18, %1]" : "=r"(value) : "r"(static_cast<std::uint64_t>(offset)));
    return value;
#endif
#elif DFP_MACOS
    static const pthread_key_t key = contextTlsKey();
    return pthread_getspecific(key);
#elif DFP_ANDROID
    return androidTakeContext();
#else
    return t_context;
#endif
}

// --- diagnostics (tests, monitoring) -------------------------------------------

struct PoolLayout
{
    std::size_t blockSize = 0;     // one OS allocation
    std::size_t codeSize = 0;      // executable first half of a block
    std::size_t slotSize = 0;      // bytes per thunk
    std::size_t slotsPerBlock = 0;
    std::size_t reuseDelay = 0;    // releases before a slot is reused
};

struct PoolStats
{
    std::size_t blocks = 0;        // blocks currently allocated from the OS
    std::size_t thunksInUse = 0;
    std::size_t freshSlots = 0;    // never handed out yet
    std::size_t freedSlots = 0;    // released, waiting for reuse
    std::size_t retiredBlocks = 0; // memory returned, address range kept reserved
};

DFP_API PoolLayout poolLayout();
DFP_API PoolStats poolStats(); // snapshot; exact only without concurrent use
DFP_API bool isThunkInUse(const void *code);
DFP_API const void *thunkBlockBase(const void *code); // thunk must be in use
DFP_API bool cfgEnabled();         // Windows: process runs with Control Flow Guard
DFP_API bool branchGuardEnabled(); // Linux ARM64: thunk pages are BTI guarded

// --- templates -------------------------------------------------------------------

// Name of a type for internType(), identical for the same type in every
// module built with the same compiler. Types with internal linkage (from an
// anonymous namespace, or local classes and lambdas) are distinct types in
// every module, but their names are not: GCC/Clang name them like external
// types, and MSVC decorates an anonymous namespace with a hash of the source
// file's path - the same in two modules built from one source file (two
// copies or versions of a plugin). So they get the address of a per-type tag
// appended, which is unique per module: find() only matches instances of
// such a type created by the same module (a module's operator== never sees
// another module's object of a merely equally named type).
template<typename T>
struct TypeTag
{
    static inline const char tag = 0;
};

template<typename T>
std::string typeName()
{
#if defined(_MSC_VER)
    std::string name = typeid(T).raw_name();
    // ?A0x<hash>: anonymous namespace; <lambda_: lambda; ?<n>??<function>: local type
    const bool internal = name.find("?A0x") != std::string::npos || name.find("<lambda_") != std::string::npos
                          || name.find("??", 1) != std::string::npos;
#else
    std::string name = typeid(T).name();
    const bool internal = name.compare(0, 1, "Z") == 0 || name.find("_GLOBAL__N") != std::string::npos;
#endif
    if (internal) {
        char tag[32];
        std::snprintf(tag, sizeof(tag), "@%p", static_cast<const void *>(&TypeTag<T>::tag));
        name += tag;
    }
    return name;
}

template<typename T>
const void *typeKey()
{
    static const void *const key = internType(typeName<T>().c_str());
    return key;
}

template<typename T, typename = void>
struct IsEqualityComparable : std::false_type
{};

template<typename T>
struct IsEqualityComparable<T, std::void_t<decltype(std::declval<const T &>() == std::declval<const T &>())>>
    : std::is_convertible<decltype(std::declval<const T &>() == std::declval<const T &>()), bool>
{};

template<bool NoExcept, typename R, typename... Args>
class Impl
{
public:
    using Function = std::function<R(Args...)>;
    using FnPtr = std::conditional_t<NoExcept, R (*)(Args...) noexcept, R (*)(Args...)>;

    // Empty object: no memory, no thunk, converts to a null function pointer.
    Impl() noexcept = default;
    Impl(std::nullptr_t) noexcept {}

    // An empty std::function (or a null function pointer passed as callable)
    // is rejected with std::invalid_argument; use the nullptr/default
    // constructor to create an empty object on purpose.
    template<typename F,
             typename = std::enable_if_t<!std::is_base_of_v<Impl, std::decay_t<F>>
                                         && !std::is_same_v<std::decay_t<F>, std::nullptr_t>
                                         && std::is_constructible_v<Function, F>>>
    explicit Impl(F &&fn)
        : m_holder(std::make_unique<Holder>(std::forward<F>(fn)))
    {
        if (!m_holder->fn)
            throw std::invalid_argument("DynamicFunctionPointer: empty function");
        // For find(): the stored callable and its type. std::function stores
        // std::decay_t<F>; a callable passed wrapped in another std::function
        // has no known type and is not findable.
        using Stored = std::decay_t<F>;
        m_holder->object = m_holder->fn.template target<Stored>();
        m_holder->type = m_holder->object ? typeKey<Stored>() : nullptr;
        m_code = acquireThunk(m_holder.get(), reinterpret_cast<void (*)()>(&invoke), list());
    }

    ~Impl() { release(); }

    Impl(const Impl &) = delete;
    Impl &operator=(const Impl &) = delete;

    // Moving transfers ownership of thunk and callable. The thunk refers to the
    // heap-allocated std::function, not to this object, so the function pointer
    // stays the same and remains valid; the moved-from object becomes empty
    // (get() == nullptr).
    Impl(Impl &&other) noexcept
        : m_holder(std::move(other.m_holder))
        , m_code(std::exchange(other.m_code, nullptr))
    {}

    // Releases the own thunk first: a pointer obtained from *this before the
    // assignment becomes invalid, the one of `other` stays valid.
    Impl &operator=(Impl &&other) noexcept
    {
        if (this != &other) {
            release();
            m_holder = std::move(other.m_holder);
            m_code = std::exchange(other.m_code, nullptr);
        }
        return *this;
    }

    // Releases the thunk; the object becomes empty.
    Impl &operator=(std::nullptr_t) noexcept
    {
        release();
        return *this;
    }

    // nullptr for an empty (default/nullptr-constructed or moved-from) object.
    // `if (dfp)` works via this conversion.
    FnPtr get() const { return reinterpret_cast<FnPtr>(m_code); }
    operator FnPtr() const { return get(); }

    // Finds the function pointer of a living instance of this signature whose
    // callable equals `callable` (same type, compared with operator==), in
    // any module of the process. Returns nullptr if there is none; with
    // several matches, the most recently created one wins. Only works for
    // equality-comparable callables: functors with operator==, plain function
    // pointers and captureless lambdas (same lambda expression -> equal).
    // Capturing lambdas are rejected at compile time. The returned pointer
    // belongs to that instance and is valid only as long as it lives.
    //
    // Instances created from a callable wrapped in a std::function are not
    // found (the type inside is unknown). Callables of a type with internal
    // linkage (anonymous namespace, local class, lambda) are only found from
    // the module (DLL / shared library / executable) that created them; types
    // with external linkage are found from every module.
    //
    // Thread-safe and lock-free: it walks the lock-free list of the living
    // instances of this signature. Only instances whose stored callable has
    // exactly the searched type are compared, with operator== of the calling
    // module; no code of the module that created an instance runs, so
    // instances leaked by already unloaded modules are harmless. An instance
    // destroyed while a find() on another thread compares it is destroyed
    // after that comparison (its destructor waits). operator== may itself
    // create, find and destroy DynamicFunctionPointers - also the instance it
    // is comparing - but must not wait for other threads that might destroy
    // an instance this thread is comparing, and must not end its thread in a
    // way that skips destructors (Windows ExitThread/TerminateThread, macOS
    // and Android pthread_exit): the comparison would never finish and destroying that
    // instance would wait forever. pthread_exit on Linux (glibc) unwinds the
    // stack and is fine. Ending the thread inside a call through a thunk is
    // fine on all platforms. Cost: one pass
    // over this signature's list.
    template<typename F>
    static FnPtr find(const F &callable)
    {
        using Key = std::decay_t<F>; // a function name decays to a pointer
        static_assert(IsEqualityComparable<Key>::value,
                      "DynamicFunctionPointer::find needs an equality-comparable callable "
                      "(operator==, a plain function pointer or a captureless lambda); "
                      "capturing lambdas are not comparable");
        if constexpr (IsEqualityComparable<Key>::value) { // only the static_assert above fires
            struct Matcher
            {
                static bool match(const void *object, const void *key)
                {
                    return static_cast<bool>(*static_cast<const Key *>(object)
                                             == *static_cast<const Key *>(key));
                }
            };
            const Key &key = callable;
            return reinterpret_cast<FnPtr>(findThunk(list(), typeKey<Key>(), &Matcher::match, &key));
        }
        return nullptr;
    }

private:
    // Name of this signature; identical in every module built with the same
    // compiler. (Signatures with equally named types from different anonymous
    // namespaces share one list; find() still only matches stored callables
    // of exactly the searched type.)
    static const char *signatureKey() noexcept
    {
#if defined(_MSC_VER)
        return __FUNCSIG__;
#else
        return __PRETTY_FUNCTION__;
#endif
    }

    static SignatureList *list()
    {
        static SignatureList *const l = signatureList(signatureKey());
        return l;
    }

    // The thunk's context: what the library needs for find(), and the callable.
    struct Holder : ThunkContext
    {
        template<typename F>
        explicit Holder(F &&f)
            : fn(std::forward<F>(f))
        {}
        Function fn;
    };

    static void destroyFunction(ThunkContext *context) noexcept { delete static_cast<Holder *>(context); }

    // Disarms the thunk and destroys the callable (after a concurrent find()
    // has finished comparing it), then the slot is recycled.
    void release() noexcept
    {
        if (m_code)
            releaseThunk(std::exchange(m_code, nullptr), m_holder.release(), &destroyFunction);
        m_holder.reset();
    }

    static R invoke(Args... args) noexcept(NoExcept)
    {
        // Must be the first thing done: the next thunk call overwrites the slot.
        auto *holder = static_cast<Holder *>(static_cast<ThunkContext *>(takeContext()));
        return holder->fn(std::forward<Args>(args)...);
    }

    std::unique_ptr<Holder> m_holder; // stable address for the thunk
    void *m_code = nullptr;
};

} // namespace dfp_detail

template<typename Sig>
class DynamicFunctionPointer;

template<typename R, typename... Args>
class DynamicFunctionPointer<R(Args...)> : public dfp_detail::Impl<false, R, Args...>
{
public:
    using dfp_detail::Impl<false, R, Args...>::Impl;
    using dfp_detail::Impl<false, R, Args...>::operator=;
};

template<typename R, typename... Args>
class DynamicFunctionPointer<R(Args...) noexcept> : public dfp_detail::Impl<true, R, Args...>
{
public:
    using dfp_detail::Impl<true, R, Args...>::Impl;
    using dfp_detail::Impl<true, R, Args...>::operator=;
};
