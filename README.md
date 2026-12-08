# 18Wheeler--QilinRecomp

A Dreamcast static recompilation project for **18 Wheeler: American Pro Trucker**. The project uses the C++23 recompiler, Vulkan 1.3 renderer, SDL3 host, F1 menu and Qilin player-kit launcher from MetropolisStreetRacer--QilinRecomp. Players supply their own disc image. The repository contains source and build infrastructure.

## Development status

The European GD-ROM boots on Windows, renders truck selection, and enters the opening Key West race with scripted controller input. The race timeout and Continue retry have been tested. Successful deliveries, audio fidelity, saves and game-specific enhancements still need validation. [Runtime bring-up](docs/startup.md)

The shared renderer provides resolution scaling, MSAA, SMAA, FSR 1, anisotropic filtering, texture packs and CRT filters. The shared menu opens with F1, Esc or Back + Start. The port keeps the original aspect ratio and frame cadence while camera and timing hooks are being verified.

The CI and player-kit scripts target Windows x64, Linux x64 and ARM64, macOS Intel and Apple silicon, and an iOS kit built from macOS.

## Disc

Use the European Dreamcast release, product **MK-5106450**, version **1.700**. The disc reader accepts a Redump-style `.cue` with its `.bin` tracks, `.gdi` or `.chd`.

| Item | Value |
| --- | --- |
| Boot file | `1ST_READ.BIN` |
| Load and entry address | `0x8C010000` |
| Boot file SHA-256 | `0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806` |

## Build and run

Use CMake 3.25 or newer and a 64-bit C++23 toolchain. Minimum compilers are GCC 14, Clang 19, Apple Clang 16 or Visual Studio 2022 17.10. The renderer requires Vulkan 1.3 with dynamic rendering and synchronization2. macOS and the iOS kit use MoltenVK.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DQILIN_WERROR=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure

build/qilin identify "/path/to/disc.cue" --json
build/qilin extract "/path/to/disc.cue" --file 1ST_READ.BIN --out disc
build/qilin cfg disc/1ST_READ.BIN
build/qilin lift disc/1ST_READ.BIN --out gen
build/qilin armlift disc/1ST_READ.BIN --out gen

cmake -S . -B build-game -DCMAKE_BUILD_TYPE=Release -DQILIN_GEN_DIR="$PWD/gen"
cmake --build build-game --config Release --parallel 2 --target wheeler
build-game/wheeler "/path/to/disc.cue"
```

With Visual Studio, the executables are `build/Release/qilin.exe` and `build-game/Release/wheeler.exe`. Use `QILIN_HEADLESS=1` to trace startup without a window. `-DQILIN_BRINGUP=ON` records the guest instruction at each tracked memory access for stop reports. The Windows runtime writes `wheeler.log` under `%LOCALAPPDATA%\qilin\wheeler`.

Keep `disc/` and `gen/` local. The player kit uses the same extraction and lift commands for both processors, then compiles the generated sources on the player's computer.

## Base

The project started from [MetropolisStreetRacer--QilinRecomp at `6a25055`](https://github.com/Qilin1066/MetropolisStreetRacer--QilinRecomp/commit/6a25055). See [THIRD_PARTY.md](THIRD_PARTY.md) for dependencies and licences.
