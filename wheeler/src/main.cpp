// 18 Wheeler Dreamcast compatibility runtime.
// Runtime code: no std::format.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <expected>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include "aica.hpp"
#include "bios.hpp"
#include "bootfile.hpp"
#include "disc_audio.hpp"
#include "drive.hpp"
#include "game.hpp"
#include "game_places.hpp"
#include "graphics_settings.hpp"
#include "gdrom.hpp"
#include "guest.hpp"
#include "memory.hpp"
#include "onchip.hpp"
#include "interrupts.hpp"
#include "angles.hpp"
#include "clock.hpp"
#include "console.hpp"
#include "program.hpp"
#include "pvr.hpp"
#include "rtc.hpp"
#include "save_history.hpp"
#include "sound.hpp"
#include "sh4.hpp"
#include "ta.hpp"
#include "video.hpp"
#include "command_line.hpp"
#include "path.hpp"
#include "points.hpp"
#include "qilin/host/paths.hpp"
#include "qilin/host/vulkan.hpp"
#include "sha256.hpp"
#include "system.hpp"
#include "sound_cpu.hpp"

#if defined(__ANDROID__)
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_messagebox.h>
#endif

#if defined(QILIN_IOS)
// iPadOS and iOS: SDL's own main starts UIKit and calls this file's main
// (renamed SDL_main) on the main thread (docs/platforms.md, the iPad).
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <exception>
#include "qilin/host/ios.hpp"
#endif

namespace rt = qilin::rt;

namespace {

constexpr uint32_t kIpBin = 0x8C008000u;     // where the boot ROM loads IP.BIN
constexpr uint32_t kProgram = 0x8C010000u;   // where the game is loaded and entered
constexpr uint32_t kStackTop = 0x8C00F400u;  // r15 on entry: start-up paints the stack below it
constexpr uint32_t kRamEnd = 0x8D000000u;
constexpr uint32_t kBootstrapHandoff = 0x8C004410u;
constexpr uint32_t kGameEntry = 0x0C020000u;
constexpr uint32_t kGameStackTop = 0x0D000000u;

struct BootHandoff {};

#if defined(__ANDROID__)
// Android: no launcher watches the game's process, as the desktops' does (it shows the errors
// log's last lines), and stderr goes nowhere, so a fatal error or a stop closed the game with
// no word: back to the app's first screen as if nothing had happened. Said in a message box,
// pointing to the log, before the process ends.
void show_android(const char* text) {
    std::string shown = text;
    shown += "\n\nThe app's \"Save troubleshooting log\" saves the details to send with a report.";
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "18 Wheeler", shown.c_str(), nullptr);
}
#endif

// The game's image and IP.BIN in RAM, and RAM above the image cleared, as on a first start. Low
// RAM below the image (the boot ROM's vectors and SYSINFO) is the console's and stays.
// (Checked here, where it is copied: read_disc checks as it reads, and a restart loads it again.)
void load_program(const std::vector<uint8_t>& program, const std::vector<uint8_t>& ip_bin) {
    if (program.size() > kRamEnd - kProgram || ip_bin.size() > kProgram - kIpBin)
        rt::fatal("the game's program (%zu bytes) or IP.BIN (%zu bytes) is larger than its place in RAM", program.size(), ip_bin.size());
    std::memcpy(rt::g_mem + kProgram, program.data(), program.size());
    std::memset(rt::g_mem + kProgram + program.size(), 0, kRamEnd - kProgram - program.size());
    if (!ip_bin.empty()) std::memcpy(rt::g_mem + kIpBin, ip_bin.data(), ip_bin.size());
}

// A whole file of at most `limit` bytes; nullopt when it is missing, larger or can't be read
// (a stream iterator stops at a read error as at the end, which handed on a short file).
std::optional<std::vector<uint8_t>> read_whole(const std::filesystem::path& p, size_t limit) {
    std::ifstream f(p, std::ios::binary | std::ios::ate);
    if (!f) return std::nullopt;
    const auto size = f.tellg();
    if (size < 0 || static_cast<uint64_t>(size) > limit) return std::nullopt;
    std::vector<uint8_t> bytes(static_cast<size_t>(size));
    if (size && (!f.seekg(0) || !f.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size))))
        return std::nullopt;
    return bytes;
}

// A file at the top of an extracted disc folder, its name matched without regard to case (the
// disc's names are upper case; a copy's may not be, and the drive matches them so: drive.cpp).
std::optional<std::vector<uint8_t>> read_in_folder(const std::filesystem::path& folder, std::string_view name, size_t limit,
                                                   bool* present = nullptr) {
    // (Stepped with an error code: a range-for's ++ throws on a read error, which nothing here catches.)
    std::error_code ec;
    for (std::filesystem::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string found = qilin::utf8_path(it->path().filename());
        if (qilin::iso9660::same_path(found, name)) {
            if (present) *present = true;
            return read_whole(it->path(), limit);
        }
    }
    return std::nullopt;
}

struct Disc {
    std::unique_ptr<qilin::GdRom> image;  // the player's disc image, when that's what was given
    std::unique_ptr<shinobi::Drive> drive;
    std::vector<uint8_t> program, ip_bin;
    std::string program_name = "1ST_READ.BIN";
    std::optional<qilin::GdFile> program_file;  // the program on the image; none from a folder
};

// Whether the drive still reads the disc the game was started from: another one can be in its place once the player has
// connected it again. (A folder isn't looked at again.)
bool same_disc(const Disc& d) {
    const qilin::GdRom* const image = d.drive->image();
    if (!image || !d.program_file) return true;
    const auto bytes = image->read_file(*d.program_file);
    return bytes && qilin::sha256_hex(*bytes) == rt::g_lifted_sha256;
}

// The game and IP.BIN from the player's disc image (.cue, .gdi or .chd), or, for
// development, from a folder of the extracted disc (served as a disc too).
Disc read_disc(const std::filesystem::path& path) {
    Disc d;
    const std::string shown = qilin::utf8_path(path);  // for messages (a Windows path may be any text)
    std::error_code ec;
    if (std::filesystem::is_directory(path, ec)) {
        // Required, as the folder's drive requires it (drive.cpp): said here, with what it is.
        auto ip = read_in_folder(path, "IP.BIN", kProgram - kIpBin);
        if (!ip || ip->empty())
            rt::fatal("%s: missing, oversized or unreadable IP.BIN (an extracted disc folder needs the disc's 32 KB system area "
                      "as IP.BIN, beside 1ST_READ.BIN)", shown.c_str());
        d.ip_bin = std::move(*ip);
        bool canonical_present = false;
        auto program = read_in_folder(path, d.program_name, kRamEnd - kProgram, &canonical_present);
        const auto bootstrap = qilin::IpBin::parse(d.ip_bin);
        const auto boot = bootstrap ? qilin::iso9660::boot_name(bootstrap->boot_file) : std::string_view{};
        if (!canonical_present && !boot.empty() && !qilin::iso9660::same_path(boot, "IP.BIN")) {
            d.program_name = boot;
            program = read_in_folder(path, d.program_name, kRamEnd - kProgram);
        }
        if (!program || program->empty())
            rt::fatal("%s: missing, oversized or unreadable %s", shown.c_str(), d.program_name.c_str());
        d.program = std::move(*program);
        std::string why;
        d.drive = shinobi::Drive::of_folder(path, why);
        if (!d.drive) rt::fatal("%s: %s", shown.c_str(), why.c_str());
        return d;
    }
    auto disc = qilin::GdRom::open(path);
    // (Most of the reader's messages name the file and line already: the path once, not twice.)
    if (!disc) rt::fatal("%s%s%s", disc.error().contains(shown) ? "" : shown.c_str(), disc.error().contains(shown) ? "" : ": ",
                         disc.error().c_str());
    d.image = std::make_unique<qilin::GdRom>(std::move(*disc));
    auto files = d.image->files();
    if (!files) rt::fatal("%s: %s", shown.c_str(), files.error().c_str());
    auto ip = d.image->system_area();
    if (!ip) rt::fatal("%s: IP.BIN: %s", shown.c_str(), ip.error().c_str());
    d.ip_bin = std::move(*ip);
    const auto bootstrap = qilin::IpBin::parse(d.ip_bin);
    const auto* program = qilin::game_program(*files, "1ST_READ.BIN", bootstrap ? std::string_view(bootstrap->boot_file) : std::string_view{});
    if (!program || program->size == 0) rt::fatal("%s: no game program on this disc", shown.c_str());
    d.program_name = program->path;
    d.program_file = *program;
    if (program->size > kRamEnd - kProgram) rt::fatal("%s: %s is larger than RAM", shown.c_str(), program->path.c_str());
    auto bytes = d.image->read_file(*program);
    if (!bytes) rt::fatal("%s: %s: %s", shown.c_str(), program->path.c_str(), bytes.error().c_str());
    d.program = std::move(*bytes);
    d.drive = shinobi::Drive::of_image(*d.image);
    return d;
}

// Bring-up: every five seconds of guest time, a line saying where the game is (the instruction
// of its last access outside the CPU's registers) and how many pictures it has shown, so a
// run that shows nothing still says whether the game is running and where. Only with
// QILIN_PROGRESS=1 (dreamcast::video::on_blank): a player's errors log stays free of it.
void progress() {
    // Every five seconds of guest time.
    static uint64_t reported = 0;
    const uint64_t seconds = dreamcast::guest_ns() / 1'000'000'000u;
    if (seconds < reported + 5) return;
    reported = seconds - seconds % 5;
#ifdef QILIN_BRINGUP
    const uint32_t pc = rt::g_pc;
    std::fprintf(stderr, "wheeler: %llu s: at %08X (in fn_%08X), %llu pictures shown\n",
                 static_cast<unsigned long long>(reported), pc, rt::function_containing(pc),
                 static_cast<unsigned long long>(dreamcast::video::pictures_shown()));
#else
    std::fprintf(stderr, "wheeler: %llu s: %llu pictures shown\n", static_cast<unsigned long long>(reported),
                 static_cast<unsigned long long>(dreamcast::video::pictures_shown()));
#endif
    std::fflush(stderr);
}

int run(int argc, char** argv) {
    // Windows: the arguments as UTF-8, from the UTF-16 command line (the disc's path may be any text).
    const qilin::CommandLine command_line(argc, argv);
    argc = command_line.count();
    argv = command_line.values();
    // A wrong command line opens no log (that would move the last run's to <game>.old.log):
    // the build line and the usage to stderr.
    // --version and --help answer on stdout and exit 0, as qilin's do: taken as a disc's path, they
    // opened the log (moving the last run's to wheeler.old.log) only to stop on a file not found.
    if (argc == 2 && (std::strcmp(argv[1], "--version") == 0 || std::strcmp(argv[1], "-V") == 0)) {
        std::printf("%s\n", dreamcast::program::build_line());
        return 0;
    }
    const bool help = argc == 2 && (std::strcmp(argv[1], "--help") == 0 || std::strcmp(argv[1], "-h") == 0);
    if (argc != 2 || help) {
        std::fprintf(help ? stdout : stderr,
                     "%s\nusage: wheeler <disc image (.cue, .gdi or .chd), or a folder of the extracted disc>\n"
                     "       wheeler --version | --help\n",
                     dreamcast::program::build_line());
        return help ? 0 : 1;
    }
    dreamcast::program::open_log();
#if defined(__ANDROID__)
    rt::on_fatal(show_android);
#endif
    dreamcast::program::report_crashes();
    dreamcast::program::run_above_background();
    // A stop or a fatal error right after the game saved, or the settings changed: those are written before
    // the end (finish_saves waits for the save writers and the file writer's settings and captures).
    rt::on_end([] { (void)dreamcast::finish_saves(); });
    // The host layer's fatal errors (Vulkan, SDL, the sound device) end the game as its own do.
    qilin::host::set_fatal_handler([](const char* message) { rt::fatal("%s", message); });
    dreamcast::set_command_line(argc, argv);  // for the menu's "Restore and restart"
    // Static, as the memory below: the CD audio (the sound thread) reads the image and the boot
    // ROM's GD-ROM calls use the drive until the process ends, after run has returned (a stop's
    // report, the game's end). A local here was freed under them as run returned.
    static Disc disc;
    disc = read_disc(qilin::native_path(argv[1]));
    // The game this build was lifted from, and nothing else: lifted code is that file's.
    const std::string sha = qilin::sha256_hex(disc.program);
    if (sha != rt::g_lifted_sha256) {
        // Which disc the build is from (the known build's title, product and version), so the
        // player knows what to start it with; a hash alone told them nothing.
        std::string made_from = rt::g_lifted_sha256;
        if (const qilin::KnownBuild* b = qilin::known_build(rt::g_lifted_sha256))
            made_from += ": " + std::string(b->title) + ", " + std::string(b->product_number) + " " + std::string(b->version);
        rt::fatal("%s: this disc's %s (SHA-256 %s) isn't the one this build was made from (%s). Start the game with the "
                  "disc image it was built from, or build it again from this one.",
                  argv[1], disc.program_name.c_str(), sha.c_str(), made_from.c_str());
    }
    // What was started, for a report: the image or a development folder, and what it held.
    rt::log("wheeler: %s (%s): %s %zu bytes, the build's; IP.BIN %zu bytes", argv[1],
            disc.image ? "disc image" : "extracted folder", disc.program_name.c_str(), disc.program.size(), disc.ip_bin.size());
    const qilin::KnownBuild* build = qilin::known_build(sha);
    // Another build of the game than the port's (qilin lift --unchecked made it from this disc):
    // no places for the port's own parts (game_places.hpp), and every stop says what the disc is
    // and what to report. Its sound driver, if it is a known build's driver byte for byte, is
    // that one (qilin armlift found it the same way: bootfile.hpp's find_sound_driver).
    const wheeler::GamePlaces* const places = wheeler::game_places(sha);
    const auto ip = qilin::IpBin::parse(disc.ip_bin);
    std::optional<std::size_t> driver_size;
    if (build && build->sound_driver_size) driver_size = build->sound_driver_size;
    if (!build) {
        static const std::string ip_sha = qilin::sha256_hex(disc.ip_bin);
        static const std::string title = ip ? ip->title : std::string(), product = ip ? ip->product_number : std::string(),
                                 version = ip ? ip->version : std::string();
        dreamcast::program::set_unchecked({.game = "18 Wheeler: American Pro Trucker", .title = title, .product = product,
                                           .version = version, .boot_file = disc.program_name, .boot_sha256 = sha, .ip_sha256 = ip_sha,
                                           .issues = "https://github.com/Qilin1066/18Wheeler--QilinRecomp/issues"});
        if (const auto found = qilin::find_sound_driver(disc.program)) driver_size = found->size;
    }
    if (!driver_size) rt::fatal("this boot program has no supported sound driver");
    if (build && build->variable_fp_bank) rt::g_fp_call_mask = 3;

    // Static: run returns (a stop's report, the game's end) with the sound, interrupt and display
    // threads still using guest memory, and main ends the process without destructors. A local
    // here was unmapped under them as run returned.
    static rt::GuestMemory memory;
    if (!memory.ok()) rt::fatal("can't map the guest's memory: %s", memory.error());
    rt::g_mem = memory.base();
    load_program(disc.program, disc.ip_bin);

    shinobi::map_onchip();
    dreamcast::map_pvr();
    dreamcast::ta::map();
    dreamcast::map_sh4_peripherals();
    shinobi::map_rtc();
    // Static, as the memory: run returns with the sound CPU's thread still going, and the chip
    // stays hooked to it to the end (rt::end), not unhooked under that thread.
    static const shinobi::sound_cpu::Session sound_cpu(driver_size);
    // CD audio from the image (none from a folder). Static, as the memory: the sound thread reads it to the end.
    static std::optional<shinobi::DiscAudio> cd_audio;
    if (disc.image) cd_audio.emplace(*disc.image);
    dreamcast::map_aica(cd_audio ? &*cd_audio : nullptr);
    // The console the disc is for: the build's (a retail European console, Europe and PAL, for the
    // European disc); an unchecked build's from IP.BIN's areas (game_places.hpp's console_for_areas).
    if (places) {
        shinobi::set_bios_region(places->console_area, places->console_broadcast);
    } else {
        const wheeler::ConsoleRegion region = wheeler::console_for_areas(ip ? std::string_view(ip->area_symbols) : std::string_view());
        shinobi::set_bios_region(region.area, region.broadcast);
    }
    // A disc read that hangs or fails doesn't end the game: it stands still, tries again and asks. (These reads are the
    // window's thread's own: nothing else runs the guest.)
    shinobi::set_disc_help({[](const std::function<bool()>& read) {
                                return dreamcast::video::read_disc(read, [](const std::function<void()>& on_window) { on_window(); });
                            },
                            [](const std::function<bool()>& read) {
                                return dreamcast::video::help_disc([&] { return read() && same_disc(disc); });
                            }});
    shinobi::install_bios(*disc.drive);
    if (places) wheeler::install_console_settings(*places);
    if (places) wheeler::install_points(*places);
    if (places) wheeler::install_angles(*places);
    wheeler::use_game_places(places, build ? build->interrupt_entry : 0u);
    if (places) wheeler::install_graphics_settings(*places);
    dreamcast::video::start();
    dreamcast::sound::start();
    // A GD-ROM DMA's end is the system bus's normal event 14 (0xA40), delivered at the next poll.
    // (Only the normal events 0xA00-0xAE0 are that; another would wrap into a wrong event.)
    shinobi::set_bus_event([](rt::Context& c, uint32_t event) {
        if (event < 0xA00u || event > 0xAE0u || (event & 0x1Fu)) throw rt::Stop{rt::Stop::Unsupported, c.pr, event};
        dreamcast::raise_event((event - 0xA00u) / 0x20u + 12u);
    });

    dreamcast::video::on_blank(progress);
    dreamcast::start_interrupts();

    rt::g_guest_threads = true;
    rt::Context c;
    c.r[15] = kStackTop;
    c.fpscr = 0x00040000u;  // DN = 1: denormals flushed, as the console starts
    c.vbr = 0x8C000000u;    // Boot ROM exception base, before guest startup changes VBR
    uint32_t stack_top = kStackTop;
    try {
        // The bootstrap restores its initial context with RTE and discards its stack.
        rt::g_exception_return = [](uint32_t pc, uint32_t target) {
            if (pc != kBootstrapHandoff) return;
            if (target != kGameEntry) throw rt::Stop{rt::Stop::BadJump, pc, target};
            throw BootHandoff{};
        };
        try {
            rt::call_guest(c, kProgram);
        } catch (const BootHandoff&) {
            rt::g_exception_return = nullptr;
            stack_top = kGameStackTop;
            rt::log("wheeler: bootstrap transferred control to %08X", kGameEntry);
            rt::call_guest(c, kGameEntry);
        }
    } catch (const rt::Stop& s) {
        for (std::FILE* out : {stderr, rt::log_file()}) {  // (and into the log file)
            if (!out) continue;
            rt::report(out, s, &c);
            rt::backtrace(out, c, stack_top);
        }
#if defined(QILIN_IOS)
        qilin::host::ios::show_fatal("The game reached something this port doesn't do yet.");
#elif defined(__ANDROID__)
        show_android("The game reached something this port doesn't do yet, and has stopped.");
#else
        dreamcast::program::tell_stop("The game reached something this port doesn't do yet.");
#endif
        return 2;
    }
    rt::log("wheeler: the game returned to the boot ROM");
    return 0;
}

}  // namespace

#if !defined(QILIN_IOS)
// Ended with rt::end, as the iPad's is: run returns with the sound, interrupt and display
// threads still going, and returning from main would run static destructors under them.
int main(int argc, char** argv) { rt::end(run(argc, argv)); }
#else
namespace {

// The disc: on iPadOS there's no command line, so it's the one disc image
// (.cue, .gdi or .chd, by its name) in the app's Documents, where the Mac
// app's "Play on iPad" copies it (with a .cue's or .gdi's tracks) and the
// Files app shows it (On My iPad, the game's name). The game reads the image
// itself, as on the desktops. None, or more than one: a message saying what
// to do, and "Check again". Empty in the self test.
std::string disc_in_documents() {
    const std::filesystem::path folder = qilin::host::ios::documents();
    for (;;) {
        std::vector<std::filesystem::path> found;
        std::error_code ec;
        for (std::filesystem::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = qilin::utf8_path(it->path().filename());
            // (Not "._" files: the Mac's resource forks, made by some copies.) An entry whose type
            // can't be read (a broken link) is passed over: its error is its own, not the folder's,
            // which ended the scan there and hid the images after it.
            std::error_code entry_error;
            if (!name.empty() && name[0] != '.' && it->is_regular_file(entry_error) && qilin::GdRom::is_image(it->path()))
                found.push_back(it->path());
        }
        std::sort(found.begin(), found.end());
        if (found.size() == 1) return qilin::utf8_path(found[0]);
        std::string text;
        if (found.empty()) {
            text = "No disc image here yet. " QILIN_APP_TITLE " is built from your own disc: put its image in this app's folder, "
                   "as a .chd, or a .cue with its .bin tracks, or a .gdi with its tracks. The Mac app's \"Play on iPad\" copies it "
                   "there; or use the Files app (On My iPad, " QILIN_APP_TITLE "). Then press Check again.";
        } else {
            text = "There's more than one disc image in this app's folder:";
            for (const auto& f : found) text += " " + qilin::utf8_path(f.filename()) + ",";
            text.back() = '.';
            text += " Leave only one there (the Files app: On My iPad, " QILIN_APP_TITLE "), then press Check again.";
        }
        if (qilin::host::ios::self_test()) {
            std::fprintf(stderr, "QILIN_IOS_SELFTEST: no disc: %s\n", text.c_str());
            return {};
        }
        if (!qilin::host::ios::ask(found.empty() ? "No disc" : "More than one disc", text.c_str(), "Check again", "Quit")) rt::end(0);
    }
}

// The self test's look at the guest's address space, which the game makes
// first thing: 4 GB reserved, main RAM at its sixteen addresses (the Mach
// remaps memory.cpp makes on iOS), a byte written at one seen at the others.
void self_test_memory() {
    rt::GuestMemory memory;
    if (!memory.ok()) rt::fatal("QILIN_IOS_SELFTEST: guest memory: %s", memory.error());
    uint8_t* const base = memory.base();
    base[rt::GuestMemory::ram_view(4) + 0x1234u] = 0x5Au;
    for (unsigned i = 0; i < rt::GuestMemory::kRamViews; ++i)
        if (base[rt::GuestMemory::ram_view(i) + 0x1234u] != 0x5Au)
            rt::fatal("QILIN_IOS_SELFTEST: guest memory: RAM's view at %08X doesn't show a write at %08X", rt::GuestMemory::ram_view(i),
                      rt::GuestMemory::ram_view(4));
    std::fprintf(stderr, "QILIN_IOS_SELFTEST: guest memory: 4 GB reserved, RAM at %u addresses\n", rt::GuestMemory::kRamViews);
}

std::string g_program, g_disc;
char* g_args[3];

}  // namespace

int main(int argc, char** argv) {
    qilin::host::ios::start();
    dreamcast::program::open_log();  // the build line first, even where no disc is found (run's call then does nothing)
    rt::on_fatal(qilin::host::ios::show_fatal);
    g_disc = disc_in_documents();
    if (qilin::host::ios::self_test()) {
        self_test_memory();
        return qilin::host::ios::self_test_display();
    }
    g_program = argc > 0 && argv[0] ? argv[0] : QILIN_APP;
    g_args[0] = g_program.data(), g_args[1] = g_disc.data(), g_args[2] = nullptr;
    // On a 16 MB stack of its own (iOS gives the main thread 1 MB; Windows
    // gives the desktop game 8 MB, Linux and macOS 8 MB too). Ended with
    // rt::end, as the desktop game ends: no static destructors while the
    // sound and interrupt threads run.
    qilin::host::ios::run_on_big_stack([](void*) -> int {
        try {
            rt::end(run(2, g_args));
        } catch (const std::exception& e) {  // nothing may be thrown past the stack's switch
            rt::fatal("%s", e.what());
        } catch (...) {
            rt::fatal("an exception nobody caught");
        }
    }, nullptr, 16u << 20);
    rt::end(0);
}
#endif
