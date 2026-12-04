/**************************************************************************/
/*  stall_watchdog.h                                                      */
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

#include <atomic>
#include <cstdint>

// Fork: opt-in stall watchdog (`--stall-watchdog <seconds>`). The main thread marks each stage it
// enters; when no mark arrives for that many seconds, a watchdog thread prints
// "STALL: no progress for <seconds> s in <stage>" to stderr and, in builds with error_backtrace=yes,
// the main thread's native backtrace. A mark is two relaxed stores, so marks cost nothing when it is off.
class StallWatchdog {
	static inline std::atomic<const char *> stage{ "start" };
	static inline std::atomic<uint32_t> progress{ 0 };

	static void _thread_func(void *p_user);

public:
	// Main thread only. p_stage must live as long as the process (a string literal).
	static void mark(const char *p_stage) {
		stage.store(p_stage, std::memory_order_relaxed);
		progress.store(progress.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
	}

	// Main thread. Does nothing with 0 seconds.
	static void start(uint32_t p_seconds);
	static void stop();
};
