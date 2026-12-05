#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>

struct Controls {
    float density = .4f, trail = 4.f, spread = .35f, blur = .55f, tone = -.25f, drift = 12.f, motion = .25f, mix = .30f;
    bool freeze = false;
};

class Engine {
    static constexpr int N = 1024, H = 256, K = N / 2;
    static constexpr float tau = 6.28318530718f;
    using C = std::complex<float>;
    std::array<float, N> input{}, ola{}, window{};
    std::array<C, N> spectrum{};
    std::array<C, K> twiddle{};
    std::array<int, N> reverse{};
    std::array<float, K + 1> memory{}, omega{}, oldPhase{}, phase{};
    std::array<int, K + 1> band{};
    int cursor = 0, hop = 0;
    float sr = 48000.f, orbit = 0.f, channel = 1.f, mix = 0.f, fade = 1.f, slew = .001f;
    bool initial = true;

    void fft(bool inverse) {
        for (int i = 0; i < N; i++)
            if (i < reverse[i])
                std::swap(spectrum[i], spectrum[reverse[i]]);
        for (int width = 2; width <= N; width *= 2) {
            for (int j = 0; j < width / 2; j++) {
                auto w = twiddle[j * N / width];
                if (inverse)
                    w = std::conj(w);
                for (int i = j; i < N; i += width) {
                    auto a = spectrum[i], b = w * spectrum[i + width / 2];
                    spectrum[i] = a + b;
                    spectrum[i + width / 2] = a - b;
                }
            }
        }
        if (inverse)
            for (auto& x : spectrum)
                x /= float(N);
    }

    void capture(const Controls& p) {
        for (int i = 0; i < N; i++)
            spectrum[i] = C(input[(cursor + i) % N] * window[i], 0.f);
        fft(false);
        source.fill(0.f);
        residual.fill(0.f);
        const float safeTrail = std::max(.05f, p.trail);
        const float safeBlur = std::clamp(p.blur, 0.f, 1.f);
        const float safeSpread = std::clamp(p.spread, 0.f, 1.f);
        const float safeDensity = std::clamp(p.density, 0.f, 1.f);
        const float decay = std::exp(-6.907755f * H / (sr * safeTrail));
        const float attack = 1.f - std::exp(-H / (sr * (.012f + .19f * safeBlur)));
        orbit = std::remainder(orbit + tau * H / sr * (.09f + .23f * p.motion), tau);
        for (int k = 1; k < K; k++) {
            const float m = std::abs(spectrum[k]), ph = std::arg(spectrum[k]), centre = tau * k / N;
            source[band[k]] = std::max(source[band[k]], m);
            if (!p.freeze) {
                memory[k] = std::max(memory[k] * decay, memory[k] + attack * (m - memory[k]));
                if (memory[k] < 1e-12f)
                    memory[k] = 0.f;
                if (m > memory[k] * .52f && m > .0001f)
                    omega[k] = centre + std::remainder(ph - oldPhase[k] - centre * H, tau) / H;
            }
            oldPhase[k] = ph;
        }
        spectrum.fill({});
        for (int k = 1; k < K; k++) {
            float spread = safeSpread * .37f;
            float mag = memory[k] * (1.f - 2.f * spread) + spread * (memory[k - 1] + memory[k + 1]);
            mag *= std::exp2(p.tone * std::clamp(std::log2(k * sr / N / 1200.f), -2.f, 2.f) * .55f);
            mag *= safeDensity * (.67f + .33f * std::cos(k * 2.39996f + orbit * channel * p.motion));
            mag = std::max(0.f, mag);
            float drift = std::sin(orbit + k * .071f + channel * p.motion) * p.drift;
            phase[k] = std::remainder(phase[k] + omega[k] * H * std::exp2(drift / 1200.f), tau);
            spectrum[k] = std::polar(mag, phase[k]);
            spectrum[N - k] = std::conj(spectrum[k]);
            residual[band[k]] = std::max(residual[band[k]], mag);
        }
        fft(true);
        for (int i = 0; i < N; i++)
            ola[(cursor + i) % N] += spectrum[i].real() * window[i] * (2.f / 3.f);
    }

public:
    std::array<float, 96> source{}, residual{};

    void prepare(double rate, int ch) {
        *this = Engine{};
        sr = std::max(8000.f, float(rate));
        channel = ch ? -1.f : 1.f;
        slew = 1.f - std::exp(-1.f / (.012f * sr));
        for (int i = 0; i < N; i++) {
            int v = i;
            for (int b = 0; b < 10; b++) {
                reverse[i] = 2 * reverse[i] + (v & 1);
                v >>= 1;
            }
            window[i] = .5f - .5f * std::cos(tau * i / N);
        }
        for (int k = 0; k < K; k++) {
            twiddle[k] = std::polar(1.f, -tau * k / N);
            omega[k] = tau * k / N;
            phase[k] = std::remainder(k * 1.713f, tau);
            band[k] = std::clamp(int(95.f * std::log(std::max(30.f, k * sr / N) / 30.f) / std::log(20000.f / 30.f)), 0, 95);
        }
    }

    void reset() {
        input.fill(0.f);
        ola.fill(0.f);
        spectrum.fill({});
        memory.fill(0.f);
        oldPhase.fill(0.f);
        source.fill(0.f);
        residual.fill(0.f);
        for (int k = 0; k < K; k++) {
            omega[k] = tau * k / N;
            phase[k] = std::remainder(k * 1.713f, tau);
        }
        cursor = 0;
        hop = 0;
        orbit = 0.f;
        initial = true;
    }

    float tick(float x, const Controls& p, bool bypass) {
        if (!std::isfinite(x))
            x = 0.f;
        float wet = ola[cursor];
        ola[cursor] = 0.f;
        input[cursor] = std::clamp(x, -8.f, 8.f);
        cursor = (cursor + 1) % N;
        if (++hop == H) {
            hop = 0;
            capture(p);
        }
        if (initial) {
            mix = std::clamp(p.mix, 0.f, 1.f);
            fade = bypass ? 0.f : 1.f;
            initial = false;
        }
        const float targetMix = std::clamp(p.mix, 0.f, 1.f);
        mix += slew * (targetMix - mix);
        fade += slew * ((bypass ? 0.f : 1.f) - fade);
        if (!std::isfinite(wet))
            wet = 0.f;
        return x + mix * fade * (.46f * std::tanh(wet) - x);
    }
};
