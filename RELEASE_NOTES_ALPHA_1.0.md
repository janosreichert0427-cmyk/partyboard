# Party Board Alpha 1.0 (Xbox 360)

First public alpha of the homebrew **Party Board** port of *Mario Party 4* for Xbox 360, built with xsdk, Aurora and vulkan4xenon.

> This release contains **no game assets**. You must supply your own legally dumped copy of *Mario Party 4* (USA, disc ID `GMPE01`).

## What's in Alpha 1.0

**Stability**
- Fatal errors (panic, DVD read failure, fatal Aurora log) now write a single clean `[PANIC] file:line: message` line to the log and halt cleanly instead of hanging.
- DVD open failures now report the exact file path or entry number that went missing.
- Fixed out-of-bounds access on invalid async data-read status handles.
- Fixed an infinite spin in the DVD error watch.
- Real 60 Hz retrace counter (derived from OS time) for init and soft-reset timing.

**Audio**
- **Board music crackle fixed.** The MusyX software synthesizer was using more CPU than the 5 ms audio cycle budget when many sequence voices played at once (for example, several characters together on one board space). Sample-rate conversion in the synth voices and the legacy aux effects was replaced with a fast linear interpolator, cutting the render cost well below real time so the board music plays cleanly. Minigame music uses streamed audio and was not affected.
- MSM getters and status queries used by the game thread are now protected by the same lock as the audio renderer, fixing data races with the audio thread that could cause stuck/missing sounds or wrong results in music/SE/stream state.
- The main thread now yields during synchronous DVD waits so the audio feeder on the second hardware thread of core 0 is not starved during level and minigame loads.
- Larger kernel audio queue (16 frames) to absorb scheduling jitter.
- Audio diagnostics: `[PB] audio:` lines report playback, underruns, lock waits, render time, clip count and active voice/effect counts every 5 seconds (and on shutdown/stall).

**Controller vibration removed**
- All controller vibration is disabled in this release. The game's rumble requests and the controller rumble backend are no-ops, so the motors never run (no distracting buzzing and no extra battery drain).
- Motors are still explicitly zeroed on title termination, soft reset, fatal errors and watchdog stalls as a safety measure.
- The vsync watchdog still checks the game's frame heartbeat every 100 ms and logs `[PB] watchdog:` lines if a frame takes longer than 2 seconds.

**Performance and resource usage**
- The Aurora DVD worker thread and the stream read worker are pinned to dedicated hardware threads instead of sharing the main thread's slot.
- Tight DVD polling loops now sleep 1 ms instead of spinning, freeing CPU time for rendering and audio.
- The desktop ImGui/RmlUi user interface is disabled on Xbox: no font files are loaded (the 6 MB `res/` folder is no longer needed on the console), no per-frame UI updates, and no `imgui.ini` access.

**Diagnostics for bug reports**
- Each game REL module logs `[PB] REL <name>` when loaded.
- Panics, watchdog stalls, audio events and PPCHalt are logged to `game:\partyboard.log`.

## Requirements

- Xbox 360 with homebrew support (RGH/JTAG or any console able to run unsigned code through Aurora or Freestyle Dash).
- A FAT32-formatted USB drive (or HDD directory) for the `game:` device.
- Your own legally dumped *Mario Party 4* USA ISO (disc ID `GMPE01`), named `mp4.iso`.

## Installation

1. Format a USB drive as FAT32.
2. Copy `partyboard.xex` and `mp4.iso` into the **same folder** on the drive, for example `Hdd1:\partyboard\` or `Usb0:\build-xsdk\`.
3. On the console, launch Aurora (or FSD), browse to that folder and start `partyboard.xex`.
4. Done. The game creates its data in `game:\MarioPartyRD\Party Board\` (config, memory card image) and keeps a log at `game:\partyboard.log`.

Notes:
- The first launch compiles shaders, so the first couple of loads are slower; later launches read them from the cache under `game:\Party Board\shaders`.
- `res/` is no longer required on Xbox 360.
- Saves live in `game:\MarioPartyRD\Party Board\MemoryCardA.USA.raw`.

## Controls (Xbox 360 controller)

| Xbox 360 button | GameCube equivalent |
| --- | --- |
| A | A |
| B | X |
| X | B |
| Y | Y |
| Left stick | Control stick |
| Right stick | C-stick |
| D-pad | D-pad |
| Start | Start / Pause |
| Left trigger (LT) | L |
| Right trigger (RT) | R |
| Right bumper (RB) | Z |

Controller vibration is disabled in this release.

## Known issues (Alpha 1.0)

- **Not every minigame runs perfectly.** Most minigames are playable, but several run noticeably slowly; optimizing these minigames is planned for future updates. If a minigame misbehaves or freezes, note its name and attach `game:\partyboard.log`; the last `[PB] REL <name>` line before any `[PB] watchdog:` stall shows which module was running.
- Audio crackle on board music has been fixed in this build; if you still hear any glitch during heavy scenes, please attach `game:\partyboard.log` with the `[PB] audio:` lines.
- Performance is close to, but not consistently, 60 FPS in all scenes.
- Only the USA version (`GMPE01`) is supported on Xbox 360.
- The in-game desktop overlay/settings UI is not available on Xbox; settings use defaults and are stored automatically.

## Reporting bugs

Please open an issue with:
1. `game:\partyboard.log` from your USB drive (it contains `[PB]`, `[PANIC]` and `[PB] watchdog:` lines).
2. Where the problem happened (menu, board, which minigame, which player count).
3. Whether you are on a slim/E or phat console and which dashboard you launch from.

## Credits

Thanks to the Mario Party RD decompilation team, the Aurora and xsdk developers, and everyone testing on real hardware.
