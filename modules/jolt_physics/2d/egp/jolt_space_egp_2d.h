/**************************************************************************/
/*  jolt_space_egp_2d.h                                                   */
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

#include "core/templates/hash_map.h"
#include "core/templates/rid.h"
#include "core/variant/array.h"
#include "core/variant/variant.h"

class JoltSpace2D;

// EGP server extras kept from the Box2D server (PLAN-B 6.9, D11): per-body user data, per-space move events and
// the queue of frees requested from other threads or from callbacks. One instance per server.
// Contract: WP1 owns this header, WP6 owns the .cpp.
class JoltSpaceEgp2D {
	HashMap<RID, Variant> user_data_by_body;

public:
	void set_user_data(const RID &p_body, const Variant &p_user_data);
	Variant get_user_data(const RID &p_body) const;

	// Called when a body is freed.
	void forget_body(const RID &p_body);

	// Bodies whose transform changed in the last step of `p_space`, as [rid, user_data, transform] records.
	Array get_body_move_events(const JoltSpace2D &p_space) const;

	// True when `free_rid` must be queued rather than run now (another thread, or inside a callback).
	bool should_defer_free() const;

	// Runs the queued frees. Called by the server at its next flush.
	void flush_deferred_frees();
};
