#pragma once

#include <array>
#include <imgui.h>

namespace aegis {

enum class Tab { Aim = 0, Visuals, Misc, Config, Count };
inline constexpr int kTabCount = 4;

enum class Profile { Csgo = 0, Rust, Apex, Pubg, Gta, Count };
inline constexpr int kProfileCount = 5;

struct HostMetrics {
    float fps = 0.0f;         // valid when finite and > 0
    float frameTimeMs = 0.0f; // valid when finite and > 0
};

struct MenuFrame {
    // ImGui coordinate units (pixels). Logical viewport is viewportSize / uiScale.
    ImVec2 viewportPos{0.0f, 0.0f};
    ImVec2 viewportSize{0.0f, 0.0f};
    bool centerInViewport = true;
    ImVec2 windowPos{0.0f, 0.0f}; // top-left in ImGui units when centerInViewport is false
    HostMetrics metrics;
    const char* brand = "AEGIS.UI";
    const char* version = "AEGIS v2.4";
};

struct Rect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
};

inline ImVec2 Center(const Rect& rect) { return ImVec2(rect.x + rect.w * 0.5f, rect.y + rect.h * 0.5f); }

inline bool Contains(const Rect& rect, ImVec2 point) {
    return point.x >= rect.x && point.y >= rect.y && point.x < rect.x + rect.w && point.y < rect.y + rect.h;
}

enum class LayoutMode { Sidebar, StackedRow, StackedGrid };

struct Layout {
    LayoutMode mode = LayoutMode::Sidebar;
    Rect window;
    Rect rail;
    Rect brand; // terminal icon rect; brand text starts at brand.x + brand.w + 8 * scale
    std::array<Rect, kTabCount> tabs{};
    Rect profileLabel;
    Rect profileSelect;
    Rect header;
    Rect headerTitle;
    Rect keycap;
    Rect closeButton;
    Rect panelArea;
    Rect contentViewport;
    Rect footer;
    Rect telemetry; // anchor; w == 0 means content-sized
    Rect hiddenHint;
    float logicalWidth = 0.0f;
    float logicalHeight = 0.0f;
    float contentHeight = 0.0f;
    float maxScroll = 0.0f;
};

float TabContentHeight(Tab tab, float contentWidthLogical);
Layout ComputeLayout(const MenuFrame& frame, float contentHeight, float uiScale);

} // namespace aegis
