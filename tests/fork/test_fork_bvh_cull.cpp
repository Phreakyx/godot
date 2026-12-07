/**************************************************************************/
/*  test_fork_bvh_cull.cpp                                                */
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

TEST_FORCE_LINK(test_fork_bvh_cull)

#include "core/math/bvh.h"
#include "core/math/random_pcg.h"
#include "core/math/rect2.h"
#include "core/math/vector2.h"
#include "core/templates/local_vector.h"

#include <cfloat>
#include <cmath>
#include <limits>

// Fork: contract tests for BVH_ABB's box tests and BVH_Manager's AABB cull (Phase 5.2, see
// kb/project/cpu-feature-dispatch.md). They pin upstream's results before the leaf loop changes: every later
// sign test or kernel must give the std::signbit oracle's answers, the brute-force hit sets and, through the
// printed sequence hash, the same hits in the same order.
namespace TestForkBVHCull {

// The oracle: each test's subtractions written as BVH_ABB writes them, then a plain std::signbit check.
template <typename P>
static bool oracle_signs(const P &p_a, const P &p_b) {
	for (int axis = 0; axis < P::AXIS_COUNT; ++axis) {
		if (std::signbit(p_a[axis]) || std::signbit(p_b[axis])) {
			return false;
		}
	}
	return true;
}

template <typename B, typename P>
static bool oracle_intersects(const BVH_ABB<B, P> &p_a, const BVH_ABB<B, P> &p_o) {
	const P diff_max = -p_a.neg_max - p_o.min;
	const P diff_min = -p_o.neg_max - p_a.min;
	return oracle_signs(diff_max, diff_min);
}

template <typename B, typename P>
static bool oracle_intersects_swizzled(const BVH_ABB<B, P> &p_a, const BVH_ABB<B, P> &p_o) {
	const P diff_min = p_a.min - p_o.min;
	const P diff_max = p_a.neg_max - p_o.neg_max;
	return oracle_signs(diff_min, diff_max);
}

template <typename B, typename P>
static bool oracle_intersects_point(const BVH_ABB<B, P> &p_a, const P &p_pt) {
	const P diff_max = -p_pt - p_a.neg_max;
	const P diff_min = p_pt - p_a.min;
	return oracle_signs(diff_max, diff_min);
}

template <typename B, typename P>
static bool oracle_is_other_within(const BVH_ABB<B, P> &p_a, const BVH_ABB<B, P> &p_o) {
	const P diff_max = p_o.neg_max - p_a.neg_max;
	const P diff_min = p_o.min - p_a.min;
	return oracle_signs(diff_max, diff_min);
}

template <typename B, typename P>
static void check_pair(const BVH_ABB<B, P> &p_a, const BVH_ABB<B, P> &p_b) {
	CHECK(p_a.intersects(p_b) == oracle_intersects(p_a, p_b));
	CHECK(p_a.intersects_swizzled(p_b) == oracle_intersects_swizzled(p_a, p_b));
	CHECK(p_a.is_other_within(p_b) == oracle_is_other_within(p_a, p_b));
}

static real_t grid_value(RandomPCG &r_rng, int p_lo, int p_hi) {
	return (real_t)((int)r_rng.rand((uint32_t)(p_hi - p_lo + 1)) + p_lo);
}

template <typename P>
static P grid_point(RandomPCG &r_rng, int p_lo, int p_hi) {
	P pt;
	for (int axis = 0; axis < P::AXIS_COUNT; ++axis) {
		pt[axis] = grid_value(r_rng, p_lo, p_hi);
	}
	return pt;
}

// A box on the integer grid, so faces touch; every 17th box has zero size.
template <typename B, typename P>
static B grid_box(RandomPCG &r_rng, int p_range, int p_max_size, int p_index) {
	B box;
	box.position = grid_point<P>(r_rng, -p_range, p_range);
	box.size = grid_point<P>(r_rng, 0, p_max_size);
	if (p_index % 17 == 0) {
		box.size = P();
	}
	return box;
}

// Special and ordinary values, placed in single fields of two zero boxes, so the tests' differences are these
// values, their negations and their pairwise differences (inf - inf, NaN, a denormal against zero).
static const real_t special_values[] = {
	(real_t)0.0,
	(real_t)-0.0,
	std::numeric_limits<real_t>::infinity(),
	-std::numeric_limits<real_t>::infinity(),
	std::copysign(std::numeric_limits<real_t>::quiet_NaN(), (real_t)1.0),
	std::copysign(std::numeric_limits<real_t>::quiet_NaN(), (real_t)-1.0),
	std::numeric_limits<real_t>::denorm_min(),
	-std::numeric_limits<real_t>::denorm_min(),
	(real_t)FLT_MAX,
	(real_t)-FLT_MAX,
	(real_t)1.0,
	(real_t)-1.0,
	(real_t)2.5,
};

template <typename B, typename P>
static int check_crafted() {
	int cases = 0;
	for (int axis = 0; axis < P::AXIS_COUNT; ++axis) {
		for (const real_t v1 : special_values) {
			for (const real_t v2 : special_values) {
				for (int fields = 0; fields < 4; fields++) {
					BVH_ABB<B, P> a;
					a.min = P();
					a.neg_max = P();
					BVH_ABB<B, P> b = a;
					((fields & 1) ? a.neg_max : a.min)[axis] = v1;
					((fields & 2) ? b.neg_max : b.min)[axis] = v2;
					// Both directions.
					check_pair(a, b);
					check_pair(b, a);
					P pt;
					pt[axis] = v2;
					CHECK(a.intersects_point(pt) == oracle_intersects_point(a, pt));
					cases += 2;
				}
			}
		}
	}
	return cases;
}

template <typename B, typename P>
static void check_random_pairs(uint64_t p_seed) {
	RandomPCG rng(p_seed);
	for (int i = 0; i < 2000; i++) {
		BVH_ABB<B, P> a;
		BVH_ABB<B, P> b;
		a.from(grid_box<B, P>(rng, 4, 3, i));
		b.from(grid_box<B, P>(rng, 4, 3, i + 1));
		check_pair(a, b);
		const P pt = grid_point<P>(rng, -5, 5);
		CHECK(a.intersects_point(pt) == oracle_intersects_point(a, pt));
	}
}

TEST_CASE("[Fork][BVH] Box tests match a std::signbit oracle") {
	int cases = check_crafted<AABB, Vector3>();
	cases += check_crafted<Rect2, Vector2>();
	check_random_pairs<AABB, Vector3>(0x5eed3d);
	check_random_pairs<Rect2, Vector2>(0x5eed2d);
	MESSAGE("BVH oracle cases=", cases);
	CHECK(cases >= 40);
}

static uint64_t fnv1a(uint64_t p_hash, uint32_t p_value) {
	for (int i = 0; i < 4; i++) {
		p_hash ^= (p_value >> (i * 8)) & 0xff;
		p_hash *= 1099511628211ULL;
	}
	return p_hash;
}

// Upstream's BVH_DummyPairTestFunction names its check user_collision_check(), but BVH_Manager::_collide() calls
// user_pair_check(), so the dummy does not compile with update(). These accept every pair and every hit, as the
// dummies mean to; USE_PAIRS is false, so neither is called.
struct AcceptPairs {
	static bool user_pair_check(const int *p_a, const int *p_b) { return true; }
};

struct AcceptCullHits {
	static bool user_cull_check(const int *p_a, const int *p_b) { return true; }
};

template <typename B, typename P>
using CullManager = BVH_Manager<int, 1, false, 128, AcceptPairs, AcceptCullHits, B, P>;

// Builds a BVH of p_count grid boxes (create only: item_move may expand a box), culls p_queries boxes and compares
// each sorted result with a brute-force scan by the leaf loop's swizzled test. Returns the FNV-1a hash of the
// unsorted results (count, then ids) in query order.
template <typename B, typename P>
static uint64_t check_cull(int p_count, int p_queries, uint64_t p_seed) {
	RandomPCG rng(p_seed);
	const int range = p_count >= 1000 ? 24 : 8;

	LocalVector<int> ids;
	ids.resize(p_count);
	LocalVector<BVH_ABB<B, P>> abbs;
	abbs.resize(p_count);
	CullManager<B, P> bvh;
	for (int i = 0; i < p_count; i++) {
		ids[i] = i;
		const B box = grid_box<B, P>(rng, range, 3, i);
		abbs[i].from(box);
		bvh.create(&ids[i], true, 0, 1, box);
	}
	bvh.update();

	LocalVector<int *> results;
	results.resize(p_count + 1);
	uint64_t hash = 14695981039346656037ULL;
	int mismatches = 0;
	int total_hits = 0;
	for (int q = 0; q < p_queries; q++) {
		const B query = grid_box<B, P>(rng, range, 10, q + 1);
		const int found = bvh.cull_aabb(query, results.ptr(), p_count + 1, nullptr);
		if (p_count == 0) {
			CHECK(found == 0);
		}

		LocalVector<int> got;
		hash = fnv1a(hash, (uint32_t)found);
		for (int k = 0; k < found; k++) {
			got.push_back(*results[k]);
			hash = fnv1a(hash, (uint32_t)*results[k]);
		}
		got.sort();
		total_hits += found;

		BVH_ABB<B, P> query_abb;
		query_abb.from(query);
		BVH_ABB<B, P> tester;
		tester.min = -query_abb.neg_max;
		tester.neg_max = -query_abb.min;
		LocalVector<int> expected;
		for (int i = 0; i < p_count; i++) {
			if (oracle_intersects_swizzled(tester, abbs[i])) {
				expected.push_back(i);
			}
		}

		bool same = got.size() == expected.size();
		for (uint32_t k = 0; same && k < got.size(); k++) {
			same = got[k] == expected[k];
		}
		if (!same) {
			mismatches++;
		}
	}
	CHECK_MESSAGE(mismatches == 0, "items=", p_count, " mismatching queries=", mismatches);
	if (p_count >= 128) {
		// Not a vacuous pass: the larger trees must return hits.
		CHECK(total_hits > 0);
	}
	return hash;
}

TEST_CASE("[Fork][BVH] Cull matches brute force") {
	const int counts[] = { 0, 1, 128, 129 };
	for (const int count : counts) {
		const int queries = count == 0 ? 5 : 200;
		check_cull<AABB, Vector3>(count, queries, 0x3d00 + count);
		check_cull<Rect2, Vector2>(count, queries, 0x2d00 + count);
	}
	const uint64_t hash_3d = check_cull<AABB, Vector3>(2000, 200, 0x3d2000);
	const uint64_t hash_2d = check_cull<Rect2, Vector2>(2000, 200, 0x2d2000);
	MESSAGE("BVH cull sequence 3D=", String::num_uint64(hash_3d, 16), " 2D=", String::num_uint64(hash_2d, 16));
}

#if FORK_BACKEND_BVH_SIGN
template <typename F>
static void check_sign_helper() {
	const F values[] = {
		F(0),
		std::numeric_limits<F>::infinity(),
		std::numeric_limits<F>::quiet_NaN(),
		std::numeric_limits<F>::denorm_min(),
		std::numeric_limits<F>::max(),
		F(1),
	};
	for (const F value : values) {
		const F positive = std::copysign(value, F(1));
		const F negative = std::copysign(value, F(-1));
		CHECK(BVH_ABB<>::_sign_bit(positive) == std::signbit(positive));
		CHECK(BVH_ABB<>::_sign_bit(negative) == std::signbit(negative));
		CHECK(!BVH_ABB<>::_sign_bit(positive));
		CHECK(BVH_ABB<>::_sign_bit(negative));
	}
}

// The inline sign test (FORK_BACKEND_BVH_SIGN) must answer as std::signbit for every value, -0 and NaN
// included. The double instance covers precision=double builds without building one.
TEST_CASE("[Fork][BVH] Sign helper matches std::signbit") {
	check_sign_helper<float>();
	check_sign_helper<double>();
}
#endif // FORK_BACKEND_BVH_SIGN

} // namespace TestForkBVHCull
