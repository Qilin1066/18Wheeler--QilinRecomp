#pragma once

namespace wheeler {

struct GamePlaces;

constexpr unsigned kMaxDrawDistance = 16;

void set_draw_distance(const GamePlaces& places, unsigned previous, unsigned multiplier);
void install_graphics_settings(const GamePlaces& places);

}  // namespace wheeler
