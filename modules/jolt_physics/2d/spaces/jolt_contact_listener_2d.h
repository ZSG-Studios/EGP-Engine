/**************************************************************************/
/*  jolt_contact_listener_2d.h                                            */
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

#include "core/math/vector2.h"
#include "core/templates/local_vector.h"
#include "core/templates/vector.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/Shape/SubShapeID.h>

class JoltSpace2D;

// Contact listener of one 2D space: contact reporting to bodies, area overlap events, one-way collision, collision
// priority and the debug contacts. Contract: WP1 owns this header. WP4 owns jolt_contact_listener_2d.cpp and adds
// the ContactListener overrides (OnContactValidate/Added/Persisted/Removed) behind it.
class JoltContactListener2D final : public JPH::ContactListener {
	JoltSpace2D *space = nullptr;

	// Debug contacts in pixels, filled while stepping when the editor or a game asks for them.
	LocalVector<Vector2> debug_contacts;
	int max_debug_contacts = 0;
	int debug_contact_count = 0;

	// Body pairs touching during the last step (ProcessInfo INFO_COLLISION_PAIRS).
	int collision_pair_count = 0;

public:
	explicit JoltContactListener2D(JoltSpace2D *p_space) :
			space(p_space) {}

	JoltSpace2D *get_space() const { return space; }

	// Called by the space around Jolt's update.
	void pre_step();
	void post_step();

	Vector<Vector2> get_debug_contacts() const;
	int get_debug_contact_count() const { return debug_contact_count; }
	int get_max_debug_contacts() const { return max_debug_contacts; }
	void set_max_debug_contacts(int p_count);

	int get_collision_pair_count() const { return collision_pair_count; }

	// Whether the one-way shape pair was accepted as colliding in the last step, so motion queries (WP5) treat one-way
	// shapes the same way the solver did (PLAN-B 5.5).
	bool is_one_way_pair_accepted(const JPH::BodyID &p_body_id1, const JPH::SubShapeID &p_sub_shape_id1, const JPH::BodyID &p_body_id2, const JPH::SubShapeID &p_sub_shape_id2) const;
};
