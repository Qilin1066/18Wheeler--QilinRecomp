// 18 Wheeler: the builds the recompiler knows (recomp/src/bootfile.hpp) and the
// disc `qilin identify` accepts (recomp/src/identify.hpp). The shared
// recompiler is the same in each port; this file is the game's own.
#include <array>
#include <cstdint>
#include <span>

#include "bootfile.hpp"
#include "game_places.hpp"
#include "identify.hpp"

namespace qilin {

namespace {

// The bootstrap handoff, post-logo callback, and
// the rendering callbacks loaded through the tables near 0x8C134330 and 0x8C14DE20. The last two are
// the renderers 0x8C1359E0 chooses between (modes 1 and 2), which call only each other's helpers.
constexpr uint32_t kRetailEntries[] = {
    0x8C020000u, 0x8C06F000u, 0x8C1361A0u, 0x8C1361A2u, 0x8C137290u, 0x8C137292u,
    0x8C14DF68u, 0x8C14E210u, 0x8C1398EAu, 0x8C13A48Au,
};
// The clipping loop calls these vertex helpers while toggling transfer size.
constexpr uint32_t kRetailDynamicFp[] = {
    0x8C13E0E0u, 0x8C13E110u, 0x8C13E14Cu, 0x8C13E16Cu, 0x8C13E180u, 0x8C13E18Cu, 0x8C13E1CCu,
};
// The unsigned byte switch at 0x8C1946AC and the common epilogue belong to the same function.
constexpr FunctionRange kRetailRanges[] = {{0x8C1941E0u, 0x8C19484Au}};
// Rendering commands, their six-entry vertex emitters, and race object callbacks.
constexpr CodeTableRange kRetailCallbacks[] = {
    {0x8C13F360u, 64}, {0x8C140D74u, 6}, {0x8C1410F8u, 6}, {0x8C141534u, 6}, {0x8C141934u, 6},
    {0x8C141CD8u, 6}, {0x8C1420BCu, 6}, {0x8C1424B4u, 6}, {0x8C1427F4u, 6},
    {0x8C1EB410u, 6}, {0x8C1F2454u, 8, 8}, {0x8C1F4B60u, 170}, {0x8C1F4F54u, 56}, {0x8C1F7924u, 5},
};
// Hand-written branch tables whose index is scaled in a preceding delay slot; the two at
// 0x8C13C08E and 0x8C13D3FE cut a triangle at the near plane (one entry for each set of corners
// behind it), as those at 0x8C13A2CE and 0x8C13AEDE do for the last two of kRetailEntries; the one at
// 0x8C141304 raises a highlight to a material's exponent (0 to 10).
constexpr CodeTableRange kRetailBranches[] = {
    {0x8C136DAEu, 8}, {0x8C137EEEu, 8}, {0x8C138CB4u, 8}, {0x8C13972Eu, 8},
    {0x8C13C08Eu, 8}, {0x8C13D3FEu, 8}, {0x8C141304u, 11},
    {0x8C13A2CEu, 8}, {0x8C13AEDEu, 8},
};
// 0x8C14E908 goes on to one of three routines, by an offset its caller's code left in r1.
constexpr BranchToFunctions kRetailToFunctions[] = {{0x8C14E910u, {0x8C14E920u, 0x8C14E9E0u, 0x8C14EAA0u}}};
// These routines stack their own epilogue addresses in PR's slot before their command loops.
constexpr JumpReturn kRetailJumpReturns[] = {
    {0x8C13F0C0u, 0x8C13F0FCu},
    {0x8C13FEA0u, 0x8C13FED8u},
};
// Command dispatch tables in the European boot file's AM2 sound driver, by driver address.
constexpr ArmDispatchTable kRetailSoundDispatch[] = {
    {0x45E8, 8, false}, {0x4628, 16, true}, {0x46CC, 64, true}, {0x4774, 64, true},
    {0x4DD4, 128, true}, {0x5394, 32, true}, {0x55E8, 16, true}, {0x5608, 16, true}, {0x5D8C, 16, true},
    {0x5DAC, 8, true}, {0x644C, 8, true}, {0x645C, 8, true}, {0x76C4, 11, false},
};
// Wait loops: 0x8C174CDA, in 0x8C174CA0, waits for the word at 0x8C3AB3D8 to change from the value
// it read, calling entry 7 of the libraries' table at 0x8C3AB7E4 (0x8C17A100, an rts) each time
// round, and gives up after 0x100000 rounds; only an interrupt's handler changes the word. The game
// waits there for each picture, the menus and the race alike. 0x8C04FA28, in 0x8C04F9A0, waits for
// a file to be read, entered only when it isn't yet; 0x8C069F72, in 0x8C069F60, for the sound data
// just asked for (docs/startup.md, "Waiting").
constexpr uint32_t kRetailIdle[] = {0x8C174CDAu, 0x8C04FA28u, 0x8C069F72u};
// Shinobi's settings queries, the language (0x8C15C0E0) and the sound mode (0x8C15C000, set
// 0x8C15BFA0): answered from wheeler.ini (wheeler/src/game.cpp, install_console_settings).
constexpr uint32_t kRetailReplaced[] = {0x8C15BFA0u, 0x8C15C000u, 0x8C15C0E0u};
// The routine that places the points of the scene's strips, and the library's arc tangent: native,
// with their lifted bodies for what those don't do (wheeler/src/points.cpp, angles.cpp).
constexpr uint32_t kRetailWrapped[] = {0x8C137670u, 0x8C1539E0u};
// Start-up (0x8C010000) copies 0x8C010100-0x8C012160 to 0x8C004000 and runs it there.
constexpr std::array<KnownBuild, 1> kKnownBuilds{{
    {.sha256 = "0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806",
     .file = "1ST_READ.BIN", .product_number = "MK-5106450", .version = "V1.700",
     .title = "18 Wheeler: American Pro Trucker (Europe)", .setjmp = 0x8C195144u, .replaced = kRetailReplaced, .idle = kRetailIdle, .wrapped = kRetailWrapped, .extra_entries = kRetailEntries,
     .variable_fp_bank = true,
     .interrupt_entry = 0x8C0040D4u, .dynamic_fp_entries = kRetailDynamicFp,
     .function_ranges = kRetailRanges, .callback_tables = kRetailCallbacks,
     .branch_tables = kRetailBranches, .branches_to_functions = kRetailToFunctions, .jump_returns = kRetailJumpReturns,
     .sound_driver_offset = 0x1AD9C4u, .sound_driver_size = 0xF7C8u, .sound_dispatch_tables = kRetailSoundDispatch,
     .startup_copy = {.source = 0x8C010100u, .destination = 0x8C004000u, .end = 0x8C006060u},
     .sound_driver_sha256 = "b775b13ab0df29a93cf98f8aff3beb1b7637c1952018dab706e2b3ad4d5f9887"},
}};

// Values assigned by the race camera setup, the rear-view setup, and the
// three model renderers that compare camera-space Z against their own literal.
constexpr wheeler::DrawLimit kRetailDrawLimits[] = {
    {0x8C059EE0u, -230.0f}, {0x8C067F6Cu, -230.0f}, {0x8C0693C4u, -150.0f},
    {0x8C069444u, -150.0f}, {0x8C085AB4u, -230.0f}, {0x8C0882D4u, -230.0f},
    {0x8C0BBA6Cu, -230.0f}, {0x8C077A18u, -100.0f}, {0x8C07B068u, -200.0f},
    {0x8C07D480u, -230.0f}, {0x8C07D63Cu, -230.0f}, {0x8C07D93Cu, -230.0f},
};

// Per-build addresses for the settings queries, race cameras, views and draw distance.
constexpr wheeler::GamePlaces kGamePlaces[] = {
    {.sha256 = "0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806",
     .settings_work_area = 0x8C217B5Cu, .get_language = 0x8C15C0E0u, .get_sound_mode = 0x8C15C000u, .set_sound_mode = 0x8C15BFA0u,
     .aspect = 0x8C1CE918u, .saved_aspect = 0x8C4AB080u, .in_views = 0x8C1EA69Cu, .views = 0x8C54ECC4u, .view_size = 0x78u,
     .planes = 0x8C39F038u, .race_far = 0x8C052B08u, .offset_race_far = 0x8C052B98u, .original_race_far = 3000.0f,
     .model_depth = 0x8C1CE924u, .saved_model_depth = 0x8C4AB078u, .draw_limits = kRetailDrawLimits,
     .view_depth_table = 0x8C1E9014u, .view_depth_count = 10, .place_points = 0x8C137670u, .arc_tangent = 0x8C1539E0u,
     .console_area = '2', .console_broadcast = '1'},
};

}  // namespace

std::span<const KnownBuild> known_builds() { return kKnownBuilds; }

}  // namespace qilin

const wheeler::GamePlaces* wheeler::game_places(std::string_view sha256) {
    for (const GamePlaces& p : qilin::kGamePlaces)
        if (p.sha256 == sha256) return &p;
    return nullptr;
}

wheeler::ConsoleRegion wheeler::console_for_areas(std::string_view areas) {
    if (areas.find('U') != std::string_view::npos) return {'1', '0'};
    if (areas.find('J') != std::string_view::npos) return {'0', '0'};
    return {'2', '1'};  // Europe alone, or areas that can't be read
}

namespace qilin {

std::span<const SupportedDisc> supported_discs() {
    static const SupportedDisc kDiscs[] = {
        {"18 Wheeler: American Pro Trucker (Europe)", "MK-5106450", "V1.700", "1ST_READ.BIN",
         known_sha256("1ST_READ.BIN", "MK-5106450"), "18WHEELER", "https://github.com/Qilin1066/18Wheeler--QilinRecomp/issues"},
    };
    return kDiscs;
}

}  // namespace qilin
