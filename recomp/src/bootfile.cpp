#include "bootfile.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <system_error>

#include "path.hpp"
#include "sha256.hpp"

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
// Start-up (0x8C010000) copies 0x8C010100-0x8C012160 to 0x8C004000 and runs it there.
constexpr std::array<KnownBuild, 1> kKnownBuilds{{
    {.sha256 = "0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806",
     .file = "1ST_READ.BIN", .product_number = "MK-5106450", .version = "V1.700",
     .title = "18 Wheeler: American Pro Trucker (Europe)", .setjmp = 0x8C195144u, .extra_entries = kRetailEntries, .variable_fp_bank = true,
     .interrupt_entry = 0x8C0040D4u, .dynamic_fp_entries = kRetailDynamicFp,
     .function_ranges = kRetailRanges, .callback_tables = kRetailCallbacks,
     .branch_tables = kRetailBranches, .jump_returns = kRetailJumpReturns,
     .sound_driver_offset = 0x1AD9C4u, .sound_driver_size = 0xF7C8u, .sound_dispatch_tables = kRetailSoundDispatch,
     .startup_copy = {.source = 0x8C010100u, .destination = 0x8C004000u, .end = 0x8C006060u}},
}};

std::unexpected<std::string> fail(std::string message) { return std::unexpected(std::move(message)); }

// For messages: "0x8C010000" (Toy Commander--QilinRecomp's).
std::string hex32(uint32_t v) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string s = "0x";
    for (int shift = 28; shift >= 0; shift -= 4) s += kHex[(v >> shift) & 15];
    return s;
}

// A fixed-width field: printable ASCII only, trailing spaces removed.
std::expected<std::string, std::string> field(std::span<const uint8_t> data, size_t offset, size_t size,
                                              std::string_view name) {
    std::string s(reinterpret_cast<const char*>(data.data()) + offset, size);
    for (char c : s)
        if (c < 0x20 || c > 0x7E) return fail("IP.BIN: the " + std::string(name) + " field isn't text");
    while (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

}  // namespace

std::expected<IpBin, std::string> IpBin::parse(std::span<const uint8_t> data) {
    if (data.size() < 0x100) return fail("IP.BIN: shorter than its 256 bytes of meta information");
    IpBin ip;
    struct Slot {
        std::string IpBin::* member;
        size_t offset, size;
        std::string_view name;
    };
    static constexpr Slot kSlots[] = {
        {&IpBin::hardware_id, 0x00, 16, "hardware ID"},
        {&IpBin::maker_id, 0x10, 16, "maker ID"},
        {&IpBin::device_info, 0x20, 16, "device information"},
        {&IpBin::area_symbols, 0x30, 8, "area symbols"},
        {&IpBin::peripherals, 0x38, 8, "peripherals"},
        {&IpBin::product_number, 0x40, 10, "product number"},
        {&IpBin::version, 0x4A, 6, "version"},
        {&IpBin::release_date, 0x50, 16, "release date"},
        {&IpBin::boot_file, 0x60, 16, "boot file"},
        {&IpBin::publisher, 0x70, 16, "publisher"},
        {&IpBin::title, 0x80, 128, "title"},
    };
    for (const Slot& slot : kSlots) {
        auto text = field(data, slot.offset, slot.size, slot.name);
        if (!text) return std::unexpected(text.error());
        ip.*slot.member = std::move(*text);
    }
    if (ip.hardware_id != "SEGA SEGAKATANA")
        return fail("IP.BIN: the hardware ID is \"" + ip.hardware_id + "\", not \"SEGA SEGAKATANA\"");
    if (ip.boot_file.empty()) return fail("IP.BIN: no boot file named");

    uint32_t bits = 0;
    if (ip.peripherals.empty()) return fail("IP.BIN: the peripherals field is empty");
    for (char c : ip.peripherals) {
        unsigned digit;
        if (c >= '0' && c <= '9') digit = static_cast<unsigned>(c - '0');
        else if (c >= 'A' && c <= 'F') digit = static_cast<unsigned>(c - 'A') + 10;
        else if (c >= 'a' && c <= 'f') digit = static_cast<unsigned>(c - 'a') + 10;
        else return fail("IP.BIN: the peripherals field \"" + ip.peripherals + "\" isn't hexadecimal");
        bits = bits << 4 | digit;
    }
    ip.uses_windows_ce = bits & 1;
    ip.supports_vga = bits & 0x10;
    return ip;
}

std::span<const KnownBuild> known_builds() { return kKnownBuilds; }

const KnownBuild* known_build(std::string_view sha256_hex) {
    for (const KnownBuild& b : kKnownBuilds)
        if (b.sha256 == sha256_hex) return &b;
    return nullptr;
}

std::expected<BootFile, std::string> BootFile::load(const std::filesystem::path& path) {
    const std::string shown = utf8_path(path);
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec) return fail("not a regular boot file: " + shown);
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return fail("cannot open " + shown);
    const std::streamoff size = f.tellg();
    if (size < 0) return fail("cannot measure " + shown);
    if (size == 0) return fail("not a boot file: empty");
    constexpr uint64_t room = uint64_t(kRamBase) + kRamSize - kBootFileAddress;
    if (static_cast<uint64_t>(size) > room) return fail("not a boot file: larger than the available Dreamcast RAM");
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    f.seekg(0);
    f.read(reinterpret_cast<char*>(bytes.data()), size);
    if (!f) return fail("cannot read the complete boot file: " + shown);
    if (f.peek() != std::char_traits<char>::eof() || f.bad()) return fail("boot file changed while being read: " + shown);
    return parse(bytes);
}

std::expected<BootFile, std::string> BootFile::parse(std::span<const uint8_t> file) {
    if (file.empty()) return fail("not a boot file: empty");
    if (file.size() > kRamSize - (kBootFileAddress - kRamBase))
        return fail("not a boot file: it doesn't fit in the Dreamcast's RAM above 0x8C010000");
    BootFile boot;
    boot.sha256 = sha256_hex(file);
    if (const KnownBuild* build = known_build(boot.sha256); build && build->startup_copy.end) {
        // Start-up copies this section before transferring control to it (KnownBuild::startup_copy).
        const StartupCopy& copy = build->startup_copy;
        if (copy.destination < kRamBase || copy.destination >= copy.end || copy.end > kBootFileAddress ||
            copy.source < kBootFileAddress || copy.source - kBootFileAddress > file.size() ||
            copy.end - copy.destination > file.size() - (copy.source - kBootFileAddress))
            return fail("KnownBuild::startup_copy isn't a section of the boot file copied below it");
        boot.base_ = copy.destination;
        boot.relocated_end_ = copy.end;
        boot.image_.resize(kBootFileAddress - copy.destination);
        std::ranges::copy(file.subspan(copy.source - kBootFileAddress, copy.end - copy.destination), boot.image_.begin());
    }
    boot.image_.insert(boot.image_.end(), file.begin(), file.end());
    return boot;
}

uint8_t BootFile::u8(uint32_t a) const {
    if (!mapped(a)) throw BootFileError("read outside the boot file at " + hex32(a));
    return image_[a - base()];
}

uint16_t BootFile::u16(uint32_t a) const {
    if (!mapped(a, 2)) throw BootFileError("read outside the boot file at " + hex32(a));
    return read_le16(image_.data() + (a - base()));
}

uint32_t BootFile::u32(uint32_t a) const {
    if (!mapped(a, 4)) throw BootFileError("read outside the boot file at " + hex32(a));
    return read_le32(image_.data() + (a - base()));
}

}  // namespace qilin
