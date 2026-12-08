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
