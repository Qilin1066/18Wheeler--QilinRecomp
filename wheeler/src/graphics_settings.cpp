#include "graphics_settings.hpp"

#include "guest.hpp"

#include "game_places.hpp"
#include "imgui.h"
#include "menu.hpp"
#include "qilin/host/file_store.hpp"
#include "qilin/host/paths.hpp"
#include "system.hpp"
#include "video.hpp"

#include <charconv>
#include <cstdio>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>

namespace wheeler {
namespace {

const GamePlaces* g_places = nullptr;
unsigned g_draw_distance = 1;
unsigned g_applied_draw_distance = 1;
bool g_save_failed = false;

std::filesystem::path settings_path() {
    return qilin::host::user_folder() / "draw-distance.txt";
}

unsigned read_draw_distance() {
    const auto path = settings_path();
    std::string bytes;
    bool missing = false;
    if (qilin::host::read_file(path, bytes, &missing, 64)) {
        std::string_view value(bytes);
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first != value.npos) {
            value = value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
            unsigned distance = 0;
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, distance);
            if (result.ec == std::errc{} && result.ptr == end && distance >= 1 && distance <= kMaxDrawDistance)
                return distance;
        }
    }
    if (!missing) qilin::rt::log("draw-distance.txt: expected a draw distance multiplier from 1 to %u", kMaxDrawDistance);
    return 1;
}

void apply_draw_distance() {
    if (g_applied_draw_distance == g_draw_distance) return;
    // A blank can arrive during a mirror or split-screen pass. Let the guest
    // restore its main camera before replacing the active and saved limits.
    if (qilin::rt::ld32(g_places->in_views) != 0) return;
    set_draw_distance(*g_places, g_applied_draw_distance, g_draw_distance);
    g_applied_draw_distance = g_draw_distance;
}

void draw_graphics_settings() {
    char label[24];
    std::snprintf(label, sizeof label, g_draw_distance == 1 ? "Original (1x)" : "%ux", g_draw_distance);
    if (ImGui::BeginCombo("Draw distance", label)) {
        for (const unsigned distance : {1u, 2u, 4u, 8u, kMaxDrawDistance}) {
            std::snprintf(label, sizeof label, distance == 1 ? "Original (1x)" : "%ux", distance);
            if (ImGui::Selectable(label, g_draw_distance == distance)) {
                g_draw_distance = distance;
                g_save_failed = !qilin::host::atomic_write(settings_path(), std::to_string(distance) + "\n");
                if (g_save_failed) qilin::rt::log("draw-distance.txt: could not save the draw distance");
            }
        }
        ImGui::EndCombo();
    }
    ImGui::TextWrapped("Keeps race objects visible farther away. Higher values can reduce frame rate.");
    if (g_save_failed) ImGui::TextWrapped("Could not save the draw distance.");
}

}  // namespace

void install_graphics_settings(const GamePlaces& places) {
    if (!places.model_depth) return;
    g_places = &places;
    g_draw_distance = read_draw_distance();
    apply_draw_distance();
    dreamcast::video::on_gameplay_blank(apply_draw_distance);
    dreamcast::Menu::set_extra_tab("Graphics", draw_graphics_settings);
}

}  // namespace wheeler
