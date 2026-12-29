#pragma once

#include <imgui.h>

#include "aegis/theme.hpp"

#include <cstdint>

// Headless ImGui harness for widget and menu tests. It opens a full-viewport
// background window for each frame, invokes the callback inside it, renders,
// and clears wheel state. Tests must call aegis::Initialize indirectly through
// this constructor before any widget call.
class UiHarness {
public:
    UiHarness(float uiScale = 1.0f, int width = 1280, int height = 1024) : width_(width), height_(height) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        aegis::Initialize({uiScale});
        unsigned char* pixels = nullptr;
        int atlasWidth = 0;
        int atlasHeight = 0;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &atlasWidth, &atlasHeight);
        io.Fonts->SetTexID(static_cast<ImTextureID>(static_cast<intptr_t>(1)));
    }

    ~UiHarness() {
        if (ImGui::GetCurrentContext() != nullptr) {
            ImGui::DestroyContext();
        }
    }

    UiHarness(const UiHarness&) = delete;
    UiHarness& operator=(const UiHarness&) = delete;

    ImGuiIO& io() { return ImGui::GetIO(); }

    template <class Fn>
    void frame(Fn&& draw, float dt = 1.0f / 60.0f) {
        ImGuiIO& io = ImGui::GetIO();
        io.DeltaTime = dt;
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::Begin("aegis_test_harness", nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus |
                         ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        draw(ImGui::GetWindowDrawList());
        ImGui::End();
        ImGui::PopStyleVar(2);
        ImGui::Render();
        io.MouseWheel = 0.0f;
        io.MouseWheelH = 0.0f;
    }

    void mouseTo(ImVec2 point) { io().AddMousePosEvent(point.x, point.y); }
    void mouseButton(bool down) { io().AddMouseButtonEvent(0, down); }
    void mouseWheel(float wheel) { io().AddMouseWheelEvent(0.0f, wheel); }
    void key(ImGuiKey key, bool down) { io().AddKeyEvent(key, down); }

private:
    int width_ = 1280;
    int height_ = 1024;
};
