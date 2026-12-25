#pragma once
#include <stdbool.h>

/// @file features.h
/// @brief Header file for SIMD features and platform detection.

namespace argon {
enum class Platform {
  NEON,
  MVE,
  SIMDe,
};
}

#ifdef __ARM_NEON
namespace argon {
constexpr Platform platform = Platform::NEON;
}
#define ARGON_PLATFORM_NEON true
#define ARGON_HAS_FLOAT true

#if (__ARM_ARCH >= 8)

#if (__arm__)  // A32

#define ARGON_HAS_HALF_FLOAT true
#define ARGON_HAS_SINGLE_FLOAT true
#define ARGON_HAS_DOUBLE_FLOAT false

#elif (__aarch64__)  // A64

#define ARGON_HAS_HALF_FLOAT true
#define ARGON_HAS_SINGLE_FLOAT true
#define ARGON_HAS_DOUBLE_FLOAT true

#endif

#else

#define ARGON_HAS_HALF_FLOAT (__ARM_NEON_FP & 2)
#define ARGON_HAS_SINGLE_FLOAT (__ARM_NEON_FP & 4)
#define ARGON_HAS_DOUBLE_FLOAT (__ARM_NEON_FP & 8)

#endif

#elifdef __ARM_FEATURE_MVE
namespace argon {
constexpr Platform platform = Platform::MVE;
}
#define ARGON_PLATFORM_MVE true

#if (__ARM_FEATURE_MVE & 2)
#define ARGON_HAS_FLOAT true
#define ARGON_HAS_HALF_FLOAT true
#define ARGON_HAS_SINGLE_FLOAT true
#else
#define ARGON_HAS_FLOAT false
#define ARGON_HAS_HALF_FLOAT false
#define ARGON_HAS_SINGLE_FLOAT false
#endif

#else
namespace argon {
constexpr Platform platform = Platform::SIMDe;
}
#define ARGON_PLATFORM_SIMDE true
#define ARGON_HAS_FLOAT true
#define ARGON_HAS_HALF_FLOAT false
#define ARGON_HAS_SINGLE_FLOAT true
#define ARGON_HAS_DOUBLE_FLOAT false
#endif

/// True where vmaxnm/vminnm exist (simd::max_strict / min_strict): Helium with floating point, and Armv8 NEON.
#if (defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE & 2)) || (defined(__ARM_NEON) && __ARM_ARCH >= 8)
#define ARGON_HAS_MAXNM true
#else
#define ARGON_HAS_MAXNM false
#endif

/// True where float lanes have a fused multiply-add (one rounding): VFPv4 and Armv8 NEON, Helium with floating point,
/// and SIMDe on a host with FMA. Armv7 VFPv3 (Cortex-A9) has none. Argon::MultiplyAddFused exists exactly here.
#if (defined(__ARM_NEON) && defined(__ARM_FEATURE_FMA)) || (defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE & 2)) || \
    (defined(ARGON_PLATFORM_SIMDE) && defined(__FMA__))
#define ARGON_HAS_FUSED_MULTIPLY_ADD true
#else
#define ARGON_HAS_FUSED_MULTIPLY_ADD false
#endif

/// True where NEON has half-precision vector arithmetic (FEAT_FP16), so the f16 forms of vmaxnm/vminnm exist.
#if defined(__ARM_NEON) && defined(__ARM_FEATURE_FP16_VECTOR_ARITHMETIC)
#define ARGON_NEON_FP16_VECTOR true
#else
#define ARGON_NEON_FP16_VECTOR false
#endif

#ifndef ARGON_USE_COMPILER_EXTENSIONS
#if !defined(_MSC_VER) || defined(__clang__)
#define ARGON_USE_COMPILER_EXTENSIONS 1
#else
#define ARGON_USE_COMPILER_EXTENSIONS 0
#endif
#endif

/// True where GCC compiles AArch32 NEON code without -ffast-math: it then scalarises generic vector-extension
/// float arithmetic, comparisons and ?: to VFP (NEON flushes denormals, so it isn't IEEE), so Argon routes float
/// operations through NEON builtins and inline vcgt/vcge instead (argon/helpers/float_fixups.hpp).
#if defined(__arm__) && !defined(__aarch64__) && defined(__ARM_NEON) && defined(__GNUC__) && !defined(__clang__) && \
    !defined(__FAST_MATH__)
#define ARGON_GCC_AARCH32_FLOAT true
#else
#define ARGON_GCC_AARCH32_FLOAT false
#endif

/// Opens each body that does float arithmetic with vector operators: Clang fixes a float operation's semantics in the
/// function body that contains it, and inlining keeps them, so with this an includer's fast-math flags
/// (-funsafe-math-optimizations, -ffast-math) cannot fuse, reorder or take a reciprocal of Argon's float arithmetic:
/// a lane rounds as the same expression written in scalar code with IEEE semantics. Fusing is explicit
/// (MultiplyAddFused). Only Clang has the pragma, and only the operator paths (ARGON_USE_COMPILER_EXTENSIONS) are
/// Argon's own bodies; an intrinsic path compiles in arm_neon.h's.
#if defined(__clang__)
#define ARGON_STRICT_FLOAT _Pragma("clang fp contract(off) reassociate(off) reciprocal(off)")
#else
#define ARGON_STRICT_FLOAT
#endif

/// True where a float product needs a barrier to keep its own rounding. Clang's fast-math flags also let LLVM's code
/// generator fuse any multiply with the add that takes it, which ARGON_STRICT_FLOAT cannot turn off: it acts on the
/// IR. Only targets that generate a fused multiply-add from the two need it: AArch64, and x86 with FMA. (LLVM does not
/// for the vectors of AArch32, where the barrier would cost the unfused vmla.)
#if defined(__clang__) && (defined(__aarch64__) || defined(__FMA__))
#define ARGON_FENCE_FLOAT_PRODUCTS true
#else
#define ARGON_FENCE_FLOAT_PRODUCTS false
#endif

/// Set to 1 when the AES and PMULL crypto intrinsics are available.
/// Requires __ARM_FEATURE_CRYPTO (ARMv8 Cryptographic Extension).
#ifdef __ARM_FEATURE_CRYPTO
#define ARGON_HAS_CRYPTO true
#else
#define ARGON_HAS_CRYPTO false
#endif

/*
#define XSTR(x) STR(x)
#define STR(x) #x
#pragma message "DWORD: " XSTR(ARGON_HAS_DWORD)
#pragma message "SINGLE_FLOAT: " XSTR(ARGON_HAS_SINGLE_FLOAT)
#pragma message "HALF_FLOAT: " XSTR(ARGON_HAS_HALF_FLOAT)
#pragma message "DOUBLE_FLOAT: " XSTR(ARGON_HAS_DOUBLE_FLOAT)
#pragma message "__ARM_NEON: " XSTR(__ARM_NEON)
#pragma message "__ARM_NEON_FP: " XSTR(__ARM_NEON_FP)
#pragma message "__ARM_FP: " XSTR(__ARM_FP)
*/
