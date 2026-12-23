// 18 Wheeler's side of the shared Dreamcast code (wheeler/src/game.cpp), with no lifted code and
// no disc: the race camera's widening for wide screens (widen_to and widening, over the guest
// memory the game keeps its cameras in; docs/startup.md, "Widescreen"), the cab view's HUD
// placement (hud_viewports), the interrupt entry's check, and the known build's table entries
// main.cpp relies on.
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <string_view>
#include <utility>

#include "../src/console.hpp"
#include "../src/graphics_settings.hpp"
#include "bootfile.hpp"
#include "game_places.hpp"
#include "game.hpp"
#include "guest.hpp"
#include "identify.hpp"
#include "memory.hpp"
#include "system.hpp"
#include "ta.hpp"

namespace rt = qilin::rt;
namespace game = dreamcast::game;

// The tables `qilin lift` generates, for dispatch.cpp: none here.
namespace qilin::rt {
extern const FnEntry g_functions[] = {{0, nullptr, false, false}};
extern const size_t g_function_count = 0;
extern const char g_lifted_sha256[] = "";
extern const JumpSiteEntry g_jump_sites[] = {{0, nullptr}};
extern const size_t g_jump_site_count = 0;
}  // namespace qilin::rt

// game.cpp's set_console hands the language to the boot ROM's settings (shinobi/src/bios.cpp),
// which these tests don't hold: the console's flash memory is the host layer's.
namespace shinobi {
void set_bios_language(unsigned) {}
}  // namespace shinobi

namespace {

int g_failures = 0;

void check(bool ok, const char* what, int line) {
    if (ok) return;
    std::fprintf(stderr, "game_test.cpp:%d: %s\n", line, what);
    ++g_failures;
}
#define CHECK(x) check((x), #x, __LINE__)

// The guest addresses game.cpp reads and writes (its constants, as the game has them).
constexpr uint32_t kAspect = 0x8C1CE918u;
constexpr uint32_t kSavedAspect = 0x8C4AB080u;
constexpr uint32_t kInViews = 0x8C1EA69Cu;
constexpr uint32_t kViews = 0x8C54ECC4u, kViewSize = 0x78u;
constexpr uint32_t kPlanes = 0x8C39F038u;
constexpr float kOwnAspect = 4.0f / 3.0f;

float ldf(uint32_t a) { return std::bit_cast<float>(rt::ld32(a)); }
void stf(uint32_t a, float f) { rt::st32(a, std::bit_cast<uint32_t>(f)); }
bool about(float a, float b) { return std::fabs(a - b) <= 1e-4f * std::fabs(b); }

// The culling planes the perspective setup (0x8C157AE0) leaves for a camera of this aspect (width
// over height): the horizontal half angle's tangent is the vertical's times the aspect.
void set_planes(float aspect) {
    const float vertical = 0.5f, horizontal = std::atan(std::tan(vertical) * aspect);
    stf(kPlanes, std::cos(horizontal));
    stf(kPlanes + 8, std::sin(horizontal));
    stf(kPlanes + 0x24, std::cos(vertical));
    stf(kPlanes + 0x28, std::sin(vertical));
}

void test_widen_to() {
    // Each view's record: flag bit 3 at +12 says its +0x6C (width over height) is in use.
    const auto view = [](uint32_t k) { return kViews + k * kViewSize; };
    rt::st32(view(0) + 12, 8u), stf(view(0) + 0x60, 320.0f), stf(view(0) + 0x64, 240.0f);
    rt::st32(view(1) + 12, 0u), stf(view(1) + 0x60, 320.0f), stf(view(1) + 0x64, 240.0f), stf(view(1) + 0x6C, 7.0f);
    rt::st32(view(2) + 12, 8u), stf(view(2) + 0x60, 320.0f), stf(view(2) + 0x64, 0.0f), stf(view(2) + 0x6C, 7.0f);
    rt::st32(view(3) + 12, 8u), stf(view(3) + 0x5C, 160.0f), stf(view(3) + 0x58, 0.0f);
    stf(view(3) + 0x60, 320.0f), stf(view(3) + 0x64, 96.0f);
    stf(kSavedAspect, kOwnAspect);
    rt::st32(kInViews, 0);

    game::widen_to(1.5f);
    CHECK(about(ldf(kAspect), 2.0f));
    CHECK(about(ldf(kSavedAspect), 2.0f));     // the saved copy the game puts back
    CHECK(about(ldf(view(0) + 0x6C), 2.0f));   // 320/240, widened
    CHECK(ldf(view(1) + 0x6C) == 7.0f);        // not in use: left alone
    CHECK(ldf(view(2) + 0x6C) == 7.0f);        // no height: left alone
    CHECK(about(ldf(view(3) + 0x6C), 320.0f / 96.0f));  // the cab mirror keeps its projection

    // No saved copy yet (0): none made.
    stf(kSavedAspect, 0.0f);
    game::widen_to(1.25f);
    CHECK(ldf(kSavedAspect) == 0.0f);
    CHECK(about(ldf(kAspect), kOwnAspect * 1.25f));

    // While the game draws its views it holds a view's aspect in kAspect: nothing is written.
    rt::st32(kInViews, 1);
    game::widen_to(2.0f);
    CHECK(about(ldf(kAspect), kOwnAspect * 1.25f));
    rt::st32(kInViews, 0);

    // Out of range: 1 to 3, and anything not a number is the game's own 4:3.
    game::widen_to(10.0f);
    CHECK(about(ldf(kAspect), kOwnAspect * 3.0f));
    game::widen_to(0.5f);
    CHECK(about(ldf(kAspect), kOwnAspect));
    game::widen_to(std::numeric_limits<float>::quiet_NaN());
    CHECK(about(ldf(kAspect), kOwnAspect));
    game::widen_to(std::numeric_limits<float>::infinity());
    CHECK(about(ldf(kAspect), kOwnAspect));
}

void test_widening() {
    // No perspective set yet (the planes zero): not widened.
    for (uint32_t k = 0; k < 0x30; k += 4) rt::st32(kPlanes + k, 0);
    CHECK(game::widening() == 1.0f);

    // The game's own 4:3, and one a little off it (the half angles are whole 1/65536 turns): 1.
    set_planes(kOwnAspect);
    CHECK(game::widening() == 1.0f);
    set_planes(kOwnAspect * 1.01f);
    CHECK(game::widening() == 1.0f);

    // Near what widen_to last applied: exactly that, so the renderer's spread doesn't wobble.
    game::widen_to(1.5f);
    set_planes(kOwnAspect * 1.51f);
    CHECK(game::widening() == 1.5f);
    // Further off (a split-screen view's own aspect, say): what the planes say.
    set_planes(kOwnAspect * 1.8f);
    CHECK(about(game::widening(), 1.8f));
}

// A sprite, as the tile accelerator's scene holds one: a strip of four vertices.
void add_sprite(dreamcast::ta::Scene& scene, float x0, float y0, float x1, float y1, float z) {
    dreamcast::ta::Strip s{};
    s.list = dreamcast::ta::kTranslucent;
    s.sprite = true;
    s.first = static_cast<uint32_t>(scene.vertices.size());
    s.count = 4;
    for (const auto& [x, y] : {std::pair{x0, y0}, std::pair{x1, y0}, std::pair{x0, y1}, std::pair{x1, y1}}) {
        dreamcast::ta::Vertex v{};
        v.x = x, v.y = y, v.z = z;
        scene.vertices.push_back(v);
    }
    scene.strips(dreamcast::ta::kTranslucent).push_back(s);
}

void test_hud_viewports() {
    game::widen_to(1.5f);
    set_planes(kOwnAspect * 1.5f);
    dreamcast::ta::Scene cab;
    add_sprite(cab, 20.0f, 20.0f, 120.0f, 60.0f, 1.1e17f);   // a corner piece
    add_sprite(cab, 160.0f, 0.0f, 416.0f, 96.0f, 1.2e17f);   // the mirror's left sprite: the cab's layout
    auto out = game::hud_viewports(cab);
    CHECK(out.count == 1);
    CHECK(out.player[0].width == 640.0f && out.player[0].height == 480.0f);
    CHECK(out.minimum_depth == 1e16f);  // a lens flare at the far plane isn't HUD
    CHECK(out.centred[0].x == 160.0f && out.centred[0].width == 320.0f);  // the mirror stays
    CHECK(out.views[0] == out.centred[0]);
    CHECK(out.centred[1].x == 192.0f && out.centred[1].y == 304.0f);  // SHIFT UP! stays

    // Any other scene (no mirror or dial, or the mirror's place at the far plane): the HUD keeps its 4:3.
    dreamcast::ta::Scene chase;
    add_sprite(chase, 20.0f, 20.0f, 120.0f, 60.0f, 1.1e17f);
    CHECK(game::hud_viewports(chase).count == 0);
    // From behind the truck (the chase camera): no mirror, but the speedometer's dial says it's
    // the race's HUD, whose corners move out as the cab's do.
    dreamcast::ta::Scene behind;
    add_sprite(behind, 32.0f, 32.0f, 160.0f, 64.0f, 1e17f);
    add_sprite(behind, 432.0f, 320.0f, 560.0f, 448.0f, 1e17f);
    const auto behind_out = game::hud_viewports(behind);
    CHECK(behind_out.count == 1 && behind_out.minimum_depth == 1e16f);
    CHECK(behind_out.centred[1].x == 192.0f && behind_out.centred[1].width == 240.0f);  // SHIFT UP! stays
    // Versus: both players' dials, each in their own view: two players, each view's pieces to
    // its own corners, the time and lap bar between them left in the middle. One dial alone isn't it.
    dreamcast::ta::Scene versus;
    add_sprite(versus, 450.0f, 54.0f, 578.0f, 182.0f, 1e17f);
    add_sprite(versus, 450.0f, 310.0f, 578.0f, 438.0f, 1e17f);
    const auto versus_out = game::hud_viewports(versus);
    CHECK(versus_out.count == 2);
    CHECK(versus_out.player[0].y == 0.0f && versus_out.player[0].height == 224.0f && versus_out.player[0].x == 32.0f);
    CHECK(versus_out.player[1].y == 256.0f && versus_out.safe[1] == versus_out.player[1]);
    CHECK(versus_out.centred[0].y < 224.0f && versus_out.centred[0].y + versus_out.centred[0].height > 256.0f);
    dreamcast::ta::Scene one_dial;
    add_sprite(one_dial, 450.0f, 54.0f, 578.0f, 182.0f, 1e17f);
    CHECK(game::hud_viewports(one_dial).count == 0);
    dreamcast::ta::Scene dial_far;  // the dial's place at the far plane: not the HUD
    add_sprite(dial_far, 432.0f, 320.0f, 560.0f, 448.0f, 1.0f);
    CHECK(game::hud_viewports(dial_far).count == 0);
    dreamcast::ta::Scene distant;
    add_sprite(distant, 160.0f, 0.0f, 416.0f, 96.0f, 1.0f);
    CHECK(game::hud_viewports(distant).count == 0);

    // A strip reaching past the scene's vertices is passed over, not read.
    dreamcast::ta::Scene broken;
    add_sprite(broken, 160.0f, 0.0f, 416.0f, 96.0f, 1.2e17f);
    broken.strips(dreamcast::ta::kTranslucent)[0].count = 400;
    CHECK(game::hud_viewports(broken).count == 0);

    // At 4:3 nothing moves, the cab's or not.
    set_planes(kOwnAspect);
    CHECK(game::hud_viewports(cab).count == 0);
}

// Without the bootstrap's trampoline at VBR + 0x600 (its last word the entry, 0x8C0040D4) an
// interrupt can't be delivered: a stop naming the vector, never a jump into whatever is there.
void test_interrupt_entry() {
    const auto stops_at = [](uint32_t vbr) {
        rt::Context c;
        c.vbr = vbr;
        try {
            game::graphics_interrupt(c);
        } catch (const rt::Stop& s) {
            return s.kind == rt::Stop::Unsupported && s.value == vbr + 0x600u;
        }
        return false;
    };
    rt::st32(0x8C000614u, 0x8C001234u);  // something else there
    CHECK(stops_at(0x8C000000u));
    CHECK(stops_at(0x00000000u));  // VBR outside RAM: not read
}

// The known build main.cpp asks for: the sound driver it starts (without one it stops), the
// floating-point bank its calls may use, and the start-up copy docs/startup.md describes.
void test_known_build() {
    const auto discs = qilin::supported_discs();
    CHECK(discs.size() == 1);
    if (discs.empty()) return;
    const qilin::KnownBuild* build = qilin::known_build(discs[0].sha256);
    CHECK(build != nullptr);
    if (!build) return;
    CHECK(build->product_number == discs[0].product && build->version == discs[0].version && build->file == "1ST_READ.BIN");
    CHECK(build->sound_driver_size != 0 && build->sound_driver_offset != 0);
    CHECK(build->variable_fp_bank);
    CHECK(build->interrupt_entry == 0x8C0040D4u);
    CHECK(build->idle.size() == 1);
    CHECK(build->startup_copy.end - build->startup_copy.destination == 0x2060u);
    CHECK(build->startup_copy.source == 0x8C010100u && build->startup_copy.destination == 0x8C004000u);
    // Shinobi's settings queries are the port's (test_console).
    CHECK(build->replaced.size() == 3);
    for (const uint32_t at : build->replaced) CHECK(rt::native_at(at) != nullptr);
}

int g_saved_mode = -1;  // what the settings were told: 1 stereo, 0 mono

// Shinobi's language and sound-mode queries, and setting the sound mode: the game is in the
// settings' language (it was always in English), and its sound option is kept.
void test_console() {
    wheeler::install_console_settings(*wheeler::game_places(qilin::supported_discs()[0].sha256));
    game::set_console(2, false);  // German, mono
    game::on_sound_mode([](bool stereo) { g_saved_mode = stereo ? 1 : 0; });
    constexpr uint32_t kGetLanguage = 0x8C15C0E0u, kGetSound = 0x8C15C000u, kSetSound = 0x8C15BFA0u;
    constexpr uint32_t kWorkArea = 0x8C217B5Cu, kOut = 0x8C600000u;
    rt::Context c;
    const auto call = [&](uint32_t native, uint32_t r4) {
        c.r[4] = r4;
        rt::native_at(native)->fn(c);
        return c.r[0];
    };
    // No work area yet: the queries fail and leave 0; a null r4 fails without a store.
    rt::st32(kWorkArea, 0);
    rt::st32(kOut, 0xDEADBEEFu);
    CHECK(call(kGetLanguage, kOut) == 0xFFFFFFFFu && rt::ld32(kOut) == 0);
    CHECK(call(kGetLanguage, 0) == 0xFFFFFFFFu);
    CHECK(call(kSetSound, 0) == 0xFFFFFFFFu && g_saved_mode == -1);
    // With one: the answers, and the boot ROM's copies the queries leave.
    rt::st32(kWorkArea, 0x8C300000u);
    CHECK(call(kGetLanguage, kOut) == 0 && rt::ld32(kOut) == 2 && rt::ld8(0x8C00007Du) == 2);
    CHECK(call(kGetSound, kOut) == 0 && rt::ld32(kOut) == 1 && rt::ld8(0x8C00007Eu) == 1);
    // Setting it: 0 or 1 only, passed on for the settings file.
    CHECK(call(kSetSound, 2) == 0xFFFFFFFFu && g_saved_mode == -1);
    CHECK(call(kSetSound, 0) == 0 && g_saved_mode == 1);
    CHECK(call(kGetSound, kOut) == 0 && rt::ld32(kOut) == 0);
    rt::st32(kWorkArea, 0);
}

}  // namespace

void test_draw_distance(const wheeler::GamePlaces& places) {
    constexpr uint32_t race_far = 0x8C052B08u;
    constexpr uint32_t offset_race_far = 0x8C052B98u;
    stf(race_far - 4, 0.3f);
    stf(offset_race_far - 4, 0.3f);
    constexpr uint32_t model_depth = 0x8C1CE924u, saved_depth = 0x8C4AB078u;
    constexpr uint32_t view_depth = kViews + 0x54u;
    constexpr uint32_t versus_depth = 0x8C1E9014u;
    stf(model_depth, -230.0f);
    stf(saved_depth, -230.0f);
    rt::st32(kViews + 12, 1u);
    stf(view_depth, -100.0f);
    wheeler::set_draw_distance(places, 1, 16);
    CHECK(ldf(race_far) == 4600.0f && ldf(offset_race_far) == 4600.0f);
    CHECK(ldf(model_depth) == -3680.0f && ldf(saved_depth) == -3680.0f);
    CHECK(ldf(view_depth) == -1600.0f && ldf(versus_depth) == -3680.0f);
    CHECK(ldf(0x8C07D480u) == -3680.0f);
    wheeler::set_draw_distance(places, 16, 2);
    CHECK(ldf(model_depth) == -460.0f && ldf(view_depth) == -200.0f);
    wheeler::set_draw_distance(places, 2, 1);
    CHECK(ldf(race_far) == 3000.0f && ldf(offset_race_far) == 3000.0f);
    CHECK(ldf(model_depth) == -230.0f && ldf(view_depth) == -100.0f);
    CHECK(ldf(versus_depth) == -230.0f && ldf(0x8C07D480u) == -230.0f);
    CHECK(ldf(race_far - 4) == 0.3f && ldf(offset_race_far - 4) == 0.3f);
}

// The settings' draw distance, applied at a gameplay blank (graphics_settings.cpp): not while
// the game draws its views (it holds a view's limit then), and anything out of range is the
// original; draw-distance.txt's old number as the settings file takes it.
void test_apply_draw_distance() {
    constexpr uint32_t model_depth = 0x8C1CE924u;
    stf(model_depth, -230.0f);
    rt::st32(kInViews, 1);
    wheeler::apply_draw_distance(4);
    CHECK(ldf(model_depth) == -230.0f);  // between views: left for the next blank
    rt::st32(kInViews, 0);
    wheeler::apply_draw_distance(4);
    CHECK(ldf(model_depth) == -920.0f);
    wheeler::apply_draw_distance(4);  // unchanged: nothing written again
    CHECK(ldf(model_depth) == -920.0f);
    wheeler::apply_draw_distance(99);
    CHECK(ldf(model_depth) == -230.0f);
    wheeler::apply_draw_distance(0);
    CHECK(ldf(model_depth) == -230.0f);

    CHECK(wheeler::parse_old_draw_distance("4\n") == 4u);
    CHECK(wheeler::parse_old_draw_distance("  16 \r\n") == 16u);
    CHECK(wheeler::parse_old_draw_distance("3") == 2u);    // the menu couldn't show 3: the next one down
    CHECK(wheeler::parse_old_draw_distance("15") == 8u);
    CHECK(wheeler::parse_old_draw_distance("1") == 1u);
    CHECK(!wheeler::parse_old_draw_distance("0"));
    CHECK(!wheeler::parse_old_draw_distance("17"));
    CHECK(!wheeler::parse_old_draw_distance(""));
    CHECK(!wheeler::parse_old_draw_distance("4x"));
    CHECK(!wheeler::parse_old_draw_distance("-4"));
}

// The known build's places (game_places.hpp, known_builds.cpp) are the ones the tests here
// name, its natives are its replaced functions; and without places (an unchecked build) there is
// no widescreen and the game's places aren't touched.
void test_game_places() {
    const qilin::KnownBuild* build = qilin::known_build(qilin::supported_discs()[0].sha256);
    const wheeler::GamePlaces* places = wheeler::game_places(qilin::supported_discs()[0].sha256);
    CHECK(build && places);
    if (!build || !places) return;
    CHECK(places->aspect == kAspect && places->views == kViews && places->view_size == kViewSize && places->planes == kPlanes);
    CHECK(places->console_area == '2' && places->console_broadcast == '1');  // the European disc
    for (const uint32_t native : {places->get_language, places->get_sound_mode, places->set_sound_mode})
        CHECK(std::ranges::find(build->replaced, native) != build->replaced.end());
    CHECK(wheeler::game_places("0000000000000000000000000000000000000000000000000000000000000000") == nullptr);
    wheeler::use_game_places(nullptr, 0);
    rt::st32(kAspect, 0x3FAAAAABu);
    game::widen_to(2.0f);
    CHECK(rt::ld32(kAspect) == 0x3FAAAAABu && game::widening() == 1.0f);
    wheeler::use_game_places(places, build->interrupt_entry);
    test_draw_distance(*places);
    test_apply_draw_distance();
}

// An unchecked build's console, from IP.BIN's area symbols (main.cpp): an area and a broadcast
// that go together, Europe and PAL when the areas can't be read (it was Europe and NTSC).
void test_console_for_areas() {
    const auto is = [](std::string_view areas, char area, char broadcast) {
        const wheeler::ConsoleRegion r = wheeler::console_for_areas(areas);
        return r.area == area && r.broadcast == broadcast;
    };
    CHECK(is("E      ", '2', '1'));
    CHECK(is("  U    ", '1', '0'));
    CHECK(is("J      ", '0', '0'));
    CHECK(is("JUE    ", '1', '0'));
    CHECK(is("J E    ", '0', '0'));
    CHECK(is("", '2', '1'));
    CHECK(is("       ", '2', '1'));
}

int main() {
    rt::GuestMemory memory;
    if (!memory.ok()) {
        std::fprintf(stderr, "game_test: guest memory: %s\n", memory.error());
        return 1;
    }
    rt::g_mem = memory.base();
    test_game_places();
    test_widen_to();
    test_widening();
    test_hud_viewports();
    test_interrupt_entry();
    test_console();
    test_known_build();
    test_console_for_areas();
    rt::g_mem = nullptr;
    if (g_failures) {
        std::fprintf(stderr, "%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("all game tests passed\n");
    return 0;
}
