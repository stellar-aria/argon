#include <array>
#include "cppspec.hpp"

import argon;
import argon_module_lanes;

// clang-format off

auto describe_module = describe("the argon module", ${
  it("adds through the exported API", _{
    std::array<float, 4> in{1.f, 2.f, 3.f, 4.f};
    auto v = Argon<float>::Load(in.data());
    auto out = (v + v).to_array();
    expect(out[3]).to_equal(8.f);
  });
  it("calls a neon:: wrapper", _{
    std::array<float, 4> in{1.f, 2.f, 3.f, 4.f};
    float32x4_t raw = neon::load1<float32x4_t>(in.data());
    expect(neon::get_lane<2>(neon::add(raw, raw))).to_equal(6.f);
  });
  it("moves lanes up through a second module (vext)", _{
    std::array<float, 4> in{1.f, 2.f, 3.f, 4.f};
    auto out = argon_module_lanes::shift_up<1>(Argon<float>::Load(in.data())).to_array();
    expect(out[0]).to_equal(0.f);
    expect(out[1]).to_equal(1.f);
    expect(out[3]).to_equal(3.f);
  });
  it("broadcasts a lane through a second module (vdup_lane)", _{
    std::array<float, 4> in{1.f, 2.f, 3.f, 4.f};
    auto out = argon_module_lanes::broadcast<2>(Argon<float>::Load(in.data())).to_array();
    expect(out[0]).to_equal(3.f);
    expect(out[3]).to_equal(3.f);
  });
  it("broadcasts a half vector's lane through a second module (vdup_lane, two lanes)", _{
    std::array<float, 2> in{1.f, 2.f};
    auto out = argon_module_lanes::broadcast_half<1>(ArgonHalf<float>::Load(in.data())).to_array();
    expect(out[0]).to_equal(2.f);
    expect(out[1]).to_equal(2.f);
  });
});

CPPSPEC_MAIN(describe_module);
