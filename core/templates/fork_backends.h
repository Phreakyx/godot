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
// The Phase 3.3 extension made mimalloc 2.5.5 (value 2) that default and deleted 3.7.0 (value 1, D016).
// Phase 5 added the String % candidates REFCOUNT_MOVES and STRING_FORMAT and the Variant key hash
// VARIANT_KEY_HASH, default 0.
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
// kb/project/mimalloc-allocator.md, D015 and D016 in docs/core-modernization/decisions.md).
// 0: the C runtime malloc, calloc, realloc and free (upstream).
// 2: mimalloc 2.5.5 (thirdparty/mimalloc), called directly from core/os/memory.cpp. It is
//    compiled by core/os/fork_mimalloc.c, which is empty with 0. Nothing is overridden:
//    malloc, free, operator new and delete stay the C runtime's.
// 2 is the default on Windows with the MSVC ABI and on Linux since the Phase 3.3 extension
// (D016, user decisions after the trial); every other platform (Android, macOS, iOS, the Web,
// MinGW) keeps 0 until a build is checked there.
// Deleted: 1, mimalloc 3.7.0, the Phase 3.3 default, after the 2.5.5 trial (code last at
// a7f1062b6c); and in Phase 3.3 the older values 2 (purge setting) and 3 (Linux process-wide
// override). Value 2 now means 2.5.5, not the purge setting.
#ifndef FORK_BACKEND_ALLOCATOR
#if (defined(_WIN32) && defined(_MSC_VER)) || (defined(__linux__) && !defined(__ANDROID__))
#define FORK_BACKEND_ALLOCATOR 2
#else
#define FORK_BACKEND_ALLOCATOR 0
#endif
#endif
#if !(FORK_BACKEND_ALLOCATOR == 0 || FORK_BACKEND_ALLOCATOR == 2)
#error "FORK_BACKEND_ALLOCATOR must be 0 or 2."
#endif

// CALL-07 (Phase 5 candidate, D-21): call sites on script:script's path that copy a String or
// Variant where a move or a reference does the same. The single-value % operator passes its value
// as a one-element Span instead of building an Array, and the % evaluators move their result.
// 0: upstream's copies. 1: the moves. Default 0.
#ifndef FORK_BACKEND_REFCOUNT_MOVES
#define FORK_BACKEND_REFCOUNT_MOVES 0
#endif
#if !(FORK_BACKEND_REFCOUNT_MOVES == 0 || FORK_BACKEND_REFCOUNT_MOVES == 1)
#error "FORK_BACKEND_REFCOUNT_MOVES must be 0 or 1."
#endif

// String::sprintf rework (FMT-04 in part, D-05 item 1, Phase 5 candidate): the result reserved
// once, literal runs appended in bulk, used_args off the heap, integers formatted into a stack
// buffer, %s read in place and padded only when needed. Output byte-identical, pinned by
// tests/fork/test_fork_string_format.cpp.
// 0: upstream's sprintf. 1: the rework. Default 0.
#ifndef FORK_BACKEND_STRING_FORMAT
#define FORK_BACKEND_STRING_FORMAT 0
#endif
#if !(FORK_BACKEND_STRING_FORMAT == 0 || FORK_BACKEND_STRING_FORMAT == 1)
#error "FORK_BACKEND_STRING_FORMAT must be 0 or 1."
#endif

// VAR-02 (Phase 5 candidate, D-20): the table-internal hash of Variant String and StringName keys
// with the default hasher (Dictionary and other HashMap, AHashMap and HashSet of Variant) goes
// through the byte hash of hash_table_string(). StringName keys hash their text, so "a" and &"a"
// stay one key; every other type keeps Variant::hash(). Only the slot choice changes: the public
// hash outputs (Variant::hash(), recursive_hash(), String::hash()) are unchanged.
// 0: upstream's Variant::hash(). 1: the byte hash. Default 0.
#ifndef FORK_BACKEND_VARIANT_KEY_HASH
#define FORK_BACKEND_VARIANT_KEY_HASH 0
#endif
#if !(FORK_BACKEND_VARIANT_KEY_HASH == 0 || FORK_BACKEND_VARIANT_KEY_HASH == 1)
#error "FORK_BACKEND_VARIANT_KEY_HASH must be 0 or 1."
#endif
