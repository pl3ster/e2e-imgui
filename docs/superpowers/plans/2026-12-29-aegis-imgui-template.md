# Aegis ImGui Template Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a reusable C++20 Dear ImGui library and Win32/D3D11 demo app that reproduce the Aegis Obsidian & Ice Cyan overlay, stay responsive from 360x560 logical px upward, and wire every visible control to real state.

**Architecture:** `aegis_imgui` is a static library with a pure layout engine, embedded OFL fonts, vector icons, custom-drawn widgets over ImGui input primitives, a menu shell (`RenderMenu`), and JSON preset load/save. `aegis_demo` is a Win32 + D3D11 host with live resize, DPI-based `uiScale`, hotkey polling, real telemetry, and an offscreen WIC snapshot mode. `aegis_tests` drives layout, config, widgets, and the menu headlessly through a dedicated ImGui context.

**Tech Stack:** Windows x64, C++20, CMake 3.24+, MSVC v143 (VS 2022 Build Tools), Dear ImGui v1.91.9b, nlohmann/json v3.12.0, Catch2 v3.8.1, D3D11, WIC.

**Spec:** `docs/superpowers/specs/2026-12-29-aegis-imgui-template-design.md`

## Global Constraints

- Windows x64 only. C++20. MSVC v143. CMake 3.24 or newer. Pin Dear ImGui `v1.91.9b`, nlohmann/json `v3.12.0`, Catch2 `v3.8.1` through `FetchContent`.
- Runtime dependencies are only Windows system DLLs: D3D11, DXGI, WIC, COM. No network at runtime. First CMake configure needs network.
- No game logic, no memory reading, no hooks, no injection, no transparent overlay host. Demo is a normal Win32 window.
- Supported logical viewport starts at 360x560. Sidebar at logical width >= 768; `StackedRow` at 478..767; `StackedGrid` at 360..477. `uiScale` range 1.0..2.0 and is fixed per font atlas.
- All UI copy is the reference copy from spec section 3.6. ASCII only except `·` (middle dot) and `°` (degree). Never write an em dash in code, UI, comments, docs, commits, or Jira text.
- Antislop is active in `during` mode for this session. `DESIGN.md` exists before widget code. Every control has real behavior; telemetry values are measured; the Delivery Gate report is required before declaring done.
- Library rule: `RenderMenu` never performs file I/O, window management, hotkey polling, D3D, or WIC calls. Config I/O only happens in explicit `LoadMenuState` / `SaveMenuState` calls made by the host.
- Push/pop ImGui style, colors, and fonts symmetrically. Fonts are drawn explicitly per role; `RenderMenu` must not leave `io.FontDefault` changed.
- Commit after every task. Never commit `build/`, `config/aegis-demo.json`, or temporary files.

## Review Focus

1. **Non-finite numbers (`NaN`, infinity, JSON `1e999`) in presets or slider values.** Loader must reject the file and leave state untouched; sliders must return a finite clamped value instead of drawing or propagating NaN. Tests in Task 3 and Task 5.
2. **Invalid or unwritable config destination (parent path is a file, target is a directory, write denied).** Save/load returns an error result without throwing or corrupting state; demo maps it to `SAVE FAILED` or `INVALID PRESET FILE`. Tests in Task 3.
3. **Overlong host strings (`statusText`, `brand`, `version`) at 360x560.** Text is truncated with ASCII `...` to fit its slot and never draws outside it. Tests for `FitText` in Task 4 and a long-string RenderMenu smoke test in Task 7.
4. **Zero or tiny viewport (minimized 0x0 window, resize below minimum, very small logical width).** `ComputeLayout` returns finite non-negative rectangles without dividing by zero; the demo skips swap-chain resize at 0x0 and enforces minimum client size. Tests in Task 2 and Task 8 helper/manual checks.
5. **Key capture vs. hotkey polling and close/unload clicks.** Capture suppresses toggle polling, a held newly captured key cannot retrigger, same-key rebind is valid, and clicking Close or Unload while capturing cancels capture. Tests in Task 6, Task 7, and Task 8.

---

### Task 1: Foundation, Embedded Fonts, Theme, and DESIGN.md

**Files:**
- Create: `.gitignore`, `CMakeLists.txt`, `cmake/Dependencies.cmake`, `tests/CMakeLists.txt`
- Create: `tools/embed_fonts.py`, `assets/fonts/*.ttf`, `assets/fonts/OFL-*.txt`
- Create: `src/fonts_data.hpp`, `src/fonts_data.cpp` (generated, checked in)
- Create: `include/aegis/theme.hpp`, `src/theme.cpp`
- Create: `tests/test_theme.cpp`
- Create: `DESIGN.md`

**Interfaces:**
- Consumes: nothing.
- Produces: `aegis::Initialize(const InitOptions&) -> bool`, `aegis::UiScale() -> float`, `aegis::GetFonts() -> const Fonts&`, `Fonts { title, body, bodySmall, label, mono, monoStrong }`, `aegis::PushMenuStyle()`, `aegis::PopMenuStyle()`, and color tokens. `tests/ui_harness.hpp` is created in Task 4.

- [ ] **Step 1: Initialize the repo and ignore build artifacts**

```powershell
cd E:\cheat\e2e-imgui
git init -b main
```

Write `.gitignore` with `build/`, `out/`, `config/aegis-demo.json`, `*.user`, `.vs/`, `__pycache__/`, `*.pyc`, `docs/screenshots/tmp/`.

- [ ] **Step 2: Download fonts and licenses**

Save under `assets/fonts/`:

- `SpaceGrotesk-SemiBold.ttf` from the legacy-UA Google Fonts CSS for `family=Space+Grotesk:wght@600` (recorded URL: `https://fonts.gstatic.com/s/spacegrotesk/v22/V8mQoQDjQSkFtoMM3T6r8E7mF71Q-gOoraIAEj42Vksj.ttf`).
- `InstrumentSans-Regular.ttf` (`...npSTF-Qf1.ttf`), `InstrumentSans-Medium.ttf` (`...npST3-Qf1.ttf`), `InstrumentSans-SemiBold.ttf` (`...npSQb_gf1.ttf`) from `family=Instrument+Sans:wght@400;500;600` (base `https://fonts.gstatic.com/s/instrumentsans/v4/pximypc9vsFDm051Uf6KVwgkfoSxQ0GsQv8ToedPibnr-yp2JGEJOH9np...`).
- `SpaceMono-Regular.ttf` and `SpaceMono-Bold.ttf` from `https://raw.githubusercontent.com/google/fonts/main/ofl/spacemono/`.
- `OFL-SpaceGrotesk.txt`, `OFL-InstrumentSans.txt`, `OFL-SpaceMono.txt` from the matching `ofl/<family>/OFL.txt` raw files.

If a gstatic URL has rotated, fetch `https://fonts.googleapis.com/css2?family=...` with `User-Agent: Mozilla/4.0` and read the `format('truetype')` URLs. Verify each TTF opens with `fontTools.ttLib.TTFont`.

- [ ] **Step 3: Add font embedding script and generate arrays**

`tools/embed_fonts.py` reads the six TTFs and writes `src/fonts_data.hpp` and `src/fonts_data.cpp` with:

```cpp
namespace aegis::fontdata {
extern const unsigned char kSpaceGroteskSemiBold[]; extern const int kSpaceGroteskSemiBoldSize;
extern const unsigned char kInstrumentSansRegular[]; extern const int kInstrumentSansRegularSize;
extern const unsigned char kInstrumentSansMedium[]; extern const int kInstrumentSansMediumSize;
extern const unsigned char kInstrumentSansSemiBold[]; extern const int kInstrumentSansSemiBoldSize;
extern const unsigned char kSpaceMonoRegular[]; extern const int kSpaceMonoRegularSize;
extern const unsigned char kSpaceMonoBold[]; extern const int kSpaceMonoBoldSize;
}
```

Run `python tools/embed_fonts.py`.

- [ ] **Step 4: Write failing theme tests and CMake scaffolding**

`tests/test_theme.cpp` creates a fresh ImGui context per test, sets `io.IniFilename = nullptr`, calls `aegis::Initialize({1.0f})`, builds the atlas with `io.Fonts->GetTexDataAsRGBA32`, and asserts:

```cpp
const auto& f = aegis::GetFonts();
REQUIRE(f.title); REQUIRE(f.body); REQUIRE(f.bodySmall);
REQUIRE(f.label); REQUIRE(f.mono); REQUIRE(f.monoStrong);
CHECK(f.title->FontSize == Approx(15.0f));
CHECK(f.body->FontSize == Approx(13.0f));
CHECK(f.bodySmall->FontSize == Approx(12.0f));
CHECK(f.label->FontSize == Approx(13.0f));
CHECK(f.mono->FontSize == Approx(12.0f));
CHECK(f.monoStrong->FontSize == Approx(12.0f));
CHECK(aegis::UiScale() == Approx(1.0f));
```

A second test calls `Initialize({1.5f})` and checks sizes 22.5, 19.5, 18, 19.5, 18, 18 and `UiScale() == 1.5f`. A third checks `Initialize({0.2f})` clamps to 1.0 and `Initialize({9.0f})` clamps to 2.0.

`CMakeLists.txt` / `cmake/Dependencies.cmake`: project `aegis_imgui_template`, C++20, `imgui_backend` static library with ImGui core + `imgui_impl_win32.cpp` + `imgui_impl_dx11.cpp` (definitions `IMGUI_DISABLE_OBSOLETE_FUNCTIONS`, `UNICODE`, `_UNICODE`), `nlohmann/json`, `Catch2` with docs/extras/tests disabled. `aegis_imgui` target links `imgui_backend` and `nlohmann_json::nlohmann_json`, public include `include`, public compile definitions `NOMINMAX`, `WIN32_LEAN_AND_MEAN`, `UNICODE`, `_UNICODE`. `tests/CMakeLists.txt` builds `aegis_tests` linking `aegis_imgui`, `Catch2::Catch2WithMain`, private include `${CMAKE_SOURCE_DIR}/src` and uses `catch_discover_tests`. Add `enable_testing()` in root. Add temporary empty `aegis_demo` target only when Task 8 adds demo sources.

Run `cmake -S . -B build -G "Visual Studio 17 2022" -A x64` and `cmake --build build --config Debug --target aegis_tests`; expected failure: `aegis/theme.hpp` / `theme.cpp` missing.

- [ ] **Step 5: Implement theme and font loading**

`include/aegis/theme.hpp`:

```cpp
namespace aegis {
namespace color {
inline constexpr ImU32 kCanvas = IM_COL32(0x0F, 0x14, 0x18, 0xFF);
// surfaceLowest #0A0F12, surfaceLow #171C20, surface #1B2024,
// surfaceHigh #252B2E, surfaceHighest #303539, outline #87929A,
// outlineVariant #3E484F, text #DEE3E8, textVariant #BDC8D1,
// accent #8ED5FF, accentHover #A4CCE6, onAccent #00354A,
// accentContainer #38BDF8, error #FFB4AB, errorContainer #93000A,
// onErrorContainer #FFDAD6, success #22C55E, warning #F59E0B.
}
struct InitOptions { float uiScale = 1.0f; };
struct Fonts { ImFont* title = nullptr; ImFont* body = nullptr; ImFont* bodySmall = nullptr;
               ImFont* label = nullptr; ImFont* mono = nullptr; ImFont* monoStrong = nullptr; };
bool Initialize(const InitOptions& options = {});
float UiScale();
const Fonts& GetFonts();
void PushMenuStyle();
void PopMenuStyle();
}
```

`src/theme.cpp` clamps `uiScale` to `[1.0f, 2.0f]` (non-finite falls back to 1.0f). Add fallback `AddFontDefault()` first; then add the six fonts from memory with `FontDataOwnedByAtlas=false`, `OversampleH=3`, `OversampleV=2`, `PixelSnapH=false`, glyph range `0x0020..0x00FF`. Sizes in logical px: title Space Grotesk SemiBold 15, body Instrument Sans Medium 13, bodySmall Instrument Sans Regular 12, label Instrument Sans SemiBold 13, mono Space Mono Regular 12, monoStrong Space Mono Bold 12, all multiplied by `uiScale`. Return true only if all six loaded. Do not change `io.FontDefault`.

`PushMenuStyle` pushes style vars and colors needed by popups/tooltips (zero window padding/border/rounding at the ImGui window level, popup rounding 6*scale, popup border 1*scale, popup bg surfaceHigh, border outlineVariant, text text, header/hover/active colors from tokens) and `PopMenuStyle` pops the exact same counts. Verify with a counting test in Task 4.

Build and run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: PASS.

- [ ] **Step 6: Write DESIGN.md before any widget code**

Include: title, date, source variant and reference files; Design Read line exactly as spec 3.5; dials ENERGY 2 / RHYTHM 1 / MOTION 1; palette table with contrast ratios from spec 3.3; typography roles and Space Mono weight note; spacing, radius, and border tokens; elevation and no-glow/no-shadow rules; motion (100 ms state feedback only); icon list with relevance; responsive breakpoints and layout modes; component state tables; copy rules including no em dash, exact labels, measured telemetry only; one-line reasons for palette, type, rail, mono motif, dot mat in demo only, 90% pill, 34 px buttons, 38/54 px cards, per-mode stable height; limits from spec section 8.

- [ ] **Step 7: Commit**

```powershell
git add .gitignore CMakeLists.txt cmake/Dependencies.cmake assets/fonts tools/embed_fonts.py src/fonts_data.hpp src/fonts_data.cpp include/aegis/theme.hpp src/theme.cpp tests/CMakeLists.txt tests/test_theme.cpp DESIGN.md
git commit -m "add aegis foundation, embedded fonts, theme, and design direction"
```

### Task 2: Pure Responsive Layout Engine

**Files:**
- Create: `include/aegis/layout.hpp`, `src/layout.cpp`, `tests/test_layout.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `ImVec2`, `ImU32` from ImGui only.
- Produces: `enum class Tab`, `enum class Profile`, `kTabCount`, `kProfileCount`, `HostMetrics`, `MenuFrame`, `Rect`, `LayoutMode`, `Layout`, `ComputeLayout`, `TabContentHeight`, `ImVec2 Center(const Rect&)`, `bool Contains(const Rect&, ImVec2)`.

- [ ] **Step 1: Write failing layout tests**

Use `MenuFrame Frame(float w, float h)` with `viewportSize = {w, h}` and `ComputeLayout(frame, 219.0f, 1.0f)` for Aim unless noted. Assertions:

```cpp
// 1280x1024 reference parity
CHECK(l.mode == LayoutMode::Sidebar);
CHECK(l.window.x == 304); CHECK(l.window.y == 298); CHECK(l.window.w == 672); CHECK(l.window.h == 357);
CHECK(l.rail.x == 305); CHECK(l.rail.y == 299); CHECK(l.rail.w == 192); CHECK(l.rail.h == 355);
CHECK(l.tabs[0].x == 321); CHECK(l.tabs[0].y == 351); CHECK(l.tabs[0].w == 159); CHECK(l.tabs[0].h == 34);
CHECK(l.tabs[1].y == 389); CHECK(l.profileSelect.w == 159); CHECK(l.profileSelect.h == 26);
CHECK(l.header.h == 57); CHECK(l.footer.h == 31);
CHECK(l.telemetry.x == 24); CHECK(l.telemetry.y == 966); CHECK(l.telemetry.h == 34);
```

More cases in table-driven tests:

| Viewport | Mode | Window x,y,w,h | Extra checks |
|---|---|---|---|
| 1920x1080 | Sidebar | 624, 326, 672, 357 | safe-area centering |
| 768x700 | Sidebar | 48, 136, 672, 357 | breakpoint inclusive |
| 900x480 | Sidebar | 114, 26, 672, 357 | fits without clamp |
| 640x900 | StackedRow | 24, 148, 592, 533 | rail 590x176 at 25,149; tabs at x 41, y 201, 136.5x34 each; profileSelect 558x26; header 590x57; footer 590x31; telemetry y 842 |
| 640x600 | StackedRow | 24, 24, 592, 480 | contentViewport.h 166, maxScroll for 219 is 53 |
| 478x700 | StackedRow | 24, 48, 430, 533 | one-row threshold inclusive |
| 477x700 | StackedGrid | 24, 29, 429, 571 | grid threshold exclusive |
| 440x640 | StackedGrid | 24, 24, 392, 520 | height clamped |
| 360x560 | StackedGrid | 24, 24, 312, 440 | rail 214 high; contentViewport.h 88; maxScroll 131 for 219, 46 for 134, 16 for 104, 0 for 76 |
| 0x0 | Sidebar | all widths/heights finite and >= 0 | no division by zero |

Scale parity test: `ComputeLayout(Frame(1920, 1536), 219.0f, 1.5f)` has `window = {456, 446, 1008, 536}`, telemetry y = 1449, contentViewport geometry equals the 1280x1024 scale-1.0 logical rects times 1.5 within 1 px. Test `TabContentHeight(Tab::Aim, 400) == 219`, `Visuals == 134`, `Misc == 104`, `Config` 34 at width 480 and 76 at width 262. Test `centerInViewport=false` uses `windowPos` clamped inside the viewport. Test `Center`/`Contains` helpers.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: compile failure, `aegis/layout.hpp` missing.

- [ ] **Step 3: Implement layout**

Implement the constants and formulas from spec 5.3 exactly. Key rules: all math in logical doubles/floats then convert to ImGui units by multiplying `uiScale` and rounding positions and sizes to whole pixels with `std::lround`; clamp negative/zero viewports to non-negative rects; `telemetry`/`hiddenHint` store anchor rect `{24*scale + pos.x, pos.y + H*scale - 58*scale, 0, 34*scale}` where `w == 0` means content-sized; fill rail sub-rects (`brand`, `tabs[4]`, `profileLabel`, `profileSelect`) and header sub-rects (`headerTitle`, `keycap`, `closeButton`). `Layout.contentHeight = contentHeight * scale`, `maxScroll = max(0, contentHeight * scale - contentViewport.h)`. Config content height helper returns 34 when `contentWidth >= 344` logical, else 76.

- [ ] **Step 4: Run tests to verify pass**

Run: `cmake --build build --config Debug --target aegis_tests` then `ctest --test-dir build -C Debug --output-on-failure`. Expected: all layout tests PASS.

- [ ] **Step 5: Commit**

```powershell
git add include/aegis/layout.hpp src/layout.cpp tests/test_layout.cpp CMakeLists.txt
git commit -m "add pure responsive layout engine"
```

### Task 3: Menu State, Key Names, and JSON Presets

**Files:**
- Create: `include/aegis/menu.hpp` (types and RenderMenu declaration), `include/aegis/config.hpp`, `src/config.cpp`, `tests/test_config.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `Tab`, `Profile`, `LayoutMode`, `Rect` from `layout.hpp`.
- Produces: `StatusTone`, `ProfileSettings`, `MenuState`, `MenuActions`, `SetStatus`, `ResetTransients`, `RenderMenu` declaration, `ConfigResult { bool ok; bool notFound; std::string error; }`, `ProfileName`, `ProfileKey`, `ParseProfileKey`, `ReadyStatus`, `TabName`, `ParseTabName`, `LoadMenuState`, `SaveMenuState`, `MenuKeyLabel`, `IsSupportedMenuKey`.

- [ ] **Step 1: Write failing config tests**

Cover:

```cpp
MenuState s;
CHECK(s.statusText == "CS:GO · READY");
CHECK(s.profile == Profile::Csgo);
CHECK(s.profiles[0] == ProfileSettings{});
CHECK(s.profiles[0].fov == 8.5f); CHECK(s.profiles[0].smoothness == 4.2f);
CHECK(s.profiles[0].maxDistance == 250); CHECK(s.profiles[0].aimbot); CHECK(s.profiles[0].streamProof);
```

- Profile mapping: `csgo/CS:GO`, `rust/Rust`, `apex/Apex Legends`, `pubg/PUBG`, `gta/GTA V / VI`; `ReadyStatus`: `CS:GO · READY`, `RUST · READY`, `APEX LEGENDS · READY`, `PUBG · READY`, `GTA V / VI · READY`; tab names `aim/visuals/misc/config` and invalid names fail.
- Keys: `MenuKeyLabel(0x2D) == "INS"`, `0x2E == "DEL"`, `0x70 == "F1"`, `0x87 == "F24"`, `0x41 == "A"`, `0x30 == "0"`, numpad `0x60 == "NUM0"`; supported keys match spec 5.5; `VK_ESCAPE (0x1B)`, `VK_SPACE (0x20)`, `VK_TAB (0x09)`, `VK_RETURN (0x0D)`, `VK_BACK (0x08)`, `VK_LWIN (0x5B)`, `VK_MENU (0x12)`, `VK_SHIFT (0x10)`, `VK_CONTROL (0x11)` are unsupported.
- Roundtrip: save to temp file, load into fresh state, all fields equal, active profile and unbalanced profiles preserved, `notFound == false` on success.
- Missing file: `ok == false`, `notFound == true`, state unchanged.
- Malformed JSON, version 2, wrong type (`aimbot: 1`), missing profile, fov 30.5, fov 0.5, smoothness 15.1, maxDistance 40, maxDistance 510, non-finite JSON `1e999` or `NaN`, unsupported `menuToggleKey`, unknown `activeProfile`: all `ok == false`, `notFound == false`, error non-empty, state unchanged.
- Step snapping on load: fov 8.3 -> 8.5, fov 8.2 -> 8.0, fov 8.25 -> 8.5 (tie up), smoothness 4.3 -> 4.4, maxDistance 260 -> 250, maxDistance 275 -> 300.
- Save failure: create a regular file `blocker`, call `SaveMenuState(state, blocker / "aegis.json")`; expect `ok == false`, non-empty error, no exception. Loading a directory path returns error. Saving creates missing parent directories.
- `ResetTransients` clears popup/capture/scroll and sets `profilePopupHighlight = static_cast<int>(state.profile)`.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: missing headers / unresolved functions.

- [ ] **Step 3: Implement headers and `src/config.cpp`**

Define types exactly as spec 5.2 plus `bool operator==(const ProfileSettings&, const ProfileSettings&) = default;`. Keep `kDefaultMenuKey = 0x2D` internal constant in header as `inline constexpr int kDefaultMenuKey = 0x2D;`.

Validation order in `LoadMenuState`: file exists and is regular file (`notFound` true only when `!exists`), read JSON with exceptions caught, check `version == 1`, parse `activeProfile`, `menuToggleKey` supported, all five profile objects present, every required field present with exact JSON type, numeric values finite and inside inclusive ranges, then snap within range to step grid using integer step index with half-up tie behavior. Only after all validation copy into a temporary `MenuState` and assign. `SaveMenuState`: create directories with `std::error_code`, catch filesystem/IO exceptions, write pretty JSON (`dump(2)`) plus newline; return error on any failure. Never throw out of either function.

- [ ] **Step 4: Run tests to verify pass**

Run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: all PASS.

- [ ] **Step 5: Commit**

```powershell
git add include/aegis/menu.hpp include/aegis/config.hpp src/config.cpp tests/test_config.cpp CMakeLists.txt
git commit -m "add menu state, key names, and preset json load/save"
```

### Task 4: Draw Helpers, Icons, Style Scope, and Basic Controls

**Files:**
- Create: `include/aegis/icons.hpp`, `include/aegis/widgets.hpp`, `src/icons.cpp`, `src/draw.hpp`, `src/widgets.cpp`, `tests/test_widgets_basic.cpp`
- Complete: `tests/ui_harness.hpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `Rect`, `theme.hpp`, `Initialize`, fonts, tokens.
- Produces:
  - `enum class Icon { Terminal, Aim, Visuals, Misc, Config, Close, ChevronDown };`
  - `void DrawIcon(ImDrawList*, Icon, ImVec2 center, float size, ImU32, float stroke);`
  - `enum class ToggleRowStyle { Plain, Card };`
  - `enum class ButtonVariant { Primary, Secondary, Destructive };`
  - `widgets::TabButton(const char* id, const char* label, Icon, bool selected, const Rect&) -> bool`
  - `widgets::ActionButton(const char* id, const char* label, ButtonVariant, const Rect&) -> bool`
  - `widgets::IconButton(const char* id, Icon, const Rect&, const char* tooltip = nullptr) -> bool`
  - `widgets::KeycapButton(const char* id, const Rect&, bool capturing, const char* label) -> bool`
  - internal `aegis::detail`: `WithAlpha`, `Mix`, `Anim`, `FitText(ImFont*, float px, const char* text, float maxWidth) -> std::string`, `DrawTextClipped`, `DrawTrackedText`, `AddRectFilledRounded`, `DrawFocusRing`.

- [ ] **Step 1: Complete `UiHarness` for headless frames**

```cpp
class UiHarness {
public:
    UiHarness(float uiScale = 1.0f, int width = 1280, int height = 1024);
    ~UiHarness();
    ImGuiIO& io();
    template <class Fn> void frame(Fn&& draw, float dt = 1.0f / 60.0f);
    void mouseTo(ImVec2); void mouseButton(bool down);
    void key(ImGuiKey, bool down);
};
```

Constructor creates context, sets `io.IniFilename=nullptr`, `io.DisplaySize={width,height}`, `io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard`, calls `aegis::Initialize({uiScale})`, builds atlas via `GetTexDataAsRGBA32`. `frame` calls `NewFrame`, opens a full-viewport harness window (`NoDecoration | NoMove | NoBackground | NoSavedSettings | NoBringToFrontOnFocus`, zero padding), invokes `draw(ImDrawList*)`, ends, calls `Render()` and clears the input delta state for the next step. No backend flags are set.

- [ ] **Step 2: Write failing basic widget tests**

- `FitText`: 200-char `X` string at 150 px width returns a string ending in `...` whose measured width is <= 150; short text unchanged; empty/null returns empty; result never contains an em dash.
- `TabButton`: click via move/press/release frames returns true exactly on the release frame, false while held; a second click returns true again; disabled inside `BeginDisabled`/`EndDisabled` returns false and shows `NotAllowed` cursor (assert returned value only).
- `ActionButton`: each variant returns true on click; disabled returns false; clicking left/right edges inside rect works.
- `IconButton`: click returns true once; tooltip path with hover for 0.6 s does not crash.
- Style scope: capture `ImGuiStyle` values/font before `PushMenuStyle`, nest `PushMenuStyle`, draw, `PopMenuStyle`, and assert padding/rounding/border/font restored.

- [ ] **Step 3: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: missing `aegis/widgets.hpp` / unresolved symbols.

- [ ] **Step 4: Implement helpers, icons, style, and controls**

Vector icons at 18-20 px, 1.5 px scaled stroke, drawn relative to center: terminal prompt (`>_`), aim crosshair (circle + four ticks), visuals eye (upper/lower arcs + pupil), misc tune (three horizontal lines with knobs), config save (floppy outline + label slot), close (X), chevron down. `TabButton`: height 34 logical, radius 6, pad x 12, icon 18, gap 8, fonts label 13; colors per spec 5.4; call `ItemAdd` + `ButtonBehavior` and handle `ImGuiItemFlags_Disabled` by not toggling; `SetMouseCursor(ImGuiMouseCursor_Hand)` on hover; focus ring when focused and `g.NavCursorVisible` (or always focused; pick one and test). Return pressed on release. `ActionButton`: height from rect (34 logical), auto layout is caller's job; text centered with label 13 font; 1 px border; variants per spec. `IconButton`: centered icon; tooltip via `ImGui::SetTooltip` when hovered with delay. `KeycapButton`: rect height 24 logical, text centered with monoStrong 12, border turns accent when capturing. All controls animate hover/press colors with `Anim` at 100 ms ease-out and use IDs derived from `id` string via `ImGui::GetID` scoped to current window.

- [ ] **Step 5: Run tests to verify pass**

Run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: all PASS.

- [ ] **Step 6: Commit**

```powershell
git add include/aegis/icons.hpp include/aegis/widgets.hpp src/icons.cpp src/draw.hpp src/widgets.cpp tests/ui_harness.hpp tests/test_widgets_basic.cpp CMakeLists.txt
git commit -m "add vector icons, draw helpers, and basic controls"
```

### Task 5: ToggleRow and SliderRow

**Files:**
- Modify: `include/aegis/widgets.hpp`, `src/widgets.cpp`, `src/draw.hpp`
- Create: `tests/test_widgets_input.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Produces:
  - `widgets::ToggleRowHeight(ToggleRowStyle, bool hasDescription) -> float` (ImGui units for current `UiScale`)
  - `widgets::ToggleRow(const char* id, const char* label, const char* description, bool* value, const Rect&, ToggleRowStyle = Plain, bool disabled = false) -> bool`
  - `widgets::SliderRow(const char* id, const char* label, float* value, float min, float max, float step, const char* format, const char* suffix, const Rect&) -> bool`

- [ ] **Step 1: Write failing ToggleRow tests**

- `ToggleRowHeight(Plain,false) == 28`, `(Card,false) == 38`, `(Card,true) == 54` at scale 1.0; at 1.5 they are 42, 57, 81 (fresh context at scale 1.5).
- Clicking center of plain row flips `true -> false`, returns true; clicking again flips back. Clicking switch area or label area both work.
- Card row with description: clicking the description line flips; returns true.
- Disabled row: click flips nothing, returns false; cursor not asserted beyond return.
- Null/empty description treated as single-line card (38).

- [ ] **Step 2: Write failing SliderRow tests**

- Rect is 36 logical high. FOV slider min 1, max 30, step 0.5, format `%.1f`, suffix `°`. Click at track midpoint sets value near 15.5 and snapped to 0.5 grid; click at far left sets 1.0; far right sets 30.0; dragging updates continuously and returns true on changed frames.
- Visuals distance slider min 50, max 500, step 50, format `%.0f`, suffix `m`: click at 50% sets 275 -> snaps to 300; value stays on grid.
- Keyboard: focus via clicking the row, then Right/Up +1 step, Left/Down -1 step; Home -> min; End -> max; clamped at bounds.
- NaN/Inf input: set `*value = NaN`, draw; after call value is finite and inside range; `+Inf` clamps to max; `-Inf` clamps to min; returned true when normalized.
- Step <= 0 or min >= max: widget clamps safely and does not divide by zero (draw with `step=0`, assert finite).

- [ ] **Step 3: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: unresolved `ToggleRow` / `SliderRow` / `ToggleRowHeight`.

- [ ] **Step 4: Implement ToggleRow and SliderRow**

ToggleRow: full row clickable, switch geometry per spec 5.4: track 36x20 logical at right, thumb 14, on offset x+16, off offset x+3; on track accent/onAccent; off track surfaceHighest with 1 px border, thumb textVariant; row hover per style; card border/fill hover, heights from `ToggleRowHeight`; description uses bodySmall 12 and textVariant with 2 px gap below label; label clipped to available width (row width minus switch and gaps). Space/Enter toggles when focused via `ButtonBehavior`; hand cursor; focus ring; returns true on change.

SliderRow: track 6 logical high, radius 3, full content width inside 8 px horizontal padding; label row at top (body 13 left, mono 12 accent value right); value formatted with `snprintf` + suffix; thumb radius 6 (hover 7), accent fill, 2 px surfaceLow ring; pointer mapping from `track.x + thumbRadius` to `track.x + track.w - thumbRadius`; snap with `std::floor((v - min)/step + 0.5f) * step + min` and clamp; on activation and drag update value, `MarkItemEdited`. Keyboard only when focused: Left/Down -step, Right/Up +step, Home min, End max. Non-finite value clamps before mapping. Implement with `InvisibleButton`/`ButtonBehavior` over the row or slider; ensure the slider's clickable area includes the 6 px track with vertical hit padding to at least 20 logical px. Return true only when value changed.

- [ ] **Step 5: Run tests to verify pass**

Run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: all PASS.

- [ ] **Step 6: Commit**

```powershell
git add include/aegis/widgets.hpp src/widgets.cpp src/draw.hpp tests/test_widgets_input.cpp CMakeLists.txt
git commit -m "add custom toggle rows and sliders"
```

### Task 6: ProfileSelect and KeycapButton

**Files:**
- Modify: `include/aegis/widgets.hpp`, `src/widgets.cpp`
- Create: `tests/test_widgets_popup.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Produces:
  - `widgets::ProfileSelect(const char* id, const Rect& rect, int* current, const char* const* items, int itemCount, bool* popupOpen, int* highlight) -> bool`
  - `widgets::ProfilePopupBounds(const Rect& selectRect, int itemCount) -> Rect`
  - `widgets::ProfilePopupItemRect(const Rect& selectRect, int itemIndex) -> Rect`

- [ ] **Step 1: Write failing ProfileSelect tests**

- Popup geometry: select 159x26 at (100,100); bounds at 159 wide, 5 items -> y 130, height 152; item 0 at x+6, y+6, width-12, height 28; item 4 at y+6+4*28.
- Click select opens popup (`*popupOpen == true` after click, popup item rects clickable on following frame); click item index 1 sets `*current = 1`, closes popup, returns true once; `highlight` follows hovered/open item.
- Reopen, click item 0 (current), item not changed? Selecting current item returns false and closes popup; document behavior and test.
- Escape closes popup without changing selection. Clicking outside closes popup.
- Keyboard: with popup open, Up/Down changes highlight (wrapping), Enter selects highlight, no mouse needed.
- Disabled via `BeginDisabled`: click does not open popup.

- [ ] **Step 2: Write failing KeycapButton tests**

- Click returns true once; label "INS" inside 39x24 rect draws without crash; capturing state returns click and draws "PRESS KEY"; clicking while disabled returns false.

- [ ] **Step 3: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: unresolved symbols.

- [ ] **Step 4: Implement ProfileSelect and KeycapButton**

ProfileSelect draws closed control (bg surfaceHigh, 1 px border outlineVariant, radius 6, text accent, mono font, chevron at right) and uses `ImGui::OpenPopup` with an ID scoped by `id` when clicked. Popup is a custom-drawn ImGui popup window (no title, no saved settings, popup bg surfaceHigh, 1 px border, radius 6) positioned at `ProfilePopupBounds`; items use `ButtonBehavior` rows of 28 logical px, pad x 6 inside, hover/selected fill surfaceHighest, current item accent text, others text. `highlight` initialized to `*current` when opening; Up/Down wrap; Enter selects highlight; Escape / outside click closes via ImGui popup; keep `*popupOpen` in sync with whether the popup is open. On selection, set `*current`, close popup, return true only if changed; if same item, close and return false. `KeycapButton` is already implemented in Task 4; extend it only if tests reveal gaps.

- [ ] **Step 5: Run tests to verify pass**

Run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: all PASS.

- [ ] **Step 6: Commit**

```powershell
git add include/aegis/widgets.hpp src/widgets.cpp tests/test_widgets_popup.cpp CMakeLists.txt
git commit -m "add profile dropdown and keycap button"
```

### Task 7: Menu Shell, RenderMenu, and Headless Interaction Tests

**Files:**
- Modify: `src/widgets.cpp` (if needed), `include/aegis/menu.hpp` (only if a needed declaration is missing)
- Create: `src/menu_internal.hpp`, `src/menu.cpp`, `tests/menu_test_support.hpp`, `tests/test_menu.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `ComputeLayout`, `TabContentHeight`, all widgets, draw helpers, `MenuKeyLabel`, `IsSupportedMenuKey`, `ProfileName`, `ReadyStatus`.
- Produces: `MenuActions RenderMenu(MenuState&, const MenuFrame&)`; `SetStatus(MenuState&, std::string, StatusTone)`; internal panel hit-rect builders in `src/menu_internal.hpp` shared by `RenderMenu` and tests.

- [ ] **Step 1: Write `tests/menu_test_support.hpp` helpers**

Helpers: `Frame(int w, int h, float scale = 1.0f, HostMetrics metrics = {60.0f, 16.7f})`, `ImVec2 Center(const Rect&)`, click/drag/key helpers on `UiHarness`, and functions returning click points for: tab i, toggle index on a tab, slider track point at fraction f, config button i, profile select, profile popup item i, keycap, close button. Use the same internal rect helpers as `RenderMenu` or `ComputeLayout` math, not hard-coded guesses, except the reference 1280x1024 coordinates tests below.

- [ ] **Step 2: Write failing menu interaction tests**

Reference geometry at 1280x1024 (`MenuFrame` with 60 FPS/16.7 ms):

- First frame produces ImGui draw data (`ImDrawData::TotalVtxCount > 0`), window rect 304,298,672x357, title "Aim Assist", status "CS:GO · READY", telemetry text is built from metrics (assert via exposed helper `detail::TelemetryText` returning `60 FPS · 17ms · CS:GO`; invalid metrics `{0,0}`, `{NAN, 1}`, `{60, -1}` return `-- FPS · --ms · CS:GO`).
- Click each tab by its reference coordinates (Aim tab center 400.5, 367.5; Visuals y 405.5; Misc y 443.5; Config y 481.5): header title changes to Aim Assist, Visuals & ESP, Misc & Safety, Config Presets; window rect stays 304,298,672x357; `panelScroll` resets to 0.
- Toggle at reference point (e.g., Enable Aimbot row center x 700, y 406.5): flips `profiles[0].aimbot` false and back; clicking label x 590 y 406.5 also flips. Switch to Misc and click `Stream Proof` description point (x 650, y 500) flips `streamProof`.
- Slider FOV: drag from thumb to track midpoint; value changes and is snapped to 0.5 grid; on release value remains; `Smoothness` still 4.2. Keyboard: focus FOV by clicking, then press Right: increases by 0.5; Home sets 1.0; End sets 30.0.
- Profile popup: click select (x 400.5, y 624.5), popup appears; click Rust (second item rect); `state.profile == Profile::Rust`, `statusText == "RUST · READY"`, `actions.profileChanged == true`, Rust profile defaults unchanged, CS:GO edits remain in CS:GO; Apex/others independent. Open again and press Escape: no change.
- Key capture: click keycap (x 891.5, y 326.5): `state.capturingKey == true`; press F1 via `io.AddKeyEvent(ImGuiKey_F1, ...)`: `menuToggleKey == 0x70`, `capturingKey == false`, `actions.menuKeyCaptured == true`; next frame hotkey state handled by demo tests. Repeat and press Escape: `actions.keyCaptureCancelled == true`, key unchanged. Repeat and press Insert (current key): `menuKeyCaptured == true`, key still 0x2D. Modifier press (LeftShift) does nothing. Click keycap again while capturing cancels.
- Close/unload during capture: click keycap, then click close: `capturingKey == false`, `actions.close == true`, `actions.keyCaptureCancelled == true`. Repeat on Config with Unload Menu: `actions.unload == true`, capture cleared. Toggle capture + `ResetTransients` clears it.
- Config tab buttons: click Load Config -> `actions.loadConfig`; Save Preset -> `actions.savePreset`; Unload Menu -> `actions.unload`; each true exactly on its click frame.
- Close button click -> `actions.close` true once. Unload -> `actions.unload` true once.
- Hidden state: `state.visible=false` draws no menu window, returns no actions, telemetry text uses `MENU HIDDEN · INS TO REOPEN` helper; `visible=true` returns.
- Style/font hygiene: compare `ImGuiStyle` padding/rounding/border, colors, and `ImGui::GetFont()` before and after `RenderMenu` frames; unchanged. `io.FontDefault` index unchanged.
- Long strings: `state.statusText = string(200,'X')`, `frame.brand = string(200,'B')`, `frame.version = string(200,'V')` at 360x560 and 1280x1024: no crash, `detail::FitText` results measured <= slot widths; no vtx outside window? assert `render` succeeds and status/brand/version truncated strings are what was drawn via helper `detail::FooterTexts`/`BrandText` result.

Responsive and scroll tests:

- At 640x900 (StackedRow): header title "Aim Assist"; clicking tab 2 at its stacked coordinates switches to `Misc & Safety`; window rect 24,148,592x533; rail on top; profile select full width; toggling Auto Bunnyhop works.
- At 440x640 (StackedGrid): tabs at 2x2 coordinates; clicking Config tab at row 2 col 2 switches tab; window 24,24,392x520.
- At 640x600 (StackedRow): layout maxScroll 53; wheel down one notch over the panel increases `panelScroll` from 0 (clamped at 53); content draws shifted; switching tab resets scroll to 0. PageDown with panel focus moves scroll; dragging the scrollbar thumb changes scroll. At 360x560 Aim: maxScroll 131; wheel clamps at 131.
- At 360x560 Config: buttons wrap; each button click at its wrapped rect returns correct action; no button rect exceeds window rect. No control rect from internal geometry exceeds window rect for Aim/Visuals/Misc/Config at 360x560.

- [ ] **Step 3: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: unresolved `RenderMenu` or failing menu tests.

- [ ] **Step 4: Implement `src/menu_internal.hpp` and `src/menu.cpp`**

Structure:

- `detail::PanelGeometry BuildPanelGeometry(Tab tab, const Layout& layout, float scrollY, const std::array<float,3>& configButtonWidths)` returning rects for card(s), toggle rows, divider, slider rows, action buttons, content height. It uses logical-to-physical scale and clips none (clipping is done at draw time by `contentViewport`).
- `RenderMenu`:
  1. If `!state.visible`: draw hidden hint pill on foreground draw list with `MenuKeyLabel(state.menuToggleKey)`; return empty actions.
  2. Compute `configContentHeight` if needed; for Config, measure button widths via label font (`ceil(textWidth) + 34*scale`), compute wrapped height; for other tabs use `TabContentHeight`. Call `ComputeLayout(frame, contentHeight, UiScale())`.
  3. Reset `panelScroll` to 0 when tab changed (on tab click) or layout mode changed (store previous mode with `ImGui::GetStateStorage()` keyed from window ID); clamp to `[0, maxScroll]`.
  4. `PushMenuStyle()`, position/size ImGui window (`##aegis_menu`) from `layout.window` with `NoDecoration | NoMove | NoSavedSettings | NoScrollbar | NoScrollWithMouse | NoBackground`, set cursor to window top-left, `Begin`. Paint window, rail, header, panel, footer, popup via draw list; add items in visual order.
  5. Rail: brand icon + truncated brand; tabs with `TabButton` and active colors; profile label and `ProfileSelect`; clicking tab sets tab, clears scroll, updates header; profile change sets profile, status `ReadyStatus`, highlight, `actions.profileChanged`.
  6. Header: title using `title` font (truncated to keycap x - 12), keycap with dynamic width when capturing anchored right, close `IconButton` with tooltip "Hide overlay"; handle capture keys and close semantics exactly as tests.
  7. Panel: clip to `contentViewport`; draw content translated by `-panelScroll`; per-tab widgets using `PanelGeometry`; call focus auto-scroll tracking after each widget; unclip before footer.
  8. Scrolling: wheel over panelArea, PageUp/PageDown when panel focus, scrollbar track/thumb when maxScroll > 0 with 8 px hit strip and dragging; update `state.panelScroll` clamped; after loop apply focus auto-scroll adjustment.
  9. Footer: brand version left truncated, status right truncated with tone color.
  10. `End`; `PopMenuStyle()`. Clear capture if close/unload fired and set `keyCaptureCancelled`. Return actions.
  11. Draw telemetry pill (or hidden hint) on foreground draw list using `layout.telemetry` anchor, content-sized width clamped to viewport minus 48*scale; dot green valid metrics else warning; 90% surface fill, 1 px border, pill radius; text mono. Hidden hint uses muted dot and label.
- `detail::TelemetryText(HostMetrics, const char* profileName)` and `detail::HintText(int vk)` pure helpers declared in `menu_internal.hpp` for tests.
- `detail::TrimmedBrand/Version/Status` helpers wrap `FitText` for long-string tests.

- [ ] **Step 5: Run tests and fix until pass**

Run: `cmake --build build --config Debug --target aegis_tests`; `ctest --test-dir build -C Debug --output-on-failure`. Expected: all PASS. If timing-sensitive clicks fail, adjust the harness click helper (extra settle frames) rather than weakening assertions.

- [ ] **Step 6: Commit**

```powershell
git add include/aegis/menu.hpp src/menu_internal.hpp src/menu.cpp tests/menu_test_support.hpp tests/test_menu.cpp CMakeLists.txt
git commit -m "add responsive aegis menu shell and interaction tests"
```

### Task 8: Interactive Win32 + D3D11 Demo

**Files:**
- Create: `demo/cli.hpp`, `demo/hotkey_poll.hpp`, `demo/win32_window.hpp`, `demo/win32_window.cpp`, `demo/d3d11_renderer.hpp`, `demo/d3d11_renderer.cpp`, `demo/app.hpp`, `demo/app.cpp`, `demo/main.cpp`
- Create: `tests/test_demo_logic.cpp`
- Modify: `CMakeLists.txt`

**Interfaces:**
- Consumes: `aegis_imgui` public API, Win32, D3D11, DXGI, ImGui Win32/DX11 backends.
- Produces: `aegis_demo` executable; header-only `demo::DemoOptions` (includes `bool sizeExplicit = false`), `demo::ParseArgs`, `demo::ValidateOptions`, `demo::HotkeyPollState`, `demo::UpdateHotkeyPoll(HotkeyPollState&, bool keyDown, bool capturing) -> bool`.

- [ ] **Step 1: Write failing demo logic tests**

`tests/test_demo_logic.cpp` includes `demo/cli.hpp` and `demo/hotkey_poll.hpp`:

- `ParseArgs({"aegis_demo"})`: defaults configDir `config`, tab Aim, 1280x1024, no uiScale, no screenshot.
- `--tab visuals`, `--size 640x600` (sets `sizeExplicit = true`), `--ui-scale 1.5`, `--config-dir C:\tmp\x`, `--screenshot out.png`, `--help` parse correctly.
- Invalid: unknown flag, missing value, bad `--tab`, bad `--size` (`640`, `0x600`, `640x0`, `abcxdef`), `--ui-scale 0.9`, `2.1`, `nan` all return `ok == false` with non-empty error.
- `ValidateOptions` with resolved scale 1.0: 360x560 snapshot ok; 359x560 fails; 360x559 fails; 360x560 interactive minimum ok; max 8192x8192 ok, 8193 fails. With scale 1.5: 540x840 ok, 539x840 fails.
- Hotkey poll sequences:
  - idle keyDown false repeated -> false; keyDown true -> true once; held -> false; release -> false; press again -> true.
  - capturing true with keyDown true -> false; continue capturing false with keyDown false -> false (arms); press -> true.
  - capture ends while keyDown still true -> false; held -> false; release -> false; press -> true.
  - capturing false, keyUp -> no toggle.
  - `HotkeyPollState` re-armed after capture via the update function only.

- [ ] **Step 2: Run tests to verify failure**

Run: `cmake --build build --config Debug --target aegis_tests`. Expected: missing `demo/cli.hpp` / `hotkey_poll.hpp`.

- [ ] **Step 3: Implement `demo/cli.hpp` and `demo/hotkey_poll.hpp`**

`DemoOptions { std::filesystem::path configDir = "config"; Tab tab = Tab::Aim; int width = 1280; int height = 1024; bool sizeExplicit = false; std::optional<float> uiScale; std::string screenshotPath; bool help = false; };` `ParseArgs(const std::vector<std::string>& args, std::string* error)` returns options; accepts `--flag value` and `--flag=value` forms; all parsing in try/catch; no exceptions escape. `ValidateOptions(const DemoOptions&, float resolvedScale, std::string* error)` checks finite scale in `[1,2]`, width/height in `[ceil(360*scale), 8192]` and `[ceil(560*scale), 8192]`. `UpdateHotkeyPoll` implements the state machine from spec 5.6 (if capturing: `armed=false`, return false; if `!armed`: arm when `!keyDown`, return false; if `keyDown`: `armed=false`, return true; else false).

- [ ] **Step 4: Implement Win32 window and D3D11 renderer**

`demo/win32_window.*`: register class, create top-level `WS_OVERLAPPEDWINDOW` window titled `Aegis ImGui Template` with requested client size via `AdjustWindowRectEx`, center on primary work area, show. WndProc: forward to `ImGui_ImplWin32_WndProcHandler` when ImGui context exists; handle `WM_SIZE` (store latest client width/height, including 0 for minimize), `WM_GETMINMAXINFO` (min track size from configured minimum client size), `WM_CLOSE` (set running=false), `WM_DESTROY` (PostQuitMessage), `WM_DPICHANGED` (accept suggested rect; note scale change requires restart, keep old uiScale), `WM_SYSCOMMAND` default. `pump()` drains messages. `setDpiAwareness()` calls `SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)` (ignore failure). `dpiForWindow(hwnd)` calls `GetDpiForWindow`.

`demo/d3d11_renderer.*`: create D3D11 device with BGRA support, feature level 11_0 / 10_0 fallback, hardware then WARP; create swap chain for HWND (`DXGI_FORMAT_B8G8R8A8_UNORM`, buffer count 2, `DXGI_USAGE_RENDER_TARGET_OUTPUT`, `DXGI_SWAP_EFFECT_DISCARD`), RTV. `resize(width, height)` skips 0 dimensions, releases RTV/backbuffer, calls `ResizeBuffers`, recreates RTV. `beginFrame(clearColor)` clears RTV; `render(ImDrawData*)` calls `ImGui_ImplDX11_RenderDrawData`; `present()` calls `Present(1,0)`. Release COM objects in destructor.

- [ ] **Step 5: Implement `demo/app.cpp` interactive path and `demo/main.cpp`**

`main.cpp`: `wWinMain` converts command line via `CommandLineToArgvW` to UTF-8 args, calls `demo::Run(args)`; exit code 0/1/2. `Run`: parse and validate; `--help` prints usage to attached console (or message box only if no console); resolve uiScale after window/DPI creation for interactive; snapshot path can be added in Task 9. For Task 8, `--screenshot` prints "not implemented" error until Task 9.

Interactive `RunInteractive`:

- DPI awareness. Resolve `uiScale = options.uiScale.value_or(clamp(systemDpi / 96.0, 1.0, 2.0))` using the primary monitor DPI before creating the window. Compute minimum client size `{ceil(360*scale), ceil(560*scale)}`. If the user did not pass `--size`, grow default width/height to `max(width, minW)` and `max(height, minH)`; if the user did pass `--size`, keep it and let `ValidateOptions` reject a size below the minimum. Create the window at the resulting client size, set the min track size, create renderer, ImGui context (`IniFilename=nullptr`), init Win32 + DX11 backends, `aegis::Initialize({uiScale})`.
- State: `MenuState state;` fresh defaults; `HotkeyPollState hotkey; bool reopenResetsStatus=false;` config path `options.configDir / "aegis-demo.json"`.
- Frame metrics helper (file-local): accumulates `dt` and frames over 0.5 s window; returns instantaneous `{1/dt, dt*1000}` until first window completes, then `{frames/elapsed, elapsed*1000/frames}`; invalid `dt <= 0` yields `{0,0}`.
- Loop: pump messages; if resize flag from WM_SIZE and nonzero, call renderer.resize and update `io.DisplaySize`; compute dt via `QueryPerformanceCounter`; hotkey edge = `UpdateHotkeyPoll(hotkey, GetAsyncKeyState(state.menuToggleKey) & 0x8000, state.capturingKey)`; if edge && !state.capturingKey: toggle `state.visible`; if becoming visible and `reopenResetsStatus`, set status `ReadyStatus(state.profile)` Neutral and clear flag. Start ImGui frame (`ImGui_ImplDX11_NewFrame`, `ImGui_ImplWin32_NewFrame`, `ImGui::NewFrame`; set `io.DisplaySize` to client size if needed). Draw preview backdrop on background draw list: clear/filled rect `#0F1418` optional (renderer clear handles), dot mat with spacing 24*scale and offset 12*scale, radius 1*scale, color `WithAlpha(#3E484F, 0.20f)` using main draw list clipped to viewport. Call `aegis::RenderMenu(state, frame)` with `frame.viewportPos={0,0}`, `frame.viewportSize=client pixels`, `frame.metrics=metrics`, `frame.centerInViewport=true`.
- After RenderMenu, handle actions in order: loadConfig -> `LoadMenuState`; map `notFound` to `SetStatus(state, "NO SAVED PRESET", Warning)`, other failure to `INVALID PRESET FILE` Error (fprintf one diagnostic line to stderr), success to `PRESET LOADED` Success. savePreset -> `SaveMenuState`; success `PRESET SAVED` Success, failure `SAVE FAILED` Error + stderr. close -> `state.visible=false`. unload -> `ResetTransients(state); state.visible=false; reopenResetsStatus=true`. profileChanged etc. already reflected in state. After actions, if (close || unload) and capture was active the library cleared it. Render ImGui, renderer.beginFrame(color::kCanvas), renderer.render(drawData), present. On exit, shutdown backends, destroy context, release renderer/window.

- [ ] **Step 6: Add demo target to CMake and run tests/build**

`add_executable(aegis_demo WIN32 demo/main.cpp demo/app.cpp demo/win32_window.cpp demo/d3d11_renderer.cpp)`; link `aegis_imgui d3d11 dxgi windowscodecs ole32`; include `demo` dir. Build Debug and Release: `cmake --build build --config Debug --target aegis_tests aegis_demo`. Run `ctest`; expected all PASS including demo logic tests.

- [ ] **Step 7: Smoke-run the interactive demo**

Run `.\build\Debug\aegis_demo.exe --size 1280x1024 --ui-scale 1.0`. If an interactive desktop is available, verify: window opens; overlay matches sidebar layout; click tabs/toggles/sliders; profile dropdown; keycap capture with F1 then back to Insert; Config Save Preset creates `config\aegis-demo.json`; Load Config restores edits; close hides menu and shows hint; Insert reopens; resize window through StackedRow and scroll; exit cleanly. If no interactive desktop is available, note that and rely on Task 9 snapshots plus headless tests; do not claim visual click-through without evidence.

- [ ] **Step 8: Commit**

```powershell
git add demo tests/test_demo_logic.cpp CMakeLists.txt
git commit -m "add interactive win32 d3d11 demo host"
```

### Task 9: Offscreen Snapshot Mode and Visual QA

**Files:**
- Create: `demo/snapshot.hpp`, `demo/snapshot.cpp`, `tools/visual_check.py`
- Modify: `demo/app.cpp`, `demo/d3d11_renderer.hpp/.cpp` (offscreen helpers if shared), `CMakeLists.txt`
- Generate: `docs/screenshots/*.png`

**Interfaces:**
- Consumes: `RenderMenu`, `Initialize`, `ComputeLayout`, CLI options, D3D11 device, WIC.
- Produces: `--screenshot <png>` offscreen rendering; QA snapshots; `tools/visual_check.py` CLI.

- [ ] **Step 1: Implement snapshot mode**

`RunSnapshot(options)`: resolve `uiScale = options.uiScale.value_or(1.0f)`; `ValidateOptions` (with defaults, scale 2.0 plus default 1280x1024 fails minimum height, so the caller must pass a larger `--size`, which is expected); set DPI awareness optional; create D3D11 device (hardware, else WARP); create offscreen `ID3D11Texture2D` (BindFlags RENDER_TARGET, W×H, `DXGI_FORMAT_B8G8R8A8_UNORM`), RTV, staging texture (CPU read, same size/format); create ImGui context (`IniFilename=nullptr`, `DisplaySize={W,H}`, `DeltaTime=1/60`, no Win32 backend), `ImGui_ImplDX11_Init(device, context)`, `aegis::Initialize({uiScale})`; `MenuState state; state.tab = options.tab;` fresh defaults.
  - Run 12 frames: measure each frame timestamp with `QueryPerformanceFrequency`/`QueryPerformanceCounter`, compute smoothed metrics; each frame call `ImGui_ImplDX11_NewFrame()`, `ImGui::NewFrame()`, draw preview backdrop dot mat on background draw list with `scale`, call `RenderMenu(state, frame)` with `viewportPos={0,0}`, `viewportSize={W,H}`, metrics, `centerInViewport=true`; ignore actions (no config touched); `ImGui::Render()`; on the final frame clear RTV to `#0F1418`, `ImGui_ImplDX11_RenderDrawData`, then `CopyResource(staging, backbuffer)`, `Map`, encode PNG.
  - WIC encode: `CoInitializeEx(nullptr, COINIT_MULTITHREADED)`, `IWICImagingFactory`, stream, PNG encoder, frame, `SetSize(W,H)`, `SetPixelFormat(GUID_WICPixelFormat32bppBGRA)`, `WritePixels` row by row from mapped data (copy `W*4` bytes per row because staging RowPitch may exceed `W*4`), commit, unmap, cleanup, `CoUninitialize` if initialized here. Return exit code 0 on success, non-zero with diagnostic on stderr on failure.
  - `--screenshot` mode must not create a config directory or open a visible window.

- [ ] **Step 2: Add snapshot artifacts to CMake and run all QA commands**

```powershell
$exe = ".\build\Debug\aegis_demo.exe"
& $exe --screenshot docs\screenshots\aim-1280x1024.png --tab aim --size 1280x1024
& $exe --screenshot docs\screenshots\visuals-1280x1024.png --tab visuals --size 1280x1024
& $exe --screenshot docs\screenshots\misc-1280x1024.png --tab misc --size 1280x1024
& $exe --screenshot docs\screenshots\config-1280x1024.png --tab config --size 1280x1024
& $exe --screenshot docs\screenshots\aim-640x900.png --tab aim --size 640x900
& $exe --screenshot docs\screenshots\aim-640x600.png --tab aim --size 640x600
& $exe --screenshot docs\screenshots\misc-440x640.png --tab misc --size 440x640
& $exe --screenshot docs\screenshots\config-360x560.png --tab config --size 360x560
& $exe --screenshot docs\screenshots\aim-360x560.png --tab aim --size 360x560
& $exe --screenshot docs\screenshots\aim-1920x1536-scale15.png --tab aim --size 1920x1536 --ui-scale 1.5
```

Expected: all exit 0, PNG dimensions equal requested sizes. If hardware device creation fails, WARP path still produces files.

- [ ] **Step 3: Implement `tools/visual_check.py`**

Uses Pillow only (no browser needed for checks; saved reference PNGs are the source). Provide `--dir docs/screenshots`. For each case with expected input, locate the menu window bbox by masking pixels matching palette window/border/rail/fill colors, ignoring the telemetry pill region (x < 300, y > H - 80), and compare to expected bbox with tolerance 2 px:

| File | Expected window rect |
|---|---|
| aim-1280x1024.png | 304, 298, 672, 357 |
| visuals-1280x1024.png | 304, 298, 672, 357 |
| misc-1280x1024.png | 304, 298, 672, 357 |
| config-1280x1024.png | 304, 298, 672, 357 |
| aim-640x900.png | 24, 148, 592, 533 |
| aim-640x600.png | 24, 24, 592, 480 |
| misc-440x640.png | 24, 24, 392, 520 |
| config-360x560.png | 24, 24, 312, 440 |
| aim-360x560.png | 24, 24, 312, 440 |
| aim-1920x1536-scale15.png | 456, 446, 1008, 536 |

Additional checks: image sizes as named (last suffix times scale); telemetry pill present in bottom-left at 24*scale margins and its rect does not intersect window rect; for 1280x1024 and 640x900 reference parity, sample expected colors at interior points: active tab fill `#8ED5FF`, window fill `#171C20`, rail fill `#0A0F12`, card fill `#1B2024`, footer fill `#0A0F12`, telemetry dot near `#22C55E`, border near `#3E484F` (exact sample coordinates chosen from reference and current geometry, tolerance small for anti-aliasing; for 640x900 use stacked geometry). Check reference image sizes match 1280x1024 and 640x900. At 640x600 and 360x560 aim, assert scrollbar region contains `#303539` pixels inside panel area. Print one PASS/FAIL line per case and exit non-zero on failure.

- [ ] **Step 4: Run visual check and review every screenshot**

Run `python tools/visual_check.py --dir docs/screenshots`. Expected: all checks PASS. Open every PNG with the image reader and fix visual defects found (misalignment, clipping, wrong font size/weight, bad colors, missing scrollbar, text overlap). Re-run snapshots and `ctest` after fixes. Check at minimum: 1280x1024 aim vs reference closely; 640x900 stacked vs reference; 640x600 scrollbar/clipping; 360x560 config wrap; 360x560 aim scroll; 440x640 2x2 tabs; 1920x1536 scale 1.5 crisp.

- [ ] **Step 5: Commit**

```powershell
git add demo/snapshot.hpp demo/snapshot.cpp demo/app.cpp demo/d3d11_renderer.hpp demo/d3d11_renderer.cpp tools/visual_check.py docs/screenshots CMakeLists.txt
git commit -m "add offscreen png snapshot mode and visual checks"
```

### Task 10: Documentation, Antislop Delivery Gate, Final Verification, and Jira

**Files:**
- Create: `README.md`, `THIRD_PARTY_NOTICES.md`, `anti-slop/delivery-001-2026-12-29.md`
- Review: `DESIGN.md`, `docs/superpowers/specs/2026-12-29-aegis-imgui-template-design.md`, `docs/superpowers/plans/2026-12-29-aegis-imgui-template.md`
- Update: Jira KAN-24

**Interfaces:**
- Consumes: everything built and verified.
- Produces: user-facing docs and final evidence trail.

- [ ] **Step 1: Write README.md**

Sections: what it is and what it is not; embedded screenshot(s) `docs/screenshots/aim-1280x1024.png` and `docs/screenshots/aim-640x900.png`; features; quick start build commands (configure, build Debug/Release, ctest); run commands and CLI flags with examples for interactive and snapshot; controls (mouse, keyboard nav, wheel/PageUp/PageDown scrolling, keybind capture, Insert toggle, close/unload); config path and JSON description; responsive breakpoints table and `uiScale` DPI usage with limits; embedding `aegis_imgui` into an overlay host (minimal frame loop example calling `Initialize`, `RenderMenu`, handling `MenuActions`, and config functions); how to add a tab or field; how to rebrand via `MenuFrame.brand/version` and copy constants; testing commands; limits from spec section 8. Follow R-02/R-15/R-16: no em dash, no empty marketing adjectives, direct specific instructions.

- [ ] **Step 2: Write THIRD_PARTY_NOTICES.md**

List Dear ImGui (MIT, v1.91.9b), nlohmann/json (MIT, v3.12.0), Catch2 (BSL-1.0, v3.8.1, tests only), Space Grotesk, Instrument Sans, Space Mono (SIL OFL 1.1) with copyright lines from the OFL files and paths to `assets/fonts/OFL-*.txt`. Note fonts are embedded in `src/fonts_data.cpp`; font binaries were fetched from the official Google Fonts sources.

- [ ] **Step 3: Final builds and tests (Debug and Release)**

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug --target aegis_tests aegis_demo
ctest --test-dir build -C Debug --output-on-failure
cmake --build build --config Release --target aegis_tests aegis_demo
ctest --test-dir build -C Release --output-on-failure
```

Record exact test counts and commands. Re-run all Task 9 snapshots from the final Release exe as well into `docs/screenshots` or verify Debug/Release visual parity; run `python tools/visual_check.py --dir docs/screenshots`.

- [ ] **Step 4: Interactive verification and resize sweep**

If an interactive desktop is available, run the Release demo and record a click-through of every control plus resize sweep 1280x1024 → 640x900 → 640x600 → 440x640 → 360x560 → back, including minimize/restore and DPI-based scale if possible. If no interactive desktop is available, state that plainly in the delivery report and mark interactive-only checks as not performed; do not imply they passed.

- [ ] **Step 5: Write the antislop Delivery Gate report**

`anti-slop/delivery-001-2026-12-29.md` with mode `during (session override)`, scope (library, demo, docs), then all four blocks from the antislop core skill with PASS/FAIL and concrete evidence:

- Block 1 Hard Gate: R-02 (grep for em dash across repo text returns none outside the saved Stitch reference and design-doc explanations quoting the ban), R-03 adapted responsive evidence (snapshot sizes + layout tests + manual resize if done), R-17 measured telemetry, R-18/R-28/R-40 N/A reasons, R-23 assets (reference fonts/wordmark only, no invented logo/avatars/stats), R-24/R-26 every tab/button/control wired and tested, R-25 measured contrast table + palette sampling, R-27 empty/error states (NO SAVED PRESET, INVALID PRESET FILE, SAVE FAILED, hidden hint, scroll state), R-32/R-39 adapted to ImGui (keyboard nav, focus ring, disabled, hand cursor, clipped labels), R-33 no patch scripts, R-34 N/A no light theme (R-21 reason), R-35 builds/tests/snapshot/manual evidence, R-36 no fabricated claims, R-37 direction exists (DESIGN.md from Stitch variant), R-38 no fabricated content.
- Block 2 Purpose-Gate: each technique with stated reason (R-01 no gradients, accent limited; R-04 custom vector icons; R-06 fonts from reference with reasons; R-07 dot mat demo only; R-08 no arrow buttons; R-09 no capsule badges; R-10 no blur, pill 90%; R-12 no shadows; R-13 no glow beyond single focus ring; R-14 content-driven cards; R-19 100 ms feedback only; R-22 no illustrations).
- Block 3 Liveliness: dials explicit, focal point, structural whitespace, accent restraint, identity motif, Design Read declared before generation.
- Block 4 Craftsmanship and Quality Locks: C-1..C-5, R-05 rhythm matches dial, R-11 radius system, R-15/R-16 copy check, R-20 identity, R-21 dark reason, R-29 palette limit, R-30 not a clone, R-31 reasons recorded.

If any item fails, fix the issue, re-run affected tests/snapshots, update the report, and only then proceed.

- [ ] **Step 6: Update Jira KAN-24**

Add a comment with: design + plan links; implementation summary; commit hash; test counts Debug/Release; snapshot paths and visual check result; interactive verification status (performed or not); Delivery Gate result. Update task description status from design-in-progress to implemented if appropriate. Transition KAN-24 to Done if the workflow allows and verification is complete; otherwise leave it in the accurate status and say so.

- [ ] **Step 7: Commit**

```powershell
git add README.md THIRD_PARTY_NOTICES.md anti-slop/delivery-001-2026-12-29.md docs/screenshots docs/superpowers/specs docs/superpowers/plans DESIGN.md
git commit -m "add docs, delivery gate report, and final verification evidence"
```

## Self-Review Notes

- Spec coverage: intent and owner choices (Tasks 1, 7, 8, 10); responsive layout and scrolling (Tasks 2, 4, 5, 6, 7, 9); theme/fonts/icons (Tasks 1, 4); state and presets (Task 3); widgets (Tasks 4, 5, 6); menu shell and actions (Task 7); demo host and snapshot mode (Tasks 8, 9); tests and visual QA (Tasks 2 through 9); antislop and Jira (Tasks 1, 10).
- Types and names: `Rect`, `LayoutMode`, `Layout`, `ComputeLayout`, `TabContentHeight`, `MenuFrame`, `MenuState`, `MenuActions`, `ConfigResult`, widget signatures, `UiHarness`, `DemoOptions`, `UpdateHotkeyPoll` are consistent across tasks.
- Every Review Focus line has at least one owning test: items 1 and 2 in Task 3 and 5, item 3 in Task 4 and 7, item 4 in Task 2 and Task 8, item 5 in Task 6, 7, and 8.
