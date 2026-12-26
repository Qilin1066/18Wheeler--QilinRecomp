// The game library's arc tangent, native (angles.cpp).
#pragma once

#include "guest.hpp"

namespace wheeler {

struct GamePlaces;

// The game's routine, as a wrapper of its lifted body: FR4 the tangent; r0 the angle, 65536 a turn.
void arc_tangent(qilin::rt::Context& c, qilin::rt::Body body);
// Registers it at the build's address (GamePlaces::arc_tangent; the build lists it as wrapped).
void install_angles(const GamePlaces& places);

}  // namespace wheeler
