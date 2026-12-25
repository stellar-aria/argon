// Argon's float arithmetic keeps IEEE semantics under an includer's fast-math flags. That is promised on Clang only
// (ARGON_STRICT_FLOAT), so test/specs/CMakeLists.txt compiles this spec with -O2 -funsafe-math-optimizations there,
// under which Clang would otherwise fold (a + b) - b to a, take x / 3 as x * (1/3) and contract a + b * c into one
// rounding. GCC compiles it with -O2 -ffp-contract=off: the same results, without the flags it has no defence against.
// Each lane is compared bit for bit with the same expression in scalar code, every step of it rounded to memory.
#include "argon.hpp"
#include "cppspec.hpp"

#include <array>
#include <bit>
#include <cstdint>

// clang-format off

namespace {

/// v, rounded to float: no flag lets the compiler combine the operations on either side of a volatile access.
float rounded(float v) {
  volatile float r = v;
  return r;
}

float add_then_subtract(float a, float b) { return rounded(rounded(a + b) - b); }
float divide(float a, float b) { return rounded(rounded(a) / rounded(b)); }
float multiply_add(float a, float b, float c) { return rounded(a + rounded(b * c)); }
float multiply_subtract(float a, float b, float c) { return rounded(a - rounded(b * c)); }

constexpr std::array<float, 8> kA{1.f, 3.f, -7.25f, 0.1f, 1e-3f, 123.456f, -0.3f, 5.5e-5f};
constexpr std::array<float, 8> kB{1e8f, 1.5e7f, 3.f, 1e9f, 7.f, 3.f, 9e6f, 1.1f};
constexpr std::array<float, 8> kC{0.1f, 1.f / 3.f, 0.7f, 1.0000001f, 2.9f, 1e-4f, 3.3333333f, 0.123f};

/// The first or second half of an operand array, through volatile so that no operation on it folds at compile time.
template <class V>
V load(const std::array<float, 8>& values, std::size_t at) {
  std::array<float, V::lanes> lanes;
  for (std::size_t i = 0; i < V::lanes; ++i) lanes[i] = rounded(values[at + i]);
  return V::Load(lanes.data());
}

/// f(a, b, c) in a function of its own: a product that two expressions share is never fused, which would hide it.
template <class V>
[[gnu::noinline]] V alone(V a, V b, V c, auto f) { return f(a, b, c); }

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
  std::array<float, 8> sum{}, quotient{}, added{}, subtracted{};
  for (std::size_t i = 0; i < 8; ++i) {
    sum[i] = add_then_subtract(kA[i], kB[i]);
    quotient[i] = divide(kA[i], kC[i]);
    added[i] = multiply_add(kA[i], kB[i], kC[i]);
    subtracted[i] = multiply_subtract(kA[i], kB[i], kC[i]);
  }
  for (std::size_t at = 0; at + lanes <= 8; at += lanes) {
    const V a = load<V>(kA, at);
    const V b = load<V>(kB, at);
    const V c = load<V>(kC, at);
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.Add(b).Subtract(b); }), sum, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return (a + b) - b; }), sum, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.Divide(c); }), quotient, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a + b * c; }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return b.Multiply(c).Add(a); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a - b * c; }), subtracted, at)).to_be_true();
#ifndef ARGON_PLATFORM_MVE  // Helium's only float multiply-accumulate is fused
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.MultiplyAdd(b, c); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.MultiplySubtract(b, c); }), subtracted, at)).to_be_true();
#endif
  }
#ifndef ARGON_PLATFORM_MVE
  // By a scalar and by a lane: b's lanes by the first of c.
  for (std::size_t i = 0; i < 8; ++i) {
    added[i] = multiply_add(kA[i], kB[i], kC[0]);
    subtracted[i] = multiply_subtract(kA[i], kB[i], kC[0]);
  }
  const V c = load<V>(kC, 0);
  const float scalar = rounded(kC[0]);
  for (std::size_t at = 0; at + lanes <= 8; at += lanes) {
    const V a = load<V>(kA, at);
    const V b = load<V>(kB, at);
    expect(same_bits(alone(a, b, c, [scalar](V a, V b, V c) { return b.Multiply(scalar).Add(a); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [scalar](V a, V b, V c) { return a.MultiplyAdd(b, scalar); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [scalar](V a, V b, V c) { return a.MultiplySubtract(b, scalar); }), subtracted, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return b.Multiply(c.template GetLane<0>()).Add(a); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.MultiplyAdd(b, c.template GetLane<0>()); }), added, at)).to_be_true();
    expect(same_bits(alone(a, b, c, [](V a, V b, V c) { return a.MultiplySubtract(b, c.template GetLane<0>()); }), subtracted, at)).to_be_true();
  }
#endif
}

}  // namespace

auto describe_strict_float = describe("float arithmetic under -funsafe-math-optimizations", ${
  it("keeps IEEE order, division and two roundings on full vectors", _{ check_all<Argon<float>>(self); });
});

#ifndef ARGON_PLATFORM_MVE  // MVE has no 64-bit vectors
auto describe_strict_float_half = describe("half-vector float arithmetic under -funsafe-math-optimizations", ${
  it("keeps IEEE order, division and two roundings", _{ check_all<ArgonHalf<float>>(self); });
});
CPPSPEC_MAIN(describe_strict_float, describe_strict_float_half);
#else
CPPSPEC_MAIN(describe_strict_float);
#endif
