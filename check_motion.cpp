#include "animation.hpp"
#include "gesture.hpp"
#include "timing.hpp"
#include <lunasvg.h>
#include <cstdio>

double replay(int hz, double amplitude, double frequency, bool diagonal = false,
              bool taper = false, int dpi = 192) {
    ShakeAnimation animation;
    Gesture gesture;
    for (int i = 0; i <= 2*hz; ++i) {
        double t = 1000.*i/hz;
        double radius = taper && t >= 1000 ? 35. : amplitude;
        double along = radius * std::sin(2*3.141592653589793*frequency*t/1000.) * dpi/96.;
        int x = int(std::round(diagonal ? along/std::sqrt(2.) : along));
        double requested = gesture.sample(x, diagonal ? x : 0, dpi, 1000+t);
        if (requested > 0) animation.shake(t, requested);
    }
    return animation.scale(2000);
}

bool checkGestures(int hz) {
    double narrow = replay(hz,35,4), medium = replay(hz,75,4), wide = replay(hz,150,4);
    double fast = replay(hz,75,7), tapered = replay(hz,150,4,false,true);
    std::printf("%d Hz, 4 Hz shakes: 70 DIP %.2fx, 150 DIP %.2fx, 300 DIP %.2fx; "
                "150 DIP at 7 Hz %.2fx; tapered %.2fx\n", hz,narrow,medium,wide,fast,tapered);
    if (!(narrow > 1.5 && medium > narrow+.5 && wide > medium+.5 && wide <= 6.00001 &&
          fast > medium+.35 && std::abs(tapered-narrow)<.1)) return false;
    if (std::abs(replay(hz,75,4,true)-medium)>.12 ||
        std::abs(replay(hz,75,4,false,false,96)-medium)>.12 ||
        std::abs(replay(160,75,4)-medium)>.12 || replay(hz,4,12)!=1.) return false;
    Gesture straight;
    for (int i=0; i<=hz; ++i)
        if (straight.sample(i*1200/hz, 15, 96, i*1000./hz)>0) return false;
    ShakeAnimation curve;
    curve.shake(0,3);
    if (curve.scale(0) != 1 || curve.scale(100) != 2 || curve.scale(200) != 3 ||
        curve.scale(250) != 3 || curve.scale(350) != 2 || curve.active(450)) return false;
    double before = curve.scale(370);
    curve.shake(370,3);
    return curve.scale(370) == before && curve.scale(570) == 3;
}

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    auto doc = lunasvg::Document::loadFromFile(argv[1]);
    if (!doc) return 1;
    for (int hz : {160, 1000}) {
        if (!checkGestures(hz)) return 2;
        FrameClock clock;
        clock.setRate(hz);
        auto start = milliseconds(), previous = start;
        ShakeAnimation animation;
        std::vector<double> gaps;
        int previousCycle = -1;
        int renders = 0;
        if (!clock.next()) return 3;
        while (previous-start < 1000) {
            if (WaitForSingleObject(clock.handle(), 1000) != WAIT_OBJECT_0) return 3;
            double now = milliseconds();
            gaps.push_back(now-previous);
            previous = now;
            int cycle = int((now-start)/200);
            if (cycle != previousCycle) {
                animation = ShakeAnimation{};
                animation.shake(now,3);
                previousCycle = cycle;
            }
            int size = int(std::round(64*animation.scale(now)));
            auto pixels = doc->renderToBitmap(size, size);
            if (!pixels.data()) return 4;
            ++renders;
            if (!clock.next()) return 3;
        }
        std::sort(gaps.begin(), gaps.end());
        std::printf("Target %d Hz, %.0f offscreen SVG frames/s, median %.3f ms, P95 %.3f ms\n",
                    hz, 1000.*renders/(previous-start), gaps[gaps.size()/2], gaps[gaps.size()*95/100]);
    }
}
