#include "aegis/layout.hpp"

#include <algorithm>
#include <cmath>

namespace aegis {

namespace {

constexpr float kMargin = 24.0f;
constexpr float kBottomBand = 96.0f;
constexpr float kSidebarBreakpoint = 768.0f;
constexpr float kGridBreakpoint = 478.0f;
constexpr float kWindowW = 672.0f;
constexpr float kSidebarW = 192.0f;
constexpr float kSidebarMaxH = 357.0f;
constexpr float kStackedRowMaxH = 533.0f;
constexpr float kStackedGridMaxH = 571.0f;
constexpr float kStackedRowRailH = 176.0f;
constexpr float kStackedGridRailH = 214.0f;
constexpr float kHeaderH = 57.0f;
constexpr float kFooterH = 31.0f;
constexpr float kTabH = 34.0f;
constexpr float kTabGap = 4.0f;
constexpr float kPanelPad = 24.0f;
constexpr float kRailPad = 16.0f;
constexpr float kBrandSize = 20.0f;
constexpr float kBrandInset = 8.0f;
constexpr float kBrandGap = 16.0f;
constexpr float kSelectH = 26.0f;
constexpr float kLabelH = 14.0f;
constexpr float kSmallGap = 4.0f;
constexpr float kTelemetryX = 24.0f;
constexpr float kTelemetryBottom = 24.0f;
constexpr float kTelemetryH = 34.0f;
constexpr float kKeycapH = 24.0f;
constexpr float kKeycapW = 39.0f;
constexpr float kKeycapGap = 8.0f;
constexpr float kCloseSize = 32.0f;
constexpr float kHeaderPadX = 24.0f;
constexpr float kTitleH = 20.0f;

float Clamp(float v, float lo, float hi) {
    if (hi < lo) {
        return lo;
    }
    return v < lo ? lo : (v > hi ? hi : v);
}

float Px(float logical, float scale) {
    return static_cast<float>(std::llround(static_cast<double>(logical) * static_cast<double>(scale)));
}

// Floors chrome heights so rounded header/footer sizes never steal the fraction of a
// pixel that panel content needs at fractional uiScale values.
float PxFloor(float logical, float scale) {
    return static_cast<float>(std::floor(static_cast<double>(logical) * static_cast<double>(scale) + 1e-6));
}

Rect MakeRect(float x, float y, float w, float h) {
    return Rect{x, y, std::max(0.0f, w), std::max(0.0f, h)};
}

void TileTabs(std::array<Rect, kTabCount>& tabs, int firstIndex, int count, float startX, float totalW, float gap,
              float y, float height) {
    const float available = std::max(0.0f, totalW - gap * static_cast<float>(count - 1));
    const int base = static_cast<int>(std::floor(available / static_cast<float>(count)));
    const int remainder = static_cast<int>(std::lround(available - static_cast<float>(base * count)));
    float x = startX;
    for (int i = 0; i < count; ++i) {
        const float width = static_cast<float>(base + (i < remainder ? 1 : 0));
        tabs[static_cast<std::size_t>(firstIndex + i)] = MakeRect(x, y, width, height);
        x += width + gap;
    }
}

void BuildHeader(Layout& out, float scale) {
    if (out.header.w <= 0.0f || out.header.h <= 0.0f) {
        return;
    }
    const float padX = Px(kHeaderPadX, scale);
    const float bottomBorder = std::max(1.0f, Px(1.0f, scale));
    const float contentH = std::max(0.0f, out.header.h - bottomBorder);

    const float close = std::min(Px(kCloseSize, scale), out.header.w);
    const float closeX = out.header.x + std::max(0.0f, out.header.w - padX - close);
    const float closeY = out.header.y + std::max(0.0f, (contentH - close) * 0.5f);
    out.closeButton = MakeRect(closeX, closeY, close, close);

    const float keycapH = std::min(Px(kKeycapH, scale), out.header.h);
    const float keycapW = Px(kKeycapW, scale);
    const float keycapGap = Px(kKeycapGap, scale);
    const float keycapX = std::max(out.header.x, out.closeButton.x - keycapGap - keycapW);
    const float keycapY = out.header.y + std::max(0.0f, (contentH - keycapH) * 0.5f);
    out.keycap = MakeRect(keycapX, keycapY, keycapW, keycapH);

    const float titleX = out.header.x + std::min(padX, out.header.w);
    const float titleH = std::min(Px(kTitleH, scale), out.header.h);
    const float titleY = out.header.y + std::max(0.0f, (contentH - titleH) * 0.5f);
    const float titleW = std::max(0.0f, out.keycap.x - keycapGap - titleX);
    out.headerTitle = MakeRect(titleX, titleY, titleW, titleH);
}

} // namespace

float TabContentHeight(Tab tab, float contentWidthLogical) {
    switch (tab) {
        case Tab::Aim:
            return 219.0f;
        case Tab::Visuals:
            return 134.0f;
        case Tab::Misc:
            return 104.0f;
        case Tab::Config:
            return contentWidthLogical >= 344.0f ? 34.0f : 76.0f;
        default:
            return 0.0f;
    }
}

Layout ComputeLayout(const MenuFrame& frame, float contentHeight, float uiScale) {
    Layout out;

    float scale = std::isfinite(uiScale) ? uiScale : 1.0f;
    scale = Clamp(scale, 1.0f, 2.0f);

    const float vpW = std::max(0.0f, frame.viewportSize.x);
    const float vpH = std::max(0.0f, frame.viewportSize.y);
    const float logicalW = vpW / scale;
    const float logicalH = vpH / scale;
    out.logicalWidth = logicalW;
    out.logicalHeight = logicalH;

    const float telemetryH = std::min(Px(kTelemetryH, scale), vpH);
    const float telemetryX = frame.viewportPos.x + std::min(Px(kTelemetryX, scale), vpW);
    const float telemetryY = frame.viewportPos.y +
                             Clamp(vpH - Px(kTelemetryBottom, scale) - telemetryH, 0.0f, std::max(0.0f, vpH - telemetryH));
    out.telemetry = MakeRect(telemetryX, telemetryY, 0.0f, telemetryH);
    out.hiddenHint = out.telemetry;

    out.contentHeight = std::isfinite(contentHeight) ? std::max(0.0f, contentHeight) * scale : 0.0f;

    LayoutMode mode = LayoutMode::StackedGrid;
    if (logicalW >= kSidebarBreakpoint) {
        mode = LayoutMode::Sidebar;
    } else if (logicalW >= kGridBreakpoint) {
        mode = LayoutMode::StackedRow;
    }
    out.mode = mode;

    const float safeW = logicalW - 2.0f * kMargin;
    const float safeH = logicalH - kMargin - kBottomBand;

    float winWLogical = 0.0f;
    float maxHLogical = kStackedGridMaxH;
    if (mode == LayoutMode::Sidebar) {
        winWLogical = kWindowW;
        maxHLogical = kSidebarMaxH;
    } else {
        winWLogical = std::min(kWindowW, std::max(0.0f, logicalW - 2.0f * kMargin));
        maxHLogical = mode == LayoutMode::StackedRow ? kStackedRowMaxH : kStackedGridMaxH;
    }

    float winHLogical = std::max(0.0f, std::min(maxHLogical, safeH));
    float winYLogical = 24.0f;
    if (safeH >= maxHLogical) {
        winYLogical = kMargin + (safeH - maxHLogical) * 0.5f;
    }
    float winXLogical = kMargin;
    if (mode == LayoutMode::Sidebar) {
        winXLogical = kMargin + (safeW - kWindowW) * 0.5f;
    } else if (winWLogical >= kWindowW - 0.001f) {
        winXLogical = kMargin + std::max(0.0f, safeW - winWLogical) * 0.5f;
    }
    winXLogical = Clamp(winXLogical, 0.0f, std::max(0.0f, logicalW - winWLogical));
    winYLogical = Clamp(winYLogical, 0.0f, std::max(0.0f, logicalH - winHLogical));

    float winW = std::min(vpW, std::max(0.0f, Px(winWLogical, scale)));
    float winH = std::min(vpH, std::max(0.0f, Px(winHLogical, scale)));
    float winX = Clamp(Px(winXLogical, scale), 0.0f, std::max(0.0f, vpW - winW));
    float winY = Clamp(Px(winYLogical, scale), 0.0f, std::max(0.0f, vpH - winH));

    if (!frame.centerInViewport) {
        const float requestedX = frame.windowPos.x - frame.viewportPos.x;
        const float requestedY = frame.windowPos.y - frame.viewportPos.y;
        winX = Clamp(std::round(requestedX), 0.0f, std::max(0.0f, vpW - winW));
        winY = Clamp(std::round(requestedY), 0.0f, std::max(0.0f, vpH - winH));
    }

    out.window = MakeRect(frame.viewportPos.x + winX, frame.viewportPos.y + winY, winW, winH);

    if (winW <= 0.0f || winH <= 0.0f) {
        out.maxScroll = 0.0f;
        return out;
    }

    const float border = std::max(1.0f, Px(1.0f, scale));
    const Rect inner = MakeRect(out.window.x + border, out.window.y + border, out.window.w - 2.0f * border,
                                out.window.h - 2.0f * border);

    const float headerH = std::min(inner.h, PxFloor(kHeaderH, scale));
    const float footerH = std::min(std::max(0.0f, inner.h - headerH), PxFloor(kFooterH, scale));

    if (mode == LayoutMode::Sidebar) {
        const float railW = std::min(inner.w, Px(kSidebarW, scale));
        out.rail = MakeRect(inner.x, inner.y, railW, inner.h);

        const float contentX = inner.x + railW;
        const float contentW = std::max(0.0f, inner.w - railW);
        out.header = MakeRect(contentX, inner.y, contentW, headerH);
        out.footer = MakeRect(contentX, inner.y + inner.h - footerH, contentW, footerH);
        const float panelTop = out.header.y + out.header.h;
        out.panelArea = MakeRect(contentX, panelTop, contentW, out.footer.y - panelTop);

        const float pad = Px(kRailPad, scale);
        const float railBorder = std::max(1.0f, Px(1.0f, scale));
        const float railContentX = out.rail.x + pad;
        const float railInnerW = std::max(0.0f, out.rail.w - railBorder - 2.0f * pad);

        const float brandSize = Px(kBrandSize, scale);
        out.brand = MakeRect(railContentX + Px(kBrandInset, scale), out.rail.y + pad, brandSize, brandSize);

        const float tabH = Px(kTabH, scale);
        const float tabGap = Px(kTabGap, scale);
        const float firstTabY = out.brand.y + out.brand.h + Px(kBrandGap, scale);
        for (int i = 0; i < kTabCount; ++i) {
            out.tabs[static_cast<std::size_t>(i)] =
                MakeRect(railContentX, firstTabY + static_cast<float>(i) * (tabH + tabGap), railInnerW, tabH);
        }

        const float selectH = std::min(Px(kSelectH, scale), out.rail.h);
        const float selectY = std::max(out.rail.y, out.rail.y + out.rail.h - pad - selectH);
        out.profileSelect = MakeRect(railContentX, selectY, railInnerW, selectH);
        const float labelH = Px(kLabelH, scale);
        const float labelY = std::max(out.rail.y, out.profileSelect.y - Px(kSmallGap, scale) - labelH);
        out.profileLabel = MakeRect(railContentX, labelY, railInnerW, labelH);
    } else {
        const float railHLogical = mode == LayoutMode::StackedRow ? kStackedRowRailH : kStackedGridRailH;
        const float railH = std::min(inner.h, Px(railHLogical, scale));
        out.rail = MakeRect(inner.x, inner.y, inner.w, railH);

        out.header = MakeRect(inner.x, inner.y + railH, inner.w, std::min(std::max(0.0f, inner.h - railH), headerH));
        out.footer = MakeRect(inner.x, inner.y + inner.h - footerH, inner.w, footerH);
        const float panelTop = out.header.y + out.header.h;
        out.panelArea = MakeRect(inner.x, panelTop, inner.w, out.footer.y - panelTop);

        const float pad = Px(kRailPad, scale);
        const float railBottomBorder = std::max(1.0f, Px(1.0f, scale));
        const float contentX = out.rail.x + pad;
        const float contentW = std::max(0.0f, out.rail.w - 2.0f * pad);

        const float brandSize = Px(kBrandSize, scale);
        out.brand = MakeRect(contentX + Px(kBrandInset, scale), out.rail.y + pad, brandSize, brandSize);

        const float tabH = Px(kTabH, scale);
        const float tabGap = Px(kTabGap, scale);
        const float tabsY = out.brand.y + out.brand.h + Px(kBrandGap, scale);
        if (mode == LayoutMode::StackedRow) {
            TileTabs(out.tabs, 0, 4, contentX, contentW, tabGap, tabsY, tabH);
        } else {
            TileTabs(out.tabs, 0, 2, contentX, contentW, tabGap, tabsY, tabH);
            TileTabs(out.tabs, 2, 2, contentX, contentW, tabGap, tabsY + tabH + tabGap, tabH);
        }

        const float selectH = std::min(Px(kSelectH, scale), out.rail.h);
        const float selectY =
            std::max(out.rail.y, out.rail.y + out.rail.h - std::min(railBottomBorder, out.rail.h) - pad - selectH);
        out.profileSelect = MakeRect(contentX, selectY, contentW, selectH);
        const float labelH = Px(kLabelH, scale);
        const float labelY = std::max(out.rail.y, out.profileSelect.y - tabGap - labelH);
        out.profileLabel = MakeRect(contentX, labelY, contentW, labelH);
    }

    BuildHeader(out, scale);

    const float panelPad = Px(kPanelPad, scale);
    const float vpInsetX = std::min(panelPad, out.panelArea.w * 0.5f);
    const float vpInsetY = std::min(panelPad, out.panelArea.h * 0.5f);
    out.contentViewport = MakeRect(out.panelArea.x + vpInsetX, out.panelArea.y + vpInsetY,
                                   out.panelArea.w - 2.0f * panelPad, out.panelArea.h - 2.0f * panelPad);
    out.maxScroll = std::max(0.0f, out.contentHeight - out.contentViewport.h);

    return out;
}

} // namespace aegis
