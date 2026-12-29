// Misstakers - bloques de sonido. Todo trabaja en float, muestra por muestra.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <cmath>
#include <vector>

namespace me
{
constexpr float kPi = 3.14159265358979f;
inline float dbToLin (float db) { return std::pow (10.0f, db * 0.05f); }

// ---------------------------------------------------------------- Biquad (formulas RBJ)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    float operator() (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }

    enum Type { lowpass, highpass, peak, lowshelf, highshelf };
    void set (Type t, double sr, double f, double q, double db = 0.0)
    {
        f = std::min (f, sr * 0.47);
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * 3.141592653589793 * f / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q), r = 2.0 * std::sqrt (A) * al;
        double B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;
        switch (t)
        {
            case lowpass:  B0 = B2 = (1 - c) / 2; B1 = 1 - c;    A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case highpass: B0 = B2 = (1 + c) / 2; B1 = -(1 + c); A0 = 1 + al; A1 = -2 * c; A2 = 1 - al; break;
            case peak:     B0 = 1 + al * A; B1 = -2 * c; B2 = 1 - al * A;
                           A0 = 1 + al / A; A1 = -2 * c; A2 = 1 - al / A; break;
            case lowshelf:
                B0 = A * ((A + 1) - (A - 1) * c + r); B1 = 2 * A * ((A - 1) - (A + 1) * c); B2 = A * ((A + 1) - (A - 1) * c - r);
                A0 = (A + 1) + (A - 1) * c + r;       A1 = -2 * ((A - 1) + (A + 1) * c);    A2 = (A + 1) + (A - 1) * c - r; break;
            case highshelf:
                B0 = A * ((A + 1) + (A - 1) * c + r); B1 = -2 * A * ((A - 1) + (A + 1) * c); B2 = A * ((A + 1) + (A - 1) * c - r);
                A0 = (A + 1) - (A - 1) * c + r;       A1 = 2 * ((A - 1) - (A + 1) * c);      A2 = (A + 1) - (A - 1) * c - r; break;
        }
        b0 = float (B0 / A0); b1 = float (B1 / A0); b2 = float (B2 / A0);
        a1 = float (A1 / A0); a2 = float (A2 / A0);
    }
};

struct OnePole // pasabajos de un polo
{
    float a = 1, z = 0;
    void set (double sr, double f) { a = 1.0f - std::exp (float (-2.0 * 3.141592653589793 * f / sr)); }
    float operator() (float x) { return z += a * (x - z); }
    void reset() { z = 0; }
};

// ---------------------------------------------------------------- Linea de retardo con interpolacion cubica
struct DelayLine
{
    std::vector<float> buf; int mask = 0, w = 0;
    void prepare (int maxSamples)
    {
        const int n = juce::nextPowerOfTwo (maxSamples + 8);
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    float at (int d) const { return buf[(size_t) ((w - 1 - d) & mask)]; }
    float read (float d) const
    {
        d = juce::jlimit (1.0f, float (mask - 4), d);
        const int i = (int) d; const float f = d - (float) i;
        const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
        const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }
};

// ---------------------------------------------------------------- Compuerta de ruido
struct Gate
{
    float env = 0, g = 1, rel = 0, att = 0, dec = 0;
    void prepare (double sr)
    {
        dec = std::exp (-1.0f / float (0.030 * sr)); att = 1 - std::exp (-1.0f / float (0.0015 * sr));
        rel = 1 - std::exp (-1.0f / float (0.090 * sr)); env = 0; g = 1;
    }
    float process (float x, float amount) // amount 0..10, 0 = apagada
    {
        if (amount < 0.05f) { g += att * (1 - g); return x * g; }
        env = std::max (std::abs (x), env * dec);
        const float thr = threshold;
        const float target = env > thr ? 1.0f : (g > 0.5f && env > thr * 0.5f ? 1.0f : 0.0f);
        g += (target > g ? att : rel) * (target - g);
        return x * g;
    }
    void setAmount (float amount) { threshold = dbToLin (-78.0f + amount * 4.4f); }
    float threshold = 0;
};

// ---------------------------------------------------------------- Compresor de una perilla (para el tapping)
struct Compressor
{
    float env = 0, att = 0, rel = 0, thr = 0, slope = 0, makeup = 0;
    void prepare (double sr) { att = 1 - std::exp (-1.0f / float (0.006 * sr)); rel = 1 - std::exp (-1.0f / float (0.140 * sr)); env = 0; }
    void setAmount (float a) // 0..10
    {
        const float k = a * 0.1f;
        thr = -14.0f - 22.0f * k;
        slope = 1.0f - 1.0f / (1.0f + 5.0f * k);
        makeup = -(thr + 14.0f) * slope * 0.62f;
    }
    float process (float x)
    {
        const float db = 20.0f * std::log10 (std::abs (x) + 1.0e-6f);
        const float over = db - thr, knee = 8.0f;
        float gr = 0;
        if (over > knee * 0.5f) gr = over * slope;
        else if (over > -knee * 0.5f) { const float t = over + knee * 0.5f; gr = slope * t * t / (2 * knee); }
        env += (gr > env ? att : rel) * (gr - env);
        return x * dbToLin (makeup - env);
    }
};

// ---------------------------------------------------------------- Ampli valvular propio (corre a 4x)
struct ValveAmp
{
    struct Style { float hp, brightHz, brightDb, minDb, maxDb, bias1, bias2, drive2, interLp, midHz, midDb; };
    static constexpr Style s { 85.f, 1650.f, 4.f, -6.f, 40.f, .14f, .08f, .85f, 9200.f, 480.f, -3.5f };

    Biquad preHp, bright, midV; OnePole interLp, dc; float drive = 1, makeup = 1, d2 = 1, b1 = 0, b2 = 0, driveS = 1, makeupS = 1;
    double srOs = 192000, sr = 48000; float curGain = -1;

    static float shape (float x, float b)
    {
        const float t = std::tanh (b);
        return (std::tanh (x + b) - t) / (1.0f - t * t);
    }
    void prepare (double sampleRate, double osRate)
    {
        sr = sampleRate; srOs = osRate; curGain = -1;
        preHp.set (Biquad::highpass, srOs, s.hp, 0.7); bright.set (Biquad::highshelf, srOs, s.brightHz, 0.6, s.brightDb);
        interLp.set (srOs, s.interLp); dc.set (srOs, 25.0); midV.set (Biquad::peak, sr, s.midHz, 0.7, s.midDb); b1 = s.bias1; b2 = s.bias2; d2 = s.drive2;
        preHp.reset(); bright.reset(); midV.reset(); interLp.reset(); dc.reset();
    }
    void set (float gain) // 0..10
    {
        if (std::abs (gain - curGain) < 1.0e-4f) return;
        const bool jump = curGain < 0; curGain = gain;
        drive = dbToLin (s.minDb + (s.maxDb - s.minDb) * gain * 0.1f);
        // compensa el volumen: que girar "roto" cambie el caracter, no el nivel
        const float ref = 0.16f, y = 0.5f * (std::abs (stage (ref * drive)) + std::abs (stage (-ref * drive)));
        makeup = ref / std::max (1.0e-4f, y) * (1.0f - 0.022f * gain);
        if (jump) { driveS = drive; makeupS = makeup; }
    }
    float stage (float x) const { return shape (-shape (x, b1) * d2, b2); }
    void processOs (float* d, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            driveS += 0.0004f * (drive - driveS); makeupS += 0.0004f * (makeup - makeupS);
            float x = bright (preHp (d[i])) * driveS;
            x = shape (x, b1);
            x -= dc (x);
            x = shape (-interLp (x) * d2, b2);
            d[i] = x * makeupS;
        }
    }
};

// ---------------------------------------------------------------- EQ de tres bandas, plano con todo en 5
struct ToneEq
{
    Biquad lo, mi, hi; double sr = 48000; float l = -1, m = -1, h = -1;
    void prepare (double s) { sr = s; l = m = h = -1; lo.reset(); mi.reset(); hi.reset(); }
    void set (float b, float mm, float t)
    {
        if (std::abs (b - l) > 1e-3f)  { l = b;  lo.set (Biquad::lowshelf, sr, 170, 0.65, (b - 5) * 2.4); }
        if (std::abs (mm - m) > 1e-3f) { m = mm; mi.set (Biquad::peak, sr, 650, 0.6, (mm - 5) * 2.2); }
        if (std::abs (t - h) > 1e-3f)  { h = t;  hi.set (Biquad::highshelf, sr, 2400, 0.65, (t - 5) * 2.4); }
    }
    float operator() (float x) { return hi (mi (lo (x))); }
};

// ---------------------------------------------------------------- Gabinete 1x12 (curva de parlante + microfono)
struct Cab
{
    std::array<Biquad, 8> f;
    void prepare (double sr)
    {
        using B = Biquad;
        f[0].set (B::highpass, sr, 76, 0.8); f[1].set (B::peak, sr, 118, 1.1, 3.0); f[2].set (B::peak, sr, 450, 0.8, -2.5); f[3].set (B::peak, sr, 1400, 1.4, -1.0);
        f[4].set (B::peak, sr, 2700, 1.0, 4.2); f[5].set (B::peak, sr, 4100, 2.6, 0.5); f[6].set (B::lowpass, sr, 5100, 0.9); f[7].set (B::lowpass, sr, 6800, 0.6);
        for (auto& b : f) b.reset();
    }
    float operator() (float x) { for (auto& b : f) x = b (x); return x * 1.1f; }
};

// ---------------------------------------------------------------- Segunda guitarra: la derecha toca "casi" lo mismo
struct SecondGuitar
{
    DelayLine d; Biquad hp, tilt; float p1 = 0, p2 = 0.3f; double sr = 48000;
    void prepare (double s) { sr = s; d.prepare (int (0.06 * s)); hp.set (Biquad::highpass, s, 150, 0.7); tilt.set (Biquad::peak, s, 1700, 0.7, 2.0); hp.reset(); tilt.reset(); }
    void process (float x, float amt, float& l, float& r)
    {
        d.push (x);
        p1 += float (0.13 / sr); if (p1 >= 1) p1 -= 1;
        p2 += float (0.41 / sr); if (p2 >= 1) p2 -= 1;
        const float ms = 21.0f + 2.6f * std::sin (2 * kPi * p1) + 0.8f * std::sin (2 * kPi * p2);
        const float other = tilt (hp (d.read (ms * 0.001f * (float) sr)));
        l = x; r = x + amt * (other - x);
    }
};

// ---------------------------------------------------------------- Chorus estilo Juno: triangulo, linea corta, LFO invertido en la derecha
struct JunoChorus
{
    DelayLine l, r; OnePole f1l, f2l, f1r, f2r, prel, prer; double sr = 48000; float ph = 0, wet = 0, rate = 0.513f, mid = 3.35f, dep = 1.8f, inv = -1;
    void prepare (double s)
    {
        sr = s; l.prepare (int (0.012 * s)); r.prepare (int (0.012 * s));
        for (auto* f : { &f1l, &f2l, &f1r, &f2r }) { f->set (s, 9500); f->reset(); }
        prel.set (s, 12000); prer.set (s, 12000); wet = 0; ph = 0;
    }
    // mode: 0 off, 1 = I, 2 = II, 3 = I+II
    void process (float& L, float& R, int mode, float amount)
    {
        const float k = float (1.0 / (0.02 * sr));
        const float tRate = mode == 1 ? 0.513f : mode == 2 ? 0.863f : mode == 3 ? 9.75f : rate;
        const float tMid = mode == 3 ? 3.39f : 3.345f, tDep = mode == 3 ? 0.17f : 1.805f, tInv = mode == 3 ? 1.0f : -1.0f;
        if (mode != 0) { rate = tRate; mid += k * (tMid - mid); dep += k * (tDep - dep); inv += k * (tInv - inv); }
        wet += k * ((mode == 0 ? 0.0f : amount) - wet);

        l.push (prel (L)); r.push (prer (R));
        ph += rate / (float) sr; if (ph >= 1) ph -= 1;
        const float tri = 4.0f * std::abs (ph - 0.5f) - 1.0f;
        const float msr = 0.001f * (float) sr;
        const float wl = f2l (f1l (l.read ((mid + dep * tri) * msr)));
        const float wr = f2r (f1r (r.read ((mid + dep * tri * inv) * msr)));
        const float norm = 1.0f / std::sqrt (1.0f + wet * wet);
        L = (L + wet * wl) * norm; R = (R + wet * wr) * norm;
    }
};

// ---------------------------------------------------------------- Delay tibio, con las repeticiones apenas cruzadas
struct Echo
{
    DelayLine l, r; OnePole lpl, lpr, hpl, hpr; double sr = 48000; float t = 0; float ph = 0;
    void prepare (double s)
    {
        sr = s; l.prepare (int (2.6 * s)); r.prepare (int (2.6 * s)); t = 0;
        lpl.set (s, 3600); lpr.set (s, 3600); hpl.set (s, 140); hpr.set (s, 140);
        for (auto* f : { &lpl, &lpr, &hpl, &hpr }) f->reset();
    }
    void process (float& L, float& R, float ms, float fb, float mix)
    {
        const float target = juce::jlimit (0.02f, 2.5f, ms * 0.001f) * (float) sr;
        if (t <= 0) t = target;
        t += (target - t) * float (1.0 / (0.12 * sr));
        ph += float (0.35 / sr); if (ph >= 1) ph -= 1;
        const float wob = 0.00016f * (float) sr * std::sin (2 * kPi * ph);
        const float a = l.read (t + wob), b = r.read (t - wob);
        float fa = lpl (0.75f * a + 0.25f * b), fbv = lpr (0.75f * b + 0.25f * a);
        fa -= hpl (fa); fbv -= hpr (fbv);
        l.push (std::tanh (L + fb * fa)); r.push (std::tanh (R + fb * fbv));
        L += mix * a; R += mix * b;
    }
};

// ---------------------------------------------------------------- Reverb: difusores + red de 8 retardos
struct Reverb
{
    std::array<DelayLine, 8> d; std::array<OnePole, 8> damp; std::array<float, 8> g {}, len {}; std::array<DelayLine, 4> ap; std::array<int, 4> apLen {};
    DelayLine pre; OnePole inLp, inHp; double sr = 48000; float size = -1, ph = 0; int preLen = 0;
    void prepare (double s)
    {
        sr = s; static const double ms[8] = { 37.3, 43.9, 53.1, 61.7, 71.9, 83.3, 96.1, 109.7 }; static const double am[4] = { 4.7, 7.9, 12.3, 17.1 };
        for (size_t i = 0; i < 8; ++i) { len[i] = float (ms[i] * 0.001 * s); d[i].prepare (int (len[i]) + 64); damp[i].set (s, 4200); damp[i].reset(); }
        for (size_t i = 0; i < 4; ++i) { apLen[i] = int (am[i] * 0.001 * s); ap[i].prepare (apLen[i] + 8); }
        preLen = int (0.018 * s); pre.prepare (preLen + 8); inLp.set (s, 6500); inHp.set (s, 160); inLp.reset(); inHp.reset(); size = -1; ph = 0;
    }
    void setSize (float a) // 0..10 -> 0.5 .. 9 s
    {
        if (std::abs (a - size) < 1e-3f) return; size = a;
        const float rt = 0.5f * std::pow (18.0f, a * 0.1f);
        for (size_t i = 0; i < 8; ++i) g[i] = std::pow (10.0f, -3.0f * len[i] / (rt * (float) sr));
    }
    void process (float& L, float& R, float mix)
    {
        float x = 0.5f * (L + R); x = inLp (x); x -= inHp (x);
        pre.push (x); x = pre.at (preLen);
        for (size_t i = 0; i < 4; ++i) { const float z = ap[i].at (apLen[i] - 1), v = x + 0.62f * z; ap[i].push (v); x = z - 0.62f * v; }
        ph += float (0.6 / sr); if (ph >= 1) ph -= 1;
        const float m = 5.0f * std::sin (2 * kPi * ph), m2 = 5.0f * std::cos (2 * kPi * ph);
        float o[8], sum = 0;
        for (size_t i = 0; i < 8; ++i) { o[i] = damp[i] (d[i].read (len[i] + (i == 2 ? m : i == 5 ? m2 : 0.0f))) * g[i]; sum += o[i]; }
        for (size_t i = 0; i < 8; ++i) d[i].push (x * ((i & 1) ? 0.5f : -0.5f) + o[i] - 0.25f * sum);
        L += mix * (o[0] - o[2] + o[4] - o[6]); R += mix * (o[1] - o[3] + o[5] - o[7]);
    }
};

// ---------------------------------------------------------------- Cinta gastada: histeresis magnetica + wow/flutter + perdida de agudos
// Modelo de Jiles-Atherton, el mismo enfoque que describe J. Chowdhury para CHOW Tape (DAFx 2019). Implementacion propia.
struct Hysteresis
{
    float M = 0, H = 0, Ms = 1, a = 0.2f, k = 0.47875f, c = 0.6f; static constexpr float alpha = 1.6e-3f;
    void set (float drive, float sat) { Ms = 0.5f + 1.5f * (1 - sat); a = Ms / (0.01f + 6.0f * drive); c = 0.62f - 0.12f * drive; }
    void reset() { M = H = 0; }
    float slope (float m, float h, float d) const // dM/dH
    {
        const float q = (h + alpha * m) / a; float L, dL;
        if (std::abs (q) > 0.02f) { const float ct = 1.0f / std::tanh (q); L = ct - 1.0f / q; dL = 1.0f / (q * q) - ct * ct + 1.0f; }
        else { L = q / 3.0f; dL = 1.0f / 3.0f; }
        const float diff = Ms * L - m, dM = (d > 0) == (diff > 0) ? 1.0f : 0.0f, rev = Ms / a * dL * c;
        const float den = (1 - c) * d * k - alpha * diff;
        return ((1 - c) * dM * diff / den + rev) / (1 - alpha * rev);
    }
    float process (float h)
    {
        const float dh = h - H, d = dh >= 0 ? 1.0f : -1.0f;
        const float m1 = M + 0.5f * dh * slope (M, H, d);
        M += dh * slope (m1, H + 0.5f * dh, d); H = h;
        if (! std::isfinite (M) || std::abs (M) > 4) M = 0;
        return M;
    }
};
struct Tape
{
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, false };
    std::array<Hysteresis, 2> hys; std::array<DelayLine, 2> line; std::array<Biquad, 2> bump, lp1, lp2; std::array<OnePole, 2> dc; juce::Random rnd { 11 };
    double sr = 48000; float set_ = -1, gain = 1, gainS = 1, on = 0, depth = 0, p1 = 0, p2 = 0.4f, p3 = 0, drift = 0, driftT = 0, hiss = 0; int hold = 0; bool idle = true;
    static constexpr int kMax = 64;
    void prepare (double s)
    {
        sr = s; os.initProcessing (kMax); os.reset(); set_ = -1; on = 0; idle = true;
        for (size_t c = 0; c < 2; ++c) { line[c].prepare (int (0.03 * s)); dc[c].set (s, 12); }
        clear();
    }
    void clear() { os.reset(); for (size_t c = 0; c < 2; ++c) { hys[c].reset(); line[c].reset(); bump[c].reset(); lp1[c].reset(); lp2[c].reset(); dc[c].reset(); } }
    void set (float a) // 0..1
    {
        if (std::abs (a - set_) < 0.004f) return;
        const bool first = set_ < 0; set_ = a; const float drive = 0.25f + 0.55f * a, sat = 0.35f + 0.35f * a;
        for (auto& h : hys) h.set (drive, sat);
        // compensa el volumen midiendo un tono corto
        Hysteresis t; t.set (drive, sat); double in = 0, out = 0;
        for (int i = 0; i < 384; ++i) { const float x = 0.22f * std::sin (2 * kPi * (float) i / 128.0f), y = t.process (x); if (i >= 128) { in += x * x; out += y * y; } }
        gain = (float) std::sqrt (in / std::max (1e-9, out)); if (first) gainS = gain;
        const double cut = 16000.0 * std::pow (0.30, (double) a);
        for (size_t c = 0; c < 2; ++c) { bump[c].set (Biquad::peak, sr, 95, 0.8, 0.8 + 2.0 * a); lp1[c].set (Biquad::lowpass, sr, cut, 0.62); lp2[c].set (Biquad::highshelf, sr, 3200, 0.6, -3.5 * a); }
        hiss = a > 0.4f ? dbToLin (-88.0f + 14.0f * (a - 0.4f) / 0.6f) : 0.0f;
    }
    void process (float* L, float* R, int n, float amount) // amount 0..1
    {
        const float want = amount > 0.005f ? 1.0f : 0.0f;
        if (want == 0 && on < 1e-4f) { if (! idle) { clear(); idle = true; } on = 0; return; }
        idle = false; set (std::max (0.01f, amount));
        float dry[2][kMax], wet[2][kMax]; float* io[2] = { L, R }; float* w[2] = { wet[0], wet[1] };
        for (size_t c = 0; c < 2; ++c) { std::copy (io[c], io[c] + n, dry[c]); std::copy (io[c], io[c] + n, wet[c]); }
        juce::dsp::AudioBlock<float> block (w, 2, (size_t) n); auto up = os.processSamplesUp (block);
        for (size_t c = 0; c < 2; ++c) { float* d = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = hys[c].process (d[i]); }
        os.processSamplesDown (block);
        const float k = float (1.0 / (0.03 * sr)), kd = float (1.0 / (0.25 * sr)), ms = 0.001f * (float) sr;
        for (int i = 0; i < n; ++i)
        {
            on += k * (want - on); gainS += k * (gain - gainS); depth += kd * (std::pow (amount, 1.25f) - depth);
            auto ph = [this] (float& p, float hz) { p += hz / (float) sr; if (p >= 1) p -= 1; return std::sin (2 * kPi * p); };
            if (--hold <= 0) { hold = int (0.35 * sr); driftT = rnd.nextFloat() * 2 - 1; } // motor cansado: deriva al azar
            drift += float (1.6 / sr) * (driftT - drift);
            const float wow = ph (p1, 0.62f + 0.12f * drift) + 0.35f * ph (p2, 1.37f) + 1.6f * drift, flut = ph (p3, 6.3f + drift);
            const float t = (0.6f + depth * (5.2f + 1.75f * wow + 0.055f * flut)) * ms;
            for (size_t c = 0; c < 2; ++c)
            {
                float y = wet[c][i] * gainS; y -= dc[c] (y); line[c].push (y);
                y = lp2[c] (lp1[c] (bump[c] (line[c].read (t)))) + hiss * (rnd.nextFloat() * 2 - 1);
                io[c][i] = dry[c][i] + on * (y - dry[c][i]);
            }
        }
    }
};
} // namespace me
