#pragma once

#include <imgui.h>

#include <algorithm>

namespace demo {

// Preview staging only: a 1 px dot mat matching the Stitch presentation canvas.
inline void DrawPreviewBackdrop(ImDrawList* drawList, float width, float height, float scale) {
    if (drawList == nullptr || scale <= 0.0f) {
        return;
    }
    const float spacing = 24.0f * scale;
    const float radius = std::max(1.0f, scale);
    const ImU32 dotColor = IM_COL32(0x3E, 0x48, 0x4F, 51); // outlineVariant at 20% alpha
    for (float y = spacing * 0.5f; y < height; y += spacing) {
        for (float x = spacing * 0.5f; x < width; x += spacing) {
            drawList->AddCircleFilled(ImVec2(x, y), radius, dotColor, 8);
        }
    }
}

} // namespace demo
