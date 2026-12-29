#pragma once

#include <aegis/menu.hpp>

#include <filesystem>
#include <string>
#include <string_view>

namespace aegis {

struct ConfigResult {
    bool ok = false;
    bool notFound = false;
    std::string error;
};

const char* ProfileName(Profile profile);
const char* ProfileKey(Profile profile);
bool ParseProfileKey(std::string_view key, Profile* out);
std::string ReadyStatus(Profile profile);

const char* TabName(Tab tab);
bool ParseTabName(std::string_view name, Tab* out);

ConfigResult LoadMenuState(MenuState& state, const std::filesystem::path& path);
ConfigResult SaveMenuState(const MenuState& state, const std::filesystem::path& path);

const char* MenuKeyLabel(int vk);
bool IsSupportedMenuKey(int vk);

} // namespace aegis
