/**************************************************************************/
/*  jolt_rollback_2d.cpp                                                  */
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

#include "jolt_rollback_2d.h"

#include "../spaces/jolt_space_2d.h"

#include "core/templates/hashfuncs.h"

#include <Jolt/Physics/StateRecorderImpl.h>

// WP1 version: the snapshot is Jolt's saved state only and the hash covers it; restore is refused until WP6 adds
// the adapter trailer and the topology stamp, because restoring without them could corrupt the space.

PackedByteArray JoltRollback2D::snapshot(JoltSpace2D &p_space) {
	p_space.flush_pending_objects();

	JPH::StateRecorderImpl recorder;
	p_space.get_physics_system().SaveState(recorder, JPH::EStateRecorderState::All);

	const std::string data = recorder.GetData();

	PackedByteArray bytes;
	bytes.resize(static_cast<int64_t>(data.size()));
	memcpy(bytes.ptrw(), data.data(), data.size());

	return bytes;
}

bool JoltRollback2D::restore(JoltSpace2D &, const PackedByteArray &) {
	ERR_FAIL_V_MSG(false, "Restoring a Jolt Physics 2D snapshot is not available yet (PLAN-B WP6).");
}

uint64_t JoltRollback2D::state_hash(JoltSpace2D &p_space) {
	const PackedByteArray bytes = snapshot(p_space);
	return hash_murmur3_buffer(bytes.ptr(), bytes.size());
}
