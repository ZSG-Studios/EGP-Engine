/**************************************************************************/
/*  jolt_shaped_object_2d.cpp                                             */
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

#include "jolt_shaped_object_2d.h"

#include "../../misc/jolt_type_conversions.h"
#include "../misc/jolt_2d_conversions.h"
#include "../shapes/jolt_shape_2d.h"
#include "../spaces/jolt_space_2d.h"

#include <Jolt/Physics/Collision/Shape/EmptyShape.h>
#include <Jolt/Physics/Collision/Shape/MutableCompoundShape.h>
#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>

bool JoltShapedObject2D::_is_big() const {
	// Mostly catches WorldBoundaryShape2D, which must stay out of the normal broad-phase layers (as in 3D).
	// The 3D module's threshold is 1000 m; this compares the same length in pixels.
	const Size2 size = get_rect().size;
	return MAX(size.x, size.y) >= JoltUnits2D::length_to_godot(1000.0f);
}

JPH::ShapeRefC JoltShapedObject2D::_try_build_shape(bool p_optimize_compound) {
	int built_shapes = 0;

	for (JoltShapeInstance2D &shape : shapes) {
		if (shape.is_enabled() && shape.try_build()) {
			built_shapes += 1;
		}
	}

	if (unlikely(built_shapes == 0)) {
		return nullptr;
	}

	JPH::ShapeRefC result = built_shapes == 1 ? _try_build_single_shape() : _try_build_compound_shape(p_optimize_compound);
	if (unlikely(result == nullptr)) {
		return nullptr;
	}

	// Areas have no mass, so their shape keeps Jolt's own centre and needs no decorator.
	if (is_area()) {
		return result;
	}

	// Godot's centre of mass is in the object's frame before its scale; Jolt's frame has the scale applied.
	return JoltShape2D::with_center_of_mass(result, calculate_center_of_mass_local() * transform_scale);
}

JPH::ShapeRefC JoltShapedObject2D::_try_build_single_shape() {
	for (uint32_t shape_index = 0; shape_index < shapes.size(); ++shape_index) {
		const JoltShapeInstance2D &sub_shape = shapes[shape_index];

		if (!sub_shape.is_enabled() || !sub_shape.is_built()) {
			continue;
		}

		JPH::ShapeRefC jolt_sub_shape = sub_shape.get_jolt_ref();

		Vector2 sub_shape_scale;
		const Transform2D sub_shape_transform = _get_shape_transform_in_object(sub_shape, shape_index, sub_shape_scale);

		if (sub_shape_scale != Vector2(1, 1)) {
			const Vector2 valid_scale = JoltShape2D::make_scale_valid(jolt_sub_shape, sub_shape_scale);
			if (unlikely(!valid_scale.is_equal_approx(sub_shape_scale))) {
				ERR_PRINT(vformat("A scale of %v is not supported by Jolt Physics 2D for the shape at index %d in '%s'. The scale %v is used instead.", sub_shape_scale, shape_index, to_string(), valid_scale));
			}
			jolt_sub_shape = JoltShape2D::with_scale(jolt_sub_shape, valid_scale);
		}

		if (sub_shape_transform != Transform2D()) {
			jolt_sub_shape = JoltShape2D::with_transform(jolt_sub_shape, sub_shape_transform);
		}

		return jolt_sub_shape;
	}

	return nullptr;
}

JPH::ShapeRefC JoltShapedObject2D::_try_build_compound_shape(bool p_optimize) {
	JPH::StaticCompoundShapeSettings static_compound_shape_settings;
	JPH::MutableCompoundShapeSettings mutable_compound_shape_settings;
	JPH::CompoundShapeSettings *compound_shape_settings = p_optimize ? static_cast<JPH::CompoundShapeSettings *>(&static_compound_shape_settings) : static_cast<JPH::CompoundShapeSettings *>(&mutable_compound_shape_settings);

	compound_shape_settings->mSubShapes.reserve(shapes.size());

	for (uint32_t shape_index = 0; shape_index < shapes.size(); ++shape_index) {
		const JoltShapeInstance2D &sub_shape = shapes[shape_index];

		if (!sub_shape.is_enabled() || !sub_shape.is_built()) {
			continue;
		}

		JPH::ShapeRefC jolt_sub_shape = sub_shape.get_jolt_ref();

		Vector2 sub_shape_scale;
		const Transform2D sub_shape_transform = _get_shape_transform_in_object(sub_shape, shape_index, sub_shape_scale);

		if (sub_shape_scale != Vector2(1, 1)) {
			const Vector2 valid_scale = JoltShape2D::make_scale_valid(jolt_sub_shape, sub_shape_scale);
			if (unlikely(!valid_scale.is_equal_approx(sub_shape_scale))) {
				ERR_PRINT(vformat("A scale of %v is not supported by Jolt Physics 2D for the shape at index %d in '%s'. The scale %v is used instead.", sub_shape_scale, shape_index, to_string(), valid_scale));
			}
			jolt_sub_shape = JoltShape2D::with_scale(jolt_sub_shape, valid_scale);
		}

		compound_shape_settings->AddShape(JoltConv2D::vec_to_jolt(sub_shape_transform.get_origin()), JoltConv2D::rot_to_jolt(sub_shape_transform.get_rotation()), jolt_sub_shape);
	}

	const JPH::ShapeSettings::ShapeResult shape_result = p_optimize ? static_compound_shape_settings.Create(space->get_temp_allocator()) : mutable_compound_shape_settings.Create();
	ERR_FAIL_COND_V_MSG(shape_result.HasError(), nullptr, vformat("Failed to create compound shape for '%s'. It returned the following error: '%s'.", to_string(), to_godot(shape_result.GetError())));

	return shape_result.Get();
}

Transform2D JoltShapedObject2D::_get_shape_transform_in_object(const JoltShapeInstance2D &p_shape, uint32_t p_index, Vector2 &r_scale) const {
	if (transform_scale == Vector2(1, 1)) {
		r_scale = p_shape.get_scale();
		return p_shape.get_transform_unscaled();
	}

	// Transform2D::scaled applies the scale after the shape transform: scale * shape_transform.
	return _decompose(p_shape.get_transform_scaled().scaled(transform_scale), r_scale, vformat("Applying the scale %v of '%s' to its shape at index %d.", transform_scale, to_string(), p_index));
}

void JoltShapedObject2D::_enqueue_shapes_changed() {
	if (space != nullptr) {
		space->enqueue_shapes_changed(&shapes_changed_element);
	}
}

void JoltShapedObject2D::_dequeue_shapes_changed() {
	if (space != nullptr) {
		space->dequeue_shapes_changed(&shapes_changed_element);
	}
}

void JoltShapedObject2D::_enqueue_needs_optimization() {
	if (space != nullptr) {
		space->enqueue_needs_optimization(&needs_optimization_element);
	}
}

void JoltShapedObject2D::_dequeue_needs_optimization() {
	if (space != nullptr) {
		space->dequeue_needs_optimization(&needs_optimization_element);
	}
}

void JoltShapedObject2D::_shapes_changed() {
	commit_shapes(false);
}

void JoltShapedObject2D::_shapes_committed() {
	_update_object_layer();
}

void JoltShapedObject2D::_space_changing() {
	JoltObject2D::_space_changing();

	_dequeue_shapes_changed();
	_dequeue_needs_optimization();

	previous_jolt_shape = nullptr;

	if (in_space()) {
		jolt_settings = new JPH::BodyCreationSettings(jolt_body->GetBodyCreationSettings());
	}
}

Transform2D JoltShapedObject2D::_decompose(const Transform2D &p_transform, Vector2 &r_scale, const String &p_context) {
	r_scale = p_transform.get_scale();

	if (unlikely(!Math::is_zero_approx(p_transform.get_skew()))) {
		WARN_PRINT(vformat("%s The transform has a skew of %f radians, which Jolt Physics 2D does not support. The skew is ignored.", p_context, p_transform.get_skew()));
	}

	if (unlikely(Math::is_zero_approx(r_scale.x) || Math::is_zero_approx(r_scale.y))) {
		WARN_PRINT(vformat("%s The transform has a zero scale (%v), which Jolt Physics 2D does not support. A scale of (1, 1) is used instead.", p_context, r_scale));
		r_scale = Vector2(1, 1);
	}

	return Transform2D(p_transform.get_rotation(), p_transform.get_origin());
}

void JoltShapedObject2D::_set_transform_scale(const Vector2 &p_scale) {
	if (p_scale == transform_scale) {
		return;
	}

	transform_scale = p_scale;
	_shapes_changed();
}

JoltShapedObject2D::JoltShapedObject2D(ObjectType p_object_type) :
		JoltObject2D(p_object_type),
		shapes_changed_element(this),
		needs_optimization_element(this) {
	jolt_settings->mAllowSleeping = true;
	jolt_settings->mFriction = 1.0f;
	jolt_settings->mRestitution = 0.0f;
	jolt_settings->mLinearDamping = 0.0f;
	jolt_settings->mAngularDamping = 0.0f;
	jolt_settings->mGravityFactor = 0.0f; // Gravity is integrated by the adapter from area overrides (PLAN-B D8).
}

JoltShapedObject2D::~JoltShapedObject2D() {
	if (jolt_settings != nullptr) {
		delete jolt_settings;
		jolt_settings = nullptr;
	}
}

Transform2D JoltShapedObject2D::get_transform() const {
	if (!in_space()) {
		return JoltConv2D::transform_to_godot(jolt_settings->mPosition, jolt_settings->mRotation);
	} else {
		return JoltConv2D::transform_to_godot(jolt_body->GetPosition(), jolt_body->GetRotation());
	}
}

Vector2 JoltShapedObject2D::get_position() const {
	if (!in_space()) {
		return JoltConv2D::vec_to_godot(jolt_settings->mPosition);
	} else {
		return JoltConv2D::vec_to_godot(jolt_body->GetPosition());
	}
}

real_t JoltShapedObject2D::get_rotation() const {
	if (!in_space()) {
		return JoltConv2D::rot_to_godot(jolt_settings->mRotation);
	} else {
		return JoltConv2D::rot_to_godot(jolt_body->GetRotation());
	}
}

Vector2 JoltShapedObject2D::get_center_of_mass() const {
	ERR_FAIL_COND_V_MSG(!in_space(), Vector2(), vformat("Failed to retrieve center of mass of '%s'. Doing so without a physics space is not supported when using Jolt Physics 2D. If this relates to a node, try adding the node to a scene tree first.", to_string()));
	return JoltConv2D::vec_to_godot(jolt_body->GetCenterOfMassPosition());
}

Vector2 JoltShapedObject2D::calculate_center_of_mass_local() const {
	if (has_custom_center_of_mass()) {
		return get_center_of_mass_custom();
	}

	real_t total_area = real_t(0.0);
	Vector2 weighted_origin;

	for (const JoltShapeInstance2D &instance : shapes) {
		if (instance.is_disabled()) {
			continue;
		}

		const Vector2 scale = instance.get_scale();
		const real_t shape_area = instance.get_shape()->get_area() * Math::abs(scale.x * scale.y);
		total_area += shape_area;
		weighted_origin += instance.get_transform_unscaled().get_origin() * shape_area;
	}

	return total_area > real_t(0.0) ? weighted_origin / total_area : Vector2();
}

Vector2 JoltShapedObject2D::get_center_of_mass_relative() const {
	return get_center_of_mass() - get_position();
}

Vector2 JoltShapedObject2D::get_center_of_mass_local() const {
	ERR_FAIL_NULL_V_MSG(space, Vector2(), vformat("Failed to retrieve local center of mass of '%s'. Doing so without a physics space is not supported when using Jolt Physics 2D. If this relates to a node, try adding the node to a scene tree first.", to_string()));
	return get_transform().xform_inv(get_center_of_mass()) / transform_scale;
}

Vector2 JoltShapedObject2D::get_linear_velocity() const {
	if (!in_space()) {
		return JoltConv2D::vec_to_godot(jolt_settings->mLinearVelocity);
	} else {
		return JoltConv2D::vec_to_godot(jolt_body->GetLinearVelocity());
	}
}

real_t JoltShapedObject2D::get_angular_velocity() const {
	if (!in_space()) {
		return JoltConv2D::angular_velocity_to_godot(jolt_settings->mAngularVelocity);
	} else {
		return JoltConv2D::angular_velocity_to_godot(jolt_body->GetAngularVelocity());
	}
}

Rect2 JoltShapedObject2D::get_rect() const {
	Rect2 result;
	bool first = true;

	for (const JoltShapeInstance2D &shape : shapes) {
		if (shape.is_disabled()) {
			continue;
		}

		if (first) {
			result = shape.get_rect();
			first = false;
		} else {
			result = result.merge(shape.get_rect());
		}
	}

	return get_transform().xform(Transform2D().scaled(transform_scale).xform(result));
}

JPH::ShapeRefC JoltShapedObject2D::build_shapes(bool p_optimize_compound) {
	JPH::ShapeRefC new_shape = _try_build_shape(p_optimize_compound);

	if (new_shape == nullptr) {
		if (has_custom_center_of_mass()) {
			new_shape = new JPH::EmptyShape(JoltConv2D::vec_to_jolt(calculate_center_of_mass_local() * transform_scale));
		} else {
			new_shape = new JPH::EmptyShape();
		}
	}

	return new_shape;
}

void JoltShapedObject2D::commit_shapes(bool p_optimize_compound) {
	if (!in_space()) {
		_shapes_committed();
		return;
	}

	JPH::ShapeRefC new_shape = build_shapes(p_optimize_compound);
	if (new_shape == jolt_shape) {
		return;
	}

	if (previous_jolt_shape == nullptr) {
		previous_jolt_shape = jolt_shape;
	}

	jolt_shape = new_shape;

	space->get_body_iface().SetShape(jolt_body->GetID(), jolt_shape, false, JPH::EActivation::DontActivate);

	_enqueue_shapes_changed();

	// A body whose centre of mass differs from Jolt's wraps its compound in an OffsetCenterOfMassShape; the compound
	// inside still needs optimizing.
	const JPH::Shape *root_shape = jolt_shape;
	if (root_shape->GetSubType() == JPH::EShapeSubType::OffsetCenterOfMass) {
		root_shape = static_cast<const JPH::OffsetCenterOfMassShape *>(root_shape)->GetInnerShape();
	}

	if (!p_optimize_compound && root_shape->GetType() == JPH::EShapeType::Compound) {
		_enqueue_needs_optimization();
	} else {
		_dequeue_needs_optimization();
	}

	_shapes_committed();
}

void JoltShapedObject2D::add_shape(JoltShape2D *p_shape, const Transform2D &p_transform, bool p_disabled) {
	Vector2 shape_scale;
	const Transform2D transform_unscaled = _decompose(p_transform, shape_scale, vformat("Adding the shape at index %d to '%s'.", shapes.size(), to_string()));

	shapes.push_back(JoltShapeInstance2D(this, p_shape, transform_unscaled, shape_scale, p_disabled));

	_shapes_changed();
}

void JoltShapedObject2D::remove_shape(const JoltShape2D *p_shape) {
	for (uint32_t i = shapes.size(); i > 0; i--) {
		if (shapes[i - 1].get_shape() == p_shape) {
			shapes.remove_at(i - 1);
		}
	}

	_shapes_changed();
}

void JoltShapedObject2D::remove_shape(int p_index) {
	ERR_FAIL_INDEX(p_index, get_shape_count());
	shapes.remove_at(p_index);

	_shapes_changed();
}

JoltShape2D *JoltShapedObject2D::get_shape(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), nullptr);
	return shapes[p_index].get_shape();
}

void JoltShapedObject2D::set_shape(int p_index, JoltShape2D *p_shape) {
	ERR_FAIL_INDEX(p_index, get_shape_count());

	// Godot keeps the transform, disabled state and one-way settings when a shape is swapped.
	const JoltShapeInstance2D &old_shape = shapes[p_index];
	const Transform2D transform = old_shape.get_transform_unscaled();
	const Vector2 scale = old_shape.get_scale();
	const bool disabled = old_shape.is_disabled();
	const bool one_way = old_shape.is_one_way();
	const real_t one_way_margin = old_shape.get_one_way_margin();
	const Vector2 one_way_direction = old_shape.get_one_way_direction();

	shapes[p_index] = JoltShapeInstance2D(this, p_shape, transform, scale, disabled);
	shapes[p_index].set_one_way(one_way, one_way_margin, one_way_direction);

	_shapes_changed();
}

void JoltShapedObject2D::clear_shapes() {
	shapes.clear();

	_shapes_changed();
}

void JoltShapedObject2D::clear_previous_shape() {
	previous_jolt_shape = nullptr;
}

int JoltShapedObject2D::find_shape_index(uint32_t p_shape_instance_id) const {
	for (uint32_t i = 0; i < shapes.size(); ++i) {
		if (shapes[i].get_id() == p_shape_instance_id) {
			return static_cast<int>(i);
		}
	}

	return -1;
}

int JoltShapedObject2D::find_shape_index(const JPH::SubShapeID &p_sub_shape_id) const {
	ERR_FAIL_NULL_V(jolt_shape, -1);
	return find_shape_index(static_cast<uint32_t>(jolt_shape->GetSubShapeUserData(p_sub_shape_id)));
}

JoltShape2D *JoltShapedObject2D::find_shape(uint32_t p_shape_instance_id) const {
	const int shape_index = find_shape_index(p_shape_instance_id);
	return shape_index != -1 ? shapes[shape_index].get_shape() : nullptr;
}

JoltShape2D *JoltShapedObject2D::find_shape(const JPH::SubShapeID &p_sub_shape_id) const {
	const int shape_index = find_shape_index(p_sub_shape_id);
	return shape_index != -1 ? shapes[shape_index].get_shape() : nullptr;
}

const JoltShapeInstance2D *JoltShapedObject2D::get_shape_instance(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), nullptr);
	return &shapes[p_index];
}

Transform2D JoltShapedObject2D::get_shape_transform_scaled(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), Transform2D());
	return shapes[p_index].get_transform_scaled();
}

Transform2D JoltShapedObject2D::get_shape_transform_unscaled(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), Transform2D());
	return shapes[p_index].get_transform_unscaled();
}

Vector2 JoltShapedObject2D::get_shape_scale(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), Vector2());
	return shapes[p_index].get_scale();
}

void JoltShapedObject2D::set_shape_transform(int p_index, const Transform2D &p_transform) {
	ERR_FAIL_INDEX(p_index, get_shape_count());

	Vector2 new_scale;
	const Transform2D new_transform = _decompose(p_transform, new_scale, vformat("Setting the transform of the shape at index %d in '%s'.", p_index, to_string()));

	JoltShapeInstance2D &shape = shapes[p_index];

	if (shape.get_transform_unscaled() == new_transform && shape.get_scale() == new_scale) {
		return;
	}

	shape.set_transform(new_transform);
	shape.set_scale(new_scale);

	_shapes_changed();
}

bool JoltShapedObject2D::is_shape_disabled(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), false);
	return shapes[p_index].is_disabled();
}

void JoltShapedObject2D::set_shape_disabled(int p_index, bool p_disabled) {
	ERR_FAIL_INDEX(p_index, get_shape_count());

	JoltShapeInstance2D &shape = shapes[p_index];

	if (shape.is_disabled() == p_disabled) {
		return;
	}

	if (p_disabled) {
		shape.disable();
	} else {
		shape.enable();
	}

	_shapes_changed();
}

void JoltShapedObject2D::set_shape_one_way(int p_index, bool p_enabled, real_t p_margin, const Vector2 &p_direction) {
	ERR_FAIL_INDEX(p_index, get_shape_count());
	// The Jolt shape does not change: one-way contacts are filtered by the contact listener and the motion queries.
	shapes[p_index].set_one_way(p_enabled, p_margin, p_direction);
}

bool JoltShapedObject2D::is_shape_one_way(int p_index) const {
	ERR_FAIL_INDEX_V(p_index, get_shape_count(), false);
	return shapes[p_index].is_one_way();
}
