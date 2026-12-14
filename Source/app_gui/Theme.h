// Source/app_gui/Theme.h
// Person D - colours and sizes of the window ("dark" theme).
//
// Every colour of the UI lives here so the look can be changed in one place.
// The cell colours map 1:1 onto visualization::CellState.
#pragma once

#include "GdiplusInc.h"

#include "Visualization.h"

namespace gui {
namespace theme {

    // 0xRRGGBB (+ optional alpha) -> Gdiplus::Color
    inline Gdiplus::Color rgb(unsigned hex, BYTE alpha = 255) {
        return Gdiplus::Color(alpha, (BYTE)((hex >> 16) & 0xFF), (BYTE)((hex >> 8) & 0xFF),
                              (BYTE)(hex & 0xFF));
    }

    // ---- page ----
    const unsigned kBackground = 0x0f0f1a;
    const unsigned kSurface    = 0x181825;   // panels / cards
    const unsigned kBorder     = 0x24243a;   // 1px panel border
    const unsigned kText       = 0xe2e8f0;
    const unsigned kTextMuted  = 0x8892a8;
    const unsigned kTextDim    = 0x4a5168;
    const unsigned kInputBg    = 0x141825;
    const unsigned kTrack      = 0x252535;   // slider / toggle track
    const unsigned kAccent     = 0x6366f1;   // slider knob, toggle on

    // ---- buttons ----
    const unsigned kBtnPrimary   = 0x6366f1; // Generate
    const unsigned kBtnSecondary = 0x475569; // Load
    const unsigned kBtnSuccess   = 0x10b981; // Run
    const unsigned kBtnWarning   = 0xf59e0b; // Animate
    const unsigned kBtnDanger    = 0xef4444; // Reset
    const unsigned kBtnInfo      = 0x06b6d4; // Random S/E

    // ---- stats ----
    const unsigned kYes = 0x34d399;
    const unsigned kNo  = 0xf87171;

    // ---- maze cells ----
    const unsigned kCellWall     = 0x1a1a2e;
    const unsigned kCellFloor    = 0xf0f4f8;
    const unsigned kCellWeighted = 0xb3c6ff;
    const unsigned kCellVisited  = 0xffb74d;
    const unsigned kCellPath     = 0x00e676;
    const unsigned kCellStart    = 0xff1744;
    const unsigned kCellGoal     = 0x448aff;
    const unsigned kCellDigit    = 0x3b3f8f; // weight digit drawn on a cell

    inline unsigned cellColor(visualization::CellState s) {
        using visualization::CellState;
        switch (s) {
            case CellState::Wall:     return kCellWall;
            case CellState::Floor:    return kCellFloor;
            case CellState::Weighted: return kCellWeighted;
            case CellState::Visited:  return kCellVisited;
            case CellState::Path:     return kCellPath;
            case CellState::Start:    return kCellFloor;  // drawn as a red disc on top
            case CellState::Goal:     return kCellFloor;  // drawn as a blue disc on top
        }
        return kCellFloor;
    }

    // ---- metrics (logical pixels at 96 DPI; multiplied by the DPI scale) ----
    const float kMaxContentWidth = 960.0f;
    const float kPagePad         = 16.0f;
    const float kGap             = 14.0f;  // vertical gap between blocks
    const float kRadius          = 10.0f;  // panel corner radius
    const float kBtnRadius       = 6.0f;
    const float kBtnHeight       = 30.0f;

}  // namespace theme
}  // namespace gui
