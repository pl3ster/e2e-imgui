#include "snapshot.hpp"

#include "backdrop.hpp"
#include "win32_window.hpp"

#include <aegis/menu.hpp>
#include <aegis/theme.hpp>

#include <imgui.h>
#include <imgui_impl_dx11.h>

#include <d3d11.h>
#include <dxgi.h>
#include <gdiplus.h>
#include <wrl/client.h>

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iterator>
#include <string>
#include <vector>

namespace demo {

namespace {

using Microsoft::WRL::ComPtr;

void WriteError(const std::string& text) {
    const HANDLE handle = GetStdHandle(STD_ERROR_HANDLE);
    const DWORD type = (handle != nullptr && handle != INVALID_HANDLE_VALUE) ? GetFileType(handle) : FILE_TYPE_UNKNOWN;
    if (type == FILE_TYPE_PIPE || type == FILE_TYPE_DISK) {
        DWORD written = 0;
        WriteFile(handle, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    } else {
        AttachConsole(ATTACH_PARENT_PROCESS);
        FILE* stream = nullptr;
        if (freopen_s(&stream, "CONOUT$", "w", stderr) == 0 && stream != nullptr) {
            std::fwrite(text.data(), 1, text.size(), stderr);
            std::fflush(stderr);
        }
    }
    OutputDebugStringA(text.c_str());
}

bool CreateSnapshotDevice(ComPtr<ID3D11Device>* device, ComPtr<ID3D11DeviceContext>* context) {
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    const UINT levelCount = static_cast<UINT>(std::size(levels));
    for (const bool warp : {false, true}) {
        const HRESULT hr = D3D11CreateDevice(nullptr, warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr,
                                             0, levels, levelCount, D3D11_SDK_VERSION, device->ReleaseAndGetAddressOf(),
                                             nullptr, context->ReleaseAndGetAddressOf());
        if (SUCCEEDED(hr) && *device != nullptr && *context != nullptr) {
            return true;
        }
        device->Reset();
        context->Reset();
    }
    return false;
}

bool FindPngEncoder(CLSID* encoderClsid) {
    UINT encoderCount = 0;
    UINT encoderBytes = 0;
    if (Gdiplus::GetImageEncodersSize(&encoderCount, &encoderBytes) != Gdiplus::Ok || encoderBytes == 0) {
        return false;
    }
    std::vector<BYTE> buffer(encoderBytes);
    auto* encoders = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
    if (Gdiplus::GetImageEncoders(encoderCount, encoderBytes, encoders) != Gdiplus::Ok) {
        return false;
    }
    for (UINT i = 0; i < encoderCount; ++i) {
        if (encoders[i].MimeType != nullptr && std::wcscmp(encoders[i].MimeType, L"image/png") == 0) {
            *encoderClsid = encoders[i].Clsid;
            return true;
        }
    }
    return false;
}

bool EncodePng(const std::filesystem::path& path, const BYTE* pixels, UINT width, UINT height, UINT sourceRowPitch,
               std::string* error) {
    if (pixels == nullptr || width == 0 || height == 0) {
        *error = "No pixels to encode";
        return false;
    }
    const std::filesystem::path parent = path.parent_path();
    if (!parent.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            *error = "Could not create screenshot directory: " + ec.message();
            return false;
        }
    }

    Gdiplus::GdiplusStartupInput startupInput;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startupInput, nullptr) != Gdiplus::Ok) {
        *error = "GDI+ startup failed";
        return false;
    }

    bool ok = false;
    CLSID pngEncoder{};
    if (!FindPngEncoder(&pngEncoder)) {
        *error = "PNG encoder not found";
    } else {
        Gdiplus::Bitmap bitmap(static_cast<INT>(width), static_cast<INT>(height), static_cast<INT>(sourceRowPitch),
                               PixelFormat32bppARGB, const_cast<BYTE*>(pixels));
        if (bitmap.GetLastStatus() != Gdiplus::Ok) {
            *error = "Could not wrap snapshot pixels for PNG encoding";
        } else if (bitmap.Save(path.c_str(), &pngEncoder, nullptr) != Gdiplus::Ok) {
            *error = "GDI+ PNG save failed";
        } else {
            ok = true;
        }
    }
    Gdiplus::GdiplusShutdown(token);
    return ok;
}

} // namespace

int RunSnapshot(const DemoOptions& options) {
    SetDpiAwareness();
    const float scale = options.uiScale.value_or(1.0f);
    std::string error;
    if (!ValidateOptions(options, scale, &error)) {
        WriteError("aegis_demo: " + error + "\n");
        return 2;
    }
    if (options.width <= 0 || options.height <= 0) {
        WriteError("aegis_demo: invalid snapshot size\n");
        return 2;
    }

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    if (!CreateSnapshotDevice(&device, &context)) {
        WriteError("aegis_demo: failed to create a D3D11 device for snapshots\n");
        return 1;
    }

    const UINT width = static_cast<UINT>(options.width);
    const UINT height = static_cast<UINT>(options.height);

    D3D11_TEXTURE2D_DESC targetDesc{};
    targetDesc.Width = width;
    targetDesc.Height = height;
    targetDesc.MipLevels = 1;
    targetDesc.ArraySize = 1;
    targetDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    targetDesc.SampleDesc.Count = 1;
    targetDesc.Usage = D3D11_USAGE_DEFAULT;
    targetDesc.BindFlags = D3D11_BIND_RENDER_TARGET;

    ComPtr<ID3D11Texture2D> targetTexture;
    if (FAILED(device->CreateTexture2D(&targetDesc, nullptr, &targetTexture))) {
        WriteError("aegis_demo: failed to create the offscreen render target\n");
        return 1;
    }
    ComPtr<ID3D11RenderTargetView> renderTargetView;
    if (FAILED(device->CreateRenderTargetView(targetTexture.Get(), nullptr, &renderTargetView))) {
        WriteError("aegis_demo: failed to create the offscreen render target view\n");
        return 1;
    }

    D3D11_TEXTURE2D_DESC stagingDesc = targetDesc;
    stagingDesc.Usage = D3D11_USAGE_STAGING;
    stagingDesc.BindFlags = 0;
    stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ComPtr<ID3D11Texture2D> stagingTexture;
    if (FAILED(device->CreateTexture2D(&stagingDesc, nullptr, &stagingTexture))) {
        WriteError("aegis_demo: failed to create the snapshot staging texture\n");
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
    io.DeltaTime = 1.0f / 60.0f;
    if (!ImGui_ImplDX11_Init(device.Get(), context.Get())) {
        ImGui::DestroyContext();
        WriteError("aegis_demo: failed to initialize the ImGui DX11 backend\n");
        return 1;
    }
    aegis::Initialize({scale});

    aegis::MenuState state;
    state.tab = options.tab;

    LARGE_INTEGER frequency{};
    LARGE_INTEGER previous{};
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&previous);

    constexpr int kFrameCount = 12;
    double elapsed = 0.0;
    int measuredFrames = 0;

    for (int frameIndex = 0; frameIndex < kFrameCount; ++frameIndex) {
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        double dt = static_cast<double>(now.QuadPart - previous.QuadPart) / static_cast<double>(frequency.QuadPart);
        previous = now;
        dt = std::clamp(dt, 1e-4, 0.25);
        elapsed += dt;
        measuredFrames += 1;
        const double fps = static_cast<double>(measuredFrames) / elapsed;
        const double frameMs = elapsed * 1000.0 / static_cast<double>(measuredFrames);

        ImGui_ImplDX11_NewFrame();
        io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
        io.DeltaTime = 0.1f; // Settle 100 ms-class state animations for a deterministic still frame.
        ImGui::NewFrame();

        DrawPreviewBackdrop(ImGui::GetBackgroundDrawList(), static_cast<float>(width), static_cast<float>(height), scale);

        aegis::MenuFrame frame;
        frame.viewportPos = ImVec2(0.0f, 0.0f);
        frame.viewportSize = ImVec2(static_cast<float>(width), static_cast<float>(height));
        frame.centerInViewport = true;
        frame.metrics = aegis::HostMetrics{static_cast<float>(fps), static_cast<float>(frameMs)};
        aegis::RenderMenu(state, frame);
        ImGui::Render();

        if (frameIndex == kFrameCount - 1) {
            const float clearColor[4] = {0x0F / 255.0f, 0x14 / 255.0f, 0x18 / 255.0f, 1.0f};
            context->ClearRenderTargetView(renderTargetView.Get(), clearColor);
            ID3D11RenderTargetView* target = renderTargetView.Get();
            context->OMSetRenderTargets(1, &target, nullptr);
            D3D11_VIEWPORT viewport{};
            viewport.Width = static_cast<float>(width);
            viewport.Height = static_cast<float>(height);
            viewport.MaxDepth = 1.0f;
            context->RSSetViewports(1, &viewport);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            context->CopyResource(stagingTexture.Get(), targetTexture.Get());

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(stagingTexture.Get(), 0, D3D11_MAP_READ, 0, &mapped))) {
                WriteError("aegis_demo: failed to map the snapshot staging texture\n");
                ImGui_ImplDX11_Shutdown();
                ImGui::DestroyContext();
                return 1;
            }
            const bool encoded = EncodePng(options.screenshotPath, static_cast<const BYTE*>(mapped.pData), width, height,
                                           mapped.RowPitch, &error);
            context->Unmap(stagingTexture.Get(), 0);
            if (!encoded) {
                WriteError("aegis_demo: " + error + "\n");
                ImGui_ImplDX11_Shutdown();
                ImGui::DestroyContext();
                return 1;
            }
        } else {
            Sleep(2);
        }
    }

    ImGui_ImplDX11_Shutdown();
    ImGui::DestroyContext();
    return 0;
}

} // namespace demo
