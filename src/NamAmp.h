// Carga capturas .nam (Neural Amp Modeler / TONE3000) y las corre a cualquier frecuencia de muestreo.
#pragma once
#include <juce_core/juce_core.h>
#include <NAM/activations.h>
#include <NAM/get_dsp.h>
#include <memory>
#include <vector>

namespace me
{
// Resampleo continuo con sinc enventanado
class SincResampler
{
public:
    void prepare (double inRate, double outRate, int maxIn)
    {
        step = inRate / outRate;
        const double cut = std::min (1.0, outRate / inRate) * 0.94;
        half = (int) std::ceil (20.0 / cut);
        table.resize ((size_t) ((kPhases + 1) * 2 * half));
        for (int p = 0; p <= kPhases; ++p)
            for (int k = 0; k < 2 * half; ++k)
            {
                const double x = (k - half + 1) - double (p) / kPhases, a = juce::MathConstants<double>::pi * x * cut;
                const double w = x / half, win = std::abs (w) >= 1 ? 0.0 : 0.42 + 0.5 * std::cos (juce::MathConstants<double>::pi * w) + 0.08 * std::cos (2 * juce::MathConstants<double>::pi * w);
                table[(size_t) (p * 2 * half + k)] = float (cut * win * (std::abs (a) < 1e-9 ? 1.0 : std::sin (a) / a));
            }
        hist.assign ((size_t) (maxIn + 4 * half + 16), 0.0f);
        fill = 2 * half; pos = half;
    }
    int halfWidth() const { return half; }
    // devuelve cuantas muestras produjo
    int process (const float* in, int n, float* out)
    {
        std::copy (in, in + n, hist.begin() + fill); fill += n;
        int m = 0;
        while (pos + half < fill)
        {
            const int i = (int) pos; const double fp = (pos - i) * kPhases; const int p = (int) fp; const float fr = float (fp - p);
            const float *t0 = &table[(size_t) (p * 2 * half)], *t1 = t0 + 2 * half, *h = &hist[(size_t) (i - half + 1)];
            float a = 0, b = 0;
            for (int k = 0; k < 2 * half; ++k) { a += h[k] * t0[k]; b += h[k] * t1[k]; }
            out[m++] = a + fr * (b - a);
            pos += step;
        }
        const int drop = std::max (0, std::min ((int) pos - half, fill));
        if (drop > 0) { std::copy (hist.begin() + drop, hist.begin() + fill, hist.begin()); fill -= drop; pos -= drop; }
        return m;
    }
private:
    static constexpr int kPhases = 256;
    std::vector<float> table, hist; double step = 1, pos = 0; int half = 0, fill = 0;
};

class NamAmp
{
public:
    // Se llama fuera del hilo de audio. Tira std::exception si el archivo no sirve.
    NamAmp (const juce::File& file, double hostRate, int maxBlock)
    {
       #if JUCE_WINDOWS
        std::filesystem::path path (file.getFullPathName().toWideCharPointer());
       #else
        std::filesystem::path path (file.getFullPathName().toStdString());
       #endif
        nam::activations::Activation::enable_fast_tanh(); // mucho mas liviano y suena igual
        model = nam::get_dsp (path);
        if (model == nullptr || model->NumInputChannels() != 1 || model->NumOutputChannels() != 1)
            throw std::runtime_error ("captura no compatible");
        modelRate = model->GetExpectedSampleRate() > 0 ? model->GetExpectedSampleRate() : 48000.0;
        if (model->HasLoudness()) gain = (float) std::pow (10.0, juce::jlimit (-24.0, 24.0, -18.0 - model->GetLoudness()) / 20.0);

        const double r = modelRate / hostRate;
        maxModel = (int) std::ceil (maxBlock * r) + 8;
        model->Reset (modelRate, maxModel);
        resample = std::abs (r - 1.0) > 1.0e-6;
        a.resize ((size_t) maxModel); b.resize ((size_t) maxModel);
        if (resample)
        {
            up.prepare (hostRate, modelRate, maxBlock); down.prepare (modelRate, hostRate, maxModel);
            latency = (int) std::ceil (up.halfWidth() + (down.halfWidth() + 2) / r) + 2;
            fifo.assign ((size_t) (latency + 4 * maxBlock + 64), 0.0f); fifoFill = latency;
        }
    }
    void process (float* d, int n)
    {
        if (! resample) run (d, d, n);
        else
        {
            const int m = up.process (d, n, a.data());
            run (a.data(), b.data(), m);
            fifoFill += down.process (b.data(), m, fifo.data() + fifoFill);
            const int k = std::min (n, fifoFill);
            std::copy (fifo.begin(), fifo.begin() + k, d); std::fill (d + k, d + n, 0.0f);
            std::copy (fifo.begin() + k, fifo.begin() + fifoFill, fifo.begin()); fifoFill -= k;
        }
        for (int i = 0; i < n; ++i) d[i] *= gain;
    }
    int latency = 0;
private:
    void run (float* in, float* out, int n)
    {
        if (n <= 0) return;
        if (in == out) { std::copy (in, in + n, a.begin()); in = a.data(); }
        model->process (&in, &out, n);
    }
    std::unique_ptr<nam::DSP> model; SincResampler up, down; std::vector<float> a, b, fifo;
    double modelRate = 48000; float gain = 1; int maxModel = 0, fifoFill = 0; bool resample = false;
};
} // namespace me
