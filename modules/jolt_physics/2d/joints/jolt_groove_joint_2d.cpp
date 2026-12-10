/**************************************************************************/
/*  jolt_groove_joint_2d.cpp                                              */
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

#include "jolt_groove_joint_2d.h"

#include "jolt_joint_helpers_2d.h"

#include "../misc/jolt_2d_conversions.h"
#include "../objects/jolt_body_2d.h"
#include "../spaces/jolt_space_2d.h"

#include <Jolt/Physics/Constraints/SixDOFConstraint.h>

// GrooveJoint2D as a Jolt SixDOFConstraint (PLAN-B 5.7): body B's anchor slides along the groove on body A and stops
// at its ends, and B rotates freely, as in GodotGrooveJoint2D. Not a SliderConstraint, which would lock the relative
// rotation.
//
// Constraint frame 1 sits on A at the first groove point with its X axis along the groove, so translation X (measured
// in frame 1) is the distance along the groove, limited to [0, length]; translation Y is fixed, and so is Z. All three
// rotations are free: Z is the groove's free rotation, and X and Y are already held by the bodies' Plane2D DOFs.
// Fixing X and Y here as well would only add a swing-twist part with a singularity when B turns half a revolution.

JoltGrooveJoint2D::JoltGrooveJoint2D(const JoltJoint2D &p_old_joint, JoltBody2D *p_body_a, JoltBody2D *p_body_b, const Vector2 &p_groove1, const Vector2 &p_groove2, const Vector2 &p_anchor_b) :
		JoltJoint2D(p_old_joint, p_body_a, p_body_b) {
	const Transform2D inverse_a = body_a->get_transform().affine_inverse();
	local_groove_a1 = inverse_a.xform(p_groove1);
	local_groove_a2 = inverse_a.xform(p_groove2);
	local_anchor_b = body_b != nullptr ? body_b->get_transform().affine_inverse().xform(p_anchor_b) : p_anchor_b;

	rebuild();
}

void JoltGrooveJoint2D::rebuild() {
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

	// A groove of no length holds the anchor at its one point.
	const Vector2 groove = local_groove_a2 - local_groove_a1;
	const real_t length = groove.length();
	const Vector2 axis_x = length > static_cast<real_t>(CMP_EPSILON) ? groove / length : Vector2(1, 0);
	const Vector2 axis_y(-axis_x.y, axis_x.x); // X cross Y is +Z.

	JPH::SixDOFConstraintSettings constraint_settings;
	constraint_settings.mSpace = JPH::EConstraintSpace::LocalToBodyCOM;
	constraint_settings.mPosition1 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_a, local_groove_a1);
	constraint_settings.mAxisX1 = JoltConv2D::dir_to_jolt(axis_x);
	constraint_settings.mAxisY1 = JoltConv2D::dir_to_jolt(axis_y);
	constraint_settings.mPosition2 = JoltJointHelpers2D::point_to_jolt_com(jolt_body_b, local_anchor_b);
	constraint_settings.mAxisX2 = JPH::Vec3::sAxisX();
	constraint_settings.mAxisY2 = JPH::Vec3::sAxisY();

	constraint_settings.SetLimitedAxis(JPH::SixDOFConstraintSettings::TranslationX, 0.0f, JoltUnits2D::length_to_jolt(length));
	constraint_settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::TranslationY);
	constraint_settings.MakeFixedAxis(JPH::SixDOFConstraintSettings::TranslationZ);
	constraint_settings.MakeFreeAxis(JPH::SixDOFConstraintSettings::RotationX);
	constraint_settings.MakeFreeAxis(JPH::SixDOFConstraintSettings::RotationY);
	constraint_settings.MakeFreeAxis(JPH::SixDOFConstraintSettings::RotationZ);

	jolt_ref = JoltJointHelpers2D::create_constraint(constraint_settings, *jolt_body_a, jolt_body_b);

	space->add_joint(this);

	_wake_up_bodies();
}
