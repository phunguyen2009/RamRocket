// SPDX-License-Identifier: GPL-2.0-only
// Copyright (c) 2026 Nguyen Hoang Phu

#include "renderer.hpp"

#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ramrocket {

namespace {

int S(float v, float scale) {
    return static_cast<int>(std::lround(v * scale));
}

float ComputeAlphaScale(int opacityPct) {
    return std::clamp(static_cast<float>(opacityPct) / 100.0f, 0.40f, 1.0f);
}

Gdiplus::Color ToGpColor(ColorArgb c, float alphaScale = 1.0f) {
    const int scaledA = std::clamp(static_cast<int>(std::lround(static_cast<float>(c.a) * alphaScale)), 0, 255);
    return Gdiplus::Color(static_cast<BYTE>(scaledA), c.r, c.g, c.b);
}

Gdiplus::Color WithAlpha(ColorArgb c, BYTE alpha, float alphaScale = 1.0f) {
    const int scaledA = std::clamp(static_cast<int>(std::lround(static_cast<float>(alpha) * alphaScale)), 0, 255);
    return Gdiplus::Color(static_cast<BYTE>(scaledA), c.r, c.g, c.b);
}

std::wstring ResolveFontName(const std::wstring& requested) {
    if (!requested.empty()) {
        Gdiplus::FontFamily ff(requested.c_str());
        if (ff.GetLastStatus() == Gdiplus::Ok && ff.IsAvailable()) {
            return requested;
        }
        if (requested.find(L"Mono") != std::wstring::npos || requested.find(L"Code") != std::wstring::npos) {
            Gdiplus::FontFamily mono(L"Consolas");
            if (mono.GetLastStatus() == Gdiplus::Ok && mono.IsAvailable()) {
                return L"Consolas";
            }
        }
    }
    return L"Segoe UI";
}

HFONT CreateClearTypeFont(const std::wstring& face, int pixelHeight, int weight) {
    return CreateFontW(
        -pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face.c_str());
}

void AddRoundedRectPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r) {
    const float maxR = (std::min)(w, h) * 0.5f;
    r = (std::min)(r, maxR);
    if (r <= 0.5f) {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }
    const float d = r * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

ColorArgb MetricLevelColor(int pct, const Theme& t, bool isRam) {
    const int warn = isRam ? 75 : 70;
    const int crit = isRam ? 88 : 90;
    if (pct >= crit) return t.critColor;
    if (pct >= warn) return t.warnColor;
    return t.okColor;
}

ColorArgb ValueTextColor(int pct, const Theme& t, bool isRam) {
    const int warn = isRam ? 75 : 70;
    const int crit = isRam ? 88 : 90;
    if (pct >= crit) return t.critColor;
    if (pct >= warn) return t.warnColor;
    return t.textColor;
}

const std::array<std::uint8_t, 256>& BrightTextGammaLut() {
    static const std::array<std::uint8_t, 256> lut = [] {
        std::array<std::uint8_t, 256> t{};
        t[0] = 0;
        t[255] = 255;
        for (int i = 1; i < 255; ++i) {
            const float norm = static_cast<float>(i) / 255.0f;
            t[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
                std::clamp(static_cast<int>(std::lround(std::pow(norm, 0.88f) * 255.0f)), 0, 255));
        }
        return t;
    }();
    return lut;
}

std::uint32_t CompositeClearTypeMaskPixelFast(
    std::uint32_t dstPremul, std::uint32_t maskRgb,
    ColorArgb fg, int fgA, bool brightBoost) {
    const int mr = static_cast<int>((maskRgb >> 16) & 0xFFu);
    const int mg = static_cast<int>((maskRgb >> 8) & 0xFFu);
    const int mb = static_cast<int>(maskRgb & 0xFFu);
    int cov = (mr * 77 + mg * 150 + mb * 29 + 128) >> 8;
    if (cov <= 0) return dstPremul;

    if (brightBoost) {
        cov = static_cast<int>(BrightTextGammaLut()[static_cast<std::size_t>(std::clamp(cov, 0, 255))]);
    }

    const int sa = (cov * fgA + 127) / 255;
    if (sa <= 0) return dstPremul;

    const int sr = (static_cast<int>(fg.r) * sa + 127) / 255;
    const int sg = (static_cast<int>(fg.g) * sa + 127) / 255;
    const int sb = (static_cast<int>(fg.b) * sa + 127) / 255;

    const int da = static_cast<int>((dstPremul >> 24) & 0xFFu);
    const int dr = static_cast<int>((dstPremul >> 16) & 0xFFu);
    const int dg = static_cast<int>((dstPremul >> 8) & 0xFFu);
    const int db = static_cast<int>(dstPremul & 0xFFu);
    const int invSa = 255 - sa;

    const int oa = std::clamp(sa + (da * invSa + 127) / 255, 0, 255);
    const int or_ = std::clamp(sr + (dr * invSa + 127) / 255, 0, oa);
    const int og = std::clamp(sg + (dg * invSa + 127) / 255, 0, oa);
    const int ob = std::clamp(sb + (db * invSa + 127) / 255, 0, oa);
    return (static_cast<std::uint32_t>(oa) << 24) |
           (static_cast<std::uint32_t>(or_) << 16) |
           (static_cast<std::uint32_t>(og) << 8) |
           static_cast<std::uint32_t>(ob);
}

struct ClearTypeTarget {
    HDC maskDc = nullptr;
    std::uint32_t* maskBits = nullptr;
    int maskW = 0;
    int maskH = 0;
    std::uint32_t* pixels = nullptr;
    int bufW = 0;
    int bufH = 0;
    float alphaScale = 1.0f;

    void Draw(HFONT hFont, ColorArgb color, const wchar_t* text, const RectI& rect, UINT alignFlags) const {
        if (!maskDc || !maskBits || !pixels || !hFont || !text || text[0] == L'\0') return;
        if (rect.w <= 0 || rect.h <= 0) return;

        // Hoist per-string alpha & brightness checks outside the pixel loop.
        const float clampedScale = std::clamp(alphaScale, 0.0f, 1.0f);
        const int fgA = std::clamp(static_cast<int>(std::lround(static_cast<float>(color.a) * clampedScale)), 0, 255);
        if (fgA <= 0) return;
        const int fgLuma = (static_cast<int>(color.r) * 77 + static_cast<int>(color.g) * 150 +
                            static_cast<int>(color.b) * 29 + 128) >> 8;
        const bool brightBoost = (fgLuma >= 140);

        // Vertical pad preserves DT_VCENTER while preventing ascender/descender clipping at small scales.
        constexpr int kVPad = 3;
        const int mw = (std::min)(rect.w, maskW);
        const int mh = (std::min)(rect.h + kVPad * 2, maskH);
        if (mw <= 0 || mh <= 0) return;

        for (int y = 0; y < mh; ++y) {
            std::memset(&maskBits[static_cast<std::size_t>(y) * static_cast<std::size_t>(maskW)],
                        0, static_cast<std::size_t>(mw) * 4);
        }

        RECT rc{0, 0, mw, mh};
        HFONT oldFont = static_cast<HFONT>(SelectObject(maskDc, hFont));
        SetBkMode(maskDc, TRANSPARENT);
        SetTextColor(maskDc, RGB(255, 255, 255));
        DrawTextW(maskDc, text, -1, &rc, alignFlags | DT_NOPREFIX | DT_SINGLELINE);
        SelectObject(maskDc, oldFont);
        GdiFlush();

        const int dstBaseX = rect.x;
        const int dstBaseY = rect.y - kVPad;
        const int xStart = (std::max)(0, -dstBaseX);
        const int yStart = (std::max)(0, -dstBaseY);
        const int xEnd = (std::min)(mw, bufW - dstBaseX);
        const int yEnd = (std::min)(mh, bufH - dstBaseY);
        if (xStart >= xEnd || yStart >= yEnd) return;

        for (int y = yStart; y < yEnd; ++y) {
            const std::uint32_t* mRow = &maskBits[static_cast<std::size_t>(y) * static_cast<std::size_t>(maskW)];
            std::uint32_t* dRow = &pixels[static_cast<std::size_t>(dstBaseY + y) * static_cast<std::size_t>(bufW)];
            for (int x = xStart; x < xEnd; ++x) {
                const std::uint32_t mp = mRow[x];
                if ((mp & 0x00FFFFFFu) != 0u) {
                    const std::size_t dx = static_cast<std::size_t>(dstBaseX + x);
                    dRow[dx] = CompositeClearTypeMaskPixelFast(dRow[dx], mp, color, fgA, brightBoost);
                }
            }
        }
    }
};

void DrawCleanGlyph(Gdiplus::Graphics& g, const RectI& r, const Theme& theme,
                    bool hovered, bool cleaning, int animFrame, float scale, float alphaScale) {
    const float cx = static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f;
    const float cy = static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5f;
    const float dim = static_cast<float>((std::min)(r.w, r.h));
    const float u = dim / 34.0f;

    const ColorArgb baseCol = (hovered || cleaning) ? theme.accentHover : theme.accent;
    const Gdiplus::Color col = ToGpColor(baseCol, alphaScale);
    Gdiplus::SolidBrush brush(col);
    Gdiplus::Pen pen(col, (std::max)(1.5f, 1.8f * scale));
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);

    const float angleDeg = cleaning ? static_cast<float>((animFrame * 18) % 360) : 0.0f;
    const float pulse = cleaning ? (1.0f + 0.08f * std::sin(static_cast<float>(animFrame) * 0.7f)) : 1.0f;

    Gdiplus::GraphicsState saved = g.Save();
    g.TranslateTransform(cx, cy);
    if (cleaning && (theme.cleanIcon == CleanIconStyle::Spark || theme.cleanIcon == CleanIconStyle::Sweep)) {
        g.RotateTransform(angleDeg);
    }
    if (cleaning) {
        g.ScaleTransform(pulse, pulse);
    }

    switch (theme.cleanIcon) {
        case CleanIconStyle::Spark: {
            const float outer = 9.2f * u;
            const float inner = 2.6f * u;
            Gdiplus::GraphicsPath star;
            star.AddBezier(0.0f, -outer, inner * 0.5f, -inner, inner, -inner * 0.5f, outer, 0.0f);
            star.AddBezier(outer, 0.0f, inner, inner * 0.5f, inner * 0.5f, inner, 0.0f, outer);
            star.AddBezier(0.0f, outer, -inner * 0.5f, inner, -inner, inner * 0.5f, -outer, 0.0f);
            star.AddBezier(-outer, 0.0f, -inner, -inner * 0.5f, -inner * 0.5f, -inner, 0.0f, -outer);
            star.CloseFigure();
            g.FillPath(&brush, &star);

            const float dotR = 1.6f * u;
            Gdiplus::SolidBrush dotBrush(WithAlpha(baseCol, 230, alphaScale));
            g.FillEllipse(&dotBrush, 5.4f * u - dotR, -6.2f * u - dotR, dotR * 2.0f, dotR * 2.0f);
            break;
        }
        case CleanIconStyle::Bolt: {
            Gdiplus::PointF pts[] = {
                { 1.4f * u, -9.4f * u},
                {-6.0f * u,  1.0f * u},
                {-0.4f * u,  1.0f * u},
                {-2.0f * u,  9.4f * u},
                { 6.2f * u, -1.2f * u},
                { 0.5f * u, -1.2f * u}
            };
            g.FillPolygon(&brush, pts, 6);
            break;
        }
        case CleanIconStyle::Sweep: {
            const float rad = 7.4f * u;
            g.DrawArc(&pen, -rad, -rad, rad * 2.0f, rad * 2.0f, -150.0f, 125.0f);
            g.DrawArc(&pen, -rad, -rad, rad * 2.0f, rad * 2.0f, 30.0f, 125.0f);
            Gdiplus::SolidBrush tipBrush(col);
            const float tipR = 1.8f * u;
            g.FillEllipse(&tipBrush, rad * 0.85f - tipR, -rad * 0.42f - tipR, tipR * 2.0f, tipR * 2.0f);
            g.FillEllipse(&tipBrush, -rad * 0.85f - tipR, rad * 0.42f - tipR, tipR * 2.0f, tipR * 2.0f);
            break;
        }
        case CleanIconStyle::Ring: {
            const float rad = 7.6f * u;
            Gdiplus::Pen trackPen(WithAlpha(baseCol, 95, alphaScale), (std::max)(1.6f, 2.0f * scale));
            g.DrawEllipse(&trackPen, -rad, -rad, rad * 2.0f, rad * 2.0f);
            g.DrawArc(&pen, -rad, -rad, rad * 2.0f, rad * 2.0f, -90.0f + angleDeg, 240.0f);
            const float coreR = 2.6f * u;
            g.FillEllipse(&brush, -coreR, -coreR, coreR * 2.0f, coreR * 2.0f);
            break;
        }
        case CleanIconStyle::Pulse: {
            Gdiplus::Pen pulsePen(col, (std::max)(1.5f, 1.8f * scale));
            pulsePen.SetStartCap(Gdiplus::LineCapRound);
            pulsePen.SetEndCap(Gdiplus::LineCapRound);
            pulsePen.SetLineJoin(Gdiplus::LineJoinRound);
            Gdiplus::PointF pts[] = {
                {-9.0f * u,  0.5f * u},
                {-4.8f * u,  0.5f * u},
                {-2.6f * u, -6.4f * u},
                { 1.2f * u,  6.2f * u},
                { 4.0f * u, -1.6f * u},
                { 6.0f * u,  0.5f * u},
                { 9.0f * u,  0.5f * u}
            };
            g.DrawLines(&pulsePen, pts, 7);
            break;
        }
        case CleanIconStyle::Hex: {
            const float r = 8.4f * u;
            const float dx = r * 0.866f;
            const float dy = r * 0.5f;
            Gdiplus::PointF pts[] = {
                { 0.0f, -r},
                {   dx, -dy},
                {   dx,  dy},
                { 0.0f,  r},
                {  -dx,  dy},
                {  -dx, -dy}
            };
            Gdiplus::Pen hexPen(col, (std::max)(1.5f, 1.8f * scale));
            hexPen.SetLineJoin(Gdiplus::LineJoinRound);
            g.DrawPolygon(&hexPen, pts, 6);
            const float coreR = 2.5f * u;
            g.FillEllipse(&brush, -coreR, -coreR, coreR * 2.0f, coreR * 2.0f);
            break;
        }
    }

    g.Restore(saved);
}

void DrawMiniSparkline(Gdiplus::Graphics& g, float x, float y, float w, float h,
                       const std::array<std::uint8_t, RenderState::kHistoryLen>& hist,
                       std::size_t count, int currentPct, ColorArgb strokeCol, ColorArgb trackCol,
                       float scale, float alphaScale) {
    Gdiplus::Pen basePen(ToGpColor(trackCol, alphaScale), 1.0f);
    g.DrawLine(&basePen, x, y + h, x + w, y + h);

    const std::size_t n = (count >= 2) ? (std::min)(count, RenderState::kHistoryLen) : 2;
    Gdiplus::PointF pts[RenderState::kHistoryLen];
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n - 1);
        const int val = (count >= 2) ? static_cast<int>(hist[i]) : currentPct;
        const float norm = static_cast<float>(std::clamp(val, 0, 100)) / 100.0f;
        pts[i].X = x + t * w;
        pts[i].Y = y + h - (std::max)(0.08f, norm) * (h - 1.0f);
    }

    Gdiplus::GraphicsPath areaPath;
    areaPath.AddLine(pts[0].X, y + h, pts[0].X, pts[0].Y);
    areaPath.AddLines(pts, static_cast<INT>(n));
    areaPath.AddLine(pts[n - 1].X, pts[n - 1].Y, pts[n - 1].X, y + h);
    areaPath.CloseFigure();
    Gdiplus::LinearGradientBrush areaBrush(
        Gdiplus::PointF(x, y), Gdiplus::PointF(x, y + h),
        WithAlpha(strokeCol, 84, alphaScale), WithAlpha(strokeCol, 8, alphaScale));
    g.FillPath(&areaBrush, &areaPath);

    Gdiplus::Pen linePen(ToGpColor(strokeCol, alphaScale), (std::max)(1.2f, 1.35f * scale));
    linePen.SetStartCap(Gdiplus::LineCapRound);
    linePen.SetEndCap(Gdiplus::LineCapRound);
    linePen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawLines(&linePen, pts, static_cast<INT>(n));
}

void DrawMicroProgressBar(Gdiplus::Graphics& g, float x, float y, float w, float h,
                          int pct, ColorArgb fillCol, ColorArgb trackCol, float alphaScale) {
    Gdiplus::GraphicsPath trackPath;
    AddRoundedRectPath(trackPath, x, y, w, h, h * 0.5f);
    Gdiplus::SolidBrush trackBrush(ToGpColor(trackCol, alphaScale));
    g.FillPath(&trackBrush, &trackPath);

    const float clamped = static_cast<float>(std::clamp(pct, 0, 100)) / 100.0f;
    const float fillW = (std::max)(h, w * clamped);
    if (pct > 0) {
        Gdiplus::GraphicsPath fillPath;
        AddRoundedRectPath(fillPath, x, y, (std::min)(w, fillW), h, h * 0.5f);
        Gdiplus::SolidBrush fillBrush(ToGpColor(fillCol, alphaScale));
        g.FillPath(&fillBrush, &fillPath);
    }
}

void DrawCheckboxShape(Gdiplus::Graphics& g, const RectI& r, bool checked, bool hovered,
                       const Theme& t, float scale, float alphaScale) {
    if (hovered) {
        Gdiplus::GraphicsPath hp;
        AddRoundedRectPath(hp, static_cast<float>(r.x), static_cast<float>(r.y),
                           static_cast<float>(r.w), static_cast<float>(r.h), 4.0f * scale);
        Gdiplus::SolidBrush hb(WithAlpha(t.accent, 45, alphaScale));
        g.FillPath(&hb, &hp);
    }

    const float boxSz = static_cast<float>(S(13.0f, scale));
    const float bx = static_cast<float>(r.x + S(4.0f, scale));
    const float by = static_cast<float>(r.y) + (static_cast<float>(r.h) - boxSz) * 0.5f;

    Gdiplus::GraphicsPath bp;
    AddRoundedRectPath(bp, bx, by, boxSz, boxSz, 2.8f * scale);
    if (checked) {
        Gdiplus::SolidBrush fill(ToGpColor(t.accent, alphaScale));
        g.FillPath(&fill, &bp);
        const ColorArgb tick = ChooseCheckmarkColor(t.accent);
        Gdiplus::Pen checkPen(ToGpColor(tick, alphaScale),
                              (std::max)(1.6f, 1.8f * scale));
        checkPen.SetStartCap(Gdiplus::LineCapRound);
        checkPen.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&checkPen, bx + 2.8f * scale, by + 6.6f * scale, bx + 5.4f * scale, by + 9.4f * scale);
        g.DrawLine(&checkPen, bx + 5.4f * scale, by + 9.4f * scale, bx + 10.2f * scale, by + 3.6f * scale);
    } else {
        Gdiplus::Pen border(WithAlpha(t.textMuted, 210, alphaScale), (std::max)(1.0f, 1.2f * scale));
        g.DrawPath(&border, &bp);
    }
}

void DrawActionChipShape(Gdiplus::Graphics& g, const RectI& r, bool active, bool hovered, bool danger,
                         const Theme& t, float scale, float alphaScale) {
    Gdiplus::GraphicsPath p;
    const float rad = (std::min)(t.cornerRadius * 0.55f, 6.0f) * scale;
    AddRoundedRectPath(p, static_cast<float>(r.x), static_cast<float>(r.y),
                       static_cast<float>(r.w), static_cast<float>(r.h), rad);

    Gdiplus::Color fill;
    Gdiplus::Color border;
    if (danger) {
        fill = hovered ? WithAlpha(t.critColor, 185, alphaScale) : WithAlpha(t.critColor, 92, alphaScale);
        border = WithAlpha(t.critColor, 200, alphaScale);
    } else if (active) {
        fill = hovered ? WithAlpha(t.accentHover, 115, alphaScale) : WithAlpha(t.accent, 82, alphaScale);
        border = WithAlpha(t.accentHover, 235, alphaScale);
    } else {
        fill = hovered ? WithAlpha(t.tileBg, 235, alphaScale) : WithAlpha(t.tileBg, 175, alphaScale);
        border = WithAlpha(t.borderColor, 160, alphaScale);
    }

    Gdiplus::SolidBrush fb(fill);
    Gdiplus::Pen bp(border, (std::max)(1.0f, 1.0f * scale));
    g.FillPath(&fb, &p);
    g.DrawPath(&bp, &p);
}

void DrawPanelBackdrop(Gdiplus::Graphics& g, const WidgetLayout& l, const Theme& t, float alphaScale) {
    const float sc = l.scale;
    const float px = static_cast<float>(l.panelRect.x);
    const float py = static_cast<float>(l.panelRect.y);
    const float pw = static_cast<float>(l.panelRect.w);
    const float ph = static_cast<float>(l.panelRect.h);
    const float pRad = (std::min)(t.cornerRadius, 14.0f) * sc;

    Gdiplus::GraphicsPath panelPath;
    AddRoundedRectPath(panelPath, px, py, pw - 1.0f, ph - 1.0f, pRad);
    Gdiplus::LinearGradientBrush panelGrad(
        Gdiplus::PointF(px, py), Gdiplus::PointF(px, py + ph),
        ToGpColor(t.panelBgTop, alphaScale), ToGpColor(t.panelBgBottom, alphaScale));
    g.FillPath(&panelGrad, &panelPath);

    if (t.borderWidth > 0.05f) {
        Gdiplus::Pen panelBorder(ToGpColor(t.panelBorder, alphaScale),
                                 (std::max)(1.0f, t.borderWidth * sc));
        g.DrawPath(&panelBorder, &panelPath);
    }
}

void DrawToastShapes(Gdiplus::Graphics& g, const WidgetLayout& l, const RenderState& st, float alphaScale) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    DrawPanelBackdrop(g, l, t, alphaScale);

    const float px = static_cast<float>(l.panelRect.x);
    const float py = static_cast<float>(l.panelRect.y);
    const float ph = static_cast<float>(l.panelRect.h);

    Gdiplus::GraphicsPath accentBar;
    AddRoundedRectPath(accentBar, px + 9.0f * sc, py + 15.0f * sc, 3.0f * sc, ph - 30.0f * sc, 1.5f * sc);
    Gdiplus::SolidBrush accentBrush(ToGpColor(t.accent, alphaScale));
    g.FillPath(&accentBrush, &accentBar);

    const float cx = static_cast<float>(l.toastCloseRect.x) + static_cast<float>(l.toastCloseRect.w) * 0.5f;
    const float cy = static_cast<float>(l.toastCloseRect.y) + static_cast<float>(l.toastCloseRect.h) * 0.5f;
    if (st.hovered == HitZone::ToastClose) {
        Gdiplus::SolidBrush hb(WithAlpha(t.tileBg, 220, alphaScale));
        g.FillEllipse(&hb, static_cast<float>(l.toastCloseRect.x), static_cast<float>(l.toastCloseRect.y),
                      static_cast<float>(l.toastCloseRect.w), static_cast<float>(l.toastCloseRect.h));
    }
    Gdiplus::Pen xp(st.hovered == HitZone::ToastClose ? ToGpColor(t.textColor, alphaScale)
                                                      : ToGpColor(t.textMuted, alphaScale),
                    (std::max)(1.4f, 1.6f * sc));
    const float d = 3.5f * sc;
    g.DrawLine(&xp, cx - d, cy - d, cx + d, cy + d);
    g.DrawLine(&xp, cx + d, cy - d, cx - d, cy + d);
}

void DrawExpandedShapes(Gdiplus::Graphics& g, const WidgetLayout& l, const RenderState& st, float alphaScale) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    DrawPanelBackdrop(g, l, t, alphaScale);

    const float tbRad = (std::min)(t.cornerRadius * 0.5f, 6.0f) * sc;
    Gdiplus::GraphicsPath tbPath;
    AddRoundedRectPath(tbPath, static_cast<float>(l.themeBarRect.x), static_cast<float>(l.themeBarRect.y),
                       static_cast<float>(l.themeBarRect.w), static_cast<float>(l.themeBarRect.h), tbRad);
    Gdiplus::SolidBrush tbBg(WithAlpha(t.tileBg, 195, alphaScale));
    g.FillPath(&tbBg, &tbPath);

    auto drawArrowBtn = [&](const RectI& r, bool isPrev, bool hov) {
        if (hov) {
            Gdiplus::GraphicsPath bp;
            AddRoundedRectPath(bp, static_cast<float>(r.x), static_cast<float>(r.y),
                               static_cast<float>(r.w), static_cast<float>(r.h), tbRad);
            Gdiplus::SolidBrush hb(WithAlpha(t.accent, 75, alphaScale));
            g.FillPath(&hb, &bp);
        }
        const float acx = static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f;
        const float acy = static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5f;
        Gdiplus::Pen ap(hov ? ToGpColor(t.accentHover, alphaScale)
                            : ToGpColor(t.labelColor, alphaScale),
                        (std::max)(1.5f, 1.6f * sc));
        ap.SetStartCap(Gdiplus::LineCapRound);
        ap.SetEndCap(Gdiplus::LineCapRound);
        const float dx = 2.5f * sc;
        const float dy = 4.0f * sc;
        Gdiplus::PointF pts[3];
        if (isPrev) {
            pts[0] = {acx + dx, acy - dy};
            pts[1] = {acx - dx, acy};
            pts[2] = {acx + dx, acy + dy};
        } else {
            pts[0] = {acx - dx, acy - dy};
            pts[1] = {acx + dx, acy};
            pts[2] = {acx - dx, acy + dy};
        }
        g.DrawLines(&ap, pts, 3);
    };
    drawArrowBtn(l.themePrevRect, true, st.hovered == HitZone::ThemePrev);
    drawArrowBtn(l.themeNextRect, false, st.hovered == HitZone::ThemeNext);

    // Inline size controls bar (- | 100% | +)
    Gdiplus::GraphicsPath sbPath;
    AddRoundedRectPath(sbPath, static_cast<float>(l.sizeBarRect.x), static_cast<float>(l.sizeBarRect.y),
                       static_cast<float>(l.sizeBarRect.w), static_cast<float>(l.sizeBarRect.h), tbRad);
    Gdiplus::SolidBrush sbBg(WithAlpha(t.tileBg, 155, alphaScale));
    g.FillPath(&sbBg, &sbPath);

    auto drawStepBtn = [&](const RectI& r, bool isPlus, bool hov) {
        if (hov) {
            Gdiplus::GraphicsPath bp;
            AddRoundedRectPath(bp, static_cast<float>(r.x), static_cast<float>(r.y),
                               static_cast<float>(r.w), static_cast<float>(r.h), tbRad);
            Gdiplus::SolidBrush hb(WithAlpha(t.accent, 75, alphaScale));
            g.FillPath(&hb, &bp);
        }
        const float bcx = static_cast<float>(r.x) + static_cast<float>(r.w) * 0.5f;
        const float bcy = static_cast<float>(r.y) + static_cast<float>(r.h) * 0.5f;
        const float arm = 3.5f * sc;
        Gdiplus::Pen sp(hov ? ToGpColor(t.accentHover, alphaScale)
                            : ToGpColor(t.labelColor, alphaScale),
                        (std::max)(1.3f, 1.5f * sc));
        sp.SetStartCap(Gdiplus::LineCapRound);
        sp.SetEndCap(Gdiplus::LineCapRound);
        g.DrawLine(&sp, bcx - arm, bcy, bcx + arm, bcy);
        if (isPlus) {
            g.DrawLine(&sp, bcx, bcy - arm, bcx, bcy + arm);
        }
    };
    drawStepBtn(l.sizeDecRect, false, st.hovered == HitZone::SizeDecrease);
    drawStepBtn(l.sizeIncRect, true, st.hovered == HitZone::SizeIncrease);
    if (st.hovered == HitZone::SizeReset) {
        Gdiplus::GraphicsPath rp;
        AddRoundedRectPath(rp, static_cast<float>(l.sizeResetRect.x), static_cast<float>(l.sizeResetRect.y),
                           static_cast<float>(l.sizeResetRect.w), static_cast<float>(l.sizeResetRect.h), tbRad);
        Gdiplus::SolidBrush hb(WithAlpha(t.accent, 55, alphaScale));
        g.FillPath(&hb, &rp);
    }

    const int divX1 = l.panelRect.x + S(12.0f, sc);
    const int divX2 = l.panelRect.x + l.panelRect.w - S(12.0f, sc);
    Gdiplus::Pen sepPen(ToGpColor(t.dividerColor, alphaScale), 1.0f);
    g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
    g.DrawLine(&sepPen, divX1, l.drawerDivY1, divX2, l.drawerDivY1);
    g.DrawLine(&sepPen, divX1, l.drawerDivY2, divX2, l.drawerDivY2);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    const HitZone procZones[4] = {
        HitZone::TopProc0, HitZone::TopProc1, HitZone::TopProc2, HitZone::TopProc3
    };
    for (std::size_t pi = 0; pi < 4; ++pi) {
        if (st.hovered == procZones[pi] && pi < st.snapshot.topProcesses.size()) {
            const RectI& pr = l.topProcRects[pi];
            Gdiplus::GraphicsPath hp;
            AddRoundedRectPath(hp, static_cast<float>(pr.x), static_cast<float>(pr.y),
                               static_cast<float>(pr.w), static_cast<float>(pr.h), 4.0f * sc);
            Gdiplus::SolidBrush hb(WithAlpha(t.accent, 36, alphaScale));
            g.FillPath(&hb, &hp);
        }
    }

    DrawCheckboxShape(g, l.chkWorkingSetRect, st.config.trimWorkingSets,
                      st.hovered == HitZone::ToggleWorkingSet, t, sc, alphaScale);
    DrawCheckboxShape(g, l.chkStandbyRect, st.config.purgeStandbyList,
                      st.hovered == HitZone::ToggleStandby, t, sc, alphaScale);
    DrawCheckboxShape(g, l.chkModifiedRect, st.config.flushModifiedList,
                      st.hovered == HitZone::ToggleModified, t, sc, alphaScale);

    DrawActionChipShape(g, l.btnTopmostRect, st.config.alwaysOnTop,
                        st.hovered == HitZone::ActionTopmost, false, t, sc, alphaScale);
    DrawActionChipShape(g, l.btnAutoCleanRect, st.config.autoCleanEnabled,
                        st.hovered == HitZone::ActionAutoClean, false, t, sc, alphaScale);
    DrawActionChipShape(g, l.btnAdminRect, st.isElevated,
                        st.hovered == HitZone::ActionAdmin, false, t, sc, alphaScale);
    DrawActionChipShape(g, l.btnExitRect, false,
                        st.hovered == HitZone::ActionExit, true, t, sc, alphaScale);
}

void DrawPillShapes(Gdiplus::Graphics& g, const WidgetLayout& l, const RenderState& st, float alphaScale) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    const float bx = static_cast<float>(l.pillRect.x);
    const float by = static_cast<float>(l.pillRect.y);
    const float bw = static_cast<float>(l.pillRect.w);
    const float bh = static_cast<float>(l.pillRect.h);
    const float rad = t.cornerRadius * sc;

    Gdiplus::GraphicsPath outerPath;
    AddRoundedRectPath(outerPath, bx, by, bw - 1.0f, bh - 1.0f, rad);
    const Gdiplus::PointF gradEnd = t.horizontalGradient
                                        ? Gdiplus::PointF(bx + bw, by)
                                        : Gdiplus::PointF(bx, by + bh);
    Gdiplus::LinearGradientBrush bgBrush(
        Gdiplus::PointF(bx, by), gradEnd,
        ToGpColor(t.bgTop, alphaScale), ToGpColor(t.bgBottom, alphaScale));
    g.FillPath(&bgBrush, &outerPath);

    if (rad >= 2.0f && t.glassSheenPct > 0) {
        const BYTE sheenA = static_cast<BYTE>(std::clamp(
            static_cast<int>(std::lround(2.55f * static_cast<float>(t.glassSheenPct) * alphaScale)), 0, 255));
        Gdiplus::Pen hiPen(Gdiplus::Color(sheenA, 255, 255, 255), 1.0f);
        g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
        g.DrawLine(&hiPen, static_cast<int>(bx + rad * 0.7f), static_cast<int>(by + 1.0f),
                   static_cast<int>(bx + bw - rad * 0.7f), static_cast<int>(by + 1.0f));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    }

    if (t.borderWidth > 0.05f) {
        Gdiplus::Pen borderPen(ToGpColor(t.borderColor, alphaScale),
                               (std::max)(1.0f, t.borderWidth * sc));
        g.DrawPath(&borderPen, &outerPath);
    }

    // Clean button tile + vector glyph
    {
        const float cx = static_cast<float>(l.cleanRect.x);
        const float cy = static_cast<float>(l.cleanRect.y);
        const float cw = static_cast<float>(l.cleanRect.w);
        const float ch = static_cast<float>(l.cleanRect.h);
        const float cRad = (std::max)(2.0f * sc, (std::min)(rad - 3.0f * sc, 9.0f * sc));

        Gdiplus::GraphicsPath cp;
        AddRoundedRectPath(cp, cx, cy, cw, ch, cRad);
        const bool hov = (st.hovered == HitZone::CleanButton);
        Gdiplus::Color cFill = st.isCleaning
                                   ? WithAlpha(t.accent, 72, alphaScale)
                                   : (hov ? WithAlpha(t.accent, 52, alphaScale)
                                          : ToGpColor(t.tileBg, alphaScale));
        Gdiplus::SolidBrush cBrush(cFill);
        g.FillPath(&cBrush, &cp);

        if (hov || st.isCleaning) {
            Gdiplus::Pen glowPen(WithAlpha(t.accentHover, 210, alphaScale), (std::max)(1.0f, 1.1f * sc));
            g.DrawPath(&glowPen, &cp);
        }

        DrawCleanGlyph(g, l.cleanRect, t, hov, st.isCleaning, st.animFrame, sc, alphaScale);
    }

    // Chevron button
    {
        const float chx = static_cast<float>(l.chevronRect.x);
        const float chy = static_cast<float>(l.chevronRect.y);
        const float chw = static_cast<float>(l.chevronRect.w);
        const float chh = static_cast<float>(l.chevronRect.h);
        const float chRad = (std::max)(2.0f * sc, (std::min)(rad - 3.0f * sc, 8.0f * sc));
        const bool hov = (st.hovered == HitZone::ChevronButton);

        if (hov || t.layout == LayoutStyle::Cards) {
            Gdiplus::GraphicsPath chp;
            AddRoundedRectPath(chp, chx, chy, chw, chh, chRad);
            Gdiplus::SolidBrush chBg(hov ? WithAlpha(t.accent, 55, alphaScale)
                                         : WithAlpha(t.tileBg, 165, alphaScale));
            g.FillPath(&chBg, &chp);
        }

        const float ccx = chx + chw * 0.5f;
        const float ccy = chy + chh * 0.5f;
        const float cw = 4.0f * sc;
        const float ch = 2.3f * sc;
        Gdiplus::Pen chevPen(hov ? ToGpColor(t.textColor, alphaScale)
                                 : ToGpColor(t.labelColor, alphaScale),
                             (std::max)(1.6f, 1.8f * sc));
        chevPen.SetStartCap(Gdiplus::LineCapRound);
        chevPen.SetEndCap(Gdiplus::LineCapRound);
        chevPen.SetLineJoin(Gdiplus::LineJoinRound);

        const bool pointUp = (l.mode == PanelMode::Expanded) ? !l.openBelow : l.openBelow;
        Gdiplus::PointF pts[3];
        if (pointUp) {
            pts[0] = {ccx - cw, ccy + ch * 0.6f};
            pts[1] = {ccx, ccy - ch};
            pts[2] = {ccx + cw, ccy + ch * 0.6f};
        } else {
            pts[0] = {ccx - cw, ccy - ch * 0.6f};
            pts[1] = {ccx, ccy + ch};
            pts[2] = {ccx + cw, ccy - ch * 0.6f};
        }
        g.DrawLines(&chevPen, pts, 3);
    }

    // Metric tiles, pixel-crisp vertical dividers & micro progress bars / live sparklines
    const ThirdMetricView third = ComputeThirdMetricView(st.snapshot, st.config, t);
    const int values[3] = {
        st.snapshot.ramPercent,
        st.snapshot.cpuPercent,
        third.sparklinePct
    };
    const std::array<std::uint8_t, RenderState::kHistoryLen>* histories[3] = {
        &st.ramHistory,
        &st.cpuHistory,
        &st.diskHistory
    };
    Gdiplus::Pen divPen(ToGpColor(t.dividerColor, alphaScale), 1.0f);

    for (int i = 0; i < l.visibleMetricCount; ++i) {
        const int mIdx = l.metricIndices[i];
        const RectI& mr = l.metricRects[i];
        if (t.layout == LayoutStyle::Cards) {
            Gdiplus::GraphicsPath tp;
            const float tRad = (std::max)(2.0f * sc, (std::min)(rad - 3.0f * sc, 8.0f * sc));
            AddRoundedRectPath(tp, static_cast<float>(mr.x), static_cast<float>(mr.y),
                               static_cast<float>(mr.w), static_cast<float>(mr.h), tRad);
            Gdiplus::SolidBrush tb(ToGpColor(t.tileBg, alphaScale));
            g.FillPath(&tb, &tp);
        } else if (t.showDividers && i + 1 < l.visibleMetricCount) {
            const int dx = mr.x + mr.w + S(2.0f, sc);
            const int padY = (t.layout == LayoutStyle::Compact) ? S(5.0f, sc) : S(6.0f, sc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            g.DrawLine(&divPen, dx, mr.y + padY, dx, mr.y + mr.h - padY);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        }

        if (t.layout != LayoutStyle::Compact) {
            const ColorArgb vizColor = (mIdx == 2) ? third.vizColor
                                                   : MetricLevelColor(values[mIdx], t, mIdx == 0);
            const float inset = (t.layout == LayoutStyle::Cards) ? 6.0f * sc : 8.0f * sc;
            if (t.metricStyle == MetricStyle::Sparkline) {
                const float spH = (std::max)(6.0f, std::round(11.0f * sc));
                const float spY = static_cast<float>(mr.y + mr.h) - spH - 2.0f * sc;
                DrawMiniSparkline(g, static_cast<float>(mr.x) + inset, spY,
                                  static_cast<float>(mr.w) - inset * 2.0f, spH,
                                  *histories[mIdx], st.historyCount, values[mIdx],
                                  vizColor, t.barTrack, sc, alphaScale);
            } else if (t.metricStyle == MetricStyle::Bars && t.showProgressBars) {
                const float barInset = (t.layout == LayoutStyle::Cards) ? 7.0f * sc : 9.0f * sc;
                const float barH = (std::max)(2.0f, std::round(3.0f * sc));
                const float barY = static_cast<float>(mr.y + mr.h) - barH - 3.0f * sc;
                DrawMicroProgressBar(g, static_cast<float>(mr.x) + barInset, barY,
                                     static_cast<float>(mr.w) - barInset * 2.0f, barH,
                                     values[mIdx], vizColor, t.barTrack, alphaScale);
            }
        }
    }
}

void DrawVectorShapes(Gdiplus::Graphics& g, const WidgetLayout& l, const RenderState& st) {
    const float alphaScale = ComputeAlphaScale(st.config.opacityPct);
    if (l.mode == PanelMode::Toast) {
        DrawToastShapes(g, l, st, alphaScale);
    } else if (l.mode == PanelMode::Expanded) {
        DrawExpandedShapes(g, l, st, alphaScale);
    }
    DrawPillShapes(g, l, st, alphaScale);
}

struct FontHandles {
    HFONT tiny = nullptr;
    HFONT label = nullptr;
    HFONT body = nullptr;
    HFONT bodySemi = nullptr;
    HFONT compactVal = nullptr;
    HFONT val = nullptr;
    HFONT big = nullptr;
};

void DrawToastTexts(const ClearTypeTarget& ct, const WidgetLayout& l, const RenderState& st, const FontHandles& f) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    const int tx = l.panelRect.x + S(19.0f, sc);
    const int tw = l.panelRect.w - S(34.0f, sc);

    ct.Draw(f.body, t.labelColor, L"Memory released",
            {tx, l.panelRect.y + S(11.0f, sc), tw - S(16.0f, sc), S(18.0f, sc)}, DT_LEFT | DT_VCENTER);

    const std::wstring freedStr = FormatBytesHuman(st.lastClean.freedInUseBytes);
    ct.Draw(f.big, t.textColor, freedStr.c_str(),
            {tx - 1, l.panelRect.y + S(30.0f, sc), tw, S(30.0f, sc)}, DT_LEFT | DT_VCENTER);

    wchar_t subBuf[128]{};
    const wchar_t* modTag = st.lastClean.ntModifiedFlushed ? L" + Mod" : L"";
    if (st.lastClean.isElevated && st.lastClean.ntStandbyPurged) {
        const std::wstring cacheStr = FormatBytesCompact(st.lastClean.freedCacheBytes);
        std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  Standby -%ls%ls",
                      st.lastClean.beforeRamPct, st.lastClean.afterRamPct, cacheStr.c_str(), modTag);
    } else if (!st.lastClean.isElevated) {
        std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  %d procs (user mode)",
                      st.lastClean.beforeRamPct, st.lastClean.afterRamPct,
                      st.lastClean.trimmedProcessCount);
    } else if (st.lastClean.ntWorkingSetEmptied) {
        std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  system-wide trim%ls",
                      st.lastClean.beforeRamPct, st.lastClean.afterRamPct, modTag);
    } else {
        std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  %d procs trimmed%ls",
                      st.lastClean.beforeRamPct, st.lastClean.afterRamPct,
                      st.lastClean.trimmedProcessCount, modTag);
    }
    ct.Draw(f.body, t.textMuted, subBuf,
            {tx, l.panelRect.y + S(65.0f, sc), tw, S(18.0f, sc)}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
}

void DrawExpandedTexts(const ClearTypeTarget& ct, const WidgetLayout& l, const RenderState& st, const FontHandles& f) {
    const float sc = l.scale;
    const Theme& t = st.theme;

    RectI nameRect{
        l.themePrevRect.x + l.themePrevRect.w + S(4.0f, sc),
        l.themeBarRect.y,
        l.themeNextRect.x - (l.themePrevRect.x + l.themePrevRect.w) - S(8.0f, sc),
        l.themeBarRect.h
    };
    ct.Draw(f.bodySemi, t.textColor, t.name.c_str(), nameRect, DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);

    // Inline size bar label and percentage readout
    const int sizeLblW = l.sizeDecRect.x - l.sizeBarRect.x - S(8.0f, sc);
    if (sizeLblW > 0) {
        ct.Draw(f.tiny, t.labelColor, L"SIZE",
                {l.sizeBarRect.x + S(8.0f, sc), l.sizeBarRect.y, sizeLblW, l.sizeBarRect.h},
                DT_LEFT | DT_VCENTER);
    }
    wchar_t scaleBuf[16]{};
    std::swprintf(scaleBuf, 16, L"%d%%", std::clamp(st.config.scalePct, 65, 200));
    ct.Draw(f.bodySemi, st.hovered == HitZone::SizeReset ? t.accentHover : t.textColor,
            scaleBuf, l.sizeResetRect, DT_CENTER | DT_VCENTER);

    const int padX = l.panelRect.x + S(12.0f, sc);
    const int innerW = l.panelRect.w - S(24.0f, sc);
    const int hdrH = S(14.0f, sc);

    int curY = l.drawerMemY;
    ct.Draw(f.tiny, t.accent, L"MEMORY", {padX, curY, innerW / 2, hdrH}, DT_LEFT | DT_VCENTER);
    ct.Draw(f.tiny, st.isElevated ? t.okColor : t.warnColor,
            st.isElevated ? L"ADMIN" : L"USER MODE",
            {padX + innerW / 2, curY, innerW - innerW / 2, hdrH}, DT_RIGHT | DT_VCENTER);
    curY += S(16.0f, sc);

    const int rowH = S(16.0f, sc);
    const int keyColW = innerW * 42 / 100;
    const int valColX = padX + keyColW + S(2.0f, sc);
    const int valColW = (std::max)(20, innerW - keyColW - S(2.0f, sc));
    auto pressureColor = [&](PressureLevel lvl) -> ColorArgb {
        if (lvl == PressureLevel::Crit) return t.critColor;
        if (lvl == PressureLevel::Warn) return t.warnColor;
        return t.textColor;
    };
    auto drawStatRow = [&](const wchar_t* k, const std::wstring& v, ColorArgb valCol) {
        ct.Draw(f.body, t.labelColor, k, {padX, curY, keyColW, rowH}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
        ct.Draw(f.body, valCol, v.c_str(), {valColX, curY, valColW, rowH}, DT_RIGHT | DT_VCENTER | DT_END_ELLIPSIS);
        curY += rowH;
    };

    const ColorArgb commitCol = pressureColor(
        ClassifyCommitPressure(st.snapshot.commitTotalBytes, st.snapshot.commitLimitBytes));
    const ColorArgb kernelCol = pressureColor(
        ClassifyKernelNonpagedPressure(st.snapshot.kernelNonpagedBytes, st.snapshot.totalPhysBytes));

    drawStatRow(L"Physical", FormatBytesHuman(st.snapshot.usedPhysBytes) + L" / " +
                                 FormatBytesHuman(st.snapshot.totalPhysBytes),
                t.textColor);
    drawStatRow(L"Commit", FormatBytesHuman(st.snapshot.commitTotalBytes) + L" / " +
                               FormatBytesHuman(st.snapshot.commitLimitBytes),
                commitCol);
    drawStatRow(L"Kernel NP / P", FormatBytesCompact(st.snapshot.kernelNonpagedBytes) + L" / " +
                                      FormatBytesCompact(st.snapshot.kernelPagedBytes),
                kernelCol);
    drawStatRow(L"System Cache", FormatBytesCompact(st.snapshot.systemCacheBytes), t.textColor);

    curY = l.drawerTopProcsY;
    ct.Draw(f.tiny, t.accent, L"TOP PROCESSES", {padX, curY, innerW / 2, hdrH}, DT_LEFT | DT_VCENTER);
    if (!st.procFeedbackText.empty()) {
        ct.Draw(f.tiny, t.okColor, st.procFeedbackText.c_str(),
                {padX + innerW * 38 / 100, curY, innerW - innerW * 38 / 100, hdrH},
                DT_RIGHT | DT_VCENTER | DT_END_ELLIPSIS);
    } else if (st.config.thirdMetric == ThirdMetricMode::Net) {
        const std::wstring netSplit =
            L"D " + FormatNetRateCompact(st.snapshot.netDownBytesPerSec) +
            L"  U " + FormatNetRateCompact(st.snapshot.netUpBytesPerSec);
        ct.Draw(f.tiny, t.labelColor, netSplit.c_str(),
                {padX + innerW * 38 / 100, curY, innerW - innerW * 38 / 100, hdrH},
                DT_RIGHT | DT_VCENTER | DT_END_ELLIPSIS);
    }
    curY += S(16.0f, sc);

    const int procRowH = S(15.0f, sc);
    const int memColW = S(60.0f, sc);
    const int exclW = S(34.0f, sc);
    for (std::size_t i = 0; i < 4; ++i) {
        if (i < st.snapshot.topProcesses.size()) {
            const auto& p = st.snapshot.topProcesses[i];
            const bool isExcl = IsProcessExcluded(p.processKey, st.config.excludeProcesses);
            std::wstring name = p.displayName;
            if (p.instanceCount > 1) {
                wchar_t cnt[16]{};
                std::swprintf(cnt, 16, L" (%d)", p.instanceCount);
                name += cnt;
            }
            const int rightReserve = memColW + (isExcl ? (exclW + S(4.0f, sc)) : 0);
            ct.Draw(f.body, t.textColor, name.c_str(),
                    {padX, curY, innerW - rightReserve - S(6.0f, sc), procRowH}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
            if (isExcl) {
                ct.Draw(f.tiny, t.warnColor, L"EXCL",
                        {padX + innerW - rightReserve, curY, exclW, procRowH}, DT_RIGHT | DT_VCENTER);
            }
            const std::wstring mem = FormatBytesCompact(p.workingSetBytes);
            ct.Draw(f.body, t.labelColor, mem.c_str(),
                    {padX + innerW - memColW, curY, memColW, procRowH}, DT_RIGHT | DT_VCENTER);
        }
        curY += procRowH;
    }

    auto drawChkText = [&](const RectI& r, const wchar_t* label, const wchar_t* badge) {
        const int leftOff = S(24.0f, sc);
        const int badgeW = badge ? S(54.0f, sc) : 0;
        ct.Draw(f.body, t.textColor, label,
                {r.x + leftOff, r.y, r.w - leftOff - badgeW - S(4.0f, sc), r.h}, DT_LEFT | DT_VCENTER);
        if (badge) {
            ct.Draw(f.body, t.warnColor, badge,
                    {r.x + r.w - badgeW - S(4.0f, sc), r.y, badgeW, r.h}, DT_RIGHT | DT_VCENTER);
        }
    };
    drawChkText(l.chkWorkingSetRect, L"Trim Working Sets", nullptr);
    drawChkText(l.chkStandbyRect, L"Purge Standby List", st.isElevated ? nullptr : L"(Admin)");
    drawChkText(l.chkModifiedRect, L"Flush Modified Pages", st.isElevated ? nullptr : L"(Admin)");

    ct.Draw(f.bodySemi, st.config.alwaysOnTop ? t.textColor : t.labelColor,
            L"Top", l.btnTopmostRect, DT_CENTER | DT_VCENTER);
    wchar_t autoLabel[24]{};
    std::swprintf(autoLabel, 24, L"Auto %d%%", st.config.autoCleanThresholdPct);
    ct.Draw(f.bodySemi, st.config.autoCleanEnabled ? t.textColor : t.labelColor,
            autoLabel, l.btnAutoCleanRect, DT_CENTER | DT_VCENTER);
    ct.Draw(f.bodySemi, st.isElevated ? t.textColor : t.labelColor,
            st.isElevated ? L"Admin" : L"Elevate", l.btnAdminRect, DT_CENTER | DT_VCENTER);
    ct.Draw(f.bodySemi, t.textColor,
            L"Exit", l.btnExitRect, DT_CENTER | DT_VCENTER);
}

void DrawPillTexts(const ClearTypeTarget& ct, const WidgetLayout& l, const RenderState& st, const FontHandles& f) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    const ThirdMetricView third = ComputeThirdMetricView(st.snapshot, st.config, t);
    const wchar_t* labels[3] = {
        t.ramLabel.c_str(),
        t.cpuLabel.c_str(),
        (t.layout == LayoutStyle::Compact) ? third.compactLabel.c_str() : third.label.c_str()
    };
    const int values[3] = {
        st.snapshot.ramPercent,
        st.snapshot.cpuPercent,
        third.sparklinePct
    };

    const bool hasBottomViz = (t.metricStyle == MetricStyle::Sparkline) ||
                              (t.metricStyle == MetricStyle::Bars && t.showProgressBars);
    for (int i = 0; i < l.visibleMetricCount; ++i) {
        const int mIdx = l.metricIndices[i];
        const RectI& mr = l.metricRects[i];
        std::wstring valStr;
        ColorArgb valCol{};
        if (mIdx == 2) {
            valStr = third.valueText;
            valCol = third.valueColor;
        } else {
            wchar_t valBuf[16]{};
            std::swprintf(valBuf, 16, L"%d%%", values[mIdx]);
            valStr = valBuf;
            valCol = ValueTextColor(values[mIdx], t, mIdx == 0);
        }

        if (t.layout == LayoutStyle::Compact) {
            const int lblPct = (sc < 0.80f) ? 38 : 44;
            const int pad = S(2.0f, sc);
            const int lblW = (std::max)(10, (mr.w - pad * 2) * lblPct / 100);
            const int valX = mr.x + pad + lblW;
            const int valW = (std::max)(12, (mr.x + mr.w - pad) - valX);
            ct.Draw(f.tiny, t.labelColor, labels[mIdx],
                    {mr.x + pad, mr.y, lblW, mr.h}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
            ct.Draw(f.compactVal, valCol, valStr.c_str(),
                    {valX, mr.y, valW, mr.h}, DT_RIGHT | DT_VCENTER);
        } else {
            const bool isSpark = (t.metricStyle == MetricStyle::Sparkline);
            const int lblH = (std::max)(9, S(11.0f, sc));
            const int valH = (std::max)(13, S(17.0f, sc));
            int lblY = mr.y + (isSpark ? 0 : (hasBottomViz ? S(2.0f, sc) : S(4.0f, sc)));
            int valY = mr.y + (isSpark ? S(11.0f, sc) : (hasBottomViz ? S(13.0f, sc) : S(16.0f, sc)));
            if (sc < 0.85f) {
                lblY = mr.y;
                valY = mr.y + (isSpark ? (std::max)(7, S(10.0f, sc)) : (std::max)(8, S(12.0f, sc)));
            }
            ct.Draw(f.label, t.labelColor, labels[mIdx],
                    {mr.x, lblY, mr.w, lblH}, DT_CENTER | DT_VCENTER);
            ct.Draw(f.val, valCol, valStr.c_str(),
                    {mr.x, valY, mr.w, valH}, DT_CENTER | DT_VCENTER);
        }
    }
}

void DrawCrispClearTypeTexts(const ClearTypeTarget& ct, const WidgetLayout& l,
                             const RenderState& st, const FontHandles& f) {
    if (l.mode == PanelMode::Toast) {
        DrawToastTexts(ct, l, st, f);
    } else if (l.mode == PanelMode::Expanded) {
        DrawExpandedTexts(ct, l, st, f);
    }
    DrawPillTexts(ct, l, st, f);
}

} // namespace

ScaledFontSpec ComputeScaledFontSpec(float scale) {
    ScaledFontSpec spec{};
    spec.tinyPx = (std::max)(8, S(10.0f, scale));
    spec.labelPx = (std::max)(8, S(10.0f, scale));
    spec.bodyPx = (std::max)(9, S(12.0f, scale));
    spec.compactValPx = (std::max)(10, S(13.0f, scale));
    spec.valPx = (std::max)(12, S(17.0f, scale));
    spec.bigPx = (std::max)(17, S(25.0f, scale));
    spec.useSemiboldFaceForSmall = (scale < 0.90f);
    spec.downgradeSmallCustomBold = (scale < 0.90f);
    return spec;
}

ColorArgb ChooseCheckmarkColor(ColorArgb accent) {
    auto lin = [](std::uint8_t ch) -> double {
        const double s = static_cast<double>(ch) / 255.0;
        return (s <= 0.03928) ? (s / 12.92) : std::pow((s + 0.055) / 1.055, 2.4);
    };
    const double lum = 0.2126 * lin(accent.r) + 0.7152 * lin(accent.g) + 0.0722 * lin(accent.b);
    // WCAG equal-contrast crossover between pure white and black is L ~= 0.179.
    return (lum >= 0.18) ? ColorArgb{255, 12, 16, 24} : ColorArgb{255, 248, 250, 255};
}

ThirdMetricView ComputeThirdMetricView(const SystemSnapshot& snap, const AppConfig& cfg, const Theme& theme) {
    ThirdMetricView v{};
    if (cfg.thirdMetric == ThirdMetricMode::Gpu) {
        v.label = L"GPU";
        v.compactLabel = L"GPU";
        wchar_t buf[16]{};
        std::swprintf(buf, 16, L"%d%%", snap.gpuPercent);
        v.valueText = buf;
        v.trayFragment = L"GPU " + v.valueText;
        v.sparklinePct = snap.gpuPercent;
        v.valueColor = ValueTextColor(snap.gpuPercent, theme, false);
        v.vizColor = MetricLevelColor(snap.gpuPercent, theme, false);
    } else if (cfg.thirdMetric == ThirdMetricMode::Net) {
        v.label = L"NET";
        v.compactLabel = L"NET";
        v.valueText = FormatNetRateCompact(snap.netBytesPerSec);
        v.trayFragment = L"Net " + v.valueText + L"/s";
        v.sparklinePct = ComputeNetSparklinePercent(snap.netBytesPerSec);
        v.valueColor = (snap.netBytesPerSec >= 1024ULL * 1024) ? theme.accent : theme.textColor;
        v.vizColor = (snap.netBytesPerSec >= 1024ULL * 1024) ? theme.accent : theme.okColor;
    } else {
        v.label = theme.diskLabel;
        v.compactLabel = (theme.diskLabel == L"DISK") ? L"DSK" : theme.diskLabel;
        wchar_t buf[16]{};
        std::swprintf(buf, 16, L"%d%%", snap.diskPercent);
        v.valueText = buf;
        v.trayFragment = L"Disk " + v.valueText;
        v.sparklinePct = snap.diskPercent;
        v.valueColor = ValueTextColor(snap.diskPercent, theme, false);
        v.vizColor = MetricLevelColor(snap.diskPercent, theme, false);
    }
    return v;
}

std::uint64_t ComputeRenderFingerprint(const WidgetLayout& l, const RenderState& st) {
    std::uint64_t h = 14695981039346656037ULL;
    auto mix = [&](std::uint64_t v) {
        h ^= v;
        h *= 1099511628211ULL;
    };
    auto mixBytes = [&](const void* ptr, std::size_t n) {
        const auto* p = static_cast<const unsigned char*>(ptr);
        for (std::size_t i = 0; i < n; ++i) mix(p[i]);
    };

    mix(static_cast<std::uint64_t>(l.mode));
    mix(static_cast<std::uint64_t>(l.openBelow ? 1 : 0));
    mix(static_cast<std::uint64_t>(l.winW));
    mix(static_cast<std::uint64_t>(l.winH));
    mix(static_cast<std::uint64_t>(std::lround(l.scale * 1000.0f)));
    mix(static_cast<std::uint64_t>(st.config.opacityPct));
    mix(static_cast<std::uint64_t>(st.config.scalePct));
    mix(static_cast<std::uint64_t>(st.config.thirdMetric));
    mix(static_cast<std::uint64_t>(st.config.alwaysOnTop ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.config.autoCleanEnabled ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.config.autoCleanThresholdPct));
    mix(static_cast<std::uint64_t>(st.config.trimWorkingSets ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.config.purgeStandbyList ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.config.flushModifiedList ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.isElevated ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.isCleaning ? 1 : 0));
    mix(static_cast<std::uint64_t>(st.animFrame));
    mix(static_cast<std::uint64_t>(st.hovered));
    mixBytes(st.theme.id.data(), st.theme.id.size());
    mixBytes(st.theme.name.data(), st.theme.name.size() * sizeof(wchar_t));
    mix(static_cast<std::uint64_t>(st.theme.layout));
    mix(static_cast<std::uint64_t>(st.theme.metricStyle));
    mix(static_cast<std::uint64_t>(st.theme.cleanIcon));
    mix(static_cast<std::uint64_t>(st.theme.bgTop.a) << 24 | (static_cast<std::uint64_t>(st.theme.bgTop.r) << 16) |
        (static_cast<std::uint64_t>(st.theme.bgTop.g) << 8) | st.theme.bgTop.b);
    mix(static_cast<std::uint64_t>(st.theme.accent.r) << 16 | (static_cast<std::uint64_t>(st.theme.accent.g) << 8) | st.theme.accent.b);

    mix(static_cast<std::uint64_t>(st.snapshot.ramPercent));
    mix(static_cast<std::uint64_t>(st.snapshot.cpuPercent));
    mix(static_cast<std::uint64_t>(st.snapshot.diskPercent));
    mix(static_cast<std::uint64_t>(st.snapshot.gpuPercent));
    const std::wstring netCompact = FormatNetRateCompact(st.snapshot.netBytesPerSec);
    mixBytes(netCompact.data(), netCompact.size() * sizeof(wchar_t));

    if (st.theme.metricStyle == MetricStyle::Sparkline) {
        mix(st.historyCount);
        mixBytes(st.ramHistory.data(), st.historyCount);
        mixBytes(st.cpuHistory.data(), st.historyCount);
        mixBytes(st.diskHistory.data(), st.historyCount);
    }

    if (l.mode == PanelMode::Toast) {
        mix(st.lastClean.freedInUseBytes);
        mix(st.lastClean.freedCacheBytes);
        mix(static_cast<std::uint64_t>(st.lastClean.beforeRamPct));
        mix(static_cast<std::uint64_t>(st.lastClean.afterRamPct));
        mix(static_cast<std::uint64_t>(st.lastClean.trimmedProcessCount));
        mix(static_cast<std::uint64_t>(st.lastClean.ntModifiedFlushed ? 1 : 0));
    } else if (l.mode == PanelMode::Expanded) {
        mix(st.snapshot.usedPhysBytes >> 20);
        mix(st.snapshot.totalPhysBytes >> 20);
        mix(st.snapshot.commitTotalBytes >> 20);
        mix(st.snapshot.commitLimitBytes >> 20);
        mix(st.snapshot.kernelNonpagedBytes >> 20);
        mix(st.snapshot.kernelPagedBytes >> 20);
        mix(st.snapshot.systemCacheBytes >> 20);
        if (st.config.thirdMetric == ThirdMetricMode::Net) {
            const std::wstring d = FormatNetRateCompact(st.snapshot.netDownBytesPerSec);
            const std::wstring u = FormatNetRateCompact(st.snapshot.netUpBytesPerSec);
            mixBytes(d.data(), d.size() * sizeof(wchar_t));
            mixBytes(u.data(), u.size() * sizeof(wchar_t));
        }
        mixBytes(st.procFeedbackText.data(), st.procFeedbackText.size() * sizeof(wchar_t));
        for (const auto& p : st.snapshot.topProcesses) {
            mixBytes(p.processKey.data(), p.processKey.size());
            mix(p.workingSetBytes >> 20);
            mix(static_cast<std::uint64_t>(p.instanceCount));
            mix(static_cast<std::uint64_t>(IsProcessExcluded(p.processKey, st.config.excludeProcesses) ? 1 : 0));
        }
    }
    return h;
}

std::uint32_t CompositeClearTypeMaskPixel(std::uint32_t dstPremul, std::uint32_t maskRgb,
                                          ColorArgb fg, float alphaScale) {
    if ((maskRgb & 0x00FFFFFFu) == 0u) return dstPremul;
    const float clampedScale = std::clamp(alphaScale, 0.0f, 1.0f);
    const int fgA = std::clamp(static_cast<int>(std::lround(static_cast<float>(fg.a) * clampedScale)), 0, 255);
    if (fgA <= 0) return dstPremul;
    const int fgLuma = (static_cast<int>(fg.r) * 77 + static_cast<int>(fg.g) * 150 +
                        static_cast<int>(fg.b) * 29 + 128) >> 8;
    return CompositeClearTypeMaskPixelFast(dstPremul, maskRgb, fg, fgA, fgLuma >= 140);
}

WidgetLayout ComputeWidgetLayout(float dpiScale, PanelMode mode, bool openBelow, const Theme& theme) {
    WidgetLayout l{};
    l.scale = dpiScale;
    l.mode = mode;
    l.openBelow = openBelow;

    l.visibleMetricCount = 0;
    if (theme.showRam) l.metricIndices[l.visibleMetricCount++] = 0;
    if (theme.showCpu) l.metricIndices[l.visibleMetricCount++] = 1;
    if (theme.showDisk) l.metricIndices[l.visibleMetricCount++] = 2;
    if (l.visibleMetricCount == 0) {
        l.metricIndices[0] = 0;
        l.visibleMetricCount = 1;
    }

    const float kPillLogicalW = (l.visibleMetricCount == 1) ? 164.0f
                                : ((l.visibleMetricCount == 2) ? 224.0f : 284.0f);
    constexpr float kPanelLogicalW = 284.0f;
    const float kPillH = (theme.layout == LayoutStyle::Compact)
                             ? 34.0f
                             : ((theme.layout == LayoutStyle::Cards) ? 52.0f : 50.0f);
    constexpr float kGap = 6.0f;
    constexpr float kToastH = 94.0f;
    constexpr float kExpandedH = 358.0f;

    const int pad = S(2.0f, dpiScale);
    const int pillW = S(kPillLogicalW, dpiScale);
    const int panelW = S(kPanelLogicalW, dpiScale);
    const int pillH = S(kPillH, dpiScale);
    const int gap = S(kGap, dpiScale);

    int panelH = 0;
    if (mode == PanelMode::Toast) panelH = S(kToastH, dpiScale);
    else if (mode == PanelMode::Expanded) panelH = S(kExpandedH, dpiScale);

    const int contentW = (panelH > 0) ? (std::max)(pillW, panelW) : pillW;
    l.winW = contentW + pad * 2;
    l.winH = pillH + pad * 2 + (panelH > 0 ? (panelH + gap) : 0);

    if (panelH > 0 && !openBelow) {
        l.panelRect = {pad, pad, panelW, panelH};
        l.pillOffsetY = pad + panelH + gap;
    } else {
        l.pillOffsetY = pad;
        if (panelH > 0) {
            l.panelRect = {pad, pad + pillH + gap, panelW, panelH};
        }
    }

    l.pillRect = {pad, l.pillOffsetY, pillW, pillH};

    const int innerPad = S(6.0f, dpiScale);
    const int elemGap = S(4.0f, dpiScale);
    const int innerY = l.pillRect.y + innerPad;
    const int innerH = pillH - innerPad * 2;

    const int cleanW = (theme.layout == LayoutStyle::Compact) ? S(28.0f, dpiScale) : S(38.0f, dpiScale);
    const int chevW = (theme.layout == LayoutStyle::Compact) ? S(22.0f, dpiScale) : S(24.0f, dpiScale);

    const int leftEdge = l.pillRect.x + innerPad;
    const int rightEdge = l.pillRect.x + pillW - innerPad;

    l.chevronRect = {rightEdge - chevW, innerY, chevW, innerH};

    int metricsStartX = leftEdge;
    int metricsEndX = l.chevronRect.x - elemGap;

    if (theme.cleanOnRight) {
        l.cleanRect = {l.chevronRect.x - elemGap - cleanW, innerY, cleanW, innerH};
        metricsEndX = l.cleanRect.x - elemGap;
    } else {
        l.cleanRect = {leftEdge, innerY, cleanW, innerH};
        metricsStartX = l.cleanRect.x + l.cleanRect.w + elemGap;
    }

    const int count = l.visibleMetricCount;
    const int availMetricsW = (std::max)(30, metricsEndX - metricsStartX - elemGap * (count - 1));
    const int mW = availMetricsW / count;
    for (int i = 0; i < count; ++i) {
        const int x = metricsStartX + i * (mW + elemGap);
        const int w = (i + 1 == count) ? (metricsEndX - x) : mW;
        l.metricRects[i] = {x, innerY, w, innerH};
    }

    if (mode == PanelMode::Toast) {
        const int closeSz = S(20.0f, dpiScale);
        l.toastCloseRect = {
            l.panelRect.x + l.panelRect.w - closeSz - S(8.0f, dpiScale),
            l.panelRect.y + S(8.0f, dpiScale),
            closeSz,
            closeSz
        };
    } else if (mode == PanelMode::Expanded) {
        const int px = l.panelRect.x + S(10.0f, dpiScale);
        const int pw = l.panelRect.w - S(20.0f, dpiScale);

        const int tbH = S(26.0f, dpiScale);
        const int arrW = S(26.0f, dpiScale);
        l.themeBarRect = {px, l.panelRect.y + S(10.0f, dpiScale), pw, tbH};
        l.themePrevRect = {px, l.themeBarRect.y, arrW, tbH};
        l.themeNextRect = {px + pw - arrW, l.themeBarRect.y, arrW, tbH};

        const int sbH = S(22.0f, dpiScale);
        const int stepW = S(24.0f, dpiScale);
        const int resetW = S(46.0f, dpiScale);
        l.sizeBarRect = {px, l.themeBarRect.y + l.themeBarRect.h + S(4.0f, dpiScale), pw, sbH};
        l.sizeIncRect = {px + pw - stepW, l.sizeBarRect.y, stepW, sbH};
        l.sizeResetRect = {l.sizeIncRect.x - resetW, l.sizeBarRect.y, resetW, sbH};
        l.sizeDecRect = {l.sizeResetRect.x - stepW, l.sizeBarRect.y, stepW, sbH};

        l.drawerMemY = l.sizeBarRect.y + l.sizeBarRect.h + S(8.0f, dpiScale);
        l.drawerDivY1 = l.panelRect.y + S(155.0f, dpiScale);
        l.drawerTopProcsY = l.panelRect.y + S(161.0f, dpiScale);
        l.drawerDivY2 = l.panelRect.y + S(241.0f, dpiScale);

        const int procRowH = S(15.0f, dpiScale);
        const int procBaseY = l.drawerTopProcsY + S(16.0f, dpiScale);
        for (int pi = 0; pi < 4; ++pi) {
            l.topProcRects[pi] = {px, procBaseY + pi * procRowH, pw, procRowH};
        }

        const int rowH = S(22.0f, dpiScale);
        const int chkBaseY = l.panelRect.y + S(246.0f, dpiScale);

        l.chkWorkingSetRect = {px, chkBaseY, pw, rowH};
        l.chkStandbyRect = {px, chkBaseY + rowH + S(2.0f, dpiScale), pw, rowH};
        l.chkModifiedRect = {px, chkBaseY + (rowH + S(2.0f, dpiScale)) * 2, pw, rowH};

        const int btnY = l.panelRect.y + l.panelRect.h - S(34.0f, dpiScale);
        const int btnH = S(24.0f, dpiScale);
        const int btnGap = S(5.0f, dpiScale);
        const int btnAvailW = pw - btnGap * 3;
        const int wTop = (btnAvailW * 20) / 100;
        const int wAuto = (btnAvailW * 32) / 100;
        const int wAdmin = (btnAvailW * 26) / 100;
        const int wExit = btnAvailW - wTop - wAuto - wAdmin;

        l.btnTopmostRect = {px, btnY, wTop, btnH};
        l.btnAutoCleanRect = {px + wTop + btnGap, btnY, wAuto, btnH};
        l.btnAdminRect = {px + wTop + wAuto + btnGap * 2, btnY, wAdmin, btnH};
        l.btnExitRect = {px + wTop + wAuto + wAdmin + btnGap * 3, btnY, wExit, btnH};
    }

    return l;
}

HitZone HitTestLayout(const WidgetLayout& l, int x, int y) {
    if (l.cleanRect.Contains(x, y)) return HitZone::CleanButton;
    if (l.chevronRect.Contains(x, y)) return HitZone::ChevronButton;

    if (l.mode == PanelMode::Toast) {
        if (l.toastCloseRect.Contains(x, y)) return HitZone::ToastClose;
    } else if (l.mode == PanelMode::Expanded) {
        if (l.themePrevRect.Contains(x, y)) return HitZone::ThemePrev;
        if (l.themeNextRect.Contains(x, y)) return HitZone::ThemeNext;
        if (l.sizeDecRect.Contains(x, y)) return HitZone::SizeDecrease;
        if (l.sizeResetRect.Contains(x, y)) return HitZone::SizeReset;
        if (l.sizeIncRect.Contains(x, y)) return HitZone::SizeIncrease;
        if (l.chkWorkingSetRect.Contains(x, y)) return HitZone::ToggleWorkingSet;
        if (l.chkStandbyRect.Contains(x, y)) return HitZone::ToggleStandby;
        if (l.chkModifiedRect.Contains(x, y)) return HitZone::ToggleModified;
        if (l.topProcRects[0].Contains(x, y)) return HitZone::TopProc0;
        if (l.topProcRects[1].Contains(x, y)) return HitZone::TopProc1;
        if (l.topProcRects[2].Contains(x, y)) return HitZone::TopProc2;
        if (l.topProcRects[3].Contains(x, y)) return HitZone::TopProc3;
        if (l.btnTopmostRect.Contains(x, y)) return HitZone::ActionTopmost;
        if (l.btnAutoCleanRect.Contains(x, y)) return HitZone::ActionAutoClean;
        if (l.btnAdminRect.Contains(x, y)) return HitZone::ActionAdmin;
        if (l.btnExitRect.Contains(x, y)) return HitZone::ActionExit;
    }

    if (l.pillRect.Contains(x, y)) {
        return HitZone::PillDrag;
    }

    return HitZone::None;
}

void WidgetRenderer::CachedFonts::Release() {
    auto del = [](HFONT& f) {
        if (f) {
            DeleteObject(f);
            f = nullptr;
        }
    };
    del(tiny);
    del(label);
    del(body);
    del(bodySemi);
    del(compactVal);
    del(val);
    del(big);
    dpiKey = 0;
}

void WidgetRenderer::CachedFonts::Ensure(const std::wstring& requested, float scale, bool bold) {
    const int nextDpiKey = static_cast<int>(std::lround(scale * 100.0f));
    if (tiny && dpiKey == nextDpiKey && boldValues == bold && requestedFamily == requested) {
        return;
    }

    Release();
    requestedFamily = requested;
    resolvedFamily = ResolveFontName(requested);
    dpiKey = nextDpiKey;
    boldValues = bold;

    const ScaledFontSpec spec = ComputeScaledFontSpec(scale);
    const bool hasSegoeSemibold = (resolvedFamily == L"Segoe UI") && [] {
        Gdiplus::FontFamily ff(L"Segoe UI Semibold");
        return ff.GetLastStatus() == Gdiplus::Ok && ff.IsAvailable();
    }();
    const std::wstring semiFace = hasSegoeSemibold ? L"Segoe UI Semibold" : resolvedFamily;

    auto makeRoleFont = [&](int px, bool wantBold, bool wantSemi) -> HFONT {
        if (hasSegoeSemibold) {
            if (wantSemi || (wantBold && spec.useSemiboldFaceForSmall && px <= 13)) {
                return CreateClearTypeFont(semiFace, px, FW_NORMAL);
            }
            return CreateClearTypeFont(resolvedFamily, px, wantBold ? FW_BOLD : FW_NORMAL);
        }
        int weight = wantBold ? FW_BOLD : (wantSemi ? FW_SEMIBOLD : FW_NORMAL);
        if (spec.downgradeSmallCustomBold && px <= 10 && weight > FW_NORMAL) {
            weight = FW_NORMAL;
        }
        return CreateClearTypeFont(resolvedFamily, px, weight);
    };

    tiny = makeRoleFont(spec.tinyPx, true, false);
    label = makeRoleFont(spec.labelPx, false, true);
    body = makeRoleFont(spec.bodyPx, false, false);
    bodySemi = makeRoleFont(spec.bodyPx, false, true);
    compactVal = makeRoleFont(spec.compactValPx, bold, !bold);
    val = makeRoleFont(spec.valPx, bold, !bold);
    big = makeRoleFont(spec.bigPx, true, false);
}

WidgetRenderer::WidgetRenderer() {
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&gdiplusToken_, &input, nullptr) == Gdiplus::Ok) {
        gdiplusReady_ = true;
    }
}

WidgetRenderer::~WidgetRenderer() {
    fonts_.Release();
    ReleaseMaskBuffer();
    ReleaseBackBuffer();
    if (gdiplusReady_) {
        Gdiplus::GdiplusShutdown(gdiplusToken_);
        gdiplusReady_ = false;
    }
}

void WidgetRenderer::ReleaseMaskBuffer() {
    if (maskDc_) {
        if (maskOldBmp_) {
            SelectObject(maskDc_, maskOldBmp_);
            maskOldBmp_ = nullptr;
        }
        DeleteDC(maskDc_);
        maskDc_ = nullptr;
    }
    if (maskBmp_) {
        DeleteObject(maskBmp_);
        maskBmp_ = nullptr;
    }
    maskBits_ = nullptr;
    maskW_ = 0;
    maskH_ = 0;
}

void WidgetRenderer::EnsureMaskBuffer(int width, int height) {
    if (width <= 0 || height <= 0) return;
    if (maskDc_ && maskBmp_ && width <= maskW_ && height <= maskH_) return;

    const int nextW = (std::max)(width, maskW_);
    const int nextH = (std::max)(height, maskH_);
    ReleaseMaskBuffer();

    HDC screenDc = GetDC(nullptr);
    maskDc_ = CreateCompatibleDC(screenDc);
    ReleaseDC(nullptr, screenDc);
    if (!maskDc_) return;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = nextW;
    bmi.bmiHeader.biHeight = -nextH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* rawBits = nullptr;
    maskBmp_ = CreateDIBSection(maskDc_, &bmi, DIB_RGB_COLORS, &rawBits, nullptr, 0);
    if (!maskBmp_ || !rawBits) {
        ReleaseMaskBuffer();
        return;
    }
    maskOldBmp_ = static_cast<HBITMAP>(SelectObject(maskDc_, maskBmp_));
    maskBits_ = static_cast<std::uint32_t*>(rawBits);
    maskW_ = nextW;
    maskH_ = nextH;
}

void WidgetRenderer::ReleaseBackBuffer() {
    if (memDc_) {
        if (oldBmp_) {
            SelectObject(memDc_, oldBmp_);
            oldBmp_ = nullptr;
        }
        DeleteDC(memDc_);
        memDc_ = nullptr;
    }
    if (dibBmp_) {
        DeleteObject(dibBmp_);
        dibBmp_ = nullptr;
    }
    dibBits_ = nullptr;
    bufW_ = 0;
    bufH_ = 0;
}

void WidgetRenderer::EnsureBackBuffer(int width, int height) {
    if (width <= 0 || height <= 0) return;
    if (memDc_ && dibBmp_ && bufW_ == width && bufH_ == height) return;

    ReleaseBackBuffer();

    HDC screenDc = GetDC(nullptr);
    memDc_ = CreateCompatibleDC(screenDc);
    ReleaseDC(nullptr, screenDc);
    if (!memDc_) return;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    dibBmp_ = CreateDIBSection(memDc_, &bmi, DIB_RGB_COLORS, &dibBits_, nullptr, 0);
    if (!dibBmp_ || !dibBits_) {
        ReleaseBackBuffer();
        return;
    }
    oldBmp_ = static_cast<HBITMAP>(SelectObject(memDc_, dibBmp_));
    bufW_ = width;
    bufH_ = height;
}

bool WidgetRenderer::RenderToLayeredWindow(HWND hwnd, int winScreenX, int winScreenY,
                                           const WidgetLayout& l, const RenderState& st) {
    if (!gdiplusReady_ || !hwnd || l.winW <= 0 || l.winH <= 0) return false;

    EnsureBackBuffer(l.winW, l.winH);
    if (!memDc_ || !dibBits_) return false;

    std::memset(dibBits_, 0, static_cast<std::size_t>(l.winW) * static_cast<std::size_t>(l.winH) * 4);

    {
        Gdiplus::Bitmap surface(l.winW, l.winH, l.winW * 4, PixelFormat32bppPARGB,
                                static_cast<BYTE*>(dibBits_));
        Gdiplus::Graphics g(&surface);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeDefault);
        DrawVectorShapes(g, l, st);
    }

    fonts_.Ensure(st.theme.fontFamily, l.scale, st.theme.boldValues);
    const FontHandles fh{
        fonts_.tiny, fonts_.label, fonts_.body, fonts_.bodySemi,
        fonts_.compactVal, fonts_.val, fonts_.big
    };

    EnsureMaskBuffer(l.winW, (std::max)(64, S(48.0f, l.scale)));
    if (maskDc_ && maskBits_) {
        ClearTypeTarget ct{};
        ct.maskDc = maskDc_;
        ct.maskBits = maskBits_;
        ct.maskW = maskW_;
        ct.maskH = maskH_;
        ct.pixels = static_cast<std::uint32_t*>(dibBits_);
        ct.bufW = l.winW;
        ct.bufH = l.winH;
        ct.alphaScale = ComputeAlphaScale(st.config.opacityPct);
        DrawCrispClearTypeTexts(ct, l, st, fh);
    }

    POINT ptDst{winScreenX, winScreenY};
    SIZE szWnd{l.winW, l.winH};
    POINT ptSrc{0, 0};
    BLENDFUNCTION blend{};
    blend.BlendOp = AC_SRC_OVER;
    blend.BlendFlags = 0;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;

    HDC screenDc = GetDC(nullptr);
    const BOOL ok = UpdateLayeredWindow(hwnd, screenDc, &ptDst, &szWnd, memDc_, &ptSrc, 0, &blend, ULW_ALPHA);
    ReleaseDC(nullptr, screenDc);
    return ok != FALSE;
}

HICON WidgetRenderer::CreateTrayIcon(int ramPercent, const Theme& theme, UINT dpi) const {
    if (!gdiplusReady_) return nullptr;

    int sz = GetSystemMetrics(SM_CXSMICON);
    if (dpi >= 96 && dpi <= 480) {
        using GetMetricsForDpiFn = int(WINAPI*)(int, UINT);
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        if (user32) {
            auto fn = reinterpret_cast<GetMetricsForDpiFn>(
                reinterpret_cast<void*>(GetProcAddress(user32, "GetSystemMetricsForDpi")));
            if (fn) {
                const int dpiSz = fn(SM_CXSMICON, dpi);
                if (dpiSz >= 16 && dpiSz <= 128) sz = dpiSz;
            }
        }
    }
    sz = (std::max)(16, sz);
    Gdiplus::Bitmap bmp(sz, sz, PixelFormat32bppPARGB);
    Gdiplus::Graphics g(&bmp);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

    const int clamped = std::clamp(ramPercent, 0, 100);
    const ColorArgb ringCol = (clamped >= 75) ? MetricLevelColor(clamped, theme, true) : theme.accent;
    Gdiplus::GraphicsPath bgPath;
    AddRoundedRectPath(bgPath, 1.0f, 1.0f, static_cast<float>(sz - 2), static_cast<float>(sz - 2),
                       static_cast<float>(sz) * 0.28f);
    Gdiplus::SolidBrush bg(WithAlpha(theme.bgTop, 255));
    Gdiplus::Pen border(ToGpColor(ringCol), (std::max)(1.2f, static_cast<float>(sz) * 0.1f));
    g.FillPath(&bg, &bgPath);
    g.DrawPath(&border, &bgPath);

    const std::wstring fontName = ResolveFontName(theme.fontFamily);
    Gdiplus::FontFamily ff(fontName.c_str());
    const float fontRatio = (clamped >= 100) ? 0.39f : 0.52f;
    Gdiplus::Font f(&ff, static_cast<float>(sz) * fontRatio, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush tb(ToGpColor(theme.textColor));
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    wchar_t txt[8]{};
    std::swprintf(txt, 8, L"%d", clamped);
    g.DrawString(txt, -1, &f, Gdiplus::RectF(0.0f, 0.5f, static_cast<float>(sz), static_cast<float>(sz)),
                 &sf, &tb);

    HICON hIcon = nullptr;
    bmp.GetHICON(&hIcon);
    return hIcon;
}

} // namespace ramrocket
