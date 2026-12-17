// The console's own settings (language, stereo or mono) as Shinobi's settings
// library gives them to the game: its three queries the game makes, native,
// answered from wheeler.ini's [console] (dreamcast::game::set_console), as
// Metropolis Street Racer's port answers its own copy.
//
// Runtime code: no std::format.
#pragma once

#include <cstdint>

namespace wheeler {

struct GamePlaces;

// Registers the natives for the build's three queries (the European disc's 0x8C15C0E0,
// 0x8C15C000 and 0x8C15BFA0: GamePlaces, wheeler/recomp/known_builds.cpp, which lists them as
// replaced too).
void install_console_settings(const GamePlaces& places);
// The build's places for the widescreen, and its interrupt entry (KnownBuild::interrupt_entry):
// null and 0 for an unchecked build (no widescreen; the entry the bootstrap's trampoline names).
void use_game_places(const GamePlaces* places, uint32_t interrupt_entry);

}  // namespace wheeler
