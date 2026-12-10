/**************************************************************************/
/*  test_jolt_2d_lifecycle.h                                              */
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

#include "test_jolt_2d_helpers.h"

// Freeing objects in any order leaves nothing pointing at them (PLAN-B 12, lifecycle). Owned by WP1.
namespace TestJolt2DLifecycle {

using namespace TestJolt2D;

TEST_CASE("[Modules][JoltPhysics2D] Freeing a body removes it from other bodies' collision exceptions") {
	ServerScope scope;

	const RID box_shape = scope.rectangle(Vector2(10, 10));
	const RID keeper = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, 0)), box_shape);
	const RID freed = scope.server->body_create();
	scope.server->body_set_space(freed, scope.space);

	scope.server->body_add_collision_exception(keeper, freed);
	scope.server->body_add_collision_exception(freed, keeper);

	scope.server->free_rid(freed);

	List<RID> exceptions;
	scope.server->body_get_collision_exceptions(keeper, &exceptions);
	CHECK(exceptions.is_empty());
}

TEST_CASE("[Modules][JoltPhysics2D] A collision exception added twice is one exception") {
	ServerScope scope;

	const RID keeper = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(), scope.rectangle(Vector2(10, 10)));
	const RID freed = scope.server->body_create();
	scope.server->body_set_space(freed, scope.space);

	scope.server->body_add_collision_exception(keeper, freed);
	scope.server->body_add_collision_exception(keeper, freed);

	List<RID> exceptions;
	scope.server->body_get_collision_exceptions(keeper, &exceptions);
	CHECK(exceptions.size() == 1);

	SUBCASE("Removing it once leaves none") {
		scope.server->body_remove_collision_exception(keeper, freed);
		scope.server->free_rid(freed);
	}

	SUBCASE("Freeing the excepted body leaves none") {
		scope.server->free_rid(freed);
	}

	exceptions.clear();
	scope.server->body_get_collision_exceptions(keeper, &exceptions);
	CHECK(exceptions.is_empty());
}

TEST_CASE("[Modules][JoltPhysics2D] Freeing a space before its bodies and joints leaves them usable") {
	ServerScope scope;

	const RID other_space = scope.server->space_create();
	scope.server->space_set_active(other_space, true);

	const RID box_shape = scope.rectangle(Vector2(10, 10));
	const RID body_a = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, 0)), box_shape);
	const RID body_b = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(40, 0)), box_shape);
	scope.server->body_set_space(body_a, other_space);
	scope.server->body_set_space(body_b, other_space);

	const RID joint = scope.server->joint_create();
	scope.server->joint_make_pin(joint, Vector2(20, 0), body_a, body_b);
	scope.step(2);

	scope.server->free_rid(other_space);

	CHECK(scope.server->body_get_space(body_a) == RID());
	CHECK(scope.server->body_get_space(body_b) == RID());

	// The joint and the bodies still answer, and joining a live space again works.
	scope.server->joint_set_param(joint, PS2DE::JOINT_PARAM_BIAS, real_t(0.0));
	scope.server->body_set_space(body_a, scope.space);
	scope.step(2);
	CHECK(scope.server->body_get_space(body_a) == scope.space);

	scope.server->free_rid(joint);
}

} // namespace TestJolt2DLifecycle
