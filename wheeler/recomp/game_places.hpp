// Where a known build of 18 Wheeler keeps what the port's own parts work on: the console
// settings' natives and the places the widescreen reads and changes (wheeler/src/game.cpp). One
// row a build, beside its KnownBuild (known_builds.cpp), so another region's disc is one row more;
// a build with no row (an unchecked one: `qilin lift --unchecked`) has none of these parts.
//
// Runtime code: no std::format.
#pragma once

#include <cstdint>
#include <span>
#include <string_view>

namespace wheeler {

struct DrawLimit {
    uint32_t address;
    float depth;
};

struct GamePlaces {
    std::string_view sha256;  // the game's program (1ST_READ.BIN), as its KnownBuild
    // Shinobi's settings library: the work area it keeps, and its three queries (replaced).
    uint32_t settings_work_area = 0;
    uint32_t get_language = 0, get_sound_mode = 0, set_sound_mode = 0;
    // The race camera's aspect (a float, 4/3 as built), the copy 0x8C0529C0 saves and restores, the
    // word that is 1 while the split-screen views set their cameras, the four views (their size),
    // and the culling planes the perspective setup leaves.
    uint32_t aspect = 0, saved_aspect = 0, in_views = 0;
    uint32_t views = 0, view_size = 0;
    uint32_t planes = 0;
    // The far-plane literals loaded by the normal and offset race cameras.
    uint32_t race_far = 0, offset_race_far = 0;
    float original_race_far = 0;
    // Camera-space Z limits are negative in front of the camera. The game
    // keeps an active limit and a copy it restores after drawing other views.
    uint32_t model_depth = 0, saved_model_depth = 0;
    std::span<const DrawLimit> draw_limits;
    uint32_t view_depth_table = 0;
    unsigned view_depth_count = 0;
    // The routine that places the points of the scene's strips (wheeler/src/points.cpp; wrapped).
    uint32_t place_points = 0;
    // The library's arc tangent (wheeler/src/angles.cpp; wrapped).
    uint32_t arc_tangent = 0;
    // The console the boot ROM says it is (shinobi::set_bios_region): its area ('0' Japan, '1'
    // the Americas, '2' Europe) and broadcast ('0' NTSC, '1' PAL), as the disc's region is.
    char console_area = '1', console_broadcast = '0';
};

// The row for a build by its program's SHA-256; null for one the port doesn't know.
const GamePlaces* game_places(std::string_view sha256);

// The console an unchecked build's disc is for, from IP.BIN's area symbols ('J', 'U', 'E'): a
// European-only disc a European PAL console; one the Americas take an American NTSC one; a
// Japanese one a Japanese NTSC one; and one whose areas can't be read (none, or no IP.BIN) a
// European PAL one, as the port's own build (an area and a broadcast that go together).
struct ConsoleRegion {
    char area = '2', broadcast = '1';
};
ConsoleRegion console_for_areas(std::string_view areas);

}  // namespace wheeler
