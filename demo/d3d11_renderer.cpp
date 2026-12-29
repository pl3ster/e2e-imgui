#include "d3d11_renderer.hpp"

#include <imgui_impl_dx11.h>

#include <algorithm>
#include <iterator>
#include <utility>

namespace demo {

bool D3D11Renderer::createRenderTarget() {
    renderTarget_.Reset();
    if (swapChain_ == nullptr) {
        return false;
    }
    Microsoft::WRL::ComPtr<ID3D11Texture2D> backBuffer;
    if (FAILED(swapChain_->GetBuffer(0, IID_PPV_ARGS(&backBuffer)))) {
        return false;
    }
    return SUCCEEDED(device_->CreateRenderTargetView(backBuffer.Get(), nullptr, &renderTarget_));
}

bool D3D11Renderer::initialize(HWND hwnd, int width, int height) {
    shutdown();
    width_ = std::max(1, width);
    height_ = std::max(1, height);

    DXGI_SWAP_CHAIN_DESC swapDesc{};
    swapDesc.BufferCount = 2;
    swapDesc.BufferDesc.Width = static_cast<UINT>(width_);
    swapDesc.BufferDesc.Height = static_cast<UINT>(height_);
    swapDesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    swapDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapDesc.OutputWindow = hwnd;
    swapDesc.SampleDesc.Count = 1;
    swapDesc.Windowed = TRUE;
    swapDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
    UINT flags = 0;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels,
                                               static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &swapDesc,
                                               &swapChain_, &device_, nullptr, &context_);
    warp_ = false;
    if (FAILED(hr)) {
        swapChain_.Reset();
        device_.Reset();
        context_.Reset();
        hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels,
                                           static_cast<UINT>(std::size(levels)), D3D11_SDK_VERSION, &swapDesc,
                                           &swapChain_, &device_, nullptr, &context_);
        warp_ = true;
    }
    if (FAILED(hr) || swapChain_ == nullptr || device_ == nullptr || context_ == nullptr) {
        shutdown();
        return false;
    }
    if (!createRenderTarget()) {
        shutdown();
        return false;
    }
    return true;
}

void D3D11Renderer::shutdown() {
    if (context_ != nullptr) {
        context_->ClearState();
    }
    renderTarget_.Reset();
    swapChain_.Reset();
    context_.Reset();
    device_.Reset();
    width_ = 0;
    height_ = 0;
}

bool D3D11Renderer::resize(int width, int height) {
    if (width <= 0 || height <= 0 || swapChain_ == nullptr || context_ == nullptr) {
        return false;
    }
    if (width == width_ && height == height_) {
        return true;
    }
    context_->OMSetRenderTargets(0, nullptr, nullptr);
    renderTarget_.Reset();
    if (FAILED(swapChain_->ResizeBuffers(0, static_cast<UINT>(width), static_cast<UINT>(height), DXGI_FORMAT_UNKNOWN, 0))) {
        return false;
    }
    width_ = width;
    height_ = height;
    return createRenderTarget();
}

bool D3D11Renderer::beginFrame(float r, float g, float b, float a) {
    if (context_ == nullptr || renderTarget_ == nullptr) {
        return false;
    }
    const float clearColor[4] = {r, g, b, a};
    context_->ClearRenderTargetView(renderTarget_.Get(), clearColor);
    ID3D11RenderTargetView* target = renderTarget_.Get();
    context_->OMSetRenderTargets(1, &target, nullptr);
    D3D11_VIEWPORT viewport{};
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = static_cast<float>(width_);
    viewport.Height = static_cast<float>(height_);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;
    context_->RSSetViewports(1, &viewport);
    return true;
}

void D3D11Renderer::render(ImDrawData* drawData) {
    if (drawData != nullptr) {
        ImGui_ImplDX11_RenderDrawData(drawData);
    }
}

void D3D11Renderer::present() {
    if (swapChain_ != nullptr) {
        swapChain_->Present(1, 0);
    }
}

} // namespace demo
