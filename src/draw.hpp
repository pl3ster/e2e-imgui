#pragma once

#include <imgui.h>
#include <imgui_internal.h>

#include <string>

#include "aegis/layout.hpp"

namespace aegis::detail {

inline ImU32 WithAlpha(ImU32 color, float alpha) {
    const float clamped = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
    const ImU32 a = static_cast<ImU32>(static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFFu) * clamped + 0.5f);
    return (color & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

inline ImU32 Mix(ImU32 first, ImU32 second, float amount) {
    const float t = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
    const auto channel = [t](ImU32 a, ImU32 b, int shift) {
        const float ca = static_cast<float>((a >> shift) & 0xFFu);
        const float cb = static_cast<float>((b >> shift) & 0xFFu);
        return static_cast<ImU32>(ca + (cb - ca) * t + 0.5f);
    };
    return IM_COL32(channel(first, second, IM_COL32_R_SHIFT), channel(first, second, IM_COL32_G_SHIFT),
                    channel(first, second, IM_COL32_B_SHIFT), channel(first, second, IM_COL32_A_SHIFT));
}

float Anim(ImGuiID id, float target, float speed = 30.0f);

float TextWidth(ImFont* font, float px, const char* text, const char* end = nullptr);

std::string FitText(ImFont* font, float px, const char* text, float maxWidth);

void DrawText(ImDrawList* drawList, ImFont* font, float px, ImVec2 pos, ImU32 color, const char* text,
              const char* end = nullptr);

float DrawTrackedText(ImDrawList* drawList, ImFont* font, float px, ImVec2 pos, ImU32 color, const char* text,
                      float tracking);

void DrawFocusRing(ImDrawList* drawList, const Rect& rect, float radius, float scale);

void DrawTextCentered(ImDrawList* drawList, ImFont* font, float px, const Rect& rect, ImU32 color, const char* text);

void DrawTextRight(ImDrawList* drawList, ImFont* font, float px, const Rect& rect, ImU32 color, const char* text);

} // namespace aegis::detail
