// Source/app_gui/Widgets.cpp
// Person D - painting of the hand-drawn controls. See Widgets.h.

#include "Widgets.h"

#include "Theme.h"

using namespace Gdiplus;

namespace gui {

namespace {

    std::unique_ptr<FontFamily> pickFamily(const wchar_t* const* names, int count) {
        for (int i = 0; i < count; ++i) {
            std::unique_ptr<FontFamily> f(new FontFamily(names[i]));
            if (f->IsAvailable()) {
                return f;
            }
        }
        return nullptr;
    }

    std::unique_ptr<Font> makeFont(const FontFamily* fam, float px, int style) {
        if (!fam) {
            return nullptr;
        }
        return std::unique_ptr<Font>(new Font(fam, px, style, UnitPixel));
    }

}  // namespace

// ---------------------------------------------------------------- fonts ----

void Fonts::create(float dpiScale) {
    scale = dpiScale;
    const wchar_t* ui[] = {L"Segoe UI", L"Tahoma", L"Arial"};
    const wchar_t* icons[] = {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"};
    const wchar_t* mono[] = {L"Consolas", L"Courier New"};
    uiFamily = pickFamily(ui, 3);
    iconFamily = pickFamily(icons, 2);
    monoFamily = pickFamily(mono, 2);
    if (!uiFamily) {
        uiFamily.reset(FontFamily::GenericSansSerif()->Clone());
    }
    if (!monoFamily) {
        monoFamily.reset(FontFamily::GenericMonospace()->Clone());
    }

    const float s = dpiScale;
    title     = makeFont(uiFamily.get(), 22.0f * s, FontStyleBold);
    subtitle  = makeFont(uiFamily.get(), 12.5f * s, FontStyleRegular);
    button    = makeFont(uiFamily.get(), 12.5f * s, FontStyleBold);
    icon      = makeFont(iconFamily.get(), 12.0f * s, FontStyleRegular);
    label     = makeFont(uiFamily.get(), 12.5f * s, FontStyleRegular);
    legend    = makeFont(uiFamily.get(), 11.5f * s, FontStyleRegular);
    statLabel = makeFont(uiFamily.get(), 10.0f * s, FontStyleBold);
    statValue = makeFont(monoFamily.get(), 16.0f * s, FontStyleBold);
    footer    = makeFont(uiFamily.get(), 11.5f * s, FontStyleRegular);
}

// --------------------------------------------------------------- shapes ----

unsigned shade(unsigned hex, float amount) {
    int r = (hex >> 16) & 0xFF, g = (hex >> 8) & 0xFF, b = hex & 0xFF;
    auto f = [amount](int c) {
        float v = amount >= 0 ? c + (255 - c) * amount : c * (1.0f + amount);
        if (v < 0) v = 0;
        if (v > 255) v = 255;
        return (int)(v + 0.5f);
    };
    return ((unsigned)f(r) << 16) | ((unsigned)f(g) << 8) | (unsigned)f(b);
}

void addRoundRect(GraphicsPath& path, const RectF& r, float radius) {
    float d = radius * 2.0f;
    if (d > r.Width) d = r.Width;
    if (d > r.Height) d = r.Height;
    if (d <= 0.5f) {
        path.AddRectangle(r);
        return;
    }
    path.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y, d, d, 270.0f, 90.0f);
    path.AddArc(r.X + r.Width - d, r.Y + r.Height - d, d, d, 0.0f, 90.0f);
    path.AddArc(r.X, r.Y + r.Height - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void fillRoundRect(Graphics& g, const RectF& r, float radius, const Color& color) {
    GraphicsPath p;
    addRoundRect(p, r, radius);
    SolidBrush b(color);
    g.FillPath(&b, &p);
}

void strokeRoundRect(Graphics& g, const RectF& r, float radius, const Color& color,
                     float width) {
    GraphicsPath p;
    addRoundRect(p, r, radius);
    Pen pen(color, width);
    g.DrawPath(&pen, &p);
}

void drawPanel(Graphics& g, const RectF& r, float radius, float scale) {
    // Soft drop shadow: a few translucent layers growing outwards.
    for (int i = 4; i >= 1; --i) {
        const float grow = i * 2.0f * scale;
        RectF s(r.X - grow, r.Y - grow + 4.0f * scale, r.Width + 2 * grow, r.Height + 2 * grow);
        fillRoundRect(g, s, radius + grow, theme::rgb(0x000000, (BYTE)(14 - i * 2)));
    }
    fillRoundRect(g, r, radius, theme::rgb(theme::kSurface));
    RectF b(r.X + 0.5f, r.Y + 0.5f, r.Width - 1.0f, r.Height - 1.0f);
    strokeRoundRect(g, b, radius, theme::rgb(theme::kBorder), 1.0f);
}

// ----------------------------------------------------------------- text ----

float measureText(Graphics& g, const std::wstring& text, const Font* font) {
    if (!font || text.empty()) {
        return 0.0f;
    }
    RectF box;
    StringFormat fmt(StringFormat::GenericTypographic());
    fmt.SetFormatFlags(fmt.GetFormatFlags() | StringFormatFlagsMeasureTrailingSpaces);
    g.MeasureString(text.c_str(), (INT)text.size(), font, PointF(0, 0), &fmt, &box);
    return box.Width;
}

void drawText(Graphics& g, const std::wstring& text, const Font* font, const Color& color,
              const RectF& r, int align) {
    if (!font || text.empty()) {
        return;
    }
    StringFormat fmt;
    fmt.SetAlignment(align == 1 ? StringAlignmentCenter
                                : (align == 2 ? StringAlignmentFar : StringAlignmentNear));
    fmt.SetLineAlignment(StringAlignmentCenter);
    fmt.SetFormatFlags(StringFormatFlagsNoWrap);
    fmt.SetTrimming(StringTrimmingNone);
    SolidBrush b(color);
    g.DrawString(text.c_str(), (INT)text.size(), font, r, &fmt, &b);
}

// ------------------------------------------------------------- controls ----

float buttonWidth(Graphics& g, const Fonts& f, const std::wstring& text) {
    const float s = f.scale;
    float w = 13.0f * s * 2 + measureText(g, text, f.button.get());
    if (f.hasIcons()) {
        w += 14.0f * s + 6.0f * s;
    }
    return w;
}

void drawButton(Graphics& g, const Fonts& f, const RectF& r, unsigned baseColor,
                wchar_t iconGlyph, const std::wstring& text, WidgetState state) {
    const float s = f.scale;
    unsigned color = baseColor;
    RectF box = r;
    if (state == WidgetState::Hover) {
        color = shade(baseColor, 0.15f);
        box.Y -= 1.0f * s;  // "lift" like the CSS translateY(-1px)
    } else if (state == WidgetState::Pressed) {
        color = shade(baseColor, -0.12f);
        box.Inflate(-0.6f * s, -0.6f * s);
    }
    const BYTE alpha = (state == WidgetState::Disabled) ? 90 : 255;

    // shadow
    if (state != WidgetState::Disabled) {
        RectF sh(box.X, box.Y + 2.0f * s, box.Width, box.Height);
        fillRoundRect(g, sh, theme::kBtnRadius * s, theme::rgb(0x000000, 50));
    }
    fillRoundRect(g, box, theme::kBtnRadius * s, theme::rgb(color, alpha));
    // a faint top highlight for depth
    {
        RectF hi(box.X, box.Y, box.Width, box.Height / 2.0f);
        GraphicsPath p;
        addRoundRect(p, box, theme::kBtnRadius * s);
        Region clip(&p);
        Region old;
        g.GetClip(&old);
        g.SetClip(&clip, CombineModeIntersect);
        SolidBrush hb(theme::rgb(0xffffff, state == WidgetState::Disabled ? 6 : 18));
        g.FillRectangle(&hb, hi);
        g.SetClip(&old);
    }

    const Color fg = theme::rgb(0xffffff, state == WidgetState::Disabled ? 120 : 255);
    const float textW = measureText(g, text, f.button.get());
    const float iconW = f.hasIcons() ? 14.0f * s : 0.0f;
    const float gap = f.hasIcons() ? 6.0f * s : 0.0f;
    float x = box.X + (box.Width - (iconW + gap + textW)) / 2.0f;
    if (f.hasIcons() && iconGlyph) {
        std::wstring ic(1, iconGlyph);
        drawText(g, ic, f.icon.get(), fg, RectF(x, box.Y, iconW, box.Height), 1);
    }
    x += iconW + gap;
    drawText(g, text, f.button.get(), fg, RectF(x - 1.0f * s, box.Y, textW + 4.0f * s, box.Height),
             0);
}

void drawSlider(Graphics& g, const RectF& r, float value01, WidgetState state, float scale) {
    if (value01 < 0) value01 = 0;
    if (value01 > 1) value01 = 1;
    const float trackH = 4.0f * scale;
    const float knobR = 7.0f * scale;
    const float x0 = r.X + knobR;
    const float x1 = r.X + r.Width - knobR;
    const float cy = r.Y + r.Height / 2.0f;
    RectF track(x0 - 2.0f * scale, cy - trackH / 2, (x1 - x0) + 4.0f * scale, trackH);
    fillRoundRect(g, track, trackH / 2, theme::rgb(theme::kTrack));
    const float kx = x0 + (x1 - x0) * value01;
    RectF filled(track.X, track.Y, kx - track.X, trackH);
    fillRoundRect(g, filled, trackH / 2, theme::rgb(theme::kAccent, 160));

    float rad = knobR;
    if (state == WidgetState::Hover || state == WidgetState::Pressed) {
        SolidBrush halo(theme::rgb(theme::kAccent, 60));
        g.FillEllipse(&halo, kx - rad - 4 * scale, cy - rad - 4 * scale, (rad + 4 * scale) * 2,
                      (rad + 4 * scale) * 2);
    }
    SolidBrush kb(theme::rgb(theme::kAccent));
    g.FillEllipse(&kb, kx - rad, cy - rad, rad * 2, rad * 2);
}

void drawToggle(Graphics& g, const RectF& r, bool on, WidgetState state, float scale) {
    unsigned track = on ? theme::kAccent : theme::kTrack;
    if (state == WidgetState::Hover) {
        track = shade(track, 0.12f);
    }
    fillRoundRect(g, r, r.Height / 2, theme::rgb(track));
    const float pad = 2.0f * scale;
    const float d = r.Height - 2 * pad;
    const float kx = on ? (r.X + r.Width - pad - d) : (r.X + pad);
    SolidBrush sh(theme::rgb(0x000000, 70));
    g.FillEllipse(&sh, kx, r.Y + pad + 1.0f * scale, d, d);
    SolidBrush kb(theme::rgb(0xffffff));
    g.FillEllipse(&kb, kx, r.Y + pad, d, d);
}

void drawNumberBox(Graphics& g, const Fonts& f, const RectF& r, const std::wstring& text,
                   bool focused, bool caretOn, WidgetState upState, WidgetState downState) {
    const float s = f.scale;
    fillRoundRect(g, r, 6.0f * s, theme::rgb(theme::kInputBg));
    RectF b(r.X + 0.5f, r.Y + 0.5f, r.Width - 1, r.Height - 1);
    strokeRoundRect(g, b, 6.0f * s,
                    focused ? theme::rgb(theme::kAccent) : theme::rgb(0xffffff, 22),
                    focused ? 1.5f : 1.0f);

    const float arrowW = 14.0f * s;
    RectF textR(r.X + 7.0f * s, r.Y, r.Width - arrowW - 9.0f * s, r.Height);
    drawText(g, text, f.label.get(), theme::rgb(theme::kText), textR, 0);
    if (focused && caretOn) {
        const float tw = measureText(g, text, f.label.get());
        Pen caret(theme::rgb(theme::kText), 1.0f * s);
        const float cx = textR.X + tw + 1.5f * s;
        g.DrawLine(&caret, cx, r.Y + 7.0f * s, cx, r.Y + r.Height - 7.0f * s);
    }

    // up / down chevrons
    const float ax = r.X + r.Width - arrowW - 2.0f * s;
    const float midY = r.Y + r.Height / 2;
    auto chevron = [&](bool up, WidgetState st) {
        const float cx = ax + arrowW / 2;
        const float cy = up ? (midY - 4.0f * s) : (midY + 4.0f * s);
        const float w = 3.5f * s, h = 2.2f * s;
        unsigned col = st == WidgetState::Hover || st == WidgetState::Pressed ? theme::kText
                                                                              : theme::kTextMuted;
        Pen p(theme::rgb(col), 1.4f * s);
        p.SetLineJoin(LineJoinRound);
        p.SetStartCap(LineCapRound);
        p.SetEndCap(LineCapRound);
        PointF pts[3];
        if (up) {
            pts[0] = PointF(cx - w, cy + h);
            pts[1] = PointF(cx, cy - h);
            pts[2] = PointF(cx + w, cy + h);
        } else {
            pts[0] = PointF(cx - w, cy - h);
            pts[1] = PointF(cx, cy + h);
            pts[2] = PointF(cx + w, cy - h);
        }
        g.DrawLines(&p, pts, 3);
    };
    chevron(true, upState);
    chevron(false, downState);
}

void drawStatCard(Graphics& g, const Fonts& f, const RectF& r, const std::wstring& label,
                  const std::wstring& value, unsigned valueColor) {
    const float s = f.scale;
    fillRoundRect(g, r, 6.0f * s, theme::rgb(theme::kSurface));
    RectF b(r.X + 0.5f, r.Y + 0.5f, r.Width - 1, r.Height - 1);
    strokeRoundRect(g, b, 6.0f * s, theme::rgb(theme::kBorder), 1.0f);

    const float padX = 12.0f * s;
    RectF lr(r.X + padX, r.Y + 7.0f * s, r.Width - 2 * padX, 14.0f * s);
    drawText(g, label, f.statLabel.get(), theme::rgb(theme::kTextDim), lr, 0);
    RectF vr(r.X + padX, r.Y + 21.0f * s, r.Width - 2 * padX, r.Height - 25.0f * s);
    drawText(g, value, f.statValue.get(), theme::rgb(valueColor), vr, 0);
}

}  // namespace gui
