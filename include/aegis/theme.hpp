#pragma once

#include <imgui.h>

namespace aegis {

namespace color {

inline constexpr ImU32 kCanvas = IM_COL32(0x0F, 0x14, 0x18, 0xFF);
inline constexpr ImU32 kSurfaceLowest = IM_COL32(0x0A, 0x0F, 0x12, 0xFF);
inline constexpr ImU32 kSurfaceLow = IM_COL32(0x17, 0x1C, 0x20, 0xFF);
inline constexpr ImU32 kSurface = IM_COL32(0x1B, 0x20, 0x24, 0xFF);
inline constexpr ImU32 kSurfaceHigh = IM_COL32(0x25, 0x2B, 0x2E, 0xFF);
inline constexpr ImU32 kSurfaceHighest = IM_COL32(0x30, 0x35, 0x39, 0xFF);
inline constexpr ImU32 kOutline = IM_COL32(0x87, 0x92, 0x9A, 0xFF);
inline constexpr ImU32 kOutlineVariant = IM_COL32(0x3E, 0x48, 0x4F, 0xFF);
inline constexpr ImU32 kBorderHover = IM_COL32(0x5A, 0x66, 0x70, 0xFF);
inline constexpr ImU32 kTrackBorder = IM_COL32(0x41, 0x4B, 0x52, 0xFF);
inline constexpr ImU32 kText = IM_COL32(0xDE, 0xE3, 0xE8, 0xFF);
inline constexpr ImU32 kTextVariant = IM_COL32(0xBD, 0xC8, 0xD1, 0xFF);
inline constexpr ImU32 kAccent = IM_COL32(0x8E, 0xD5, 0xFF, 0xFF);
inline constexpr ImU32 kAccentHover = IM_COL32(0xA4, 0xCC, 0xE6, 0xFF);
inline constexpr ImU32 kOnAccent = IM_COL32(0x00, 0x35, 0x4A, 0xFF);
inline constexpr ImU32 kAccentContainer = IM_COL32(0x38, 0xBD, 0xF8, 0xFF);
inline constexpr ImU32 kError = IM_COL32(0xFF, 0xB4, 0xAB, 0xFF);
inline constexpr ImU32 kErrorContainer = IM_COL32(0x93, 0x00, 0x0A, 0xFF);
inline constexpr ImU32 kOnErrorContainer = IM_COL32(0xFF, 0xDA, 0xD6, 0xFF);
inline constexpr ImU32 kSuccess = IM_COL32(0x22, 0xC5, 0x5E, 0xFF);
inline constexpr ImU32 kWarning = IM_COL32(0xF5, 0x9E, 0x0B, 0xFF);

} // namespace color

struct InitOptions {
    float uiScale = 1.0f;
};

struct Fonts {
    ImFont* title = nullptr;
    ImFont* body = nullptr;
    ImFont* bodySmall = nullptr;
    ImFont* label = nullptr;
    ImFont* mono = nullptr;
    ImFont* monoStrong = nullptr;
};

// Call once per ImGui context after creating it and before the first NewFrame.
bool Initialize(const InitOptions& options = {});

float UiScale();
const Fonts& GetFonts();

// Pixel sizes the fonts are rasterized at. These account for each face's ascent/descent
// ratio so glyphs match the CSS pixel sizes of the design (for example 13 px body text).
float TitleFontPx();
float BodyFontPx();
float BodySmallFontPx();
float LabelFontPx();
float MonoFontPx();
float MonoStrongFontPx();

// Scoped ImGui style for Aegis popups and tooltips. Always pair Push with Pop.
void PushMenuStyle();
void PopMenuStyle();

} // namespace aegis
