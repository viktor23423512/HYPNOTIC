<p align="center"><img src="docs/media/hypnotic-cyan.svg" width="160" alt="HYPNOTIC cyan waveform play icon"></p>

# HYPNOTIC

PS4 homebrew music player and audio visualizer, with USB and Streaming playback modes.

[![Download HYPNOTIC](https://img.shields.io/badge/Download-HYPNOTIC-005A9C?style=for-the-badge&logo=playstation&logoColor=white)](https://github.com/viktor23423512/HYPNOTIC/releases) &nbsp;&nbsp; [![Support HYPNOTIC on Ko-fi](https://img.shields.io/badge/Support_HYPNOTIC-Ko--fi-FF5E5B?style=for-the-badge&logo=kofi&logoColor=white)](https://ko-fi.com/joomcs)

[Controls](docs/CONTROLS.md) · [Build from source](docs/BUILDING.md)

![HYPNOTIC Streaming mode with lyrics, album artwork and a visualizer](docs/media/streaming-1.08.png)

## Features

- USB playback: WAV, MP3, FLAC and Ogg Vorbis; folder browsing and filename search.
- YouTube Music and SoundCloud search and playback, with song titles, artists, durations and provider tabs.
- Queue, local playlists, shuffle, repeat, volume, mute and a five-band audio equalizer.
- Lyrics, visualizer, combined and centred album-cover views in Streaming mode. Synced lyrics where available, with wrapping, accented characters and alignment controls.
- 10 built-in visualizers, their applicable colour/settings menus, and 130 curated MilkDrop presets. Saved favourites, recent presets, automatic cycling and compatible `.milk` imports.
- USB Mic Mode for visualizing microphone input; a separate mic test is in Settings.
- Retro, Modern 1 and Modern 2 themes; independent Original/New layouts, nine colours, six fonts and optional smooth gradients. Retro keeps pixel icons and sharp corners.
- In-app keyboard with controller shortcuts. First launch offers USB or Streaming; change it later under **Settings → Music → Playback mode**.
- 1080p by default. Performance depends on the selected preset and console.

## Install

Install the `.pkg` from the release's **Assets** on a homebrew-enabled PS4. Close HYPNOTIC before updating. For USB playback, connect your music drive before launching.

1.11 is a development release. YouTube Music and SoundCloud playback have been confirmed working on PS4, the user reported that the latest playback fixes work. Provider sign-in and remote account playlists are not implemented. An intermittent console crash when closing the app remains unresolved. Compatibility with older firmware/GoldHEN versions is unverified.

## Playback order

Playing a playlist or search result follows that collection without filling the manual queue. The HUD shows its source and position. Normal playback wraps at the end; the looping arrows repeat the current song indefinitely, and arrows with **1** replay it once before continuing. Manual skip advances in every mode. Shuffle visits each entry once per cycle.

## Controls

| Control | Action |
| --- | --- |
| D-pad / X / ○ | Select / open or apply / back |
| Touchpad in Streaming | Open existing search results |
| Search button in results | Open the keyboard |
| Touchpad right / left in USB | Open Music / Search |
| OPTIONS | Settings |
| R3 in Streaming | Display options; choose **Edit visualizer** for built-in controls |
| L1 / R1 during playback | Previous / next visualizer preset |
| L2 / R2 during playback | Backward / forward scrub |
| L3 | Pin the playback HUD |

On the keyboard: **X** selects, **○** cancels, **□** deletes, **△** inserts a space, **L1** changes case, **R1** changes character pages and **R2** submits. In USB, **△** opens the visualizer browser and **□** in Music toggles Mic Mode. See [full controls](docs/CONTROLS.md) for browser-specific actions.

## MilkDrop previews

| Lasershow | Starz in Milk | Machine Code |
| :---: | :---: | :---: |
| ![Lasershow animation](docs/media/lasershow.gif) | ![Starz in Milk animation](docs/media/starz-in-milk.gif) | ![Machine Code animation](docs/media/machine-code.gif) |

Desktop projectM previews of included presets; PS4 appearance and performance can differ. To import presets, put `.milk` files in `HYPNOTIC/presets` on USB, then open **Visualizers → Imported → □ Rescan**. Some presets require unsupported features or extra textures.

## Support

If you enjoy HYPNOTIC, you can optionally support its development on Ko-fi. HYPNOTIC remains free and open source.

## Source and credits

Current published source: **1.11**. [Release notes](docs/releases/v1.11.md) cover playback, shuffle, repeat and navigation fixes since 1.08. Builds 1.09 and 1.10 were local development builds; their fixes are included.

**Author credit:** Redistributions of marked HYPNOTIC contributions must preserve credit to **viktor23423512 (joomcs)**. See [the attribution notice](ATTRIBUTION.md) for the GPLv3 section 7(b) term and its scope. Previously released copies retain their original terms.

HYPNOTIC-owned code is released under [GPLv3](LICENSE). Third-party code, fonts, presets and textures retain their own terms; see [license scope](LICENSES/README.md). [Build instructions](docs/BUILDING.md) list the current dependency limitations. A clean-checkout build is not yet validated.

Developed by [viktor23423512](https://github.com/viktor23423512). See [full credits](docs/CREDITS.md) for OpenOrbis, MilkDrop/projectM, streaming components, decoders, fonts and other contributors.

[Report a bug](https://github.com/viktor23423512/HYPNOTIC/issues/new/choose) with your app version and steps to reproduce it.

---

**AI assistance:** HYPNOTIC was developed with assistance from OpenAI's ChatGPT and Codex for coding, debugging, UI design, local testing and documentation.
