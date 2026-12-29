#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "menu_test_support.hpp"

#include "aegis/config.hpp"
#include "aegis/menu.hpp"
#include "aegis/theme.hpp"
#include "aegis/widgets.hpp"
#include "draw.hpp"

#include <array>
#include <cmath>
#include <limits>
#include <string>

namespace {

using Catch::Approx;
using menu_test::ClickMenu;
using menu_test::Frame;
using menu_test::IsEmpty;
using menu_test::LayoutFor;
using menu_test::PanelFor;
using menu_test::PressMenuKey;
using menu_test::RunFrame;
using menu_test::SliderPoint;

void CheckWindowInsideLayout(const aegis::Layout& layout, float x, float y, float w, float h) {
    CHECK(layout.window.x == Approx(x));
    CHECK(layout.window.y == Approx(y));
    CHECK(layout.window.w == Approx(w));
    CHECK(layout.window.h == Approx(h));
}

void CheckRectHorizontallyInside(const aegis::Rect& rect, const aegis::Rect& window, const char* what) {
    INFO(what);
    CHECK(rect.x >= window.x - 0.01f);
    CHECK(rect.x + rect.w <= window.x + window.w + 0.01f);
    CHECK(rect.w >= 0.0f);
    CHECK(rect.h > 0.0f);
}

void CheckHorizontallyWithinWindow(const aegis::Rect& rect, const aegis::Rect& window) {
    CHECK(rect.x >= window.x - 0.01f);
    CHECK(rect.x + rect.w <= window.x + window.w + 0.01f);
}

void RunLongStringCase(int width, int height) {
    UiHarness harness(1.0f, width, height);
    aegis::MenuState state;
    const std::string brand(200, 'B');
    const std::string version(200, 'V');
    const std::string status(200, 'X');
    state.statusText = status;
    aegis::MenuFrame frame = Frame(width, height);
    frame.brand = brand.c_str();
    frame.version = version.c_str();

    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);
    const aegis::detail::ChromeText chrome = aegis::detail::FitChromeText(frame, state, layout);
    const float s = aegis::UiScale();
    const aegis::Fonts& fonts = aegis::GetFonts();

    CHECK(chrome.brand.size() < brand.size());
    CHECK(chrome.version.size() < version.size());
    CHECK(chrome.status.size() < status.size());
    CHECK(chrome.brand.substr(chrome.brand.size() - 3) == "...");
    CHECK(chrome.version.substr(chrome.version.size() - 3) == "...");
    CHECK(chrome.status.substr(chrome.status.size() - 3) == "...");
    CHECK(chrome.brand.find("\xE2\x80\x94") == std::string::npos);
    CHECK(chrome.version.find("\xE2\x80\x94") == std::string::npos);
    CHECK(chrome.status.find("\xE2\x80\x94") == std::string::npos);

    const float border = std::max(1.0f, std::round(s));
    const float railRight = layout.mode == aegis::LayoutMode::Sidebar
                                ? layout.rail.x + layout.rail.w - border - 16.0f * s
                                : layout.rail.x + layout.rail.w - 16.0f * s;
    const float brandSlot = railRight - (layout.brand.x + layout.brand.w + 8.0f * s);
    CHECK(aegis::detail::TextWidth(fonts.title, aegis::TitleFontPx(), chrome.brand.c_str()) <= brandSlot + 0.01f);

    const float footerContent = layout.footer.w - 48.0f * s;
    const float versionSlot = std::min(90.0f * s, footerContent * 0.45f);
    CHECK(aegis::detail::TextWidth(fonts.monoStrong, aegis::MonoStrongFontPx(), chrome.version.c_str()) <=
          versionSlot + 0.01f);
    const float statusSlot =
        footerContent -
        aegis::detail::TextWidth(fonts.monoStrong, aegis::MonoStrongFontPx(), chrome.version.c_str()) - 12.0f * s;
    CHECK(aegis::detail::TextWidth(fonts.monoStrong, aegis::MonoStrongFontPx(), chrome.status.c_str()) <=
          statusSlot + 0.01f);

    const aegis::MenuActions actions = RunFrame(harness, state, frame);
    CHECK(IsEmpty(actions));
    // Second frame uses the same long strings after fonts and layout are warm.
    const aegis::MenuActions second = RunFrame(harness, state, frame);
    CHECK(IsEmpty(second));
}

} // namespace

TEST_CASE("RenderMenu draws the reference shell on the first frame") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);

    aegis::MenuActions actions;
    harness.frame([&](ImDrawList*) { actions = aegis::RenderMenu(state, frame); });
    CHECK(IsEmpty(actions));
    const ImDrawData* drawData = ImGui::GetDrawData();
    REQUIRE(drawData != nullptr);
    CHECK(drawData->TotalVtxCount > 0);

    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);
    CHECK(layout.mode == aegis::LayoutMode::Sidebar);
    CheckWindowInsideLayout(layout, 304, 298, 672, 357);
    CHECK(layout.rail.w == Approx(192));
    CHECK(layout.header.h == Approx(57));

    CHECK(std::string(aegis::detail::TabLabel(aegis::Tab::Aim)) == "Aim");
    CHECK(std::string(aegis::detail::TabLabel(aegis::Tab::Visuals)) == "Visuals");
    CHECK(std::string(aegis::detail::TabLabel(aegis::Tab::Misc)) == "Misc");
    CHECK(std::string(aegis::detail::TabLabel(aegis::Tab::Config)) == "Config");
    CHECK(aegis::detail::HeaderTitleText(aegis::Tab::Aim, 400.0f) == "Aim Assist");
    CHECK(aegis::detail::HeaderTitleText(aegis::Tab::Visuals, 400.0f) == "Visuals & ESP");
    CHECK(aegis::detail::HeaderTitleText(aegis::Tab::Misc, 400.0f) == "Misc & Safety");
    CHECK(aegis::detail::HeaderTitleText(aegis::Tab::Config, 400.0f) == "Config Presets");

    CHECK(aegis::detail::TelemetryText({60.0f, 16.7f}, "CS:GO") == "60 FPS · 17ms · CS:GO");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(aegis::detail::TelemetryText({0.0f, 0.0f}, "CS:GO") == "-- FPS · --ms · CS:GO");
    CHECK(aegis::detail::TelemetryText({nan, 1.0f}, "CS:GO") == "-- FPS · --ms · CS:GO");
    CHECK(aegis::detail::TelemetryText({60.0f, -1.0f}, "CS:GO") == "-- FPS · --ms · CS:GO");
    CHECK(aegis::detail::TelemetryText({60.0f, nan}, "CS:GO") == "-- FPS · --ms · CS:GO");
    CHECK(aegis::detail::HintText(0x2D) == "MENU HIDDEN · INS TO REOPEN");
    CHECK(aegis::detail::HintText(0x70) == "MENU HIDDEN · F1 TO REOPEN");
}

TEST_CASE("Clicking tabs at reference coordinates updates the shell and resets scroll") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);

    const auto clickTab = [&](ImVec2 point, aegis::Tab expected, const char* title) {
        const menu_test::MenuClick click = ClickMenu(harness, point, state, frame);
        CHECK(state.tab == expected);
        CHECK(IsEmpty(click.hover));
        CHECK(IsEmpty(click.press));
        CHECK(IsEmpty(click.release));
        CHECK(IsEmpty(click.after));
        CHECK(state.panelScroll == 0.0f);
        CHECK(aegis::detail::HeaderTitleText(state.tab, 400.0f) == title);
        const aegis::Layout layout = LayoutFor(frame, state.tab);
        CheckWindowInsideLayout(layout, 304, 298, 672, 357);
    };

    clickTab(ImVec2(400.5f, 405.5f), aegis::Tab::Visuals, "Visuals & ESP");
    state.panelScroll = 17.0f;
    clickTab(ImVec2(400.5f, 443.5f), aegis::Tab::Misc, "Misc & Safety");
    clickTab(ImVec2(400.5f, 481.5f), aegis::Tab::Config, "Config Presets");
    clickTab(ImVec2(400.5f, 367.5f), aegis::Tab::Aim, "Aim Assist");
}

TEST_CASE("Toggles on Aim, Visuals, and Misc flip profile settings") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);

    ClickMenu(harness, ImVec2(700.0f, 406.5f), state, frame);
    CHECK_FALSE(state.profiles[0].aimbot);
    ClickMenu(harness, ImVec2(700.0f, 406.5f), state, frame);
    CHECK(state.profiles[0].aimbot);
    ClickMenu(harness, ImVec2(590.0f, 406.5f), state, frame);
    CHECK_FALSE(state.profiles[0].aimbot);
    CHECK(state.profiles[0].rcs);
    CHECK(state.profiles[0].visibilityCheck);

    const aegis::Layout layoutAim = LayoutFor(frame, aegis::Tab::Aim);
    ClickMenu(harness, aegis::Center(layoutAim.tabs[1]), state, frame);
    CHECK(state.tab == aegis::Tab::Visuals);
    const aegis::detail::PanelGeometry visuals = PanelFor(frame, aegis::Tab::Visuals);
    REQUIRE(visuals.toggleCount == 2);
    ClickMenu(harness, aegis::Center(visuals.toggles[0]), state, frame);
    CHECK_FALSE(state.profiles[0].boxEsp);
    CHECK(state.profiles[0].healthArmor);

    ClickMenu(harness, aegis::Center(layoutAim.tabs[2]), state, frame);
    CHECK(state.tab == aegis::Tab::Misc);
    const aegis::detail::PanelGeometry misc = PanelFor(frame, aegis::Tab::Misc);
    REQUIRE(misc.cardCount == 2);
    ClickMenu(harness, aegis::Center(misc.cards[1]), state, frame);
    CHECK_FALSE(state.profiles[0].streamProof);
    CHECK(state.profiles[0].bunnyhop);
}

TEST_CASE("FOV slider drags, snaps, and responds to keyboard focus") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    const aegis::detail::PanelGeometry geometry = PanelFor(frame, aegis::Tab::Aim);
    REQUIRE(geometry.sliderCount == 2);
    const aegis::Rect fovRow = geometry.sliders[0];

    const ImVec2 start = SliderPoint(fovRow, (8.5f - 1.0f) / 29.0f);
    harness.mouseTo(start);
    RunFrame(harness, state, frame);
    harness.mouseTo(start);
    RunFrame(harness, state, frame);
    harness.mouseButton(true);
    RunFrame(harness, state, frame);
    CHECK(state.profiles[0].fov == Approx(8.5f));

    harness.mouseTo(SliderPoint(fovRow, 0.5f));
    RunFrame(harness, state, frame);
    CHECK(state.profiles[0].fov == Approx(15.5f));

    harness.mouseButton(false);
    RunFrame(harness, state, frame);
    CHECK(state.profiles[0].fov == Approx(15.5f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));

    PressMenuKey(harness, ImGuiKey_RightArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(16.0f));
    PressMenuKey(harness, ImGuiKey_Home, state, frame);
    CHECK(state.profiles[0].fov == Approx(1.0f));
    PressMenuKey(harness, ImGuiKey_End, state, frame);
    CHECK(state.profiles[0].fov == Approx(30.0f));

    // Keyboard changes stay on the 0.5 grid and never touch the other profile slots.
    CHECK(state.profiles[1] == aegis::ProfileSettings{});
}

TEST_CASE("Focused FOV slider keeps focus across repeated Up and Down steps") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    const aegis::detail::PanelGeometry geometry = PanelFor(frame, aegis::Tab::Aim);
    REQUIRE(geometry.sliderCount == 2);
    const aegis::Rect fovRow = geometry.sliders[0];

    // Click the track midpoint: FOV becomes 15.5 and the FOV slider keeps focus.
    ClickMenu(harness, SliderPoint(fovRow, 0.5f), state, frame);
    CHECK(state.profiles[0].fov == Approx(15.5f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));

    // Three Down presses must step FOV three times and never move focus to Smoothness or the rail.
    PressMenuKey(harness, ImGuiKey_DownArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(15.0f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));
    PressMenuKey(harness, ImGuiKey_DownArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(14.5f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));
    PressMenuKey(harness, ImGuiKey_DownArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(14.0f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));

    PressMenuKey(harness, ImGuiKey_UpArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(14.5f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));
    PressMenuKey(harness, ImGuiKey_UpArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(15.0f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));

    // Left and Right also keep focus on the slider.
    PressMenuKey(harness, ImGuiKey_LeftArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(14.5f));
    PressMenuKey(harness, ImGuiKey_RightArrow, state, frame);
    CHECK(state.profiles[0].fov == Approx(15.0f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));
    CHECK(state.profiles[0].visibilityCheck);
}

TEST_CASE("Profile dropdown selects Rust independently and Escape cancels") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    state.profiles[0].fov = 12.5f; // CS:GO edit that must survive a profile switch.
    const aegis::MenuFrame frame = Frame(1280, 1024);
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);

    const menu_test::MenuClick open = ClickMenu(harness, aegis::Center(layout.profileSelect), state, frame);
    CHECK(state.profilePopupOpen);
    CHECK(IsEmpty(open.after));

    const aegis::Rect rustItem = aegis::widgets::ProfilePopupItemRect(layout.profileSelect, 1);
    const menu_test::MenuClick pick = ClickMenu(harness, aegis::Center(rustItem), state, frame);
    CHECK(state.profile == aegis::Profile::Rust);
    CHECK(state.statusText == "RUST · READY");
    CHECK(state.statusTone == aegis::StatusTone::Neutral);
    CHECK_FALSE(state.profilePopupOpen);
    CHECK(state.profilePopupHighlight == 1);
    CHECK(pick.hover.profileChanged == false);
    CHECK(pick.press.profileChanged == false);
    CHECK(pick.release.profileChanged == true);
    CHECK(pick.after.profileChanged == false);
    CHECK(pick.release.menuKeyCaptured == false);
    CHECK(pick.release.keyCaptureCancelled == false);
    CHECK(state.profiles[0].fov == Approx(12.5f));
    CHECK(state.profiles[1] == aegis::ProfileSettings{});
    for (int i = 2; i < aegis::kProfileCount; ++i) {
        CHECK(state.profiles[static_cast<std::size_t>(i)] == aegis::ProfileSettings{});
    }

    const menu_test::MenuClick reopen = ClickMenu(harness, aegis::Center(layout.profileSelect), state, frame);
    CHECK(state.profilePopupOpen);
    CHECK(IsEmpty(reopen.after));
    const aegis::MenuActions escape = PressMenuKey(harness, ImGuiKey_Escape, state, frame);
    CHECK_FALSE(state.profilePopupOpen);
    CHECK(state.profile == aegis::Profile::Rust);
    CHECK(state.statusText == "RUST · READY");
    CHECK(IsEmpty(escape));
}

TEST_CASE("Key capture rebinds, cancels, and clears when the overlay closes or unloads") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    const aegis::Layout layoutAim = LayoutFor(frame, aegis::Tab::Aim);
    const ImVec2 keycapCenter = aegis::Center(layoutAim.keycap);

    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    aegis::MenuActions captured = PressMenuKey(harness, ImGuiKey_F1, state, frame);
    CHECK(captured.menuKeyCaptured);
    CHECK_FALSE(captured.keyCaptureCancelled);
    CHECK(state.menuToggleKey == 0x70);
    CHECK_FALSE(state.capturingKey);

    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    aegis::MenuActions cancelled = PressMenuKey(harness, ImGuiKey_Escape, state, frame);
    CHECK_FALSE(cancelled.menuKeyCaptured);
    CHECK(cancelled.keyCaptureCancelled);
    CHECK(state.menuToggleKey == 0x70);
    CHECK_FALSE(state.capturingKey);

    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    aegis::MenuActions same = PressMenuKey(harness, ImGuiKey_Insert, state, frame);
    CHECK(same.menuKeyCaptured);
    CHECK_FALSE(same.keyCaptureCancelled);
    CHECK(state.menuToggleKey == 0x2D);
    CHECK_FALSE(state.capturingKey);

    // Modifier keys are ignored while capturing.
    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    const aegis::MenuActions modifier = PressMenuKey(harness, ImGuiKey_LeftShift, state, frame);
    CHECK(IsEmpty(modifier));
    CHECK(state.capturingKey);
    CHECK(state.menuToggleKey == 0x2D);

    // Clicking the expanded keycap while capturing cancels without changing the key.
    const aegis::Rect capturingKeycap = aegis::detail::KeycapRect(layoutAim, true);
    CHECK(capturingKeycap.x < layoutAim.keycap.x);
    CHECK(capturingKeycap.w > layoutAim.keycap.w);
    const menu_test::MenuClick keycapClick = ClickMenu(harness, aegis::Center(capturingKeycap), state, frame);
    CHECK(keycapClick.release.keyCaptureCancelled);
    CHECK_FALSE(keycapClick.release.menuKeyCaptured);
    CHECK_FALSE(state.capturingKey);
    CHECK(state.menuToggleKey == 0x2D);

    // Close button during capture.
    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    const menu_test::MenuClick closeClick = ClickMenu(harness, aegis::Center(layoutAim.closeButton), state, frame);
    CHECK(closeClick.release.close);
    CHECK(closeClick.release.keyCaptureCancelled);
    CHECK_FALSE(closeClick.release.menuKeyCaptured);
    CHECK_FALSE(state.capturingKey);
    CHECK_FALSE(closeClick.hover.close);
    CHECK_FALSE(closeClick.press.close);
    CHECK_FALSE(closeClick.after.close);

    // Unload button during capture, with Config tab visible.
    state.tab = aegis::Tab::Config;
    RunFrame(harness, state, frame);
    ClickMenu(harness, keycapCenter, state, frame);
    CHECK(state.capturingKey);
    std::array<float, aegis::detail::kConfigButtonCount> widths{};
    const aegis::Layout layoutConfig = LayoutFor(frame, aegis::Tab::Config, &widths);
    const aegis::detail::PanelGeometry config = aegis::detail::BuildPanelGeometry(
        aegis::Tab::Config, layoutConfig, 0.0f, widths);
    REQUIRE(config.buttonCount == 3);
    const menu_test::MenuClick unloadClick = ClickMenu(harness, aegis::Center(config.buttons[2]), state, frame);
    CHECK(unloadClick.release.unload);
    CHECK(unloadClick.release.keyCaptureCancelled);
    CHECK_FALSE(unloadClick.release.menuKeyCaptured);
    CHECK_FALSE(state.capturingKey);
    CHECK_FALSE(unloadClick.hover.unload);
    CHECK_FALSE(unloadClick.press.unload);
    CHECK_FALSE(unloadClick.after.unload);
}

TEST_CASE("Config buttons and the close button fire actions once per click") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    state.tab = aegis::Tab::Config;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    std::array<float, aegis::detail::kConfigButtonCount> widths{};
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Config, &widths);
    const aegis::detail::PanelGeometry geometry =
        aegis::detail::BuildPanelGeometry(aegis::Tab::Config, layout, 0.0f, widths);
    REQUIRE(geometry.buttonCount == 3);
    CHECK(geometry.buttons[0].y == Approx(geometry.buttons[1].y));
    CHECK(geometry.buttons[1].y == Approx(geometry.buttons[2].y));
    CHECK(geometry.buttons[0].x < geometry.buttons[1].x);
    CHECK(geometry.buttons[1].x < geometry.buttons[2].x);

    const menu_test::MenuClick load = ClickMenu(harness, aegis::Center(geometry.buttons[0]), state, frame);
    CHECK(load.release.loadConfig);
    CHECK_FALSE(load.hover.loadConfig);
    CHECK_FALSE(load.press.loadConfig);
    CHECK_FALSE(load.after.loadConfig);
    CHECK_FALSE(load.release.savePreset);
    CHECK_FALSE(load.release.unload);
    CHECK_FALSE(load.release.close);

    const menu_test::MenuClick save = ClickMenu(harness, aegis::Center(geometry.buttons[1]), state, frame);
    CHECK(save.release.savePreset);
    CHECK_FALSE(save.press.savePreset);
    CHECK_FALSE(save.after.savePreset);
    CHECK_FALSE(save.release.loadConfig);

    const menu_test::MenuClick unload = ClickMenu(harness, aegis::Center(geometry.buttons[2]), state, frame);
    CHECK(unload.release.unload);
    CHECK_FALSE(unload.press.unload);
    CHECK_FALSE(unload.after.unload);
    CHECK_FALSE(unload.release.close);
    CHECK_FALSE(unload.release.keyCaptureCancelled);

    const menu_test::MenuClick close = ClickMenu(harness, aegis::Center(layout.closeButton), state, frame);
    CHECK(close.release.close);
    CHECK_FALSE(close.press.close);
    CHECK_FALSE(close.after.close);
    CHECK_FALSE(close.release.unload);
    // The library only reports the action; the host hides the menu, so a second click reports again.
    const menu_test::MenuClick closeAgain = ClickMenu(harness, aegis::Center(layout.closeButton), state, frame);
    CHECK(closeAgain.release.close);
}

TEST_CASE("Hidden state returns no actions and draws only the hint pill") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);

    RunFrame(harness, state, frame); // A visible frame first so the menu window exists.
    state.visible = false;
    const aegis::MenuActions hiddenFrame = RunFrame(harness, state, frame);
    CHECK(IsEmpty(hiddenFrame));
    CHECK_FALSE(state.visible);

    const menu_test::MenuClick closeAttempt = ClickMenu(harness, aegis::Center(layout.closeButton), state, frame);
    CHECK(IsEmpty(closeAttempt.hover));
    CHECK(IsEmpty(closeAttempt.press));
    CHECK(IsEmpty(closeAttempt.release));
    CHECK(IsEmpty(closeAttempt.after));
    CHECK_FALSE(state.visible);
    CHECK_FALSE(state.capturingKey);
    CHECK_FALSE(state.profilePopupOpen);

    const aegis::MenuActions keyAttempt = PressMenuKey(harness, ImGuiKey_F1, state, frame);
    CHECK(IsEmpty(keyAttempt));
    CHECK_FALSE(state.capturingKey);
    CHECK(state.menuToggleKey == 0x2D);

    state.visible = true;
    RunFrame(harness, state, frame);
    ClickMenu(harness, aegis::Center(layout.tabs[1]), state, frame);
    CHECK(state.tab == aegis::Tab::Visuals);
}

TEST_CASE("RenderMenu restores ImGui style, colors, and font state") {
    UiHarness harness(1.0f, 1280, 1024);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(1280, 1024);
    RunFrame(harness, state, frame);

    bool paddingRestored = false;
    bool roundingRestored = false;
    bool colorsRestored = false;
    bool fontRestored = false;
    bool defaultFontRestored = false;

    harness.frame([&](ImDrawList*) {
        const ImGuiStyle& style = ImGui::GetStyle();
        const ImVec2 windowPadding = style.WindowPadding;
        const ImVec2 framePadding = style.FramePadding;
        const ImVec2 itemSpacing = style.ItemSpacing;
        const float windowRounding = style.WindowRounding;
        const float popupRounding = style.PopupRounding;
        const float popupBorder = style.PopupBorderSize;
        const ImVec4 popupBg = style.Colors[ImGuiCol_PopupBg];
        const ImVec4 border = style.Colors[ImGuiCol_Border];
        const ImVec4 text = style.Colors[ImGuiCol_Text];
        ImFont* fontBefore = ImGui::GetFont();
        ImFont* defaultFontBefore = ImGui::GetIO().FontDefault;

        aegis::RenderMenu(state, frame);

        const ImGuiStyle& after = ImGui::GetStyle();
        paddingRestored = after.WindowPadding.x == windowPadding.x && after.WindowPadding.y == windowPadding.y &&
                          after.FramePadding.x == framePadding.x && after.FramePadding.y == framePadding.y &&
                          after.ItemSpacing.x == itemSpacing.x && after.ItemSpacing.y == itemSpacing.y;
        roundingRestored = after.WindowRounding == windowRounding && after.PopupRounding == popupRounding &&
                           after.PopupBorderSize == popupBorder;
        colorsRestored = after.Colors[ImGuiCol_PopupBg].x == popupBg.x && after.Colors[ImGuiCol_PopupBg].y == popupBg.y &&
                         after.Colors[ImGuiCol_PopupBg].z == popupBg.z && after.Colors[ImGuiCol_PopupBg].w == popupBg.w &&
                         after.Colors[ImGuiCol_Border].x == border.x && after.Colors[ImGuiCol_Text].x == text.x;
        fontRestored = ImGui::GetFont() == fontBefore;
        defaultFontRestored = ImGui::GetIO().FontDefault == defaultFontBefore;
    });

    CHECK(paddingRestored);
    CHECK(roundingRestored);
    CHECK(colorsRestored);
    CHECK(fontRestored);
    CHECK(defaultFontRestored);
}

TEST_CASE("Overlong brand, version, and status text stays inside their slots") {
    RunLongStringCase(1280, 1024);
    RunLongStringCase(360, 560);
}

TEST_CASE("StackedRow at 640x900 switches tabs and toggles controls") {
    UiHarness harness(1.0f, 640, 900);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(640, 900);
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);
    CHECK(layout.mode == aegis::LayoutMode::StackedRow);
    CheckWindowInsideLayout(layout, 24, 148, 592, 533);
    CHECK(layout.rail.x == Approx(25));
    CHECK(layout.rail.y == Approx(149));
    CHECK(layout.rail.h == Approx(176));
    CHECK(layout.rail.y + layout.rail.h < layout.header.y + 1.0f);
    CHECK(layout.profileSelect.w == Approx(558));

    const menu_test::MenuClick tabClick = ClickMenu(harness, aegis::Center(layout.tabs[2]), state, frame);
    CHECK(state.tab == aegis::Tab::Misc);
    CHECK(IsEmpty(tabClick.release));
    CHECK(aegis::detail::HeaderTitleText(state.tab, 400.0f) == "Misc & Safety");
    const aegis::Layout miscLayout = LayoutFor(frame, aegis::Tab::Misc);
    CheckWindowInsideLayout(miscLayout, 24, 148, 592, 533);

    const aegis::detail::PanelGeometry misc = PanelFor(frame, aegis::Tab::Misc);
    REQUIRE(misc.cardCount == 2);
    ClickMenu(harness, aegis::Center(misc.cards[0]), state, frame);
    CHECK_FALSE(state.profiles[0].bunnyhop);
}

TEST_CASE("StackedGrid at 440x640 uses 2x2 tabs and keeps actions working") {
    UiHarness harness(1.0f, 440, 640);
    aegis::MenuState state;
    const aegis::MenuFrame frame = Frame(440, 640);
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);
    CHECK(layout.mode == aegis::LayoutMode::StackedGrid);
    CheckWindowInsideLayout(layout, 24, 24, 392, 520);
    CHECK(layout.tabs[2].y == Approx(layout.tabs[0].y + 38.0f));
    CHECK(layout.tabs[3].x == Approx(layout.tabs[1].x));

    ClickMenu(harness, aegis::Center(layout.tabs[3]), state, frame);
    CHECK(state.tab == aegis::Tab::Config);
    CHECK(aegis::detail::HeaderTitleText(state.tab, 400.0f) == "Config Presets");
    const aegis::Layout configLayout = LayoutFor(frame, aegis::Tab::Config);
    CheckWindowInsideLayout(configLayout, 24, 24, 392, 520);

    std::array<float, aegis::detail::kConfigButtonCount> widths{};
    const aegis::Layout finalLayout = LayoutFor(frame, aegis::Tab::Config, &widths);
    const aegis::detail::PanelGeometry config =
        aegis::detail::BuildPanelGeometry(aegis::Tab::Config, finalLayout, 0.0f, widths);
    const menu_test::MenuClick click = ClickMenu(harness, aegis::Center(config.buttons[0]), state, frame);
    CHECK(click.release.loadConfig);
}

TEST_CASE("Short stacked viewports scroll with wheel, keys, scrollbar, and reset on tab or mode change") {
    UiHarness harness(1.0f, 640, 600);
    aegis::MenuState state;
    aegis::MenuFrame frame = Frame(640, 600);
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Aim);
    CHECK(layout.mode == aegis::LayoutMode::StackedRow);
    CheckWindowInsideLayout(layout, 24, 24, 592, 480);
    CHECK(layout.maxScroll == Approx(53.0f));
    const ImVec2 panelCenter = aegis::Center(layout.panelArea);

    harness.mouseTo(panelCenter);
    RunFrame(harness, state, frame);
    RunFrame(harness, state, frame);

    harness.mouseTo(panelCenter);
    harness.mouseWheel(-1.0f);
    RunFrame(harness, state, frame);
    CHECK(state.panelScroll == Approx(48.0f));
    harness.mouseTo(panelCenter);
    harness.mouseWheel(-1.0f);
    RunFrame(harness, state, frame);
    CHECK(state.panelScroll == Approx(53.0f));

    // Switching tabs resets scroll.
    ClickMenu(harness, aegis::Center(layout.tabs[1]), state, frame);
    CHECK(state.tab == aegis::Tab::Visuals);
    CHECK(state.panelScroll == 0.0f);
    ClickMenu(harness, aegis::Center(layout.tabs[0]), state, frame);
    CHECK(state.tab == aegis::Tab::Aim);
    CHECK(state.panelScroll == 0.0f);

    // PageDown works when a panel control has focus.
    const aegis::detail::PanelGeometry aim = PanelFor(frame, aegis::Tab::Aim);
    ClickMenu(harness, aegis::Center(aim.toggles[0]), state, frame);
    CHECK_FALSE(state.profiles[0].aimbot);
    PressMenuKey(harness, ImGuiKey_PageDown, state, frame);
    CHECK(state.panelScroll == Approx(53.0f));

    // Dragging the scrollbar thumb changes scroll.
    state.panelScroll = 0.0f;
    RunFrame(harness, state, frame);
    const aegis::detail::ScrollbarGeometry bar = aegis::detail::ComputeScrollbarGeometry(layout, 0.0f, 1.0f);
    REQUIRE(bar.visible);
    REQUIRE(bar.thumb.h > 0.0f);
    const ImVec2 thumbStart = aegis::Center(bar.thumb);
    harness.mouseTo(thumbStart);
    RunFrame(harness, state, frame);
    harness.mouseTo(thumbStart);
    RunFrame(harness, state, frame);
    harness.mouseButton(true);
    RunFrame(harness, state, frame);
    harness.mouseTo(ImVec2(thumbStart.x, thumbStart.y + 20.0f));
    RunFrame(harness, state, frame);
    harness.mouseTo(ImVec2(thumbStart.x, thumbStart.y + 40.0f));
    RunFrame(harness, state, frame);
    harness.mouseButton(false);
    RunFrame(harness, state, frame);
    CHECK(state.panelScroll > 10.0f);
    CHECK(state.panelScroll <= 53.0f + 0.01f);

    // Changing layout mode resets scroll.
    frame = Frame(1280, 1024);
    harness.io().DisplaySize = ImVec2(1280.0f, 1024.0f);
    harness.mouseTo(ImVec2(1200.0f, 900.0f));
    RunFrame(harness, state, frame);
    CHECK(state.panelScroll == 0.0f);

    // At 360x560 Aim has 131 logical px of scroll; wheel clamps at the maximum.
    UiHarness small(1.0f, 360, 560);
    aegis::MenuState smallState;
    const aegis::MenuFrame smallFrame = Frame(360, 560);
    const aegis::Layout smallLayout = LayoutFor(smallFrame, aegis::Tab::Aim);
    CHECK(smallLayout.mode == aegis::LayoutMode::StackedGrid);
    CHECK(smallLayout.maxScroll == Approx(131.0f));
    const ImVec2 smallPanelCenter = aegis::Center(smallLayout.panelArea);
    small.mouseTo(smallPanelCenter);
    RunFrame(small, smallState, smallFrame);
    RunFrame(small, smallState, smallFrame);
    for (int i = 0; i < 10; ++i) {
        small.mouseTo(smallPanelCenter);
        small.mouseWheel(-1.0f);
        RunFrame(small, smallState, smallFrame);
    }
    CHECK(smallState.panelScroll == Approx(131.0f));
}

TEST_CASE("At 360x560 Config buttons wrap and all tab geometry stays inside window width") {
    UiHarness harness(1.0f, 360, 560);
    aegis::MenuState state;
    state.tab = aegis::Tab::Config;
    const aegis::MenuFrame frame = Frame(360, 560);

    std::array<float, aegis::detail::kConfigButtonCount> widths{};
    const aegis::Layout layout = LayoutFor(frame, aegis::Tab::Config, &widths);
    CheckWindowInsideLayout(layout, 24, 24, 312, 440);
    const aegis::detail::PanelGeometry geometry =
        aegis::detail::BuildPanelGeometry(aegis::Tab::Config, layout, 0.0f, widths);
    REQUIRE(geometry.buttonCount == 3);
    CHECK(layout.contentHeight == Approx(76.0f));
    CHECK(geometry.contentHeight == Approx(76.0f));
    CHECK(layout.maxScroll == Approx(0.0f));
    CHECK(geometry.buttons[0].y == Approx(geometry.buttons[1].y));
    CHECK(geometry.buttons[2].y == Approx(geometry.buttons[0].y + 42.0f));
    for (int i = 0; i < 3; ++i) {
        CheckHorizontallyWithinWindow(geometry.buttons[i], layout.window);
        CHECK(geometry.buttons[i].y >= layout.window.y);
        CHECK(geometry.buttons[i].y + geometry.buttons[i].h <= layout.window.y + layout.window.h);
    }

    const menu_test::MenuClick load = ClickMenu(harness, aegis::Center(geometry.buttons[0]), state, frame);
    CHECK(load.release.loadConfig);
    const menu_test::MenuClick save = ClickMenu(harness, aegis::Center(geometry.buttons[1]), state, frame);
    CHECK(save.release.savePreset);
    const menu_test::MenuClick unload = ClickMenu(harness, aegis::Center(geometry.buttons[2]), state, frame);
    CHECK(unload.release.unload);

    const aegis::Tab tabs[] = {aegis::Tab::Aim, aegis::Tab::Visuals, aegis::Tab::Misc, aegis::Tab::Config};
    for (const aegis::Tab tab : tabs) {
        std::array<float, aegis::detail::kConfigButtonCount> tabWidths{};
        const aegis::Layout tabLayout = LayoutFor(frame, tab, &tabWidths);
        const aegis::detail::PanelGeometry tabGeometry =
            aegis::detail::BuildPanelGeometry(tab, tabLayout, 0.0f, tabWidths);
        INFO("tab " << static_cast<int>(tab));
        for (int i = 0; i < tabGeometry.cardCount; ++i) {
            CheckHorizontallyWithinWindow(tabGeometry.cards[static_cast<std::size_t>(i)], tabLayout.window);
            CHECK(tabGeometry.cards[static_cast<std::size_t>(i)].y >= tabLayout.contentViewport.y - 0.01f);
        }
        for (int i = 0; i < tabGeometry.toggleCount; ++i) {
            CheckHorizontallyWithinWindow(tabGeometry.toggles[static_cast<std::size_t>(i)], tabLayout.window);
        }
        for (int i = 0; i < tabGeometry.sliderCount; ++i) {
            CheckHorizontallyWithinWindow(tabGeometry.sliders[static_cast<std::size_t>(i)], tabLayout.window);
        }
        for (int i = 0; i < tabGeometry.buttonCount; ++i) {
            CheckHorizontallyWithinWindow(tabGeometry.buttons[static_cast<std::size_t>(i)], tabLayout.window);
        }
    }
}
