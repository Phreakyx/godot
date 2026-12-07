/**************************************************************************/
/*  cpu_features.h                                                        */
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

#include "core/string/ustring.h"

// Fork: CPU feature query for run-time kernel dispatch (Phase 5.2, D-05 to D-07; see
// kb/project/cpu-feature-dispatch.md). init() runs cpuid once at startup on x86-64: AVX2 counts only when the
// OS saves the YMM state (OSXSAVE and XGETBV), AVX-512F is detected and reported but no kernel uses it; arm64
// has NEON at compile time; other architectures report the baseline. `--cpu-baseline` makes the query report
// only the build's baseline, so every dispatched kernel takes its fallback. Engine-internal: nothing here is
// bound to scripts or GDExtension, and no OS feature tag reports it (D-06).
class CPUFeatures {
	static inline bool avx2 = false;
	static inline bool avx512f = false;
	static inline bool forced_baseline = false;

public:
	// Main thread, at startup (Main::setup() and Main::test_entrypoint()). Idempotent: every call recomputes all.
	static void init(bool p_force_baseline);

	static _FORCE_INLINE_ bool has_avx2() { return avx2; }
	static _FORCE_INLINE_ bool has_avx512f() { return avx512f; }
	static _FORCE_INLINE_ bool is_forced_baseline() { return forced_baseline; }

	// The `--verbose` line, "CPU features: ...".
	static String get_summary();
};
