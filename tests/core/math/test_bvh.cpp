/**************************************************************************/
/*  test_bvh.cpp                                                          */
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

TEST_FORCE_LINK(test_bvh)

#include "core/math/bvh.h"

namespace TestBVH {

// BVH_Manager compiles its pairing and cull-filter calls whatever USE_PAIRS is, and the default BVH_Dummy*
// functions do not match those calls, so every user supplies its own (as the physics and rendering trees do).
template <typename T>
class TestPairFunction {
public:
	static bool user_pair_check(const T *, const T *) { return true; }
};

template <typename T>
class TestCullFunction {
public:
	static bool user_cull_check(const T *, const T *) { return true; }
};

typedef BVH_Manager<int, 1, false, 32, TestPairFunction<int>, TestCullFunction<int>> TestBVHManager;

static int cull_box(TestBVHManager &p_bvh, const Vector3 &p_position, int **r_results, int p_max) {
	return p_bvh.cull_aabb(AABB(p_position - Vector3(0.5, 0.5, 0.5), Vector3(2, 2, 2)), r_results, p_max, nullptr);
}

TEST_CASE("[BVH] state_restore returns the tree to the state state_save took") {
	TestBVHManager bvh;
	int a = 1;
	int b = 2;
	int c = 3;
	const BVHHandle handle_a = bvh.create(&a, true, 0, 1, AABB(Vector3(0, 0, 0), Vector3(1, 1, 1)));
	const BVHHandle handle_b = bvh.create(&b, true, 0, 1, AABB(Vector3(10, 0, 0), Vector3(1, 1, 1)));
	bvh.update();

	TestBVHManager::StateTree saved_tree;
	LocalVector<BVHHandle> saved_changed_items;
	uint32_t saved_tick = 0;
	bvh.state_save(saved_tree, saved_changed_items, saved_tick);

	bvh.move(handle_a, AABB(Vector3(20, 0, 0), Vector3(1, 1, 1)));
	bvh.erase(handle_b);
	bvh.create(&c, true, 0, 1, AABB(Vector3(0, 0, 0), Vector3(1, 1, 1)));
	bvh.update();

	int *results[4] = {};
	REQUIRE(cull_box(bvh, Vector3(0, 0, 0), results, 4) == 1);
	CHECK(results[0] == &c);

	bvh.state_restore(std::move(saved_tree), saved_changed_items, saved_tick);

	REQUIRE(cull_box(bvh, Vector3(0, 0, 0), results, 4) == 1);
	CHECK(results[0] == &a);
	REQUIRE(cull_box(bvh, Vector3(10, 0, 0), results, 4) == 1);
	CHECK(results[0] == &b);
	CHECK(cull_box(bvh, Vector3(20, 0, 0), results, 4) == 0);
	CHECK(bvh.get(handle_a) == &a);
	CHECK(bvh.get(handle_b) == &b);

	// The restored tree keeps working: a later move is found where it went.
	bvh.move(handle_b, AABB(Vector3(30, 0, 0), Vector3(1, 1, 1)));
	bvh.update();
	CHECK(cull_box(bvh, Vector3(10, 0, 0), results, 4) == 0);
	REQUIRE(cull_box(bvh, Vector3(30, 0, 0), results, 4) == 1);
	CHECK(results[0] == &b);
}

} // namespace TestBVH
