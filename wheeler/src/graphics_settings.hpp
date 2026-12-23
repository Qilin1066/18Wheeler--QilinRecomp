#pragma once

#include <optional>
#include <string_view>

namespace wheeler {

struct GamePlaces;

constexpr unsigned kMaxDrawDistance = 16;

void set_draw_distance(const GamePlaces& places, unsigned previous, unsigned multiplier);
// The draw distance from the settings (wheeler.ini's draw_distance, the settings menu's Graphics
// page), offered to the menu and applied at each gameplay blank; draw-distance.txt, where earlier
// versions kept it, taken into the settings file once.
void install_graphics_settings(const GamePlaces& places);
// Applies a draw distance (1 to kMaxDrawDistance, anything else the original) unless the game
// is drawing its views, when the next call does. Guest thread.
void apply_draw_distance(unsigned multiplier);
// draw-distance.txt's number, as the settings file takes it (1, 2, 4, 8 or 16); nullopt if it
// isn't one from 1 to kMaxDrawDistance.
std::optional<unsigned> parse_old_draw_distance(std::string_view text);

}  // namespace wheeler
