#pragma once
#include <algorithm>
#include <cmath>
#include <deque>

// KWin Shake Cursor defaults. Coordinates are logical pixels.
// https://github.com/KDE/kwin/tree/master/src/plugins/shakecursor
class KdeGesture {
    struct Point { double x, y, time; };
    std::deque<Point> turns;
    int dpi=0;
    static bool continues(double a,double b) {
        return (a>=-1 && b>=-1) || (a<=1 && b<=1);
    }
public:
    bool sample(int x,int y,int scale,double now) {
        if (scale!=dpi) { turns.clear(); dpi=scale; }
        while (!turns.empty() && now-turns.front().time>=1000.) turns.pop_front();
        const Point p{x*96./dpi,y*96./dpi,now};
        if (!turns.empty()) {
            const auto last=turns.back();
            // Frame ticks also sample the cursor. Stationary ticks are not motion events.
            if (last.x==p.x && last.y==p.y) return false;
            if (std::hypot(p.x-last.x,p.y-last.y)>650.) turns.clear();
            if (turns.size()>=2) {
                const auto& prev=turns[turns.size()-2];
                if (continues(last.x-prev.x,p.x-last.x) && continues(last.y-prev.y,p.y-last.y)) {
                    turns.back()=p;
                    return false;
                }
            }
        }
        turns.push_back(p);
        Point lo=p,hi=p,prev=turns.front();
        double length=0.;
        for (const auto& q:turns) {
            length+=std::hypot(q.x-prev.x,q.y-prev.y);
            lo.x=std::min(lo.x,q.x); lo.y=std::min(lo.y,q.y);
            hi.x=std::max(hi.x,q.x); hi.y=std::max(hi.y,q.y);
            prev=q;
        }
        const double diagonal=std::hypot(hi.x-lo.x,hi.y-lo.y);
        if (diagonal<100 || length<=4.*diagonal) return false;
        turns.clear();
        return true;
    }
};
