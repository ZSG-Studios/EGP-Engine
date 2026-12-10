/**************************************************************************/
/*  jolt_shape_cast_2d.cpp                                                */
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

#include "../spaces/jolt_physics_direct_space_state_2d.h"

#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/variant/typed_array.h"
#include "servers/physics_2d/queries/physics_shape_query_parameters_2d.h"

// EGP shape casts kept from the Box2D server (PLAN-B 6.9, PLAN-C F9). Owned by WP6. They are built on the public
// `cast_motion` and `rest_info` queries (WP5): each cast finds the nearest object along the motion, and
// `cast_shape_all` repeats it with the objects already found excluded, so it reports each object once, at its first
// hit, in order of distance. Results use Box2D's keys: point, destination, normal, shape, rid, collider_id and collider.

namespace {

// The nearest hit of `p_parameters`, or an empty dictionary.
Dictionary cast_nearest(JoltPhysicsDirectSpaceState2D &p_state, const PS2DT::ShapeParameters &p_parameters) {
	real_t closest_safe = real_t(1.0);
	real_t closest_unsafe = real_t(1.0);

	if (!p_state.cast_motion(p_parameters, closest_safe, closest_unsafe) || closest_unsafe >= real_t(1.0)) {
		return Dictionary();
	}

	// The shape touches the other object just past the safe fraction; rest_info there gives the contact.
	PS2DT::ShapeParameters touching = p_parameters;
	touching.transform.columns[2] += p_parameters.motion * closest_unsafe;
	touching.motion = Vector2();

	PS2DT::ShapeRestInfo rest_info;
	if (!p_state.rest_info(touching, &rest_info)) {
		return Dictionary();
	}

	Dictionary hit;
	hit["point"] = rest_info.point;
	hit["destination"] = p_parameters.transform.get_origin() + p_parameters.motion * closest_safe;
	hit["normal"] = rest_info.normal;
	hit["shape"] = rest_info.shape;
	hit["rid"] = rest_info.rid;
	hit["collider_id"] = rest_info.collider_id;

	if (rest_info.collider_id.is_valid()) {
		hit["collider"] = ObjectDB::get_instance(rest_info.collider_id);
	}

	return hit;
}

} // namespace

void JoltPhysicsDirectSpaceState2D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("cast_shape", "parameters"), &JoltPhysicsDirectSpaceState2D::cast_shape);
	ClassDB::bind_method(D_METHOD("cast_shape_all", "parameters", "max_results"), &JoltPhysicsDirectSpaceState2D::cast_shape_all, DEFVAL(32));
}

Dictionary JoltPhysicsDirectSpaceState2D::cast_shape(const Ref<PhysicsShapeQueryParameters2D> &p_parameters) {
	ERR_FAIL_COND_V(p_parameters.is_null(), Dictionary());

	return cast_nearest(*this, p_parameters->get_parameters());
}

TypedArray<Dictionary> JoltPhysicsDirectSpaceState2D::cast_shape_all(const Ref<PhysicsShapeQueryParameters2D> &p_parameters, int p_max_results) {
	ERR_FAIL_COND_V(p_parameters.is_null(), TypedArray<Dictionary>());

	TypedArray<Dictionary> hits;

	PS2DT::ShapeParameters parameters = p_parameters->get_parameters();

	for (int i = 0; i < p_max_results; i++) {
		const Dictionary hit = cast_nearest(*this, parameters);
		if (hit.is_empty()) {
			break;
		}

		hits.push_back(hit);
		parameters.exclude.insert(static_cast<RID>(hit["rid"]));
	}

	return hits;
}
