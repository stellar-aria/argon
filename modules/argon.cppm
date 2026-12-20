// The named module `argon`: Argon's API for a C++ module importer.
//
// Argon's headers stay in the global module fragment, so `#include <argon.hpp>` and `import argon;` name the same
// entities. The module exports, by using-declaration, the argon:: API, the neon:: intrinsic wrappers, the scalar-first
// operators, Argon/ArgonHalf and the NEON vector types. It does not export the intrinsics themselves (vaddq_s32, ...):
// <arm_neon.h> and SIMDe declare them static, so a module may not export them, and an importer calls them through the
// neon:: wrappers. Argon's macros (ARGON_HAS_*, ARGON_PLATFORM_*) do not cross the module boundary either.
//
// An importer gets the NEON backend this module was built with: build it with the importer's target flags, and on a host
// without NEON with SIMDe's include path (the same setup as for <argon.hpp>).
module;
#include <argon.hpp>
#include <argon/helpers/size.hpp>
#include <argon/vectorize/first_n.hpp>
#include <argon/vectorize/for_each.hpp>

#ifdef ARGON_PLATFORM_MVE
#error "the argon module exports the NEON wrappers (neon::); MVE has none"
#endif

export module argon;

export namespace argon {
using argon::Bool;
using argon::Bool_t;
using argon::CondMonad;
using argon::ConstLane;
using argon::DotForm;
using argon::Lane;
using argon::Platform;
using argon::Predicate;
using argon::Vector;
using argon::VectorFor_t;
using argon::arithmetic;
using argon::bit_cast;
using argon::combine;
using argon::if_;
using argon::is_half_float_v;
using argon::is_one_of;
using argon::lane_floating_point;
using argon::lane_scalar;
using argon::load;
using argon::load_half;
using argon::reinterpret;
using argon::store;
using argon::store_interleaved;
using argon::store_lane_interleaved;
using argon::ternary;
using argon::to_array;
using argon::transpose;
using argon::unzip;
using argon::widenable_from;
using argon::zip;
}  // namespace argon

export namespace argon::helpers {
using argon::helpers::ArgonFor;
using argon::helpers::ArgonFor_t;
using argon::helpers::LaneFor_t;
using argon::helpers::NextLarger;
using argon::helpers::NextLarger_t;
using argon::helpers::NextSmaller;
using argon::helpers::NextSmaller_t;
using argon::helpers::bit_cast;
using argon::helpers::convert_n_to_int32;
using argon::helpers::convert_n_to_uint32;
using argon::helpers::convert_to_int32;
using argon::helpers::convert_to_uint32;
using argon::helpers::has_larger;
using argon::helpers::has_larger_v;
using argon::helpers::has_smaller;
using argon::helpers::has_smaller_v;
using argon::helpers::saturate_to_uint32;
using argon::helpers::vectorizeable_size;
using argon::helpers::vectorized_size;
}  // namespace argon::helpers

export namespace argon::utility {
using argon::utility::constexpr_for;
}  // namespace argon::utility

export namespace argon::vectorize {
using argon::vectorize::InterleavedStep;
using argon::vectorize::Step;
using argon::vectorize::for_each;
using argon::vectorize::for_each_interleaved;
}  // namespace argon::vectorize

export namespace argon::vectorize::detail {
using argon::vectorize::detail::half_multi_type;
using argon::vectorize::detail::load_first_n;
using argon::vectorize::detail::load_first_n_interleaved;
using argon::vectorize::detail::load_first_n_widen;
using argon::vectorize::detail::load_frames;
using argon::vectorize::detail::load_lanes;
using argon::vectorize::detail::opaque_address;
using argon::vectorize::detail::store_first_n;
using argon::vectorize::detail::store_first_n_interleaved;
using argon::vectorize::detail::store_first_n_narrow;
using argon::vectorize::detail::store_frames;
using argon::vectorize::detail::store_lanes;
}  // namespace argon::vectorize::detail

export namespace neon {
using neon::MultiVector;
using neon::MultiVector_t;
using neon::Scalar;
using neon::Scalar_t;
using neon::Vec128;
using neon::Vec128_t;
using neon::Vec64;
using neon::Vec64_t;
using neon::Vector;
using neon::Vector_t;
using neon::abs;
using neon::abs_saturate;
using neon::absolute_greater_than;
using neon::absolute_greater_than_or_equal;
using neon::absolute_less_than;
using neon::absolute_less_than_or_equal;
using neon::absolute_saturate;
using neon::add;
using neon::add_halve;
using neon::add_halve_round;
using neon::add_long;
using neon::add_narrow;
using neon::add_round_narrow;
using neon::add_saturate;
using neon::bitwise_and;
using neon::bitwise_clear;
using neon::bitwise_not;
using neon::bitwise_or;
using neon::bitwise_or_not;
using neon::bitwise_select;
using neon::bitwise_xor;
using neon::combine;
using neon::compare_test_nonzero;
using neon::convert;
using neon::convert_n;
using neon::convert_n_signed;
using neon::convert_n_unsigned;
using neon::count_active_bits;
using neon::count_leading_sign_bits;
using neon::count_leading_zero_bits;
using neon::create;
using neon::duplicate;
using neon::duplicate_lane;
using neon::duplicate_lane_quad;
using neon::equal;
using neon::extract;
using neon::get_high;
using neon::get_lane;
using neon::get_low;
using neon::greater_than;
using neon::greater_than_or_equal;
using neon::is_doubleword;
using neon::is_doubleword_v;
using neon::is_quadword;
using neon::is_quadword_v;
using neon::is_vector_type;
using neon::less_than;
using neon::less_than_or_equal;
using neon::load1;
using neon::load1_duplicate;
using neon::load1_lane;
using neon::load1_lane_quad;
using neon::load1_x2;
using neon::load1_x3;
using neon::load1_x4;
using neon::load2;
using neon::load2_duplicate;
using neon::load2_lane;
using neon::load2_lane_quad;
using neon::load3;
using neon::load3_duplicate;
using neon::load3_lane;
using neon::load3_lane_quad;
using neon::load4;
using neon::load4_duplicate;
using neon::load4_lane;
using neon::load4_lane_quad;
using neon::make_signed;
using neon::make_signed_t;
using neon::make_unsigned;
using neon::make_unsigned_t;
using neon::max;
using neon::min;
using neon::move_long;
using neon::move_narrow;
using neon::move_saturate_narrow;
using neon::move_unsigned_saturate_narrow;
using neon::multiply;
using neon::multiply_add;
using neon::multiply_add_lane;
using neon::multiply_add_long;
using neon::multiply_add_long_lane;
using neon::multiply_double_add_saturate_long;
using neon::multiply_double_add_saturate_long_lane;
using neon::multiply_double_round_saturate_high;
using neon::multiply_double_round_saturate_high_lane;
using neon::multiply_double_saturate_high;
using neon::multiply_double_saturate_high_lane;
using neon::multiply_double_saturate_long;
using neon::multiply_double_saturate_long_lane;
using neon::multiply_double_subtract_saturate_long;
using neon::multiply_double_subtract_saturate_long_lane;
using neon::multiply_lane;
using neon::multiply_long;
using neon::multiply_long_lane;
using neon::multiply_subtract;
using neon::multiply_subtract_lane;
using neon::multiply_subtract_long;
using neon::multiply_subtract_long_lane;
using neon::negate;
using neon::negate_saturate;
using neon::pairwise_add;
using neon::pairwise_add_accumulate_long;
using neon::pairwise_add_long;
using neon::pairwise_max;
using neon::pairwise_min;
using neon::reciprocal_estimate;
using neon::reciprocal_sqrt_estimate;
using neon::reciprocal_sqrt_step;
using neon::reciprocal_step;
using neon::reinterpret;
using neon::reverse_16bit;
using neon::reverse_32bit;
using neon::reverse_64bit;
using neon::set_lane;
using neon::shift_left;
using neon::shift_left_insert;
using neon::shift_left_long;
using neon::shift_left_round;
using neon::shift_left_round_saturate;
using neon::shift_left_saturate;
using neon::shift_left_unsigned_saturate;
using neon::shift_right;
using neon::shift_right_accumulate;
using neon::shift_right_accumulate_round;
using neon::shift_right_insert;
using neon::shift_right_narrow;
using neon::shift_right_round;
using neon::shift_right_round_narrow;
using neon::shift_right_round_saturate_narrow;
using neon::shift_right_round_saturate_narrow_unsigned;
using neon::shift_right_saturate_narrow;
using neon::shift_right_saturate_narrow_unsigned;
using neon::store1;
using neon::store1_lane;
using neon::store1_x2;
using neon::store1_x3;
using neon::store1_x4;
using neon::store2;
using neon::store2_lane;
using neon::store3;
using neon::store3_lane;
using neon::store4;
using neon::store4_lane;
using neon::subtract;
using neon::subtract_absolute;
using neon::subtract_absolute_add;
using neon::subtract_absolute_long;
using neon::subtract_halve;
using neon::subtract_long;
using neon::subtract_narrow;
using neon::subtract_round_narrow;
using neon::subtract_saturate;
using neon::table_extension1;
using neon::table_extension2;
using neon::table_extension3;
using neon::table_extension4;
using neon::table_lookup1;
using neon::table_lookup2;
using neon::table_lookup3;
using neon::table_lookup4;
using neon::transpose;
using neon::unzip;
using neon::zip;
}  // namespace neon

// Scalar-first arithmetic (2.f * v): Argon declares these in the global namespace.
export {
using ::operator+;
using ::operator-;
using ::operator*;
using ::operator/;
}

export {
using ::Argon;
using ::ArgonHalf;
using ::float16_t;
using ::float16x4_t;
using ::float16x4x2_t;
using ::float16x4x3_t;
using ::float16x4x4_t;
using ::float16x8_t;
using ::float16x8x2_t;
using ::float16x8x3_t;
using ::float16x8x4_t;
using ::float32_t;
using ::float32x2_t;
using ::float32x2x2_t;
using ::float32x2x3_t;
using ::float32x2x4_t;
using ::float32x4_t;
using ::float32x4x2_t;
using ::float32x4x3_t;
using ::float32x4x4_t;
using ::int16x4_t;
using ::int16x4x2_t;
using ::int16x4x3_t;
using ::int16x4x4_t;
using ::int16x8_t;
using ::int16x8x2_t;
using ::int16x8x3_t;
using ::int16x8x4_t;
using ::int32x2_t;
using ::int32x2x2_t;
using ::int32x2x3_t;
using ::int32x2x4_t;
using ::int32x4_t;
using ::int32x4x2_t;
using ::int32x4x3_t;
using ::int32x4x4_t;
using ::int64x1_t;
using ::int64x1x2_t;
using ::int64x1x3_t;
using ::int64x1x4_t;
using ::int64x2_t;
using ::int64x2x2_t;
using ::int64x2x3_t;
using ::int64x2x4_t;
using ::int8x16_t;
using ::int8x16x2_t;
using ::int8x16x3_t;
using ::int8x16x4_t;
using ::int8x8_t;
using ::int8x8x2_t;
using ::int8x8x3_t;
using ::int8x8x4_t;
using ::poly16_t;
using ::poly16x4_t;
using ::poly16x4x2_t;
using ::poly16x4x3_t;
using ::poly16x4x4_t;
using ::poly16x8_t;
using ::poly16x8x2_t;
using ::poly16x8x3_t;
using ::poly16x8x4_t;
using ::poly64x1_t;
using ::poly64x1x2_t;
using ::poly64x1x3_t;
using ::poly64x1x4_t;
using ::poly64x2_t;
using ::poly64x2x2_t;
using ::poly64x2x3_t;
using ::poly64x2x4_t;
using ::poly8_t;
using ::poly8x16_t;
using ::poly8x16x2_t;
using ::poly8x16x3_t;
using ::poly8x16x4_t;
using ::poly8x8_t;
using ::poly8x8x2_t;
using ::poly8x8x3_t;
using ::poly8x8x4_t;
using ::uint16x4_t;
using ::uint16x4x2_t;
using ::uint16x4x3_t;
using ::uint16x4x4_t;
using ::uint16x8_t;
using ::uint16x8x2_t;
using ::uint16x8x3_t;
using ::uint16x8x4_t;
using ::uint32x2_t;
using ::uint32x2x2_t;
using ::uint32x2x3_t;
using ::uint32x2x4_t;
using ::uint32x4_t;
using ::uint32x4x2_t;
using ::uint32x4x3_t;
using ::uint32x4x4_t;
using ::uint64x1_t;
using ::uint64x1x2_t;
using ::uint64x1x3_t;
using ::uint64x1x4_t;
using ::uint64x2_t;
using ::uint64x2x2_t;
using ::uint64x2x3_t;
using ::uint64x2x4_t;
using ::uint8x16_t;
using ::uint8x16x2_t;
using ::uint8x16x3_t;
using ::uint8x16x4_t;
using ::uint8x8_t;
using ::uint8x8x2_t;
using ::uint8x8x3_t;
using ::uint8x8x4_t;
}

// 32-bit NEON has no float64 vectors.
#ifndef __arm__
export {
using ::float64_t;
using ::float64x1_t;
using ::float64x1x2_t;
using ::float64x1x3_t;
using ::float64x1x4_t;
using ::float64x2_t;
using ::float64x2x2_t;
using ::float64x2x3_t;
using ::float64x2x4_t;
}
#endif
