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

#ifndef QTJAMBI_THUNKPOOL_P_H
#define QTJAMBI_THUNKPOOL_P_H

#include <cstddef>

// Runtime-allocated executable code, internal to the QtJambi library (not exported).
// Implemented in thunkpool.cpp on top of a copy of the DynamicFunctionPointer thunk pool.
//
// A thunk is a small piece of code with an address of its own. Calling it stores its
// context in a thread-local slot and tail-jumps to `entry`: only a scratch register that
// never carries an argument is touched (RAX on x64, x16/x17 on ARM64; Android uses a
// trampoline that saves and restores all argument registers), so argument registers,
// the indirect result register and the stack are exactly as the caller left them.
// `entry` must read currentContext() before anything on this thread can call another
// thunk. On Linux ARM64 thunk pages are BTI guarded; the thunk branches with "br x17",
// so `entry` may start with "bti c", "bti j" or "bti jc".
//
// Code is strictly W^X (written once, then read/execute). Released thunks trap and their
// slots are reused only after many further releases.
//
// Supported: Windows x64/ARM64 (not ARM64EC), Linux x64/ARM64, macOS x86_64/arm64,
// Android arm64-v8a/x86_64/armeabi-v7a/x86. Elsewhere every function fails (nullptr).
// All functions return nullptr on failure (no executable memory, no TLS slot, ...);
// the first failure is reported once with qWarning.
namespace QtJambiThunks {

// True if the platform supports thunks at all (compile-time decision).
bool isSupported() noexcept;

// Hands out a thunk that jumps to `entry` with `context` as currentContext().
void *acquire(void *context, void (*entry)()) noexcept;

// Like acquire(), the context being the returned thunk address itself.
void *acquireSelf(void (*entry)()) noexcept;

// Releases a thunk from acquire()/acquireSelf(); calls through it trap from now on.
// `code` must be a thunk that is handed out (see isThunk()).
void release(void *code) noexcept;

// The context of the thunk most recently called on this thread.
void *currentContext() noexcept;

// True if `code` is a thunk that is currently handed out.
bool isThunk(const void *code) noexcept;

// Copies `size` bytes of machine code into new executable memory (16-byte aligned,
// read/execute, instruction cache flushed). Freed with freeCode().
void *allocateCode(const void *bytes, std::size_t size) noexcept;
void freeCode(void *code) noexcept;

} // namespace QtJambiThunks

#endif // QTJAMBI_THUNKPOOL_P_H
