/**************************************************************************/
/*  cpu_features.cpp                                                      */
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

#include "cpu_features.h"

#if (defined(__x86_64__) || defined(_M_X64)) && !defined(_M_ARM64EC)
#define FORK_CPU_FEATURES_X86_64

#if defined(__GNUC__) || defined(__clang__)
// Inline assembly on GCC and Clang (clang-cl included): Clang's cpuid intrinsic clobbered rbx before Clang 16,
// so the in-tree form of platform/windows/cpu_feature_validation.c is used, with the subleaf in ECX.
static void _cpuid_ex(int *r_info, int p_leaf, int p_subleaf) {
	__asm__ __volatile__(
			"xchgq %%rbx, %q1;"
			"cpuid;"
			"xchgq %%rbx, %q1;"
			: "=a"(r_info[0]), "=r"(r_info[1]), "=c"(r_info[2]), "=d"(r_info[3])
			: "0"(p_leaf), "2"(p_subleaf));
}

static uint64_t _xgetbv0() {
	uint32_t lo_bits = 0;
	uint32_t hi_bits = 0;
	__asm__ __volatile__("xgetbv" : "=a"(lo_bits), "=d"(hi_bits) : "c"(0));
	return ((uint64_t)hi_bits << 32) | lo_bits;
}
#else
#include <immintrin.h>
#include <intrin.h>

static void _cpuid_ex(int *r_info, int p_leaf, int p_subleaf) {
	__cpuidex(r_info, p_leaf, p_subleaf);
}

static uint64_t _xgetbv0() {
	return _xgetbv(0);
}
#endif
#endif

void CPUFeatures::init(bool p_force_baseline) {
	avx2 = false;
	avx512f = false;
	forced_baseline = p_force_baseline;
	if (p_force_baseline) {
		return;
	}

#ifdef FORK_CPU_FEATURES_X86_64
	int info[4] = {};
	_cpuid_ex(info, 0, 0);
	const int max_leaf = info[0];

	_cpuid_ex(info, 1, 0);
	const bool osxsave = (info[2] & (1 << 27)) != 0;
	const bool avx = (info[2] & (1 << 28)) != 0;
	// XGETBV faults without OSXSAVE, so XCR0 is read only when the OS has enabled it.
	const uint64_t xcr0 = osxsave ? _xgetbv0() : 0;

	bool leaf7_avx2 = false;
	bool leaf7_avx512f = false;
	if (max_leaf >= 7) {
		_cpuid_ex(info, 7, 0);
		leaf7_avx2 = (info[1] & (1 << 5)) != 0;
		leaf7_avx512f = (info[1] & (1 << 16)) != 0;
	}

	// AVX2 needs the OS to save the XMM and YMM state (XCR0 bits 1 and 2).
	avx2 = osxsave && avx && (xcr0 & 0x6) == 0x6 && leaf7_avx2;
	// AVX-512F also needs the opmask and both ZMM halves (XCR0 bits 5, 6 and 7).
	avx512f = osxsave && leaf7_avx512f && (xcr0 & 0xE6) == 0xE6;
#endif
}

String CPUFeatures::get_summary() {
#ifdef FORK_CPU_FEATURES_X86_64
	String summary = String("CPU features: x86-64 baseline SSE4.2 POPCNT; AVX2 ") + (avx2 ? "yes" : "no") + "; AVX-512F " + (avx512f ? "yes" : "no");
	if (forced_baseline) {
		summary += "; forced baseline (--cpu-baseline)";
	}
	return summary;
#elif defined(__aarch64__) || defined(_M_ARM64)
	return "CPU features: arm64 NEON (compile-time)";
#else
	return "CPU features: baseline only";
#endif
}
