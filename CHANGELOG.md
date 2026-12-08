# Changelog

## 0.1.0 development

- Set up the C++23 Dreamcast recompiler, Vulkan 1.3 runtime and common Qilin launcher.
- Added identification and SH-4 startup relocation for the European GD-ROM (MK-5106450 v1.700).
- Adapted desktop player-kit and iOS build scripts to the project.
- Lift the retail bootstrap's TLB setup and hand control to the main program.
- Follow untranslated SH-4 aliases and bounded switch tables. Lift calls through either floating-point register bank.
- Route hardware interrupts through the disc's installed Katana exception entry.
- Run the embedded AICA driver as lifted ARM code and add the ARM lift to the launcher build.
- Resume Katana tasks through the game's context save and restore routines.
- Keep unchanged generated sources available for incremental host builds.

### Gameplay replay and capture

1. Address any of the four Maple controller ports in a replay.
2. Keep a replay-controlled port connected from startup so multiplayer menus can find it.
3. Script horizontal steering at any stick position.
4. Script the vertical stick axis independently.
5. Vary trigger pressure from 0 to 255.
6. Combine scripted button presses with a live controller's buttons.
7. Apply the last active event on each analog axis, including zero pressure.
8. Store a repeated press as one event regardless of how long it repeats.
9. Evaluate holds and repeats without overflowing at the end of the picture counter.
10. Reject malformed numbers, reversed ranges, and incomplete replay events.
11. Keep the previous script when a replacement fails to parse.
12. Report invalid replay and capture options before opening Vulkan.
13. End a run at a specified picture and log the reached count.
14. Write the final picture's screenshot and RAM dump before exiting.
15. Capture explicitly selected picture numbers as well as regular intervals.
16. Sort and deduplicate exact capture schedules.
17. Require a complete, valid list for scheduled RAM dumps.
18. Create capture folders automatically, including Unicode paths.
19. Validate both headless screen dimensions and reject trailing input.
20. Require a valid whole-number internal resolution scale.
21. Use the full 64-bit picture count for scheduled scene dumps.
22. Read the displayed framebuffer for scripted screenshots.
23. Use the displayed framebuffer for F9 and skip it if a resize replaced the image.
24. Reuse the Vulkan readback buffer across captures.
25. Check screenshot dimensions, header writes, and pixel writes.
26. Reuse the CPU buffer used to strip alpha from PPM captures.
27. Check WAV header, sample, seek, flush, and close operations.
28. Preserve large WAV offsets and stop before the RIFF size field overflows.
29. Close the WAV after the last complete block on normal exit.
30. Run Arcade, Parking, Score Attack, and Versus with isolated saves, fixed limits, capture checks, and optional audio verification.

### Disc compatibility

- Fix GD-ROM CHD track offsets for images with inter-track gaps and four-frame alignment.

### Gameplay verification

- Initialise the PowerVR punch-through threshold so transparent tree texels leave the scene visible.
- Complete the first Factory I parking stop in the Windows smoke replay and capture the result.

### Shared runtime fixes from Toy Commander and Metropolis Street Racer

- SH-4 FTRC: a NaN converts to 0x80000000, as the console does (Metropolis Street Racer 9611f55); the QEMU reference build keeps its own answer.
- PowerVR, translucent lists the renderer sorts itself: no draw writes depth, so a nearer translucent surface no longer hides one sorted behind it (Metropolis Street Racer d033b7d).
- PowerVR with MSAA: sorted translucency keeps each sample's depth-tested coverage and blends against each opaque sample, so ribbons and smoke have no seams along their triangle edges; GPUs without post-depth coverage keep the triangle sorter (Toy Commander 67553c5; shaders rebuilt).
- File store: a path through a file (ENOTDIR on Linux and macOS) is a missing file, not an unreadable one (Toy Commander c845bf7).
- Add a stick dead zone setting (F1, Controls, or stick_deadzone in [controls]): 0, the default, keeps the game's own handling; up to 50 percent of the left stick's travel reads as the centre, the rest rescaled over the whole range. Kept in step with Toy Commander and Metropolis Street Racer.

### Changed

- Launcher 16 (`tools/player-kit/launcher/`): the same launcher folder as every sister project, the union of their copies (it was at launcher 8): the shared file handling fixes, Toy Commander's several games per download, Wii Play's Dolphin disc images, Road Rage's image extraction, shader preparation, disc library scan and crash report, and Metropolis Street Racer's bounded file reads and safer program swaps. Each game-specific feature is a `game.txt` key, off by default; ADOPTING.md lists them.
