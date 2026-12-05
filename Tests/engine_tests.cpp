#include "Engine.h"
#include <cstdio>
#include <limits>

namespace {
double rms(const double sumsq, int n) { return std::sqrt(sumsq / (n > 0 ? n : 1)); }
constexpr double pi2 = 6.2831853;
}

int main() {
    for (int srInt : {44100, 48000, 88200, 96000, 192000}) {
        Engine e;
        Controls p;
        e.prepare(srInt, 0);

        // 1. Dry path is sample-exact with mix fully down.
        p.mix = 0.f;
        if (e.tick(1.f, p, false) != 1.f)
            return 1;
        for (int i = 0; i < 1000; ++i) {
            float x = .3f * float(std::sin(pi2 * 220.0 * i / srInt));
            if (e.tick(x, p, false) != x)
                return 1;
        }

        // 2. Wet is audible, bounded, sustains under freeze and decays after release.
        e.prepare(srInt, 0);
        p = Controls{};
        p.mix = 1.f;
        p.trail = .4f;
        double early = 0, held = 0, late = 0;
        int earlyN = 0, heldN = 0, lateN = 0;
        for (int i = 0; i < srInt * 2; i++) {
            float in = i < srInt / 2 ? .4f * float(std::sin(pi2 * 440.0 * i / srInt)) : 0.f;
            p.freeze = i >= srInt / 2 && i < srInt;
            float y = e.tick(in, p, false);
            if (!std::isfinite(y) || std::abs(y) > .85f)
                return 2;
            if (i >= srInt / 4 && i < srInt / 2) { early += y * y; ++earlyN; }
            if (i >= srInt * 3 / 4 && i < srInt) { held += y * y; ++heldN; }
            if (i >= srInt * 7 / 4) { late += y * y; ++lateN; }
        }
        early = rms(early, earlyN);
        held = rms(held, heldN);
        late = rms(late, lateN);
        if (early < .02 || held < .02 || late > held * .01)
            return 3;
        if (!std::isfinite(e.tick(std::numeric_limits<float>::quiet_NaN(), p, false)))
            return 4;

        // 3. Bypass stays sample-exact.
        e.prepare(srInt, 1);
        if (e.tick(.42f, p, true) != .42f)
            return 5;

        // 4. Reset clears a frozen tail immediately.
        p.freeze = true;
        for (int i = 0; i < 2048; ++i)
            e.tick(.35f * float(std::sin(pi2 * 330.0 * i / srInt)), p, false);
        e.reset();
        for (int i = 0; i < 512; ++i) {
            if (std::abs(e.tick(0.f, p, false)) > 1e-6f)
                return 6;
        }

        // 5. Extreme parameter values stay finite and bounded.
        Controls extreme{1.f, .2f, 1.f, 1.f, 1.f, 100.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, false};
        for (int i = 0; i < 1024; ++i) {
            float in = .5f * float(std::sin(pi2 * 880.0 * i / srInt)) + (i % 97 == 0 ? .5f : 0.f);
            float out = e.tick(in, extreme, false);
            if (!std::isfinite(out) || std::abs(out) > .95f)
                return 7;
        }

        // 6. Long trails hold far longer than short ones.
        auto runTrail = [&](float trailLen) {
            Engine t;
            t.prepare(srInt, 0);
            Controls q{};
            q.mix = 1.f;
            q.trail = trailLen;
            q.grain = 0.f;
            for (int i = 0; i < srInt; i++)
                t.tick(.4f * float(std::sin(pi2 * 330.0 * i / srInt)), q, false);
            double acc = 0;
            int n = 0;
            for (int i = 0; i < srInt; i++) {
                float y = t.tick(0.f, q, false);
                if (i >= srInt / 2) { // measure well after the natural fade
                    acc += y * y;
                    ++n;
                }
            }
            return rms(acc, n);
        };
        const float slowTrail = runTrail(8.f);
        const float fastTrail = runTrail(.2f);
        if (!(slowTrail > .01 && slowTrail > fastTrail * 3.))
            return 8;

        // 7. Width decorrelates the stereo wet image.
        Engine l, r;
        l.prepare(srInt, 0);
        r.prepare(srInt, 1);
        Controls wide{};
        wide.mix = 1.f;
        wide.density = .5f;
        wide.width = 1.f;
        wide.motion = .6f;
        double diff = 0, mag = 0;
        for (int i = 0; i < srInt; i++) {
            float x = .35f * float(std::sin(pi2 * 297.0 * i / srInt + .4 * std::sin(pi2 * 2.0 * i / srInt)));
            float a = l.tick(x, wide, false);
            float b = r.tick(x, wide, false);
            if (!std::isfinite(a) || !std::isfinite(b) || std::abs(a) > .85f || std::abs(b) > .85f)
                return 9;
            if (i > srInt / 2) {
                diff += (a - b) * (a - b);
                mag += a * a;
            }
        }
        if (diff <= 1e-6 * mag)
            return 10;

        // 8. Width zero renders a bit-exact mono wet image on both channels.
        l.prepare(srInt, 0);
        r.prepare(srInt, 1);
        Controls mono{};
        mono.mix = 1.f;
        mono.width = 0.f;
        mono.motion = 0.f;
        mono.grain = .6f;
        double worst = 0;
        for (int i = 0; i < srInt; i++) {
            float x = .35f * float(std::sin(pi2 * 297.0 * i / srInt));
            worst = std::max(worst, double(std::abs(l.tick(x, mono, false) - r.tick(x, mono, false))));
        }
        if (worst > 1e-6)
            return 11;

        std::printf("%d Hz: dry timing, wet audibility, freeze sustain, trail length, reset, NaN, bypass, extreme bounds, stereo width passed\n", srInt);
    }
    return 0;
}
