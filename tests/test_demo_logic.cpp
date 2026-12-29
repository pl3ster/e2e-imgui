#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "cli.hpp"
#include "hotkey_poll.hpp"

#include <string>
#include <vector>

using namespace demo;

TEST_CASE("demo CLI defaults") {
    std::string error = "sentinel";
    const DemoOptions options = ParseArgs({"aegis_demo"}, &error);
    CHECK(error.empty());
    CHECK(options.configDir == std::filesystem::path("config"));
    CHECK(options.tab == aegis::Tab::Aim);
    CHECK(options.width == 1280);
    CHECK(options.height == 1024);
    CHECK_FALSE(options.sizeExplicit);
    CHECK_FALSE(options.uiScale.has_value());
    CHECK(options.screenshotPath.empty());
    CHECK_FALSE(options.help);
}

TEST_CASE("demo CLI parses supported flags in both value forms") {
    {
        std::string error;
        const DemoOptions options = ParseArgs(
            {"aegis_demo", "--tab", "visuals", "--size", "640x600", "--ui-scale", "1.5", "--config-dir", "C:\\tmp\\x",
             "--screenshot", "out.png"},
            &error);
        CHECK(error.empty());
        CHECK(options.tab == aegis::Tab::Visuals);
        CHECK(options.width == 640);
        CHECK(options.height == 600);
        CHECK(options.sizeExplicit);
        REQUIRE(options.uiScale.has_value());
        CHECK(*options.uiScale == Catch::Approx(1.5f));
        CHECK(options.configDir == std::filesystem::path("C:\\tmp\\x"));
        CHECK(options.screenshotPath == "out.png");
    }
    {
        std::string error;
        const DemoOptions options = ParseArgs(
            {"aegis_demo", "--tab=misc", "--size=360x560", "--ui-scale=2", "--config-dir=cfg", "--screenshot=shot.png"},
            &error);
        CHECK(error.empty());
        CHECK(options.tab == aegis::Tab::Misc);
        CHECK(options.width == 360);
        CHECK(options.height == 560);
        CHECK(options.sizeExplicit);
        REQUIRE(options.uiScale.has_value());
        CHECK(*options.uiScale == Catch::Approx(2.0f));
        CHECK(options.configDir == std::filesystem::path("cfg"));
        CHECK(options.screenshotPath == "shot.png");
    }
    {
        std::string error;
        const DemoOptions options = ParseArgs({"aegis_demo", "--help"}, &error);
        CHECK(error.empty());
        CHECK(options.help);
    }
    {
        std::string error;
        ParseArgs({"aegis_demo", "--tab=config"}, &error);
        CHECK(error.empty());
    }
}

TEST_CASE("demo CLI rejects invalid input") {
    const std::vector<std::vector<std::string>> cases = {
        {"aegis_demo", "--bogus"},
        {"aegis_demo", "--tab"},
        {"aegis_demo", "--tab=settings"},
        {"aegis_demo", "--tab=Aim"},
        {"aegis_demo", "--size"},
        {"aegis_demo", "--size", "640"},
        {"aegis_demo", "--size", "0x600"},
        {"aegis_demo", "--size", "640x0"},
        {"aegis_demo", "--size", "abcxdef"},
        {"aegis_demo", "--size", "640x600x2"},
        {"aegis_demo", "--size", "-640x600"},
        {"aegis_demo", "--size", "640x600.5"},
        {"aegis_demo", "--ui-scale"},
        {"aegis_demo", "--ui-scale", "0.9"},
        {"aegis_demo", "--ui-scale", "2.1"},
        {"aegis_demo", "--ui-scale", "nan"},
        {"aegis_demo", "--ui-scale", "inf"},
        {"aegis_demo", "--ui-scale", "1.5x"},
        {"aegis_demo", "--config-dir"},
        {"aegis_demo", "--config-dir="},
        {"aegis_demo", "--screenshot"},
        {"aegis_demo", "--screenshot="},
        {"aegis_demo", "positional"},
        {"aegis_demo", "--tab", "aim", "--unknown"},
    };
    for (const auto& args : cases) {
        std::string error;
        ParseArgs(args, &error);
        INFO("args: " << (args.size() > 1 ? args[1] : "") << " " << (args.size() > 2 ? args[2] : ""));
        CHECK_FALSE(error.empty());
    }
}

TEST_CASE("demo CLI validation enforces scale and responsive minimums") {
    DemoOptions options;
    std::string error;

    options.width = 360;
    options.height = 560;
    CHECK(ValidateOptions(options, 1.0f, &error));
    CHECK(error.empty());

    options.width = 359;
    CHECK_FALSE(ValidateOptions(options, 1.0f, &error));
    CHECK_FALSE(error.empty());

    options.width = 360;
    options.height = 559;
    CHECK_FALSE(ValidateOptions(options, 1.0f, &error));

    options.width = 360;
    options.height = 560;
    CHECK(ValidateOptions(options, 1.0f, &error));

    options.width = 8192;
    options.height = 8192;
    CHECK(ValidateOptions(options, 1.0f, &error));
    options.width = 8193;
    CHECK_FALSE(ValidateOptions(options, 1.0f, &error));

    options.width = 540;
    options.height = 840;
    CHECK(ValidateOptions(options, 1.5f, &error));
    options.width = 539;
    CHECK_FALSE(ValidateOptions(options, 1.5f, &error));
    options.width = 540;
    options.height = 839;
    CHECK_FALSE(ValidateOptions(options, 1.5f, &error));

    options.width = 720;
    options.height = 1120;
    CHECK(ValidateOptions(options, 2.0f, &error));

    options.width = 1280;
    options.height = 1024;
    CHECK_FALSE(ValidateOptions(options, 2.0f, &error));

    CHECK_FALSE(ValidateOptions(options, 0.9f, &error));
    CHECK_FALSE(ValidateOptions(options, 2.1f, &error));
    CHECK(ValidateOptions(options, 1.0f, nullptr));
}

TEST_CASE("hotkey poll toggles once per press and rearms after release") {
    HotkeyPollState state;
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK(UpdateHotkeyPoll(state, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK(UpdateHotkeyPoll(state, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, true, false));
}

TEST_CASE("hotkey poll is suppressed while capturing and re-arms only after release") {
    HotkeyPollState state;
    CHECK_FALSE(UpdateHotkeyPoll(state, true, true));
    CHECK_FALSE(state.armed);
    CHECK_FALSE(UpdateHotkeyPoll(state, true, true));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false)); // arms on release, does not toggle
    CHECK(state.armed);
    CHECK(UpdateHotkeyPoll(state, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, true, false));

    HotkeyPollState other;
    CHECK_FALSE(UpdateHotkeyPoll(other, false, true));
    CHECK_FALSE(other.armed);
    // Capture ends while the key is still held: no immediate toggle.
    CHECK_FALSE(UpdateHotkeyPoll(other, true, false));
    CHECK_FALSE(other.armed);
    CHECK_FALSE(UpdateHotkeyPoll(other, true, false));
    CHECK_FALSE(UpdateHotkeyPoll(other, false, false));
    CHECK(other.armed);
    CHECK(UpdateHotkeyPoll(other, true, false));
}

TEST_CASE("hotkey poll ignores key-up transitions and capture without keys") {
    HotkeyPollState state;
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, true));
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
    CHECK(state.armed);
    CHECK_FALSE(UpdateHotkeyPoll(state, false, false));
}
