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

#include "core/os/rw_lock.h"
#include "core/templates/hash_map.h"
#include "servers/physics_2d/physics_server_2d_constants.h"

#include <Jolt/Physics/Body/MotionProperties.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionDispatch.h>
#include <Jolt/Physics/Collision/ShapeCast.h>

// Bodies (PLAN-B 5.3, WP3). Gravity and damping come from the overlapping areas and the space's default area and are
// integrated here before Jolt's step, the same way GodotBody2D::integrate_forces does it (PLAN-B D8).

namespace {

// Moment of inertia (kg m^2) that stands for Godot's zero inertia (inverse inertia 0): the body still turns with a set
// angular velocity, but torques and contacts cannot turn it. Godot gets there when every shape has a zero-area bound.
constexpr float JOLT_BODY_2D_INFINITE_INERTIA = 1.0e20f;

// Surface velocity of static and kinematic bodies (Godot's constant linear and angular velocity, PLAN-B 5.3 and T-B13).
// The contract header has no member for it, so it is kept here, keyed by the body's RID. It is written only between
// steps and read by the contact listener on Jolt's threads during the step, hence the read-write lock.
struct JoltSurfaceVelocity2D {
	Vector2 linear;
	real_t angular = real_t(0.0);

	bool is_zero() const { return linear == Vector2() && angular == real_t(0.0); }
};

class JoltSurfaceVelocities2D {
	HashMap<uint64_t, JoltSurfaceVelocity2D> velocities;
	mutable RWLock lock;

public:
	JoltSurfaceVelocity2D get(const RID &p_rid) const {
		RWLockRead read_lock(lock);
		const JoltSurfaceVelocity2D *velocity = velocities.getptr(p_rid.get_id());
		return velocity != nullptr ? *velocity : JoltSurfaceVelocity2D();
	}

	void set(const RID &p_rid, const JoltSurfaceVelocity2D &p_velocity) {
		RWLockWrite write_lock(lock);
		if (p_velocity.is_zero()) {
			velocities.erase(p_rid.get_id());
		} else {
			velocities.insert(p_rid.get_id(), p_velocity);
		}
	}

	void erase(const RID &p_rid) {
		RWLockWrite write_lock(lock);
		velocities.erase(p_rid.get_id());
	}
};

JoltSurfaceVelocities2D &jolt_surface_velocities_2d() {
	static JoltSurfaceVelocities2D surface_velocities;
	return surface_velocities;
}

// Wakes the bodies around a static body that moved or started carrying things, as GodotBody2D::wakeup_neighbours does.
// Static bodies are never active themselves, so Jolt does not do it.
void jolt_wake_up_bodies_around(JoltSpace2D &p_space, const JPH::AABox &p_bounds) {
	JPH::AABox bounds = p_bounds;
	bounds.ExpandBy(JPH::Vec3::sReplicate(JoltUnits2D::margin_to_jolt(real_t(1.0))));
	p_space.get_body_iface().ActivateBodiesInAABox(bounds, JPH::BroadPhaseLayerFilter(), JPH::ObjectLayerFilter());
}

bool jolt_area_has_override(const JoltArea2D &p_area) {
	return p_area.get_gravity_mode() != PS2DE::AREA_SPACE_OVERRIDE_DISABLED || p_area.get_linear_damp_mode() != PS2DE::AREA_SPACE_OVERRIDE_DISABLED || p_area.get_angular_damp_mode() != PS2DE::AREA_SPACE_OVERRIDE_DISABLED;
}

// The area that splits a body's mass between its shapes; the same weighting as
// JoltShapedObject2D::calculate_center_of_mass_local, so the inertia is taken about the centre of mass Jolt uses.
real_t jolt_mass_area(const JoltShapeInstance2D &p_instance) {
	const Vector2 &scale = p_instance.get_scale();
	return p_instance.get_shape()->get_area() * Math::abs(scale.x * scale.y);
}

void jolt_collide_never(const JPH::Shape *, const JPH::Shape *, JPH::Vec3Arg, JPH::Vec3Arg, JPH::Mat44Arg, JPH::Mat44Arg, const JPH::SubShapeIDCreator &, const JPH::SubShapeIDCreator &, const JPH::CollideShapeSettings &, JPH::CollideShapeCollector &, const JPH::ShapeFilter &) {
}

void jolt_cast_never(const JPH::ShapeCast &, const JPH::ShapeCastSettings &, const JPH::Shape *, JPH::Vec3Arg, const JPH::ShapeFilter &, JPH::Mat44Arg, const JPH::SubShapeIDCreator &, const JPH::SubShapeIDCreator &, JPH::CastShapeCollector &) {
}

// Godot never collides two concave shapes (ConcavePolygonShape2D and WorldBoundaryShape2D, built as Jolt meshes and
// planes). Jolt has no collide or cast function for mesh/plane against mesh/plane and asserts on them in debug builds;
// in release builds it reports nothing. Registering "no contact" for exactly these sub-shape pairs gives Godot's result
// while the convex shapes of the same bodies still collide. The dispatch table is process-wide and this only replaces
// Jolt's asserting placeholders, so the 3D server's results do not change.
bool jolt_register_non_convex_pairs() {
	static constexpr JPH::EShapeSubType non_convex_sub_types[] = { JPH::EShapeSubType::Mesh, JPH::EShapeSubType::Plane };

	for (const JPH::EShapeSubType sub_type1 : non_convex_sub_types) {
		for (const JPH::EShapeSubType sub_type2 : non_convex_sub_types) {
			JPH::CollisionDispatch::sRegisterCollideShape(sub_type1, sub_type2, jolt_collide_never);
			JPH::CollisionDispatch::sRegisterCastShape(sub_type1, sub_type2, jolt_cast_never);
		}
	}

	return true;
}

bool jolt_recorder_failed(JPH::StateRecorder &p_recorder) {
	// StateRecorder inherits IsFailed from both StreamIn and StreamOut.
	return static_cast<JPH::StreamIn &>(p_recorder).IsFailed();
}

} // namespace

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
	jolt_settings->mEnhancedInternalEdgeRemoval = JoltProjectSettings2D::use_enhanced_internal_edge_removal_for_bodies;
	jolt_settings->mCollideKinematicVsNonDynamic = reports_contacts() && JoltProjectSettings2D::generate_all_kinematic_contacts;
	jolt_settings->mUseManifoldReduction = !reports_contacts();
	jolt_settings->mAllowSleeping = is_sleep_actually_allowed();
	jolt_settings->mLinearDamping = 0.0f;
	jolt_settings->mAngularDamping = 0.0f;
	jolt_settings->mGravityFactor = 0.0f;
	// Both limits are project settings in metres and radians already.
	jolt_settings->mMaxLinearVelocity = JoltProjectSettings2D::max_linear_velocity;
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
	// Godot 2D mass model (GodotBody2D::update_mass_properties, PLAN-B D7): the enabled shapes share the mass by area,
	// and each adds its own moment of inertia plus the parallel-axis term about the centre of mass. Jolt takes the
	// inertia about the built shape's centre of mass, which JoltShapedObject2D::_try_build_shape places at
	// calculate_center_of_mass_local(), so the parallel-axis term uses that same point. Shapes without area add nothing,
	// as in Godot. A set inertia replaces the computed one.
	real_t inertia_px = inertia;

	if (inertia_px <= real_t(0.0)) {
		real_t total_area = real_t(0.0);
		for (const JoltShapeInstance2D &instance : shapes) {
			if (instance.is_enabled()) {
				total_area += jolt_mass_area(instance);
			}
		}

		const Vector2 center_of_mass = calculate_center_of_mass_local();

		inertia_px = real_t(0.0);

		for (const JoltShapeInstance2D &instance : shapes) {
			if (instance.is_disabled()) {
				continue;
			}

			const real_t shape_area = jolt_mass_area(instance);
			if (shape_area <= real_t(0.0) || total_area <= real_t(0.0)) {
				continue;
			}

			const real_t shape_mass = mass * shape_area / total_area;
			const Vector2 shape_offset = instance.get_transform_unscaled().get_origin() - center_of_mass;

			inertia_px += instance.get_shape()->get_moment_of_inertia(shape_mass, instance.get_scale()) + shape_mass * shape_offset.length_squared();
		}
	}

	// Godot's zero inertia (a shapeless body, or one whose shapes have no area) cannot be turned by forces.
	const float inertia_jolt = inertia_px > real_t(0.0) ? JoltUnits2D::area_to_jolt(inertia_px) : JOLT_BODY_2D_INFINITE_INERTIA;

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

	// Jolt constraints hold their points relative to the bodies' centres of mass, which a shape change can move, so the
	// joints are made again from their stored anchors (as JoltBody3D does).
	for (JoltJoint2D *joint : joints) {
		joint->rebuild();
	}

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
	// Once per process, after jolt_initialize() (servers create bodies only after it).
	static const bool non_convex_pairs_registered = jolt_register_non_convex_pairs();
	CRASH_COND(!non_convex_pairs_registered);
}

JoltBody2D::~JoltBody2D() {
	// Joints outlive their bodies: the server frees joint RIDs separately. Leave each joint inactive instead of pointing
	// at this body. body_freed() changes this body's joint list, so walk a copy.
	const LocalVector<JoltJoint2D *> joints_to_detach = joints;
	for (JoltJoint2D *joint : joints_to_detach) {
		joint->body_freed(this);
	}

	jolt_surface_velocities_2d().erase(rid);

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
		// Reached in pre_step with MoveKinematic, so the body has the velocity of the move (PLAN-B 6.6, T-B4).
		kinematic_transform = transform;
	} else {
		const JPH::AABox old_bounds = jolt_body->GetWorldSpaceBounds();

		space->get_body_iface().SetPositionAndRotation(jolt_body->GetID(), position, rotation, JPH::EActivation::DontActivate);

		if (is_static()) {
			jolt_wake_up_bodies_around(*space, old_bounds);
			jolt_wake_up_bodies_around(*space, jolt_body->GetWorldSpaceBounds());
		}
	}

	_transform_changed();
}

Variant JoltBody2D::get_state(PS2DE::BodyState p_state) const {
	switch (p_state) {
		case PS2DE::BODY_STATE_TRANSFORM: {
			return get_transform();
		}
		case PS2DE::BODY_STATE_LINEAR_VELOCITY: {
			// Static and kinematic bodies report their constant (surface) velocity on top of their own, as in Godot.
			if (is_static() || is_kinematic()) {
				return get_linear_velocity() + jolt_surface_velocities_2d().get(rid).linear;
			}
			return get_linear_velocity();
		}
		case PS2DE::BODY_STATE_ANGULAR_VELOCITY: {
			if (is_static() || is_kinematic()) {
				return get_angular_velocity() + jolt_surface_velocities_2d().get(rid).angular;
			}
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
			// Godot ignores this for static and kinematic bodies.
			if (is_rigid()) {
				set_is_sleeping(p_value);
			}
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
			// Godot reads back the computed inertia while it is automatic.
			if (inertia > real_t(0.0)) {
				return inertia;
			}
			const float inertia_jolt = _calculate_mass_properties().mInertia(2, 2);
			return inertia_jolt >= JOLT_BODY_2D_INFINITE_INERTIA ? real_t(0.0) : JoltUnits2D::area_to_godot(inertia_jolt);
		}
		case PS2DE::BODY_PARAM_CENTER_OF_MASS: {
			// Godot reads back the local centre of mass, computed or custom.
			return calculate_center_of_mass_local();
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

	if (in_space() && is_rigid()) {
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
		// Jolt clears the velocities of a body it deactivates, as Godot does when a body is put to sleep.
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
	if (!in_space() || !is_rigid()) {
		return real_t(0.0);
	}

	return static_cast<real_t>(jolt_body->GetMotionPropertiesUnchecked()->GetInverseMass());
}

real_t JoltBody2D::get_inverse_inertia() const {
	if (!in_space() || !is_rigid_free()) {
		return real_t(0.0);
	}

	// Jolt keeps 1 / (kg m^2); Godot wants 1 / (kg px^2).
	const float inverse_inertia_jolt = jolt_body->GetMotionPropertiesUnchecked()->GetLocalSpaceInverseInertia()(2, 2);
	if (inverse_inertia_jolt <= 2.0f / JOLT_BODY_2D_INFINITE_INERTIA) {
		return real_t(0.0);
	}

	return static_cast<real_t>(inverse_inertia_jolt) / JoltUnits2D::area_to_godot(1.0f);
}

void JoltBody2D::set_linear_velocity(const Vector2 &p_velocity) {
	if (is_static() || is_kinematic()) {
		// Godot's constant linear velocity: the body itself does not move, but what touches it is carried along.
		JoltSurfaceVelocity2D surface_velocity = jolt_surface_velocities_2d().get(rid);
		surface_velocity.linear = p_velocity;
		jolt_surface_velocities_2d().set(rid, surface_velocity);

		if (in_space() && is_static()) {
			jolt_wake_up_bodies_around(*space, jolt_body->GetWorldSpaceBounds());
		}
	} else if (!in_space()) {
		jolt_settings->mLinearVelocity = JoltConv2D::vec_to_jolt(p_velocity);
	} else {
		jolt_body->GetMotionPropertiesUnchecked()->SetLinearVelocityClamped(JoltConv2D::vec_to_jolt(p_velocity));
	}

	wake_up();
}

void JoltBody2D::set_angular_velocity(real_t p_velocity) {
	if (is_static() || is_kinematic()) {
		JoltSurfaceVelocity2D surface_velocity = jolt_surface_velocities_2d().get(rid);
		surface_velocity.angular = p_velocity;
		jolt_surface_velocities_2d().set(rid, surface_velocity);

		if (in_space() && is_static()) {
			jolt_wake_up_bodies_around(*space, jolt_body->GetWorldSpaceBounds());
		}
	} else if (!in_space()) {
		jolt_settings->mAngularVelocity = JoltConv2D::angular_velocity_to_jolt(p_velocity);
	} else if (is_rigid_free()) {
		jolt_body->GetMotionPropertiesUnchecked()->SetAngularVelocityClamped(JoltConv2D::angular_velocity_to_jolt(p_velocity));
	}

	wake_up();
}

void JoltBody2D::set_axis_velocity(const Vector2 &p_axis_velocity) {
	const Vector2 axis = p_axis_velocity.normalized();

	Vector2 linear_velocity = get_state(PS2DE::BODY_STATE_LINEAR_VELOCITY);
	linear_velocity -= axis * axis.dot(linear_velocity);
	linear_velocity += p_axis_velocity;
	set_linear_velocity(linear_velocity);
}

Vector2 JoltBody2D::get_velocity_at_position(const Vector2 &p_position) const {
	if (unlikely(!in_space())) {
		return Vector2();
	}

	Vector2 linear_velocity = get_linear_velocity();
	real_t angular_velocity = get_angular_velocity();

	// Static and kinematic bodies add their surface velocity, so the contact listener (WP4) and the motion queries'
	// collider velocity (WP5) see what Godot reports.
	if (is_static() || is_kinematic()) {
		const JoltSurfaceVelocity2D surface_velocity = jolt_surface_velocities_2d().get(rid);
		linear_velocity += surface_velocity.linear;
		angular_velocity += surface_velocity.angular;
	}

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
	_update_mass_properties();
}

void JoltBody2D::set_max_contacts_reported(int p_count) {
	ERR_FAIL_INDEX(p_count, PS2DC::MAX_CONTACTS_REPORTED_2D_MAX);

	if (static_cast<int>(contacts.size()) == p_count) {
		return;
	}

	contacts.resize(static_cast<uint32_t>(p_count));
	contact_count = MIN(contact_count, p_count);

	const bool collide_kinematic_vs_non_dynamic = reports_contacts() && JoltProjectSettings2D::generate_all_kinematic_contacts;

	if (!in_space()) {
		jolt_settings->mUseManifoldReduction = !reports_contacts();
		jolt_settings->mCollideKinematicVsNonDynamic = collide_kinematic_vs_non_dynamic;
	} else {
		space->get_body_iface().SetUseManifoldReduction(jolt_body->GetID(), !reports_contacts());
		jolt_body->SetCollideKinematicVsNonDynamic(collide_kinematic_vs_non_dynamic);
	}

	_update_sleep_allowed();
	wake_up();
}

void JoltBody2D::add_contact(const JoltBody2D *p_collider, real_t p_depth, int p_shape_index, int p_collider_shape_index, const Vector2 &p_normal, const Vector2 &p_position, const Vector2 &p_collider_position, const Vector2 &p_velocity, const Vector2 &p_collider_velocity, const Vector2 &p_impulse) {
	const int max_contacts = get_max_contacts_reported();
	if (max_contacts == 0 || p_collider == nullptr) {
		return;
	}

	// Contacts shallower than the threshold are not reported. The default threshold of 0 also drops speculative points
	// (negative depth), as Box2D did (PLAN-B 6.6).
	if (p_depth < contacts_reported_depth_threshold) {
		return;
	}

	Contact *contact = nullptr;

	if (contact_count < max_contacts) {
		contact = &contacts[static_cast<uint32_t>(contact_count++)];
	} else {
		// Keep the deepest contacts, as Godot does.
		Contact *shallowest = &contacts[0];
		for (uint32_t i = 1; i < contacts.size(); i++) {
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

	if (custom_center_of_mass) {
		custom_center_of_mass = false;
		center_of_mass_custom = Vector2();

		_shapes_changed();
	}

	_update_mass_properties();
}

void JoltBody2D::apply_force(const Vector2 &p_force, const Vector2 &p_position) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid() || p_force == Vector2()) {
		return;
	}

	// Godot's offset is from the body origin in global axes. Jolt takes the world point and measures the arm from the
	// centre of mass, which is Godot's `p_position - center_of_mass` (PLAN-B 5.3).
	jolt_body->AddForce(JoltConv2D::vec_to_jolt(p_force), jolt_body->GetPosition() + JoltConv2D::vec_to_jolt(p_position));
	wake_up();
}

void JoltBody2D::apply_central_force(const Vector2 &p_force) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid() || p_force == Vector2()) {
		return;
	}

	jolt_body->AddForce(JoltConv2D::vec_to_jolt(p_force));
	wake_up();
}

void JoltBody2D::apply_impulse(const Vector2 &p_impulse, const Vector2 &p_position) {
	if (unlikely(!in_space()) || !is_rigid() || p_impulse == Vector2()) {
		return;
	}

	jolt_body->AddImpulse(JoltConv2D::vec_to_jolt(p_impulse), jolt_body->GetPosition() + JoltConv2D::vec_to_jolt(p_position));
	wake_up();
}

void JoltBody2D::apply_central_impulse(const Vector2 &p_impulse) {
	if (unlikely(!in_space()) || !is_rigid() || p_impulse == Vector2()) {
		return;
	}

	jolt_body->AddImpulse(JoltConv2D::vec_to_jolt(p_impulse));
	wake_up();
}

void JoltBody2D::apply_torque(real_t p_torque) {
	if (unlikely(!in_space()) || custom_integrator || !is_rigid_free() || p_torque == real_t(0.0)) {
		return;
	}

	jolt_body->AddTorque(JPH::Vec3(0.0f, 0.0f, JoltUnits2D::area_to_jolt(p_torque)));
	wake_up();
}

void JoltBody2D::apply_torque_impulse(real_t p_impulse) {
	if (unlikely(!in_space()) || !is_rigid_free() || p_impulse == real_t(0.0)) {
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
	// As GodotBody2D: the arm runs from the centre of mass (relative to the body origin, in global axes) to the point.
	const Vector2 center_of_mass_relative = get_transform().basis_xform(calculate_center_of_mass_local());

	constant_force += p_force;
	constant_torque += (p_position - center_of_mass_relative).cross(p_force);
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
	// Highest priority first: gravity and damping are folded in this order in pre_step.
	uint32_t i = 0;
	for (; i < areas.size(); i++) {
		if (p_area->get_priority() > areas[i]->get_priority()) {
			break;
		}
	}

	areas.insert(i, p_area);

	if (jolt_area_has_override(*p_area)) {
		wake_up();
	}
}

void JoltBody2D::remove_area(JoltArea2D *p_area) {
	areas.erase(p_area);

	if (jolt_area_has_override(*p_area)) {
		wake_up();
	}
}

void JoltBody2D::update_area(JoltArea2D *p_area, bool p_priority_changed) {
	if (p_priority_changed) {
		areas.erase(p_area);
		add_area(p_area);
	}

	// The totals are recomputed in every pre_step; a sleeping body must wake to see the change.
	wake_up();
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
	// The force integration callback first, then the state sync callback, as GodotBody2D::call_queries.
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

	// Only active bodies get here, and static bodies are never active.
	if (is_static()) {
		return;
	}

	// Gravity and damping from the overlapping areas, highest priority first, then from the space's default area
	// (GodotBody2D::integrate_forces). Recomputed every step: point gravity depends on the position.
	total_gravity = Vector2();
	total_linear_damp = real_t(0.0);
	total_angular_damp = real_t(0.0);

	const Vector2 position = get_position();

	bool gravity_done = false;
	bool linear_damp_done = linear_damp_mode == PS2DE::BODY_DAMP_MODE_REPLACE;
	bool angular_damp_done = angular_damp_mode == PS2DE::BODY_DAMP_MODE_REPLACE;

	for (const JoltArea2D *area : areas) {
		if (!gravity_done) {
			gravity_done = area->apply_override(total_gravity, area->get_gravity_mode(), [&]() {
				return area->compute_gravity(position);
			});
		}

		if (!linear_damp_done) {
			linear_damp_done = area->apply_override(total_linear_damp, area->get_linear_damp_mode(), [&]() {
				return area->get_linear_damp();
			});
		}

		if (!angular_damp_done) {
			angular_damp_done = area->apply_override(total_angular_damp, area->get_angular_damp_mode(), [&]() {
				return area->get_angular_damp();
			});
		}

		if (gravity_done && linear_damp_done && angular_damp_done) {
			break;
		}
	}

	const JoltArea2D *default_area = space->get_default_area();
	if (default_area != nullptr) {
		if (!gravity_done) {
			total_gravity += default_area->compute_gravity(position);
		}

		if (!linear_damp_done) {
			total_linear_damp += default_area->get_linear_damp();
		}

		if (!angular_damp_done) {
			total_angular_damp += default_area->get_angular_damp();
		}
	}

	total_gravity *= gravity_scale;

	if (linear_damp_mode == PS2DE::BODY_DAMP_MODE_REPLACE) {
		total_linear_damp = linear_damp;
	} else {
		total_linear_damp += linear_damp;
	}

	if (angular_damp_mode == PS2DE::BODY_DAMP_MODE_REPLACE) {
		total_angular_damp = angular_damp;
	} else {
		total_angular_damp += angular_damp;
	}

	default_area_changed_count = space->get_default_area_changed_count();

	if (is_kinematic()) {
		jolt_body->SetLinearVelocity(JPH::Vec3::sZero());
		jolt_body->SetAngularVelocity(JPH::Vec3::sZero());

		JPH::RVec3 new_position;
		JPH::Quat new_rotation;
		JoltConv2D::transform_to_jolt(kinematic_transform, new_position, new_rotation);

		if (new_position != jolt_body->GetPosition() || new_rotation != jolt_body->GetRotation()) {
			jolt_body->MoveKinematic(new_position, new_rotation, p_step);
		}
	} else if (!custom_integrator) {
		// Damping first, then the forces, as Godot does. Jolt's own damping and gravity are zero (PLAN-B D8), and Jolt
		// clears the accumulated forces after the step, so `apply_force` lasts one step as in Godot.
		JPH::MotionProperties &motion_properties = *jolt_body->GetMotionPropertiesUnchecked();

		const float linear_damp_factor = MAX(1.0f - static_cast<float>(total_linear_damp) * p_step, 0.0f);
		const float angular_damp_factor = MAX(1.0f - static_cast<float>(total_angular_damp) * p_step, 0.0f);

		motion_properties.SetLinearVelocity(motion_properties.GetLinearVelocity() * linear_damp_factor);
		motion_properties.SetAngularVelocity(motion_properties.GetAngularVelocity() * angular_damp_factor);

		jolt_body->AddForce(JoltConv2D::vec_to_jolt(total_gravity * mass + constant_force));

		if (constant_torque != real_t(0.0)) {
			jolt_body->AddTorque(JPH::Vec3(0.0f, 0.0f, JoltUnits2D::area_to_jolt(constant_torque)));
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

	// The body interface deactivates a body before it becomes static; Jolt then clears its velocities and forces.
	const JPH::EMotionType motion_type = _get_motion_type();
	space->get_body_iface().SetMotionType(jolt_body->GetID(), motion_type, JPH::EActivation::DontActivate);

	// Godot stops a body that becomes kinematic, and a rigid-linear body does not turn.
	if (motion_type == JPH::EMotionType::Kinematic) {
		jolt_body->SetLinearVelocity(JPH::Vec3::sZero());
		jolt_body->SetAngularVelocity(JPH::Vec3::sZero());
	} else if (motion_type == JPH::EMotionType::Dynamic && is_rigid_linear()) {
		jolt_body->SetAngularVelocity(JPH::Vec3::sZero());
	}

	_mode_changed();
}

void JoltBody2D::set_ccd_mode(PS2DE::CCDMode p_mode) {
	ccd_mode = p_mode;

	// CAST_RAY and CAST_SHAPE both sweep the body's shape (PLAN-B 5.3).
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

	ERR_FAIL_COND_MSG(p_mass <= real_t(0.0), vformat("Mass of '%s' must be greater than zero.", to_string()));

	mass = p_mass;
	_update_mass_properties();
}

void JoltBody2D::set_inertia(real_t p_inertia) {
	// Zero or less means "computed from the shapes", as in Godot.
	const real_t new_inertia = MAX(p_inertia, real_t(0.0));
	if (new_inertia == inertia) {
		return;
	}

	inertia = new_inertia;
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
	if (p_damp < real_t(0.0)) {
		WARN_PRINT(vformat("Invalid linear damp for '%s'. Linear damp values less than 0 are not supported. Values are clamped to 0.", to_string()));
		p_damp = real_t(0.0);
	}

	linear_damp = p_damp;
	wake_up();
}

void JoltBody2D::set_angular_damp(real_t p_damp) {
	if (p_damp < real_t(0.0)) {
		WARN_PRINT(vformat("Invalid angular damp for '%s'. Angular damp values less than 0 are not supported. Values are clamped to 0.", to_string()));
		p_damp = real_t(0.0);
	}

	angular_damp = p_damp;
	wake_up();
}

void JoltBody2D::set_linear_damp_mode(DampMode p_mode) {
	linear_damp_mode = p_mode;
	wake_up();
}

void JoltBody2D::set_angular_damp_mode(DampMode p_mode) {
	angular_damp_mode = p_mode;
	wake_up();
}

bool JoltBody2D::can_interact_with(const JoltBody2D &p_other) const {
	return (can_collide_with(p_other) || p_other.can_collide_with(*this)) && !has_collision_exception(p_other.get_rid()) && !p_other.has_collision_exception(rid);
}

bool JoltBody2D::can_interact_with(const JoltArea2D &p_other) const {
	return p_other.can_interact_with(*this);
}

void JoltBody2D::save_rollback_state(JPH::StateRecorder &p_recorder) const {
	p_recorder.Write(constant_force.x);
	p_recorder.Write(constant_force.y);
	p_recorder.Write(constant_torque);

	for (int i = 0; i < 3; i++) {
		p_recorder.Write(kinematic_transform.columns[i].x);
		p_recorder.Write(kinematic_transform.columns[i].y);
	}

	const JoltSurfaceVelocity2D surface_velocity = jolt_surface_velocities_2d().get(rid);
	p_recorder.Write(surface_velocity.linear.x);
	p_recorder.Write(surface_velocity.linear.y);
	p_recorder.Write(surface_velocity.angular);

	// Areas by Jolt body ID, sorted, so the bytes depend neither on pointers nor on the order the overlaps arrived in.
	LocalVector<JPH::BodyID> area_ids;
	for (const JoltArea2D *area : areas) {
		if (area->in_space()) {
			area_ids.push_back(area->get_jolt_id());
		}
	}
	area_ids.sort();

	p_recorder.Write(static_cast<JPH::uint32>(area_ids.size()));
	for (const JPH::BodyID &area_id : area_ids) {
		p_recorder.Write(area_id.GetIndexAndSequenceNumber());
	}

	p_recorder.Write(static_cast<JPH::uint8>(is_sleeping() ? 1 : 0));
	p_recorder.Write(static_cast<JPH::uint8>(sleep_allowed ? 1 : 0));
	p_recorder.Write(static_cast<JPH::uint8>(custom_integrator ? 1 : 0));
}

bool JoltBody2D::restore_rollback_state(JPH::StateRecorder &p_recorder) {
	// Everything is read and checked first; the body changes only when the whole record is valid.
	Vector2 new_constant_force;
	real_t new_constant_torque = real_t(0.0);
	p_recorder.Read(new_constant_force.x);
	p_recorder.Read(new_constant_force.y);
	p_recorder.Read(new_constant_torque);

	Transform2D new_kinematic_transform;
	for (int i = 0; i < 3; i++) {
		p_recorder.Read(new_kinematic_transform.columns[i].x);
		p_recorder.Read(new_kinematic_transform.columns[i].y);
	}

	JoltSurfaceVelocity2D new_surface_velocity;
	p_recorder.Read(new_surface_velocity.linear.x);
	p_recorder.Read(new_surface_velocity.linear.y);
	p_recorder.Read(new_surface_velocity.angular);

	JPH::uint32 area_count = 0;
	p_recorder.Read(area_count);

	// Far more than any body overlaps; a larger count means corrupt bytes.
	constexpr JPH::uint32 MAX_AREA_COUNT = 65536;
	if (jolt_recorder_failed(p_recorder) || area_count > MAX_AREA_COUNT) {
		return false;
	}

	ERR_FAIL_NULL_V(space, false);

	LocalVector<JoltArea2D *> new_areas;
	new_areas.reserve(area_count);
	for (JPH::uint32 i = 0; i < area_count; i++) {
		JPH::uint32 area_id = 0;
		p_recorder.Read(area_id);
		if (jolt_recorder_failed(p_recorder)) {
			return false;
		}

		JoltArea2D *area = space->try_get_area(JPH::BodyID(area_id));
		if (area == nullptr) {
			return false;
		}
		new_areas.push_back(area);
	}

	JPH::uint8 new_sleeping = 0;
	JPH::uint8 new_sleep_allowed = 0;
	JPH::uint8 new_custom_integrator = 0;
	p_recorder.Read(new_sleeping);
	p_recorder.Read(new_sleep_allowed);
	p_recorder.Read(new_custom_integrator);
	if (jolt_recorder_failed(p_recorder)) {
		return false;
	}

	constant_force = new_constant_force;
	constant_torque = new_constant_torque;
	kinematic_transform = new_kinematic_transform;
	jolt_surface_velocities_2d().set(rid, new_surface_velocity);

	// Re-inserted by priority; equal priorities keep the sorted BodyID order, the same on every peer.
	areas.clear();
	for (JoltArea2D *area : new_areas) {
		uint32_t i = 0;
		for (; i < areas.size(); i++) {
			if (area->get_priority() > areas[i]->get_priority()) {
				break;
			}
		}
		areas.insert(i, area);
	}

	// Jolt restores its own allow-sleeping flag and the accumulated forces; these are the adapter's copies.
	sleep_allowed = new_sleep_allowed != 0;
	custom_integrator = new_custom_integrator != 0;

	// Between steps no activation listener is set, so this fires no callbacks.
	const bool sleeping = new_sleeping != 0;
	if (!in_space()) {
		sleep_initially = sleeping;
	} else if (!is_static() && is_sleeping() != sleeping) {
		space->set_is_object_sleeping(jolt_body->GetID(), sleeping);
	}

	return true;
}
