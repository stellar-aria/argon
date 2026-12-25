#include "argon.hpp"
#include "cppspec.hpp"
#include "helpers/type_matrix.hpp"

// clang-format off

// ── GetLane / SetLane ──────────────────────────────────────────────────────

auto describe_get_lane = describe("GetLane", ${
  it("retrieves each lane of an int32 vector by compile-time index", _{
    std::array<int32_t, 4> data = {10, 20, 30, 40};
    auto v = Argon<int32_t>::Load(data.data());
    expect((int32_t)v.template GetLane<0>()).to_equal(10);
    expect((int32_t)v.template GetLane<1>()).to_equal(20);
    expect((int32_t)v.template GetLane<2>()).to_equal(30);
    expect((int32_t)v.template GetLane<3>()).to_equal(40);
  });

  it("retrieves each lane of a uint8 vector by runtime index", _{
    std::array<uint8_t, 16> data;
    std::iota(data.begin(), data.end(), uint8_t{0});
    auto v = Argon<uint8_t>::Load(data.data());
    for (int i = 0; i < 16; ++i)
      expect((int)(uint8_t)v.GetLane(i)).to_equal(i);
  });

  it("reads each lane of a const vector by runtime and by compile-time index", _{
    std::array<float, 4> data = {1.5f, -2.0f, 3.25f, 4.0f};
    const auto v = Argon<float>::Load(data.data());
    for (size_t i = 0; i < 4; ++i)
      expect((float)v[i]).to_equal(data[i]);
    expect((float)v.GetLane(2)).to_equal(3.25f);
    expect((float)v.template GetLane<1>()).to_equal(-2.0f);
  });
});

auto describe_set_lane = describe("SetLane", ${
  it("sets a specific int32 lane without affecting others", _{
    auto v = Argon<int32_t>::FromScalar(0);
    auto modified = v.template GetLane<2>().Set(99);
    auto arr = modified.to_array();
    expect(arr[0]).to_equal(0);
    expect(arr[1]).to_equal(0);
    expect(arr[2]).to_equal(99);
    expect(arr[3]).to_equal(0);
  });
});

// ── Lane::Load — regression for in-place mutation ──────────────────────────
// The lane accessors (both compile-time GetLane<N>() and runtime operator[])
// MUTATE the vector they are bound to, so callers may discard the returned
// vector — exactly as `operator=` does. A regression here (Load returning the
// updated vector but not writing it back to vec_) silently produced zeroed
// wavetable reads on the SIMDe backend — `readValue[i].Load(addr)` in a
// per-lane gather left the vector at 0 — while passing on native NEON, which
// silenced the DelugeFirmware oscillators. These pin the mutation contract.
auto describe_lane_load = describe("Lane::Load", ${
  it("compile-time GetLane<N>().Load() mutates the vector in place (return discarded)", _{
    std::array<int32_t, 4> data = {10, 20, 30, 40};
    int32_t src = 222;
    auto v = Argon<int32_t>::Load(data.data());
    v.template GetLane<1>().Load(&src);
    expect(v.to_array()).to_equal(std::array<int32_t, 4>{10, 222, 30, 40});
  });

  it("GetLane<N>().Load() also returns the updated vector", _{
    std::array<int32_t, 4> data = {10, 20, 30, 40};
    int32_t src = 222;
    auto v = Argon<int32_t>::Load(data.data());
    auto r = v.template GetLane<1>().Load(&src);
    expect(r.to_array()).to_equal(std::array<int32_t, 4>{10, 222, 30, 40});
  });

  it("runtime operator[].Load() loads every lane in place (wavetable-gather pattern)", _{
    std::array<int32_t, 4> data = {0, 0, 0, 0};
    std::array<int32_t, 4> src = {111, 222, 333, 444};
    auto v = Argon<int32_t>::Load(data.data());
    for (int i = 0; i < 4; ++i)
      v[i].Load(&src[i]);
    expect(v.to_array()).to_equal(std::array<int32_t, 4>{111, 222, 333, 444});
  });

  it("loads into a uint32 quadword (oscillator readValue type)", _{
    std::array<uint32_t, 4> data = {0, 0, 0, 0};
    std::array<uint32_t, 4> src = {0xAAAA0001u, 0xBBBB0002u, 0xCCCC0003u, 0xDDDD0004u};
    auto v = Argon<uint32_t>::Load(data.data());
    for (int i = 0; i < 4; ++i)
      v[i].Load(&src[i]);
    expect(v.to_array()).to_equal(src);
  });

#ifndef ARGON_PLATFORM_MVE  // MVE has no 64-bit vectors
  it("loads into a uint16 half-vector (oscillator strength type)", _{
    std::array<uint16_t, 4> data = {0, 0, 0, 0};
    std::array<uint16_t, 4> src = {11, 22, 33, 44};
    auto v = ArgonHalf<uint16_t>::Load(data.data());
    for (int i = 0; i < 4; ++i)
      v[i].Load(&src[i]);
    expect(v.to_array()).to_equal(src);
  });
#endif
});

// ── Lane mutation — operator= / Set write in place ─────────────────────────
auto describe_lane_mutation = describe("Lane mutation", ${
  it("operator[] = scalar mutates the vector in place (return discarded)", _{
    auto v = Argon<int32_t>::FromScalar(0);
    v[2] = 99;
    expect(v.to_array()).to_equal(std::array<int32_t, 4>{0, 0, 99, 0});
  });

  it("compile-time GetLane<N>() = scalar mutates the vector in place", _{
    auto v = Argon<int32_t>::FromScalar(0);
    v.template GetLane<3>() = 7;
    expect(v.to_array()).to_equal(std::array<int32_t, 4>{0, 0, 0, 7});
  });

#ifndef ARGON_PLATFORM_MVE  // MVE has no 64-bit vectors
  it("half-vector lane assignment mutates in place", _{
    auto v = ArgonHalf<uint16_t>::FromScalar(0);
    for (uint16_t i = 0; i < 4; ++i)
      v[i] = static_cast<uint16_t>(i * 10 + 1);
    expect(v.to_array()).to_equal(std::array<uint16_t, 4>{1, 11, 21, 31});
  });
#endif
});

// ── ArgonHalf<float> — SIMDe MMX-ABI regression ────────────────────────────
// float32x2 (the 64-bit half-width float vector) is backed by a GCC
// vector_size(8) type; under the i386 SysV ABI those are passed/returned in
// MMX registers. When argon's SIMDe wrappers were *non-inlined* (the `nce`/
// `ace` macros expanded to nothing on the SIMDe backend), a float32x2 crossing
// one of those call boundaries got corrupted once mixed with x87/SSE scalar
// float math — the scalar landed in lane 1 with lane 0 left as garbage/NaN.
// So `ArgonHalf<float> x = 16.0f` came back [NaN, 16] on the SIMDe host while
// passing on native NEON, which NaN'd the Mutable reverb's cosine-oscillator
// LFO and railed DelugeFirmware's host-sim audio output. The fix keeps the
// wrappers always-inlined under SIMDe so no half-vector crosses a real call in
// an MMX register; these pin the broadcast / lane-access contract. (The other
// widths are 128-bit or already covered; float32x2 was the uncovered gap.)
#ifndef ARGON_PLATFORM_MVE  // ArgonHalf / NEON long-narrow forms; MVE has no 64-bit vectors
auto describe_half_float_simde = describe("ArgonHalf<float> broadcast + lane access", ${
  it("FromScalar broadcasts the value across both lanes", _{
    auto v = ArgonHalf<float>::FromScalar(16.0f);
    expect(v.to_array()).to_equal(std::array<float, 2>{16.0f, 16.0f});
  });

  it("scalar-constructor broadcast fills both lanes", _{
    ArgonHalf<float> v = 16.0f;
    expect(v.to_array()).to_equal(std::array<float, 2>{16.0f, 16.0f});
  });

  it("reads each lane by compile-time index", _{
    std::array<float, 2> data = {3.0f, 7.0f};
    auto v = ArgonHalf<float>::Load(data.data());
    expect((float)v.template GetLane<0>()).to_equal(3.0f);
    expect((float)v.template GetLane<1>()).to_equal(7.0f);
  });

  it("reads each lane by runtime index", _{
    std::array<float, 2> data = {3.0f, 7.0f};
    auto v = ArgonHalf<float>::Load(data.data());
    for (int i = 0; i < 2; ++i)
      expect((float)v[i]).to_equal(data[i]);
  });

  it("survives a broadcast -> multiply -> lane-read round trip (cosine-LFO pattern)", _{
    // mirrors DualCosineOscillator::InitApproximate: a broadcast sign times the
    // loaded frequencies, then the product is read back lane by lane.
    ArgonHalf<float> sign = 16.0f;
    std::array<float, 2> freqs = {0.25f, 0.5f};
    auto prod = sign * ArgonHalf<float>::Load(freqs.data());
    expect((float)prod[0]).to_equal(4.0f);
    expect((float)prod[1]).to_equal(8.0f);
  });
});
#endif

// ── DuplicateLane ──────────────────────────────────────────────────────────

auto describe_duplicate_lane = describe("DuplicateLane", ${
  it("broadcasts lane 2 of int32 across all lanes", _{
    std::array<int32_t, 4> data = {1, 2, 7, 4};
    auto v = Argon<int32_t>::Load(data.data());
    auto dup = Argon<int32_t>::FromLane(v.template GetLane<2>());
    auto arr = dup.to_array();
    for (auto x : arr)
      expect(x).to_equal(7);
  });

  it("broadcasts lane 0 of float across all lanes", _{
    std::array<float, 4> data = {3.14f, 1.0f, 2.0f, 5.0f};
    auto v = Argon<float>::Load(data.data());
    auto dup = Argon<float>::FromLane(v.template GetLane<0>());
    auto arr = dup.to_array();
    for (auto x : arr)
      expect(x).to_equal(3.14f);
  });
});

// ── Extract ────────────────────────────────────────────────────────────────

auto describe_extract = describe("Extract", ${
  it("extracts int32 with offset 1: result is a[1..3] ++ b[0]", _{
    std::array<int32_t, 4> a_arr = {1, 2, 3, 4};
    std::array<int32_t, 4> b_arr = {10, 20, 30, 40};
    auto a = Argon<int32_t>::Load(a_arr.data());
    auto b = Argon<int32_t>::Load(b_arr.data());
    // vextq_s32(a, b, 1) = {a[1], a[2], a[3], b[0]} = {2, 3, 4, 10}
    auto result = a.template Extract<1>(b).to_array();
    expect(result).to_equal(std::array<int32_t, 4>{2, 3, 4, 10});
  });
});

// ── Reverse ────────────────────────────────────────────────────────────────

auto describe_reverse = describe("Reverse64bit", ${
  it("reverses int32 elements within each 64-bit word", _{
    std::array<int32_t, 4> data = {1, 2, 3, 4};
    auto v = Argon<int32_t>::Load(data.data());
    // Reverse64bit: reverses within each 64-bit chunk
    // [1,2] → [2,1], [3,4] → [4,3]
    auto result = v.Reverse64bit().to_array();
    expect(result).to_equal(std::array<int32_t, 4>{2, 1, 4, 3});
  });
});

// ── Zip / Unzip ────────────────────────────────────────────────────────────

auto describe_zip = describe("ZipWith", ${
  it("zips two int16 vectors into low and high interleaved parts", _{
    std::array<int16_t, 8> a_arr = {1, 2, 3, 4, 5, 6, 7, 8};
    std::array<int16_t, 8> b_arr = {10, 20, 30, 40, 50, 60, 70, 80};
    auto a = Argon<int16_t>::Load(a_arr.data());
    auto b = Argon<int16_t>::Load(b_arr.data());
    auto [lo, hi] = a.ZipWith(b);
    // lo: {1,10, 2,20, 3,30, 4,40}  hi: {5,50, 6,60, 7,70, 8,80}
    auto lo_arr = lo.to_array();
    auto hi_arr = hi.to_array();
    expect(lo_arr[0]).to_equal(int16_t{1});
    expect(lo_arr[1]).to_equal(int16_t{10});
    expect(hi_arr[0]).to_equal(int16_t{5});
    expect(hi_arr[1]).to_equal(int16_t{50});
  });
});

auto describe_unzip = describe("UnzipWith", ${
  it("UnzipWith is the inverse of ZipWith for int16", _{
    std::array<int16_t, 8> a_arr = {1, 2, 3, 4, 5, 6, 7, 8};
    std::array<int16_t, 8> b_arr = {10, 20, 30, 40, 50, 60, 70, 80};
    auto a = Argon<int16_t>::Load(a_arr.data());
    auto b = Argon<int16_t>::Load(b_arr.data());
    auto [lo, hi] = a.ZipWith(b);
    auto [ra, rb] = lo.UnzipWith(hi);
    expect(ra.to_array()).to_equal(a_arr);
    expect(rb.to_array()).to_equal(b_arr);
  });
});

// ── Transpose ──────────────────────────────────────────────────────────────

auto describe_transpose = describe("TransposeWith", ${
  it("transposes two 2x2 int32 matrices packed in vectors", _{
    std::array<int32_t, 4> a_arr = {1, 2, 3, 4};
    std::array<int32_t, 4> b_arr = {5, 6, 7, 8};
    auto a = Argon<int32_t>::Load(a_arr.data());
    auto b = Argon<int32_t>::Load(b_arr.data());
    auto [t0, t1] = a.TransposeWith(b);
    // vtrnq_s32: t0 = {a[0],b[0], a[2],b[2]} = {1,5,3,7}
    //            t1 = {a[1],b[1], a[3],b[3]} = {2,6,4,8}
    expect(t0.to_array()).to_equal(std::array<int32_t, 4>{1, 5, 3, 7});
    expect(t1.to_array()).to_equal(std::array<int32_t, 4>{2, 6, 4, 8});
  });
});

// ── Reverse (full) / Reverse16bit / Reverse32bit / SwapDoublewords ──────────

auto describe_reverse_full = describe("Reverse", ${
  it("reverses all int32 lanes of the 128-bit vector", _{
    std::array<int32_t, 4> data = {1, 2, 3, 4};
    auto v = Argon<int32_t>::Load(data.data());
    auto result = v.Reverse().to_array();
    expect(result).to_equal(std::array<int32_t, 4>{4, 3, 2, 1});
  });
});

auto describe_reverse_32bit = describe("Reverse32bit", ${
  it("reverses int16 elements within each 32-bit word", _{
    std::array<int16_t, 8> data = {0, 1, 2, 3, 4, 5, 6, 7};
    auto v = Argon<int16_t>::Load(data.data());
    // swaps adjacent int16 pairs within each 32-bit lane
    auto result = v.Reverse32bit().to_array();
    expect(result).to_equal(std::array<int16_t, 8>{1, 0, 3, 2, 5, 4, 7, 6});
  });
});

auto describe_reverse_16bit = describe("Reverse16bit", ${
  it("reverses int8 elements within each 16-bit halfword", _{
    std::array<int8_t, 16> data = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
    auto v = Argon<int8_t>::Load(data.data());
    auto result = v.Reverse16bit().to_array();
    expect(result).to_equal(std::array<int8_t, 16>{1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14});
  });
});

auto describe_swap_doublewords = describe("SwapDoublewords", ${
  it("swaps the upper and lower 64-bit halves", _{
    std::array<int32_t, 4> data = {1, 2, 3, 4};
    auto v = Argon<int32_t>::Load(data.data());
    auto result = v.SwapDoublewords().to_array();
    expect(result).to_equal(std::array<int32_t, 4>{3, 4, 1, 2});
  });
});

// ── CombineWith (ArgonHalf -> Argon) ────────────────────────────────────────

#ifndef ARGON_PLATFORM_MVE  // ArgonHalf / NEON long-narrow forms; MVE has no 64-bit vectors
auto describe_combine_with = describe("CombineWith", ${
  it("combines two doublewords into a full vector (low, then high)", _{
    std::array<int32_t, 2> lo = {1, 2};
    std::array<int32_t, 2> hi = {3, 4};
    auto low  = ArgonHalf<int32_t>::Load(lo.data());
    auto high = ArgonHalf<int32_t>::Load(hi.data());
    auto result = low.CombineWith(high).to_array();
    expect(result).to_equal(std::array<int32_t, 4>{1, 2, 3, 4});
  });
});
#endif

// ── LastLane / FromLane ─────────────────────────────────────────────────────

auto describe_last_lane = describe("LastLane", ${
  it("reads the final lane of the vector", _{
    std::array<int32_t, 4> data = {10, 20, 30, 40};
    auto v = Argon<int32_t>::Load(data.data());
    expect((int32_t)v.LastLane()).to_equal(40);
  });
});

auto describe_from_lane = describe("FromLane", ${
  it("broadcasts a single lane across a new vector", _{
    std::array<int32_t, 4> data = {10, 20, 30, 40};
    auto v = Argon<int32_t>::Load(data.data());
    auto broadcast = Argon<int32_t>::FromLane(v.template GetLane<2>()).to_array();  // lane 2 == 30
    for (auto x : broadcast)
      expect(x).to_equal(30);
  });
});

// ── Multiply / MultiplyAdd / MultiplySubtract by a lane ────────────────────

#ifndef ARGON_PLATFORM_MVE
/// Whether multiplying V by lane `Lane` of a LaneV matches the scalar arithmetic, with the lane's vector const and not.
template <typename V, typename LaneV, size_t Lane>
bool multiplies_by_lane() {
  using T = typename V::scalar_type;
  std::array<T, V::lanes> a, b;
  std::array<T, LaneV::lanes> l;
  for (size_t i = 0; i < V::lanes; ++i) {
    a[i] = static_cast<T>(i + 1);
    b[i] = static_cast<T>(i + 2);
  }
  for (size_t i = 0; i < LaneV::lanes; ++i)
    l[i] = static_cast<T>(i + 3);
  const V va = V::Load(a.data()), vb = V::Load(b.data());
  LaneV lanes = LaneV::Load(l.data());
  const LaneV const_lanes = lanes;

  auto matches = [&](V product, V sum, V sum_lane_first, V difference, V difference_lane_first) {
    const auto p = product.to_array(), s = sum.to_array(), f = sum_lane_first.to_array();
    const auto d = difference.to_array(), e = difference_lane_first.to_array();
    for (size_t i = 0; i < V::lanes; ++i) {
      if (p[i] != static_cast<T>(a[i] * l[Lane])) return false;
      if (s[i] != static_cast<T>(a[i] + b[i] * l[Lane]) || f[i] != s[i]) return false;
      if (d[i] != static_cast<T>(a[i] - b[i] * l[Lane]) || e[i] != d[i]) return false;
    }
    return true;
  };
  return matches(va.Multiply(lanes.template GetLane<Lane>()), va.MultiplyAdd(vb, lanes.template GetLane<Lane>()),
                 va.MultiplyAdd(lanes.template GetLane<Lane>(), vb),
                 va.MultiplySubtract(vb, lanes.template GetLane<Lane>()),
                 va.MultiplySubtract(lanes.template GetLane<Lane>(), vb)) &&
         matches(va.Multiply(const_lanes.template GetLane<Lane>()),
                 va.MultiplyAdd(vb, const_lanes.template GetLane<Lane>()),
                 va.MultiplyAdd(const_lanes.template GetLane<Lane>(), vb),
                 va.MultiplySubtract(vb, const_lanes.template GetLane<Lane>()),
                 va.MultiplySubtract(const_lanes.template GetLane<Lane>(), vb));
}

/// multiplies_by_lane for the first and last lanes, of a vector as wide as the multiplicand and of the other width.
template <typename T>
bool multiplies_by_lanes() {
  using Q = Argon<T>;
  using D = ArgonHalf<T>;
  return multiplies_by_lane<Q, Q, 0>() && multiplies_by_lane<Q, Q, Q::lanes - 1>() &&
         multiplies_by_lane<D, D, 0>() && multiplies_by_lane<D, D, D::lanes - 1>() &&
         multiplies_by_lane<Q, D, D::lanes - 1>() && multiplies_by_lane<D, Q, Q::lanes - 1>();
}

auto describe_multiply_lane = describe("Multiply, MultiplyAdd and MultiplySubtract by a lane", ${
  it("multiplies 8-bit lanes", _{
    expect(multiplies_by_lanes<int8_t>()).to_be_true();
    expect(multiplies_by_lanes<uint8_t>()).to_be_true();
  });
  it("multiplies 16-bit lanes", _{
    expect(multiplies_by_lanes<int16_t>()).to_be_true();
    expect(multiplies_by_lanes<uint16_t>()).to_be_true();
  });
  it("multiplies 32-bit lanes", _{
    expect(multiplies_by_lanes<int32_t>()).to_be_true();
    expect(multiplies_by_lanes<uint32_t>()).to_be_true();
  });
  it("multiplies 64-bit lanes", _{
    expect(multiplies_by_lanes<int64_t>()).to_be_true();
    expect(multiplies_by_lanes<uint64_t>()).to_be_true();
  });
  it("multiplies float lanes", _{
    expect(multiplies_by_lanes<float>()).to_be_true();
  });

  it("rounds the product before adding or subtracting, as by a scalar", _{
    // (1 + 2^-12)^2 rounds to 1 + 2^-11; fused, the sum would keep the 2^-24.
    const Argon<float> a{-(1.0f + 0x1p-11f)}, b{1.0f + 0x1p-12f};
    Argon<float> lanes = b;
    expect(a.MultiplyAdd(b, lanes.template GetLane<1>()).to_array()[0]).to_equal(0.0f);
    expect(a.MultiplyAdd(b, b.template GetLane<1>()).to_array()[0]).to_equal(0.0f);
    const Argon<float> c = -a;
    expect(c.MultiplySubtract(b, lanes.template GetLane<1>()).to_array()[0]).to_equal(0.0f);
    expect(c.MultiplySubtract(b, b.template GetLane<1>()).to_array()[0]).to_equal(0.0f);
  });
});
#endif

// Preprocessor directives inside a macro invocation are UB, so splice the NEON-only specs in via a macro.
#ifndef ARGON_PLATFORM_MVE
#define NEON_ONLY_SPECS , describe_half_float_simde, describe_combine_with, describe_multiply_lane
#else
#define NEON_ONLY_SPECS
#endif

CPPSPEC_MAIN(
  describe_get_lane,
  describe_set_lane,
  describe_lane_load,
  describe_lane_mutation,
  describe_duplicate_lane,
  describe_extract,
  describe_reverse,
  describe_reverse_full,
  describe_reverse_32bit,
  describe_reverse_16bit,
  describe_swap_doublewords,
  describe_last_lane,
  describe_from_lane,
  describe_zip,
  describe_unzip,
  describe_transpose
  NEON_ONLY_SPECS
);

