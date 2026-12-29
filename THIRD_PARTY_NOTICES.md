# Third-Party Notices

Aegis ImGui Template uses the following third-party software and assets.

## Dear ImGui

- Project: https://github.com/ocornut/imgui
- Version: v1.91.9b, fetched through CMake FetchContent at configure time.
- License: MIT. Copyright (c) 2014-2025 Omar Cornut.
- Full license text: `third_party/licenses/imgui-LICENSE.txt`.
- Usage: immediate-mode GUI core, Win32 backend, D3D11 backend. Statically linked into `aegis_imgui` and `aegis_demo`.

## nlohmann/json

- Project: https://github.com/nlohmann/json
- Version: v3.12.0, fetched through CMake FetchContent at configure time.
- License: MIT. Copyright (c) 2013-2025 Niels Lohmann.
- Full license text: `third_party/licenses/nlohmann-json-LICENSE.txt`.
- Usage: preset JSON parsing, validation, and serialization. Header-only, statically linked into `aegis_imgui` and `aegis_demo`.

## Catch2

- Project: https://github.com/catchorg/Catch2
- Version: v3.8.1, fetched through CMake FetchContent at configure time.
- License: Boost Software License 1.0.
- Full license text: `third_party/licenses/Catch2-LICENSE.txt`.
- Usage: test executable only. Not linked into `aegis_imgui` or `aegis_demo`.

## Fonts (SIL Open Font License 1.1)

The font binaries are stored under `assets/fonts/` and embedded as byte arrays in `src/fonts_data.cpp` by `tools/embed_fonts.py`. They were fetched from the official Google Fonts sources (Google Fonts CSS API true-type endpoints and the `google/fonts` repository).

| Family | Files in `assets/fonts/` | Copyright |
|---|---|---|
| Space Grotesk | `SpaceGrotesk-SemiBold.ttf`, `OFL-SpaceGrotesk.txt` | Copyright 2020 The Space Grotesk Project Authors (https://github.com/floriankarsten/space-grotesk) |
| Instrument Sans | `InstrumentSans-Regular.ttf`, `InstrumentSans-Medium.ttf`, `InstrumentSans-SemiBold.ttf`, `OFL-InstrumentSans.txt` | Copyright 2022 The Instrument Sans Project Authors (https://github.com/Instrument/instrument-sans) |
| Space Mono | `SpaceMono-Regular.ttf`, `SpaceMono-Bold.ttf`, `OFL-SpaceMono.txt` | Copyright 2016 The Space Mono Project Authors (https://github.com/googlefonts/spacemono) |

Each family is licensed under the SIL Open Font License, Version 1.1. The full license texts are in the matching `assets/fonts/OFL-*.txt` files. The fonts are used unmodified as embedded binaries.

## Design Reference

`reference/stitch/obsidian-ice-cyan.html` and the PNG snapshots under `reference/stitch/` are the Stitch project export for the Aegis Obsidian & Ice Cyan variant, kept as reference fixtures for layout measurement and visual checks. The HTML file links Tailwind CSS, Google Fonts, and Material Symbols at view time; those links are not part of the built library or demo.

## Icons

All runtime icons are original vector strokes drawn in `src/icons.cpp`. No third-party icon font or icon library is embedded.

## Windows SDK

The demo links Windows system libraries only: D3D11, DXGI, D3DCompiler, GDI+, and OLE32. No runtime package needs to be installed.
