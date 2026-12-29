# Aegis ImGui Template

A reusable C++20 Dear ImGui menu template and runnable Win32 + D3D11 demo, styled after the Aegis Obsidian & Ice Cyan variant of the `ImGui Mod Menu Overlay` Stitch project.

![Aim tab at 1280x1024](docs/screenshots/aim-1280x1024.png)

![Stacked Aim tab at 640x900](docs/screenshots/aim-640x900.png)

## What It Is

- A static library, `aegis_imgui`, with theme tokens, embedded fonts, responsive layout, custom-drawn widgets, a menu shell, and JSON preset load/save.
- A demo host, `aegis_demo`, that runs the menu in a normal resizable Win32 window with D3D11, real keyboard and mouse input, measured telemetry, preset actions, and live resize.
- A snapshot mode that renders the same menu offscreen to PNG for visual checks.

## What It Is Not

- No game logic, memory reading, aimbot, ESP, driver, loader, licensing, or anti-cheat interaction.
- No DLL injection, D3D11 hooking, transparent click-through overlay, or DirectComposition host. The demo is a standard desktop window.
- No runtime form builder. Future projects reuse the library primitives and extend the concrete Aegis menu with small C++ changes.

## Requirements

- Windows x64, Visual Studio 2022 Build Tools (MSVC v143), CMake 3.24 or newer.
- Network access during the first CMake configure, for `FetchContent` to fetch Dear ImGui `v1.91.9b`, nlohmann/json `v3.12.0`, and Catch2 `v3.8.1`.
- Python 3 with Pillow only for `tools/visual_check.py`. Runtime needs no Python and no network.

## Build

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --target aegis_tests aegis_demo
ctest --test-dir build -C Debug --output-on-failure
cmake --build build --config Release --target aegis_tests aegis_demo
ctest --test-dir build -C Release --output-on-failure
```

`aegis_tests` currently has 63 test cases covering theme loading, layout, presets, widgets, the menu shell, and demo CLI and hotkey logic.

## Run The Demo

```powershell
.\build\Debug\aegis_demo.exe
```

Useful flags:

| Flag | Meaning |
|---|---|
| `--tab <aim\|visuals\|misc\|config>` | Initial tab, default `aim` |
| `--size <WxH>` | Initial client size or snapshot size in pixels, default `1280x1024` |
| `--ui-scale <1.0..2.0>` | Override the UI scale. Interactive default follows the primary monitor DPI, snapshot default is `1.0` |
| `--config-dir <path>` | Directory that holds `aegis-demo.json`, default `config` under the working directory |
| `--screenshot <png>` | Render one offscreen PNG of `--size` and exit |
| `--help` | Print usage and exit |

Minimum size is `ceil(360 * uiScale)` by `ceil(560 * uiScale)` pixels. If `--size` is omitted, the interactive window grows the default size to the minimum at high DPI. If `--size` is passed below the minimum, the demo exits with code 2.

Examples:

```powershell
.\build\Debug\aegis_demo.exe --size 1280x1024 --ui-scale 1.0
.\build\Debug\aegis_demo.exe --tab config --config-dir C:\temp\aegis
.\build\Debug\aegis_demo.exe --screenshot docs\screenshots\aim-1280x1024.png --tab aim --size 1280x1024
.\build\Debug\aegis_demo.exe --screenshot docs\screenshots\aim-640x900.png --tab aim --size 640x900
.\build\Debug\aegis_demo.exe --screenshot docs\screenshots\aim-1920x1536-scale15.png --tab aim --size 1920x1536 --ui-scale 1.5
```

Snapshot mode does not read or write presets, does not create a config directory, and opens no visible window. It uses the D3D11 hardware device, falls back to WARP if needed, and encodes PNG through GDI+.

## Controls

- Mouse: click tabs, toggle rows, buttons, switches, the keycap, and the profile selector. Drag sliders, the profile popup, and the panel scrollbar. The mouse wheel scrolls the panel when it overflows.
- Keyboard: Tab and Shift+Tab move focus in layout order; Space or Enter activates buttons, tabs, toggles, and key controls; arrow keys switch tabs, move popup highlight, and change a focused slider; Home and End set a focused slider to its minimum or maximum; PageUp and PageDown scroll a focused panel; Escape cancels key capture or closes the profile popup.
- Menu key: `Insert` by default. Click the `INS` keycap in the header, then press a supported key to rebind it. Escape cancels. Clicking the keycap again also cancels capture. Supported keys are Insert, Delete, Home, End, PageUp, PageDown, Pause, ScrollLock, F1 to F24, A to Z, 0 to 9, and numpad 0 to 9.
- Close (X): hides the menu and shows a `MENU HIDDEN` hint pill with the current reopen key.
- Unload Menu (Config): resets transient UI, hides the menu, and returns to `<PROFILE> · READY` the next time the menu opens.
- Profile selector: switches between independent CS:GO, Rust, Apex Legends, PUBG, and GTA V / VI presets.

## Presets

Presets are saved to `<config-dir>\aegis-demo.json` (default `config\aegis-demo.json`). They are only written when you click **Save Preset**, and only read when you click **Load Config**. The demo starts from defaults on every launch.

```json
{
  "version": 1,
  "activeProfile": "csgo",
  "menuToggleKey": 45,
  "profiles": {
    "csgo": {
      "aimbot": true,
      "rcs": true,
      "visibilityCheck": true,
      "fov": 8.5,
      "smoothness": 4.2,
      "boxEsp": true,
      "healthArmor": true,
      "maxDistance": 250,
      "bunnyhop": true,
      "streamProof": true
    },
    "rust": { "...": "same shape" },
    "apex": { "...": "same shape" },
    "pubg": { "...": "same shape" },
    "gta": { "...": "same shape" }
  }
}
```

Validation rules: `version` must be 1; `activeProfile` must be `csgo`, `rust`, `apex`, `pubg`, or `gta`; `menuToggleKey` must be a supported key code; all five profile objects and all fields are required with exact JSON types. Values outside the valid range (`fov` 1 to 30, `smoothness` 1 to 15, `maxDistance` 50 to 500) are rejected, never clamped. In-range values that are off the step grid (0.5, 0.2, 50) snap to the nearest step, with ties snapping up. A failed load leaves the current state untouched.

Demo status messages: `PRESET SAVED`, `PRESET LOADED`, `NO SAVED PRESET`, `INVALID PRESET FILE`, and `SAVE FAILED`.

## Responsive Behavior And DPI

All layout constants are logical pixels multiplied by `uiScale`. Logical viewport width selects the mode:

| Logical width | Mode | Window width | Max height | Rail |
|---|---|---|---|---|
| 768 and wider | `Sidebar` | 672 | 357 | 192 wide on the left |
| 478 to 767 | `StackedRow` | `min(672, W - 48)` | 533 | Full-width top rail, four tabs in one row |
| 360 to 477 | `StackedGrid` | `min(672, W - 48)` | 571 | Full-width top rail, 2x2 tab grid |

- The top/bottom layout matches the reference at 1280x1024. At 640x900 the stacked layout follows the reference at 592x533.
- When the viewport is shorter than the mode max height plus margins, the window is clamped above the telemetry band and the panel scrolls inside its content viewport. Header, footer, and rail stay fixed.
- Tab labels, header title, status, select text, and pill text truncate with ASCII `...` instead of drawing outside their slots.
- Minimum supported logical viewport is 360x560. The demo enforces it.
- `uiScale` is fixed at `aegis::Initialize`. Fonts are loaded at scaled sizes once. Viewport resizing is live. Moving the window to a monitor with a different DPI requires restarting the demo (or calling `Initialize` again in a new context).
- Fonts are rasterized using each face's ascent/descent ratio so ImGui glyph widths match the CSS pixel sizes in the reference at scale 1.0.

## Embed In An Overlay Host

Add this repository as a subdirectory or build `aegis_imgui` and link it. In your host, create the ImGui context and renderer backend first, then:

```cpp
#include <aegis/config.hpp>
#include <aegis/menu.hpp>
#include <aegis/theme.hpp>

aegis::Initialize({uiScale}); // once per ImGui context, before the first NewFrame

aegis::MenuState state;
const std::filesystem::path presetPath = "config/aegis.json";

// Every frame, after ImGui::NewFrame():
ImGuiIO& io = ImGui::GetIO();
aegis::MenuFrame frame;
frame.viewportPos = viewportPos;   // your overlay viewport origin in ImGui units
frame.viewportSize = viewportSize; // your overlay viewport size in ImGui units
frame.centerInViewport = true;
frame.metrics = {measuredFps, measuredFrameMs};
aegis::MenuActions actions = aegis::RenderMenu(state, frame);

if (actions.loadConfig) {
    const aegis::ConfigResult result = aegis::LoadMenuState(state, presetPath);
    if (result.ok) aegis::SetStatus(state, "PRESET LOADED", aegis::StatusTone::Success);
    else if (result.notFound) aegis::SetStatus(state, "NO SAVED PRESET", aegis::StatusTone::Warning);
    else aegis::SetStatus(state, "INVALID PRESET FILE", aegis::StatusTone::Error);
}
if (actions.savePreset) {
    const aegis::ConfigResult result = aegis::SaveMenuState(state, presetPath);
    aegis::SetStatus(state, result.ok ? "PRESET SAVED" : "SAVE FAILED",
                     result.ok ? aegis::StatusTone::Success : aegis::StatusTone::Error);
}
if (actions.close) { state.visible = false; }
if (actions.unload) { aegis::ResetTransients(state); state.visible = false; }
```

`RenderMenu` is host-agnostic: it draws, handles input inside its own window, and returns action flags. It never performs file I/O, window management, D3D, hotkey polling, or timing. The host owns the global menu key, telemetry measurement, preset paths, and visibility outside the menu (for example, the transparent overlay hit-testing). When `state.visible` is false, `RenderMenu` draws only the hint pill and returns empty actions; skip calling it if the host wants no pill at all.

Reusable public headers:

- `include/aegis/theme.hpp`: color tokens, `Initialize`, font roles and pixel sizes, style scope.
- `include/aegis/layout.hpp`: `ComputeLayout`, `Layout`, breakpoints and logical metrics.
- `include/aegis/widgets.hpp`: `TabButton`, `ActionButton`, `IconButton`, `KeycapButton`, `ToggleRow`, `SliderRow`, `ProfileSelect`, popup geometry helpers. Widgets take explicit `Rect` values so the host controls placement.
- `include/aegis/menu.hpp`: `MenuState`, `ProfileSettings`, `MenuActions`, `RenderMenu`, `SetStatus`, `ResetTransients`.
- `include/aegis/config.hpp`: `LoadMenuState`, `SaveMenuState`, profile and tab name helpers, `MenuKeyLabel`, `IsSupportedMenuKey`.

## Extend Or Rebrand

- **Rebrand text without code changes:** set `frame.brand` and `frame.version` in `MenuFrame` (defaults `AEGIS.UI` and `AEGIS v2.4`). They truncate safely. The footer and page title strings live in `src/menu.cpp`.
- **Change colors:** edit the tokens in `include/aegis/theme.hpp` and keep the contrast pairs in `DESIGN.md`. No other file hardcodes palette values except a few local hover tints in `src/widgets.cpp`.
- **Add a tab:** add the enum value in `include/aegis/layout.hpp`, extend `kTabCount`, add its label/title/icon/ID arrays and `TabContentHeight` entry, add a `BuildPanelGeometry` case and a `RenderMenu` panel case in `src/menu.cpp`, then add tests. Layout and clipping are generic.
- **Add a field to an existing tab:** add the member to `ProfileSettings` in `include/aegis/menu.hpp`, add its JSON read/write and validation in `src/config.cpp`, place it in `BuildPanelGeometry`/`RenderMenu`, and update the default state and roundtrip tests.
- **Add a new widget:** use the pattern in `src/widgets.cpp`: compute an `ImRect` from the supplied `Rect`, call `ItemAdd` and `ButtonBehavior` (or `SliderRow` style behavior), draw with `ImDrawList`, animate 0 to 1 values with `detail::Anim`, show `detail::DrawFocusRing` when focused, and return whether the value changed.

## Tests And Visual Checks

```powershell
ctest --test-dir build -C Debug --output-on-failure
ctest --test-dir build -C Release --output-on-failure
python tools\visual_check.py --dir docs\screenshots
```

`tools/visual_check.py` uses Pillow to detect each menu window's bounding box, confirm palette samples at reference parity sizes, check the telemetry dot and band, and confirm scrollbar thumbs at 640x600 and 360x560. It does not compare glyph anti-aliasing pixel by pixel.

The test suite includes headless ImGui interaction tests for tabs, toggles, sliders (drag, keyboard focus retention across repeated Up/Down steps, non-finite inputs), profile selection and its keyboard highlight row, key capture, close and unload during capture, hidden state, style restoration, long string truncation, wheel and PageDown scrolling, scrollbar dragging, layout mode reset, Config wrapping at 360x560, and scale parity at 1.5x.

Optional guarded desktop check on a 1920x1080 display after a Release build:

```powershell
python tools\interactive_smoke.py
```

It places the demo topmost temporarily, verifies the demo is under each click before sending it, checks the demo is foreground before key events, validates preset contents on disk, sweeps sizes 640x900 to 360x560 and back, minimizes and restores, and closes with `WM_CLOSE`.

## Limits

- `uiScale` cannot change live in v1. Restart after moving to a monitor with a different DPI.
- Keyboard Tab navigation only reaches panel items that are currently inside the clipped content viewport. Use the wheel, scrollbar drag, or PageDown to reveal more items first.
- No backdrop blur behind the telemetry pill; it uses a 90% surface fill.
- No gamepad navigation, no light theme, no draggable menu window inside the library (the host owns window dragging), and no system-wide hotkey registration in the demo.
- The demo keybind polls with `GetAsyncKeyState` while the demo process runs; a real overlay host should register its own hotkey.
- The preview dot mat belongs to the demo backdrop, not the library or the overlay.

## Docs And Design

- `DESIGN.md`: visual direction, tokens, component states, responsive rules, reasons.
- `docs/superpowers/specs/2026-12-29-aegis-imgui-template-design.md`: approved design.
- `docs/superpowers/plans/2026-12-29-aegis-imgui-template.md`: implementation plan.
- `anti-slop/delivery-001-2026-12-29.md`: antislop Delivery Gate report with evidence.
- `THIRD_PARTY_NOTICES.md`: third-party licenses.
