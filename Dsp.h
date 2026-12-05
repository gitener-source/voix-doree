#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

namespace dsp2
{
constexpr float kPi = 3.14159265358979f;
inline float dbToLin (float db) { return std::pow (10.0f, db * 0.05f); }
inline float linToDb (float l)  { return 20.0f * std::log10 (std::max (l, 1.0e-9f)); }
inline float tc (float ms, double sr) { return std::exp (-1.0f / (std::max (ms, 0.01f) * 0.001f * (float) sr)); }

// ---------------------------------------------------------------- Biquad (RBJ)
struct Biquad
{
    enum Type { LP, HP, LowShelf, HighShelf, Peak };
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void setup (Type t, double sr, float f, float q, float gDb = 0.0f)
    {
        f = std::clamp (f, 10.0f, (float) sr * 0.45f);
        const float w0 = 2.0f * kPi * f / (float) sr, c = std::cos (w0), s = std::sin (w0);
        const float alpha = s / (2.0f * q), A = std::pow (10.0f, gDb / 40.0f);
        const float beta = 2.0f * std::sqrt (A) * alpha;
        float B0 = 1, B1 = 0, B2 = 0, A0 = 1, A1 = 0, A2 = 0;
        switch (t)
        {
            case LP: B0 = (1 - c) * 0.5f; B1 = 1 - c; B2 = B0; A0 = 1 + alpha; A1 = -2 * c; A2 = 1 - alpha; break;
            case HP: B0 = (1 + c) * 0.5f; B1 = -(1 + c); B2 = B0; A0 = 1 + alpha; A1 = -2 * c; A2 = 1 - alpha; break;
            case Peak:
                B0 = 1 + alpha * A; B1 = -2 * c; B2 = 1 - alpha * A;
                A0 = 1 + alpha / A; A1 = -2 * c; A2 = 1 - alpha / A; break;
            case LowShelf:
                B0 = A * ((A + 1) - (A - 1) * c + beta);
                B1 = 2 * A * ((A - 1) - (A + 1) * c);
                B2 = A * ((A + 1) - (A - 1) * c - beta);
                A0 = (A + 1) + (A - 1) * c + beta;
                A1 = -2 * ((A - 1) + (A + 1) * c);
                A2 = (A + 1) + (A - 1) * c - beta; break;
            case HighShelf:
                B0 = A * ((A + 1) + (A - 1) * c + beta);
                B1 = -2 * A * ((A - 1) + (A + 1) * c);
                B2 = A * ((A + 1) + (A - 1) * c - beta);
                A0 = (A + 1) - (A - 1) * c + beta;
                A1 = 2 * ((A - 1) - (A + 1) * c);
                A2 = (A + 1) - (A - 1) * c - beta; break;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};

// ---------------------------------------------------------------- Delay line
struct DelayLine
{
    std::vector<float> buf;
    int w = 0, mask = 0;
    void prepare (int maxSamples)
    {
        int n = 1; while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f); mask = n - 1; w = 0;
    }
    void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d = delay in samples (>= 1)
    float read (float d) const
    {
        const float rp = (float) w - d;
        const int i0 = (int) std::floor (rp);
        const float fr = rp - (float) i0;
        const float a = buf[(size_t) (i0 & mask)], b = buf[(size_t) ((i0 + 1) & mask)];
        return a + fr * (b - a);
    }
};

// ---------------------------------------------------------------- Pitch shifter (2 taps, Hann crossfade)
struct PitchShifter
{
    DelayLine dl;
    float winLen = 2048.0f, phase = 0.0f;
    void prepare (double sr) { winLen = (float) (0.05 * sr); dl.prepare ((int) winLen + 8); phase = 0; }
    float latency() const { return winLen * 0.5f; }
    void push (float x) { dl.push (x); }
    float dry() const { return dl.read (1.0f + winLen * 0.5f); }
    float shift (float ratio)
    {
        phase += (1.0f - ratio) / winLen;
        phase -= std::floor (phase);
        float p2 = phase + 0.5f; p2 -= std::floor (p2);
        const float g1 = 0.5f - 0.5f * std::cos (2 * kPi * phase);
        const float g2 = 0.5f - 0.5f * std::cos (2 * kPi * p2);
        return g1 * dl.read (1.0f + phase * winLen) + g2 * dl.read (1.0f + p2 * winLen);
    }
};

// ---------------------------------------------------------------- Pitch detector (NSDF / McLeod-style)
struct PitchDetector
{
    static constexpr int R = 4096;
    std::vector<float> ring, tmp, nsdf;
    int pos = 0, count = 0;
    double sr = 44100.0;
    bool fresh = false;
    float freq = 0, clarity = 0;

    void prepare (double s)
    {
        sr = s; ring.assign (R, 0.0f); tmp.assign (R, 0.0f); nsdf.assign (R, 0.0f);
        pos = count = 0; fresh = false; freq = clarity = 0;
    }
    void push (float x)
    {
        ring[(size_t) pos] = x; pos = (pos + 1) & (R - 1);
        if (++count >= 512) { count = 0; analyse(); }
    }
    void analyse()
    {
        const int W = 1024;
        const int minLag = std::max (2, (int) (sr / 800.0));
        const int maxLag = std::min ((int) (sr / 70.0), R - W - 4);
        const int total = W + maxLag;
        for (int i = 0; i < total; ++i) tmp[(size_t) i] = ring[(size_t) ((pos - total + i) & (R - 1))];
        const float* a = tmp.data() + maxLag;
        fresh = true;

        float e0 = 0;
        for (int n = 0; n < W; n += 2) e0 += a[n] * a[n];
        if (e0 < 1.0e-5f * (float) (W / 2)) { clarity = 0; return; }

        float best = 0;
        for (int lag = minLag; lag <= maxLag; ++lag)
        {
            const float* b = a - lag;
            float c = 0, e1 = 0;
            for (int n = 0; n < W; n += 2) { c += a[n] * b[n]; e1 += b[n] * b[n]; }
            const float v = 2.0f * c / (e0 + e1 + 1.0e-12f);
            nsdf[(size_t) lag] = v;
            best = std::max (best, v);
        }
        int pk = -1;
        for (int lag = minLag + 1; lag < maxLag; ++lag)
            if (nsdf[(size_t) lag] > 0.9f * best && nsdf[(size_t) lag] >= nsdf[(size_t) lag - 1]
                && nsdf[(size_t) lag] >= nsdf[(size_t) lag + 1]) { pk = lag; break; }
        if (pk < 0) { clarity = 0; return; }
        const float y0 = nsdf[(size_t) pk - 1], y1 = nsdf[(size_t) pk], y2 = nsdf[(size_t) pk + 1];
        const float den = y0 - 2 * y1 + y2;
        const float off = den != 0.0f ? 0.5f * (y0 - y2) / den : 0.0f;
        freq = (float) (sr / ((double) pk + (double) off));
        clarity = y1;
    }
};

// ---------------------------------------------------------------- Compressor (gain computer + smoothing in dB)
struct Comp
{
    float gr = 0.0f; // dB, <= 0
    float process (float level, float thr, float ratio, float knee, float aA, float aR)
    {
        const float over = linToDb (level) - thr;
        float tgt = 0.0f;
        if (2.0f * over > knee) tgt = (1.0f / ratio - 1.0f) * over;
        else if (2.0f * over > -knee) { const float t = over + knee * 0.5f; tgt = (1.0f / ratio - 1.0f) * t * t / (2.0f * knee); }
        const float co = tgt < gr ? aA : aR;
        gr = co * gr + (1.0f - co) * tgt;
        return dbToLin (gr);
    }
};
} // namespace dsp2
