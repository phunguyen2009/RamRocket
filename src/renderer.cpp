#include "renderer.hpp"

#include <objidl.h>
#include <gdiplus.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

namespace ramrocket {

namespace {

int S(float v, float scale) {
    return static_cast<int>(std::lround(v * scale));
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

struct ScopedGdiFont {
    HFONT handle = nullptr;
    ScopedGdiFont(const std::wstring& face, int pixelHeight, int weight) {
        handle = CreateFontW(
            -pixelHeight, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face.c_str());
    }
    ~ScopedGdiFont() {
        if (handle) DeleteObject(handle);
    }
    ScopedGdiFont(const ScopedGdiFont&) = delete;
    ScopedGdiFont& operator=(const ScopedGdiFont&) = delete;
};

struct ClearTypeTarget {
    HDC hdc = nullptr;
    std::uint32_t* pixels = nullptr;
    int bufW = 0;
    int bufH = 0;
    int offsetX = 0;
    int offsetY = 0;
    float alphaScale = 1.0f;

    void Draw(HFONT hFont, ColorArgb color, const wchar_t* text, const RectI& rect, UINT alignFlags) const {
        if (!hdc || !pixels || !hFont || !text || text[0] == L'\0') return;

        RECT rc{
            rect.x + offsetX,
            rect.y + offsetY,
            rect.x + rect.w + offsetX,
            rect.y + rect.h + offsetY
        };

        const int x0 = (std::max)(0, static_cast<int>(rc.left));
        const int y0 = (std::max)(0, static_cast<int>(rc.top));
        const int x1 = (std::min)(bufW, static_cast<int>(rc.right));
        const int y1 = (std::min)(bufH, static_cast<int>(rc.bottom));
        if (x0 >= x1 || y0 >= y1) return;

        const int rw = x1 - x0;
        const int rh = y1 - y0;
        std::unique_ptr<std::uint32_t[]> before(new std::uint32_t[static_cast<std::size_t>(rw) * static_cast<std::size_t>(rh)]);
        for (int y = 0; y < rh; ++y) {
            std::memcpy(&before[static_cast<std::size_t>(y) * static_cast<std::size_t>(rw)],
                        &pixels[(y0 + y) * bufW + x0],
                        static_cast<std::size_t>(rw) * 4);
        }

        // Premultiply text RGB by effective text alpha so layered alpha compositing stays exact.
        const float fgAlphaF = std::clamp((static_cast<float>(color.a) / 255.0f) * alphaScale, 0.0f, 1.0f);
        const BYTE fgR = static_cast<BYTE>(std::lround(static_cast<float>(color.r) * fgAlphaF));
        const BYTE fgG = static_cast<BYTE>(std::lround(static_cast<float>(color.g) * fgAlphaF));
        const BYTE fgB = static_cast<BYTE>(std::lround(static_cast<float>(color.b) * fgAlphaF));
        const BYTE fgA = static_cast<BYTE>(std::lround(255.0f * fgAlphaF));

        HFONT oldFont = static_cast<HFONT>(SelectObject(hdc, hFont));
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(fgR, fgG, fgB));
        DrawTextW(hdc, text, -1, &rc, alignFlags | DT_NOPREFIX | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
        GdiFlush();

        // Restore/compute premultiplied alpha on ClearType-modified pixels (GDI zeroes top byte).
        for (int y = 0; y < rh; ++y) {
            std::uint32_t* row = &pixels[(y0 + y) * bufW + x0];
            const std::uint32_t* prevRow = &before[static_cast<std::size_t>(y) * static_cast<std::size_t>(rw)];
            for (int x = 0; x < rw; ++x) {
                const std::uint32_t cur = row[x];
                const std::uint32_t prev = prevRow[x];
                if (cur != prev) {
                    const int prevA = static_cast<int>(prev >> 24);
                    const int prevR = static_cast<int>((prev >> 16) & 0xFF);
                    const int prevG = static_cast<int>((prev >> 8) & 0xFF);
                    const int prevB = static_cast<int>(prev & 0xFF);

                    const int curR = static_cast<int>((cur >> 16) & 0xFF);
                    const int curG = static_cast<int>((cur >> 8) & 0xFF);
                    const int curB = static_cast<int>(cur & 0xFF);

                    // Estimate subpixel coverage from dominant channel delta toward foreground.
                    float cov = 0.0f;
                    const int dr = std::abs(static_cast<int>(fgR) - prevR);
                    const int dg = std::abs(static_cast<int>(fgG) - prevG);
                    const int db = std::abs(static_cast<int>(fgB) - prevB);
                    if (dr >= dg && dr >= db && dr > 4) {
                        cov = static_cast<float>(std::abs(curR - prevR)) / static_cast<float>(dr);
                    } else if (dg >= db && dg > 4) {
                        cov = static_cast<float>(std::abs(curG - prevG)) / static_cast<float>(dg);
                    } else if (db > 4) {
                        cov = static_cast<float>(std::abs(curB - prevB)) / static_cast<float>(db);
                    } else {
                        cov = 1.0f;
                    }
                    cov = std::clamp(cov, 0.0f, 1.0f);

                    const int blendedA = static_cast<int>(std::lround(
                        static_cast<float>(prevA) + static_cast<float>(static_cast<int>(fgA) - prevA) * cov));
                    const int maxRgb = (std::max)(curR, (std::max)(curG, curB));
                    const int finalA = std::clamp((std::max)(blendedA, (std::max)(prevA, maxRgb)), 0, 255);
                    row[x] = (static_cast<std::uint32_t>(finalA) << 24) | (cur & 0x00FFFFFFu);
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
    }

    g.Restore(saved);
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
        Gdiplus::Pen checkPen(Gdiplus::Color(static_cast<BYTE>(255 * alphaScale), 12, 16, 24),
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

// Phase 1: Anti-aliased GDI+ shapes, gradients, borders, progress bars, icons
void DrawVectorShapes(Gdiplus::Graphics& g, const WidgetLayout& l, const RenderState& st) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    const float alphaScale = std::clamp(static_cast<float>(st.config.opacityPct) / 100.0f, 0.35f, 1.0f);

    // 1. Toast or Expanded Panel shapes
    if (l.mode == PanelMode::Toast || l.mode == PanelMode::Expanded) {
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

        if (l.mode == PanelMode::Toast) {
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
        } else {
            // Theme switcher bar background + arrows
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

            // Pixel-aligned crisp 1px horizontal dividers
            const int divX1 = l.panelRect.x + S(12.0f, sc);
            const int divX2 = l.panelRect.x + l.panelRect.w - S(12.0f, sc);
            const int divY1 = l.panelRect.y + S(128.0f, sc);
            const int divY2 = l.panelRect.y + S(212.0f, sc);
            Gdiplus::Pen sepPen(ToGpColor(t.dividerColor, alphaScale), 1.0f);
            g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
            g.DrawLine(&sepPen, divX1, divY1, divX2, divY1);
            g.DrawLine(&sepPen, divX1, divY2, divX2, divY2);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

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
    }

    // 2. Main Widget Bar shapes
    {
        const float bx = static_cast<float>(l.pillRect.x);
        const float by = static_cast<float>(l.pillRect.y);
        const float bw = static_cast<float>(l.pillRect.w);
        const float bh = static_cast<float>(l.pillRect.h);
        const float rad = t.cornerRadius * sc;

        Gdiplus::GraphicsPath outerPath;
        AddRoundedRectPath(outerPath, bx, by, bw - 1.0f, bh - 1.0f, rad);
        Gdiplus::LinearGradientBrush bgBrush(
            Gdiplus::PointF(bx, by), Gdiplus::PointF(bx, by + bh),
            ToGpColor(t.bgTop, alphaScale), ToGpColor(t.bgBottom, alphaScale));
        g.FillPath(&bgBrush, &outerPath);

        if (rad >= 2.0f) {
            Gdiplus::Pen hiPen(Gdiplus::Color(static_cast<BYTE>(28.0f * alphaScale), 255, 255, 255), 1.0f);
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

        // Metric tiles, pixel-crisp vertical dividers & micro progress bars
        const int values[3] = {
            st.snapshot.ramPercent,
            st.snapshot.cpuPercent,
            st.snapshot.diskPercent
        };
        Gdiplus::Pen divPen(ToGpColor(t.dividerColor, alphaScale), 1.0f);

        for (int i = 0; i < 3; ++i) {
            const RectI& mr = l.metricRects[i];
            if (t.layout == LayoutStyle::Cards) {
                Gdiplus::GraphicsPath tp;
                const float tRad = (std::max)(2.0f * sc, (std::min)(rad - 3.0f * sc, 8.0f * sc));
                AddRoundedRectPath(tp, static_cast<float>(mr.x), static_cast<float>(mr.y),
                                   static_cast<float>(mr.w), static_cast<float>(mr.h), tRad);
                Gdiplus::SolidBrush tb(ToGpColor(t.tileBg, alphaScale));
                g.FillPath(&tb, &tp);
            } else if (t.showDividers && i < 2) {
                const int dx = mr.x + mr.w + S(2.0f, sc);
                const int padY = (t.layout == LayoutStyle::Compact) ? S(5.0f, sc) : S(6.0f, sc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeNone);
                g.DrawLine(&divPen, dx, mr.y + padY, dx, mr.y + mr.h - padY);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            }

            if (t.layout != LayoutStyle::Compact && t.showProgressBars) {
                const float barInset = (t.layout == LayoutStyle::Cards) ? 7.0f * sc : 9.0f * sc;
                const float barH = (std::max)(2.0f, std::round(3.0f * sc));
                const float barY = static_cast<float>(mr.y + mr.h) - barH - 3.0f * sc;
                DrawMicroProgressBar(g, static_cast<float>(mr.x) + barInset, barY,
                                     static_cast<float>(mr.w) - barInset * 2.0f, barH,
                                     values[i], MetricLevelColor(values[i], t, i == 0), t.barTrack, alphaScale);
            }
        }
    }
}

// Phase 2: Razor-sharp Native Windows ClearType text with exact premultiplied alpha
void DrawCrispClearTypeTexts(const ClearTypeTarget& ct, const WidgetLayout& l, const RenderState& st) {
    const float sc = l.scale;
    const Theme& t = st.theme;
    const std::wstring fontName = ResolveFontName(t.fontFamily);
    const int valWeight = t.boldValues ? FW_BOLD : FW_SEMIBOLD;

    ScopedGdiFont fTiny(fontName, (std::max)(10, S(10.0f, sc)), FW_BOLD);
    ScopedGdiFont fLabel(fontName, (std::max)(10, S(10.0f, sc)), FW_SEMIBOLD);
    ScopedGdiFont fBody(fontName, (std::max)(12, S(12.0f, sc)), FW_NORMAL);
    ScopedGdiFont fBodySemi(fontName, (std::max)(12, S(12.0f, sc)), FW_SEMIBOLD);
    ScopedGdiFont fCompactVal(fontName, (std::max)(13, S(13.0f, sc)), valWeight);
    ScopedGdiFont fVal(fontName, (std::max)(16, S(17.0f, sc)), valWeight);
    ScopedGdiFont fBig(fontName, (std::max)(24, S(25.0f, sc)), FW_BOLD);

    // 1. Toast or Expanded Panel texts
    if (l.mode == PanelMode::Toast) {
        const int tx = l.panelRect.x + S(19.0f, sc);
        const int tw = l.panelRect.w - S(34.0f, sc);
        ct.Draw(fBody.handle, t.labelColor, L"Memory released",
                {tx, l.panelRect.y + S(11.0f, sc), tw - S(16.0f, sc), S(18.0f, sc)}, DT_LEFT | DT_VCENTER);

        const std::wstring freedStr = FormatBytesHuman(st.lastClean.freedInUseBytes);
        ct.Draw(fBig.handle, t.textColor, freedStr.c_str(),
                {tx - 1, l.panelRect.y + S(30.0f, sc), tw, S(30.0f, sc)}, DT_LEFT | DT_VCENTER);

        wchar_t subBuf[128]{};
        if (st.lastClean.isElevated && st.lastClean.ntStandbyPurged) {
            const std::wstring cacheStr = FormatBytesCompact(st.lastClean.freedCacheBytes);
            std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  Standby -%ls",
                          st.lastClean.beforeRamPct, st.lastClean.afterRamPct, cacheStr.c_str());
        } else if (!st.lastClean.isElevated) {
            std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  %d procs (user mode)",
                          st.lastClean.beforeRamPct, st.lastClean.afterRamPct,
                          st.lastClean.trimmedProcessCount);
        } else {
            std::swprintf(subBuf, 128, L"RAM %d%% -> %d%%  |  %d procs trimmed",
                          st.lastClean.beforeRamPct, st.lastClean.afterRamPct,
                          st.lastClean.trimmedProcessCount);
        }
        ct.Draw(fBody.handle, t.textMuted, subBuf,
                {tx, l.panelRect.y + S(65.0f, sc), tw, S(18.0f, sc)}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
    } else if (l.mode == PanelMode::Expanded) {
        // Active skin title
        RectI nameRect{
            l.themePrevRect.x + l.themePrevRect.w + S(4.0f, sc),
            l.themeBarRect.y,
            l.themeNextRect.x - (l.themePrevRect.x + l.themePrevRect.w) - S(8.0f, sc),
            l.themeBarRect.h
        };
        ct.Draw(fBodySemi.handle, t.textColor, t.name.c_str(), nameRect, DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);

        const int padX = l.panelRect.x + S(12.0f, sc);
        const int innerW = l.panelRect.w - S(24.0f, sc);
        int curY = l.themeBarRect.y + l.themeBarRect.h + S(9.0f, sc);

        // Memory header
        const int hdrH = S(14.0f, sc);
        ct.Draw(fTiny.handle, t.accent, L"MEMORY", {padX, curY, innerW / 2, hdrH}, DT_LEFT | DT_VCENTER);
        ct.Draw(fTiny.handle, st.isElevated ? t.okColor : t.warnColor,
                st.isElevated ? L"ADMIN" : L"USER MODE",
                {padX + innerW / 2, curY, innerW - innerW / 2, hdrH}, DT_RIGHT | DT_VCENTER);
        curY += S(17.0f, sc);

        const int rowH = S(17.0f, sc);
        auto drawStatRow = [&](const wchar_t* k, const std::wstring& v) {
            ct.Draw(fBody.handle, t.labelColor, k, {padX, curY, innerW * 45 / 100, rowH}, DT_LEFT | DT_VCENTER);
            ct.Draw(fBody.handle, t.textColor, v.c_str(), {padX + innerW * 40 / 100, curY, innerW * 60 / 100, rowH}, DT_RIGHT | DT_VCENTER);
            curY += rowH;
        };

        drawStatRow(L"Physical", FormatBytesHuman(st.snapshot.usedPhysBytes) + L" / " +
                                     FormatBytesHuman(st.snapshot.totalPhysBytes));
        drawStatRow(L"Commit", FormatBytesHuman(st.snapshot.commitTotalBytes) + L" / " +
                                   FormatBytesHuman(st.snapshot.commitLimitBytes));
        drawStatRow(L"Kernel NP / P", FormatBytesCompact(st.snapshot.kernelNonpagedBytes) + L" / " +
                                          FormatBytesCompact(st.snapshot.kernelPagedBytes));
        drawStatRow(L"System Cache", FormatBytesCompact(st.snapshot.systemCacheBytes));

        // Top Processes section
        curY = l.panelRect.y + S(133.0f, sc);
        ct.Draw(fTiny.handle, t.accent, L"TOP PROCESSES", {padX, curY, innerW, hdrH}, DT_LEFT | DT_VCENTER);
        curY += S(16.0f, sc);

        const int procRowH = S(15.5f, sc);
        const int memColW = S(64.0f, sc);
        for (std::size_t i = 0; i < 4; ++i) {
            if (i < st.snapshot.topProcesses.size()) {
                const auto& p = st.snapshot.topProcesses[i];
                std::wstring name = p.displayName;
                if (p.instanceCount > 1) {
                    wchar_t cnt[16]{};
                    std::swprintf(cnt, 16, L" (%d)", p.instanceCount);
                    name += cnt;
                }
                ct.Draw(fBody.handle, t.textColor, name.c_str(),
                        {padX, curY, innerW - memColW - S(6.0f, sc), procRowH}, DT_LEFT | DT_VCENTER | DT_END_ELLIPSIS);
                const std::wstring mem = FormatBytesCompact(p.workingSetBytes);
                ct.Draw(fBody.handle, t.labelColor, mem.c_str(),
                        {padX + innerW - memColW, curY, memColW, procRowH}, DT_RIGHT | DT_VCENTER);
            }
            curY += procRowH;
        }

        // Checkboxes text
        auto drawChkText = [&](const RectI& r, const wchar_t* label, const wchar_t* badge) {
            const int leftOff = S(24.0f, sc);
            const int badgeW = badge ? S(54.0f, sc) : 0;
            ct.Draw(fBody.handle, t.textColor, label,
                    {r.x + leftOff, r.y, r.w - leftOff - badgeW - S(4.0f, sc), r.h}, DT_LEFT | DT_VCENTER);
            if (badge) {
                ct.Draw(fBody.handle, t.warnColor, badge,
                        {r.x + r.w - badgeW - S(4.0f, sc), r.y, badgeW, r.h}, DT_RIGHT | DT_VCENTER);
            }
        };
        drawChkText(l.chkWorkingSetRect, L"Trim Working Sets", nullptr);
        drawChkText(l.chkStandbyRect, L"Purge Standby List", st.isElevated ? nullptr : L"(Admin)");
        drawChkText(l.chkModifiedRect, L"Flush Modified Pages", st.isElevated ? nullptr : L"(Admin)");

        // Bottom action chip labels
        ct.Draw(fBodySemi.handle, st.config.alwaysOnTop ? t.textColor : t.labelColor,
                L"Top", l.btnTopmostRect, DT_CENTER | DT_VCENTER);
        wchar_t autoLabel[24]{};
        std::swprintf(autoLabel, 24, L"Auto %d%%", st.config.autoCleanThresholdPct);
        ct.Draw(fBodySemi.handle, st.config.autoCleanEnabled ? t.textColor : t.labelColor,
                autoLabel, l.btnAutoCleanRect, DT_CENTER | DT_VCENTER);
        ct.Draw(fBodySemi.handle, st.isElevated ? t.textColor : t.labelColor,
                st.isElevated ? L"Admin" : L"Elevate", l.btnAdminRect, DT_CENTER | DT_VCENTER);
        ct.Draw(fBodySemi.handle, t.textColor,
                L"Exit", l.btnExitRect, DT_CENTER | DT_VCENTER);
    }

    // 2. Main Widget Bar metric texts
    const wchar_t* labels[3] = {
        L"RAM",
        L"CPU",
        (t.layout == LayoutStyle::Compact) ? L"DSK" : L"DISK"
    };
    const int values[3] = {
        st.snapshot.ramPercent,
        st.snapshot.cpuPercent,
        st.snapshot.diskPercent
    };

    for (int i = 0; i < 3; ++i) {
        const RectI& mr = l.metricRects[i];
        wchar_t valBuf[16]{};
        std::swprintf(valBuf, 16, L"%d%%", values[i]);
        const ColorArgb valCol = ValueTextColor(values[i], t, i == 0);

        if (t.layout == LayoutStyle::Compact) {
            const int lblW = mr.w * 46 / 100;
            ct.Draw(fTiny.handle, t.labelColor, labels[i],
                    {mr.x + S(2.0f, sc), mr.y, lblW, mr.h}, DT_LEFT | DT_VCENTER);
            ct.Draw(fCompactVal.handle, valCol, valBuf,
                    {mr.x + lblW - S(2.0f, sc), mr.y, mr.w - lblW, mr.h}, DT_RIGHT | DT_VCENTER);
        } else {
            const int lblY = mr.y + (t.showProgressBars ? S(2.0f, sc) : S(4.0f, sc));
            const int lblH = S(12.0f, sc);
            const int valY = mr.y + (t.showProgressBars ? S(13.0f, sc) : S(16.0f, sc));
            const int valH = S(19.0f, sc);
            ct.Draw(fLabel.handle, t.labelColor, labels[i],
                    {mr.x, lblY, mr.w, lblH}, DT_CENTER | DT_VCENTER);
            ct.Draw(fVal.handle, valCol, valBuf,
                    {mr.x, valY, mr.w, valH}, DT_CENTER | DT_VCENTER);
        }
    }
}

bool GetPngEncoderClsid(CLSID& outClsid) {
    UINT num = 0;
    UINT size = 0;
    Gdiplus::GetImageEncodersSize(&num, &size);
    if (size == 0) return false;

    std::unique_ptr<BYTE[]> buf(new BYTE[size]);
    auto* codecs = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.get());
    if (Gdiplus::GetImageEncoders(num, size, codecs) != Gdiplus::Ok) return false;

    for (UINT i = 0; i < num; ++i) {
        if (codecs[i].MimeType && std::wcscmp(codecs[i].MimeType, L"image/png") == 0) {
            outClsid = codecs[i].Clsid;
            return true;
        }
    }
    return false;
}

} // namespace

WidgetLayout ComputeWidgetLayout(float dpiScale, PanelMode mode, bool openBelow, const Theme& theme) {
    WidgetLayout l{};
    l.scale = dpiScale;
    l.mode = mode;
    l.layoutStyle = theme.layout;
    l.openBelow = openBelow;

    constexpr float kLogicalW = 284.0f;
    const float kPillH = (theme.layout == LayoutStyle::Compact)
                             ? 34.0f
                             : ((theme.layout == LayoutStyle::Cards) ? 52.0f : 50.0f);
    constexpr float kGap = 6.0f;
    constexpr float kToastH = 94.0f;
    constexpr float kExpandedH = 332.0f;

    const int pad = S(2.0f, dpiScale);
    const int contentW = S(kLogicalW, dpiScale);
    const int pillH = S(kPillH, dpiScale);
    const int gap = S(kGap, dpiScale);

    int panelH = 0;
    if (mode == PanelMode::Toast) panelH = S(kToastH, dpiScale);
    else if (mode == PanelMode::Expanded) panelH = S(kExpandedH, dpiScale);

    l.winW = contentW + pad * 2;
    l.winH = pillH + pad * 2 + (panelH > 0 ? (panelH + gap) : 0);

    if (panelH > 0 && !openBelow) {
        l.panelRect = {pad, pad, contentW, panelH};
        l.pillOffsetY = pad + panelH + gap;
    } else {
        l.pillOffsetY = pad;
        if (panelH > 0) {
            l.panelRect = {pad, pad + pillH + gap, contentW, panelH};
        }
    }

    l.pillRect = {pad, l.pillOffsetY, contentW, pillH};

    const int innerPad = S(6.0f, dpiScale);
    const int elemGap = S(4.0f, dpiScale);
    const int innerY = l.pillRect.y + innerPad;
    const int innerH = pillH - innerPad * 2;

    const int cleanW = (theme.layout == LayoutStyle::Compact) ? S(28.0f, dpiScale) : S(38.0f, dpiScale);
    const int chevW = (theme.layout == LayoutStyle::Compact) ? S(22.0f, dpiScale) : S(24.0f, dpiScale);

    const int leftEdge = l.pillRect.x + innerPad;
    const int rightEdge = l.pillRect.x + contentW - innerPad;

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

    const int availMetricsW = (std::max)(30, metricsEndX - metricsStartX - elemGap * 2);
    const int mW = availMetricsW / 3;
    for (int i = 0; i < 3; ++i) {
        const int x = metricsStartX + i * (mW + elemGap);
        const int w = (i == 2) ? (metricsEndX - x) : mW;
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

        const int rowH = S(22.0f, dpiScale);
        const int chkBaseY = l.panelRect.y + S(218.0f, dpiScale);

        l.chkWorkingSetRect = {px, chkBaseY, pw, rowH};
        l.chkStandbyRect = {px, chkBaseY + rowH + S(2.0f, dpiScale), pw, rowH};
        l.chkModifiedRect = {px, chkBaseY + (rowH + S(2.0f, dpiScale)) * 2, pw, rowH};

        const int btnY = l.panelRect.y + l.panelRect.h - S(34.0f, dpiScale);
        const int btnH = S(24.0f, dpiScale);
        const int btnGap = S(5.0f, dpiScale);
        const int btnW = (pw - btnGap * 3) / 4;

        l.btnTopmostRect = {px, btnY, btnW, btnH};
        l.btnAutoCleanRect = {px + (btnW + btnGap), btnY, btnW, btnH};
        l.btnAdminRect = {px + (btnW + btnGap) * 2, btnY, btnW, btnH};
        l.btnExitRect = {px + (btnW + btnGap) * 3, btnY, pw - (btnW + btnGap) * 3, btnH};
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
        if (l.chkWorkingSetRect.Contains(x, y)) return HitZone::ToggleWorkingSet;
        if (l.chkStandbyRect.Contains(x, y)) return HitZone::ToggleStandby;
        if (l.chkModifiedRect.Contains(x, y)) return HitZone::ToggleModified;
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

WidgetRenderer::WidgetRenderer() {
    Gdiplus::GdiplusStartupInput input;
    if (Gdiplus::GdiplusStartup(&gdiplusToken_, &input, nullptr) == Gdiplus::Ok) {
        gdiplusReady_ = true;
    }
}

WidgetRenderer::~WidgetRenderer() {
    ReleaseBackBuffer();
    if (gdiplusReady_) {
        Gdiplus::GdiplusShutdown(gdiplusToken_);
        gdiplusReady_ = false;
    }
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

    ClearTypeTarget ct{};
    ct.hdc = memDc_;
    ct.pixels = static_cast<std::uint32_t*>(dibBits_);
    ct.bufW = l.winW;
    ct.bufH = l.winH;
    ct.offsetX = 0;
    ct.offsetY = 0;
    ct.alphaScale = std::clamp(static_cast<float>(st.config.opacityPct) / 100.0f, 0.35f, 1.0f);
    DrawCrispClearTypeTexts(ct, l, st);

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

bool WidgetRenderer::RenderToPngFile(const wchar_t* pngPath, const WidgetLayout& l,
                                     const RenderState& st, ColorArgb backdropColor) {
    if (!gdiplusReady_ || !pngPath || l.winW <= 0 || l.winH <= 0) return false;

    const int margin = 14;
    const int fullW = l.winW + margin * 2;
    const int fullH = l.winH + margin * 2;

    HDC screenDc = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screenDc);
    ReleaseDC(nullptr, screenDc);
    if (!dc) return false;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = fullW;
    bmi.bmiHeader.biHeight = -fullH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(dc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) {
        DeleteDC(dc);
        return false;
    }
    HBITMAP oldBmp = static_cast<HBITMAP>(SelectObject(dc, bmp));
    std::memset(bits, 0, static_cast<std::size_t>(fullW) * static_cast<std::size_t>(fullH) * 4);

    {
        Gdiplus::Bitmap surface(fullW, fullH, fullW * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
        Gdiplus::Graphics g(&surface);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeDefault);
        g.Clear(ToGpColor(backdropColor, 1.0f));
        g.TranslateTransform(static_cast<float>(margin), static_cast<float>(margin));
        DrawVectorShapes(g, l, st);
    }

    ClearTypeTarget ct{};
    ct.hdc = dc;
    ct.pixels = static_cast<std::uint32_t*>(bits);
    ct.bufW = fullW;
    ct.bufH = fullH;
    ct.offsetX = margin;
    ct.offsetY = margin;
    ct.alphaScale = std::clamp(static_cast<float>(st.config.opacityPct) / 100.0f, 0.35f, 1.0f);
    DrawCrispClearTypeTexts(ct, l, st);

    bool ok = false;
    CLSID pngClsid{};
    if (GetPngEncoderClsid(pngClsid)) {
        Gdiplus::Bitmap outBmp(fullW, fullH, fullW * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(bits));
        ok = (outBmp.Save(pngPath, &pngClsid, nullptr) == Gdiplus::Ok);
    }

    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
    return ok;
}

HICON WidgetRenderer::CreateTrayIcon(int ramPercent, const Theme& theme) const {
    if (!gdiplusReady_) return nullptr;

    const int sz = (std::max)(16, GetSystemMetrics(SM_CXSMICON));
    Gdiplus::Bitmap bmp(sz, sz, PixelFormat32bppPARGB);
    Gdiplus::Graphics g(&bmp);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

    const ColorArgb ringCol = (ramPercent >= 75) ? MetricLevelColor(ramPercent, theme, true) : theme.accent;
    Gdiplus::GraphicsPath bgPath;
    AddRoundedRectPath(bgPath, 1.0f, 1.0f, static_cast<float>(sz - 2), static_cast<float>(sz - 2),
                       static_cast<float>(sz) * 0.28f);
    Gdiplus::SolidBrush bg(WithAlpha(theme.bgTop, 255));
    Gdiplus::Pen border(ToGpColor(ringCol), (std::max)(1.2f, static_cast<float>(sz) * 0.1f));
    g.FillPath(&bg, &bgPath);
    g.DrawPath(&border, &bgPath);

    const std::wstring fontName = ResolveFontName(theme.fontFamily);
    Gdiplus::FontFamily ff(fontName.c_str());
    Gdiplus::Font f(&ff, static_cast<float>(sz) * 0.52f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::SolidBrush tb(ToGpColor(theme.textColor));
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    wchar_t txt[8]{};
    const int clamped = std::clamp(ramPercent, 0, 99);
    std::swprintf(txt, 8, L"%d", clamped);
    g.DrawString(txt, -1, &f, Gdiplus::RectF(0.0f, 0.5f, static_cast<float>(sz), static_cast<float>(sz)),
                 &sf, &tb);

    HICON hIcon = nullptr;
    bmp.GetHICON(&hIcon);
    return hIcon;
}

} // namespace ramrocket
