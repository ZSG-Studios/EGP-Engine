/**************************************************************************/
/*  jolt_area_2d.cpp                                                      */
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

#include "jolt_area_2d.h"

#include "../../spaces/jolt_broad_phase_layer.h"
#include "../misc/jolt_2d_conversions.h"
#include "../spaces/jolt_space_2d.h"
#include "jolt_body_2d.h"
#include "jolt_group_filter_2d.h"

// WP1 version: the area joins its space as a Jolt sensor, keeps its transform and parameters and computes its
// gravity. WP4 adds the overlap bookkeeping, the monitor callbacks and the gravity and damping overrides on bodies.

JPH::BroadPhaseLayer JoltArea2D::_get_broad_phase_layer() const {
	return monitorable ? JoltBroadPhaseLayer::AREA_DETECTABLE : JoltBroadPhaseLayer::AREA_UNDETECTABLE;
}

JPH::ObjectLayer JoltArea2D::_get_object_layer() const {
	ERR_FAIL_NULL_V(space, 0);

	if (jolt_shape == nullptr || jolt_shape->GetType() == JPH::EShapeType::Empty) {
		// No point doing collision checks against a shapeless object.
		return space->map_to_object_layer(_get_broad_phase_layer(), 0, 0);
	}

	return space->map_to_object_layer(_get_broad_phase_layer(), collision_layer, collision_mask);
}

void JoltArea2D::_add_to_space() {
	jolt_shape = build_shapes(true);

	JPH::CollisionGroup::GroupID group_id = 0;
	JPH::CollisionGroup::SubGroupID sub_group_id = 0;
	JoltGroupFilter2D::encode_object(this, group_id, sub_group_id);

	jolt_settings->mUserData = reinterpret_cast<JPH::uint64>(this);
	jolt_settings->mObjectLayer = _get_object_layer();
	jolt_settings->mCollisionGroup = JPH::CollisionGroup(nullptr, group_id, sub_group_id);
	jolt_settings->mMotionType = _get_motion_type();
	jolt_settings->mIsSensor = true;
	jolt_settings->mCollideKinematicVsNonDynamic = true;
	jolt_settings->mUseManifoldReduction = false;
	jolt_settings->mOverrideMassProperties = JPH::EOverrideMassProperties::MassAndInertiaProvided;
	jolt_settings->mMassPropertiesOverride.mMass = 1.0f;
	jolt_settings->mMassPropertiesOverride.mInertia = JPH::Mat44::sIdentity();

	jolt_settings->SetShape(jolt_shape);

	JPH::Body *new_jolt_body = space->add_object(*this, *jolt_settings, _should_sleep());
	if (new_jolt_body == nullptr) {
		return;
	}

	jolt_body = new_jolt_body;

	delete jolt_settings;
	jolt_settings = nullptr;
}

void JoltArea2D::_enqueue_call_queries() {
	if (space != nullptr) {
		space->enqueue_call_queries(&call_queries_element);
	}
}

void JoltArea2D::_dequeue_call_queries() {
	if (space != nullptr) {
		space->dequeue_call_queries(&call_queries_element);
	}
}

void JoltArea2D::_remove_all_overlaps() {
	bodies_by_id.clear();
	areas_by_id.clear();
}

void JoltArea2D::_update_sleeping() {
	if (!in_space()) {
		return;
	}

	space->set_is_object_sleeping(jolt_body->GetID(), _should_sleep());
}

void JoltArea2D::_space_changing() {
	JoltShapedObject2D::_space_changing();

	_remove_all_overlaps();
	_dequeue_call_queries();
}

void JoltArea2D::_space_changed() {
	JoltShapedObject2D::_space_changed();

	if (in_space()) {
		jolt_body->GetCollisionGroup().SetGroupFilter(JoltGroupFilter2D::instance);
	}
}

void JoltArea2D::_events_changed() {
	_enqueue_call_queries();
}

JoltArea2D::JoltArea2D() :
		JoltShapedObject2D(OBJECT_TYPE_AREA),
		call_queries_element(this) {
}

void JoltArea2D::set_transform(const Transform2D &p_transform) {
	Vector2 area_scale;
	const Transform2D transform = _decompose(p_transform, area_scale, vformat("An invalid transform was passed to area '%s'.", to_string()));

	JPH::RVec3 position;
	JPH::Quat rotation;
	JoltConv2D::transform_to_jolt(transform, position, rotation);

	if (!in_space()) {
		jolt_settings->mPosition = position;
		jolt_settings->mRotation = rotation;
	} else {
		space->get_body_iface().SetPositionAndRotation(jolt_body->GetID(), position, rotation, JPH::EActivation::DontActivate);
	}
}

Variant JoltArea2D::get_param(PS2DE::AreaParameter p_param) const {
	switch (p_param) {
		case PS2DE::AREA_PARAM_GRAVITY_OVERRIDE_MODE: {
			return get_gravity_mode();
		}
		case PS2DE::AREA_PARAM_GRAVITY: {
			return get_gravity();
		}
		case PS2DE::AREA_PARAM_GRAVITY_VECTOR: {
			return get_gravity_vector();
		}
		case PS2DE::AREA_PARAM_GRAVITY_IS_POINT: {
			return is_point_gravity();
		}
		case PS2DE::AREA_PARAM_GRAVITY_POINT_UNIT_DISTANCE: {
			return get_point_gravity_distance();
		}
		case PS2DE::AREA_PARAM_LINEAR_DAMP_OVERRIDE_MODE: {
			return get_linear_damp_mode();
		}
		case PS2DE::AREA_PARAM_LINEAR_DAMP: {
			return get_linear_damp();
		}
		case PS2DE::AREA_PARAM_ANGULAR_DAMP_OVERRIDE_MODE: {
			return get_angular_damp_mode();
		}
		case PS2DE::AREA_PARAM_ANGULAR_DAMP: {
			return get_angular_damp();
		}
		case PS2DE::AREA_PARAM_PRIORITY: {
			return get_priority();
		}
		default: {
			ERR_FAIL_V_MSG(Variant(), vformat("Unhandled area parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltArea2D::set_param(PS2DE::AreaParameter p_param, const Variant &p_value) {
	switch (p_param) {
		case PS2DE::AREA_PARAM_GRAVITY_OVERRIDE_MODE: {
			set_gravity_mode(static_cast<OverrideMode>(static_cast<int>(p_value)));
		} break;
		case PS2DE::AREA_PARAM_GRAVITY: {
			set_gravity(p_value);
		} break;
		case PS2DE::AREA_PARAM_GRAVITY_VECTOR: {
			set_gravity_vector(p_value);
		} break;
		case PS2DE::AREA_PARAM_GRAVITY_IS_POINT: {
			set_point_gravity(p_value);
		} break;
		case PS2DE::AREA_PARAM_GRAVITY_POINT_UNIT_DISTANCE: {
			set_point_gravity_distance(p_value);
		} break;
		case PS2DE::AREA_PARAM_LINEAR_DAMP_OVERRIDE_MODE: {
			set_linear_damp_mode(static_cast<OverrideMode>(static_cast<int>(p_value)));
		} break;
		case PS2DE::AREA_PARAM_LINEAR_DAMP: {
			set_linear_damp(p_value);
		} break;
		case PS2DE::AREA_PARAM_ANGULAR_DAMP_OVERRIDE_MODE: {
			set_angular_damp_mode(static_cast<OverrideMode>(static_cast<int>(p_value)));
		} break;
		case PS2DE::AREA_PARAM_ANGULAR_DAMP: {
			set_angular_damp(p_value);
		} break;
		case PS2DE::AREA_PARAM_PRIORITY: {
			set_priority(p_value);
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled area parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}
}

void JoltArea2D::set_body_monitor_callback(const Callable &p_callback) {
	if (p_callback == body_monitor_callback) {
		return;
	}

	body_monitor_callback = p_callback;
	_update_sleeping();
}

void JoltArea2D::set_area_monitor_callback(const Callable &p_callback) {
	if (p_callback == area_monitor_callback) {
		return;
	}

	area_monitor_callback = p_callback;
	_update_sleeping();
}

void JoltArea2D::set_monitorable(bool p_monitorable) {
	if (p_monitorable == monitorable) {
		return;
	}

	monitorable = p_monitorable;
	_update_object_layer();
}

bool JoltArea2D::can_monitor(const JoltBody2D &p_other) const {
	return is_monitoring_bodies() && (collision_mask & p_other.get_collision_layer()) != 0;
}

bool JoltArea2D::can_monitor(const JoltArea2D &p_other) const {
	return is_monitoring_areas() && p_other.is_monitorable() && (collision_mask & p_other.get_collision_layer()) != 0;
}

bool JoltArea2D::can_interact_with(const JoltBody2D &p_other) const {
	return can_monitor(p_other);
}

bool JoltArea2D::can_interact_with(const JoltArea2D &p_other) const {
	return can_monitor(p_other) || p_other.can_monitor(*this);
}

void JoltArea2D::set_priority(real_t p_priority) {
	priority = p_priority;
}

void JoltArea2D::set_gravity(real_t p_gravity) {
	gravity = p_gravity;
}

void JoltArea2D::set_point_gravity(bool p_enabled) {
	point_gravity = p_enabled;
}

void JoltArea2D::set_point_gravity_distance(real_t p_distance) {
	point_gravity_distance = p_distance;
}

void JoltArea2D::set_linear_damp(real_t p_damp) {
	linear_damp = p_damp;
}

void JoltArea2D::set_angular_damp(real_t p_damp) {
	angular_damp = p_damp;
}

void JoltArea2D::set_gravity_mode(OverrideMode p_mode) {
	gravity_mode = p_mode;
}

void JoltArea2D::set_linear_damp_mode(OverrideMode p_mode) {
	linear_damp_mode = p_mode;
}

void JoltArea2D::set_angular_damp_mode(OverrideMode p_mode) {
	angular_damp_mode = p_mode;
}

void JoltArea2D::set_gravity_vector(const Vector2 &p_vector) {
	gravity_vector = p_vector;
}

Vector2 JoltArea2D::compute_gravity(const Vector2 &p_position) const {
	if (!point_gravity) {
		return gravity_vector * gravity;
	}

	// Point gravity: the vector is the centre in the area's local frame.
	const Vector2 point = get_transform().xform(gravity_vector);
	const Vector2 to_point = point - p_position;
	const real_t to_point_dist_sq = MAX(to_point.length_squared(), real_t(CMP_EPSILON));
	const Vector2 to_point_dir = to_point / Math::sqrt(to_point_dist_sq);

	if (point_gravity_distance == real_t(0.0)) {
		return to_point_dir * gravity;
	}

	const real_t gravity_dist_sq = point_gravity_distance * point_gravity_distance;

	return to_point_dir * (gravity * gravity_dist_sq / to_point_dist_sq);
}

void JoltArea2D::body_shape_entered(const JPH::BodyID &, const JPH::SubShapeID &, const JPH::SubShapeID &) {
	// WP4: record the shape pair and queue the enter event.
}

bool JoltArea2D::body_shape_exited(const JPH::BodyID &, const JPH::SubShapeID &, const JPH::SubShapeID &) {
	// WP4: drop the shape pair and queue the exit event.
	return false;
}

void JoltArea2D::area_shape_entered(const JPH::BodyID &, const JPH::SubShapeID &, const JPH::SubShapeID &) {
	// WP4: record the shape pair and queue the enter event.
}

bool JoltArea2D::area_shape_exited(const JPH::BodyID &, const JPH::SubShapeID &, const JPH::SubShapeID &) {
	// WP4: drop the shape pair and queue the exit event.
	return false;
}

bool JoltArea2D::shape_exited(const JPH::BodyID &p_body_id, const JPH::SubShapeID &p_other_shape_id, const JPH::SubShapeID &p_self_shape_id) {
	return body_shape_exited(p_body_id, p_other_shape_id, p_self_shape_id) || area_shape_exited(p_body_id, p_other_shape_id, p_self_shape_id);
}

void JoltArea2D::call_queries() {
	// WP4: flush the queued enter and exit events to the monitor callbacks.
}
