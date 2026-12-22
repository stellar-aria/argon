// A second module over `argon`: its templates instantiate Argon's lane moves (vext, vdup_lane) in the importer, the
// path on which SIMDe's statement-expression macros crash clang (ARGON_SIMDE_FUNCTION).
module;
#include <cstddef>

export module argon_module_lanes;

import argon;

export namespace argon_module_lanes {
/// @brief @p a's lanes moved up by @p K, the lowest K lanes zero.
template <int K>
Argon<float> shift_up(Argon<float> a) {
  return Argon<float>{0.f}.Extract<4 - K>(a);
}
/// @brief Every lane of @p a set to its lane @p L.
template <std::size_t L>
Argon<float> broadcast(Argon<float> a) {
  return Argon<float>{a.GetLane<L>()};
}
/// @brief Every lane of the half vector @p a set to its lane @p L (vdup_lane_f32).
template <std::size_t L>
ArgonHalf<float> broadcast_half(ArgonHalf<float> a) {
  return ArgonHalf<float>{a.GetLane<L>()};
}
}  // namespace argon_module_lanes
