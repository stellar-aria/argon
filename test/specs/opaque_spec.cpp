// Opaque(): the vector as it is, hidden from the optimiser. What it changes is only what the compiler may fuse across
// it, so a spec can pin only that every lane comes back as it went in.
#include "argon.hpp"
#include "cppspec.hpp"

#include <array>
#include <cstdint>

// clang-format off

namespace {

template <class V>
[[gnu::noinline]] V load(const typename V::scalar_type* p) { return V::Load(p); }

template <class V>
bool same_lanes(const auto& values) {
  const V v = load<V>(values.data());
  const auto got = v.Opaque().to_array();
  for (std::size_t l = 0; l < got.size(); ++l) {
    if (got[l] != values[l]) {
      return false;
    }
  }
  return true;
}

constexpr std::array<int16_t, 8> kHalves{-32768, -1, 0, 1, 2, 300, 32767, -4096};
constexpr std::array<uint32_t, 4> kWords{0u, 1u, 0x8000'0000u, 0xFFFF'FFFFu};
constexpr std::array<float, 4> kFloats{-0.0f, 1.5f, -3.25e-7f, 1e30f};
constexpr std::array<uint8_t, 8> kBytes{0, 1, 2, 127, 128, 200, 254, 255};

}  // namespace

auto describe_opaque = describe("Opaque", ${
  it("returns every lane of a full vector unchanged", _{
    expect(same_lanes<Argon<int16_t>>(kHalves)).to_be_true();
    expect(same_lanes<Argon<uint32_t>>(kWords)).to_be_true();
    expect(same_lanes<Argon<float>>(kFloats)).to_be_true();
  });
  it("returns every lane of a half vector unchanged", _{
    expect(same_lanes<ArgonHalf<uint8_t>>(kBytes)).to_be_true();
  });
});

CPPSPEC_MAIN(describe_opaque);
