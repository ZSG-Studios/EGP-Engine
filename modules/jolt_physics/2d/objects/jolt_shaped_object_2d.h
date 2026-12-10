/**************************************************************************/
/*  jolt_shaped_object_2d.h                                               */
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

#include "../shapes/jolt_shape_instance_2d.h"
#include "jolt_object_2d.h"

#include "core/math/rect2.h"
#include "core/math/transform_2d.h"
#include "core/templates/local_vector.h"
#include "core/templates/self_list.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>

class JoltShape2D;

// Base of bodies and areas: their shapes, the compound Jolt shape built from them, and the 2D transform.
// Owned by WP1. Positions are kept at z = 0 and rotations about Z only (PLAN-B D3, D5).
class JoltShapedObject2D : public JoltObject2D {
	friend class JoltShape2D;

protected:
	SelfList<JoltShapedObject2D> shapes_changed_element;
	SelfList<JoltShapedObject2D> needs_optimization_element;

	LocalVector<JoltShapeInstance2D> shapes;

	JPH::ShapeRefC jolt_shape;
	JPH::ShapeRefC previous_jolt_shape;

	JPH::BodyCreationSettings *jolt_settings = new JPH::BodyCreationSettings();

	// Scale of the transform Godot set on the object. Jolt bodies have none, so it is applied to the shapes: Godot places
	// a shape at object_transform * shape_transform.
	Vector2 transform_scale = Vector2(1, 1);

	virtual JPH::EMotionType _get_motion_type() const = 0;

	bool _is_big() const;

	JPH::ShapeRefC _try_build_shape(bool p_optimize_compound);
	JPH::ShapeRefC _try_build_single_shape();
	JPH::ShapeRefC _try_build_compound_shape(bool p_optimize);

	// A shape's transform within the object's unscaled frame, with the object's scale applied, split into rotation +
	// origin and r_scale.
	Transform2D _get_shape_transform_in_object(const JoltShapeInstance2D &p_shape, uint32_t p_index, Vector2 &r_scale) const;

	void _enqueue_shapes_changed();
	void _dequeue_shapes_changed();

	void _enqueue_needs_optimization();
	void _dequeue_needs_optimization();

	virtual void _shapes_changed();
	virtual void _shapes_committed();
	virtual void _space_changing() override;

	// Splits a Godot transform into rotation + origin and scale, warning about skew (Jolt has none).
	static Transform2D _decompose(const Transform2D &p_transform, Vector2 &r_scale, const String &p_context);

	// Stores the scale _decompose split off the object's transform; set_transform of bodies and areas calls it. Rebuilds the
	// shapes when it changes.
	void _set_transform_scale(const Vector2 &p_scale);

public:
	explicit JoltShapedObject2D(ObjectType p_object_type);
	JoltShapedObject2D(const JoltShapedObject2D &) = delete;
	JoltShapedObject2D &operator=(const JoltShapedObject2D &) = delete;
	virtual ~JoltShapedObject2D() override;

	// Transform without scale: rotation and origin, as Jolt holds them. get_transform_scale() is the scale Godot set;
	// Godot's full transform is get_transform().scaled_local(get_transform_scale()).
	Transform2D get_transform() const;
	const Vector2 &get_transform_scale() const { return transform_scale; }
	Transform2D get_transform_scaled() const { return get_transform().scaled_local(transform_scale); }
	Vector2 get_position() const;
	real_t get_rotation() const;

	// Centre of mass in global pixels, relative to the body origin, and in the body's local frame.
	Vector2 get_center_of_mass() const;
	Vector2 get_center_of_mass_relative() const;
	Vector2 get_center_of_mass_local() const;

	Vector2 get_linear_velocity() const;
	real_t get_angular_velocity() const;

	Rect2 get_rect() const;

	virtual bool has_custom_center_of_mass() const = 0;
	virtual Vector2 get_center_of_mass_custom() const = 0;

	// Godot 2D's centre of mass in the local frame (PLAN-B D7): the custom one if set, otherwise the shape origins weighted
	// by shape area. The built Jolt shape is offset so that Jolt's centre of mass is exactly this point, and the body's
	// inertia is taken about it.
	Vector2 calculate_center_of_mass_local() const;

	JPH::ShapeRefC build_shapes(bool p_optimize_compound);

	void commit_shapes(bool p_optimize_compound);

	const JPH::Shape *get_jolt_shape() const { return jolt_shape; }
	const JPH::Shape *get_previous_jolt_shape() const { return previous_jolt_shape; }

	void add_shape(JoltShape2D *p_shape, const Transform2D &p_transform, bool p_disabled);
	void remove_shape(const JoltShape2D *p_shape);
	void remove_shape(int p_index);

	JoltShape2D *get_shape(int p_index) const;
	void set_shape(int p_index, JoltShape2D *p_shape);

	void clear_shapes();
	void clear_previous_shape();

	int get_shape_count() const { return static_cast<int>(shapes.size()); }

	// Godot shape index of a Jolt sub-shape (or instance id), -1 if none.
	int find_shape_index(uint32_t p_shape_instance_id) const;
	int find_shape_index(const JPH::SubShapeID &p_sub_shape_id) const;

	JoltShape2D *find_shape(uint32_t p_shape_instance_id) const;
	JoltShape2D *find_shape(const JPH::SubShapeID &p_sub_shape_id) const;

	const JoltShapeInstance2D *get_shape_instance(int p_index) const;

	// The transform Godot passed in (with scale), and its parts.
	Transform2D get_shape_transform_scaled(int p_index) const;
	Transform2D get_shape_transform_unscaled(int p_index) const;
	Vector2 get_shape_scale(int p_index) const;
	void set_shape_transform(int p_index, const Transform2D &p_transform);

	bool is_shape_disabled(int p_index) const;
	void set_shape_disabled(int p_index, bool p_disabled);

	// One-way collision for one shape (PLAN-B 5.5). Only bodies call this; areas ignore it, like Godot.
	void set_shape_one_way(int p_index, bool p_enabled, real_t p_margin, const Vector2 &p_direction);
	bool is_shape_one_way(int p_index) const;
};
