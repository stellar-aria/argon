// Multiplying by one lane of a vector must use the by-lane instructions on AArch32, for const and non-const vectors
// alike: read as a scalar, the lane goes through a core register (vmov r, d[k]), which stalls the A9 and A7 pipelines.
// Checked by check_neon_tail.sh.
#include "argon.hpp"

namespace {
template <typename V, typename LaneVector>
[[gnu::always_inline]] inline void multiply(V& out, const V& a, LaneVector& lanes) {
  out = a.Multiply(lanes.template GetLane<1>());
}
template <typename V, typename LaneVector>
[[gnu::always_inline]] inline void multiply_add(V& out, const V& a, const V& b, LaneVector& lanes) {
  out = a.MultiplyAdd(b, lanes.template GetLane<1>());
}
template <typename V, typename LaneVector>
[[gnu::always_inline]] inline void multiply_add_lane_first(V& out, const V& a, const V& b, LaneVector& lanes) {
  out = a.MultiplyAdd(lanes.template GetLane<1>(), b);
}
template <typename V, typename LaneVector>
[[gnu::always_inline]] inline void multiply_subtract(V& out, const V& a, const V& b, LaneVector& lanes) {
  out = a.MultiplySubtract(b, lanes.template GetLane<1>());
}
template <typename V, typename LaneVector>
[[gnu::always_inline]] inline void multiply_subtract_lane_first(V& out, const V& a, const V& b, LaneVector& lanes) {
  out = a.MultiplySubtract(lanes.template GetLane<1>(), b);
}
}  // namespace

#define PROBE(name, V)                                                                                               \
  extern "C" void lane_multiply_##name(V& out, const V& a, V l) { multiply(out, a, l); }                             \
  extern "C" void lane_multiply_const_##name(V& out, const V& a, const V l) { multiply(out, a, l); }                 \
  extern "C" void lane_multiply_add_##name(V& out, const V& a, const V& b, V l) { multiply_add(out, a, b, l); }      \
  extern "C" void lane_multiply_add_const_##name(V& out, const V& a, const V& b, const V l) {                        \
    multiply_add(out, a, b, l);                                                                                      \
  }                                                                                                                  \
  extern "C" void lane_multiply_add_first_const_##name(V& out, const V& a, const V& b, const V l) {                  \
    multiply_add_lane_first(out, a, b, l);                                                                           \
  }                                                                                                                  \
  extern "C" void lane_multiply_subtract_##name(V& out, const V& a, const V& b, V l) {                               \
    multiply_subtract(out, a, b, l);                                                                                 \
  }                                                                                                                  \
  extern "C" void lane_multiply_subtract_const_##name(V& out, const V& a, const V& b, const V l) {                   \
    multiply_subtract(out, a, b, l);                                                                                 \
  }                                                                                                                  \
  extern "C" void lane_multiply_subtract_first_const_##name(V& out, const V& a, const V& b, const V l) {             \
    multiply_subtract_lane_first(out, a, b, l);                                                                      \
  }

PROBE(f32x4, Argon<float>)
PROBE(f32x2, ArgonHalf<float>)
PROBE(s32x4, Argon<int32_t>)
PROBE(s32x2, ArgonHalf<int32_t>)
PROBE(u16x8, Argon<uint16_t>)
PROBE(u16x4, ArgonHalf<uint16_t>)

#if ARGON_HAS_FUSED_MULTIPLY_ADD
// AArch32 has no by-lane vfma: the lane is duplicated on NEON (vdup.32 q, d[k]) first.
#define FUSED_PROBE(name, V)                                                                                         \
  extern "C" void lane_fused_add_##name(V& out, const V& a, const V& b, V l) {                                       \
    out = a.MultiplyAddFused(b, l.GetLane<1>());                                                                     \
  }                                                                                                                  \
  extern "C" void lane_fused_add_const_##name(V& out, const V& a, const V& b, const V l) {                           \
    out = a.MultiplyAddFused(b, l.GetLane<1>());                                                                     \
  }                                                                                                                  \
  extern "C" void lane_fused_subtract_const_##name(V& out, const V& a, const V& b, const V l) {                      \
    out = a.MultiplySubtractFused(b, l.GetLane<1>());                                                                \
  }

FUSED_PROBE(f32x4, Argon<float>)
FUSED_PROBE(f32x2, ArgonHalf<float>)
#endif
