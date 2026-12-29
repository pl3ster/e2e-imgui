#pragma once

#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>

struct ImDrawData;

namespace demo {

class D3D11Renderer {
public:
    bool initialize(HWND hwnd, int width, int height);
    void shutdown();
    bool resize(int width, int height);
    bool beginFrame(float r, float g, float b, float a);
    void render(ImDrawData* drawData);
    void present();

    ID3D11Device* device() const { return device_.Get(); }
    ID3D11DeviceContext* context() const { return context_.Get(); }
    int width() const { return width_; }
    int height() const { return height_; }
    bool usingWarp() const { return warp_; }

private:
    bool createRenderTarget();

    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain_;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTarget_;
    int width_ = 0;
    int height_ = 0;
    bool warp_ = false;
};

} // namespace demo
