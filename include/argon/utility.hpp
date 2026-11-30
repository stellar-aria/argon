#pragma once

/// @brief Marks a lambda's call operator always-inline. [[gnu::always_inline]] written after a lambda's parameters
/// appertains to its type, not its call operator, so the GNU attribute form is needed; MSVC has no equivalent.
#if defined(__GNUC__) || defined(__clang__)
#define ARGON_LAMBDA_INLINE __attribute__((always_inline))
#else
#define ARGON_LAMBDA_INLINE
#endif

namespace argon::utility {
/// @brief A constexpr function template for compile-time iteration. Used to unroll loops at compile time.
/// @tparam Start The starting value of the iteration.
/// @tparam End The ending value of the iteration.
/// @tparam Increment The increment value for each iteration step.
/// @tparam FunctionType The callable type to be invoked during each iteration step.
/// @param f The callable object to be invoked with the current iteration value.
/// @note Always inline, as is every lambda Argon passes it (ARGON_LAMBDA_INLINE): under -fno-inline-functions either
/// would otherwise be an out-of-line call per lane.
template <auto Start, auto End, auto Increment, class FunctionType>
[[gnu::always_inline]] constexpr void constexpr_for(FunctionType&& f) {
  if constexpr (Start < End) {
    f.template operator()<Start>();
    constexpr_for<Start + Increment, End, Increment>(f);
  }
}
}  // namespace argon::utility
