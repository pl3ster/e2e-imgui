#include "aegis/theme.hpp"

#include <algorithm>
#include <cmath>

#include "fonts_data.hpp"

namespace aegis {

namespace {

Fonts g_fonts;
float g_scale = 1.0f;

constexpr int kStyleVarCount = 8;
constexpr int kStyleColorCount = 12;

ImFont* AddEmbeddedFont(ImFontAtlas& atlas, const unsigned char* data, int dataSize, float pixels) {
    static const ImWchar ranges[] = {0x0020, 0x00FF, 0};
    ImFontConfig config;
    config.FontDataOwnedByAtlas = false;
    config.OversampleH = 3;
    config.OversampleV = 2;
    config.PixelSnapH = false;
    return atlas.AddFontFromMemoryTTF(const_cast<unsigned char*>(data), dataSize, pixels, &config, ranges);
}

} // namespace

bool Initialize(const InitOptions& options) {
    float scale = options.uiScale;
    if (!std::isfinite(scale)) {
        scale = 1.0f;
    }
    scale = std::clamp(scale, 1.0f, 2.0f);
    g_scale = scale;

    ImGuiIO& io = ImGui::GetIO();
    ImFontAtlas& atlas = *io.Fonts;
    ImFont* fallback = atlas.AddFontDefault();
    g_fonts = Fonts{fallback, fallback, fallback, fallback, fallback, fallback};

    ImFont* title = AddEmbeddedFont(atlas, fontdata::kSpaceGroteskSemiBold, fontdata::kSpaceGroteskSemiBoldSize,
                                    15.0f * scale);
    ImFont* body = AddEmbeddedFont(atlas, fontdata::kInstrumentSansMedium, fontdata::kInstrumentSansMediumSize,
                                   13.0f * scale);
    ImFont* bodySmall = AddEmbeddedFont(atlas, fontdata::kInstrumentSansRegular,
                                        fontdata::kInstrumentSansRegularSize, 12.0f * scale);
    ImFont* label = AddEmbeddedFont(atlas, fontdata::kInstrumentSansSemiBold,
                                    fontdata::kInstrumentSansSemiBoldSize, 13.0f * scale);
    ImFont* mono = AddEmbeddedFont(atlas, fontdata::kSpaceMonoRegular, fontdata::kSpaceMonoRegularSize,
                                   12.0f * scale);
    ImFont* monoStrong = AddEmbeddedFont(atlas, fontdata::kSpaceMonoBold, fontdata::kSpaceMonoBoldSize,
                                         12.0f * scale);

    if (title == nullptr || body == nullptr || bodySmall == nullptr || label == nullptr || mono == nullptr ||
        monoStrong == nullptr) {
        return false;
    }

    g_fonts = Fonts{title, body, bodySmall, label, mono, monoStrong};
    return true;
}

float UiScale() { return g_scale; }

const Fonts& GetFonts() { return g_fonts; }

void PushMenuStyle() {
    const float radius = 6.0f * g_scale;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, radius);
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, g_scale);

    ImGui::PushStyleColor(ImGuiCol_Text, color::kText);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled, color::kOutline);
    ImGui::PushStyleColor(ImGuiCol_Border, color::kOutlineVariant);
    ImGui::PushStyleColor(ImGuiCol_PopupBg, color::kSurfaceHigh);
    ImGui::PushStyleColor(ImGuiCol_Header, color::kSurfaceHighest);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, color::kSurfaceHighest);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, color::kSurfaceHigh);
    ImGui::PushStyleColor(ImGuiCol_Separator, color::kOutlineVariant);
    ImGui::PushStyleColor(ImGuiCol_CheckMark, color::kAccent);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, color::kSurfaceHigh);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, color::kSurfaceHighest);
    ImGui::PushStyleColor(ImGuiCol_FrameBgActive, color::kSurfaceHigh);
}

void PopMenuStyle() {
    ImGui::PopStyleColor(kStyleColorCount);
    ImGui::PopStyleVar(kStyleVarCount);
}

} // namespace aegis
