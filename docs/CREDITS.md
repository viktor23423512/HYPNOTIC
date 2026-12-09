# Credits

HYPNOTIC is developed by [viktor23423512 (joomcs)](https://github.com/viktor23423512).

Redistributions of marked HYPNOTIC contributions must preserve the author attribution described in [ATTRIBUTION.md](../ATTRIBUTION.md). Third-party author credits and licenses remain applicable.

## Player and visualizers

- **OpenOrbis and the PS4 homebrew community** — PS4 toolchain, headers, samples and supporting work. HYPNOTIC began from the OpenOrbis graphics sample, credited to **Specter**.
- **Ryan Geiss** — MilkDrop and original presets.
- **projectM contributors** — equation parsing/evaluation and the preset ecosystem.
- **Cream of the Crop and the original community preset artists** — the presets selected for compatibility testing. Preset authors retain their copyrights and individual attribution.
- **OpenGNM and Mesa contributors** — native shader/compiler infrastructure.
- **glslang and HLSLParser contributors** — shader processing.
- **David Reid / dr_libs** — WAV, MP3 and FLAC decoding.
- **Sean Barrett and stb contributors** — Vorbis/image decoding.
- **libjbc contributors** — filesystem access support. The published source snapshot omits this dependency pending license clarification; see [license scope](../LICENSES/README.md).

## Fonts

- **Atkinson Hyperlegible**, **JetBrains Mono** and **Rajdhani** — font files and derived glyph masks, under SIL Open Font License 1.1.
- **Noto Sans JP contributors** — Katakana glyph masks, under SIL Open Font License 1.1.

Font notices are retained in the source snapshot and package.

## Streaming development

The following components are included in the 1.08 Streaming integration.

- **PSTubeMusic** — native streaming transport and earlier provider experiments adapted for HYPNOTIC.
- **PupueStudios / ViTube-Music** — YouTube request structure, based on revision `5f96513c279040d96f01f5f1634366643fde0050`.
- **yt-dlp contributors** — provenance for the earlier SoundCloud request-flow experiments.
- **shadPS4 contributors** — AvPlayer ABI declarations and audio-input API references.
- **Niels Lohmann and nlohmann/json contributors** — JSON parsing; version 3.11.3 retains its MIT license.
- **Mozilla and curl CA Extract** — public certificate trust bundle, distributed under MPL-2.0. [Bundle source](https://curl.se/docs/caextract.html).

The source and package retain component notices in `graphics/stream/NOTICE.md` and `assets/misc/streaming/`.

## Licenses

HYPNOTIC-owned code in the published source snapshot is available under [GPLv3](../LICENSE). Third-party code, fonts, presets and textures retain their own licenses and copyrights. See [third-party license scope](../LICENSES/README.md); HYPNOTIC's license does not grant a blanket license to community presets.

Upstream projects: [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), [projectM](https://github.com/projectM-visualizer/projectm), [Cream of the Crop](https://github.com/projectM-visualizer/presets-cream-of-the-crop), [dr_libs](https://github.com/mackron/dr_libs), [stb](https://github.com/nothings/stb).
