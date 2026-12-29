#include "aegis/menu.hpp"

#include "aegis/config.hpp"
#include "aegis/icons.hpp"
#include "aegis/theme.hpp"
#include "aegis/widgets.hpp"
#include "draw.hpp"
#include "menu_internal.hpp"

#include <imgui_internal.h>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <string>

namespace aegis {

namespace {

constexpr float kPanelScrollStep = 48.0f;
constexpr float kConfigGap = 8.0f;
constexpr float kConfigRowHeight = 34.0f;
constexpr float kConfigPadX = 34.0f;

float Clamp(float value, float lo, float hi) {
    if (hi < lo) {
        return lo;
    }
    return value < lo ? lo : (value > hi ? hi : value);
}

float PxLogical(float logical) {
    return static_cast<float>(
        std::llround(static_cast<double>(logical) * static_cast<double>(UiScale())));
}

bool Intersects(const Rect& a, const Rect& b) {
    return a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y;
}

Rect Inset(const Rect& rect, float dx, float dy) {
    return Rect{rect.x + dx, rect.y + dy, std::max(0.0f, rect.w - 2.0f * dx), std::max(0.0f, rect.h - 2.0f * dy)};
}

const char* const kTabLabels[kTabCount] = {"Aim", "Visuals", "Misc", "Config"};
const char* const kTabTitles[kTabCount] = {"Aim Assist", "Visuals & ESP", "Misc & Safety", "Config Presets"};
const char* const kTabIds[kTabCount] = {"tab_aim", "tab_visuals", "tab_misc", "tab_config"};
const Icon kTabIcons[kTabCount] = {Icon::Aim, Icon::Visuals, Icon::Misc, Icon::Config};

const char* const kConfigLabels[detail::kConfigButtonCount] = {"Load Config", "Save Preset", "Unload Menu"};
const char* const kConfigIds[detail::kConfigButtonCount] = {"config_load", "config_save", "config_unload"};
const widgets::ButtonVariant kConfigVariants[detail::kConfigButtonCount] = {
    widgets::ButtonVariant::Primary, widgets::ButtonVariant::Secondary, widgets::ButtonVariant::Destructive};

struct ConfigButtonsLayout {
    std::array<Rect, detail::kConfigButtonCount> buttons{};
    int count = 0;
    float height = 0.0f;
};

ConfigButtonsLayout LayOutConfigButtons(const std::array<float, detail::kConfigButtonCount>& widths, float originX,
                                        float originY, float maxWidth, float gap, float rowHeight) {
    ConfigButtonsLayout out;
    float x = 0.0f;
    float rowTop = 0.0f;
    for (int i = 0; i < detail::kConfigButtonCount; ++i) {
        const float width = std::max(0.0f, std::min(widths[static_cast<std::size_t>(i)], maxWidth));
        if (i > 0 && x > 0.0f && x + width > maxWidth) {
            x = 0.0f;
            rowTop += rowHeight + gap;
        }
        out.buttons[static_cast<std::size_t>(i)] = Rect{originX + x, originY + rowTop, width, rowHeight};
        x += width + gap;
        out.count = i + 1;
    }
    out.height = out.count > 0 ? rowTop + rowHeight : 0.0f;
    return out;
}

void DrawCard(ImDrawList* drawList, const Rect& rect, float scale) {
    if (rect.w <= 0.0f || rect.h <= 0.0f) {
        return;
    }
    const float border = std::max(1.0f, std::round(scale));
    drawList->AddRectFilled(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), color::kSurface,
                            6.0f * scale);
    drawList->AddRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), color::kOutlineVariant,
                      6.0f * scale, 0, border);
}

void PaintWindowChrome(ImDrawList* drawList, const Layout& layout, float scale) {
    const Rect& window = layout.window;
    if (window.w <= 0.0f || window.h <= 0.0f) {
        return;
    }
    const float radius = 8.0f * scale;
    const float innerRadius = 7.0f * scale;
    const float border = std::max(1.0f, std::round(scale));
    const float cornerCover = radius;
    const ImVec2 windowMin(window.x, window.y);
    const ImVec2 windowMax(window.x + window.w, window.y + window.h);

    drawList->AddRectFilled(windowMin, windowMax, color::kSurfaceLow, radius);

    const Rect& rail = layout.rail;
    if (rail.w > 0.0f && rail.h > 0.0f) {
        const ImVec2 railMin(rail.x, rail.y);
        const ImVec2 railMax(rail.x + rail.w, rail.y + rail.h);
        drawList->AddRectFilled(railMin, railMax, color::kSurfaceLowest, innerRadius);
        if (layout.mode == LayoutMode::Sidebar) {
            drawList->AddRectFilled(ImVec2(railMax.x - cornerCover, railMin.y), ImVec2(railMax.x, railMin.y + cornerCover),
                                    color::kSurfaceLowest);
            drawList->AddRectFilled(ImVec2(railMax.x - cornerCover, railMax.y - cornerCover), railMax,
                                    color::kSurfaceLowest);
            drawList->AddLine(ImVec2(railMax.x - border * 0.5f, railMin.y), ImVec2(railMax.x - border * 0.5f, railMax.y),
                              color::kOutlineVariant, border);
        } else {
            drawList->AddRectFilled(ImVec2(railMin.x, railMax.y - cornerCover), ImVec2(railMin.x + cornerCover, railMax.y),
                                    color::kSurfaceLowest);
            drawList->AddRectFilled(ImVec2(railMax.x - cornerCover, railMax.y - cornerCover), railMax,
                                    color::kSurfaceLowest);
            drawList->AddLine(ImVec2(railMin.x, railMax.y - border * 0.5f), ImVec2(railMax.x, railMax.y - border * 0.5f),
                              color::kOutlineVariant, border);
        }
    }

    const Rect& footer = layout.footer;
    if (footer.w > 0.0f && footer.h > 0.0f) {
        const ImVec2 footerMin(footer.x, footer.y);
        const ImVec2 footerMax(footer.x + footer.w, footer.y + footer.h);
        drawList->AddRectFilled(footerMin, footerMax, color::kSurfaceLowest, innerRadius);
        drawList->AddRectFilled(footerMin, ImVec2(footerMin.x + cornerCover, footerMin.y + cornerCover),
                                color::kSurfaceLowest);
        drawList->AddRectFilled(ImVec2(footerMax.x - cornerCover, footerMin.y), ImVec2(footerMax.x, footerMin.y + cornerCover),
                                color::kSurfaceLowest);
        drawList->AddLine(ImVec2(footerMin.x, footerMin.y + border * 0.5f), ImVec2(footerMax.x, footerMin.y + border * 0.5f),
                          color::kOutlineVariant, border);
    }

    const Rect& header = layout.header;
    if (header.w > 0.0f && header.h > 0.0f) {
        const float y = header.y + header.h - border * 0.5f;
        drawList->AddLine(ImVec2(header.x, y), ImVec2(header.x + header.w, y), color::kOutlineVariant, border);
    }

    drawList->AddRect(windowMin, windowMax, color::kOutlineVariant, radius, 0, border);
}

void DrawPill(ImDrawList* drawList, const Rect& anchor, float viewportRight, const char* text, ImU32 dotColor,
              float scale) {
    const Fonts& fonts = GetFonts();
    const float height = anchor.h;
    const float fontPx = MonoFontPx();
    const float padX = 12.0f * scale;
    const float dot = 8.0f * scale;
    const float gap = 12.0f * scale;
    const float maxWidth = std::max(0.0f, viewportRight - anchor.x);
    if (height <= 0.0f || maxWidth <= 0.0f) {
        return;
    }
    const float textMax = std::max(0.0f, maxWidth - 2.0f * padX - dot - gap);
    const std::string shown = detail::FitText(fonts.mono, fontPx, text, textMax);
    const float textWidth = detail::TextWidth(fonts.mono, fontPx, shown.c_str());
    const float width = std::min(maxWidth, 2.0f * padX + dot + gap + textWidth);
    const ImVec2 minimum(anchor.x, anchor.y);
    const ImVec2 maximum(anchor.x + width, anchor.y + height);
    const float radius = height * 0.5f;

    drawList->AddRectFilled(minimum, maximum, detail::WithAlpha(color::kSurface, 0.90f), radius);
    drawList->AddRect(minimum, maximum, color::kOutlineVariant, radius, 0, std::max(1.0f, std::round(scale)));
    const ImVec2 dotCenter(anchor.x + padX + dot * 0.5f, anchor.y + height * 0.5f);
    drawList->AddCircleFilled(dotCenter, dot * 0.5f, dotColor, 16);
    const ImVec2 textSize = fonts.mono->CalcTextSizeA(fontPx, FLT_MAX, 0.0f, shown.c_str());
    detail::DrawText(drawList, fonts.mono, fontPx,
                     ImVec2(dotCenter.x + dot * 0.5f + gap, anchor.y + (height - textSize.y) * 0.5f), color::kText,
                     shown.c_str());
}

int PressedBindableKeyVk() {
    if (ImGui::IsKeyPressed(ImGuiKey_Insert, false)) return 0x2D;
    if (ImGui::IsKeyPressed(ImGuiKey_Delete, false)) return 0x2E;
    if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) return 0x24;
    if (ImGui::IsKeyPressed(ImGuiKey_End, false)) return 0x23;
    if (ImGui::IsKeyPressed(ImGuiKey_PageUp, false)) return 0x21;
    if (ImGui::IsKeyPressed(ImGuiKey_PageDown, false)) return 0x22;
    if (ImGui::IsKeyPressed(ImGuiKey_Pause, false)) return 0x13;
    if (ImGui::IsKeyPressed(ImGuiKey_ScrollLock, false)) return 0x91;
    for (int i = 0; i < 24; ++i) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_F1 + i), false)) {
            return 0x70 + i;
        }
    }
    for (int i = 0; i < 26; ++i) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_A + i), false)) {
            return 0x41 + i;
        }
    }
    for (int i = 0; i < 10; ++i) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_0 + i), false)) {
            return 0x30 + i;
        }
    }
    for (int i = 0; i < 10; ++i) {
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_Keypad0 + i), false)) {
            return 0x60 + i;
        }
    }
    return 0;
}

} // namespace

namespace detail {

const char* TabLabel(Tab tab) {
    const int index = static_cast<int>(tab);
    return index >= 0 && index < kTabCount ? kTabLabels[index] : kTabLabels[0];
}

const char* TabTitle(Tab tab) {
    const int index = static_cast<int>(tab);
    return index >= 0 && index < kTabCount ? kTabTitles[index] : kTabTitles[0];
}

Icon TabIcon(Tab tab) {
    const int index = static_cast<int>(tab);
    return index >= 0 && index < kTabCount ? kTabIcons[index] : kTabIcons[0];
}

ImU32 StatusToneColor(StatusTone tone) {
    switch (tone) {
        case StatusTone::Info:
            return color::kAccent;
        case StatusTone::Success:
            return color::kSuccess;
        case StatusTone::Warning:
            return color::kWarning;
        case StatusTone::Error:
            return color::kError;
        case StatusTone::Neutral:
        default:
            return color::kTextVariant;
    }
}

std::array<float, kConfigButtonCount> MeasureConfigButtonWidths() {
    const float scale = UiScale();
    const Fonts& fonts = GetFonts();
    const float fontPx = LabelFontPx();
    std::array<float, kConfigButtonCount> widths{};
    for (int i = 0; i < kConfigButtonCount; ++i) {
        const float textWidth = TextWidth(fonts.label, fontPx, kConfigLabels[i]);
        widths[static_cast<std::size_t>(i)] = std::ceil(textWidth + kConfigPadX * scale);
    }
    return widths;
}

float ConfigContentHeightPx(const std::array<float, kConfigButtonCount>& widths, float contentWidthPx, float scale) {
    const ConfigButtonsLayout layout =
        LayOutConfigButtons(widths, 0.0f, 0.0f, std::max(0.0f, contentWidthPx), kConfigGap * scale,
                            kConfigRowHeight * scale);
    return layout.height;
}

Layout ComputeMenuLayout(const MenuFrame& frame, Tab tab, float scale,
                         std::array<float, kConfigButtonCount>* outConfigWidths) {
    const float s = std::isfinite(scale) ? Clamp(scale, 1.0f, 2.0f) : 1.0f;
    const Layout provisional = ComputeLayout(frame, 0.0f, s);
    const std::array<float, kConfigButtonCount> widths = MeasureConfigButtonWidths();
    if (outConfigWidths != nullptr) {
        *outConfigWidths = widths;
    }
    float contentLogical = 0.0f;
    if (tab == Tab::Config) {
        const float heightPx = ConfigContentHeightPx(widths, provisional.contentViewport.w, s);
        contentLogical = heightPx / s;
    } else {
        contentLogical = TabContentHeight(tab, provisional.contentViewport.w / s);
    }
    return ComputeLayout(frame, contentLogical, s);
}

PanelGeometry BuildPanelGeometry(Tab tab, const Layout& layout, float panelScrollLogical,
                                 const std::array<float, kConfigButtonCount>& configWidths) {
    PanelGeometry geometry;
    const float s = UiScale();
    const float scrollPx = std::round(std::max(0.0f, panelScrollLogical) * s);
    const float x = layout.contentViewport.x;
    const float top = layout.contentViewport.y - scrollPx;
    const float width = layout.contentViewport.w;

    switch (tab) {
        case Tab::Aim: {
            geometry.cardCount = 1;
            geometry.cards[0] = Rect{x, top, width, PxLogical(219.0f)};
            geometry.contentHeight = geometry.cards[0].h;
            const float innerX = x + PxLogical(13.0f);
            const float innerW = std::max(0.0f, width - 2.0f * PxLogical(13.0f));
            geometry.toggleCount = 3;
            for (int i = 0; i < 3; ++i) {
                geometry.toggles[static_cast<std::size_t>(i)] =
                    Rect{innerX, top + PxLogical(13.0f) + static_cast<float>(i) * PxLogical(36.0f), innerW, PxLogical(28.0f)};
            }
            geometry.hasDivider = true;
            geometry.divider = Rect{innerX, top + PxLogical(121.0f), innerW, PxLogical(1.0f)};
            geometry.sliderCount = 2;
            for (int i = 0; i < 2; ++i) {
                geometry.sliders[static_cast<std::size_t>(i)] =
                    Rect{innerX, top + PxLogical(126.0f) + static_cast<float>(i) * PxLogical(44.0f), innerW, PxLogical(36.0f)};
            }
            break;
        }
        case Tab::Visuals: {
            geometry.cardCount = 1;
            geometry.cards[0] = Rect{x, top, width, PxLogical(134.0f)};
            geometry.contentHeight = geometry.cards[0].h;
            const float innerX = x + PxLogical(13.0f);
            const float innerW = std::max(0.0f, width - 2.0f * PxLogical(13.0f));
            geometry.toggleCount = 2;
            for (int i = 0; i < 2; ++i) {
                geometry.toggles[static_cast<std::size_t>(i)] =
                    Rect{innerX, top + PxLogical(13.0f) + static_cast<float>(i) * PxLogical(36.0f), innerW, PxLogical(28.0f)};
            }
            geometry.sliderCount = 1;
            geometry.sliders[0] = Rect{innerX, top + PxLogical(85.0f), innerW, PxLogical(36.0f)};
            break;
        }
        case Tab::Misc: {
            geometry.cardCount = 2;
            geometry.cards[0] = Rect{x, top, width, PxLogical(38.0f)};
            geometry.cards[1] = Rect{x, top + PxLogical(50.0f), width, PxLogical(54.0f)};
            geometry.toggleCount = 2;
            geometry.toggles[0] = geometry.cards[0];
            geometry.toggles[1] = geometry.cards[1];
            geometry.contentHeight = PxLogical(104.0f);
            break;
        }
        case Tab::Config: {
            const ConfigButtonsLayout buttons =
                LayOutConfigButtons(configWidths, x, top, width, PxLogical(kConfigGap), PxLogical(kConfigRowHeight));
            geometry.buttons = buttons.buttons;
            geometry.buttonCount = buttons.count;
            geometry.contentHeight = buttons.height;
            break;
        }
        default:
            break;
    }
    return geometry;
}

ScrollbarGeometry ComputeScrollbarGeometry(const Layout& layout, float panelScrollLogical, float scale) {
    ScrollbarGeometry geometry;
    if (layout.maxScroll <= 0.0f || layout.contentViewport.h <= 0.0f || layout.contentHeight <= 0.0f) {
        return geometry;
    }
    const float s = std::isfinite(scale) ? Clamp(scale, 1.0f, 2.0f) : 1.0f;
    const float pad = std::round(24.0f * s);
    const float contentRight = layout.panelArea.x + layout.panelArea.w - pad;
    const float hitWidth = std::max(1.0f, std::round(8.0f * s));
    float hitX = contentRight + std::round(4.0f * s);
    const float panelRight = layout.panelArea.x + layout.panelArea.w;
    if (hitX + hitWidth > panelRight) {
        hitX = std::max(layout.panelArea.x, panelRight - hitWidth);
    }
    geometry.hit = Rect{hitX, layout.contentViewport.y, hitWidth, layout.contentViewport.h};
    geometry.track = Rect{hitX + std::round(2.0f * s), layout.contentViewport.y, std::max(1.0f, std::round(4.0f * s)),
                          layout.contentViewport.h};

    const float maxScrollLogical = layout.maxScroll / s;
    const float fraction = maxScrollLogical > 0.0f ? Clamp(panelScrollLogical / maxScrollLogical, 0.0f, 1.0f) : 0.0f;
    float thumbHeight = geometry.track.h * (layout.contentViewport.h / std::max(1.0f, layout.contentHeight));
    thumbHeight = Clamp(thumbHeight, std::min(std::round(24.0f * s), geometry.track.h), geometry.track.h);
    const float thumbY = geometry.track.y + (geometry.track.h - thumbHeight) * fraction;
    geometry.thumb = Rect{geometry.track.x, thumbY, geometry.track.w, thumbHeight};
    geometry.visible = true;
    return geometry;
}

Rect KeycapRect(const Layout& layout, bool capturing) {
    if (!capturing) {
        return layout.keycap;
    }
    const float s = UiScale();
    const float textWidth = TextWidth(GetFonts().monoStrong, MonoStrongFontPx(), "PRESS KEY");
    const float width = std::max(layout.keycap.w, std::ceil(textWidth + 16.0f * s));
    return Rect{layout.keycap.x + layout.keycap.w - width, layout.keycap.y, width, layout.keycap.h};
}

std::string TelemetryText(const HostMetrics& metrics, const char* profileName) {
    const std::string name = profileName != nullptr ? profileName : "";
    const bool valid = std::isfinite(metrics.fps) && metrics.fps > 0.0f && std::isfinite(metrics.frameTimeMs) &&
                       metrics.frameTimeMs > 0.0f;
    if (!valid) {
        return "-- FPS · --ms · " + name;
    }
    return std::to_string(std::llround(metrics.fps)) + " FPS · " + std::to_string(std::llround(metrics.frameTimeMs)) +
           "ms · " + name;
}

std::string HintText(int menuToggleKey) {
    return std::string("MENU HIDDEN · ") + MenuKeyLabel(menuToggleKey) + " TO REOPEN";
}

std::string HeaderTitleText(Tab tab, float maxWidth) {
    return FitText(GetFonts().title, TitleFontPx(), TabTitle(tab), maxWidth);
}

ChromeText FitChromeText(const MenuFrame& frame, const MenuState& state, const Layout& layout) {
    ChromeText out;
    const float s = UiScale();
    const Fonts& fonts = GetFonts();
    const float border = std::max(1.0f, std::round(s));

    const float brandTextX = layout.brand.x + layout.brand.w + 8.0f * s;
    const float railRight = layout.mode == LayoutMode::Sidebar
                                ? layout.rail.x + layout.rail.w - border - 16.0f * s
                                : layout.rail.x + layout.rail.w - 16.0f * s;
    const float brandMax = std::max(0.0f, railRight - brandTextX);
    const float titlePx = TitleFontPx();
    const float monoPx = MonoStrongFontPx();
    out.brand = FitText(fonts.title, titlePx, frame.brand != nullptr ? frame.brand : "", brandMax);

    const float footerContent = std::max(0.0f, layout.footer.w - 48.0f * s);
    const float versionSlot = std::min(90.0f * s, footerContent * 0.45f);
    out.version = FitText(fonts.monoStrong, monoPx, frame.version != nullptr ? frame.version : "", versionSlot);
    const float versionWidth = TextWidth(fonts.monoStrong, monoPx, out.version.c_str());
    const float statusSlot = std::max(0.0f, footerContent - versionWidth - 12.0f * s);
    out.status = FitText(fonts.monoStrong, monoPx, state.statusText.c_str(), statusSlot);
    return out;
}

} // namespace detail

MenuActions RenderMenu(MenuState& state, const MenuFrame& frame) {
    MenuActions actions;
    const float s = UiScale();
    const Fonts& fonts = GetFonts();
    const float border = std::max(1.0f, std::round(s));
    const float viewportRight = frame.viewportPos.x + frame.viewportSize.x - 24.0f * s;

    if (!state.visible) {
        const Layout hiddenLayout = ComputeLayout(frame, 0.0f, s);
        DrawPill(ImGui::GetForegroundDrawList(), hiddenLayout.telemetry, viewportRight, detail::HintText(state.menuToggleKey).c_str(),
                 color::kOutline, s);
        return actions;
    }

    std::array<float, detail::kConfigButtonCount> configWidths{};
    Layout layout = detail::ComputeMenuLayout(frame, state.tab, s, &configWidths);
    float maxScrollLogical = layout.maxScroll / s;

    PushMenuStyle();
    ImGui::SetNextWindowPos(ImVec2(layout.window.x, layout.window.y));
    ImGui::SetNextWindowSize(ImVec2(layout.window.w, layout.window.h));
    const ImGuiWindowFlags windowFlags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground;
    const bool windowOpen = ImGui::Begin("##aegis_menu", nullptr, windowFlags);
    if (!windowOpen) {
        ImGui::End();
        PopMenuStyle();
        const bool valid = std::isfinite(frame.metrics.fps) && frame.metrics.fps > 0.0f &&
                           std::isfinite(frame.metrics.frameTimeMs) && frame.metrics.frameTimeMs > 0.0f;
        DrawPill(ImGui::GetForegroundDrawList(), layout.telemetry, viewportRight,
                 detail::TelemetryText(frame.metrics, ProfileName(state.profile)).c_str(),
                 valid ? color::kSuccess : color::kWarning, s);
        return actions;
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGuiWindow* window = ImGui::GetCurrentWindow();

    const ImGuiID modeStorageId = window->GetID("aegis_layout_mode");
    ImGuiStorage* storage = ImGui::GetStateStorage();
    const int storedMode = storage->GetInt(modeStorageId, -1);
    if (storedMode != -1 && storedMode != static_cast<int>(layout.mode)) {
        state.panelScroll = 0.0f;
    }
    storage->SetInt(modeStorageId, static_cast<int>(layout.mode));
    state.panelScroll = Clamp(state.panelScroll, 0.0f, maxScrollLogical);

    PaintWindowChrome(drawList, layout, s);

    detail::ChromeText chrome = detail::FitChromeText(frame, state, layout);

    // Brand row.
    DrawIcon(drawList, Icon::Terminal, Center(layout.brand), layout.brand.w, color::kAccent, 1.6f * s);
    if (!chrome.brand.empty()) {
        const float lineHeight = 20.0f * s;
        const float titlePx = TitleFontPx();
        detail::DrawText(drawList, fonts.title, titlePx,
                         ImVec2(layout.brand.x + layout.brand.w + 8.0f * s,
                                layout.brand.y + (layout.brand.h - lineHeight) * 0.5f + (lineHeight - titlePx) * 0.5f),
                         color::kText, chrome.brand.c_str());
    }

    // Tabs.
    bool tabChanged = false;
    for (int i = 0; i < kTabCount; ++i) {
        const Tab tab = static_cast<Tab>(i);
        if (widgets::TabButton(kTabIds[i], kTabLabels[i], kTabIcons[i], state.tab == tab, layout.tabs[static_cast<std::size_t>(i)])) {
            if (state.tab != tab) {
                state.tab = tab;
                state.panelScroll = 0.0f;
                tabChanged = true;
            }
        }
    }

    // Profile label and selector.
    if (layout.profileLabel.w > 0.0f && layout.profileLabel.h > 0.0f) {
        const float labelPx = MonoStrongFontPx();
        const std::string shownLabel =
            detail::FitText(fonts.monoStrong, labelPx, "GAME PROFILE", std::max(0.0f, layout.profileLabel.w - 8.0f * s));
        detail::DrawTrackedText(drawList, fonts.monoStrong, labelPx,
                                ImVec2(layout.profileLabel.x + 4.0f * s,
                                       layout.profileLabel.y + (layout.profileLabel.h - 14.0f * s) * 0.5f +
                                           (14.0f * s - labelPx) * 0.5f),
                                color::kOutline, shownLabel.c_str(), 0.4f * s);
    }
    const char* profileItems[kProfileCount];
    for (int i = 0; i < kProfileCount; ++i) {
        profileItems[i] = ProfileName(static_cast<Profile>(i));
    }
    int profileIndex = static_cast<int>(state.profile);
    if (widgets::ProfileSelect("profile_select", layout.profileSelect, &profileIndex, profileItems, kProfileCount,
                               &state.profilePopupOpen, &state.profilePopupHighlight)) {
        state.profile = static_cast<Profile>(profileIndex);
        SetStatus(state, ReadyStatus(state.profile), StatusTone::Neutral);
        actions.profileChanged = true;
    }

    if (tabChanged || state.tab != Tab::Aim) {
        // Recompute with the current tab so Config wrapping and scroll range match what is drawn.
        const Layout cached = layout;
        layout = detail::ComputeMenuLayout(frame, state.tab, s, &configWidths);
        // Window and viewport stay identical across tabs for supported sizes; keep the opened window rect.
        layout.window = cached.window;
        maxScrollLogical = layout.maxScroll / s;
    }
    state.panelScroll = Clamp(state.panelScroll, 0.0f, maxScrollLogical);
    chrome = detail::FitChromeText(frame, state, layout);

    const ImGuiIO& io = ImGui::GetIO();

    // Wheel scrolling over the panel area.
    const bool panelHovered = !state.profilePopupOpen && Contains(layout.panelArea, io.MousePos) &&
                              ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows |
                                                     ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    if (maxScrollLogical > 0.0f && panelHovered && io.MouseWheel != 0.0f) {
        state.panelScroll = Clamp(state.panelScroll - io.MouseWheel * kPanelScrollStep, 0.0f, maxScrollLogical);
    }

    // Draggable scrollbar indicator in the right padding of the panel area.
    detail::ScrollbarGeometry scrollbar = detail::ComputeScrollbarGeometry(layout, state.panelScroll, s);
    if (scrollbar.visible) {
        const ImGuiID barId = window->GetID("aegis_panel_scrollbar");
        const ImRect hitRect(ImVec2(scrollbar.hit.x, scrollbar.hit.y),
                             ImVec2(scrollbar.hit.x + scrollbar.hit.w, scrollbar.hit.y + scrollbar.hit.h));
        if (ImGui::ItemAdd(hitRect, barId)) {
            bool hovered = false;
            bool held = false;
            ImGui::ButtonBehavior(hitRect, barId, &hovered, &held,
                                  ImGuiButtonFlags_NoNavFocus | ImGuiButtonFlags_NoHoveredOnFocus);
            if (hovered) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            }
            static bool dragging = false;
            static float grabOffset = 0.0f;
            if (held && !dragging) {
                dragging = true;
                grabOffset = io.MousePos.y - scrollbar.thumb.y;
            }
            if (!held) {
                dragging = false;
            }
            if (held && dragging) {
                const float travel = std::max(0.0f, scrollbar.track.h - scrollbar.thumb.h);
                const float thumbTop = Clamp(io.MousePos.y - grabOffset, scrollbar.track.y, scrollbar.track.y + travel);
                state.panelScroll =
                    travel > 0.0f ? Clamp((thumbTop - scrollbar.track.y) / travel * maxScrollLogical, 0.0f, maxScrollLogical)
                                  : 0.0f;
                scrollbar = detail::ComputeScrollbarGeometry(layout, state.panelScroll, s);
            }
        }
    }

    // Header: title, keycap and capture handling, close button.
    const Rect keycapRect = detail::KeycapRect(layout, state.capturingKey);
    const float titleMax = std::max(0.0f, keycapRect.x - 12.0f * s - layout.headerTitle.x);
    const std::string title = detail::HeaderTitleText(state.tab, titleMax);
    if (!title.empty() && layout.headerTitle.h > 0.0f) {
        const float titlePx = TitleFontPx();
        detail::DrawText(drawList, fonts.title, titlePx,
                         ImVec2(layout.headerTitle.x,
                                layout.headerTitle.y + (layout.headerTitle.h - titlePx) * 0.5f),
                         color::kText, title.c_str());
    }

    const bool keycapPressed =
        widgets::KeycapButton("menu_key", keycapRect, state.capturingKey,
                              state.capturingKey ? "PRESS KEY" : MenuKeyLabel(state.menuToggleKey));
    if (keycapPressed) {
        if (state.capturingKey) {
            state.capturingKey = false;
            actions.keyCaptureCancelled = true;
        } else {
            state.capturingKey = true;
        }
    } else if (state.capturingKey) {
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            state.capturingKey = false;
            actions.keyCaptureCancelled = true;
        } else {
            const int vk = PressedBindableKeyVk();
            if (vk != 0) {
                state.menuToggleKey = vk;
                state.capturingKey = false;
                actions.menuKeyCaptured = true;
            }
        }
    }

    if (widgets::IconButton("close_overlay", Icon::Close, layout.closeButton, "Hide overlay")) {
        actions.close = true;
        if (state.capturingKey) {
            state.capturingKey = false;
            actions.keyCaptureCancelled = true;
        }
    }

    // Panel content, clipped to the content viewport.
    const detail::PanelGeometry geometry =
        detail::BuildPanelGeometry(state.tab, layout, state.panelScroll, configWidths);
    const Rect content = layout.contentViewport;
    bool panelFocus = false;
    bool hasFocusedRect = false;
    Rect focusedRect{};

    const auto trackFocus = [&](const Rect& rect) {
        if (!ImGui::IsItemFocused()) {
            return;
        }
        panelFocus = true;
        // Only real click or keyboard focus drives auto-scroll. ImGui can assign NavId
        // to an item without any user focus action, which must not move the panel.
        ImGuiContext& g = *GImGui;
        const ImGuiID lastId = g.LastItemData.ID;
        if (g.ActiveId == lastId || g.NavJustMovedToId == lastId) {
            focusedRect = rect;
            hasFocusedRect = true;
        }
    };

    if (content.w > 0.0f && content.h > 0.0f) {
        ImGui::PushClipRect(ImVec2(content.x, content.y), ImVec2(content.x + content.w, content.y + content.h), true);
        ProfileSettings& settings = state.profiles[static_cast<std::size_t>(state.profile)];

        const auto drawToggle = [&](const char* id, const char* label, const char* description, bool* value,
                                    const Rect& rect, ToggleRowStyle style) {
            if (!Intersects(rect, content)) {
                return;
            }
            widgets::ToggleRow(id, label, description, value, rect, style);
            trackFocus(rect);
        };
        const auto drawSlider = [&](const char* id, const char* label, float* value, float minValue, float maxValue,
                                    float step, const char* format, const char* suffix, const Rect& rect) {
            if (!Intersects(rect, content)) {
                return false;
            }
            const bool changed = widgets::SliderRow(id, label, value, minValue, maxValue, step, format, suffix, rect);
            trackFocus(rect);
            return changed;
        };
        const auto drawAction = [&](int index) {
            const Rect& rect = geometry.buttons[static_cast<std::size_t>(index)];
            if (!Intersects(rect, content)) {
                return false;
            }
            const bool pressed =
                widgets::ActionButton(kConfigIds[index], kConfigLabels[index], kConfigVariants[index], rect);
            trackFocus(rect);
            return pressed;
        };

        switch (state.tab) {
            case Tab::Aim: {
                DrawCard(drawList, geometry.cards[0], s);
                if (geometry.hasDivider) {
                    drawList->AddLine(ImVec2(geometry.divider.x, geometry.divider.y + border * 0.5f),
                                      ImVec2(geometry.divider.x + geometry.divider.w, geometry.divider.y + border * 0.5f),
                                      color::kOutlineVariant, std::max(1.0f, geometry.divider.h));
                }
                if (geometry.toggleCount >= 3) {
                    drawToggle("aim_aimbot", "Enable Aimbot", nullptr, &settings.aimbot, geometry.toggles[0],
                               ToggleRowStyle::Plain);
                    drawToggle("aim_rcs", "Recoil Control (RCS)", nullptr, &settings.rcs, geometry.toggles[1],
                               ToggleRowStyle::Plain);
                    drawToggle("aim_visibility", "Visibility Check", nullptr, &settings.visibilityCheck,
                               geometry.toggles[2], ToggleRowStyle::Plain);
                }
                if (geometry.sliderCount >= 2) {
                    drawSlider("aim_fov", "Aimbot FOV", &settings.fov, 1.0f, 30.0f, 0.5f, "%.1f", "°",
                               geometry.sliders[0]);
                    drawSlider("aim_smoothness", "Smoothness", &settings.smoothness, 1.0f, 15.0f, 0.2f, "%.1f", "",
                               geometry.sliders[1]);
                }
                break;
            }
            case Tab::Visuals: {
                DrawCard(drawList, geometry.cards[0], s);
                if (geometry.toggleCount >= 2) {
                    drawToggle("visuals_box", "2D Box ESP", nullptr, &settings.boxEsp, geometry.toggles[0],
                               ToggleRowStyle::Plain);
                    drawToggle("visuals_health", "Health & Armor Bar", nullptr, &settings.healthArmor,
                               geometry.toggles[1], ToggleRowStyle::Plain);
                }
                if (geometry.sliderCount >= 1) {
                    float distance = static_cast<float>(settings.maxDistance);
                    if (drawSlider("visuals_distance", "Max Render Distance", &distance, 50.0f, 500.0f, 50.0f,
                                   "%.0f", "m", geometry.sliders[0])) {
                        settings.maxDistance = static_cast<int>(std::lround(distance));
                    }
                }
                break;
            }
            case Tab::Misc: {
                if (geometry.cardCount >= 2) {
                    drawToggle("misc_bhop", "Auto Bunnyhop", nullptr, &settings.bunnyhop, geometry.cards[0],
                               ToggleRowStyle::Card);
                    drawToggle("misc_stream", "Stream Proof", "Hide overlay from screen capture.",
                               &settings.streamProof, geometry.cards[1], ToggleRowStyle::Card);
                }
                break;
            }
            case Tab::Config: {
                for (int i = 0; i < geometry.buttonCount; ++i) {
                    if (drawAction(i)) {
                        if (i == 0) {
                            actions.loadConfig = true;
                        } else if (i == 1) {
                            actions.savePreset = true;
                        } else if (i == 2) {
                            actions.unload = true;
                            if (state.capturingKey) {
                                state.capturingKey = false;
                                actions.keyCaptureCancelled = true;
                            }
                        }
                    }
                }
                break;
            }
            default:
                break;
        }
        ImGui::PopClipRect();
    }

    if (scrollbar.visible) {
        const float radius = std::max(1.0f, scrollbar.thumb.w * 0.5f);
        drawList->AddRectFilled(ImVec2(scrollbar.thumb.x, scrollbar.thumb.y),
                                ImVec2(scrollbar.thumb.x + scrollbar.thumb.w, scrollbar.thumb.y + scrollbar.thumb.h),
                                color::kSurfaceHighest, radius);
    }

    // Keyboard scrolling and keeping a focused, partially visible control in view.
    if (panelFocus && maxScrollLogical > 0.0f) {
        if (ImGui::IsKeyPressed(ImGuiKey_PageDown, true)) {
            state.panelScroll += 0.8f * content.h / s;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_PageUp, true)) {
            state.panelScroll -= 0.8f * content.h / s;
        }
    }
    if (hasFocusedRect) {
        if (focusedRect.y < content.y) {
            state.panelScroll += (focusedRect.y - content.y) / s;
        } else if (focusedRect.y + focusedRect.h > content.y + content.h) {
            state.panelScroll += (focusedRect.y + focusedRect.h - (content.y + content.h)) / s;
        }
    }
    state.panelScroll = Clamp(state.panelScroll, 0.0f, maxScrollLogical);

    // Footer.
    if (layout.footer.w > 0.0f && layout.footer.h > 0.0f) {
        const float padX = 24.0f * s;
        const float footerPx = MonoStrongFontPx();
        const float lineHeight = 14.0f * s;
        const float textY = layout.footer.y + (layout.footer.h - lineHeight) * 0.5f + (lineHeight - footerPx) * 0.5f;
        detail::DrawText(drawList, fonts.monoStrong, footerPx, ImVec2(layout.footer.x + padX, textY), color::kOutline,
                         chrome.version.c_str());
        const float statusWidth = detail::TextWidth(fonts.monoStrong, footerPx, chrome.status.c_str());
        detail::DrawText(drawList, fonts.monoStrong, footerPx,
                         ImVec2(layout.footer.x + layout.footer.w - padX - statusWidth, textY),
                         detail::StatusToneColor(state.statusTone), chrome.status.c_str());
    }

    ImGui::End();
    PopMenuStyle();

    const bool validMetrics = std::isfinite(frame.metrics.fps) && frame.metrics.fps > 0.0f &&
                              std::isfinite(frame.metrics.frameTimeMs) && frame.metrics.frameTimeMs > 0.0f;
    const std::string telemetry = detail::TelemetryText(frame.metrics, ProfileName(state.profile));
    DrawPill(ImGui::GetForegroundDrawList(), layout.telemetry, viewportRight, telemetry.c_str(),
             validMetrics ? color::kSuccess : color::kWarning, s);

    return actions;
}

} // namespace aegis
