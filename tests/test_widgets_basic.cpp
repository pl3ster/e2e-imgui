#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "ui_harness.hpp"

#include "aegis/theme.hpp"
#include "aegis/widgets.hpp"
#include "draw.hpp"

#include <functional>
#include <string>

namespace {

using Catch::Approx;

struct ClickTrace {
    bool hover = false;
    bool press = false;
    bool release = false;
    bool after = false;
};

template <class Fn>
bool FrameAndGet(UiHarness& harness, Fn&& fn, float dt = 1.0f / 60.0f) {
    bool result = false;
    harness.frame(
        [&](ImDrawList*) {
            if constexpr (std::is_same_v<std::invoke_result_t<Fn>, bool>) {
                result = fn();
            } else {
                fn();
            }
        },
        dt);
    return result;
}

ClickTrace ClickWidget(UiHarness& harness, ImVec2 point, const std::function<bool()>& draw) {
    ClickTrace trace;
    // First frame creates the background window; ImGui resolves the hovered window on the next frame.
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { draw(); });
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { trace.hover = draw(); });
    harness.mouseTo(point);
    harness.mouseButton(true);
    harness.frame([&](ImDrawList*) { trace.press = draw(); });
    harness.mouseTo(point);
    harness.mouseButton(false);
    harness.frame([&](ImDrawList*) { trace.release = draw(); });
    harness.mouseTo(point);
    harness.frame([&](ImDrawList*) { trace.after = draw(); });
    return trace;
}

} // namespace

TEST_CASE("FitText truncates with ASCII ellipsis inside the width budget") {
    UiHarness harness;
    const ImFont* mono = aegis::GetFonts().monoStrong;
    REQUIRE(mono != nullptr);
    const std::string longText(200, 'X');
    const std::string fitted = aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), longText.c_str(), 150.0f);
    CHECK(fitted.size() < longText.size());
    CHECK(fitted.size() >= 3);
    CHECK(fitted.substr(fitted.size() - 3) == "...");
    CHECK(aegis::detail::TextWidth(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), fitted.c_str()) <= 150.0f);
    CHECK(fitted.find("\xE2\x80\x94") == std::string::npos);

    const std::string shortText = "CS:GO · READY";
    CHECK(aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), shortText.c_str(), 400.0f) == shortText);
    CHECK(aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), "", 100.0f).empty());
    CHECK(aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), nullptr, 100.0f).empty());
    CHECK(aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), "abc", 0.0f).empty());

    // Truncation never splits a UTF-8 sequence (middle dot is two bytes).
    const std::string fittedUtf8 =
        aegis::detail::FitText(aegis::GetFonts().monoStrong, aegis::MonoStrongFontPx(), "CS:GO · READY · EXTRA", 88.0f);
    CHECK(fittedUtf8.size() >= 3);
    CHECK(fittedUtf8.substr(fittedUtf8.size() - 3) == "...");
    const std::size_t dot = fittedUtf8.find("\xC2\xB7");
    CHECK((dot == std::string::npos || dot + 2 <= fittedUtf8.size() - 3));
}

TEST_CASE("TabButton reports one click on release and ignores disabled presses") {
    UiHarness harness;
    const aegis::Rect rect{100.0f, 100.0f, 159.0f, 34.0f};
    const ImVec2 center = aegis::Center(rect);
    bool clicked = false;
    const auto draw = [&]() {
        clicked = aegis::widgets::TabButton("tab_aim", "Aim", aegis::Icon::Aim, true, rect);
        return clicked;
    };

    const ClickTrace first = ClickWidget(harness, center, draw);
    CHECK_FALSE(first.hover);
    CHECK_FALSE(first.press);
    CHECK(first.release);
    CHECK_FALSE(first.after);

    const ClickTrace second = ClickWidget(harness, center, draw);
    CHECK(second.release);

    const auto drawDisabled = [&]() {
        ImGui::BeginDisabled();
        clicked = aegis::widgets::TabButton("tab_aim", "Aim", aegis::Icon::Aim, true, rect);
        ImGui::EndDisabled();
        return clicked;
    };
    const ClickTrace disabled = ClickWidget(harness, center, drawDisabled);
    CHECK_FALSE(disabled.hover);
    CHECK_FALSE(disabled.press);
    CHECK_FALSE(disabled.release);
    CHECK_FALSE(disabled.after);
}

TEST_CASE("ActionButton variants fire on release across the whole rect and honor disabled") {
    UiHarness harness;
    const aegis::Rect rect{100.0f, 100.0f, 120.0f, 34.0f};
    for (const auto variant : {aegis::widgets::ButtonVariant::Primary, aegis::widgets::ButtonVariant::Secondary,
                               aegis::widgets::ButtonVariant::Destructive}) {
        bool clicked = false;
        const auto draw = [&]() {
            clicked = aegis::widgets::ActionButton("action", "Load Config", variant, rect);
            return clicked;
        };

        const ClickTrace left = ClickWidget(harness, ImVec2(rect.x + 6.0f, rect.y + rect.h * 0.5f), draw);
        CHECK(left.release);
        CHECK_FALSE(left.press);
        const ClickTrace right = ClickWidget(harness, ImVec2(rect.x + rect.w - 6.0f, rect.y + rect.h * 0.5f), draw);
        CHECK(right.release);
    }

    bool clicked = false;
    const auto drawDisabled = [&]() {
        ImGui::BeginDisabled();
        clicked = aegis::widgets::ActionButton("action", "Save Preset", aegis::widgets::ButtonVariant::Primary, rect);
        ImGui::EndDisabled();
        return clicked;
    };
    const ClickTrace disabled = ClickWidget(harness, aegis::Center(rect), drawDisabled);
    CHECK_FALSE(disabled.release);
    CHECK_FALSE(disabled.hover);
}

TEST_CASE("IconButton reports one click and hover tooltip path is safe") {
    UiHarness harness;
    const aegis::Rect rect{300.0f, 100.0f, 32.0f, 32.0f};
    bool clicked = false;
    const auto draw = [&]() {
        clicked = aegis::widgets::IconButton("close", aegis::Icon::Close, rect, "Hide overlay");
        return clicked;
    };
    const ClickTrace trace = ClickWidget(harness, aegis::Center(rect), draw);
    CHECK(trace.release);
    CHECK_FALSE(trace.after);

    harness.mouseTo(aegis::Center(rect));
    for (int i = 0; i < 24; ++i) {
        harness.frame([&](ImDrawList*) { draw(); }, 1.0f / 30.0f);
    }
    CHECK(true);
}

TEST_CASE("PushMenuStyle and PopMenuStyle restore ImGui style state") {
    UiHarness harness;
    bool nestedZeroPadding = false;
    bool nestedPopupRadius = false;
    bool nestedPopupBorder = false;
    bool colorsRestored = false;
    bool fontRestored = false;

    harness.frame([&](ImDrawList*) {
        const ImGuiStyle& style = ImGui::GetStyle();
        const ImVec2 windowPadding = style.WindowPadding;
        const ImVec2 framePadding = style.FramePadding;
        const ImVec2 itemSpacing = style.ItemSpacing;
        const ImVec2 itemInnerSpacing = style.ItemInnerSpacing;
        const float windowBorder = style.WindowBorderSize;
        const float windowRounding = style.WindowRounding;
        const float popupRounding = style.PopupRounding;
        const float popupBorder = style.PopupBorderSize;
        const ImVec4 popupBg = style.Colors[ImGuiCol_PopupBg];
        const ImVec4 border = style.Colors[ImGuiCol_Border];
        const ImVec4 text = style.Colors[ImGuiCol_Text];
        ImFont* fontBefore = ImGui::GetFont();

        aegis::PushMenuStyle();
        aegis::PushMenuStyle();
        ImGui::TextUnformatted("style probe");
        const ImGuiStyle& nested = ImGui::GetStyle();
        nestedZeroPadding = nested.WindowPadding.x == 0.0f && nested.WindowPadding.y == 0.0f;
        nestedPopupRadius = nested.PopupRounding == Approx(6.0f);
        nestedPopupBorder = nested.PopupBorderSize == Approx(1.0f);
        aegis::PopMenuStyle();
        aegis::PopMenuStyle();

        const ImGuiStyle& after = ImGui::GetStyle();
        colorsRestored = after.Colors[ImGuiCol_PopupBg].x == popupBg.x && after.Colors[ImGuiCol_PopupBg].y == popupBg.y &&
                         after.Colors[ImGuiCol_PopupBg].z == popupBg.z && after.Colors[ImGuiCol_PopupBg].w == popupBg.w &&
                         after.Colors[ImGuiCol_Border].x == border.x && after.Colors[ImGuiCol_Text].x == text.x;
        fontRestored = ImGui::GetFont() == fontBefore;
        CHECK(after.WindowPadding.x == windowPadding.x);
        CHECK(after.WindowPadding.y == windowPadding.y);
        CHECK(after.FramePadding.x == framePadding.x);
        CHECK(after.FramePadding.y == framePadding.y);
        CHECK(after.ItemSpacing.x == itemSpacing.x);
        CHECK(after.ItemSpacing.y == itemSpacing.y);
        CHECK(after.ItemInnerSpacing.x == itemInnerSpacing.x);
        CHECK(after.ItemInnerSpacing.y == itemInnerSpacing.y);
        CHECK(after.WindowBorderSize == windowBorder);
        CHECK(after.WindowRounding == windowRounding);
        CHECK(after.PopupRounding == popupRounding);
        CHECK(after.PopupBorderSize == popupBorder);
    });

    CHECK(nestedZeroPadding);
    CHECK(nestedPopupRadius);
    CHECK(nestedPopupBorder);
    CHECK(colorsRestored);
    CHECK(fontRestored);
}
