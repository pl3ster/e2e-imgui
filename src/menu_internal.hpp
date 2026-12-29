#pragma once

#include "aegis/icons.hpp"
#include "aegis/menu.hpp"

#include <array>
#include <string>

namespace aegis::detail {

inline constexpr int kConfigButtonCount = 3;

struct PanelGeometry {
    std::array<Rect, 2> cards{};
    int cardCount = 0;
    std::array<Rect, 3> toggles{};
    int toggleCount = 0;
    Rect divider{};
    bool hasDivider = false;
    std::array<Rect, 2> sliders{};
    int sliderCount = 0;
    std::array<Rect, kConfigButtonCount> buttons{};
    int buttonCount = 0;
    float contentHeight = 0.0f; // ImGui units for the active tab content
};

struct ScrollbarGeometry {
    bool visible = false;
    Rect track{};
    Rect thumb{};
    Rect hit{};
};

struct ChromeText {
    std::string brand;
    std::string version;
    std::string status;
};

const char* TabLabel(Tab tab);
const char* TabTitle(Tab tab);
Icon TabIcon(Tab tab);
ImU32 StatusToneColor(StatusTone tone);

std::array<float, kConfigButtonCount> MeasureConfigButtonWidths();
float ConfigContentHeightPx(const std::array<float, kConfigButtonCount>& widths, float contentWidthPx, float scale);
Layout ComputeMenuLayout(const MenuFrame& frame, Tab tab, float scale,
                         std::array<float, kConfigButtonCount>* outConfigWidths = nullptr);
PanelGeometry BuildPanelGeometry(Tab tab, const Layout& layout, float panelScrollLogical,
                                 const std::array<float, kConfigButtonCount>& configWidths);
ScrollbarGeometry ComputeScrollbarGeometry(const Layout& layout, float panelScrollLogical, float scale);
Rect KeycapRect(const Layout& layout, bool capturing);

std::string TelemetryText(const HostMetrics& metrics, const char* profileName);
std::string HintText(int menuToggleKey);
std::string HeaderTitleText(Tab tab, float maxWidth);
ChromeText FitChromeText(const MenuFrame& frame, const MenuState& state, const Layout& layout);

} // namespace aegis::detail
