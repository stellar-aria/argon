#pragma once

// ARGON_SIMDE_FUNCTION(vextq_f32)(a, b, n) calls an intrinsic that SIMDe also writes as a GNU statement-expression
// macro (the vext and vdup_lane families). Clang crashes instantiating such a macro's body inside a template that
// reaches its user through a C++ module, so under SIMDe the parenthesized name calls SIMDe's function of the same name
// instead. With a real NEON it is the intrinsic itself.
#if defined(__ARM_NEON) || defined(__ARM_FEATURE_MVE)
#define ARGON_SIMDE_FUNCTION(name) name
#else
#define ARGON_SIMDE_FUNCTION(name) (simde_##name)
#endif
