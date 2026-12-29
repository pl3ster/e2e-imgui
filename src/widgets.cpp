#include "aegis/widgets.hpp"

#include "aegis/theme.hpp"
#include "draw.hpp"

#include <imgui_internal.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <limits>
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

ItemState BeginItem(const char* id, const Rect& rect, ImGuiButtonFlags flags = 0, bool forceDisabled = false) {
    ItemState state;
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    state.scale = UiScale();
    state.drawList = window->DrawList;
    state.id = window->GetID(id);
    state.disabled = forceDisabled || (GImGui->CurrentItemFlags & ImGuiItemFlags_Disabled) != 0;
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
    const float fontPx = LabelFontPx();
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

    const float fontPx = LabelFontPx();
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

bool KeycapButton(const char* id, const Rect& rect, bool capturing, const char* label) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }
    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;
    const float border = std::max(1.0f, std::round(s));

    ImU32 base = detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.hoverT);
    if (state.held) {
        base = PressDarken(base);
    }
    const ImU32 fill = Dimmed(base, dim);
    const ImU32 edge = Dimmed(capturing ? color::kAccent : detail::Mix(color::kOutlineVariant, color::kBorderHover, state.hoverT),
                              dim);
    state.drawList->AddRectFilled(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), fill, radius);
    state.drawList->AddRect(ImVec2(rect.x, rect.y), ImVec2(rect.x + rect.w, rect.y + rect.h), edge, radius, 0, border);

    const float fontPx = MonoStrongFontPx();
    const ImU32 textColor =
        Dimmed(capturing ? color::kAccent : detail::Mix(color::kTextVariant, color::kText, state.hoverT), dim);
    const std::string shown = detail::FitText(fonts.monoStrong, fontPx, label != nullptr ? label : "",
                                              std::max(0.0f, rect.w - 10.0f * s));
    detail::DrawTextCentered(state.drawList, fonts.monoStrong, fontPx, rect, textColor, shown.c_str());

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return state.pressed;
}

float ToggleRowHeight(ToggleRowStyle style, bool hasDescription) {
    const float logical = style == ToggleRowStyle::Plain ? 28.0f : (hasDescription ? 54.0f : 38.0f);
    return static_cast<float>(std::llround(static_cast<double>(logical) * static_cast<double>(UiScale())));
}

bool ToggleRow(const char* id, const char* label, const char* description, bool* value, const Rect& rect,
               ToggleRowStyle style, bool disabled) {
    ItemState state = BeginItem(id, rect, 0, disabled);
    if (!state.added) {
        return false;
    }

    bool changed = false;
    if (state.pressed && !state.disabled && value != nullptr) {
        *value = !*value;
        changed = true;
        ImGui::MarkItemEdited(state.id);
    }

    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;
    const float border = std::max(1.0f, std::round(s));
    const bool card = style == ToggleRowStyle::Card;
    const float padX = (card ? 12.0f : 8.0f) * s;
    const float padY = (card ? 8.0f : 4.0f) * s;
    const ImVec2 minimum(rect.x, rect.y);
    const ImVec2 maximum(rect.x + rect.w, rect.y + rect.h);

    if (card) {
        const ImU32 hoverFill = IM_COL32(0x20, 0x26, 0x2A, 0xFF);
        ImU32 fill = detail::Mix(color::kSurface, hoverFill, state.hoverT);
        fill = state.held ? PressDarken(fill) : fill;
        ImU32 edge = detail::Mix(color::kOutlineVariant, color::kBorderHover, state.hoverT);
        if (state.held) {
            edge = PressDarken(edge);
        }
        state.drawList->AddRectFilled(minimum, maximum, Dimmed(fill, dim), radius);
        state.drawList->AddRect(minimum, maximum, Dimmed(edge, dim), radius, 0, border);
    } else if (state.hoverT > 0.001f) {
        state.drawList->AddRectFilled(minimum, maximum, detail::WithAlpha(color::kSurfaceHigh, state.hoverT * dim),
                                      radius);
    }

    const float trackW = 36.0f * s;
    const float trackH = 20.0f * s;
    const float thumb = 14.0f * s;
    const float trackX = rect.x + rect.w - padX - trackW;
    const float trackY = rect.y + (rect.h - trackH) * 0.5f;
    const bool on = value != nullptr && *value;
    const float onT = detail::Anim(state.id ^ 0x4F1BBCDCu, on ? 1.0f : 0.0f);

    const ImVec2 trackMin(trackX, trackY);
    const ImVec2 trackMax(trackX + trackW, trackY + trackH);
    state.drawList->AddRectFilled(trackMin, trackMax, Dimmed(detail::Mix(color::kSurfaceHighest, color::kAccent, onT), dim),
                                  trackH * 0.5f);
    state.drawList->AddRect(trackMin, trackMax, Dimmed(detail::Mix(color::kTrackBorder, color::kAccent, onT), dim),
                            trackH * 0.5f, 0, std::max(1.0f, std::round(s)));

    // Off thumb sits 2 px from the track edge, on thumb 16 px from it (reference HTML).
    const float thumbX = trackX + (2.0f + 14.0f * onT) * s;
    const float thumbY = trackY + 3.0f * s;
    state.drawList->AddRectFilled(ImVec2(thumbX, thumbY), ImVec2(thumbX + thumb, thumbY + thumb),
                                  Dimmed(detail::Mix(color::kTextVariant, color::kOnAccent, onT), dim), thumb * 0.5f);

    const float labelX = rect.x + padX;
    const float textWidth = std::max(0.0f, trackX - 8.0f * s - labelX);
    const float labelPx = BodyFontPx();
    const float descPx = BodySmallFontPx();
    const float labelLineH = 18.0f * s;
    const float descLineH = 16.0f * s;
    const float lineGap = 2.0f * s;
    const bool hasDescription = description != nullptr && description[0] != '\0';
    const ImU32 labelColor = Dimmed(color::kText, dim);

    if (card && hasDescription) {
        const float blockH = labelLineH + lineGap + descLineH;
        const float blockTop = rect.y + (rect.h - blockH) * 0.5f;
        const std::string shownLabel = detail::FitText(fonts.body, labelPx, label, textWidth);
        const std::string shownDescription = detail::FitText(fonts.bodySmall, descPx, description, textWidth);
        detail::DrawText(state.drawList, fonts.body, labelPx,
                         ImVec2(labelX, blockTop + (labelLineH - labelPx) * 0.5f), labelColor, shownLabel.c_str());
        detail::DrawText(state.drawList, fonts.bodySmall, descPx,
                         ImVec2(labelX, blockTop + labelLineH + lineGap + (descLineH - descPx) * 0.5f),
                         Dimmed(color::kTextVariant, dim), shownDescription.c_str());
    } else {
        const float contentTop = card ? rect.y + border + padY : rect.y;
        const float contentH = card ? rect.h - 2.0f * (border + padY) : rect.h;
        const float lineTop = contentTop + (contentH - labelLineH) * 0.5f;
        const std::string shownLabel = detail::FitText(fonts.body, labelPx, label, textWidth);
        detail::DrawText(state.drawList, fonts.body, labelPx,
                         ImVec2(labelX, lineTop + (labelLineH - labelPx) * 0.5f), labelColor, shownLabel.c_str());
    }

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return changed;
}

bool SliderRow(const char* id, const char* label, float* value, float min, float max, float step, const char* format,
               const char* suffix, const Rect& rect) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }

    float lo = min;
    float hi = max;
    if (!std::isfinite(lo) || !std::isfinite(hi)) {
        lo = 0.0f;
        hi = 1.0f;
    }
    if (hi < lo) {
        std::swap(lo, hi);
    }
    const float range = hi - lo;
    const float stp = (std::isfinite(step) && step > 0.0f) ? step : (range > 0.0f ? range : 1.0f);

    const auto snap = [&](float raw) {
        if (range <= 0.0f) {
            return lo;
        }
        float clamped = raw;
        if (std::isnan(clamped) || clamped <= lo) {
            clamped = lo;
        } else if (clamped >= hi) {
            clamped = hi;
        }
        const double index = std::floor((static_cast<double>(clamped) - lo) / stp + 0.5 + 1e-6);
        double snapped = static_cast<double>(lo) + index * stp;
        if (snapped > hi) {
            snapped = hi;
        }
        if (snapped < lo) {
            snapped = lo;
        }
        return static_cast<float>(snapped);
    };

    bool changed = false;
    const auto assign = [&](float next) {
        if (value == nullptr) {
            return;
        }
        if (!std::isfinite(*value) || next != *value) {
            *value = next;
            changed = true;
            ImGui::MarkItemEdited(state.id);
        }
    };

    if (!state.disabled && value != nullptr) {
        assign(snap(*value));
    }

    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float padX = 8.0f * s;
    const float padY = 4.0f * s;
    const float trackH = 6.0f * s;
    const float thumbRadius = 6.0f * s;
    const float trackX = rect.x + padX;
    const float trackW = std::max(0.0f, rect.w - 2.0f * padX);
    const float trackY = rect.y + rect.h - padY - trackH;
    const float mapStart = trackX + thumbRadius;
    const float mapEnd = trackX + trackW - thumbRadius;

    if (!state.disabled && value != nullptr) {
        if ((state.held || state.pressed) && range > 0.0f) {
            const float mouseX = ImGui::GetIO().MousePos.x;
            const float fraction = mapEnd > mapStart ? std::clamp((mouseX - mapStart) / (mapEnd - mapStart), 0.0f, 1.0f)
                                                     : 0.0f;
            assign(snap(lo + fraction * range));
        }
        if (state.focused && range > 0.0f && !state.held) {
            // Sliders own the arrow and Home/End keys while focused so ImGui navigation does not move focus
            // away when a user is stepping the value with the keyboard.
            ImGui::SetKeyOwner(ImGuiKey_UpArrow, state.id);
            ImGui::SetKeyOwner(ImGuiKey_DownArrow, state.id);
            ImGui::SetKeyOwner(ImGuiKey_LeftArrow, state.id);
            ImGui::SetKeyOwner(ImGuiKey_RightArrow, state.id);
            ImGui::SetKeyOwner(ImGuiKey_Home, state.id);
            ImGui::SetKeyOwner(ImGuiKey_End, state.id);
            float next = *value;
            bool touched = false;
            if (ImGui::IsKeyPressed(ImGuiKey_Home, false)) {
                next = lo;
                touched = true;
            } else if (ImGui::IsKeyPressed(ImGuiKey_End, false)) {
                next = hi;
                touched = true;
            } else {
                if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) || ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) {
                    next += stp;
                    touched = true;
                }
                if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true) || ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) {
                    next -= stp;
                    touched = true;
                }
            }
            if (touched) {
                assign(snap(next));
            }
        }
    }

    const float current = value != nullptr && std::isfinite(*value) ? *value : lo;
    const float fraction = range > 0.0f ? std::clamp((current - lo) / range, 0.0f, 1.0f) : 0.0f;

    const float labelPx = BodyFontPx();
    const float monoPx = MonoFontPx();
    const float lineH = 18.0f * s;

    char number[32] = {};
    std::snprintf(number, sizeof(number), format != nullptr ? format : "%.1f", static_cast<double>(current));
    const std::string valueText = std::string(number) + (suffix != nullptr ? suffix : "");
    const float valueWidth = detail::TextWidth(fonts.mono, monoPx, valueText.c_str());
    const Rect valueRect{rect.x + padX, rect.y + padY, std::max(0.0f, rect.w - 2.0f * padX), lineH};
    const float labelMaxWidth = std::max(0.0f, valueRect.w - valueWidth - 8.0f * s);
    const std::string shownLabel = detail::FitText(fonts.body, labelPx, label != nullptr ? label : "", labelMaxWidth);
    detail::DrawText(state.drawList, fonts.body, labelPx,
                     ImVec2(rect.x + padX, rect.y + padY + (lineH - labelPx) * 0.5f), Dimmed(color::kText, dim),
                     shownLabel.c_str());
    detail::DrawTextRight(state.drawList, fonts.mono, monoPx, valueRect, Dimmed(color::kAccent, dim),
                          valueText.c_str());

    const ImVec2 trackMin(trackX, trackY);
    const ImVec2 trackMax(trackX + trackW, trackY + trackH);
    // The reference keeps the whole track neutral and uses cyan only for the thumb and value.
    state.drawList->AddRectFilled(trackMin, trackMax, Dimmed(color::kSurfaceHighest, dim), trackH * 0.5f);

    const float thumbX = mapStart + fraction * std::max(0.0f, mapEnd - mapStart);
    const ImVec2 thumbCenter(thumbX, trackY + trackH * 0.5f);
    const float visualRadius = (state.hovered || state.held || state.pressed ? 7.0f : 6.0f) * s;
    state.drawList->AddCircleFilled(thumbCenter, visualRadius + 2.0f * s, Dimmed(color::kSurfaceLow, dim), 24);
    state.drawList->AddCircleFilled(thumbCenter, visualRadius, Dimmed(color::kAccent, dim), 24);

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, 6.0f * s, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }
    return changed;
}

Rect ProfilePopupBounds(const Rect& selectRect, int itemCount) {
    const float s = UiScale();
    const float pad = std::round(6.0f * s);
    const float gap = std::round(4.0f * s);
    const float itemHeight = std::round(28.0f * s);
    const int count = std::max(0, itemCount);
    return Rect{selectRect.x, selectRect.y + selectRect.h + gap, selectRect.w,
                pad * 2.0f + itemHeight * static_cast<float>(count)};
}

Rect ProfilePopupItemRect(const Rect& selectRect, int itemIndex) {
    const float s = UiScale();
    const float pad = std::round(6.0f * s);
    const float gap = std::round(4.0f * s);
    const float itemHeight = std::round(28.0f * s);
    return Rect{selectRect.x + pad, selectRect.y + selectRect.h + gap + pad + itemHeight * static_cast<float>(itemIndex),
                std::max(0.0f, selectRect.w - 2.0f * pad), itemHeight};
}

bool ProfileSelect(const char* id, const Rect& rect, int* current, const char* const* items, int itemCount,
                   bool* popupOpen, int* highlight) {
    ItemState state = BeginItem(id, rect);
    if (!state.added) {
        return false;
    }

    const Fonts& fonts = GetFonts();
    const float s = state.scale;
    const float dim = state.disabled ? 0.45f : 1.0f;
    const float radius = 6.0f * s;
    const float border = std::max(1.0f, std::round(s));
    const int count = std::max(0, itemCount);
    const int currentIndex = (current != nullptr && count > 0) ? std::clamp(*current, 0, count - 1) : 0;
    bool open = popupOpen != nullptr && *popupOpen;
    int highlighted = highlight != nullptr ? *highlight : currentIndex;
    highlighted = count > 0 ? std::clamp(highlighted, 0, count - 1) : 0;
    bool changed = false;

    ImGui::PushID(id);
    const ImGuiID popupId = ImGui::GetID("profile_popup");
    if (state.pressed && !state.disabled) {
        if (open) {
            ImGui::ClosePopupToLevel(0, true);
            open = false;
        } else {
            ImGui::OpenPopup(popupId);
            open = true;
            highlighted = currentIndex;
        }
    }

    const ImVec2 minimum(rect.x, rect.y);
    const ImVec2 maximum(rect.x + rect.w, rect.y + rect.h);
    ImU32 base = detail::Mix(color::kSurfaceHigh, color::kSurfaceHighest, state.hoverT);
    if (state.held) {
        base = PressDarken(base);
    }
    const ImU32 edge = open ? color::kAccent : detail::Mix(color::kOutlineVariant, color::kBorderHover, state.hoverT);
    state.drawList->AddRectFilled(minimum, maximum, Dimmed(base, dim), radius);
    state.drawList->AddRect(minimum, maximum, Dimmed(edge, dim), radius, 0, border);

    const float padX = 8.0f * s;
    const float iconSize = 14.0f * s;
    const float iconGap = 6.0f * s;
    const float monoPx = MonoFontPx();
    const float textMax = std::max(0.0f, rect.w - 2.0f * padX - iconSize - iconGap);
    const char* rawCurrent = (count > 0 && items != nullptr && items[currentIndex] != nullptr) ? items[currentIndex] : "";
    const std::string shown = detail::FitText(fonts.mono, monoPx, rawCurrent, textMax);
    const ImVec2 shownSize = fonts.mono->CalcTextSizeA(monoPx, FLT_MAX, 0.0f, shown.c_str());
    detail::DrawText(state.drawList, fonts.mono, monoPx,
                     ImVec2(rect.x + padX, rect.y + (rect.h - shownSize.y) * 0.5f), Dimmed(color::kAccent, dim),
                     shown.c_str());
    const ImVec2 chevronCenter(rect.x + rect.w - padX - iconSize * 0.5f, rect.y + rect.h * 0.5f);
    DrawIcon(state.drawList, Icon::ChevronDown, chevronCenter, iconSize,
             Dimmed(detail::Mix(color::kTextVariant, color::kText, state.hoverT), dim), 1.5f * s);

    if (state.showFocus) {
        detail::DrawFocusRing(state.drawList, rect, radius, s);
    }
    if (state.hovered && !state.disabled) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    }

    if (count > 0) {
        const Rect bounds = ProfilePopupBounds(rect, count);
        PushMenuStyle();
        ImGui::SetNextWindowPos(ImVec2(bounds.x, bounds.y));
        ImGui::SetNextWindowSize(ImVec2(bounds.w, bounds.h));
        const ImGuiWindowFlags popupFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                                            ImGuiWindowFlags_NoNav;
        if (ImGui::BeginPopup("profile_popup", popupFlags)) {
            open = true;
            ImDrawList* popupDrawList = ImGui::GetWindowDrawList();
            bool closePopup = false;
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                closePopup = true;
            } else {
                if (ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)) {
                    highlighted = (highlighted + 1) % count;
                }
                if (ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)) {
                    highlighted = (highlighted + count - 1) % count;
                }
            }

            int pressedIndex = -1;
            const float itemPadX = 6.0f * s;
            for (int i = 0; i < count; ++i) {
                const Rect itemRect = ProfilePopupItemRect(rect, i);
                const ImGuiID itemId = ImGui::GetID(("profile_item_" + std::to_string(i)).c_str());
                const ImRect bb(ImVec2(itemRect.x, itemRect.y), ImVec2(itemRect.x + itemRect.w, itemRect.y + itemRect.h));
                if (!ImGui::ItemAdd(bb, itemId)) {
                    continue;
                }
                bool hovered = false;
                bool held = false;
                const bool pressed = ImGui::ButtonBehavior(bb, itemId, &hovered, &held);
                if (hovered) {
                    highlighted = i;
                }
                const bool isCurrent = i == currentIndex;
                if (hovered || held || i == highlighted) {
                    popupDrawList->AddRectFilled(bb.Min, bb.Max, color::kSurfaceHighest, 4.0f * s);
                }
                const char* rawItem = (items != nullptr && items[i] != nullptr) ? items[i] : "";
                const std::string shownItem =
                    detail::FitText(fonts.mono, monoPx, rawItem, std::max(0.0f, itemRect.w - 2.0f * itemPadX));
                const ImVec2 itemSize = fonts.mono->CalcTextSizeA(monoPx, FLT_MAX, 0.0f, shownItem.c_str());
                detail::DrawText(popupDrawList, fonts.mono, monoPx,
                                 ImVec2(itemRect.x + itemPadX, itemRect.y + (itemRect.h - itemSize.y) * 0.5f),
                                 isCurrent ? color::kAccent : color::kText, shownItem.c_str());
                if (pressed) {
                    pressedIndex = i;
                }
            }

            const bool enter = ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                               ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false);
            if (pressedIndex < 0 && enter && highlighted >= 0 && highlighted < count) {
                pressedIndex = highlighted;
            }
            if (pressedIndex >= 0 && pressedIndex < count) {
                if (pressedIndex != currentIndex) {
                    if (current != nullptr) {
                        *current = pressedIndex;
                    }
                    changed = true;
                }
                highlighted = pressedIndex;
                closePopup = true;
            }
            if (closePopup) {
                ImGui::CloseCurrentPopup();
                open = false;
            }
            ImGui::EndPopup();
        } else {
            open = false;
        }
        PopMenuStyle();
    } else {
        open = false;
    }

    ImGui::PopID();
    if (popupOpen != nullptr) {
        *popupOpen = open;
    }
    if (highlight != nullptr) {
        *highlight = highlighted;
    }
    return changed;
}

} // namespace aegis::widgets
