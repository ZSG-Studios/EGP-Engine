/**************************************************************************/
/*  jolt_pin_joint_2d.cpp                                                 */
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

#include "jolt_pin_joint_2d.h"

#include "jolt_joint_helpers_2d.h"

#include "../objects/jolt_body_2d.h"
#include "../spaces/jolt_space_2d.h"

#include <Jolt/Physics/Constraints/HingeConstraint.h>

// PinJoint2D as a Jolt HingeConstraint about +Z through the anchor (PLAN-B 5.7). The hinge also locks rotation about
// X and Y, which the bodies' Plane2D DOFs already do, so it changes nothing.
//
// Angular limits and the motor act only when there is a body B, as in GodotPinJoint2D, and a positive angle is a
// positive 2D rotation (+Z in Jolt, PLAN-B D3), so Godot's lower and upper map to Jolt's limits without a sign change.
// The limited angle differs from GodotPinJoint2D's: here it is B's rotation relative to A since `joint_make_pin`, as
// Jolt's hinge measures it. GodotPinJoint2D limits the world angle of the line from A's origin to B's since the joint
// was made. The two agree when that line turns with B, as with the pin at A's origin and A not turning, and differ
// otherwise (T-J2, "With the pin between the origins"). Jolt's hinge limits must
// lie in [-pi, 0] and [0, pi], so the hinge's zero is moved to the middle of Godot's range and the limits become
// symmetric about it. The motor's torque is unbounded, as in Godot.

namespace {

JPH::HingeConstraint *get_hinge(const JPH::Ref<JPH::Constraint> &p_jolt_ref) {
	return static_cast<JPH::HingeConstraint *>(p_jolt_ref.GetPtr());
}

} // namespace

JoltPinJoint2D::JoltPinJoint2D(const JoltJoint2D &p_old_joint, JoltBody2D *p_body_a, JoltBody2D *p_body_b, const Vector2 &p_anchor) :
		JoltJoint2D(p_old_joint, p_body_a, p_body_b) {
	local_anchor_a = body_a->get_transform().affine_inverse().xform(p_anchor);
	local_anchor_b = body_b != nullptr ? body_b->get_transform().affine_inverse().xform(p_anchor) : p_anchor;

	const real_t rotation_b = body_b != nullptr ? body_b->get_rotation() : real_t(0.0);
	reference_angle = rotation_b - body_a->get_rotation();

	rebuild();
}

real_t JoltPinJoint2D::get_param(PS2DE::PinJointParam p_param) const {
	switch (p_param) {
		case PS2DE::PIN_JOINT_SOFTNESS: {
			return softness;
		}
		case PS2DE::PIN_JOINT_LIMIT_UPPER: {
			return limit_upper;
		}
		case PS2DE::PIN_JOINT_LIMIT_LOWER: {
			return limit_lower;
		}
		case PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY: {
			return motor_target_velocity;
		}
		default: {
			ERR_FAIL_V_MSG(real_t(0.0), vformat("Unhandled pin joint parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltPinJoint2D::set_param(PS2DE::PinJointParam p_param, real_t p_value) {
	switch (p_param) {
		case PS2DE::PIN_JOINT_SOFTNESS: {
			// Jolt's point constraint has no softness: stored and read back, never applied (PLAN-B 6.8).
			softness = p_value;

			if (!Math::is_zero_approx(p_value)) {
				WARN_PRINT_ONCE("Pin joint softness is not supported by Jolt Physics 2D. The value is stored but has no effect.");
			}
		} break;
		case PS2DE::PIN_JOINT_LIMIT_UPPER: {
			limit_upper = p_value;

			// The limits decide where the hinge's zero sits, so they need a new constraint.
			if (angular_limit_enabled) {
				rebuild();
			}
		} break;
		case PS2DE::PIN_JOINT_LIMIT_LOWER: {
			limit_lower = p_value;

			if (angular_limit_enabled) {
				rebuild();
			}
		} break;
		case PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY: {
			motor_target_velocity = p_value;

			if (JPH::HingeConstraint *hinge = get_hinge(jolt_ref)) {
				hinge->SetTargetAngularVelocity(static_cast<float>(motor_target_velocity));
				_wake_up_bodies();
			}
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled pin joint parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}
}

bool JoltPinJoint2D::get_flag(PS2DE::PinJointFlag p_flag) const {
	switch (p_flag) {
		case PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED: {
			return angular_limit_enabled;
		}
		case PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED: {
			return motor_enabled;
		}
		default: {
			ERR_FAIL_V_MSG(false, vformat("Unhandled pin joint flag: '%d'. This should not happen. Please report this.", static_cast<int>(p_flag)));
		}
	}
}

void JoltPinJoint2D::set_flag(PS2DE::PinJointFlag p_flag, bool p_enabled) {
	switch (p_flag) {
		case PS2DE::PIN_JOINT_FLAG_ANGULAR_LIMIT_ENABLED: {
			if (angular_limit_enabled != p_enabled) {
				angular_limit_enabled = p_enabled;
				rebuild();
			}
		} break;
		case PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED: {
			motor_enabled = p_enabled;

			if (JPH::HingeConstraint *hinge = get_hinge(jolt_ref)) {
				hinge->SetMotorState(motor_enabled && body_b != nullptr ? JPH::EMotorState::Velocity : JPH::EMotorState::Off);
				_wake_up_bodies();
			}
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled pin joint flag: '%d'. This should not happen. Please report this.", static_cast<int>(p_flag)));
		} break;
	}
}

void JoltPinJoint2D::rebuild() {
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

	// Godot ignores the limits without a body B, and with lower above upper (the 3D module does the same).
	const bool limits_active = angular_limit_enabled && body_b != nullptr && limit_lower <= limit_upper;

	real_t zero_angle = reference_angle;
	float half_range = JPH::JPH_PI;

	if (limits_active) {
		const real_t middle = (limit_lower + limit_upper) * real_t(0.5);
		zero_angle += middle;

		const float half_width = static_cast<float>((limit_upper - limit_lower) * real_t(0.5));
		half_range = MIN(half_width, JPH::JPH_PI);
	}

	// The hinge is at rest when B's rotation minus A's equals `zero_angle`. In Jolt's local frames that means body
	// A's normal axis (X) and body B's normal axis differ by `zero_angle`: B's normal axis is X rotated by -zero_angle.
	const float cos_zero = static_cast<float>(Math::cos(zero_angle));
	const float sin_zero = static_cast<float>(Math::sin(zero_angle));

	JPH::HingeConstraintSettings constraint_settings;
	constraint_settings.mSpace = JPH::EConstraintSpace::LocalToBodyCOM;
	constraint_settings.mPoint1 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_a, local_anchor_a);
	constraint_settings.mHingeAxis1 = JPH::Vec3::sAxisZ();
	constraint_settings.mNormalAxis1 = JPH::Vec3::sAxisX();
	constraint_settings.mPoint2 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_b, local_anchor_b);
	constraint_settings.mHingeAxis2 = JPH::Vec3::sAxisZ();
	constraint_settings.mNormalAxis2 = JPH::Vec3(cos_zero, -sin_zero, 0.0f);
	constraint_settings.mMotorSettings.SetTorqueLimit(FLT_MAX);

	jolt_ref = JoltJointHelpers2D::create_constraint(constraint_settings, *jolt_body_a, jolt_body_b);

	// Set after creation: the settings' constructor asserts that equal limits use a fixed constraint, but a locked pin
	// (lower == upper) is a valid Godot setup and SetLimits accepts it.
	JPH::HingeConstraint *hinge = get_hinge(jolt_ref);
	hinge->SetLimits(-half_range, half_range);
	hinge->SetTargetAngularVelocity(static_cast<float>(motor_target_velocity));
	hinge->SetMotorState(motor_enabled && body_b != nullptr ? JPH::EMotorState::Velocity : JPH::EMotorState::Off);

	space->add_joint(this);

	_wake_up_bodies();
}
