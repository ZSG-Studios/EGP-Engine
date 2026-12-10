/**************************************************************************/
/*  test_jolt_2d_contacts.h                                               */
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

// Solver contacts stay in the 2D plane (PLAN-B 12, deep in-plane overlap). Owned by WP1.
namespace TestJolt2DContacts {

using namespace TestJolt2D;

TEST_CASE("[Modules][JoltPhysics2D] Bodies overlapping deeper than the shape thickness separate in the plane") {
	// Shapes are prisms 2 * shape_half_depth = 2 m = 200 px thick. These 300 px boxes overlap by 250 px in the plane, so
	// Jolt alone would resolve the overlap along Z, where the bodies cannot move, and they would stay inside each other.
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");

	const RID box_shape = scope.rectangle(Vector2(150, 150));
	const RID left = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, 0)), box_shape);
	const RID right = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(50, 0)), box_shape);

	scope.step(120);

	const Vector2 left_position = scope.get_transform(left).get_origin();
	const Vector2 right_position = scope.get_transform(right).get_origin();

	// Separated along X, up to the penetration slop (0.5 px), with no drift along Y.
	CHECK(right_position.x - left_position.x > real_t(298.0));
	CHECK(is_near(left_position.y, real_t(0.0), real_t(1.0)));
	CHECK(is_near(right_position.y, real_t(0.0), real_t(1.0)));
}

TEST_CASE("[Modules][JoltPhysics2D] A pair that starts colliding is pushed apart on the next steps, even after sleeping") {
	// A still box overlaps a static floor by 10 px but does not collide with it, and falls asleep (no gravity). Then the
	// pair starts to collide. Godot pushes the box out on the following steps; a cached "no collision" or a sleeping
	// box would leave it inside.
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");

	const RID floor = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)), scope.rectangle(Vector2(200, 20)));
	const Transform2D box_start(real_t(0.0), Vector2(0, -30));
	const RID box_shape = scope.rectangle(Vector2(20, 20));

	SUBCASE("The box's mask starts to include the floor") {
		const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, box_start, box_shape);
		scope.server->body_set_collision_mask(box, 0);
		scope.step(90);
		CHECK(is_near(scope.get_transform(box).get_origin().y, real_t(-30.0), real_t(0.01)));

		scope.server->body_set_collision_mask(box, 1);
		scope.step(30);
		CHECK(scope.get_transform(box).get_origin().y < real_t(-39.0));
	}

	SUBCASE("The floor's layer starts to match the box's mask") {
		// The test of a departure from Godot (X103/X104, COMPAT_OVERLOADS.md): Godot would leave the sleeping box inside the
		// floor, since a static floor's layer change wakes only bodies in its constraint list. Jolt 2D wakes the bodies in
		// the floor's bounds, so the rechecked pair is resolved.
		const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, box_start, box_shape);
		scope.server->body_set_collision_layer(floor, 2);
		scope.server->body_set_collision_mask(floor, 0);
		scope.step(90);
		CHECK(is_near(scope.get_transform(box).get_origin().y, real_t(-30.0), real_t(0.01)));

		scope.server->body_set_collision_layer(floor, 1);
		scope.step(30);
		CHECK(scope.get_transform(box).get_origin().y < real_t(-39.0));
	}

	SUBCASE("A collision exception between them is removed") {
		const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, box_start, box_shape);
		scope.server->body_add_collision_exception(box, floor);
		scope.step(90);
		CHECK(is_near(scope.get_transform(box).get_origin().y, real_t(-30.0), real_t(0.01)));

		scope.server->body_remove_collision_exception(box, floor);
		scope.step(30);
		CHECK(scope.get_transform(box).get_origin().y < real_t(-39.0));
	}

	SUBCASE("The box turns from kinematic to rigid") {
		const RID box = scope.add_body(PS2DE::BODY_MODE_KINEMATIC, box_start, box_shape);
		scope.step(90);
		CHECK(is_near(scope.get_transform(box).get_origin().y, real_t(-30.0), real_t(0.01)));

		scope.server->body_set_mode(box, PS2DE::BODY_MODE_RIGID);
		scope.step(30);
		CHECK(scope.get_transform(box).get_origin().y < real_t(-39.0));
	}
}

TEST_CASE("[Modules][JoltPhysics2D] A sleeping body that starts reporting contacts reports them once it wakes, as in Godot") {
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");
	scope.set_default_area(Vector2(0, 1), real_t(980.0), real_t(0.0), real_t(0.0));

	scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)), scope.rectangle(Vector2(200, 20)));
	const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, -40)), scope.rectangle(Vector2(20, 20)));

	// Settle and fall asleep without reporting, so Jolt has a cached pair from before reporting was on.
	scope.step(120);

	REQUIRE_OR_RETURN(static_cast<bool>(scope.server->body_get_state(box, PS2DE::BODY_STATE_SLEEPING)), "The body should be asleep.");

	// GodotBody2D::set_max_contacts_reported wakes only a kinematic body: a sleeping rigid one stays asleep and reports
	// nothing.
	scope.server->body_set_max_contacts_reported(box, 4);
	scope.step();
	CHECK(static_cast<bool>(scope.server->body_get_state(box, PS2DE::BODY_STATE_SLEEPING)));

	PhysicsDirectBodyState2D *state = scope.server->body_get_direct_state(box);
	REQUIRE_OR_RETURN(state != nullptr, "The body has no direct state.");
	CHECK(state->get_contact_count() == 0);

	// Woken, it reports its contacts on the next step.
	scope.server->body_set_state(box, PS2DE::BODY_STATE_SLEEPING, false);
	scope.step();
	CHECK(state->get_contact_count() > 0);
}

TEST_CASE("[Modules][JoltPhysics2D] Setting the contact count clears the reported contacts, even to the same count") {
	// GodotBody2D::set_max_contacts_reported always clears the contacts until the next step.
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");
	scope.set_default_area(Vector2(0, 1), real_t(980.0), real_t(0.0), real_t(0.0));

	scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)), scope.rectangle(Vector2(200, 20)));
	const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, -40)), scope.rectangle(Vector2(20, 20)));
	scope.server->body_set_max_contacts_reported(box, 4);
	scope.step(5);

	PhysicsDirectBodyState2D *state = scope.server->body_get_direct_state(box);
	REQUIRE_OR_RETURN(state != nullptr, "The body has no direct state.");
	REQUIRE_OR_RETURN(state->get_contact_count() > 0, "The body should report a contact.");

	scope.server->body_set_max_contacts_reported(box, 4);
	CHECK(state->get_contact_count() == 0);

	scope.step();
	CHECK(state->get_contact_count() > 0);
}

TEST_CASE("[Modules][JoltPhysics2D] Setting a sleeping kinematic body's contact count wakes it") {
	// GodotBody2D::set_max_contacts_reported wakes a kinematic body for any non-zero count. Godot ignores the SLEEPING
	// state for kinematic bodies: one sleeps only when GodotBody2D::integrate_velocities finds it still and reporting no
	// contacts. A kinematic body that reports contacts never sleeps, so setting its count again has nothing to wake.
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");
	const RID box = scope.add_body(PS2DE::BODY_MODE_KINEMATIC, Transform2D(real_t(0.0), Vector2(0, -40)), scope.rectangle(Vector2(20, 20)));
	scope.step(2);
	REQUIRE_OR_RETURN(static_cast<bool>(scope.server->body_get_state(box, PS2DE::BODY_STATE_SLEEPING)), "A still kinematic body that reports no contacts should be asleep.");

	scope.server->body_set_max_contacts_reported(box, 4);
	CHECK_FALSE(static_cast<bool>(scope.server->body_get_state(box, PS2DE::BODY_STATE_SLEEPING)));
}

TEST_CASE("[Modules][JoltPhysics2D] A body sliding across the seam between two coplanar boxes catches no more than in Godot") {
	// Two boxes side by side are not one flat floor in Godot either: its circle-against-rectangle test also tries the axis
	// to the rectangle's nearest corner (get_circle_axis, godot_collision_solver_2d_sat.cpp:662 and :669 before
	// 858acc2f0 removed it), so near the seam the contact normal tilts and a circle sliding at 200 px/s loses about
	// 8 px/s: the usual catching at tile seams. This checks the adapter does no worse: the circle crosses, keeps going
	// forwards, loses at most 10 px/s and never lifts more than 1 px off the floor.
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");
	scope.set_default_area(Vector2(0, 1), real_t(980.0), real_t(0.0), real_t(0.0));

	// Floor top at y = 0, the seam at x = 0.
	const RID floor_half = scope.rectangle(Vector2(100, 20));
	const RID left = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(-100, 20)), floor_half);
	const RID right = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(100, 20)), floor_half);
	const RID circle = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(-60, -10)), scope.circle(real_t(10.0)));
	for (const RID &body : { left, right, circle }) {
		scope.server->body_set_param(body, PS2DE::BODY_PARAM_FRICTION, real_t(0.0));
	}
	scope.server->body_set_state(circle, PS2DE::BODY_STATE_CAN_SLEEP, false);
	scope.server->body_set_state(circle, PS2DE::BODY_STATE_LINEAR_VELOCITY, Vector2(200, 0));

	// 0.6 s at 200 px/s: the circle crosses the seam at about 0.3 s. y grows downwards, so the highest point reached is
	// the smallest y.
	real_t highest = real_t(-10.0);
	real_t slowest = real_t(200.0);
	for (int i = 0; i < 36; i++) {
		scope.step();
		highest = MIN(highest, scope.get_transform(circle).get_origin().y);
		slowest = MIN(slowest, scope.get_linear_velocity(circle).x);
	}

	const Vector2 position = scope.get_transform(circle).get_origin();
	const Vector2 velocity = scope.get_linear_velocity(circle);
	CAPTURE(position);
	CAPTURE(velocity);
	CAPTURE(highest);
	CAPTURE(slowest);
	CHECK(position.x > real_t(20.0)); // Past the seam by more than its radius.
	CHECK(slowest > real_t(190.0)); // Never stopped or reversed, and lost at most 10 px/s.
	CHECK(velocity.x > real_t(190.0));
	CHECK(highest > real_t(-11.0)); // Never more than 1 px above its resting height.
}

TEST_CASE("[Modules][JoltPhysics2D] A rigid body held just above a floor reports no contacts") {
	// Godot reports a contact only where its collision solver finds the shapes touching. A box 0.15 px above the floor,
	// half the default 0.3 px contact max allowed penetration, does not touch it, so it reports none (da9d701d9; with
	// only 01daef0e5 the adapter reported Jolt's speculative contacts here).
	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");

	// Floor top at y = 0; gravity stays 0, so the box stays where it is put.
	scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 20)), scope.rectangle(Vector2(200, 20)));
	const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, real_t(-20.15))), scope.rectangle(Vector2(20, 20)));
	scope.server->body_set_max_contacts_reported(box, 4);
	scope.step(2);

	PhysicsDirectBodyState2D *state = scope.server->body_get_direct_state(box);
	REQUIRE_OR_RETURN(state != nullptr, "The body has no direct state.");
	const Vector2 position = scope.get_transform(box).get_origin();
	CAPTURE(position);
	CHECK(state->get_contact_count() == 0);
}

TEST_CASE("[Modules][JoltPhysics2D] A box that falls onto a floor and settles reports its contact, also far from the origin") {
	// A resting contact is reported as in Godot (01daef0e5), and the touching tolerance grows with the distance from
	// the origin, where float positions are coarser (3b2941893).
	real_t x = real_t(0.0);
	SUBCASE("At the origin") {
		x = real_t(0.0);
	}
	SUBCASE("100000 px from the origin") {
		x = real_t(100000.0);
	}

	ServerScope scope;
	REQUIRE_OR_RETURN(scope.server != nullptr, "The Jolt Physics 2D server is not registered.");
	scope.set_default_area(Vector2(0, 1), real_t(980.0), real_t(0.0), real_t(0.0));

	// Floor top at y = 0; the box starts 5 px above it.
	const RID floor = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(x, 20)), scope.rectangle(Vector2(200, 20)));
	const RID box = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(x, -25)), scope.rectangle(Vector2(20, 20)));
	scope.server->body_set_max_contacts_reported(box, 4);
	scope.step(60);

	PhysicsDirectBodyState2D *state = scope.server->body_get_direct_state(box);
	REQUIRE_OR_RETURN(state != nullptr, "The body has no direct state.");
	const Vector2 position = scope.get_transform(box).get_origin();
	const int contact_count = state->get_contact_count();
	CAPTURE(position);
	CAPTURE(contact_count);
	REQUIRE_OR_RETURN(contact_count >= 1, "The settled box reports no contact.");
	CHECK(state->get_contact_collider(0) == floor);
}

} // namespace TestJolt2DContacts
