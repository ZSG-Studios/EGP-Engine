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

#include "../objects/jolt_body_2d.h"

// WP1 version: stores the anchors and parameters. WP3 builds the Jolt constraint in `rebuild`.

JoltPinJoint2D::JoltPinJoint2D(const JoltJoint2D &p_old_joint, JoltBody2D *p_body_a, JoltBody2D *p_body_b, const Vector2 &p_anchor) :
		JoltJoint2D(p_old_joint, p_body_a, p_body_b) {
	local_anchor_a = body_a->get_transform().affine_inverse().xform(p_anchor);
	local_anchor_b = body_b != nullptr ? body_b->get_transform().affine_inverse().xform(p_anchor) : p_anchor;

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
			softness = p_value;
		} break;
		case PS2DE::PIN_JOINT_LIMIT_UPPER: {
			limit_upper = p_value;
		} break;
		case PS2DE::PIN_JOINT_LIMIT_LOWER: {
			limit_lower = p_value;
		} break;
		case PS2DE::PIN_JOINT_MOTOR_TARGET_VELOCITY: {
			motor_target_velocity = p_value;
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled pin joint parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}

	rebuild();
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
			angular_limit_enabled = p_enabled;
		} break;
		case PS2DE::PIN_JOINT_FLAG_MOTOR_ENABLED: {
			motor_enabled = p_enabled;
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled pin joint flag: '%d'. This should not happen. Please report this.", static_cast<int>(p_flag)));
		} break;
	}

	rebuild();
}

void JoltPinJoint2D::rebuild() {
	destroy();
	// WP3: create the Jolt constraint from `local_anchor_a`/`local_anchor_b` and add it to the space.
}
