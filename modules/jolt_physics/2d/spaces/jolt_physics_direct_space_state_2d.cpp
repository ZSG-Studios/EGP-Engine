/**************************************************************************/
/*  jolt_physics_direct_space_state_2d.cpp                                */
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

#include "jolt_physics_direct_space_state_2d.h"

#include "../objects/jolt_body_2d.h"
#include "jolt_space_2d.h"

// WP1 version: every query finds nothing and a body motion is free. WP5 implements the queries.

JoltPhysicsDirectSpaceState2D::JoltPhysicsDirectSpaceState2D(JoltSpace2D *p_space) :
		space(p_space) {
}

bool JoltPhysicsDirectSpaceState2D::intersect_ray(const PS2DT::RayParameters &, PS2DT::RayResult &) {
	space->flush_pending_objects();
	return false;
}

int JoltPhysicsDirectSpaceState2D::intersect_point(const PS2DT::PointParameters &, PS2DT::ShapeResult *, int) {
	space->flush_pending_objects();
	return 0;
}

int JoltPhysicsDirectSpaceState2D::intersect_shape(const PS2DT::ShapeParameters &, PS2DT::ShapeResult *, int) {
	space->flush_pending_objects();
	return 0;
}

bool JoltPhysicsDirectSpaceState2D::cast_motion(const PS2DT::ShapeParameters &, real_t &r_closest_safe, real_t &r_closest_unsafe) {
	space->flush_pending_objects();
	r_closest_safe = real_t(1.0);
	r_closest_unsafe = real_t(1.0);
	return true;
}

bool JoltPhysicsDirectSpaceState2D::collide_shape(const PS2DT::ShapeParameters &, Vector2 *, int, int &r_result_count) {
	space->flush_pending_objects();
	r_result_count = 0;
	return false;
}

bool JoltPhysicsDirectSpaceState2D::rest_info(const PS2DT::ShapeParameters &, PS2DT::ShapeRestInfo *) {
	space->flush_pending_objects();
	return false;
}

bool JoltPhysicsDirectSpaceState2D::body_test_motion(const JoltBody2D &, const PS2DT::MotionParameters &p_parameters, PS2DT::MotionResult *r_result) const {
	space->flush_pending_objects();

	if (r_result != nullptr) {
		r_result->travel = p_parameters.motion;
		r_result->remainder = Vector2();
	}

	return false;
}
