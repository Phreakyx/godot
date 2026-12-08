/**************************************************************************/
/*  test_fork_emit_early_out.cpp                                          */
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

TEST_FORCE_LINK(test_fork_emit_early_out)

#include "core/object/callable_mp.h"
#include "core/object/object.h"
#include "core/object/ref_counted.h"
#include "core/os/os.h"
#include "core/os/semaphore.h"
#include "core/os/thread.h"
#include "core/templates/fork_backends.h"
#include "core/templates/local_vector.h"
#include "core/templates/safe_refcount.h"
#include "tests/test_tools.h"

#include "modules/modules_enabled.gen.h" // For gdscript.

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript.h"
#endif

// Object::emit_signalp() on an empty signal map (FORK_BACKEND_EMIT_EARLY_OUT, Phase 5.1 gap plan
// 05.1-09): the early-out must return what the locked path returns, keep the debug error for a signal
// that does not exist, and never miss a connection that happens before the emit. Runs with the macro
// at 0 too, where the locked path does all of it.

namespace TestForkEmitEarlyOut {

static SafeNumeric<uint32_t> deliveries;
static LocalVector<int> order;

static void _count() {
	deliveries.increment();
}

static void _first() {
	order.push_back(1);
}

static void _second() {
	order.push_back(2);
}

TEST_CASE("[Fork][Emit] Results on an empty and a non-empty signal map") {
	MESSAGE("FORK_BACKEND_LOCK_STACK=", FORK_BACKEND_LOCK_STACK);
	MESSAGE("FORK_BACKEND_EMIT_EARLY_OUT=", FORK_BACKEND_EMIT_EARLY_OUT);

	Object *object = memnew(Object);
	const StringName signal = "script_changed";
	const Callable count = callable_mp_static(&_count);

	SUBCASE("An existing signal with no connection") {
		ErrorDetector ed;
		CHECK(object->emit_signal(signal) == ERR_UNAVAILABLE);
		CHECK_FALSE(ed.has_error);
	}

	SUBCASE("A signal that does not exist, on an object without a script") {
		// Upstream raises the error only when a script instance is attached; without one both paths
		// return ERR_UNAVAILABLE silently.
		ErrorDetector ed;
		CHECK(object->emit_signal("fork_no_such_signal") == ERR_UNAVAILABLE);
		CHECK_FALSE(ed.has_error);
	}

	SUBCASE("Connect, emit, disconnect") {
		deliveries.set(0);
		REQUIRE(object->connect(signal, count) == OK);
		CHECK(object->emit_signal(signal) == OK);
		CHECK(deliveries.get() == 1);
		object->disconnect(signal, count);
		ErrorDetector ed;
		CHECK(object->emit_signal(signal) == ERR_UNAVAILABLE);
		CHECK(deliveries.get() == 1);
		CHECK_FALSE(ed.has_error);
	}

	SUBCASE("Two callables deliver in the slot map's order") {
		order.clear();
		const Callable first = callable_mp_static(&_first);
		const Callable second = callable_mp_static(&_second);
		REQUIRE(object->connect(signal, first) == OK);
		REQUIRE(object->connect(signal, second) == OK);
		CHECK(object->emit_signal(signal) == OK);
		REQUIRE(order.size() == 2);
		CHECK(order[0] == 1);
		CHECK(order[1] == 2);
		object->disconnect(signal, first);
		object->disconnect(signal, second);
		CHECK(object->emit_signal(signal) == ERR_UNAVAILABLE);
		CHECK(order.size() == 2);
	}

	SUBCASE("A user signal keeps the map non-empty") {
		// The bound add_user_signal() marks the signal removable.
		object->call("add_user_signal", "fork_user_signal");
		ErrorDetector ed;
		// Found in the map: the locked path runs and, with no slot, returns OK.
		CHECK(object->emit_signal("fork_user_signal") == OK);
		CHECK(object->emit_signal(signal) == ERR_UNAVAILABLE);
		CHECK_FALSE(ed.has_error);
		object->call("remove_user_signal", "fork_user_signal");
		CHECK(object->emit_signal(signal) == ERR_UNAVAILABLE);
		CHECK_FALSE(ed.has_error);
	}

	SUBCASE("Blocked signals") {
		object->set_block_signals(true);
		CHECK(object->emit_signal(signal) == ERR_CANT_ACQUIRE_RESOURCE);
		object->set_block_signals(false);
	}

	memdelete(object);
}

#ifdef MODULE_GDSCRIPT_ENABLED
TEST_CASE("[Fork][Emit] Script signals and the non-existing-signal error") {
	GDScriptLanguage::get_singleton()->init();
	Ref<GDScript> script = memnew(GDScript);
	script->set_source_code(R"(extends RefCounted
signal fork_script_signal
)");
	ERR_PRINT_OFF;
	const Error error = script->reload();
	ERR_PRINT_ON;
	REQUIRE(error == OK);
	Ref<RefCounted> object = memnew(RefCounted);
	object->set_script(script);

	{
		// A script signal with no connection: no entry in the map, no error.
		ErrorDetector ed;
		CHECK(object->emit_signal("fork_script_signal") == ERR_UNAVAILABLE);
		CHECK_FALSE(ed.has_error);
	}
	{
		ErrorDetector ed;
		ERR_PRINT_OFF;
		CHECK(object->emit_signal("fork_no_such_signal") == ERR_UNAVAILABLE);
		ERR_PRINT_ON;
#ifdef DEBUG_ENABLED
		CHECK(ed.has_error);
#else
		CHECK_FALSE(ed.has_error);
#endif
	}
	{
		deliveries.set(0);
		const Callable count = callable_mp_static(&_count);
		REQUIRE(object->connect("fork_script_signal", count) == OK);
		CHECK(object->emit_signal("fork_script_signal") == OK);
		CHECK(deliveries.get() == 1);
		object->disconnect("fork_script_signal", count);
	}
}
#endif // MODULE_GDSCRIPT_ENABLED

struct Handoff {
	Object *object = nullptr;
	Callable count;
	Semaphore connected;
	Semaphore emitted;
	SafeNumeric<uint32_t> misses;
	static constexpr int ROUNDS = 1000;
};

static void _handoff_connector(void *p_userdata) {
	Handoff *h = static_cast<Handoff *>(p_userdata);
	for (int i = 0; i < Handoff::ROUNDS; i++) {
		h->object->connect("script_changed", h->count);
		h->connected.post();
		h->emitted.wait();
		h->object->disconnect("script_changed", h->count);
	}
}

static void _handoff_emitter(void *p_userdata) {
	Handoff *h = static_cast<Handoff *>(p_userdata);
	for (int i = 0; i < Handoff::ROUNDS; i++) {
		h->connected.wait();
		const uint32_t before = deliveries.get();
		if (h->object->emit_signal("script_changed") != OK || deliveries.get() != before + 1) {
			h->misses.increment();
		}
		h->emitted.post();
	}
}

TEST_CASE("[Fork][Emit] A connect that happens before the emit is always delivered") {
	Handoff h;
	h.object = memnew(Object);
	h.count = callable_mp_static(&_count);
	deliveries.set(0);

	Thread connector;
	Thread emitter;
	connector.start(_handoff_connector, &h);
	emitter.start(_handoff_emitter, &h);
	connector.wait_to_finish();
	emitter.wait_to_finish();

	CHECK(h.misses.get() == 0);
	CHECK(deliveries.get() == Handoff::ROUNDS);
	CHECK(h.object->emit_signal("script_changed") == ERR_UNAVAILABLE);
	memdelete(h.object);
}

struct Stress {
	Object *object = nullptr;
	Callable count;
	SafeFlag stop;
	SafeNumeric<uint32_t> emits;
};

static void _stress_emitter(void *p_userdata) {
	Stress *s = static_cast<Stress *>(p_userdata);
	while (!s->stop.is_set()) {
		s->object->emit_signal("script_changed");
		s->emits.increment();
	}
}

static void _stress_connector(void *p_userdata) {
	Stress *s = static_cast<Stress *>(p_userdata);
	while (!s->stop.is_set()) {
		s->object->connect("script_changed", s->count);
		s->object->disconnect("script_changed", s->count);
	}
}

TEST_CASE("[Fork][Emit] Emits racing connect and disconnect") {
	Stress s;
	s.object = memnew(Object);
	s.count = callable_mp_static(&_count);
	deliveries.set(0);

	Thread emitters[4];
	Thread connector;
	for (Thread &t : emitters) {
		t.start(_stress_emitter, &s);
	}
	connector.start(_stress_connector, &s);
	OS::get_singleton()->delay_usec(200000);
	s.stop.set();
	connector.wait_to_finish();
	for (Thread &t : emitters) {
		t.wait_to_finish();
	}

	MESSAGE("emits=", s.emits.get(), " deliveries=", deliveries.get());
	CHECK(s.emits.get() > 0);
	CHECK(deliveries.get() <= s.emits.get());
	CHECK(s.object->emit_signal("script_changed") == ERR_UNAVAILABLE);
	memdelete(s.object);
}

} // namespace TestForkEmitEarlyOut
