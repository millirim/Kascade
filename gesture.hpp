#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Score the pointer trajectory in logical pixels on a fixed 8 ms grid.
// 66 points cover 520 ms, independent of the mouse's polling rate.
class Gesture {
    struct Point { double x, y; };
    std::array<Point, 66> trail{};
    size_t head = 0, count = 0;
    double previousTime = -1, nextSample = 0;
    int previousDpi = 0;
    Point previous{};

    void append(Point p) {
        trail[head] = p;
        head = (head + 1) % trail.size();
        count = std::min(count + 1, trail.size());
    }
    double target() const {
        size_t oldest = (head + trail.size() - count) % trail.size();
        Point last = trail[oldest], lo = last, hi = last, recentStart = last;
        double path = 0, recentPath = 0;
        for (size_t i = 1; i < count; ++i) {
            Point p = trail[(oldest+i) % trail.size()];
            double length = std::hypot(p.x-last.x, p.y-last.y);
            path += length;
            if (count-i <= 21) recentPath += length;
            else recentStart = p;
            lo.x = std::min(lo.x,p.x); lo.y = std::min(lo.y,p.y);
            hi.x = std::max(hi.x,p.x); hi.y = std::max(hi.y,p.y);
            last = p;
        }
        double span = std::hypot(hi.x-lo.x, hi.y-lo.y);
        // A straight tail or small hand tremor should not renew the hold timer.
        if (span < 40 || recentPath < 14 ||
            recentPath < 1.12 * std::hypot(last.x-recentStart.x, last.y-recentStart.y))
            return 0;
        double folds = path / span;
        if (folds < 2.25) return 0;
        double travelPerSecond = path / .520;
        return std::clamp(1.2 + .009*span + .00065*travelPerSecond + .22*(folds-2.25), 1.5, 6.);
    }
public:
    double sample(int x, int y, int dpi, double now) {
        Point p{x*96./dpi, y*96./dpi};
        double dt = now - previousTime;
        if (previousTime < 0 || previousDpi != dpi || dt < 0 || dt > 180 ||
            std::hypot(p.x-previous.x,p.y-previous.y) > 650) {
            count = head = 0;
            nextSample = now + 8;
            append(p);
            previousTime = now;
            previousDpi = dpi;
            previous = p;
            return 0;
        }
        bool moved = false;
        while (nextSample <= now && dt > 0) {
            double u = (nextSample-previousTime)/dt;
            Point q{previous.x + u*(p.x-previous.x), previous.y + u*(p.y-previous.y)};
            const auto& last = trail[(head+trail.size()-1)%trail.size()];
            moved |= std::hypot(q.x-last.x, q.y-last.y) >= .35;
            append(q);
            nextSample += 8;
        }
        previous = p;
        previousTime = now;
        return moved ? target() : 0;
    }
};
