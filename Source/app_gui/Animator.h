// Source/app_gui/Animator.h
// Person D - animateSearch(): replays C's Dijkstra result step by step.
//
// Dijkstra itself runs once, instantly. Its Result already contains
//   * visitOrder : the nodes in the order they were finalised, and
//   * path       : start..goal rebuilt from parent[].
// The animation only moves two cursors over those lists:
//   phase Visiting : reveal visitOrder[0 .. visitedShown)
//   phase Tracing  : reveal path[0 .. pathShown)
// so the animation can never disagree with the real algorithm.
#pragma once

namespace gui {

    class Animator {
    public:
        enum class Phase { Idle, Visiting, Tracing, Done };

        // Start a new replay over `totalVisited` finalised nodes and a path of
        // `pathLength` nodes (0 when the goal is unreachable).
        void start(int totalVisited, int pathLength);
        void stop();          // back to Idle (Reset)
        void skipToEnd();     // jump to Done (Run while animating)

        // Advance by `dtSeconds` at slider speed 1..100.
        // Returns true when something visible changed.
        bool tick(double dtSeconds, int speed);

        Phase phase() const { return phase_; }
        bool running() const { return phase_ == Phase::Visiting || phase_ == Phase::Tracing; }
        int visitedShown() const { return visitedShown_; }
        int pathShown() const { return pathShown_; }

        // Slider value -> nodes revealed per second (exponential, so both ends
        // of the slider are useful: 1 -> ~6/s, 50 -> ~170/s, 100 -> ~5000/s).
        static double nodesPerSecond(int speed);

    private:
        Phase phase_ = Phase::Idle;
        int totalVisited_ = 0;
        int pathLength_ = 0;
        int visitedShown_ = 0;
        int pathShown_ = 0;
        double carry_ = 0.0;  // fractional nodes left over between ticks
    };

}  // namespace gui
