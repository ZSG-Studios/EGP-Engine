/**************************************************************************/
/*  test_shader_language.cpp                                              */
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

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_shader_language)

#include "servers/rendering/shader_language.h"
#include "servers/rendering/shader_types.h"

namespace TestShaderLanguage {

// Compiles p_code as a spatial shader.
static Error compile_spatial(ShaderLanguage &r_language, const String &p_code) {
	REQUIRE_OR_RETURN_VALUE(ShaderTypes::get_singleton() != nullptr, "ShaderTypes is registered.", ERR_UNAVAILABLE);
	ShaderLanguage::ShaderCompileInfo info;
	info.functions = ShaderTypes::get_singleton()->get_functions(RSE::SHADER_SPATIAL);
	info.render_modes = ShaderTypes::get_singleton()->get_modes(RSE::SHADER_SPATIAL);
	info.stencil_modes = ShaderTypes::get_singleton()->get_stencil_modes(RSE::SHADER_SPATIAL);
	info.shader_types = ShaderTypes::get_singleton()->get_types();
	return r_language.compile(p_code, info);
}

// Wraps p_body in a fragment function that switches on an int x and a uint u.
static String fragment_with(const String &p_body) {
	return "shader_type spatial;\nvoid fragment() {\n\tint x = 0;\n\tuint u = 0u;\n" + p_body + "\n}\n";
}

TEST_CASE("[ShaderLanguage] Case labels larger than 32 bits are errors") {
	ShaderLanguage language;
	CHECK(compile_spatial(language, fragment_with("switch (x) { case 4294967296: break; }")) == ERR_PARSE_ERROR);
	CHECK(language.get_error_text() == "Integer constant is too large for 32 bits.");

	ShaderLanguage unsigned_language;
	CHECK(compile_spatial(unsigned_language, fragment_with("switch (u) { case 4294967296u: break; }")) == ERR_PARSE_ERROR);
	CHECK(unsigned_language.get_error_text() == "Unsigned integer constant is too large for 32 bits.");
}

TEST_CASE("[ShaderLanguage] Case labels take the 32-bit value GLSL gives them") {
	ShaderLanguage language;
	CHECK(compile_spatial(language, fragment_with("switch (x) { case -2147483648: break; case 4294967294: break; }")) == OK);

	// 4294967295 is the bit pattern of -1.
	ShaderLanguage minus_one;
	CHECK(compile_spatial(minus_one, fragment_with("switch (x) { case 4294967295: break; case -1: break; }")) == ERR_PARSE_ERROR);
	CHECK(minus_one.get_error_text() == "Duplicated case label: -1.");

	// 2147483648 is the bit pattern of INT32_MIN, and negating INT32_MIN wraps to itself.
	ShaderLanguage int_min;
	CHECK(compile_spatial(int_min, fragment_with("switch (x) { case 2147483648: break; case -2147483648: break; }")) == ERR_PARSE_ERROR);
	CHECK(int_min.get_error_text() == "Duplicated case label: -2147483648.");

	// A minus sign wraps a uint label: -1u is 4294967295u.
	ShaderLanguage unsigned_minus_one;
	CHECK(compile_spatial(unsigned_minus_one, fragment_with("switch (u) { case 4294967295u: break; case -1u: break; }")) == ERR_PARSE_ERROR);
	CHECK(unsigned_minus_one.get_error_text() == "Duplicated case label: 4294967295.");
}

TEST_CASE("[ShaderLanguage] Folding the negation of INT32_MIN wraps as GLSL does") {
	ShaderLanguage language;
	// A negates a literal (folded while reducing the expression); B negates a constant (folded while evaluating it).
	const String code = "shader_type spatial;\nconst int A = -(-2147483648);\nconst int B = -A;\nvoid fragment() {}\n";
	REQUIRE_OR_RETURN(compile_spatial(language, code) == OK, language.get_error_text());

	ShaderLanguage::ShaderNode *shader = language.get_shader();
	REQUIRE_OR_RETURN(shader != nullptr, "The shader was parsed.");
	for (const char *name : { "A", "B" }) {
		INFO("Constant ", name);
		REQUIRE_OR_RETURN(shader->constants.has(name) && shader->constants[name].initializer != nullptr, "The constant has an initializer.");
		const Vector<ShaderLanguage::Scalar> values = shader->constants[name].initializer->get_values();
		REQUIRE_OR_RETURN(values.size() == 1, vformat("The constant has %d values.", values.size()));
		CHECK(values[0].sint == INT32_MIN);
	}
}

TEST_CASE("[ShaderLanguage] Folding the negation of a float constant negates its value") {
	ShaderLanguage language;
	// -F negates a constant identifier, so it is folded by _eval_unary_scalar, not while reducing a literal.
	const String code = "shader_type spatial;\nconst float F = 2.5;\nconst float G = -F;\nvoid fragment() {}\n";
	REQUIRE_OR_RETURN(compile_spatial(language, code) == OK, language.get_error_text());

	ShaderLanguage::ShaderNode *shader = language.get_shader();
	REQUIRE_OR_RETURN(shader != nullptr, "The shader was parsed.");
	REQUIRE_OR_RETURN(shader->constants.has("G") && shader->constants["G"].initializer != nullptr, "G has an initializer.");
	const Vector<ShaderLanguage::Scalar> g = shader->constants["G"].initializer->get_values();
	REQUIRE_OR_RETURN(g.size() == 1, vformat("G has %d values.", g.size()));
	CHECK(g[0].real == -2.5f);
}

} // namespace TestShaderLanguage
