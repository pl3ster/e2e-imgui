#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <imgui.h>

#include "aegis/theme.hpp"

namespace {

struct ScopedContext {
    ScopedContext() {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
    }
    ~ScopedContext() { ImGui::DestroyContext(); }
};

void BuildAtlas() {
    unsigned char* pixels = nullptr;
    int width = 0;
    int height = 0;
    ImGui::GetIO().Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
    REQUIRE(pixels != nullptr);
    REQUIRE(width > 0);
    REQUIRE(height > 0);
}

void CheckFontSizes(float scale) {
    const auto& fonts = aegis::GetFonts();
    REQUIRE(fonts.title != nullptr);
    REQUIRE(fonts.body != nullptr);
    REQUIRE(fonts.bodySmall != nullptr);
    REQUIRE(fonts.label != nullptr);
    REQUIRE(fonts.mono != nullptr);
    REQUIRE(fonts.monoStrong != nullptr);

    // ImGui stores fractional requested sizes floored to whole pixels (for example 22.5 -> 22).
    CHECK(fonts.title->FontSize == Catch::Approx(15.0f * scale).margin(0.51f));
    CHECK(fonts.body->FontSize == Catch::Approx(13.0f * scale).margin(0.51f));
    CHECK(fonts.bodySmall->FontSize == Catch::Approx(12.0f * scale).margin(0.51f));
    CHECK(fonts.label->FontSize == Catch::Approx(13.0f * scale).margin(0.51f));
    CHECK(fonts.mono->FontSize == Catch::Approx(12.0f * scale).margin(0.51f));
    CHECK(fonts.monoStrong->FontSize == Catch::Approx(12.0f * scale).margin(0.51f));
}

} // namespace

TEST_CASE("Initialize loads the Aegis font roles at the chosen scale") {
    ScopedContext context;
    REQUIRE(aegis::Initialize({1.0f}));
    BuildAtlas();
    CheckFontSizes(1.0f);
    CHECK(aegis::UiScale() == Catch::Approx(1.0f));
}

TEST_CASE("Initialize scales font roles at 1.5x") {
    ScopedContext context;
    REQUIRE(aegis::Initialize({1.5f}));
    BuildAtlas();
    CheckFontSizes(1.5f);
    CHECK(aegis::UiScale() == Catch::Approx(1.5f));
}

TEST_CASE("Initialize clamps uiScale to the supported range") {
    {
        ScopedContext context;
        REQUIRE(aegis::Initialize({0.2f}));
        BuildAtlas();
        CHECK(aegis::UiScale() == Catch::Approx(1.0f));
        CheckFontSizes(1.0f);
    }
    {
        ScopedContext context;
        REQUIRE(aegis::Initialize({9.0f}));
        BuildAtlas();
        CHECK(aegis::UiScale() == Catch::Approx(2.0f));
        CheckFontSizes(2.0f);
    }
}
