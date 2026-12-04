/**************************************************************************/
/*  stall_watchdog.cpp                                                    */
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

#include "stall_watchdog.h"

#include "core/error/error_backtrace.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "core/templates/safe_refcount.h"

// The main thread's stack is taken from the watchdog thread, so it needs a platform way in.
#ifdef ERROR_BACKTRACE_ENABLED
#if defined(WINDOWS_ENABLED) && (defined(_M_X64) || defined(__x86_64__))
#define STALL_WATCHDOG_STACK
#define STALL_WATCHDOG_STACK_WINDOWS
#include <windows.h>
#elif defined(UNIX_ENABLED) && !defined(WEB_ENABLED)
#define STALL_WATCHDOG_STACK
#define STALL_WATCHDOG_STACK_SIGNAL
#include <pthread.h>

#include <csignal>
#include <cstring>
#endif
#endif

static Thread watchdog_thread;
static SafeFlag watchdog_exit;
static uint32_t watchdog_seconds = 0;

#ifdef STALL_WATCHDOG_STACK
static constexpr uint32_t STALL_MAX_FRAMES = 62;
#endif

#if defined(STALL_WATCHDOG_STACK_WINDOWS)

static HANDLE main_thread = nullptr;
static ULONG_PTR main_stack_low = 0;
static ULONG_PTR main_stack_high = 0;

// Unwinds the main thread while it is suspended. Nothing in here may allocate or take a lock that the
// suspended thread could hold (the heap lock), so symbols are resolved only after ResumeThread().
static uint32_t _capture_main_thread_stack(void **r_frames) {
	if (main_thread == nullptr || SuspendThread(main_thread) == (DWORD)-1) {
		return 0;
	}
	uint32_t count = 0;
	CONTEXT context = {};
	context.ContextFlags = CONTEXT_FULL;
	// GetThreadContext() also waits until the thread is really suspended.
	if (GetThreadContext(main_thread, &context)) {
		while (count < STALL_MAX_FRAMES && context.Rip != 0 && context.Rsp >= main_stack_low && context.Rsp < main_stack_high) {
			r_frames[count++] = reinterpret_cast<void *>(context.Rip);
			DWORD64 image_base = 0;
			PRUNTIME_FUNCTION function = RtlLookupFunctionEntry(context.Rip, &image_base, nullptr);
			if (function == nullptr) {
				// A leaf function: the return address is on top of the stack.
				context.Rip = *reinterpret_cast<DWORD64 *>(context.Rsp);
				context.Rsp += sizeof(DWORD64);
				continue;
			}
			void *handler_data = nullptr;
			DWORD64 establisher_frame = 0;
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, context.Rip, function, &context, &handler_data, &establisher_frame, nullptr);
		}
	}
	ResumeThread(main_thread);
	return count;
}

#elif defined(STALL_WATCHDOG_STACK_SIGNAL)

static pthread_t main_thread;
static void *signal_frames[STALL_MAX_FRAMES];
static std::atomic<int> signal_frame_count{ -1 };

static void _main_thread_stack_signal(int p_signal) {
	signal_frame_count.store((int)backtrace_capture(signal_frames, STALL_MAX_FRAMES, 1), std::memory_order_release);
}

// The main thread records its own stack in a signal handler. A signal ends a poll() or sleep in
// progress (SA_RESTART restarts the other calls); waits one second for the answer.
static uint32_t _capture_main_thread_stack(void **r_frames) {
	signal_frame_count.store(-1, std::memory_order_relaxed);
	if (pthread_kill(main_thread, SIGURG) != 0) {
		return 0;
	}
	for (int i = 0; i < 100 && signal_frame_count.load(std::memory_order_acquire) < 0; i++) {
		OS::get_singleton()->delay_usec(10'000);
	}
	const int count = signal_frame_count.load(std::memory_order_acquire);
	if (count <= 0) {
		return 0;
	}
	memcpy(r_frames, signal_frames, count * sizeof(void *));
	return (uint32_t)count;
}

#endif

void StallWatchdog::_thread_func(void *p_user) {
	Thread::set_name("Stall Watchdog");
	OS *os = OS::get_singleton();
	const uint64_t limit_msec = uint64_t(watchdog_seconds) * 1000;
	uint32_t last_progress = progress.load(std::memory_order_relaxed);
	uint64_t last_progress_msec = os->get_ticks_msec();
	bool reported = false;

	while (!watchdog_exit.is_set()) {
		os->delay_usec(100'000);
		const uint64_t now_msec = os->get_ticks_msec();
		const uint32_t current = progress.load(std::memory_order_relaxed);
		if (current != last_progress) {
			if (reported) {
				os->printerr("STALL: progress resumed after %.1f s\n", (now_msec - last_progress_msec) / 1000.0);
				reported = false;
			}
			last_progress = current;
			last_progress_msec = now_msec;
		} else if (!reported && now_msec - last_progress_msec >= limit_msec) {
			reported = true;
			os->printerr("STALL: no progress for %u s in %s\n", watchdog_seconds, stage.load(std::memory_order_relaxed));
#ifdef STALL_WATCHDOG_STACK
			void *frames[STALL_MAX_FRAMES];
			const uint32_t frame_count = _capture_main_thread_stack(frames);
			os->printerr("%s", backtrace_format(frames, frame_count).utf8().get_data());
#endif
		}
	}
}

void StallWatchdog::start(uint32_t p_seconds) {
	if (p_seconds == 0 || watchdog_thread.is_started()) {
		return;
	}
	watchdog_seconds = p_seconds;
#if defined(STALL_WATCHDOG_STACK_WINDOWS)
	main_thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, GetCurrentThreadId());
	GetCurrentThreadStackLimits(&main_stack_low, &main_stack_high);
#elif defined(STALL_WATCHDOG_STACK_SIGNAL)
	main_thread = pthread_self();
	struct sigaction action = {};
	action.sa_handler = _main_thread_stack_signal;
	action.sa_flags = SA_RESTART;
	sigemptyset(&action.sa_mask);
	sigaction(SIGURG, &action, nullptr);
	// The first backtrace() call loads the unwinder, which must not happen in the signal handler.
	void *warm_up[1];
	backtrace_capture(warm_up, 1);
#endif
	watchdog_thread.start(_thread_func, nullptr);
}

void StallWatchdog::stop() {
	if (!watchdog_thread.is_started()) {
		return;
	}
	watchdog_exit.set();
	watchdog_thread.wait_to_finish();
#if defined(STALL_WATCHDOG_STACK_WINDOWS)
	if (main_thread != nullptr) {
		CloseHandle(main_thread);
		main_thread = nullptr;
	}
#endif
}
