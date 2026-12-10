/**************************************************************************/
/*  jolt_shape_cast_3d.cpp                                                */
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

#include "../spaces/jolt_physics_direct_space_state_3d.h"

#include "core/object/class_db.h"
#include "core/object/object.h"
#include "core/variant/typed_array.h"
#include "servers/physics_3d/queries/physics_shape_query_parameters_3d.h"

// EGP shape casts, the same as the 2D server's (PLAN-B 6.9, PLAN-C D4). They are built on the public `cast_motion`,
// `intersect_shape` and `rest_info` queries: each cast finds the object the motion reaches first, and `cast_shape_all`
// repeats it with the objects already found excluded, so it reports each object once, at its first hit, in order of
// distance. Results use the 2D server's keys: point, destination, normal, shape, rid, collider_id and collider.

namespace {

// Most objects the shape can overlap at once when a cast stops; more are not considered.
constexpr int MAX_CAST_CANDIDATES = 32;

// `p_parameters` with every candidate but `p_keep` excluded.
PS3DT::ShapeParameters with_only_candidate(const PS3DT::ShapeParameters &p_parameters, const PS3DT::ShapeResult *p_candidates, int p_count, int p_keep) {
	PS3DT::ShapeParameters parameters = p_parameters;
	for (int i = 0; i < p_count; i++) {
		if (i != p_keep) {
			parameters.exclude.insert(p_candidates[i].rid);
		}
	}
	return parameters;
}

// The nearest hit of `p_parameters`, or an empty dictionary.
Dictionary cast_nearest(JoltPhysicsDirectSpaceState3D &p_state, const PS3DT::ShapeParameters &p_parameters) {
	real_t closest_safe = real_t(1.0);
	real_t closest_unsafe = real_t(1.0);

	if (!p_state.cast_motion(p_parameters, closest_safe, closest_unsafe) || closest_unsafe >= real_t(1.0)) {
		return Dictionary();
	}

	// The objects the shape overlaps a little past where the cast stopped include the one it stopped at, and maybe
	// others it touches there or soon after. Each is cast against with the others excluded: the one reached first is the
	// hit. (A plain rest_info where the cast stopped may report one of the others, out of distance order.)
	PS3DT::ShapeParameters past_stop = p_parameters;
	past_stop.transform.origin += p_parameters.motion * MIN(closest_unsafe + real_t(0.01), real_t(1.0));
	past_stop.motion = Vector3D();

	PS3DT::ShapeResult candidates[MAX_CAST_CANDIDATES];
	const int candidate_count = p_state.intersect_shape(past_stop, candidates, MAX_CAST_CANDIDATES);

	int hit = -1;
	real_t hit_safe = real_t(1.0);
	real_t hit_unsafe = real_t(1.0);
	for (int i = 0; i < candidate_count; i++) {
		real_t safe = real_t(1.0);
		real_t unsafe = real_t(1.0);
		if (p_state.cast_motion(with_only_candidate(p_parameters, candidates, candidate_count, i), safe, unsafe) && unsafe < hit_unsafe) {
			hit = i;
			hit_safe = safe;
			hit_unsafe = unsafe;
		}
	}

	ERR_FAIL_COND_V_MSG(hit < 0, Dictionary(), "The shape cast hit an object it could not identify.");

	const PS3DT::ShapeResult &candidate = candidates[hit];

	Dictionary result;
	result["destination"] = p_parameters.transform.origin + p_parameters.motion * hit_safe;
	result["shape"] = candidate.shape;
	result["rid"] = candidate.rid;
	result["collider_id"] = candidate.collider_id;
	if (candidate.collider_id.is_valid()) {
		result["collider"] = ObjectDB::get_instance(candidate.collider_id);
	}

	// The contact with that object alone, where the cast reaches it.
	PS3DT::ShapeParameters touching = with_only_candidate(p_parameters, candidates, candidate_count, hit);
	touching.transform.origin += p_parameters.motion * hit_unsafe;
	touching.motion = Vector3D();

	PS3DT::ShapeRestInfo rest_info;
	if (p_state.rest_info(touching, &rest_info) && rest_info.rid == candidate.rid) {
		result["point"] = rest_info.point;
		result["normal"] = rest_info.normal;
		result["shape"] = rest_info.shape;
	} else {
		// Within the query margin, but not touching: the contact is where the shape stops, facing back along the motion.
		result["point"] = touching.transform.origin;
		result["normal"] = -p_parameters.motion.normalized();
	}

	return result;
}

} // namespace

void JoltPhysicsDirectSpaceState3D::_bind_methods() {
	ClassDB::bind_method(D_METHOD("cast_shape", "parameters"), &JoltPhysicsDirectSpaceState3D::cast_shape);
	ClassDB::bind_method(D_METHOD("cast_shape_all", "parameters", "max_results"), &JoltPhysicsDirectSpaceState3D::cast_shape_all, DEFVAL(32));
}

Dictionary JoltPhysicsDirectSpaceState3D::cast_shape(const Ref<PhysicsShapeQueryParameters3D> &p_parameters) {
	ERR_FAIL_COND_V(p_parameters.is_null(), Dictionary());

	return cast_nearest(*this, p_parameters->get_parameters());
}

TypedArray<Dictionary> JoltPhysicsDirectSpaceState3D::cast_shape_all(const Ref<PhysicsShapeQueryParameters3D> &p_parameters, int p_max_results) {
	ERR_FAIL_COND_V(p_parameters.is_null(), TypedArray<Dictionary>());

	TypedArray<Dictionary> hits;

	PS3DT::ShapeParameters parameters = p_parameters->get_parameters();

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
