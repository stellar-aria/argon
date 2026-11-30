// Every Argon operation and constructor here must inline when the translation unit is compiled with
// -fno-inline-functions (checked by check_inline.sh): no call may target an Argon symbol, or a standard library
// function Argon calls on the way. Firmware builds use that flag, under which a function without
// [[gnu::always_inline]] is emitted out of line and called from the loop.
// The loops are the shapes of an audio engine's inner loops: Q31 fixed-point gain, mixing, oscillators.
#include <cstddef>
#include <cstdint>
#include <utility>
#include "argon.hpp"
#include "argon/vectorize/for_each.hpp"

#ifdef ARGON_PLATFORM_MVE
#define simd mve
#else
#define simd neon
#endif

using I32 = Argon<int32_t>;

extern "C" {

// ── construction ──

// From a scalar, broadcast to every lane.
void inline_from_scalar(int32_t* out, int32_t value, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    (I32{value} + I32{static_cast<int32_t>(i)}).StoreTo(out + i * I32::lanes);
  }
}

// From the underlying vector type, as an intrinsic returns it.
void inline_from_vector(int32_t* out, const int32_t* in, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    simd::Vec128_t<int32_t> raw = I32::Load(in + i * I32::lanes);
    I32 v{raw};
    I32 w = raw;
    (v + w).StoreTo(out + i * I32::lanes);
  }
}

// From a load, and default-constructed, copied, moved and assigned on the way.
void inline_from_load(int32_t* out, const int32_t* in, ptrdiff_t vectors) {
  I32 acc{0};
  I32 last;
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    I32 v = I32::Load(in + i * I32::lanes);
    I32 copy{v};
    acc = acc + copy;
    I32 moved{std::move(v)};
    last = moved;
  }
  (acc + last).StoreTo(out);
}

// From one value per lane.
void inline_from_lanes(int32_t* out, int32_t a, int32_t b, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    (I32::Load(out + i * I32::lanes) + I32{a, b, a, b}).StoreTo(out + i * I32::lanes);
  }
}

// ── fixed-point arithmetic ──

// A VCA: Q31 gain with rounding, then a saturating headroom shift.
void inline_vca(int32_t* buffer, int32_t gain, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    I32 v = I32::Load(buffer + i * I32::lanes);
    v.MultiplyRoundFixedQMax(gain).ShiftLeftSaturate<2>().StoreTo(buffer + i * I32::lanes);
  }
}

// A mixer: sum a source at a Q31 gain into the destination, saturating.
void inline_mix(int32_t* dest, const int32_t* source, int32_t gain, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    I32 d = I32::Load(dest + i * I32::lanes);
    I32 s = I32::Load(source + i * I32::lanes).MultiplyFixedQMax(I32{gain});
    d.AddSaturate(s).StoreTo(dest + i * I32::lanes);
  }
}

// A pulse oscillator: a phase accumulator compared against a width, shifted down to the output level.
void inline_pulse(int32_t* out,
                  uint32_t phase,
                  uint32_t increment,
                  uint32_t width,
                  int32_t amplitude,
                  ptrdiff_t vectors) {
  using U32 = Argon<uint32_t>;
  U32 phases = U32{phase} + U32{0u, increment, increment * 2, increment * 3};
  const U32 step{increment * 4};
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    I32 square = argon::ternary(phases < U32{width}, I32{INT32_MAX}, I32{INT32_MIN});
    I32 shaped = (square >> 1) + (phases.As<int32_t>().ShiftRight<2>() << 1);
    shaped.MultiplyRoundFixedQMax(amplitude).StoreTo(out + i * I32::lanes);
    phases = phases + step;
  }
}

// ── vectorize::for_each ──

void inline_for_each_gain(int32_t* buffer, int32_t gain, ptrdiff_t n) {
  argon::vectorize::for_each<int32_t>(n, [&](auto s) {
    s.Store(buffer, s.Load(buffer).MultiplyRoundFixedQMax(I32{gain}).template ShiftLeftSaturate<1>());
  });
}

void inline_for_each_mix(int32_t* dest, const int32_t* source, int32_t gain, ptrdiff_t n) {
  argon::vectorize::for_each<int32_t>(
      n, [&](auto s) { s.Store(dest, s.Load(dest).AddSaturate(s.Load(source).MultiplyFixedQMax(gain))); });
}

// A ramp that advances by the step's in-range lanes, so the partial step asks for count().
void inline_for_each_count(int32_t* out, int32_t start, ptrdiff_t n) {
  I32 ramp = I32::Iota(start);
  argon::vectorize::for_each<int32_t>(n, [&](auto s) {
    s.Store(out, ramp);
    ramp = ramp + I32{static_cast<int32_t>(s.count())};
  });
}

// 8-bit samples widened to 32-bit lanes and narrowed back, the partial step element by element.
void inline_for_each_widen_int8(int8_t* out, const int8_t* in, ptrdiff_t n) {
  argon::vectorize::for_each<int32_t>(n, [&](auto s) { s.StoreNarrow(out, s.LoadWiden(in) * 3); });
}

// ── vectorize::for_each_interleaved ──
// The channels are read through data() rather than a structured binding: libstdc++'s std::get on a std::array isn't
// always-inline, and that call would be the probe's own, not Argon's.

// Stereo: swap the channels and halve one, advancing a frame counter by the in-range frames.
void inline_for_each_interleaved_stereo(int32_t* stereo, int32_t* frames_seen, ptrdiff_t frames) {
  int32_t seen = 0;
  argon::vectorize::for_each_interleaved<int32_t, 2>(frames, [&](auto s) {
    auto channels = s.Load(stereo);
    s.Store(stereo, {channels.data()[1], channels.data()[0] >> 1});
    seen += static_cast<int32_t>(s.count());
  });
  *frames_seen = seen;
}

// Three interleaved 16-bit channels, rotated.
void inline_for_each_interleaved_rgb(int16_t* rgb, ptrdiff_t pixels) {
  argon::vectorize::for_each_interleaved<int16_t, 3>(pixels, [&](auto s) {
    auto channels = s.Load(rgb);
    s.Store(rgb, {channels.data()[2], channels.data()[0], channels.data()[1]});
  });
}

// ── the lane-by-lane operations (utility::constexpr_for and the lambdas it steps) ──
// Each of these steps its lanes with utility::constexpr_for over a lambda; under -fno-inline-functions both must still
// inline. The probes' own lambdas are always-inline, so a call left in a loop is Argon's.

using U32 = Argon<uint32_t>;

// A masked load and a masked store: only the lanes above zero.
void inline_masked_load_store(int32_t* out, const int32_t* in, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    const I32 v = I32::Load(in + i * I32::lanes);
    const auto positive = v > I32{0};
    I32::Load(in + i * I32::lanes, positive).StoreTo(out + i * I32::lanes, positive);
  }
}

// A gather by element index and by byte offset, and a scatter by element index.
void inline_gather_scatter(int32_t* out, const int32_t* table, const uint32_t* index, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    const U32 at = U32::Load(index + i * U32::lanes);
    const I32 a = I32::LoadGatherOffsetIndex(table, at);
    const I32 b = I32::LoadGatherOffsetBytes(table, at << 2);
    (a + b).StoreScatterOffsetIndex(out, at);
  }
}

// A de-interleaving gather: pairs at each index.
void inline_gather_interleaved(int32_t* out, const int32_t* table, const uint32_t* index, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    auto pair = I32::LoadGatherOffsetIndexInterleaved<2>(table, U32::Load(index + i * U32::lanes));
    (pair.data()[0] + pair.data()[1]).StoreTo(out + i * I32::lanes);
  }
}

// Several vectors from consecutive memory.
void inline_load_multi(int32_t* out, const int32_t* in, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    auto two = I32::LoadMulti<2>(in + i * 2 * I32::lanes);
    (two.data()[0] + two.data()[1]).StoreTo(out + i * I32::lanes);
  }
}

// Built from a generator, with and without the lane's index.
void inline_generate(int32_t* out, ptrdiff_t vectors) {
  int32_t n = 0;
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    const I32 a = I32::Generate([&]() __attribute__((always_inline)) { return n++; });
    const I32 b = I32::GenerateWithIndex([](int32_t lane) __attribute__((always_inline)) { return lane; });
    (a + b).StoreTo(out + i * I32::lanes);
  }
}

// A lane-by-lane map, map with index, two-vector map, and in-place each_lane.
void inline_map(int32_t* out, const int32_t* in, ptrdiff_t vectors) {
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    I32 v = I32::Load(in + i * I32::lanes);
    const I32 a = v.map([](int32_t x) __attribute__((always_inline)) { return x * 3; });
    const I32 b = v.map_with_index([](int32_t x, int lane) __attribute__((always_inline)) { return x + lane; });
    const I32 c = a.map2(b, [](int32_t x, int32_t y) __attribute__((always_inline)) { return x - y; });
    v.each_lane([](int32_t& x) __attribute__((always_inline)) { x = x ^ 1; });
    (c + v).StoreTo(out + i * I32::lanes);
  }
}

// A predicate's lanes queried, and converted to another lane type of the same width to mask a float store.
void inline_predicate_queries(float* out, const int32_t* in, int32_t* counts, ptrdiff_t vectors) {
  int32_t any = 0;
  int32_t all = 0;
  int32_t active = 0;
  for (ptrdiff_t i = 0; i < vectors; ++i) {
    const auto positive = I32::Load(in + i * I32::lanes) > I32{0};
    any += positive.Any() ? 1 : 0;
    all += positive.All() ? 1 : 0;
    active += static_cast<int32_t>(positive.Count());
    const Argon<float>::argon_bool_type as_float{positive};
    Argon<float>{1.f}.StoreTo(out + i * I32::lanes, as_float);
  }
  counts[0] = any;
  counts[1] = all;
  counts[2] = active;
}

}  // extern "C"
