#pragma once
#include <algorithm>
#include <deque>

class ShakeAnimation {
    static constexpr double transitionMs = 200.;
    double holdMs = 2000.;
    struct Change { double start, amount; };
    std::deque<Change> changes;
    double target = 1, lastGesture = -1;
    static double ease(double elapsed) {
        double t = std::clamp(elapsed / transitionMs, 0., 1.);
        if (t < .5) return 4*t*t*t;
        double u = 1-t;
        return 1-4*u*u*u;
    }
public:
    void setHold(int milliseconds) { holdMs=std::clamp(milliseconds,200,2000); }
    bool active(double now) const { return lastGesture >= 0 && now < lastGesture + holdMs + transitionMs; }
    double scale(double now) const {
        if (!active(now)) return 1.;
        if (now >= lastGesture + holdMs)
            return target + (1-target)*ease(now-lastGesture-holdMs);
        double value = target;
        for (const auto& change : changes)
            value -= change.amount * (1-ease(now-change.start));
        return value;
    }
    void kdeShake(double now, double maximum) {
        const bool growing=lastGesture>=0 && now<lastGesture+holdMs;
        double next=std::min(maximum,growing?target+1.:3.);
        if (growing && next==target) { lastGesture=now; return; }
        shake(now,next,true);
    }
    void shake(double now, double desired, bool restart=false) {
        if (restart || lastGesture < 0 || now >= lastGesture + holdMs) {
            target = scale(now);
            changes.clear();
        }
        while (!changes.empty() && now - changes.front().start >= transitionMs)
            changes.pop_front();
        desired = std::clamp(desired, 1., 32.);
        if (desired != target) changes.push_back({now, desired-target});
        target = desired;
        lastGesture = now;
    }
};
