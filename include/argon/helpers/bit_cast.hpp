#pragma once
#include <type_traits>

/// @file bit_cast.hpp
/// An always-inline std::bit_cast.

namespace argon::helpers {

/// @brief std::bit_cast, always inlined: libstdc++'s std::bit_cast is not marked always-inline, so under
/// -fno-inline-functions every use is an out-of-line call.
template <class To, class From>
  requires(sizeof(To) == sizeof(From) && std::is_trivially_copyable_v<To> && std::is_trivially_copyable_v<From>)
[[gnu::always_inline]] constexpr To bit_cast(const From& from) noexcept {
  return __builtin_bit_cast(To, from);
}

}  // namespace argon::helpers
