// The routine that places the points of the scene's strips (0x8C137670 on the European disc), the
// busiest one of the game while driving, written with the host's vectors.
//
// It reads a list of strips. r4: a count of points, then for each point a word of flags and either
// the point itself (bit 0 set) or how far on it lies; after the count's last point the word says
// whether another strip follows (above 0, bit 7 set) with the next count. A point is 32 bytes:
// position, normal, texture coordinates. Each is taken through the matrix (XF), divided by its
// depth and written to the store queue at r6 as a vertex for the picture's list, `pref` sending it.
// Three kinds, by r8:
//   odd                 no light: the vertex's two colour words are 1 and 0;
//   0                   the light (FR12-FR15: its direction and the ambient part) by the normal,
//                       with the pair at r13 (the factor and what is added);
//   any other (a table) the same, and a shine: the half-way vector in FR8-FR10 by the normal picks
//                       an entry of the table at r8.
//
// What the lifted code does one register at a time, kept in FPSCR's bank in memory, is four at a
// time here, and the matrix is made ready once. Everything else is the same, and must be: each
// result's bits (guest.hpp's rules: the sums in double, a denormalised number zero, the default
// NaN), the order of what reaches memory, every point where interrupts are let in (an exact run's
// time, dreamcast/src/clock.hpp, counts those), and all registers at the return.
#include "points.hpp"

#include <array>
#include <cstring>

#include "game_places.hpp"
#include "system.hpp"

namespace wheeler {

namespace rt = qilin::rt;

// (The test, wheeler/tests/points_test.cpp, compiles this file a second time without vectors and
// compares the two.)
#ifdef QILIN_POINTS_SCALAR
#undef QILIN_FTRV_SSE2
#undef QILIN_FTRV_NEON
#define place_points place_points_scalar
#endif

namespace {

constexpr uint32_t kOne = 0x3F800000u;
constexpr uint32_t kTableTop = 309;  // the shine's table: its last index (0x7F + 0x7F + 0x37)

// ---- four registers at once ----

#if defined(QILIN_FTRV_SSE2)
using Four = __m128;
using Half = __m128d;
inline Four four(const uint32_t* w) { return _mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i*>(w))); }
inline void store(uint32_t* w, Four v) { _mm_storeu_si128(reinterpret_cast<__m128i*>(w), _mm_castps_si128(v)); }
inline Four flushed(Four v) { return _mm_castsi128_ps(rt::flush4(_mm_castps_si128(v))); }
// A result as the SH-4 leaves it (rt::out).
inline Four result(Four v) {
    const __m128i nan = _mm_castps_si128(_mm_cmpunord_ps(v, v));
    return _mm_castsi128_ps(_mm_or_si128(_mm_andnot_si128(nan, rt::flush4(_mm_castps_si128(v))),
                                         _mm_and_si128(nan, _mm_set1_epi32(static_cast<int>(rt::kDefaultNan)))));
}
inline Half low(Four v) { return _mm_cvtps_pd(v); }
inline Half high(Four v) { return _mm_cvtps_pd(_mm_movehl_ps(v, v)); }
inline Half times(Half a, Half b) { return _mm_mul_pd(a, b); }
inline Half plus(Half a, Half b) { return _mm_add_pd(a, b); }
inline Four rounded(Half lo, Half hi) { return _mm_movelh_ps(_mm_cvtpd_ps(lo), _mm_cvtpd_ps(hi)); }
template <int K>
inline Half lane_twice(Four v) {
    return _mm_cvtps_pd(_mm_shuffle_ps(v, v, _MM_SHUFFLE(K, K, K, K)));
}
// 1 / v[0], in all four.
inline Four inverse(Four v) { return result(_mm_div_ps(_mm_set1_ps(1.0f), _mm_shuffle_ps(v, v, _MM_SHUFFLE(0, 0, 0, 0)))); }
// v[0], v[1] * i, v[2] * i, i.
inline Four divided(Four v, Four i) {
    const Four p = result(_mm_mul_ps(v, i));
    return _mm_shuffle_ps(_mm_move_ss(p, v), _mm_shuffle_ps(p, i, _MM_SHUFFLE(0, 0, 2, 2)), _MM_SHUFFLE(2, 0, 1, 0));
}
inline Four last_of(Four v) { return _mm_shuffle_ps(v, v, _MM_SHUFFLE(3, 3, 3, 3)); }
// v[0], v[1], v[2], i.
inline Four with_last(Four v, Four i) { return _mm_shuffle_ps(v, _mm_shuffle_ps(v, i, _MM_SHUFFLE(0, 0, 2, 2)), _MM_SHUFFLE(2, 0, 1, 0)); }
#elif defined(QILIN_FTRV_NEON)
using Four = float32x4_t;
using Half = float64x2_t;
inline Four four(const uint32_t* w) { return vreinterpretq_f32_u32(vld1q_u32(w)); }
inline void store(uint32_t* w, Four v) { vst1q_u32(w, vreinterpretq_u32_f32(v)); }
inline Four flushed(Four v) { return vreinterpretq_f32_u32(rt::flush4(vreinterpretq_u32_f32(v))); }
inline Four result(Four v) {
    return vreinterpretq_f32_u32(vbslq_u32(vceqq_f32(v, v), rt::flush4(vreinterpretq_u32_f32(v)), vdupq_n_u32(rt::kDefaultNan)));
}
inline Half low(Four v) { return vcvt_f64_f32(vget_low_f32(v)); }
inline Half high(Four v) { return vcvt_high_f64_f32(v); }
inline Half times(Half a, Half b) { return vmulq_f64(a, b); }
inline Half plus(Half a, Half b) { return vaddq_f64(a, b); }
inline Four rounded(Half lo, Half hi) { return vcvt_high_f32_f64(vcvt_f32_f64(lo), hi); }
template <int K>
inline Half lane_twice(Four v) {
    return vcvt_f64_f32(vdup_laneq_f32(v, K));
}
inline Four inverse(Four v) { return result(vdivq_f32(vdupq_n_f32(1.0f), vdupq_laneq_f32(v, 0))); }
inline Four last_of(Four v) { return vdupq_laneq_f32(v, 3); }
inline Four with_last(Four v, Four i) { return vcopyq_laneq_f32(v, 3, i, 3); }
inline Four divided(Four v, Four i) { return with_last(vcopyq_laneq_f32(result(vmulq_f32(v, i)), 0, v, 0), i); }
#else
struct Four {
    uint32_t w[4];
};
struct Half {
    double a, b;
};
inline double wide(uint32_t b) { return static_cast<double>(rt::f32(b)); }
inline Four four(const uint32_t* w) { return {{w[0], w[1], w[2], w[3]}}; }
inline void store(uint32_t* w, Four v) { std::memcpy(w, v.w, 16); }
inline Four flushed(Four v) { return {{rt::flush(v.w[0]), rt::flush(v.w[1]), rt::flush(v.w[2]), rt::flush(v.w[3])}}; }
inline Four result(Four v) { return {{rt::out(rt::f32(v.w[0])), rt::out(rt::f32(v.w[1])), rt::out(rt::f32(v.w[2])), rt::out(rt::f32(v.w[3]))}}; }
inline Half low(Four v) { return {wide(v.w[0]), wide(v.w[1])}; }
inline Half high(Four v) { return {wide(v.w[2]), wide(v.w[3])}; }
inline Half times(Half a, Half b) { return {a.a * b.a, a.b * b.b}; }
inline Half plus(Half a, Half b) { return {a.a + b.a, a.b + b.b}; }
inline Four rounded(Half lo, Half hi) {
    const auto single = [](double d) { return rt::b32(static_cast<float>(d)); };
    return {{single(lo.a), single(lo.b), single(hi.a), single(hi.b)}};
}
template <int K>
inline Half lane_twice(Four v) {
    return {wide(v.w[K]), wide(v.w[K])};
}
inline Four inverse(Four v) {
    const uint32_t i = rt::fdiv(kOne, v.w[0]);
    return {{i, i, i, i}};
}
inline Four last_of(Four v) { return {{v.w[3], v.w[3], v.w[3], v.w[3]}}; }
inline Four with_last(Four v, Four i) { return {{v.w[0], v.w[1], v.w[2], i.w[3]}}; }
inline Four divided(Four v, Four i) { return {{v.w[0], rt::fmul(v.w[1], i.w[1]), rt::fmul(v.w[2], i.w[2]), i.w[3]}}; }
#endif

// The matrix, its elements in double; its last column is only ever multiplied by 1.
struct Matrix {
    Half lo[4], hi[4];
    explicit Matrix(const uint32_t* xf) {
        for (unsigned k = 0; k < 4; ++k) {
            const Four column = flushed(four(xf + 4 * k));
            lo[k] = low(column), hi[k] = high(column);
        }
    }
    // ftrv of (v[0], v[1], v[2], 1).
    Four operator()(Four v) const {
        v = flushed(v);
        const Half x = lane_twice<0>(v), y = lane_twice<1>(v), z = lane_twice<2>(v);
        return result(rounded(plus(plus(plus(times(lo[0], x), times(lo[1], y)), times(lo[2], z)), lo[3]),
                              plus(plus(plus(times(hi[0], x), times(hi[1], y)), times(hi[2], z)), hi[3])));
    }
};

// ---- one register at a time ----
// (Bits, as the context has them. `clean`: a result, so not denormalised: no operand's flush.)

inline uint32_t out(float f) {
    const uint32_t b = rt::b32(f);
    if ((((b >> 23) + 1u) & 0xFFu) <= 1u) [[unlikely]] return rt::out(f);  // 0, denormalised, infinite, NaN
    return b;
}
inline uint32_t add_clean(uint32_t n, uint32_t m) { return out(rt::f32(n) + rt::f32(m)); }
inline uint32_t add(uint32_t n, uint32_t m) { return add_clean(rt::in(n), rt::in(m)); }
inline uint32_t less_itself(uint32_t n) { return out(rt::f32(rt::in(n)) - rt::f32(rt::in(n))); }
// fmac with 0 to add: the product, rounded once; one of zeros is 0, and one too small a zero of its
// own sign. (std::fma is a call on x86-64.)
inline uint32_t product_and_0(uint32_t n, uint32_t clean) {
    const float a = rt::f32(rt::in(n)), b = rt::f32(clean), p = a * b;
    if (p == 0.0f) [[unlikely]] return a == 0.0f || b == 0.0f ? 0u : rt::b32(p);
    return out(p);
}
inline bool above_0(uint32_t clean) { return rt::f32(clean) > 0.0f; }

// A vector for fipr, in double.
struct Direction {
    double x, y, z, w;
    Direction(uint32_t a, uint32_t b, uint32_t c, uint32_t d) : x(wide(a)), y(wide(b)), z(wide(c)), w(wide(d)) {}
    static double wide(uint32_t b) { return static_cast<double>(rt::f32(rt::in(b))); }
    uint32_t by(uint32_t a, uint32_t b, uint32_t clean_c, uint32_t clean_d) const {
        return out(static_cast<float>(x * wide(a) + y * wide(b) + z * static_cast<double>(rt::f32(clean_c)) +
                                      w * static_cast<double>(rt::f32(clean_d))));
    }
};

// ---- memory ----

struct Pair {
    uint32_t a, b;
};
inline Pair pair_at(uint32_t at) {
    uint32_t w[2];
    rt::ld_pair(at, w, 0);
    return {w[0], w[1]};
}
inline Four four_at(uint32_t at) {
    uint32_t w[4];
    if (rt::in_ram(at) && rt::in_ram(at + 8)) [[likely]] {
        std::memcpy(w, rt::g_mem + at, 16);
    } else {
        rt::ld_pair(at, w, 0);
        rt::ld_pair(at + 8, w, 2);
    }
    return four(w);
}

// The store queue of the vertex at `at` (32 bytes, aligned). Past the queues' addresses the words
// go where the lifted code's would, in its order.
inline bool in_queues(uint32_t at) { return (at & 0xFC000000u) == 0xE0000000u; }
inline void put(uint32_t at, uint32_t offset, Pair v) {
    if (in_queues(at)) [[likely]] {
        std::memcpy(rt::g_store_queues + (at & 32u) + offset, &v, 8);
    } else {
        rt::st32(at + offset, v.a);
        rt::st32(at + offset + 4, v.b);
    }
}
// The vertex's place, the divided position over its depth, and its first word.
inline void put_place(uint32_t at, uint32_t word, Four v) {
    uint32_t w[4];
    store(w, v);
    if (in_queues(at)) [[likely]] {
        w[0] = word;
        std::memcpy(rt::g_store_queues + (at & 32u), w, 16);
    } else {
        for (const uint32_t k : {2u, 3u, 0u, 1u}) rt::st32(at + 4 * k, w[k]);
        rt::st32(at, word);
    }
}
inline uint32_t halved(uint32_t a) { return static_cast<uint32_t>(static_cast<int32_t>(a) >> 1); }

// What the three kinds share: the registers they keep.
struct Run {
    rt::Context& c;
    uint8_t* const mem = rt::g_mem;
    uint32_t* const fr;
    const Matrix matrix;
    uint32_t r0 = 0, r1, r2 = 0, r3, r4, r5, r14 = 0;
    uint32_t at;           // the vertex's store queue
    Four a, b;             // FR4-FR7 and FR8-FR11: a point each, in turn
    Pair uv{};             // FR0, FR1
    uint32_t fr2 = 0, fr3 = 0;

    explicit Run(rt::Context& context)
        : c(context), fr(c.fr[c.fpscr >> 21 & 1u]), matrix(c.fr[1u ^ (c.fpscr >> 21 & 1u)]), r1(c.r[1]), r3(rt::ld32(c.r[4])), r4(c.r[4] + 4),
          r5(c.r[5]), at(c.r[6]), a(four(fr + 4)), b(four(fr + 8)) {
        c.fpscr ^= rt::kFpscrSz;  // (as an interrupt finds it)
        // The first point: here, or as far on as the second word says.
        r0 = rt::ld32(mem, r4);
        r14 = r4;
        r4 += 32;
        if (!(r0 & 1u)) {
            r14 = rt::ld32(mem, r14 + 4);
            r4 -= 24;
            r14 += r4;
        }
    }
    uint32_t word() {
        const uint32_t v = rt::ld32(mem, r4);
        r4 += 4;
        return v;
    }
    // Where a point is, from its flags (r0) and the word after them.
    uint32_t place(uint32_t distance) {
        if (r0 & 1u) {
            r4 += 24;
            return r4 - 32;
        }
        return distance + r4;
    }
    void interrupts() { QILIN_POLL_IRQ(c.r[15]); }
    void leave() {
        c.r[0] = r0, c.r[1] = r1, c.r[2] = r2, c.r[3] = r3, c.r[4] = r4, c.r[5] = r5, c.r[6] = at + 32, c.r[14] = r14;
        fr[0] = uv.a, fr[1] = uv.b, fr[2] = fr2, fr[3] = fr3;
        store(fr + 4, a), store(fr + 8, b);
        c.fpscr ^= rt::kFpscrSz;
        c.ret = c.pr;
    }
};

// ---- no light ----

// A point: `now` is placed and read to its texture coordinates, `next` is read. False after the last.
template <bool First>
inline bool plain_point(Run& s, Four& now, Four& next) {
    if constexpr (First) s.interrupts();
    const Four depth = inverse(now);
    --s.r3;
    s.r0 = s.word();
    s.r14 = s.word();
    s.r2 = s.at + 24;
    if (s.r3 == 0) {
        s.r2 = s.word();
        const bool more = static_cast<int32_t>(s.r0) > 0;
        if (more) s.r3 = s.r14;
        if (!more || !(s.r0 & 128u)) {
            now = with_last(now, depth);
            return false;
        }
        s.r0 = s.r2;
        s.r2 = halved(s.at + 24);
        s.r14 = s.word();
    }
    s.r14 = s.place(s.r14);
    s.interrupts();
    next = four_at(s.r14);
    s.r14 += 24;
    rt::pref(s.r4 + 32, First ? 0x8C1376C8u : 0x8C137704u);
    now = divided(now, depth);
    put(s.at, 16, s.uv);
    next = s.matrix(next);
    put_place(s.at, s.r2, now);
    s.uv = pair_at(s.r14);
    rt::pref(s.at, First ? 0x8C1376E4u : 0x8C137720u);
    s.at += 32;
    s.r5 += 32;
    return true;
}

void plain(rt::Context& c) {
    // Both queues' colour words, once: nothing else writes them until the end.
    const uint32_t first = c.r[6];
    Run s(c);
    s.fr2 = kOne, s.fr3 = 0;
    put(first - 32, 24, {kOne, 0});
    put(first, 24, {kOne, 0});
    s.a = s.matrix(four_at(s.r14));
    s.r14 += 24;
    s.uv = pair_at(s.r14);
    for (;;) {
        if (!plain_point<true>(s, s.a, s.b)) break;
        if (!plain_point<false>(s, s.b, s.a)) {
            s.a = s.b;
            break;
        }
    }
    s.r4 += 44;
    rt::pref(s.r4, 0x8C137782u);
    s.r4 -= 48;
    s.r2 = halved(s.at + 24);
    s.a = divided(s.a, last_of(s.a));
    put(s.at, 16, s.uv);
    s.r4 -= 8;
    s.r5 += 32;
    put_place(s.at, s.r2, s.a);
    rt::pref(s.at, 0x8C13779Cu);
    c.t = 0;
    s.leave();
}

// ---- light ----

// The colour words from the light on the normal (`dot`, FR3): FR2 the ambient part and what of the
// light is above 0, FR3 that and r13's second number times its first. (FR0 and FR1 on the way.)
inline void lit(Run& s, uint32_t ambient, uint32_t dot, Pair& base) {
    base = pair_at(s.c.r[13]);
    s.fr2 = above_0(dot) ? add(ambient, dot) : ambient;
    base.b = add(base.b, s.fr2);
    s.fr3 = product_and_0(base.a, base.b);
}

struct Light {
    const Direction direction;
    const uint32_t ambient;  // FR15, which goes through FPUL
    explicit Light(const uint32_t* fr) : direction(fr[12], fr[13], fr[14], fr[15]), ambient(fr[15]) {}
};

// As plain_point; `now_at`: where the point's texture coordinates are, `next_at`: the next point.
// s.uv has the normal's second and third numbers, FR2 its first.
template <bool First>
inline bool lit_point(Run& s, const Light& light, Four& now, Four& next, uint32_t& now_at, uint32_t& next_at) {
    if constexpr (First) s.interrupts();
    s.r0 = s.word();
    --s.r3;
    next_at = s.word();
    const uint32_t dot = light.direction.by(s.uv.a, s.uv.b, s.fr2, s.fr3);
    const Four depth = inverse(now);
    if (s.r3 == 0) {
        const bool more = static_cast<int32_t>(s.r0) > 0;
        if (more) s.r3 = next_at;
        if (!more || !(s.r0 & 128u)) {
            now = with_last(now, depth);
            s.fr3 = dot;
            return false;
        }
        s.r0 = s.word();
        s.r2 = halved(s.at + 32);
        next_at = s.word();
    }
    next_at = s.place(next_at);
    s.interrupts();
    Pair base;
    next = four_at(next_at);
    lit(s, light.ambient, dot, base);
    rt::pref(s.r4 + 32, First ? 0x8C1377F6u : 0x8C137856u);
    const Pair uv = pair_at(now_at);
    const uint32_t normal = rt::ld32(s.mem, next_at + 12);
    next_at += 16;
    put(s.at, 24, {s.fr2, s.fr3});
    s.fr2 = add(less_itself(s.fr2), normal);
    put(s.at, 16, uv);
    now = divided(now, depth);
    s.uv = pair_at(next_at);
    next_at += 8;
    s.r5 += 32;
    put_place(s.at, s.r2, now);
    next = s.matrix(next);
    s.fr3 = less_itself(s.fr3);
    s.r2 = s.at;
    rt::pref(s.at, First ? 0x8C13782Au : 0x8C137886u);
    s.at += 32;
    return true;
}

void lit_points(rt::Context& c) {
    Run s(c);
    const Light light(s.fr);
    s.r2 = s.at + 32;
    s.a = four_at(s.r14);
    s.fr2 = add(0, rt::ld32(s.mem, s.r14 + 12));
    s.fr3 = 0;
    s.uv = pair_at(s.r14 + 16);
    s.r14 += 24;
    s.a = s.matrix(s.a);
    for (;;) {
        if (!lit_point<true>(s, light, s.a, s.b, s.r14, s.r1)) {
            s.r1 = s.r14;
            break;
        }
        if (!lit_point<false>(s, light, s.b, s.a, s.r1, s.r14)) {
            s.a = s.b;
            break;
        }
    }
    s.r4 += 48;
    rt::pref(s.r4, 0x8C1378E4u);
    s.r4 -= 48;
    Pair base;
    lit(s, light.ambient, s.fr3, base);
    const Pair uv = pair_at(s.r1);
    s.uv = base;
    s.a = divided(s.a, last_of(s.a));
    put(s.at, 24, {s.fr2, s.fr3});
    put(s.at, 16, uv);
    s.r2 = halved(s.at + 16);
    s.r5 += 32;
    s.r4 -= 8;
    put_place(s.at, s.r2, s.a);
    rt::pref(s.at, 0x8C137916u);
    c.t = 0;
    c.fpul = light.ambient;
    s.leave();
    s.fr[10] = uv.a, s.fr[11] = uv.b;
}

// ---- light and shine ----

void shining(rt::Context& c) {
    Run s(c);
    const Light light(s.fr);
    const uint32_t table = c.r[8];
    const Direction half_way(s.fr[8], s.fr[9], s.fr[10], 0);
    uint32_t shine = 0, r7 = 0, fpul = 0;
    s.r2 = kTableTop;
    Pair first = pair_at(s.r14);  // the position's first two numbers
    s.r14 += 8;
    for (;;) {
        s.interrupts();
        const Pair second = pair_at(s.r14);
        r7 = s.at - 32;
        s.fr2 = add(0, second.b);
        s.r5 += 32;
        const Pair normal = pair_at(s.r14 + 8);
        s.r14 += 16;
        const uint32_t place[4] = {first.a, first.b, second.a, kOne};
        s.a = s.matrix(four(place));
        --s.r3;
        s.r0 = s.word();
        s.r1 = s.r14;
        const uint32_t dot = light.direction.by(normal.a, normal.b, s.fr2, 0);
        const Four depth = inverse(s.a);
        bool here;  // the next point is here, and not further on
        if (s.r3 == 0) {
            r7 = halved(s.at + 32);
            if (static_cast<int32_t>(s.r0) > 0 && (s.r0 & 128u)) {
                s.r3 = s.word();
                s.r0 = s.word();
                s.r14 = s.word();
                here = s.r0 & 1u;
            } else {
                s.interrupts();
                s.r4 -= 28;
                here = true;
            }
        } else {
            s.r14 = s.word();
            here = s.r0 & 1u;
        }
        if (!here) rt::pref(s.r4, 0x8C137964u);
        s.interrupts();
        if (here) {
            s.r4 += 24;
            s.r14 = s.r4 - 32;
        } else {
            s.r14 += s.r4;
        }
        shine = half_way.by(normal.a, normal.b, s.fr2, dot);
        Pair base = pair_at(c.r[13]);
        rt::pref(here ? s.r4 : s.r14, here ? 0x8C137994u : 0x8C137970u);
        fpul = light.ambient;
        if (above_0(dot)) {
            s.fr2 = add(light.ambient, dot);
            fpul = rt::ftrc_s(shine);
            base.b = add(base.b, s.fr2);
            s.r0 = fpul << 2;
            if (static_cast<int32_t>(fpul) > static_cast<int32_t>(s.r2)) {
                s.fr3 = rt::ld32(s.mem, s.r0 + table);
                if (above_0(base.b)) s.fr3 = rt::fmac(base.a, base.b, s.fr3);
            } else {
                s.fr3 = product_and_0(base.a, base.b);
            }
        } else {
            s.fr2 = light.ambient;
            base.b = add(base.b, s.fr2);
            s.fr3 = product_and_0(base.a, base.b);
        }
        s.uv = pair_at(s.r1);
        s.a = divided(s.a, depth);
        put(s.at, 24, {s.fr2, s.fr3});
        put(s.at, 16, s.uv);
        put_place(s.at, r7, s.a);
        if (s.r3 == 0) break;
        first = pair_at(s.r14);
        s.r14 += 8;
        rt::pref(s.at, 0x8C1379D6u);
        s.at += 32;
    }
    rt::pref(s.at, 0x8C1379D6u);
    c.t = 1;
    c.fpul = fpul;
    c.r[7] = r7;
    s.leave();
    s.fr[11] = shine;
}

}  // namespace

void place_points(rt::Context& c, rt::Body body) {
    // The usual: vertices into the store queues, single precision. Anything else as lifted.
    const uint32_t to = c.r[6];
    if (to < 0xE0000020u || to >= 0xE2000000u || to % 32 || (c.fpscr & (rt::kFpscrPr | rt::kFpscrSz))) return body(c);
    const uint32_t kind = c.r[8];
    if (kind == 0) return lit_points(c);
    if (kind & 1u) return plain(c);
    shining(c);
}

#ifndef QILIN_POINTS_SCALAR
void install_points(const GamePlaces& places) {
    if (!places.place_points) return;
    static std::array<rt::Wrapper, 1> wrappers{{{0, "18 Wheeler: the points of the scene's strips", place_points}}};
    wrappers[0].entry = places.place_points;
    rt::provide_wrappers(wrappers);
}
#endif

}  // namespace wheeler
