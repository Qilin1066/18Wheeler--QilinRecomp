// 18 Wheeler's side of the shared Dreamcast code (wheeler/src/game.cpp), with no lifted code and
// no disc: the race camera's widening for wide screens (widen_to and widening, over the guest
// memory the game keeps its cameras in; docs/startup.md, "Widescreen"), the cab view's HUD
// placement (hud_viewports), the interrupt entry's check, and the known build's table entries
// main.cpp relies on.
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <limits>
#include <string_view>
#include <utility>

#include "bootfile.hpp"
#include "game.hpp"
#include "guest.hpp"
#include "identify.hpp"
#include "memory.hpp"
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
    stf(kSavedAspect, kOwnAspect);
    rt::st32(kInViews, 0);

    game::widen_to(1.5f);
    CHECK(about(ldf(kAspect), 2.0f));
    CHECK(about(ldf(kSavedAspect), 2.0f));     // the saved copy the game puts back
    CHECK(about(ldf(view(0) + 0x6C), 2.0f));   // 320/240, widened
    CHECK(ldf(view(1) + 0x6C) == 7.0f);        // not in use: left alone
    CHECK(ldf(view(2) + 0x6C) == 7.0f);        // no height: left alone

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
    CHECK(out.centred[1].x == 192.0f && out.centred[1].y == 304.0f);  // SHIFT UP! stays

    // Any other view (no mirror, or the mirror's place at the far plane): the HUD keeps its 4:3.
    dreamcast::ta::Scene chase;
    add_sprite(chase, 20.0f, 20.0f, 120.0f, 60.0f, 1.1e17f);
    CHECK(game::hud_viewports(chase).count == 0);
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
}

}  // namespace

int main() {
    rt::GuestMemory memory;
    if (!memory.ok()) {
        std::fprintf(stderr, "game_test: guest memory: %s\n", memory.error());
        return 1;
    }
    rt::g_mem = memory.base();
    test_widen_to();
    test_widening();
    test_hud_viewports();
    test_interrupt_entry();
    test_known_build();
    rt::g_mem = nullptr;
    if (g_failures) {
        std::fprintf(stderr, "%d check(s) failed\n", g_failures);
        return 1;
    }
    std::printf("all game tests passed\n");
    return 0;
}
