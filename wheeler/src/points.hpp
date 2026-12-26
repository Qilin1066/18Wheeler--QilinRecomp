// The routine that places the points of the scene's strips, native (points.cpp).
#pragma once

#include "guest.hpp"

namespace wheeler {

struct GamePlaces;

// The game's routine, as a wrapper of its lifted body (rt::provide_wrappers): from the context the
// function is entered with to the one it returns with, every register included. `body` is run
// instead where the native one doesn't apply (see points.cpp).
void place_points(qilin::rt::Context& c, qilin::rt::Body body);
// Registers it at the build's address (GamePlaces::place_points; the build lists it as wrapped).
void install_points(const GamePlaces& places);

}  // namespace wheeler
