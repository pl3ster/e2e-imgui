#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ui_test_helpers.hpp"

#include "aegis/theme.hpp"
#include "aegis/widgets.hpp"

#include <cmath>
#include <functional>
#include <limits>

namespace {

using Catch::Approx;
using aegis::Rect;

ImVec2 SliderPoint(const Rect& rect, float fraction, float scale = 1.0f) {
    const float start = rect.x + 14.0f * scale;
    const float end = rect.x + rect.w - 14.0f * scale;
    return ImVec2(start + (end - start) * fraction, rect.y + 29.0f * scale);
}

} // namespace

TEST_CASE("ToggleRowHeight matches the responsive metric scale") {
    {
        UiHarness harness(1.0f);
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Plain, false) == Approx(28.0f));
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Card, false) == Approx(38.0f));
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Card, true) == Approx(54.0f));
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Plain, true) == Approx(28.0f));
    }
    {
        UiHarness harness(1.5f);
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Plain, false) == Approx(42.0f));
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Card, false) == Approx(57.0f));
        CHECK(aegis::widgets::ToggleRowHeight(aegis::ToggleRowStyle::Card, true) == Approx(81.0f));
    }
}

TEST_CASE("ToggleRow plain rows flip from label and switch areas") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 404.0f, 28.0f};
    bool value = true;
    const auto draw = [&]() {
        return aegis::widgets::ToggleRow("aimbot", "Enable Aimbot", nullptr, &value, rect, aegis::ToggleRowStyle::Plain);
    };

    const ClickTrace centerClick = ClickWidget(harness, aegis::Center(rect), draw);
    CHECK_FALSE(centerClick.hover);
    CHECK_FALSE(centerClick.press);
    CHECK(centerClick.release);
    CHECK_FALSE(centerClick.after);
    CHECK_FALSE(value);

    const ClickTrace labelClick = ClickWidget(harness, ImVec2(rect.x + 40.0f, rect.y + rect.h * 0.5f), draw);
    CHECK(labelClick.release);
    CHECK(value);

    const ClickTrace switchClick = ClickWidget(harness, ImVec2(rect.x + rect.w - 24.0f, rect.y + rect.h * 0.5f), draw);
    CHECK(switchClick.release);
    CHECK_FALSE(value);

    const ClickTrace disabledClick = ClickWidget(
        harness, aegis::Center(rect),
        [&]() {
            return aegis::widgets::ToggleRow("aimbot", "Enable Aimbot", nullptr, &value, rect,
                                             aegis::ToggleRowStyle::Plain, true);
        });
    CHECK_FALSE(disabledClick.release);
    CHECK_FALSE(value);
}

TEST_CASE("ToggleRow card variants click through the description and handle empty descriptions") {
    UiHarness harness(1.0f);
    const Rect card{100.0f, 100.0f, 430.0f, 54.0f};
    bool value = true;
    const auto draw = [&]() {
        return aegis::widgets::ToggleRow("stream", "Stream Proof", "Hide overlay from screen capture.", &value, card,
                                         aegis::ToggleRowStyle::Card);
    };
    const ClickTrace descriptionClick = ClickWidget(harness, ImVec2(card.x + 120.0f, card.y + 40.0f), draw);
    CHECK(descriptionClick.release);
    CHECK_FALSE(value);

    const Rect single{100.0f, 200.0f, 430.0f, 38.0f};
    bool second = false;
    const auto drawSingle = [&]() {
        return aegis::widgets::ToggleRow("bhop", "Auto Bunnyhop", nullptr, &second, single, aegis::ToggleRowStyle::Card);
    };
    const ClickTrace click = ClickWidget(harness, aegis::Center(single), drawSingle);
    CHECK(click.release);
    CHECK(second);

    const ClickTrace emptyClick = ClickWidget(harness, aegis::Center(single), [&]() {
        return aegis::widgets::ToggleRow("bhop_empty", "Auto Bunnyhop", "", &second, single,
                                         aegis::ToggleRowStyle::Card);
    });
    CHECK(emptyClick.release);
    CHECK_FALSE(second);
}

TEST_CASE("SliderRow maps pointer clicks to snapped values and clamps edges") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 404.0f, 36.0f};
    float value = 8.5f;
    const bool disabled = false;
    const auto draw = [&]() {
        return aegis::widgets::SliderRow("fov", "Aimbot FOV", &value, 1.0f, 30.0f, 0.5f, "%.1f", "°", rect);
    };

    const ClickTrace mid = ClickWidget(harness, SliderPoint(rect, 0.5f), draw);
    CHECK(mid.press);
    CHECK(value == Approx(15.5f));
    CHECK_FALSE(mid.after);

    const ClickTrace left = ClickWidget(harness, SliderPoint(rect, 0.0f), draw);
    CHECK(left.press);
    CHECK(value == Approx(1.0f));

    const ClickTrace right = ClickWidget(harness, SliderPoint(rect, 1.0f), draw);
    CHECK(right.press);
    CHECK(value == Approx(30.0f));

    // Dragging past the left edge while held clamps to the minimum.
    harness.mouseTo(SliderPoint(rect, 0.5f));
    harness.frame([&](ImDrawList*) { draw(); });
    harness.mouseTo(SliderPoint(rect, 0.5f));
    harness.frame([&](ImDrawList*) { draw(); });
    harness.mouseButton(true);
    harness.frame([&](ImDrawList*) { draw(); });
    CHECK(value == Approx(15.5f));
    harness.mouseTo(ImVec2(rect.x - 50.0f, rect.y + 29.0f));
    bool clampedChanged = false;
    harness.frame([&](ImDrawList*) { clampedChanged = draw(); });
    CHECK(clampedChanged);
    CHECK(value == Approx(1.0f));
    harness.mouseButton(false);
    harness.frame([&](ImDrawList*) { draw(); });
    CHECK(value == Approx(1.0f));

    value = 12.3f;
    const ClickTrace snapped = ClickWidget(harness, SliderPoint(rect, 0.25f), draw);
    CHECK(snapped.press);
    CHECK(value == Approx(8.5f)); // 1 + 0.25 * 29 = 8.25, a tie that snaps up to 8.5
    CHECK(std::fabs((value - 1.0f) / 0.5f - std::round((value - 1.0f) / 0.5f)) < 1e-4f);
    CHECK_FALSE(disabled);

    float disabledValue = 12.0f;
    const auto drawDisabled = [&]() {
        ImGui::BeginDisabled();
        const bool changed = aegis::widgets::SliderRow("fov_disabled", "Aimbot FOV", &disabledValue, 1.0f, 30.0f, 0.5f,
                                                       "%.1f", "°", rect);
        ImGui::EndDisabled();
        return changed;
    };
    const ClickTrace disabledClick = ClickWidget(harness, SliderPoint(rect, 0.5f), drawDisabled);
    CHECK_FALSE(disabledClick.press);
    CHECK_FALSE(disabledClick.release);
    CHECK(disabledValue == Approx(12.0f));
}

TEST_CASE("SliderRow midpoint tie snaps up for the discrete distance slider") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 404.0f, 36.0f};
    float value = 250.0f;
    const auto draw = [&]() {
        return aegis::widgets::SliderRow("distance", "Max Render Distance", &value, 50.0f, 500.0f, 50.0f, "%.0f", "m",
                                         rect);
    };
    const ClickTrace mid = ClickWidget(harness, SliderPoint(rect, 0.5f), draw);
    CHECK(mid.press);
    CHECK(value == Approx(300.0f)); // 275 is a tie between 250 and 300; ties snap up.
    CHECK(std::fabs((value - 50.0f) / 50.0f - std::round((value - 50.0f) / 50.0f)) < 1e-4f);
}

TEST_CASE("SliderRow keyboard steps and drag frames update the value") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 404.0f, 36.0f};
    float value = 10.0f;
    const auto draw = [&]() {
        return aegis::widgets::SliderRow("fov", "Aimbot FOV", &value, 1.0f, 30.0f, 0.5f, "%.1f", "°", rect);
    };

    // Click near 1/29 of the range so the value becomes 2.0 and the row keeps keyboard focus.
    const ClickTrace focus = ClickWidget(harness, SliderPoint(rect, 1.0f / 29.0f), draw);
    CHECK(focus.press);
    CHECK(value == Approx(2.0f));

    auto pressKey = [&](ImGuiKey key) {
        harness.key(key, true);
        bool changed = false;
        harness.frame([&](ImDrawList*) { changed = draw(); });
        harness.key(key, false);
        harness.frame([&](ImDrawList*) { draw(); });
        return changed;
    };

    CHECK(pressKey(ImGuiKey_RightArrow));
    CHECK(value == Approx(2.5f));
    CHECK(pressKey(ImGuiKey_UpArrow));
    CHECK(value == Approx(3.0f));
    CHECK(pressKey(ImGuiKey_LeftArrow));
    CHECK(value == Approx(2.5f));
    CHECK(pressKey(ImGuiKey_DownArrow));
    CHECK(value == Approx(2.0f));
    CHECK(pressKey(ImGuiKey_End));
    CHECK(value == Approx(30.0f));
    CHECK(pressKey(ImGuiKey_Home));
    CHECK(value == Approx(1.0f));

    // Drag from 25% to 75% in a few held frames; release keeps the final snapped value.
    harness.mouseTo(SliderPoint(rect, 0.25f));
    harness.frame([&](ImDrawList*) { draw(); });
    harness.mouseButton(true);
    bool changedOnPress = false;
    harness.frame([&](ImDrawList*) { changedOnPress = draw(); });
    CHECK(changedOnPress);
    CHECK(value == Approx(8.5f)); // 1 + 0.25 * 29 = 8.25 -> tie snaps up to 8.5

    bool changedDuringDrag = false;
    for (float fraction : {0.40f, 0.55f, 0.75f}) {
        harness.mouseTo(SliderPoint(rect, fraction));
        bool frameChanged = false;
        harness.frame([&](ImDrawList*) { frameChanged = draw(); });
        changedDuringDrag = changedDuringDrag || frameChanged;
    }
    CHECK(changedDuringDrag);
    CHECK(value == Approx(23.0f)); // 1 + 0.75 * 29 = 22.75 -> 23.0

    harness.mouseButton(false);
    harness.frame([&](ImDrawList*) { draw(); });
    CHECK(value == Approx(23.0f));
}

TEST_CASE("SliderRow normalizes non-finite and degenerate inputs") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 404.0f, 36.0f};
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    struct Case {
        float input;
        float expected;
    };
    for (const Case& c : {Case{nan, 1.0f}, Case{inf, 30.0f}, Case{-inf, 1.0f}}) {
        float value = c.input;
        bool changed = false;
        harness.frame([&](ImDrawList*) {
            changed = aegis::widgets::SliderRow("fov", "Aimbot FOV", &value, 1.0f, 30.0f, 0.5f, "%.1f", "°", rect);
        });
        CHECK(changed);
        CHECK(std::isfinite(value));
        CHECK(value == Approx(c.expected));

        bool secondChanged = true;
        harness.frame([&](ImDrawList*) {
            secondChanged = aegis::widgets::SliderRow("fov", "Aimbot FOV", &value, 1.0f, 30.0f, 0.5f, "%.1f", "°", rect);
        });
        CHECK_FALSE(secondChanged);
    }

    float degenerate = nan;
    bool changed = false;
    harness.frame([&](ImDrawList*) {
        changed = aegis::widgets::SliderRow("degenerate", "Degenerate", &degenerate, 5.0f, 5.0f, 0.0f, "%.1f", "", rect);
    });
    CHECK(std::isfinite(degenerate));
    CHECK(degenerate == Approx(5.0f));
    CHECK(changed);

    float negativeStep = 20.0f;
    harness.frame([&](ImDrawList*) {
        aegis::widgets::SliderRow("negstep", "Negative Step", &negativeStep, 1.0f, 30.0f, -2.0f, "%.1f", "", rect);
    });
    CHECK(std::isfinite(negativeStep));

    float inverted = 0.0f;
    harness.frame([&](ImDrawList*) {
        aegis::widgets::SliderRow("inverted", "Inverted", &inverted, 30.0f, 1.0f, 0.5f, "%.1f", "", rect);
    });
    CHECK(std::isfinite(inverted));
}
