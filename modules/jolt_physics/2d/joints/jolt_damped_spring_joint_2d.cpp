/**************************************************************************/
/*  jolt_damped_spring_joint_2d.cpp                                       */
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

#include "jolt_damped_spring_joint_2d.h"

#include "jolt_joint_helpers_2d.h"

#include "../misc/jolt_2d_units.h"
#include "../objects/jolt_body_2d.h"
#include "../spaces/jolt_space_2d.h"

#include <Jolt/Physics/Constraints/DistanceConstraint.h>

// DampedSpringJoint2D as a Jolt DistanceConstraint whose minimum and maximum distance are both the rest length, made
// soft by a StiffnessAndDamping spring (PLAN-B 5.7). A soft distance limit acts on both sides of the rest length, so it
// pushes and pulls like Godot's spring: force = stiffness * (rest length - distance) - damping * (relative speed along
// the spring). Stiffness (force per length) and damping (force per speed) keep their values in metres (PLAN-B 2).
// Rest length, stiffness and damping update the live constraint.

namespace {

// Jolt treats a spring without stiffness as a hard limit, which would turn a zero-stiffness spring into a rigid rod.
// Godot's spring then pulls with no force (only damping acts), so the stiffness is kept just above zero instead.
constexpr float SPRING_MIN_STIFFNESS = 1.0e-6f;

JPH::SpringSettings make_spring_settings(real_t p_stiffness, real_t p_damping) {
	JPH::SpringSettings spring_settings;
	spring_settings.mMode = JPH::ESpringMode::StiffnessAndDamping;
	spring_settings.mStiffness = MAX(static_cast<float>(p_stiffness), SPRING_MIN_STIFFNESS);
	spring_settings.mDamping = MAX(static_cast<float>(p_damping), 0.0f);
	return spring_settings;
}

float rest_length_to_jolt(real_t p_rest_length) {
	return JoltUnits2D::length_to_jolt(MAX(p_rest_length, real_t(0.0)));
}

JPH::DistanceConstraint *get_distance_constraint(const JPH::Ref<JPH::Constraint> &p_jolt_ref) {
	return static_cast<JPH::DistanceConstraint *>(p_jolt_ref.GetPtr());
}

} // namespace

JoltDampedSpringJoint2D::JoltDampedSpringJoint2D(const JoltJoint2D &p_old_joint, JoltBody2D *p_body_a, JoltBody2D *p_body_b, const Vector2 &p_anchor_a, const Vector2 &p_anchor_b) :
		JoltJoint2D(p_old_joint, p_body_a, p_body_b) {
	local_anchor_a = body_a->get_transform().affine_inverse().xform(p_anchor_a);
	local_anchor_b = body_b != nullptr ? body_b->get_transform().affine_inverse().xform(p_anchor_b) : p_anchor_b;
	rest_length = p_anchor_a.distance_to(p_anchor_b);

	rebuild();
}

real_t JoltDampedSpringJoint2D::get_param(PS2DE::DampedSpringParam p_param) const {
	switch (p_param) {
		case PS2DE::DAMPED_SPRING_REST_LENGTH: {
			return rest_length;
		}
		case PS2DE::DAMPED_SPRING_STIFFNESS: {
			return stiffness;
		}
		case PS2DE::DAMPED_SPRING_DAMPING: {
			return damping;
		}
		default: {
			ERR_FAIL_V_MSG(real_t(0.0), vformat("Unhandled damped spring parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltDampedSpringJoint2D::set_param(PS2DE::DampedSpringParam p_param, real_t p_value) {
	switch (p_param) {
		case PS2DE::DAMPED_SPRING_REST_LENGTH: {
			rest_length = p_value;
		} break;
		case PS2DE::DAMPED_SPRING_STIFFNESS: {
			stiffness = p_value;
		} break;
		case PS2DE::DAMPED_SPRING_DAMPING: {
			damping = p_value;
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled damped spring parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}

	if (JPH::DistanceConstraint *constraint = get_distance_constraint(jolt_ref)) {
		const float distance = rest_length_to_jolt(rest_length);
		constraint->SetDistance(distance, distance);
		constraint->SetLimitsSpringSettings(make_spring_settings(stiffness, damping));
		_wake_up_bodies();
	}
}

void JoltDampedSpringJoint2D::rebuild() {
	destroy();

	JoltSpace2D *space = get_space();
	if (space == nullptr) {
		return;
	}

	JPH::Body *jolt_body_a = nullptr;
	JPH::Body *jolt_body_b = nullptr;
	if (!JoltJointHelpers2D::get_jolt_bodies(body_a, body_b, jolt_body_a, jolt_body_b)) {
		return;
	}

	const float distance = rest_length_to_jolt(rest_length);

	JPH::DistanceConstraintSettings constraint_settings;
	constraint_settings.mSpace = JPH::EConstraintSpace::LocalToBodyCOM;
	constraint_settings.mPoint1 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_a, local_anchor_a);
	constraint_settings.mPoint2 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_b, local_anchor_b);
	constraint_settings.mMinDistance = distance;
	constraint_settings.mMaxDistance = distance;
	constraint_settings.mLimitsSpringSettings = make_spring_settings(stiffness, damping);

	jolt_ref = JoltJointHelpers2D::create_constraint(constraint_settings, *jolt_body_a, jolt_body_b);

	space->add_joint(this);

	_wake_up_bodies();
}
