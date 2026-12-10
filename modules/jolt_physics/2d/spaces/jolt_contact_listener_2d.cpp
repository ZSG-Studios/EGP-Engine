/**************************************************************************/
/*  jolt_contact_listener_2d.cpp                                          */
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

#include "jolt_contact_listener_2d.h"

// WP1 version: Jolt's default contact behaviour (accept every contact), no events and no debug contacts yet.
// WP4 adds the ContactListener overrides and fills the debug contacts and the pair count.

void JoltContactListener2D::pre_step() {
	debug_contact_count = 0;
}

void JoltContactListener2D::post_step() {
}

Vector<Vector2> JoltContactListener2D::get_debug_contacts() const {
	Vector<Vector2> result;
	result.resize(debug_contact_count);

	Vector2 *write = result.ptrw();
	for (int i = 0; i < debug_contact_count; i++) {
		write[i] = debug_contacts[static_cast<uint32_t>(i)];
	}

	return result;
}

void JoltContactListener2D::set_max_debug_contacts(int p_count) {
	ERR_FAIL_COND(p_count < 0);

	max_debug_contacts = p_count;
	debug_contacts.resize(static_cast<uint32_t>(p_count));
	debug_contact_count = MIN(debug_contact_count, p_count);
}

bool JoltContactListener2D::is_one_way_pair_accepted(const JPH::BodyID &, const JPH::SubShapeID &, const JPH::BodyID &, const JPH::SubShapeID &) const {
	// WP4 records the accepted one-way pairs; until then every pair counts as accepted.
	return true;
}
