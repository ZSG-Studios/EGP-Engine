/**************************************************************************/
/*  register_types_2d.cpp                                                 */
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

#include "register_types_2d.h"

#include "jolt_physics_server_2d.h"
#include "jolt_project_settings_2d.h"
#include "objects/jolt_group_filter_2d.h"
#include "spaces/jolt_physics_direct_space_state_2d.h"

#include "core/config/project_settings.h"
#include "core/object/callable_mp.h"
#include "core/object/class_db.h"
#include "servers/physics_2d/physics_server_2d_manager.h"
#include "servers/physics_2d/physics_server_2d_wrap_mt.h"

#include <Jolt/Jolt.h>

#include <Jolt/Physics/Collision/CollisionDispatch.h>
#include <Jolt/Physics/Collision/Shape/PlaneShape.h>
#include <Jolt/Physics/Collision/TransformedShape.h>

namespace {

// The same name as the 3D server; PhysicsServer2DManager has no constant for it.
constexpr const char *JOLT_PHYSICS_2D_NAME = "Jolt Physics";

PhysicsServer2D *create_jolt_physics_server_2d() {
#ifdef THREADS_ENABLED
	const bool run_on_separate_thread = GLOBAL_GET("physics/2d/run_on_separate_thread");
#else
	const bool run_on_separate_thread = false;
#endif

	JoltPhysicsServer2D *physics_server = memnew(JoltPhysicsServer2D(run_on_separate_thread));

	return memnew(PhysicsServer2DWrapMT(physics_server, run_on_separate_thread));
}

void jolt_collide_never(const JPH::Shape *, const JPH::Shape *, JPH::Vec3Arg, JPH::Vec3Arg, JPH::Mat44Arg, JPH::Mat44Arg, const JPH::SubShapeIDCreator &, const JPH::SubShapeIDCreator &, const JPH::CollideShapeSettings &, JPH::CollideShapeCollector &, const JPH::ShapeFilter &) {
}

void jolt_cast_never(const JPH::ShapeCast &, const JPH::ShapeCastSettings &, const JPH::Shape *, JPH::Vec3Arg, const JPH::ShapeFilter &, JPH::Mat44Arg, const JPH::SubShapeIDCreator &, const JPH::SubShapeIDCreator &, JPH::CastShapeCollector &) {
}

// WorldBoundaryShape2D (a Jolt plane) against ConcavePolygonShape2D (a Jolt mesh), as
// GodotCollisionSolver2D::solve_static_world_boundary: the concave shape's support against the boundary's normal is
// its one vertex deepest below the boundary (GodotConcavePolygonShape2D::get_supports, the first of equally deep
// ones), and it gives one contact when it is below.
void jolt_collide_mesh_vs_plane(const JPH::Shape *p_shape1, const JPH::Shape *p_shape2, JPH::Vec3Arg p_scale1, JPH::Vec3Arg p_scale2, JPH::Mat44Arg p_center_of_mass_transform1, JPH::Mat44Arg p_center_of_mass_transform2, const JPH::SubShapeIDCreator &p_sub_shape_id_creator1, const JPH::SubShapeIDCreator &p_sub_shape_id_creator2, const JPH::CollideShapeSettings &p_collide_shape_settings, JPH::CollideShapeCollector &p_collector, const JPH::ShapeFilter &) {
	ERR_FAIL_COND(p_shape1->GetSubType() != JPH::EShapeSubType::Mesh);
	ERR_FAIL_COND(p_shape2->GetSubType() != JPH::EShapeSubType::Plane);

	const JPH::PlaneShape *plane_shape = static_cast<const JPH::PlaneShape *>(p_shape2);
	const JPH::Plane plane = plane_shape->GetPlane().Scaled(p_scale2).GetTransformed(p_center_of_mass_transform2);
	const JPH::Vec3 normal = plane.GetNormal();

	// The mesh's vertices in world space. The 2D mesh is the concave polygon's segments extruded in Z; the depth of a
	// vertex below the boundary does not depend on Z, since the boundary's normal lies in the XY plane.
	JPH::Shape::GetTrianglesContext context;
	p_shape1->GetTrianglesStart(context, JPH::AABox::sBiggest(), p_center_of_mass_transform1.GetTranslation(), p_center_of_mass_transform1.GetQuaternion(), p_scale1);

	constexpr int MAX_TRIANGLES = JPH::Shape::cGetTrianglesMinTrianglesRequested;
	JPH::Float3 vertices[MAX_TRIANGLES * 3];

	bool found = false;
	float deepest_distance = 0.0f;
	JPH::Vec3 deepest_vertex = JPH::Vec3::sZero();

	for (int count = p_shape1->GetTrianglesNext(context, MAX_TRIANGLES, vertices); count > 0; count = p_shape1->GetTrianglesNext(context, MAX_TRIANGLES, vertices)) {
		for (int i = 0; i < count * 3; i++) {
			const JPH::Vec3 vertex(vertices[i]);
			const float distance = plane.SignedDistance(vertex);
			if (!found || distance < deepest_distance) {
				found = true;
				deepest_distance = distance;
				deepest_vertex = vertex;
			}
		}
	}

	const float penetration_depth = -deepest_distance;
	if (!found || penetration_depth <= -p_collide_shape_settings.mMaxSeparationDistance) {
		return;
	}

	// In the 2D plane: the bodies sit at Z = 0.
	const JPH::Vec3 point1(deepest_vertex.GetX(), deepest_vertex.GetY(), p_center_of_mass_transform1.GetTranslation().GetZ());
	const JPH::Vec3 point2 = point1 - normal * deepest_distance;

	const JPH::CollideShapeResult result(point1, point2, -normal, penetration_depth, p_sub_shape_id_creator1.GetID(), p_sub_shape_id_creator2.GetID(), JPH::TransformedShape::sGetBodyID(p_collector.GetContext()));
	p_collector.AddHit(result);
}

// Godot never collides two world boundaries, nor two concave shapes (GodotCollisionSolver2D::solve). Jolt has no
// collide or cast function for these pairs and asserts on them in debug builds; in release builds it reports nothing.
// Registering "no contact" for exactly these pairs gives Godot's result while the other shapes of the same bodies still
// collide. A boundary against a concave shape collides, as in Godot, through jolt_collide_mesh_vs_plane; neither is
// swept by a cast, as Godot's cast_motion does not sweep a concave shape. The dispatch table is process-wide and this
// only replaces Jolt's asserting placeholders, so the 3D server's results do not change.
void jolt_register_non_convex_pairs() {
	JPH::CollisionDispatch::sRegisterCollideShape(JPH::EShapeSubType::Mesh, JPH::EShapeSubType::Mesh, jolt_collide_never);
	JPH::CollisionDispatch::sRegisterCollideShape(JPH::EShapeSubType::Plane, JPH::EShapeSubType::Plane, jolt_collide_never);
	JPH::CollisionDispatch::sRegisterCollideShape(JPH::EShapeSubType::Mesh, JPH::EShapeSubType::Plane, jolt_collide_mesh_vs_plane);
	JPH::CollisionDispatch::sRegisterCollideShape(JPH::EShapeSubType::Plane, JPH::EShapeSubType::Mesh, JPH::CollisionDispatch::sReversedCollideShape);

	static constexpr JPH::EShapeSubType non_convex_sub_types[] = { JPH::EShapeSubType::Mesh, JPH::EShapeSubType::Plane };
	for (const JPH::EShapeSubType sub_type1 : non_convex_sub_types) {
		for (const JPH::EShapeSubType sub_type2 : non_convex_sub_types) {
			JPH::CollisionDispatch::sRegisterCastShape(sub_type1, sub_type2, jolt_cast_never);
		}
	}
}

} // namespace

void jolt_physics_2d_initialize() {
	jolt_register_non_convex_pairs();

	JoltGroupFilter2D::instance = new JoltGroupFilter2D();
	JoltGroupFilter2D::instance->SetEmbedded();

	PhysicsServer2DManager::get_singleton()->register_server(JOLT_PHYSICS_2D_NAME, callable_mp_static(&create_jolt_physics_server_2d));
	// EGP has no GodotPhysics2D: Jolt is what "DEFAULT" means. Priority 1 wins over any GDExtension server at 0.
	PhysicsServer2DManager::get_singleton()->set_default_server(JOLT_PHYSICS_2D_NAME, 1);
	JoltProjectSettings2D::register_settings();

	// Exposed for the class reference and the C# glue of the EGP extras (PLAN-B 6.9). Scripts get the server through
	// the Engine singleton "JoltPhysicsServer2D" and the space state through PhysicsServer2D.space_get_direct_state.
	GDREGISTER_ABSTRACT_CLASS(JoltPhysicsServer2D);
	GDREGISTER_ABSTRACT_CLASS(JoltPhysicsDirectSpaceState2D);
}

void jolt_physics_2d_uninitialize() {
	if (JoltGroupFilter2D::instance != nullptr) {
		delete JoltGroupFilter2D::instance;
		JoltGroupFilter2D::instance = nullptr;
	}
}
