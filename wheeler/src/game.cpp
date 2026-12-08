// 18 Wheeler hooks for the shared Dreamcast runtime.
#include "game.hpp"
#include "bios.hpp"
#include "system.hpp"

namespace dreamcast::game {

namespace rt = qilin::rt;

namespace {

void deliver_interrupt(rt::Context& c, uint32_t event) {
    constexpr uint32_t entry = 0x8C0040D4u;
    // Katana's bootstrap attaches this entry to VBR+0x600 by way of a
    // trampoline whose final word contains the destination address.
    if (!rt::in_ram(c.vbr + 0x614u) || rt::ld32(c.vbr + 0x614u) != entry)
        throw rt::Stop{rt::Stop::Unsupported, c.pr, c.vbr + 0x600u};
    const rt::Context saved = c;
    c.sgr = c.r[15];
    c.ssr = rt::get_sr(c, c.t);
    c.spc = rt::kHostReturn;  // RTE resumes the host frame holding the interrupted code
    rt::set_sr(c, c.ssr | rt::kSrMd | rt::kSrRb | rt::kSrBl, entry);
    rt::bus_write(0xFF000028u, event, 4);
    rt::call_any_mode(c, entry, entry);
    if (c.ret != rt::kHostReturn || c.r[15] != saved.r[15])
        throw rt::Stop{rt::Stop::BadReturn, entry, c.ret};
    c = saved;
    rt::set_rounding(saved.fpscr);
}

}  // namespace

void graphics_interrupt(rt::Context& c) { deliver_interrupt(c, 0x320u); }

void system_bus_interrupt(rt::Context& c) { deliver_interrupt(c, 0x360u); }

void timer_interrupt(rt::Context& c, uint32_t intevt) {
    deliver_interrupt(c, intevt);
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
