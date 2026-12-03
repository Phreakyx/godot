/**************************************************************************/
/*  fork_mimalloc2.c                                                      */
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

// Fork-owned. Compiles mimalloc 2.5.5 (thirdparty/mimalloc2) as one translation unit when
// FORK_BACKEND_ALLOCATOR is 2 (core/templates/fork_backends.h), a candidate under trial in the
// Phase 3.3 extension (D-15). With any other value this file is empty. As with
// core/os/fork_mimalloc.c, only core/os/memory.cpp calls mimalloc; malloc, free, operator new
// and delete stay the C runtime's.
//
// Why a second file: static.c finds mimalloc.h and mimalloc/internal.h through the include
// path, so each mimalloc copy needs its own SCons env with its own include folder (core/SCsub),
// or one copy's headers would serve the other's sources. One value compiles one copy, never
// two: both export the same symbols.

#include "core/templates/fork_backends.h"

#if FORK_BACKEND_ALLOCATOR == 2

#ifdef MI_MALLOC_OVERRIDE
#error "MI_MALLOC_OVERRIDE must not be defined: only Memory:: calls mimalloc."
#endif

// The same pins as core/os/fork_mimalloc.c, so dev and production get the same allocator; a
// -Defines value still wins. 2.x names its statistics switch MI_STAT (MI_STATS is the 3.x name),
// so it gets its own pin.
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

#include "thirdparty/mimalloc2/src/static.c"

#endif // FORK_BACKEND_ALLOCATOR == 2
