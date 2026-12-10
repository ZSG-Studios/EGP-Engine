/**************************************************************************/
/*  jolt_shape_factory_2d.cpp                                             */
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

// WP1 version of the shape factory: every type gets a placeholder that keeps its data and builds no Jolt shape, so
// bodies stay shapeless. WP2 owns this file and replaces the placeholder with the shape classes (PLAN-B 5.1).

namespace {

class JoltPlaceholderShape2D final : public JoltShape2D {
	Variant data;
	PS2DE::ShapeType type = PS2DE::SHAPE_CUSTOM;

	virtual JPH::ShapeRefC _build() const override { return nullptr; }

public:
	explicit JoltPlaceholderShape2D(PS2DE::ShapeType p_type) :
			type(p_type) {}

	virtual PS2DE::ShapeType get_type() const override { return type; }
	virtual bool is_convex() const override { return type != PS2DE::SHAPE_CONCAVE_POLYGON && type != PS2DE::SHAPE_WORLD_BOUNDARY; }

	virtual bool allows_one_way_collision() const override { return type != PS2DE::SHAPE_SEPARATION_RAY; }

	virtual Variant get_data() const override { return data; }
	virtual void set_data(const Variant &p_data) override {
		data = p_data;
		destroy();
	}

	virtual Rect2 get_rect() const override { return Rect2(); }

	virtual real_t get_area() const override { return real_t(0.0); }
	virtual real_t get_moment_of_inertia(real_t, const Size2 &) const override { return real_t(0.0); }
};

} // namespace

JoltShape2D *JoltShape2D::create(PS2DE::ShapeType p_type) {
	ERR_FAIL_COND_V_MSG(p_type == PS2DE::SHAPE_CUSTOM, nullptr, "Custom shapes are not supported by Jolt Physics 2D.");

	return memnew(JoltPlaceholderShape2D(p_type));
}
