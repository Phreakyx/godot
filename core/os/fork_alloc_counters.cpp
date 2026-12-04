/**************************************************************************/
/*  fork_alloc_counters.cpp                                               */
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

#include "fork_alloc_counters.h"

#if FORK_ALLOC_COUNTERS

#include <atomic>

// ponytail: 64 slots; more threads share slots, still correct, only slower.
static constexpr uint32_t SLOT_COUNT = 64;

struct alignas(64) ForkAllocSlot {
	std::atomic<uint64_t> allocs{ 0 };
	std::atomic<uint64_t> reallocs{ 0 };
};

// Constant-initialized, so allocations during static initialization are counted too.
static constinit ForkAllocSlot slots[SLOT_COUNT];
static constinit std::atomic<uint32_t> next_slot{ 0 };

static ForkAllocSlot &own_slot() {
	thread_local ForkAllocSlot *slot = &slots[next_slot.fetch_add(1) % SLOT_COUNT];
	return *slot;
}

#if FORK_ALLOC_STACKS

// Sampled allocation stacks (allocstk bench variant only). This runs inside Memory::alloc_static and
// realloc_static: no Memory::, Godot container, String or print_* anywhere here, or it recurses.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <psapi.h>

#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "psapi.lib")

static constexpr uint32_t STACK_RECORD_COUNT = 1u << 18;
static constexpr uint32_t STACK_MAX_DEPTH = 24;

struct ForkAllocStackRecord {
	uint64_t unix_100ns;
	uint32_t tid;
	char kind;
	uint8_t depth; // Stored last through std::atomic_ref (release): 0 means the record is not complete.
	void *frames[STACK_MAX_DEPTH];
};

// ponytail: a fixed array; when it is full only `stack_dropped` grows (the dump reports it). Raise the interval if a
// workload drops samples.
static constinit ForkAllocStackRecord stack_records[STACK_RECORD_COUNT]; // Trivial: zero-initialized, no constructor.
static constinit std::atomic<uint32_t> stack_next{ 0 };
static constinit std::atomic<uint64_t> stack_dropped{ 0 };
static constinit std::atomic<bool> stack_dump_registered{ false };

static void fork_alloc_stacks_dump() {
	wchar_t path[1024];
	const DWORD length = GetEnvironmentVariableW(L"FORK_ALLOC_STACKS_OUT", path, 1024);
	if (length == 0 || length >= 1024) {
		return;
	}
	FILE *out = nullptr;
	if (_wfopen_s(&out, path, L"w") != 0 || !out) {
		return;
	}
	HANDLE process = GetCurrentProcess();
	HMODULE modules[1024];
	DWORD needed = 0;
	if (EnumProcessModules(process, modules, sizeof(modules), &needed)) {
		const DWORD module_count = needed / sizeof(HMODULE) < 1024 ? needed / sizeof(HMODULE) : 1024;
		for (DWORD i = 0; i < module_count; i++) {
			MODULEINFO info = {};
			wchar_t module_path[MAX_PATH * 2];
			char module_path_utf8[MAX_PATH * 6];
			if (!GetModuleInformation(process, modules[i], &info, sizeof(info)) ||
					!GetModuleFileNameExW(process, modules[i], module_path, MAX_PATH * 2) ||
					!WideCharToMultiByte(CP_UTF8, 0, module_path, -1, module_path_utf8, sizeof(module_path_utf8), nullptr, nullptr)) {
				continue;
			}
			fprintf(out, "#module\t%llx\t%lu\t%s\n", (unsigned long long)(uintptr_t)info.lpBaseOfDll, info.SizeOfImage, module_path_utf8);
		}
	}
	const uint32_t taken = stack_next.load(std::memory_order_acquire);
	const uint32_t count = taken < STACK_RECORD_COUNT ? taken : STACK_RECORD_COUNT;
	uint32_t complete = 0;
	for (uint32_t i = 0; i < count; i++) {
		complete += std::atomic_ref<uint8_t>(stack_records[i].depth).load(std::memory_order_acquire) > 0;
	}
	fprintf(out, "#meta\tinterval=%d\tdepth=%u\tsamples=%u\tdropped=%llu\n", FORK_ALLOC_STACKS, STACK_MAX_DEPTH, complete,
			(unsigned long long)stack_dropped.load(std::memory_order_relaxed));
	for (uint32_t i = 0; i < count; i++) {
		ForkAllocStackRecord &record = stack_records[i];
		const uint8_t depth = std::atomic_ref<uint8_t>(record.depth).load(std::memory_order_acquire);
		if (depth == 0) {
			continue; // Still being written by a thread that outlives the dump.
		}
		fprintf(out, "%c\t%lu\t%llu.%07llu\t", record.kind, (unsigned long)record.tid,
				(unsigned long long)(record.unix_100ns / 10000000), (unsigned long long)(record.unix_100ns % 10000000));
		for (uint8_t f = 0; f < depth; f++) {
			fprintf(out, f ? " %llx" : "%llx", (unsigned long long)(uintptr_t)record.frames[f]);
		}
		fputc('\n', out);
	}
	fclose(out);
}

static void fork_alloc_stack_sample(char p_kind) {
	thread_local int32_t countdown = 0;
	thread_local uint32_t rng = 0;
	auto next_countdown = []() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5; // xorshift32
		// Mean N, randomized: a fixed interval aliases with the fixed allocation sequence of each node.
		return int32_t(FORK_ALLOC_STACKS / 2 + rng % FORK_ALLOC_STACKS);
	};
	if (rng == 0) {
		rng = (GetCurrentThreadId() * 2654435761u) | 1u;
		countdown = next_countdown();
	}
	if (--countdown > 0) {
		return;
	}
	countdown = next_countdown();
	if (!stack_dump_registered.exchange(true, std::memory_order_relaxed)) {
		atexit(fork_alloc_stacks_dump);
	}
	const uint32_t index = stack_next.fetch_add(1, std::memory_order_relaxed);
	if (index >= STACK_RECORD_COUNT) {
		stack_dropped.fetch_add(1, std::memory_order_relaxed);
		return;
	}
	ForkAllocStackRecord &record = stack_records[index];
	const USHORT depth = RtlCaptureStackBackTrace(1, STACK_MAX_DEPTH, record.frames, nullptr);
	FILETIME now;
	GetSystemTimePreciseAsFileTime(&now);
	record.unix_100ns = ((uint64_t(now.dwHighDateTime) << 32) | now.dwLowDateTime) - 116444736000000000ULL;
	record.tid = GetCurrentThreadId();
	record.kind = p_kind;
	std::atomic_ref<uint8_t>(record.depth).store(uint8_t(depth > 0 ? depth : 1), std::memory_order_release);
}

#endif // FORK_ALLOC_STACKS

void fork_alloc_counters_on_alloc() {
	own_slot().allocs.fetch_add(1, std::memory_order_relaxed);
#if FORK_ALLOC_STACKS
	fork_alloc_stack_sample('a');
#endif
}

void fork_alloc_counters_on_realloc() {
	own_slot().reallocs.fetch_add(1, std::memory_order_relaxed);
#if FORK_ALLOC_STACKS
	fork_alloc_stack_sample('r');
#endif
}

uint64_t fork_alloc_counters_allocs() {
	uint64_t total = 0;
	for (const ForkAllocSlot &slot : slots) {
		total += slot.allocs.load(std::memory_order_relaxed);
	}
	return total;
}

uint64_t fork_alloc_counters_reallocs() {
	uint64_t total = 0;
	for (const ForkAllocSlot &slot : slots) {
		total += slot.reallocs.load(std::memory_order_relaxed);
	}
	return total;
}

#endif // FORK_ALLOC_COUNTERS
