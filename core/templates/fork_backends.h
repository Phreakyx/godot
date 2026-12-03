/**************************************************************************/
/*  fork_backends.h                                                       */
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

#pragma once

// Fork-owned. Selects the backend of each core container family at compile time.
// 0 is upstream's code: the control build and the merge anchor. Other values are fork
// candidates. One source tree gives two binaries side by side:
//   devtools/build/build.ps1 -Variant <name> -Defines "FORK_BACKEND_<FAMILY>=<n>"
// which passes SCons cppdefines and extra_suffix. A family gets its macro together with
// its first candidate; a losing candidate is deleted, an accepted one becomes the default
// with upstream's code kept under the 0 branch.
// Phase 3 (allocation and hash tables) accepted no candidate, so every default is 0; the node
// pool, power-of-two capacity, rapidhash and SIMD tag candidates were deleted. Phase 3.1 deleted
// the table-key hash and small-map candidates, rejected on MSVC. Phase 3.3 accepted the allocator
// below (mimalloc under Memory::) as the default on Windows (MSVC ABI) and Linux, under the revised
// allocator rule, and deleted its values 2 and 3 (kb/project/container-contracts.md, D015).
// The Phase 3.3 extension trials mimalloc 2.5.5 as the allocator's value 2.
// The header is also included from C (core/os/fork_mimalloc.c): preprocessor checks only.

// Seam self-test: proves a define reaches every translation unit and the suffixed binary.
// No container reads it.
#ifndef FORK_BACKEND_SELFTEST
#define FORK_BACKEND_SELFTEST 0
#endif
#if !(FORK_BACKEND_SELFTEST == 0 || FORK_BACKEND_SELFTEST == 1)
#error "FORK_BACKEND_SELFTEST must be 0 or 1."
#endif

// General allocator under Memory::alloc_static and friends (ALLOC-01, ALLOC-05,
// kb/project/mimalloc-allocator.md, D015 in docs/core-modernization/decisions.md).
// 0: the C runtime malloc, calloc, realloc and free (upstream).
// 1: mimalloc (thirdparty/mimalloc), called directly from core/os/memory.cpp. It is
//    compiled by core/os/fork_mimalloc.c, which is empty with 0. Nothing is overridden:
//    malloc, free, operator new and delete stay the C runtime's.
// 1 is the default on Windows with the MSVC ABI and on Linux since Phase 3.3 (the revised
// allocator rule); every other platform (Android, macOS, iOS, the Web, MinGW) keeps 0 until a
// build is checked there.
// 2: mimalloc 2.5.5 (thirdparty/mimalloc2), called the same way and compiled by
//    core/os/fork_mimalloc2.c; a candidate under trial in the Phase 3.3 extension (D-15), not the
//    Phase 3.1 purge setting that once had this number. No platform's default uses it.
// The old values 2 (purge setting) and 3 (Linux process-wide override) were deleted in Phase 3.3.
#ifndef FORK_BACKEND_ALLOCATOR
#if (defined(_WIN32) && defined(_MSC_VER)) || (defined(__linux__) && !defined(__ANDROID__))
#define FORK_BACKEND_ALLOCATOR 1
#else
#define FORK_BACKEND_ALLOCATOR 0
#endif
#endif
#if !(FORK_BACKEND_ALLOCATOR == 0 || FORK_BACKEND_ALLOCATOR == 1 || FORK_BACKEND_ALLOCATOR == 2)
#error "FORK_BACKEND_ALLOCATOR must be 0, 1 or 2."
#endif
