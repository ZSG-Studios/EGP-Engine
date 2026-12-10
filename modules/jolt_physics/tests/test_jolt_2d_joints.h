/**************************************************************************/
/*  test_jolt_2d_joints.h                                                 */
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

#include "core/templates/list.h"

// T-J1 … T-J6 (PLAN-B 9.1): pin, groove and damped spring joints. Owned by WP3.
// Most bodies have no shapes, so mass and inertia are set directly and nothing collides; T-J5b uses
// circle shapes.
namespace TestJolt2DJoints {

using namespace TestJolt2D;

// A joint RID freed before the bodies it connects (it is declared after the ServerScope, so it goes first).
class JointScope {
	PhysicsServer2D *server = nullptr;

public:
	RID rid;

	explicit JointScope(PhysicsServer2D *p_server) :
			server(p_server), rid(p_server->joint_create()) {}

	void release() {
		if (rid.is_valid()) {
			server->free_rid(rid);
			rid = RID();
		}
	}

	~JointScope() { release(); }
};

inline RID add_rigid(ServerScope &p_scope, const Transform2D &p_transform, real_t p_mass, real_t p_inertia) {
	const RID body = p_scope.add_body(PS2DE::BODY_MODE_RIGID, p_transform);
	p_scope.server->body_set_param(body, PS2DE::BODY_PARAM_MASS, p_mass);
	p_scope.server->body_set_param(body, PS2DE::BODY_PARAM_INERTIA, p_inertia);
	p_scope.server->body_set_state(body, PS2DE::BODY_STATE_CAN_SLEEP, false);
	return body;
}

inline void set_velocity(ServerScope &p_scope, RID p_body, const Vector2 &p_linear, real_t p_angular) {
	p_scope.server->body_set_state(p_body, PS2DE::BODY_STATE_LINEAR_VELOCITY, p_linear);
	p_scope.server->body_set_state(p_body, PS2DE::BODY_STATE_ANGULAR_VELOCITY, p_angular);
}

inline int count_exceptions(PhysicsServer2D *p_server, RID p_body, RID p_other) {
	List<RID> exceptions;
	p_server->body_get_collision_exceptions(p_body, &exceptions);

	int count = 0;
	for (const RID &exception : exceptions) {
		if (exception == p_other) {
			count++;
		}
	}
	return count;
}

// Records the times at which a sampled value crosses a level, interpolated between steps.
class CrossingRecorder {
	double level = 0.0;
	double previous = 0.0;
	bool has_previous = false;

public:
	LocalVector<double> times;

	explicit CrossingRecorder(double p_level) :
			level(p_level) {}

	void sample(double p_time, double p_value) {
		const double value = p_value - level;
		if (has_previous && (previous > 0.0) != (value > 0.0)) {
			const double step = static_cast<double>(STEP);
			times.push_back(p_time - step + step * previous / (previous - value));
		}
		previous = value;
		has_previous = true;
	}

	// Two crossings per period.
	double get_period() const {
		const uint32_t last = times.size() - 1;
		return 2.0 * (times[last] - times[0]) / static_cast<double>(last);
	}
};

TEST_CASE("[Modules][JoltPhysics2D] T-J1 A pendulum pinned to the world swings with the analytic period") {
	ServerScope scope;
	scope.set_default_area(Vector2(0, 1), real_t(980.0), real_t(0.0), real_t(0.0));

	// A small heavy bob: its own inertia is tiny next to m*L^2, and the period uses both (physical pendulum).
	const double length = 200.0;
	const double mass = 1.0;
	const double inertia = 1.0;
	const double start_angle = 0.1;
	const Vector2 pivot(300, 100);
	const Vector2 start = pivot + Vector2(static_cast<real_t>(Math::sin(start_angle) * length), static_cast<real_t>(Math::cos(start_angle) * length));

	const RID bob = add_rigid(scope, Transform2D(real_t(0.0), start), static_cast<real_t>(mass), static_cast<real_t>(inertia));

	JointScope joint(scope.server);
	scope.server->joint_make_pin(joint.rid, pivot, bob, RID());

	CrossingRecorder recorder(pivot.x);
	double max_length_error = 0.0;

	for (int i = 1; i <= 60 * 10 && recorder.times.size() < 7; i++) {
		scope.step();

		const Vector2 position = scope.get_transform(bob).get_origin();
		recorder.sample(static_cast<double>(i) * static_cast<double>(STEP), position.x);
		max_length_error = MAX(max_length_error, Math::abs(static_cast<double>(position.distance_to(pivot)) - length));
	}

	REQUIRE(recorder.times.size() >= 7);

	const double expected_period = Math::TAU * Math::sqrt((inertia + mass * length * length) / (mass * 980.0 * length));
	CHECK(Math::abs(recorder.get_period() / expected_period - 1.0) < 0.02);
	CHECK(max_length_error < 1.0);
}

// A static body A at the pin and a rigid body B hanging 100 px below it, both turned by `p_start_rotation`, with
// angular limits [-0.3, 0.5]. B swinging about the pin turns by the same angle as the line from A's origin to B's,
// which is the angle GodotPinJoint2D limits, so both definitions agree here.
struct PinLimitScene {
	ServerScope scope;
	real_t start_rotation = real_t(0.0);
	Vector2 arm_vector;
	RID body_a;
	RID body_b;
	JointScope joint;

	explicit PinLimitScene(real_t p_start_rotation) :
			start_rotation(p_start_rotation),
			arm_vector(Vector2(0, 100).rotated(p_start_rotation)),
			joint(scope.server) {
		body_a = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(start_rotation, Vector2()));
		body_b = add_rigid(scope, Transform2D(start_rotation, arm_vector), real_t(1.0), real_t(1.0));

		scope.server->joint_make_pin(joint.rid, Vector2(), body_a, body_b);
		scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_LIMIT_LOWER, real_t(-0.3));
		scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_LIMIT_UPPER, real_t(0.5));
		scope.server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED, true);
	}

	// B's rotation relative to A since the joint was made.
	real_t get_relative_angle() const {
		return Math::angle_difference(start_rotation, scope.get_transform(body_b).get_rotation());
	}

	// Spins B about the pin at `p_omega` (rigid motion, v = omega x r) and returns the extreme relative angle reached.
	real_t spin(real_t p_omega, int p_steps) {
		const Vector2 arm = scope.get_transform(body_b).get_origin();
		set_velocity(scope, body_b, Vector2(-p_omega * arm.y, p_omega * arm.x), p_omega);

		real_t extreme = real_t(0.0);
		for (int i = 0; i < p_steps; i++) {
			scope.step();
			extreme = p_omega > real_t(0.0) ? MAX(extreme, get_relative_angle()) : MIN(extreme, get_relative_angle());
		}
		return extreme;
	}
};

TEST_CASE("[Modules][JoltPhysics2D] T-J2 Pin angular limits hold body B, with GodotPinJoint2D's sign") {
	// One step at 1 rad/s turns 1/60 rad, so a limit may be passed by that much before it acts.
	const real_t overshoot = real_t(0.03);
	const real_t start_rotations[] = { real_t(0.0), real_t(0.7) };

	SUBCASE("The limits read back") {
		PinLimitScene scene(real_t(0.0));

		CHECK(scene.scope.server->pin_joint_get_param(scene.joint.rid, PS2DE::PIN_JOINT_LIMIT_LOWER) == doctest::Approx(-0.3));
		CHECK(scene.scope.server->pin_joint_get_param(scene.joint.rid, PS2DE::PIN_JOINT_LIMIT_UPPER) == doctest::Approx(0.5));
		CHECK(scene.scope.server->pin_joint_get_flag(scene.joint.rid, PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED));
	}

	SUBCASE("A positive swing stops at the upper limit") {
		for (const real_t start_rotation : start_rotations) {
			PinLimitScene scene(start_rotation);

			CHECK(scene.spin(real_t(1.0), 120) < real_t(0.5) + overshoot);
			CHECK(is_near(scene.get_relative_angle(), real_t(0.5), real_t(0.02)));

			// A positive angle is a positive 2D rotation, as in GodotPinJoint2D: B's origin has turned the same way
			// about A's.
			const Vector2 expected_position = Vector2(0, 100).rotated(start_rotation + real_t(0.5));
			CHECK(is_near(scene.scope.get_transform(scene.body_b).get_origin(), expected_position, real_t(2.0)));
		}
	}

	SUBCASE("A negative swing stops at the lower limit") {
		for (const real_t start_rotation : start_rotations) {
			PinLimitScene scene(start_rotation);

			CHECK(scene.spin(real_t(-1.0), 120) > real_t(-0.3) - overshoot);
			CHECK(is_near(scene.get_relative_angle(), real_t(-0.3), real_t(0.02)));
		}
	}

	SUBCASE("Changing a limit keeps the angle's zero at the rotation when the joint was made") {
		for (const real_t start_rotation : start_rotations) {
			PinLimitScene scene(start_rotation);
			scene.spin(real_t(1.0), 120);

			scene.scope.server->pin_joint_set_param(scene.joint.rid, PS2DE::PIN_JOINT_LIMIT_UPPER, real_t(1.0));

			CHECK(scene.spin(real_t(1.0), 120) < real_t(1.0) + overshoot);
			CHECK(is_near(scene.get_relative_angle(), real_t(1.0), real_t(0.02)));
		}
	}

	SUBCASE("Disabled limits let B swing past them") {
		PinLimitScene scene(real_t(0.0));
		scene.scope.server->pin_joint_set_flag(scene.joint.rid, PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED, false);

		CHECK(scene.spin(real_t(1.0), 60) > real_t(0.9));
	}

	SUBCASE("With the pin between the origins the limit holds B's rotation, not the angle of the origin line") {
		// Here the two definitions differ: B turns about a pin halfway along the 100 px arm, so the line from A's
		// origin to B's turns by about half of B's rotation. GodotPinJoint2D limits that line and would let B turn to
		// about 1.0 rad; this adapter limits B's rotation relative to A, as Jolt's hinge does, and stops it at 0.5.
		ServerScope scope;
		const Vector2 pin(0, 50);
		const RID body_a = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D());
		const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(0, 100)), real_t(1.0), real_t(1.0));

		JointScope joint(scope.server);
		scope.server->joint_make_pin(joint.rid, pin, body_a, body_b);
		scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_LIMIT_LOWER, real_t(-0.3));
		scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_LIMIT_UPPER, real_t(0.5));
		scope.server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED, true);

		// Spin B about the pin at 1 rad/s (rigid motion, v = omega x r with r from the pin).
		const Vector2 arm = Vector2(0, 100) - pin;
		set_velocity(scope, body_b, Vector2(-arm.y, arm.x), real_t(1.0));
		scope.step(120);

		const Transform2D transform_b = scope.get_transform(body_b);
		CHECK(is_near(transform_b.get_rotation(), real_t(0.5), real_t(0.02)));
		CHECK(is_near(transform_b.get_origin(), pin + arm.rotated(real_t(0.5)), real_t(2.0)));

		// The origin line has turned by about 0.25 rad, well inside the limits Godot would apply to it.
		const real_t line_angle = Math::angle_difference(Vector2(0, 100).angle(), transform_b.get_origin().angle());
		CHECK(is_near(line_angle, real_t(0.25), real_t(0.02)));
	}
}

TEST_CASE("[Modules][JoltPhysics2D] T-J3 A groove keeps B's anchor on the segment, clamps at its ends and lets B rotate") {
	ServerScope scope;

	const RID body_a = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)));

	SUBCASE("Horizontal groove") {
		const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(50, 0)), real_t(1.0), real_t(1.0));

		JointScope joint(scope.server);
		scope.server->joint_make_groove(joint.rid, Vector2(0, 0), Vector2(200, 0), Vector2(50, 0), body_a, body_b);

		SUBCASE("Sliding forward stops at the far end while B spins freely") {
			set_velocity(scope, body_b, Vector2(300, 0), real_t(2.0));

			real_t max_x = real_t(0.0);
			real_t max_abs_y = real_t(0.0);
			for (int i = 0; i < 60; i++) {
				scope.step();
				const Vector2 position = scope.get_transform(body_b).get_origin();
				max_x = MAX(max_x, position.x);
				max_abs_y = MAX(max_abs_y, Math::abs(position.y));
			}

			CHECK(max_x < real_t(201.0));
			CHECK(scope.get_transform(body_b).get_origin().x == doctest::Approx(200.0).epsilon(0.005));
			CHECK(max_abs_y < real_t(0.5));
			CHECK(is_near(scope.get_transform(body_b).get_rotation(), real_t(2.0), real_t(0.05)));
		}

		SUBCASE("Sliding back stops at the start") {
			set_velocity(scope, body_b, Vector2(-300, 0), real_t(0.0));
			scope.step(60);

			CHECK(is_near(scope.get_transform(body_b).get_origin(), Vector2(0, 0), real_t(1.0)));
		}

		SUBCASE("A push across the groove does not move the anchor off it") {
			set_velocity(scope, body_b, Vector2(0, 300), real_t(0.0));
			scope.step(30);

			CHECK(is_near(scope.get_transform(body_b).get_origin(), Vector2(50, 0), real_t(0.5)));
		}
	}

	SUBCASE("Diagonal groove") {
		const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(25, 25)), real_t(1.0), real_t(1.0));

		JointScope joint(scope.server);
		scope.server->joint_make_groove(joint.rid, Vector2(0, 0), Vector2(100, 100), Vector2(25, 25), body_a, body_b);

		set_velocity(scope, body_b, Vector2(300, 0), real_t(0.0));

		real_t max_off_line = real_t(0.0);
		for (int i = 0; i < 60; i++) {
			scope.step();
			const Vector2 position = scope.get_transform(body_b).get_origin();
			max_off_line = MAX(max_off_line, Math::abs(position.x - position.y) * static_cast<real_t>(Math::SQRT12));
		}

		CHECK(max_off_line < real_t(0.5));
		CHECK(is_near(scope.get_transform(body_b).get_origin(), Vector2(100, 100), real_t(1.0)));
	}
}

TEST_CASE("[Modules][JoltPhysics2D] T-J4 A damped spring oscillates with the analytic period and decays with damping") {
	ServerScope scope;

	const double mass = 1.0;
	const double stiffness = 20.0;
	const double rest_length = 80.0;

	const RID body_a = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)));

	// Runs a spring whose B starts 20 px beyond the rest length; returns the largest displacement in the last second.
	auto run = [&](double p_damping, CrossingRecorder &r_recorder) {
		const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(0, 100)), static_cast<real_t>(mass), real_t(1.0));

		JointScope joint(scope.server);
		scope.server->joint_make_damped_spring(joint.rid, Vector2(0, 0), Vector2(0, 100), body_a, body_b);

		// The rest length starts as the distance between the anchors, as in Godot.
		CHECK(scope.server->damped_spring_joint_get_param(joint.rid, PS2DE::DAMPED_SPRING_REST_LENGTH) == doctest::Approx(100.0));

		scope.server->damped_spring_joint_set_param(joint.rid, PS2DE::DAMPED_SPRING_STIFFNESS, static_cast<real_t>(stiffness));
		scope.server->damped_spring_joint_set_param(joint.rid, PS2DE::DAMPED_SPRING_DAMPING, static_cast<real_t>(p_damping));
		scope.server->damped_spring_joint_set_param(joint.rid, PS2DE::DAMPED_SPRING_REST_LENGTH, static_cast<real_t>(rest_length));

		CHECK(scope.server->damped_spring_joint_get_param(joint.rid, PS2DE::DAMPED_SPRING_STIFFNESS) == doctest::Approx(stiffness));
		CHECK(scope.server->damped_spring_joint_get_param(joint.rid, PS2DE::DAMPED_SPRING_DAMPING) == doctest::Approx(p_damping));
		CHECK(scope.server->damped_spring_joint_get_param(joint.rid, PS2DE::DAMPED_SPRING_REST_LENGTH) == doctest::Approx(rest_length));

		const int steps = 60 * 4;
		double late_amplitude = 0.0;
		for (int i = 1; i <= steps; i++) {
			scope.step();
			const double y = scope.get_transform(body_b).get_origin().y;
			r_recorder.sample(static_cast<double>(i) * static_cast<double>(STEP), y);

			if (i > steps - 60) {
				late_amplitude = MAX(late_amplitude, Math::abs(y - rest_length));
			}
		}

		return late_amplitude;
	};

	CrossingRecorder undamped(rest_length);
	const double undamped_amplitude = run(0.0, undamped);

	CrossingRecorder damped(rest_length);
	const double damped_amplitude = run(2.0, damped);

	REQUIRE(undamped.times.size() >= 5);
	const double expected_period = Math::TAU * Math::sqrt(mass / stiffness);
	CHECK(Math::abs(undamped.get_period() / expected_period - 1.0) < 0.03);

	// Damping c = 2 decays the amplitude as exp(-c / (2 m) * t): to about 2% after 4 s. The undamped spring only loses
	// what the solver's integration takes.
	CHECK(undamped_amplitude > 1.0);
	CHECK(damped_amplitude < 0.5 * undamped_amplitude);
}

TEST_CASE("[Modules][JoltPhysics2D] T-J5 Disabled collisions are mutual exceptions, kept across a re-make and restored on free") {
	ServerScope scope;

	const RID body_a = add_rigid(scope, Transform2D(real_t(0.0), Vector2(0, 0)), real_t(1.0), real_t(1.0));
	const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(30, 0)), real_t(1.0), real_t(1.0));
	PhysicsServer2D *server = scope.server;

	SUBCASE("Both ways, toggled, kept across a re-make, and removed on free") {
		JointScope joint(server);
		server->joint_make_pin(joint.rid, Vector2(15, 0), body_a, body_b);

		// Godot's default for a joint is to disable collisions between its bodies.
		CHECK(server->joint_is_disabled_collisions_between_bodies(joint.rid));
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 1);

		server->joint_disable_collisions_between_bodies(joint.rid, false);
		CHECK_FALSE(server->joint_is_disabled_collisions_between_bodies(joint.rid));
		CHECK(count_exceptions(server, body_a, body_b) == 0);
		CHECK(count_exceptions(server, body_b, body_a) == 0);

		server->joint_disable_collisions_between_bodies(joint.rid, true);
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 1);

		// Re-making the joint as another type keeps the setting and the exceptions (Box2D lost them, PLAN-B 6.8).
		server->joint_make_damped_spring(joint.rid, Vector2(0, 0), Vector2(30, 0), body_a, body_b);
		CHECK(server->joint_is_disabled_collisions_between_bodies(joint.rid));
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 1);

		joint.release();
		CHECK(count_exceptions(server, body_a, body_b) == 0);
		CHECK(count_exceptions(server, body_b, body_a) == 0);
	}

	SUBCASE("A setting made before the joint has bodies applies when it gets them") {
		JointScope joint(server);
		server->joint_disable_collisions_between_bodies(joint.rid, false);
		server->joint_make_pin(joint.rid, Vector2(15, 0), body_a, body_b);

		CHECK_FALSE(server->joint_is_disabled_collisions_between_bodies(joint.rid));
		CHECK(count_exceptions(server, body_a, body_b) == 0);
		CHECK(count_exceptions(server, body_b, body_a) == 0);
	}

	SUBCASE("An exception the user added stays when the joint goes") {
		server->body_add_collision_exception(body_a, body_b);

		JointScope joint(server);
		server->joint_make_pin(joint.rid, Vector2(15, 0), body_a, body_b);
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 1);

		joint.release();
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 0);
	}

	SUBCASE("Two joints between the same bodies: the exceptions last until both are gone") {
		JointScope first(server);
		JointScope second(server);
		server->joint_make_pin(first.rid, Vector2(15, 0), body_a, body_b);
		server->joint_make_damped_spring(second.rid, Vector2(0, 0), Vector2(30, 0), body_a, body_b);

		first.release();
		CHECK(count_exceptions(server, body_a, body_b) == 1);
		CHECK(count_exceptions(server, body_b, body_a) == 1);

		second.release();
		CHECK(count_exceptions(server, body_a, body_b) == 0);
		CHECK(count_exceptions(server, body_b, body_a) == 0);
	}

	SUBCASE("Freeing one body removes the other's exception and leaves an inactive joint") {
		JointScope joint(server);
		server->joint_make_pin(joint.rid, Vector2(15, 0), body_a, body_b);

		server->free_rid(body_b);
		scope.bodies.erase(body_b);

		CHECK(count_exceptions(server, body_a, body_b) == 0);
		CHECK(server->joint_get_type(joint.rid) == PS2DE::JOINT_TYPE_PIN);

		// The joint still answers and can be changed, stepped past and freed without its body.
		server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED, true);
		server->joint_disable_collisions_between_bodies(joint.rid, false);
		scope.step();
		joint.release();
		CHECK(count_exceptions(server, body_a, body_b) == 0);
	}

	SUBCASE("A joint to the world adds no exception") {
		JointScope joint(server);
		server->joint_make_pin(joint.rid, Vector2(0, -50), body_a, RID());

		List<RID> exceptions;
		server->body_get_collision_exceptions(body_a, &exceptions);
		CHECK(exceptions.is_empty());
	}
}

TEST_CASE("[Modules][JoltPhysics2D] T-J5b Bodies joined with collisions disabled pass through each other") {
	ServerScope scope;
	const RID circle = scope.circle(real_t(20.0));

	// Two overlapping circles joined by a spring with no stiffness, so the joint itself exerts no force.
	const RID body_a = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(0, 0)), circle);
	const RID body_b = scope.add_body(PS2DE::BODY_MODE_RIGID, Transform2D(real_t(0.0), Vector2(10, 0)), circle);

	JointScope joint(scope.server);
	scope.server->joint_make_damped_spring(joint.rid, Vector2(0, 0), Vector2(10, 0), body_a, body_b);
	scope.server->damped_spring_joint_set_param(joint.rid, PS2DE::DAMPED_SPRING_STIFFNESS, real_t(0.0));
	scope.server->damped_spring_joint_set_param(joint.rid, PS2DE::DAMPED_SPRING_DAMPING, real_t(0.0));

	auto distance = [&]() {
		return scope.get_transform(body_a).get_origin().distance_to(scope.get_transform(body_b).get_origin());
	};

	scope.step(30);
	CHECK(distance() == doctest::Approx(10.0).epsilon(0.01));

	SUBCASE("Enabling collisions pushes them apart") {
		scope.server->joint_disable_collisions_between_bodies(joint.rid, false);
		scope.step(60);
		CHECK(distance() > real_t(35.0));
	}

	SUBCASE("Freeing the joint restores collisions") {
		joint.release();
		scope.step(60);
		CHECK(distance() > real_t(35.0));
	}
}

TEST_CASE("[Modules][JoltPhysics2D] T-J6 The pin motor reaches its target velocity within half a second") {
	ServerScope scope;

	const RID body_a = scope.add_body(PS2DE::BODY_MODE_STATIC, Transform2D(real_t(0.0), Vector2(0, 0)));
	const RID body_b = add_rigid(scope, Transform2D(real_t(0.0), Vector2(0, 0)), real_t(1.0), real_t(100.0));

	JointScope joint(scope.server);
	scope.server->joint_make_pin(joint.rid, Vector2(0, 0), body_a, body_b);
	scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY, real_t(4.0));
	scope.server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED, true);

	CHECK(scope.server->pin_joint_get_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED));
	CHECK(scope.server->pin_joint_get_param(joint.rid, PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY) == doctest::Approx(4.0));

	scope.step(30);
	CHECK(is_near(scope.get_angular_velocity(body_b), real_t(4.0), real_t(0.04)));

	// A live change of the target, the other way round.
	scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY, real_t(-2.0));
	scope.step(30);
	CHECK(is_near(scope.get_angular_velocity(body_b), real_t(-2.0), real_t(0.02)));

	// Without the motor nothing drives B any more and nothing slows it (no damping).
	scope.server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED, false);
	scope.step(30);
	CHECK(is_near(scope.get_angular_velocity(body_b), real_t(-2.0), real_t(0.02)));
}

TEST_CASE("[Modules][JoltPhysics2D] T-J6b As in GodotPinJoint2D, a pin to the world has no motor") {
	ServerScope scope;

	const RID body = add_rigid(scope, Transform2D(real_t(0.0), Vector2(0, 0)), real_t(1.0), real_t(100.0));

	JointScope joint(scope.server);
	scope.server->joint_make_pin(joint.rid, Vector2(0, 0), body, RID());
	scope.server->pin_joint_set_param(joint.rid, PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY, real_t(4.0));
	scope.server->pin_joint_set_flag(joint.rid, PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED, true);

	scope.step(30);
	CHECK(scope.get_angular_velocity(body) == doctest::Approx(0.0));
}

} // namespace TestJolt2DJoints
