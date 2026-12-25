#include "argon.hpp"
#include "cppspec.hpp"
#include "helpers/type_matrix.hpp"
#include <cmath>
#include <numeric>
#include <limits>

// clang-format off

// ── helpers ────────────────────────────────────────────────────────────────

template <typename T>
static auto make_vec(T start = T{1}) {
  constexpr size_t N = Argon<T>::lanes;
  auto arr = argon::test::iota_array<T, N>(start);
  return Argon<T>::Load(arr.data());
}

// ── Add ────────────────────────────────────────────────────────────────────

auto describe_add_int8 = describe("Add int8", ${
  it("adds two int8 vectors lane-wise", _{
    auto a = make_vec<int8_t>(1);
    auto b = make_vec<int8_t>(10);
    auto result = a.Add(b);
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int8_t>::lanes; ++i)
      expect((int)arr[i]).to_equal((int)(int8_t(1 + i) + int8_t(10 + i)));
  });
});

auto describe_add_int16 = describe("Add int16", ${
  it("adds two int16 vectors lane-wise", _{
    auto a = make_vec<int16_t>(1);
    auto b = make_vec<int16_t>(100);
    auto result = a.Add(b);
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int16_t>::lanes; ++i)
      expect(arr[i]).to_equal(int16_t(int16_t(1 + i) + int16_t(100 + i)));
  });
});

auto describe_add_int32 = describe("Add int32", ${
  it("adds two int32 vectors lane-wise", _{
    auto a = make_vec<int32_t>(1);
    auto b = make_vec<int32_t>(1000);
    auto result = a + b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int32_t>::lanes; ++i)
      expect(arr[i]).to_equal(int32_t(1 + i) + int32_t(1000 + i));
  });
});

auto describe_add_uint32 = describe("Add uint32", ${
  it("adds two uint32 vectors lane-wise", _{
    auto a = make_vec<uint32_t>(1u);
    auto b = make_vec<uint32_t>(1000u);
    auto result = a + b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<uint32_t>::lanes; ++i)
      expect(arr[i]).to_equal(uint32_t(1 + i) + uint32_t(1000 + i));
  });
});

auto describe_add_float = describe("Add float", ${
  it("adds two float vectors lane-wise", _{
    auto a = make_vec<float>(1.0f);
    auto b = make_vec<float>(10.0f);
    auto result = a + b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<float>::lanes; ++i)
      expect(arr[i]).to_equal(float(1 + i) + float(10 + i));
  });
});

// ── Subtract ───────────────────────────────────────────────────────────────

auto describe_subtract = describe("Subtract", ${
  it("subtracts int32 vectors lane-wise", _{
    auto a = make_vec<int32_t>(10);
    auto b = make_vec<int32_t>(1);
    auto result = a - b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int32_t>::lanes; ++i)
      expect(arr[i]).to_equal(int32_t(10 + i) - int32_t(1 + i));
  });

  it("subtracts float vectors lane-wise", _{
    auto a = make_vec<float>(10.0f);
    auto b = make_vec<float>(1.0f);
    auto result = a - b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<float>::lanes; ++i)
      expect(arr[i]).to_equal(float(10 + i) - float(1 + i));
  });
});

// ── Multiply ───────────────────────────────────────────────────────────────

auto describe_multiply = describe("Multiply", ${
  it("multiplies int16 vectors lane-wise", _{
    auto a = make_vec<int16_t>(1);
    auto b = make_vec<int16_t>(2);
    auto result = a * b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int16_t>::lanes; ++i)
      expect(arr[i]).to_equal(int16_t(int16_t(1 + i) * int16_t(2 + i)));
  });

  it("multiplies uint32 vectors by a scalar", _{
    constexpr uint32_t factor = 3u;
    auto a = make_vec<uint32_t>(1u);
    auto result = a.Multiply(factor);
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<uint32_t>::lanes; ++i)
      expect(arr[i]).to_equal(uint32_t(1 + i) * factor);
  });

  it("multiplies float vectors lane-wise", _{
    auto a = make_vec<float>(1.0f);
    auto b = make_vec<float>(2.0f);
    auto result = a * b;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<float>::lanes; ++i)
      expect(arr[i]).to_equal(float(1 + i) * float(2 + i));
  });
});

// ── MultiplyAdd ────────────────────────────────────────────────────────────

auto describe_multiply_add = describe("MultiplyAdd", ${
  it("fused multiply-add on int32: a + (b * c)", _{
    auto a = Argon<int32_t>::FromScalar(100);
    auto b = make_vec<int32_t>(1);
    auto c = make_vec<int32_t>(2);
    auto result = a.MultiplyAdd(b, c);
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int32_t>::lanes; ++i)
      expect(arr[i]).to_equal(100 + int32_t(1 + i) * int32_t(2 + i));
  });

  it("fused multiply-add on float: a + (b * c)", _{
    auto a = Argon<float>::FromScalar(0.0f);
    auto b = make_vec<float>(1.0f);
    auto c = make_vec<float>(2.0f);
    auto result = a.MultiplyAdd(b, c);
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<float>::lanes; ++i)
      expect(arr[i]).to_equal(float(1 + i) * float(2 + i));
  });

#ifdef ARGON_PLATFORM_MVE
  // b * c = 1 + 2^-11 + 2^-24 is a tie that rounds to 1 + 2^-11 on its own, so a + b * c is 0 unfused and
  // 2^-24 when fused. Helium's only float multiply-accumulate is fused (vfma/vfms).
  it("rounds once on Helium (vfma)", _{
    const float b = 1.0f + 0x1p-12f, a = -(1.0f + 0x1p-11f);
    expect(Argon<float>{a}.MultiplyAdd(Argon<float>{b}, Argon<float>{b}).to_array()[0]).to_equal(0x1p-24f);
    expect(Argon<float>{a}.MultiplyAdd(Argon<float>{b}, b).to_array()[1]).to_equal(0x1p-24f);
    expect(Argon<float>{a}.MultiplyAdd(b, Argon<float>{b}).to_array()[2]).to_equal(0x1p-24f);
  });

  it("multiply-subtract rounds once on Helium (vfms)", _{
    const float b = 1.0f + 0x1p-12f, a = 1.0f + 0x1p-11f;
    expect(Argon<float>{a}.MultiplySubtract(Argon<float>{b}, Argon<float>{b}).to_array()[0]).to_equal(-0x1p-24f);
    expect(Argon<float>{a}.MultiplySubtract(Argon<float>{b}, b).to_array()[3]).to_equal(-0x1p-24f);
  });
#endif

#if ARGON_HAS_FUSED_MULTIPLY_ADD
  it("fused methods round once: a + (b * c) and a - (b * c)", _{
    // b * c = 1 + 2^-22 + 2^-46 needs more than 24 bits; a separate multiply rounds its 2^-46 away.
    const float b = 1.0f + 0x1p-23f;
    const float c = 1.0f + 0x1p-23f;
    const float a = -(1.0f + 0x1p-22f);
    const float fused = std::fma(b, c, a);  // 2^-46
    volatile float product = b * c;  // volatile: the compiler may not contract a + b * c into an fma
    const float unfused = a + product;
    expect(fused).not_().to_equal(unfused);
    const Argon<float> r = Argon<float>{a}.MultiplyAddFused(Argon<float>{b}, Argon<float>{c});
    for (size_t i = 0; i < Argon<float>::lanes; ++i) expect(r.to_array()[i]).to_equal(fused);
    const Argon<float> rs = Argon<float>{a}.MultiplyAddFused(Argon<float>{b}, c);
    expect(rs.GetLane<1>()).to_equal(fused);
    const Argon<float> s = Argon<float>{a}.MultiplySubtractFused(Argon<float>{b}, Argon<float>{-c});
    expect(s.GetLane<3>()).to_equal(fused);
    const Argon<float> ss = Argon<float>{a}.MultiplySubtractFused(Argon<float>{b}, -c);
    expect(ss.GetLane<2>()).to_equal(fused);
  });

  it("fused methods round once by a lane of a const or non-const vector", _{
    const float b = 1.0f + 0x1p-23f;
    const Argon<float> a{-(1.0f + 0x1p-22f)};
    const float fused = std::fma(b, b, a.to_array()[0]);  // 2^-46
    const Argon<float> const_lanes{0.0f, b, 0.0f, -b};
    Argon<float> lanes = const_lanes;
    expect(a.MultiplyAddFused(Argon<float>{b}, const_lanes.GetLane<1>()).to_array()[2]).to_equal(fused);
    expect(a.MultiplyAddFused(Argon<float>{b}, lanes.GetLane<1>()).to_array()[2]).to_equal(fused);
    expect(a.MultiplyAddFused(Argon<float>{b}, lanes[1]).to_array()[2]).to_equal(fused);
    expect(a.MultiplySubtractFused(Argon<float>{b}, const_lanes.GetLane<3>()).to_array()[2]).to_equal(fused);
    expect(a.MultiplySubtractFused(Argon<float>{b}, lanes.GetLane<3>()).to_array()[2]).to_equal(fused);
    expect(a.MultiplySubtractFused(Argon<float>{b}, lanes[3]).to_array()[2]).to_equal(fused);
  });

#ifndef ARGON_PLATFORM_MVE  // MVE has no 64-bit vectors
  it("fused methods exist on the doubleword float vector", _{
    const float b = 1.0f + 0x1p-23f;
    const float a = -(1.0f + 0x1p-22f);
    const float fused = std::fma(b, b, a);
    const ArgonHalf<float> r = ArgonHalf<float>{a}.MultiplyAddFused(ArgonHalf<float>{b}, ArgonHalf<float>{b});
    expect(r.GetLane<1>()).to_equal(fused);
    const ArgonHalf<float> s = ArgonHalf<float>{a}.MultiplySubtractFused(ArgonHalf<float>{b}, -b);
    expect(s.GetLane<0>()).to_equal(fused);
    const Argon<float> wide_lanes{0.0f, 0.0f, 0.0f, b};
    ArgonHalf<float> half_lanes{0.0f, b};
    expect(ArgonHalf<float>{a}.MultiplyAddFused(ArgonHalf<float>{b}, half_lanes.GetLane<1>()).to_array()[0]).to_equal(fused);
    expect(ArgonHalf<float>{a}.MultiplyAddFused(ArgonHalf<float>{b}, wide_lanes.GetLane<3>()).to_array()[0]).to_equal(fused);
    expect(Argon<float>{a}.MultiplyAddFused(Argon<float>{b}, half_lanes.GetLane<1>()).to_array()[0]).to_equal(fused);
  });
#endif
#endif
});

// ── Negate ─────────────────────────────────────────────────────────────────

auto describe_negate = describe("Negate", ${
  it("negates int32 vector", _{
    auto a = make_vec<int32_t>(1);
    auto result = a.Negate();
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<int32_t>::lanes; ++i)
      expect(arr[i]).to_equal(-int32_t(1 + i));
  });

  it("negates float vector", _{
    auto a = make_vec<float>(1.0f);
    auto result = -a;
    auto arr = result.to_array();
    for (size_t i = 0; i < Argon<float>::lanes; ++i)
      expect(arr[i]).to_equal(-float(1 + i));
  });
});

// ── Absolute ───────────────────────────────────────────────────────────────

auto describe_absolute = describe("Absolute", ${
  it("absolute value of int32 vector", _{
    std::array<int32_t, 4> data = {-3, -1, 2, -4};
    auto a = Argon<int32_t>::Load(data.data());
    auto result = a.Absolute();
    auto arr = result.to_array();
    expect(arr).to_equal(std::array<int32_t, 4>{3, 1, 2, 4});
  });

  it("absolute value of float vector", _{
    std::array<float, 4> data = {-3.0f, -1.0f, 2.0f, -4.0f};
    auto a = Argon<float>::Load(data.data());
    auto result = a.Absolute();
    auto arr = result.to_array();
    expect(arr).to_equal(std::array<float, 4>{3.0f, 1.0f, 2.0f, 4.0f});
  });

  it("absolute value of a float vector clears the sign of negative zero", _{
    std::array<float, 4> data = {-0.0f, 0.0f, -1.5f, 1.5f};
    auto arr = Argon<float>::Load(data.data()).Absolute().to_array();
    expect(arr).to_equal(std::array<float, 4>{0.0f, 0.0f, 1.5f, 1.5f});
    expect(std::signbit(arr[0])).to_be_false();
    expect(std::signbit(arr[1])).to_be_false();
  });

#ifndef ARGON_PLATFORM_MVE  // MVE has no 64-bit vectors
  it("absolute value of a half float vector", _{
    std::array<float, 2> data = {-3.0f, 2.5f};
    auto arr = ArgonHalf<float>::Load(data.data()).Absolute().to_array();
    expect(arr).to_equal(std::array<float, 2>{3.0f, 2.5f});
    std::array<float, 2> signed_zero_and_negative = {-0.0f, -2.0f};
    arr = ArgonHalf<float>::Load(signed_zero_and_negative.data()).Absolute().to_array();
    // Equal to +0 either way: SIMDe's 64-bit vabs_f32 leaves -0's sign bit set, hardware clears it.
    expect(arr).to_equal(std::array<float, 2>{0.0f, 2.0f});
  });

  it("absolute value of half int8, int16 and int32 vectors", _{
    std::array<int8_t, 8> d8 = {-3, 3, 0, -127, 127, -1, 1, -2};
    expect(ArgonHalf<int8_t>::Load(d8.data()).Absolute().to_array())
        .to_equal(std::array<int8_t, 8>{3, 3, 0, 127, 127, 1, 1, 2});
    std::array<int16_t, 4> d16 = {-300, 300, 0, -1};
    expect(ArgonHalf<int16_t>::Load(d16.data()).Absolute().to_array())
        .to_equal(std::array<int16_t, 4>{300, 300, 0, 1});
    std::array<int32_t, 2> d32 = {-70000, 5};
    expect(ArgonHalf<int32_t>::Load(d32.data()).Absolute().to_array())
        .to_equal(std::array<int32_t, 2>{70000, 5});
  });
#endif

  it("absolute value wraps at the minimum of int8 and int16 lanes", _{
    std::array<int8_t, 16> d8{};
    d8[0] = -128;
    d8[1] = -127;
    auto r8 = Argon<int8_t>::Load(d8.data()).Absolute().to_array();
    expect(r8[0]).to_equal(int8_t(-128));
    expect(r8[1]).to_equal(int8_t(127));
    std::array<int16_t, 8> d16{};
    d16[0] = -32768;
    d16[1] = -32767;
    auto r16 = Argon<int16_t>::Load(d16.data()).Absolute().to_array();
    expect(r16[0]).to_equal(int16_t(-32768));
    expect(r16[1]).to_equal(int16_t(32767));
  });

  it("absolute value of full int8 and int16 vectors", _{
    std::array<int8_t, 16> d8;
    std::array<int8_t, 16> e8;
    for (size_t i = 0; i < 16; ++i) {
      d8[i] = (i & 1) ? int8_t(-int(i) - 1) : int8_t(i);
      e8[i] = int8_t((i & 1) ? i + 1 : i);
    }
    expect(Argon<int8_t>::Load(d8.data()).Absolute().to_array()).to_equal(e8);
    std::array<int16_t, 8> d16 = {-300, 300, 0, -1, 1, -32767, 32767, -2};
    expect(Argon<int16_t>::Load(d16.data()).Absolute().to_array())
        .to_equal(std::array<int16_t, 8>{300, 300, 0, 1, 1, 32767, 32767, 2});
  });
});

// ── Saturating ops ─────────────────────────────────────────────────────────

auto describe_saturating = describe("Saturating", ${
  it("AddSaturate clamps int8 at max", _{
    std::array<int8_t, 16> a_arr, b_arr;
    a_arr.fill(std::numeric_limits<int8_t>::max());
    b_arr.fill(1);
    auto a = Argon<int8_t>::Load(a_arr.data());
    auto b = Argon<int8_t>::Load(b_arr.data());
    auto result = a.AddSaturate(b);
    auto arr = result.to_array();
    for (auto v : arr)
      expect((int)v).to_equal((int)std::numeric_limits<int8_t>::max());
  });

  it("SubtractSaturate clamps uint16 at zero", _{
    std::array<uint16_t, 8> a_arr, b_arr;
    a_arr.fill(0u);
    b_arr.fill(1u);
    auto a = Argon<uint16_t>::Load(a_arr.data());
    auto b = Argon<uint16_t>::Load(b_arr.data());
    auto result = a.SubtractSaturate(b);
    auto arr = result.to_array();
    for (auto v : arr)
      expect(v).to_equal(uint16_t{0});
  });
});

// ── Halving ops ────────────────────────────────────────────────────────────

auto describe_halving = describe("Halving", ${
  it("AddHalve produces (a + b) / 2 for int32", _{
    std::array<int32_t, 4> a_arr = {2, 4, 6, 8};
    std::array<int32_t, 4> b_arr = {4, 8, 12, 16};
    auto a = Argon<int32_t>::Load(a_arr.data());
    auto b = Argon<int32_t>::Load(b_arr.data());
    auto result = a.AddHalve(b);
    auto arr = result.to_array();
    expect(arr).to_equal(std::array<int32_t, 4>{3, 6, 9, 12});
  });

  it("SubtractHalve produces (a - b) / 2 for int32", _{
    std::array<int32_t, 4> a_arr = {10, 20, 30, 40};
    std::array<int32_t, 4> b_arr = {2, 4, 6, 8};
    auto a = Argon<int32_t>::Load(a_arr.data());
    auto b = Argon<int32_t>::Load(b_arr.data());
    auto result = a.SubtractHalve(b);
    auto arr = result.to_array();
    expect(arr).to_equal(std::array<int32_t, 4>{4, 8, 12, 16});
  });
});

CPPSPEC_MAIN(
  describe_add_int8,
  describe_add_int16,
  describe_add_int32,
  describe_add_uint32,
  describe_add_float,
  describe_subtract,
  describe_multiply,
  describe_multiply_add,
  describe_negate,
  describe_absolute,
  describe_saturating,
  describe_halving
);
