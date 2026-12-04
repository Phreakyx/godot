/**************************************************************************/
/*  fork_mimalloc.c                                                       */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

// Fork-owned. Compiles mimalloc 2.5.5 (thirdparty/mimalloc) as one translation unit when
// FORK_BACKEND_ALLOCATOR is 2 (core/templates/fork_backends.h), the default on Windows (MSVC
// ABI) and Linux since the Phase 3.3 extension (D016). With 0 this file is empty. With 2 only
// core/os/memory.cpp calls mimalloc; malloc, free, operator new and delete stay the C runtime's.
//
// Why a guarded file instead of a conditional SCsub entry: once linked, mimalloc's Windows
// TLS callbacks run on every thread attach and detach even if nothing allocates through it,
// so the control build must not carry the object. Reading the macro in SCons would break
// the day the default changes in fork_backends.h.

#include "core/templates/fork_backends.h"

#if FORK_BACKEND_ALLOCATOR == 2

#ifdef MI_MALLOC_OVERRIDE
#error "MI_MALLOC_OVERRIDE must not be defined: only Memory:: calls mimalloc."
#endif

// mimalloc turns on its debug checks, statistics and guarded sampling when NDEBUG is not
// defined, which is every dev_build. Pin them off so dev and production get the same
// allocator; a -Defines value (for example MI_DEBUG=1 for an audit) still wins. 2.x names its
// statistics switch MI_STAT; MI_STATS (the 3.x name) stays pinned too.
#ifndef MI_DEBUG
#define MI_DEBUG 0
#endif
#ifndef MI_SECURE
#define MI_SECURE 0
#endif
#ifndef MI_STATS
#define MI_STATS 0
#endif
#ifndef MI_STAT
#define MI_STAT 0
#endif
#ifndef MI_PROFILE
#define MI_PROFILE 0
#endif
#ifndef MI_GUARDED
#define MI_GUARDED 0
#endif

// Linux: arena eager commit off, the configuration the Linux trial measured (D-17, D016).
// 2.5.5's default commits arenas eagerly where the OS overcommits, which costs resident memory
// on Linux. Windows does not overcommit, so 0 there would behave as the default does.
#if defined(__linux__) && !defined(MI_DEFAULT_ARENA_EAGER_COMMIT)
#define MI_DEFAULT_ARENA_EAGER_COMMIT 0
#endif

// mimalloc reads every option from MIMALLOC_* environment variables on first use, so without
// this an exported game or a benchmark child could change the measured options above (for
// example MIMALLOC_ARENA_EAGER_COMMIT=1 on Linux). An audit or option-sweep build opts back in
// with -Defines FORK_MIMALLOC_ENV=1.
#ifndef FORK_MIMALLOC_ENV
#define FORK_MIMALLOC_ENV 0
#endif
#if !FORK_MIMALLOC_ENV && !defined(MI_NO_GETENV)
#define MI_NO_GETENV 1
#endif

#include "thirdparty/mimalloc/src/static.c"

#endif // FORK_BACKEND_ALLOCATOR == 2
