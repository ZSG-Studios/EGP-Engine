/**************************************************************************/
/*  jolt_joint_2d.cpp                                                     */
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

#include "jolt_joint_2d.h"

#include "jolt_joint_helpers_2d.h"

#include "../misc/jolt_2d_conversions.h"
#include "../objects/jolt_body_2d.h"
#include "../spaces/jolt_space_2d.h"

#include "core/templates/hash_map.h"
#include "core/templates/hashfuncs.h"

namespace {

// Defaults of the stored JointParam values, the same literals as the header's initialisers.
constexpr real_t JOINT_DEFAULT_BIAS = real_t(0.0);
constexpr real_t JOINT_DEFAULT_MAX_BIAS = real_t(3.40282e38);
constexpr real_t JOINT_DEFAULT_MAX_FORCE = real_t(3.40282e38);

// Two bodies whose collisions joints disable, keyed by their RIDs in ascending order.
struct JointBodyPair2D {
	uint64_t low = 0;
	uint64_t high = 0;

	bool operator==(const JointBodyPair2D &p_other) const { return low == p_other.low && high == p_other.high; }
};

struct JointBodyPairHasher2D {
	static uint32_t hash(const JointBodyPair2D &p_pair) {
		return hash_fmix32(hash_murmur3_one_64(p_pair.high, hash_murmur3_one_64(p_pair.low)));
	}
};

// How many joints currently disable collisions between the pair, and whether each body already excepted the other
// before the first of them did. Exceptions that existed before are left alone when the last joint lets go, so a
// joint restores exactly what it found. Counting joints keeps the exceptions while one joint is re-made into another
// (the server builds the new joint before it deletes the old one) and while two joints share a pair.
struct JointExceptionState2D {
	int joint_count = 0;
	bool low_had_exception = false;
	bool high_had_exception = false;
};

// Joints are made, changed and freed on the physics server's thread only (PhysicsServer2DWrapMT), so this map needs
// no lock. Keys are RID ids, not pointers.
HashMap<JointBodyPair2D, JointExceptionState2D, JointBodyPairHasher2D> &get_exception_pairs() {
	static HashMap<JointBodyPair2D, JointExceptionState2D, JointBodyPairHasher2D> exception_pairs;
	return exception_pairs;
}

// Orders the two bodies by RID so that A-B and B-A share one entry.
JointBodyPair2D make_pair_key(JoltBody2D *p_body_a, JoltBody2D *p_body_b, JoltBody2D *&r_low, JoltBody2D *&r_high) {
	const bool a_is_low = p_body_a->get_rid().get_id() < p_body_b->get_rid().get_id();
	r_low = a_is_low ? p_body_a : p_body_b;
	r_high = a_is_low ? p_body_b : p_body_a;

	JointBodyPair2D key;
	key.low = r_low->get_rid().get_id();
	key.high = r_high->get_rid().get_id();
	return key;
}

void acquire_collision_exceptions(JoltBody2D *p_body_a, JoltBody2D *p_body_b) {
	JoltBody2D *low = nullptr;
	JoltBody2D *high = nullptr;
	const JointBodyPair2D key = make_pair_key(p_body_a, p_body_b, low, high);

	HashMap<JointBodyPair2D, JointExceptionState2D, JointBodyPairHasher2D> &pairs = get_exception_pairs();

	JointExceptionState2D *state = pairs.getptr(key);
	if (state == nullptr) {
		state = &pairs.insert(key, JointExceptionState2D())->value;
	}

	if (state->joint_count == 0) {
		state->low_had_exception = low->has_collision_exception(high->get_rid());
		state->high_had_exception = high->has_collision_exception(low->get_rid());

		if (!state->low_had_exception) {
			low->add_collision_exception(high->get_rid());
		}

		if (!state->high_had_exception) {
			high->add_collision_exception(low->get_rid());
		}
	}

	state->joint_count++;
}

// `p_freed_body`, when given, is a body in its destructor: its own exception list goes with it and is left alone.
void release_collision_exceptions(JoltBody2D *p_body_a, JoltBody2D *p_body_b, const JoltBody2D *p_freed_body = nullptr) {
	JoltBody2D *low = nullptr;
	JoltBody2D *high = nullptr;
	const JointBodyPair2D key = make_pair_key(p_body_a, p_body_b, low, high);

	HashMap<JointBodyPair2D, JointExceptionState2D, JointBodyPairHasher2D> &pairs = get_exception_pairs();

	JointExceptionState2D *state = pairs.getptr(key);
	ERR_FAIL_NULL_MSG(state, "A joint released a collision exception it never added. This should not happen. Please report this.");

	state->joint_count--;
	if (state->joint_count > 0) {
		return;
	}

	if (!state->low_had_exception && low != p_freed_body) {
		low->remove_collision_exception(high->get_rid());
	}

	if (!state->high_had_exception && high != p_freed_body) {
		high->remove_collision_exception(low->get_rid());
	}

	pairs.erase(key);
}

} // namespace

bool JoltJointHelpers2D::get_jolt_bodies(const JoltBody2D *p_body_a, const JoltBody2D *p_body_b, JPH::Body *&r_jolt_body_a, JPH::Body *&r_jolt_body_b) {
	r_jolt_body_a = p_body_a != nullptr ? p_body_a->get_jolt_body() : nullptr;
	r_jolt_body_b = p_body_b != nullptr ? p_body_b->get_jolt_body() : nullptr;

	if (r_jolt_body_a == nullptr || (p_body_b != nullptr && r_jolt_body_b == nullptr)) {
		return false;
	}

	return true;
}

JPH::RVec3 JoltJointHelpers2D::point_to_jolt_com(const JPH::Body *p_jolt_body, const Vector2 &p_local_point) {
	const JPH::Vec3 point = JoltConv2D::vec_to_jolt(p_local_point);

	if (p_jolt_body == nullptr) {
		return JPH::RVec3(point);
	}

	return JPH::RVec3(point - p_jolt_body->GetShape()->GetCenterOfMass());
}

JPH::TwoBodyConstraint *JoltJointHelpers2D::create_constraint(const JPH::TwoBodyConstraintSettings &p_settings, JPH::Body &p_jolt_body_a, JPH::Body *p_jolt_body_b) {
	if (p_jolt_body_b == nullptr) {
		return p_settings.Create(p_jolt_body_a, JPH::Body::sFixedToWorld);
	}

	return p_settings.Create(p_jolt_body_a, *p_jolt_body_b);
}

void JoltJoint2D::_wake_up_bodies() {
	if (body_a != nullptr) {
		body_a->wake_up();
	}

	if (body_b != nullptr) {
		body_b->wake_up();
	}
}

String JoltJoint2D::_bodies_to_string() const {
	return vformat("'%s' and '%s'", body_a != nullptr ? body_a->to_string() : "<unknown>", body_b != nullptr ? body_b->to_string() : "<World>");
}

JoltJoint2D::JoltJoint2D(const JoltJoint2D &p_old_joint, JoltBody2D *p_body_a, JoltBody2D *p_body_b) :
		body_a(p_body_a),
		body_b(p_body_b),
		rid(p_old_joint.rid),
		bias(p_old_joint.bias),
		max_bias(p_old_joint.max_bias),
		max_force(p_old_joint.max_force),
		collision_disabled(p_old_joint.collision_disabled) {
	body_a->add_joint(this);

	if (body_b != nullptr) {
		body_b->add_joint(this);

		// The setting survives a re-make (unlike Box2D, PLAN-B 6.8): the new joint takes the exceptions over before the
		// server deletes the old one, which then only drops its count.
		if (collision_disabled) {
			acquire_collision_exceptions(body_a, body_b);
		}
	}
}

JoltJoint2D::~JoltJoint2D() {
	if (collision_disabled && body_a != nullptr && body_b != nullptr) {
		release_collision_exceptions(body_a, body_b);
	}

	if (body_a != nullptr) {
		body_a->remove_joint(this);
	}

	if (body_b != nullptr) {
		body_b->remove_joint(this);
	}

	destroy();
}

JoltSpace2D *JoltJoint2D::get_space() const {
	if (body_a != nullptr && body_b != nullptr) {
		JoltSpace2D *space_a = body_a->get_space();
		JoltSpace2D *space_b = body_b->get_space();

		if (space_a == nullptr || space_b == nullptr) {
			return nullptr;
		}

		ERR_FAIL_COND_V_MSG(space_a != space_b, nullptr, vformat("Joint was found to connect bodies in different physics spaces. This joint will effectively be disabled. This joint connects %s.", _bodies_to_string()));

		return space_a;
	}

	if (body_a != nullptr) {
		return body_a->get_space();
	}

	if (body_b != nullptr) {
		return body_b->get_space();
	}

	return nullptr;
}

real_t JoltJoint2D::get_param(PS2DE::JointParam p_param) const {
	switch (p_param) {
		case PS2DE::JOINT_PARAM_BIAS: {
			return bias;
		}
		case PS2DE::JOINT_PARAM_MAX_BIAS: {
			return max_bias;
		}
		case PS2DE::JOINT_PARAM_MAX_FORCE: {
			return max_force;
		}
		default: {
			ERR_FAIL_V_MSG(real_t(0.0), vformat("Unhandled joint parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltJoint2D::set_param(PS2DE::JointParam p_param, real_t p_value) {
	// Jolt has no per-joint bias, bias limit or force limit. The values are stored and read back, never applied
	// (PLAN-B 5.7 and 6.8).
	switch (p_param) {
		case PS2DE::JOINT_PARAM_BIAS: {
			bias = p_value;

			if (p_value != JOINT_DEFAULT_BIAS) {
				WARN_PRINT_ONCE("Joint bias is not supported by Jolt Physics 2D. The value is stored but has no effect.");
			}
		} break;
		case PS2DE::JOINT_PARAM_MAX_BIAS: {
			max_bias = p_value;

			if (p_value != JOINT_DEFAULT_MAX_BIAS) {
				WARN_PRINT_ONCE("Joint max bias is not supported by Jolt Physics 2D. The value is stored but has no effect.");
			}
		} break;
		case PS2DE::JOINT_PARAM_MAX_FORCE: {
			max_force = p_value;

			if (p_value != JOINT_DEFAULT_MAX_FORCE) {
				WARN_PRINT_ONCE("Joint max force is not supported by Jolt Physics 2D. The value is stored but has no effect.");
			}
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled joint parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}
}

void JoltJoint2D::set_collision_disabled(bool p_disabled) {
	if (collision_disabled == p_disabled) {
		return;
	}

	collision_disabled = p_disabled;

	// Mutual collision exceptions between the two bodies (the 3D pattern). A world joint has nothing to except; the
	// empty joint of a fresh RID only stores the setting for the joint it becomes.
	if (body_a != nullptr && body_b != nullptr) {
		if (collision_disabled) {
			acquire_collision_exceptions(body_a, body_b);
		} else {
			release_collision_exceptions(body_a, body_b);
		}
	}

	_wake_up_bodies();
}

void JoltJoint2D::destroy() {
	if (jolt_ref == nullptr) {
		return;
	}

	JoltSpace2D *space = get_space();
	if (space != nullptr) {
		space->remove_joint(this);
	}

	jolt_ref = nullptr;
}

void JoltJoint2D::body_freed(JoltBody2D *p_body) {
	// Leaving its space already made the body drop the constraint; this is a no-op then.
	destroy();

	// The pair's collision exceptions go now, while both bodies are known: once they are forgotten the destructor and
	// set_collision_disabled() have no pair to release. The freed body's own list goes with it.
	if (collision_disabled && body_a != nullptr && body_b != nullptr) {
		release_collision_exceptions(body_a, body_b, p_body);
	}

	JoltBody2D *other_body = p_body == body_a ? body_b : body_a;
	if (other_body != nullptr && other_body != p_body) {
		other_body->remove_joint(this);
	}

	body_a = nullptr;
	body_b = nullptr;
}
