/**************************************************************************/
/*  test_fork_cpu_features.cpp                                            */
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

TEST_FORCE_LINK(test_fork_cpu_features)

#include "core/os/cpu_features.h"
#include "core/os/os.h"

namespace TestForkCPUFeatures {

// Main::test_entrypoint() runs CPUFeatures::init() with --cpu-baseline from the command line before the tests,
// and test_main() hands the same arguments to OS, so the test sees which path the run is on.
TEST_CASE("[Fork][CPUFeatures] Query and --cpu-baseline") {
	const String summary = CPUFeatures::get_summary();
	MESSAGE(summary);

	const bool flag = OS::get_singleton()->get_cmdline_args().find("--cpu-baseline") != nullptr;
	CHECK(CPUFeatures::is_forced_baseline() == flag);
	if (flag) {
		CHECK_FALSE(CPUFeatures::has_avx2());
		CHECK_FALSE(CPUFeatures::has_avx512f());
		CHECK(summary.contains("forced baseline"));
	} else {
		CHECK_FALSE(summary.contains("forced baseline"));
	}
#if (defined(__x86_64__) || defined(_M_X64)) && !defined(_M_ARM64EC)
	CHECK(summary.contains("SSE4.2"));
#endif

	// init() is idempotent: a second call with the same flag gives the same answers.
	const bool avx2 = CPUFeatures::has_avx2();
	const bool avx512f = CPUFeatures::has_avx512f();
	CPUFeatures::init(flag);
	CHECK(CPUFeatures::has_avx2() == avx2);
	CHECK(CPUFeatures::has_avx512f() == avx512f);
	CHECK(CPUFeatures::is_forced_baseline() == flag);
	CHECK(CPUFeatures::get_summary() == summary);
}

} // namespace TestForkCPUFeatures
