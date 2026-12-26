# Open work

## Comparing two builds

`QILIN_EXACT=1` makes a run repeatable, for comparing two builds (`dreamcast/src/clock.hpp`): guest time is counted from the lifted code's polls (25 ns each, or as many as given, 2 to 100000), not taken from the computer's clock; the blanks, the timers, the sound CPU, the mixer and the CD's music follow it on fixed guest times, the console's clock and a new memory card start at 2000-11-30 12:00, and there is no sound device. Two runs with the same `QILIN_PRESS` and the same save folder are then equal: every 60th picture's main, video and sound RAM, sound registers and all sound heard so far are in the log as hashes ("exact: picture ..."), and `QILIN_SHOT`'s pictures are the same files. A change that should alter nothing is proven by equal lines from the build before and after it; the first line that differs says where to `QILIN_DUMP`. It is slower or faster than the console as the computer allows, so not for playing or timing. The way to the road: `QILIN_PRESS=start@120-900/40,a@160-900/40,rt@920+2080`, driving from about picture 1020.

## A lost graphics device

A lost graphics device (`VK_ERROR_DEVICE_LOST`: the driver stopped or reset the GPU) doesn't end the game (`draw_again`, `dreamcast/src/video.cpp`, from Billy Hatcher's). `check` throws `qilin::host::DeviceLost` on a thread that asked for it (`throw_lost`; `drawn` does, around all that draws, on the window's thread); any call that fails asks a fence whether the device is gone, as most have no way to say so. The game's time and sound stop, the saves are written, the window, the device, the renderer and the menu are made again (a driver that offers no device yet is waited for, up to 30 seconds), and the scene under way is drawn anew from the console's memory. The controllers stay open, with their ids and ports (`Display::leave_pads`). Not brought back: pictures drawn before. One the game draws once and only shows is black until it draws again. The third loss within two minutes ends the game with the reason; so does one while everything is being made again. `QILIN_LOSE_DEVICE=<picture>[,<picture>...]` pretends one at those pictures; `dreamcast_render_test` loses it at every checked call of a picture in turn.

## Later

Wanted, and what each takes. The shared parts (`host/`, `dreamcast/`) are done once, in Toy Commander, for the three Dreamcast ports:

- **A graphics card that is lost** (a driver update or reset): the game ends with the reason. Going on takes making the device, the display, the menu's pictures and the renderer anew, with the textures taken from the console's memory again (pictures drawn to a texture are lost until drawn again), and a switch that pretends the loss to test it.
- ✅ **Touch controls** on Android and the iPad: the shared overlay (`dreamcast/src/touch_controls.hpp`), steering at the left, gas and brake at the right.
- ✅ **The settings menu in the player's language** (`dreamcast/src/menu_phrases.inc`; `menu_text.hpp` says how to add a phrase or a language). Left: the Android app's own texts, moved to `strings.xml`.
- **At most 30 pictures a second while a phone is hot**: the system's thermal state read once a second, and the extra pictures held back while the game keeps its speed.
- **Brightness, contrast, gamma, saturation and a colour blindness aid**: a term in the shared display's last pass.
- **Sound**: a night mode, mono for one ear and balance at the end of the mixer; the volume changed over 10 ms instead of in one step; the sound device opened on a thread of its own.
- **The display**: vsync changed without making the swapchain again, and present fences instead of waiting for the card to be idle before one goes. Both want trying on several drivers.
- **After a crash**: the callers listed in the report, and outside Windows, where no box is shown, a word about it and where the log is at the next start.
- **More memory on an iPad** (an entitlement): only if a game turns out short of it, as a free Apple account may not be able to sign it.
- **RetroAchievements**, which Metropolis Street Racer's port has: first whether a set exists for the game.
