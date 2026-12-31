# 18Wheeler--QilinRecomp

A Dreamcast static recompilation project for **18 Wheeler: American Pro Trucker**. The project uses the C++23 recompiler, Vulkan 1.3 renderer, SDL3 host, F1 menu and Qilin player-kit launcher from MetropolisStreetRacer--QilinRecomp. Players supply their own disc image. The repository contains source and build infrastructure.

In F1, tick **Original** to compare the original picture with your current display settings. Untick it to restore your settings.

## Your disc

**Expanded disc inputs.** Multiple CUE tracks can share a single BIN file. The European disc is the pinned build. USA and Japanese editions can be identified and lifted as experimental builds, for development.

**Supported release:** 18 Wheeler: American Pro Trucker (Europe), the European disc, product `MK-5106450`, version 1.700 (the recompiler's known build, `wheeler/recomp/known_builds.cpp`).

**Files:** a GD-ROM `.cue` with its `.bin` files beside it, a `.gdi` with its track files beside it, or a `.chd` on its own. CUE tracks can share a single BIN file. The download reads them where they are: nothing else is needed, and nothing is uploaded. Other kinds are refused: a `.cdi`, an `.iso`, or a `.zip`/`.7z` of the dump (unpack it first).

**Make one from your own console:** dump your own GD-ROM as a Redump-style dump (a `.cue` and one `.bin` per track); this repository has no dumping guide of its own.

**Check your dump:** the launcher checks it as soon as you choose it, or run `qilin identify <disc.cue> --json` (exit 0 the right disc, or another release of the game, an experimental build; 3 another disc; 2 unreadable). It hashes the boot file, `1ST_READ.BIN` (loaded and entered at `0x8C010000`), whose SHA-256 must be `0cc3b6eae916cf98482f6effc7bf2964dfcd44ae9c2dc91c16e059185324f806`. The right disc: "This is 18 Wheeler: American Pro Trucker (Europe), MK-5106450 version 1.700: the right disc." Another game's disc: "This disc isn't a version this download knows…", naming what the disc says it is (product, version, region, kind of file) and what is needed.

A reissue that names the game in IP.BIN can use a known build if IP.BIN points to a renamed, byte-identical copy of `1ST_READ.BIN`. The launcher stages it under the usual filename for recompilation.

The boot filename in `IP.BIN` can use a different case or include an ISO version suffix such as `;1`. The launcher still checks the executable against the build it uses.

**Other versions:** another region's or version's disc of 18 Wheeler (the USA or Japanese one), whose bootstrap (IP.BIN) names the game, is taken as an *experimental* build: identify answers exit 0, "a release of the game this port has no description of, so it is built as an experimental build", with its title, product, version, `1ST_READ.BIN`'s and IP.BIN's SHA-256 (also on standard error), and the launcher builds it with `qilin lift --unchecked` and `qilin armlift --unchecked`. It plays only as far as the recompiler's own analysis reaches, without widescreen and the port's other additions, and its sound works only if it carries the European build's sound driver byte for byte. The switch between the game's library tasks is found in its program by its shape, and any `switch` whose labels weren't found is listed, as `qilin lift --unchecked` reports. When it stops, its message names the disc and its hashes: please [open an issue](https://github.com/Qilin1066/18Wheeler--QilinRecomp/issues) with it, so the release can be added. Saves are the game's, not the region's: one memory card (`memory_card_a1.bin`) in the one data folder (`wheeler`), whichever disc the game was built from.

## Development status

The European GD-ROM boots on Windows and enters the opening Key West race. Testing has covered the race timeout, Continue retry, and the game's VMU Save and Load commands. The Key West audio capture no longer clips at full scale. Completed deliveries, audio fidelity against hardware, and game-specific enhancements still need validation. [Runtime bring-up](docs/startup.md)

The shared renderer provides resolution scaling, MSAA, SMAA, FSR 1, anisotropic filtering, texture packs and CRT filters. The shared menu opens with F1, Esc or Back + Start; F12 saves a screenshot. On a wider screen, races are drawn wider rather than stretched (F1's aspect ratio; [Widescreen](docs/startup.md#widescreen)): in the cab view and the chase view behind the truck the HUD's corner pieces move out to the screen's corners, in split-screen Versus each player's pieces move to their own view's corners, and the menus keep their 4:3 shape. The game runs at its original frame rate.

**F1 → Graphics → Draw distance** keeps race objects visible farther away. Choose Original (1x), 2x, 4x, 8x or 16x. The choice takes effect when you resume and is saved in `wheeler.ini` (`draw_distance` under `[display]`) for the next launch; a `draw-distance.txt` from an earlier version is moved there on the first start. Higher settings can reduce performance.

The CI and player-kit scripts target Windows x64, Linux x64 and ARM64, macOS Intel and Apple silicon, and an iOS kit built from macOS.

## Playing

Each release has a download for Windows, Linux (x86-64 and ARM64), macOS and Android ([below](#android)) on the [Releases](https://github.com/Qilin1066/18Wheeler--QilinRecomp/releases) page: `18Wheeler--QilinRecomp-X.Y.Z-windows-x64.zip`, `-linux-x86_64.tar.gz`, `-linux-arm64.tar.gz` and `-macos.dmg`. None of them holds anything from the game.

1. Unzip it (on a Mac, open the disk image and drag the app onto Applications), then double-click **Play 18 Wheeler**.
2. Choose your disc: its `.cue` (with the `.bin` tracks beside it), its `.gdi` or its `.chd`, or drag it onto the window.
3. The first start builds the game from it, once (a few minutes on a desktop PC). After that, **Play** starts it straight away.

The download's `README.txt` has the details: what each system needs (Vulkan 1.3 above all), where the logs, saves and settings go, updates, and the first-start warnings Windows and macOS show for unsigned programs.

Something doesn't work? [docs/troubleshooting.md](docs/troubleshooting.md) says what helps.

### Android

Each release also has `18Wheeler--QilinRecomp-X.Y.Z-android.apk`, which builds the game on the phone or tablet from your own disc, with no PC. It needs Android 13 or newer, a 64-bit ARM processor and a Vulkan 1.3 driver (the app says so if the device has none). Play with a game controller; without a controller, touch the screen and the Dreamcast controller is drawn on it (its size and a left-handed layout are in the settings menu, which the cog at the top opens).

1. Install the APK (Android asks you to allow installs from the browser or file manager you opened it with).
2. Open **18 Wheeler** and choose your disc: **Choose game (CHD file)** for a `.chd`, or **Choose a GDI or CUE folder** for the folder holding a `.gdi` or `.cue` and its track files (only the sheet and the tracks it names are copied; put them in a folder of their own, since Android doesn't let an app choose the Download folder itself). The app copies it into its own storage, so the device needs room for the image, and more for the build.
3. Tap **Build game**, and keep the app on screen until it says **Ready to play** (the screen stays on meanwhile): the first build compiles the whole game on the device and takes a while. Then **Play**.

Each release is signed with the same key, so a new APK installs over the one before, keeping your disc and saves (it then builds the game again for the new version); the earlier preview APK must be uninstalled first. Your saves and settings are in the app's own storage, which Android doesn't back up: uninstalling the app deletes them. **Back up saves** writes them to a zip where you choose, and **Restore saves** reads it back. If something goes wrong, **Save troubleshooting log** saves the game's logs and the build's in one file to send with a report.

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

For another region's or version's disc (`qilin identify` says it is an experimental build), add `--unchecked` to both `qilin lift` and `qilin armlift`, as the launcher does (`tools/game.conf`); without it they refuse a boot program the port doesn't know. With Visual Studio, the executables are `build/Release/qilin.exe` and `build-game/Release/wheeler.exe`. Use `QILIN_HEADLESS=1` to trace startup without a window. `-DQILIN_BRINGUP=ON` records the guest instruction at each tracked memory access for stop reports. The game writes `wheeler.log` in its data folder (`%LOCALAPPDATA%\qilin\wheeler`, `~/Library/Application Support/qilin/wheeler` or `$XDG_DATA_HOME/qilin/wheeler`) and keeps the run before as `wheeler.old.log`: attach both when reporting a problem.

Other CMake options: `-DQILIN_SANITIZE=address,undefined` (GCC and Clang) builds everything with those sanitizers, as CI's `linux-x64-asan-ubsan` job does; `-DQILIN_HOST=OFF` leaves out SDL3, Vulkan and the game (CI's ThreadSanitizer job builds `dreamcast_clock_test` so); `-DQILIN_PLAYER_KIT=ON` builds the downloads' `libwheeler_kit.a` and `build-flags.txt` (`tools/player-kit`); `-DQILIN_WATCH=ON` (with `QILIN_GEN_DIR` and `QILIN_BRINGUP`) enables the `QILIN_WATCH` switch below.

The differential test runs lifted functions against the original code under QEMU (`qemu-system-sh4`, run as a tool; Linux or Windows) and compares everything they leave behind: build `qilin_difftest` in the game's build (`--target qilin_difftest`), then `python3 tools/difftest/difftest.py --harness build-game/qilin_difftest --bin disc/1ST_READ.BIN --gen gen` (`--only <address>` for one function, `--limit`, `--shuffle`, `--report out.json`). It knows only the European `1ST_READ.BIN`; its docstring says what it compares and what it can't.

Keep `disc/` and `gen/` local. The player kit uses the same extraction and lift commands for both processors, then compiles the generated sources on the player's computer.

## Gameplay smoke tests

On Windows, the smoke runner starts the Release executable with your disc in a separate profile. Choose `Arcade`, `Parking`, `ScoreAttack`, or `Versus`. The run ends at a fixed picture count and reports any missing captures, early exit, or timeout. Choose a new output directory for each run.

```powershell
.\tools\check\run_smoke.ps1 -Runtime .\build-game\Release\wheeler.exe `
    -Disc 'D:\path\to\disc.cue' -Mode Arcade -OutputDirectory .\smoke-arcade -CaptureAudio
```

The headless runtime also accepts these options directly.

| Setting | Example | Effect |
| --- | --- | --- |
| `QILIN_PICTURES` | `1800` | Exit after presenting picture 1800 and writing its requested captures. |
| `QILIN_PRESS` | `start@120-440/40,a@575,rt=210@1100+800,2:stick-x=90@1370+30` | Repeat Start every 40 pictures through picture 440, press A for 10 pictures, hold partial throttle on port 1, and steer on port 2. Analog values run from 0 to 255 with stick centre at 128. A repeat can be held: `a@100-400/40+5` presses A for five pictures every forty. `QILIN_PRESS_2` to `_4` take the same events for ports 2 to 4. |
| `QILIN_SHOT` | `frames,@600,840,1440` | Write just those pictures as PPM files. To sample regularly, use `frames,30,600-1500`. |
| `QILIN_DUMP` | `memory,600,1440` | Write a main RAM dump at each listed picture. |
| `QILIN_SHOT_SCREEN` | `1` | With `QILIN_SHOT`, headless: also write each shot as the screen shows it (`screen_<n>.ppm`). |
| `QILIN_RESIZE` | `1920x1080@600,720x1280@900` | Headless: resize the screen at those pictures. |
| `QILIN_LOSE_DEVICE` | `900` | Pretend that the graphics driver stopped at that picture: the game must go on. |
| `QILIN_WAV` | `mix.wav` | Record the stereo mix as 44.1 kHz, 16-bit PCM. |
| `QILIN_SCREEN` | `640x480` | The headless screen's size, 64 to 8192 each way (1280x960 if not set). Ignored with a window. |
| `QILIN_SCALE` | `1` | Host pixels per Dreamcast pixel, 1 to 8, over the settings file's `internal_scale`. |
| `QILIN_SAVE_DIR` | `D:\scratch\profile` | The data folder (settings, VMU and flash images, log) in place of `%LOCALAPPDATA%\qilin\wheeler`, `~/Library/Application Support/qilin/wheeler` or `$XDG_DATA_HOME/qilin/wheeler`. `WHEELER_SAVE_DIR`, when set, is used before it. |

Development switches, read at start-up. Those marked *set* are on when the variable is set to anything; the others are on when it is set and does not start with `0`.

| Setting | Effect |
| --- | --- |
| `QILIN_DUMP_SCENE=<picture>` | Print every strip of the first render at or after that picture to stderr. |
| `QILIN_TRACE_RENDERS` (*set*) | Log each render's frame buffer, format and clip, and textures read from where a render wrote. |
| `QILIN_TRACE_BUS` (*set*) | Log every guest access to a mapped device. |
| `QILIN_TRACE_MAPLE` (*set*) | Log each Maple frame the game sends. |
| `QILIN_TRACE_SOUND` (*set*) | Log each sound-driver command. |
| `QILIN_TRACE_GDROM` | Log every GD-ROM system call with its arguments, result and caller. |
| `QILIN_TRACE_FLASH` | Log every FLASHROM system call and its caller. |
| `QILIN_INPUT_LOG` (*set*) | Log every change of the pads' buttons. |
| `QILIN_PRESENT_STATS` | Log presentation counts and timeouts every 10 seconds, not only when something timed out. |
| `QILIN_SOUND_STATS` | Log the sound queue's statistics every 10 seconds, not only when the sound ran dry or dropped. |
| `QILIN_RENDER_STATS` | Log every 600 renders where a render's time goes: building the scene, waiting for the previous render's GPU work, recording, the GPU's own time (timestamps), and the longest gap between renders. |
| `QILIN_PROGRESS` | Every five seconds of guest time, write how many pictures the game has shown to stderr (and, in a `-DQILIN_BRINGUP` build, the instruction it is at), so a run that shows nothing still says whether the game is running. |
| `QILIN_CLOCK=2000-11-30T12:00:00` | Start the console's clock at that local date and time and run it with guest time instead of the computer's clock, so a scripted run sees the same date and time every time. |
| `QILIN_PRIORITY=normal` | Leave the priorities to the system. The game otherwise runs ahead of other programs (on Windows the whole process, elsewhere the threads a picture waits for). |
| `QILIN_SORT_BY_TRIANGLE` (*set*) | Sort the translucent list by triangle instead of per pixel. |
| `QILIN_NO_DYNAMIC_BLEND` | Do not use `VK_EXT_extended_dynamic_state3` blend state, for a driver that misbehaves with it. |
| `QILIN_NO_PRESENT_WAIT` | Do not use `VK_KHR_present_wait`, for a driver that misbehaves with it. |
| `QILIN_PARTIAL_DISC` | Run an extracted folder that lacks some of `disc.json`'s files; the missing files read as zeros. |
| `QILIN_WATCH=<from>[-<to>]` | Log each instruction storing into that range of guest memory (hex). Needs a build with `-DQILIN_WATCH=ON -DQILIN_BRINGUP=ON`. |
| `QILIN_REQUIRE_GRAPHICS` (*set*) | Make `qilin_vktest`, `qilin_padtest` and `dreamcast_render_test` fail instead of skipping when there is no Vulkan 1.3 device or display. |
| `QILIN_LOG=console` | iOS only: keep messages on the console instead of `log.txt` in the data folder. |
| `QILIN_IOS_SELFTEST` | iOS only: the Simulator self test that `tools/player-kit/check-ios-kit.sh` runs. |

## Source layout

- `recomp/`: the recompiler (`qilin`) and the runtime lifted code runs on, as Metropolis Street Racer--QilinRecomp has them.
- `shinobi/`: the console below the lifted Shinobi library, in namespace `shinobi`: the boot ROM's system calls, the SH-4's on-chip registers, the real-time clock, the boot ROM's font, the GD-ROM drive and the sound CPU running the lifted driver. Shared with Metropolis Street Racer--QilinRecomp, its master.
- `dreamcast/` and `host/`: the Dreamcast hardware layer (renderer, sound chip, Maple, the F1 menu, the program's log and crash reports) and the host layer (window, Vulkan, sound, pads). Shared with every Dreamcast port; Toy Commander--QilinRecomp is their master.
- `wheeler/`: what is 18 Wheeler's own: its program (`main.cpp`: the disc, its CD audio, the console's region, the boot), its side of `dreamcast/src/game.hpp` (`game.cpp`, with the answers to Shinobi's language and sound-mode queries), its known build and its tests.

Shared files are changed in their master and copied here with `tools/shared/sync.py`; the test `shared_files_check` fails when a copy differs ([docs/shared-code.md](docs/shared-code.md)).

Before changing anything, read [docs/shared-lessons.md](docs/shared-lessons.md): how faults are found, how improvements are judged, and what each fault taught, for all 18 sister ports.

## Base

The project started from [MetropolisStreetRacer--QilinRecomp at `6a25055`](https://github.com/Qilin1066/MetropolisStreetRacer--QilinRecomp/commit/6a25055). See [THIRD_PARTY.md](THIRD_PARTY.md) for dependencies and licences.

## Licence

All rights reserved. No licence is granted for this project's own code or documentation: nobody may use, copy, change or distribute it without the owner's explicit written permission ([LICENSE](LICENSE)). Third-party parts keep their own licences: [THIRD_PARTY.md](THIRD_PARTY.md).
