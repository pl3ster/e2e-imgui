#include "aegis/icons.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace aegis {

namespace {

ImVec2 At(ImVec2 center, float half, float x, float y) { return ImVec2(center.x + x * half, center.y + y * half); }

void Stroke(ImDrawList* drawList, ImVec2 center, float half, ImU32 color, float stroke, std::initializer_list<ImVec2> points) {
    ImVec2 previous;
    bool hasPrevious = false;
    for (const ImVec2& point : points) {
        if (hasPrevious) {
            drawList->AddLine(At(center, half, previous.x, previous.y), At(center, half, point.x, point.y), color, stroke);
        }
        previous = point;
        hasPrevious = true;
    }
}

} // namespace

void DrawIcon(ImDrawList* drawList, Icon icon, ImVec2 center, float size, ImU32 color, float stroke) {
    if (drawList == nullptr || size <= 0.0f) {
        return;
    }
    const float half = size * 0.5f;
    const float thickness = std::max(1.0f, stroke);

    switch (icon) {
        case Icon::Terminal: {
            drawList->AddRect(At(center, half, -0.44f, -0.36f), At(center, half, 0.44f, 0.36f), color, half * 0.16f, 0,
                              thickness);
            Stroke(drawList, center, half, color, thickness,
                   {ImVec2(-0.24f, -0.14f), ImVec2(-0.06f, 0.00f), ImVec2(-0.24f, 0.14f)});
            drawList->AddLine(At(center, half, 0.04f, 0.17f), At(center, half, 0.26f, 0.17f), color, thickness);
            break;
        }
        case Icon::Aim: {
            drawList->AddCircle(center, half * 0.36f, color, 20, thickness);
            drawList->AddLine(At(center, half, -0.48f, 0.0f), At(center, half, -0.20f, 0.0f), color, thickness);
            drawList->AddLine(At(center, half, 0.20f, 0.0f), At(center, half, 0.48f, 0.0f), color, thickness);
            drawList->AddLine(At(center, half, 0.0f, -0.48f), At(center, half, 0.0f, -0.20f), color, thickness);
            drawList->AddLine(At(center, half, 0.0f, 0.20f), At(center, half, 0.0f, 0.48f), color, thickness);
            break;
        }
        case Icon::Visuals: {
            constexpr int kSegments = 10;
            ImVec2 prevTop = At(center, half, -0.48f, -0.02f);
            ImVec2 prevBottom = At(center, half, -0.48f, 0.02f);
            for (int i = 1; i <= kSegments; ++i) {
                const float t = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(kSegments);
                const float y = 0.30f * (1.0f - t * t);
                const ImVec2 top = At(center, half, t * 0.48f, -y);
                const ImVec2 bottom = At(center, half, t * 0.48f, y);
                drawList->AddLine(prevTop, top, color, thickness);
                drawList->AddLine(prevBottom, bottom, color, thickness);
                prevTop = top;
                prevBottom = bottom;
            }
            drawList->AddCircleFilled(center, half * 0.15f, color, 12);
            break;
        }
        case Icon::Misc: {
            const float ys[3] = {-0.30f, 0.0f, 0.30f};
            const float knobs[3] = {-0.16f, 0.20f, -0.04f};
            for (int i = 0; i < 3; ++i) {
                drawList->AddLine(At(center, half, -0.44f, ys[i]), At(center, half, 0.44f, ys[i]), color, thickness);
                drawList->AddCircleFilled(At(center, half, knobs[i], ys[i]), half * 0.12f, color, 10);
            }
            break;
        }
        case Icon::Config: {
            drawList->AddRect(At(center, half, -0.38f, -0.38f), At(center, half, 0.38f, 0.38f), color, half * 0.10f, 0,
                              thickness);
            drawList->AddLine(At(center, half, -0.16f, -0.38f), At(center, half, -0.16f, -0.12f), color, thickness);
            drawList->AddLine(At(center, half, -0.16f, -0.38f), At(center, half, 0.22f, -0.38f), color, thickness);
            drawList->AddLine(At(center, half, 0.22f, -0.38f), At(center, half, 0.22f, -0.12f), color, thickness);
            drawList->AddRect(At(center, half, -0.22f, 0.06f), At(center, half, 0.22f, 0.38f), color, 0.0f, 0, thickness);
            break;
        }
        case Icon::Close: {
            drawList->AddLine(At(center, half, -0.34f, -0.34f), At(center, half, 0.34f, 0.34f), color, thickness);
            drawList->AddLine(At(center, half, -0.34f, 0.34f), At(center, half, 0.34f, -0.34f), color, thickness);
            break;
        }
        case Icon::ChevronDown: {
            Stroke(drawList, center, half, color, thickness,
                   {ImVec2(-0.34f, -0.16f), ImVec2(0.0f, 0.18f), ImVec2(0.34f, -0.16f)});
            break;
        }
    }
}

} // namespace aegis
