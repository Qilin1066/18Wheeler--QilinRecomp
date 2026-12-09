// 18 Wheeler hooks for the shared Dreamcast runtime.
#include "game.hpp"
#include "bios.hpp"
#include "system.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace dreamcast::game {

namespace rt = qilin::rt;

namespace {

void deliver_interrupt(rt::Context& c, uint32_t event) {
    constexpr uint32_t entry = 0x8C0040D4u;
    // Katana's bootstrap attaches this entry to VBR+0x600 by way of a
    // trampoline whose final word contains the destination address.
    if (!rt::in_ram(c.vbr + 0x614u) || rt::ld32(c.vbr + 0x614u) != entry)
        throw rt::Stop{rt::Stop::Unsupported, c.pr, c.vbr + 0x600u};
    const rt::Context saved = c;
    c.sgr = c.r[15];
    c.ssr = rt::get_sr(c, c.t);
    c.spc = rt::kHostReturn;  // RTE resumes the host frame holding the interrupted code
    rt::set_sr(c, c.ssr | rt::kSrMd | rt::kSrRb | rt::kSrBl, entry);
    rt::bus_write(0xFF000028u, event, 4);
    rt::call_any_mode(c, entry, entry);
    if (c.ret != rt::kHostReturn || c.r[15] != saved.r[15])
        throw rt::Stop{rt::Stop::BadReturn, entry, c.ret};
    c = saved;
    rt::set_rounding(saved.fpscr);
}

}  // namespace

void graphics_interrupt(rt::Context& c) { deliver_interrupt(c, 0x320u); }

void system_bus_interrupt(rt::Context& c) { deliver_interrupt(c, 0x360u); }

void timer_interrupt(rt::Context& c, uint32_t intevt) {
    deliver_interrupt(c, intevt);
}

void set_console(unsigned language, bool) { wheeler::set_bios_language(language); }
void on_sound_mode(void (*)(bool)) {}
// The 3D camera widened for the screen (game.hpp). The game has no screen
// mode of its own: its perspective setup (0x8C157AE0: angle, aspect
// width/height, near, far) loads the projection into the matrix unit and
// sets the view's culling planes from the same aspect. The race camera
// (0x8C052AA0, 0x8C052B20) takes its aspect from kAspect, 4/3, and the
// split-screen views (0x8C0757E0) each from their record's +0x6C, their
// width over height (0x8C0754A0, 0x8C075560). A wider aspect keeps the
// vertical angle and widens the horizontal one, drawn into the same 640
// pixels: the renderer spreads it that much wider. The menus' own cameras
// (0x8C0719A6, 0x8C0A2734, 0x8C10A446) keep their constant 4/3.
namespace {

float flt(uint32_t v) { return std::bit_cast<float>(v); }
uint32_t bits(float f) { return std::bit_cast<uint32_t>(f); }

constexpr float kOwnAspect = 4.0f / 3.0f;
constexpr uint32_t kAspect = 0x8C1CE918u;      // the race camera's aspect (4/3 as built)
constexpr uint32_t kSavedAspect = 0x8C4AB080u; // 0x8C0529C0's saved copy, restored into kAspect
constexpr uint32_t kInViews = 0x8C1EA69Cu;     // 1 while 0x8C0757E0 sets each view's camera in turn
constexpr uint32_t kViews = 0x8C54ECC4u, kViewSize = 0x78u, kViewCount = 4;
// The culling planes 0x8C157AE0 sets: +0 cos and +8 sin of the horizontal
// half angle, +0x24 cos and +0x28 sin of the vertical one.
constexpr uint32_t kPlanes = 0x8C39F038u;
float g_applied = 1.0f;  // what widen_to last gave the race camera

}  // namespace

// The last perspective set (the race's after its split-screen views): its
// horizontal half angle's tangent over the vertical's is its aspect.
float widening() {
    namespace rt = qilin::rt;
    const float hc = flt(rt::ld32(kPlanes)), hs = flt(rt::ld32(kPlanes + 8));
    const float vc = flt(rt::ld32(kPlanes + 0x24)), vs = flt(rt::ld32(kPlanes + 0x28));
    if (!(hc > 0.0f && vc > 0.0f && vs > 0.0f && hs > 0.0f)) return 1.0f;
    const float widen = hs / hc * vc / vs / kOwnAspect;
    // The half angles are whole 1/65536 turns, so a narrow camera's comes
    // back a little off (the race camera's first, 0x3C, by 0.6%): taken as
    // the aspect it was set from, the race camera's or the menus' 4/3.
    const auto near = [widen](float to) { return std::fabs(widen - to) <= 0.02f * to; };
    if (!std::isfinite(widen) || near(1.0f)) return 1.0f;
    if (near(g_applied)) return g_applied;
    return widen;
}

void widen_to(float target) {
    namespace rt = qilin::rt;
    target = std::isfinite(target) ? std::clamp(target, 1.0f, 3.0f) : 1.0f;
    // Between views the game holds a view's aspect in kAspect and puts its own back after.
    if (rt::ld32(kInViews) != 0) return;
    g_applied = target;
    const uint32_t aspect = bits(kOwnAspect * target);
    rt::st32(kAspect, aspect);
    if (flt(rt::ld32(kSavedAspect)) > 0.0f) rt::st32(kSavedAspect, aspect);
    for (uint32_t k = 0; k < kViewCount; ++k) {
        const uint32_t view = kViews + k * kViewSize;
        const float width = flt(rt::ld32(view + 0x60)), height = flt(rt::ld32(view + 0x64));
        if ((rt::ld32(view + 12) & 8u) && width > 0.0f && height > 0.0f)
            rt::st32(view + 0x6C, bits(width / height * target));
    }
}
// The game has no movies: no movie player in its program and no movie on the disc (its six AFS
// archives are models, stages, sprites, sound and streamed music); its attract demo is drawn live.
bool movie_playing() { return false; }

// HUD placement (dreamcast/src/hud.hpp). In the cab, the race HUD's corner
// pieces move out to the wide screen's corners, keeping the game's margins:
// the destination and time limit, the load and pay, the speedometer and
// gears. All of them are sprites in front (z 1e17 to 1.25e17); a lens flare's
// rings, at the far plane, aren't HUD (minimum_depth). Two pieces at the HUD's
// depth stay where the game draws them: the mirror (x 160-480, y 0-96),
// which touches both top panels, and SHIFT UP! (192-432, 304-368), which
// touches the speedometer; either would join the corners into one group in
// the middle. Only for the cab's layout, recognised by its mirror's left
// sprite at 160,0-416,96: any other view keeps the HUD in the middle 4:3.
bool menu_scene() { return false; }
hud::Viewports hud_viewports(const ta::Scene& scene) {
    hud::Viewports out;
    if (!(widening() > 1.0f)) return out;
    bool cab = false;
    for (const ta::Strip& s : scene.strips(ta::kTranslucent)) {
        if (!s.sprite || s.count < 3 || size_t(s.first) + s.count > scene.vertices.size()) continue;
        const ta::Vertex* v = scene.vertices.data() + s.first;
        float x0 = v[0].x, x1 = v[0].x, y0 = v[0].y, y1 = v[0].y;
        for (uint32_t k = 1; k < s.count; ++k)
            x0 = std::min(x0, v[k].x), x1 = std::max(x1, v[k].x), y0 = std::min(y0, v[k].y), y1 = std::max(y1, v[k].y);
        const auto at = [](float a, float b) { return std::fabs(a - b) <= 1.0f; };
        if (at(x0, 160.0f) && at(y0, 0.0f) && at(x1, 416.0f) && at(y1, 96.0f) && v[0].z >= 1e16f) {
            cab = true;
            break;
        }
    }
    if (!cab) return out;
    out.player[0] = out.safe[0] = {0.0f, 0.0f, 640.0f, 480.0f};
    out.count = 1;
    out.minimum_depth = 1e16f;
    out.centred[0] = {160.0f, 0.0f, 320.0f, 96.0f};
    out.centred[1] = {192.0f, 304.0f, 240.0f, 64.0f};
    return out;
}
bool frame_rate_choice() { return false; }
void set_frame_rate(unsigned, double) {}

}  // namespace dreamcast::game
