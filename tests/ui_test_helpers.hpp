#pragma once

#include "ui_harness.hpp"

#include <functional>

struct ClickTrace {
    bool hover = false;
    bool press = false;
    bool release = false;
    bool after = false;
};

inline ClickTrace ClickWidget(UiHarness& harness, ImVec2 point, const std::function<bool()>& draw,
                              float dt = 1.0f / 60.0f) {
    ClickTrace trace;
    // The first frame creates the full-viewport harness window; ImGui resolves hover on the next frame.
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { draw(); }, dt);
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { trace.hover = draw(); }, dt);
    harness.mouseTo(point);
    harness.mouseButton(true);
    harness.frame([&](ImDrawList*) { trace.press = draw(); }, dt);
    harness.mouseTo(point);
    harness.mouseButton(false);
    harness.frame([&](ImDrawList*) { trace.release = draw(); }, dt);
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { trace.after = draw(); }, dt);
    return trace;
}
