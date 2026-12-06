// Argon's float arithmetic keeps IEEE semantics under an includer's fast-math flags: this spec is compiled with
// -O2 -funsafe-math-optimizations (test/specs/CMakeLists.txt), under which Clang would otherwise fold (a + b) - b to
// a, take x / 3 as x * (1/3) and contract a + b * c into one rounding. Each lane is compared bit for bit with the
// same expression in a scalar function that opens with the strict pragma itself.
#include "argon.hpp"
#include "cppspec.hpp"

#include <array>
#include <bit>
#include <cstdint>

// clang-format off

namespace {

#if defined(__clang__)
#define STRICT_REFERENCE _Pragma("clang fp contract(off) reassociate(off) reciprocal(off)")
#else
#define STRICT_REFERENCE
#endif

[[gnu::noinline]] float add_then_subtract(float a, float b) { STRICT_REFERENCE return (a + b) - b; }
[[gnu::noinline]] float divide(float a, float b) { STRICT_REFERENCE return a / b; }
[[gnu::noinline]] float multiply_add(float a, float b, float c) { STRICT_REFERENCE float p = b * c; return a + p; }
[[gnu::noinline]] float multiply_subtract(float a, float b, float c) { STRICT_REFERENCE float p = b * c; return a - p; }

constexpr std::array<float, 8> kA{1.f, 3.f, -7.25f, 0.1f, 1e-3f, 123.456f, -0.3f, 5.5e-5f};
constexpr std::array<float, 8> kB{1e8f, 1.5e7f, 3.f, 1e9f, 7.f, 3.f, 9e6f, 1.1f};
constexpr std::array<float, 8> kC{0.1f, 1.f / 3.f, 0.7f, 1.0000001f, 2.9f, 1e-4f, 3.3333333f, 0.123f};

template <class V>
[[gnu::noinline]] V load(const float* p) { return V::Load(p); }

template <class V>
bool same_bits(V v, const std::array<float, 8>& expected, std::size_t at) {
  const auto got = v.to_array();
  for (std::size_t l = 0; l < got.size(); ++l) {
    if (std::bit_cast<uint32_t>(got[l]) != std::bit_cast<uint32_t>(expected[at + l])) {
      return false;
    }
  }
  return true;
}

template <class V>
void check_all(auto&& self) {
  constexpr std::size_t lanes = V::lanes;
  std::array<float, 8> sum{}, quotient{}, fused{}, subtracted{};
  for (std::size_t i = 0; i < 8; ++i) {
    sum[i] = add_then_subtract(kA[i], kB[i]);
    quotient[i] = divide(kA[i], kC[i]);
    fused[i] = multiply_add(kA[i], kB[i], kC[i]);
    subtracted[i] = multiply_subtract(kA[i], kB[i], kC[i]);
  }
  for (std::size_t at = 0; at + lanes <= 8; at += lanes) {
    const V a = load<V>(kA.data() + at);
    const V b = load<V>(kB.data() + at);
    const V c = load<V>(kC.data() + at);
    expect(same_bits(a.Add(b).Subtract(b), sum, at)).to_be_true();
    expect(same_bits((a + b) - b, sum, at)).to_be_true();
    expect(same_bits(a.Divide(c), quotient, at)).to_be_true();
    expect(same_bits(a.MultiplyAdd(b, c), fused, at)).to_be_true();
    expect(same_bits(a.MultiplySubtract(b, c), subtracted, at)).to_be_true();
  }
}

}  // namespace

auto describe_strict_float = describe("float arithmetic under -funsafe-math-optimizations", ${
  it("keeps IEEE order, division and two roundings on full vectors", _{ check_all<Argon<float>>(self); });
  it("keeps IEEE order, division and two roundings on half vectors", _{ check_all<ArgonHalf<float>>(self); });
});

CPPSPEC_MAIN(describe_strict_float);
