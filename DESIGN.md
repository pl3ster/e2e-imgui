# Aegis Design Direction

Date: 2026-12-29
Source variant: Stitch `ImGui Mod Menu Overlay`, variant Aegis / Obsidian & Ice Cyan (`node_1987667105775270238`).
Reference files: `reference/stitch/obsidian-ice-cyan.html`, `reference/stitch/obsidian-ice-cyan-1280x1024.png`, `reference/stitch/obsidian-ice-cyan-640x900.png`.
Full design: `docs/superpowers/specs/2026-12-29-aegis-imgui-template-design.md`.

This is the direction file for all Aegis UI work. Read it before changing the theme, layout, or components.

## Design Read

> Reading this as: a tactical PC game overlay template for mod-menu users, in a restrained obsidian and ice cyan technical language, dial ENERGY 2 / RHYTHM 1 / MOTION 1.

- **ENERGY 2:** confident but calm. One bright active tab and a few cyan controls carry the screen.
- **RHYTHM 1:** predictable rail and single control column across tabs, modes, and states.
- **MOTION 1:** 100 ms ease-out color and thumb feedback only. No loops, bouncing, floating, or entrance animation.

Identity motif: the dark navigation rail with a full-width ice cyan active capsule, paired with monospaced keycaps, values, and telemetry. Swapping labels for another product should still leave this rail, palette, geometry, and mono voice recognizable.

## Color

Palette limit: dark neutral surfaces plus one accent, with success, warning, and error reserved for status.

| Token | Hex | Purpose | Contrast evidence |
|---|---|---|---|
| canvas | `#0F1418` | demo backdrop and clear color | n/a |
| surfaceLowest | `#0A0F12` | rail, footer | text `#DEE3E8` 14.92:1 |
| surfaceLow | `#171C20` | menu window | text 13.29:1 |
| surface | `#1B2024` | cards, telemetry pill | text 12.72:1, variant ink 9.66:1 |
| surfaceHigh | `#252B2E` | keycap, close, select, secondary button, hover fill | text 11.11:1 |
| surfaceHighest | `#303539` | slider track, secondary hover | text 9.60:1 |
| outlineVariant | `#3E484F` | all 1 px borders and dividers | non-text |
| outline | `#87929A` | eyebrow labels, footer brand | 6.06:1 on surfaceLowest |
| text | `#DEE3E8` | primary labels and titles | 12.72:1 on surface |
| textVariant | `#BDC8D1` | inactive tabs, descriptions, keycap text, footer status | 9.66:1 on surface, 8.44:1 on surfaceHigh |
| accent | `#8ED5FF` | active tab fill, on switch, slider fill and thumb, primary button, brand icon | 10.25:1 on surface |
| accentHover | `#A4CCE6` | primary button hover | 7.68:1 with onAccent |
| onAccent | `#00354A` | ink and switch thumb over accent | 8.15:1 on accent |
| accentContainer | `#38BDF8` | slider value text | 7.67:1 on surface |
| error | `#FFB4AB` | error status text | 11.35:1 on surfaceLowest |
| errorContainer | `#93000A` | destructive button fill | with onErrorContainer 7.24:1 |
| onErrorContainer | `#FFDAD6` | destructive button text | 7.24:1 on errorContainer |
| success | `#22C55E` | live telemetry dot, success status text | 8.13:1 on canvas |
| warning | `#F59E0B` | warning dot and warning status text | 8.97:1 on surfaceLowest |

Rules:

- Accent marks one active thing per area: selected tab, on switches, slider value and fill, primary action, and keyboard focus ring. It is never decoration.
- Destructive red appears only on Unload Menu and error status text.
- Success green marks live telemetry and success status text. It never marks tab icons or decorative dots.
- No gradients. No glow except one focus ring on the focused item. Depth is tonal fill plus a 1 px border, never shadow.
- Dark is fixed because this overlay sits over arbitrary bright game frames. A light theme would lose contrast against the scene and is not part of Aegis.

## Typography

| Role | Family | Size / weight | Why |
|---|---|---|---|
| Brand and section title | Space Grotesk SemiBold | 15 px, 600, line 20 | Compact geometric grotesque that stays legible at small overlay sizes |
| Control label | Instrument Sans Medium | 13 px, 500, line 18 | Neutral, compact body face with clear lowercase shapes |
| Tab and button label | Instrument Sans SemiBold | 13 px, 600, line 16 | Same family as body but heavier for controls |
| Description | Instrument Sans Regular | 12 px, 400, line 16 | Secondary line without competing with the control label |
| Mono values, select, telemetry | Space Mono Regular | 12 px, line 16 | Equal-width digits and keycap rhythm |
| Keycap, eyebrow, footer | Space Mono Bold | 12 px, line 14, 0.4 px tracking | Matches the reference's uppercase technical micro-labels |

Fonts are embedded from official OFL sources: Space Grotesk 600, Instrument Sans 400/500/600, Space Mono 400/700. Space Mono only ships 400 and 700, so Bold substitutes for the reference's 600 and Regular for 500. Glyph coverage is Latin-1 (0x20 to 0xFF), which includes `·` and `°`. No other text characters are needed; never use an em dash.

## Spacing, Radius, Border

Logical px, multiplied by `uiScale` at runtime.

- Spacing scale: 4, 8, 12, 16, 24, 32. Rail padding 16. Panel padding 24. Card padding 12. Plain toggle row padding 8 x 4. Card toggle row padding 12 x 8. Control gaps 8, except tab row gap 4 and Misc card gap 12.
- Radius: window 8; controls, cards, tabs, buttons, popup 6; switches and telemetry pill fully rounded (height / 2). No radius on text rows, sliders, or dividers.
- Border: 1 logical px `outlineVariant` on window, rail divider, header divider, footer divider, cards, keycap, close, select, secondary button, popup, telemetry pill. Hover borders use `#5A6670`. Focus ring uses 1 px accent offset 2 px outside the control.

## Elevation and Surface

- Window: fill surfaceLow, 1 px border, radius 8.
- Rail and footer: surfaceLowest, separated from the right side by a 1 px border, not a shadow.
- Cards and telemetry pill: surface. Telemetry is 90% alpha because there is no blur shader; this is a legibility decision, not glass decoration.
- Controls: surfaceHigh normal, surfaceHighest hover.
- Nothing floats. No element casts a shadow.

## Motion

- 100 ms ease-out interpolation on hover, press, switch state, and tab state, driven by an exponential smoothing helper with a 100 ms class response.
- Slider thumb follows the pointer directly while dragging; hover grows the thumb from 12 to 14 logical px.
- No looping animation, no pulsing status dots, no animated background, no page transitions.

## Icons

All icons are custom vector strokes drawn at 1.5 logical px with `ImDrawList`. No icon font and no third-party icon set.

| Icon | Meaning | Relevance |
|---|---|---|
| terminal prompt | Aegis brand mark | Reference brand glyph; technical overlay voice |
| crosshair circle with ticks | Aim | Aiming controls |
| eye | Visuals | ESP and visual controls |
| sliders with knobs | Misc | General tuning controls |
| floppy disk | Config | Preset load and save |
| X | Close | Hide overlay |
| chevron down | Profile select | Open preset list |

## Responsive Layout

All geometry comes from `aegis::ComputeLayout` in logical px, rounded to whole ImGui pixels.

| Logical viewport width | Mode | Window | Rail | Height |
|---|---|---|---|---|
| >= 768 | Sidebar | 672 wide, centered in safe area | 192 wide on left | 357 max |
| 478 to 767 | StackedRow | `min(672, W - 48)` wide | full width top, 176 high, four tabs in a row | 533 max |
| 360 to 477 | StackedGrid | `min(672, W - 48)` wide | full width top, 214 high, tabs in 2x2 grid | 571 max |

- Safe area: 24 px inset left, right, top; 96 px bottom reserve for telemetry. Minimum supported logical viewport is 360x560.
- Width is fluid in stacked modes. When safe height is below the mode max height, the window is top-aligned and the panel scrolls inside a clipped content viewport. Header and footer stay fixed.
- Heights stay fixed per mode so tabs never move targets under the pointer.
- Telemetry pill and hidden hint sit at bottom-left with 24 px margins.
- `uiScale` 1.0 to 2.0 is chosen at Initialize. Fonts are loaded at scaled pixel sizes. Live viewport resize reflows immediately; a monitor DPI change needs a restart.

## Components and States

| Component | Normal | Hover | Active / selected | Disabled |
|---|---|---|---|---|
| Tab | transparent, textVariant text and icon | surfaceHigh fill, text text | accent fill, onAccent text and icon; focus ring | 45% opacity, no input |
| ToggleRow Plain | 28 px row, transparent | surfaceHigh row fill | on: accent track, onAccent thumb at x+16; off: surfaceHighest track, border `#414B52`, textVariant thumb at x+3 | 45% opacity, no input |
| ToggleRow Card | surface fill, border, 38 px or 54 px with description | borderHover, fill `#20262A` | same switch states | 45% opacity, no input |
| SliderRow | label body, value mono accent, 6 px surfaceHighest track with no fill, 12 px accent thumb with 2 px surfaceLow ring | thumb 14 px | drag or keyboard change, focus ring on row | n/a in v1 |
| ActionButton | Primary accent/onAccent; Secondary surfaceHigh/text + border; Destructive errorContainer/onErrorContainer | Primary accentHover; Secondary surfaceHighest; Destructive 10% lighter | pressed darkens 8% | 45% opacity, no input |
| IconButton | 32x32 surfaceHigh, border, textVariant icon | surfaceHighest fill, text icon | pressed surfaceHigh | 45% opacity |
| KeycapButton | min 39x24, surfaceHigh, border, monoStrong textVariant | surfaceHighest, text text | capturing: accent border, label `PRESS KEY` | 45% opacity |
| ProfileSelect | 26 px, surfaceHigh, border, accent mono text, chevron | borderHover | open: accent border; popup items 28 px, hover surfaceHighest, current item accent | 45% opacity |
| Telemetry pill | 34 px pill, surface at 90%, border, 8 px dot, mono text | not interactive | valid metrics: green dot and measured values; invalid: warning dot and `-- FPS · --ms` | n/a |
| Hidden hint | same pill shape, outline dot, `MENU HIDDEN · <KEY> TO REOPEN` | not interactive | n/a | n/a |

Focus behaviour: every interactive control is reachable with Tab in layout order, Space/Enter activate buttons, toggles, and key capture; arrow keys operate tabs, popup highlight, and sliders; Home/End jump sliders to their bounds; focus shows an accent ring. Hover changes the pointer to a hand cursor. Disabled controls never change state.

## Copy

- Use the reference labels exactly: `AEGIS.UI`, `AEGIS v2.4`, `Game Profile`, `GAME PROFILE`, `Aim`, `Visuals`, `Misc`, `Config`, `Aim Assist`, `Visuals & ESP`, `Misc & Safety`, `Config Presets`, `Enable Aimbot`, `Recoil Control (RCS)`, `Visibility Check`, `Aimbot FOV`, `Smoothness`, `2D Box ESP`, `Health & Armor Bar`, `Max Render Distance`, `Auto Bunnyhop`, `Stream Proof`, `Hide overlay from screen capture.`, `Load Config`, `Save Preset`, `Unload Menu`.
- Profiles: `CS:GO`, `Rust`, `Apex Legends`, `PUBG`, `GTA V / VI`.
- Status lines: `<PROFILE> · READY`, `PRESET SAVED`, `PRESET LOADED`, `NO SAVED PRESET`, `INVALID PRESET FILE`, `SAVE FAILED`, `MENU HIDDEN · <KEY> TO REOPEN`, `<fps> FPS · <ms>ms · <PROFILE>`, `-- FPS · --ms · <PROFILE>`.
- Tone: direct, technical, zero filler. No marketing adjectives, no placeholder numbers, no fabricated telemetry.
- Never use an em dash in UI, comments, docs, or commits. Use commas, periods, colons, or parentheses.

## Decisions and Reasons

- Why ice cyan on obsidian? The owner selected this variant; cyan reads as a focused cool signal against dark game frames without the generic purple-blue gradient.
- Why a left rail? It keeps categories in one stable place and separates navigation from the single control column, so switching tabs never moves the tabs.
- Why monospaced values and keycaps? Numeric changes must not jitter, and key labels read as physical keys.
- Why custom vector icons? The reference uses a handful of functional glyphs; six strokes are lighter than an icon font and stay crisp at 18 to 20 px.
- Why no shadows or glow? The overlay already sits on a busy scene; tonal layers and one focus accent keep hierarchy without adding visual noise.
- Why 34 px buttons? The reference's secondary button is 34 px including border; aligning all variants to 34 keeps a button row on one baseline.
- Why 38 and 54 px cards? Single-line card content plus 8 px vertical padding and border gives 38; adding a 16 px description line gives 54. The widths fill the available rail column.
- Why fixed height per responsive mode? Tabs should not shift the window under the pointer; unused space on shorter tabs is calm whitespace.
- Why a dot mat only in the demo? It reproduces the Stitch presentation canvas and separates the floating window from the backdrop; it is staging, never part of the overlay library.
- Why 90% telemetry fill? It keeps the pill legible over arbitrary content without requiring a backdrop blur shader.
- Why responsive at 360x560 minimum? Below that, the stacked rail plus a visible control row no longer fit meaningfully.
- Why no light theme toggle? Overlay legibility over arbitrary scenes requires the fixed dark ground; this is a deliberate product constraint, not a missing feature.
