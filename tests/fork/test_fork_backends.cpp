/**************************************************************************/
/*  test_fork_backends.cpp                                                */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_fork_backends)

#include "core/templates/fork_backends.h"

#if FORK_BACKEND_ALLOCATOR == 2
#include "thirdparty/mimalloc/include/mimalloc.h"
#endif

#if FORK_BACKEND_ALLOCATOR
#include <cstdlib>
#endif

namespace TestForkBackends {

TEST_CASE("[Fork][Backends] Selected backends") {
	MESSAGE("FORK_BACKEND_SELFTEST=", FORK_BACKEND_SELFTEST);
	CHECK((FORK_BACKEND_SELFTEST == 0 || FORK_BACKEND_SELFTEST == 1));
	MESSAGE("FORK_BACKEND_ALLOCATOR=", FORK_BACKEND_ALLOCATOR);
	CHECK((FORK_BACKEND_ALLOCATOR == 0 || FORK_BACKEND_ALLOCATOR == 2));
	MESSAGE("FORK_BACKEND_REFCOUNT_MOVES=", FORK_BACKEND_REFCOUNT_MOVES);
	CHECK((FORK_BACKEND_REFCOUNT_MOVES == 0 || FORK_BACKEND_REFCOUNT_MOVES == 1));
	MESSAGE("FORK_BACKEND_STRING_FORMAT=", FORK_BACKEND_STRING_FORMAT);
	CHECK((FORK_BACKEND_STRING_FORMAT == 0 || FORK_BACKEND_STRING_FORMAT == 1));
	MESSAGE("FORK_BACKEND_SCRIPT_BOUNDARY=", FORK_BACKEND_SCRIPT_BOUNDARY);
	CHECK((FORK_BACKEND_SCRIPT_BOUNDARY == 0 || FORK_BACKEND_SCRIPT_BOUNDARY == 1));
	MESSAGE("FORK_BACKEND_GDSCRIPT_NOTIFY=", FORK_BACKEND_GDSCRIPT_NOTIFY);
	CHECK((FORK_BACKEND_GDSCRIPT_NOTIFY == 0 || FORK_BACKEND_GDSCRIPT_NOTIFY == 1));
	MESSAGE("FORK_BACKEND_NATIVE_VALIDATED=", FORK_BACKEND_NATIVE_VALIDATED);
	CHECK((FORK_BACKEND_NATIVE_VALIDATED == 0 || FORK_BACKEND_NATIVE_VALIDATED == 1));
	MESSAGE("FORK_BACKEND_PROCESS_PREFETCH=", FORK_BACKEND_PROCESS_PREFETCH);
	CHECK((FORK_BACKEND_PROCESS_PREFETCH == 0 || FORK_BACKEND_PROCESS_PREFETCH == 1));
	MESSAGE("FORK_BACKEND_BVH_SIGN=", FORK_BACKEND_BVH_SIGN);
	CHECK((FORK_BACKEND_BVH_SIGN == 0 || FORK_BACKEND_BVH_SIGN == 1));
	MESSAGE("FORK_BACKEND_CANVAS_CULL_SPLIT=", FORK_BACKEND_CANVAS_CULL_SPLIT);
	CHECK((FORK_BACKEND_CANVAS_CULL_SPLIT == 0 || FORK_BACKEND_CANVAS_CULL_SPLIT == 1));
	MESSAGE("FORK_BACKEND_LOCK_STACK=", FORK_BACKEND_LOCK_STACK);
	CHECK((FORK_BACKEND_LOCK_STACK == 0 || FORK_BACKEND_LOCK_STACK == 1));
	MESSAGE("FORK_BACKEND_EMIT_EARLY_OUT=", FORK_BACKEND_EMIT_EARLY_OUT);
	CHECK((FORK_BACKEND_EMIT_EARLY_OUT == 0 || FORK_BACKEND_EMIT_EARLY_OUT == 1));
#if FORK_BACKEND_ALLOCATOR
	// Which mimalloc the value compiled: 20505 for 2.
	MESSAGE("MI_MALLOC_VERSION=", MI_MALLOC_VERSION);
#endif
}

#if FORK_BACKEND_ALLOCATOR
// Which allocations mimalloc owns: only Memory:: calls it (D-01), so a raw malloc block is the
// C runtime's.
TEST_CASE("[Fork][Backends] Allocator scope") {
	void *raw = malloc(64);
	// mimalloc 2.5.5 has no mi_any_heap_contains; its segment map answers the same question.
	CHECK(!mi_is_in_heap_region(raw));
	free(raw);
}
#endif // FORK_BACKEND_ALLOCATOR

} // namespace TestForkBackends
