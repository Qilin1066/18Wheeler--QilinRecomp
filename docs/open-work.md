# Open work

## Later

Wanted, and what each takes. The shared parts (`host/`, `dreamcast/`) are done once, in Toy Commander, for the three Dreamcast ports:

- **A graphics card that is lost** (a driver update or reset): the game ends with the reason. Going on takes making the device, the display, the menu's pictures and the renderer anew, with the textures taken from the console's memory again (pictures drawn to a texture are lost until drawn again), and a switch that pretends the loss to test it.
- **Touch controls** on Android and the iPad: after the shared overlay, only this game's own layout (steering at the left, gas and brake at the right).
- **The menu in the player's language**: after the shared table, only the game page's texts, and the Android app's own moved to `strings.xml`.
- **At most 30 pictures a second while a phone is hot**: the system's thermal state read once a second, and the extra pictures held back while the game keeps its speed.
- **Brightness, contrast, gamma, saturation and a colour blindness aid**: a term in the shared display's last pass.
- **Sound**: a night mode, mono for one ear and balance at the end of the mixer; the volume changed over 10 ms instead of in one step; the sound device opened on a thread of its own.
- **The display**: vsync changed without making the swapchain again, and present fences instead of waiting for the card to be idle before one goes. Both want trying on several drivers.
- **After a crash**: the callers listed in the report, and outside Windows, where no box is shown, a word about it and where the log is at the next start.
- **More memory on an iPad** (an entitlement): only if a game turns out short of it, as a free Apple account may not be able to sign it.
- **RetroAchievements**, which Metropolis Street Racer's port has: first whether a set exists for the game.
