#include "win32_window.hpp"

#include <imgui.h>
#include <imgui_impl_win32.h>

#include <algorithm>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace demo {

namespace {

constexpr const wchar_t* kWindowClassName = L"AegisImGuiTemplateWindow";
Win32Window* g_window = nullptr;

} // namespace

void SetDpiAwareness() { SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); }

UINT SystemDpi() {
    const UINT dpi = GetDpiForSystem();
    return dpi == 0 ? 96u : dpi;
}

UINT WindowDpi(HWND hwnd) {
    const UINT dpi = hwnd != nullptr ? GetDpiForWindow(hwnd) : 0u;
    return dpi == 0 ? 96u : dpi;
}

Win32Window::~Win32Window() {
    if (g_window == this) {
        g_window = nullptr;
    }
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
}

bool Win32Window::create(HINSTANCE instance, const wchar_t* title, int clientWidth, int clientHeight,
                         int minClientWidth, int minClientHeight) {
    instance_ = instance;
    minClientWidth_ = std::max(1, minClientWidth);
    minClientHeight_ = std::max(1, minClientHeight);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = &Win32Window::WindowProc;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kWindowClassName;
    if (RegisterClassExW(&windowClass) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    RECT rect{0, 0, std::max(1, clientWidth), std::max(1, clientHeight)};
    const DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&rect, style, FALSE, 0);

    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    const int windowWidth = rect.right - rect.left;
    const int windowHeight = rect.bottom - rect.top;
    const int x = workArea.left + std::max(0, (static_cast<int>(workArea.right - workArea.left) - windowWidth) / 2);
    const int y = workArea.top + std::max(0, (static_cast<int>(workArea.bottom - workArea.top) - windowHeight) / 2);

    g_window = this;
    hwnd_ = CreateWindowExW(0, kWindowClassName, title, style, x, y, windowWidth, windowHeight, nullptr, nullptr,
                            instance_, this);
    if (hwnd_ == nullptr) {
        g_window = nullptr;
        return false;
    }
    running_ = true;
    resizePending_ = false;
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    return true;
}

int Win32Window::clientWidth() const {
    if (hwnd_ == nullptr) {
        return 0;
    }
    RECT client{};
    GetClientRect(hwnd_, &client);
    return std::max(0, static_cast<int>(client.right - client.left));
}

int Win32Window::clientHeight() const {
    if (hwnd_ == nullptr) {
        return 0;
    }
    RECT client{};
    GetClientRect(hwnd_, &client);
    return std::max(0, static_cast<int>(client.bottom - client.top));
}

bool Win32Window::pumpMessages() {
    MSG message{};
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) {
            running_ = false;
            return false;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return running_;
}

bool Win32Window::consumeResize(int* width, int* height) {
    if (!resizePending_) {
        return false;
    }
    resizePending_ = false;
    if (width != nullptr) {
        *width = resizeWidth_;
    }
    if (height != nullptr) {
        *height = resizeHeight_;
    }
    return true;
}

LRESULT CALLBACK Win32Window::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (g_window != nullptr) {
        return g_window->handleMessage(hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT Win32Window::handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (ImGui::GetCurrentContext() != nullptr && ImGui_ImplWin32_WndProcHandler(hwnd, message, wParam, lParam) != 0) {
        return 1;
    }
    switch (message) {
        case WM_SIZE: {
            resizeWidth_ = static_cast<int>(LOWORD(lParam));
            resizeHeight_ = static_cast<int>(HIWORD(lParam));
            resizePending_ = true;
            return 0;
        }
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            RECT rect{0, 0, minClientWidth_, minClientHeight_};
            const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
            const DWORD exStyle = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE));
            AdjustWindowRectEx(&rect, style, FALSE, exStyle);
            info->ptMinTrackSize.x = rect.right - rect.left;
            info->ptMinTrackSize.y = rect.bottom - rect.top;
            return 0;
        }
        case WM_DPICHANGED: {
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            if (suggested != nullptr) {
                SetWindowPos(hwnd, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                             suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            return 0;
        }
        case WM_CLOSE:
            running_ = false;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}

} // namespace demo
