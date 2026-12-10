/**************************************************************************/
/*  jolt_project_settings_2d.cpp                                          */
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

#include "jolt_project_settings_2d.h"

#include "core/config/project_settings.h"
#include "core/config/engine.h"
#include "core/object/callable_mp.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/PhysicsSystem.h>

#include <cstdint>

namespace {

constexpr const char *BOX2D_PIXELS_PER_METER = "physics/box_2d/pixels_per_meter";
constexpr const char *PIXELS_PER_METER = "physics/jolt_physics_2d/units/pixels_per_meter";
constexpr const char *SHAPE_HALF_DEPTH = "physics/jolt_physics_2d/collisions/shape_half_depth";
constexpr const char *WORLD_BOUNDARY_SHAPE_SIZE = "physics/jolt_physics_2d/limits/world_boundary_shape_size";
constexpr const char *MAX_BODIES = "physics/jolt_physics_2d/limits/max_bodies";

// Reads a length or scale that the server divides by or builds shapes from. A value that is not positive and finite is
// rejected with an error and the current value kept.
float read_positive_setting(const char *p_name, float p_current) {
	const float value = GLOBAL_GET(p_name);

	if (!(value > 0.0f) || !Math::is_finite(value)) {
		ERR_PRINT(vformat("'%s' must be greater than 0, but is %f. Keeping %f.", p_name, value, p_current));
		return p_current;
	}

	return value;
}

// Reads an integer setting that Jolt takes as an unsigned count or the server as an enum. A value outside
// [p_min, p_max] is rejected with an error and the current value kept.
int read_int_setting(const char *p_name, int64_t p_min, int64_t p_max, int p_current) {
	const int64_t value = GLOBAL_GET(p_name);

	if (value < p_min || value > p_max) {
		ERR_PRINT(vformat("'%s' must be in %d..%d, but is %d. Keeping %d.", p_name, p_min, p_max, value, p_current));
		return p_current;
	}

	return static_cast<int>(value);
}

// Settings that need a restart: existing bodies, shapes and spaces were built with them, so they are read once.
void read_restart_settings() {
	JoltProjectSettings2D::pixels_per_meter = read_positive_setting(PIXELS_PER_METER, JoltProjectSettings2D::pixels_per_meter);
	JoltProjectSettings2D::shape_half_depth = read_positive_setting(SHAPE_HALF_DEPTH, JoltProjectSettings2D::shape_half_depth);
	JoltProjectSettings2D::world_boundary_shape_size = read_positive_setting(WORLD_BOUNDARY_SHAPE_SIZE, JoltProjectSettings2D::world_boundary_shape_size);
	JoltProjectSettings2D::max_bodies = read_int_setting(MAX_BODIES, 1, static_cast<int64_t>(JPH::PhysicsSystem::cMaxBodiesLimit), JoltProjectSettings2D::max_bodies);
}

} // namespace

// Projects made with EGP's former Box2D server set its pixels-per-metre value. Carry it over once: the Box2D key is
// removed from the project settings, so after the project is saved this never runs again. A Jolt value the project
// already chose, one that differs from its default, is kept. The messages are for the editor, where the project can be
// saved; an exported game carries the moved value in its own settings.
void JoltProjectSettings2D::migrate_box2d_settings() {
	ProjectSettings *settings = ProjectSettings::get_singleton();

	if (!settings->has_setting(BOX2D_PIXELS_PER_METER)) {
		return;
	}

	const float box2d_value = settings->get_setting(BOX2D_PIXELS_PER_METER);

	// property_can_revert() is true for every registered setting, so compare with the initial value instead.
	const bool jolt_value_is_default = settings->get_setting(PIXELS_PER_METER) == settings->property_get_revert(PIXELS_PER_METER);
	const bool is_editor = Engine::get_singleton()->is_editor_hint();

	if (jolt_value_is_default && box2d_value > 0.0f && Math::is_finite(box2d_value)) {
		settings->set_setting(PIXELS_PER_METER, box2d_value);
		if (is_editor) {
			WARN_PRINT(vformat("Moved '%s' = %f to '%s'. Save the project to keep it.", BOX2D_PIXELS_PER_METER, box2d_value, PIXELS_PER_METER));
		}
	} else if (is_editor) {
		WARN_PRINT(vformat("Removed '%s': the Box2D server is gone, and '%s' is used instead.", BOX2D_PIXELS_PER_METER, PIXELS_PER_METER));
	}

	settings->clear(BOX2D_PIXELS_PER_METER);
}

void JoltProjectSettings2D::register_settings() {
	GLOBAL_DEF_RST(PropertyInfo(Variant::FLOAT, PIXELS_PER_METER, PROPERTY_HINT_RANGE, U"1,1000,0.01,or_greater,suffix:px/m"), 100.0f);
	GLOBAL_DEF_RST(PropertyInfo(Variant::FLOAT, SHAPE_HALF_DEPTH, PROPERTY_HINT_RANGE, U"0.01,10,0.001,or_greater,suffix:m"), 1.0f);

	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/simulation/velocity_steps", PROPERTY_HINT_RANGE, U"2,16,or_greater"), 10);
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/simulation/position_steps", PROPERTY_HINT_RANGE, U"1,16,or_greater"), 2);
	GLOBAL_DEF(PropertyInfo(Variant::BOOL, "physics/jolt_physics_2d/simulation/use_enhanced_internal_edge_removal"), true);
	GLOBAL_DEF(PropertyInfo(Variant::BOOL, "physics/jolt_physics_2d/simulation/generate_all_kinematic_contacts"), false);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/penetration_slop", PROPERTY_HINT_RANGE, U"0,1,0.00001,or_greater,suffix:m"), 0.005f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/speculative_contact_distance", PROPERTY_HINT_RANGE, U"0,1,0.00001,or_greater,suffix:m"), 0.02f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/baumgarte_stabilization_factor", PROPERTY_HINT_RANGE, U"0,1,0.01"), 0.2f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/bounce_velocity_threshold", PROPERTY_HINT_RANGE, U"0,1,0.001,or_greater,suffix:m/s"), 1.0f);
	GLOBAL_DEF(PropertyInfo(Variant::BOOL, "physics/jolt_physics_2d/simulation/allow_sleep"), true);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/sleep_velocity_threshold", PROPERTY_HINT_RANGE, U"0,1,0.001,or_greater,suffix:m/s"), 0.03f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/sleep_time_threshold", PROPERTY_HINT_RANGE, U"0,5,0.01,or_greater,suffix:s"), 0.5f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/continuous_cd_movement_threshold", PROPERTY_HINT_RANGE, U"0,1,0.01"), 0.75f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/continuous_cd_max_penetration", PROPERTY_HINT_RANGE, U"0,1,0.01"), 0.25f);
	GLOBAL_DEF(PropertyInfo(Variant::BOOL, "physics/jolt_physics_2d/simulation/body_pair_contact_cache_enabled"), true);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/body_pair_contact_cache_distance_threshold", PROPERTY_HINT_RANGE, U"0,0.01,0.00001,or_greater,suffix:m"), 0.001f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/simulation/body_pair_contact_cache_angle_threshold", PROPERTY_HINT_RANGE, U"0,180,0.01,radians_as_degrees"), Math::deg_to_rad(2.0f));
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/simulation/friction_mixing_rule", PROPERTY_HINT_ENUM, U"Godot (abs(min(a, b))),Geometric mean (sqrt(a * b))"), MIXING_RULE_GODOT);
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/simulation/restitution_mixing_rule", PROPERTY_HINT_ENUM, U"Godot (clamp(a + b, 0, 1)),Maximum (max(a, b))"), MIXING_RULE_GODOT);

	GLOBAL_DEF(PropertyInfo(Variant::BOOL, "physics/jolt_physics_2d/motion_queries/use_enhanced_internal_edge_removal"), true);
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/motion_queries/recovery_iterations", PROPERTY_HINT_RANGE, U"1,8,or_greater"), 4);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/motion_queries/recovery_amount", PROPERTY_HINT_RANGE, U"0,1,0.01"), 0.4f);

	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/collisions/collision_margin_fraction", PROPERTY_HINT_RANGE, U"0,1,0.00001"), 0.08f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/collisions/active_edge_threshold", PROPERTY_HINT_RANGE, U"0,90,0.01,radians_as_degrees"), Math::deg_to_rad(50.0f));

	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/joints/world_node", PROPERTY_HINT_ENUM, U"Node A,Node B"), 0);

	GLOBAL_DEF_RST(PropertyInfo(Variant::FLOAT, WORLD_BOUNDARY_SHAPE_SIZE, PROPERTY_HINT_RANGE, U"2,2000,0.1,or_greater,suffix:m"), 2000.0f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/limits/max_linear_velocity", PROPERTY_HINT_RANGE, U"0,500,0.01,or_greater,suffix:m/s"), 500.0f);
	GLOBAL_DEF(PropertyInfo(Variant::FLOAT, "physics/jolt_physics_2d/limits/max_angular_velocity", PROPERTY_HINT_RANGE, U"0,2700,0.01,or_greater,radians_as_degrees,suffix:°/s"), Math::deg_to_rad(2700.0f));
	GLOBAL_DEF_RST(PropertyInfo(Variant::INT, MAX_BODIES, PROPERTY_HINT_RANGE, U"1,10240,or_greater"), 10240);
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/limits/max_body_pairs", PROPERTY_HINT_RANGE, U"8,65536,or_greater"), 65536);
	GLOBAL_DEF(PropertyInfo(Variant::INT, "physics/jolt_physics_2d/limits/max_contact_constraints", PROPERTY_HINT_RANGE, U"8,20480,or_greater"), 20480);

	migrate_box2d_settings();

	read_restart_settings();
	read_settings();

	ProjectSettings::get_singleton()->connect("settings_changed", callable_mp_static(JoltProjectSettings2D::read_settings));
}

// Settings that apply to the next step or the next space; re-read whenever the project settings change. Restart
// settings (pixels per metre, shape depth, world boundary size, body limit) are only read in register_settings().
void JoltProjectSettings2D::read_settings() {
	simulation_velocity_steps = read_int_setting("physics/jolt_physics_2d/simulation/velocity_steps", 2, INT32_MAX, simulation_velocity_steps);
	simulation_position_steps = read_int_setting("physics/jolt_physics_2d/simulation/position_steps", 1, INT32_MAX, simulation_position_steps);
	use_enhanced_internal_edge_removal_for_bodies = GLOBAL_GET("physics/jolt_physics_2d/simulation/use_enhanced_internal_edge_removal");
	generate_all_kinematic_contacts = GLOBAL_GET("physics/jolt_physics_2d/simulation/generate_all_kinematic_contacts");
	penetration_slop = GLOBAL_GET("physics/jolt_physics_2d/simulation/penetration_slop");
	speculative_contact_distance = GLOBAL_GET("physics/jolt_physics_2d/simulation/speculative_contact_distance");
	baumgarte_stabilization_factor = GLOBAL_GET("physics/jolt_physics_2d/simulation/baumgarte_stabilization_factor");
	bounce_velocity_threshold = GLOBAL_GET("physics/jolt_physics_2d/simulation/bounce_velocity_threshold");
	sleep_allowed = GLOBAL_GET("physics/jolt_physics_2d/simulation/allow_sleep");
	sleep_velocity_threshold = GLOBAL_GET("physics/jolt_physics_2d/simulation/sleep_velocity_threshold");
	sleep_time_threshold = GLOBAL_GET("physics/jolt_physics_2d/simulation/sleep_time_threshold");
	ccd_movement_threshold = GLOBAL_GET("physics/jolt_physics_2d/simulation/continuous_cd_movement_threshold");
	ccd_max_penetration = GLOBAL_GET("physics/jolt_physics_2d/simulation/continuous_cd_max_penetration");
	body_pair_contact_cache_enabled = GLOBAL_GET("physics/jolt_physics_2d/simulation/body_pair_contact_cache_enabled");
	const float body_pair_cache_distance = GLOBAL_GET("physics/jolt_physics_2d/simulation/body_pair_contact_cache_distance_threshold");
	body_pair_cache_distance_sq = body_pair_cache_distance * body_pair_cache_distance;
	const float body_pair_cache_angle = GLOBAL_GET("physics/jolt_physics_2d/simulation/body_pair_contact_cache_angle_threshold");
	body_pair_cache_angle_cos_div2 = Math::cos(body_pair_cache_angle / 2.0f);
	friction_mixing_rule = static_cast<MixingRule>(read_int_setting("physics/jolt_physics_2d/simulation/friction_mixing_rule", MIXING_RULE_GODOT, MIXING_RULE_ALTERNATIVE, friction_mixing_rule));
	restitution_mixing_rule = static_cast<MixingRule>(read_int_setting("physics/jolt_physics_2d/simulation/restitution_mixing_rule", MIXING_RULE_GODOT, MIXING_RULE_ALTERNATIVE, restitution_mixing_rule));

	use_enhanced_internal_edge_removal_for_motion_queries = GLOBAL_GET("physics/jolt_physics_2d/motion_queries/use_enhanced_internal_edge_removal");
	motion_query_recovery_iterations = read_int_setting("physics/jolt_physics_2d/motion_queries/recovery_iterations", 1, INT32_MAX, motion_query_recovery_iterations);
	motion_query_recovery_amount = GLOBAL_GET("physics/jolt_physics_2d/motion_queries/recovery_amount");

	collision_margin_fraction = GLOBAL_GET("physics/jolt_physics_2d/collisions/collision_margin_fraction");
	const float active_edge_threshold = GLOBAL_GET("physics/jolt_physics_2d/collisions/active_edge_threshold");
	active_edge_threshold_cos = Math::cos(active_edge_threshold);

	joint_world_node = read_int_setting("physics/jolt_physics_2d/joints/world_node", 0, 1, joint_world_node);

	max_linear_velocity = GLOBAL_GET("physics/jolt_physics_2d/limits/max_linear_velocity");
	max_angular_velocity = GLOBAL_GET("physics/jolt_physics_2d/limits/max_angular_velocity");
	max_body_pairs = read_int_setting("physics/jolt_physics_2d/limits/max_body_pairs", 8, static_cast<int64_t>(JPH::PhysicsSystem::cMaxBodyPairsLimit), max_body_pairs);
	max_contact_constraints = read_int_setting("physics/jolt_physics_2d/limits/max_contact_constraints", 8, static_cast<int64_t>(JPH::PhysicsSystem::cMaxContactConstraintsLimit), max_contact_constraints);
}
