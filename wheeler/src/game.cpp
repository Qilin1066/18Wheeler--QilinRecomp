// 18 Wheeler hooks for the shared Dreamcast runtime.
#include "game.hpp"
#include "bios.hpp"

namespace dreamcast::game {

namespace rt = qilin::rt;

uint32_t interrupt_handler(uint32_t offset) {
    throw rt::Stop{rt::Stop::Unsupported, 0, offset};
}

void raise_bus_event(rt::Context& c, uint32_t event) {
    throw rt::Stop{rt::Stop::Unsupported, c.pr, event};
}

void timer_interrupt(rt::Context& c, uint32_t intevt) {
    throw rt::Stop{rt::Stop::Unsupported, c.pr, intevt};
}

void set_console(unsigned language, bool) { wheeler::set_bios_language(language); }
void on_sound_mode(void (*)(bool)) {}
// Keep the original aspect and cadence during startup bring-up.
float widening() { return 1.0f; }
void widen_to(float) {}
bool movie_playing() { return false; }
bool frame_rate_choice() { return false; }
void set_frame_rate(unsigned, double) {}

}  // namespace dreamcast::game
