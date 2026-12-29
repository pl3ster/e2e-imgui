#pragma once

#include <aegis/icons.hpp>
#include <aegis/layout.hpp>
#include <aegis/theme.hpp>
#include <imgui.h>

namespace aegis {

enum class ToggleRowStyle { Plain, Card };

namespace widgets {

enum class ButtonVariant { Primary, Secondary, Destructive };

bool TabButton(const char* id, const char* label, Icon icon, bool selected, const Rect& rect);
bool ActionButton(const char* id, const char* label, ButtonVariant variant, const Rect& rect);
bool IconButton(const char* id, Icon icon, const Rect& rect, const char* tooltip = nullptr);
bool KeycapButton(const char* id, const Rect& rect, bool capturing, const char* label);

float ToggleRowHeight(ToggleRowStyle style, bool hasDescription);
bool ToggleRow(const char* id, const char* label, const char* description, bool* value, const Rect& rect,
               ToggleRowStyle style = ToggleRowStyle::Plain, bool disabled = false);
bool SliderRow(const char* id, const char* label, float* value, float min, float max, float step, const char* format,
               const char* suffix, const Rect& rect);

bool ProfileSelect(const char* id, const Rect& rect, int* current, const char* const* items, int itemCount,
                   bool* popupOpen, int* highlight);
Rect ProfilePopupBounds(const Rect& selectRect, int itemCount);
Rect ProfilePopupItemRect(const Rect& selectRect, int itemIndex);

} // namespace widgets

} // namespace aegis
