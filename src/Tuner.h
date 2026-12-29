// Afinador: el hilo de audio deja muestras en una cola, la ventana calcula la nota (metodo YIN).
#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>
#include <cmath>

namespace me
{
using Notes = std::array<int, 6>; // notas MIDI, de la sexta cuerda (grave) a la primera

struct Tuning { const char* name; Notes notes; };
inline const std::vector<Tuning>& tunings()
{
    static const std::vector<Tuning> t {
        { "FACGCE",               { 41, 45, 48, 55, 60, 64 } },
        { "FACGBE",               { 41, 45, 48, 55, 59, 64 } },
        { "DAEAC#E",              { 38, 45, 52, 57, 61, 64 } },
        { "DADF#AD (re abierto)", { 38, 45, 50, 54, 57, 62 } },
        { "DADGAD",               { 38, 45, 50, 55, 57, 62 } },
        { "DGDGBD (sol abierto)", { 38, 43, 50, 55, 59, 62 } },
        { "CGCGCE (do abierto)",  { 36, 43, 48, 55, 60, 64 } },
        { "DADGBE (drop D)",      { 38, 45, 50, 55, 59, 64 } },
        { "EADGBE (com\xc3\xban)", { 40, 45, 50, 55, 59, 64 } } };
    return t;
}
inline juce::String noteName (int midi, bool octave = true)
{
    static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return juce::String (n[((midi % 12) + 12) % 12]) + (octave ? juce::String (midi / 12 - 1) : juce::String());
}
inline double noteHz (int midi) { return 440.0 * std::pow (2.0, (midi - 69) / 12.0); }

class Tuner
{
public:
    void prepare (double sr) { decim = std::max (1, (int) std::floor (sr / 40000.0)); rate = sr / decim; count = 0; acc = 0; }
    void clear() { for (auto& v : ring) v.store (0, std::memory_order_relaxed); } // olvida lo que sono antes
    void push (float x) // hilo de audio
    {
        acc += x;
        if (++count < decim) return;
        const float v = acc / (float) decim; acc = 0; count = 0;
        const auto w = writePos.load (std::memory_order_relaxed);
        ring[(size_t) (w & kMask)].store (v, std::memory_order_relaxed);
        writePos.store (w + 1, std::memory_order_release);
    }
    // Hilo de la ventana. Devuelve Hz, o 0 si no hay una nota clara.
    double detect()
    {
        const double sr = rate.load(); const int maxLag = std::min ((int) (sr / 55.0), 1000), W = 2300, warm = 400, N = W + maxLag + 2 + warm;
        const auto w = writePos.load (std::memory_order_acquire);
        x.resize ((size_t) N); d.resize ((size_t) maxLag + 2);
        double e = 0, mean = 0;
        for (int i = 0; i < N; ++i) mean += (x[(size_t) i] = ring[(size_t) ((w - (unsigned) N + (unsigned) i) & kMask)].load (std::memory_order_relaxed));
        mean /= N;
        const float lp = 1.0f - std::exp (float (-2 * 3.14159265 * 900.0 / sr)); float z1 = 0, z2 = 0; // las primeras muestras solo acomodan el filtro
        for (auto& v : x) { const float in = v - (float) mean; e += in * in; z1 += lp * (in - z1); z2 += lp * (z1 - z2); v = z2; }
        level = std::sqrt (e / N);
        if (level < 0.0008) return 0;
        auto diff = [&] (int lag) { float acc2 = 0; const float *p = x.data() + warm, *q = p + lag; for (int i = 0; i < W; ++i) { const float t = p[i] - q[i]; acc2 += t * t; } return acc2; };
        double run = 0; d[0] = 1; raw.resize ((size_t) maxLag + 2); raw[0] = 0;
        for (int lag = 1; lag <= maxLag + 1; ++lag)
        {
            const float s = raw[(size_t) lag] = diff (lag); run += s;
            d[(size_t) lag] = run > 0 ? float (s * lag / run) : 1.0f;
        }
        const int minLag = (int) (sr / 1000.0);
        for (int lag = minLag; lag < maxLag; ++lag)
            if (d[(size_t) lag] < 0.12f)
            {
                while (lag < maxLag && d[(size_t) lag + 1] < d[(size_t) lag]) ++lag;
                double period = vertex (lag);
                // se afina la medida mirando varios periodos mas adelante: el error se reparte entre todos
                for (int k = 2; (k + 0.1) * period < maxLag; ++k)
                {
                    int g = (int) std::lround (k * period);
                    if (raw[(size_t) g - 1] < raw[(size_t) g]) --g; else if (raw[(size_t) g + 1] < raw[(size_t) g]) ++g;
                    const double v = vertex (g) / k;
                    if (std::abs (v / period - 1) < 0.01) period = v;
                }
                return sr / period;
            }
        return 0;
    }
    double level = 0;
private:
    double vertex (int lag) const // minimo de la parabola que pasa por tres puntos
    {
        const double a = raw[(size_t) lag - 1], b = raw[(size_t) lag], c = raw[(size_t) lag + 1], den = a - 2 * b + c;
        return lag + (std::abs (den) > 1e-12 ? 0.5 * (a - c) / den : 0.0);
    }
    static constexpr unsigned kSize = 8192, kMask = kSize - 1;
    std::array<std::atomic<float>, kSize> ring {}; std::atomic<unsigned> writePos { 0 }; std::atomic<double> rate { 48000.0 };
    std::vector<float> x, d, raw; int decim = 1, count = 0; float acc = 0;
};
} // namespace me
