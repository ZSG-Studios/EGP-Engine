/**************************************************************************/
/*  jolt_shape_2d.h                                                       */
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

#include "core/math/rect2.h"
#include "core/math/transform_2d.h"
#include "core/os/mutex.h"
#include "core/templates/hash_map.h"
#include "core/templates/rid.h"
#include "core/variant/variant.h"
#include "servers/physics_2d/physics_server_2d_enums.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Collision/Shape/Shape.h>

class JoltShapedObject2D;

// Contract (PLAN-B WP1, owned by WP2 after WP1's first commit). Base of every 2D shape. A shape keeps its Godot data
// in pixels and builds a Jolt shape in metres: a prism symmetric about z = 0 with half depth
// `physics/jolt_physics_2d/collisions/shape_half_depth` (spheres and capsules for circles and capsules, PLAN-B D6).
class JoltShape2D {
protected:
	HashMap<JoltShapedObject2D *, int> ref_counts_by_owner;
	Mutex jolt_ref_mutex;
	RID rid;
	JPH::ShapeRefC jolt_ref;
	real_t custom_solver_bias = real_t(0.0);

	// Builds the Jolt shape from the current data, or returns nullptr when the data cannot form a shape.
	virtual JPH::ShapeRefC _build() const = 0;

	String _owners_to_string() const;

public:
	virtual ~JoltShape2D() = 0;

	// Creates the shape class for a Godot shape type. Implemented in jolt_shape_factory_2d.cpp (WP2).
	static JoltShape2D *create(PS2DE::ShapeType p_type);

	RID get_rid() const { return rid; }
	void set_rid(const RID &p_rid) { rid = p_rid; }

	void add_owner(JoltShapedObject2D *p_owner);
	void remove_owner(JoltShapedObject2D *p_owner);
	void remove_self();

	virtual PS2DE::ShapeType get_type() const = 0;
	virtual bool is_convex() const = 0;

	// False for shapes that bypass one-way checks (GodotShape2D::allows_one_way_collision: the separation ray).
	virtual bool allows_one_way_collision() const { return true; }

	virtual Variant get_data() const = 0;
	virtual void set_data(const Variant &p_data) = 0;

	// Local bounds in pixels, before the instance transform.
	virtual Rect2 get_rect() const = 0;

	// Area in square pixels (0 for shapes without area) and moment of inertia about the shape origin in kg·px², with
	// Godot's 2D formulas (GodotShape2D::get_moment_of_inertia), PLAN-B D7.
	virtual real_t get_area() const = 0;
	virtual real_t get_moment_of_inertia(real_t p_mass, const Size2 &p_scale) const = 0;

	// Stored and returned; Jolt has no per-shape solver bias (PLAN-B 5.1), so a non-zero value warns once.
	real_t get_custom_solver_bias() const { return custom_solver_bias; }
	void set_custom_solver_bias(real_t p_bias);

	JPH::ShapeRefC try_build();

	// Drops the built shape after a data change and tells every owner to rebuild.
	void destroy();

	const JPH::Shape *get_jolt_ref() const { return jolt_ref; }

	// Wrappers, all in metres. Scale is (sx, sy, 1); the transform is the rotation about Z plus the origin.
	static JPH::ShapeRefC with_scale(const JPH::Shape *p_shape, const Vector2 &p_scale);
	static JPH::ShapeRefC with_transform(const JPH::Shape *p_shape, const Transform2D &p_transform_unscaled);
	static JPH::ShapeRefC with_center_of_mass(const JPH::Shape *p_shape, const Vector2 &p_center_of_mass);
	static JPH::ShapeRefC with_instance_overrides(const JPH::Shape *p_shape, uint64_t p_user_data);

	static Vector2 make_scale_valid(const JPH::Shape *p_shape, const Vector2 &p_scale);
};
