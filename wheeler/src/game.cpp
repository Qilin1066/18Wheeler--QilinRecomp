// 18 Wheeler hooks for the shared Dreamcast runtime.
#include "game.hpp"
#include "bios.hpp"
#include "console.hpp"
#include "game_places.hpp"
#include "graphics_settings.hpp"
#include "system.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cmath>
#include <optional>
#include <string_view>

namespace wheeler {

namespace rt = qilin::rt;

namespace {

// From wheeler.ini's [console] (dreamcast/src/video.cpp calls set_console before the game starts).
uint32_t g_language = 1;  // Shinobi's numbers: 0 Japanese, 1 English, 2 German, 3 French, 4 Spanish, 5 Italian
uint32_t g_sound = 0;     // 0 stereo, 1 mono
void (*g_save_sound_mode)(bool) = nullptr;

// Shinobi's settings library in 1ST_READ.BIN, as in MSR.BIN: the work area the game gives it is
// kept at 0x8C217B5C (GamePlaces::settings_work_area: the build's), and the queries fail (-1) without one. On the console each query first
// reads the settings block from flash memory (block 5 of partition 2, through 0x8C15F4E0) into
// the boot ROM's copy at 0x8C000078: the language is its byte 5 (0x8C00007D), the sound mode its
// byte 6 (0x8C00007E). The port's flash memory has no such block, so the lifted queries failed
// and the game (0x8C052080 keeps the language at 0x8C27354C) was always in English.
uint32_t g_work_area = 0;  // the build's (install_console_settings)
constexpr uint32_t kLanguageCopy = 0x8C00007Du, kSoundCopy = 0x8C00007Eu;

bool has_work_area() { return rt::ld32(g_work_area) != 0; }

// A query: the value through r4, r0 0; -1 for a null r4 or no work area (r4's word is 0 then,
// as the lifted code leaves it, unless r4 is null).
void answer(rt::Context& c, uint32_t copy, uint32_t value) {
    if (c.r[4] == 0) {
        c.r[0] = 0xFFFFFFFFu;
        return;
    }
    if (!has_work_area()) {
        rt::st32(c.r[4], 0);
        c.r[0] = 0xFFFFFFFFu;
        return;
    }
    rt::st8(copy, static_cast<uint8_t>(value));
    rt::st32(c.r[4], value);
    c.r[0] = 0;
}

// 0x8C15C0E0: the language (the game's set-up, 0x8C052080, asks for it once).
void get_language(rt::Context& c) { answer(c, kLanguageCopy, g_language); }

// 0x8C15C000: the sound mode (the same set-up: stereo when 0).
void get_sound_mode(rt::Context& c) { answer(c, kSoundCopy, g_sound); }

// 0x8C15BFA0: the game's sound option (0x8C060F2A, 0x8C060F48) sets the mode, r4 0 or 1, else
// -1. The console writes it to the boot ROM's copy and to flash memory; for the port the record
// is wheeler.ini (video.cpp saves it), so flash memory isn't written.
void set_sound_mode(rt::Context& c) {
    if (!has_work_area() || c.r[4] > 1) {
        c.r[0] = 0xFFFFFFFFu;
        return;
    }
    rt::st8(kSoundCopy, static_cast<uint8_t>(c.r[4]));
    g_sound = c.r[4];
    if (g_save_sound_mode) g_save_sound_mode(g_sound == 0);
    c.r[0] = 0;
}

}  // namespace

// The build's places (game_places.hpp): null for an unchecked build, which has no widescreen and
// whose interrupt entry isn't known.
const GamePlaces* g_places = nullptr;
uint32_t g_interrupt_entry = 0;

void install_console_settings(const GamePlaces& places) {
    g_work_area = places.settings_work_area;
    const std::array<rt::Provided, 3> natives{{
        {places.get_language, "Shinobi: the console's language", get_language},
        {places.get_sound_mode, "Shinobi: the console's sound mode", get_sound_mode},
        {places.set_sound_mode, "Shinobi: set the console's sound mode", set_sound_mode},
    }};
    rt::provide(natives);
}

void use_game_places(const GamePlaces* places, uint32_t interrupt_entry) {
    g_places = places;
    g_interrupt_entry = interrupt_entry;
}

void set_draw_distance(const GamePlaces& places, unsigned previous, unsigned multiplier) {
    if (!places.model_depth) return;
    const float old_scale = float(std::clamp(previous, 1u, kMaxDrawDistance));
    const float scale = float(std::clamp(multiplier, 1u, kMaxDrawDistance));

    // Keep the projection's far plane beyond the extended model cutoff.
    constexpr float kRaceModelDistance = 230.0f;
    const float far_plane = std::max(places.original_race_far, kRaceModelDistance * scale * 1.25f);
    rt::st32(places.race_far, std::bit_cast<uint32_t>(far_plane));
    rt::st32(places.offset_race_far, std::bit_cast<uint32_t>(far_plane));

    for (const auto& limit : places.draw_limits)
        rt::st32(limit.address, std::bit_cast<uint32_t>(limit.depth * scale));
    // Ten Versus view presets contain a -230 cutoff at the end of each 24-byte record.
    for (unsigned i = 0; i < places.view_depth_count; ++i)
        rt::st32(places.view_depth_table + i * 0x18u, std::bit_cast<uint32_t>(-kRaceModelDistance * scale));

    // Update cameras that already exist. Match only the scaled limits used by
    // the race and its views, since other scenes supply their own cutoff.
    const auto update_view = [old_scale, scale](uint32_t address) {
        const float current = std::bit_cast<float>(rt::ld32(address));
        for (const float depth : {-100.0f, -150.0f, -200.0f, -kRaceModelDistance}) {
            if (current == depth * old_scale) {
                rt::st32(address, std::bit_cast<uint32_t>(depth * scale));
                return;
            }
        }
    };
    update_view(places.model_depth);
    update_view(places.saved_model_depth);
    for (uint32_t i = 0; i < 4; ++i) {
        const uint32_t view = places.views + i * places.view_size;
        if (rt::ld32(view + 12) & 1u) update_view(view + 0x54u);
    }
}

std::optional<unsigned> parse_old_draw_distance(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == text.npos) return std::nullopt;
    text = text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
    unsigned distance = 0;
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, distance);
    if (result.ec != std::errc{} || result.ptr != end || distance < 1 || distance > kMaxDrawDistance) return std::nullopt;
    // The settings file takes 1, 2, 4, 8 or 16, as the menu offers them: anything between is
    // the next one down (3 was a draw distance the menu showed as "3x" and could not choose).
    unsigned power = 1;
    while (power * 2 <= distance) power *= 2;
    return power;
}

namespace {
unsigned g_applied_draw_distance = 1;  // what set_draw_distance last gave the game's places
}  // namespace

void apply_draw_distance(unsigned wanted) {
    if (!g_places || !g_places->model_depth) return;
    wanted = wanted >= 1 && wanted <= kMaxDrawDistance ? wanted : 1u;
    if (g_applied_draw_distance == wanted) return;
    // A blank can arrive during a mirror or split-screen pass. Let the guest
    // restore its main camera before replacing the active and saved limits.
    if (qilin::rt::ld32(g_places->in_views) != 0) return;
    set_draw_distance(*g_places, g_applied_draw_distance, wanted);
    g_applied_draw_distance = wanted;
}

}  // namespace wheeler

namespace dreamcast::game {

namespace rt = qilin::rt;

namespace {

void deliver_interrupt(rt::Context& c, uint32_t event) {
    // The build's (KnownBuild::interrupt_entry, 0x8C0040D4 on the European disc). Katana's
    // bootstrap attaches this entry to VBR+0x600 by way of a trampoline whose final word contains
    // the destination address; an unchecked build's is that word, whatever it is (and a stop at
    // once if the lift didn't find it).
    const bool trampoline = rt::in_ram(c.vbr + 0x614u);
    const uint32_t entry = wheeler::g_interrupt_entry ? wheeler::g_interrupt_entry : trampoline ? rt::ld32(c.vbr + 0x614u) : 0u;
    if (!trampoline || !entry || rt::ld32(c.vbr + 0x614u) != entry)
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

void set_console(unsigned language, bool stereo) {
    shinobi::set_bios_language(language);  // stops for anything but 0 to 5
    wheeler::g_language = language, wheeler::g_sound = stereo ? 0u : 1u;
}
// (English only is known of the USA disc: the player chooses another themselves.)
bool has_language(unsigned language) { return language == 1; }
void on_sound_mode(void (*save)(bool stereo)) { wheeler::g_save_sound_mode = save; }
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
// The places (wheeler::GamePlaces, the build's; the European disc's in brackets): the race
// camera's aspect (0x8C1CE918, 4/3 as built), 0x8C0529C0's saved copy restored into it
// (0x8C4AB080), the word that is 1 while 0x8C0757E0 sets each view's camera in turn (0x8C1EA69C),
// the views (0x8C54ECC4, 0x78 bytes each), and the culling planes 0x8C157AE0 sets (0x8C39F038:
// +0 cos and +8 sin of the horizontal half angle, +0x24 cos and +0x28 sin of the vertical one).
constexpr uint32_t kViewCount = 4;
float g_applied = 1.0f;  // what widen_to last gave the race camera

}  // namespace

// The last perspective set (the race's after its split-screen views): its
// horizontal half angle's tangent over the vertical's is its aspect.
float widening() {
    namespace rt = qilin::rt;
    const wheeler::GamePlaces* p = wheeler::g_places;
    if (!p) return 1.0f;  // an unchecked build: no widescreen
    const uint32_t kPlanes = p->planes;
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
    const wheeler::GamePlaces* p = wheeler::g_places;
    if (!p) return;  // an unchecked build: no widescreen
    const uint32_t kAspect = p->aspect, kSavedAspect = p->saved_aspect, kInViews = p->in_views;
    const uint32_t kViews = p->views, kViewSize = p->view_size;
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
        if ((rt::ld32(view + 12) & 8u) && width > 0.0f && height > 0.0f) {
            const bool mirror = flt(rt::ld32(view + 0x5C)) == 160.0f && flt(rt::ld32(view + 0x58)) == 0.0f &&
                                width == 320.0f && height == 96.0f;
            rt::st32(view + 0x6C, bits(width / height * (mirror ? 1.0f : target)));
        }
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
// the middle. For the race's layout, from the cab or the chase camera behind
// the truck: recognised by the mirror's left sprite at 160,0-416,96 or the
// speedometer's dial at 432,320-560,448. Versus, recognised by both players'
// dials, moves each player's pieces to their own view's corners. Any other
// scene keeps the HUD in the middle 4:3.
bool menu_scene() { return false; }
hud::Viewports hud_viewports(const ta::Scene& scene) {
    hud::Viewports out;
    if (!(widening() > 1.0f)) return out;
    // The race HUD, from the cab or from behind the truck: the mirror's left sprite (the cab's)
    // or the speedometer's dial (432,320-560,448, both views'). Versus: each player's dial in
    // their own view (450,54-578,182 above, 450,310-578,438 below).
    bool race = false, top_dial = false, bottom_dial = false;
    for (const ta::Strip& s : scene.strips(ta::kTranslucent)) {
        if (!s.sprite || s.count < 3 || size_t(s.first) + s.count > scene.vertices.size()) continue;
        const ta::Vertex* v = scene.vertices.data() + s.first;
        if (!(v[0].z >= 1e16f)) continue;
        float x0 = v[0].x, x1 = v[0].x, y0 = v[0].y, y1 = v[0].y;
        for (uint32_t k = 1; k < s.count; ++k)
            x0 = std::min(x0, v[k].x), x1 = std::max(x1, v[k].x), y0 = std::min(y0, v[k].y), y1 = std::max(y1, v[k].y);
        const auto at = [](float a, float b) { return std::fabs(a - b) <= 1.0f; };
        const auto is = [&](float left, float top, float right, float bottom) {
            return at(x0, left) && at(y0, top) && at(x1, right) && at(y1, bottom);
        };
        race = race || is(160.0f, 0.0f, 416.0f, 96.0f) || is(432.0f, 320.0f, 560.0f, 448.0f);
        top_dial = top_dial || is(450.0f, 54.0f, 578.0f, 182.0f);
        bottom_dial = bottom_dial || is(450.0f, 310.0f, 578.0f, 438.0f);
    }
    if (race) {
        out.player[0] = out.safe[0] = {0.0f, 0.0f, 640.0f, 480.0f};
        out.count = 1;
        out.minimum_depth = 1e16f;
        out.centred[0] = {160.0f, 0.0f, 320.0f, 96.0f};
        out.views[0] = out.centred[0];
        out.centred[1] = {192.0f, 304.0f, 240.0f, 64.0f};
    } else if (top_dial && bottom_dial) {
        // Versus: the game's two views (x 32, width 576; y 0 and 256, height 224, docs/startup.md),
        // each player's pieces to their own view's corners. The time and lap bar between the
        // views (with its 1P and 2P markers) stays in the middle.
        out.player[0] = out.safe[0] = {32.0f, 0.0f, 576.0f, 224.0f};
        out.player[1] = out.safe[1] = {32.0f, 256.0f, 576.0f, 224.0f};
        out.count = 2;
        out.minimum_depth = 1e16f;
        out.centred[0] = {96.0f, 190.0f, 448.0f, 104.0f};
    }
    return out;
}
bool frame_rate_choice() { return false; }
void set_frame_rate(unsigned, double) {}

}  // namespace dreamcast::game
