#include "aegis/widgets.hpp"

#include "aegis/theme.hpp"
#include "draw.hpp"

#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace aegis::widgets {

namespace {

struct ItemState {
    ImGuiID id = 0;
    ImDrawList* drawList = nullptr;
    bool added = false;
    bool hovered = false;
    bool held = false;
    bool pressed = false;
    bool focused = false;
    bool disabled = false;
    bool showFocus = false;
    float hoverT = 0.0f;
    float pressT = 0.0f;
    float scale = 1.0f;
};

ImRect ToImRect(const Rect& rect) { return ImRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h)); }

ItemState BeginItem(const char* id, const Rect& rect, ImGuiButtonFlags flags = 0) {
    ItemState state;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    state.scale = UiScale();
    state.drawList = window->DrawList;
    state.id = window->GetID(id);
    state.disabled = (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
    const ImRect bb = ToImRect(rect);
    state.added = ImGui::ItemAdd(bb, state.id);
    if (state.added) {
        state.pressed = ImGui::ButtonBehavior(bb, state.id, &state.hovered, &state.held, flags);
        state.focused = ImGui::IsItemFocused();
        state.showFocus = state.focused && GImGui->NavCursorVisible;
    }
    if (state.disabled) {
        state.pressed = false;
    }
    state.hoverT = detail::Anim(state.id ^ 0x1B873593u, (state.hovered && !state.disabled) ? 1.0f : 0.0f);
    state.pressT = detail::Anim(state.id ^ 0xCC9E2D51u, state.held && !state.disabled ? 1.0f : 0.0f);
    return state;
}

ImU32 Dimmed(ImU32 color, float dim) { return detail::WithAlpha(color, dim); }

ImU32 PressDarken(ImU32 color) { return detail::Mix(color, IM_COL32(0, 0, 0, 255), 0.08f); }

} // namespace

bool TabButton(const char* id, const char* label, Icon icon, bool selected, const Rect& rect) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }
    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;

    ImU32 background = 0;
    if (selected) {
        ImU32 base = detail::Mix(color::kAccent, color::kAccentHover, std::max(state.hoverT * 0.45f, state.pressT));
        background = Dimmed(base, dim);
    } else {
        const float fill = state.hoverT;
        ImU32 base = detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.pressT);
        background = detail::WithAlpha(base, std::min(1.0f, fill) * dim);
        if (state.pressT > 0.0f) {
            background = Dimmed(detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.pressT), dim);
        }
    }
    if (background != 0) {
        state.drawList->AddRectFilled(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), background,
                                      radius);
    }

    const ImU32 foreground =
        selected ? Dimmed(color::kOnAccent, dim)
                 : Dimmed(detail::Mix(color::kTextVariant, color::kText, state.hoverT), dim);

    const float padX = 12.0f * s;
    const float iconSize = 18.0f * s;
    const float gap = 8.0f * s;
    const ImVec2 iconCenter(rect.x + padX + iconSize * 0.5f, rect.y + rect.h * 0.5f);
    DrawIcon(state.drawList, icon, iconCenter, iconSize, foreground, 1.5f * s);

    const float textX = rect.x + padX + iconSize + gap;
    const float available = std::max(0.0f, rect.x + rect.w - padX - textX);
    const float fontPx = 13.0f * s;
    const std::string shown = detail::FitText(fonts.label, fontPx, label, available);
    const ImVec2 textSize = fonts.label->CalcTextSizeA(fontPx, FLT_MAX, 0.0f, shown.c_str());
    detail::DrawText(state.drawList, fonts.label, fontPx,
                     ImVec2(textX, rect.y + (rect.h - textSize.y) * 0.5f), foreground, shown.c_str());

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return state.pressed;
}

bool ActionButton(const char* id, const char* label, ButtonVariant variant, const Rect& rect) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }
    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;
    const float border = std::max(1.0f, std::round(s));

    ImU32 fill = 0;
    ImU32 borderColor = 0;
    ImU32 textColor = 0;
    switch (variant) {
        case ButtonVariant::Primary: {
            ImU32 base = detail::Mix(color::kAccent, color::kAccentHover, state.hoverT);
            fill = state.held ? PressDarken(base) : base;
            textColor = color::kOnAccent;
            break;
        }
        case ButtonVariant::Secondary: {
            ImU32 base = detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.hoverT);
            fill = state.held ? PressDarken(base) : base;
            borderColor = detail::Mix(color::kOutlineVariant, color::kBorderHover, state.hoverT);
            textColor = color::kText;
            break;
        }
        case ButtonVariant::Destructive: {
            ImU32 hovered = detail::Mix(color::kErrorContainer, IM_COL32(0xFF, 0xFF, 0xFF, 255), 0.10f);
            ImU32 base = detail::Mix(color::kErrorContainer, hovered, state.hoverT);
            fill = state.held ? PressDarken(base) : base;
            textColor = color::kOnErrorContainer;
            break;
        }
    }
    fill = Dimmed(fill, dim);
    textColor = Dimmed(textColor, dim);
    state.drawList->AddRectFilled(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), fill, radius);
    if (borderColor != 0 && variant == ButtonVariant::Secondary) {
        state.drawList->AddRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h),
                                Dimmed(borderColor, dim), radius, 0, border);
    }

    const float fontPx = 13.0f * s;
    const float padX = 10.0f * s;
    const std::string shown = detail::FitText(fonts.label, fontPx, label, std::max(0.0f, rect.w - 2.0f * padX));
    detail::DrawTextCentered(state.drawList, fonts.label, fontPx, rect, textColor, shown.c_str());

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return state.pressed;
}

bool IconButton(const char* id, Icon icon, const Rect& rect, const char* tooltip) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;
    const float border = std::max(1.0f, std::round(s));

    ImU32 base = detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.hoverT);
    const ImU32 fill = Dimmed(state.held ? PressDarken(base) : base, dim);
    ImU32 edge = detail::Mix(color::kOutlineVariant, color::kBorderHover, state.hoverT);
    if (state.held) {
        edge = PressDarken(edge);
    }
    state.drawList->AddRectFilled(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), fill, radius);
    state.drawList->AddRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), Dimmed(edge, dim), radius,
                            0, border);

    const ImU32 foreground = Dimmed(detail::Mix(color::kTextVariant, color::kText, state.hoverT), dim);
    DrawIcon(state.drawList, icon, ImVec2(rect.x + rect.w * 0.5f, rect.y + rect.h * 0.5f), 18.0f * s, foreground,
             1.6f * s);

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        if (tooltip != nullptr && tooltip[0] != '\0' &&
            ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort | ImGuiHoveredFlags_AllowWhenDisabled)) {
            ImGui::SetTooltip("%s", tooltip);
        }
    }
    return state.pressed;
}

} // namespace aegis::widgets
