/**************************************************************************/
/*  jolt_body_2d.cpp                                                      */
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

#include "jolt_body_2d.h"

#include "../../spaces/jolt_broad_phase_layer.h"
#include "../joints/jolt_joint_2d.h"
#include "../jolt_project_settings_2d.h"
#include "../misc/jolt_2d_conversions.h"
#include "../shapes/jolt_shape_2d.h"
#include "../spaces/jolt_space_2d.h"
#include "jolt_area_2d.h"
#include "jolt_group_filter_2d.h"
#include "jolt_physics_direct_body_state_2d.h"

// WP1 version: the body joins its space, keeps its transform, velocities, mode, mass and material, and runs its
// callbacks. WP3 adds force, gravity and damping integration, contact reporting depth, CCD and the full mass model.

JPH::BroadPhaseLayer JoltBody2D::_get_broad_phase_layer() const {
	switch (mode) {
		case PS2DE::BODY_MODE_STATIC: {
			return _is_big() ? JoltBroadPhaseLayer::BODY_STATIC_BIG : JoltBroadPhaseLayer::BODY_STATIC;
		}
		case PS2DE::BODY_MODE_KINEMATIC:
		case PS2DE::BODY_MODE_RIGID:
		case PS2DE::BODY_MODE_RIGID_LINEAR: {
			return JoltBroadPhaseLayer::BODY_DYNAMIC;
		}
		default: {
			ERR_FAIL_V_MSG(JoltBroadPhaseLayer::BODY_STATIC, vformat("Unhandled body mode: '%d'. This should not happen. Please report this.", static_cast<int>(mode)));
		}
	}
}

JPH::ObjectLayer JoltBody2D::_get_object_layer() const {
	ERR_FAIL_NULL_V(space, 0);

	if (jolt_shape == nullptr || jolt_shape->GetType() == JPH::EShapeType::Empty) {
		// No point doing collision checks against a shapeless object.
		return space->map_to_object_layer(_get_broad_phase_layer(), 0, 0);
	}

	return space->map_to_object_layer(_get_broad_phase_layer(), collision_layer, collision_mask);
}

JPH::EMotionType JoltBody2D::_get_motion_type() const {
	switch (mode) {
		case PS2DE::BODY_MODE_STATIC: {
			return JPH::EMotionType::Static;
		}
		case PS2DE::BODY_MODE_KINEMATIC: {
			return JPH::EMotionType::Kinematic;
		}
		case PS2DE::BODY_MODE_RIGID:
		case PS2DE::BODY_MODE_RIGID_LINEAR: {
			return JPH::EMotionType::Dynamic;
		}
		default: {
			ERR_FAIL_V_MSG(JPH::EMotionType::Static, vformat("Unhandled body mode: '%d'. This should not happen. Please report this.", static_cast<int>(mode)));
		}
	}
}

void JoltBody2D::_add_to_space() {
	jolt_shape = build_shapes(true);

	JPH::CollisionGroup::GroupID group_id = 0;
	JPH::CollisionGroup::SubGroupID sub_group_id = 0;
	JoltGroupFilter2D::encode_object(this, group_id, sub_group_id);

	jolt_settings->mUserData = reinterpret_cast<JPH::uint64>(this);
	jolt_settings->mObjectLayer = _get_object_layer();
	jolt_settings->mCollisionGroup = JPH::CollisionGroup(nullptr, group_id, sub_group_id);
	jolt_settings->mMotionType = _get_motion_type();
	jolt_settings->mAllowedDOFs = _calculate_allowed_dofs();
	jolt_settings->mAllowDynamicOrKinematic = true;
	jolt_settings->mUseManifoldReduction = !reports_contacts();
	jolt_settings->mAllowSleeping = is_sleep_actually_allowed();
	jolt_settings->mLinearDamping = 0.0f;
	jolt_settings->mAngularDamping = 0.0f;
	jolt_settings->mGravityFactor = 0.0f;
	jolt_settings->mMaxLinearVelocity = JoltUnits2D::length_to_jolt(JoltProjectSettings2D::max_linear_velocity);
	jolt_settings->mMaxAngularVelocity = JoltProjectSettings2D::max_angular_velocity;
	jolt_settings->mMotionQuality = ccd_mode == PS2DE::CCD_MODE_DISABLED ? JPH::EMotionQuality::Discrete : JPH::EMotionQuality::LinearCast;

	jolt_settings->mOverrideMassProperties = JPH::EOverrideMassProperties::MassAndInertiaProvided;
	jolt_settings->mMassPropertiesOverride = _calculate_mass_properties();

	jolt_settings->SetShape(jolt_shape);

	JPH::Body *new_jolt_body = space->add_object(*this, *jolt_settings, sleep_initially);
	if (new_jolt_body == nullptr) {
		return;
	}

	jolt_body = new_jolt_body;

	delete jolt_settings;
	jolt_settings = nullptr;
}

void JoltBody2D::_enqueue_call_queries() {
	// Called from the body activation listener on multiple threads during the step.
	if (space != nullptr) {
		space->enqueue_call_queries(&call_queries_element);
	}
}

void JoltBody2D::_dequeue_call_queries() {
	if (space != nullptr) {
		space->dequeue_call_queries(&call_queries_element);
	}
}

JPH::EAllowedDOFs JoltBody2D::_calculate_allowed_dofs() const {
	if (is_static()) {
		return JPH::EAllowedDOFs::All;
	}

	// Bodies move in the XY plane and turn about Z only (PLAN-B D5); rigid-linear bodies do not turn.
	if (is_rigid_linear()) {
		return JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY;
	}

	return JPH::EAllowedDOFs::Plane2D;
}

JPH::MassProperties JoltBody2D::_calculate_mass_properties() const {
	// Godot 2D mass model (PLAN-B D7): the mass is split between the enabled shapes by area, each shape adds its own
	// moment of inertia plus the parallel-axis term about the centre of mass. A set inertia replaces the computed one.
	// Jolt takes the inertia about the shape's centre of mass, which JoltShapedObject2D::_try_build_shape places at
	// calculate_center_of_mass_local(), so the parallel-axis term uses that same point.
	real_t inertia_px = inertia;

	if (inertia_px <= 0.0) {
		real_t total_area = real_t(0.0);
		uint32_t enabled_count = 0;
		for (const JoltShapeInstance2D &instance : shapes) {
			if (instance.is_enabled()) {
				total_area += instance.get_shape()->get_area() * Math::abs(instance.get_scale().x * instance.get_scale().y);
				enabled_count++;
			}
		}

		const Vector2 center_of_mass = calculate_center_of_mass_local();

		inertia_px = real_t(0.0);
		for (const JoltShapeInstance2D &instance : shapes) {
			if (instance.is_disabled()) {
				continue;
			}

			const real_t shape_area = instance.get_shape()->get_area() * Math::abs(instance.get_scale().x * instance.get_scale().y);
			const real_t shape_mass = total_area > 0.0 ? mass * shape_area / total_area : mass / static_cast<real_t>(enabled_count);
			const Vector2 offset = instance.get_transform_unscaled().get_origin() - center_of_mass;

			inertia_px += instance.get_shape()->get_moment_of_inertia(shape_mass, instance.get_scale()) + shape_mass * offset.length_squared();
		}
	}

	// A shapeless or point-like body still needs a finite inertia in Jolt.
	const float inertia_jolt = MAX(JoltUnits2D::area_to_jolt(inertia_px), 1.0e-6f);

	JPH::MassProperties mass_properties;
	mass_properties.mMass = static_cast<float>(mass);
	mass_properties.mInertia = JPH::Mat44::sScale(inertia_jolt);

	return mass_properties;
}

void JoltBody2D::_update_mass_properties() {
	if (in_space() && !is_static()) {
		jolt_body->GetMotionPropertiesUnchecked()->SetMassProperties(_calculate_allowed_dofs(), _calculate_mass_properties());
	}
}

void JoltBody2D::_update_sleep_allowed() {
	const bool value = is_sleep_actually_allowed();

	if (!in_space()) {
		jolt_settings->mAllowSleeping = value;
	} else {
		jolt_body->SetAllowSleeping(value);
	}
}

void JoltBody2D::_update_group_filter() {
	JPH::GroupFilter *group_filter = !exceptions.is_empty() ? JoltGroupFilter2D::instance : nullptr;

	if (!in_space()) {
		jolt_settings->mCollisionGroup.SetGroupFilter(group_filter);
	} else {
		jolt_body->GetCollisionGroup().SetGroupFilter(group_filter);
	}
}

void JoltBody2D::_mode_changed() {
	_update_object_layer();

	if (is_kinematic()) {
		kinematic_transform = get_transform();
	}

	_update_mass_properties();
	_update_sleep_allowed();
	wake_up();
}

void JoltBody2D::_shapes_committed() {
	JoltShapedObject2D::_shapes_committed();

	_update_mass_properties();
	wake_up();
}

void JoltBody2D::_space_changing() {
	JoltShapedObject2D::_space_changing();

	// A Jolt constraint must leave the space before its bodies do, so the joints drop their constraints here and make
	// them again in _space_changed().
	for (JoltJoint2D *joint : joints) {
		joint->destroy();
	}

	sleep_initially = is_sleeping();

	areas.clear();
	_dequeue_call_queries();
}

void JoltBody2D::_space_changed() {
	JoltShapedObject2D::_space_changed();

	if (is_kinematic()) {
		kinematic_transform = get_transform();
	}

	_update_group_filter();
	_update_sleep_allowed();

	for (JoltJoint2D *joint : joints) {
		joint->rebuild();
	}
}

void JoltBody2D::_transform_changed() {
	wake_up();
}

void JoltBody2D::_exceptions_changed() {
	_update_group_filter();
}

JoltBody2D::JoltBody2D() :
		JoltShapedObject2D(OBJECT_TYPE_BODY),
		call_queries_element(this) {
}

JoltBody2D::~JoltBody2D() {
	// Joints outlive their bodies: the server frees joint RIDs separately. Leave each joint inactive instead of pointing
	// at this body. body_freed() changes this body's joint list, so walk a copy.
	const LocalVector<JoltJoint2D *> joints_to_detach = joints;
	for (JoltJoint2D *joint : joints_to_detach) {
		joint->body_freed(this);
	}

	if (direct_state != nullptr) {
		memdelete(direct_state);
		direct_state = nullptr;
	}
}

void JoltBody2D::set_transform(const Transform2D &p_transform) {
	Vector2 body_scale;
	const Transform2D transform = _decompose(p_transform, body_scale, vformat("An invalid transform was passed to physics body '%s'.", to_string()));

	JPH::RVec3 position;
	JPH::Quat rotation;
	JoltConv2D::transform_to_jolt(transform, position, rotation);

	if (!in_space()) {
		jolt_settings->mPosition = position;
		jolt_settings->mRotation = rotation;
	} else if (is_kinematic()) {
		kinematic_transform = transform;
	} else {
		space->get_body_iface().SetPositionAndRotation(jolt_body->GetID(), position, rotation, JPH::EActivation::DontActivate);
	}

	_transform_changed();
}

Variant JoltBody2D::get_state(PS2DE::BodyState p_state) const {
	switch (p_state) {
		case PS2DE::BODY_STATE_TRANSFORM: {
			return get_transform();
		}
		case PS2DE::BODY_STATE_LINEAR_VELOCITY: {
			return get_linear_velocity();
		}
		case PS2DE::BODY_STATE_ANGULAR_VELOCITY: {
			return get_angular_velocity();
		}
		case PS2DE::BODY_STATE_SLEEPING: {
			return is_sleeping();
		}
		case PS2DE::BODY_STATE_CAN_SLEEP: {
			return is_sleep_allowed();
		}
		default: {
			ERR_FAIL_V_MSG(Variant(), vformat("Unhandled body state: '%d'. This should not happen. Please report this.", static_cast<int>(p_state)));
		}
	}
}

void JoltBody2D::set_state(PS2DE::BodyState p_state, const Variant &p_value) {
	switch (p_state) {
		case PS2DE::BODY_STATE_TRANSFORM: {
			set_transform(p_value);
		} break;
		case PS2DE::BODY_STATE_LINEAR_VELOCITY: {
			set_linear_velocity(p_value);
		} break;
		case PS2DE::BODY_STATE_ANGULAR_VELOCITY: {
			set_angular_velocity(p_value);
		} break;
		case PS2DE::BODY_STATE_SLEEPING: {
			set_is_sleeping(p_value);
		} break;
		case PS2DE::BODY_STATE_CAN_SLEEP: {
			set_is_sleep_allowed(p_value);
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled body state: '%d'. This should not happen. Please report this.", static_cast<int>(p_state)));
		} break;
	}
}

Variant JoltBody2D::get_param(PS2DE::BodyParameter p_param) const {
	switch (p_param) {
		case PS2DE::BODY_PARAM_BOUNCE: {
			return get_bounce();
		}
		case PS2DE::BODY_PARAM_FRICTION: {
			return get_friction();
		}
		case PS2DE::BODY_PARAM_MASS: {
			return get_mass();
		}
		case PS2DE::BODY_PARAM_INERTIA: {
			return get_inertia();
		}
		case PS2DE::BODY_PARAM_CENTER_OF_MASS: {
			return get_center_of_mass_custom();
		}
		case PS2DE::BODY_PARAM_GRAVITY_SCALE: {
			return get_gravity_scale();
		}
		case PS2DE::BODY_PARAM_LINEAR_DAMP_MODE: {
			return get_linear_damp_mode();
		}
		case PS2DE::BODY_PARAM_ANGULAR_DAMP_MODE: {
			return get_angular_damp_mode();
		}
		case PS2DE::BODY_PARAM_LINEAR_DAMP: {
			return get_linear_damp();
		}
		case PS2DE::BODY_PARAM_ANGULAR_DAMP: {
			return get_angular_damp();
		}
		default: {
			ERR_FAIL_V_MSG(Variant(), vformat("Unhandled body parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltBody2D::set_param(PS2DE::BodyParameter p_param, const Variant &p_value) {
	switch (p_param) {
		case PS2DE::BODY_PARAM_BOUNCE: {
			set_bounce(p_value);
		} break;
		case PS2DE::BODY_PARAM_FRICTION: {
			set_friction(p_value);
		} break;
		case PS2DE::BODY_PARAM_MASS: {
			set_mass(p_value);
		} break;
		case PS2DE::BODY_PARAM_INERTIA: {
			set_inertia(p_value);
		} break;
		case PS2DE::BODY_PARAM_CENTER_OF_MASS: {
			set_center_of_mass_custom(p_value);
		} break;
		case PS2DE::BODY_PARAM_GRAVITY_SCALE: {
			set_gravity_scale(p_value);
		} break;
		case PS2DE::BODY_PARAM_LINEAR_DAMP_MODE: {
			set_linear_damp_mode(static_cast<DampMode>(static_cast<int>(p_value)));
		} break;
		case PS2DE::BODY_PARAM_ANGULAR_DAMP_MODE: {
			set_angular_damp_mode(static_cast<DampMode>(static_cast<int>(p_value)));
		} break;
		case PS2DE::BODY_PARAM_LINEAR_DAMP: {
			set_linear_damp(p_value);
		} break;
		case PS2DE::BODY_PARAM_ANGULAR_DAMP: {
			set_angular_damp(p_value);
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled body parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}
}

void JoltBody2D::set_state_sync_callback(const Callable &p_callback) {
	state_sync_callback = p_callback;
}

void JoltBody2D::set_custom_integration_callback(const Callable &p_callback, const Variant &p_userdata) {
	custom_integration_callback = p_callback;
	custom_integration_userdata = p_userdata;
}

void JoltBody2D::set_custom_integrator(bool p_enabled) {
	if (custom_integrator == p_enabled) {
		return;
	}

	custom_integrator = p_enabled;

	if (in_space()) {
		jolt_body->ResetForce();
		jolt_body->ResetTorque();
	}

	wake_up();
}

bool JoltBody2D::is_sleeping() const {
	if (!in_space()) {
		return sleep_initially;
	}

	return !jolt_body->IsActive();
}

bool JoltBody2D::is_sleep_actually_allowed() const {
	return sleep_allowed && !(is_kinematic() && reports_contacts());
}

void JoltBody2D::set_is_sleeping(bool p_enabled) {
	if (!in_space()) {
		sleep_initially = p_enabled;
	} else if (!is_static()) {
		space->set_is_object_sleeping(jolt_body->GetID(), p_enabled);
	}
}

void JoltBody2D::set_is_sleep_allowed(bool p_enabled) {
	if (sleep_allowed == p_enabled) {
		return;
	}

	sleep_allowed = p_enabled;

	_update_sleep_allowed();
	wake_up();
}

real_t JoltBody2D::get_inverse_mass() const {
	if (!in_space() || is_static() || is_kinematic()) {
		return real_t(0.0);
	}

	return static_cast<real_t>(jolt_body->GetMotionPropertiesUnchecked()->GetInverseMass());
}

real_t JoltBody2D::get_inverse_inertia() const {
	if (!in_space() || is_static() || is_kinematic() || is_rigid_linear()) {
		return real_t(0.0);
	}

	// Jolt keeps 1 / (kg m^2); Godot wants 1 / (kg px^2).
	const float inverse_inertia_jolt = jolt_body->GetMotionPropertiesUnchecked()->GetLocalSpaceInverseInertia()(2, 2);
	return static_cast<real_t>(inverse_inertia_jolt) / JoltUnits2D::area_to_godot(1.0f);
}

void JoltBody2D::set_linear_velocity(const Vector2 &p_velocity) {
	if (!in_space()) {
		jolt_settings->mLinearVelocity = JoltConv2D::vec_to_jolt(p_velocity);
	} else if (is_rigid()) {
		jolt_body->GetMotionPropertiesUnchecked()->SetLinearVelocityClamped(JoltConv2D::vec_to_jolt(p_velocity));
	}

	wake_up();
}

void JoltBody2D::set_angular_velocity(real_t p_velocity) {
	if (!in_space()) {
		jolt_settings->mAngularVelocity = JoltConv2D::angular_velocity_to_jolt(p_velocity);
	} else if (is_rigid_free()) {
		jolt_body->GetMotionPropertiesUnchecked()->SetAngularVelocityClamped(JoltConv2D::angular_velocity_to_jolt(p_velocity));
	}

	wake_up();
}

void JoltBody2D::set_axis_velocity(const Vector2 &p_axis_velocity) {
	const Vector2 axis = p_axis_velocity.normalized();

	Vector2 linear_velocity = get_linear_velocity();
	linear_velocity -= axis * axis.dot(linear_velocity);
	linear_velocity += p_axis_velocity;
	set_linear_velocity(linear_velocity);
}

Vector2 JoltBody2D::get_velocity_at_position(const Vector2 &p_position) const {
	if (unlikely(!in_space())) {
		return Vector2();
	}

	const Vector2 linear_velocity = get_linear_velocity();
	const real_t angular_velocity = get_angular_velocity();
	const Vector2 com_to_position = p_position - get_center_of_mass();

	// The angular velocity crossed with the offset: w x r = (-w r.y, w r.x).
	return linear_velocity + Vector2(-angular_velocity * com_to_position.y, angular_velocity * com_to_position.x);
}

void JoltBody2D::set_center_of_mass_custom(const Vector2 &p_center_of_mass) {
	if (custom_center_of_mass && p_center_of_mass == center_of_mass_custom) {
		return;
	}

	custom_center_of_mass = true;
	center_of_mass_custom = p_center_of_mass;

	_shapes_changed();
}

void JoltBody2D::set_max_contacts_reported(int p_count) {
	ERR_FAIL_INDEX(p_count, MAX_CONTACTS_REPORTED_2D_MAX);

	if (static_cast<int>(contacts.size()) == p_count) {
		return;
	}

	contacts.resize(static_cast<uint32_t>(p_count));
	contact_count = MIN(contact_count, p_count);

	if (!in_space()) {
		jolt_settings->mUseManifoldReduction = !reports_contacts();
	} else {
		space->get_body_iface().SetUseManifoldReduction(jolt_body->GetID(), !reports_contacts());
	}

	_update_sleep_allowed();
	wake_up();
}

void JoltBody2D::add_contact(const JoltBody2D *p_collider, real_t p_depth, int p_shape_index, int p_collider_shape_index, const Vector2 &p_normal, const Vector2 &p_position, const Vector2 &p_collider_position, const Vector2 &p_velocity, const Vector2 &p_collider_velocity, const Vector2 &p_impulse) {
	const int max_contacts = get_max_contacts_reported();
	if (max_contacts == 0) {
		return;
	}

	Contact *contact = nullptr;

	if (contact_count < max_contacts) {
		contact = &contacts[contact_count++];
	} else {
		// Keep the deepest contacts, as Godot does.
		Contact *shallowest = &contacts[0];
		for (int i = 1; i < static_cast<int>(contacts.size()); i++) {
			if (contacts[i].depth < shallowest->depth) {
				shallowest = &contacts[i];
			}
		}

		if (shallowest->depth < p_depth) {
			contact = shallowest;
		}
	}

	if (contact != nullptr) {
		contact->normal = p_normal;
		contact->position = p_position;
		contact->collider_position = p_collider_position;
		contact->velocity = p_velocity;
		contact->collider_velocity = p_collider_velocity;
		contact->impulse = p_impulse;
		contact->collider_id = p_collider->get_instance_id();
		contact->collider_rid = p_collider->get_rid();
		contact->depth = p_depth;
		contact->shape_index = p_shape_index;
		contact->collider_shape_index = p_collider_shape_index;
	}
}

void JoltBody2D::reset_mass_properties() {
	inertia = real_t(0.0);
	custom_center_of_mass = false;
	center_of_mass_custom = Vector2();

	_shapes_changed();
}

void JoltBody2D::apply_force(const Vector2 &p_force, const Vector2 &p_position) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid()) {
		return;
	}

	jolt_body->AddForce(JoltConv2D::vec_to_jolt(p_force), jolt_body->GetPosition() + JoltConv2D::vec_to_jolt(p_position));
	wake_up();
}

void JoltBody2D::apply_central_force(const Vector2 &p_force) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid()) {
		return;
	}

	jolt_body->AddForce(JoltConv2D::vec_to_jolt(p_force));
	wake_up();
}

void JoltBody2D::apply_impulse(const Vector2 &p_impulse, const Vector2 &p_position) {
	if (unlikely(!in_space()) || !is_rigid()) {
		return;
	}

	jolt_body->AddImpulse(JoltConv2D::vec_to_jolt(p_impulse), jolt_body->GetPosition() + JoltConv2D::vec_to_jolt(p_position));
	wake_up();
}

void JoltBody2D::apply_central_impulse(const Vector2 &p_impulse) {
	if (unlikely(!in_space()) || !is_rigid()) {
		return;
	}

	jolt_body->AddImpulse(JoltConv2D::vec_to_jolt(p_impulse));
	wake_up();
}

void JoltBody2D::apply_torque(real_t p_torque) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid_free()) {
		return;
	}

	jolt_body->AddTorque(JPH::Vec3(0.0f, 0.0f, JoltUnits2D::area_to_jolt(p_torque)));
	wake_up();
}

void JoltBody2D::apply_torque_impulse(real_t p_impulse) {
	if (unlikely(!in_space()) || !is_rigid_free()) {
		return;
	}

	jolt_body->AddAngularImpulse(JPH::Vec3(0.0f, 0.0f, JoltUnits2D::area_to_jolt(p_impulse)));
	wake_up();
}

void JoltBody2D::add_constant_central_force(const Vector2 &p_force) {
	constant_force += p_force;
	wake_up();
}

void JoltBody2D::add_constant_force(const Vector2 &p_force, const Vector2 &p_position) {
	constant_force += p_force;
	constant_torque += p_position.cross(p_force);
	wake_up();
}

void JoltBody2D::add_constant_torque(real_t p_torque) {
	constant_torque += p_torque;
	wake_up();
}

void JoltBody2D::set_constant_force(const Vector2 &p_force) {
	constant_force = p_force;
	wake_up();
}

void JoltBody2D::set_constant_torque(real_t p_torque) {
	constant_torque = p_torque;
	wake_up();
}

void JoltBody2D::add_collision_exception(const RID &p_excepted_body) {
	exceptions.push_back(p_excepted_body);
	_exceptions_changed();
}

void JoltBody2D::remove_collision_exception(const RID &p_excepted_body) {
	exceptions.erase(p_excepted_body);
	_exceptions_changed();
}

bool JoltBody2D::has_collision_exception(const RID &p_excepted_body) const {
	return exceptions.find(p_excepted_body) >= 0;
}

void JoltBody2D::add_area(JoltArea2D *p_area) {
	uint32_t i = 0;
	for (; i < areas.size(); i++) {
		if (p_area->get_priority() > areas[i]->get_priority()) {
			break;
		}
	}

	areas.insert(i, p_area);
}

void JoltBody2D::remove_area(JoltArea2D *p_area) {
	areas.erase(p_area);
}

void JoltBody2D::update_area(JoltArea2D *p_area, bool p_priority_changed) {
	if (p_priority_changed) {
		areas.erase(p_area);
		add_area(p_area);
	}
}

void JoltBody2D::add_joint(JoltJoint2D *p_joint) {
	joints.push_back(p_joint);
	wake_up();
}

void JoltBody2D::remove_joint(JoltJoint2D *p_joint) {
	joints.erase(p_joint);
	wake_up();
}

void JoltBody2D::call_queries() {
	if (!custom_integration_callback.is_null()) {
		const Variant direct_state_variant = get_direct_state();
		const Variant *args[2] = { &direct_state_variant, &custom_integration_userdata };
		const int argc = custom_integration_userdata.get_type() != Variant::NIL ? 2 : 1;

		Callable::CallError ce;
		Variant ret;
		custom_integration_callback.callp(args, argc, ret, ce);

		if (unlikely(ce.error != Callable::CallError::CALL_OK)) {
			if (ce.error == Callable::CallError::CALL_ERROR_INSTANCE_IS_NULL) {
				// Godot's own servers check `is_valid` first, so a freed target is silently dropped.
				custom_integration_callback = Callable();
			} else {
				ERR_PRINT_ONCE(vformat("Failed to call force integration callback for '%s'. It returned the following error: '%s'.", to_string(), Variant::get_callable_error_text(custom_integration_callback, args, argc, ce)));
			}
		}
	}

	if (!state_sync_callback.is_null()) {
		const Variant direct_state_variant = get_direct_state();
		const Variant *args[1] = { &direct_state_variant };

		Callable::CallError ce;
		Variant ret;
		state_sync_callback.callp(args, 1, ret, ce);

		if (unlikely(ce.error != Callable::CallError::CALL_OK)) {
			if (ce.error == Callable::CallError::CALL_ERROR_INSTANCE_IS_NULL) {
				state_sync_callback = Callable();
			} else {
				ERR_PRINT_ONCE(vformat("Failed to call state synchronization callback for '%s'. It returned the following error: '%s'.", to_string(), Variant::get_callable_error_text(state_sync_callback, args, 1, ce)));
			}
		}
	}
}

void JoltBody2D::pre_step(float p_step) {
	JoltShapedObject2D::pre_step(p_step);

	if (is_kinematic()) {
		jolt_body->SetLinearVelocity(JPH::Vec3::sZero());
		jolt_body->SetAngularVelocity(JPH::Vec3::sZero());

		JPH::RVec3 new_position;
		JPH::Quat new_rotation;
		JoltConv2D::transform_to_jolt(kinematic_transform, new_position, new_rotation);

		if (new_position != jolt_body->GetPosition() || new_rotation != jolt_body->GetRotation()) {
			jolt_body->MoveKinematic(new_position, new_rotation, p_step);
		}
	}

	if (_should_call_queries()) {
		_enqueue_call_queries();
	}

	contact_count = 0;
}

void JoltBody2D::on_wake_up() {
	// Called from the body activation listener on multiple threads during the step.
	if (_should_call_queries()) {
		_enqueue_call_queries();
	}
}

JoltPhysicsDirectBodyState2D *JoltBody2D::get_direct_state() {
	if (direct_state == nullptr) {
		direct_state = memnew(JoltPhysicsDirectBodyState2D(this));
	}

	return direct_state;
}

void JoltBody2D::set_mode(PS2DE::BodyMode p_mode) {
	if (p_mode == mode) {
		return;
	}

	mode = p_mode;

	if (!in_space()) {
		_mode_changed();
		return;
	}

	const JPH::EMotionType motion_type = _get_motion_type();

	if (motion_type == JPH::EMotionType::Static) {
		put_to_sleep();
	}

	jolt_body->SetMotionType(motion_type);

	if (motion_type != JPH::EMotionType::Static) {
		wake_up();
	}

	if (motion_type == JPH::EMotionType::Kinematic) {
		jolt_body->SetLinearVelocity(JPH::Vec3::sZero());
		jolt_body->SetAngularVelocity(JPH::Vec3::sZero());
	}

	_mode_changed();
}

void JoltBody2D::set_ccd_mode(PS2DE::CCDMode p_mode) {
	ccd_mode = p_mode;

	const JPH::EMotionQuality quality = ccd_mode == PS2DE::CCD_MODE_DISABLED ? JPH::EMotionQuality::Discrete : JPH::EMotionQuality::LinearCast;

	if (!in_space()) {
		jolt_settings->mMotionQuality = quality;
	} else {
		space->get_body_iface().SetMotionQuality(jolt_body->GetID(), quality);
	}
}

void JoltBody2D::set_mass(real_t p_mass) {
	if (p_mass == mass) {
		return;
	}

	ERR_FAIL_COND_MSG(p_mass <= 0.0, vformat("Mass of '%s' must be greater than zero.", to_string()));

	mass = p_mass;
	_update_mass_properties();
}

void JoltBody2D::set_inertia(real_t p_inertia) {
	if (p_inertia == inertia) {
		return;
	}

	inertia = p_inertia;
	_update_mass_properties();
}

real_t JoltBody2D::get_bounce() const {
	if (!in_space()) {
		return static_cast<real_t>(jolt_settings->mRestitution);
	}

	return static_cast<real_t>(jolt_body->GetRestitution());
}

void JoltBody2D::set_bounce(real_t p_bounce) {
	if (!in_space()) {
		jolt_settings->mRestitution = static_cast<float>(p_bounce);
	} else {
		jolt_body->SetRestitution(static_cast<float>(p_bounce));
	}
}

real_t JoltBody2D::get_friction() const {
	if (!in_space()) {
		return static_cast<real_t>(jolt_settings->mFriction);
	}

	return static_cast<real_t>(jolt_body->GetFriction());
}

void JoltBody2D::set_friction(real_t p_friction) {
	if (!in_space()) {
		jolt_settings->mFriction = static_cast<float>(p_friction);
	} else {
		jolt_body->SetFriction(static_cast<float>(p_friction));
	}
}

void JoltBody2D::set_gravity_scale(real_t p_scale) {
	gravity_scale = p_scale;
	wake_up();
}

void JoltBody2D::set_linear_damp(real_t p_damp) {
	if (p_damp < 0.0) {
		WARN_PRINT(vformat("Invalid linear damp for '%s'. Linear damp values less than 0 are not supported. Values are clamped to 0.", to_string()));
		p_damp = real_t(0.0);
	}

	linear_damp = p_damp;
}

void JoltBody2D::set_angular_damp(real_t p_damp) {
	if (p_damp < 0.0) {
		WARN_PRINT(vformat("Invalid angular damp for '%s'. Angular damp values less than 0 are not supported. Values are clamped to 0.", to_string()));
		p_damp = real_t(0.0);
	}

	angular_damp = p_damp;
}

void JoltBody2D::set_linear_damp_mode(DampMode p_mode) {
	linear_damp_mode = p_mode;
}

void JoltBody2D::set_angular_damp_mode(DampMode p_mode) {
	angular_damp_mode = p_mode;
}

bool JoltBody2D::can_interact_with(const JoltBody2D &p_other) const {
	return (can_collide_with(p_other) || p_other.can_collide_with(*this)) && !has_collision_exception(p_other.get_rid()) && !p_other.has_collision_exception(rid);
}

bool JoltBody2D::can_interact_with(const JoltArea2D &p_other) const {
	return p_other.can_interact_with(*this);
}

// Defined with the body because it is the body's destructor that calls it (WP3 may move it to jolt_joint_2d.cpp).
void JoltJoint2D::body_freed(JoltBody2D *p_body) {
	destroy();

	JoltBody2D *other_body = p_body == body_a ? body_b : body_a;
	if (other_body != nullptr && other_body != p_body) {
		other_body->remove_joint(this);
	}

	body_a = nullptr;
	body_b = nullptr;
}
