# Aegis ImGui Template Design

Date: 2026-12-29
Status: Draft for owner approval
Jira: KAN-24 (E2ETeam)

## 1. Intent

Future E2E mod menu projects should not each rebuild their overlay UI from scratch. This project gives them one reusable Dear ImGui library with a known visual identity, plus a runnable demo app that proves every control works.

The visual source is the Stitch project "ImGui Mod Menu Overlay" and its Obsidian & Ice Cyan variant. The owner chose it for the dark, low-noise overlay look: a 192 px navigation rail, one calm control column, a single ice cyan signal color, and monospaced keycaps and telemetry.

The owner also chose:

- Scope: reusable UI library plus a standalone Win32 + D3D11 demo app. No game hook, no transparent overlay host, no injection.
- Implementation: a custom-drawn widget layer on top of ImGui primitives. Visuals come from `ImDrawList`; input and focus reuse `ItemAdd`, `ButtonBehavior`, popup and input primitives.
- Responsiveness: required. The template must reflow across viewport sizes, scale with DPI through `uiScale`, and stay usable without clipped or escaping controls.
- Antislop: `during` mode for this session, so the rules shape the work while it is written and a Delivery Gate runs before handoff.

## 2. Goals, Non-Goals, Anti-Goals

### Goals

- Reproduce the Obsidian & Ice Cyan variant at 1280x1024 within normal font rasterization and anti-aliasing differences.
- Stay responsive from a 360x560 logical viewport upward: desktop rail at 768 logical px and wider, stacked top rail below 768, 2x2 tabs below 478, fluid width up to 672, clamped height with panel scrolling on short viewports, and crisp `uiScale` support for DPI.
- Expose reusing primitives: theme tokens, embedded fonts, vector icons, tab rail, toggle rows, sliders, action buttons, keycap capture, profile selector, footer, telemetry pill, and a layout helper that computes the responsive geometry.
- Ship working state: tabs switch, toggles change values, sliders change values with mouse and keyboard, profile selector switches per-game presets, keycap rebinds the menu key, config buttons load and save real JSON, close/unload hide the menu, and the menu key reopens it.
- Leave a complete trail for the next project: `DESIGN.md`, `README.md`, API examples, tests, screenshots, third-party notices, and a delivery report.
- Be honest in the UI: telemetry shows measured frame rate and frame time, and status text reports what actually happened.

### Non-Goals

- Reading game memory, aim or ESP logic, game offsets, driver or loader code, licensing, or anti-cheat interaction.
- Internal DLL injection, D3D11 hooking, DirectComposition, click-through window styles, or global hotkeys outside the demo window.
- The other Stitch layouts (Universal, Compact Dock, Card Grid) and other palettes (amber default, Emerald Mint, Rose Crimson).
- A runtime form-builder or data-driven scripting language. Adding a new tab or field is a small C++ change in the consuming project.
- A light theme. This is a floating overlay that must stay readable over arbitrary bright game frames, so the fixed dark ground is the brand and product decision. This follows the Aegis design direction.

### Anti-Goals

- Shipping a mockup where controls look real but do nothing.
- Copying generic AI dashboard patterns, glows, gradients, glass everywhere, or pill shapes on every element.
- Letting ImGui defaults leak into the visual result (default font, stock slider grab, stock combo popup, default window frame).
- Hiding behind a demo screenshot without building, clicking, and testing the real app.

## 3. Source of Truth and Reference Measurements

Stitch project: `ImGui Mod Menu Overlay` (`projects/7959508340880704538`).
Chosen variant: Obsidian & Ice Cyan (`node_1987667105775270238`), 1280x1024 desktop.
Saved reference files:

- `reference/stitch/obsidian-ice-cyan.html`
- `reference/stitch/obsidian-ice-cyan-1280x1024.png`
- `reference/stitch/obsidian-ice-cyan-640x900.png` (stacked reference for responsive checks)

### 3.1 Discrepancy in the Stitch project

The project-level design system in Stitch is still the default amber system (`#E87A24` on warm `#1B110B`) and its layout notes describe a different 2-column Universal screen. The selected variant's HTML carries its own Obsidian & Ice Cyan token block (`#38BDF8` / `#8ED5FF` on `#0F1418`) and renders the Sidebar Minimalist layout. The variant HTML is authoritative. `DESIGN.md` will describe that variant, not the stale project-level system.

### 3.2 Measured geometry at 1280x1024

Rendered with Chromium at device scale factor 1.

| Part | Position and size (px) | Notes |
|---|---|---|
| Preview canvas | 0, 0, 1280, 1024 | `#0F1418`; 1 px dots at `#3E484F` 20% alpha, 24 px spacing, offset 12,12 |
| Menu window | 304, 297.5, 672, 357 | outer 1 px border `#3E484F`, radius 8, fill `#171C20` |
| Left rail | inside window, 192 wide | fill `#0A0F12`, right border 1 px `#3E484F`, padding 16 |
| Brand row | icon at x 329, y 314.5, 20 px; text at x 357, y 314.5 | 8 px gap, icon and text group inset 8 px inside rail padding |
| Tabs | x 321, first y 350.5, 159x34, step 38 | 4 px gap, radius 6, icon 18 + 8 gap + label |
| Profile block | label y 593.5, select y 611.5, 159x26 | top divider, label pad x 4, select radius 6 |
| Right header | 497, 298.5, 478, 57 | pad 12/24, bottom border 1 px; title at x 521 |
| Keycap | 872, 314.5, 39x24 | pad 8/4, radius 6, `#252B2E` fill, 1 px border |
| Close button | 919, 310.5, 32x32 | radius 6, `#252B2E` fill, 1 px border |
| Panel area | 497, 355.5, 478, 267 | padding 24 |
| Aim panel card | 521, 379.5, 430x219 | padding 12, gap 8, radius 6, fill `#1B2024`, 1 px border |
| Toggle row (plain) | 534, 392.5, 404x28, step 36 | pad 8/4, label 13/18, switch 36x20 at row right |
| Toggle card (Misc) | 521, 412.5, 430x38 single line; second card 430x54 with description, gap 12 | pad 12/8, radius 6, fill `#1B2024`, 1 px border; switch inset 8 px from right edge |
| Switch thumb | on state: 14x14 at x + 16, y + 3 | on track `#8ED5FF`, thumb `#00354A`; off track `#303539` with border, thumb `#BDC8D1` |
| Slider group | divider at y 500.5; first row 534, 505.5, 404x36; next row step 44 | 4 px top padding + 1 px divider; pad 8/4, gap 4; track 388x6, radius 3; value right aligned |
| Config buttons | x 521, 636, 751; heights 32 to 34 in the reference | Template uses one 34 px height for all three so borders align; primary 107 wide, secondary 107, destructive 114 (text + 32 px pad, 1 px border) |
| Footer | 497, 622.5, 478x31 | pad 8/24, top border 1 px, fill `#0A0F12` |
| Telemetry pill | 24, 966, 191x34 | pad 12/8, gap 12, dot 8 px, radius 17, fill `#1B2024` at 90% |

The reference window height changes on shorter tabs (291 px on Visuals, Misc, and Config because the rail's content sets a floor). The template keeps one height per responsive mode so pointer targets do not move when tabs change: 357 px in the desktop sidebar mode, 533 px in stacked mode with one row of tabs, and 571 px in stacked mode with a 2x2 tab grid. Shorter tabs keep a calm empty panel area above the footer.

### 3.2.1 Responsive behavior in the reference

The variant HTML already contains a responsive rule from Tailwind: at viewport width 768 px and wider it uses the `md:grid-cols-[192px_1fr]` sidebar layout; below 768 px the rail becomes a stacked top section and the tabs become a horizontal row.

Measured reference layouts:

| Viewport | Layout | Window rect | Key observations |
|---|---|---|---|
| 640x900 | Stacked | 24, 147.5, 592x533 | rail 590x176 on top; brand icon x 49, text x 77; tabs at x 41, y 200.5, each 136.5x34 with 4 px gaps; profile label y 263.5, full-width select 558x26 at y 281.5; header 590x57 at y 324.5; panel card 542x219 at 49, 405.5; footer 590x31 at y 648.5; telemetry at 24, 842 |
| 768x700 | Sidebar | 48, 135.5, 672x357 | breakpoint switches to the left rail at exactly 768 px |
| 800x600 | Sidebar | 64, 85.5, 672x357 | centered in the safe area |
| 900x600 | Sidebar | 114, 85.5, 672x357 | centered in the safe area |
| 1280x600 | Sidebar | 304, 85.5, 672x357 | vertical center uses the safe area above the telemetry band |
| 1920x1080 | Sidebar | 624, 325.5, 672x357 | same rule at a larger viewport |

The reference has no behavior below 640 px width beyond squeezing the horizontal tabs, and it lets the window shrink to content height on each tab. The template extends the same rules: a 2x2 tab grid when four tabs no longer fit, fluid window width below 720 px, capped height with panel scrolling on short viewports, and per-mode stable height. These are explicit extensions, not additional Stitch designs.

### 3.3 Palette and contrast

Measured WCAG contrast ratios:

| Token | Hex | Used for | Contrast |
|---|---|---|---|
| canvas | `#0F1418` | demo backdrop, app clear color | n/a |
| surfaceLowest | `#0A0F12` | rail, footer | text 14.92:1 |
| surfaceLow | `#171C20` | menu window | text 13.29:1 |
| surface | `#1B2024` | cards, telemetry pill | text 12.72:1, variant ink 9.66:1 |
| surfaceHigh | `#252B2E` | keycap, close, select, secondary button, hover fill | text 11.11:1 |
| surfaceHighest | `#303539` | slider track, secondary hover | text 9.60:1 |
| outlineVariant | `#3E484F` | all 1 px borders, dividers | non-text |
| outline | `#87929A` | eyebrow labels, footer brand | 6.06:1 on surfaceLowest |
| text | `#DEE3E8` | primary labels, titles | 12.72:1 on surface |
| textVariant | `#BDC8D1` | inactive tabs, body descriptions, keycap text, footer status | 9.66:1 on surface, 8.44:1 on surfaceHigh |
| accent | `#8ED5FF` | active tab, on-state switch, slider value, primary button, brand icon | 10.25:1 on surface |
| accentHover | `#A4CCE6` | primary button hover | 7.68:1 with onAccent |
| onAccent | `#00354A` | text and switch thumb over accent | 8.15:1 on accent |
| accentContainer | `#38BDF8` | slider value accent in dense zones if needed | 7.67:1 on surface |
| error | `#FFB4AB` | error status text | 11.35:1 on surfaceLowest |
| errorContainer | `#93000A` | destructive button fill | with `#FFDAD6` text 7.24:1 |
| onErrorContainer | `#FFDAD6` | destructive button text | 7.24:1 |
| success | `#22C55E` | live telemetry dot, success status text | 8.13:1 on canvas, 8.92:1 on surfaceLowest |
| warning | `#F59E0B` | warning status text | 8.97:1 on surfaceLowest |

Rules for color use:

- Accent marks one active thing per area: the selected tab, on switches, slider value and filled track, the primary action, and the keyboard focus ring. It is not used for decorative borders, glows, or inactive items.
- Destructive red appears only on the Unload Menu button and error status text.
- Success green marks the live telemetry dot while metrics are fresh and success status text. It never appears on tab icons or decorative dots.
- No gradients and no glow. Depth is tonal fill plus 1 px border.

### 3.4 Typography

| Role | Face | Size / weight (reference) | Template choice |
|---|---|---|---|
| Brand and section title | Space Grotesk | 15 px, 600, line 20 | Space Grotesk 600 at 15 px, embedded TTF |
| Control label | Instrument Sans | 13 px, 500, line 18 | Instrument Sans 500 at 13 px |
| Tab and button label | Instrument Sans | 13 px, 600, line 16, tracking 0.1 px | Instrument Sans 600 at 13 px; 0.1 px tracking treated as negligible |
| Description | Instrument Sans | 12 px, 400, line 16 | Instrument Sans 400 at 12 px |
| Slider value, select, telemetry | Space Mono | 12 px, 500, line 16 | Space Mono Regular at 12 px |
| Keycap, eyebrow, footer | Space Mono | 12 px, 600, line 14, tracking 0.4 px | Space Mono Bold at 12 px, optional 0.4 px tracking helper |

Space Mono only ships Regular (400) and Bold (700). The reference asks for 500 and 600, which browsers synthesize or ignore. The template uses the two real weights and verifies the result visually against the reference screenshot.

A 13 px label and 12 px mono value match the reference's compact desktop density. Several reference tokens (display 36 px, headline 20 px) are unused in this variant and are not loaded.

Implementation notes:

- Fonts are embedded as static TTF arrays from the official OFL families: Space Grotesk 600, Instrument Sans 400/500/600, Space Mono 400/700. Font binaries and their OFL texts live in `assets/fonts/`, and generated byte arrays are checked in so runtime needs no font files.
- Rasterization uses oversampling (`OversampleH=3`, `OversampleV=2`) and a short glyph range covering Latin-1 (0x20 to 0xFF), which includes the middle dot and degree sign used in the reference copy. No em dash is used.
- All sizes and spacing constants are logical px multiplied by one `uiScale`. Fonts are loaded at the scaled px size during `Initialize`, so text stays crisp at that scale. Changing scale requires rebuilding the font atlas or restarting the host. The demo defaults to scale 1.0 for reference parity.

### 3.5 Design Read and dials

> Reading this as: a tactical PC game overlay template for mod-menu users, in a restrained obsidian and ice cyan technical language, dial ENERGY 2 / RHYTHM 1 / MOTION 1.

- ENERGY 2: confident but calm. One bright active tab and a few cyan controls carry the screen; the rest is dark tonal layers.
- RHYTHM 1: the rail and the single control column stay predictable across tabs. The Misc tab varies only where content needs it (separate cards for independent rows, a two-line description row).
- MOTION 1: immediate 100 ms ease-out color and thumb feedback on hover, press, switch, and slider drag. No looping animation, no entrance animation, no floating or bouncing.

Identity motif: the dark left rail with a full-width ice cyan active capsule, paired with monospaced keycaps, values, and telemetry. If the labels were swapped for another product, the rail, palette, geometry, and mono treatment would still read as this system.

### 3.6 Reference copy

Keep the reference labels exactly, including punctuation and capitalization:

- Brand: `AEGIS.UI`, version footer `AEGIS v2.4`
- Tabs and header titles: `Aim` / `Aim Assist`, `Visuals` / `Visuals & ESP`, `Misc` / `Misc & Safety`, `Config` / `Config Presets`
- Profile label: `GAME PROFILE`; profiles: `CS:GO`, `Rust`, `Apex Legends`, `PUBG`, `GTA V / VI`
- Aim: `Enable Aimbot`, `Recoil Control (RCS)`, `Visibility Check`, `Aimbot FOV` (`8.5°`), `Smoothness` (`4.2`)
- Visuals: `2D Box ESP`, `Health & Armor Bar`, `Max Render Distance` (`250m`)
- Misc: `Auto Bunnyhop`, `Stream Proof` with description `Hide overlay from screen capture.`
- Config: `Load Config`, `Save Preset`, `Unload Menu`
- Status: `<PROFILE> · READY`, and live telemetry `<fps> FPS · <ms>ms · <PROFILE>`

The reference's `144 FPS · 18ms` is sample content, not a measured result. The demo computes real frame rate and frame time.

## 4. Approaches Considered

### 4.1 Scope

| Option | Trade-off | Decision |
|---|---|---|
| A. Reusable UI library + standalone demo app | Proves the UI works and can be embedded later; no game attachment or overlay host work. | Chosen by owner. |
| B. Full overlay starter (transparent topmost, click-through) | More ready for a game process, but adds Win32 window ex-styles, hit testing, DPI, capture protection questions, and much more test surface. | Rejected for v1. |
| C. UI library only | Smallest, but no honest way to verify visual parity or clicking. | Rejected. |

### 4.2 Widget implementation

| Option | Trade-off | Decision |
|---|---|---|
| A. Custom-drawn layer on ImGui primitives | Pixel-accurate controls, one visual language, full state control; requires writing and testing slider, select, and keybind behavior. Team has precedent in `pubg-external/src/render/phobia_ui.cpp`. | Chosen by owner. |
| B. Hybrid: stock behavior + custom draw | Less input code for sliders and popups, but stock popup shapes and mixed semantics still leak and are harder to match. | Rejected. |
| C. Restyle stock ImGui widgets | Fastest, but cannot reproduce switches, the rail, keycaps, or the telemetry pill, and reads as generic ImGui. | Rejected. |

## 5. Architecture

### 5.1 Stack and targets

- Windows x64, C++20, MSVC v143 (VS 2022 Build Tools), CMake 3.24 or newer.
- Dear ImGui v1.91.9b, Win32 and D3D11 backends, statically compiled through `FetchContent`.
- nlohmann/json v3.12.0 for presets; Catch2 v3.8.1 for tests.
- Runtime dependency: only Windows system DLLs (D3D11, DXGI, WIC, COM). No network at runtime.

CMake targets:

| Target | Type | Purpose |
|---|---|---|
| `imgui_backend` | static | ImGui core + Win32 + DX11 backends, same pin as `pubg-external`. |
| `aegis_imgui` | static | Library: theme, embedded fonts, icons, widgets, menu shell, config. Links only `imgui_backend`. |
| `aegis_demo` | WIN32 exe | Win32 + D3D11 preview host, input, telemetry, config actions, offscreen PNG snapshots. Links `aegis_imgui`, `d3d11`, `dxgi`, `windowscodecs`, `ole32`. |
| `aegis_tests` | console exe | Catch2 tests. Links `aegis_imgui`, `Catch2::Catch2WithMain`. No demo window touched. |

Repository layout:

```
CMakeLists.txt
cmake/Dependencies.cmake
assets/fonts/                    TTF files and OFL licenses
include/aegis/theme.hpp          tokens, metrics, InitOptions, Initialize
include/aegis/icons.hpp          Icon enum
include/aegis/widgets.hpp        public custom-drawn primitives
include/aegis/layout.hpp         Rect, LayoutMode, Layout, ComputeLayout
include/aegis/menu.hpp           MenuState, MenuFrame, RenderMenu, actions
include/aegis/config.hpp         JSON load/save and key-name helpers
src/theme.cpp                    font loading, style scope, contrast-safe drawing helpers
src/icons.cpp                    vector icon drawing
src/widgets.cpp                  custom controls
src/menu.cpp                     Aegis shell layout and tabs
src/config.cpp                   JSON and validation
src/fonts_data.cpp               generated embedded font bytes
demo/win32_window.*              window creation, input loop
demo/d3d11_renderer.*            device, swap chain, offscreen target
demo/snapshot.*                  WIC PNG encode of offscreen frame
demo/app.*                       frame loop, actions, telemetry, statuses
tests/                           config, key names, menu interaction tests
reference/stitch/                saved reference HTML and PNG
tools/visual_check.py            reference vs demo screenshot checks
DESIGN.md, README.md, THIRD_PARTY_NOTICES.md
anti-slop/                       delivery gate report
```

### 5.2 Public API sketch

Public headers include `<imgui.h>` and nothing from `imgui_internal.h`. Internal behavior calls stay in `.cpp` files.

```cpp
namespace aegis {

struct InitOptions { float uiScale = 1.0f; };        // supported range 1.0 to 2.0
bool Initialize(const InitOptions& options = {});   // after ImGui context, before first NewFrame

enum class Icon { Terminal, Aim, Visuals, Misc, Config, Close, ChevronDown };

enum class Tab { Aim = 0, Visuals, Misc, Config, Count };
enum class Profile { Csgo = 0, Rust, Apex, Pubg, Gta, Count };
enum class StatusTone { Neutral, Info, Success, Warning, Error };
constexpr int kProfileCount = static_cast<int>(Profile::Count);

struct ProfileSettings {
    bool aimbot = true;
    bool rcs = true;
    bool visibilityCheck = true;
    float fov = 8.5f;          // 1..30 step 0.5
    float smoothness = 4.2f;   // 1..15 step 0.2
    bool boxEsp = true;
    bool healthArmor = true;
    int maxDistance = 250;     // 50..500 step 50
    bool bunnyhop = true;
    bool streamProof = true;
    bool operator==(const ProfileSettings&) const = default;
};

struct MenuState {
    bool visible = true;
    Tab tab = Tab::Aim;
    Profile profile = Profile::Csgo;
    std::array<ProfileSettings, kProfileCount> profiles{};
    int menuToggleKey = 0x2D;  // VK_INSERT
    std::string statusText = "CS:GO · READY";
    StatusTone statusTone = StatusTone::Neutral;

    // Transient UI state; reset transients on unload or when the layout mode changes.
    bool profilePopupOpen = false;
    int profilePopupHighlight = 0;
    bool capturingKey = false;
    float panelScroll = 0.0f;  // logical px, clamped to [0, layout.maxScroll]
};

struct HostMetrics {
    float fps = 0.0f;         // valid when finite and > 0
    float frameTimeMs = 0.0f; // valid when finite and > 0
};

enum class ToggleRowStyle { Plain, Card };

struct MenuFrame {
    // ImGui coordinate units (pixels). Logical viewport is viewportSize / uiScale.
    ImVec2 viewportPos{0.0f, 0.0f};
    ImVec2 viewportSize{0.0f, 0.0f};
    bool centerInViewport = true;
    ImVec2 windowPos{0.0f, 0.0f};  // top-left when centerInViewport is false
    HostMetrics metrics;
    const char* brand = "AEGIS.UI";
    const char* version = "AEGIS v2.4";
};

struct Rect { float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f; };
enum class LayoutMode { Sidebar, StackedRow, StackedGrid };
struct Layout {
    LayoutMode mode = LayoutMode::Sidebar;
    Rect window, rail, header, panelArea, contentViewport, footer;
    Rect telemetry, hiddenHint;
    float logicalWidth = 0.0f, logicalHeight = 0.0f;
    float contentHeight = 0.0f;  // logical px
    float maxScroll = 0.0f;      // logical px
};
Layout ComputeLayout(const MenuFrame& frame, float contentHeight, float uiScale);

struct MenuActions {
    bool loadConfig = false;
    bool savePreset = false;
    bool unload = false;
    bool close = false;
    bool profileChanged = false;
    bool menuKeyCaptured = false;
    bool keyCaptureCancelled = false;
};

MenuActions RenderMenu(MenuState& state, const MenuFrame& frame);

void PushMenuStyle();
void PopMenuStyle();

namespace widgets {
bool TabButton(const char* label, Icon icon, bool selected, ImVec2 size);
bool ToggleRow(const char* label, const char* description, bool* value,
               ToggleRowStyle style = ToggleRowStyle::Plain, bool disabled = false);
bool SliderRow(const char* label, float* value, float min, float max, float step,
               const char* valueFormat, const char* suffix = "");
bool ActionButton(const char* label, ImVec2 size); // variants handled by menu shell
}
}
```

`RenderMenu` owns the shell and returns requested host actions. It does no file I/O, no window management, and no hotkey polling. That keeps the library usable inside any overlay host.

`Initialize` is idempotent per ImGui context: it loads the fonts from embedded bytes and records `uiScale`. Calling it again after a new context (as tests do) reloads handles. If a font fails, the default ImGui font is used and the menu still renders; tests assert the real fonts are present.

### 5.3 Responsive layout and sizing

`ComputeLayout` is the single source of truth for geometry. It is a pure function of `MenuFrame`, content height for the active tab, and `uiScale`. `RenderMenu` and tests both call it. It returns rectangles in ImGui coordinate units (pixels), rounded to whole pixels, plus the logical viewport size and scroll range.

Units:

- Layout constants, breakpoints, margins, fonts, and spacing are logical pixels.
- `uiScale` (1.0 to 2.0) multiplies every constant into ImGui coordinate units. `InitOptions.uiScale` is clamped to that range; values outside it are rejected by CLI parsing in the demo.
- `MenuFrame.viewportPos` and `viewportSize` are in ImGui coordinate units. Logical viewport is `viewportSize / uiScale`. Breakpoints are evaluated in logical width and logical height.
- When `centerInViewport` is false, the window uses `frame.windowPos` (already in ImGui units) as its top-left, clamped so it stays inside the viewport. Mode selection and size still follow the rules below.

Safe area:

- Logical inset: 24 px left, 24 px right, 24 px top, 96 px bottom. The bottom inset reserves the telemetry band (34 px pill + 24 px bottom margin + generous breathing room), matching the reference's `pb-24`.
- `safeW = logicalW - 48`, `safeH = logicalH - 120`.
- Supported minimum logical viewport: 360x560. The demo enforces this minimum on its client area. The library still computes a clamped layout for smaller viewports, but does not guarantee rail content fits below the minimum.

Mode table (logical width `W`, safe height `safeH`):

| Logical width | Mode | Window width | Window max height | Rail |
|---|---|---|---|---|
| `W >= 768` | `Sidebar` | 672 | 357 | 192 wide on the left, top to bottom |
| `478 <= W < 768` | `StackedRow` | `min(672, W - 48)` | 533 | Full-width on top, height 176, 4 tabs in one row |
| `360 <= W < 478` | `StackedGrid` | `min(672, W - 48)` | 571 | Full-width on top, height 214, 2x2 tab grid |

The minimum logical height of 560 gives a 440 px safe height. In `StackedGrid` that leaves a 136 px panel area and an 88 px content viewport after 24 px padding, so at least one full control row is visible at a time. This is why the minimum is 360x560, not 360x480.

Placement and sizing:

- Window height `Hw = min(maxHeight, safeH)`. If `safeH >= maxHeight`, the window is vertically centered in the safe area: `y = 24 + (safeH - Hw) / 2`. Otherwise `y = 24`, so the window never enters the telemetry band.
- Sidebar x: centered in the safe area, `x = 24 + (safeW - 672) / 2`. Stacked x: `x = 24` when the window is fluid (`W < 720`), otherwise centered in the safe area.
- Width is fluid only in stacked modes: `W - 48` down to a minimum of 312 at the 360 px viewport minimum. The 672 cap applies above 720 px.
- The 768 px sidebar breakpoint and the 24 px margins come from the reference. `StackedRow` geometry at 640x900 reproduces the measured reference: window 592x533 at 24, 147.5; rail 590x176; header 590x57; panel area 590x267; footer 590x31; telemetry at 24, 842. Rounding to whole pixels gives y 148 in the template.
- The 478 px grid threshold keeps every tab at least 96 logical px wide. Tab slot width in stacked mode is `(windowW - 2 - 32 - 12) / 4`; at 478 px it is 96. Below that, tabs use two columns with 4 px gaps and 4 px row gap. At the 360 px minimum, each tab is 137 px wide.
- Heights are fixed per mode, not per tab, so tabs never move controls under the pointer. At 1280x1024 this gives the reference Aim geometry exactly. Shorter tabs leave calm empty panel space above the footer.

Rail geometry:

- Sidebar: rail occupies the left 192 px of the window interior, full height, with a 1 px right border. Brand row, vertical tab list, flexible spacer, profile block at the bottom. Geometry follows the measured table in 3.2.
- Stacked: rail spans the full inner width at the top, with a 1 px bottom border. Inside: 16 px padding; brand row; 16 px gap; tab grid (4 columns x 1 row at height 176, or 2 columns x 2 rows at height 214); 16 px gap; divider with 12 px top padding; `GAME PROFILE` label; 4 px gap; full-width select. Tabs in a row share the width equally (1 fr each) with 4 px gaps; icon and label stay left aligned inside each tab.
- In stacked mode the profile select spans the rail inner width minus the 8 px label inset, becomes wider than 159 px, and the popup list matches the select width.

Panel area and scrolling:

- Panel area is the region between header and footer inside the window, minus 1 px borders. It has 24 px logical padding. `contentViewport` is the padded inner rect. The 24 px padding remains visible on all sides; content clips at `contentViewport`.
- Content height for each tab is the stacked height of the cards or button rows inside the padded content viewport, measured from the top of the first card to the bottom of the last, excluding the 24 px panel-area padding. Reference heights: Aim 219, Visuals 134, Misc 104, Config 76 when the buttons wrap to two rows (34 px rows, 8 px gap). Config buttons wrap when their total width exceeds the available content width. `maxScroll = max(0, contentHeight - contentViewport.height)` in logical px.
- If `maxScroll > 0`, panel content is translated up by `panelScroll` and clipped to `contentViewport`. The header and footer stay fixed.
- Wheel over the panel area scrolls by 48 logical px per notch. PageUp and PageDown scroll by 80% of the visible content height when focus is inside the panel. A focused control that falls outside `contentViewport` is scrolled into view on the next frame (minimal adjustment, never overshooting).
- `panelScroll` is clamped to `[0, maxScroll]` every frame, and reset to 0 when the active tab or the layout mode changes. The demo resets it on unload as well.
- When `maxScroll > 0`, a scrollbar thumb is drawn in the right side of the panel area: 4 px wide, radius 2, fill `#303539`, at least 24 px tall, with proportional height and position. An invisible 8 px wide hit strip is draggable to set the scroll position; dragging the thumb does not require hover on the panel content. No scrollbar is drawn when `maxScroll == 0`.
- At supported sizes, v1 needs scrolling only in stacked modes when logical height is below 653 (StackedRow) or 691 (StackedGrid). For example, 640x600 is StackedRow with 53 px of Aim scroll; 360x560 is StackedGrid with a 440 px tall window and 131 px of Aim scroll.

Window and input behavior:

- The window is not draggable in v1. Dragging is host-owned. No title bar, no resize grip, and no ImGui scrollbars; panel scrolling is custom so it can respect the telemetry safe area.
- The Aegis window is drawn as an ImGui window with no title bar, no background, no decoration, no saved settings, no scroll, and no nav focus highlight; the library paints the full shell on its draw list. It uses a stable single window name and lets the host control stacking.
- Rendering order inside the window: window body, rail, header, panel area (clipped, scrolled), footer, popup if open. Telemetry pill or hidden hint is drawn after the window using the foreground draw list so it sits above other content. The telemetry pill is positioned at viewport bottom-left with 24 logical px margins; on very narrow viewports it stays inside the viewport and its text is clipped only if the pill would exceed the viewport width.
- Hit testing uses real rectangles for every control. ImGui's `ItemAdd` and `ButtonBehavior` handle hover, held, pressed, double-click filtering, and keyboard activation. Disabled controls use `BeginDisabled` / `EndDisabled` and render at 45% opacity, accept no input, and show `ImGuiMouseCursor_NotAllowed` on hover.
- Every focusable control draws a 1 px accent outline offset 2 px outside its bounds when `ImGui::IsItemFocused()` is true and navigation is active. Hover sets `ImGuiMouseCursor_Hand`. When content is clipped, focus rings and items are clipped to `contentViewport`.
- Custom widgets compute positions from the layout rects and metrics tokens; text is measured with `ImFont::CalcTextSizeA` for alignment, wrapping, and clipping. Long values are clipped to their slot. Tab labels, header title, footer status, select text, and keycap capture label must never overflow the window at 360x560.
- DPI: the library never queries the OS. The host computes `uiScale` and passes it to `Initialize`. All fonts are loaded at `size * uiScale`, so text stays crisp. A live monitor DPI change requires restarting with a new scale in v1.
- The demo is per-monitor DPI aware. In interactive mode `uiScale` defaults to `clamp(GetDpiForWindow(hwnd) / 96.0, 1.0, 2.0)`, and `--ui-scale` overrides it. Snapshot mode defaults to 1.0. Setting `--size 1920x1536 --ui-scale 1.5 --screenshot <png>` must produce the same logical layout as `--size 1280x1024 --ui-scale 1.0`, scaled 1.5x.

### 5.4 Widgets and states

| Widget | Normal | Hover | Active / focus | Notes |
|---|---|---|---|---|
| TabButton | transparent fill, `#BDC8D1` text and icon | fill `#252B2E`, text `#DEE3E8` | selected: fill `#8ED5FF`, text and icon `#00354A`; press darkens toward `#A4CCE6` | 34 px high, radius 6, icon 18, gap 8, pad x 12. Sidebar: fixed 159 px width. Stacked: equal-width grid cells (4 columns in `StackedRow`, 2 in `StackedGrid`). Click activates; Enter/Space activate when focused. Arrow keys move focus to the previous/next tab. |
| ToggleRow | Label left, switch right. `Plain`: 28 px high, pad 4/8, transparent. `Card`: fill `#1B2024`, 1 px border, radius 6, pad 8/12, 38 px single line or 54 px with a 12 px description line; width fills the available row (430 px in the shell). | `Plain`: row fill `#252B2E`. `Card`: border `#5A6670` and fill `#20262A`; hand cursor. | on: track `#8ED5FF`, thumb `#00354A` at x + 16; off: track `#303539`, 1 px border `#414B52`, thumb `#BDC8D1` at x + 3 | Whole row clickable, including the description. 100 ms interpolation on thumb and track. Space/Enter toggle. Disabled dims to 45% and ignores input. |
| SliderRow | label and right-aligned value `#38BDF8`; track 6 px `#303539`; filled portion `#8ED5FF`; flat 12 px `#8ED5FF` thumb with a 2 px `#171C20` outer ring so it separates from the filled track | thumb grows to 14 px; hand cursor | drag sets value from pointer x, clamped and snapped to step; filled track follows | Keyboard Left/Right or Down/Up change by one step; Home/End jump to min/max. No inline text edit in v1. Value format: one decimal for FOV and Smoothness, integer for distance; suffix appended. |
| ActionButton | primary `#8ED5FF` / `#00354A`; secondary `#252B2E` / `#DEE3E8` + 1 px border; destructive `#93000A` / `#FFDAD6` | primary `#A4CCE6`; secondary `#303539`; destructive lightened 10% | pressed darkens 8% | 34 px high for all variants, pad x 16, 1 px border (transparent on primary and destructive, outlineVariant on secondary), radius 6, label 13/600. |
| IconButton (close) | 32x32, `#252B2E`, 1 px border, icon 18 `#BDC8D1` | icon `#DEE3E8`, fill `#303539` | pressed fill `#252B2E` | Calls close action. Hover tooltip reads "Hide overlay". |
| KeycapButton | 39x24 minimum, pad x 8, radius 6, `#252B2E`, border, Space Mono Bold 12, text `#BDC8D1`; shows current menu key short name (`INS`) | text `#DEE3E8`, fill `#303539` | capturing: accent border, text `PRESS KEY` with width expanded to fit | Click enters capture. The next supported key sets `menuToggleKey`, ends capture, returns `menuKeyCaptured`. Binding the key to its current value just ends capture and returns `menuKeyCaptured`; it must not count as a cancel. Escape cancels and returns `keyCaptureCancelled`. Modifier-only keys and mouse buttons are ignored. While `capturingKey` is true the demo suppresses the menu-toggle poll entirely, so the current menu key cannot hide the menu during capture. |
| Profile select | 26 px high, `#252B2E`, 1 px border, radius 6, text `#8ED5FF`, chevron 14 px right; width 159 in Sidebar and full rail inner width minus 8 in Stacked | border `#5A6670` | open: accent border | Opens a custom popup list directly below the select, same width as the select, bg `#252B2E`, 1 px border, radius 6, items 28 px high with 6 px inner inset, hover/selected `#303539`, current item text accent. Up/Down move highlight, Enter selects, Escape or outside click closes. ImGui keeps the popup inside the viewport. Selecting sets active profile, closes popup, resets status to `<PROFILE> · READY` Neutral, returns `profileChanged`. |
| Telemetry pill | 34 px high, radius 17, fill `#1B2024` at 90% alpha, 1 px border, 8 px dot, 12 px gap, pad 12/8, Space Mono Regular 12 | not interactive | valid when both metrics are finite and greater than zero: green dot (`#22C55E`) and text `<fps> FPS · <ms>ms · <PROFILE>`. Invalid: warning dot (`#F59E0B`) and text `-- FPS · --ms · <PROFILE>`. | Library has no clock or staleness flag; the host owns freshness and passes zero or non-finite values when data is not live. Backdrop blur from the HTML is approximated with 90% opacity because ImGui cannot blur the swap chain behind it without a custom shader. |
| Hidden hint | same pill geometry, muted dot `#87929A`, text `MENU HIDDEN · <KEY> TO REOPEN` | not interactive | none | Drawn by RenderMenu when `state.visible` is false. Hosts that want a fully invisible overlay simply skip RenderMenu. |

Tab panel content:

- Aim: one card with three plain toggle rows, a 1 px divider, and two slider rows.
- Visuals: one card with two plain toggle rows and one slider row.
- Misc: two separate cards, gap 12 px. First card is a single toggle row (`Auto Bunnyhop`). Second card is a toggle row with a 12 px description line (`Stream Proof`).
- Config: a horizontal button row with 8 px gaps; buttons wrap to the next row when the next button plus gap would exceed the content width. At 360 px logical width, Load Config and Save Preset share row one and Unload Menu sits on row two.

Status text and tones:

- Neutral `#BDC8D1`, Info `#8ED5FF`, Success `#22C55E`, Warning `#F59E0B`, Error `#FFB4AB`.
- Footer text is Space Mono Bold 12. Left `AEGIS v2.4` in outline; right status is clipped to the available width.

### 5.5 State, key names, and presets

Profile display names and JSON keys:

| Profile | Display | JSON key |
|---|---|---|
| Csgo | CS:GO | `csgo` |
| Rust | Rust | `rust` |
| Apex | Apex Legends | `apex` |
| Pubg | PUBG | `pubg` |
| Gta | GTA V / VI | `gta` |

Every profile starts from the reference defaults above. Profiles are independent copies; changing one does not change another.

Key names:

- `VK_INSERT` shows `INS`. Also supported: `DEL`, `HOME`, `END`, `PGUP`, `PGDN`, `PAUSE`, `SCRLK`, `F1` to `F24`, letters `A` to `Z`, digits `0` to `9`, and numpad digits. Any other key is ignored during capture.
- Capture accepts the next supported key press excluding modifier keys. Escape always cancels capture and is not bindable. Windows key and Alt are not bindable. Tab, Space, Enter, Backspace, and Escape are not bindable to avoid menu conflicts. (Space, Enter, and Tab are still used to operate controls.)
- Key-name helpers are pure functions and unit tested.

Preset JSON schema (`config/aegis-demo.json` by default, overridable with `--config-dir`):

```json
{
  "version": 1,
  "activeProfile": "csgo",
  "menuToggleKey": 45,
  "profiles": {
    "csgo": {
      "aimbot": true, "rcs": true, "visibilityCheck": true,
      "fov": 8.5, "smoothness": 4.2,
      "boxEsp": true, "healthArmor": true, "maxDistance": 250,
      "bunnyhop": true, "streamProof": true
    },
    "rust": { "...": "same shape" },
    "apex": { "...": "same shape" },
    "pubg": { "...": "same shape" },
    "gta": { "...": "same shape" }
  }
}
```

Load rules:

- Read and validate into temporary values first. On any error, return `{ok=false, error}` and leave the current state untouched.
- Missing file: error "Preset file not found". The demo maps it to status `NO SAVED PRESET`, Warning.
- Invalid JSON, wrong version, unknown active profile, unsupported menu key, missing profile object, wrong field type, or an out-of-range numeric value (outside the documented min/max): return a descriptive error. The demo maps it to `INVALID PRESET FILE`, Error.
- Numeric values inside the valid range but off the step grid are snapped to the nearest step (ties snap up). Booleans must be JSON booleans. Out-of-range values are rejected, never clamped.
- On success, copy all five profiles, active profile, and menu key into state. Do not change `visible`, active tab, popups, capture state, or status from the library side; the host sets status to `PRESET LOADED`, Success.
- Save writes all five profiles, active profile, and menu key; creates the parent directory if needed; writes pretty JSON with a trailing newline. On success the demo sets `PRESET SAVED`, Success; on failure it sets `SAVE FAILED`, Error and shows the error detail in stderr.

Transient state resets:

- Unload action: demo hides the menu, cancels capture, closes the popup, and resets popup highlight. Active tab and settings are kept. On the next reopen, the demo sets status to `<PROFILE> · READY` Neutral.
- Close (X): hide only; no other state changes. On reopen, the prior status is kept.
- Menu key press while hidden: show the menu, reset highlight, keep the active tab. If the key is held, only the initial press counts. Reopening always uses the current `menuToggleKey`.

### 5.6 Demo host and snapshot mode

- Win32 top-level window with a standard frame, title `Aegis ImGui Template`, default client 1280x1024 physical px, resizable. Minimum client size is `ceil(360 * uiScale)` by `ceil(560 * uiScale)` physical px. Per-monitor DPI awareness v2 is set at startup; interactive `uiScale` defaults to `clamp(GetDpiForWindow / 96.0, 1.0, 2.0)`. D3D11 device and swap chain with vertical sync on; WARP software device fallback if hardware creation fails.
- On `WM_SIZE`, resize the swap chain buffers (skipping zero-size minimize), update the ImGui display size, and continue. The library recomputes layout every frame from the new viewport size; no font rebuild and no restart are needed for a viewport resize. `--size WxH` sets the initial client size (WxH physical px). `--ui-scale <1.0..2.0>` overrides the DPI-derived scale; an out-of-range value is a CLI error.
- The demo paints a preview backdrop behind the overlay: fill `#0F1418` and a 1 px dot mat `#3E484F` at 20% alpha every 24 logical px (24 * uiScale physical px), offset by 12 logical px. The dot mat is demo staging only, to match the Stitch presentation canvas and separate the window from its background. The library never draws it.
- Demo frame: pump Win32 messages, compute smoothed FPS and frame time over a 0.5 s window from real frame timestamps, update the menu-toggle poll, call `RenderMenu`, then handle returned actions. `MenuFrame.viewportSize` is the current client size in physical pixels.
- Menu-toggle poll state machine: keep `hotkeyArmed`. When `state.capturingKey` is true, skip polling entirely. When capture ends (captured or cancelled), set `hotkeyArmed=false` and only set it true on a later frame where `GetAsyncKeyState(menuToggleKey)` is not pressed. A toggle fires only when `hotkeyArmed` is true and the key is pressed, then sets `hotkeyArmed=false` so a held key toggles once. If capture captured the same key that was already held, the menu cannot hide or reopen until that physical press is released and pressed again.
- Hidden state: the demo still calls `RenderMenu` with `visible=false` so the hint pill shows. Since the menu key is polled with `GetAsyncKeyState`, it works while the demo process runs and the key edge is detected; it is not a system-wide hotkey. This is documented as a demo behavior, not a library guarantee.
- Status messages produced by the demo: `PRESET SAVED`, `PRESET LOADED`, `NO SAVED PRESET`, `INVALID PRESET FILE`, `SAVE FAILED`, plus profile-ready text after selection. Errors also print one diagnostic line to stderr.
- Unload resets transient UI and hides the menu. On the next reopen, the demo sets status to `<PROFILE> · READY` Neutral. The hidden hint pill text is `MENU HIDDEN · <KEY> TO REOPEN`.
- CLI:
  - `--config-dir <path>`: directory for `aegis-demo.json`; default `config` under the current working directory. Interactive mode only.
  - `--tab <aim|visuals|misc|config>`: initial active tab; default `aim`.
  - `--size <WxH>`: initial client size in interactive mode; snapshot image size in screenshot mode. Default `1280x1024`. Minimum is `ceil(360 * uiScale)` by `ceil(560 * uiScale)` physical px. Invalid values are CLI errors.
  - `--ui-scale <scale>`: 1.0 to 2.0. Default is DPI-derived in interactive mode and 1.0 in snapshot mode.
  - `--screenshot <png>`: render a frame of size `WxH` offscreen with the same ImGui context, fonts, frame state, and render path, write a PNG through WIC, then exit 0. No swap chain or visible window is required. Snapshot mode uses the active tab from `--tab`, profile CS:GO, defaults from a fresh state (it does not read user config), and settles animations by running enough frames at the chosen size and scale. Telemetry uses the same `HostMetrics` path as the interactive demo, filled from real high-resolution frame timestamps of the snapshot render loop; it is not hardcoded. Because offscreen frames have no vsync, the values reflect that loop and may show a high frame rate. If the offscreen device cannot be created on hardware, use WARP; if encoding fails, exit non-zero with a diagnostic.
  - `--help`: print usage and exit 0.
- Snapshot mode avoids touching the user's real preset file. It creates no config directory.
- Snapshot commands used for QA: `1280x1024` scale 1.0 (reference parity), `640x900` scale 1.0 (stacked reference layout), `640x600` scale 1.0 (stacked with panel scroll), `360x560` scale 1.0 (minimum, StackedGrid with scroll), `440x640` scale 1.0 (StackedGrid), and `1920x1536` scale 1.5 (scale parity with 1280x1024).

### 5.7 Library and demo boundaries

- `aegis_imgui` never calls `GetAsyncKeyState`, `CreateWindow`, D3D, WIC, or filesystem operations inside `RenderMenu`. Filesystem I/O lives only in `config.cpp` functions called explicitly by the host.
- `aegis_demo` owns the Win32 window, D3D11, timing, config path, and status text.
- The demo must run from any working directory; font data is embedded and config paths are explicit.

## 6. Testing and Verification

### 6.1 Automated tests

Unit tests (Catch2, no window):

- Default state matches the reference values and five profiles are independent.
- Every profile name and JSON key mapping; status ready text helper if exposed.
- Key-name and capture support rules; bindable and rejected keys.
- Config save and load roundtrip in a temp directory; directory creation; pretty output.
- Missing file, malformed JSON, wrong version, wrong type, out-of-range values, unsupported key, unknown active profile; state unchanged on failure; in-range off-step values snap to the nearest step, ties up; out-of-range values are rejected rather than clamped.
- Telemetry formatting for valid metrics and for invalid metrics (zero, negative, NaN, infinity), including the warning dot state.
- No em dash in any user-facing string constant; copy labels match the reference list.

Headless layout tests (pure `ComputeLayout`, no ImGui frame needed):

- Mode table: 1280x1024 gives Sidebar with window 304, 298, 672x357 within 1 px of the reference half-pixel value; 1920x1080 gives Sidebar with window 624, 326, 672x357; 768x700 gives Sidebar at x 48; 900x480 gives Sidebar at y about 26; 640x900 gives StackedRow with window 24, 148, 592x533; 640x600 gives StackedRow with height clamped to 480 and `maxScroll > 0`; 478x700 gives StackedRow; 477x700 gives StackedGrid with max height 571; 440x640 gives StackedGrid with window 392 wide; 360x560 gives StackedGrid with window 312 wide and scroll on Aim.
- Stacked reflow: at 640x900, rail is full-width and 176 high, tabs are four equal cells of 136.5 px, select spans 558 px, header/panel/footer geometry matches the measured stacked reference within 1 px after rounding.
- Telemetry and hint rects sit at bottom-left with 24 logical px margins and never intersect the window when the window is centered or height-clamped.
- Scale parity: 1920x1536 at scale 1.5 produces the same logical mode and logical geometry as 1280x1024 at scale 1.0, with all ImGui-unit rects multiplied by 1.5 and rounded.
- Determinism: calling ComputeLayout twice with the same inputs returns identical rects; changing scale within the supported range never produces negative widths or heights at the minimum viewport.
- At 360x560 (StackedGrid, window 312x440 at y 24), `contentViewport` is 88 px high: Aim has `maxScroll` 131, Visuals 46, Misc 16, and Config 0 (wrapped content 76 fits). At 640x600 (StackedRow, window 592x480), Aim has `maxScroll` 53.

Headless ImGui interaction tests (dedicated ImGui context, default 1280x1024, dummy font atlas built with `io.Fonts->Build()`, renderer backend flag not required, simulated mouse and key events, 4+ frames per action; selected tests repeated at 640x900, 640x600, and 360x560):

- Click each of the four tabs at 1280x1024; active tab and header title change; window rect stays 672x357. Click the horizontal tabs at 640x900 and the 2x2 tabs at 440x640; each switches tab correctly.
- At 640x600 StackedRow, wheel over the panel changes `panelScroll` clamped to `[0, maxScroll]`; scrolling shows the lower content, clipping at `contentViewport`; switching tab resets scroll to 0; a PageDown key with focus in the panel advances scroll; dragging the scrollbar thumb changes scroll.
- At 360x560 StackedGrid, Config buttons wrap so Load Config and Save Preset are on the first row and Unload Menu on the second; each button still returns its action when clicked; no control rect exceeds the window rect.
- Tab labels and footer status are clipped inside their slots at 360x560; no item reports a rect outside the window or the content viewport.
- Click a toggle row on Aim and one on Misc; value flips; clicking the row label area also flips; disabled toggle ignores click.
- Drag the FOV slider to the track midpoint; value snaps to step and changes on mouse release; keyboard Right/Up changes it by one step when focused.
- Open the profile popup, select Rust; active profile changes, status becomes `RUST · READY`, settings view switches to Rust's independent copy; Escape closes without change.
- ToggleRow renders both Plain and Card styles; Card height is 38 without description and 54 with description; click anywhere on the card or description toggles.
- Enter key capture, press F1; menu key becomes F1 and badge shows `F1`; re-enter capture and press Escape; key unchanged and capture ends; re-enter capture and press the current key; capture ends with `menuKeyCaptured` and the key stays the same.
- The demo hotkey poll state machine is covered by a small pure helper (armed/held/capturing transitions) or manual verification if kept inside the demo app: no toggle while capturing, no retrigger while the new key stays held, one toggle after release and press.
- Config tab buttons set their respective actions; close and unload set their actions.
- Hidden state draws no menu window and returns no actions; after `visible=true` the menu returns.
- Keyboard focus ring presence can be asserted via focus state, and disabled state via no value change.

Screenshots (not pixel-golden exact, but checked):

- `aegis_demo --screenshot <path> --tab <tab>` for all four tabs at 1280x1024.
- Responsive snapshots: `--size 640x900` (Aim, stacked parity), `--size 640x600` (Aim at scroll 0 with a visible scrollbar and bottom content clipped at the viewport edge), `--size 440x640 --tab misc` (2x2 tabs), `--size 360x560 --tab config` (minimum viewport, wrapped buttons), `--size 360x560 --tab aim` (scrollable panel), and `--size 1920x1536 --ui-scale 1.5` (scale parity).
- `tools/visual_check.py` checks 1280x1024 against `obsidian-ice-cyan-1280x1024.png` and 640x900 against `obsidian-ice-cyan-640x900.png`: image size, window bounding box (for 1280x1024: 672x357 at x 304, y 297.5 within 1 px; for 640x900: 592x533 at x 24, y 147.5 within 1 px), presence of the expected palette colors in the expected regions, rail geometry (left 192 wide or top 176 high), header height 57, footer position, and no content outside the expected bounds. It also checks the generated responsive PNGs for window bounds inside the safe area and separation from the telemetry pill. Exact text glyph antialiasing differs from Chromium, so the tool reports sampled regions, not a raw pixel diff score.
- Human review of each final screenshot for clipping, spacing, focus, legibility, and fidelity, including narrow and short layouts.

### 6.2 Build and run verification

- Configure and build Debug and Release with VS 2022 x64.
- Run `ctest --test-dir build -C Debug --output-on-failure` and Release.
- Run the interactive demo for a short manual click-through (or scripted input if interactive desktop is unavailable) and record which controls were exercised.
- Resize the interactive demo through 1280x1024, 640x900, 640x600, 440x640, and 360x560 and back; verify live reflow, swap chain resize, scrollbar appearance, and no crash.
- Snapshot mode runs on the same machine without a visible window and exits 0 for every QA size and scale.

### 6.3 Antislop During checks

`DESIGN.md` is written before UI code and contains: Design Read, dials, palette with contrast evidence, type roles, spacing and radius tokens, motion, icon reasons, component states, copy rules, and one-line reasons for the main visual decisions.

Adaptation of web rules to this native desktop overlay, recorded so the Delivery Gate can be honest:

- R-02 applies fully to all text the agent writes, including UI copy, README, comments, and Jira text.
- R-03 (responsive layout) applies to viewports, not phones: this is a Win32 desktop overlay, so 44 px touch targets are not applicable. The layout is verified at 360x560, 440x640, 640x600, 640x900, 768x700, 900x480, 1280x1024, 1920x1080, and 1920x1536 at scale 1.5. No horizontal overflow, no text escaping its slot, the window stays inside the safe area, and panel content scrolls when height is constrained. The demo's live resize is also checked.
- R-17 applies fully: telemetry is measured, no invented counts or percentages.
- R-18, R-28, R-40 web-only items: not applicable (no testimonials, FAQ, or HTML media). Stated as N/A with reason in the gate report.
- R-24/R-26 apply fully: no dead tabs, buttons, or placebo actions.
- R-25 applies fully: ratios measured above; text uses these token pairs only.
- R-32/R-39 adapt to ImGui: every control is keyboard reachable in layout order, activation keys work, hover/active/disabled/focus states are visible, pointer cursor changes, and labels are drawn from semantic string tables. ImGui has no DOM roles or alt text, so those specific web items are N/A.
- R-21: fixed dark theme with recorded product reason.
- R-07: dot mat exists only in demo staging with recorded purpose; none in the library.
- R-10/R-12/R-13: no blur except the 90% telemetry fill (no shader), no shadows, no glows beyond the single focus outline.
- R-19: only 100 ms state feedback; no loops.

The final `anti-slop/delivery-001-2026-12-29.md` holds the full Delivery Gate report with evidence (commands, test counts, screenshot paths, checked controls).

## 7. Documentation and Handoff

- `README.md`: what it is, preview screenshots (1280x1024 and 640x900), quick start, build commands, run and CLI flags, controls, config location, responsive behavior and breakpoints, DPI scale usage, how to embed `aegis_imgui` in an overlay host (loop example), how to add a tab or field, how to rebrand, tests, limits.
- `DESIGN.md`: the visual direction for this variant, tokens, component specs, states, do and do not rules, and reasons. It is the file later UI work reads before touching Aegis styling.
- `THIRD_PARTY_NOTICES.md` plus license files for ImGui, nlohmann/json, Catch2, and the three OFL font families.
- Jira KAN-24: update description with the approved design summary and plan status; at the end add evidence (build, test count, screenshots, delivery gate) and move it to Done if the workflow allows.

## 8. Risks and Limits

- Font rasterization in ImGui will not be glyph-for-glyph identical to Chromium; sizes, spacing, weights, and colors are matched, and the visual check accepts normal antialiasing differences.
- Space Mono has only 400 and 700; label weight is an intentional approximation documented in `DESIGN.md`.
- The telemetry pill does not blur the backdrop; it uses 90% fill. A host that wants real blur must implement it in its renderer.
- `uiScale` is set at Initialize and cannot change live in v1. Viewport resizing is live and reflows every frame; moving the window to a monitor with a different DPI requires a restart with the new scale.
- Responsive support starts at a 360x560 logical viewport. Below that, the library clamps as best it can but rail content may not fit; the demo refuses client sizes below the minimum.
- In very short stacked viewports the panel scrolls inside the window, so only part of a tab is visible at once. This is intentional and covered by the scroll controls.
- The demo keybind works through `GetAsyncKeyState` only while the demo process is running and the key edge is detected; it is not a system-wide registered hotkey. A real overlay host should register its own hotkey and pass key changes through `menuToggleKey`.
- First CMake configure needs network access for FetchContent. After configure, builds and runtime are offline.
- The template is a concrete Aegis screen with reusable primitives, not a generic schema-driven form generator. Extending tabs or controls is a code change in the consuming project.
- Mouse-only assumptions: no gamepad navigation in v1. Keyboard navigation covers all controls.

## 9. Left to the Builder

- Exact font download and byte-array generation commands (static TTFs via Google Fonts CSS with a legacy user agent, then generated C++ arrays).
- Internal helper structure for animated values, draw-list text tracking, and widget IDs.
- Exact line-by-line layout constants inside the measured geometry (for example divider y positions inside the Aim card) and the internal rect helpers that place each control from the `ComputeLayout` result.
- Per-tab content height functions for each layout mode and the exact focus auto-scroll algorithm.
- D3D11 device, swap chain, resize handling, offscreen RTV, staging texture, and WIC encoder implementation details.
- How the demo injects synthetic mouse/key states for tests versus real Win32 input.
- Visual check script heuristics and tolerance.
