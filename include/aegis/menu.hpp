#pragma once

#include <aegis/layout.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace aegis {

enum class StatusTone { Neutral, Info, Success, Warning, Error };

struct ProfileSettings {
    bool aimbot = true;
    bool rcs = true;
    bool visibilityCheck = true;
    float fov = 8.5f;         // 1..30 step 0.5
    float smoothness = 4.2f;  // 1..15 step 0.2
    bool boxEsp = true;
    bool healthArmor = true;
    int maxDistance = 250;    // 50..500 step 50
    bool bunnyhop = true;
    bool streamProof = true;
    bool operator==(const ProfileSettings&) const = default;
};

inline constexpr int kDefaultMenuKey = 0x2D; // VK_INSERT

struct MenuState {
    bool visible = true;
    Tab tab = Tab::Aim;
    Profile profile = Profile::Csgo;
    std::array<ProfileSettings, kProfileCount> profiles{};
    int menuToggleKey = kDefaultMenuKey;
    std::string statusText = "CS:GO · READY";
    StatusTone statusTone = StatusTone::Neutral;

    // Transient UI state. Reset on unload, and panelScroll resets when the layout mode changes.
    bool profilePopupOpen = false;
    int profilePopupHighlight = 0;
    bool capturingKey = false;
    float panelScroll = 0.0f;
};

struct MenuActions {
    bool loadConfig = false;
    bool savePreset = false;
    bool unload = false;
    bool close = false;
    bool profileChanged = false;
    bool menuKeyCaptured = false;
    bool keyCaptureCancelled = false;
};

MenuActions RenderMenu(MenuState& state, const MenuFrame& frame);

inline void SetStatus(MenuState& state, std::string text, StatusTone tone) {
    state.statusText = std::move(text);
    state.statusTone = tone;
}

inline void ResetTransients(MenuState& state) {
    state.profilePopupOpen = false;
    state.profilePopupHighlight = static_cast<int>(state.profile);
    state.capturingKey = false;
    state.panelScroll = 0.0f;
}

} // namespace aegis
