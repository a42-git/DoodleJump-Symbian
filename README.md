# Doodle Jump for Symbian

**Justice has finally prevailed.**

An unofficial native port of the classic Doodle Jump for Symbian, built with C++, Qt and OpenGL ES 2.0.

## Why this project exists

Doodle Jump was one of the biggest mobile gaming hits of its era. Yet, despite Symbian being one of the most important smartphone platforms of that time, it never received a proper native version of the game.

Symbian users were largely left with the limited Java ME version, which couldn't fully reproduce the smoothness, responsiveness and overall experience of the native smartphone releases.

Years later, it's time to change that.

The goal of this project is to bring Doodle Jump to Symbian as it should have been: a smooth, responsive, native game that takes advantage of the capabilities of the hardware.

Better late than never.

## Features

- Native C++ implementation — no Java ME or emulation.
- Hardware-accelerated OpenGL ES 2.0 rendering.
- Frame-rate-independent gameplay physics.
- Responsive accelerometer controls with adjustable sensitivity.
- Original classic-theme gameplay, graphics and sound effects.
- Platforms, monsters, power-ups and special encounters.
- Native low-latency DevSound audio with overlapping sound effects.
- Original-style menus.
- Optional debug mode with performance diagnostics and logging.

## Compatibility

Version 1.0.0 has been tested on physical devices:

| Device | Graphics hardware | Average FPS | Status |
|---|---|---:|---|
| Nokia 808 PureView | VideoCore IV | ~56 | Fully tested |
| Nokia N8 | VideoCore III | ~57 | Fully tested |

Both devices passed the final release verification.

Other Symbian^3, Anna and Belle devices (with 360x640 screens) should be compatible, but have not yet been tested.

Support for older Symbian S60 devices is a potential future development goal, as of now I don't have any Symbian 9.1-9.3 and 9.4 device.

## Performance

Special attention was paid to performance and responsiveness throughout development.

The game uses a batched hardware-accelerated renderer, prebuilt texture atlases, fixed-timestep physics and a dedicated native audio worker.

The audio engine uses 1024-byte PCM buffer submissions, achieving an average callback interval of approximately 11.6 ms on both tested devices, with zero reported underruns during validation.

Gameplay timing remains independent of the device's display refresh rate.

## Building from source

Development environment:

- Qt Creator 2.4.1
- Qt 4.7.4
- Symbian SDK
- GCCE 4.4.1
- Python 3 for optional build helpers

Open `DoodleJump.pro` in Qt Creator, select the Symbian Device target and configure a Release build.

Run qmake, apply the raster icon packaging patch and build the project.

See the [icon packaging guide](BUILD_ICON.md) for detailed instructions.

## Debug mode

Debug mode can be enabled in the game's Options menu. It provides access to performance diagnostics, experimental configuration controls and persistent diagnostic logging.

Log file:

`C:\Data\DoodleJump.log`

Debug mode is disabled by default.

## Credits

This project is based on the reverse-engineered Windows Phone version of Doodle Jump made available by [mediaexplorer74](https://github.com/mediaexplorer74/DoodleJump).

The original Windows Phone implementation served as the primary reference for gameplay mechanics, physics, resource formats and game behavior.

Special thanks to mediaexplorer74 for making this reference available.

Doodle Jump was originally created by Lima Sky. All rights to the original game, characters, artwork, audio and branding belong to their respective rights holders.

## License and disclaimer

This is an unofficial, non-commercial fan and software preservation project. It is not affiliated with, endorsed by or sponsored by Lima Sky.

The licensing of independently developed port code is separate from that of the original game materials. No ownership of the original Doodle Jump intellectual property is claimed.

See [Third-party notices](THIRD_PARTY_NOTICES.md) for licensing and attribution information.

---

Have fun!
