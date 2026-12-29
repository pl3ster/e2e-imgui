#pragma once

namespace demo {

struct HotkeyPollState {
    bool armed = true;
};

// Returns true on the frame the menu key should toggle visibility.
// While capturing a new key the poll is disarmed. After capture ends polling
// re-arms only once the physical key is released, so a held key never retriggers.
inline bool UpdateHotkeyPoll(HotkeyPollState& state, bool keyDown, bool capturing) {
    if (capturing) {
        state.armed = false;
        return false;
    }
    if (!state.armed) {
        if (!keyDown) {
            state.armed = true;
        }
        return false;
    }
    if (keyDown) {
        state.armed = false;
        return true;
    }
    return false;
}

} // namespace demo
