#include "interrupts.hpp"

#include <atomic>
#include <chrono>
#include <thread>

#include "clock.hpp"
#include "game.hpp"
#include "guest.hpp"
#include "maple.hpp"
#include "pvr.hpp"
#include "sh4.hpp"
#include "video.hpp"
#include "system.hpp"

namespace dreamcast {

namespace rt = qilin::rt;

namespace {

// VGA timing: 525 lines a frame, 60 frames a second; the vertical blank
// begins after line 480 (normal event 3) and ends at the frame's start
// (normal event 4). A game's port may ask for another rate (set_blank_rate):
// the blanks then come at whole multiples of its period, or at every service
// (a millisecond) as the game takes them.
std::atomic<double> g_blank_ns{1e9 / 60.0};  // 0: at every service
uint64_t g_blanks = 0;                       // blanks raised at the current period
double g_period = 1e9 / 60.0;                // the period g_blanks counts in

// The level-6 interrupt: the graphics chip's and the system bus's events
// enabled in IML6 (normal 0x005F6930, external 0x005F6934, errors
// 0x005F6938). Kamui 2's handler takes one event per call and acknowledges it.
uint32_t level6_pending() {
    return (pvr_register(0x005F6900u) & pvr_register(0x005F6930u)) | (pvr_register(0x005F6904u) & pvr_register(0x005F6934u)) |
           (pvr_register(0x005F6908u) & pvr_register(0x005F6938u));
}

void raise_blanks() {
    const uint64_t now = guest_ns();
    const double period = g_blank_ns.load(std::memory_order_relaxed);
    if (period != g_period) {  // a new rate: counted from now
        g_period = period;
        g_blanks = period > 0 ? static_cast<uint64_t>(static_cast<double>(now) / period) : now / 1'000'000u;
    }
    const uint64_t due = period > 0 ? static_cast<uint64_t>(static_cast<double>(now) / period) : now / 1'000'000u;
    if (due > g_blanks) {
        // Frames the guest didn't take are gone, as on the console: one blank.
        g_blanks = due;
        raise_event(3);
        raise_event(4);
        maple::vblank();
        video::vblank();
    }
}

// Level-4 events remain asserted until the guest handler acknowledges them.
bool level4(rt::Context& c) {
    for (int n = 0; n < 64; ++n) {
        const uint32_t normal = pvr_register(0x005F6900u) & pvr_register(0x005F6920u);
        const uint32_t external = pvr_register(0x005F6904u) & pvr_register(0x005F6924u);
        const uint32_t errors = pvr_register(0x005F6908u) & pvr_register(0x005F6928u);
        if (!(normal | external | errors)) return false;
        if (((c.sr >> 4) & 15u) >= 4) return true;
        game::system_bus_interrupt(c);
    }
    return false;
}

void service(rt::Context& c) {
    raise_blanks();
    if (c.sr & rt::kSrBl) {
        rt::g_irq_waiting = true;
        return;
    }
    rt::g_irq_waiting = false;
    for (int n = 0; n < 64 && level6_pending(); ++n) {
        if (((c.sr >> 4) & 15u) >= 6) {
            rt::g_irq_waiting = true;
            break;
        }
        game::graphics_interrupt(c);
    }
    // Level 6 first, as the console's priorities have it; then level 4; then the timers.
    if (level4(c)) rt::g_irq_waiting = true;
    if (timer_interrupts(c)) rt::g_irq_waiting = true;
}

}  // namespace

void set_blank_rate(double hz) { g_blank_ns.store(hz > 0 ? 1e9 / hz : 0.0, std::memory_order_relaxed); }

void interrupt_pending() {
    rt::g_irq_pending.store(true, std::memory_order_seq_cst);
    rt::wake_idle();
}

void start_interrupts() {
    rt::g_irq_service = service;
    std::thread([] {
        auto next = std::chrono::steady_clock::now();
        // A service a millisecond: the frame's blanks, and the timers' underflows between them.
        for (;;) {
            next += std::chrono::milliseconds(1);
            std::this_thread::sleep_until(next);
            interrupt_pending();
        }
    }).detach();
}

}  // namespace dreamcast
