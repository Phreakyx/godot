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
// Phase 3 (allocation and hash tables) accepted no candidate, so every default is 0. The three
// below are kept, off by default, because Phase 3.1 revises them; the node pool, power-of-two
// capacity, rapidhash and SIMD tag candidates were deleted (kb/project/container-contracts.md).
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
// kb/project/mimalloc-allocator.md). Default 0: rejected on MSVC in Phase 3.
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

// Table-internal hash of StringName and pointer keys (HASH-05, kb/project/table-key-hash.md).
// Default 0: rejected on MSVC in Phase 3.
// 0: HashMapHasherDefault's output (upstream): StringName's cached hash, Thomas Wang's
//    64-to-32 mix for pointers.
// 1: hash_table_key() with the default hasher hashes a StringName by its data pointer (its
//    equality is pointer identity) and a pointer with hash_table_pointer(): a 64x64 to 128-bit
//    multiply folded by xor of the halves, so AHashMap's power-of-two mask sees mixed low bits
//    (HASH-08).
//    HashMapHasherDefault and every public hash keep their outputs.
#ifndef FORK_BACKEND_TABLE_KEY_HASH
#define FORK_BACKEND_TABLE_KEY_HASH 0
#endif
#if !(FORK_BACKEND_TABLE_KEY_HASH == 0 || FORK_BACKEND_TABLE_KEY_HASH == 1)
#error "FORK_BACKEND_TABLE_KEY_HASH must be 0 or 1."
#endif

// HashMap lookups of small maps (HASH-07, kb/project/hashmap-small-map.md).
// Default 0: rejected on MSVC in Phase 3.
// 0: every map with elements has its index (upstream).
// 1 to 16: the threshold. A map holds no index while it has at most that many elements and
//    finds keys by walking its element list with the Comparator. The index is built from the
//    list (nodes never move) when an insert passes the threshold or reserve() asks for more,
//    kept when erases take the map back below it, and dropped by clear().
//    Variant keys never take the small path (HASH-09, Phase 3.1): Dictionary and every
//    HashMap<Variant, ...> keep upstream's index, so they never cross the threshold.
#ifndef FORK_BACKEND_HASHMAP_SMALL
#define FORK_BACKEND_HASHMAP_SMALL 0
#endif
#if !(FORK_BACKEND_HASHMAP_SMALL >= 0 && FORK_BACKEND_HASHMAP_SMALL <= 16)
#error "FORK_BACKEND_HASHMAP_SMALL must be 0 (off) or a threshold from 1 to 16."
#endif
