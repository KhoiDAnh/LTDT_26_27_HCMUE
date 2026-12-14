// Source/app_gui/Animator.cpp
// Person D - see Animator.h.

#include "Animator.h"

#include <cmath>

namespace gui {

double Animator::nodesPerSecond(int speed) {
    if (speed < 1) speed = 1;
    if (speed > 100) speed = 100;
    return 6.0 * std::pow(1.07, speed - 1);
}

void Animator::start(int totalVisited, int pathLength) {
    totalVisited_ = totalVisited < 0 ? 0 : totalVisited;
    pathLength_ = pathLength < 0 ? 0 : pathLength;
    visitedShown_ = 0;
    pathShown_ = 0;
    carry_ = 0.0;
    phase_ = Phase::Visiting;
}

void Animator::stop() {
    phase_ = Phase::Idle;
    visitedShown_ = pathShown_ = 0;
    carry_ = 0.0;
}

void Animator::skipToEnd() {
    visitedShown_ = totalVisited_;
    pathShown_ = pathLength_;
    phase_ = Phase::Done;
}

bool Animator::tick(double dt, int speed) {
    if (!running()) {
        return false;
    }
    double rate = nodesPerSecond(speed);
    if (phase_ == Phase::Tracing) {
        // The path is short; draw it at a calmer, readable pace.
        rate = rate * 0.35;
        if (rate < 12.0) rate = 12.0;
    }
    carry_ += rate * dt;
    int steps = static_cast<int>(carry_);
    if (steps <= 0) {
        return false;
    }
    carry_ -= steps;

    if (phase_ == Phase::Visiting) {
        visitedShown_ += steps;
        if (visitedShown_ >= totalVisited_) {
            visitedShown_ = totalVisited_;
            // Reveal the shortest path all at once when the search finishes.
            pathShown_ = pathLength_;
            phase_ = Phase::Done;
        }
    }
    return true;
}

}  // namespace gui
