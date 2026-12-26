// The game library's arc tangent (0x8C1539E0 on the European disc), which the trucks' and the
// camera's directions go through hundreds of times a picture. It works a continued fraction out,
// thirteen divisions deep:
//
//     arctan y = y / (1 + 1y^2 / (3 + 4y^2 / (5 + 9y^2 / (7 + ...))))
//
// with y the tangent, or one over it when that's above 1, and gives the angle as 65536 a turn.
//
// Each step must round as the console's does, so it is the same thirteen divisions here, in the
// host's registers instead of the context in memory. Everything else is the same too: every
// register at the return, the stack's dead word, and each step's point where interrupts are let in
// (they find the registers as the lifted code would have them). A tangent so small or large that a
// square of it is no ordinary number, and one that isn't a number, are left to the lifted code.
#include "angles.hpp"

#include <array>
#include <cmath>

#include "game_places.hpp"
#include "system.hpp"

namespace wheeler {

namespace rt = qilin::rt;

namespace {
constexpr float kTurn = 0x1.921FB6p+2f;  // two pi, as the library has it
}

void arc_tangent(rt::Context& c, rt::Body body) {
    uint32_t* const fr = c.fr[c.fpscr >> 21 & 1u];
    const float tangent = rt::f32(fr[4]), size = std::fabs(tangent);
    const bool ordinary = size > 0x1p-40f && size < 0x1p40f;
    if ((c.fpscr & (rt::kFpscrPr | rt::kFpscrSz)) || !(ordinary || size == 0.0f || std::isinf(size))) return body(c);
    const uint32_t r15 = c.r[15] - 4;
    rt::st32(r15, c.r[14]);
    const float y = size > 1.0f ? 1.0f / tangent : tangent;
    float fr1 = 1.0f, fr2 = size, fr3 = rt::f32(fr[3]), below = 0.0f;
    const auto keep = [&](float fr5) {
        fr[1] = rt::b32(fr1), fr[2] = rt::b32(fr2), fr[3] = rt::b32(fr3), fr[4] = rt::b32(1.0f);
        fr[5] = rt::b32(fr5), fr[6] = rt::b32(tangent), fr[7] = rt::b32(below);
    };
    for (int step = 13; step > 0; --step) {
        if (rt::g_irq_pending.load(std::memory_order_relaxed)) [[unlikely]] {
            if (rt::g_exact_left <= 1) keep(y);
            rt::poll_irq(c, r15);
        }
        const float n = static_cast<float>(step);
        fr1 = static_cast<float>(2 * step);
        fr3 = n * y * n * y;
        fr2 = below + 1.0f + fr1;
        below = fr3 / fr2;
        c.fpul = static_cast<uint32_t>(2 * step);
    }
    const float angle = y / (below + 1.0f);
    fr1 = (angle + kTurn) * 65536.0f / kTurn + 0.5f;
    fr2 = 0.5f, fr3 = kTurn;
    keep(angle);
    c.fpul = rt::ftrc_s(fr[1]);
    const uint32_t units = c.fpul & 0xFFFFu;
    c.r[1] = 2, c.r[2] = 0xFFFFu, c.r[3] = units;
    if (tangent > 1.0f) {
        c.r[1] = 0x4000u, c.r[0] = (0x4000u - units) & 0xFFFFu, c.t = 1;
    } else {
        fr[1] = rt::b32(-1.0f);
        c.t = -1.0f > tangent;
        if (c.t) c.r[1] = 0xC000u, c.r[0] = (0xC000u - units) & 0xFFFFu;
        else c.r[0] = units;
    }
    c.r[15] = r15 + 4;
    c.ret = c.pr;
}

void install_angles(const GamePlaces& places) {
    if (!places.arc_tangent) return;
    static std::array<rt::Wrapper, 1> wrappers{{{0, "18 Wheeler: the arc tangent", arc_tangent}}};
    wrappers[0].entry = places.arc_tangent;
    rt::provide_wrappers(wrappers);
}

}  // namespace wheeler
