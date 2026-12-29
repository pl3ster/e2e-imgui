#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "aegis/config.hpp"
#include "aegis/menu.hpp"

#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace {

using Catch::Approx;
using nlohmann::json;
namespace fs = std::filesystem;

struct TempDir {
    fs::path path;
    TempDir() {
        static std::atomic<int> counter{0};
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = fs::temp_directory_path() /
               ("aegis_test_" + std::to_string(stamp) + "_" + std::to_string(counter.fetch_add(1)));
        fs::create_directories(path);
    }
    ~TempDir() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

json SaveToJson(const aegis::MenuState& state, const fs::path& directory) {
    const fs::path file = directory / "valid.json";
    const aegis::ConfigResult saved = aegis::SaveMenuState(state, file);
    REQUIRE(saved.ok);
    std::ifstream in(file, std::ios::binary);
    REQUIRE(in.good());
    json document;
    in >> document;
    return document;
}

void WriteJson(const fs::path& file, const json& document) {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    REQUIRE(out.good());
    out << document.dump(2) << "\n";
}

void CheckStateCoreEqual(const aegis::MenuState& a, const aegis::MenuState& b) {
    CHECK(a.profile == b.profile);
    CHECK(a.menuToggleKey == b.menuToggleKey);
    CHECK(a.statusText == b.statusText);
    CHECK(a.statusTone == b.statusTone);
    for (int i = 0; i < aegis::kProfileCount; ++i) {
        CHECK(a.profiles[static_cast<std::size_t>(i)] == b.profiles[static_cast<std::size_t>(i)]);
    }
}

aegis::MenuState MarkedState() {
    aegis::MenuState state;
    state.profile = aegis::Profile::Gta;
    state.menuToggleKey = 0x72;
    state.statusText = "MARKER";
    state.statusTone = aegis::StatusTone::Warning;
    state.profiles[4].fov = 22.0f;
    state.profiles[0].aimbot = false;
    return state;
}

} // namespace

TEST_CASE("default menu state matches the Aegis reference") {
    const aegis::MenuState state;
    CHECK(state.visible);
    CHECK(state.tab == aegis::Tab::Aim);
    CHECK(state.profile == aegis::Profile::Csgo);
    CHECK(state.menuToggleKey == 0x2D);
    CHECK(state.statusText == "CS:GO · READY");
    CHECK(state.statusTone == aegis::StatusTone::Neutral);
    CHECK_FALSE(state.profilePopupOpen);
    CHECK_FALSE(state.capturingKey);
    CHECK(state.panelScroll == 0.0f);
    CHECK(state.profiles[0] == aegis::ProfileSettings{});
    CHECK(state.profiles[0].aimbot);
    CHECK(state.profiles[0].rcs);
    CHECK(state.profiles[0].visibilityCheck);
    CHECK(state.profiles[0].fov == Approx(8.5f));
    CHECK(state.profiles[0].smoothness == Approx(4.2f));
    CHECK(state.profiles[0].boxEsp);
    CHECK(state.profiles[0].healthArmor);
    CHECK(state.profiles[0].maxDistance == 250);
    CHECK(state.profiles[0].bunnyhop);
    CHECK(state.profiles[0].streamProof);
    for (int i = 0; i < aegis::kProfileCount; ++i) {
        CHECK(state.profiles[static_cast<std::size_t>(i)] == aegis::ProfileSettings{});
    }
}

TEST_CASE("profile and tab names map to stable keys and display strings") {
    CHECK(std::string(aegis::ProfileName(aegis::Profile::Csgo)) == "CS:GO");
    CHECK(std::string(aegis::ProfileName(aegis::Profile::Rust)) == "Rust");
    CHECK(std::string(aegis::ProfileName(aegis::Profile::Apex)) == "Apex Legends");
    CHECK(std::string(aegis::ProfileName(aegis::Profile::Pubg)) == "PUBG");
    CHECK(std::string(aegis::ProfileName(aegis::Profile::Gta)) == "GTA V / VI");

    CHECK(std::string(aegis::ProfileKey(aegis::Profile::Csgo)) == "csgo");
    CHECK(std::string(aegis::ProfileKey(aegis::Profile::Rust)) == "rust");
    CHECK(std::string(aegis::ProfileKey(aegis::Profile::Apex)) == "apex");
    CHECK(std::string(aegis::ProfileKey(aegis::Profile::Pubg)) == "pubg");
    CHECK(std::string(aegis::ProfileKey(aegis::Profile::Gta)) == "gta");

    for (int i = 0; i < aegis::kProfileCount; ++i) {
        const auto profile = static_cast<aegis::Profile>(i);
        aegis::Profile parsed = aegis::Profile::Csgo;
        REQUIRE(aegis::ParseProfileKey(aegis::ProfileKey(profile), &parsed));
        CHECK(parsed == profile);
    }
    aegis::Profile parsed = aegis::Profile::Csgo;
    CHECK_FALSE(aegis::ParseProfileKey("", &parsed));
    CHECK_FALSE(aegis::ParseProfileKey("CSGO", &parsed));
    CHECK_FALSE(aegis::ParseProfileKey("gta5", &parsed));
    CHECK_FALSE(aegis::ParseProfileKey("rust", nullptr));

    CHECK(aegis::ReadyStatus(aegis::Profile::Csgo) == "CS:GO · READY");
    CHECK(aegis::ReadyStatus(aegis::Profile::Rust) == "RUST · READY");
    CHECK(aegis::ReadyStatus(aegis::Profile::Apex) == "APEX LEGENDS · READY");
    CHECK(aegis::ReadyStatus(aegis::Profile::Pubg) == "PUBG · READY");
    CHECK(aegis::ReadyStatus(aegis::Profile::Gta) == "GTA V / VI · READY");

    CHECK(std::string(aegis::TabName(aegis::Tab::Aim)) == "aim");
    CHECK(std::string(aegis::TabName(aegis::Tab::Visuals)) == "visuals");
    CHECK(std::string(aegis::TabName(aegis::Tab::Misc)) == "misc");
    CHECK(std::string(aegis::TabName(aegis::Tab::Config)) == "config");
    for (int i = 0; i < aegis::kTabCount; ++i) {
        const auto tab = static_cast<aegis::Tab>(i);
        aegis::Tab out = aegis::Tab::Config;
        REQUIRE(aegis::ParseTabName(aegis::TabName(tab), &out));
        CHECK(out == tab);
    }
    aegis::Tab tabOut = aegis::Tab::Aim;
    CHECK_FALSE(aegis::ParseTabName("Aim", &tabOut));
    CHECK_FALSE(aegis::ParseTabName("settings", &tabOut));
    CHECK_FALSE(aegis::ParseTabName("", &tabOut));
}

TEST_CASE("menu key labels and bindable set") {
    CHECK(std::string(aegis::MenuKeyLabel(0x2D)) == "INS");
    CHECK(std::string(aegis::MenuKeyLabel(0x2E)) == "DEL");
    CHECK(std::string(aegis::MenuKeyLabel(0x24)) == "HOME");
    CHECK(std::string(aegis::MenuKeyLabel(0x23)) == "END");
    CHECK(std::string(aegis::MenuKeyLabel(0x21)) == "PGUP");
    CHECK(std::string(aegis::MenuKeyLabel(0x22)) == "PGDN");
    CHECK(std::string(aegis::MenuKeyLabel(0x13)) == "PAUSE");
    CHECK(std::string(aegis::MenuKeyLabel(0x91)) == "SCRLK");
    CHECK(std::string(aegis::MenuKeyLabel(0x70)) == "F1");
    CHECK(std::string(aegis::MenuKeyLabel(0x87)) == "F24");
    CHECK(std::string(aegis::MenuKeyLabel(0x41)) == "A");
    CHECK(std::string(aegis::MenuKeyLabel(0x5A)) == "Z");
    CHECK(std::string(aegis::MenuKeyLabel(0x30)) == "0");
    CHECK(std::string(aegis::MenuKeyLabel(0x39)) == "9");
    CHECK(std::string(aegis::MenuKeyLabel(0x60)) == "NUM0");
    CHECK(std::string(aegis::MenuKeyLabel(0x69)) == "NUM9");

    for (int vk : {0x2D, 0x2E, 0x24, 0x23, 0x21, 0x22, 0x13, 0x91, 0x70, 0x87, 0x41, 0x5A, 0x30, 0x39, 0x60, 0x69}) {
        CHECK(aegis::IsSupportedMenuKey(vk));
    }
    for (int vk : {0x1B, 0x20, 0x09, 0x0D, 0x08, 0x5B, 0x5C, 0x12, 0x10, 0x11, 0x71 - 2, 0x00, -1, 0x100}) {
        CHECK_FALSE(aegis::IsSupportedMenuKey(vk));
    }
    CHECK_FALSE(aegis::IsSupportedMenuKey(0x6F)); // F25 boundary above F24
    CHECK_FALSE(aegis::IsSupportedMenuKey(0x88));
    CHECK_FALSE(aegis::IsSupportedMenuKey(0x3A));
    CHECK_FALSE(aegis::IsSupportedMenuKey(0x1F));
}

TEST_CASE("save and load roundtrip preserves every profile and field") {
    TempDir dir;
    aegis::MenuState original;
    original.profile = aegis::Profile::Apex;
    original.menuToggleKey = 0x71;
    original.profiles[0].aimbot = false;
    original.profiles[0].fov = 12.5f;
    original.profiles[1].boxEsp = false;
    original.profiles[1].smoothness = 7.4f;
    original.profiles[2].maxDistance = 400;
    original.profiles[2].streamProof = false;
    original.profiles[3].rcs = false;
    original.profiles[3].visibilityCheck = false;
    original.profiles[4].bunnyhop = false;
    original.profiles[4].healthArmor = false;

    const fs::path file = dir.path / "nested" / "deeper" / "aegis-demo.json";
    const aegis::ConfigResult saved = aegis::SaveMenuState(original, file);
    REQUIRE(saved.ok);
    CHECK(saved.error.empty());
    CHECK(fs::exists(file));

    aegis::MenuState loaded;
    loaded.statusText = "KEEP";
    const aegis::ConfigResult result = aegis::LoadMenuState(loaded, file);
    REQUIRE(result.ok);
    CHECK_FALSE(result.notFound);
    CHECK(loaded.profile == original.profile);
    CHECK(loaded.menuToggleKey == original.menuToggleKey);
    for (int i = 0; i < aegis::kProfileCount; ++i) {
        CHECK(loaded.profiles[static_cast<std::size_t>(i)] == original.profiles[static_cast<std::size_t>(i)]);
    }
    CHECK(loaded.tab == aegis::Tab::Aim);
    CHECK(loaded.statusText == "KEEP");
    CHECK(loaded.statusTone == aegis::StatusTone::Neutral);
    CHECK(loaded.visible);
}

TEST_CASE("load reports missing files and rejects directories without changing state") {
    TempDir dir;
    aegis::MenuState state = MarkedState();
    const aegis::MenuState before = state;

    const aegis::ConfigResult missing = aegis::LoadMenuState(state, dir.path / "missing.json");
    CHECK_FALSE(missing.ok);
    CHECK(missing.notFound);
    CHECK_FALSE(missing.error.empty());
    CheckStateCoreEqual(state, before);
    CHECK(state.profiles[4].fov == Approx(before.profiles[4].fov));
    CHECK(state.profiles[4].maxDistance == before.profiles[4].maxDistance);

    const aegis::ConfigResult directory = aegis::LoadMenuState(state, dir.path);
    CHECK_FALSE(directory.ok);
    CHECK_FALSE(directory.notFound);
    CHECK_FALSE(directory.error.empty());
    CheckStateCoreEqual(state, before);
}

TEST_CASE("load rejects invalid documents atomically") {
    TempDir dir;
    const aegis::MenuState base = MarkedState();
    const json valid = SaveToJson(base, dir.path);

    struct Mutation {
        const char* name;
        std::function<void(json&)> mutate;
    };
    const std::vector<Mutation> mutations = {
        {"malformed version", [](json& d) { d["version"] = 2; }},
        {"missing version", [](json& d) { d.erase("version"); }},
        {"unknown active profile", [](json& d) { d["activeProfile"] = "valorant"; }},
        {"active profile wrong type", [](json& d) { d["activeProfile"] = 3; }},
        {"unsupported menu key", [](json& d) { d["menuToggleKey"] = 0x1B; }},
        {"menu key wrong type", [](json& d) { d["menuToggleKey"] = "INS"; }},
        {"missing profile", [](json& d) { d["profiles"].erase("gta"); }},
        {"profile not object", [](json& d) { d["profiles"]["gta"] = 7; }},
        {"missing field", [](json& d) { d["profiles"]["gta"].erase("fov"); }},
        {"wrong bool type", [](json& d) { d["profiles"]["gta"]["aimbot"] = 1; }},
        {"wrong number type", [](json& d) { d["profiles"]["gta"]["fov"] = "8.5"; }},
        {"wrong integer type", [](json& d) { d["profiles"]["gta"]["maxDistance"] = 250.5; }},
        {"fov above range", [](json& d) { d["profiles"]["gta"]["fov"] = 30.5; }},
        {"fov below range", [](json& d) { d["profiles"]["gta"]["fov"] = 0.5; }},
        {"smoothness above range", [](json& d) { d["profiles"]["gta"]["smoothness"] = 15.1; }},
        {"maxDistance below range", [](json& d) { d["profiles"]["gta"]["maxDistance"] = 40; }},
        {"maxDistance above range", [](json& d) { d["profiles"]["gta"]["maxDistance"] = 510; }},
        {"non-finite nan literal", [](json& d) { d["profiles"]["gta"]["fov"] = "NaN"; }},
    };

    int index = 0;
    for (const Mutation& mutation : mutations) {
        INFO(mutation.name);
        json document = valid;
        mutation.mutate(document);
        const fs::path file = dir.path / ("bad_" + std::to_string(index++) + ".json");
        WriteJson(file, document);

        aegis::MenuState state = MarkedState();
        const aegis::MenuState before = state;
        const aegis::ConfigResult result = aegis::LoadMenuState(state, file);
        CHECK_FALSE(result.ok);
        CHECK_FALSE(result.notFound);
        CHECK_FALSE(result.error.empty());
        CheckStateCoreEqual(state, before);
        CHECK(state.profiles[4].fov == Approx(before.profiles[4].fov));
        CHECK(state.profiles[4].maxDistance == before.profiles[4].maxDistance);
    }

    // Malformed JSON text.
    {
        const fs::path file = dir.path / "malformed.json";
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << "{ not valid json";
        out.close();
        aegis::MenuState state = MarkedState();
        const aegis::MenuState before = state;
        const aegis::ConfigResult result = aegis::LoadMenuState(state, file);
        CHECK_FALSE(result.ok);
        CHECK_FALSE(result.notFound);
        CHECK_FALSE(result.error.empty());
        CheckStateCoreEqual(state, before);
    }

    // JSON number overflow (1e999) must be rejected, not converted to infinity or a clamped value.
    {
        std::string text = valid.dump(2);
        const std::string needle = "\"fov\": 22.0";
        const std::size_t position = text.find(needle);
        REQUIRE(position != std::string::npos);
        text.replace(position, needle.size(), "\"fov\": 1e999");
        const fs::path file = dir.path / "overflow.json";
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out << text;
        out.close();

        aegis::MenuState state = MarkedState();
        const aegis::MenuState before = state;
        const aegis::ConfigResult result = aegis::LoadMenuState(state, file);
        CHECK_FALSE(result.ok);
        CHECK_FALSE(result.notFound);
        CHECK_FALSE(result.error.empty());
        CheckStateCoreEqual(state, before);
    }
}

TEST_CASE("load snaps in-range off-step values half-up") {
    TempDir dir;
    struct Case {
        const char* field;
        json input;
        float expectedFov = 0.0f;
        float expectedSmoothness = 0.0f;
        int expectedDistance = 0;
    };
    const std::vector<Case> cases = {
        {"fov 8.3 -> 8.5", 8.3, 8.5f, 4.2f, 250},
        {"fov 8.2 -> 8.0", 8.2, 8.0f, 4.2f, 250},
        {"fov 8.25 tie -> 8.5", 8.25, 8.5f, 4.2f, 250},
        {"smoothness 4.3 tie -> 4.4", 4.3, 8.5f, 4.4f, 250},
        {"maxDistance 260 -> 250", 260, 8.5f, 4.2f, 250},
        {"maxDistance 275 tie -> 300", 275, 8.5f, 4.2f, 300},
    };
    for (const Case& c : cases) {
        INFO(c.field);
        aegis::MenuState state;
        json document = SaveToJson(state, dir.path);
        const std::string label(c.field);
        if (label.rfind("fov", 0) == 0) {
            document["profiles"]["csgo"]["fov"] = c.input;
        } else if (label.rfind("smoothness", 0) == 0) {
            document["profiles"]["csgo"]["smoothness"] = c.input;
        } else {
            document["profiles"]["csgo"]["maxDistance"] = c.input;
        }
        const fs::path file = dir.path / "snap.json";
        WriteJson(file, document);
        const aegis::ConfigResult result = aegis::LoadMenuState(state, file);
        REQUIRE(result.ok);
        CHECK(state.profiles[0].fov == Approx(c.expectedFov));
        CHECK(state.profiles[0].smoothness == Approx(c.expectedSmoothness));
        CHECK(state.profiles[0].maxDistance == c.expectedDistance);
    }
}

TEST_CASE("save reports errors for invalid destinations without throwing") {
    TempDir dir;
    const aegis::MenuState state = MarkedState();
    const fs::path blocker = dir.path / "blocker";
    {
        std::ofstream out(blocker, std::ios::binary | std::ios::trunc);
        out << "not a directory";
    }
    const aegis::ConfigResult blocked = aegis::SaveMenuState(state, blocker / "aegis.json");
    CHECK_FALSE(blocked.ok);
    CHECK_FALSE(blocked.error.empty());

    fs::create_directories(dir.path / "target_dir");
    const aegis::ConfigResult directory = aegis::SaveMenuState(state, dir.path / "target_dir");
    CHECK_FALSE(directory.ok);
    CHECK_FALSE(directory.error.empty());

    const aegis::ConfigResult good = aegis::SaveMenuState(state, dir.path / "fresh" / "sub" / "aegis.json");
    REQUIRE(good.ok);
    CHECK(fs::exists(dir.path / "fresh" / "sub" / "aegis.json"));
}

TEST_CASE("ResetTransients clears popup capture scroll and highlights the active profile") {
    aegis::MenuState state;
    state.profile = aegis::Profile::Pubg;
    state.profilePopupOpen = true;
    state.profilePopupHighlight = 0;
    state.capturingKey = true;
    state.panelScroll = 42.0f;
    aegis::ResetTransients(state);
    CHECK_FALSE(state.profilePopupOpen);
    CHECK_FALSE(state.capturingKey);
    CHECK(state.panelScroll == 0.0f);
    CHECK(state.profilePopupHighlight == static_cast<int>(aegis::Profile::Pubg));
    CHECK(state.profile == aegis::Profile::Pubg);
    CHECK(state.visible);

    aegis::SetStatus(state, "PRESET SAVED", aegis::StatusTone::Success);
    CHECK(state.statusText == "PRESET SAVED");
    CHECK(state.statusTone == aegis::StatusTone::Success);
}
