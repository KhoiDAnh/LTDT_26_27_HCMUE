// Source/app_gui/MazeRenderer.cpp
// Person D - see MazeRenderer.h.

#include "MazeRenderer.h"

#include <cmath>
#include <string>

#include "Theme.h"
#include "Widgets.h"

using namespace Gdiplus;
using visualization::Cell;
using visualization::CellState;
using visualization::Frame;

namespace gui {

namespace {

    const Cell& cellAt(const Frame& f, int r, int c) {
        return f.cells[static_cast<std::size_t>(c + r * f.cols)];
    }

    // Fill every cell whose state passes `pick` with its theme colour.
    template <class Pick>
    void fillCells(Graphics& g, const Frame& f, const MazeLayout& L, Pick pick) {
        const SmoothingMode oldMode = g.GetSmoothingMode();
        g.SetSmoothingMode(SmoothingModeNone);  // crisp, gap-free squares
        for (int r = 0; r < f.rows; ++r) {
            for (int c = 0; c < f.cols; ++c) {
                const Cell& cell = cellAt(f, r, c);
                if (!pick(cell.state)) {
                    continue;
                }
                SolidBrush b(theme::rgb(theme::cellColor(cell.state)));
                g.FillRectangle(&b, L.cellRect(r, c));
            }
        }
        g.SetSmoothingMode(oldMode);
    }

    void drawDisc(Graphics& g, const RectF& cell, unsigned color, const wchar_t* letter,
                  const FontFamily* family) {
        const float d = cell.Width * 0.82f;
        const float x = cell.X + (cell.Width - d) / 2.0f;
        const float y = cell.Y + (cell.Height - d) / 2.0f;
        SolidBrush glow(theme::rgb(color, 70));
        const float gpx = d * 0.12f;
        g.FillEllipse(&glow, x - gpx, y - gpx, d + 2 * gpx, d + 2 * gpx);
        SolidBrush b(theme::rgb(color));
        g.FillEllipse(&b, x, y, d, d);
        if (family && cell.Width >= 9.0f) {
            Font font(family, d * 0.62f, FontStyleBold, UnitPixel);
            StringFormat fmt;
            fmt.SetAlignment(StringAlignmentCenter);
            fmt.SetLineAlignment(StringAlignmentCenter);
            SolidBrush white(theme::rgb(0xffffff));
            RectF box(x, y + d * 0.03f, d, d);
            g.DrawString(letter, 1, &font, box, &fmt, &white);
        }
    }

}  // namespace

// ---------------------------------------------------------------- layout ----

RectF MazeLayout::cellRect(int r, int c) const {
    return RectF(x + c * cell, y + r * cell, cell, cell);
}

RectF MazeLayout::bounds() const {
    return RectF(x, y, cols * cell, rows * cell);
}

bool MazeLayout::hitTest(int px, int py, int& row, int& col) const {
    if (!valid()) {
        return false;
    }
    const float fx = (px - x) / cell;
    const float fy = (py - y) / cell;
    if (fx < 0 || fy < 0) {
        return false;
    }
    col = static_cast<int>(fx);
    row = static_cast<int>(fy);
    return row >= 0 && row < rows && col >= 0 && col < cols;
}

MazeLayout computeLayout(const RectF& area, int rows, int cols) {
    MazeLayout L;
    L.rows = rows;
    L.cols = cols;
    if (rows <= 0 || cols <= 0) {
        return L;
    }
    float cs = std::floor(std::min(area.Width / cols, area.Height / rows));
    if (cs < 2.0f) {
        cs = 2.0f;
    }
    if (cs > 40.0f) {
        cs = 40.0f;  // tiny mazes should not become giant tiles
    }
    L.cell = cs;
    L.x = std::floor(area.X + (area.Width - cs * cols) / 2.0f);
    L.y = std::floor(area.Y + (area.Height - cs * rows) / 2.0f);
    return L;
}

// ----------------------------------------------------------------- steps ----

void drawMaze(Graphics& g, const Frame& f, const MazeLayout& L) {
    if (!L.valid()) {
        return;
    }
    // Dark frame around the grid, like a wall border.
    const RectF b = L.bounds();
    const float pad = std::max(2.0f, L.cell * 0.5f);
    RectF frameRect(b.X - pad, b.Y - pad, b.Width + 2 * pad, b.Height + 2 * pad);
    fillRoundRect(g, frameRect, 6.0f, theme::rgb(theme::kCellWall));

    // Every cell first gets its "static" look: wall, floor or weighted.
    // Visited / Path cells are painted as floor here and recoloured by the
    // next steps, so each step really draws one layer.
    const SmoothingMode oldMode = g.GetSmoothingMode();
    g.SetSmoothingMode(SmoothingModeNone);
    for (int r = 0; r < f.rows; ++r) {
        for (int c = 0; c < f.cols; ++c) {
            const Cell& cell = cellAt(f, r, c);
            unsigned color;
            if (cell.state == CellState::Wall) {
                color = theme::kCellWall;
            } else if (cell.weight >= 2) {
                color = theme::kCellWeighted;
            } else {
                color = theme::kCellFloor;
            }
            SolidBrush brush(theme::rgb(color));
            g.FillRectangle(&brush, L.cellRect(r, c));
        }
    }
    g.SetSmoothingMode(oldMode);
}

void drawVisited(Graphics& g, const Frame& f, const MazeLayout& L) {
    if (!L.valid()) {
        return;
    }
    fillCells(g, f, L, [](CellState s) { return s == CellState::Visited; });
}

void drawPath(Graphics& g, const Frame& f, const MazeLayout& L) {
    if (!L.valid()) {
        return;
    }
    fillCells(g, f, L, [](CellState s) { return s == CellState::Path; });

    // Thin grid lines over the walkable area (drawn after all fills so they
    // separate floor, visited and path cells alike).
    if (L.cell >= 7.0f) {
        const SmoothingMode oldMode = g.GetSmoothingMode();
        g.SetSmoothingMode(SmoothingModeNone);
        Pen line(theme::rgb(0x0f172a, 28), 1.0f);
        const RectF b = L.bounds();
        for (int c = 1; c < f.cols; ++c) {
            const float x = L.x + c * L.cell;
            g.DrawLine(&line, x, b.Y, x, b.Y + b.Height);
        }
        for (int r = 1; r < f.rows; ++r) {
            const float y = L.y + r * L.cell;
            g.DrawLine(&line, b.X, y, b.X + b.Width, y);
        }
        g.SetSmoothingMode(oldMode);
    }
}

void drawLabels(Graphics& g, const Frame& f, const MazeLayout& L, const FontFamily* family) {
    if (!L.valid()) {
        return;
    }
    // Weight digits (cost 2..9), kept visible even on visited / path cells.
    if (family && L.cell >= 11.0f) {
        Font font(family, L.cell * 0.46f, FontStyleBold, UnitPixel);
        StringFormat fmt;
        fmt.SetAlignment(StringAlignmentCenter);
        fmt.SetLineAlignment(StringAlignmentCenter);
        SolidBrush ink(theme::rgb(theme::kCellDigit));
        SolidBrush inkOnColor(theme::rgb(0x1f2937, 200));
        for (int r = 0; r < f.rows; ++r) {
            for (int c = 0; c < f.cols; ++c) {
                const Cell& cell = cellAt(f, r, c);
                if (cell.weight < 2 || cell.state == CellState::Wall ||
                    cell.state == CellState::Start || cell.state == CellState::Goal) {
                    continue;
                }
                wchar_t digit[2] = {static_cast<wchar_t>(L'0' + cell.weight), 0};
                RectF box = L.cellRect(r, c);
                box.Y += L.cell * 0.03f;
                const bool plain = cell.state == CellState::Weighted;
                g.DrawString(digit, 1, &font, box, &fmt, plain ? &ink : &inkOnColor);
            }
        }
    }

    // Start / Goal discs on top of everything.
    if (f.startRow >= 0 && f.startCol >= 0) {
        drawDisc(g, L.cellRect(f.startRow, f.startCol), theme::kCellStart, L"S", family);
    }
    if (f.endRow >= 0 && f.endCol >= 0) {
        drawDisc(g, L.cellRect(f.endRow, f.endCol), theme::kCellGoal, L"E", family);
    }
}

void drawFrame(Graphics& g, const Frame& f, const MazeLayout& L, const FontFamily* family) {
    drawMaze(g, f, L);
    drawVisited(g, f, L);
    drawPath(g, f, L);
    drawLabels(g, f, L, family);
}

}  // namespace gui
