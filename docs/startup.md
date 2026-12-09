# European disc startup

The European GD-ROM boots through `1ST_READ.BIN` at `0x8C010000`. The bootstrap uses the SH-4 uncached alias while it sets up the cache. It copies `0x2060` bytes from `0x8C010100` to `0x8C004000`, clears the work area and jumps to `0x8C004440`. The analyser models the two executable regions and leaves the address gap unmapped.

The compatibility BIOS prepares the retail European system information at `0x8C000068` before entering the guest. The bootstrap checks the factory settings marker at `0x8C000070`. [Dreamcast system calls](https://mc.pp.se/dc/syscalls.html) · [DreamHAL startup notes](https://github.com/sega-dreamcast/dreamhal/blob/master/startup/startup_support.c)

The bootstrap programs the TLB arrays through `ldtlb` and leaves address translation disabled. At `0x8C004410` it restores the initial CPU context with `rte` and starts the main program at physical address `0x0C020000`. The static analyser follows calls through P0 and P2 aliases and resolves the compiler's bounded byte- and word-offset switches.

The native Windows build has reached PowerVR setup, cleared video RAM and passed the Katana expansion-device probes. The bootstrap installs a trampoline at `VBR + 0x600` pointing to its lifted interrupt entry at `0x8C0040D4`. The runtime uses the same entry for graphics, system-bus and timer interrupts. [SH7750 hardware manual](https://www.renesas.com/en/document/mah/sh7750-sh7750s-sh7750r-group-users-manual-hardware)

The game uploads its first ARM sound driver from offset `0x1AD9C4` of `1ST_READ.BIN`. The upload is `0xF7C8` bytes and identifies itself as AM2 version 1.78h. `qilin armlift` uses that boot-file range and scans the driver's command tables for indirect jump targets. The AICA reset release starts the lifted driver after verifying that the bytes in sound RAM match the build. The Qilin launcher runs this ARM lift after the SH-4 lift.

Katana starts and resumes tasks with its context save routine at `0x8C195144` and restore routine at `0x8C1950D0`. The lifter records the save sites, and the runtime resolves physical-address aliases when deciding which task or frame to resume.

The Windows Vulkan build renders the Sega and CRI logos, the 3D truck-selection screen, and the opening Key West race. Scripted throttle input accelerated the truck to 51 km/h in the first race. The renderer dispatches through address tables and executable SH-4 branch slots. Its hand-written submission functions install local return addresses so a final jump can return through their own epilogues.

A 140-second Windows run from the Redump CUE reached the Key West time limit and displayed the Continue countdown. The race exercised two more object callback tables, including a table that interleaves callbacks with data pointers.

The host audio limiter shares one gain between both channels during loud peaks. In a 15-second Key West capture at 44.1 kHz, the earlier build reached the signed 16-bit rails on 4.5% of left-channel samples and 4.8% of right-channel samples. The new build reached neither rail and peaked at −0.26 dBFS.

The GDI descriptor for the same disc reached the Continue screen, accepted Start, and loaded a fresh Key West attempt. Scripted throttle moved the truck after the restart.

On Windows, the game's Options menu saved Hard difficulty to a fresh 128 KiB VMU image as the five-block `18WHDATA.SYS` entry. A fresh process picked up Hard at startup. After changing the setting to Normal, the Options menu's Load command restored Hard from the same image.

The Windows smoke runner reached active gameplay in all four modes. Arcade entered Key West and responded to throttle. Parking Challenge completed the first Factory I stop in 9.10 seconds and advanced to the next stop. Score Attack started the Oval and reached 79 km/h. Versus rendered a split-screen Oval race with both trucks moving under independently scripted Maple input.

A CHD produced from the European disc's GDI with `chdman` reached picture 2400 in the Arcade smoke run. CHDs converted from either the GDI or the Redump CUE identified as MK-5106450 v1.700, and both yielded the same `1ST_READ.BIN` SHA-256 as the original disc. The reader advances over four-frame-aligned track lengths and excludes the unused gap from the readable track. [MAME CD-ROM track layout](https://github.com/mamedev/mame/blob/mame0289/src/lib/util/cdrom.cpp)

An Easy-difficulty replay crossed the Key West checkpoint and continued to the coast. At picture 3450, applying the PowerVR's reset value for `PT_ALPHA_REF` removed the black rectangles around the roadside trees. [Dreamcast system architecture](https://segaretro.org/images/7/78/DreamcastDevBoxSystemArchitecture.pdf#page=104) · [Flycast's PowerVR reset values](https://github.com/flyinghead/flycast/blob/master/core/hw/pvr/pvr_regs.cpp)

The disc's 1ST_READ.BIN starts at sector 547,944, past 99 minutes. A raw sector's header there encodes the minute's tens digit as a hex nibble: sector 547,944 is `C1 47 69` (minute 121, second 47, frame 69). The reader accepts minutes up to 159 that way and keeps seconds and frames strict BCD. A stricter check taken from Metropolis Street Racer's reader refused every sector from 445,350 (minute 100) on, and with it this disc's boot file.

On 2026-12-08 the runtime took Metropolis Street Racer's later shared changes: the sound chip, the sound CPU's reset and timers, the SH-4 timers, Maple, the renderer, the display and the GD-ROM drive (CHANGELOG). With them, the Windows smoke runner reached picture 2400 in Arcade (Key West at 91 km/h, 85 seconds of sound peaking at 31,831 with no samples at the rails) and picture 2640 in Versus (both trucks moving, the second on a scripted port with no pad attached).
