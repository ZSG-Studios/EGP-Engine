/**************************************************************************/
/*  jolt_shape_2d.cpp                                                     */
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

#include "jolt_shape_2d.h"

#include "../../misc/jolt_type_conversions.h"
#include "../../shapes/jolt_custom_instance_overrides_shape.h"
#include "../misc/jolt_2d_conversions.h"
#include "../objects/jolt_shaped_object_2d.h"

#include <Jolt/Physics/Collision/Shape/OffsetCenterOfMassShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/ScaledShape.h>

String JoltShape2D::_owners_to_string() const {
	const uint32_t owner_count = ref_counts_by_owner.size();

	if (owner_count == 0) {
		return "'<unknown>' and 0 other object(s)";
	}

	const JoltShapedObject2D &random_owner = *ref_counts_by_owner.begin()->key;

	return vformat("'%s' and %d other object(s)", random_owner.to_string(), int64_t(owner_count) - 1);
}

JoltShape2D::~JoltShape2D() = default;

void JoltShape2D::add_owner(JoltShapedObject2D *p_owner) {
	ref_counts_by_owner[p_owner]++;
}

void JoltShape2D::remove_owner(JoltShapedObject2D *p_owner) {
	if (--ref_counts_by_owner[p_owner] <= 0) {
		ref_counts_by_owner.erase(p_owner);
	}
}

void JoltShape2D::remove_self() {
	// `remove_owner` runs while the owners remove this shape, so iterate over a copy.
	const HashMap<JoltShapedObject2D *, int> ref_counts_by_owner_copy(ref_counts_by_owner);

	for (const KeyValue<JoltShapedObject2D *, int> &E : ref_counts_by_owner_copy) {
		E.key->remove_shape(this);
	}
}

void JoltShape2D::set_custom_solver_bias(real_t p_bias) {
	if (!Math::is_zero_approx(p_bias)) {
		WARN_PRINT_ONCE(vformat("Custom solver bias for shapes is not supported when using Jolt Physics 2D. The value is stored but ignored. This shape belongs to %s.", _owners_to_string()));
	}

	custom_solver_bias = p_bias;
}

JPH::ShapeRefC JoltShape2D::try_build() {
	MutexLock jolt_ref_lock(jolt_ref_mutex);

	if (jolt_ref == nullptr) {
		jolt_ref = _build();
	}

	return jolt_ref;
}

void JoltShape2D::destroy() {
	{
		MutexLock jolt_ref_lock(jolt_ref_mutex);
		jolt_ref = nullptr;
	}

	for (const KeyValue<JoltShapedObject2D *, int> &E : ref_counts_by_owner) {
		E.key->_shapes_changed();
	}
}

JPH::ShapeRefC JoltShape2D::with_scale(const JPH::Shape *p_shape, const Vector2 &p_scale) {
	ERR_FAIL_NULL_V(p_shape, nullptr);

	const JPH::ScaledShapeSettings shape_settings(p_shape, JPH::Vec3(static_cast<float>(p_scale.x), static_cast<float>(p_scale.y), 1.0f));
	const JPH::ShapeSettings::ShapeResult shape_result = shape_settings.Create();
	ERR_FAIL_COND_V_MSG(shape_result.HasError(), nullptr, vformat("Failed to scale shape with {scale=%v}. It returned the following error: '%s'.", p_scale, to_godot(shape_result.GetError())));

	return shape_result.Get();
}

JPH::ShapeRefC JoltShape2D::with_transform(const JPH::Shape *p_shape, const Transform2D &p_transform_unscaled) {
	ERR_FAIL_NULL_V(p_shape, nullptr);

	const JPH::RotatedTranslatedShapeSettings shape_settings(JoltConv2D::vec_to_jolt(p_transform_unscaled.get_origin()), JoltConv2D::rot_to_jolt(p_transform_unscaled.get_rotation()), p_shape);
	const JPH::ShapeSettings::ShapeResult shape_result = shape_settings.Create();
	ERR_FAIL_COND_V_MSG(shape_result.HasError(), nullptr, vformat("Failed to offset shape with {transform=%s}. It returned the following error: '%s'.", p_transform_unscaled, to_godot(shape_result.GetError())));

	return shape_result.Get();
}

JPH::ShapeRefC JoltShape2D::with_center_of_mass(const JPH::Shape *p_shape, const Vector2 &p_center_of_mass) {
	ERR_FAIL_NULL_V(p_shape, nullptr);

	const JPH::Vec3 center_of_mass_inner = p_shape->GetCenterOfMass();
	const JPH::Vec3 center_of_mass_offset = JoltConv2D::vec_to_jolt(p_center_of_mass) - center_of_mass_inner;

	if (center_of_mass_offset.IsNearZero()) {
		return p_shape;
	}

	const JPH::OffsetCenterOfMassShapeSettings shape_settings(center_of_mass_offset, p_shape);
	const JPH::ShapeSettings::ShapeResult shape_result = shape_settings.Create();
	ERR_FAIL_COND_V_MSG(shape_result.HasError(), nullptr, vformat("Failed to offset center of mass to {center_of_mass=%v}. It returned the following error: '%s'.", p_center_of_mass, to_godot(shape_result.GetError())));

	return shape_result.Get();
}

JPH::ShapeRefC JoltShape2D::with_instance_overrides(const JPH::Shape *p_shape, uint64_t p_user_data) {
	ERR_FAIL_NULL_V(p_shape, nullptr);

	// The 3D module's decorator carries the instance id as sub-shape user data. 2D meshes are emitted in both windings
	// (PLAN-B 5.1), so no back-face override is needed.
	JoltCustomInstanceOverridesShapeSettings shape_settings(p_shape);
	shape_settings.mUserData = static_cast<JPH::uint64>(p_user_data);
	shape_settings.object_back_face_collision = false;
	shape_settings.shape_back_face_collision = false;

	const JPH::ShapeSettings::ShapeResult shape_result = shape_settings.Create();
	ERR_FAIL_COND_V_MSG(shape_result.HasError(), nullptr, vformat("Failed to set instance overrides on shape. It returned the following error: '%s'.", to_godot(shape_result.GetError())));

	return shape_result.Get();
}

Vector2 JoltShape2D::make_scale_valid(const JPH::Shape *p_shape, const Vector2 &p_scale) {
	const JPH::Vec3 valid_scale = p_shape->MakeScaleValid(JPH::Vec3(static_cast<float>(p_scale.x), static_cast<float>(p_scale.y), 1.0f));
	return Vector2(static_cast<real_t>(valid_scale.GetX()), static_cast<real_t>(valid_scale.GetY()));
}
