// AICA sound RAM and hardware registers on the SH-4's G2 bus. The sound
// mixer uses the channel registers. The registered sound CPU runs the
// lifted driver on reset release, with an AUDIO64 compatibility fallback.
#pragma once

#include <cstdint>

namespace qilin {
class GdRom;
}

namespace dreamcast {

// The disc: CD audio's samples (sound.cpp); null where there is no image (a folder in
// development: CD audio then stops).
void map_aica(const qilin::GdRom* disc);
// Sound RAM, 2 MB.
uint8_t* sound_ram();
// The registers' file (64 KB, at 0x00700000 on the SH-4's side).
uint8_t* sound_registers();

// The reset edges start and stop the lifted driver. The access callback
// handles the ARM timer and interrupt registers shared with the SH-4.
struct SoundCpu {
    void (*start)();
    bool (*access)(uint32_t offset, bool write, uint32_t& value, unsigned size);
    void (*stop)();
};
void set_sound_cpu(const SoundCpu& cpu);

}  // namespace dreamcast
