-- Compiler warnings for every first-party and bundled C/C++ target: the engine,
-- its bundled libraries (egp-engine-vendor-*), godot-cpp and the native addons.
--
-- This is upstream Godot's "extra" level (warnings=extra, the level its CI uses),
-- read from SConstruct at the synced upstream commit b05456ca, for the compilers
-- EGP builds with: GCC on Linux (the pinned GCC is 16) and MSVC on Windows.
-- Upstream's exceptions (its /wd... and -Wno-... flags) are not taken over: each
-- waits for the owner's decision, so every warning they would hide is shown.
--
-- Not taken over, with upstream's reason:
--   MSVC: /wd4100 unreferenced formal parameter ("doesn't play nice with polymorphism"),
--         /wd4127 conditional expression is constant, /wd4201 nameless struct/union
--         ("only relevant for C89"), /wd4244 /wd4245 /wd4267 narrowing conversions
--         ("unavoidable at this scale"), /wd4305 truncation ("double to float or real_t,
--         too hard to avoid"), /wd4324 padding for an alignment specifier,
--         /wd4514 unreferenced inline function removed, /wd4714 __forceinline not
--         inlined, /wd4820 padding added after a member.
--   GCC:  -Wno-unused-parameter (no reason given), -Wno-misleading-indentation (no
--         reason given), -Wno-sfinae-incomplete for GCC 16 ("flags type-incompleteness
--         assertions on their intended behavior", GH-119269; EGP fixed the cause instead).
--   Bundled libraries: upstream compiles every thirdparty/ source with warnings off
--         (env.disable_warnings() in 45 SCsub files; no reason given), and Embree with
--         /wd4324 (modules/raycast/SCsub). Here they get the engine's set like any code.
--   Upstream's GCC 10 and GCC 12 exceptions do not apply to GCC 16.

local gcc_c_and_cxx = {
    "-Wall", "-Wextra", "-Wwrite-strings", "-Wshadow",
    "-Walloc-zero", "-Wduplicated-branches", "-Wduplicated-cond", "-Wstringop-overflow=4",
    "-Wattribute-alias=2", "-Wlogical-op",
}
-- Upstream passes -Wenum-conversion to C and C++ alike. GCC implements it for C only
-- and reports the option itself as a warning in C++ units, so it goes to C here.
local gcc_c = {"-Wenum-conversion"}
local gcc_cxx = {"-Wctor-dtor-privacy", "-Wnon-virtual-dtor", "-Wplacement-new=1", "-Wvirtual-inheritance"}
local msvc = {"/W4"}

function apply(target)
    if target:data("egp.warnings.applied") then return end
    target:data_set("egp.warnings.applied", true)
    if target:is_plat("windows") then
        target:add("cxflags", msvc, {force = true})
    else
        target:add("cxflags", gcc_c_and_cxx, {force = true})
        target:add("cflags", gcc_c, {force = true})
        target:add("cxxflags", gcc_cxx, {force = true})
    end
end
