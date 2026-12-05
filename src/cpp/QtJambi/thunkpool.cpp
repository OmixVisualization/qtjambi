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

// QtJambi: runtime-allocated function pointers (thunks), see thunkpool_p.h.
//
// The first part of this file is a copy of DynamicFunctionPointer.cpp from the
// DynamicFunctionPointer project, built as a static, internal part of QtJambi
// (DFP_STATIC). Keep it in sync with the original; QtJambi changes are marked
// "QtJambi:". The QtJambi interface (namespace QtJambiThunks) is at the end.
// Platforms the pool does not support get stub implementations returning
// nullptr. This file is compiled without the precompiled header (windows.h
// must be included with NOMINMAX and _WIN32_WINNT set as below).

#include "thunkpool_p.h"

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if (defined(_WIN32) && !defined(_M_ARM64EC) && !defined(__arm64ec__) \
        && (defined(_M_X64) || defined(__x86_64__) || defined(_M_ARM64) || defined(__aarch64__))) \
    || (defined(__linux__) && (defined(__x86_64__) || defined(__aarch64__))) \
    || (defined(__ANDROID__) && (defined(__i386__) || defined(__arm__))) \
    || (defined(__APPLE__) && !TARGET_OS_IPHONE && (defined(__x86_64__) || defined(__aarch64__)))
#define QTJAMBI_THUNKS_SUPPORTED 1
#else
#define QTJAMBI_THUNKS_SUPPORTED 0
#endif

#if QTJAMBI_THUNKS_SUPPORTED

#ifndef DFP_STATIC
#define DFP_STATIC
#endif
#include "thunkpool_dfp_p.h"

#if DFP_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#if !defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0A00
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00 // Windows 10: CFG, mitigation policies
#endif
#include <windows.h>
#if defined(_MSC_VER)
#include <winternl.h>
#include <intrin.h> // __fastfail, _InterlockedCompareExchange128

// SetProcessValidCallTargets (Windows 10+) lives in kernelbase.dll and is only
// available through the mincore umbrella library. With MSVC it must be called
// through the import table: kernelbase protects it with CFG export
// suppression, so a CFG-checked indirect call via a GetProcAddress pointer is
// itself stopped. (MinGW code is not CFG-instrumented; it resolves the
// function at run time, see setProcessValidCallTargets().)
#pragma comment(lib, "mincore.lib")
extern "C" __declspec(dllimport) BOOL WINAPI SetProcessValidCallTargets(
    HANDLE hProcess, PVOID VirtualAddress, SIZE_T RegionSize, ULONG NumberOfOffsets,
    PCFG_CALL_TARGET_INFO OffsetInformation);
#endif
#else
#include <pthread.h>
#include <sys/mman.h>
#include <unistd.h>
#if DFP_LINUX
#include <sys/auxv.h>
#else
#include <dlfcn.h>                  // pinThisLibrary
#include <libkern/OSCacheControl.h> // sys_icache_invalidate
#endif
#ifndef MAP_NORESERVE
#define MAP_NORESERVE 0
#endif
#endif

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <stdexcept>
#include <thread>

// Design notes
// ============
//
// How it works
// ------------
// Every instance gets one 32-byte thunk slot from a process-wide pool.
//
// x64 (Windows: gs = TEB, Linux: fs = thread pointer, negative offset):
//     mov rax, [rip + <context>]       ; 48 8B 05 disp32
//     mov qword ptr gs/fs:[<slot>], rax ; 65/64 48 89 04 25 disp32
//     jmp qword ptr [rip + <invoke>]   ; FF 25 disp32
//
// ARM64 Windows (x18 = TEB):
//     bti jc                           ; landing pad (NOP without BTI)
//     ldr x16, <context>               ; pc-relative literal load
//     str x16, [x18, #<slot>]
//     ldr x17, <invoke>
//     br  x17
//
// ARM64 Linux (tpidr_el0 = thread pointer):
//     bti jc
//     ldr x16, <context>
//     mrs x17, tpidr_el0
//     str x16, [x17, #<slot>]
//     ldr x17, <invoke>
//     br  x17
//
// The thunk stores the context pointer in a thread-local slot and tail-jumps
// to a static invoker. On Windows the slot is one of the TEB TlsSlots, i.e.
// exactly what TlsSetValue writes; on Linux it is an initial-exec
// thread_local variable, which lives at a fixed offset from the thread
// pointer in every thread. Only a scratch register is touched that never
// carries an argument: RAX on x64 (on Linux only AL of variadic calls, and
// invoke() is not variadic), the intra-procedure-call registers x16/x17 on
// ARM64 (the same ones linker veneers use). All argument registers, the stack
// and a possible hidden return-value pointer stay untouched, and since
// invoke() has exactly the same signature as the function pointer, the
// compiler handles the complete calling convention (float/int args, stack
// args, struct returns).
//
// invoke() reads the slot as its very first action, before calling anything,
// so nested calls (a thunk calling another thunk) and calls from several
// threads at once are safe.
//
// Thunk pool
// ----------
// The pool allocates blocks of 64 KiB (the VirtualAlloc granularity, so no
// address space is wasted; 128 KiB on Linux ARM64, which may use 64 KiB
// pages). The first half holds 1024 (2048) identical thunks and is written
// exactly once, then made read/execute and never touched again. The second
// half is a read-write data area with {context, invoke}
// for each thunk at the same distance, which is what the pc-relative loads
// read. Handing out or releasing a thunk only writes data, so code pages are
// never writable (strict W^X) and never change protection while other
// threads may be executing thunks on the same page.
//
// A released slot points to a trap that fast-fails the process (Windows:
// 0xC0000409; Linux: __builtin_trap, SIGILL on x64 / SIGTRAP on ARM64),
// so calling a dangling pointer crashes deterministically until the slot is
// reused. Released slots are collected in batches of DFP_REUSE_DELAY
// (default 1024); a batch becomes reusable only when the next batch is
// complete, so every slot waits for at least DFP_REUSE_DELAY newer releases.
// Until then fresh slots or new blocks are used. Fully released blocks are
// decommitted (their memory goes back to the OS), except one that is kept as
// a reserve, but their address range stays reserved forever: no later
// allocation can land there, so a dangling pointer into such a block always
// faults instead of reaching new code.
//
// The pool is lock-free: acquiring and releasing use only atomic operations
// (two tagged stacks with 16-byte CAS, per-block counters), no mutex. Calls
// through a thunk never touch the pool at all. find() walks a lock-free list
// per signature (Harris-style: releases mark their node, then unlink it).
// The nodes are the slots themselves; their links carry the generation of
// the target slot, so a traversal that meets a recycled slot restarts
// instead of wandering into another list. Every candidate is entered as a
// reader (count in the slot's registration word), so its callable cannot be
// destroyed during the comparison.
//
// Control Flow Guard (Windows only)
// ---------------------------------
// By default Windows marks every 16-byte slot of executable memory obtained
// from VirtualAlloc as a valid CFG call target. If the process runs with CFG,
// a block is therefore allocated with PAGE_TARGETS_INVALID (no valid target
// at all), each thunk entry is registered via SetProcessValidCallTargets when
// it is handed out and unregistered again when it is released. Indirect calls
// to released thunks or anywhere else into the block are stopped by the CFG
// check. The jump from the thunk to invoke() is not instrumented, and
// invoke() is a regular, address-taken function anyway.
//

// Number of newer releases a released thunk slot waits for before it can be
// handed out again. A build option of the library (CMake DFP_REUSE_DELAY).
#ifndef DFP_REUSE_DELAY
#define DFP_REUSE_DELAY 1024
#endif

#if DFP_ANDROID
// Called by the trampoline with the thunk's context (see slotOffset()).
extern "C" __attribute__((visibility("hidden"))) void dfp_android_set_context(void *context) noexcept;
extern "C" __attribute__((visibility("hidden"))) void dfp_android_trampoline();

// 64-bit entry: context in x16 (arm64) / r10 (x86_64), invoke() in x17 / r11 (the
// intra-procedure scratch registers, never arguments). Saves all argument
// registers (incl. the indirect result register x8 / rax for variadic AL
// and all vector argument registers), calls dfp_android_set_context and
// tail-jumps to invoke() with registers, stack pointer and return address
// exactly as the caller left them.
#if DFP_ARM64
__asm__(".text\n"
        ".p2align 2\n"
        ".globl dfp_android_trampoline\n"
        ".hidden dfp_android_trampoline\n"
        ".type dfp_android_trampoline, %function\n"
        "dfp_android_trampoline:\n"
        "    hint #38\n" // bti jc
        "    stp x29, x30, [sp, #-224]!\n"
        "    mov x29, sp\n"
        "    stp x0, x1, [sp, #16]\n"
        "    stp x2, x3, [sp, #32]\n"
        "    stp x4, x5, [sp, #48]\n"
        "    stp x6, x7, [sp, #64]\n"
        "    stp x8, x17, [sp, #80]\n"
        "    stp q0, q1, [sp, #96]\n"
        "    stp q2, q3, [sp, #128]\n"
        "    stp q4, q5, [sp, #160]\n"
        "    stp q6, q7, [sp, #192]\n"
        "    mov x0, x16\n"
        "    bl dfp_android_set_context\n"
        "    ldp q6, q7, [sp, #192]\n"
        "    ldp q4, q5, [sp, #160]\n"
        "    ldp q2, q3, [sp, #128]\n"
        "    ldp q0, q1, [sp, #96]\n"
        "    ldp x8, x17, [sp, #80]\n"
        "    ldp x6, x7, [sp, #64]\n"
        "    ldp x4, x5, [sp, #48]\n"
        "    ldp x2, x3, [sp, #32]\n"
        "    ldp x0, x1, [sp, #16]\n"
        "    ldp x29, x30, [sp], #224\n"
        "    br x17\n"
        ".size dfp_android_trampoline, . - dfp_android_trampoline\n");
#elif DFP_X64
__asm__(".text\n"
        ".p2align 4\n"
        ".globl dfp_android_trampoline\n"
        ".hidden dfp_android_trampoline\n"
        ".type dfp_android_trampoline, @function\n"
        "dfp_android_trampoline:\n"
        "    pushq %rbp\n" // entry rsp = 8 mod 16 -> now 16-aligned
        "    movq %rsp, %rbp\n"
        "    subq $192, %rsp\n"
        "    movq %rdi, 0(%rsp)\n"
        "    movq %rsi, 8(%rsp)\n"
        "    movq %rdx, 16(%rsp)\n"
        "    movq %rcx, 24(%rsp)\n"
        "    movq %r8, 32(%rsp)\n"
        "    movq %r9, 40(%rsp)\n"
        "    movq %rax, 48(%rsp)\n" // AL: vector register count of variadic calls
        "    movq %r11, 56(%rsp)\n"
        "    movdqu %xmm0, 64(%rsp)\n"
        "    movdqu %xmm1, 80(%rsp)\n"
        "    movdqu %xmm2, 96(%rsp)\n"
        "    movdqu %xmm3, 112(%rsp)\n"
        "    movdqu %xmm4, 128(%rsp)\n"
        "    movdqu %xmm5, 144(%rsp)\n"
        "    movdqu %xmm6, 160(%rsp)\n"
        "    movdqu %xmm7, 176(%rsp)\n"
        "    movq %r10, %rdi\n"
        "    call dfp_android_set_context\n"
        "    movdqu 176(%rsp), %xmm7\n"
        "    movdqu 160(%rsp), %xmm6\n"
        "    movdqu 144(%rsp), %xmm5\n"
        "    movdqu 128(%rsp), %xmm4\n"
        "    movdqu 112(%rsp), %xmm3\n"
        "    movdqu 96(%rsp), %xmm2\n"
        "    movdqu 80(%rsp), %xmm1\n"
        "    movdqu 64(%rsp), %xmm0\n"
        "    movq 56(%rsp), %r11\n"
        "    movq 48(%rsp), %rax\n"
        "    movq 40(%rsp), %r9\n"
        "    movq 32(%rsp), %r8\n"
        "    movq 24(%rsp), %rcx\n"
        "    movq 16(%rsp), %rdx\n"
        "    movq 8(%rsp), %rsi\n"
        "    movq 0(%rsp), %rdi\n"
        "    movq %rbp, %rsp\n"
        "    popq %rbp\n"
        "    jmp *%r11\n"
        ".size dfp_android_trampoline, . - dfp_android_trampoline\n");
#elif DFP_X86
// x86 (cdecl, all arguments on the stack): context in ecx, invoke() in edx -
// both caller-saved and never arguments. Entry esp = 12 mod 16.
__asm__(".text\n"
        ".p2align 4\n"
        ".globl dfp_android_trampoline\n"
        ".hidden dfp_android_trampoline\n"
        ".type dfp_android_trampoline, @function\n"
        "dfp_android_trampoline:\n"
        "    subl $4, %esp\n" // keep the call 16-byte aligned
        "    pushl %edx\n"
        "    pushl %ecx\n"    // the argument
        "    call dfp_android_set_context\n"
        "    addl $4, %esp\n"
        "    popl %edx\n"
        "    addl $4, %esp\n"
        "    jmp *%edx\n"
        ".size dfp_android_trampoline, . - dfp_android_trampoline\n");
#elif DFP_ARM32
// ARMv7 (AAPCS): context in ip, invoke() on the stack (pushed by the thunk,
// ip being the only free scratch register). Saves r0-r3 (arguments incl. a
// struct result pointer), lr and d0-d7 (VFP arguments of aapcs-vfp code),
// pops invoke() again, so sp is as the caller left it, and branches with
// interworking (invoke() may be Thumb code).
__asm__(".text\n"
        ".p2align 2\n"
        ".syntax unified\n"
        ".thumb\n"
        ".globl dfp_android_trampoline\n"
        ".hidden dfp_android_trampoline\n"
        ".type dfp_android_trampoline, %function\n"
        ".thumb_func\n"
        "dfp_android_trampoline:\n"
        "    push {r0, r1, r2, r3, lr}\n" // 20 bytes + 4 (invoke) -> sp 8-aligned
        "    vpush {d0-d7}\n"
        "    mov r0, ip\n"
        "    bl dfp_android_set_context\n"
        "    vpop {d0-d7}\n"
        "    pop {r0, r1, r2, r3, lr}\n"
        "    pop {ip}\n"
        "    bx ip\n"
        ".size dfp_android_trampoline, . - dfp_android_trampoline\n");
#endif
#endif

namespace dfp_detail {
namespace {

// ARM64 instruction encodings (A64). Architecture-independent constexpr, so
// they are also checked when building for x64.
namespace arm64 {
// BTI jc: landing pad for indirect calls and jumps (BLR and BR from any
// register); a NOP on CPUs without BTI.
constexpr std::uint32_t btiJc() { return 0xD50324DFu; }
// LDR Xt, label (64-bit literal load), pc-relative, multiple of 4, +-1 MiB.
constexpr std::uint32_t ldrLiteral(unsigned rt, std::int32_t offset)
{
    return 0x58000000u | ((static_cast<std::uint32_t>(offset / 4) & 0x7FFFFu) << 5) | rt;
}
// STR Xt, [Xn, #offset] (unsigned offset, multiple of 8, < 32 KiB).
constexpr std::uint32_t strUnsignedOffset(unsigned rt, unsigned rn, std::uint32_t offset)
{
    return 0xF9000000u | ((offset / 8) << 10) | (rn << 5) | rt;
}
constexpr std::uint32_t br(unsigned rn) { return 0xD61F0000u | (rn << 5); }
// MRS Xt, TPIDR_EL0 (thread pointer on Linux).
constexpr std::uint32_t mrsTpidrEl0(unsigned rt) { return 0xD53BD040u | rt; }
// MRS Xt, TPIDRRO_EL0 (pthread TSD base on macOS).
constexpr std::uint32_t mrsTpidrroEl0(unsigned rt) { return 0xD53BD060u | rt; }
// AND Xd, Xn, #~7 (logical immediate: N=1, immr=61, imms=60).
constexpr std::uint32_t andNot7(unsigned rd, unsigned rn)
{
    return 0x92000000u | (1u << 22) | (61u << 16) | (60u << 10) | (rn << 5) | rd;
}
constexpr std::uint32_t brk(std::uint32_t imm) { return 0xD4200000u | (imm << 5); }

// Reference words produced by armasm64 (MSVC 14.52) for the Windows thunk
// with 32 KiB literal distance and TLS slot 3 (TEB offset 0x1498).
static_assert(btiJc() == 0xD50324DFu, "hint #38 = bti jc");
static_assert(ldrLiteral(16, 32764) == 0x5803FFF0u, "ldr x16, <+32764>");
static_assert(strUnsignedOffset(16, 18, 0x1498) == 0xF90A4E50u, "str x16, [x18, #0x1498]");
static_assert(ldrLiteral(17, 32764) == 0x5803FFF1u, "ldr x17, <+32764>");
static_assert(br(17) == 0xD61F0220u, "br x17");
static_assert(brk(0) == 0xD4200000u, "brk #0");
// Linux variant, reference words from GNU as 2.38 (64 KiB literal distance,
// thread-pointer offset 16).
static_assert(ldrLiteral(16, 0xFFFC) == 0x5807FFF0u, "ldr x16, <+0xfffc>");
static_assert(mrsTpidrEl0(17) == 0xD53BD051u, "mrs x17, tpidr_el0");
static_assert(strUnsignedOffset(16, 17, 16) == 0xF9000A30u, "str x16, [x17, #16]");
static_assert(ldrLiteral(17, 0xFFF8) == 0x5807FFD1u, "ldr x17, <+0xfff8>");
// macOS variant, reference words from Apple clang 21 (32 KiB literal
// distance, TSD offset 0x800).
static_assert(mrsTpidrroEl0(17) == 0xD53BD071u, "mrs x17, tpidrro_el0");
static_assert(andNot7(17, 17) == 0x927DF231u, "and x17, x17, #0xfffffffffffffff8");
static_assert(strUnsignedOffset(16, 17, 0x800) == 0xF9040230u, "str x16, [x17, #0x800]");
static_assert(ldrLiteral(17, 0x7FF4) == 0x5803FFB1u, "ldr x17, <+0x7ff4>");
} // namespace arm64

// ---------------------------------------------------------------------------
// Platform layer: thread-local context slot, trap, executable memory, CAS128.
// ---------------------------------------------------------------------------

#if DFP_WINDOWS

// TEB::TlsSlots: 0x1480 on every 64-bit Windows (x64 and ARM64); checked
// against <winternl.h> where its TEB definition is available (MSVC).
constexpr std::size_t kTlsSlotsOffset = 0x1480;
#if defined(_MSC_VER)
static_assert(offsetof(TEB, TlsSlots) == kTlsSlotsOffset, "unexpected TEB layout");
#endif

// One TLS slot shared by all thunks of the process.
std::atomic<bool> g_tlsSlotAllocated{false}; // freed again when the DLL is unloaded

DWORD tlsSlot()
{
    static const DWORD slot = [] {
        const DWORD index = TlsAlloc();
        // Only the first 64 slots live directly inside the TEB.
        if (index == TLS_OUT_OF_INDEXES || index >= 64) {
            if (index != TLS_OUT_OF_INDEXES)
                TlsFree(index);
            throw std::runtime_error("DynamicFunctionPointer: no TEB TLS slot available");
        }
        g_tlsSlotAllocated.store(true);
        return index;
    }();
    return slot;
}

// Offset of the context slot from the TEB (gs on x64, x18 on ARM64).
std::int32_t slotOffset()
{
    return static_cast<std::int32_t>(kTlsSlotsOffset + tlsSlot() * sizeof(void *));
}

// True if the process runs with Control Flow Guard (image built with /guard:cf).
bool cfgActive()
{
    static const bool enabled = [] {
        PROCESS_MITIGATION_CONTROL_FLOW_GUARD_POLICY policy{};
        return GetProcessMitigationPolicy(GetCurrentProcess(), ProcessControlFlowGuardPolicy,
                                          &policy, sizeof(policy))
               && policy.EnableControlFlowGuard;
    }();
    return enabled;
}

// Target of every unused or released thunk slot. Never returns, so the
// arguments of whatever signature the caller used do not matter.
[[noreturn]] void releasedThunkCalled() noexcept
{
    // Fast fail 0xC0000409, not catchable. FAST_FAIL_INVALID_ARG = 5.
#if defined(_MSC_VER)
    __fastfail(5);
#elif DFP_X64
    __asm__ __volatile__("int $0x29" : : "c"(5)); // what __fastfail compiles to
    __builtin_unreachable();
#else
    __asm__ __volatile__("mov x0, #5\n\tbrk #0xF003" : : : "x0");
    __builtin_unreachable();
#endif
}

#if !defined(_MSC_VER)
// MinGW: resolved at run time (no import library needed; MinGW code is not
// CFG-instrumented, so the call through the pointer is not checked).
BOOL setProcessValidCallTargets(HANDLE process, PVOID address, SIZE_T size, ULONG count,
                                PCFG_CALL_TARGET_INFO info)
{
    using Fn = BOOL(WINAPI *)(HANDLE, PVOID, SIZE_T, ULONG, PCFG_CALL_TARGET_INFO);
    static const Fn fn = [] {
        HMODULE kernelbase = GetModuleHandleW(L"kernelbase.dll");
        return kernelbase ? reinterpret_cast<Fn>(reinterpret_cast<void *>(
                                GetProcAddress(kernelbase, "SetProcessValidCallTargets")))
                          : nullptr;
    }();
    return fn ? fn(process, address, size, count, info) : FALSE;
}
#define SetProcessValidCallTargets setProcessValidCallTargets
#endif

#elif DFP_MACOS

// macOS has no thread_local at a fixed offset (TLV accesses go through a
// function call). The context slot is the TSD slot of a pthread key: TSD
// base + key * 8, with the base in gs (x86_64) or tpidrro_el0 (arm64) - the
// very store pthread_setspecific() does, and pthread_getspecific() reads.
void rawTsdStore(std::uintptr_t offset, void *value) noexcept
{
#if DFP_X64
    __asm__ __volatile__("movq %1, %%gs:(%0)" : : "r"(offset), "r"(value) : "memory");
#else
    std::uintptr_t tsd;
    __asm__ __volatile__("mrs %0, tpidrro_el0" : "=r"(tsd));
    tsd &= ~std::uintptr_t(7);
    *reinterpret_cast<void *volatile *>(tsd + offset) = value;
#endif
}

pthread_key_t g_contextKey = 0;
std::atomic<bool> g_contextKeyCreated{false}; // deleted again when the library is unloaded

pthread_key_t contextKey()
{
    static const pthread_key_t key = [] {
        pthread_key_t k;
        if (pthread_key_create(&k, nullptr) != 0)
            throw std::runtime_error("DynamicFunctionPointer: no pthread key available");
        // Check that the TSD layout is what the thunk assumes.
        int probe = 0;
        rawTsdStore(static_cast<std::uintptr_t>(k) * sizeof(void *), &probe);
        const bool layoutOk = pthread_getspecific(k) == &probe;
        pthread_setspecific(k, nullptr);
        if (!layoutOk || static_cast<std::uintptr_t>(k) * sizeof(void *) >= 0x8000) {
            pthread_key_delete(k);
            throw std::runtime_error("DynamicFunctionPointer: unexpected pthread TSD layout");
        }
        g_contextKey = k;
        g_contextKeyCreated.store(true);
        return k;
    }();
    return key;
}

std::int32_t slotOffset()
{
    return static_cast<std::int32_t>(contextKey() * sizeof(void *));
}

bool cfgActive() { return false; }

[[noreturn]] void releasedThunkCalled() noexcept
{
    __builtin_trap(); // SIGILL (x86_64) / SIGTRAP (arm64), cannot return
}

// Executable pages: plain RW -> RX with mprotect where the system allows it
// (strict W^X). With the hardened runtime that is refused; then MAP_JIT is
// used (needs the com.apple.security.cs.allow-jit entitlement): the code
// half is a MAP_JIT mapping, written once with the per-thread write switch
// (Apple silicon: writable only for that thread while switched, executable
// for all others).
// Keeps this library loaded for the rest of the process (dlclose becomes a
// no-op): needed because macOS cannot unregister pthread_atfork handlers.
void pinThisLibrary()
{
    Dl_info info{};
    if (dladdr(reinterpret_cast<const void *>(&pinThisLibrary), &info) && info.dli_fname)
        dlopen(info.dli_fname, RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE); // reference never closed
}

bool useMapJit()
{
#if defined(DFP_FORCE_MAP_JIT) // build option, e.g. to test the MAP_JIT path
    return true;
#endif
    static const bool jit = [] {
        void *probe = mmap(nullptr, 0x4000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        if (probe == MAP_FAILED)
            return true;
        const bool rxAllowed = mprotect(probe, 0x4000, PROT_READ | PROT_EXEC) == 0;
        munmap(probe, 0x4000);
        return !rxAllowed;
    }();
    return jit;
}

#elif DFP_ANDROID

// Android: Bionic refuses initial-exec TLS in a library loaded with dlopen,
// which is how apps load native code. The thunk therefore jumps to a
// trampoline (below), which saves every argument register, stores the
// context with dfp_android_set_context() into an ordinary thread_local,
// restores the registers and stack exactly and jumps on to invoke() - so the
// calling convention stays untouched for any signature.
thread_local void *t_androidContext = nullptr;

std::int32_t slotOffset() { return 0; } // no fixed slot; see the trampoline

bool cfgActive() { return false; }

[[noreturn]] void releasedThunkCalled() noexcept
{
    __builtin_trap(); // SIGILL (x86_64) / SIGTRAP (arm64), cannot return
}

#else // Linux

char *threadPointer()
{
    char *tp;
#if DFP_X64
    __asm__("mov %%fs:0, %0" : "=r"(tp)); // TCB self pointer == fs base
#else
    __asm__("mrs %0, tpidr_el0" : "=r"(tp));
#endif
    return tp;
}

// Offset of t_context from the thread pointer (negative on x64, positive on
// ARM64); identical in every thread.
std::int32_t slotOffset()
{
    static const std::int32_t offset = [] {
        const std::ptrdiff_t diff = reinterpret_cast<char *>(&t_context) - threadPointer();
        if (diff < INT32_MIN || diff > INT32_MAX)
            throw std::runtime_error("DynamicFunctionPointer: thread_local not in static TLS");
        return static_cast<std::int32_t>(diff);
    }();
    return offset;
}

bool cfgActive() { return false; }

[[noreturn]] void releasedThunkCalled() noexcept
{
    __builtin_trap(); // SIGILL (x64) / SIGTRAP (ARM64), cannot return
}

#endif

// BTI guarded thunk pages (Linux ARM64 with a BTI capable CPU and kernel):
// an indirect branch into a thunk page must land on a BTI instruction, i.e.
// on a thunk entry; anything else raises SIGILL. Set by the first block.
std::atomic<bool> g_branchGuard{false};

// Executable memory. A block is reserved and committed read-write, the code
// half is made read/execute once, and a retired block keeps its address
// range reserved without memory and without access.
namespace os {

// Untagged, page-aligned memory for the Block management data.
#if DFP_WINDOWS
inline void *allocateMetadata(std::size_t size)
{
    return VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}
inline void freeMetadata(void *memory, std::size_t) { VirtualFree(memory, 0, MEM_RELEASE); }
#else
inline void *allocateMetadata(std::size_t size)
{
    void *memory = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    return memory == MAP_FAILED ? nullptr : memory;
}
inline void freeMetadata(void *memory, std::size_t size) { munmap(memory, size); }
#endif

#if DFP_WINDOWS
inline void *allocateRW(std::size_t size, bool cfg)
{
    // With CFG: allocate as executable without any valid call target, so the
    // CFG bitmap starts empty, then make it writable for the setup.
    void *memory = cfg ? VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE,
                                      PAGE_EXECUTE_READ | PAGE_TARGETS_INVALID)
                       : VirtualAlloc(nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!memory)
        return nullptr;
    DWORD oldProtect = 0;
    if (cfg && !VirtualProtect(memory, size, PAGE_READWRITE, &oldProtect)) {
        VirtualFree(memory, 0, MEM_RELEASE);
        return nullptr;
    }
    return memory;
}

inline bool protectRX(void *memory, std::size_t size, bool cfg)
{
    DWORD oldProtect = 0;
    return VirtualProtect(memory, size,
                          cfg ? PAGE_EXECUTE_READ | PAGE_TARGETS_NO_UPDATE : PAGE_EXECUTE_READ,
                          &oldProtect) != 0;
}

inline void flushCode(void *memory, std::size_t size)
{
    FlushInstructionCache(GetCurrentProcess(), memory, size);
}

inline void release(void *memory, std::size_t) { VirtualFree(memory, 0, MEM_RELEASE); }

inline void retire(void *memory, std::size_t size) { VirtualFree(memory, size, MEM_DECOMMIT); }

inline void beginCodeWrite() {}
inline void endCodeWrite() {}

#elif DFP_MACOS
// The block's first half is code, the second half data (see allocateBlock).
inline void *allocateRW(std::size_t size, bool)
{
    if (!useMapJit()) {
        void *memory = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        return memory == MAP_FAILED ? nullptr : memory;
    }
    // MAP_JIT cannot be placed with MAP_FIXED, so map the whole block as JIT
    // and replace the data half by a plain RW mapping (writable by every
    // thread regardless of the JIT write switch).
    static const char *const kNoJit =
        "DynamicFunctionPointer: the system refuses executable memory; with the hardened "
        "runtime the process needs the com.apple.security.cs.allow-jit entitlement";
#if DFP_ARM64
    if (!pthread_jit_write_protect_supported_np()) // would trap instead of failing
        throw std::runtime_error(kNoJit);
#endif
    void *memory = mmap(nullptr, size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if (memory == MAP_FAILED)
        throw std::runtime_error(kNoJit);
    char *data = static_cast<char *>(memory) + size / 2;
    if (mmap(data, size / 2, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0) != data) {
        munmap(memory, size);
        return nullptr;
    }
    return memory;
}

inline bool protectRX(void *memory, std::size_t size, bool)
{
    if (useMapJit())
        return true; // MAP_JIT: executable already, writable only while switched
    return mprotect(memory, size, PROT_READ | PROT_EXEC) == 0;
}

// Writing the code half of a MAP_JIT block (this thread only).
inline void beginCodeWrite()
{
#if DFP_ARM64
    if (useMapJit())
        pthread_jit_write_protect_np(0);
#endif
}

inline void endCodeWrite()
{
#if DFP_ARM64
    if (useMapJit())
        pthread_jit_write_protect_np(1);
#endif
}

inline void flushCode(void *memory, std::size_t size) { sys_icache_invalidate(memory, size); }

inline void release(void *memory, std::size_t size) { munmap(memory, size); }

inline void retire(void *memory, std::size_t size)
{
    mmap(memory, size, PROT_NONE, MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
}

inline std::size_t pageSize()
{
    static const std::size_t size = static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    return size;
}

#else
inline void *allocateRW(std::size_t size, bool)
{
    void *memory = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return memory == MAP_FAILED ? nullptr : memory;
}

inline void beginCodeWrite() {}
inline void endCodeWrite() {}

inline bool protectRX(void *memory, std::size_t size, bool)
{
#if DFP_ARM64 && defined(PROT_BTI) && defined(HWCAP2_BTI)
    // Guard the thunk pages with BTI if the CPU supports it: every thunk
    // starts with "bti jc", every other instruction is no valid target.
    if (getauxval(AT_HWCAP2) & HWCAP2_BTI) {
        if (mprotect(memory, size, PROT_READ | PROT_EXEC | PROT_BTI) == 0) {
            g_branchGuard.store(true);
            return true;
        }
    }
#endif
    return mprotect(memory, size, PROT_READ | PROT_EXEC) == 0;
}

inline void flushCode(void *memory, std::size_t size)
{
    __builtin___clear_cache(static_cast<char *>(memory), static_cast<char *>(memory) + size);
}

inline void release(void *memory, std::size_t size) { munmap(memory, size); }

// Replace the mapping by an inaccessible one without backing memory: the
// pages are dropped, the address range stays taken.
inline void retire(void *memory, std::size_t size)
{
    mmap(memory, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
}

inline std::size_t pageSize()
{
    static const std::size_t size = static_cast<std::size_t>(sysconf(_SC_PAGESIZE));
    return size;
}
#endif

} // namespace os

// Word of a {ref, tag} pair: 64-bit on 64-bit targets (16-byte CAS), 32-bit
// on 32-bit targets (8-byte CAS: cmpxchg8b on x86, LDREXD/STREXD on ARMv7).
#if DFP_32BIT
using Word = std::uint32_t;
static_assert(std::atomic<std::uint64_t>::is_always_lock_free, "8-byte atomics must be lock-free");
#else
using Word = long long;
#endif

// Compare-and-swap of the pair {lo, hi} (lo at the lower address). `expected`
// receives the current value on failure. Always one atomic access of both.
inline bool casPair(volatile Word *target, Word &expectedLo, Word &expectedHi, Word desiredLo,
                    Word desiredHi) noexcept
{
#if DFP_32BIT
    // Head is alignas(8); LDREXD/STREXD need that (i386 only aligns 64-bit
    // integers to 4 by default, hence the explicit type).
    typedef std::uint64_t Aligned64 __attribute__((aligned(8)));
    std::uint64_t expected = (std::uint64_t(expectedHi) << 32) | expectedLo;
    const std::uint64_t desired = (std::uint64_t(desiredHi) << 32) | desiredLo;
    const bool ok = __atomic_compare_exchange_n(reinterpret_cast<volatile Aligned64 *>(target), &expected,
                                                desired, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    expectedLo = static_cast<Word>(expected);
    expectedHi = static_cast<Word>(expected >> 32);
    return ok;
#elif defined(_MSC_VER)
    long long comparand[2] = {expectedLo, expectedHi};
    const bool ok = _InterlockedCompareExchange128(target, desiredHi, desiredLo, comparand) != 0;
    expectedLo = comparand[0];
    expectedHi = comparand[1];
    return ok;
#elif DFP_X64
    bool ok;
    __asm__ __volatile__("lock cmpxchg16b %1"
                         : "=@ccz"(ok), "+m"(*reinterpret_cast<volatile unsigned __int128 *>(target)),
                           "+a"(expectedLo), "+d"(expectedHi)
                         : "b"(desiredLo), "c"(desiredHi)
                         : "memory");
    return ok;
#else
    // LDAXP/STLXP loop (ARMv8.0, no LSE needed). On a mismatch the old value
    // is written back, which makes the read single-copy atomic as well.
    long long lo, hi, tlo, thi;
    unsigned status;
    __asm__ __volatile__("1: ldaxp  %[lo], %[hi], [%[p]]\n"
                         "   cmp    %[lo], %[elo]\n"
                         "   ccmp   %[hi], %[ehi], #0, eq\n"
                         "   csel   %[tlo], %[dlo], %[lo], eq\n"
                         "   csel   %[thi], %[dhi], %[hi], eq\n"
                         "   stlxp  %w[st], %[tlo], %[thi], [%[p]]\n"
                         "   cbnz   %w[st], 1b\n"
                         : [lo] "=&r"(lo), [hi] "=&r"(hi), [st] "=&r"(status),
                           [tlo] "=&r"(tlo), [thi] "=&r"(thi)
                         : [p] "r"(target), [elo] "r"(expectedLo), [ehi] "r"(expectedHi),
                           [dlo] "r"(desiredLo), [dhi] "r"(desiredHi)
                         : "cc", "memory");
    const bool ok = lo == expectedLo && hi == expectedHi;
    expectedLo = lo;
    expectedHi = hi;
    return ok;
#endif
}

class ThunkPool
{
public:
#if DFP_LINUX && DFP_ARM64
    static constexpr std::size_t kBlockSize = 0x20000; // halves fit 4/16/64 KiB pages
#else
    static constexpr std::size_t kBlockSize = 0x10000; // VirtualAlloc granularity
#endif
    static constexpr std::size_t kCodeSize = kBlockSize / 2;
    static constexpr std::size_t kSlotSize = 32; // 16-byte aligned for CFG
    static constexpr std::size_t kSlotsPerBlock = kCodeSize / kSlotSize;
#if DFP_ANDROID
    static constexpr std::size_t kThunkSize = 32; // code + trampoline address
#elif DFP_ARM64 && DFP_WINDOWS
    static constexpr std::size_t kThunkSize = 20; // 5 instructions
#elif DFP_ARM64 && DFP_MACOS
    static constexpr std::size_t kThunkSize = 28; // 7 instructions
#elif DFP_ARM64
    static constexpr std::size_t kThunkSize = 24; // 6 instructions
#else
    static constexpr std::size_t kThunkSize = 22;
#endif
    static_assert(kThunkSize <= kSlotSize, "thunk does not fit into its slot");
    // A released slot is handed out again only after at least this many
    // newer releases; until then fresh slots (or new blocks) are used.
    static constexpr std::size_t kReuseDelay = DFP_REUSE_DELAY;
    static_assert(kReuseDelay >= 1, "DFP_REUSE_DELAY must be at least 1");

    // {ref, tag}, updated with a 16-byte CAS on 64-bit targets (x64:
    // cmpxchg16b, which every x64 CPU running Windows 8.1+ or a current Linux
    // distribution has; ARM64: LDAXP/STLXP) and an 8-byte CAS on 32-bit
    // targets. Used for the release stacks (tag = ABA counter or count) and
    // for the per-signature lists (tag = generation of the node the link
    // points to).
    struct alignas(2 * sizeof(Word)) Head
    {
        Word ref;
        Word tag;
    };

    // Head of the list of live thunks of one signature; one static instance
    // per signature. Its address also identifies the signature.
    using ListHead = volatile Head;

    struct Stats
    {
        std::size_t blocks = 0;     // blocks currently allocated from the OS
        std::size_t thunksInUse = 0;
        std::size_t freshSlots = 0; // never handed out yet
        std::size_t freedSlots = 0; // released, waiting for reuse
        std::size_t retiredBlocks = 0; // decommitted, address range kept reserved
    };

    static ThunkPool &instance()
    {
        // Intentionally never destroyed, like the registries: thunks of global
        // objects may be released after static destruction started.
        static ThunkPool *pool = [] {
            auto *p = new ThunkPool;
#if DFP_LINUX
            // Registered for this library; glibc removes it again at dlclose.
            pthread_atfork(nullptr, nullptr, [] { instance().resetReadersAfterFork(); });
#elif DFP_MACOS
            // macOS never removes atfork handlers, so a later fork() after an
            // unload would jump into unmapped code: pin the library first
            // (it stays loaded for the rest of the process).
            pinThisLibrary();
            pthread_atfork(nullptr, nullptr, [] { instance().resetReadersAfterFork(); });
#endif
            return p;
        }();
        return *pool;
    }

    // Lock-free: only atomic operations on the pool's own state. The OS calls
    // behind a new block (VirtualAlloc/VirtualProtect), CFG registration
    // (SetProcessValidCallTargets) and retiring (VirtualFree) are system
    // calls with their own kernel-side synchronisation.
    //
    // The new thunk is pushed onto `list`, the list of its signature.
    void *acquire(ThunkContext *context, std::uintptr_t target, ListHead *list)
    {
        Block *block = nullptr;
        std::uint32_t index = 0;
        bool found = false;

        // 1. A released slot whose reuse delay has passed.
        while (!found) {
            const std::uint64_t ref = popReady();
            if (!ref)
                break;
            m_queued.fetch_sub(1, std::memory_order_relaxed);
            block = blockOf(ref);
            index = indexOf(ref);
            found = tryUse(block); // false: block was retired, drop the slot
        }

        // 2. A fresh slot of the current block, or a new block.
        while (!found) {
            Block *current = m_current.load(std::memory_order_acquire);
            if (current) {
                const std::uint32_t next = current->nextUnused.fetch_add(1);
                if (next < kSlotsPerBlock) {
                    block = current;
                    index = next;
                    found = tryUse(block);
                    continue;
                }
            }
            if (Block *fresh = installBlock(current)) { // slot 0 is already ours
                block = fresh;
                index = 0;
                found = true;
            }
        }

        Data &data = dataOf(block, index);
        data.context.store(context, std::memory_order_relaxed);
        data.target.store(target, std::memory_order_relaxed);
        data.list.store(list, std::memory_order_relaxed);

        if (cfgActive() && !setCallTarget(block, index, true)) {
            clearData(data);
            recycle(block, index);
            throw std::runtime_error("DynamicFunctionPointer: SetProcessValidCallTargets failed");
        }

        // Publish for find(): live, newest-first sequence number, no readers.
        const std::uint64_t seq = m_sequence.fetch_add(1, std::memory_order_relaxed) & kSeqMask;
        block->links[index].store(kLive | (seq << kSeqShift), std::memory_order_release);

        // Push onto the signature list. The generation was bumped when the
        // slot was last recycled, so links to an older incarnation are stale.
        const std::uint64_t ref = makeRef(block, index);
        const Word generation = static_cast<Word>(block->generation[index].load());
        Head head = load(*list);
        for (;;) {
            store(block->sigNext[index], head); // unmarked
            if (cas(*list, head, Head{static_cast<Word>(ref), generation}))
                break;
        }
        return block->base + index * kSlotSize;
    }

    // Releases a thunk together with its context. The thunk is disarmed at
    // once (calls go to the trap) and removed from its signature list (cost:
    // the position in that list). The context is destroyed with `destroy`
    // by this thread, before release() returns - so the code of the
    // releasing module is never run after the call. If a find() on another
    // thread is just comparing this very context, release() waits until that
    // comparison is finished. If this thread itself is comparing it (i.e.
    // operator== releases the instance it is looking at), the destruction
    // happens when that comparison returns. The slot is recycled when the
    // context is destroyed and the thunk is unlinked.
    void release(void *code, ThunkContext *context, void (*destroy)(ThunkContext *) noexcept) noexcept
    {
        if (!code)
            return;
        auto *bytes = static_cast<unsigned char *>(code);
        Data &data = *reinterpret_cast<Data *>(bytes + kCodeSize);
        Block *block = data.owner;
        const auto index = static_cast<std::uint32_t>((bytes - block->base) / kSlotSize);

        if (cfgActive())
            setCallTarget(block, index, false);
        data.target.store(trapAddress());
        if (context)
            context->destroy = destroy; // the releasing module's destructor

        // Withdraw from find(): no new readers from now on.
        std::atomic<std::uint64_t> &word = block->links[index];
        std::uint64_t value = word.load();
        while (!word.compare_exchange_weak(value, value & ~kLive)) {
        }

        // Logically delete (mark the own next link), then unlink physically.
        volatile Head &next = block->sigNext[index];
        Head n = load(next);
        while (!cas(next, n, Head{n.ref | kMarked, n.tag})) {
        }
        unlink(*data.list.load(), makeRef(block, index));

        if ((value & kReaderMask) == 0) {
            destroyContext(context);
            markDone(block, index, kCallableDone);
        } else if (ActiveRead *own = outermostReadOnThisThread(block, index)) {
            own->destroyWhenDone = true; // operator== releases its own subject
        } else {
            while (word.load() & kReaderMask) // a comparison on another thread
                std::this_thread::yield();
            destroyContext(context);
            markDone(block, index, kCallableDone);
        }
        markDone(block, index, kUnlinked);
    }

    // Lock-free search through the list of one signature for a living thunk
    // whose context has the given type key and satisfies match(object, key).
    // Only contexts of exactly that type are passed to `match` (the type key
    // is compared here, no code of the module that created a context runs),
    // so contexts of other or even unloaded modules are skipped safely.
    // `match` runs while the context is protected against being destroyed;
    // it may itself create, find or release thunks. Returns the newest
    // matching thunk or nullptr. Cost: the length of that list only.
    template<typename Match>
    void *find(ListHead *list, const void *type, Match &&match)
    {
        void *best = nullptr;
        std::uint64_t bestSeq = 0;
    restart:
        Head cur = load(*list);
        while (cur.ref) {
            const auto ref = static_cast<std::uint64_t>(cur.ref);
            Block *b = blockOf(ref);
            const std::uint32_t i = indexOf(ref);

            // Enter as reader while this very incarnation is live. Reading
            // the word, then the generation, then a successful CAS on the
            // unchanged word proves both belong to the same registration
            // (the generation only changes after the registration ended).
            std::atomic<std::uint64_t> &word = b->links[i];
            std::uint64_t value = word.load(std::memory_order_acquire);
            bool entered = false;
            while ((value & kLive) && (value & kReaderMask) != kReaderMask) {
                if (static_cast<Word>(b->generation[i].load()) != cur.tag)
                    break;
                if (word.compare_exchange_weak(value, value + 1)) {
                    entered = true;
                    break;
                }
            }
            if (entered) {
                // Entered: the slot cannot be recycled, so its block cannot
                // be retired, and its data stays readable.
                auto *context = static_cast<ThunkContext *>(dataOf(b, i).context.load());
                struct Leave
                {
                    ThunkPool *pool;
                    ActiveRead read;
                    ThunkContext *context;
                    ~Leave() { pool->leave(read, context); }
                } leave{this, ActiveRead{b, i, false, t_activeReads}, context};
                t_activeReads = &leave.read;

                const std::uint64_t seq = (value >> kSeqShift) & kSeqMask;
                if (seq > bestSeq && context && context->type == type && match(context->object)) {
                    best = b->base + i * kSlotSize;
                    bestSeq = seq;
                }
            }

            // Next node; restart if this node was recycled meanwhile (its
            // link may then lead into another list).
            const Head n = load(b->sigNext[i]);
            if (static_cast<Word>(b->generation[i].load()) != cur.tag)
                goto restart;
            cur = Head{n.ref & ~kMarked, n.tag};
        }
        return best;
    }

    // In the child after fork(): only the forking thread exists. Reads that
    // vanished threads held (find() comparisons in progress at the moment of
    // the fork) would never be given back, and destroying those instances
    // would wait forever. Set every reader count to the number of comparisons
    // the forking thread itself has open on that slot. Operations other
    // threads were in the middle of are otherwise harmless in the child: at
    // worst a slot or an instance is leaked there.
    void resetReadersAfterFork() noexcept
    {
        for (Block *b = m_allBlocks.load(); b; b = b->nextBlock) {
            if (b->state.load() & kRetired)
                continue;
            const std::uint32_t used = std::min<std::uint32_t>(b->nextUnused.load(),
                                                               static_cast<std::uint32_t>(kSlotsPerBlock));
            for (std::uint32_t i = 0; i < used; ++i) {
                if (!dataOf(b, i).context.load()) // word is a release link, not a registration
                    continue;
                std::uint64_t own = 0;
                for (ActiveRead *r = t_activeReads; r; r = r->next)
                    if (r->block == b && r->index == i)
                        ++own;
                std::atomic<std::uint64_t> &word = b->links[i];
                word.store((word.load() & ~kReaderMask) | own);
            }
        }
    }

    // Called when the library is unloaded. If no thunk is handed out (and no
    // find() is running), gives every block back to the OS - including the
    // address ranges of retired blocks, whose "never reused" guarantee ends
    // with the library - and returns true. Otherwise keeps everything: some
    // module leaked thunks, and they stay mapped.
    bool shutdownIfUnused() noexcept
    {
        for (Block *b = m_allBlocks.load(); b; b = b->nextBlock) {
            const std::uint32_t state = b->state.load();
            if (!(state & kRetired) && state != 0)
                return false;
        }
        Block *b = m_allBlocks.exchange(nullptr);
        m_current.store(nullptr);
        m_pending.ref = 0;
        m_pending.tag = 0;
        m_ready.ref = 0;
        m_ready.tag = 0;
        m_waiting.store(0);
        m_emptyBlocks.store(0);
        m_queued.store(0);
        while (b) {
            Block *next = b->nextBlock;
            os::release(b->base, kBlockSize);
            deleteBlock(b);
            b = next;
        }
        return true;
    }

    // Snapshot; exact only while no other thread acquires or releases.
    Stats stats() const
    {
        Stats s;
        for (Block *b = m_allBlocks.load(std::memory_order_acquire); b; b = b->nextBlock) {
            const std::uint32_t state = b->state.load();
            if (state & kRetired)
                continue;
            ++s.blocks;
            s.thunksInUse += state;
            const std::uint32_t next = b->nextUnused.load();
            s.freshSlots += next < kSlotsPerBlock ? kSlotsPerBlock - next : 0;
        }
        s.freedSlots = static_cast<std::size_t>(m_queued.load());
        s.retiredBlocks = m_retired.load();
        return s;
    }

    // True if `code` is a thunk of this pool that is currently handed out.
    // Test helper; must not race with the block being retired.
    bool isInUse(const void *code) const
    {
        const auto address = reinterpret_cast<std::uintptr_t>(code);
        for (Block *b = m_allBlocks.load(std::memory_order_acquire); b; b = b->nextBlock) {
            const auto base = reinterpret_cast<std::uintptr_t>(b->base);
            if (address < base || address >= base + kCodeSize)
                continue;
            if (b->state.load() & kRetired)
                return false;
            const auto index = static_cast<std::uint32_t>((address - base) / kSlotSize);
            return dataOf(b, index).context.load() != nullptr;
        }
        return false;
    }

    // Start of the block a thunk belongs to (test helper; the thunk must be
    // handed out). Blocks are page aligned, not necessarily kBlockSize aligned.
    static const void *blockBase(const void *code)
    {
        const auto *bytes = static_cast<const unsigned char *>(code);
        return reinterpret_cast<const Data *>(bytes + kCodeSize)->owner->base;
    }

    // QtJambi: the context a handed-out thunk was acquired with (QtJambi
    // releases thunks by their code address only).
    static ThunkContext *contextOf(const void *code)
    {
        const auto *bytes = static_cast<const unsigned char *>(code);
        return static_cast<ThunkContext *>(reinterpret_cast<const Data *>(bytes + kCodeSize)->context.load());
    }

private:
    struct Block;

    struct Data // per thunk, at code + kCodeSize; read by the thunk's loads
    {
        std::atomic<void *> context;        // offset 0
        std::atomic<std::uintptr_t> target; // offset sizeof(void *)
        Block *owner;                       // set once when the block is created
        std::atomic<ListHead *> list;  // signature list the thunk is in
#if DFP_32BIT
        void *padding[4];
#endif
    };
    static_assert(sizeof(Data) == kSlotSize, "data slot must mirror the code slot");
    static_assert(std::atomic<void *>::is_always_lock_free, "plain pointer-sized fields expected");

    // Per-slot word in Block::links. While the slot is released it is the
    // link of the release stacks (bits 57..63 are 0, see makeRef). While it
    // is handed out it is the registration:
    //   kLive | kUnlinked | kCallableDone | seq << 16 | reader count.
    // After a release the slot is recycled once both "done" bits are set.
    static constexpr std::uint64_t kLive = 1ull << 63;
    static constexpr std::uint64_t kUnlinked = 1ull << 62;
    static constexpr std::uint64_t kCallableDone = 1ull << 61;
    static constexpr unsigned kSeqShift = 16;
    static constexpr std::uint64_t kSeqMask = (1ull << 45) - 1;
    static constexpr std::uint64_t kReaderMask = 0xFFFF;
#if DFP_32BIT
    static constexpr Word kMarked = Word(1) << 10; // in Head::ref of sigNext (see makeRef)
#else
    static constexpr Word kMarked = Word(1) << 62; // in Head::ref of sigNext
#endif

    static void clearData(Data &data) noexcept
    {
        data.context.store(nullptr);
        data.target.store(trapAddress());
        data.list.store(nullptr);
    }

    // One of the two release steps is done; the second one recycles.
    void markDone(Block *block, std::uint32_t index, std::uint64_t bit) noexcept
    {
        const std::uint64_t other = bit == kUnlinked ? kCallableDone : kUnlinked;
        if (block->links[index].fetch_or(bit) & other) {
            clearData(dataOf(block, index));
            recycle(block, index);
        }
    }

    // A comparison find() is running on this thread (a stack, since
    // operator== may call find() again).
    struct ActiveRead
    {
        Block *block;
        std::uint32_t index;
        bool destroyWhenDone; // operator== released this very context
        ActiveRead *next;
    };
    static inline thread_local ActiveRead *t_activeReads = nullptr;

    static ActiveRead *outermostReadOnThisThread(const Block *block, std::uint32_t index) noexcept
    {
        ActiveRead *outermost = nullptr;
        for (ActiveRead *r = t_activeReads; r; r = r->next)
            if (r->block == block && r->index == index)
                outermost = r;
        return outermost;
    }

    static void destroyContext(ThunkContext *context) noexcept
    {
        if (context && context->destroy)
            context->destroy(context);
    }

    // End of a comparison. Normally only gives up the read; a release on
    // another thread waits for that. If operator== released the context it
    // was looking at, this (outermost) frame destroys it - after the other
    // threads' comparisons of it are finished.
    void leave(ActiveRead &read, ThunkContext *context) noexcept
    {
        t_activeReads = read.next;
        std::atomic<std::uint64_t> &word = read.block->links[read.index];
        if (read.destroyWhenDone) {
            while ((word.load() & kReaderMask) > 1)
                std::this_thread::yield();
            word.fetch_sub(1);
            destroyContext(context);
            markDone(read.block, read.index, kCallableDone);
        } else {
            word.fetch_sub(1);
        }
    }

    // Harris-style physical removal of the marked node `target`: walks the
    // list from the head and unlinks every marked node it meets. Returns
    // when `target` is unlinked (by us or a helping thread). Since `target`
    // is not recycled before this returns, it can never be linked again.
    void unlink(ListHead &list, std::uint64_t target) noexcept
    {
        for (;;) {
            volatile Head *predNext = &list;
            Head cur = load(*predNext);
            bool restart = false;
            while (cur.ref) {
                const auto ref = static_cast<std::uint64_t>(cur.ref);
                Block *b = blockOf(ref);
                const std::uint32_t i = indexOf(ref);
                const Head n = load(b->sigNext[i]);
                if (static_cast<Word>(b->generation[i].load()) != cur.tag) {
                    restart = true; // reached via a stale link
                    break;
                }
                if (n.ref & kMarked) {
                    const Head successor{n.ref & ~kMarked, n.tag};
                    Head expected = cur;
                    if (!cas(*predNext, expected, successor)) {
                        restart = true; // pred changed or got marked itself
                        break;
                    }
                    if (ref == target)
                        return;
                    cur = successor; // pred stays the same
                    continue;
                }
                predNext = &b->sigNext[i];
                cur = n;
            }
            if (!restart)
                return; // complete pass without meeting target: already unlinked
        }
    }

    static constexpr std::uint32_t kRetired = 0x80000000u; // in Block::state
    static constexpr unsigned kSlotBits = kSlotsPerBlock == 2048 ? 11 : 10;
    static_assert((std::size_t(1) << kSlotBits) == kSlotsPerBlock, "slot index bits");
#if DFP_32BIT
    // 32-bit refs: the page-aligned Block address with the slot index in its
    // low bits (index < 1024 uses bits 0..9, bit 10 is kMarked, alignment of
    // at least 4 KiB keeps bits 0..11 free).
    static_assert(kSlotsPerBlock <= 1024, "32-bit refs keep the index in bits 0..9");
    static constexpr std::uintptr_t kRefLowMask = 0xFFF;
#else
    // Refs must leave bits 61..63 free (kMarked, kLive in the shared words).
    static constexpr unsigned kMaxPointerBits = 61 - kSlotBits;
#endif

    // Management data, kept for the whole process lifetime (also after the
    // block is retired), so lock-free readers can always follow the links.
    struct Block
    {
        unsigned char *base = nullptr;
        std::atomic<std::uint32_t> nextUnused{0}; // slots below were handed out
        std::atomic<std::uint32_t> state{0};      // slots in use | kRetired
        Block *nextBlock = nullptr;               // list of all blocks
        std::atomic<std::uint64_t> links[kSlotsPerBlock]; // release links / registration
        volatile Head sigNext[kSlotsPerBlock];  // signature list: next node + its generation
        std::atomic<std::uint64_t> generation[kSlotsPerBlock]; // bumped on every recycle
    };

    // A slot reference: Block pointer and slot index in 64 bits; 0 = none.
    // User-mode pointers have 47 (x64, Windows ARM64) or 48 bits (Linux
    // ARM64); checked against kMaxPointerBits when a block is created.
#if DFP_32BIT
    static std::uint64_t makeRef(Block *block, std::uint32_t index)
    {
        return reinterpret_cast<std::uintptr_t>(block) | index;
    }
    static Block *blockOf(std::uint64_t ref)
    {
        return reinterpret_cast<Block *>(static_cast<std::uintptr_t>(ref) & ~kRefLowMask);
    }
#else
    static std::uint64_t makeRef(Block *block, std::uint32_t index)
    {
        return (reinterpret_cast<std::uint64_t>(block) << kSlotBits) | index;
    }
    static Block *blockOf(std::uint64_t ref) { return reinterpret_cast<Block *>(ref >> kSlotBits); }
#endif
    static std::uint32_t indexOf(std::uint64_t ref)
    {
        return static_cast<std::uint32_t>(ref & (kSlotsPerBlock - 1));
    }
    static std::atomic<std::uint64_t> &linkOf(std::uint64_t ref)
    {
        return blockOf(ref)->links[indexOf(ref)];
    }

    static Head load(volatile Head &head)
    {
        Head value{0, 0}; // CAS with {0,0} -> {0,0} is an atomic 16-byte read
        casPair(&head.ref, value.ref, value.tag, 0, 0);
        return value;
    }

    static bool cas(volatile Head &head, Head &expected, Head desired)
    {
        return casPair(&head.ref, expected.ref, expected.tag, desired.ref, desired.tag);
    }

    static void store(volatile Head &head, Head value)
    {
        Head current = load(head);
        while (!cas(head, current, value)) {
        }
    }

    // Release path. Slots are collected in batches of kReuseDelay: a batch
    // waits until the next batch is complete and only then becomes ready.
    // Every ready slot therefore has at least kReuseDelay newer releases.
    void recycle(Block *block, std::uint32_t index) noexcept
    {
        // New incarnation: links to the old one in signature lists are stale.
        block->generation[index].fetch_add(1);
        m_queued.fetch_add(1, std::memory_order_relaxed);
        const std::uint64_t ref = makeRef(block, index);

        Head head = load(m_pending);
        for (;;) {
            linkOf(ref).store(static_cast<std::uint64_t>(head.ref));
            if (cas(m_pending, head, Head{static_cast<Word>(ref), head.tag + 1}))
                break;
        }
        if (static_cast<std::size_t>(head.tag + 1) == kReuseDelay)
            sealBatch();

        releaseUse(block);
    }

    void sealBatch() noexcept
    {
        // Take the complete pending stack (later pushes included).
        Head head = load(m_pending);
        while (!cas(m_pending, head, Head{0, 0})) {
        }
        const std::uint64_t batch = static_cast<std::uint64_t>(head.ref);
        if (!batch)
            return;

        // The previous batch has now got >= kReuseDelay newer releases.
        const std::uint64_t previous = m_waiting.exchange(batch);
        if (!previous)
            return;
        std::uint64_t tail = previous; // exclusively ours now
        while (const std::uint64_t next = linkOf(tail).load())
            tail = next;

        Head ready = load(m_ready);
        for (;;) {
            linkOf(tail).store(static_cast<std::uint64_t>(ready.ref));
            if (cas(m_ready, ready, Head{static_cast<Word>(previous), ready.tag + 1}))
                break;
        }
    }

    std::uint64_t popReady() noexcept
    {
        Head head = load(m_ready);
        for (;;) {
            if (!head.ref)
                return 0;
            // The link may be stale if another thread popped meanwhile; the
            // tag makes the CAS fail then. Block management data is never
            // freed, so the read itself is always valid.
            const std::uint64_t next = linkOf(static_cast<std::uint64_t>(head.ref)).load();
            if (cas(m_ready, head, Head{static_cast<Word>(next), head.tag + 1}))
                return static_cast<std::uint64_t>(head.ref);
        }
    }

    // Counts a slot as used unless the block is retired.
    bool tryUse(Block *block) noexcept
    {
        std::uint32_t state = block->state.load();
        do {
            if (state & kRetired)
                return false;
        } while (!block->state.compare_exchange_weak(state, state + 1));
        if (state == 0)
            m_emptyBlocks.fetch_sub(1);
        return true;
    }

    void releaseUse(Block *block) noexcept
    {
        if (block->state.fetch_sub(1) != 1)
            return;
        // Block is empty now. Keep one empty block as a reserve and retire
        // the others. Only blocks without fresh slots are retired (the
        // current block may still hand out fresh slots); if this one has some
        // left, look for another empty block to retire instead.
        const long long empty = m_emptyBlocks.fetch_add(1) + 1;
        if (empty < 2)
            return;
        if (tryRetire(block))
            return;
        for (Block *b = m_allBlocks.load(std::memory_order_acquire); b; b = b->nextBlock) {
            if (b != block && tryRetire(b))
                return;
        }
    }

    bool tryRetire(Block *block) noexcept
    {
        if (block->nextUnused.load() < kSlotsPerBlock)
            return false;
        std::uint32_t expected = 0; // fails if in use, retired or taken meanwhile
        if (!block->state.compare_exchange_strong(expected, kRetired))
            return false;
        m_emptyBlocks.fetch_sub(1);
        retireBlock(block);
        return true;
    }

    // Creates a block and makes it the current one, with slot 0 already
    // taken by the caller. Returns nullptr if another thread installed a new
    // block first; that one is used instead.
    Block *installBlock(Block *expected)
    {
        Block *block = allocateBlock();
        block->state.store(1);
        block->nextUnused.store(1);
        if (!m_current.compare_exchange_strong(expected, block)) {
            os::release(block->base, kBlockSize); // never visible to anyone
            deleteBlock(block);
            return nullptr;
        }
        Block *first = m_allBlocks.load();
        do {
            block->nextBlock = first;
        } while (!m_allBlocks.compare_exchange_weak(first, block));
        return block;
    }

    ThunkPool() = default;

    // Block management data lives in memory of its own, not on the heap: its
    // address is packed into slot references, and heap pointers may carry a
    // tag in the top byte (Android arm64: Scudo / MTE tagged pointers).
    static Block *newBlock()
    {
        void *memory = os::allocateMetadata(sizeof(Block));
        if (!memory)
            throw std::bad_alloc();
        return new (memory) Block;
    }

    static void deleteBlock(Block *block) noexcept
    {
        block->~Block();
        os::freeMetadata(block, sizeof(Block));
    }

    struct BlockDeleter
    {
        void operator()(Block *block) const noexcept { deleteBlock(block); }
    };

    static std::uintptr_t trapAddress()
    {
        return reinterpret_cast<std::uintptr_t>(&releasedThunkCalled);
    }

    static Data &dataOf(const Block *block, std::size_t index)
    {
        return *reinterpret_cast<Data *>(block->base + kCodeSize + index * kSlotSize);
    }

    static bool setCallTarget(const Block *block, std::size_t index, bool valid) noexcept
    {
#if DFP_WINDOWS
        CFG_CALL_TARGET_INFO entry{};
        entry.Offset = index * kSlotSize;
        entry.Flags = valid ? CFG_CALL_TARGET_VALID : 0;
        return SetProcessValidCallTargets(GetCurrentProcess(), block->base, kCodeSize, 1, &entry);
#else
        (void)block;
        (void)index;
        (void)valid;
        return true; // no CFG; never called since cfgActive() is false
#endif
    }

    // Machine code of one slot; context is read from slot + kCodeSize,
    // the target from slot + kCodeSize + 8. `tlsOffset` is the offset of the
    // context slot from the TEB / thread pointer.
    //
    // 32-bit targets have no pc-relative load that reaches the data half (x86
    // none at all, A32 only +-4 KiB): their thunks carry the absolute address
    // of their data slot (`slotData`) and differ per slot; the others ignore
    // `slotCode` / `slotData`.
#if DFP_32BIT
    static constexpr bool kPerSlotCode = true;
#else
    static constexpr bool kPerSlotCode = false;
#endif

    static void buildThunk(unsigned char (&code)[kSlotSize], std::int32_t tlsOffset,
                           std::uintptr_t slotCode, std::uintptr_t slotData)
    {
        (void)slotCode;
        (void)slotData;
#if DFP_ANDROID && DFP_X86
        // mov ecx, [data]; mov edx, [data + 4]; jmp [slot + 24] (trampoline)
        (void)tlsOffset;
        const auto ctx = static_cast<std::uint32_t>(slotData);
        const auto tgt = static_cast<std::uint32_t>(slotData + 4);
        const auto lit = static_cast<std::uint32_t>(slotCode + 24);
        const auto trampoline = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&dfp_android_trampoline));
        const unsigned char bytes[24] = {
            0x8B, 0x0D, 0, 0, 0, 0, // mov ecx, dword ptr [abs32]   (context)
            0x8B, 0x15, 0, 0, 0, 0, // mov edx, dword ptr [abs32]   (invoke)
            0xFF, 0x25, 0, 0, 0, 0, // jmp dword ptr [abs32]        (trampoline)
            0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC};
        std::memcpy(code, bytes, sizeof(bytes));
        std::memcpy(code + 2, &ctx, 4);
        std::memcpy(code + 8, &tgt, 4);
        std::memcpy(code + 14, &lit, 4);
        std::memcpy(code + 24, &trampoline, 4);
        std::memset(code + 28, 0xCC, 4);
#elif DFP_ANDROID && DFP_ARM32
        // A32. ip is the only free scratch register, so invoke() travels to the
        // trampoline on the stack (it pops it again before branching).
        (void)tlsOffset;
        const auto data = static_cast<std::uint32_t>(slotData);
        const auto trampoline = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&dfp_android_trampoline));
        const std::uint32_t words[kSlotSize / 4] = {
            0xE59FC010u, // +0  ldr ip, [pc, #16]   -> +24: &data
            0xE59CC004u, // +4  ldr ip, [ip, #4]    invoke()
            0xE52DC004u, // +8  push {ip}           (str ip, [sp, #-4]!)
            0xE59FC004u, // +12 ldr ip, [pc, #4]    -> +24: &data
            0xE59CC000u, // +16 ldr ip, [ip]        context
            0xE59FF000u, // +20 ldr pc, [pc, #0]    -> +28: trampoline (Thumb, interworking)
            data, trampoline};
        std::memcpy(code, words, sizeof(words));
#elif DFP_ANDROID
        // Context and invoke() into the scratch registers, then on to the
        // trampoline, whose address is stored in the slot itself (+24).
        (void)tlsOffset;
        const std::uint64_t trampoline = reinterpret_cast<std::uint64_t>(&dfp_android_trampoline);
#if DFP_ARM64
        const std::uint32_t words[6] = {
            arm64::btiJc(),
            arm64::ldrLiteral(16, static_cast<std::int32_t>(kCodeSize - 4)), // at +4  -> +kCodeSize
            arm64::ldrLiteral(17, static_cast<std::int32_t>(kCodeSize)),     // at +8  -> +kCodeSize+8
            arm64::ldrLiteral(9, 12),                                        // at +12 -> +24 (trampoline)
            arm64::br(9),
            arm64::brk(0)};
        std::memcpy(code, words, sizeof(words));
#else
        const std::int32_t contextDisp = static_cast<std::int32_t>(kCodeSize - 7);
        const std::int32_t targetDisp = static_cast<std::int32_t>(kCodeSize + 8 - 14);
        const std::int32_t trampolineDisp = 24 - 20;
        const unsigned char bytes[24] = {
            0x4C, 0x8B, 0x15, 0, 0, 0, 0, // mov r10, [rip + disp32]   (context)
            0x4C, 0x8B, 0x1D, 0, 0, 0, 0, // mov r11, [rip + disp32]   (invoke)
            0xFF, 0x25, 0, 0, 0, 0,       // jmp qword ptr [rip + disp32] (trampoline)
            0xCC, 0xCC, 0xCC, 0xCC};      // int3 padding
        std::memcpy(code, bytes, sizeof(bytes));
        std::memcpy(code + 3, &contextDisp, sizeof(contextDisp));
        std::memcpy(code + 10, &targetDisp, sizeof(targetDisp));
        std::memcpy(code + 16, &trampolineDisp, sizeof(trampolineDisp));
#endif
        std::memcpy(code + 24, &trampoline, sizeof(trampoline));
#elif DFP_ARM64
        // STR immediate: unsigned, 8-byte aligned, < 32 KiB.
        if (tlsOffset < 0 || tlsOffset % 8 != 0 || tlsOffset >= 0x8000)
            throw std::runtime_error("DynamicFunctionPointer: TLS slot out of STR range");
        const auto offset = static_cast<std::uint32_t>(tlsOffset);
#if DFP_WINDOWS
        const std::uint32_t words[kSlotSize / 4] = {
            arm64::btiJc(),
            arm64::ldrLiteral(16, static_cast<std::int32_t>(kCodeSize - 4)),  // at +4  -> +kCodeSize
            arm64::strUnsignedOffset(16, 18, offset),                         // x18 = TEB
            arm64::ldrLiteral(17, static_cast<std::int32_t>(kCodeSize - 4)),  // at +12 -> +kCodeSize+8
            arm64::br(17),
            arm64::brk(0), arm64::brk(0), arm64::brk(0) // padding
        };
#elif DFP_MACOS
        const std::uint32_t words[kSlotSize / 4] = {
            arm64::btiJc(),
            arm64::ldrLiteral(16, static_cast<std::int32_t>(kCodeSize - 4)),  // at +4  -> +kCodeSize
            arm64::mrsTpidrroEl0(17),                                         // pthread TSD base
            arm64::andNot7(17, 17),                                           // (low bits not part of it)
            arm64::strUnsignedOffset(16, 17, offset),
            arm64::ldrLiteral(17, static_cast<std::int32_t>(kCodeSize - 12)), // at +20 -> +kCodeSize+8
            arm64::br(17),
            arm64::brk(0) // padding
        };
#else
        const std::uint32_t words[kSlotSize / 4] = {
            arm64::btiJc(),
            arm64::ldrLiteral(16, static_cast<std::int32_t>(kCodeSize - 4)),  // at +4  -> +kCodeSize
            arm64::mrsTpidrEl0(17),                                           // thread pointer
            arm64::strUnsignedOffset(16, 17, offset),
            arm64::ldrLiteral(17, static_cast<std::int32_t>(kCodeSize - 8)),  // at +16 -> +kCodeSize+8
            arm64::br(17),
            arm64::brk(0), arm64::brk(0) // padding
        };
#endif
        static_assert(sizeof(words) == kSlotSize, "one slot of instructions");
        std::memcpy(code, words, sizeof(words));
#else
        const std::int32_t contextDisp = static_cast<std::int32_t>(kCodeSize - 7);
        const std::int32_t targetDisp = static_cast<std::int32_t>(kCodeSize + 8 - kThunkSize);
#if DFP_WINDOWS
        const unsigned char segment = 0x65; // gs: TEB
#elif DFP_MACOS
        const unsigned char segment = 0x65; // gs: pthread TSD base
#else
        const unsigned char segment = 0x64; // fs: thread pointer
#endif
        const unsigned char bytes[kThunkSize] = {
            0x48, 0x8B, 0x05, 0, 0, 0, 0,                // mov rax, [rip + disp32]   (context)
            segment, 0x48, 0x89, 0x04, 0x25, 0, 0, 0, 0, // mov qword ptr gs/fs:[disp32], rax
            0xFF, 0x25, 0, 0, 0, 0                       // jmp qword ptr [rip + disp32] (target)
        };
        std::memcpy(code, bytes, sizeof(bytes));
        std::memset(code + kThunkSize, 0xCC, kSlotSize - kThunkSize); // int3 padding
        std::memcpy(code + 3, &contextDisp, sizeof(contextDisp));
        std::memcpy(code + 12, &tlsOffset, sizeof(tlsOffset));
        std::memcpy(code + 18, &targetDisp, sizeof(targetDisp));
#endif
    }

    static Block *allocateBlock()
    {
        const std::int32_t tlsOffset = slotOffset();
        const bool cfg = cfgActive();
#if DFP_POSIX
        if (kCodeSize % os::pageSize() != 0)
            throw std::runtime_error("DynamicFunctionPointer: page size larger than half a block");
#endif

        std::unique_ptr<Block, BlockDeleter> block(newBlock()); // untagged, see newBlock()
#if DFP_32BIT
        if (reinterpret_cast<std::uintptr_t>(block.get()) & kRefLowMask)
            throw std::runtime_error("DynamicFunctionPointer: metadata not page aligned");
#else
        if (reinterpret_cast<std::uint64_t>(block.get()) >> kMaxPointerBits)
            throw std::runtime_error("DynamicFunctionPointer: unexpected metadata address");
#endif

        auto *memory = static_cast<unsigned char *>(os::allocateRW(kBlockSize, cfg));
        if (!memory)
            throw std::bad_alloc();
        block->base = memory;

        auto fail = [memory](const char *what) {
            os::release(memory, kBlockSize);
            throw std::runtime_error(what);
        };

        // On 64-bit targets all thunks are identical: context and target are
        // always found at the same distance behind the instruction that reads
        // them. 32-bit thunks carry their data slot's address (kPerSlotCode).
        auto slotCode = [memory](std::size_t i) { return reinterpret_cast<std::uintptr_t>(memory + i * kSlotSize); };
        auto slotData = [memory](std::size_t i) {
            return reinterpret_cast<std::uintptr_t>(memory + kCodeSize + i * kSlotSize);
        };
        unsigned char code[kSlotSize];
        try {
            buildThunk(code, tlsOffset, slotCode(0), slotData(0));
        } catch (const std::exception &e) {
            fail(e.what());
        }

        os::beginCodeWrite(); // macOS MAP_JIT: code half writable for this thread
        for (std::size_t i = 0; i < kSlotsPerBlock; ++i) {
            if (kPerSlotCode && i > 0)
                buildThunk(code, tlsOffset, slotCode(i), slotData(i));
            std::memcpy(memory + i * kSlotSize, code, sizeof(code));
        }
        os::endCodeWrite();

        for (std::size_t i = 0; i < kSlotsPerBlock; ++i) {
            Data &data = dataOf(block.get(), i);
            new (&data) Data; // atomics need a constructed object
            clearData(data);
            data.owner = block.get();
            block->links[i].store(0, std::memory_order_relaxed);
            block->sigNext[i].ref = 0; // not visible to anyone yet
            block->sigNext[i].tag = 0;
            block->generation[i].store(0, std::memory_order_relaxed);
        }

        // The code half becomes executable for good; the data half stays RW.
        if (!os::protectRX(memory, kCodeSize, cfg))
            fail("DynamicFunctionPointer: making the thunk code executable failed");

        os::flushCode(memory, kCodeSize);
        return block.release();
    }

    // Gives the memory of an empty block back but keeps its address range
    // reserved for the rest of the process. Nothing - neither this pool nor
    // any other allocator in the process - can ever map memory there again,
    // so a dangling pointer into the block always faults (Windows 0xC0000005,
    // with CFG already the guard check 0xC0000409; Linux SIGSEGV) and can
    // never reach a new thunk or other code. Costs the block's address space
    // and the Block management data per retired block. Slots of the block
    // still sitting in the release lists are dropped when popped.
    void retireBlock(Block *block) noexcept
    {
        os::retire(block->base, kBlockSize);
        m_retired.fetch_add(1);
    }

    volatile Head m_pending{0, 0}; // released, current batch (stack, tag = count)
    volatile Head m_ready{0, 0};   // reusable slots (stack, tag = ABA counter)
    std::atomic<std::uint64_t> m_waiting{0}; // last complete batch, not yet ready
    std::atomic<Block *> m_current{nullptr}; // block that hands out fresh slots
    std::atomic<Block *> m_allBlocks{nullptr}; // every installed block, never shrinks
    std::atomic<long long> m_emptyBlocks{0};
    std::atomic<long long> m_queued{0};
    std::atomic<std::size_t> m_retired{0};
    std::atomic<std::uint64_t> m_sequence{1}; // registration order for find()
};

} // namespace

// ---------------------------------------------------------------------------
// Exported API (see DynamicFunctionPointer.h)
// ---------------------------------------------------------------------------

#if DFP_ANDROID
void *androidTakeContext() noexcept
{
    return t_androidContext;
}
#elif DFP_LINUX
__thread void *t_context __attribute__((tls_model("initial-exec"))) = nullptr;
#endif

// One list per signature for the whole process, shared by all modules (the
// templates are instantiated in every module that uses a signature, so the
// list cannot be a static of the template). Keyed by the signature's name.
struct SignatureList
{
    volatile ThunkPool::Head head{0, 0};
    std::unique_ptr<char[]> key;
    SignatureList *next = nullptr;
};

namespace {
std::atomic<SignatureList *> g_signatures{nullptr}; // insert-only, freed at unload

// Type keys of stored callables, see internType().
struct InternedType
{
    std::unique_ptr<char[]> name;
    InternedType *next = nullptr;
};
std::atomic<InternedType *> g_types{nullptr}; // insert-only, freed at unload

// The library is being unloaded (FreeLibrary / dlclose, or the process ends
// on Linux): free everything, unless thunks are still handed out. (Unused in
// a static Windows build, which is never unloaded.)
[[maybe_unused]] void onLibraryUnload() noexcept
{
    if (!ThunkPool::instance().shutdownIfUnused())
        return;
    SignatureList *s = g_signatures.exchange(nullptr);
    while (s) {
        SignatureList *next = s->next;
        delete s;
        s = next;
    }
    InternedType *t = g_types.exchange(nullptr);
    while (t) {
        InternedType *next = t->next;
        delete t;
        t = next;
    }
#if DFP_WINDOWS
    if (g_tlsSlotAllocated.exchange(false))
        TlsFree(tlsSlot());
#endif
}
} // namespace

SignatureList *signatureList(const char *key)
{
    // Lock-free insert-only list; each module looks a signature up once.
    SignatureList *first = g_signatures.load(std::memory_order_acquire);
    std::unique_ptr<SignatureList> fresh;
    for (;;) {
        for (SignatureList *s = first; s; s = s->next) {
            if (std::strcmp(s->key.get(), key) == 0)
                return s;
        }
        if (!fresh) {
            fresh = std::make_unique<SignatureList>();
            const std::size_t length = std::strlen(key) + 1;
            fresh->key.reset(new char[length]);
            std::memcpy(fresh->key.get(), key, length);
        }
        fresh->next = first;
        if (g_signatures.compare_exchange_weak(first, fresh.get(), std::memory_order_acq_rel,
                                               std::memory_order_acquire))
            return fresh.release();
        // Another thread inserted meanwhile; `first` is updated, scan again.
    }
}

const void *internType(const char *name)
{
    // Same lock-free insert-only scheme as the signature lists.
    InternedType *first = g_types.load(std::memory_order_acquire);
    std::unique_ptr<InternedType> fresh;
    for (;;) {
        for (InternedType *t = first; t; t = t->next) {
            if (std::strcmp(t->name.get(), name) == 0)
                return t;
        }
        if (!fresh) {
            fresh = std::make_unique<InternedType>();
            const std::size_t length = std::strlen(name) + 1;
            fresh->name.reset(new char[length]);
            std::memcpy(fresh->name.get(), name, length);
        }
        fresh->next = first;
        if (g_types.compare_exchange_weak(first, fresh.get(), std::memory_order_acq_rel,
                                          std::memory_order_acquire))
            return fresh.release();
    }
}

void *acquireThunk(ThunkContext *context, void (*invoke)(), SignatureList *list)
{
    return ThunkPool::instance().acquire(context, reinterpret_cast<std::uintptr_t>(invoke),
                                         &list->head);
}

void releaseThunk(void *code, ThunkContext *context, void (*destroy)(ThunkContext *) noexcept) noexcept
{
    ThunkPool::instance().release(code, context, destroy);
}

void *findThunk(SignatureList *list, const void *type, bool (*match)(const void *object, const void *key),
                const void *key)
{
    return ThunkPool::instance().find(&list->head, type,
                                      [match, key](const void *object) { return match(object, key); });
}

std::int32_t contextSlotOffset()
{
    return slotOffset();
}

#if DFP_MACOS
pthread_key_t contextTlsKey()
{
    return contextKey();
}
#endif

bool cfgEnabled()
{
    return cfgActive();
}

bool branchGuardEnabled()
{
    return g_branchGuard.load();
}

PoolLayout poolLayout()
{
    PoolLayout layout;
    layout.blockSize = ThunkPool::kBlockSize;
    layout.codeSize = ThunkPool::kCodeSize;
    layout.slotSize = ThunkPool::kSlotSize;
    layout.slotsPerBlock = ThunkPool::kSlotsPerBlock;
    layout.reuseDelay = ThunkPool::kReuseDelay;
    return layout;
}

PoolStats poolStats()
{
    const ThunkPool::Stats s = ThunkPool::instance().stats();
    PoolStats stats;
    stats.blocks = s.blocks;
    stats.thunksInUse = s.thunksInUse;
    stats.freshSlots = s.freshSlots;
    stats.freedSlots = s.freedSlots;
    stats.retiredBlocks = s.retiredBlocks;
    return stats;
}

bool isThunkInUse(const void *code)
{
    return ThunkPool::instance().isInUse(code);
}

const void *thunkBlockBase(const void *code)
{
    return ThunkPool::blockBase(code);
}

} // namespace dfp_detail

#if DFP_ANDROID
extern "C" void dfp_android_set_context(void *context) noexcept
{
    dfp_detail::t_androidContext = context;
}
#endif

// --- unload hooks -------------------------------------------------------------

#if DFP_WINDOWS && !defined(DFP_STATIC)
// Only on FreeLibrary (reserved == nullptr), not at process exit, where
// other DLLs' static destructors may still release thunks afterwards.
extern "C" BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_DETACH && reserved == nullptr)
        dfp_detail::onLibraryUnload();
    return TRUE;
}
#elif DFP_POSIX
// Runs at dlclose and at exit, after the destructors of all modules that
// depend on the library (and, in a static build, after the C++ static
// destructors of the executable).
__attribute__((destructor)) static void dfpOnUnload()
{
    dfp_detail::onLibraryUnload();
}
#endif

// ---------------------------------------------------------------------------
// QtJambi interface (thunkpool_p.h)
// ---------------------------------------------------------------------------

#include <QtCore/qlogging.h>

namespace QtJambiThunks {

namespace {

// The context of every thunk: the pointer handed to acquire() (or the thunk's
// own address for acquireSelf()), returned by currentContext().
struct Holder : dfp_detail::ThunkContext
{
    void *user = nullptr;
};

void destroyHolder(dfp_detail::ThunkContext *context) noexcept
{
    delete static_cast<Holder *>(context);
}

// Set by the first successful acquire(); before that no address can be a thunk
// and isThunk() does not need to create the pool.
std::atomic<bool> g_used{false};

// The pool unlinks a released thunk from its list at the cost of its position
// in that list, so the thunks are spread over several lists.
constexpr unsigned kListCount = 64;

dfp_detail::SignatureList *listFor(const void *holder)
{
    static dfp_detail::SignatureList *const *const lists = [] {
        static dfp_detail::SignatureList *l[kListCount];
        for (unsigned i = 0; i < kListCount; ++i) {
            char key[32];
            std::snprintf(key, sizeof(key), "qtjambi.thunks.%u", i);
            l[i] = dfp_detail::signatureList(key);
        }
        return l;
    }();
    return lists[(reinterpret_cast<std::uintptr_t>(holder) >> 4) % kListCount];
}

void reportFailure(const char *what) noexcept
{
    static std::atomic<bool> reported{false};
    if (!reported.exchange(true))
        qWarning("QtJambi: unable to allocate executable memory: %s", what ? what : "unknown error");
}

void *acquireImpl(void *context, bool self, void (*entry)()) noexcept
{
    if (!entry)
        return nullptr;
    try {
        std::unique_ptr<Holder> holder(new Holder);
        holder->user = context;
        void *code = dfp_detail::acquireThunk(holder.get(), entry, listFor(holder.get()));
        if (self)
            holder->user = code; // nobody can call the thunk before it is returned
        holder.release();
        g_used.store(true, std::memory_order_release);
        return code;
    } catch (const std::exception &e) {
        reportFailure(e.what());
    } catch (...) {
        reportFailure(nullptr);
    }
    return nullptr;
}

// Header in front of code from allocateCode(): the size of the whole mapping.
// 16 bytes keep the code 16-byte aligned.
constexpr std::size_t kCodeHeader = 16;

} // namespace

bool isSupported() noexcept
{
    return true;
}

void *acquire(void *context, void (*entry)()) noexcept
{
    return acquireImpl(context, false, entry);
}

void *acquireSelf(void (*entry)()) noexcept
{
    return acquireImpl(nullptr, true, entry);
}

void release(void *code) noexcept
{
    if (!code)
        return;
    dfp_detail::ThunkContext *context = dfp_detail::ThunkPool::contextOf(code);
    dfp_detail::releaseThunk(code, context, &destroyHolder);
}

void *currentContext() noexcept
{
    auto *holder = static_cast<Holder *>(static_cast<dfp_detail::ThunkContext *>(dfp_detail::takeContext()));
    return holder ? holder->user : nullptr;
}

bool isThunk(const void *code) noexcept
{
    if (!code || !g_used.load(std::memory_order_acquire))
        return false;
    return dfp_detail::isThunkInUse(code);
}

void *allocateCode(const void *bytes, std::size_t size) noexcept
{
    using namespace dfp_detail;
    if (!bytes || !size)
        return nullptr;
    try {
#if DFP_WINDOWS
        const std::size_t total = kCodeHeader + size; // VirtualAlloc rounds up to pages
        void *memory = VirtualAlloc(nullptr, total, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!memory) {
            reportFailure("VirtualAlloc failed");
            return nullptr;
        }
#else
        const std::size_t page = os::pageSize();
        const std::size_t total = (kCodeHeader + size + page - 1) / page * page;
        void *memory = nullptr;
#if DFP_MACOS
        if (useMapJit()) {
#if DFP_ARM64
            if (!pthread_jit_write_protect_supported_np()) { // would trap instead of failing
                reportFailure("no JIT write protection support");
                return nullptr;
            }
#endif
            memory = mmap(nullptr, total, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
            if (memory == MAP_FAILED) {
                reportFailure("the system refuses executable memory; with the hardened runtime the process "
                              "needs the com.apple.security.cs.allow-jit entitlement");
                return nullptr;
            }
            os::beginCodeWrite();
            *static_cast<std::size_t *>(memory) = total;
            std::memcpy(static_cast<char *>(memory) + kCodeHeader, bytes, size);
            os::endCodeWrite();
            os::flushCode(memory, total);
            return static_cast<char *>(memory) + kCodeHeader;
        }
#endif
        memory = mmap(nullptr, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
        if (memory == MAP_FAILED) {
            reportFailure("mmap failed");
            return nullptr;
        }
#endif
        *static_cast<std::size_t *>(memory) = total;
        std::memcpy(static_cast<char *>(memory) + kCodeHeader, bytes, size);
        // Linux ARM64: BTI guarded if the CPU supports it (code must start with "bti").
        if (!os::protectRX(memory, total, false)) {
            os::release(memory, total);
            reportFailure("the system refuses executable memory");
            return nullptr;
        }
        os::flushCode(memory, total);
        return static_cast<char *>(memory) + kCodeHeader;
    } catch (const std::exception &e) {
        reportFailure(e.what());
    } catch (...) {
        reportFailure(nullptr);
    }
    return nullptr;
}

void freeCode(void *code) noexcept
{
    if (!code)
        return;
    char *memory = static_cast<char *>(code) - kCodeHeader;
    dfp_detail::os::release(memory, *reinterpret_cast<const std::size_t *>(memory));
}

} // namespace QtJambiThunks

#else // !QTJAMBI_THUNKS_SUPPORTED

namespace QtJambiThunks {

bool isSupported() noexcept { return false; }
void *acquire(void *, void (*)()) noexcept { return nullptr; }
void *acquireSelf(void (*)()) noexcept { return nullptr; }
void release(void *) noexcept {}
void *currentContext() noexcept { return nullptr; }
bool isThunk(const void *) noexcept { return false; }
void *allocateCode(const void *, std::size_t) noexcept { return nullptr; }
void freeCode(void *) noexcept {}

} // namespace QtJambiThunks

#endif // QTJAMBI_THUNKS_SUPPORTED
