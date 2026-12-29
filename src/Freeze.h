// Congelar: toma el ultimo segundo y pico de sonido y lo convierte en un colchon que no termina nunca.
// Se queda con el espectro, le sortea las fases y arma un loop largo sin costuras.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

namespace me
{
class Freeze : private juce::Thread
{
public:
    Freeze() : juce::Thread ("Misstakers freeze") {}
    ~Freeze() override { stopThread (4000); }

    void prepare (double rate)
    {
        stopThread (4000);
        sr = rate; const int order = rate > 70000 ? 16 : 15; N = 1 << order; mask = 4 * N - 1; len = kGrains * N / 2;
        if (fft == nullptr || fft->getSize() != N) fft = std::make_unique<juce::dsp::FFT> (order);
        for (auto& c : ring) c.assign ((size_t) (4 * N), 0.0f);
        for (auto& s : loops) for (auto& c : s) c.assign ((size_t) len, 0.0f);
        for (auto& m : mag) m.assign ((size_t) (N / 2 + 1), 0.0f);
        work.assign ((size_t) (2 * N), 0.0f);
        w = 0; pos = 0; env = 0; heard = 0; gains = { 0, 0 }; playing = -1; wasOn = false; job = -1; ready = -1; state = 0;
        startThread();
    }
    // 0 apagado, 1 esperando que suene algo, 2 congelado
    std::atomic<int> state { 0 };

    void process (float* L, float* R, int n, bool on, bool offline)
    {
        const float ke = float (1.0 / (0.25 * sr));
        for (int i = 0; i < n; ++i)
        {
            const auto p = (size_t) ((w + (unsigned) i) & (unsigned) mask); ring[0][p] = L[i]; ring[1][p] = R[i];
            env += ke * (0.5f * (L[i] * L[i] + R[i] * R[i]) - env);
        }
        w += (unsigned) n;
        const bool loud = env > 4.0e-6f; heard = loud ? heard + n : 0;

        if (on && ! wasOn) { waiting = true; needed = loud ? 0 : int (1.2 * sr); if (! loud) heard = 0; state = 1; }
        if (! on && wasOn) { waiting = false; playing = -1; state = 0; }
        wasOn = on;
        if (waiting && loud && heard >= needed && job.load() < 0)
        {
            waiting = false; const int slot = gains[0] <= gains[1] ? 0 : 1; gains[(size_t) slot] = 0; ready = -1; from = w; job = slot;
            if (offline) work_(); else notify();
        }
        const int r = ready.load (std::memory_order_acquire);
        if (r >= 0) { ready = -1; if (on && ! waiting) { playing = r; state = 2; } }

        if (gains[0] + gains[1] <= 0 && playing < 0) return;
        const float up = float (1.0 / (0.35 * sr)), down = float (1.0 / (1.4 * sr)); const int busy = job.load();
        for (int i = 0; i < n; ++i)
        {
            for (int s = 0; s < 2; ++s)
            {
                auto& g = gains[(size_t) s]; g = juce::jlimit (0.0f, 1.0f, g + (s == playing ? up : -down));
                if (g <= 0 || s == busy) continue;
                const float a = g * g * (3 - 2 * g); L[i] += a * loops[(size_t) s][0][(size_t) pos]; R[i] += a * loops[(size_t) s][1][(size_t) pos];
            }
            if (++pos >= len) pos = 0;
        }
    }

private:
    static constexpr int kGrains = 16;
    void run() override { while (! threadShouldExit()) { if (job.load() >= 0) work_(); else wait (-1); } }

    void work_()
    {
        const int slot = job.load(); if (slot < 0) return;
        const unsigned end = from; double energy = 0; const float pi = 3.14159265f;
        for (size_t c = 0; c < 2; ++c)
        {
            std::fill (mag[c].begin(), mag[c].end(), 0.0f);
            for (int k = 0; k < 3; ++k) // tres miradas superpuestas: ~1,4 segundos
            {
                std::fill (work.begin(), work.end(), 0.0f); const unsigned a = end - (unsigned) N - (unsigned) (k * N / 2);
                for (int i = 0; i < N; ++i) { const float v = ring[c][(size_t) ((a + (unsigned) i) & (unsigned) mask)]; energy += v * v; work[(size_t) i] = v * (0.5f - 0.5f * std::cos (2 * pi * (float) i / (float) N)); }
                fft->performRealOnlyForwardTransform (work.data(), true);
                for (int b = 0; b <= N / 2; ++b) mag[c][(size_t) b] += work[(size_t) (2 * b)] * work[(size_t) (2 * b)] + work[(size_t) (2 * b + 1)] * work[(size_t) (2 * b + 1)];
            }
            for (int b = 0; b <= N / 2; ++b)
            {
                const float f = (float) b * (float) sr / (float) N, hp = f * f / (f * f + 110.0f * 110.0f), lp = 1.0f / (1.0f + (f / 5200.0f) * (f / 5200.0f));
                mag[c][(size_t) b] = std::pow (mag[c][(size_t) b], 0.58f) * hp * lp; // un poco mas de contraste: notas mas claras
            }
        }
        double out = 0;
        for (size_t c = 0; c < 2; ++c)
        {
            auto& d = loops[(size_t) slot][c]; std::fill (d.begin(), d.end(), 0.0f);
            for (int gr = 0; gr < kGrains; ++gr)
            {
                std::fill (work.begin(), work.end(), 0.0f);
                for (int b = 1; b < N / 2; ++b) { const float ph = 2 * pi * rnd.nextFloat(), m = mag[c][(size_t) b]; work[(size_t) (2 * b)] = m * std::cos (ph); work[(size_t) (2 * b + 1)] = m * std::sin (ph); work[(size_t) (2 * (N - b))] = work[(size_t) (2 * b)]; work[(size_t) (2 * (N - b) + 1)] = -work[(size_t) (2 * b + 1)]; }
                fft->performRealOnlyInverseTransform (work.data());
                int p = gr * N / 2;
                for (int i = 0; i < N; ++i) { d[(size_t) p] += work[(size_t) i] * std::sin (pi * ((float) i + 0.5f) / (float) N); if (++p >= len) p = 0; }
                if (threadShouldExit() && isThreadRunning()) { job = -1; return; }
            }
            for (float v : d) out += v * v;
        }
        const double rIn = std::sqrt (energy / (6.0 * N)), rOut = std::sqrt (out / (2.0 * len));
        const float g = rOut > 1.0e-12 ? (float) (juce::jmin (0.16, 0.75 * rIn) / rOut) : 0.0f;
        for (auto& d : loops[(size_t) slot]) for (auto& v : d) v *= g;
        job = -1; ready.store (slot, std::memory_order_release);
    }

    double sr = 48000; int N = 32768, mask = 0, len = 0, pos = 0, playing = -1, heard = 0, needed = 0; unsigned w = 0, from = 0; float env = 0; bool wasOn = false, waiting = false;
    std::unique_ptr<juce::dsp::FFT> fft; std::array<std::vector<float>, 2> ring, mag; std::array<std::array<std::vector<float>, 2>, 2> loops; std::vector<float> work;
    std::array<float, 2> gains {}; std::atomic<int> job { -1 }, ready { -1 }; juce::Random rnd { 1999 };
};
} // namespace me
