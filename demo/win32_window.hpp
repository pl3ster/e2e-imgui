#pragma once

#include <windows.h>

namespace demo {

void SetDpiAwareness();
UINT SystemDpi();
UINT WindowDpi(HWND hwnd);

class Win32Window {
public:
    Win32Window() = default;
    ~Win32Window();
    Win32Window(const Win32Window&) = delete;
    Win32Window& operator=(const Win32Window&) = delete;

    bool create(HINSTANCE instance, const wchar_t* title, int clientWidth, int clientHeight, int minClientWidth,
                int minClientHeight);
    HWND hwnd() const { return hwnd_; }
    int clientWidth() const;
    int clientHeight() const;
    bool running() const { return running_; }
    bool pumpMessages();
    bool consumeResize(int* width, int* height);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    HWND hwnd_ = nullptr;
    HINSTANCE instance_ = nullptr;
    bool running_ = true;
    bool resizePending_ = false;
    int resizeWidth_ = 0;
    int resizeHeight_ = 0;
    int minClientWidth_ = 0;
    int minClientHeight_ = 0;
};

} // namespace demo
