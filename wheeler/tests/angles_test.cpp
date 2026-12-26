// The native arc tangent (wheeler/src/angles.cpp) against the same steps written with the runtime's
// own arithmetic (guest.hpp), one number after the other from all over the range, in both rounding
// modes, with interrupts let in or not; and against the C library's angle. No game files.
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../src/angles.hpp"
#include "guest.hpp"
#include "system.hpp"

namespace rt = qilin::rt;

namespace {

constexpr uint32_t kRam = 0x8C000000u, kStack = kRam + 0x100u, kOne = 0x3F800000u, kTurn = 0x40C90FDBu, kMinusOne = 0xBF800000u;
std::vector<uint8_t> g_ram(0x1000);
std::vector<uint32_t> g_seen;
bool g_left_to_the_game = false;

void interrupt(rt::Context& c) {
    g_seen.insert(g_seen.end(), c.r, c.r + 16);
    g_seen.insert(g_seen.end(), &c.fr[0][0], &c.fr[0][0] + 16);
    g_seen.push_back(c.fpul);
    rt::g_irq_pending.store(true);
}

#ifdef QILIN_ANGLES_LIFTED
}  // namespace
void lifted_arc_tangent(rt::Context& c);  // (a local comparison with a disc's lifted code)
namespace {
void plain(rt::Context& c) { lifted_arc_tangent(c); }
#else
void plain(rt::Context& c) {
    uint32_t* const fr = c.fr[c.fpscr >> 21 & 1u];
    uint32_t r15 = c.r[15] - 4;
    rt::st32(r15, c.r[14]);
    fr[6] = fr[4], fr[7] = 0, fr[2] = fr[6] & 0x7FFFFFFFu, fr[1] = kOne;
    fr[5] = rt::fcmp_gt(fr[2], fr[1]) ? rt::fdiv(kOne, fr[6]) : fr[6];
    fr[4] = kOne;
    for (uint32_t step = 13; step > 0; --step) {
        if (rt::g_irq_pending.load()) rt::poll_irq(c, r15);
        fr[1] = rt::float_s(step);
        fr[3] = rt::fmul(rt::fmul(rt::fmul(fr[1], fr[5]), fr[1]), fr[5]);
        fr[2] = rt::fadd(fr[7], fr[4]);
        c.fpul = 2 * step;
        fr[1] = rt::float_s(c.fpul);
        fr[2] = rt::fadd(fr[2], fr[1]);
        fr[7] = rt::fdiv(fr[3], fr[2]);
    }
    fr[5] = rt::fdiv(fr[5], rt::fadd(fr[7], fr[4]));
    fr[3] = kTurn, fr[2] = 0x3F000000u;
    fr[1] = rt::fadd(rt::fdiv(rt::fmul(rt::fadd(fr[5], fr[3]), 0x47800000u), fr[3]), fr[2]);
    c.fpul = rt::ftrc_s(fr[1]);
    const uint32_t units = c.fpul & 0xFFFFu;
    c.r[1] = 2, c.r[2] = 0xFFFFu, c.r[3] = c.r[0] = units;
    c.t = rt::fcmp_gt(fr[6], fr[4]);
    if (c.t) {
        c.r[1] = 0x4000u, c.r[0] = (0x4000u - units) & 0xFFFFu;
    } else {
        fr[1] = kMinusOne;
        c.t = rt::fcmp_gt(fr[1], fr[6]);
        if (c.t) c.r[1] = 0xC000u, c.r[0] = (0xC000u - units) & 0xFFFFu;
    }
    c.r[15] = r15 + 4;
    c.ret = c.pr;
}
#endif

}  // namespace

namespace qilin::rt {
uint32_t bus_read(uint32_t, unsigned) { std::abort(); }
void bus_write(uint32_t, uint32_t, unsigned) { std::abort(); }
void bus_store32(uint32_t, uint32_t) { std::abort(); }
void bus_store_pair(uint32_t, uint32_t, uint32_t) { std::abort(); }
void bus_flush_store_queue(uint32_t, uint32_t) { std::abort(); }
void provide_wrappers(std::span<const Wrapper>) {}
}  // namespace qilin::rt

int main(int argc, char** argv) {
    const uint32_t step = argc > 1 ? static_cast<uint32_t>(std::strtoul(argv[1], nullptr, 10)) : 9973;
    rt::g_mem = g_ram.data() - kRam;
    rt::g_irq_service = interrupt;
    unsigned long long numbers = 0, native = 0;
    uint32_t bits = 0;
    do {
        rt::Context c;
        for (uint32_t k = 0; k < 16; ++k) c.r[k] = bits * (2 * k + 3), c.fr[0][k] = kOne + bits * (2 * k + 5) % 0x400000u;
        c.r[15] = kStack, c.pr = 0x8C010000u, c.fpscr = rt::kFpscrDn;
        if (numbers % 64 >= 32) c.fpscr |= rt::kFpscrFr;
        // (0 and infinity, which the steps don't meet, now and then.)
        const uint32_t tangent_bits = numbers % 1024 == 5 ? (bits & 0x80000000u) : numbers % 1024 == 6 ? (bits & 0x80000000u) | 0x7F800000u : bits;
        c.fr[c.fpscr >> 21 & 1u][4] = tangent_bits;
        rt::Context other = c;
        const bool to_zero = numbers % 4 == 3, interrupts = numbers % 16 < 8;
        std::fesetround(to_zero ? FE_TOWARDZERO : FE_TONEAREST);
        g_seen.clear(), g_left_to_the_game = false;
        rt::g_irq_pending.store(interrupts);
        wheeler::arc_tangent(c, [](rt::Context& own) { g_left_to_the_game = true, plain(own); });
        const std::vector<uint32_t> seen = g_seen;
        uint32_t dead = rt::ld32(kStack - 4);
        rt::st32(kStack - 4, 0);
        g_seen.clear();
        rt::g_irq_pending.store(interrupts);
        plain(other);
        std::fesetround(FE_TONEAREST);
        if (std::memcmp(&c, &other, sizeof c) || seen != g_seen || dead != rt::ld32(kStack - 4)) {
            std::printf("arc tangent of %08X differs: %04X, %04X\n", tangent_bits, c.r[0], other.r[0]);
            for (size_t k = 0; k < sizeof c / 4; ++k)
                if (const uint32_t a = reinterpret_cast<const uint32_t*>(&c)[k], b = reinterpret_cast<const uint32_t*>(&other)[k]; a != b) std::printf("  context word %zu: %08X, %08X\n", k, a, b);
            return 1;
        }
        const double tangent = static_cast<double>(rt::f32(tangent_bits));
        const bool ordinary = tangent == 0.0 || std::isinf(tangent) || (std::fabs(tangent) > 1e-12 && std::fabs(tangent) < 1e12);
        if (ordinary && g_left_to_the_game) return std::printf("arc tangent of %08X was left to the game\n", bits), 1;
        if (ordinary) {
            const double units = std::atan(tangent) * 65536.0 / 6.283185307179586;
            const double off = std::fabs(static_cast<double>(static_cast<int16_t>(c.r[0])) - units);
            if (off > 1.5) return std::printf("arc tangent of %08X is off by %f\n", bits, off), 1;
        }
        ++numbers, native += !g_left_to_the_game;
        bits += step;
    } while (bits >= step);
    std::printf("arc tangent: %llu numbers the same, %llu natively\n", numbers, native);
    return 0;
}
