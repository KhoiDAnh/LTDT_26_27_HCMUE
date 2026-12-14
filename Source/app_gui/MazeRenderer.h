// Source/app_gui/MazeRenderer.h
// Person D - Renderer: turns one visualization::Frame into pixels.
//
// The split of work (see docs/Q&A.md):
//   * visualization::Renderer::buildFrame (Source/src/Visualization.cpp) decides
//     the STATE of every cell from A's maze, B's graph and C's Dijkstra result.
//   * This file only decides how a state LOOKS (colour, digit, S/E disc).
// So the UI never changes the algorithm, and the algorithm never knows about
// the UI.
#pragma once

#include "GdiplusInc.h"

#include "Visualization.h"

namespace gui {

    // Where the grid sits on screen. Computed once per paint, re-used for
    // mouse hit-testing (click a cell to edit the maze).
    struct MazeLayout {
        float x = 0, y = 0;   // top-left of cell (0,0)
        float cell = 0;       // pixel size of one cell
        int rows = 0, cols = 0;

        bool valid() const { return rows > 0 && cols > 0 && cell > 0; }
        Gdiplus::RectF cellRect(int r, int c) const;
        Gdiplus::RectF bounds() const;
        // Pixel -> (row, col). Returns false when outside the grid.
        bool hitTest(int px, int py, int& row, int& col) const;
    };

    // Fit a rows x cols grid, centred, inside `area`.
    MazeLayout computeLayout(const Gdiplus::RectF& area, int rows, int cols);

    // Step 1: walls, floor and weighted cells (+ the faint grid lines).
    void drawMaze(Gdiplus::Graphics& g, const visualization::Frame& frame, const MazeLayout& L);
    // Step 2: cells Dijkstra has finalised so far (orange).
    void drawVisited(Gdiplus::Graphics& g, const visualization::Frame& frame, const MazeLayout& L);
    // Step 3: the shortest path (green) rebuilt from parent[] by C.
    void drawPath(Gdiplus::Graphics& g, const visualization::Frame& frame, const MazeLayout& L);
    // Step 4: the weight digits and the Start (S) / Goal (E) markers on top.
    void drawLabels(Gdiplus::Graphics& g, const visualization::Frame& frame, const MazeLayout& L,
                    const Gdiplus::FontFamily* family);

    // All four steps, in order.
    void drawFrame(Gdiplus::Graphics& g, const visualization::Frame& frame, const MazeLayout& L,
                   const Gdiplus::FontFamily* family);

}  // namespace gui
