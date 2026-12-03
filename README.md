<p align="center"><img src="docs/media/hypnotic-cyan.svg" width="160" alt="HYPNOTIC cyan waveform play icon"></p>

# HYPNOTIC

PS4 homebrew music player and audio visualizer.

## Visualizers

| Lasershow | Starz in Milk | Machine Code |
| :---: | :---: | :---: |
| ![Lasershow animation](docs/media/lasershow.gif) | ![Starz in Milk animation](docs/media/starz-in-milk.gif) | ![Machine Code animation](docs/media/machine-code.gif) |

Short desktop projectM previews of included MilkDrop presets. PS4 appearance and performance can differ.

## App interface

| Retro · USB | Modern 1 · Original layout | Modern 2 · New layout |
| :---: | :---: | :---: |
| [![Retro USB music browser](docs/media/app-retro-1.06.webp)](docs/media/app-retro-1.06.webp) | [![Modern 1 Streaming interface with lyrics](docs/media/app-modern1-1.06.webp)](docs/media/app-modern1-1.06.webp) | [![Modern 2 Streaming interface with the New layout](docs/media/app-modern2-1.06.webp)](docs/media/app-modern2-1.06.webp) |

Desktop renders of the **1.06 Test** interface with sample music, artwork and lyrics, using a desktop projectM preview as the visualizer background. These are not PS4 screenshots. The published 0.84 download has the earlier interface.

## Downloads

[Download releases](https://github.com/viktor23423512/HYPNOTIC/releases)

[0.84](https://github.com/viktor23423512/HYPNOTIC/releases/tag/v0.84) · [0.79](https://github.com/viktor23423512/HYPNOTIC/releases/tag/v0.79) · [0.77](https://github.com/viktor23423512/HYPNOTIC/releases/tag/v0.77) · [0.76](https://github.com/viktor23423512/HYPNOTIC/releases/tag/v0.76)

Development pre-releases. Download the `.pkg` from the release’s Assets section. Close HYPNOTIC before installing an update.

## Features in 0.84

- USB playback: WAV, MP3, FLAC and Ogg Vorbis; mono/stereo, 8–48 kHz input.
- Folder browsing, filename search, shuffle, repeat and pressure-sensitive seeking.
- 10 built-in visualizers and 130 curated MilkDrop presets; additional `.milk` imports supported with compatibility limits.
- Mic Mode, saved visualizer Favorites/Recent, automatic preset cycling, Retro/Modern styles, nine colour palettes and six fonts.
- Saved volume/mute controls and a five-band audio equalizer; settings organized into Music, Visualizers, Theme and Misc tabs.
- 1080p default. Performance varies by preset; complex effects can run below 60 FPS.

## Current development — 1.06 Test

These changes are in the local test build and are not included in the published 0.84 package or source snapshot:

- USB and Streaming playback modes, with a first-launch choice and a mode switch in **Settings → Music**.
- Experimental YouTube Music and SoundCloud search, queue and saved playlists. YouTube and SoundCloud playback have both been confirmed working in PS4 testing. No provider account login is implemented.
- Lyrics, visualizer, combined and centred album-cover views in Streaming mode. Lyrics support alignment, wrapping and accented characters.
- Retro, Modern 1 and Modern 2 themes, independent Original/New layouts, nine colours, six fonts and optional gradients. Retro keeps sharp corners and pixel icons.
- An in-app keyboard with square keys, controller shortcuts and faster navigation. Frosted glass has been removed.
- In Streaming, **Touchpad** opens existing results. Select the separate **Search** button to open the keyboard; **R2** submits. **X** selects, **○** cancels, **□** deletes and **△** inserts a space.
- **R3** opens Streaming display options; **L3** pins the HUD. USB keeps its existing touchpad controls.

1.06 still needs PS4 testing. The intermittent console crash when closing the app remains unresolved.

## Source code

The 0.84 development source is published under [GPLv3](LICENSE), with [separate third-party notices](LICENSES/README.md).

[Browse the player source](graphics/) · [Download source ZIP](https://github.com/viktor23423512/HYPNOTIC/archive/refs/heads/main.zip)

Published source: **0.84**. Latest GitHub package: **0.84**. Local test build: **1.06 Test**, not uploaded. See the [changelog](CHANGELOG.md) for changes in builds 0.80–0.84. Earlier release tags may predate their matching source publication; use the source asset attached to a release when provided.

Start with [build notes](docs/BUILDING.md) and [pinned dependencies](source-dependencies.json). This is a source snapshot; a clean-checkout build is not yet validated. The libjbc dependency is omitted pending license clarification, and toolchain binaries, sample music and community preset files are not included.

## Requirements

A homebrew-enabled PS4 with a working PKG installer. Compatibility with older firmware/GoldHEN versions is unverified.

Connect USB music before launching. To import presets, place `.milk` files in `HYPNOTIC/presets` on USB, then open **Visualizers → Imported → □ Rescan**. Some presets require additional textures or unsupported features.

## Controls in 0.84

| Control | Action |
| --- | --- |
| Touchpad right / left click | Music / Search |
| OPTIONS | Settings, themes, fonts, credits and Mic Test |
| △ | Visualizer browser |
| D-pad / X / ○ | Browse / apply or play / back |
| L1 / R1 | Cycle presets; page tracks in Music |
| L2 / R2 | Pressure-sensitive backward / forward seek |
| □ in Music | Mic Mode |
| R3 in Visualizers | Favorite |
| L3 | Pin HUD; Search inside browsers |

If Remote Play does not supply touch coordinates, touchpad click opens Music; use L3 in a browser for Search.

## Credits

Developed by [viktor23423512](https://github.com/viktor23423512), using work from the OpenOrbis, MilkDrop/projectM, shader, audio-decoder and font communities. See [full credits](docs/CREDITS.md) and [third-party license notices](LICENSES/README.md).

[Setup](docs/GETTING_STARTED.md) · [Full controls](docs/CONTROLS.md) · [Credits](docs/CREDITS.md) · [Report a bug](https://github.com/viktor23423512/HYPNOTIC/issues/new/choose)

---

**AI assistance:** HYPNOTIC was developed with assistance from OpenAI’s ChatGPT and Codex for coding, debugging, UI design, local testing and documentation.
