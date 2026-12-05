#include "Engine.h"
#include <cstdio>
#include <limits>

int main() {
    for (int sr : {44100, 48000, 88200, 96000, 192000}) {
        Engine e;
        e.prepare(sr, 0);
        Controls p;
        p.mix = 0.f;
        if (e.tick(1.f, p, false) != 1.f)
            return 1;

        e.prepare(sr, 0);
        p.mix = 1.f;
        p.trail = .4f;
        double early = 0, late = 0, held = 0;
        for (int i = 0; i < sr * 2; i++) {
            float in = i < sr / 2 ? .4f * std::sin(6.2831853f * 440.f * i / sr) : 0.f;
            p.freeze = i >= sr / 2 && i < sr;
            float y = e.tick(in, p, false);
            if (!std::isfinite(y) || std::abs(y) > .47f)
                return 2;
            if (i >= sr / 4 && i < sr / 2)
                early += y * y;
            if (i >= sr * 3 / 4 && i < sr)
                held += y * y;
            if (i >= sr * 7 / 4)
                late += y * y;
        }
        if (early < .00001 || held < .00001 || late > held * .01)
            return 3;
        if (!std::isfinite(e.tick(std::numeric_limits<float>::quiet_NaN(), p, false)))
            return 4;

        e.prepare(sr, 1);
        if (e.tick(.42f, p, true) != .42f)
            return 5;

        // Verify reset clears frozen tail immediately
        p.freeze = true;
        for (int i = 0; i < 2048; ++i)
            e.tick(.35f * std::sin(6.2831853f * 330.f * i / sr), p, false);
        e.reset();
        for (int i = 0; i < 512; ++i) {
            if (std::abs(e.tick(0.f, p, false)) > 1e-6f)
                return 6;
        }

        // Verify extreme / zero trail safety
        Controls extreme{1.f, 0.f, 1.f, 1.f, 1.f, 100.f, 1.f, 1.f, false};
        for (int i = 0; i < 1024; ++i) {
            float out = e.tick(.5f * std::sin(6.2831853f * 880.f * i / sr), extreme, false);
            if (!std::isfinite(out) || std::abs(out) > .47f)
                return 7;
        }

        std::printf("%d Hz: dry timing, wet bound, freeze sustain, release decay, reset, NaN and bypass passed\n", sr);
    }
    return 0;
}
