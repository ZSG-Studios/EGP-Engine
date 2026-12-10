/**************************************************************************/
/*  jolt_shape_collide_2d.cpp                                             */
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

#include "jolt_shape_collide_2d.h"

#include "../../shapes/jolt_custom_motion_shape.h"
#include "../misc/jolt_2d_conversions.h"
#include "jolt_custom_ray_shape_2d.h"
#include "jolt_shape_2d.h"

#include "core/math/math_funcs.h"
#include "core/templates/local_vector.h"

#include <Jolt/Physics/Collision/CollideShape.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/CollisionDispatch.h>
#include <Jolt/Physics/Collision/ManifoldBetweenTwoFaces.h>

#include <cfloat>

namespace {

// Points closer than this, in pixels, are one point: a prism's faces give each contact twice, at z = ±half depth.
constexpr real_t SAME_POINT_DISTANCE = real_t(0.01);

// Jolt's default PhysicsSettings::mManifoldTolerance, in metres.
constexpr float MANIFOLD_TOLERANCE = 1.0e-3f;

// One shape placed for the query: its built Jolt shape (or a stand-in for its motion), scale and centre-of-mass
// transform, all in metres.
struct PlacedShape {
	JPH::ShapeRefC built;
	const JPH::Shape *shape = nullptr;
	JPH::Vec3 scale = JPH::Vec3::sOne();
	JPH::Mat44 center_of_mass_transform = JPH::Mat44::sIdentity();
};

bool place_shape(const JoltShape2D &p_shape, const Transform2D &p_transform, const char *p_name, PlacedShape &r_placed) {
	r_placed.built = p_shape.try_build();
	if (r_placed.built == nullptr) {
		return false;
	}

	if (unlikely(!Math::is_zero_approx(p_transform.get_skew()))) {
		WARN_PRINT_ONCE(vformat("The transform of shape %s passed to shape_collide has a skew of %f rad. Jolt Physics 2D has no skew; the skew is ignored.", p_name, p_transform.get_skew()));
	}

	r_placed.shape = r_placed.built.GetPtr();
	r_placed.scale = r_placed.shape->MakeScaleValid(JoltShape2D::scale_to_jolt(r_placed.shape, p_transform.get_scale()));

	const JPH::Quat rotation = JoltConv2D::rot_to_jolt(p_transform.get_rotation());
	const JPH::Vec3 position = JoltConv2D::vec_to_jolt(p_transform.get_origin());
	const JPH::Vec3 center_of_mass = rotation * (r_placed.scale * r_placed.shape->GetCenterOfMass());
	r_placed.center_of_mass_transform = JPH::Mat44::sRotationTranslation(rotation, position + center_of_mass);

	return true;
}

// GodotPhysicsServer2D::_shape_col_cbk without one-way filtering: keeps the deepest `p_result_max` point pairs.
void add_result(const Vector2 &p_point_a, const Vector2 &p_point_b, Vector2 *r_results, int p_result_max, int &r_result_count) {
	if (p_result_max <= 0) {
		return;
	}

	for (int i = 0; i < r_result_count; i++) {
		if (r_results[i * 2 + 0].distance_to(p_point_a) < SAME_POINT_DISTANCE && r_results[i * 2 + 1].distance_to(p_point_b) < SAME_POINT_DISTANCE) {
			return;
		}
	}

	if (r_result_count < p_result_max) {
		r_results[r_result_count * 2 + 0] = p_point_a;
		r_results[r_result_count * 2 + 1] = p_point_b;
		r_result_count++;
		return;
	}

	// Full: replace the least deep pair if this one is deeper.
	real_t min_depth = real_t(1e20);
	int min_depth_index = 0;
	for (int i = 0; i < r_result_count; i++) {
		const real_t depth = r_results[i * 2 + 0].distance_squared_to(r_results[i * 2 + 1]);
		if (depth < min_depth) {
			min_depth = depth;
			min_depth_index = i;
		}
	}

	if (p_point_a.distance_squared_to(p_point_b) < min_depth) {
		return;
	}

	r_results[min_depth_index * 2 + 0] = p_point_a;
	r_results[min_depth_index * 2 + 1] = p_point_b;
}

// A penetration axis with a larger Z part than this is not a 2D contact.
constexpr float MAX_AXIS_Z = 1.0e-3f;

// Convergence tolerance, in metres, and iteration limit of the penetration search in the XY plane.
constexpr float XY_PENETRATION_TOLERANCE = 1.0e-5f;
constexpr int XY_PENETRATION_MAX_ITERATIONS = 32;

// One side of a hit for the penetration search in the XY plane: a convex shape (through its support function) or one
// triangle of a concave polygon, in world space.
class XYSupport {
	JPH::ConvexShape::SupportBuffer buffer;
	const JPH::ConvexShape::Support *support = nullptr;
	JPH::Mat44 transform = JPH::Mat44::sIdentity();
	JPH::Shape::SupportingFace triangle;

public:
	XYSupport() = default;
	// `support` points into `buffer`.
	XYSupport(const XYSupport &) = delete;
	XYSupport &operator=(const XYSupport &) = delete;

	bool init(const PlacedShape &p_placed, const JPH::SubShapeID &p_sub_shape_id) {
		switch (p_placed.shape->GetType()) {
			case JPH::EShapeType::Convex: {
				if (p_placed.shape->GetSubType() == JoltCustomShapeSubType::RAY_2D) {
					return false;
				}
				const JPH::ConvexShape &convex = static_cast<const JPH::ConvexShape &>(*p_placed.shape);
				support = convex.GetSupportFunction(JPH::ConvexShape::ESupportMode::IncludeConvexRadius, buffer, p_placed.scale);
				transform = p_placed.center_of_mass_transform;
				return true;
			}
			case JPH::EShapeType::Mesh: {
				p_placed.shape->GetSupportingFace(p_sub_shape_id, JPH::Vec3::sAxisX(), p_placed.scale, p_placed.center_of_mass_transform, triangle);
				return triangle.size() == 3;
			}
			default: {
				return false;
			}
		}
	}

	// The point of this side furthest along `p_direction`, both in world space.
	JPH::Vec3 get(JPH::Vec3Arg p_direction) const {
		if (support != nullptr) {
			return transform * support->GetSupport(transform.Multiply3x3Transposed(p_direction));
		}

		JPH::Vec3 best = triangle[0];
		for (JPH::uint i = 1; i < triangle.size(); i++) {
			if (triangle[i].Dot(p_direction) > best.Dot(p_direction)) {
				best = triangle[i];
			}
		}
		return best;
	}
};

// A vertex of the Minkowski difference A - B, with the points of A and B that make it.
struct DifferenceVertex {
	JPH::Vec3 difference;
	JPH::Vec3 on_a;
	JPH::Vec3 on_b;
};

DifferenceVertex get_difference_vertex(const XYSupport &p_a, const XYSupport &p_b, JPH::Vec3Arg p_direction) {
	DifferenceVertex vertex;
	vertex.on_a = p_a.get(p_direction);
	vertex.on_b = p_b.get(-p_direction);
	vertex.on_a.SetZ(0.0f);
	vertex.on_b.SetZ(0.0f);
	vertex.difference = vertex.on_a - vertex.on_b;
	return vertex;
}

// The shortest way out of an overlap of two 2D shapes, searched only in the XY plane: the expanding polygon algorithm
// (EPA) in 2D on the Minkowski difference A - B, whose XY section is the difference of the shapes' 2D outlines because
// every shape is a prism along Z. Returns false when the outlines do not overlap. On success `r_axis` is the direction
// to move B out (Jolt's penetration axis) and the contact points satisfy on_a - on_b = depth * axis, as Jolt's do.
bool find_penetration_xy(const XYSupport &p_a, const XYSupport &p_b, JPH::Vec3 &r_axis, JPH::Vec3 &r_on_a, JPH::Vec3 &r_on_b) {
	// Start from eight directions around the plane; their supports form a convex polygon, counter-clockwise.
	LocalVector<DifferenceVertex> polygon;
	for (int i = 0; i < 8; i++) {
		const float angle = static_cast<float>(i) * (JPH::JPH_PI / 4.0f);
		const DifferenceVertex vertex = get_difference_vertex(p_a, p_b, JPH::Vec3(JPH::Cos(angle), JPH::Sin(angle), 0.0f));
		if (polygon.is_empty() || ((vertex.difference - polygon[polygon.size() - 1].difference).LengthSq() > XY_PENETRATION_TOLERANCE * XY_PENETRATION_TOLERANCE && (vertex.difference - polygon[0].difference).LengthSq() > XY_PENETRATION_TOLERANCE * XY_PENETRATION_TOLERANCE)) {
			polygon.push_back(vertex);
		}
	}

	if (polygon.size() < 3) {
		return false;
	}

	for (int iteration = 0; iteration < XY_PENETRATION_MAX_ITERATIONS; iteration++) {
		// The edge closest to the origin, by signed distance (negative when the origin lies outside that edge).
		uint32_t closest_edge = 0;
		float closest_distance = FLT_MAX;
		JPH::Vec3 closest_normal = JPH::Vec3::sZero();
		for (uint32_t i = 0; i < polygon.size(); i++) {
			const JPH::Vec3 edge = polygon[(i + 1) % polygon.size()].difference - polygon[i].difference;
			const JPH::Vec3 normal = JPH::Vec3(edge.GetY(), -edge.GetX(), 0.0f).NormalizedOr(JPH::Vec3::sZero());
			if (normal == JPH::Vec3::sZero()) {
				continue;
			}
			const float distance = normal.Dot(polygon[i].difference);
			if (distance < closest_distance) {
				closest_distance = distance;
				closest_normal = normal;
				closest_edge = i;
			}
		}

		if (closest_normal == JPH::Vec3::sZero()) {
			return false;
		}

		const DifferenceVertex vertex = get_difference_vertex(p_a, p_b, closest_normal);
		const bool converged = vertex.difference.Dot(closest_normal) - closest_distance < XY_PENETRATION_TOLERANCE;

		if (converged || iteration == XY_PENETRATION_MAX_ITERATIONS - 1) {
			if (closest_distance <= 0.0f) {
				return false;
			}

			// The contact points: where the closest point of the edge to the origin lies between its two vertices.
			const DifferenceVertex &start = polygon[closest_edge];
			const DifferenceVertex &end = polygon[(closest_edge + 1) % polygon.size()];
			const JPH::Vec3 edge = end.difference - start.difference;
			const float fraction = JPH::Clamp((closest_normal * closest_distance - start.difference).Dot(edge) / edge.LengthSq(), 0.0f, 1.0f);
			r_axis = closest_normal;
			r_on_a = start.on_a + (end.on_a - start.on_a) * fraction;
			r_on_b = start.on_b + (end.on_b - start.on_b) * fraction;
			return true;
		}

		polygon.insert(closest_edge + 1, vertex);
	}

	return false;
}

// Jolt's own search may resolve an overlap along Z, through the prism caps, when the overlap in the plane is deeper than
// the prisms are thick; then the contact has no depth in the plane. Puts every hit's axis and points in the XY plane:
// a nearly planar axis is flattened, any other is searched again in the plane. Returns false when the outlines do not
// overlap.
bool make_hit_planar(const PlacedShape &p_placed_a, const PlacedShape &p_placed_b, JPH::CollideShapeResult &r_hit) {
	const JPH::Vec3 axis = r_hit.mPenetrationAxis.NormalizedOr(JPH::Vec3::sZero());
	if (Math::abs(axis.GetZ()) <= MAX_AXIS_Z) {
		return true;
	}

	XYSupport support_a;
	XYSupport support_b;
	if (!support_a.init(p_placed_a, r_hit.mSubShapeID1) || !support_b.init(p_placed_b, r_hit.mSubShapeID2)) {
		return true;
	}

	JPH::Vec3 axis_xy;
	JPH::Vec3 on_a;
	JPH::Vec3 on_b;
	if (!find_penetration_xy(support_a, support_b, axis_xy, on_a, on_b)) {
		return false;
	}

	r_hit.mPenetrationAxis = axis_xy;
	r_hit.mPenetrationDepth = (on_a - on_b).Dot(axis_xy);
	r_hit.mContactPointOn1 = on_a;
	r_hit.mContactPointOn2 = on_b;

	// The faces facing each other along the new axis, as Jolt's convex collision gathers them.
	if (!r_hit.mShape1Face.empty() || !r_hit.mShape2Face.empty()) {
		r_hit.mShape1Face.clear();
		r_hit.mShape2Face.clear();
		p_placed_a.shape->GetSupportingFace(r_hit.mSubShapeID1, p_placed_a.center_of_mass_transform.Multiply3x3Transposed(-axis_xy), p_placed_a.scale, p_placed_a.center_of_mass_transform, r_hit.mShape1Face);
		p_placed_b.shape->GetSupportingFace(r_hit.mSubShapeID2, p_placed_b.center_of_mass_transform.Multiply3x3Transposed(axis_xy), p_placed_b.scale, p_placed_b.center_of_mass_transform, r_hit.mShape2Face);
	}

	return true;
}

} // namespace

bool JoltShapeCollide2D::collide(const JoltShape2D &p_shape_a, const Transform2D &p_transform_a, const Vector2 &p_motion_a, const JoltShape2D &p_shape_b, const Transform2D &p_transform_b, const Vector2 &p_motion_b, Vector2 *r_results, int p_result_max, int &r_result_count) {
	r_result_count = 0;

	// Jolt collides a mesh or a plane only with convex shapes. Godot 2D has no contact between two concave shapes
	// either; a world boundary against a concave polygon also has none here.
	if (!p_shape_a.is_convex() && !p_shape_b.is_convex()) {
		return false;
	}

	PlacedShape placed_a;
	PlacedShape placed_b;
	if (!place_shape(p_shape_a, p_transform_a, "A", placed_a) || !place_shape(p_shape_b, p_transform_b, "B", placed_b)) {
		return false;
	}

	// Motion, as in GodotCollisionSolver2D: a convex shape is swept by its motion (the support function moves along it),
	// and a separation ray grows by the part of the motion along it. Concave shapes and world boundaries keep still, and
	// so does the other shape of a pair with a separation ray (solve_separation_ray takes only the ray's motion).
	PlacedShape *placed[2] = { &placed_a, &placed_b };
	const Vector2 motions[2] = { p_motion_a, p_motion_b };
	const Transform2D *transforms[2] = { &p_transform_a, &p_transform_b };
	JPH::Ref<JoltCustomRayShape2D> extended_rays[2];
	JPH::Ref<JoltCustomMotionShape> motion_shapes[2];

	const bool is_ray[2] = { placed_a.shape->GetSubType() == JoltCustomShapeSubType::RAY_2D, placed_b.shape->GetSubType() == JoltCustomShapeSubType::RAY_2D };

	for (int i = 0; i < 2; i++) {
		PlacedShape &shape = *placed[i];
		if (motions[i] == Vector2() || shape.shape->GetType() != JPH::EShapeType::Convex || (!is_ray[i] && is_ray[1 - i])) {
			continue;
		}

		if (is_ray[i]) {
			const JoltCustomRayShape2D *ray = static_cast<const JoltCustomRayShape2D *>(shape.shape);
			const Vector2 ray_axis = transforms[i]->columns[1];
			const real_t ray_axis_length = ray_axis.length();
			if (ray_axis_length > real_t(0.0)) {
				const real_t extension = MAX(real_t(0.0), (ray_axis / ray_axis_length).dot(motions[i]));
				extended_rays[i] = new JoltCustomRayShape2D(ray->length + JoltUnits2D::length_to_jolt(extension / ray_axis_length), ray->slide_on_slope);
				shape.shape = extended_rays[i].GetPtr();
			}
			continue;
		}

		const JPH::Vec3 motion_local = shape.center_of_mass_transform.Multiply3x3Transposed(JoltConv2D::vec_to_jolt(motions[i]));
		motion_shapes[i] = new JoltCustomMotionShape(static_cast<const JPH::ConvexShape &>(*shape.shape));
		motion_shapes[i]->set_motion(motion_local);
		shape.shape = motion_shapes[i].GetPtr();
	}

	JPH::CollideShapeSettings settings;
	settings.mCollectFacesMode = p_result_max > 1 ? JPH::ECollectFacesMode::CollectFaces : JPH::ECollectFacesMode::NoFaces;
	settings.mMaxSeparationDistance = 0.0f;

	JPH::AllHitCollisionCollector<JPH::CollideShapeCollector> collector;
	JPH::CollisionDispatch::sCollideShapeVsShape(placed_a.shape, placed_b.shape, placed_a.scale, placed_b.scale, placed_a.center_of_mass_transform, placed_b.center_of_mass_transform, JPH::SubShapeIDCreator(), JPH::SubShapeIDCreator(), settings, collector);

	bool had_hit = false;

	for (JPH::CollideShapeResult &hit : collector.mHits) {
		if (!make_hit_planar(placed_a, placed_b, hit)) {
			continue;
		}
		had_hit = true;

		JPH::Vec3 penetration_axis = hit.mPenetrationAxis;
		penetration_axis.SetZ(0.0f);
		penetration_axis = penetration_axis.NormalizedOr(JPH::Vec3::sZero());

		JPH::ContactPoints points_a;
		JPH::ContactPoints points_b;
		if (settings.mCollectFacesMode == JPH::ECollectFacesMode::CollectFaces && penetration_axis != JPH::Vec3::sZero()) {
			JPH::ManifoldBetweenTwoFaces(hit.mContactPointOn1, hit.mContactPointOn2, penetration_axis, MANIFOLD_TOLERANCE, hit.mShape1Face, hit.mShape2Face, points_a, points_b JPH_IF_DEBUG_RENDERER(, JPH::RVec3::sZero()));
		} else {
			points_a.push_back(hit.mContactPointOn1);
			points_b.push_back(hit.mContactPointOn2);
		}

		for (JPH::uint i = 0; i < points_a.size(); i++) {
			add_result(JoltConv2D::vec_to_godot(points_a[i]), JoltConv2D::vec_to_godot(points_b[i]), r_results, p_result_max, r_result_count);
		}
	}

	return had_hit;
}
