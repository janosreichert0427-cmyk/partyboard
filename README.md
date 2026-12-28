<div align="center">
  <img src="res/logo.png" alt="Logo" width="800">

  <p align="center">
    <a href="https://discord.gg/T4faGveujK">Discord</a>
  </p>
</div>

# Overview

[Build Status]: https://github.com/mariopartyrd/partyboard/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/mariopartyrd/partyboard/actions/workflows/build.yml
[Discord Badge]: https://img.shields.io/discord/994839212618690590?color=%237289DA&logo=discord&logoColor=%23FFFFFF
[discord]: https://discord.gg/T4faGveujK

A work-in-progress Windows/Linux/macOS/Android/iOS port of Mario Party 4.

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Version Completion:

- `GMPE01_00`: Rev 0 (USA)
- `GMPE01_01`: Rev 1 (USA)

### 1. Download [Party Board](https://github.com/mariopartyrd/partyboard/releases)

### 2. Setup the game

- Extract the .zip file
- Launch partyboard or partyboard.exe depending on your platform.

## Xbox 360 (Alpha 1.0)

A homebrew Xbox 360 build is included (`partyboard.xex`, built with xsdk + Aurora + vulkan4xenon).

Requirements:
- Xbox 360 with homebrew support (RGH/JTAG; launch through Aurora or Freestyle Dash).
- A FAT32 USB drive (or HDD folder used as the `game:` device).
- Your own legally dumped *Mario Party 4* USA disc image (disc ID `GMPE01`), named `mp4.iso`.

Installation:
1. Copy `partyboard.xex` and `mp4.iso` into the **same folder** on the drive (for example `Usb0:\build-xsdk\`).
2. Launch `partyboard.xex` from Aurora/FSD.
3. Saves and settings are stored in `game:\MarioPartyRD\Party Board\`; the log is `game:\partyboard.log`. The `res/` folder is not needed on Xbox.
4. The first launch compiles shaders and is slower; later launches use the shader cache in `game:\Party Board\shaders`.

Xbox 360 controller mapping: A = A, B = X, X = B, Y = Y, left stick = control stick, right stick = C-stick, D-pad = D-pad, Start = Start/Pause, LT = L, RT = R, RB = Z.

If something goes wrong, attach `game:\partyboard.log` (it contains `[PB]`, `[PANIC]`, `[PB] audio:` and `[PB] watchdog:` lines) to an issue.

See [RELEASE_NOTES_ALPHA_1.0.md](RELEASE_NOTES_ALPHA_1.0.md) for the Alpha 1.0 changelog.

# Building

If you'd like to build Party Board from source, please read the [build instructions](building.md).

## Common problems

### RenderDoc not working

RenderDoc has some conflict with asan. To turn off asan, you should delete the two lines in `CMakeLists.txt` that enable ASAN for the DOL and the RELs: `set_source_files_properties(..., -fsanitize=address)`

# Credits

Special thanks to the GC/Wii decompilation community, the [Aurora](https://github.com/encounter/aurora) developers, the Dusk developers, all [contributors](https://github.com/mariopartyrd/partyboard/graphs/contributors), [ImWhoreHay](https://x.com/ImWhoreHay) for the font, and justcamtro for designing the assets.

<br/>
<div align="center">
    <a href="https://github.com/encounter/aurora">
        <img src="assets/aurora-powered.png" alt="Powered by Aurora" width="800">
    </a>
</div>
