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
// the table-key hash and small-map candidates, rejected on MSVC. The allocator below stays, off
// by default, until its Linux override (value 3) is measured on GCC and Clang
// (kb/project/container-contracts.md).
// The header is also included from C (core/os/fork_mimalloc.c): preprocessor checks only.

// Seam self-test: proves a define reaches every translation unit and the suffixed binary.
// No container reads it.
#ifndef FORK_BACKEND_SELFTEST
#define FORK_BACKEND_SELFTEST 0
#endif
#if !(FORK_BACKEND_SELFTEST == 0 || FORK_BACKEND_SELFTEST == 1)
#error "FORK_BACKEND_SELFTEST must be 0 or 1."
#endif

// General allocator under Memory::alloc_static and friends (ALLOC-01,
// kb/project/mimalloc-allocator.md). Default 0: 1 rejected on MSVC in Phase 3, 2 in Phase 3.1.
// 0: the C runtime malloc, calloc, realloc and free (upstream).
// 1: mimalloc (thirdparty/mimalloc), called directly from core/os/memory.cpp. It is
//    compiled by core/os/fork_mimalloc.c, which is empty with 0. Nothing is overridden.
// 2: 1 plus freed memory returned to the OS sooner: core/os/memory.cpp sets mimalloc's
//    purge_delay to 0 (immediate purge) with mi_option_set at static initialization
//    (ALLOC-03, kb/project/mimalloc-allocator.md).
// 3: Linux only, exploratory, never a default: mimalloc exports malloc, calloc, realloc,
//    free, the aligned and POSIX variants and operator new/delete for the whole process,
//    third-party code included. core/os/memory.cpp keeps its C runtime calls, which then
//    reach mimalloc.
#ifndef FORK_BACKEND_ALLOCATOR
#define FORK_BACKEND_ALLOCATOR 0
#endif
#if !(FORK_BACKEND_ALLOCATOR == 0 || FORK_BACKEND_ALLOCATOR == 1 || FORK_BACKEND_ALLOCATOR == 2 || FORK_BACKEND_ALLOCATOR == 3)
#error "FORK_BACKEND_ALLOCATOR must be 0, 1, 2 or 3."
#endif
// Windows builds use the static C runtime (/MT), and mimalloc's Windows override needs its
// redirect DLL and the DLL runtime; macOS and MinGW are not tried either.
#if FORK_BACKEND_ALLOCATOR == 3 && !(defined(__linux__) && (defined(__GNUC__) || defined(__clang__)))
#error "FORK_BACKEND_ALLOCATOR=3 replaces malloc for the whole process and is Linux-only (GCC or Clang)."
#endif
