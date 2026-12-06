/**************************************************************************/
/*  test_fork_string_format.cpp                                           */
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

TEST_FORCE_LINK(test_fork_string_format)

#include "core/math/math_defs.h"
#include "core/object/ref_counted.h"
#include "core/string/string_name.h"
#include "core/string/ustring.h"
#include "core/templates/local_vector.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"
#include "core/variant/variant.h"
#include "core/variant/variant_internal.h"

// Golden `%` output (D-05 item 1). Every expected value was recorded on the unchanged engine at
// 0e7c859bd4, before any Phase 5 formatting candidate existed. A mismatch means a candidate changed
// String::sprintf or `%` operator output: fix the candidate, never the pin. Upstream's
// `[String] sprintf` case covers the common rows; these add the paths it misses.

namespace TestForkStringFormat {

struct Row {
	String format;
	Array args;
	String expected;
	bool error;
};

// One argument, built explicitly so an Array argument is never read as the argument list.
static Array one(const Variant &p_value) {
	Array args;
	args.push_back(p_value);
	return args;
}

static String object_text(const Ref<RefCounted> &p_object) {
	return vformat("<RefCounted#%d>", (int64_t)p_object->get_instance_id());
}

static void check_rows(const LocalVector<Row> &p_rows) {
	for (uint32_t i = 0; i < p_rows.size(); i++) {
		const Row &row = p_rows[i];
		bool error = false;
		const String output = row.format.sprintf(row.args, &error);
		CHECK_MESSAGE(output == row.expected, vformat("row %d \"%s\": got \"%s\"", i, row.format, output));
		CHECK_MESSAGE(error == row.error, vformat("row %d \"%s\": error flag %s", i, row.format, error));
	}
}

static const char *NOT_NUMBER = "a number is required";
static const char *UNSUPPORTED = "unsupported format character";
static const char *NOT_ENOUGH = "not enough arguments for format string";
static const char *NOT_ALL = "not all arguments converted during string formatting";
static const char *INCOMPLETE = "incomplete format";
static const char *C_TYPE = "%c requires number or single-character string";
static const char *V_TYPE = "%v requires a vector type (Vector2/3/4/2i/3i/4i)";
static const char *STAR_TYPE = "* wants number or vector";

TEST_CASE("[Fork][StringFormat] sprintf golden table") {
	Ref<RefCounted> object;
	object.instantiate();

	Dictionary dictionary;
	dictionary["a"] = 1;

	// U+D800 and U+0000 in a format and U+DC00 in an argument, through the checked and unchecked constructors.
	const char32_t checked_raw[] = { U'a', char32_t(0xD800), U'b', U'\0', U'c', U'%', U'd' };
	const char32_t unchecked_raw[] = { U'a', char32_t(0xD800), U'b', U'\0', U'c' };
	const char32_t surrogate_arg_raw[] = { U'x', char32_t(0xDC00), U'y' };
	ERR_PRINT_OFF;
	const String checked_format = String::utf32(Span(checked_raw, 7));
	ERR_PRINT_ON;
	const String unchecked_format = String::utf32_unchecked(Span(unchecked_raw, 5));
	const String surrogate_arg = String::utf32_unchecked(Span(surrogate_arg_raw, 3));

	LocalVector<Row> rows = {
		// Integers: %d %o %x %X, and %i, which is not a conversion.
		{ "%d", { 42 }, "42", false },
		{ "%d", { -42 }, "-42", false },
		{ "%d", { 0 }, "0", false },
		{ "%d", { INT64_MAX }, "9223372036854775807", false },
		{ "%d", { INT64_MIN }, "-9223372036854775808", false },
		{ "%i", { 42 }, UNSUPPORTED, true },
		{ "%o", { 8 }, "10", false },
		{ "%o", { -8 }, "-10", false },
		{ "%o", { 0 }, "0", false },
		{ "%x", { 255 }, "ff", false },
		{ "%X", { 255 }, "FF", false },
		{ "%x", { -255 }, "-ff", false },
		{ "%x", { 0 }, "0", false },
		{ "%x", { INT64_MAX }, "7fffffffffffffff", false },
		{ "%X", { INT64_MIN }, "-8000000000000000", false },
		{ "%d", { 3.9 }, "3", false },
		{ "%d", { -3.9 }, "-3", false },
		{ "%d", { true }, NOT_NUMBER, true },
		{ "%d", { "5" }, NOT_NUMBER, true },
		{ "%x", one(Variant()), NOT_NUMBER, true },
		// %u: unsigned, the 32-bit trim of negative values in hex, and the flag that is never reset.
		{ "%ud", { 42 }, "42", false },
		{ "%ud", { -1 }, "18446744073709551615", false },
		{ "%ud", { INT64_MIN }, "9223372036854775808", false },
		{ "%ux", { 255 }, "ff", false },
		{ "%ux", { -1 }, "ffffffff", false },
		{ "%uX", { INT32_MIN }, "80000000", false },
		{ "%ux", { int64_t(INT32_MIN) - 1 }, "ffffffff7fffffff", false },
		{ "%uo", { -1 }, "1777777777777777777777", false },
		{ "%u", { 1 }, INCOMPLETE, true },
		{ "%ux %x", { -1, -1 }, "ffffffff ffffffff", false },
		{ "%ud %d", { -1, -1 }, "18446744073709551615 18446744073709551615", false },
		// Integer flags and widths.
		{ "%+d", { 5 }, "+5", false },
		{ "%+d", { 0 }, "+0", false },
		{ "%+x", { 255 }, "+ff", false },
		{ "%+x", { -255 }, "-ff", false },
		{ "% d", { 5 }, UNSUPPORTED, true },
		{ "%5d|", { 42 }, "   42|", false },
		{ "%-5d|", { 42 }, "42   |", false },
		{ "%05d", { 42 }, "00042", false },
		{ "%0-5d|", { 42 }, "42000|", false },
		{ "%0-5d|", { -42 }, "-4200|", false },
		{ "%-05d|", { 42 }, "42   |", false },
		{ "%+05d", { 42 }, "+0042", false },
		{ "%+5d", { 42 }, "  +42", false },
		{ "%-+5d|", { 42 }, "+42  |", false },
		{ "%5x", { 255 }, "   ff", false },
		{ "%08X", { -255 }, "-00000FF", false },
		{ "%2d", { 12345 }, "12345", false },
		// Floats.
		{ "%f", { 0.0 }, "0.000000", false },
		{ "%f", { -0.0 }, "-0.000000", false },
		{ "%f", { 1e300 }, "1000000000000000052504760255204420248704468581108159154915854115511802457988908195786371375080447864043704443832883878176942523235360430575644792184786706982848387200926575803737830233794788090059368953234970799945081119038967640880074652742780142494579258788820056842838115669472196386865459400540160.000000", false },
		{ "%f", { 1e-7 }, "0.000000", false },
		{ "%f", { Math::INF }, "inf", false },
		{ "%f", { -Math::INF }, "-inf", false },
		{ "%f", { Math::NaN }, "nan", false },
		{ "%f", { 5 }, "5.000000", false },
		{ "%f", { "x" }, NOT_NUMBER, true },
		{ "%.2f", { 3.14159 }, "3.14", false },
		{ "%.2f", { 2.675 }, "2.67", false },
		{ "%.0f", { 2.5 }, "2", false },
		{ "%.10f", { 0.1 }, "0.1000000000", false },
		{ "%10.3f|", { 3.14159 }, "     3.142|", false },
		{ "%-10.3f|", { 3.14159 }, "3.142     |", false },
		{ "%010.3f", { -3.14159 }, "-00003.142", false },
		{ "%+.1f", { 1.5 }, "+1.5", false },
		{ "%+.1f", { -0.0 }, "-0.0", false },
		{ "%010f", { Math::INF }, "       inf", false },
		{ "%-10f|", { -Math::INF }, "-inf      |", false },
		{ "%8.2f|", { Math::NaN }, "     nan|", false },
		// %s of every kind of value.
		{ "%s", { "cheese" }, "cheese", false },
		{ "%s", { StringName("name") }, "name", false },
		{ "%s", one(Variant()), "<null>", false },
		{ "%s", { true }, "true", false },
		{ "%s", { false }, "false", false },
		{ "%s", { 42 }, "42", false },
		{ "%s", { -7 }, "-7", false },
		{ "%s", { 1.5 }, "1.5", false },
		{ "%s", { 1.0 }, "1.0", false },
		{ "%s", one(object), object_text(object), false },
		{ "%s", one(Array{ 1, "a" }), "[1, \"a\"]", false },
		{ "%s", one(dictionary), "{ \"a\": 1 }", false },
		{ "%s", { Vector2(1, 2) }, "(1.0, 2.0)", false },
		{ "%s", { String(U"\u00e9\U0001F600") }, String(U"\u00e9\U0001F600"), false },
		{ "%s", one(surrogate_arg), surrogate_arg, false },
		{ "%5s|", { "ab" }, "   ab|", false },
		{ "%-5s|", { "ab" }, "ab   |", false },
		{ "%5s|", { 42 }, "   42|", false },
		{ "%-6s|", { StringName("ab") }, "ab    |", false },
		{ "%05s", { "ab" }, "   ab", false },
		{ "%.2s", { "abcdef" }, "abcdef", false },
		{ "%3s", { "abcdef" }, "abcdef", false },
		// %c.
		{ "%c", { 65 }, "A", false },
		{ "%c", { 0x1F600 }, String(U"\U0001F600"), false },
		{ "%c", { 0x10FFFF }, String(U"\U0010FFFF"), false },
		{ "%c", { 65.7 }, "A", false },
		{ "%c", { "x" }, "x", false },
		{ "%c", { "xy" }, C_TYPE, true },
		{ "%c", { StringName("x") }, C_TYPE, true },
		{ "%3c|", { 65 }, "  A|", false },
		{ "%-3c|", { 65 }, "A  |", false },
		{ "%c", { -1 }, "unsigned integer is lower than minimum", true },
		{ "%c", { 0xD800 }, "unsigned integer is invalid Unicode character", true },
		{ "%c", { 0xDFFF }, "unsigned integer is invalid Unicode character", true },
		{ "%c", { 0x110000 }, "unsigned integer is greater than maximum", true },
		// %v.
		{ "%v", { Vector2(1.5, -2) }, "(1.500000, -2.000000)", false },
		{ "%v", { Vector2i(1, -2) }, "(1.000000, -2.000000)", false },
		{ "%v", { Vector3(1, 2, 3) }, "(1.000000, 2.000000, 3.000000)", false },
		{ "%v", { Vector3i(1, 2, 3) }, "(1.000000, 2.000000, 3.000000)", false },
		{ "%v", { Vector4(1, 2, 3, 4) }, "(1.000000, 2.000000, 3.000000, 4.000000)", false },
		{ "%v", { Vector4i(1, 2, 3, 4) }, "(1.000000, 2.000000, 3.000000, 4.000000)", false },
		{ "%.1v", { Vector3(1.25, 2, -3) }, "(1.2, 2.0, -3.0)", false },
		{ "%8.2v|", { Vector2(1, -2) }, "(    1.00,    -2.00)|", false },
		{ "%-8.2v|", { Vector2(1, -2) }, "(1.00    , -2.00   )|", false },
		{ "%08.2v", { Vector2i(1, -2) }, "(00001.00, -0002.00)", false },
		{ "%+v", { Vector2(1, 2) }, "(1.000000, 2.000000)", false },
		{ "%v", { Vector2(Math::INF, Math::NaN) }, "(inf, nan)", false },
		{ "%v", { 5 }, V_TYPE, true },
		{ "%v", { Color(1, 1, 1) }, V_TYPE, true },
		// * width and precision.
		{ "%*d|", { 5, 42 }, "   42|", false },
		{ "%-*d|", { 5, 42 }, "42   |", false },
		{ "%*d|", { -5, 42 }, "42|", false },
		{ "%.*f", { 2, 3.14159 }, "3.14", false },
		{ "%*.*f", { 8, 2, 3.14159 }, "    3.14", false },
		{ "%*d", { "5", 42 }, STAR_TYPE, true },
		{ "%*d", { Vector2(3, 0), 42 }, "42", false },
		{ "%*d", { 42 }, NOT_ENOUGH, true },
		// %%, positional arguments and the error strings.
		{ "%%", {}, "%", false },
		{ "100%%", {}, "100%", false },
		{ "%", {}, INCOMPLETE, true },
		{ "abc%", {}, INCOMPLETE, true },
		{ "%5", {}, INCOMPLETE, true },
		{ "%$d", { 7 }, "7", false },
		{ "%0$d", { 7 }, "7", false },
		{ "%1$d %1$d", { 7 }, "7 7", false },
		{ "%2$s %1$s", { "a", "b" }, "b a", false },
		{ "%3$d", { 1, 2 }, NOT_ENOUGH, true },
		{ "%1$d", { 1, 2 }, NOT_ALL, true },
		{ "%q", { 1 }, UNSUPPORTED, true },
		{ "%d %d", { 1 }, NOT_ENOUGH, true },
		{ "%d", { 1, 2 }, NOT_ALL, true },
		{ "%.2.2f", { 1.0 }, "too many decimal points in format", true },
		// Literal text.
		{ "", {}, "", false },
		{ "", { 1 }, NOT_ALL, true },
		{ "plain ascii", {}, "plain ascii", false },
		{ String(U"smile \U0001F600 %d"), { 1 }, String(U"smile \U0001F600 1"), false },
		{ String(U"\u00e9%s\u00e9"), { "x" }, String(U"\u00e9x\u00e9"), false },
		// The checked String turned U+D800 and U+0000 into U+FFFD before sprintf saw them.
		{ checked_format, { 1 }, String(U"a\uFFFDb\uFFFDc1"), false },
		// An unchecked String keeps them: sprintf replaces the surrogate (U+FFFD) and stops at the NUL.
		{ unchecked_format, {}, String(U"a\uFFFDb"), false },
		// %c of 0 gives U+FFFD (and an error print).
		{ "%c", { 0 }, String(U"\uFFFD"), false },
	};

	// More than 64 arguments: 65 conversions, then 64 conversions for 65 arguments.
	String format_65;
	String expected_65;
	Array args_65;
	for (int i = 0; i < 65; i++) {
		format_65 += i == 0 ? "%d" : " %d";
		expected_65 += i == 0 ? itos(i) : " " + itos(i);
		args_65.push_back(i);
	}
	rows.push_back({ format_65, args_65, expected_65, false });
	rows.push_back({ format_65.substr(0, format_65.length() - 3), args_65, NOT_ALL, true });

	// The 64-argument edge of the used_args bit mask: 64 arguments all used, 63 of 64 (only bit 63
	// unused), 63 arguments all used, and bit 63 left alone or set alone through positional `$`.
	const String format_64 = format_65.substr(0, format_65.length() - 3);
	const String expected_64 = expected_65.substr(0, expected_65.length() - 3);
	const Array args_64 = args_65.slice(0, 64);
	const String format_63 = format_64.substr(0, format_64.length() - 3);
	const String expected_63 = expected_64.substr(0, expected_64.length() - 3);
	rows.push_back({ format_64, args_64, expected_64, false });
	rows.push_back({ format_63, args_64, NOT_ALL, true });
	rows.push_back({ format_63, args_65.slice(0, 63), expected_63, false });
	String positional_63;
	for (int i = 63; i >= 1; i--) {
		positional_63 += "%" + itos(i) + "$d";
	}
	rows.push_back({ positional_63, args_64, NOT_ALL, true });
	rows.push_back({ "%64$d " + format_63, args_64, "63 " + expected_63, false });

	ERR_PRINT_OFF;
	check_rows(rows);
	ERR_PRINT_ON;
}

TEST_CASE("[Fork][StringFormat] % operator per right-hand type") {
	Ref<RefCounted> object;
	object.instantiate();

	struct OperatorRow {
		Variant value;
		const char *format;
		String expected;
	};
	const LocalVector<OperatorRow> rows = {
		{ Variant(), "%s", "<null>" },
		{ true, "%s", "true" },
		{ 42, "%d", "42" },
		{ 1.5, "%.2f", "1.50" },
		{ "x", "[%s]", "[x]" },
		{ StringName("n"), "[%s]", "[n]" },
		{ Vector2(1, 2), "%.1v", "(1.0, 2.0)" },
		{ Vector2i(1, 2), "%.1v", "(1.0, 2.0)" },
		{ Vector3(1, 2, 3), "%.1v", "(1.0, 2.0, 3.0)" },
		{ Vector3i(1, 2, 3), "%.1v", "(1.0, 2.0, 3.0)" },
		{ Vector4(1, 2, 3, 4), "%.1v", "(1.0, 2.0, 3.0, 4.0)" },
		{ Vector4i(1, 2, 3, 4), "%.1v", "(1.0, 2.0, 3.0, 4.0)" },
		{ object, "%s", object_text(object) },
		{ Array{ 1, "a" }, "%d-%s", "1-a" },
	};

	// Both left-hand types, through Variant::evaluate(OP_MODULE) and the validated evaluator.
	const Variant::Type left_types[] = { Variant::STRING, Variant::STRING_NAME };
	for (const OperatorRow &row : rows) {
		for (Variant::Type left_type : left_types) {
			const String name = Variant::get_type_name(left_type) + " % " + Variant::get_type_name(row.value.get_type());
			const Variant left = left_type == Variant::STRING ? Variant(String(row.format)) : Variant(StringName(row.format));
			const Variant failing = left_type == Variant::STRING ? Variant(String("%z")) : Variant(StringName("%z"));

			Variant ret;
			bool valid = false;
			Variant::evaluate(Variant::OP_MODULE, left, row.value, ret, valid);
			CHECK_MESSAGE(valid, name);
			CHECK_MESSAGE(ret.get_type() == Variant::STRING, name);
			CHECK_MESSAGE(String(ret) == row.expected, vformat("%s: got \"%s\"", name, ret));

			// A failing format: evaluate() returns the error text, valid is false.
			valid = true;
			Variant::evaluate(Variant::OP_MODULE, failing, row.value, ret, valid);
			CHECK_MESSAGE(!valid, name);
			CHECK_MESSAGE(String(ret) == UNSUPPORTED, vformat("%s: got \"%s\"", name, ret));

			const Variant::ValidatedOperatorEvaluator evaluator = Variant::get_validated_operator_evaluator(Variant::OP_MODULE, left_type, row.value.get_type());
			REQUIRE_MESSAGE(evaluator != nullptr, name);

			Variant validated_ret = String();
			evaluator(&left, &row.value, &validated_ret);
			CHECK_MESSAGE(validated_ret.get_type() == Variant::STRING, name);
			CHECK_MESSAGE(String(validated_ret) == row.expected, vformat("%s: got \"%s\"", name, validated_ret));

			// A failing format: the validated path prints the error and returns the format as a String.
			Variant validated_fail = String();
			ERR_PRINT_OFF;
			evaluator(&failing, &row.value, &validated_fail);
			ERR_PRINT_ON;
			CHECK_MESSAGE(validated_fail.get_type() == Variant::STRING, name);
			CHECK_MESSAGE(String(validated_fail) == "%z", vformat("%s: got \"%s\"", name, validated_fail));

			// The GDExtension ptrcall path: operands as raw values (nullptr for nil, Object ** for an Object).
			const Variant::PTROperatorEvaluator ptr_evaluator = Variant::get_ptr_operator_evaluator(Variant::OP_MODULE, left_type, row.value.get_type());
			REQUIRE_MESSAGE(ptr_evaluator != nullptr, name);
			String ptr_ret;
			ptr_evaluator(VariantInternal::get_opaque_pointer(&left), VariantInternal::get_opaque_pointer(&row.value), &ptr_ret);
			CHECK_MESSAGE(ptr_ret == row.expected, vformat("%s: got \"%s\"", name, ptr_ret));

			// A failing format: the ptr path passes r_valid = nullptr and returns the error text.
			String ptr_fail;
			ptr_evaluator(VariantInternal::get_opaque_pointer(&failing), VariantInternal::get_opaque_pointer(&row.value), &ptr_fail);
			CHECK_MESSAGE(ptr_fail == UNSUPPORTED, vformat("%s: got \"%s\"", name, ptr_fail));
		}
	}
}

TEST_CASE("[Fork][StringFormat] An empty result has no buffer") {
	// Upstream's empty `%` result has no buffer, so GDExtension's const index 0 (godot-cpp's ptr()) is nullptr.
	const Array one_empty = one("");
	const Array two_empty = { "", "" };
	const String sprintf_one = String("%s").sprintf(one_empty, nullptr);
	const String sprintf_two = String("%s%s").sprintf(two_empty, nullptr);
	CHECK(sprintf_one.is_empty());
	CHECK(sprintf_one.ptr() == nullptr);
	CHECK(sprintf_two.is_empty());
	CHECK(sprintf_two.ptr() == nullptr);

	struct EmptyRow {
		const char *format;
		Variant value;
	};
	const EmptyRow rows[] = { { "%s", String() }, { "%s%s", two_empty } };
	for (const EmptyRow &row : rows) {
		const Variant left = String(row.format);
		Variant ret;
		bool valid = false;
		Variant::evaluate(Variant::OP_MODULE, left, row.value, ret, valid);
		CHECK(valid);
		REQUIRE(ret.get_type() == Variant::STRING);
		CHECK(VariantInternal::get_string(&ret)->ptr() == nullptr);

		const Variant::ValidatedOperatorEvaluator evaluator = Variant::get_validated_operator_evaluator(Variant::OP_MODULE, Variant::STRING, row.value.get_type());
		REQUIRE(evaluator != nullptr);
		Variant validated_ret = String();
		evaluator(&left, &row.value, &validated_ret);
		CHECK(VariantInternal::get_string(&validated_ret)->ptr() == nullptr);

		const Variant::PTROperatorEvaluator ptr_evaluator = Variant::get_ptr_operator_evaluator(Variant::OP_MODULE, Variant::STRING, row.value.get_type());
		REQUIRE(ptr_evaluator != nullptr);
		String ptr_ret;
		ptr_evaluator(VariantInternal::get_opaque_pointer(&left), VariantInternal::get_opaque_pointer(&row.value), &ptr_ret);
		CHECK(ptr_ret.ptr() == nullptr);
	}
}

} // namespace TestForkStringFormat
