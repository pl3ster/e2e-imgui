#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ui_test_helpers.hpp"

#include "aegis/theme.hpp"
#include "aegis/widgets.hpp"

#include <array>
#include <functional>

namespace {

using Catch::Approx;
using aegis::Rect;

constexpr const char* kItems[5] = {"CS:GO", "Rust", "Apex Legends", "PUBG", "GTA V / VI"};

template <class Fn>
bool PressKey(UiHarness& harness, ImGuiKey key, Fn&& draw) {
    harness.key(key, true);
    bool result = false;
    harness.frame([&](ImDrawList*) { result = draw(); });
    harness.key(key, false);
    harness.frame([&](ImDrawList*) { draw(); });
    return result;
}

bool DrawDataHasColorInRect(const aegis::Rect& rect, ImU32 color) {
    const ImDrawData* drawData = ImGui::GetDrawData();
    if (drawData == nullptr) {
        return false;
    }
    for (int listIndex = 0; listIndex < drawData->CmdListsCount; ++listIndex) {
        const ImDrawList* list = drawData->CmdLists[listIndex];
        for (int vertexIndex = 0; vertexIndex < list->VtxBuffer.Size; ++vertexIndex) {
            const ImDrawVert& vertex = list->VtxBuffer[vertexIndex];
            // Rows share their top and bottom edges exactly, so the far edges are exclusive.
            if (vertex.col == color && vertex.pos.x >= rect.x && vertex.pos.x < rect.x + rect.w &&
                vertex.pos.y >= rect.y && vertex.pos.y < rect.y + rect.h) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

TEST_CASE("Profile popup geometry matches the reference layout") {
    {
        UiHarness harness(1.0f);
        const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
        const Rect bounds = aegis::widgets::ProfilePopupBounds(select, 5);
        CHECK(bounds.x == Approx(100.0f));
        CHECK(bounds.y == Approx(130.0f));
        CHECK(bounds.w == Approx(159.0f));
        CHECK(bounds.h == Approx(152.0f));

        const Rect item0 = aegis::widgets::ProfilePopupItemRect(select, 0);
        CHECK(item0.x == Approx(106.0f));
        CHECK(item0.y == Approx(136.0f));
        CHECK(item0.w == Approx(147.0f));
        CHECK(item0.h == Approx(28.0f));

        const Rect item4 = aegis::widgets::ProfilePopupItemRect(select, 4);
        CHECK(item4.x == Approx(106.0f));
        CHECK(item4.y == Approx(136.0f + 4.0f * 28.0f));
        CHECK(item4.h == Approx(28.0f));
    }
    {
        UiHarness harness(1.5f);
        const Rect select{100.0f, 100.0f, 238.5f, 39.0f};
        const Rect bounds = aegis::widgets::ProfilePopupBounds(select, 5);
        CHECK(bounds.x == Approx(100.0f));
        CHECK(bounds.y == Approx(100.0f + 39.0f + 6.0f));
        CHECK(bounds.w == Approx(238.5f));
        CHECK(bounds.h == Approx(2.0f * 9.0f + 5.0f * 42.0f));

        const Rect item0 = aegis::widgets::ProfilePopupItemRect(select, 0);
        CHECK(item0.x == Approx(109.0f));
        CHECK(item0.y == Approx(bounds.y + 9.0f));
        CHECK(item0.w == Approx(238.5f - 18.0f));
        CHECK(item0.h == Approx(42.0f));
        const Rect item2 = aegis::widgets::ProfilePopupItemRect(select, 2);
        CHECK(item2.y == Approx(item0.y + 2.0f * 42.0f));
    }
}

TEST_CASE("ProfileSelect opens a popup, highlights on hover, and selects with the mouse") {
    UiHarness harness(1.0f);
    const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
    int current = 0;
    bool popupOpen = false;
    int highlight = 0;
    const auto draw = [&]() {
        return aegis::widgets::ProfileSelect("profile", select, &current, kItems, 5, &popupOpen, &highlight);
    };

    // Warm the harness window before the first click.
    harness.mouseTo(aegis::Center(select));
    harness.frame([&](ImDrawList*) { draw(); });
    ClickWidget(harness, aegis::Center(select), draw);
    CHECK(popupOpen);
    CHECK(current == 0);
    CHECK(highlight == 0);

    // Hovering an item updates the highlight without selecting.
    const Rect item4 = aegis::widgets::ProfilePopupItemRect(select, 4);
    harness.mouseTo(aegis::Center(item4));
    harness.frame([&](ImDrawList*) { draw(); });
    CHECK(popupOpen);
    CHECK(highlight == 4);
    CHECK(current == 0);

    const ClickTrace pick = ClickWidget(harness, aegis::Center(aegis::widgets::ProfilePopupItemRect(select, 1)), draw);
    CHECK_FALSE(pick.hover);
    CHECK_FALSE(pick.press);
    CHECK(pick.release);
    CHECK_FALSE(pick.after);
    CHECK(current == 1);
    CHECK(highlight == 1);
    CHECK_FALSE(popupOpen);

    // Reopen and choose the already-current item: closes, returns false, selection unchanged.
    ClickWidget(harness, aegis::Center(select), draw);
    CHECK(popupOpen);
    CHECK(highlight == 1);
    const ClickTrace same = ClickWidget(harness, aegis::Center(aegis::widgets::ProfilePopupItemRect(select, 1)), draw);
    CHECK_FALSE(same.release);
    CHECK_FALSE(same.after);
    CHECK_FALSE(popupOpen);
    CHECK(current == 1);
}

TEST_CASE("ProfileSelect closes on Escape and outside clicks without changing selection") {
    UiHarness harness(1.0f);
    const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
    int current = 2;
    bool popupOpen = false;
    int highlight = 0;
    const auto draw = [&]() {
        return aegis::widgets::ProfileSelect("profile", select, &current, kItems, 5, &popupOpen, &highlight);
    };
    harness.mouseTo(aegis::Center(select));
    harness.frame([&](ImDrawList*) { draw(); });

    ClickWidget(harness, aegis::Center(select), draw);
    CHECK(popupOpen);
    CHECK(highlight == 2);

    const bool escapeChanged = PressKey(harness, ImGuiKey_Escape, draw);
    CHECK_FALSE(escapeChanged);
    CHECK_FALSE(popupOpen);
    CHECK(current == 2);

    harness.mouseTo(aegis::Center(select));
    harness.frame([&](ImDrawList*) { draw(); });
    ClickWidget(harness, aegis::Center(select), draw);
    CHECK(popupOpen);

    const ClickTrace outside = ClickWidget(harness, ImVec2(700.0f, 500.0f), draw);
    CHECK_FALSE(outside.release);
    CHECK_FALSE(popupOpen);
    CHECK(current == 2);
}

TEST_CASE("ProfileSelect supports keyboard highlight navigation and Enter selection") {
    UiHarness harness(1.0f);
    const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
    int current = 1;
    bool popupOpen = false;
    int highlight = 0;
    const auto draw = [&]() {
        return aegis::widgets::ProfileSelect("profile", select, &current, kItems, 5, &popupOpen, &highlight);
    };
    harness.mouseTo(aegis::Center(select));
    harness.frame([&](ImDrawList*) { draw(); });
    ClickWidget(harness, aegis::Center(select), draw);
    CHECK(popupOpen);
    CHECK(highlight == 1);

    CHECK_FALSE(PressKey(harness, ImGuiKey_DownArrow, draw));
    CHECK(highlight == 2);
    CHECK_FALSE(PressKey(harness, ImGuiKey_DownArrow, draw));
    CHECK(highlight == 3);
    CHECK_FALSE(PressKey(harness, ImGuiKey_UpArrow, draw));
    CHECK(highlight == 2);
    CHECK_FALSE(PressKey(harness, ImGuiKey_UpArrow, draw));
    CHECK(highlight == 1);
    CHECK_FALSE(PressKey(harness, ImGuiKey_UpArrow, draw));
    CHECK(highlight == 0);
    CHECK_FALSE(PressKey(harness, ImGuiKey_UpArrow, draw));
    CHECK(highlight == 4);
    CHECK(popupOpen);

    harness.key(ImGuiKey_Enter, true);
    bool changed = false;
    harness.frame([&](ImDrawList*) { changed = draw(); });
    harness.key(ImGuiKey_Enter, false);
    harness.frame([&](ImDrawList*) { draw(); });
    CHECK(changed);
    CHECK(current == 4);
    CHECK_FALSE(popupOpen);
}

TEST_CASE("ProfileSelect draws the keyboard highlight row without hover") {
    UiHarness harness(1.0f);
    const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
    int current = 0;
    bool popupOpen = false;
    int highlight = 0;
    const auto draw = [&]() {
        return aegis::widgets::ProfileSelect("profile", select, &current, kItems, 5, &popupOpen, &highlight);
    };
    harness.mouseTo(aegis::Center(select));
    harness.frame([&](ImDrawList*) { draw(); });
    ClickWidget(harness, aegis::Center(select), draw);
    REQUIRE(popupOpen);

    // Move the pointer away from the popup so no row is hovered.
    harness.mouseTo(ImVec2(900.0f, 700.0f));
    harness.frame([&](ImDrawList*) { draw(); });
    harness.mouseTo(ImVec2(900.0f, 700.0f));
    harness.frame([&](ImDrawList*) { draw(); });

    harness.key(ImGuiKey_DownArrow, true);
    harness.frame([&](ImDrawList*) { draw(); });
    harness.key(ImGuiKey_DownArrow, false);
    harness.frame([&](ImDrawList*) { draw(); });
    REQUIRE(popupOpen);
    CHECK(highlight == 1);

    const Rect item0 = aegis::widgets::ProfilePopupItemRect(select, 0);
    const Rect item1 = aegis::widgets::ProfilePopupItemRect(select, 1);
    CHECK(DrawDataHasColorInRect(item1, aegis::color::kSurfaceHighest));
    CHECK_FALSE(DrawDataHasColorInRect(item0, aegis::color::kSurfaceHighest));
}

TEST_CASE("ProfileSelect ignores clicks while disabled") {
    UiHarness harness(1.0f);
    const Rect select{100.0f, 100.0f, 159.0f, 26.0f};
    int current = 0;
    bool popupOpen = false;
    int highlight = 0;
    const auto draw = [&]() {
        ImGui::BeginDisabled();
        const bool changed =
            aegis::widgets::ProfileSelect("profile", select, &current, kItems, 5, &popupOpen, &highlight);
        ImGui::EndDisabled();
        return changed;
    };
    const ClickTrace trace = ClickWidget(harness, aegis::Center(select), draw);
    CHECK_FALSE(trace.release);
    CHECK_FALSE(popupOpen);
    CHECK(current == 0);
}

TEST_CASE("KeycapButton clicks once and handles capturing labels and disabled state") {
    UiHarness harness(1.0f);
    const Rect rect{100.0f, 100.0f, 39.0f, 24.0f};
    const auto draw = [&]() { return aegis::widgets::KeycapButton("keycap", rect, false, "INS"); };
    const ClickTrace click = ClickWidget(harness, aegis::Center(rect), draw);
    CHECK_FALSE(click.hover);
    CHECK_FALSE(click.press);
    CHECK(click.release);
    CHECK_FALSE(click.after);

    const Rect wide{100.0f, 140.0f, 90.0f, 24.0f};
    const auto drawCapturing = [&]() { return aegis::widgets::KeycapButton("keycap_capture", wide, true, "PRESS KEY"); };
    const ClickTrace capturing = ClickWidget(harness, aegis::Center(wide), drawCapturing);
    CHECK(capturing.release);

    const auto drawDisabled = [&]() {
        ImGui::BeginDisabled();
        const bool pressed = aegis::widgets::KeycapButton("keycap_disabled", rect, false, "INS");
        ImGui::EndDisabled();
        return pressed;
    };
    const ClickTrace disabled = ClickWidget(harness, aegis::Center(rect), drawDisabled);
    CHECK_FALSE(disabled.release);
    CHECK_FALSE(disabled.hover);
}
