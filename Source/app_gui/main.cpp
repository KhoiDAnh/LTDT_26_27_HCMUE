// Source/app_gui/main.cpp
// Person D - "Dijkstra Maze Visualizer": the desktop window (Win32 + GDI+).
//
// Pipeline wired here, without re-implementing any algorithm:
//     A (Maze / Scenario) -> B (Graph) -> C (Dijkstra) -> D (Visualization)
//
//   * visualization::Renderer::buildFrame  (Source/src/Visualization.cpp)
//         decides the state of every cell for the current animation step.
//   * gui::drawMaze / drawVisited / drawPath / drawLabels  (MazeRenderer.*)
//         paint that frame.
//   * gui::Animator  (Animator.*)  = animateSearch: replays visitOrder + path.
//   * gui widgets   (Widgets.*)   = the hand-drawn buttons, slider, toggle...
//
// Mouse on the maze:  Click = place Start / Goal (per active button, auto-alternates),
//                     Right click = Goal,  Shift+Click = Start,  Ctrl+Click = Goal.
// Keyboard: G Generate, L Load, R Run, Esc Reset, S Random S/E, D Diagonal.

#include "GdiplusInc.h"

#include <windowsx.h>
#include <commdlg.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <cwctype>
#include <string>
#include <vector>

#include "Dijkstra.h"
#include "Graph.h"
#include "Maze.h"
#include "Scenario.h"
#include "Visualization.h"

#include "Animator.h"
#include "MazeRenderer.h"
#include "Theme.h"
#include "Widgets.h"

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

using namespace Gdiplus;
using Clock = std::chrono::steady_clock;

namespace {

    // ------------------------------------------------------------ controls ----

    enum class Ctl {
        None,
        Generate, Load, SizeBox, SizeUp, SizeDown, Speed,
        Run, Reset, RandomSE, PickStart, PickGoal, Diagonal,
        Maze
    };

    enum class PickTarget { Start, Goal };

    const UINT_PTR kAnimTimer = 1;
    const UINT_PTR kCaretTimer = 2;
    const int kMinSize = 5;
    const int kMaxSize = 101;

    struct Layout {
        RectF controls, legend, mazePanel, footer;
        RectF generate, load, run, reset, randomSE, pickStart, pickGoal;
        RectF sizeLabel, sizeBox, sizeUp, sizeDown;
        RectF speedLabel, speedTrack, speedValue;
        RectF diagToggle, diagHit;
        std::vector<RectF> dividers;
        RectF stats[6];
        gui::MazeLayout maze;
    };

    struct App {
        HWND hwnd = nullptr;
        ULONG_PTR gdiplusToken = 0;
        float scale = 1.0f;
        gui::Fonts fonts;
        Layout lay;

        // pipeline data
        Maze maze;
        graph::Graph g;
        dijkstra::Result result;
        bool hasResult = false;
        double searchMs = 0.0;

        // animation
        gui::Animator anim;
        Clock::time_point lastTick;
        bool animTimerOn = false;

        // controls
        int mazeSize = 21;
        std::wstring sizeText = L"21";
        bool sizeFocused = false;
        bool caretOn = true;
        int speed = 50;
        bool diagonal = false;

        // mouse
        Ctl hover = Ctl::None;
        Ctl pressed = Ctl::None;
        PickTarget pickTarget = PickTarget::Start;
        bool trackingLeave = false;

        // footer status line
        std::wstring status;
        unsigned statusColor = gui::theme::kTextDim;

        unsigned seedCounter = 0;
    } app;

    // ------------------------------------------------------------- helpers ----

    float S(float v) { return v * app.scale; }

    std::wstring widen(const std::string& s) {
        if (s.empty()) return std::wstring();
        UINT cp = CP_UTF8;
        int n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, s.c_str(), (int)s.size(), nullptr, 0);
        if (n <= 0) {
            cp = CP_ACP;
            n = MultiByteToWideChar(cp, 0, s.c_str(), (int)s.size(), nullptr, 0);
        }
        std::wstring w(n, L'\0');
        MultiByteToWideChar(cp, 0, s.c_str(), (int)s.size(), &w[0], n);
        return w;
    }

    void invalidate() {
        if (app.hwnd) InvalidateRect(app.hwnd, nullptr, FALSE);
    }

    void setStatus(const std::wstring& text, unsigned color = gui::theme::kTextMuted) {
        app.status = text;
        app.statusColor = color;
    }

    unsigned nextSeed() {
        return static_cast<unsigned>(GetTickCount()) * 2654435761u + (++app.seedCounter) * 97u;
    }

    void startAnimTimer() {
        if (!app.animTimerOn) {
            SetTimer(app.hwnd, kAnimTimer, 15, nullptr);
            app.animTimerOn = true;
        }
        app.lastTick = Clock::now();
    }

    void stopAnimTimer() {
        if (app.animTimerOn) {
            KillTimer(app.hwnd, kAnimTimer);
            app.animTimerOn = false;
        }
    }

    // --------------------------------------------------------- the pipeline ----

    // Forget the last search (maze changed, Reset...).
    void clearSearch() {
        app.result = dijkstra::Result{};
        app.hasResult = false;
        app.searchMs = 0.0;
        app.anim.stop();
        stopAnimTimer();
    }

    // Re-build B's graph after the maze changed (Visualization needs it to map
    // node ids back to cells).
    void rebuildGraph() {
        app.g = graph::Graph::fromMaze(app.maze, app.diagonal);
    }

    // B builds the graph, C runs Dijkstra. Timed for the TIME card.
    bool solve() {
        rebuildGraph();
        if (app.g.startVertex() < 0 || app.g.endVertex() < 0) {
            clearSearch();
            setStatus(L"Start ho\u1eb7c Goal kh\u00f4ng n\u1eb1m tr\u00ean \u00f4 \u0111i \u0111\u01b0\u1ee3c.",
                      gui::theme::kNo);
            return false;
        }
        const std::vector<int> targets = {app.g.endVertex()};
        const Clock::time_point t0 = Clock::now();
        app.result = dijkstra::findShortestPath(app.g, app.g.startVertex(), targets);
        app.searchMs = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
        app.hasResult = true;
        return true;
    }

    void reportResult() {
        if (!app.hasResult) return;
        if (app.result.reachable) {
            setStatus(L"T\u00ecm th\u1ea5y \u0111\u01b0\u1eddng \u0111i ng\u1eafn nh\u1ea5t: chi ph\u00ed " +
                          std::to_wstring(app.result.totalCost) + L", " +
                          std::to_wstring(app.result.path.size() - 1) +
                          L" b\u01b0\u1edbc, \u0111\u00e3 x\u00e9t " +
                          std::to_wstring(app.result.nodesExpanded) + L" \u0111\u1ec9nh.",
                      gui::theme::kYes);
        } else {
            setStatus(L"Kh\u00f4ng t\u1ed3n t\u1ea1i \u0111\u01b0\u1eddng \u0111i t\u1eeb S \u0111\u1ebfn E (\u0111\u00e3 x\u00e9t " +
                          std::to_wstring(app.result.nodesExpanded) + L" \u0111\u1ec9nh).",
                      gui::theme::kNo);
        }
    }

    // The frame for the current moment of the (possibly running) animation.
    visualization::Frame currentFrame() {
        using visualization::Renderer;
        if (!app.hasResult) {
            return Renderer::buildFrame(app.maze, app.g, dijkstra::Result{}, 0.0, -1);
        }
        if (app.anim.running()) {
            dijkstra::Result partial = app.result;
            const int shown = app.anim.pathShown();
            if (shown < (int)partial.path.size()) partial.path.resize(shown);
            return Renderer::buildFrame(app.maze, app.g, partial, app.searchMs,
                                        app.anim.visitedShown());
        }
        return Renderer::buildFrame(app.maze, app.g, app.result, app.searchMs, -1);
    }

    // -------------------------------------------------------------- actions ----

    int clampSize(int v) {
        if (v < kMinSize) v = kMinSize;
        if (v > kMaxSize) v = kMaxSize;
        if (v % 2 == 0) v += 1;  // A's perfect-maze generator needs odd sizes
        if (v > kMaxSize) v -= 2;
        return v;
    }

    void setSize(int v) {
        app.mazeSize = clampSize(v);
        app.sizeText = std::to_wstring(app.mazeSize);
    }

    void commitSizeText() {
        int v = app.mazeSize;
        if (!app.sizeText.empty()) v = _wtoi(app.sizeText.c_str());
        setSize(v);
        app.sizeFocused = false;
        KillTimer(app.hwnd, kCaretTimer);
    }

    void actGenerate() {
        if (app.sizeFocused) commitSizeText();
        scenario::Settings st;
        st.size = app.mazeSize;
        st.seed = nextSeed();
        st.kind = scenario::MazeKind::Perfect;
        st.weightRatio = 0.15;
        st.maxWeight = 5;
        st.randomStartEnd = false;  // S top-left, E bottom-right, as in the design
        std::string err;
        Maze m;
        if (!scenario::makeScenario(st, m, &err)) {
            MessageBoxW(app.hwnd, widen(err).c_str(), L"Generate", MB_ICONWARNING);
            return;
        }
        app.maze = m;
        clearSearch();
        rebuildGraph();
        setStatus(L"\u0110\u00e3 sinh m\u00ea cung " + std::to_wstring(m.rows()) + L" x " +
                  std::to_wstring(m.cols()) + L" (seed " + std::to_wstring(st.seed) + L").");
    }

    void actLoad() {
        wchar_t path[MAX_PATH] = {0};
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = app.hwnd;
        ofn.lpstrFilter = L"Maze files (*.txt)\0*.txt\0All files\0*.*\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST;
        if (!GetOpenFileNameW(&ofn)) return;

        // Read with a wide path (works for Vietnamese folder names), then let
        // A's loadFromLines parse and validate the content.
        FILE* fp = _wfopen(path, L"rb");
        if (!fp) {
            MessageBoxW(app.hwnd, L"Kh\u00f4ng m\u1edf \u0111\u01b0\u1ee3c file.", L"Load", MB_ICONWARNING);
            return;
        }
        std::vector<std::string> lines;
        std::string cur;
        int ch;
        while ((ch = fgetc(fp)) != EOF) {
            if (ch == '\n') {
                lines.push_back(cur);
                cur.clear();
            } else if (ch != '\r') {
                cur.push_back((char)ch);
            }
        }
        if (!cur.empty()) lines.push_back(cur);
        fclose(fp);

        Maze m;
        std::string err;
        if (!m.loadFromLines(lines, &err)) {
            MessageBoxW(app.hwnd,
                        (L"File m\u00ea cung kh\u00f4ng h\u1ee3p l\u1ec7:\n" + widen(err)).c_str(),
                        L"Load", MB_ICONWARNING);
            return;
        }
        app.maze = m;
        clearSearch();
        rebuildGraph();
        const wchar_t* name = wcsrchr(path, L'\\');
        setStatus(L"\u0110\u00e3 n\u1ea1p " + std::wstring(name ? name + 1 : path) + L" (" +
                  std::to_wstring(m.rows()) + L" x " + std::to_wstring(m.cols()) + L").");
    }

    void actRun() {
        if (app.anim.running()) {  // Run during an animation = show the end now
            app.anim.skipToEnd();
            stopAnimTimer();
            reportResult();
            return;
        }
        if (!solve()) return;
        app.anim.start((int)app.result.nodesExpanded, (int)app.result.path.size());
        startAnimTimer();
        setStatus(L"\u0110ang ch\u1ea1y Dijkstra...", gui::theme::kBtnSuccess);
    }

    void actPickTarget(PickTarget target) {
        app.pickTarget = target;
        if (target == PickTarget::Start) {
            setStatus(L"Click v\u00e0o \u00f4 \u0111\u01b0\u1eddng \u0111i \u0111\u1ec3 \u0111\u1eb7t \u0111i\u1ec3m b\u1eaft \u0111\u1ea7u (Start).",
                      gui::theme::kCellStart);
        } else {
            setStatus(L"Click v\u00e0o \u00f4 \u0111\u01b0\u1eddng \u0111i \u0111\u1ec3 \u0111\u1eb7t \u0111i\u1ec3m k\u1ebft th\u00fac (Goal).",
                      gui::theme::kCellGoal);
        }
    }

    void actReset() {
        clearSearch();
        setStatus(L"\u0110\u00e3 x\u00f3a k\u1ebft qu\u1ea3 t\u00ecm ki\u1ebfm.");
    }

    void actRandomSE() {
        std::string err;
        if (!scenario::randomizeStartEnd(app.maze, nextSeed(), &err)) {
            MessageBoxW(app.hwnd, widen(err).c_str(), L"Random S/E", MB_ICONWARNING);
            return;
        }
        clearSearch();
        rebuildGraph();
        setStatus(L"\u0110\u00e3 \u0111\u1ed5i ng\u1eabu nhi\u00ean v\u1ecb tr\u00ed Start / Goal.");
    }

    void actDiagonal() {
        app.diagonal = !app.diagonal;
        const bool had = app.hasResult;
        clearSearch();
        rebuildGraph();
        setStatus(app.diagonal ? L"Diagonal: B\u1eacT (8 h\u01b0\u1edbng)"
                               : L"Diagonal: T\u1eaeT (4 h\u01b0\u1edbng)");
        if (had && solve()) reportResult();
    }

    // Place Start / Goal with the mouse. Any change invalidates the last search.
    void pickCell(int r, int c, bool shift, bool ctrl, bool right) {
        PickTarget target = app.pickTarget;
        if (shift) target = PickTarget::Start;
        else if (ctrl || right) target = PickTarget::Goal;

        std::string err;
        const bool ok = (target == PickTarget::Start) ? app.maze.setStart(r, c, &err)
                                                      : app.maze.setEnd(r, c, &err);
        if (!ok) {
            setStatus(widen(err), gui::theme::kNo);
            return;
        }
        clearSearch();
        rebuildGraph();
        if (target == PickTarget::Start) {
            app.pickTarget = PickTarget::Goal;
            setStatus(L"\u0110\u00e3 \u0111\u1eb7t Start t\u1ea1i (" + std::to_wstring(r) + L", " +
                          std::to_wstring(c) + L"). Click ti\u1ebfp \u0111\u1ec3 \u0111\u1eb7t Goal.",
                      gui::theme::kCellStart);
        } else {
            app.pickTarget = PickTarget::Start;
            setStatus(L"\u0110\u00e3 \u0111\u1eb7t Goal t\u1ea1i (" + std::to_wstring(r) + L", " +
                          std::to_wstring(c) + L"). Nh\u1ea5n Run \u0111\u1ec3 t\u00ecm \u0111\u01b0\u1eddng.",
                      gui::theme::kCellGoal);
        }
    }

    // ---------------------------------------------------------------- layout ----

    void computeLayout(Graphics& g, float w, float h) {
        using namespace gui::theme;
        Layout& L = app.lay;
        L.dividers.clear();
        const float pad = S(kPagePad);
        const float cw = std::min(S(kMaxContentWidth), w - 2 * pad);
        const float cx = std::floor((w - cw) / 2.0f);
        float y = pad;

        // header: title 30 + subtitle 20
        y += S(30) + S(20) + S(12);

        // ---- controls panel (flow layout with a forced break after Reset) ----
        const gui::Fonts& f = app.fonts;
        struct Item { int kind; float width; };  // kind: Ctl id, -1 divider, -2 line break
        const float bw[] = {
            gui::buttonWidth(g, f, L"Generate"), gui::buttonWidth(g, f, L"Load"),
            gui::buttonWidth(g, f, L"Run"), gui::buttonWidth(g, f, L"Reset"),
            gui::buttonWidth(g, f, L"Random S/E"), gui::buttonWidth(g, f, L"Set Start"),
            gui::buttonWidth(g, f, L"Set Goal")};
        const float sizeLabelW = gui::measureText(g, L"Size", f.label.get());
        const float speedLabelW = gui::measureText(g, L"Speed", f.label.get());
        const float diagLabelW = gui::measureText(g, L"Diagonal", f.label.get());
        const float sizeGroup = sizeLabelW + S(6) + S(54);
        const float speedGroup = speedLabelW + S(8) + S(80) + S(8) + S(22);
        const float diagGroup = S(34) + S(8) + diagLabelW + S(4);
        const std::vector<Item> items = {
            {(int)Ctl::Generate, bw[0]}, {(int)Ctl::Load, bw[1]}, {-1, S(1)},
            {(int)Ctl::SizeBox, sizeGroup}, {(int)Ctl::Speed, speedGroup}, {-1, S(1)},
            {(int)Ctl::Run, bw[2]}, {(int)Ctl::Reset, bw[3]},
            {-2, 0},
            {(int)Ctl::RandomSE, bw[4]}, {(int)Ctl::PickStart, bw[5]},
            {(int)Ctl::PickGoal, bw[6]}, {-1, S(1)}, {(int)Ctl::Diagonal, diagGroup}};

        const float panelPadX = S(16), panelPadY = S(12), gapX = S(10), gapY = S(10);
        const float rowH = S(kBtnHeight);
        const float left = cx + panelPadX, right = cx + cw - panelPadX;
        float x = left, rowY = y + panelPadY;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const Item& it = items[i];
            if (it.kind == -2) {
                x = left;
                rowY += rowH + gapY;
                continue;
            }
            if (it.kind == -1) {
                const float nextW = (i + 1 < items.size()) ? items[i + 1].width : 0;
                if (x == left || x + it.width + gapX + nextW > right) continue;
                L.dividers.push_back(RectF(x, rowY + S(2), it.width, rowH - S(4)));
                x += it.width + gapX;
                continue;
            }
            if (x != left && x + it.width > right) {
                x = left;
                rowY += rowH + gapY;
            }
            const RectF r(x, rowY, it.width, rowH);
            switch ((Ctl)it.kind) {
                case Ctl::Generate:  L.generate = r; break;
                case Ctl::Load:      L.load = r; break;
                case Ctl::Run:       L.run = r; break;
                case Ctl::Reset:     L.reset = r; break;
                case Ctl::RandomSE:  L.randomSE = r; break;
                case Ctl::PickStart: L.pickStart = r; break;
                case Ctl::PickGoal:  L.pickGoal = r; break;
                case Ctl::SizeBox: {
                    L.sizeLabel = RectF(x, rowY, sizeLabelW + S(4), rowH);
                    L.sizeBox = RectF(x + sizeLabelW + S(6), rowY + S(3), S(54), rowH - S(6));
                    const float aw = S(16);
                    const RectF& b = L.sizeBox;
                    L.sizeUp = RectF(b.X + b.Width - aw, b.Y, aw, b.Height / 2);
                    L.sizeDown = RectF(b.X + b.Width - aw, b.Y + b.Height / 2, aw, b.Height / 2);
                    break;
                }
                case Ctl::Speed: {
                    L.speedLabel = RectF(x, rowY, speedLabelW + S(4), rowH);
                    L.speedTrack = RectF(x + speedLabelW + S(8), rowY, S(80), rowH);
                    L.speedValue = RectF(L.speedTrack.X + S(80) + S(8), rowY, S(22), rowH);
                    break;
                }
                case Ctl::Diagonal: {
                    L.diagToggle = RectF(x, rowY + (rowH - S(18)) / 2, S(34), S(18));
                    L.diagHit = r;
                    break;
                }
                default: break;
            }
            x += it.width + gapX;
        }
        L.controls = RectF(cx, y, cw, (rowY + rowH + panelPadY) - y);
        y += L.controls.Height + S(kGap);

        // ---- legend ----
        L.legend = RectF(cx, y, cw, S(16));
        y += S(16) + S(kGap);

        // ---- bottom: footer + stats ----
        const float footerH = S(30);
        const float statsH = S(54);
        float bottom = h - S(10);
        L.footer = RectF(cx, bottom - footerH, cw, footerH);
        bottom -= footerH + S(8);
        const float statsY = bottom - statsH;
        const float sgap = S(8);
        const float cardW = (cw - 5 * sgap) / 6.0f;
        for (int i = 0; i < 6; ++i) {
            L.stats[i] = RectF(cx + i * (cardW + sgap), statsY, cardW, statsH);
        }

        // ---- maze panel fills the rest ----
        float panelH = statsY - S(kGap) - y;
        if (panelH < S(160)) panelH = S(160);
        L.mazePanel = RectF(cx, y, cw, panelH);
        const float inner = S(16) + S(10);
        const RectF area(L.mazePanel.X + inner, L.mazePanel.Y + inner,
                         L.mazePanel.Width - 2 * inner, L.mazePanel.Height - 2 * inner);
        L.maze = gui::computeLayout(area, app.maze.rows(), app.maze.cols());
    }

    // ---------------------------------------------------------------- paint ----

    gui::WidgetState stateOf(Ctl c, bool disabled = false) {
        if (disabled) return gui::WidgetState::Disabled;
        if (app.pressed == c && app.hover == c) return gui::WidgetState::Pressed;
        if (app.hover == c || app.pressed == c) return gui::WidgetState::Hover;
        return gui::WidgetState::Normal;
    }

    // Segoe MDL2 / Fluent icon code points.
    const wchar_t kIconGenerate = 0xE7FC;  // game controller
    const wchar_t kIconLoad     = 0xE8B7;  // folder
    const wchar_t kIconRun      = 0xE768;  // play
    const wchar_t kIconReset    = 0xE72C;  // refresh
    const wchar_t kIconRandom   = 0xE8B1;  // shuffle
    const wchar_t kIconPin      = 0xE707;  // map pin

    void paintLegend(Graphics& g) {
        using namespace gui::theme;
        const gui::Fonts& f = app.fonts;
        const RectF& box = app.lay.legend;
        struct Entry { unsigned color; const wchar_t* text; };
        const Entry entries[] = {
            {kCellWall, L"Wall"}, {kCellFloor, L"Floor"}, {kCellWeighted, L"Weight"},
            {kCellVisited, L"Visited"}, {kCellPath, L"Shortest"}, {kCellStart, L"Start"},
            {kCellGoal, L"Goal"}};
        const float sw = S(12), gap = S(5), itemGap = S(16);
        float total = 0;
        float widths[7];
        for (int i = 0; i < 7; ++i) {
            widths[i] = gui::measureText(g, entries[i].text, f.legend.get());
            total += sw + gap + widths[i] + (i ? itemGap : 0);
        }
        float x = box.X + (box.Width - total) / 2;
        const float cy = box.Y + box.Height / 2;
        for (int i = 0; i < 7; ++i) {
            RectF sq(x, cy - sw / 2, sw, sw);
            gui::fillRoundRect(g, sq, S(2), rgb(entries[i].color));
            if (entries[i].color == kCellWall) {
                gui::strokeRoundRect(g, sq, S(2), rgb(0xffffff, 30), 1.0f);
            }
            x += sw + gap;
            gui::drawText(g, entries[i].text, f.legend.get(), rgb(kTextMuted),
                          RectF(x, box.Y - S(2), widths[i] + S(8), box.Height + S(4)), 0);
            x += widths[i] + itemGap;
        }
    }

    void paintStats(Graphics& g, const visualization::Frame& frame) {
        using namespace gui::theme;
        const gui::Fonts& f = app.fonts;
        const visualization::SearchStats& st = frame.stats;
        const bool isFinal = app.hasResult && !app.anim.running();
        std::wstring vResult = L"--", vCost = L"--", vMoves = L"--", vVisited = L"--",
                     vTime = L"--";
        unsigned cResult = kText;
        if (app.hasResult) {
            vVisited = std::to_wstring(st.nodesVisitedShown);
            wchar_t buf[32];
            swprintf(buf, 32, L"%.3f ms", st.searchMs);
            vTime = buf;
        }
        if (isFinal) {
            vResult = st.reachable ? L"YES" : L"NO";
            cResult = st.reachable ? kYes : kNo;
            if (st.reachable) {
                vCost = std::to_wstring(st.totalCost);
                vMoves = std::to_wstring(st.moves);
            }
        } else if (app.anim.running()) {
            vResult = L"...";
            cResult = kBtnWarning;
        }
        const std::wstring vSize =
            frame.rows > 0 ? std::to_wstring(frame.rows) + L" x " + std::to_wstring(frame.cols)
                           : std::wstring(L"--");
        const RectF* s = app.lay.stats;
        gui::drawStatCard(g, f, s[0], L"RESULT", vResult, cResult);
        gui::drawStatCard(g, f, s[1], L"COST", vCost, kText);
        gui::drawStatCard(g, f, s[2], L"MOVES", vMoves, kText);
        gui::drawStatCard(g, f, s[3], L"VISITED", vVisited, kText);
        gui::drawStatCard(g, f, s[4], L"TIME", vTime, kText);
        gui::drawStatCard(g, f, s[5], L"SIZE", vSize, kText);
    }

    void paintAll(Graphics& g, float w, float h) {
        using namespace gui::theme;
        const gui::Fonts& f = app.fonts;
        g.Clear(rgb(kBackground));
        computeLayout(g, w, h);
        const Layout& L = app.lay;
        const float cx = L.controls.X, cw = L.controls.Width;

        // ---- header ----
        gui::drawText(g, L"Dijkstra Maze Visualizer", f.title.get(), rgb(kText),
                      RectF(cx, S(kPagePad), cw, S(30)), 1);
        gui::drawText(g,
                      L"Tr\u1ef1c quan h\u00f3a thu\u1eadt to\u00e1n Dijkstra t\u00ecm \u0111\u01b0\u1eddng ng\u1eafn nh\u1ea5t",
                      f.subtitle.get(), rgb(kTextMuted),
                      RectF(cx, S(kPagePad) + S(30), cw, S(20)), 1);

        // ---- controls ----
        gui::drawPanel(g, L.controls, S(kRadius), app.scale);
        const bool busy = app.anim.running();
        gui::drawButton(g, f, L.generate, kBtnPrimary, kIconGenerate, L"Generate", stateOf(Ctl::Generate));
        gui::drawButton(g, f, L.load, kBtnSecondary, kIconLoad, L"Load", stateOf(Ctl::Load));
        gui::drawButton(g, f, L.run, kBtnSuccess, kIconRun, L"Run", stateOf(Ctl::Run));
        gui::drawButton(g, f, L.reset, kBtnDanger, kIconReset, L"Reset", stateOf(Ctl::Reset));
        gui::drawButton(g, f, L.randomSE, kBtnInfo, kIconRandom, L"Random S/E",
                        stateOf(Ctl::RandomSE, busy));
        gui::drawButton(g, f, L.pickStart,
                        app.pickTarget == PickTarget::Start ? kCellStart : kTrack, kIconPin,
                        L"Set Start", stateOf(Ctl::PickStart));
        gui::drawButton(g, f, L.pickGoal,
                        app.pickTarget == PickTarget::Goal ? kCellGoal : kTrack, kIconPin,
                        L"Set Goal", stateOf(Ctl::PickGoal));
        for (const RectF& d : L.dividers) {
            SolidBrush b(rgb(0xffffff, 18));
            g.FillRectangle(&b, d);
        }
        gui::drawText(g, L"Size", f.label.get(), rgb(kTextMuted), L.sizeLabel, 0);
        gui::drawNumberBox(g, f, L.sizeBox, app.sizeText, app.sizeFocused, app.caretOn,
                           stateOf(Ctl::SizeUp), stateOf(Ctl::SizeDown));
        gui::drawText(g, L"Speed", f.label.get(), rgb(kTextMuted), L.speedLabel, 0);
        gui::drawSlider(g, L.speedTrack, (app.speed - 1) / 99.0f, stateOf(Ctl::Speed), app.scale);
        gui::drawText(g, std::to_wstring(app.speed), f.legend.get(), rgb(kTextMuted),
                      L.speedValue, 1);
        gui::drawToggle(g, L.diagToggle, app.diagonal, stateOf(Ctl::Diagonal), app.scale);
        gui::drawText(g, L"Diagonal", f.label.get(), rgb(kTextMuted),
                      RectF(L.diagToggle.X + S(34) + S(8), L.diagHit.Y, S(80), L.diagHit.Height), 0);

        paintLegend(g);

        // ---- maze ----
        gui::drawPanel(g, L.mazePanel, S(kRadius), app.scale);
        const visualization::Frame frame = currentFrame();
        if (L.maze.valid()) {
            gui::drawFrame(g, frame, L.maze, f.uiFamily.get());
        } else {
            gui::drawText(g, L"Nh\u1ea5n Generate ho\u1eb7c Load \u0111\u1ec3 b\u1eaft \u0111\u1ea7u",
                          f.label.get(), rgb(kTextMuted), L.mazePanel, 1);
        }
        paintStats(g, frame);

        // ---- footer ----
        Pen line(rgb(0xffffff, 16), 1.0f);
        g.DrawLine(&line, L.footer.X, L.footer.Y, L.footer.X + L.footer.Width, L.footer.Y);
        const std::wstring hint =
            L"Click tr\u00ean m\u00ea cung: ch\u1ecdn Start / Goal  \u00b7  Chu\u1ed9t ph\u1ea3i: ch\u1ecdn Goal  \u00b7  "
            L"Ph\u00edm t\u1eaft: G L R S D Esc";
        const bool hasStatus = !app.status.empty();
        gui::drawText(g, hasStatus ? app.status : hint, f.footer.get(),
                      rgb(hasStatus ? app.statusColor : kTextDim), L.footer, 1);
    }

    void onPaint(HWND hwnd) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        const int w = rc.right - rc.left, h = rc.bottom - rc.top;
        if (w > 0 && h > 0) {
            // Double buffering: draw everything off-screen, then one BitBlt.
            HDC mem = CreateCompatibleDC(hdc);
            HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
            HGDIOBJ old = SelectObject(mem, bmp);
            {
                Graphics g(mem);
                g.SetSmoothingMode(SmoothingModeAntiAlias);
                g.SetPixelOffsetMode(PixelOffsetModeHalf);
                g.SetTextRenderingHint(TextRenderingHintClearTypeGridFit);
                paintAll(g, (float)w, (float)h);
            }
            BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
        }
        EndPaint(hwnd, &ps);
    }

    // ---------------------------------------------------------------- input ----

    bool inside(const RectF& r, int x, int y) {
        return r.Width > 0 && x >= r.X && x < r.X + r.Width && y >= r.Y && y < r.Y + r.Height;
    }

    Ctl hitTest(int x, int y) {
        const Layout& L = app.lay;
        if (inside(L.generate, x, y)) return Ctl::Generate;
        if (inside(L.load, x, y)) return Ctl::Load;
        if (inside(L.run, x, y)) return Ctl::Run;
        if (inside(L.reset, x, y)) return Ctl::Reset;
        if (inside(L.randomSE, x, y)) return app.anim.running() ? Ctl::None : Ctl::RandomSE;
        if (inside(L.pickStart, x, y)) return Ctl::PickStart;
        if (inside(L.pickGoal, x, y)) return Ctl::PickGoal;
        if (inside(L.sizeUp, x, y)) return Ctl::SizeUp;
        if (inside(L.sizeDown, x, y)) return Ctl::SizeDown;
        if (inside(L.sizeBox, x, y)) return Ctl::SizeBox;
        RectF sp = L.speedTrack;
        sp.Inflate(S(4), 0);
        if (inside(sp, x, y)) return Ctl::Speed;
        if (inside(L.diagHit, x, y)) return Ctl::Diagonal;
        int r, c;
        if (L.maze.hitTest(x, y, r, c)) return Ctl::Maze;
        return Ctl::None;
    }

    void setSpeedFromX(int x) {
        const RectF& t = app.lay.speedTrack;
        const float knob = S(7);
        float v = (x - (t.X + knob)) / (t.Width - 2 * knob);
        if (v < 0) v = 0;
        if (v > 1) v = 1;
        app.speed = 1 + (int)(v * 99.0f + 0.5f);
    }

    void fireButton(Ctl c) {
        switch (c) {
            case Ctl::Generate:  actGenerate(); break;
            case Ctl::Load:      actLoad(); break;
            case Ctl::Run:       actRun(); break;
            case Ctl::Reset:     actReset(); break;
            case Ctl::RandomSE:  actRandomSE(); break;
            case Ctl::PickStart: actPickTarget(PickTarget::Start); break;
            case Ctl::PickGoal:  actPickTarget(PickTarget::Goal); break;
            default: break;
        }
    }

    void focusSizeBox(bool on) {
        if (on == app.sizeFocused) return;
        if (on) {
            app.sizeFocused = true;
            app.caretOn = true;
            SetTimer(app.hwnd, kCaretTimer, 530, nullptr);
        } else {
            commitSizeText();
        }
    }

    void onMouseDown(int x, int y, WPARAM keys, bool rightButton) {
        const Ctl hit = hitTest(x, y);
        if (app.sizeFocused && hit != Ctl::SizeBox && hit != Ctl::SizeUp && hit != Ctl::SizeDown) {
            focusSizeBox(false);
        }
        if (rightButton) {
            int r, c;
            if (hit == Ctl::Maze && app.lay.maze.hitTest(x, y, r, c)) {
                pickCell(r, c, false, false, true);
            }
            invalidate();
            return;
        }
        app.pressed = hit;
        SetCapture(app.hwnd);
        switch (hit) {
            case Ctl::Speed:
                setSpeedFromX(x);
                break;
            case Ctl::SizeBox:
                focusSizeBox(true);
                break;
            case Ctl::SizeUp:
                setSize(app.mazeSize + 2);
                break;
            case Ctl::SizeDown:
                setSize(app.mazeSize - 2);
                break;
            case Ctl::Diagonal:
                actDiagonal();
                break;
            case Ctl::Maze: {
                int r, c;
                if (!app.lay.maze.hitTest(x, y, r, c)) break;
                const bool shift = (keys & MK_SHIFT) != 0;
                const bool ctrl = (keys & MK_CONTROL) != 0;
                pickCell(r, c, shift, ctrl, false);
                break;
            }
            default:
                break;
        }
        invalidate();
    }

    void onMouseMove(int x, int y) {
        if (!app.trackingLeave) {
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, app.hwnd, 0};
            TrackMouseEvent(&tme);
            app.trackingLeave = true;
        }
        const Ctl hit = hitTest(x, y);
        bool redraw = false;
        if (hit != app.hover) {
            app.hover = hit;
            redraw = true;
        }
        if (app.pressed == Ctl::Speed) {
            const int before = app.speed;
            setSpeedFromX(x);
            redraw = redraw || before != app.speed;
        }
        if (redraw) invalidate();
    }

    void onMouseUp(int x, int y) {
        const Ctl hit = hitTest(x, y);
        const Ctl was = app.pressed;
        app.pressed = Ctl::None;
        ReleaseCapture();
        if (was == hit) fireButton(hit);
        invalidate();
    }

    void onWheel(int screenX, int screenY, int delta) {
        POINT p{screenX, screenY};
        ScreenToClient(app.hwnd, &p);
        const Ctl hit = hitTest(p.x, p.y);
        const int dir = delta > 0 ? 1 : -1;
        if (hit == Ctl::SizeBox || hit == Ctl::SizeUp || hit == Ctl::SizeDown) {
            setSize(app.mazeSize + 2 * dir);
        } else if (hit == Ctl::Speed) {
            app.speed = std::max(1, std::min(100, app.speed + 5 * dir));
        } else {
            return;
        }
        invalidate();
    }

    void onChar(wchar_t ch) {
        if (app.sizeFocused) {
            if (ch >= L'0' && ch <= L'9' && app.sizeText.size() < 3) {
                app.sizeText.push_back(ch);
            } else if (ch == L'\b' && !app.sizeText.empty()) {
                app.sizeText.pop_back();
            } else if (ch == L'\r') {
                focusSizeBox(false);
            } else if (ch == 27) {
                app.sizeText = std::to_wstring(app.mazeSize);
                focusSizeBox(false);
            }
            app.caretOn = true;
            invalidate();
            return;
        }
        switch (std::towlower(ch)) {
            case L'g': actGenerate(); break;
            case L'l': actLoad(); break;
            case L'r': actRun(); break;
            case L's': if (!app.anim.running()) actRandomSE(); break;
            case L'd': actDiagonal(); break;
            case 27:   actReset(); break;
            default: return;
        }
        invalidate();
    }

    void onAnimTick() {
        const Clock::time_point now = Clock::now();
        double dt = std::chrono::duration<double>(now - app.lastTick).count();
        app.lastTick = now;
        if (dt > 0.1) dt = 0.1;  // window was dragged / blocked: do not jump
        if (app.anim.tick(dt, app.speed)) invalidate();
        if (!app.anim.running()) {
            stopAnimTimer();
            reportResult();
            invalidate();
        }
    }

    // ----------------------------------------------------------- window proc ----

    void applyDpi(HWND hwnd) {
        HDC dc = GetDC(hwnd);
        const int dpi = GetDeviceCaps(dc, LOGPIXELSX);
        ReleaseDC(hwnd, dc);
        app.scale = dpi > 0 ? dpi / 96.0f : 1.0f;
        app.fonts.create(app.scale);
    }

    LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        switch (msg) {
            case WM_CREATE:
                app.hwnd = hwnd;
                applyDpi(hwnd);
                return 0;
            case WM_PAINT:
                onPaint(hwnd);
                return 0;
            case WM_ERASEBKGND:
                return 1;
            case WM_SIZE:
                invalidate();
                return 0;
            case WM_GETMINMAXINFO: {
                MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lp);
                mmi->ptMinTrackSize.x = (LONG)S(780);
                mmi->ptMinTrackSize.y = (LONG)S(620);
                return 0;
            }
            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                onMouseDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), wp, false);
                return 0;
            case WM_RBUTTONDOWN:
                onMouseDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), wp, true);
                return 0;
            case WM_LBUTTONUP:
                onMouseUp(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                return 0;
            case WM_MOUSEMOVE:
                onMouseMove(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
                return 0;
            case WM_MOUSELEAVE:
                app.trackingLeave = false;
                if (app.hover != Ctl::None) {
                    app.hover = Ctl::None;
                    invalidate();
                }
                return 0;
            case WM_MOUSEWHEEL:
                onWheel(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), GET_WHEEL_DELTA_WPARAM(wp));
                return 0;
            case WM_CHAR:
                onChar((wchar_t)wp);
                return 0;
            case WM_SETCURSOR:
                if (LOWORD(lp) == HTCLIENT) {
                    switch (app.hover) {
                        case Ctl::None:    SetCursor(LoadCursor(nullptr, IDC_ARROW)); break;
                        case Ctl::Maze:    SetCursor(LoadCursor(nullptr, IDC_CROSS)); break;
                        case Ctl::SizeBox: SetCursor(LoadCursor(nullptr, IDC_IBEAM)); break;
                        default:           SetCursor(LoadCursor(nullptr, IDC_HAND)); break;
                    }
                    return TRUE;
                }
                break;
            case WM_TIMER:
                if (wp == kAnimTimer) {
                    onAnimTick();
                } else if (wp == kCaretTimer) {
                    app.caretOn = !app.caretOn;
                    invalidate();
                }
                return 0;
            case WM_DPICHANGED: {
                applyDpi(hwnd);
                const RECT* r = reinterpret_cast<const RECT*>(lp);
                SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left,
                             r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
                return 0;
            }
            case WM_DESTROY:
                stopAnimTimer();
                KillTimer(hwnd, kCaretTimer);
                PostQuitMessage(0);
                return 0;
            default:
                break;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    // Crisp text on high-DPI screens (loaded dynamically: works on old SDKs too).
    void enableDpiAwareness() {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        if (!user32) return;
        typedef BOOL(WINAPI * SetCtxFn)(HANDLE);
        SetCtxFn setCtx = reinterpret_cast<SetCtxFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
        if (setCtx && setCtx(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)))) return;
        typedef BOOL(WINAPI * SetAwareFn)();
        SetAwareFn setAware = reinterpret_cast<SetAwareFn>(
            reinterpret_cast<void*>(GetProcAddress(user32, "SetProcessDPIAware")));
        if (setAware) setAware();
    }

    // Dark title bar on Windows 10 2004+ / 11 (ignored elsewhere).
    void useDarkTitleBar(HWND hwnd) {
        HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
        if (!dwm) return;
        typedef HRESULT(WINAPI * SetAttrFn)(HWND, DWORD, LPCVOID, DWORD);
        SetAttrFn setAttr = reinterpret_cast<SetAttrFn>(
            reinterpret_cast<void*>(GetProcAddress(dwm, "DwmSetWindowAttribute")));
        if (setAttr) {
            BOOL dark = TRUE;
            setAttr(hwnd, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof(dark));
        }
    }

}  // namespace

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nShow) {
    enableDpiAwareness();

    GdiplusStartupInput gsi;
    if (GdiplusStartup(&app.gdiplusToken, &gsi, nullptr) != Ok) {
        MessageBoxW(nullptr, L"Kh\u00f4ng kh\u1edfi \u0111\u1ed9ng \u0111\u01b0\u1ee3c GDI+.", L"PathGo",
                    MB_ICONERROR);
        return 1;
    }

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"PathGoVisualizer";
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);

    // Size the window for the current DPI before it is created.
    HDC screen = GetDC(nullptr);
    const float scale = GetDeviceCaps(screen, LOGPIXELSX) / 96.0f;
    ReleaseDC(nullptr, screen);
    int winW = (int)(1040 * scale), winH = (int)(880 * scale);
    RECT work;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    winW = std::min(winW, (int)(work.right - work.left));
    winH = std::min(winH, (int)(work.bottom - work.top));

    HWND hwnd = CreateWindowExW(
        0, wc.lpszClassName,
        L"Dijkstra Maze Visualizer \u2014 PathGo (Ng\u01b0\u1eddi D: Visualization)",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, winW, winH, nullptr, nullptr, hInst,
        nullptr);
    if (!hwnd) return 0;
    useDarkTitleBar(hwnd);

    actGenerate();  // start with a maze on screen, like the design
    setStatus(L"");

    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    app.fonts = gui::Fonts();  // release GDI+ fonts before GDI+ shuts down
    GdiplusShutdown(app.gdiplusToken);
    return 0;
}
