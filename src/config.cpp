#include "aegis/config.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <system_error>

namespace aegis {

namespace {

using json = nlohmann::json;

constexpr const char* kProfileKeys[kProfileCount] = {"csgo", "rust", "apex", "pubg", "gta"};
constexpr const char* kProfileNames[kProfileCount] = {"CS:GO", "Rust", "Apex Legends", "PUBG", "GTA V / VI"};
constexpr const char* kTabNames[kTabCount] = {"aim", "visuals", "misc", "config"};

constexpr double kFovMin = 1.0;
constexpr double kFovMax = 30.0;
constexpr double kFovStep = 0.5;
constexpr double kSmoothnessMin = 1.0;
constexpr double kSmoothnessMax = 15.0;
constexpr double kSmoothnessStep = 0.2;
constexpr int kDistanceMin = 50;
constexpr int kDistanceMax = 500;
constexpr int kDistanceStep = 50;

ConfigResult Failure(std::string message, bool notFound = false) {
    ConfigResult result;
    result.ok = false;
    result.notFound = notFound;
    result.error = std::move(message);
    return result;
}

std::string UpperAscii(std::string_view text) {
    std::string out(text);
    for (char& c : out) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return out;
}

const json* FindField(const json& object, const char* key) {
    if (!object.is_object()) {
        return nullptr;
    }
    const auto it = object.find(key);
    if (it == object.end()) {
        return nullptr;
    }
    return &(*it);
}

bool ReadBool(const json& object, const char* key, bool* out) {
    const json* value = FindField(object, key);
    if (value == nullptr || !value->is_boolean()) {
        return false;
    }
    *out = value->get<bool>();
    return true;
}

// Accepts any JSON number, rejects non-finite values and values outside [minValue, maxValue],
// then snaps in-range values to the nearest step with half-up tie behaviour.
bool ReadSnappedFloat(const json& object, const char* key, double minValue, double maxValue, double step,
                      float* out) {
    const json* value = FindField(object, key);
    if (value == nullptr || !value->is_number()) {
        return false;
    }
    double raw = 0.0;
    try {
        raw = value->get<double>();
    } catch (...) {
        return false;
    }
    if (!std::isfinite(raw) || raw < minValue || raw > maxValue) {
        return false;
    }
    const double steps = std::floor((raw - minValue) / step + 0.5 + 1e-9);
    double snapped = minValue + steps * step;
    if (snapped > maxValue) {
        snapped = maxValue;
    }
    if (snapped < minValue) {
        snapped = minValue;
    }
    *out = static_cast<float>(snapped);
    return true;
}

bool ReadSnappedInt(const json& object, const char* key, int minValue, int maxValue, int step, int* out) {
    const json* value = FindField(object, key);
    if (value == nullptr || !value->is_number_integer()) {
        return false;
    }
    long long raw = 0;
    try {
        raw = value->get<long long>();
    } catch (...) {
        return false;
    }
    if (raw < minValue || raw > maxValue) {
        return false;
    }
    const long long offset = raw - minValue;
    const long long steps = (offset + step / 2) / step;
    long long snapped = minValue + steps * step;
    if (snapped > maxValue) {
        snapped = maxValue;
    }
    *out = static_cast<int>(snapped);
    return true;
}

bool ReadProfile(const json& profiles, int index, ProfileSettings* out, std::string* error) {
    const std::string name = kProfileKeys[index];
    const json* object = FindField(profiles, name.c_str());
    if (object == nullptr || !object->is_object()) {
        *error = "Missing or invalid profile object: " + name;
        return false;
    }
    ProfileSettings settings;
    if (!ReadBool(*object, "aimbot", &settings.aimbot) || !ReadBool(*object, "rcs", &settings.rcs) ||
        !ReadBool(*object, "visibilityCheck", &settings.visibilityCheck) ||
        !ReadBool(*object, "boxEsp", &settings.boxEsp) || !ReadBool(*object, "healthArmor", &settings.healthArmor) ||
        !ReadBool(*object, "bunnyhop", &settings.bunnyhop) || !ReadBool(*object, "streamProof", &settings.streamProof)) {
        *error = "Invalid or missing boolean field in profile: " + name;
        return false;
    }
    if (!ReadSnappedFloat(*object, "fov", kFovMin, kFovMax, kFovStep, &settings.fov)) {
        *error = "Invalid fov in profile: " + name;
        return false;
    }
    if (!ReadSnappedFloat(*object, "smoothness", kSmoothnessMin, kSmoothnessMax, kSmoothnessStep, &settings.smoothness)) {
        *error = "Invalid smoothness in profile: " + name;
        return false;
    }
    if (!ReadSnappedInt(*object, "maxDistance", kDistanceMin, kDistanceMax, kDistanceStep, &settings.maxDistance)) {
        *error = "Invalid maxDistance in profile: " + name;
        return false;
    }
    *out = settings;
    return true;
}

json ProfileToJson(const ProfileSettings& settings) {
    const auto round3 = [](float value) {
        return std::round(static_cast<double>(value) * 1000.0) / 1000.0;
    };
    return json{
        {"aimbot", settings.aimbot},
        {"rcs", settings.rcs},
        {"visibilityCheck", settings.visibilityCheck},
        {"fov", round3(settings.fov)},
        {"smoothness", round3(settings.smoothness)},
        {"boxEsp", settings.boxEsp},
        {"healthArmor", settings.healthArmor},
        {"maxDistance", settings.maxDistance},
        {"bunnyhop", settings.bunnyhop},
        {"streamProof", settings.streamProof},
    };
}

} // namespace

const char* ProfileName(Profile profile) {
    const int index = static_cast<int>(profile);
    if (index < 0 || index >= kProfileCount) {
        return kProfileNames[0];
    }
    return kProfileNames[index];
}

const char* ProfileKey(Profile profile) {
    const int index = static_cast<int>(profile);
    if (index < 0 || index >= kProfileCount) {
        return kProfileKeys[0];
    }
    return kProfileKeys[index];
}

bool ParseProfileKey(std::string_view key, Profile* out) {
    if (out == nullptr) {
        return false;
    }
    for (int i = 0; i < kProfileCount; ++i) {
        if (key == kProfileKeys[i]) {
            *out = static_cast<Profile>(i);
            return true;
        }
    }
    return false;
}

std::string ReadyStatus(Profile profile) { return UpperAscii(ProfileName(profile)) + " · READY"; }

const char* TabName(Tab tab) {
    const int index = static_cast<int>(tab);
    if (index < 0 || index >= kTabCount) {
        return kTabNames[0];
    }
    return kTabNames[index];
}

bool ParseTabName(std::string_view name, Tab* out) {
    if (out == nullptr) {
        return false;
    }
    for (int i = 0; i < kTabCount; ++i) {
        if (name == kTabNames[i]) {
            *out = static_cast<Tab>(i);
            return true;
        }
    }
    return false;
}

bool IsSupportedMenuKey(int vk) {
    if (vk == 0x2D || vk == 0x2E || vk == 0x24 || vk == 0x23 || vk == 0x21 || vk == 0x22 || vk == 0x13 || vk == 0x91) {
        return true;
    }
    if (vk >= 0x70 && vk <= 0x87) { // F1 to F24
        return true;
    }
    if (vk >= 0x41 && vk <= 0x5A) { // A to Z
        return true;
    }
    if (vk >= 0x30 && vk <= 0x39) { // 0 to 9
        return true;
    }
    if (vk >= 0x60 && vk <= 0x69) { // numpad 0 to 9
        return true;
    }
    return false;
}

const char* MenuKeyLabel(int vk) {
    switch (vk) {
        case 0x2D:
            return "INS";
        case 0x2E:
            return "DEL";
        case 0x24:
            return "HOME";
        case 0x23:
            return "END";
        case 0x21:
            return "PGUP";
        case 0x22:
            return "PGDN";
        case 0x13:
            return "PAUSE";
        case 0x91:
            return "SCRLK";
        default:
            break;
    }
    static thread_local char buffer[8];
    if (vk >= 0x70 && vk <= 0x87) {
        std::snprintf(buffer, sizeof(buffer), "F%d", vk - 0x70 + 1);
        return buffer;
    }
    if (vk >= 0x41 && vk <= 0x5A) {
        buffer[0] = static_cast<char>(vk);
        buffer[1] = '\0';
        return buffer;
    }
    if (vk >= 0x30 && vk <= 0x39) {
        buffer[0] = static_cast<char>(vk);
        buffer[1] = '\0';
        return buffer;
    }
    if (vk >= 0x60 && vk <= 0x69) {
        std::snprintf(buffer, sizeof(buffer), "NUM%d", vk - 0x60);
        return buffer;
    }
    return "KEY";
}

ConfigResult LoadMenuState(MenuState& state, const std::filesystem::path& path) {
    try {
        std::error_code ec;
        const bool exists = std::filesystem::exists(path, ec);
        if (ec) {
            return Failure("Could not inspect preset file: " + ec.message());
        }
        if (!exists) {
            return Failure("Preset file not found: " + path.string(), true);
        }
        if (!std::filesystem::is_regular_file(path, ec) || ec) {
            return Failure("Preset path is not a regular file: " + path.string());
        }

        std::string text;
        {
            std::ifstream in(path, std::ios::binary);
            if (!in) {
                return Failure("Could not open preset file: " + path.string());
            }
            in.seekg(0, std::ios::end);
            const std::streamoff size = in.tellg();
            if (size < 0) {
                return Failure("Could not read preset file: " + path.string());
            }
            in.seekg(0, std::ios::beg);
            text.resize(static_cast<std::size_t>(size));
            if (size > 0 && !in.read(text.data(), size)) {
                return Failure("Could not read preset file: " + path.string());
            }
        }

        json document;
        try {
            document = json::parse(text);
        } catch (const std::exception& exception) {
            return Failure(std::string("Invalid JSON: ") + exception.what());
        }
        if (!document.is_object()) {
            return Failure("Preset root must be a JSON object");
        }

        const json* version = FindField(document, "version");
        if (version == nullptr || !version->is_number_integer() || version->get<int>() != 1) {
            return Failure("Unsupported preset version");
        }

        const json* activeProfile = FindField(document, "activeProfile");
        Profile profile = Profile::Csgo;
        if (activeProfile == nullptr || !activeProfile->is_string() ||
            !ParseProfileKey(activeProfile->get<std::string>(), &profile)) {
            return Failure("Unknown activeProfile");
        }

        const json* menuKey = FindField(document, "menuToggleKey");
        if (menuKey == nullptr || !menuKey->is_number_integer()) {
            return Failure("menuToggleKey must be an integer");
        }
        int toggleKey = 0;
        try {
            toggleKey = menuKey->get<int>();
        } catch (...) {
            return Failure("menuToggleKey is out of range");
        }
        if (!IsSupportedMenuKey(toggleKey)) {
            return Failure("menuToggleKey is not supported");
        }

        const json* profiles = FindField(document, "profiles");
        if (profiles == nullptr || !profiles->is_object()) {
            return Failure("profiles must be an object");
        }

        std::array<ProfileSettings, kProfileCount> parsed{};
        for (int i = 0; i < kProfileCount; ++i) {
            std::string error;
            if (!ReadProfile(*profiles, i, &parsed[static_cast<std::size_t>(i)], &error)) {
                return Failure(error);
            }
        }

        state.profile = profile;
        state.menuToggleKey = toggleKey;
        state.profiles = parsed;
        ConfigResult result;
        result.ok = true;
        return result;
    } catch (const std::exception& exception) {
        return Failure(std::string("Could not load preset: ") + exception.what());
    } catch (...) {
        return Failure("Could not load preset");
    }
}

ConfigResult SaveMenuState(const MenuState& state, const std::filesystem::path& path) {
    try {
        const std::filesystem::path parent = path.parent_path();
        if (!parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
            if (ec) {
                return Failure("Could not create preset directory: " + ec.message());
            }
        }

        json profiles = json::object();
        for (int i = 0; i < kProfileCount; ++i) {
            profiles[kProfileKeys[i]] = ProfileToJson(state.profiles[static_cast<std::size_t>(i)]);
        }
        const json document{
            {"version", 1},
            {"activeProfile", ProfileKey(state.profile)},
            {"menuToggleKey", state.menuToggleKey},
            {"profiles", profiles},
        };

        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        if (!out) {
            return Failure("Could not open preset file for writing: " + path.string());
        }
        const std::string text = document.dump(2) + "\n";
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out.good()) {
            return Failure("Could not write preset file: " + path.string());
        }
        ConfigResult result;
        result.ok = true;
        return result;
    } catch (const std::exception& exception) {
        return Failure(std::string("Could not save preset: ") + exception.what());
    } catch (...) {
        return Failure("Could not save preset");
    }
}

} // namespace aegis
