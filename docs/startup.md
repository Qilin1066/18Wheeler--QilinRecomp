# European disc startup

The European GD-ROM boots through `1ST_READ.BIN` at `0x8C010000`. The startup code runs through the SH-4 uncached alias while it sets up the cache. It copies `0x2060` bytes from `0x8C010100` to `0x8C004000`, clears the following work area and jumps to `0x8C004440`. The analyser includes a second view at the relocated address so PC-relative instructions retain their meaning. The executable reads the original disc image and performs the copy in the lifted startup code.

The BIOS compatibility layer prepares the retail European system information at `0x8C000068` before entering the guest. The first instruction sequence checks the factory settings marker at `0x8C000070`. The bootstrap takes a separate hardware probe path if that marker is absent. See [Dreamcast system calls](https://mc.pp.se/dc/syscalls.html) and [DreamHAL startup notes](https://github.com/sega-dreamcast/dreamhal/blob/master/startup/startup_support.c).

The initial lift discovers 53 startup functions and emits 51. The two remaining functions use `ldtlb`. The Windows runtime initialises Vulkan 1.3 and reaches the first unlifted function at `0x8C004CF4` in the relocated startup code. Its `ldtlb` instruction is at `0x8C004D70`. This path initialises the SH-4 memory-management unit, which the inherited runtime does not implement. The game has yet to reach its title screen or draw a frame.
