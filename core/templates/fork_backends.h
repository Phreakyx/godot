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
// Phase 5 accepted the String % stack: string format and refcount moves, default 1 on every
// platform (D017). Phase 5 deleted the Variant key hash (VAR-02) by user decision after its
// StringName key cost; D017 (code last at 32cb4cb4e2).
// Phase 5.3 accepted the script boundary stack: notify, validated, prefetch, default 1 on every
// platform (D018). Phase 5.3 deleted: xform, the global-transform loop, which gained nothing
// (D018, code last at 52a6a29d25).
// Phase 5.2 accepted the inline BVH sign test, default 1 on every platform (D019).
// Phase 5.1 accepted the canvas cull split, default 1 (D020).
// Phase 5.1 deleted: lstack, the lock stack (emission early-out), which did not pass on
// scene:reparent:10000 frame_ms_p50 (-8.51%, 11 wins of 11, within the 9.09% floor) (code last at
// 334ca9ba84).
// Phase 5.1 accepted the transfer-worker trim after a real unload, default 1 (D021).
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

// CALL-07 (Phase 5, D-21, accepted in D017): call sites on script:script's path that copy a String or
// Variant where a move or a reference does the same. The single-value % operator passes its value
// as a one-element Span instead of building an Array, and the % evaluators move their result.
// 0: upstream's copies. 1: the moves. Default 1 on every platform since Phase 5 (D017).
#ifndef FORK_BACKEND_REFCOUNT_MOVES
#define FORK_BACKEND_REFCOUNT_MOVES 1
#endif
#if !(FORK_BACKEND_REFCOUNT_MOVES == 0 || FORK_BACKEND_REFCOUNT_MOVES == 1)
#error "FORK_BACKEND_REFCOUNT_MOVES must be 0 or 1."
#endif

// String::sprintf rework (FMT-04 in part, D-05 item 1, Phase 5, accepted in D017): the result reserved
// once, literal runs appended in bulk, used_args off the heap, integers formatted into a stack
// buffer, %s read in place and padded only when needed. Output byte-identical, pinned by
// tests/fork/test_fork_string_format.cpp.
// 0: upstream's sprintf. 1: the rework. Default 1 on every platform since Phase 5 (D017).
#ifndef FORK_BACKEND_STRING_FORMAT
#define FORK_BACKEND_STRING_FORMAT 1
#endif
#if !(FORK_BACKEND_STRING_FORMAT == 0 || FORK_BACKEND_STRING_FORMAT == 1)
#error "FORK_BACKEND_STRING_FORMAT must be 0 or 1."
#endif

// Phase 5.3 script boundary stack (D-05 to D-08, accepted in D018): the umbrella for its three parts
// below. Each part defaults to the umbrella and can be set on its own with -Defines.
// 0: upstream's code. 1: the stack. Default 1 on every platform since Phase 5.3 (D018).
#ifndef FORK_BACKEND_SCRIPT_BOUNDARY
#define FORK_BACKEND_SCRIPT_BOUNDARY 1
#endif
#if !(FORK_BACKEND_SCRIPT_BOUNDARY == 0 || FORK_BACKEND_SCRIPT_BOUNDARY == 1)
#error "FORK_BACKEND_SCRIPT_BOUNDARY must be 0 or 1."
#endif

// GDScript notification early-out (D-05.1): no per-call script chain when no script has _notification().
#ifndef FORK_BACKEND_GDSCRIPT_NOTIFY
#define FORK_BACKEND_GDSCRIPT_NOTIFY FORK_BACKEND_SCRIPT_BOUNDARY
#endif
#if !(FORK_BACKEND_GDSCRIPT_NOTIFY == 0 || FORK_BACKEND_GDSCRIPT_NOTIFY == 1)
#error "FORK_BACKEND_GDSCRIPT_NOTIFY must be 0 or 1."
#endif

// Native property get/set through validated_call() for engine and GDExtension binds (D-05.2), with
// the GDExtension bind's release argument types (D-07, CR-01) and Variant-typed arguments (D-08, CR-02).
#ifndef FORK_BACKEND_NATIVE_VALIDATED
#define FORK_BACKEND_NATIVE_VALIDATED FORK_BACKEND_SCRIPT_BOUNDARY
#endif
#if !(FORK_BACKEND_NATIVE_VALIDATED == 0 || FORK_BACKEND_NATIVE_VALIDATED == 1)
#error "FORK_BACKEND_NATIVE_VALIDATED must be 0 or 1."
#endif

// SceneTree::_process_group() prefetch of the nodes ahead (D-05.3).
#ifndef FORK_BACKEND_PROCESS_PREFETCH
#define FORK_BACKEND_PROCESS_PREFETCH FORK_BACKEND_SCRIPT_BOUNDARY
#endif
#if !(FORK_BACKEND_PROCESS_PREFETCH == 0 || FORK_BACKEND_PROCESS_PREFETCH == 1)
#error "FORK_BACKEND_PROCESS_PREFETCH must be 0 or 1."
#endif

// Inline sign test in BVH_ABB (Phase 5.2 step 1, D-01): the IEEE sign bit read with std::bit_cast
// instead of std::signbit, which MSVC calls out of line. Results bit for bit equal.
// 0: upstream. 1: the inline test. Default 1 on every platform since Phase 5.2 (D019).
#ifndef FORK_BACKEND_BVH_SIGN
#define FORK_BACKEND_BVH_SIGN 1
#endif
#if !(FORK_BACKEND_BVH_SIGN == 0 || FORK_BACKEND_BVH_SIGN == 1)
#error "FORK_BACKEND_BVH_SIGN must be 0 or 1."
#endif

// Canvas cull split (Phase 5.1 gap plan 05.1-08): the children of a large canvas item (no y-sort, no
// canvas group) culled on the WorkerThreadPool in contiguous chunks, each with its own z lists, merged
// in chunk order. Draw list order, transforms and the visibility notifier order are unchanged.
// 0: upstream's serial walk. 1: the split. Default 1 on Windows and Linux since Phase 5.1 (D020).
// A chunk runs the recursive walk, y-sort alloca included, on a worker thread's stack instead of the
// drawing thread's: 8 MB on Windows (the PE reserve, /STACK and --stack in platform/windows/detect.py)
// and on glibc Linux (the stack rlimit). Every other platform (macOS, iOS and visionOS with 512 KB
// secondary threads, Android, the Web) keeps 0 until its worker stack is checked (WR-01).
#ifndef FORK_BACKEND_CANVAS_CULL_SPLIT
#if defined(_WIN32) || (defined(__linux__) && !defined(__ANDROID__))
#define FORK_BACKEND_CANVAS_CULL_SPLIT 1
#else
#define FORK_BACKEND_CANVAS_CULL_SPLIT 0
#endif
#endif
#if !(FORK_BACKEND_CANVAS_CULL_SPLIT == 0 || FORK_BACKEND_CANVAS_CULL_SPLIT == 1)
#error "FORK_BACKEND_CANVAS_CULL_SPLIT must be 0 or 1."
#endif

// Transfer-worker staging trim after a real unload (Phase 5.1 gap plan 05.1-10, D-10). Unlike the
// macros above, 0 is not upstream (upstream never trims): 0 is the fork's OD9 trim, which frees any
// idle worker's staging buffer over 64 KB. 1 frees it only when it was created before the last
// RenderingDevice::retire_transfer_staging_buffers() call (a GPU instance table shrink: a large scene
// unloaded). The size threshold candidate of 05.1-02 (FORK_BACKEND_TRANSFER_TRIM) was never built.
// Default 1 on every platform since Phase 5.1 (D021).
#ifndef FORK_BACKEND_TRANSFER_TRIM_UNLOAD
#define FORK_BACKEND_TRANSFER_TRIM_UNLOAD 1
#endif
#if !(FORK_BACKEND_TRANSFER_TRIM_UNLOAD == 0 || FORK_BACKEND_TRANSFER_TRIM_UNLOAD == 1)
#error "FORK_BACKEND_TRANSFER_TRIM_UNLOAD must be 0 or 1."
#endif
