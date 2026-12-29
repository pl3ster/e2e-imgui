#pragma once

#include "ui_test_helpers.hpp"

#include "aegis/config.hpp"
#include "aegis/menu.hpp"
#include "menu_internal.hpp"

#include <array>

namespace menu_test {

using aegis::MenuActions;

inline aegis::MenuFrame Frame(int width, int height, aegis::HostMetrics metrics = aegis::HostMetrics{60.0f, 16.7f}) {
    aegis::MenuFrame frame;
    frame.viewportPos = ImVec2(0.0f, 0.0f);
    frame.viewportSize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    frame.metrics = metrics;
    return frame;
}

inline MenuActions RunFrame(UiHarness& harness, aegis::MenuState& state, const aegis::MenuFrame& frame) {
    MenuActions actions;
    harness.frame([&](ImDrawList*) { actions = aegis::RenderMenu(state, frame); });
    return actions;
}

struct MenuClick {
    MenuActions hover;
    MenuActions press;
    MenuActions release;
    MenuActions after;
};

inline MenuClick ClickMenu(UiHarness& harness, ImVec2 point, aegis::MenuState& state, const aegis::MenuFrame& frame) {
    MenuClick result;
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { aegis::RenderMenu(state, frame); });
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { result.hover = aegis::RenderMenu(state, frame); });
    harness.mouseTo(point);
    harness.mouseButton(true);
    harness.frame([&](ImDrawList*) { result.press = aegis::RenderMenu(state, frame); });
    harness.mouseTo(point);
    harness.mouseButton(false);
    harness.frame([&](ImDrawList*) { result.release = aegis::RenderMenu(state, frame); });
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { result.after = aegis::RenderMenu(state, frame); });
    return result;
}

inline MenuActions PressMenuKey(UiHarness& harness, ImGuiKey key, aegis::MenuState& state,
                                const aegis::MenuFrame& frame) {
    MenuActions pressed;
    harness.key(key, true);
    harness.frame([&](ImDrawList*) { pressed = aegis::RenderMenu(state, frame); });
    harness.key(key, false);
    harness.frame([&](ImDrawList*) { aegis::RenderMenu(state, frame); });
    return pressed;
}

inline aegis::Layout LayoutFor(const aegis::MenuFrame& frame, aegis::Tab tab,
                               std::array<float, aegis::detail::kConfigButtonCount>* widths = nullptr) {
    return aegis::detail::ComputeMenuLayout(frame, tab, aegis::UiScale(), widths);
}

inline aegis::detail::PanelGeometry PanelFor(const aegis::MenuFrame& frame, aegis::Tab tab,
                                             float panelScroll = 0.0f) {
    std::array<float, aegis::detail::kConfigButtonCount> widths{};
    const aegis::Layout layout = aegis::detail::ComputeMenuLayout(frame, tab, aegis::UiScale(), &widths);
    return aegis::detail::BuildPanelGeometry(tab, layout, panelScroll, widths);
}

inline ImVec2 SliderPoint(const aegis::Rect& row, float fraction) {
    const float s = aegis::UiScale();
    const float start = row.x + 14.0f * s;
    const float end = row.x + row.w - 14.0f * s;
    return ImVec2(start + (end - start) * fraction, row.y + 29.0f * s);
}

inline bool IsEmpty(const MenuActions& actions) {
    return !actions.loadConfig && !actions.savePreset && !actions.unload && !actions.close && !actions.profileChanged &&
           !actions.menuKeyCaptured && !actions.keyCaptureCancelled;
}

} // namespace menu_test
