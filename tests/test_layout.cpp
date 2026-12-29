#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "aegis/layout.hpp"

#include <cmath>

namespace {

using Catch::Approx;

aegis::MenuFrame Frame(float width, float height) {
    aegis::MenuFrame frame;
    frame.viewportPos = ImVec2(0.0f, 0.0f);
    frame.viewportSize = ImVec2(width, height);
    return frame;
}

aegis::Layout Aim(const aegis::MenuFrame& frame, float scale = 1.0f) {
    return aegis::ComputeLayout(frame, 219.0f, scale);
}

void CheckRect(const aegis::Rect& rect, float x, float y, float w, float h) {
    CHECK(rect.x == Approx(x).margin(0.01f));
    CHECK(rect.y == Approx(y).margin(0.01f));
    CHECK(rect.w == Approx(w).margin(0.01f));
    CHECK(rect.h == Approx(h).margin(0.01f));
}

void CheckFiniteNonNegative(const aegis::Rect& rect) {
    CHECK(std::isfinite(rect.x));
    CHECK(std::isfinite(rect.y));
    CHECK(std::isfinite(rect.w));
    CHECK(std::isfinite(rect.h));
    CHECK(rect.x >= 0.0f);
    CHECK(rect.y >= 0.0f);
    CHECK(rect.w >= 0.0f);
    CHECK(rect.h >= 0.0f);
}

} // namespace

TEST_CASE("layout matches the 1280x1024 Obsidian and Ice Cyan reference") {
    const aegis::Layout l = Aim(Frame(1280.0f, 1024.0f));

    CHECK(l.mode == aegis::LayoutMode::Sidebar);
    CheckRect(l.window, 304, 298, 672, 357);
    CheckRect(l.rail, 305, 299, 192, 355);
    CheckRect(l.brand, 329, 315, 20, 20);
    CheckRect(l.tabs[0], 321, 351, 159, 34);
    CheckRect(l.tabs[1], 321, 389, 159, 34);
    CheckRect(l.tabs[2], 321, 427, 159, 34);
    CheckRect(l.tabs[3], 321, 465, 159, 34);
    CheckRect(l.profileSelect, 321, 612, 159, 26);
    CHECK(l.profileLabel.y == Approx(594).margin(0.01f));
    CheckRect(l.header, 497, 299, 478, 57);
    CHECK(l.headerTitle.x == Approx(521).margin(0.01f));
    CHECK(l.headerTitle.y == Approx(317).margin(0.01f));
    CHECK(l.keycap.x == Approx(872).margin(0.01f));
    CHECK(l.keycap.w == Approx(39).margin(0.01f));
    CHECK(l.keycap.h == Approx(24).margin(0.01f));
    CheckRect(l.closeButton, 919, 311, 32, 32);
    CheckRect(l.panelArea, 497, 356, 478, 267);
    CheckRect(l.contentViewport, 521, 380, 430, 219);
    CheckRect(l.footer, 497, 623, 478, 31);
    CHECK(l.telemetry.x == Approx(24).margin(0.01f));
    CHECK(l.telemetry.y == Approx(966).margin(0.01f));
    CHECK(l.telemetry.w == Approx(0).margin(0.01f));
    CHECK(l.telemetry.h == Approx(34).margin(0.01f));
    CHECK(l.hiddenHint.y == Approx(l.telemetry.y).margin(0.01f));
    CHECK(l.logicalWidth == Approx(1280).margin(0.01f));
    CHECK(l.logicalHeight == Approx(1024).margin(0.01f));
    CHECK(l.contentHeight == Approx(219).margin(0.01f));
    CHECK(l.maxScroll == Approx(0).margin(0.01f));
}

TEST_CASE("layout selects the responsive mode and window rect across viewports") {
    struct Case {
        float width;
        float height;
        aegis::LayoutMode mode;
        float x, y, w, h;
    };
    const Case cases[] = {
        {1920.0f, 1080.0f, aegis::LayoutMode::Sidebar, 624.0f, 326.0f, 672.0f, 357.0f},
        {768.0f, 700.0f, aegis::LayoutMode::Sidebar, 48.0f, 136.0f, 672.0f, 357.0f},
        {900.0f, 480.0f, aegis::LayoutMode::Sidebar, 114.0f, 26.0f, 672.0f, 357.0f},
        {640.0f, 900.0f, aegis::LayoutMode::StackedRow, 24.0f, 148.0f, 592.0f, 533.0f},
        {640.0f, 600.0f, aegis::LayoutMode::StackedRow, 24.0f, 24.0f, 592.0f, 480.0f},
        {478.0f, 700.0f, aegis::LayoutMode::StackedRow, 24.0f, 48.0f, 430.0f, 533.0f},
        {477.0f, 700.0f, aegis::LayoutMode::StackedGrid, 24.0f, 29.0f, 429.0f, 571.0f},
        {440.0f, 640.0f, aegis::LayoutMode::StackedGrid, 24.0f, 24.0f, 392.0f, 520.0f},
        {360.0f, 560.0f, aegis::LayoutMode::StackedGrid, 24.0f, 24.0f, 312.0f, 440.0f},
    };
    for (const Case& c : cases) {
        INFO("viewport " << c.width << "x" << c.height);
        const aegis::Layout l = Aim(Frame(c.width, c.height));
        CHECK(l.mode == c.mode);
        CheckRect(l.window, c.x, c.y, c.w, c.h);
    }
}

TEST_CASE("StackedRow at 640x900 matches the measured stacked reference") {
    const aegis::Layout l = Aim(Frame(640.0f, 900.0f));
    CheckRect(l.window, 24, 148, 592, 533);
    CheckRect(l.rail, 25, 149, 590, 176);
    CheckRect(l.brand, 49, 165, 20, 20);
    CHECK(l.tabs[0].x == Approx(41).margin(0.01f));
    CHECK(l.tabs[0].y == Approx(201).margin(0.01f));
    CHECK(l.tabs[0].h == Approx(34).margin(0.01f));
    CHECK(l.tabs[0].w == Approx(137).margin(0.01f));
    CHECK(l.tabs[3].x + l.tabs[3].w == Approx(41 + 558).margin(0.01f));
    for (int i = 1; i < aegis::kTabCount; ++i) {
        CHECK(l.tabs[i].x == Approx(l.tabs[i - 1].x + l.tabs[i - 1].w + 4).margin(0.01f));
        CHECK((l.tabs[i].w == 136.0f || l.tabs[i].w == 137.0f));
    }
    CheckRect(l.profileSelect, 41, 282, 558, 26);
    CHECK(l.profileLabel.y == Approx(264).margin(0.01f));
    CheckRect(l.header, 25, 325, 590, 57);
    CheckRect(l.panelArea, 25, 382, 590, 267);
    CheckRect(l.contentViewport, 49, 406, 542, 219);
    CheckRect(l.footer, 25, 649, 590, 31);
    CHECK(l.closeButton.x == Approx(559).margin(0.01f));
    CHECK(l.keycap.x == Approx(512).margin(0.01f));
    CHECK(l.telemetry.x == Approx(24).margin(0.01f));
    CHECK(l.telemetry.y == Approx(842).margin(0.01f));
}

TEST_CASE("short stacked viewports clamp height and compute scroll range") {
    const aegis::Layout row = Aim(Frame(640.0f, 600.0f));
    CHECK(row.mode == aegis::LayoutMode::StackedRow);
    CheckRect(row.window, 24, 24, 592, 480);
    CHECK(row.contentViewport.h == Approx(166).margin(0.01f));
    CHECK(row.maxScroll == Approx(53).margin(0.01f));

    const aegis::Layout grid = Aim(Frame(360.0f, 560.0f));
    CHECK(grid.mode == aegis::LayoutMode::StackedGrid);
    CheckRect(grid.window, 24, 24, 312, 440);
    CHECK(grid.rail.h == Approx(214).margin(0.01f));
    CHECK(grid.contentViewport.h == Approx(88).margin(0.01f));
    CHECK(grid.maxScroll == Approx(131).margin(0.01f));

    const aegis::Layout visuals = aegis::ComputeLayout(Frame(360.0f, 560.0f), 134.0f, 1.0f);
    CHECK(visuals.maxScroll == Approx(46).margin(0.01f));
    const aegis::Layout misc = aegis::ComputeLayout(Frame(360.0f, 560.0f), 104.0f, 1.0f);
    CHECK(misc.maxScroll == Approx(16).margin(0.01f));
    const aegis::Layout config = aegis::ComputeLayout(Frame(360.0f, 560.0f), 76.0f, 1.0f);
    CHECK(config.maxScroll == Approx(0).margin(0.01f));
}

TEST_CASE("StackedGrid tiles tabs in two rows") {
    const aegis::Layout l = Aim(Frame(440.0f, 640.0f));
    CHECK(l.mode == aegis::LayoutMode::StackedGrid);
    CheckRect(l.window, 24, 24, 392, 520);
    CHECK(l.rail.h == Approx(214).margin(0.01f));
    CHECK(l.tabs[0].w == Approx(l.tabs[1].w).margin(0.01f));
    CHECK(l.tabs[0].y == Approx(l.tabs[1].y).margin(0.01f));
    CHECK(l.tabs[2].y == Approx(l.tabs[0].y + 34 + 4).margin(0.01f));
    CHECK(l.tabs[3].y == Approx(l.tabs[2].y).margin(0.01f));
    CHECK(l.tabs[2].x == Approx(l.tabs[0].x).margin(0.01f));
    CHECK(l.tabs[3].x == Approx(l.tabs[1].x).margin(0.01f));
    CHECK(l.tabs[1].x + l.tabs[1].w == Approx(l.tabs[0].x + 2 * l.tabs[0].w + 4).margin(0.01f));
}

TEST_CASE("scale parity at 1.5x matches the 1280x1024 logical layout") {
    const aegis::Layout base = Aim(Frame(1280.0f, 1024.0f), 1.0f);
    const aegis::Layout scaled = Aim(Frame(1920.0f, 1536.0f), 1.5f);
    CHECK(scaled.mode == aegis::LayoutMode::Sidebar);
    CHECK(scaled.logicalWidth == Approx(1280.0f).margin(0.01f));
    CHECK(scaled.logicalHeight == Approx(1024.0f).margin(0.01f));
    CheckRect(scaled.window, 456, 446, 1008, 536);
    CHECK(scaled.telemetry.x == Approx(36).margin(0.01f));
    CHECK(scaled.telemetry.y == Approx(1449).margin(0.01f));
    CHECK(scaled.telemetry.h == Approx(51).margin(0.01f));
    CHECK(scaled.rail.w == Approx(base.rail.w * 1.5f).margin(1.0f));
    CHECK(scaled.header.h == Approx(base.header.h * 1.5f).margin(1.5f));
    CHECK(scaled.contentViewport.x == Approx(base.contentViewport.x * 1.5f).margin(2.0f));
    CHECK(scaled.contentViewport.y == Approx(base.contentViewport.y * 1.5f).margin(2.0f));
    CHECK(scaled.contentViewport.w == Approx(base.contentViewport.w * 1.5f).margin(2.0f));
    CHECK(scaled.contentViewport.h == Approx(base.contentViewport.h * 1.5f).margin(2.0f));
}

TEST_CASE("zero and tiny viewports produce finite non-negative rects") {
    const aegis::Layout zero = Aim(Frame(0.0f, 0.0f));
    CheckFiniteNonNegative(zero.window);
    CheckFiniteNonNegative(zero.rail);
    CheckFiniteNonNegative(zero.header);
    CheckFiniteNonNegative(zero.panelArea);
    CheckFiniteNonNegative(zero.contentViewport);
    CheckFiniteNonNegative(zero.footer);
    CheckFiniteNonNegative(zero.telemetry);
    CheckFiniteNonNegative(zero.hiddenHint);
    CHECK(zero.window.w == Approx(0).margin(0.01f));
    CHECK(zero.window.h == Approx(0).margin(0.01f));
    CHECK(std::isfinite(zero.maxScroll));
    CHECK(zero.maxScroll >= 0.0f);

    for (int i = 0; i < aegis::kTabCount; ++i) {
        CheckFiniteNonNegative(zero.tabs[i]);
    }

    for (const auto& size : {ImVec2(100.0f, 100.0f), ImVec2(200.0f, 300.0f), ImVec2(-10.0f, -20.0f)}) {
        const aegis::Layout tiny = Aim(Frame(size.x, size.y));
        CheckFiniteNonNegative(tiny.window);
        CheckFiniteNonNegative(tiny.contentViewport);
        CheckFiniteNonNegative(tiny.telemetry);
        CHECK(tiny.maxScroll >= 0.0f);
    }
}

TEST_CASE("TabContentHeight matches the reference content heights") {
    CHECK(aegis::TabContentHeight(aegis::Tab::Aim, 400.0f) == Approx(219.0f));
    CHECK(aegis::TabContentHeight(aegis::Tab::Visuals, 400.0f) == Approx(134.0f));
    CHECK(aegis::TabContentHeight(aegis::Tab::Misc, 400.0f) == Approx(104.0f));
    CHECK(aegis::TabContentHeight(aegis::Tab::Config, 480.0f) == Approx(34.0f));
    CHECK(aegis::TabContentHeight(aegis::Tab::Config, 344.0f) == Approx(34.0f));
    CHECK(aegis::TabContentHeight(aegis::Tab::Config, 262.0f) == Approx(76.0f));
}

TEST_CASE("explicit window placement is clamped inside the viewport") {
    aegis::MenuFrame frame = Frame(1280.0f, 1024.0f);
    frame.centerInViewport = false;
    frame.windowPos = ImVec2(10.0f, 20.0f);
    aegis::Layout l = Aim(frame);
    CHECK(l.window.x == Approx(10.0f).margin(0.01f));
    CHECK(l.window.y == Approx(20.0f).margin(0.01f));

    frame.windowPos = ImVec2(5000.0f, 5000.0f);
    l = Aim(frame);
    CHECK(l.window.x == Approx(1280.0f - 672.0f).margin(0.01f));
    CHECK(l.window.y == Approx(1024.0f - 357.0f).margin(0.01f));

    frame.windowPos = ImVec2(-40.0f, -50.0f);
    l = Aim(frame);
    CHECK(l.window.x == Approx(0.0f).margin(0.01f));
    CHECK(l.window.y == Approx(0.0f).margin(0.01f));
}

TEST_CASE("Center and Contains helpers") {
    const aegis::Rect rect{10.0f, 20.0f, 100.0f, 40.0f};
    const ImVec2 center = aegis::Center(rect);
    CHECK(center.x == Approx(60.0f));
    CHECK(center.y == Approx(40.0f));
    CHECK(aegis::Contains(rect, ImVec2(10.0f, 20.0f)));
    CHECK(aegis::Contains(rect, ImVec2(109.9f, 59.9f)));
    CHECK_FALSE(aegis::Contains(rect, ImVec2(110.0f, 40.0f)));
    CHECK_FALSE(aegis::Contains(rect, ImVec2(9.9f, 30.0f)));
}
