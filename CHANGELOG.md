# Changelog

## [Unreleased]

- This update builds the whole game once more, as at the first start; your saves and settings stay as they are.
- The launcher says where the compiled files go as you choose your disc, and lets you pick another folder there.
- Linux and Steam Deck: the downloads read Nintendo's Switch 2 controllers by USB cable (they need the system's libusb, and leave to open the controller, which the `steam-devices` rules give).
- Setting the game up with `--setup` says at once that Vulkan 1.3 or room on the drive is missing. It built the game all the same. A folder with too long a path is named as the reason when a build fails.
- Linux: started by a program that is an AppImage, the launcher no longer takes that program's libraries for a missing graphics driver.
- Reports leave out your account name in Windows' short form (`ALICES~1`), where the home folder is reached by a link, and where the name has accents, too.
- When the game froze and Windows closed it, the launcher says so.
- "This download is incomplete" is said only when a file is gone. A file that an antivirus holds for a moment is waited for.
- The launcher starts faster from FAT and exFAT drives (many USB sticks and cards): the game's files are no longer read whole each time.
- A disc's `.cue` or `.gdi` on a USB drive that got another letter, or on a card that is found in another place, no longer has the game built again.
- Files that Finder or Explorer leave in the download's folder no longer have the game built again.
- Linux: the game is compiled for one C library version (2.35) instead of your system's own. It keeps starting after Bazzite, Silverblue or SteamOS go back to an earlier image, and inside a Flatpak's or Steam's container.
- The game no longer stops with "a jump or call to an address with no function" where a driver speaks at the end of a match, where a model is cut by the front of the view, or where one is drawn with a highlight.
- Android: with another window over or beside the game (a floating panel, a chat bubble, a split screen), touching the game puts it in front again, and the pause says why it is there. It stood still for as long as that window had the focus.
- Android: the pause for another window no longer begins before the first picture.
- Android: the system's bars no longer lie over the game.
- Android: back from another app, however short the time away, the window's surface is made anew, where some makers' drivers refused the old one until the game ended.
- The game's last picture stays on the screen while it is paused for another window, and while its own window is being resized. It was black.
- A pause for another window no longer wipes another message away, such as the one that a save couldn't be written.
- Phones and tablets: textures no longer in use are given back as the app leaves the front, or when the system is short of memory.
- A disc image that can't be read for a moment (a USB or network drive asleep, unplugged or out of reach) no longer ends the game: it is read again, and if that doesn't help the game pauses and asks you to connect the drive, with "Try again" and "Quit". While a read goes unanswered the game stands still and says so, and its window can still be moved and closed.
- When the graphics driver stops, the log holds the driver's own reason, where it gives one.
- Texture packs: a texture keeps one name every time. Bytes the picture doesn't use (padding, unused colours, the colours' place in memory) no longer change it, in any texture format. Packs made before still work.
- A mistake in a picture's drawing list, or a texture that gives two different sides where the console takes one, no longer ends the game.
- Experimental builds (a disc from another region or version): the switch between the game's library tasks is now recognised by its shape. Without it, such a build stops the first time those tasks take turns.
- Settings: a file cut short by a power cut is taken from the last good copy, as an empty one already was.
- Windows: earlier saves are kept in a very long data folder too.
- Android: **Restore saves** waits for a game that is still closing, so that its last save doesn't replace the restored ones.
- At internal resolutions above 1x, pictures put together from texture tiles no longer show lines where the tiles meet, nor in windows narrower than 4:3.
- The graphics memory SMAA and FSR used is given back soon after they are turned off, and a screenshot the graphics card has no memory for is left out instead of ending the game.
- A key or stick held as the menu closes no longer blocks the controls for longer than a moment.
- Full screen moved to another monitor takes that monitor's refresh rate.
- Sound: when the system changes to another playback device (a Bluetooth headset connecting), the game no longer stands still until that one is open.
- Steam Deck: in game mode the full screen box in the menu is the desktop's setting only, F11 leaves the game over the whole screen, and the screen's refresh rate is left to game mode.
- The first press of Enter, or of a controller's A, answers the menu's questions ("Disc?", "Quit?", "Sure?"), and one held since the game answers nothing. The first press did nothing, and without the arrows or the D-pad none did. The same goes for the launcher. A controller's B now answers "Quit?" and "Sure?" with no, as Esc does.
- A knock of the Jump Pack that begins and ends between two pictures is felt.
- The files that let the game start with its shaders ready are written when you open the menu or quit, no longer in the middle of play. Quitting closes the window at once.
- Dumping textures and F9's capture no longer hold up the picture: their files are made in the background.
- The settings menu is drawn only a few times a second while nothing in it changes, and it opens without waiting for a slow or sleeping drive.
- PNG textures of a texture pack load a little faster. On Windows they and saved pictures work in very deep folders too.
- Sound: a switch that mutes the game and keeps its volume, on the Game page, and "Mute the sound" on the Controls page, to which you can give a key or a button. New there too: both sides mixed into one (mono), the balance between left and right, and a night mode that makes quiet things louder and holds loud ones down.
- Picture: brightness, contrast, gamma and saturation, and an aid for eyes that see red, green or blue weakly (Display, Colours). Until you move them, the picture is exactly what it was.
- Display, "In one press": Light, Balanced or Best set the picture's quality for a weak, a usual or a strong graphics card; Least delay turns vsync off, so that a press shows sooner (the picture may tear).
- "Test the controllers" on the Controls page shows what each connected controller does just now: its buttons, sticks, triggers and battery. Every button can be tried: the controllers leave the menu alone meanwhile, and B or Circle held for a second ends the test.
- The frame times (F3) say what holds the frame rate back, the graphics card or the processor, when one of them does.
- Phones and tablets: move each control on the screen to where you want it ("Move them"; on a computer with the mouse).
- Android: with no controller connected, the device's own motor can play the rumble, and "Feel each press" adds a short tick to each press. Both are off until you turn them on.
- Phones and tablets: "Ease off..." on the Display page (off until you turn it on) leaves out anti-aliasing and upscaling while the device is hot or told to save its battery.
- Android: uninstalling the app offers to keep its data.
- New: [help when something doesn't work](docs/troubleshooting.md).
- Launcher 48: moving the files folder, or unpacked discs, to another place no longer loses the rest of a file the drive couldn't read to its end. Such a file stays where it is, and the launcher names it.

## [0.4.0] - 2026-12-27

- The settings menu and the hint at the start call a controller's buttons by the names on your controller: View and Menu, Create and Options, Cross or Circle, instead of an Xbox 360 controller's.
- Android: the app speaks German, French, Spanish and Italian as well as English: your phone's language, or the one chosen for the app in Android's settings.
- On a computer busy with other programs the game keeps its speed: each picture begins at its time, however late the system wakes the game. A scene that needed most of its time for a picture could drop to half its speed. Loading ends as soon as the disc is read, never a picture later.
- Linux, Steam Deck, Mac and Android: on a device busy with other programs the game's work goes first, as it already did on Windows. On Android the system is also told how much time the game's pictures need, so that it gives them fast enough processor cores.
- Macs, phones and other ARM devices: pausing can no longer put the game's clock back by a hair (under a ten-thousandth of a millisecond), which could upset one of the game's timers. Found and checked with a stress test on an Apple M1; not seen in play.
- When the graphics driver stops or restarts (a driver update, a graphics card overheating, the PC woken from sleep), the game goes on where it was, each player with the same controller. It ended, and what wasn't saved was lost. While no graphics card is there, the window waits for one and can be closed. If it happens three times within two minutes, the game ends and says why.
- Phones and tablets: play without a controller. Touch the screen and the Dreamcast controller is drawn on it: the stick under one thumb, L and R under the other, pressed further the higher your thumb is. Slide from L or R onto A, B, X or Y to hold both. Size, strength and a left-handed layout are in the menu, and they go away when you connect a controller.
- Phones and tablets: the settings menu works with a finger: it scrolls, and its buttons are larger. The cog at the top of the screen opens it.
- The settings menu and its notices speak English, German, French, Spanish and Italian, in your system's language; "The menu's language" on the Game page changes it. If a wording reads wrong in your language, tell us and it is corrected.
- The settings menu: a long note goes on in the next line, where it ran off the right edge of a smaller screen.
- Phones and tablets: the settings menu leaves out what only a computer has (full screen, the choice of display, refresh rates of monitors, other windows).
- Android: a new installation pauses the game while another app is in front: in split screen, under the notifications, on a call's screen. It goes on when you are back. "Pause when another app is in front" in the menu turns this on or off.
- Phones and tablets: the hint at the start and the list of keys name what a phone has (Back, a controller's Back + Start) instead of F1 and F11.
- Steam Deck: in game mode the game starts full screen. Its small window was enlarged and blurred.
- When the game stops with an error, the launcher offers "Save crash report": one file with the logs and your newest F9 capture, to send with a report. Nothing is sent by itself.
- A save that can't be written (a full or locked drive, one taken out) is told on the screen, kept, and tried again every few seconds until it is written. If the last part of a save failed, the game said it had saved and only the log knew. Closing the game with such a save warns you once first.
- Smoke, explosions and parts of the display no longer lose square or ragged pieces when many see-through things overlap in a picture the game draws in two parts.
- Sound: on a Bluetooth headset whose microphone is in use, and other devices of a low sample rate, music and voices no longer have a harsh hiss or ringing over them. Every other device sounds exactly as before.
- Music from the disc no longer stops the other sounds or holds up the game when the drive is slow to answer (one that was asleep, a card reader, a network folder). More than four seconds are read ahead; if the drive takes longer, only the music is silent, and it goes on at the right place.
- "Previous saves" lists each copy under the date it was made on, also after your computer's clock was ahead and then set right.
- After later updates the game is built again only when its code has changed. This update builds it once more.
- The launcher's download line and building time are wholly in German, French, Spanish and Italian. The time left was in English.
- The launcher calls a disc image damaged only when it is. A full drive or a folder that can't be written to is named for what it is.
- Windows: a download or update in the launcher that breaks off goes on where it stopped. It began again from the start.
- The launcher finishes an update that was cut off (a power cut, say) the next time you start it, and its leftover folder of over 1 GB is removed. A "Play ..." file to start is always there.
- The launcher's Update button finishes. 0.3.0 and 0.3.1 still stay at "Unpacking and installing..." when updating to this version, though it is in place by then: end the launcher (on Windows with Task Manager, or restart the computer) and start it again.
- The launcher waits longer for an antivirus that is still reading the game it has just built, and tries once more when one is in the way, where the build used to fail.
- The launcher says so when its folder is on a drive that was taken out during a build, or when the drive with the temporary files is the full one.
- Building leaves less on the disk: the recompiled code goes once the game is built (not on a Mac), and on Linux no second copy of it stays in your home folder.
- "Room on the disk" in the launcher also shows the download itself and what updates that didn't finish left beside it, which can be removed there.
- The launcher's line on which file to choose is in German, French, Spanish and Italian too.
- Windows: the game starts a little sooner.
- Windows: a disc in a very deep folder (paths of more than 260 characters) is found by the launcher and read by the game, on a network drive too, with the track files beside a `.cue` or `.gdi`.
- Windows: a saved copy of the memory card can be restored when the data folder is very deep in others (paths of more than 260 characters).
- Windows: a file with half a character in its name (rare) no longer ends the program when it lies in a folder the game reads (its data folder, texture packs).
- Linux: building the game takes less time and much less room.
- Mac: textures seen from far away have the detail the game asks for. Some were drawn too sharp (shimmering) or too soft.
- Mac: with MSAA on, see-through things no longer hang the graphics and end the game, and are no longer blended two or four times over.
- Mac: with MSAA on, a picture drawn in parts keeps the parts drawn before. Each part blackened the rest.
- Android: a phone that goes off or restarts just after the game was built or copied no longer leaves half a game that counts as ready. The app sees that it isn't whole and offers to build it.
- Android: when memory is short and Android ends a part of the build, that part is started again, up to twice, instead of the whole build stopping. After that the app says that memory ran out.
- Android: a copy or a build that was cut off is told of when you next open the app, with what to do.
- Android: a notification says when a build or a copy has ended while you are in another app, or why it failed.
- Android: Play pressed right after leaving the game waits until it has ended. The new game could be closed together with the last one.
- Android: plain messages, with what to do, when the game has to be built first, when an SD card or USB drive is taken out during a copy, and when the phone doesn't give the app its storage. In that case the app asked for the game again; it now says that your game is still there.
- Android: a saves file that was cut off while it was copied is always refused, and your saves stay as they are. One cut exactly between two files was taken for whole, and only the saves before the cut came back.
- Android: when restoring saves fails half way, all the saves you had are put back. Some were from the file then, and some your own.
- Android: up to four of the game's files are compiled at once, as far as the phone's memory allows. Many phones compiled only one or two at a time.
- Leftover files of up to 100 MB in the data folder, from a game that ended while it saved its compiled shaders, are removed.
- RecompLauncher shows a copy of the European disc that matches Redump's record (a `.cue` with one `.bin` per track) as verified.
- The download has the full licence texts of the Vulkan headers.
- A `gamecontrollerdb.txt` saved in Windows' Notepad is read in full. One saved as "Unicode" gave no layouts, one saved as "UTF-8 with BOM" lost its first.
- The screen may turn off, as in other programs, once the game has been paused and untouched for a minute: its menu is open or it waits behind another window. The game kept it lit, on a phone until the battery was empty. The game and its sound wait where they were.
- Android: the phone's screen is asked for the rate of the game's pictures. A 90 Hz screen can then show each for the same time, and one at 120 Hz needn't refresh twice for each.
- What the game draws takes less of the processor: in a drive of a minute and a half the game's main thread needed about 6 % less. Good for a phone's battery, and for a computer that only just keeps up.
- The routine that places the points of the road, the trucks and the scenery is written anew for current processors. The game's main work takes about a tenth less processor time while driving.
- The processor rests while the game waits for the disc or for its sounds to be loaded, where one core was kept busy. From the start through the menus into a drive the game's main work takes about a third less processor time.

## [0.3.1] - 2026-12-25

- Windows: a memory card that a virus scanner or a cloud folder is using at that moment is waited for, two seconds at most, where the game stopped at once with a message.
- iPad: the picture no longer stands still for the rest of the run once you have left the app, or opened Control Centre or taken a call over it, and come back.
- iPad and Android: out of the app the game waits, its sound too, and goes on where it was when you come back. The settings changed in a menu left open and a save being written are finished as you leave, in case the system ends the app meanwhile.
- Android: the game stays sideways when the phone is held upright, where it became a strip across the middle.
- Android: closing the app while a save is being written gives it up to five seconds to finish.
- Another region's or version's disc is called an experimental build in every message, in the launcher and in the app.
- Linux: started from a launcher that is an AppImage (Quiver's Linux download), the build and the game no longer get that launcher's own programs and libraries, and an update uses the system's curl and tar, not ones packed in the AppImage.
- Linux: the bundled compiler ignores a developer's include and library settings (CPATH, LIBRARY_PATH, Nix's, ZIG_LIB_DIR), which could make it build the game against the wrong headers; build.log says when it left one out.
- Linux: when the system's security rules (SELinux, AppArmor) refuse to start the bundled compiler from where the download was unpacked, the message says so, instead of saying the file isn't marked as a program.
- Bazzite and Fedora Atomic: without Vulkan, the launcher suggests rpm-ostree, as dnf can't install there; and a disc kept in the download folder is still found after the folder is moved, though /home is a link there.

## [0.3.0] - 2026-12-25

- Settings menu: "Menu size" (60 to 200%) makes the menu's text larger or smaller, "Picture settings back to the defaults" undoes the Display page's picture settings alone, and "Try it" beside the rumble's strength shakes the controller. Going back to the default controls now asks first, as one press threw away every key and button you had set.
- A settings file a power cut left empty or full of zeros no longer means starting from the defaults: the last good start's settings are used, and the damaged file is kept beside it.
- Turning vsync on in full screen picks the even refresh rate at once, not only after leaving full screen.
- The Windows download is started on Windows before it is released, and the game can use folders deeper than 260 characters where Windows allows it. The Mac app tells Finder which macOS it needs (14.5), so an older one says so before you start.
- The downloads' README says what to do about Windows 11's Smart App Control, drives formatted as FAT, a controller Linux doesn't find, and how to set the game up on a Steam Deck.
- Graphics: short of graphics memory, a texture pack's picture gives way to the game's own and a texture is drawn smaller, and a frame's work waits a moment for its memory, where the game ended.
- Graphics: a window whose picture is refused for a moment (the screen changing mode, the graphics driver restarting, another program full screen) no longer ends the game: it is asked for again; and the log says when no picture has reached the window for three seconds.
- Graphics: two graphics cards of the same name can be told apart, and each card keeps its own file of compiled shaders, so changing between two no longer brings the first start's stutter back. Without a graphics driver the log says plainly that the picture is drawn on the processor, and slow isn't taken for hung.
- Graphics: with the disk full or the folder not writable, the compiled shaders are no longer written anew every two seconds, which kept the disk busy for the whole run.
- Graphics: at exactly the window's size the picture is no longer softened in places; on a phone held sideways it can't come out squeezed.
- Mac: with vsync in full screen, a mode of the desktop's size but a quarter of its sharpness is never chosen.
- Windows: a save, a memory card or settings file copied with a read-only mark is written all the same; every save to it failed.
- Windows: signing out, restarting or shutting down with the game open ends it properly too, the save and the settings written first; a cancelled sign-out leaves it running. Windows doesn't tell a program with a window this the way it tells of Ctrl+C.
- A crash waits, two seconds at most, for a save or the settings being written at that moment, which were lost with it.
- Android: "Back up saves" and "Restore saves" in the app write and read a zip of the memory card, flash memory, earlier saves and settings, for a new phone or before uninstalling; a restore can be undone at once.
- Android: "Restore and restart" in the settings menu opens the game again; it only closed it.
- Building the Android app tries again when a server refuses one of its downloads.
- Settings menu: "Quit the game" asks first; "Copy details for a report", "Save a screenshot" and "Open the data folder" on the Game page; on Android the phone's Back button opens and closes the menu instead of leaving the game.
- Android: copying a disc and building go on with the screen off or another app open, with a notification saying how far they are; Android could end them halfway.
- Android: what a build has compiled is kept, so a stopped build goes on where it was and an update compiles only what changed. A file whose compiler Android ended for want of memory is compiled again on its own.
- Android: when the game stopped with an error or for want of memory, the app says so when you are back in it.
- Android: "Stop" ends a copy or build, and "Remove the game from this device" frees the disc copy and the build, gigabytes; the saves stay. The app's buttons no longer lie under Android 15's status and navigation bars.
- Android: a cloud folder still loading is waited for instead of being read half; room Android can free itself counts as free; a device without a file picker is told so. A controller's rumble has the permission it needs.
- F12 saves the picture as a PNG in `screenshots/` in the data folder, unless F12 is one of your controls.
- The window opens where and as large as you left it (maximized too), always within the screen, and can't be made too small to use.
- After the computer has slept the game waits, its settings open (Game page: *Pause when the computer sleeps*, on). Off unless you tick them: pause when another window has the focus, and when a playing controller is disconnected.
- After the computer has slept the game goes on where it was; its clock used to jump ahead by the whole time.
- The "F1 or Esc: settings" hint shows at the game's first start only.
- Controllers: the Share button, back paddles and touch pad can be bound; steering wheels SDL has no layout for work as a controller; a `gamecontrollerdb.txt` in the data folder or beside the game is read; on Linux a controller your account may not read is named, with what to install.
- Alt+Enter works with the keypad's Enter too, and the picture follows the window's size while you drag its edge.
- Sound: when it keeps running dry a little more is held ready until it is calm again, so it stops crackling; changing the volume can't hold up the game; two devices of the same name can be told apart.
- Graphics: if the best graphics card's driver won't start, the next card is used; a processor-drawn one is taken last.
- Graphics: without enough graphics memory for the internal resolution, MSAA, SMAA or FSR you chose, the game lowers it or goes without and says so, instead of ending.
- Graphics: AMD FSR 1 no longer reads past the picture's edges when it sharpens (a wrong line of pixels there on some cards); textures share memory, so new scenes load with fewer hitches; without vsync a G-Sync or FreeSync display keeps following the game.
- After a start that never showed a picture, the next one leaves other programs' Vulkan overlays out; `QILIN_VULKAN_LAYERS=off` always does.
- Crash reports say what kind of crash it was and where, and on Windows a box gives the reason when the game was started without the launcher. The log names the computer, the graphics driver, overlays and the settings you changed, and says when the game has stood still for ten seconds.
- Short of memory, the game waits a moment for it instead of ending at once.
- Ctrl+C, closing the console window, or signing out ends the game properly, with the save being written finished; on Linux and macOS closing the terminal it writes to no longer kills it.
- The settings file isn't written when nothing changed; an edit you make while the game runs is kept as `.edited`; a settings file that is a link stays one.
- Building it yourself: a source file whose download is refused is tried again three times before the build stops.
- The recompiler finds functions known only from a pointer in data that follow zero padding after a function nothing calls: the game's own test-stage menu (0x8C076E60) and two routines of its graphics library, any of which would have stopped the game if reached. From Metropolis Street Racer: also callbacks that set the next function's arguments and run on into it.
- The mouse cursor hides after three seconds without the mouse over the game's window, and comes back when it moves, clicks or scrolls, or leaves the window (shared from Toy Commander).
- Texture packs (shared from Toy Commander): a mip-mapped 16-bit texture has one name. The three texels stored before its smallest level, which nothing draws and the game never writes, are left out of its hash; they held whatever video memory had before, so the same texture was dumped under several names and a replacement matched only some of the time. A replacement saved under such a name is still used when those bytes match, as before.
- Sound CPU: at the end of a run (a stop, or the game returning to the boot ROM) the sound chip is no longer unhooked from the lifted sound CPU while that CPU's thread is still running: its session lives, as the guest memory does, until the process ends. The chip's hooks are also published atomically now (shared files from Toy Commander), where they were a plain struct written under that thread, a data race at exit.
- Sound CPU (shared from Metropolis Street Racer): the sound driver's register writes and reads reach the sound chip at the driver's own time, not when the computer ran its thread. A timer interrupt taken late (a slow wake, a busy computer) keys its notes on at the timer's tick, and the main loop's writes land at its own clock under the cycle budget. The mixer stays 3 ms behind the present to leave room for that (the chip's `sound::sync_to` and access time, from Toy Commander's shared sound code).
- Settings and captures: the settings saved by F3, full screen (F11, Alt+Enter), closing the menu and the game's own sound option, and F9's capture for a report, are written on a thread of their own. They were written, with a sync to the disk, on the thread that presents the picture, which stopped while the disk worked (a moment for the settings, longer for a capture of several pictures). The newest settings are the ones written; a failure is still said in the menu and the log; quitting and a fatal stop wait for what is being written.
- Saves: a fatal stop (an error message and the end) right after the game saved, or just after the settings changed, writes them before the end, as quitting does. They were lost.
- Sound CPU (shared from Metropolis Street Racer): the driver's timer interrupt comes on time again, 1 to 4 samples after the timer's wrap on average on the Arcade route (62–73 % at once) instead of about 14 (a third of a millisecond). The thread wakes a little before the interrupt and waits the rest out without running the driver. That costs a little host time on Windows: the route's first 45 s take 0.38 of a host core, against 0.32 before.
- Sound CPU: a slow-waking computer (wakes from a timed wait later than about 0.65 ms) no longer turns every idle wait of the sound driver into polling. A stopped game clock (the settings menu) no longer lets a driver held by its cycle budget run on a millisecond every quarter of a second.
- Sound CPU (macOS, iOS): the driver's waits time out on the monotonic clock. Before, the system clock being set back (a time server's correction) could stall the sound driver for that long.
- Sound CPU (shared from Metropolis Street Racer): the sound driver runs no faster than the Dreamcast's sound processor could, instead of going round its 64 channels many times faster than the chip in a race and holding a host core. Its interrupts and timers keep their timing. The Arcade route's first 40 s, into a race, now take about a third of a host core instead of nearly all of one. `QILIN_SOUND_CPU_MHZ=0` lifts the limit.
- Sound CPU: a store from the main CPU to sound RAM (a command for the driver) wakes the waiting driver at once, instead of up to a millisecond later.
- Sound CPU (shared with Metropolis Street Racer): the sound driver's thread sleeps while the driver only waits, until its next timer tick, the next sample's interrupt or a store from the main CPU, instead of holding a host core all the time. Calls' return addresses pushed again, a value stored where it already is, and a register store that changes nothing no longer count as work: the thread now sleeps three quarters of the time while the game is silent and about half of it in the menus, and in one measured run of the first 40 seconds of the Arcade route the whole game used about 30 % less processor time (0.86 cores instead of 1.22). In a race the driver's round of its 64 channels' state is work, and keeps its core.
- Sound CPU: the driver's timer, reloaded in its interrupt's handler, counts from the timer's wrap, as on the chip, so a late wake or a busy computer no longer stretches the driver's 1,002 Hz tick (music tempo, envelopes); a reload so late that the timer has wrapped again since gets the next interrupt at once, so no tick is lost.
- Sound CPU: the one-sample interval interrupt (bit 10 of SCIPD and MCIPD) is raised at each sample, as the AICA's manual has it. A driver starting the chip's own DMA, which the port doesn't run, is logged once.
- Sound chip (shared with Toy Commander): each channel's envelope is played (attack, the two decays and the level between them, key-rate scaling, the loop-start link), a key off fades out at the channel's release rate instead of cutting the sound at once, and the LFO's vibrato and tremolo are played; the effects DSP runs the sound driver's own program (reverb and echo through its ring buffer in sound RAM); each channel's resonant low-pass filter is played with its own envelope, its cutoff following Yamaha's chart (about an octave per 0x200) instead of opening far too soon.
- Sound chip: the effects DSP reads its program as the Dreamcast's chip lays it out, not the Saturn's (TEMP's addresses, the ring buffer's address and each step's coefficient came from the wrong bits), so the reverb no longer comes out two to four times louder than the dry sound and drives the limiter for seconds at a time; a quiet signal through the DSP's ring buffer keeps its low bits.
- Sound chip: 4-bit ADPCM's difference from one sample to the next is held to 15 bits, as the chip holds it, so a loud engine sound no longer sticks at the top or bottom of the range with a DC offset to its end; the output's DC offset is taken out below 4 Hz, as a line output does, so it no longer uses up the headroom and gets squeezed by the limiter.
- Widescreen: in the chase view behind the truck the HUD's corner pieces (the destination and time limit, the load and pay, the speedometer and gears) move out to the screen's corners, as in the cab view; they stayed in the middle 4:3.
- Widescreen: in split-screen Versus each player's pay and speedometer move out to their own view's corners, which the game already draws wider; they stayed in the middle 4:3. The time and lap bar between the views stays in the middle.
- The draw distance is a setting like the others: kept in `wheeler.ini` (`draw_distance` under `[display]`) and chosen on the settings menu's own Graphics page, instead of in a file of its own, `draw-distance.txt`, which deleting `wheeler.ini` for the defaults left behind and RecompLauncher couldn't see. An earlier version's `draw-distance.txt` is moved into `wheeler.ini` on the first start (a number the menu couldn't show, such as 3, becomes the next one down).
- Android: the disc's boot program is taken as the desktop launcher takes it (`qilin extract --program`), so a reissue whose IP.BIN names a renamed copy of `1ST_READ.BIN` builds on the phone too; the build stopped at the extraction.
- Android: "Save troubleshooting log" also saves the game's settings (`wheeler.ini`) after the logs.
- RecompLauncher: the game's language and sound mode, the draw distance, the picture's shape (widescreen or 4:3), the internal resolution and vertical sync can be set from its settings, as well as full screen and volume.
- RecompLauncher: the steering stick's dead zone, rumble on or off and its strength can be set from its settings too (`[controls]`'s `stick_deadzone`, `rumble` and `rumble_strength` in `wheeler.ini`), for a worn stick that drifts the truck.
- Settings: taking an earlier version's `draw-distance.txt` into a `wheeler.ini` with a mistake in it no longer repairs the file silently before the game reads it, which hid the settings menu's word about the lines that went back to their defaults. The old file now waits until `wheeler.ini` reads cleanly.

## [0.2.4] - 2026-12-21

- Expand Dreamcast disc detection and graphics controls.
- Redact local profile paths in crash reports and GPU captures.

## [0.2.3] - 2026-12-18

- In widescreen cab view, the rear-view picture stays inside the mirror frame.

- Android: changing the system's language, text direction or font size while the game is open no longer ends it (SDL can't take its activity being made again, and quit); and the game asks a TV for its low-latency game mode.
- Android: tapping Play twice quickly no longer ends the game as it starts (a second game screen made SDL end the process); the app's screen is brought up to date whenever you come back to it.
- Android: Play with no controller or keyboard connected says so first (the game has no touch controls), with "Play anyway".
- Android: the screen stays on while the disc is copied or the game is built, so the device doesn't sleep and send the app to the background part way.
- Android: the game is built faster on the phone: its files are compiled several at a time (up to four, as many as half the cores and the free memory allow) instead of one by one, and a failure stops the others at once.
- Android: the app's instructions and the README say the GDI or CUE files need a folder of their own: Android doesn't let an app choose the Download folder itself.
- Android: changing the system language, font size or display size while the disc copies or the game builds no longer restarts the app's screen, which forgot the work in progress and offered the buttons again.
- Android: the app has an icon on the home screen (the desktop launcher's); it showed Android's generic robot.
- Android: an error that ends the game (the wrong disc, a missing Vulkan driver, a stop in the game) is shown in a message before the game closes, as on iPad; the game just closed and returned to the app's first screen.
- Another release's disc whose IP.BIN gives no region is started on a European PAL console, as the port's own build, instead of a European console with an NTSC picture (`wheeler::console_for_areas`, tested in `wheeler_game_test`).
- `wheeler --version` and `wheeler --help` answer on standard output and exit 0, as `qilin`'s do; taken as a disc's path, they opened the log, moving the last run's to `wheeler.old.log`, only to stop on a file not found.
- README: an Android section (what the APK needs, choosing the disc, building on the device, updates, where saves are and that uninstalling deletes them); the development switches `QILIN_PROGRESS` and `QILIN_CLOCK` are listed.
- The smoke runner (`tools/check/run_smoke.ps1`) passes an extracted disc folder whose path ends in a backslash correctly (the game got `D:\disc"` and didn't find it).
- RecompLauncher: the game is given its data folder as `WHEELER_SAVE_DIR` (`--save-env`), which it reads before `QILIN_SAVE_DIR`, so a `WHEELER_SAVE_DIR` set on the computer no longer sends a RecompLauncher game's saves and settings elsewhere.
- The Windows download can no longer ship a cut-off `README.txt`: a mistake in its template now stops the packaging, as on Linux and macOS (the error was lost in a pipe).
- Release notes link to the changelog (they named the file, `CHANGELOG.md`, without a link) and say what the Android APK needs (Android 13 on 64-bit ARM, Vulkan 1.3, a controller).

- Differential test (`tools/difftest`): it is now 18 Wheeler's. It had Metropolis Street Racer's code range (`MSR.BIN`'s end of code, `0x8C0EE744`, inside 18 Wheeler's code), and both machines ran the functions start-up copies to `0x8C004000` (the interrupt entry among them) over zeros instead of the copy; a function there read the wrong end of the file when the test looked for an `rts ; nop` to point repaired calls at. Both machines now hold the copy, its uncached alias counts as the same code, input repair leaves both code ranges alone, and another program than the European `1ST_READ.BIN` is refused. The harness takes the end of code from `difftest.py` and no longer treats the RAM between the copy and the program as code.
- Differential test: functions right in any floating-point mode are tried in other modes again (none were: 2,212 of this game's), a mode stop no longer counts as reading FPSCR (219 functions had their status-bit differences let through), and a run that tested nothing, or crashed the harness, fails (Metropolis Street Racer's fixes). Missing QEMU, a missing harness, a `--gen` folder that isn't `qilin lift`'s output and an `--only`/`--list` address that isn't a lifted function are said at once, before QEMU starts. It runs on Windows: the harness's results are read through a thread (Windows' `select` takes only sockets) and QEMU's memory dump is named with forward slashes. New test: `difftest_test` (no QEMU or game needed).
- `tools/check/verify_arm.py` strips only each operation's own suffixes from objdump's names, so the sound CPU's decoder reading `ldrb`, `ldrh` or `strb` as `ldr`/`str` is caught (Metropolis Street Racer's fix).
- Release notes: when the macOS download's workflow creates the release first, the notes list every download, as the Windows and Linux workflows' do, instead of only the Mac's steps.
- The Android APK's runtime is built with `QILIN_BRINGUP` off, the flags the phone compiles the lifted code with, so a build folder configured with it on can't ship an APK whose two halves disagree.

## [0.2.2] - 2026-12-18

- The Android release workflow can execute the Java regression checks on its Linux runner. This update includes the disc import fixes listed under 0.2.1.

## [0.2.1] - 2026-12-18

- Android: a CUE sheet saved with a byte order mark (as some Windows editors save it) no longer loses its first track when its folder is chosen, which left the game without its data track. A sheet naming one track twice in different case no longer fails the copy.
- Android imports CUE and GDI sheets with UTF-16 byte order marks and accepts track files in subfolders. The imported sheet uses the precise spelling of the copied files.
- Android checks the byte counts of imported disc sheets, tracks and CHDs when the file provider reports their sizes. An incomplete import keeps the disc already installed.
- Android: a folder that also holds other files with the same name, or a name with a slash (as cloud drives allow), can be chosen: only the disc's own files must be there once.
- Android: a file chosen with "Choose game (CHD file)" that isn't a CHD is refused at once, from its first bytes, instead of after copying all of it.
- Android: a disc the check refuses (another game, an unreadable image) is explained with the check's own words, as on the desktop ("This disc isn't a version this download knows..."), instead of "Disc check failed (3). See the build log."
- Android: choosing a disc on a device without room for it says how much space is needed and how much is free, before copying, instead of failing part way with "ENOSPC".
- Android: messages say what went wrong in words ("The folder has no .gdi, .cue or .chd disc image."), not as a Java exception ("java.io.IOException: ..."), and a failed build's message shows the last lines of the build log, the failing step's own error. A build or copy that ends after you've left the app's screen no longer closes the app.
- Android: "Save troubleshooting log" saves the game's log, the run before's and the build's in one file; it saved only one of them, and not the game's after a failed rebuild.
- CI: the Android APK's version is checked against `CMakeLists.txt` on a release tag, as the other downloads' are, and the launcher's Java is compiled and its new test (`tools/player-kit/android/tests`) run before the APK is built.

## [0.2.0] - 2026-12-17

- Another region's or version's disc of the game (its bootstrap names 18 Wheeler) is now taken by the launcher: `qilin identify` answers it as "a release of the game this port hasn't been checked with, so it is built unchecked" (exit 0, `"checked": false`) with its title, product, version, `1ST_READ.BIN`'s and IP.BIN's SHA-256 and where to report it, instead of refusing it; the download's steps (desktop and Android) pass `--unchecked` to `qilin lift` and `qilin armlift`, which the European build ignores. Its saves go to the same memory card as the European disc's. README "Your disc" has a new "Other versions" paragraph.
- Tests no longer fail only because other builds are loading the computer: the sound output test waits for SDL's dummy device to ask for samples (up to 30 s after the old minimum) instead of judging after a fixed 300 ms or 0.3-0.6 s of puts; shinobi_aica_test gives the sound CPU's thread 30 s rather than 2 s to leave reset.
- Another region's or version's disc can be tried unchecked: `qilin lift --unchecked` (and `qilin armlift --unchecked`, which finds the European disc's sound driver by its bytes in another program) lifts a boot program the port doesn't know with the control flow the recompiler finds on its own, and the game then stops at the first indirect jump or call it couldn't follow, with the disc's title, product number, version and hashes to report. The build-specific places the port's own parts use (the console settings, the widescreen, the console's region) are now a row per build beside its known build (`wheeler/recomp/game_places.hpp`); the European disc's lift is byte-identical.
- The errors log (`run-errors.log`, whose last lines the launcher shows after a crash) no longer gets a progress line every five seconds ("wheeler: 120 s: ... pictures shown"), which pushed the real error out of view: the line is now a debug option, `QILIN_PROGRESS=1`.
- iPad: when the app leaves the front (Control Centre, a call, the home screen), drawing stops at that moment, as the system requires, instead of at the game's next look at its events, by which time a picture could already have been sent to the GPU in the background.
- On a 50 Hz screen with vsync on, the game no longer runs a sixth slow: pictures are presented at most at the screen's rate instead of each present holding up the game's 60 vertical blanks a second.
- Disc images: a CUE or GDI sheet whose track names aren't UTF-8 is reported as such (save it as UTF-8) instead of "The recompiler failed", and a disc on a RAM disk or network mount that can't give its files' full paths is read all the same.
- Extracting the disc to a drive without room for it now says how much space is needed, before writing anything; and a crash in a game task started by another task is reported as a crash, instead of the program failing with no report.
- A sound output chosen in the settings and then unplugged (a USB or Bluetooth headset) no longer leaves the game silent: the sound moves to the system's default output.
- Overlapping see-through surfaces at the same depth are blended in the order the game drew them, and a scene with more than 64 see-through shadow volumes no longer stops the game (the rest are left out, with one line in the log).
- A display that briefly loses its picture (a monitor plugged or unplugged, a mode switch) no longer ends the game; it waits up to five seconds for it to come back. Android: the swapchain is no longer rebuilt over and over on phones held in landscape.
- Closing the window while the settings menu is open keeps the changes made in it; a settings file that can't be saved shows a message on screen; binding a control while the left stick is pushed binds the button pressed, not a D-pad direction.
- A save is written even when its history copy can't be made (the log says so); before, the save itself was skipped. A looping sound whose loop is empty ends instead of stopping the game.
- Launcher: a CUE or GDI sheet whose track names aren't UTF-8 gives a message instead of crashing; a download error that merely contains "403" or "429" is no longer reported as GitHub's rate limit; crash reports include the newest F9 capture; two results finishing in one frame are both shown; macOS no longer leaves an `open` process behind for each button that opens a page. Windows: a game restarted by "Restore and restart" writes to the same log as before.
- Returning to the console's menu from the game (its SYSTEM call) finishes writing the saves first, and a GD-ROM stream the game ended can't be read from by a later DMA (Shinobi, shared with Metropolis Street Racer).
- **The Language and Sound settings now reach the game.** The game asks Shinobi's settings library (0x8C15C0E0, 0x8C15C000) for them, which read a block of the console's flash memory the port's flash doesn't have, so the game was always in English and in its default sound mode whatever F1 or `wheeler.ini` said. The queries and the game's own sound option (0x8C15BFA0) are now answered from `wheeler.ini`'s `[console]`, as in Metropolis Street Racer's port; the game's sound option is kept there.
- Android: every release now has an APK (`-android.apk`) that builds the game on the phone from your own disc, with no PC needed. It's signed with the same key every release, so updates install over it; the earlier preview APK must be uninstalled first. The game is now linked without OpenGL ES (it draws with Vulkan), which the phone's build was missing and couldn't finish without. You can choose a CHD file, or a folder holding a GDI or CUE sheet and its track files. CI builds the APK and runs its on-device toolchain in an Android emulator before each release.
- Fixed a crash in play ("a jump or call to an address with no function", at 8C057D88 calling 0C0A44C0): the recompiler now finds functions that follow nop padding after data, reached only through a table of pointers. 311 functions the build was missing are now included, among them 0x8C0A44C0 and 0x8C0A4560. Metropolis Street Racer's analysis is unchanged.
- README: a "Your disc" section near the top (in place of the old "Disc" section) says which release works (Europe `MK-5106450` 1.700), which files the download reads (`.cue`/`.bin`, `.gdi`, `.chd`; not `.cdi`, `.iso` or an archive), how to make one from your own console and how to check it (`1ST_READ.BIN`'s SHA-256 and `qilin identify`'s answer).
- `qilin identify` on a disc this download doesn't support now names its region and the kind of file chosen (".gdi image"), as well as its product and version, and, run without `--build`, the release(s) the download is for.
- The download's README no longer calls it a development build whose gameplay is in bring-up: it describes the game, has the Controls section (the pad and keyboard keys, the settings menu in plain words) and lines up its "What's in here" list.
- The launcher: a build that fails because the drive filled up says so, naming the drive and its free space (it said only "failed (exit code 1)", with "No space left on device" in build.log), and its text wraps only between words (a file type such as `.wbfs` was split as "(." and "wbfs").
- Windows: the data folder's `.lock` file is no longer left behind after the game closes. It is deleted when it is let go, by the game or by Windows however the game ends, as in Billy Hatcher; a player took the one left there for a sign the game hadn't closed properly.

## [0.1.10] - 2026-12-16

- A disc whose `1ST_READ.BIN` isn't the one the game was built from now names the disc the build needs (18 Wheeler: American Pro Trucker (Europe), MK-5106450 V1.700) and says what to do, where it gave two hashes.
- The log says what was started: the path, a disc image or an extracted folder, and the sizes of `1ST_READ.BIN` and `IP.BIN`. An extracted folder without `IP.BIN` stops with a message saying what the file is, and a disc image's reader error names its path once, not twice.
- New test `wheeler_game_test` (`wheeler/tests/game_test.cpp`): the race camera's widening (`game::widen_to`, `game::widening`), the cab view's HUD placement, the interrupt entry's check and the known build's entries, over guest memory with no disc.
- The smoke runner (`tools/check/run_smoke.ps1`) clears `WHEELER_SAVE_DIR`, which the game takes before the runner's `QILIN_SAVE_DIR` (a run used and wrote that folder's settings and saves), and a failed run shows the last lines of its stderr.
- README: widescreen is described as it is (races drawn wider, the cab HUD at the corners), the log's folder on every system and `wheeler.old.log`, and `WHEELER_SAVE_DIR`'s precedence; docs/startup.md describes the cab HUD's placement.
- The build's version and platform are now the first line of every log and crash report.
- The settings menu now takes controller and keyboard input every time it is opened, not only the first time.
- Quitting no longer frees the disc while the sound and interrupt threads are still reading it, which could crash the game on the way out.
- On iPad and iPhone, a file in Documents that can't be read no longer hides the disc images listed after it.
- A disc folder holding an entry that can't be read no longer stops the game with an unhandled error.

## [0.1.9] - 2026-12-15

- Include the runtime and player-kit fixes integrated on main since the last release candidate.

## [0.1.3] - 2026-12-14

- Fix Windows launchers reporting a complete player kit as incomplete
- Fix a compiler error in the desktop launcher build
- Verify recovered Dreamcast restore transactions
- Handle long Windows launcher input and tool paths
- Fix Windows launcher reopening player kit files
- Publish display state only after a successful present
- Recover playback across audio device and queue changes
- Journal Dreamcast save restores until the staged replacement commits
- Keep Dreamcast memory card writes and save snapshots consistent during retries
- Keep the active Android game intact until its replacement is ready
- Recover Android on-device builds and serialize game imports
- Keep Dreamcast screen captures and RAM dumps aligned with picture requests
- Preserve pending F9 reports on exit and track accepted presents
- Finish F9 reports with the readable frames collected
- Keep settings navigation in focus and consume picture preview presses
- Route Escape to active settings widgets and reset menu state between visits
- Track settings shortcuts in event order and honor binding deadlines
- Keep settings menus usable after resizing, reopening and controller changes
- Fix Vulkan settings menu initialization and format recovery
- Select a compute-capable Vulkan queue from complete device lists
- Fix swapchain capture policy and reject oversized headless resizes
- Honor screenshot cancellation and complete requests on window close
- Use FSR only for supported viewport upscaling
- Reuse Dreamcast framebuffer attachments and descriptor capacity
- Reclaim idle Dreamcast texture upload buffers

## [0.1.2] - 2026-12-14

### Fixed

- Fixed Windows launchers reporting a complete player kit as incomplete when opening the icon object or another file with an extended-length path.

## [0.1.1] - 2026-12-13

### Changed

- **The game no longer keeps a core busy waiting for each picture** (docs/startup.md, "Waiting"): its wait loop at `0x8C174CDA` is listed in the known-build table (`KnownBuild::idle`, as Metropolis Street Racer's is), so the game's thread sleeps until the next interrupt instead of going round about 540,000 times a picture. The Arcade smoke run (85 s): the game thread's CPU 83.8 s to 12.3 s, the process's 172.5 s to 100.6 s, the same pictures. The loop gives up after 0x100000 rounds, about twice what this PC went round, so a host twice as fast would have run into it.

### Shared code with the other Dreamcast ports

- **The lifted code keeps RAM's base in a register** (Metropolis Street Racer's, from Toy Commander's lifter): each function copies `rt::g_mem` into a local at its start (`QILIN_MEM`) and passes it to the memory accessors (`rt::ld32(mem, a)`), where the global was loaded again after every store and call (a four-push prologue loaded it four times). In Metropolis Street Racer its program is 1.5% smaller and a scripted race's game thread uses 9% less CPU, with the same physics byte for byte.
- **Saves are written off the game's thread** (Toy Commander's `SaveWriter`, `dreamcast/src/save_history.cpp`): a memory-card block or a flash write copies the contents and returns; a writer thread writes the file safely (a temporary file, flushed, renamed over) and makes the save history's backup before the first write of a save. Each block was a whole 128 KB file written and flushed on the game's thread: 8.5 ms on average, up to 28 ms, measured on this PC's drives; a save of many blocks now writes the card once. A write that fails is logged and the next block refused, as before; quitting, a restart and a stop wait for the writes in hand.
- **Smoother edges at a higher internal resolution** (shared `host/shaders/plain.frag`, from Toy Commander): where the picture is drawn larger than the window shows it (supersampling), each window pixel is now the average of the frame's pixels under it, in linear light, instead of one bilinear tap that skipped most of them. `qilin_vktest` checks a 4x picture of one-pixel stripes comes out as their average.
- SMAA runs at its ULTRA preset (was HIGH): fainter edges found, and long and diagonal edges followed further.
- The host layer (`host/`) is its own shared group, `host`, carried by all three Dreamcast ports and Tokyo Bus Guide--QilinRecomp (PlayStation 2), with Toy Commander's as the master (`tools/shared/manifest.json`, `tools/shared/host.sha256`). Merged with Tokyo Bus Guide's: SMAA and FSR 1 in their own file (`host/src/post.cpp`), the pipeline cache's and cache files' code, the picture's layout, the sticks' dead zone; with vsync and low latency the swapchain keeps the fewest images, waits for a picture are bounded by the refresh's budget, and a dropped picture is reported. The data folder is `WHEELER_SAVE_DIR`, then `QILIN_SAVE_DIR`, then on Windows a kit's `data_folder`, then the per-user folder, as before. New host tests: `qilin_layout_test`, `qilin_pipeline_cache_test`, `qilin_paths_game_variable_test`, `qilin_audio_out_test`, `qilin_folder_lock_test`, `qilin_cache_file_test`, `qilin_analog_test`.
- The host and Dreamcast layers, the shared runtime files, the player kit's scripts and the CI workflows are now copies of Toy Commander--QilinRecomp's, kept identical by `tools/shared/sync.py`; the test `shared_files_check` fails when one differs (docs/shared-code.md). The project's own CI facts are in `tools/game.conf`.
- The console below the lifted Shinobi (boot ROM calls, on-chip registers, real-time clock, ROM font, drive, sound CPU, with `port_test.cpp` and `aica_test.cpp`) moved from `wheeler/src/` to `shinobi/`, the same files as Metropolis Street Racer--QilinRecomp's (namespace `shinobi`); 18 Wheeler keeps its settings in `wheeler/src/main.cpp` (the European console's region, its sound driver's size). `wheeler_port` is now `shinobi_hw`, and `wheeler_port_test` is `shinobi_port_test`.
- CMake: the shared functions `qilin_host_library`, `qilin_dreamcast_menu`, `qilin_dreamcast_tests` and `qilin_host_tests` (`host/host.cmake`, `dreamcast/dreamcast.cmake`); the targets are `qilin_host_wheeler` and `dreamcast_menu_wheeler`.
- CD audio reaches the sound chip through `dreamcast::CdAudio` (the program's adapter over the disc image); the log, crash reports and the process's priority are the shared `dreamcast::program` (`program.cpp`) in place of the program's own copies. From Toy Commander: CD plays traced with `QILIN_TRACE_SOUND`, the renderer's pipeline saver at the lowest priority, and the renderer test's HUD checks on wide and split screens.

## [0.1.0] - 2026-12-10

- Set up the C++23 Dreamcast recompiler, Vulkan 1.3 runtime and common Qilin launcher.
- Added identification and SH-4 startup relocation for the European GD-ROM (MK-5106450 v1.700).
- Adapted desktop player-kit and iOS build scripts to the project.
- Lift the retail bootstrap's TLB setup and hand control to the main program.
- Follow untranslated SH-4 aliases and bounded switch tables. Lift calls through either floating-point register bank.
- Route hardware interrupts through the disc's installed Katana exception entry.
- Run the embedded AICA driver as lifted ARM code and add the ARM lift to the launcher build.
- Resume Katana tasks through the game's context save and restore routines.
- Keep unchanged generated sources available for incremental host builds.

### Performance (ideas from Grabbed by the Ghoulies' 0.51.0)

- Windows: the process runs at above-normal priority (`QILIN_PRIORITY=normal` keeps it normal). Under 16 busy background processes on a 16-thread machine, the Arcade smoke run (2400 pictures) took 393 s at normal priority, the game starved of its vertical blanks, its longest gap between renders 3.8 s, 545 ms in the race; at above normal it took 88.5 s, as unloaded (88.7 s), its gaps in the race 34 to 67 ms.
- `QILIN_RENDER_STATS`: every 600 renders, the time building the scene, waiting for the previous render's GPU work, recording, the GPU's own (timestamps) and the longest gap between renders. Arcade at 1x: building 0.3 to 0.9 ms a render, GPU 0.1 to 0.5 ms, waiting 0.01 ms; at 6x the GPU takes 4 to 5 ms and the wait is still 0.01 ms.
- Not taken, by those numbers: a second submission in flight (the next scene is already built while the last one draws, and the game's paced pictures leave the GPU idle, so nothing waits); a render thread (a render's CPU work is under 1 ms of a 33 ms picture, and the renderer reads textures from video memory as it draws, which an asynchronous render would have to snapshot); caches in front of the dispatch and texture lookups (both already open-addressed or direct-mapped); per-draw state caching (the per-strip state is a few bit operations, and dynamic state and push constants are already set only when they change).

### Port review

- The game's end (SYSTEM, and `main`'s return) no longer runs static destructors under the sound and interrupt threads, and guest memory stays mapped until the process ends; a language above 5 is refused instead of becoming English.
- Disc folder: a file `disc.json` lists but the folder lacks is refused by name (`QILIN_PARTIAL_DISC=1` allows it), as Metropolis Street Racer does; `1ST_READ.BIN` and `IP.BIN` are found whatever their case, read whole or refused (size limits, read errors); GD-ROM reads and streams go in batches with the drive's read-ahead.
- A change of the timers' priority wakes the interrupt poll; the clock's, on-chip registers' and boot ROM's stops name the address; a wrong bus event stops; a sound driver larger than sound RAM is refused; `QILIN_PARTIAL_DISC=0` and `QILIN_TRACE_FLASH=0` are off.
- New `wheeler_port_test` (ctest): the clock's and on-chip registers.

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
31. Hold each press of a repeat for a given length (`a@100-400/40+5`, Toy Commander's), and take `QILIN_PRESS_2` to `_4` for ports 2 to 4.
32. Share the replay and capture parser with Metropolis Street Racer and Toy Commander, with their screen size and scale checks.
33. Apply the translucent list's depth-write fix once: a merge had left a second copy after the wait.
34. Share the settings file and F1 menu with Toy Commander and Metropolis Street Racer: `aspect` is read and written (offered in the menu only where a game widens its world, which this one doesn't yet), and the sound device list is hidden on iPadOS.
35. Share `dreamcast/src/video.cpp` with Toy Commander and Metropolis Street Racer: `QILIN_RESIZE` and `QILIN_SHOT_SCREEN` from Toy Commander; the aspect ratio offered where the build defines `QILIN_ASPECT_NOTE`; `screen_widening()` no longer limited to 1 to 3.
36. Share `dreamcast/src/pvr.cpp` with the other ports (its `SB_SBREV` and empty G2 slots now in all three).
37. Share `host/src/paths.cpp`: on Windows, a program started by itself from a launcher download follows the kit's `data_folder` (default `user`, `%LOCALAPPDATA%\qilin\wheeler`, as before). New `qilin_portable_paths_test` (ctest, Windows).
38. Pin `ftrv` with a matrix whose rows differ, as Toy Commander's lifted test does.
39. Widescreen, the shared renderer: a picture with no world in it (every polygon flat, sprites included: the menus, the logos, the loading screens) stays the game's 4:3 picture, so Mode Select's buttons run off its edge as on the console instead of ending in mid-screen; in a widened picture the 2D overlays are kept to the game's own screen, so text it parks past the edge (the stage intro's LENGTH and WEIGHT) stays out of sight. New `dreamcast_render_test` cases for both.
40. Fix the MSAA setting on GPUs without every sample count below their most (Mesa's lavapipe: 1 and 4, not 2): only the counts the GPU takes are chosen and offered.

### Disc compatibility

- Fix GD-ROM CHD track offsets for images with inter-track gaps and four-frame alignment.

### Widescreen

- The 3D world is drawn wider for a wider screen (16:9, 21:9, up to 4:1), never stretched. `widen_to` gives the race camera's aspect (`0x8C1CE918`, 4/3 on the disc) and each split-screen view's (its record's width over height, at +0x6C) the screen's widening. The game's perspective setup (`0x8C157AE0`) then keeps the vertical angle, widens the horizontal one and widens the culling planes with it. `widening` reads the aspect back from those planes. The HUD and 2D screens keep their 4:3 shape, centred. The truck's physics state in RAM is unchanged by widening.

### Gameplay verification

- Initialise the PowerVR punch-through threshold so transparent tree texels leave the scene visible.
- Complete the first Factory I parking stop in the Windows smoke replay and capture the result.

### Shared runtime fixes from Toy Commander and Metropolis Street Racer

- SH-4 FTRC: a NaN converts to 0x80000000, as the console does (Metropolis Street Racer 9611f55); the QEMU reference build keeps its own answer.
- PowerVR, translucent lists the renderer sorts itself: no draw writes depth, so a nearer translucent surface no longer hides one sorted behind it (Metropolis Street Racer d033b7d).
- PowerVR with MSAA: sorted translucency keeps each sample's depth-tested coverage and blends against each opaque sample, so ribbons and smoke have no seams along their triangle edges; GPUs without post-depth coverage keep the triangle sorter (Toy Commander 67553c5; shaders rebuilt).
- File store: a path through a file (ENOTDIR on Linux and macOS) is a missing file, not an unreadable one (Toy Commander c845bf7).
- Add a stick dead zone setting (F1, Controls, or stick_deadzone in [controls]): 0, the default, keeps the game's own handling; up to 50 percent of the left stick's travel reads as the centre, the rest rescaled over the whole range. Kept in step with Toy Commander and Metropolis Street Racer.

- Interrupts: Metropolis Street Racer delivers them through `graphics_interrupt` and `system_bus_interrupt` too, so `dreamcast/src/interrupts.cpp` and `game.hpp` are the same in both.
- Recompiler: `recomp/src/` and `recomp/runtime/` are the same as Metropolis Street Racer's. This game's builds and disc are in `wheeler/recomp/known_builds.cpp`; fatal messages still start `wheeler:` (from `QILIN_APP`).

- Renderer and HUD: Toy Commander's HUD placement (`dreamcast/src/hud.cpp`) is shared, and the renderer, video code and pixel shader are the same in all three ports. This game's HUD placement is below (the race HUD in the cab).

- Widescreen, the stage intro: the stage map, a panel against the screen's left edge beside the harbour it flies over, is shown at 4:3 as the game composed it, so its edge no longer ends in the middle of the screen with the world beyond it. The black fade between the intro's scenes (a sprite twice the screen's width) now covers the whole wide screen, not a 4:3 box.
- Widescreen, the race HUD in the cab: its corner pieces move out to the wide screen's corners, keeping the game's margins: the destination and time limit, the load and pay, the speedometer and gears. The mirror and SHIFT UP! stay where the game draws them, and a lens flare's rings are left out (`wheeler/src/game.cpp`, `hud_viewports`), so the corners never join into one group in the middle. Only the cab's layout, recognised by its mirror, is placed: Versus and other views keep the HUD in the middle 4:3.

### Shared runtime from Metropolis Street Racer (its 0.11.5, 0.11.6 and main since)

This project's `dreamcast/`, `host/`, `recomp/runtime/` and disc reader came from Metropolis Street Racer at 0fb80d7. Its later shared changes (e2f5d11, 9611f55, d70bcbf) are merged in; this project's own additions (replays, scheduled captures, its interrupt routing, the ARM lifter's stack calls and dispatch tables) are kept.

- Sound chip: the loop flag holds until the driver reads its byte, playback wraps at the programmed loop end, elapsed samples are mixed before a DMA refill or a change to a live register, the key-execute strobe clears on write, byte and halfword register writes take the mixer's lock, and sound RAM mirrors across a bank's end. CD audio's repeat count stays at zero when it finishes, and after a long stall channels and CD audio move on without mixing stale sound.
- Sound CPU (`wheeler/src/sound_cpu.cpp`, Metropolis Street Racer's again): its timers return the bytes addressed and keep the other byte on a write, interrupt-mask bits not written are kept, timer interrupts latch for both CPUs, an interrupt already pending is delivered when it is enabled, and the ARM wakes when a write changes its interrupt state. The ARM's reset register is the sound CPU's: holding and releasing it again restarts the driver cleanly on one long-lived thread (the driver's SHA-256 is still checked at every release), and a bus error in the driver is reported in the log.
- SH-4 timers: exact prescaled periods; a running timer keeps its phase when another starts or its flags change; a new reload value applies from the next wrap; pending underflows survive counter writes, and an acknowledged one stays acknowledged until the next wrap. Interrupt wake-ups follow vertical blank and timer deadlines (`interrupt_clock.cpp`), park while guest time is paused, and skip stale ticks after the host was suspended.
- Maple: DMA descriptor chains are checked before they run and replies before they are written; the host's controls are sampled before a poll; trigger remaps work for every player, keeping analogue pressure for trigger-to-trigger bindings; digital stick bindings work on ports B to D. The memory card stages a block's four write phases and replaces its image whole, so a failed save keeps the last image and the game is told.
- Flash: a change is committed only once the new image is saved; a failed write is reported to the game.
- Disc reader: CUE and GDI files are bounded and parsed exactly (keywords, quotes, 99 tracks, 64-bit offsets, track files shared by several tracks); extents, area overlaps and CHD metadata are checked; ISO names that collide when case is folded are refused; CHD sectors come from a cache of recent hunks; and `qilin extract` writes `disc.json` beside a full extraction.
- Renderer: each pixel's first translucent fragment has a slot of its own and only overlaps take from a shared pool; one-layer pixels blend without sorting; deep lists are sorted in larger steps first; the lists cover only the render's clip, and a scene past the device's budget falls back to the triangle sorter. Vertices, indices and texture uploads are written straight into alternating mapped buffers; Morton and VQ textures decode in tiles and rows; cached textures survive unrelated video RAM writes and are invalidated only for the pages a write touches; replaced render targets are retired behind a fence. The shaders are Metropolis Street Racer's, byte for byte (`shaders.inc` from its tree, which its CI checks against them).
- PowerVR and DMA: geometry and textures move in bulk over graphics DMA, across RAM mirrors too; tile-accelerator packets are decoded straight from DMA bursts; strips are stored in their lists as they arrive.
- Display: two presentation slots for direct frames, one refresh-based wait budget, the latest frame retried after a timeout, unchanged SMAA and FSR passes reused, frames while hidden not counted, surface and swapchain changes recovered, GPU waits deferred while minimised. A frame the compositor can't take yet is presented at the next vertical blank without changing picture numbers, captures or replay timing.
- Sound output: a circular queue to the device, the default device tried when the chosen one fails to open, rate correction reset at a sample-rate change, device outages and dropped mixer time in the log.
- F9 captures: PNG sizes and buffers checked, earlier archives kept, incomplete ones removed, logs streamed in blocks.
- GD-ROM drive (`wheeler/src/drive.cpp`, Metropolis Street Racer's again): disc images are read ahead on a background thread for streamed reads, stale batches dropped when a stream changes; an extracted folder reads neighbouring sectors in one host read; `disc.json` is parsed as JSON (escaped and UTF-8 names, duplicates, overlaps and out-of-range sectors refused). Its tests in `qilin_tests` run against this drive.
- The controller test (`qilin_padtest`) is Metropolis Street Racer's: focus is moved with SDL's keyboard focus rather than a test hook in `Display` (this project's 3d15043 did the same job and is replaced).
- `dreamcast_aica_test` (new): the chip's registers, a streamed music ring refilled 64 times through the mixer, the mixer's catch-up and blocks, CD audio, sound DMA, the sound CPU's timers and reset, and the SH-4's timers, with no disc.
- Kept as this project had it: reading back a chosen picture (`Renderer::read_back(const Picture&)`, now beside Metropolis Street Racer's by-address one), and `frame_tools` for `QILIN_SHOT`, `QILIN_DUMP`, `QILIN_DUMP_SCENE`, `QILIN_PRESS`, `QILIN_SCREEN` and `QILIN_SCALE` (Metropolis Street Racer's `video_options.hpp` parses the same options and isn't taken). A replay's port is still connected with no pad. The `QILIN_TRACE_SOUND` line for DAC changes went with the sound chip's register code, taken whole.

### Fixed

- Build and tools review: `tools/make_romfont.py` writes `wheeler/src/romfont_glyphs.inc` (it wrote into a `msr/` folder this repository doesn't have, and failed); the smoke runner (`tools/check/run_smoke.ps1`) clears every `QILIN_` variable the calling shell set, not three; CMake stops on `-DQILIN_WATCH=ON` without `QILIN_GEN_DIR` and on a `QILIN_GEN_DIR` without the SH-4 lift; the shader scripts show glslang's errors and no longer truncate the committed file on a failure; `verify_arm.py` fails when it has nothing to compare; CI's macOS ARM64 job is pinned to `macos-15`.
- README: the runtime's development switches and CMake options, which were undocumented (`QILIN_SCREEN`, `QILIN_SCALE`, `QILIN_SAVE_DIR`, the traces, the statistics, the Vulkan workarounds, `QILIN_PARTIAL_DISC`, `QILIN_WATCH`, `QILIN_REQUIRE_GRAPHICS`; `QILIN_SANITIZE`, `QILIN_HOST`, `QILIN_PLAYER_KIT`).
- Recompiler review (`recomp/`): a loop's interrupt poll before the first instruction naming r15 no longer reads a stale stack pointer; `ldc` to SR forgets r0-r7's constants (the bank may switch); a delay slot reached in two floating-point modes is lifted with the mode read at run time; a pool word read as both a longword and a word is claimed whole; known-build entries, callback tables and replaced or wrapped addresses that aren't in the program, or that conflict, are refused by name.
- ARM driver lifter: no read past the driver's end (a word, a pc-relative table, a dispatch table running past it, each an error naming it); `ldr`/`ldrb` into pc ends the flow; `ldm`/`stm` with no registers is lifted as a stop instead of a wrapped address.
- Disc reader and `qilin` commands: ISO 9660 files and roots with extended attribute records are refused; a CHD that fails to open at the first read gives libchdr's reason; boot-file reads outside the file name the address; options a command doesn't take, options given twice, `trial` without `--base`, `armdis` of a partial word, `--base` past 4 GiB and failed `-o` writes are all errors now.
- Runtime: a backtrace no longer reads past RAM's end; a POSIX fiber whose guard page can't be set fails instead of running without it; a device's stop during a store-queue flush names the `pref`. New tests cover the ARM shifter's edge cases, unaligned loads, mode banking and store-queue targets.
- Runtime review (shared `dreamcast/` and `host/` code): changing anisotropic filtering no longer frees a let-go texture's descriptor sets a second time (the pools' reset had taken them back already); every Vulkan enumeration's result is checked and a queue family whose presentation support can't be confirmed is no longer chosen; a refused fullscreen switch or window move is said in the log and under F1 → Display instead of nothing happening.
- F1 menu: a capture's time stamp no longer uses `localtime`'s shared buffer; a restore's failure note shows under the previous saves, not under the controls table; "Refresh previous saves" is drawn from the first frame; the sound devices are listed again each time the list opens (a headset plugged in since shows up); an anisotropy above the GPU's limit says what is used, as MSAA does.
- Clearer messages: the console flash, the memory card and the settings file are named, with their sizes, when they can't be read or are the wrong size; anisotropy has one sentence for every wrong value; a failed `.ini.bad` copy, an unwritable `QILIN_SHOT` file, a refused G2 DMA, an invalid sound buffer and unknown key names say what and why, in the log file too; the save folder's message names only what this system reads.
- Faster: silent ADPCM voices are skipped as silent PCM ones were; YUV textures (movies) convert in whole numbers, bit for bit as before; capture PNGs build their rows in place; the sound driver stand-in brings the sound chip up to date once a frame instead of once per port read (Toy Commander's). New tests: YUV422 against the manual's conversion, the tile accelerator's sprites, user tile clips with modifier volumes and two-volume intensity colours, and settings, tar and file-store edges.
- Launcher 17 (`tools/player-kit/launcher/`, from a review of its update and build paths): updates are checked against GitHub's SHA-256 of the download and refuse links; the swap retries renames, keeps the folder without a launcher for one rename only and, if undoing a failed swap fails, says so and keeps the download; Linux and macOS downloads use a private temporary folder and refuse a redirect away from https; a compiler no longer holds another worker's exec-report pipe; a Mac update finds the new app when the title changes; the object cache's key includes the toolchain; the relaunched launcher waits for the old one to let go of the folder. `ADOPTING.md` has the details.
- Launcher 18 (`tools/player-kit/launcher/`, from a review of its build, process, update and window code): a Windows build tool that can't join the build's job or be resumed is ended with the reason; "Show build.log" says why it can't open the log instead of doing nothing; the update's download can be stopped; long paths and sentences wrap and buttons move to the next line instead of running off the window; a `build.log` that can't be written, a `work/obj` that can't be made or an unreadable lifted file is reported plainly; a Linux menu entry survives a `%` or backslash in the download's path and a Windows shortcut a `:` in the title; crash reports have dated names; `repo` is checked. `ADOPTING.md` has the details.
- Packaging: the scripts check their arguments and remove their staging folder however they end; the Linux smoke test no longer lets a failing zig, test program, `objdump` or `readelf` pass unnoticed, and reads game.txt as the launcher does; `check-macos.sh` cleans up after a failed mount and reads build-flags.txt as the launcher does; a title with `&`, `|` or `<` goes into the README and Info.plist as it is; the download workflows fail when there is no download to upload.
- VMU: a block read between a block write's parts and its write done returns the parts already written, as a VMU writes each part as it arrives; it returned the block as it was before the write.
- Recompiler, kept in step with Metropolis Street Racer's: the start-up section copy and the sound driver's command tables are this boot file's entry in the known builds (`startup_copy`, `sound_dispatch_tables`) instead of code in `BootFile::parse` and `qilin armlift`, so the recompiler's sources match that port's apart from each game's table; the extracted-folder test covers a `disc.json` with a byte-order mark and IP.BIN's 32 KB check.
- Host, kept in step with Toy Commander's: `qilin_padtest` takes the window's focus away and back with a controller held, checking that input is suppressed and then resumes; a failed start of the sound output names the sample rate. `host/` now differs from Toy Commander's only in the data folder (`paths.*` and its test).
- Sound (the native driver stand-in, unused by this game's lifted sound CPU): the driver's key-off of an ended channel strobes KYONEX again, so the channel is released and a later key-on reaches it.
- `QILIN_PICTURES` ends the run even when the window refused the last picture's present; the count passed the limit and the run went on for ever.
- The sound driver's SHA-256 is checked again on the SH-4's thread as the reset is released, before the guest's next store can change sound RAM, and a mismatch stops the guest with its backtrace; since the merge it was checked later on the sound CPU's thread, where those stores could race the hash.
- Disc reader: a raw sector's header address past 99 minutes is read again. A GD-ROM's high-density area runs to about 122 minutes, and past 99 the minute's tens digit goes on as a hex nibble (0xA0 is 100); the stricter header check taken from Metropolis Street Racer refused those as invalid, so the European disc's last 103,800 sectors, from 445,350, couldn't be read and `qilin extract` failed. `qilin_tests` reads a raw data track at sector 460,000.
- Lifter: a register compared with itself (`cmp/eq r1,r1`, data decoded as code) is written as its known result, as Toy Commander's lifter does: Clang refused `r1 == r1` under `QILIN_WERROR` (`lifted_033.cpp`), so the game's generated code didn't build with warnings as errors.
- Disc reader: an ISO 9660 directory reached twice (a record pointing back up the tree) is refused as a loop instead of being walked about 55^7 times. Names Windows would change or open as a device (a trailing space or dot, `NUL`, `CON.BIN`, `COM1`…) are refused, so two disc names can't extract to one file.
- Settings: a key named `#` or `,` (UK keyboards; also `Keypad #`, `Keypad ,`) is saved in double quotes and read back whole, where the next start used to cut it and throw the control's bindings away. A key name SDL doesn't know is reported on screen and in the log. A pad trigger bound to any control no longer also drives its own Dreamcast trigger. `internal_scale = Auto` is read in any letter case.
- Display: the window's pixel format is chosen even when the game starts minimised (the settings menu's pipeline is made for it at start-up and was left undefined); a surface that later changes format under the menu, or offers no format, present mode or composite-alpha mode, stops with the reason instead of waiting silently.
- PowerVR: the background plane's bounds check covers every word its vertices are read for.

### Changed

- Launcher 16 (`tools/player-kit/launcher/`): the same launcher folder as every sister project, the union of their copies (it was at launcher 8): the shared file handling fixes, Toy Commander's several games per download, Wii Play's Dolphin disc images, Road Rage's image extraction, shader preparation, disc library scan and crash report, and Metropolis Street Racer's bounded file reads and safer program swaps. Each game-specific feature is a `game.txt` key, off by default; ADOPTING.md lists them.
