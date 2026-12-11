// 18 Wheeler: the builds the recompiler knows (recomp/src/bootfile.hpp) and the
// disc `qilin identify` accepts (recomp/src/identify.hpp). The shared
// recompiler is the same in each port; this file is the game's own.
#include <array>
#include <cstdint>
#include <span>

#include "bootfile.hpp"
#include "identify.hpp"

namespace qilin {

namespace {

// The bootstrap handoff, post-logo callback, and
// the rendering callbacks loaded through the tables near 0x8C134330 and 0x8C14DE20.
constexpr uint32_t kRetailEntries[] = {
    0x8C020000u, 0x8C06F000u, 0x8C1361A0u, 0x8C1361A2u, 0x8C137290u, 0x8C137292u,
    0x8C14DF68u, 0x8C14E210u,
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
// Hand-written branch tables whose index is scaled in a preceding delay slot.
constexpr CodeTableRange kRetailBranches[] = {
    {0x8C136DAEu, 8}, {0x8C137EEEu, 8}, {0x8C138CB4u, 8}, {0x8C13972Eu, 8},
};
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
// waits there for each picture, the menus and the race alike (docs/startup.md, "Waiting").
constexpr uint32_t kRetailIdle[] = {0x8C174CDAu};
// Start-up (0x8C010000) copies 0x8C010100-0x8C012160 to 0x8C004000 and runs it there.
constexpr std::array<KnownBuild, 1> kKnownBuilds{{
    {.sha256 = "0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806",
     .file = "1ST_READ.BIN", .product_number = "MK-5106450", .version = "V1.700",
     .title = "18 Wheeler: American Pro Trucker (Europe)", .setjmp = 0x8C195144u, .idle = kRetailIdle, .extra_entries = kRetailEntries,
     .variable_fp_bank = true,
     .interrupt_entry = 0x8C0040D4u, .dynamic_fp_entries = kRetailDynamicFp,
     .function_ranges = kRetailRanges, .callback_tables = kRetailCallbacks,
     .branch_tables = kRetailBranches, .jump_returns = kRetailJumpReturns,
     .sound_driver_offset = 0x1AD9C4u, .sound_driver_size = 0xF7C8u, .sound_dispatch_tables = kRetailSoundDispatch,
     .startup_copy = {.source = 0x8C010100u, .destination = 0x8C004000u, .end = 0x8C006060u}},
}};

}  // namespace

std::span<const KnownBuild> known_builds() { return kKnownBuilds; }

std::span<const SupportedDisc> supported_discs() {
    static const SupportedDisc kDiscs[] = {
        {"18 Wheeler: American Pro Trucker (Europe)", "MK-5106450", "V1.700", "1ST_READ.BIN",
         known_sha256("1ST_READ.BIN", "MK-5106450")},
    };
    return kDiscs;
}

}  // namespace qilin
