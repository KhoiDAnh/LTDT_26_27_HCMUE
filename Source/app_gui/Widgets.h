// Source/app_gui/Widgets.h
// Person D - hand-drawn controls (buttons, slider, toggle, number box, cards).
//
// Native Win32 buttons cannot be coloured like the design, so every control is
// painted with GDI+ (anti-aliased, rounded) and hit-tested by main.cpp.
#pragma once

#include "GdiplusInc.h"

#include <memory>
#include <string>

namespace gui {

    // All fonts of the window, created once for the current DPI scale.
    struct Fonts {
        std::unique_ptr<Gdiplus::FontFamily> uiFamily;    // Segoe UI
        std::unique_ptr<Gdiplus::FontFamily> iconFamily;  // Segoe MDL2 Assets (may be missing)
        std::unique_ptr<Gdiplus::FontFamily> monoFamily;  // Consolas
        std::unique_ptr<Gdiplus::Font> title;
        std::unique_ptr<Gdiplus::Font> subtitle;
        std::unique_ptr<Gdiplus::Font> button;
        std::unique_ptr<Gdiplus::Font> icon;
        std::unique_ptr<Gdiplus::Font> label;
        std::unique_ptr<Gdiplus::Font> legend;
        std::unique_ptr<Gdiplus::Font> statLabel;
        std::unique_ptr<Gdiplus::Font> statValue;
        std::unique_ptr<Gdiplus::Font> footer;
        float scale = 1.0f;

        void create(float dpiScale);
        bool hasIcons() const { return icon != nullptr; }
    };

    enum class WidgetState { Normal, Hover, Pressed, Disabled };

    // ---- shapes ----
    void addRoundRect(Gdiplus::GraphicsPath& path, const Gdiplus::RectF& r, float radius);
    void fillRoundRect(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius,
                       const Gdiplus::Color& color);
    void strokeRoundRect(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius,
                         const Gdiplus::Color& color, float width);
    // A surface panel: rounded, soft shadow, 1px border.
    void drawPanel(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float radius, float scale);

    // ---- text ----
    float measureText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font* font);
    // align: 0 = left, 1 = centre, 2 = right. Always vertically centred in `r`.
    void drawText(Gdiplus::Graphics& g, const std::wstring& text, const Gdiplus::Font* font,
                  const Gdiplus::Color& color, const Gdiplus::RectF& r, int align = 0);

    // ---- controls ----
    // Width a button needs for this icon + text.
    float buttonWidth(Gdiplus::Graphics& g, const Fonts& f, const std::wstring& text);
    void drawButton(Gdiplus::Graphics& g, const Fonts& f, const Gdiplus::RectF& r,
                    unsigned baseColor, wchar_t iconGlyph, const std::wstring& text,
                    WidgetState state);

    // value01 in 0..1. `r` is the whole hit area; the track is centred in it.
    void drawSlider(Gdiplus::Graphics& g, const Gdiplus::RectF& r, float value01,
                    WidgetState state, float scale);

    // iOS style switch. `r` is the track (34 x 18 logical px).
    void drawToggle(Gdiplus::Graphics& g, const Gdiplus::RectF& r, bool on, WidgetState state,
                    float scale);

    // Small numeric input with up/down chevrons on the right side.
    void drawNumberBox(Gdiplus::Graphics& g, const Fonts& f, const Gdiplus::RectF& r,
                       const std::wstring& text, bool focused, bool caretOn,
                       WidgetState upState, WidgetState downState);

    // One "RESULT / COST / ..." card at the bottom.
    void drawStatCard(Gdiplus::Graphics& g, const Fonts& f, const Gdiplus::RectF& r,
                      const std::wstring& label, const std::wstring& value, unsigned valueColor);

    // Brighten (amount > 0) or darken (amount < 0) a 0xRRGGBB colour.
    unsigned shade(unsigned hex, float amount);

}  // namespace gui
