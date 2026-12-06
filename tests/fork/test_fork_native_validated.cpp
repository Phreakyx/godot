/**************************************************************************/
/*  test_fork_native_validated.cpp                                        */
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

TEST_FORCE_LINK(test_fork_native_validated)

#include "core/math/vector3.h"
#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/object/ref_counted.h"
#include "core/templates/fork_backends.h"
#include "core/variant/variant.h"

// Object::set()/get() on engine-bind properties (FORK_BACKEND_NATIVE_VALIDATED, D-05 item 2): the
// validated route must give the same result as calling the setter and getter, for exact, inexact,
// indexed and Variant-typed properties. Runs with the macro at 0 too, where call() does all of it.

namespace TestForkNativeValidated {

class _ForkNativeProbe : public Object {
	GDCLASS(_ForkNativeProbe, Object);

	int i = 0;
	double f = 0.0;
	int pair[2] = { 0, 0 };
	Variant tag;

protected:
	static void _bind_methods() {
		ClassDB::bind_method(D_METHOD("set_i", "value"), &_ForkNativeProbe::set_i);
		ClassDB::bind_method(D_METHOD("get_i"), &_ForkNativeProbe::get_i);
		ClassDB::bind_method(D_METHOD("set_f", "value"), &_ForkNativeProbe::set_f);
		ClassDB::bind_method(D_METHOD("get_f"), &_ForkNativeProbe::get_f);
		ClassDB::bind_method(D_METHOD("set_pair", "index", "value"), &_ForkNativeProbe::set_pair);
		ClassDB::bind_method(D_METHOD("get_pair", "index"), &_ForkNativeProbe::get_pair);
		ClassDB::bind_method(D_METHOD("set_tag", "value"), &_ForkNativeProbe::set_tag);
		ClassDB::bind_method(D_METHOD("get_tag"), &_ForkNativeProbe::get_tag);
		ADD_PROPERTY(PropertyInfo(Variant::INT, "i"), "set_i", "get_i");
		ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "f"), "set_f", "get_f");
		ADD_PROPERTYI(PropertyInfo(Variant::INT, "pair_a"), "set_pair", "get_pair", 0);
		ADD_PROPERTYI(PropertyInfo(Variant::INT, "pair_b"), "set_pair", "get_pair", 1);
		ADD_PROPERTY(PropertyInfo(Variant::NIL, "tag", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_NIL_IS_VARIANT), "set_tag", "get_tag");
	}

public:
	void set_i(int p_value) { i = p_value; }
	int get_i() const { return i; }
	void set_f(double p_value) { f = p_value; }
	double get_f() const { return f; }
	void set_pair(int p_index, int p_value) { pair[p_index] = p_value; }
	int get_pair(int p_index) const { return pair[p_index]; }
	void set_tag(const Variant &p_value) { tag = p_value; }
	Variant get_tag() const { return tag; }
};

// Sets the property, then checks get() against the getter called directly.
static void check_round_trip(Object *p_object, const StringName &p_property, const StringName &p_getter, const Variant &p_value, const Variant &p_expected) {
	bool valid = false;
	p_object->set(p_property, p_value, &valid);
	CHECK(valid);
	valid = false;
	const Variant got = p_object->get(p_property, &valid);
	CHECK(valid);
	CHECK(got.get_type() == p_expected.get_type());
	CHECK(got == p_expected);
	CHECK(p_object->call(p_getter) == got);
}

TEST_CASE("[Fork][NativeValidated] Property get/set equals the setter and getter") {
	MESSAGE("FORK_BACKEND_NATIVE_VALIDATED=", FORK_BACKEND_NATIVE_VALIDATED);
	GDREGISTER_CLASS(_ForkNativeProbe);
	_ForkNativeProbe *probe = memnew(_ForkNativeProbe);

	SUBCASE("Exact type") {
		check_round_trip(probe, "i", "get_i", 42, 42);
		CHECK(probe->get_i() == 42);
		check_round_trip(probe, "f", "get_f", 2.5, 2.5);
		CHECK(probe->get_f() == 2.5);
	}

	SUBCASE("Inexact type is converted") {
		check_round_trip(probe, "f", "get_f", 3, 3.0);
		CHECK(probe->get_f() == 3.0);
		check_round_trip(probe, "i", "get_i", 7.0, 7);
		CHECK(probe->get_i() == 7);
	}

	SUBCASE("Indexed") {
		bool valid = false;
		probe->set("pair_a", 5, &valid);
		CHECK(valid);
		probe->set("pair_b", 9, &valid);
		CHECK(valid);
		CHECK(probe->get_pair(0) == 5);
		CHECK(probe->get_pair(1) == 9);
		valid = false;
		const Variant a = probe->get("pair_a", &valid);
		CHECK(valid);
		CHECK(a.get_type() == Variant::INT);
		CHECK(a == probe->call("get_pair", 0));
		CHECK(probe->get("pair_b") == Variant(9));
		probe->set("pair_b", 4.0); // Inexact: converted by call().
		CHECK(probe->get_pair(1) == 4);
	}

	SUBCASE("Variant-typed") {
		Ref<RefCounted> ref;
		ref.instantiate();
		const Variant values[] = { 7, "x", Variant(), Vector3(1, 2, 3), ref };
		const int refs = ref->get_reference_count();
		for (const Variant &value : values) {
			check_round_trip(probe, "tag", "get_tag", value, value);
			CHECK(probe->get_tag() == value);
		}
		// The Object is the last value: the property holds one reference, and no copy leaks.
		CHECK(ref->get_reference_count() == refs + 1);
		probe->set("tag", Variant());
		CHECK(ref->get_reference_count() == refs);
	}

	memdelete(probe);
}

} // namespace TestForkNativeValidated
