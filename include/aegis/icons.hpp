#pragma once

#include <imgui.h>

namespace aegis {

enum class Icon { Terminal, Aim, Visuals, Misc, Config, Close, ChevronDown };

// Draws a custom vector icon centered at `center` in a square of `size` pixels.
void DrawIcon(ImDrawList* drawList, Icon icon, ImVec2 center, float size, ImU32 color, float stroke);

} // namespace aegis
