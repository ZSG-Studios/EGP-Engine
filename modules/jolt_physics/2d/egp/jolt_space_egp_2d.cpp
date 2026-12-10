/**************************************************************************/
/*  jolt_space_egp_2d.cpp                                                 */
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

#include "jolt_space_egp_2d.h"

#include "../spaces/jolt_space_2d.h"

// WP1 version: user data works; there are no move events and frees are never deferred. WP6 adds the rest.

void JoltSpaceEgp2D::set_user_data(const RID &p_body, const Variant &p_user_data) {
	if (p_user_data.get_type() == Variant::NIL) {
		user_data_by_body.erase(p_body);
	} else {
		user_data_by_body.insert(p_body, p_user_data);
	}
}

Variant JoltSpaceEgp2D::get_user_data(const RID &p_body) const {
	const Variant *user_data = user_data_by_body.getptr(p_body);
	return user_data != nullptr ? *user_data : Variant();
}

void JoltSpaceEgp2D::forget_body(const RID &p_body) {
	user_data_by_body.erase(p_body);
}

Array JoltSpaceEgp2D::get_body_move_events(const JoltSpace2D &) const {
	return Array();
}

bool JoltSpaceEgp2D::should_defer_free() const {
	return false;
}

void JoltSpaceEgp2D::flush_deferred_frees() {
}
