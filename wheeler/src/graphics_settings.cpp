#include "graphics_settings.hpp"

#include "guest.hpp"

#include "game_places.hpp"
#include "path.hpp"
#include "qilin/host/file_store.hpp"
#include "qilin/host/paths.hpp"
#include "qilin/host/settings_storage.hpp"
#include "settings.hpp"
#include "system.hpp"
#include "video.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace wheeler {
namespace {

bool g_installed = false;

// Earlier versions kept the draw distance in a file of its own, draw-distance.txt, beside
// wheeler.ini: outside the settings file, so deleting wheeler.ini (its own advice for the
// defaults) kept it, and RecompLauncher's settings couldn't see it. Taken into wheeler.ini's
// draw_distance once, when that is still the original, and the old file removed.
void take_old_draw_distance() {
    const std::filesystem::path folder = qilin::host::user_folder();
    const std::filesystem::path old = folder / "draw-distance.txt";
    std::error_code ec;
    if (!std::filesystem::is_regular_file(old, ec)) return;
    std::string bytes;
    bool missing = false;
    const bool read = qilin::host::read_file(old, bytes, &missing, 64);
    if (missing) return;
    const std::optional<unsigned> distance = read ? parse_old_draw_distance(bytes) : std::nullopt;
    if (!distance) qilin::rt::log("draw-distance.txt: not a draw distance from 1 to %u; left out", kMaxDrawDistance);
    if (distance && *distance != 1) {
        // The settings file read here only if it reads cleanly (or isn't there yet). load_settings
        // repairs a file with a mistake in it (the old one kept as wheeler.ini.bad) and tells its
        // caller, whose settings menu says so: called here, before video.cpp's start, it did that
        // without a word, and start then read the clean file, so the player was never told which
        // lines went back to their defaults. Such a file is left to start, and the old file taken
        // in at the next start.
        const std::filesystem::path file = dreamcast::settings_file(folder);
        std::string text;
        bool ini_missing = false;
        dreamcast::Settings settings;
        if (qilin::settings_io::read_text(file, text, ini_missing)) {
            std::string error;
            if (!dreamcast::parse_settings(text, settings, error)) {
                qilin::rt::log("draw-distance.txt: kept until %s reads (%s)", qilin::utf8_path(file).c_str(), error.c_str());
                return;
            }
        } else if (!ini_missing) {
            qilin::rt::log("draw-distance.txt: kept: %s can't be read", qilin::utf8_path(file).c_str());
            return;
        } else {
            settings = dreamcast::default_settings();
        }
        if (settings.draw_distance == 1) {
            settings.draw_distance = *distance;
            if (!dreamcast::save_settings(folder, settings)) {
                qilin::rt::log("draw-distance.txt: couldn't move the draw distance into %s; kept",
                               qilin::utf8_path(dreamcast::settings_file(folder)).c_str());
                return;
            }
            qilin::rt::log("draw-distance.txt: draw distance %ux moved into the settings file", *distance);
        }
    }
    std::filesystem::remove(old, ec);
    if (ec) qilin::rt::log("draw-distance.txt: couldn't remove it: %s", ec.message().c_str());
}

void gameplay_blank() { apply_draw_distance(dreamcast::video::draw_distance()); }

}  // namespace

void install_graphics_settings(const GamePlaces& places) {
    if (!places.model_depth || g_installed) return;
    g_installed = true;
    take_old_draw_distance();
    // The settings menu's own Graphics page and wheeler.ini's draw_distance (video.cpp reads
    // the file in start, after this): applied at each gameplay blank, from the first.
    dreamcast::video::offer_draw_distance();
    dreamcast::video::on_gameplay_blank(gameplay_blank);
}

}  // namespace wheeler
