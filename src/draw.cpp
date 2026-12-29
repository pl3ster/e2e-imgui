#include "draw.hpp"

#include "aegis/theme.hpp"

#include <cfloat>
#include <cmath>
#include <cstring>
#include <unordered_map>

namespace aegis::detail {

float Anim(ImGuiID id, float target, float speed) {
    static std::unordered_map<ImGuiID, float> values;
    if (target < 0.0f) {
        target = 0.0f;
    } else if (target > 1.0f) {
        target = 1.0f;
    }
    float& value = values[id];
    const float dt = ImClamp(ImGui::GetIO().DeltaTime, 0.0f, 0.1f);
    value = ImLerp(value, target, 1.0f - std::exp(-speed * dt));
    if (dt <= 0.0f) {
        value = target;
    }
    return value;
}

float TextWidth(ImFont* font, float px, const char* text, const char* end) {
    if (font == nullptr || text == nullptr || *text == '\0') {
        return 0.0f;
    }
    if (end == nullptr) {
        end = text + std::strlen(text);
    }
    if (end <= text) {
        return 0.0f;
    }
    return font->CalcTextSizeA(px, FLT_MAX, 0.0f, text, end).x;
}

std::string FitText(ImFont* font, float px, const char* text, float maxWidth) {
    if (font == nullptr || text == nullptr || *text == '\0' || maxWidth <= 0.0f) {
        return {};
    }
    const char* end = text + std::strlen(text);
    if (TextWidth(font, px, text, end) <= maxWidth) {
        return std::string(text, end);
    }

    constexpr const char* kEllipsis = "...";
    const float ellipsisWidth = TextWidth(font, px, kEllipsis);
    if (maxWidth < ellipsisWidth) {
        return {};
    }

    const char* bestEnd = text;
    const char* cursor = text;
    while (cursor < end) {
        unsigned int codepoint = 0;
        const int bytes = ImTextCharFromUtf8(&codepoint, cursor, end);
        if (bytes <= 0) {
            break;
        }
        const char* next = cursor + bytes;
        if (TextWidth(font, px, text, next) + ellipsisWidth <= maxWidth) {
            bestEnd = next;
        } else {
            break;
        }
        cursor = next;
    }

    std::string prefix(text, bestEnd);
    while (!prefix.empty() && prefix.back() == ' ') {
        prefix.pop_back();
    }
    return prefix + kEllipsis;
}

void DrawText(ImDrawList* drawList, ImFont* font, float px, ImVec2 pos, ImU32 color, const char* text,
              const char* end) {
    if (drawList == nullptr || font == nullptr || text == nullptr || *text == '\0') {
        return;
    }
    drawList->AddText(font, px, pos, color, text, end);
}

float DrawTrackedText(ImDrawList* drawList, ImFont* font, float px, ImVec2 pos, ImU32 color, const char* text,
                      float tracking) {
    if (drawList == nullptr || font == nullptr || text == nullptr || *text == '\0') {
        return 0.0f;
    }
    const char* cursor = text;
    const char* end = text + std::strlen(text);
    float x = pos.x;
    while (cursor < end) {
        unsigned int codepoint = 0;
        const int bytes = ImTextCharFromUtf8(&codepoint, cursor, end);
        if (bytes <= 0) {
            break;
        }
        const char* next = cursor + bytes;
        drawList->AddText(font, px, ImVec2(x, pos.y), color, cursor, next);
        x += TextWidth(font, px, cursor, next) + tracking;
        cursor = next;
    }
    return x - tracking - pos.x;
}

void DrawFocusRing(ImDrawList* drawList, const Rect& rect, float radius, float scale) {
    const float offset = 2.0f * scale;
    const float thickness = std::max(1.0f, std::round(scale));
    drawList->AddRect(ImVec2(rect.x - offset, rect.y - offset), ImVec2(rect.x + rect.w + offset, rect.y + rect.h + offset),
                      color::kAccent, radius + offset, 0, thickness);
}

void DrawTextCentered(ImDrawList* drawList, ImFont* font, float px, const Rect& rect, ImU32 color, const char* text) {
    if (font == nullptr || text == nullptr || *text == '\0') {
        return;
    }
    const ImVec2 size = font->CalcTextSizeA(px, FLT_MAX, 0.0f, text);
    const ImVec2 pos(rect.x + (rect.w - size.x) * 0.5f, rect.y + (rect.h - size.y) * 0.5f);
    drawList->AddText(font, px, pos, color, text);
}

void DrawTextRight(ImDrawList* drawList, ImFont* font, float px, const Rect& rect, ImU32 color, const char* text) {
    if (font == nullptr || text == nullptr || *text == '\0') {
        return;
    }
    const ImVec2 size = font->CalcTextSizeA(px, FLT_MAX, 0.0f, text);
    const ImVec2 pos(rect.x + rect.w - size.x, rect.y + (rect.h - size.y) * 0.5f);
    drawList->AddText(font, px, pos, color, text);
}

} // namespace aegis::detail
