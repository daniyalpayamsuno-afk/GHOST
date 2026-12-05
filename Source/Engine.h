#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

struct Controls {
    // Core panel controls
    float density = .63f, trail = 6.4f, spread = .48f, blur = .72f, tone = -.25f, drift = 18.f, motion = .31f, mix = .78f;
    // Advanced row controls
    float attack = .55f, shimmer = .2f, width = .8f, grain = .3f;
    bool freeze = false;
};

// GHOST spectral-memory engine.
//
// 2048-point STFT (256-sample Hann window overlap factor 4... 512-hop) with a
// per-bin magnitude memory that rises towards the input with an adjustable
// attack (transient-aware: slow attacks ignore percussive hits) and falls with
// a trail-length time constant (-60 dB in `trail` seconds). Resynthesis uses
// phase-vocoder instantaneous-frequency tracking, so held memories stay
// tuned to the source instead of warbling. Optional octave shimmer, stereo
// width via per-channel modulation offsets, and an organic "grain" layer of
// short dust partials respawning from the residual spectrum keep the tail
// alive without turning into self-oscillation.
class Engine {
public:
    static constexpr int order = 11;
    static constexpr int N = 1 << order; // 2048
    static constexpr int H = N / 4;      // 512 hop
    static constexpr int K = N / 2;      // 1024 bins
    static constexpr int bands = 96;     // display bands
    static constexpr float tau = 6.28318530718f;

    std::array<float, bands> source{}, residual{};

    void prepare(double rate, int ch) {
        *this = Engine{};
        sr = std::max(8000.f, float(rate));
        side = ch ? -1.f : 1.f;
        slew = 1.f - std::exp(-1.f / (.012f * sr));
        // Identical RNG sequence on both channels so width = 0 renders a
        // bit-exact mono wet image.
        rng = 12345u;
        for (int i = 0; i < N; i++) {
            int v = i;
            for (int b = 0; b < order; b++) {
                reverse[i] = 2 * reverse[i] + (v & 1);
                v >>= 1;
            }
            window[i] = .5f - .5f * std::cos(tau * i / float(N));
        }
        for (int k = 0; k < K; k++) {
            twiddle[k] = std::polar(1.f, -tau * k / float(N));
            omega[k] = tau * k / float(N);
            phase[k] = std::remainder(k * 1.713f, tau);
            band[k] = std::clamp(int(95.f * std::log(std::max(30.f, k * sr / float(N)) / 30.f) / std::log(20000.f / 30.f)), 0, 95);
        }
    }

    void reset() {
        inRing.fill(0.f);
        ola.fill(0.f);
        spec.fill({});
        memory.fill(0.f);
        prevMag.fill(0.f);
        level.fill(0.f);
        oldPhase.fill(0.f);
        source.fill(0.f);
        residual.fill(0.f);
        for (int k = 0; k < K; k++) {
            omega[k] = tau * k / float(N);
            phase[k] = std::remainder(k * 1.713f, tau);
        }
        for (auto& gr : grains)
            gr.alive = false;
        cursor = 0;
        hop = 0;
        orbit = 0.f;
        fluxAvg = 0.f;
        gate = 1.f;
        mix = 0.f;
        fade = 1.f;
        initial = true;
    }

    float tick(float x, const Controls& p, bool bypass) {
        if (!std::isfinite(x))
            x = 0.f;
        const float wetOla = ola[cursor];
        ola[cursor] = 0.f;
        inRing[cursor] = std::clamp(x, -8.f, 8.f);
        cursor = (cursor + 1) % N;
        if (++hop == H) {
            hop = 0;
            capture(p);
        }

        // Organic grain layer: short partials respawning from the residual.
        float dust = 0.f;
        const float blurNow = std::clamp(p.blur, 0.f, 1.f);
        widthNow = side * std::clamp(p.width, 0.f, 1.f);
        for (auto& gr : grains) {
            if (!gr.alive)
                continue;
            gr.age += 1.f / sr;
            if (gr.age >= gr.dur) {
                gr.alive = false;
                continue;
            }
            gr.ph += tau * gr.hz / sr;
            gr.wob += gr.wobRate;
            const float env = std::sin(tau * .5f * gr.age / gr.dur);
            dust += env * env * gr.amp
                    * std::sin(gr.ph + (.25f + 2.2f * blurNow) * std::sin(gr.wob + widthNow * gr.hz * .017f));
        }

        if (initial) {
            mix = std::clamp(p.mix, 0.f, 1.f);
            fade = bypass ? 0.f : 1.f;
            initial = false;
        }
        mix += slew * (std::clamp(p.mix, 0.f, 1.f) - mix);
        fade += slew * ((bypass ? 0.f : 1.f) - fade);
        float wet = std::tanh(wetOla + dust);
        if (!std::isfinite(wet))
            wet = 0.f;
        return x + mix * fade * (wet - x);
    }

private:
    using C = std::complex<float>;
    struct Grain {
        float hz = 0.f, age = 0.f, dur = 1.f, amp = 0.f, ph = 0.f, wob = 0.f, wobRate = 0.f;
        bool alive = false;
    };

    std::array<C, K> twiddle{};
    std::array<int, N> reverse{};
    std::array<float, N> window{}, inRing{}, ola{};
    std::array<C, N> spec{};
    std::array<float, K + 1> memory{}, omega{}, oldPhase{}, phase{}, level{}, prevMag{};
    std::array<int, K> band{};
    std::array<Grain, 13> grains{};

    int cursor = 0, hop = 0;
    float sr = 48000.f, side = 1.f, orbit = 0.f, mix = 0.f, fade = 1.f, slew = .001f;
    float fluxAvg = 0.f, gate = 1.f, widthNow = 1.f;
    bool initial = true;
    unsigned rng = 12345u;

    static float clamp01(float v) { return std::clamp(v, 0.f, 1.f); }

    float rand01() {
        rng = rng * 1664525u + 1013904223u;
        return float(rng >> 8) * (1.f / 16777216.f);
    }

    void fft(bool inverse) {
        for (int i = 0; i < N; i++)
            if (i < reverse[i])
                std::swap(spec[i], spec[reverse[i]]);
        for (int width = 2; width <= N; width *= 2) {
            for (int j = 0; j < width / 2; j++) {
                auto w = twiddle[j * N / width];
                if (inverse)
                    w = std::conj(w);
                for (int i = j; i < N; i += width) {
                    auto a = spec[i], b = w * spec[i + width / 2];
                    spec[i] = a + b;
                    spec[i + width / 2] = a - b;
                }
            }
        }
        if (inverse)
            for (auto& x : spec)
                x /= float(N);
    }

    void capture(const Controls& p) {
        for (int i = 0; i < N; i++)
            spec[i] = C(inRing[(cursor + i) % N] * window[i], 0.f);
        fft(false);

        source.fill(0.f);
        residual.fill(0.f);
        float flux = 0.f;
        const float centreHz = sr / float(N);
        for (int k = 1; k < K; k++) {
            const float mag = std::abs(spec[k]);
            const float ph = std::arg(spec[k]);
            const float centre = tau * k / float(N);
            source[band[k]] = std::max(source[band[k]], mag);
            flux += std::max(0.f, mag - prevMag[k]);
            prevMag[k] = mag;
            if (!p.freeze && mag > 1e-6f)
                omega[k] = centre + std::remainder(ph - oldPhase[k] - centre * H, tau) / float(H);
            oldPhase[k] = ph;
        }

        // Transient awareness: a rising spectral flux closes the memory gate
        // so slow-attack settings glide past percussive hits instead of
        // re-triggering on every drum.
        fluxAvg += .05f * (flux - fluxAvg);
        if (fluxAvg < 1e-9f)
            fluxAvg = 0.f;
        const bool hit = flux > 2.2f * fluxAvg && flux > 1e-4f;
        gate += ((hit ? 0.f : 1.f) - gate) * (hit ? .65f : .045f);

        if (!p.freeze) {
            const float attackSec = .004f * std::exp2(7.6f * clamp01(p.attack));
            const float rise = 1.f - std::exp(-H / (sr * attackSec));
            const float fall = 1.f - std::exp(-6.907755f * H / (sr * std::max(.05f, p.trail)));
            const float gatedRise = rise * (1.f - (1.f - gate) * clamp01(p.attack));
            for (int k = 1; k < K; k++) {
                const float mag = std::abs(spec[k]);
                float m = memory[k];
                m += (mag > m ? gatedRise : fall) * (mag - m);
                if (m < 1e-12f)
                    m = 0.f;
                memory[k] = m;
                level[k] += .03f * (m - level[k]);
                if (level[k] < 1e-12f)
                    level[k] = 0.f;
            }
        }

        spec.fill({});
        orbit = std::remainder(orbit + tau * H / sr * (.05f + .22f * clamp01(p.motion)), tau);
        const float s = clamp01(p.spread) * .42f;
        const float tone = std::clamp(p.tone, -1.f, 1.f);
        const float dens = clamp01(p.density);
        const float width = clamp01(p.width);
        const float sideTerm = side * width;
        const float hum = 1.f + (.18f + .3f * clamp01(p.spread))
                                * std::cos(orbit * .71f + sideTerm * (.6f + .8f * clamp01(p.motion)));
        for (int k = 1; k < K; k++) {
            const float binHz = float(k) * centreHz;
            if (binHz < 28.f)
                continue;
            const float tilt = std::exp2(tone * std::clamp(std::log2(binHz / 1200.f), -2.f, 2.f) * .55f);
            const float self = 1.f / (1.f + level[k] * (4.f / float(N)) * .9f);
            float mag = (memory[k] * (1.f - 2.f * s) + s * (memory[k - 1] + memory[k + 1]))
                        * tilt
                        * dens
                        * (.72f + .28f * std::cos(k * .0127f + orbit * (.55f + .45f * sideTerm)))
                        * hum
                        * self;
            if (p.shimmer > 0.f && (k & 1) == 0 && k >= 2) {
                const int h = k >> 1;
            mag += (memory[h] * (1.f - 2.f * s) + s * (memory[h - 1] + memory[h + 1]))
                   * tilt * dens * clamp01(p.shimmer) * .55f * self;
            }
            mag = std::clamp(mag, 0.f, 2048.f);
            const float drift = std::clamp(p.drift, 0.f, 100.f)
                                * (.6f * std::sin(orbit + k * .0113f) + .4f * std::sin(orbit * .373f + k * .0031f + 2.1f));
            phase[k] = std::remainder(phase[k] + omega[k] * H * std::exp2(drift / 1200.f), tau);
            spec[k] = std::polar(mag, phase[k]);
            spec[N - k] = std::conj(spec[k]);
            residual[band[k]] = std::max(residual[band[k]], mag);
        }
        fft(true);
        for (int i = 0; i < N; i++)
            ola[(cursor + i) % N] += spec[i].real() * window[i] * (2.f / 3.f);

        spawnGrains(p);
    }

    void spawnGrains(const Controls& p) {
        const float dens = clamp01(p.density);
        const float g = clamp01(p.grain);
        for (auto& gr : grains) {
            if (gr.alive)
                continue;
            if (rand01() > .22f + .5f * g)
                continue;
            int best = 1;
            float bestv = 0.f;
            for (int t = 0; t < 7; t++) {
                const int k = 1 + int(rand01() * float(K - 2));
                const float v = residual[band[k]] / float(N / 4);
                if (v > bestv) {
                    bestv = v;
                    best = k;
                }
            }
            if (bestv < .004f)
                continue;
            gr.hz = float(best) * sr / float(N) * (.94f + .12f * rand01());
            gr.dur = std::min(2.5f, (.15f + .85f * rand01()) * std::min(2.f, .25f + .45f * std::sqrt(std::max(.05f, p.trail))));
            gr.amp = std::min(1.f, bestv) * (.4f + .6f * rand01()) * .3f * (.35f + .65f * g) * dens;
            gr.age = 0.f;
            gr.ph = tau * rand01();
            gr.wob = 0.f;
            gr.wobRate = tau * (.3f + 1.7f * rand01()) / sr;
            gr.alive = true;
        }
    }
};
