/**************************************************************************/
/*  jolt_space_2d.cpp                                                     */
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

#include "jolt_space_2d.h"

#include "../../spaces/jolt_layers.h"
#include "../joints/jolt_joint_2d.h"
#include "../jolt_physics_server_2d.h"
#include "../jolt_project_settings_2d.h"
#include "../misc/jolt_2d_units.h"
#include "../objects/jolt_area_2d.h"
#include "../objects/jolt_body_2d.h"
#include "jolt_body_activation_listener_2d.h"
#include "jolt_contact_listener_2d.h"
#include "jolt_physics_direct_space_state_2d.h"

#include "../shapes/jolt_planar_hit_2d.h"

#include <Jolt/Physics/Collision/CollideShapeVsShapePerLeaf.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/TransformedShape.h>

namespace {

struct JoltObjectByBodyID2D {
	bool operator()(const JoltObject2D &p_a, const JoltObject2D &p_b) const {
		return p_a.get_jolt_id() < p_b.get_jolt_id();
	}
};

// Puts the solver's contacts back in the XY plane (PLAN-B 12, deep in-plane overlap). Shapes are prisms along Z, so a
// pair that overlaps in the plane by more than the prisms are thick is resolved through their caps, along Z, and
// nothing would push the bodies apart in 2D. Hits whose axis is in the plane pass straight through; the others are
// searched again in the plane by JoltPlanarHit2D, or dropped when the outlines do not overlap there.
class JoltPlanarContactCollector2D final : public JPH::CollideShapeCollector {
	JPH::CollideShapeCollector &chained;
	const JPH::Shape &shape1;
	const JPH::Shape &shape2;
	JPH::Mat44 com_transform1;
	JPH::Mat44 com_transform2;

	static void _resolve_leaf(const JPH::Shape &p_shape, JPH::Mat44Arg p_com_transform, const JPH::SubShapeID &p_sub_shape_id, JPH::TransformedShape &r_leaf, JPH::SubShapeID &r_remainder) {
		r_leaf = p_shape.GetSubShapeTransformedShape(p_sub_shape_id, p_com_transform.GetTranslation(), p_com_transform.GetQuaternion(), JPH::Vec3::sOne(), r_remainder);
	}

public:
	JoltPlanarContactCollector2D(JPH::CollideShapeCollector &p_chained, const JPH::Shape &p_shape1, const JPH::Shape &p_shape2, JPH::Mat44Arg p_com_transform1, JPH::Mat44Arg p_com_transform2) :
			JPH::CollideShapeCollector(p_chained),
			chained(p_chained),
			shape1(p_shape1),
			shape2(p_shape2),
			com_transform1(p_com_transform1),
			com_transform2(p_com_transform2) {}

	virtual void Reset() override {
		JPH::CollideShapeCollector::Reset();
		chained.Reset();
	}

	virtual void OnBody(const JPH::Body &p_body) override { chained.OnBody(p_body); }
	virtual void OnBodyEnd() override { chained.OnBodyEnd(); }
	virtual void SetUserData(JPH::uint64 p_user_data) override { chained.SetUserData(p_user_data); }

	virtual void AddHit(const JPH::CollideShapeResult &p_hit) override {
		JPH::CollideShapeResult hit = p_hit;
		const JPH::Vec3 axis = hit.mPenetrationAxis;

		// The same test as JoltPlanarHit2D::make_planar, so a zero axis counts as planar too.
		if (Math::abs(axis.NormalizedOr(JPH::Vec3::sZero()).GetZ()) <= JoltPlanarHit2D::MAX_AXIS_Z) {
			hit.mPenetrationAxis.SetZ(0.0f);
		} else {
			JPH::TransformedShape leaf1;
			JPH::TransformedShape leaf2;
			JPH::SubShapeID remainder1;
			JPH::SubShapeID remainder2;
			_resolve_leaf(shape1, com_transform1, hit.mSubShapeID1, leaf1, remainder1);
			_resolve_leaf(shape2, com_transform2, hit.mSubShapeID2, leaf2, remainder2);

			if (leaf1.mShape == nullptr || leaf2.mShape == nullptr) {
				return;
			}

			if (!JoltPlanarHit2D::make_planar(*leaf1.mShape, remainder1, leaf1.GetCenterOfMassTransform().ToMat44(), leaf1.GetShapeScale(), *leaf2.mShape, remainder2, leaf2.GetCenterOfMassTransform().ToMat44(), leaf2.GetShapeScale(), hit)) {
				return;
			}
		}

		chained.AddHit(hit);
		ResetEarlyOutFraction(chained.GetEarlyOutFraction());
	}
};

// Tolerance of the plane check: anything off the plane by more than this is snapped back (metres, radians, per second).
constexpr float PLANE_TOLERANCE = 1.0e-6f;

float combine_friction(float p_friction1, float p_friction2) {
	if (JoltProjectSettings2D::friction_mixing_rule == JoltProjectSettings2D::MIXING_RULE_ALTERNATIVE) {
		return Math::sqrt(p_friction1 * p_friction2);
	}
	return Math::abs(MIN(p_friction1, p_friction2));
}

float combine_restitution(float p_restitution1, float p_restitution2) {
	if (JoltProjectSettings2D::restitution_mixing_rule == JoltProjectSettings2D::MIXING_RULE_ALTERNATIVE) {
		return MAX(p_restitution1, p_restitution2);
	}
	return CLAMP(p_restitution1 + p_restitution2, 0.0f, 1.0f);
}

} // namespace

void JoltSpace2D::_pre_step(float p_step) {
	flush_pending_objects();

	while (needs_optimization_list.first()) {
		JoltShapedObject2D *object = needs_optimization_list.first()->self();
		needs_optimization_list.remove(needs_optimization_list.first());
		object->commit_shapes(true);
	}

	contact_listener->pre_step();

	const JPH::BodyLockInterface &lock_iface = get_lock_iface();
	const JPH::BodyID *active_rigid_bodies = physics_system->GetActiveBodiesUnsafe(JPH::EBodyType::RigidBody);
	const JPH::uint32 active_rigid_body_count = physics_system->GetNumActiveBodies(JPH::EBodyType::RigidBody);

	for (JPH::uint32 i = 0; i < active_rigid_body_count; i++) {
		JPH::Body *jolt_body = lock_iface.TryGetBody(active_rigid_bodies[i]);
		JoltObject2D *object = reinterpret_cast<JoltObject2D *>(jolt_body->GetUserData());
		object->pre_step(p_step);
	}

	physics_system->SetBodyActivationListener(body_activation_listener);
}

void JoltSpace2D::_post_step(float) {
	// The listener is only wanted during the step; flushing pending bodies would otherwise call it too (as in 3D).
	physics_system->SetBodyActivationListener(nullptr);

	_enforce_plane();

	contact_listener->post_step();

	while (shapes_changed_list.first()) {
		JoltShapedObject2D *object = shapes_changed_list.first()->self();
		shapes_changed_list.remove(shapes_changed_list.first());
		object->clear_previous_shape();
	}
}

void JoltSpace2D::_enforce_plane() {
	JPH::BodyInterface &body_iface = get_body_iface();
	const JPH::BodyID *active_rigid_bodies = physics_system->GetActiveBodiesUnsafe(JPH::EBodyType::RigidBody);
	const JPH::uint32 active_rigid_body_count = physics_system->GetNumActiveBodies(JPH::EBodyType::RigidBody);

	// Copy the ids first: correcting a body must not touch the list being read.
	LocalVector<JPH::BodyID> to_correct;

	const JPH::BodyLockInterface &lock_iface = get_lock_iface();
	for (JPH::uint32 i = 0; i < active_rigid_body_count; i++) {
		const JPH::Body *jolt_body = lock_iface.TryGetBody(active_rigid_bodies[i]);
		if (jolt_body == nullptr || jolt_body->IsSensor()) {
			continue;
		}

		const JPH::RVec3 position = jolt_body->GetPosition();
		const JPH::Quat rotation = jolt_body->GetRotation();
		const JPH::Vec3 linear_velocity = jolt_body->GetLinearVelocity();
		const JPH::Vec3 angular_velocity = jolt_body->GetAngularVelocity();

		if (Math::abs(static_cast<float>(position.GetZ())) > PLANE_TOLERANCE || Math::abs(rotation.GetX()) > PLANE_TOLERANCE || Math::abs(rotation.GetY()) > PLANE_TOLERANCE || Math::abs(linear_velocity.GetZ()) > PLANE_TOLERANCE || Math::abs(angular_velocity.GetX()) > PLANE_TOLERANCE || Math::abs(angular_velocity.GetY()) > PLANE_TOLERANCE) {
			to_correct.push_back(active_rigid_bodies[i]);
		}
	}

	for (const JPH::BodyID &body_id : to_correct) {
		JPH::RVec3 position;
		JPH::Quat rotation;
		body_iface.GetPositionAndRotation(body_id, position, rotation);

		// Keep only the twist about Z.
		const JPH::Vec3 x_axis = rotation.RotateAxisX();
		const float angle = Math::atan2(x_axis.GetY(), x_axis.GetX());

		position.SetZ(0.0f);
		body_iface.SetPositionAndRotation(body_id, position, JPH::Quat::sRotation(JPH::Vec3::sAxisZ(), angle), JPH::EActivation::DontActivate);

		JPH::Vec3 linear_velocity;
		JPH::Vec3 angular_velocity;
		body_iface.GetLinearAndAngularVelocity(body_id, linear_velocity, angular_velocity);
		linear_velocity.SetZ(0.0f);
		body_iface.SetLinearAndAngularVelocity(body_id, linear_velocity, JPH::Vec3(0.0f, 0.0f, angular_velocity.GetZ()));

		plane_correction_count++;
	}
}

void JoltSpace2D::_update_physics_settings(const JPH::PhysicsSettings &p_settings) {
	physics_system->SetPhysicsSettings(p_settings);
}

JoltSpace2D::JoltSpace2D(JPH::JobSystem *p_job_system, JPH::TempAllocator *p_temp_allocator) :
		job_system(p_job_system),
		temp_allocator(p_temp_allocator),
		layers(new JoltLayers()),
		contact_listener(new JoltContactListener2D(this)),
		body_activation_listener(new JoltBodyActivationListener2D()),
		physics_system(new JPH::PhysicsSystem()) {
	physics_system->Init(static_cast<JPH::uint>(JoltProjectSettings2D::max_bodies), 0, static_cast<JPH::uint>(JoltProjectSettings2D::max_body_pairs), static_cast<JPH::uint>(JoltProjectSettings2D::max_contact_constraints), *layers, *layers, *layers);

	JPH::PhysicsSettings settings;
	settings.mBaumgarte = JoltProjectSettings2D::baumgarte_stabilization_factor;
	settings.mSpeculativeContactDistance = JoltProjectSettings2D::speculative_contact_distance;
	settings.mPenetrationSlop = JoltProjectSettings2D::penetration_slop;
	settings.mLinearCastThreshold = JoltProjectSettings2D::ccd_movement_threshold;
	settings.mLinearCastMaxPenetration = JoltProjectSettings2D::ccd_max_penetration;
	settings.mBodyPairCacheMaxDeltaPositionSq = JoltProjectSettings2D::body_pair_cache_distance_sq;
	settings.mBodyPairCacheCosMaxDeltaRotationDiv2 = JoltProjectSettings2D::body_pair_cache_angle_cos_div2;
	settings.mNumVelocitySteps = static_cast<JPH::uint>(JoltProjectSettings2D::simulation_velocity_steps);
	settings.mNumPositionSteps = static_cast<JPH::uint>(JoltProjectSettings2D::simulation_position_steps);
	settings.mMinVelocityForRestitution = JoltProjectSettings2D::bounce_velocity_threshold;
	settings.mTimeBeforeSleep = JoltProjectSettings2D::sleep_time_threshold;
	settings.mPointVelocitySleepThreshold = JoltProjectSettings2D::sleep_velocity_threshold;
	settings.mUseBodyPairContactCache = JoltProjectSettings2D::body_pair_contact_cache_enabled;
	settings.mAllowSleeping = JoltProjectSettings2D::sleep_allowed;

	physics_system->SetPhysicsSettings(settings);
	physics_system->SetGravity(JPH::Vec3::sZero());
	physics_system->SetContactListener(contact_listener);

	physics_system->SetSimCollideBodyVsBody([](const JPH::Body &p_body1, const JPH::Body &p_body2, JPH::Mat44Arg p_transform_com1, JPH::Mat44Arg p_transform_com2, JPH::CollideShapeSettings &p_collide_shape_settings, JPH::CollideShapeCollector &p_collector, const JPH::ShapeFilter &p_shape_filter) {
		if (p_body1.IsSensor() || p_body2.IsSensor()) {
			// Areas need one overlap per shape pair, as in the 3D module.
			JPH::SubShapeIDCreator part1, part2;
			JPH::CollideShapeVsShapePerLeaf<JPH::AnyHitCollisionCollector<JPH::CollideShapeCollector>>(p_body1.GetShape(), p_body2.GetShape(), JPH::Vec3::sOne(), JPH::Vec3::sOne(), p_transform_com1, p_transform_com2, part1, part2, p_collide_shape_settings, p_collector, p_shape_filter);
		} else {
			JoltPlanarContactCollector2D planar_collector(p_collector, *p_body1.GetShape(), *p_body2.GetShape(), p_transform_com1, p_transform_com2);
			JPH::PhysicsSystem::sDefaultSimCollideBodyVsBody(p_body1, p_body2, p_transform_com1, p_transform_com2, p_collide_shape_settings, planar_collector, p_shape_filter);
		}
	});

	physics_system->SetCombineFriction([](const JPH::Body &p_body1, const JPH::SubShapeID &, const JPH::Body &p_body2, const JPH::SubShapeID &) {
		return combine_friction(p_body1.GetFriction(), p_body2.GetFriction());
	});

	physics_system->SetCombineRestitution([](const JPH::Body &p_body1, const JPH::SubShapeID &, const JPH::Body &p_body2, const JPH::SubShapeID &) {
		return combine_restitution(p_body1.GetRestitution(), p_body2.GetRestitution());
	});
}

JoltSpace2D::~JoltSpace2D() {
	if (direct_state != nullptr) {
		memdelete(direct_state);
		direct_state = nullptr;
	}

	if (physics_system != nullptr) {
		delete physics_system;
		physics_system = nullptr;
	}

	if (body_activation_listener != nullptr) {
		delete body_activation_listener;
		body_activation_listener = nullptr;
	}

	if (contact_listener != nullptr) {
		delete contact_listener;
		contact_listener = nullptr;
	}

	if (layers != nullptr) {
		delete layers;
		layers = nullptr;
	}
}

void JoltSpace2D::step(float p_step) {
	stepping = true;
	last_step = p_step;

	_pre_step(p_step);

	const JPH::EPhysicsUpdateError update_error = physics_system->Update(p_step, 1, temp_allocator, job_system);

	if ((update_error & JPH::EPhysicsUpdateError::ManifoldCacheFull) != JPH::EPhysicsUpdateError::None) {
		WARN_PRINT_ONCE(vformat("Jolt Physics 2D manifold cache exceeded capacity and contacts were ignored. "
								"Consider increasing the maximum number of contact constraints in project settings. "
								"It is currently set to %d.",
				JoltProjectSettings2D::max_contact_constraints));
	}

	if ((update_error & JPH::EPhysicsUpdateError::BodyPairCacheFull) != JPH::EPhysicsUpdateError::None) {
		WARN_PRINT_ONCE(vformat("Jolt Physics 2D body pair cache exceeded capacity and contacts were ignored. "
								"Consider increasing the maximum number of body pairs in project settings. "
								"It is currently set to %d.",
				JoltProjectSettings2D::max_body_pairs));
	}

	if ((update_error & JPH::EPhysicsUpdateError::ContactConstraintsFull) != JPH::EPhysicsUpdateError::None) {
		WARN_PRINT_ONCE(vformat("Jolt Physics 2D contact constraint buffer exceeded capacity and contacts were ignored. "
								"Consider increasing the maximum number of contact constraints in project settings. "
								"It is currently set to %d.",
				JoltProjectSettings2D::max_contact_constraints));
	}

	_post_step(p_step);

	stepping = false;
}

void JoltSpace2D::call_queries() {
	// Bodies are queued by the activation listener on worker threads, so the queue order differs between runs. The
	// queues are sorted by BodyID first, which is the same on every run (PLAN-B D9). Objects are still taken one at a
	// time, so a callback that frees or queues an object leaves the queue valid; an object queued by a callback is added
	// at the end, in the order the sorted callbacks queued it.
	body_call_queries_list.sort_custom<JoltObjectByBodyID2D>();
	while (body_call_queries_list.first()) {
		JoltBody2D *body = body_call_queries_list.first()->self();
		body_call_queries_list.remove(body_call_queries_list.first());
		body->call_queries();
	}

	area_call_queries_list.sort_custom<JoltObjectByBodyID2D>();
	while (area_call_queries_list.first()) {
		JoltArea2D *area = area_call_queries_list.first()->self();
		area_call_queries_list.remove(area_call_queries_list.first());
		area->call_queries();
	}
}

real_t JoltSpace2D::get_param(PS2DE::SpaceParameter p_param) const {
	const JPH::PhysicsSettings &settings = physics_system->GetPhysicsSettings();

	switch (p_param) {
		case PS2DE::SPACE_PARAM_CONTACT_RECYCLE_RADIUS: {
			return contact_recycle_radius;
		}
		case PS2DE::SPACE_PARAM_CONTACT_MAX_SEPARATION: {
			return JoltUnits2D::length_to_godot(settings.mSpeculativeContactDistance);
		}
		case PS2DE::SPACE_PARAM_CONTACT_MAX_ALLOWED_PENETRATION: {
			return JoltUnits2D::length_to_godot(settings.mPenetrationSlop);
		}
		case PS2DE::SPACE_PARAM_CONTACT_DEFAULT_BIAS: {
			return static_cast<real_t>(settings.mBaumgarte);
		}
		case PS2DE::SPACE_PARAM_BODY_LINEAR_VELOCITY_SLEEP_THRESHOLD: {
			return JoltUnits2D::length_to_godot(settings.mPointVelocitySleepThreshold);
		}
		case PS2DE::SPACE_PARAM_BODY_ANGULAR_VELOCITY_SLEEP_THRESHOLD: {
			return angular_sleep_threshold;
		}
		case PS2DE::SPACE_PARAM_BODY_TIME_TO_SLEEP: {
			return static_cast<real_t>(settings.mTimeBeforeSleep);
		}
		case PS2DE::SPACE_PARAM_CONSTRAINT_DEFAULT_BIAS: {
			return constraint_default_bias;
		}
		case PS2DE::SPACE_PARAM_SOLVER_ITERATIONS: {
			return static_cast<real_t>(settings.mNumVelocitySteps);
		}
		default: {
			ERR_FAIL_V_MSG(real_t(0.0), vformat("Unhandled space parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		}
	}
}

void JoltSpace2D::set_param(PS2DE::SpaceParameter p_param, real_t p_value) {
	JPH::PhysicsSettings settings = physics_system->GetPhysicsSettings();

	switch (p_param) {
		case PS2DE::SPACE_PARAM_CONTACT_RECYCLE_RADIUS: {
			WARN_PRINT_ONCE("The contact recycle radius space parameter has no equivalent in Jolt Physics 2D. The value is stored but ignored.");
			contact_recycle_radius = p_value;
		} break;
		case PS2DE::SPACE_PARAM_CONTACT_MAX_SEPARATION: {
			settings.mSpeculativeContactDistance = JoltUnits2D::length_to_jolt(p_value);
			_update_physics_settings(settings);
		} break;
		case PS2DE::SPACE_PARAM_CONTACT_MAX_ALLOWED_PENETRATION: {
			settings.mPenetrationSlop = JoltUnits2D::length_to_jolt(p_value);
			_update_physics_settings(settings);
		} break;
		case PS2DE::SPACE_PARAM_CONTACT_DEFAULT_BIAS: {
			settings.mBaumgarte = static_cast<float>(p_value);
			_update_physics_settings(settings);
		} break;
		case PS2DE::SPACE_PARAM_BODY_LINEAR_VELOCITY_SLEEP_THRESHOLD: {
			settings.mPointVelocitySleepThreshold = JoltUnits2D::length_to_jolt(p_value);
			_update_physics_settings(settings);
		} break;
		case PS2DE::SPACE_PARAM_BODY_ANGULAR_VELOCITY_SLEEP_THRESHOLD: {
			WARN_PRINT_ONCE("Jolt Physics 2D has one point-velocity sleep threshold, which already covers rotation. The angular sleep threshold is stored but ignored.");
			angular_sleep_threshold = p_value;
		} break;
		case PS2DE::SPACE_PARAM_BODY_TIME_TO_SLEEP: {
			settings.mTimeBeforeSleep = static_cast<float>(p_value);
			_update_physics_settings(settings);
		} break;
		case PS2DE::SPACE_PARAM_CONSTRAINT_DEFAULT_BIAS: {
			WARN_PRINT_ONCE("The constraint default bias space parameter has no equivalent in Jolt Physics 2D. The value is stored but ignored.");
			constraint_default_bias = p_value;
		} break;
		case PS2DE::SPACE_PARAM_SOLVER_ITERATIONS: {
			ERR_FAIL_COND_MSG(p_value < 1.0, vformat("Solver iterations must be at least 1, got %f.", p_value));
			settings.mNumVelocitySteps = static_cast<JPH::uint>(Math::round(p_value));
			_update_physics_settings(settings);
		} break;
		default: {
			ERR_FAIL_MSG(vformat("Unhandled space parameter: '%d'. This should not happen. Please report this.", static_cast<int>(p_param)));
		} break;
	}
}

JPH::BodyInterface &JoltSpace2D::get_body_iface() {
	return physics_system->GetBodyInterfaceNoLock();
}

const JPH::BodyInterface &JoltSpace2D::get_body_iface() const {
	return physics_system->GetBodyInterfaceNoLock();
}

const JPH::BodyLockInterface &JoltSpace2D::get_lock_iface() const {
	return physics_system->GetBodyLockInterfaceNoLock();
}

const JPH::BroadPhaseQuery &JoltSpace2D::get_broad_phase_query() const {
	return physics_system->GetBroadPhaseQuery();
}

const JPH::NarrowPhaseQuery &JoltSpace2D::get_narrow_phase_query() const {
	return physics_system->GetNarrowPhaseQueryNoLock();
}

JPH::ObjectLayer JoltSpace2D::map_to_object_layer(JPH::BroadPhaseLayer p_broad_phase_layer, uint32_t p_collision_layer, uint32_t p_collision_mask) {
	return layers->to_object_layer(p_broad_phase_layer, p_collision_layer, p_collision_mask);
}

void JoltSpace2D::map_from_object_layer(JPH::ObjectLayer p_object_layer, JPH::BroadPhaseLayer &r_broad_phase_layer, uint32_t &r_collision_layer, uint32_t &r_collision_mask) const {
	layers->from_object_layer(p_object_layer, r_broad_phase_layer, r_collision_layer, r_collision_mask);
}

JPH::Body *JoltSpace2D::try_get_jolt_body(const JPH::BodyID &p_body_id) const {
	return get_lock_iface().TryGetBody(p_body_id);
}

JoltObject2D *JoltSpace2D::try_get_object(const JPH::BodyID &p_body_id) const {
	const JPH::Body *jolt_body = try_get_jolt_body(p_body_id);
	if (unlikely(jolt_body == nullptr)) {
		return nullptr;
	}

	return reinterpret_cast<JoltObject2D *>(jolt_body->GetUserData());
}

JoltShapedObject2D *JoltSpace2D::try_get_shaped(const JPH::BodyID &p_body_id) const {
	JoltObject2D *object = try_get_object(p_body_id);
	if (unlikely(object == nullptr)) {
		return nullptr;
	}

	return object->as_shaped();
}

JoltBody2D *JoltSpace2D::try_get_body(const JPH::BodyID &p_body_id) const {
	JoltObject2D *object = try_get_object(p_body_id);
	if (unlikely(object == nullptr)) {
		return nullptr;
	}

	return object->as_body();
}

JoltArea2D *JoltSpace2D::try_get_area(const JPH::BodyID &p_body_id) const {
	JoltObject2D *object = try_get_object(p_body_id);
	if (unlikely(object == nullptr)) {
		return nullptr;
	}

	return object->as_area();
}

JoltPhysicsDirectSpaceState2D *JoltSpace2D::get_direct_state() {
	if (direct_state == nullptr) {
		direct_state = memnew(JoltPhysicsDirectSpaceState2D(this));
	}

	return direct_state;
}

JPH::Body *JoltSpace2D::add_object(const JoltObject2D &p_object, const JPH::BodyCreationSettings &p_settings, bool p_sleeping) {
	JPH::BodyInterface &body_iface = get_body_iface();
	JPH::Body *jolt_body = body_iface.CreateBody(p_settings);
	if (unlikely(jolt_body == nullptr)) {
		ERR_PRINT_ONCE(vformat("Failed to create underlying Jolt Physics body for '%s'. "
							   "Consider increasing the maximum number of bodies in project settings. "
							   "It is currently set to %d.",
				p_object.to_string(), JoltProjectSettings2D::max_bodies));

		return nullptr;
	}

	if (p_sleeping) {
		pending_objects_sleeping.push_back(jolt_body->GetID());
	} else {
		pending_objects_awake.push_back(jolt_body->GetID());
	}

	return jolt_body;
}

void JoltSpace2D::remove_object(const JPH::BodyID &p_jolt_id) {
	JPH::BodyInterface &body_iface = get_body_iface();

	// Ordered erase keeps the join order of the bodies still pending (PLAN-B D9).
	const int64_t sleeping_index = pending_objects_sleeping.find(p_jolt_id);
	const int64_t awake_index = pending_objects_awake.find(p_jolt_id);

	if (sleeping_index >= 0) {
		pending_objects_sleeping.remove_at(static_cast<uint32_t>(sleeping_index));
	} else if (awake_index >= 0) {
		pending_objects_awake.remove_at(static_cast<uint32_t>(awake_index));
	} else {
		body_iface.RemoveBody(p_jolt_id);
	}

	body_iface.DestroyBody(p_jolt_id);

	// A space that never steps (the editor) cleans Jolt's broad phase by hand once it is empty but for the default area.
	if (!JoltPhysicsServer2D::get_singleton()->is_active() && physics_system->GetNumBodies() <= 1) {
		physics_system->OptimizeBroadPhase();
	}
}

void JoltSpace2D::flush_pending_objects() {
	if (pending_objects_sleeping.is_empty() && pending_objects_awake.is_empty()) {
		return;
	}

	// Locking matters only here: queries call this and are not covered by PhysicsServer2DWrapMT.
	MutexLock pending_objects_lock(pending_objects_mutex);

	JPH::BodyInterface &body_iface = get_body_iface();

	if (!pending_objects_sleeping.is_empty()) {
		const int count = static_cast<int>(pending_objects_sleeping.size());
		JPH::BodyInterface::AddState add_state = body_iface.AddBodiesPrepare(pending_objects_sleeping.ptr(), count);
		body_iface.AddBodiesFinalize(pending_objects_sleeping.ptr(), count, add_state, JPH::EActivation::DontActivate);
		pending_objects_sleeping.reset();
	}

	if (!pending_objects_awake.is_empty()) {
		const int count = static_cast<int>(pending_objects_awake.size());
		JPH::BodyInterface::AddState add_state = body_iface.AddBodiesPrepare(pending_objects_awake.ptr(), count);
		body_iface.AddBodiesFinalize(pending_objects_awake.ptr(), count, add_state, JPH::EActivation::Activate);
		pending_objects_awake.reset();
	}
}

void JoltSpace2D::set_is_object_sleeping(const JPH::BodyID &p_jolt_id, bool p_enable) {
	LocalVector<JPH::BodyID> &from = p_enable ? pending_objects_awake : pending_objects_sleeping;
	LocalVector<JPH::BodyID> &to = p_enable ? pending_objects_sleeping : pending_objects_awake;

	const int64_t from_index = from.find(p_jolt_id);
	if (from_index >= 0) {
		from.remove_at(static_cast<uint32_t>(from_index));
		to.push_back(p_jolt_id);
	} else if (to.has(p_jolt_id)) {
		// Already pending in the requested state.
	} else if (p_enable) {
		get_body_iface().DeactivateBody(p_jolt_id);
	} else {
		get_body_iface().ActivateBody(p_jolt_id);
	}
}

void JoltSpace2D::enqueue_call_queries(SelfList<JoltBody2D> *p_body) {
	// Called from the body activation listener on multiple threads during the step.
	MutexLock body_call_queries_lock(body_call_queries_mutex);

	if (!p_body->in_list()) {
		body_call_queries_list.add(p_body);
	}
}

void JoltSpace2D::enqueue_call_queries(SelfList<JoltArea2D> *p_area) {
	if (!p_area->in_list()) {
		area_call_queries_list.add(p_area);
	}
}

void JoltSpace2D::dequeue_call_queries(SelfList<JoltBody2D> *p_body) {
	if (p_body->in_list()) {
		body_call_queries_list.remove(p_body);
	}
}

void JoltSpace2D::dequeue_call_queries(SelfList<JoltArea2D> *p_area) {
	if (p_area->in_list()) {
		area_call_queries_list.remove(p_area);
	}
}

void JoltSpace2D::enqueue_shapes_changed(SelfList<JoltShapedObject2D> *p_object) {
	if (!p_object->in_list()) {
		shapes_changed_list.add(p_object);
	}
}

void JoltSpace2D::dequeue_shapes_changed(SelfList<JoltShapedObject2D> *p_object) {
	if (p_object->in_list()) {
		shapes_changed_list.remove(p_object);
	}
}

void JoltSpace2D::enqueue_needs_optimization(SelfList<JoltShapedObject2D> *p_object) {
	if (!p_object->in_list()) {
		needs_optimization_list.add(p_object);
	}
}

void JoltSpace2D::dequeue_needs_optimization(SelfList<JoltShapedObject2D> *p_object) {
	if (p_object->in_list()) {
		needs_optimization_list.remove(p_object);
	}
}

void JoltSpace2D::add_joint(JPH::Constraint *p_jolt_ref) {
	physics_system->AddConstraint(p_jolt_ref);
}

void JoltSpace2D::add_joint(JoltJoint2D *p_joint) {
	add_joint(p_joint->get_jolt_ref());
}

void JoltSpace2D::remove_joint(JPH::Constraint *p_jolt_ref) {
	physics_system->RemoveConstraint(p_jolt_ref);
}

void JoltSpace2D::remove_joint(JoltJoint2D *p_joint) {
	remove_joint(p_joint->get_jolt_ref());
}

Vector<Vector2> JoltSpace2D::get_debug_contacts() const {
	return contact_listener->get_debug_contacts();
}

int JoltSpace2D::get_debug_contact_count() const {
	return contact_listener->get_debug_contact_count();
}

void JoltSpace2D::set_max_debug_contacts(int p_count) {
	contact_listener->set_max_debug_contacts(p_count);
}

int JoltSpace2D::get_active_body_count() const {
	return static_cast<int>(physics_system->GetNumActiveBodies(JPH::EBodyType::RigidBody));
}

int JoltSpace2D::get_collision_pair_count() const {
	return contact_listener->get_collision_pair_count();
}
