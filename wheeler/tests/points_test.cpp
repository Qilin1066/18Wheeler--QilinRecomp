// The native routine for the points of the scene's strips (wheeler/src/points.cpp): its vectors
// (SSE2, NEON) against the same file without them, on random strips of its three kinds, with
// denormalised, infinite and NaN numbers among them, in both rounding modes. Compared: every
// register at the return, each store queue sent, and what is read after each let-in interrupt
// (which changes the points here, so a load moved across one shows). No game files.
#include <bit>
#include <cfenv>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../src/points.hpp"
#include "guest.hpp"
#include "system.hpp"

namespace rt = qilin::rt;

namespace wheeler {
void place_points_scalar(rt::Context& c, rt::Body body);
}

#ifdef QILIN_POINTS_LIFTED
void lifted_points(rt::Context& c);  // (a local comparison with a disc's lifted code)
#endif

namespace {

constexpr uint32_t kRam = 0x8C000000u, kRamBytes = 0x24000u;
constexpr uint32_t kList = kRam + 0x100, kPoints = kRam + 0x20000, kPointCount = 512, kTable = kRam + 0x10000, kBase = kRam + 0x20;
std::vector<uint8_t> g_ram(kRamBytes);
std::vector<uint32_t> g_sent;  // what left the routine: queues, interrupts
uint32_t g_random = 1, g_interrupts = 0;
bool g_fell_back = false;
bool g_small = false;  // small numbers only: an index into the shine's table stays in memory here

uint32_t next() {
    g_random ^= g_random << 13, g_random ^= g_random >> 17, g_random ^= g_random << 5;
    return g_random;
}
void set(uint32_t at, uint32_t v) { std::memcpy(g_ram.data() + (at - kRam), &v, 4); }

uint32_t number(bool odd_ones) {
    if (odd_ones && next() % 8 == 0) {
        constexpr uint32_t kOdd[] = {0,           0x80000000u, 1,           0x80000001u, 0x007FFFFFu, 0x00800000u, 0x7F800000u, 0xFF800000u,
                                     0x7F800001u, 0x7FC00000u, 0xFFFFFFFFu, 0x7F7FFFFFu, 0x3F800000u, 0x00800001u, 0x20000000u, 0x9F800000u};
        return kOdd[next() % 16];
    }
    if (odd_ones && !g_small && next() % 16 == 0) return next();
    const float f = static_cast<float>(static_cast<int32_t>(next())) / 1073741824.0f;
    return std::bit_cast<uint32_t>(g_small || next() % 4 ? f : f * 700.0f);
}

void interrupt(rt::Context&) {
    ++g_interrupts;
    g_sent.push_back(0x1234u);
    set(kPoints + (g_interrupts * 28u % (kPointCount * 32u) & ~3u), 0x3F000000u + g_interrupts);
    rt::g_irq_pending.store(true);
}

// Strips at kList: whole ones, the points in place or further on.
void make_list(bool odd_ones) {
    uint32_t at = kList;
    const auto put = [&](uint32_t v) { set(at, v), at += 4; };
    const uint32_t strips = 1 + next() % 4;
    for (uint32_t strip = 0; strip < strips; ++strip) {
        const uint32_t points = 1 + next() % 9;
        put(points);
        for (uint32_t k = 0; k < points; ++k) {
            if (next() & 1u) {
                put(number(odd_ones) | 1u);
                for (unsigned n = 1; n < 8; ++n) put(number(odd_ones));
            } else {
                put(next() & 0x7FFFFFFEu);
                const uint32_t point = kPoints + next() % (kPointCount - 1) * 32;
                put(point - (at + 4));
            }
        }
        // After the last: another strip, or none, in each of the ways that says so.
        if (strip + 1 < strips) {
            put((next() & 0x7FFFFFFFu) | 128u);
        } else {
            const uint32_t end = next() % 3;
            put(end == 0 ? 0u : end == 1 ? next() | 0x80000000u : (next() & 0x7FFFFF7Fu) | 2u);
        }
    }
    for (unsigned k = 0; k < 16; ++k) put(next() & 0x00FFFFFEu);
}

struct Outcome {
    rt::Context c;
    std::vector<uint32_t> sent;
    std::vector<uint8_t> ram;
};

Outcome run(void (*f)(rt::Context&, rt::Body), const rt::Context& before, const std::vector<uint8_t>& ram) {
    g_ram = ram;
    rt::g_mem = g_ram.data() - kRam;
    g_sent.clear();
    g_interrupts = 0;
    std::memset(rt::g_store_queues, 0x55, sizeof rt::g_store_queues);
    rt::g_irq_pending.store(true);
    rt::g_irq_service = interrupt;
    Outcome o{before, {}, {}};
    f(o.c, [](rt::Context&) { g_fell_back = true; });
    uint32_t queues[16];
    std::memcpy(queues, rt::g_store_queues, sizeof queues);
    g_sent.insert(g_sent.end(), queues, queues + 16);
    o.sent = g_sent, o.ram = g_ram;
    return o;
}

bool same(const Outcome& a, const Outcome& b) { return !std::memcmp(&a.c, &b.c, sizeof a.c) && a.sent == b.sent && a.ram == b.ram; }

}  // namespace

// The parts of the runtime the routine calls.
namespace qilin::rt {
uint32_t bus_read(uint32_t, unsigned) { std::abort(); }
void bus_write(uint32_t a, uint32_t v, unsigned n) {
    if ((a & 0xFC000003u) != 0xE0000000u || n != 4) std::abort();
    std::memcpy(g_store_queues + (a & 0x3Cu), &v, 4);
}
void bus_store32(uint32_t a, uint32_t v) { bus_write(a, v, 4); }
void bus_store_pair(uint32_t a, uint32_t low, uint32_t high) { bus_write(a, low, 4), bus_write(a + 4, high, 4); }
void bus_flush_store_queue(uint32_t a, uint32_t) {
    uint32_t w[8];
    std::memcpy(w, g_store_queues + (a & 32u), 32);
    g_sent.push_back(a);
    g_sent.insert(g_sent.end(), w, w + 8);
}
void provide_wrappers(std::span<const Wrapper>) {}
}  // namespace qilin::rt

int main(int argc, char** argv) {
    const unsigned cases = argc > 1 ? static_cast<unsigned>(std::strtoul(argv[1], nullptr, 10)) : 6000;
    size_t queues = 0;
    for (unsigned n = 0; n < cases; ++n) {
        g_random = 0x9E3779B9u * (n + 1) | 1u;
        const bool odd_ones = n % 2;
        const uint32_t kind = n / 2 % 3;
        g_small = kind == 2;
        rt::g_mem = g_ram.data() - kRam;
        for (uint32_t a = kPoints; a < kPoints + kPointCount * 32; a += 4) set(a, number(odd_ones));
        for (uint32_t k = 0; k < 600; ++k) set(kTable + 4 * k, number(odd_ones));
        set(kBase, number(odd_ones)), set(kBase + 4, number(odd_ones));
        make_list(odd_ones);
        rt::Context c;
        for (uint32_t& r : c.r) r = next();
        for (auto& bank : c.fr)
            for (uint32_t& f : bank) f = number(odd_ones);
        c.r[4] = kList, c.r[6] = 0xE0000020u + next() % 64 * 32, c.r[13] = kBase, c.r[15] = kRam + 0x80;
        c.r[8] = kind == 0 ? 0u : kind == 1 ? next() | 1u : kTable;
        if (kind == 2 && next() % 2) {  // more of the shine: past the table's end is the product
            for (unsigned k = 8; k < 11; ++k) c.fr[0][k] = c.fr[1][k] = std::bit_cast<uint32_t>(static_cast<float>(next() % 400));
            for (uint32_t k = 0; k < 6000; ++k) set(kTable + 4 * k, number(odd_ones));
        }
        c.fpscr = rt::kFpscrDn | (next() % 2 ? rt::kFpscrFr : 0u);
        c.pr = 0x8C010000u;
        const bool toward_zero = n / 6 % 4 == 3;
        std::fesetround(toward_zero ? FE_TOWARDZERO : FE_TONEAREST);
        const std::vector<uint8_t> ram = g_ram;
        const Outcome vectors = run(wheeler::place_points, c, ram), scalar = run(wheeler::place_points_scalar, c, ram);
        bool equal = same(vectors, scalar);
#ifdef QILIN_POINTS_LIFTED
        const Outcome lifted = run([](rt::Context& x, rt::Body) { lifted_points(x); }, c, ram);
        equal = equal && same(vectors, lifted);
        const Outcome& other = same(vectors, scalar) ? lifted : scalar;
#else
        const Outcome& other = scalar;
#endif
        std::fesetround(FE_TONEAREST);
        if (!equal || g_fell_back) {
            std::printf("points: case %u (kind %u) differs%s\n", n, kind, g_fell_back ? ": not run natively" : "");
            const auto *a = reinterpret_cast<const uint32_t*>(&vectors.c), *b = reinterpret_cast<const uint32_t*>(&other.c);
            for (size_t k = 0; k < sizeof(rt::Context) / 4; ++k)
                if (a[k] != b[k]) std::printf("  context word %zu: %08X, %08X\n", k, a[k], b[k]);
            for (size_t k = 0; k < vectors.sent.size() && k < other.sent.size(); ++k)
                if (vectors.sent[k] != other.sent[k]) {
                    std::printf("  sent %zu of %zu, %zu: %08X, %08X\n", k, vectors.sent.size(), other.sent.size(), vectors.sent[k], other.sent[k]);
                    break;
                }
            return 1;
        }
        queues += vectors.sent.size();
    }
    std::printf("points: %u cases the same (%zu words sent)\n", cases, queues);
    return 0;
}
