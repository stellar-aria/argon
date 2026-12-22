#pragma once

// ARGON_SIMDE_FUNCTION(vextq_f32)(a, b, n) calls an intrinsic that SIMDe also writes as a GNU statement-expression
// macro (the vext and vdup_lane families). Clang crashes instantiating such a macro's body inside a template that
// reaches its user through a C++ module, so under SIMDe the parenthesized name calls SIMDe's function of the same name
// instead. With a real NEON it is the intrinsic itself.
//
// ARGON_SIMDE_DUP_LANE(vdup_lane_f32, vdup_n_f32, vdups_lane_f32, a, lane) is the same for the nine vdup_lane and
// vdup_laneq intrinsics SIMDe writes only as such a macro: under SIMDe it is SIMDe's own fallback for them, the scalar
// lane duplicated (both functions, parenthesized past their macros), and with a real NEON the intrinsic itself.
#if defined(__ARM_NEON) || defined(__ARM_FEATURE_MVE)
#define ARGON_SIMDE_FUNCTION(name) name
#define ARGON_SIMDE_DUP_LANE(name, dup_n, get_lane, vec, lane) name(vec, lane)
#else
#define ARGON_SIMDE_FUNCTION(name) (simde_##name)
#define ARGON_SIMDE_DUP_LANE(name, dup_n, get_lane, vec, lane) (simde_##dup_n)((simde_##get_lane)(vec, lane))
#endif
