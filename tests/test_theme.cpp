#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <imgui.h>

#include "aegis/theme.hpp"

#include <cmath>

namespace {

long ExpectedRasterPx(double cssPx, double ratio, float scale) {
    return std::lround(cssPx * ratio * static_cast<double>(scale));
}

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

    // Raster sizes are CSS em sizes scaled by each face's ascent/descent ratio so glyphs
    // match the reference browser rendering at the same CSS pixel size.
    const float titlePx = static_cast<float>(ExpectedRasterPx(15.0, 1.276, scale));
    const float bodyPx = static_cast<float>(ExpectedRasterPx(13.0, 1.22, scale));
    const float bodySmallPx = static_cast<float>(ExpectedRasterPx(12.0, 1.22, scale));
    const float labelPx = static_cast<float>(ExpectedRasterPx(13.0, 1.22, scale));
    const float monoPx = static_cast<float>(ExpectedRasterPx(12.0, 1.481, scale));
    const float monoStrongPx = static_cast<float>(ExpectedRasterPx(12.0, 1.481, scale));
    CHECK(fonts.title->FontSize == Catch::Approx(titlePx).margin(0.01f));
    CHECK(fonts.body->FontSize == Catch::Approx(bodyPx).margin(0.01f));
    CHECK(fonts.bodySmall->FontSize == Catch::Approx(bodySmallPx).margin(0.01f));
    CHECK(fonts.label->FontSize == Catch::Approx(labelPx).margin(0.01f));
    CHECK(fonts.mono->FontSize == Catch::Approx(monoPx).margin(0.01f));
    CHECK(fonts.monoStrong->FontSize == Catch::Approx(monoStrongPx).margin(0.01f));
    CHECK(aegis::TitleFontPx() == Catch::Approx(titlePx));
    CHECK(aegis::BodyFontPx() == Catch::Approx(bodyPx));
    CHECK(aegis::BodySmallFontPx() == Catch::Approx(bodySmallPx));
    CHECK(aegis::LabelFontPx() == Catch::Approx(labelPx));
    CHECK(aegis::MonoFontPx() == Catch::Approx(monoPx));
    CHECK(aegis::MonoStrongFontPx() == Catch::Approx(monoStrongPx));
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
