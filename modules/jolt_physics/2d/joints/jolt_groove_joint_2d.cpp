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

#include "../objects/jolt_body_2d.h"

// WP1 version: stores the groove and anchor. WP3 builds the Jolt constraint in `rebuild`.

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
	// WP3: create the Jolt constraint from the local groove and anchor and add it to the space.
}
