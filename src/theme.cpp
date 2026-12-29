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

// ImGui sizes fonts by ascent-to-descent height, while CSS font-size is the em size.
// These ratios are (hhea.ascent - hhea.descent) / unitsPerEm for the embedded faces.
constexpr float kSpaceGroteskRatio = 1.276f;
constexpr float kInstrumentSansRatio = 1.22f;
constexpr float kSpaceMonoRatio = 1.481f;

float RasterPx(float cssPx, float ratio, float scale) {
    return static_cast<float>(std::lround(static_cast<double>(cssPx) * ratio * scale));
}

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
                                    RasterPx(15.0f, kSpaceGroteskRatio, scale));
    ImFont* body = AddEmbeddedFont(atlas, fontdata::kInstrumentSansMedium, fontdata::kInstrumentSansMediumSize,
                                   RasterPx(13.0f, kInstrumentSansRatio, scale));
    ImFont* bodySmall = AddEmbeddedFont(atlas, fontdata::kInstrumentSansRegular,
                                        fontdata::kInstrumentSansRegularSize,
                                        RasterPx(12.0f, kInstrumentSansRatio, scale));
    ImFont* label = AddEmbeddedFont(atlas, fontdata::kInstrumentSansSemiBold,
                                    fontdata::kInstrumentSansSemiBoldSize,
                                    RasterPx(13.0f, kInstrumentSansRatio, scale));
    ImFont* mono = AddEmbeddedFont(atlas, fontdata::kSpaceMonoRegular, fontdata::kSpaceMonoRegularSize,
                                   RasterPx(12.0f, kSpaceMonoRatio, scale));
    ImFont* monoStrong = AddEmbeddedFont(atlas, fontdata::kSpaceMonoBold, fontdata::kSpaceMonoBoldSize,
                                         RasterPx(12.0f, kSpaceMonoRatio, scale));

    if (title == nullptr || body == nullptr || bodySmall == nullptr || label == nullptr || mono == nullptr ||
        monoStrong == nullptr) {
        return false;
    }

    g_fonts = Fonts{title, body, bodySmall, label, mono, monoStrong};
    return true;
}

float UiScale() { return g_scale; }

const Fonts& GetFonts() { return g_fonts; }

float TitleFontPx() { return g_fonts.title != nullptr ? g_fonts.title->FontSize : 13.0f; }
float BodyFontPx() { return g_fonts.body != nullptr ? g_fonts.body->FontSize : 13.0f; }
float BodySmallFontPx() { return g_fonts.bodySmall != nullptr ? g_fonts.bodySmall->FontSize : 13.0f; }
float LabelFontPx() { return g_fonts.label != nullptr ? g_fonts.label->FontSize : 13.0f; }
float MonoFontPx() { return g_fonts.mono != nullptr ? g_fonts.mono->FontSize : 13.0f; }
float MonoStrongFontPx() { return g_fonts.monoStrong != nullptr ? g_fonts.monoStrong->FontSize : 13.0f; }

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
