#include "app.hpp"

#include "cli.hpp"
#include "d3d11_renderer.hpp"
#include "hotkey_poll.hpp"
#include "win32_window.hpp"

#include <aegis/config.hpp>
#include <aegis/menu.hpp>
#include <aegis/theme.hpp>

#include <imgui.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace demo {

namespace {

void WriteOutput(const std::string& text, bool error) {
    const HANDLE handle = GetStdHandle(error ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    const DWORD type = (handle != nullptr && handle != INVALID_HANDLE_VALUE) ? GetFileType(handle) : FILE_TYPE_UNKNOWN;
    if (type == FILE_TYPE_PIPE || type == FILE_TYPE_DISK) {
        DWORD written = 0;
        WriteFile(handle, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    } else {
        AttachConsole(ATTACH_PARENT_PROCESS);
        FILE* stream = nullptr;
        if (freopen_s(&stream, "CONOUT$", error ? "w" : "w", error ? stderr : stdout) == 0 && stream != nullptr) {
            std::fwrite(text.data(), 1, text.size(), error ? stderr : stdout);
            std::fflush(error ? stderr : stdout);
        }
    }
    if (error) {
        OutputDebugStringA(text.c_str());
    }
}

class FrameMetrics {
public:
    aegis::HostMetrics update(double dt) {
        if (!(dt > 0.0) || !std::isfinite(dt)) {
            return aegis::HostMetrics{0.0f, 0.0f};
        }
        elapsed_ += dt;
        frames_ += 1;
        if (elapsed_ >= 0.5) {
            smoothedFps_ = static_cast<double>(frames_) / elapsed_;
            smoothedMs_ = elapsed_ * 1000.0 / static_cast<double>(frames_);
            elapsed_ = 0.0;
            frames_ = 0;
            hasSmoothed_ = true;
        }
        if (hasSmoothed_) {
            return aegis::HostMetrics{static_cast<float>(smoothedFps_), static_cast<float>(smoothedMs_)};
        }
        return aegis::HostMetrics{static_cast<float>(1.0 / dt), static_cast<float>(dt * 1000.0)};
    }

private:
    double elapsed_ = 0.0;
    double smoothedFps_ = 0.0;
    double smoothedMs_ = 0.0;
    int frames_ = 0;
    bool hasSmoothed_ = false;
};

void DrawPreviewBackdrop(ImDrawList* drawList, float width, float height, float scale) {
    if (drawList == nullptr || scale <= 0.0f) {
        return;
    }
    const float spacing = 24.0f * scale;
    const float radius = std::max(1.0f, scale);
    const ImU32 dotColor = IM_COL32(0x3E, 0x48, 0x4F, 51); // outlineVariant at 20% alpha
    for (float y = spacing * 0.5f; y < height; y += spacing) {
        for (float x = spacing * 0.5f; x < width; x += spacing) {
            drawList->AddCircleFilled(ImVec2(x, y), radius, dotColor, 8);
        }
    }
}

int RunInteractive(const DemoOptions& options) {
    SetDpiAwareness();
    const float scale =
        options.uiScale.value_or(std::clamp(static_cast<float>(SystemDpi()) / 96.0f, 1.0f, 2.0f));
    DemoOptions effective = options;
    const int minimumWidth = static_cast<int>(std::ceil(360.0 * static_cast<double>(scale)));
    const int minimumHeight = static_cast<int>(std::ceil(560.0 * static_cast<double>(scale)));
    if (!effective.sizeExplicit) {
        effective.width = std::max(effective.width, minimumWidth);
        effective.height = std::max(effective.height, minimumHeight);
    }
    std::string error;
    if (!ValidateOptions(effective, scale, &error)) {
        WriteOutput("aegis_demo: " + error + "\n", true);
        return 2;
    }

    Win32Window window;
    if (!window.create(GetModuleHandleW(nullptr), L"Aegis ImGui Template", effective.width, effective.height,
                       minimumWidth, minimumHeight)) {
        WriteOutput("aegis_demo: failed to create the window\n", true);
        return 1;
    }

    D3D11Renderer renderer;
    if (!renderer.initialize(window.hwnd(), effective.width, effective.height)) {
        WriteOutput("aegis_demo: failed to initialize D3D11\n", true);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui_ImplWin32_Init(window.hwnd());
    ImGui_ImplDX11_Init(renderer.device(), renderer.context());
    aegis::Initialize({scale});

    aegis::MenuState state;
    HotkeyPollState hotkey;
    bool reopenResetsStatus = false;
    const std::filesystem::path configPath = options.configDir / "aegis-demo.json";
    FrameMetrics frameMetrics;

    LARGE_INTEGER frequency{};
    LARGE_INTEGER previous{};
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&previous);

    while (window.running()) {
        if (!window.pumpMessages()) {
            break;
        }
        int resizeWidth = 0;
        int resizeHeight = 0;
        if (window.consumeResize(&resizeWidth, &resizeHeight)) {
            if (resizeWidth > 0 && resizeHeight > 0) {
                renderer.resize(resizeWidth, resizeHeight);
            }
        }

        const int clientWidth = window.clientWidth();
        const int clientHeight = window.clientHeight();
        if (clientWidth <= 0 || clientHeight <= 0) {
            Sleep(10);
            continue;
        }

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double dt = static_cast<double>(now.QuadPart - previous.QuadPart) / static_cast<double>(frequency.QuadPart);
        previous = now;
        dt = std::clamp(dt, 1e-5, 0.25);
        const aegis::HostMetrics metrics = frameMetrics.update(dt);

        const bool keyDown = (GetAsyncKeyState(state.menuToggleKey) & 0x8000) != 0;
        const bool toggle = UpdateHotkeyPoll(hotkey, keyDown, state.capturingKey);
        if (toggle && !state.capturingKey) {
            state.visible = !state.visible;
            if (state.visible && reopenResetsStatus) {
                aegis::SetStatus(state, aegis::ReadyStatus(state.profile), aegis::StatusTone::Neutral);
                reopenResetsStatus = false;
            }
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        io.DisplaySize = ImVec2(static_cast<float>(clientWidth), static_cast<float>(clientHeight));
        ImGui::NewFrame();

        DrawPreviewBackdrop(ImGui::GetBackgroundDrawList(), static_cast<float>(clientWidth),
                            static_cast<float>(clientHeight), scale);

        aegis::MenuFrame frame;
        frame.viewportPos = ImVec2(0.0f, 0.0f);
        frame.viewportSize = ImVec2(static_cast<float>(clientWidth), static_cast<float>(clientHeight));
        frame.centerInViewport = true;
        frame.metrics = metrics;

        const aegis::MenuActions actions = aegis::RenderMenu(state, frame);

        if (actions.loadConfig) {
            const aegis::ConfigResult result = aegis::LoadMenuState(state, configPath);
            if (result.ok) {
                aegis::SetStatus(state, "PRESET LOADED", aegis::StatusTone::Success);
            } else if (result.notFound) {
                aegis::SetStatus(state, "NO SAVED PRESET", aegis::StatusTone::Warning);
            } else {
                aegis::SetStatus(state, "INVALID PRESET FILE", aegis::StatusTone::Error);
                WriteOutput("aegis_demo: " + result.error + "\n", true);
            }
        }
        if (actions.savePreset) {
            const aegis::ConfigResult result = aegis::SaveMenuState(state, configPath);
            if (result.ok) {
                aegis::SetStatus(state, "PRESET SAVED", aegis::StatusTone::Success);
            } else {
                aegis::SetStatus(state, "SAVE FAILED", aegis::StatusTone::Error);
                WriteOutput("aegis_demo: " + result.error + "\n", true);
            }
        }
        if (actions.close) {
            state.visible = false;
        }
        if (actions.unload) {
            aegis::ResetTransients(state);
            state.visible = false;
            reopenResetsStatus = true;
        }

        ImGui::Render();
        const float canvasR = 0x0F / 255.0f;
        const float canvasG = 0x14 / 255.0f;
        const float canvasB = 0x18 / 255.0f;
        if (renderer.beginFrame(canvasR, canvasG, canvasB, 1.0f)) {
            renderer.render(ImGui::GetDrawData());
        }
        renderer.present();
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    renderer.shutdown();
    return 0;
}

} // namespace

int Run(const std::vector<std::string>& args) {
    std::string error;
    const DemoOptions options = ParseArgs(args, &error);
    if (!error.empty()) {
        WriteOutput("aegis_demo: " + error + "\n\n" + UsageText(), true);
        return 2;
    }
    if (options.help) {
        WriteOutput(UsageText(), false);
        return 0;
    }
    if (!options.screenshotPath.empty()) {
        WriteOutput("aegis_demo: snapshot mode is not available in this build yet\n", true);
        return 2;
    }
    return RunInteractive(options);
}

} // namespace demo
