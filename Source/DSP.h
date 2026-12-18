// GUNMAN – offline DSP primitives.
// Everything here works on whole buffers (the gun is rendered ahead of time, never streamed),
// at the engine rate kEngineRate. Behaviour mirrors the browser prototype (Web Audio) closely.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <cmath>
#include <functional>

namespace gun
{
constexpr double kEngineRate = 48000.0;
using Mono = std::vector<float>;

struct Stereo
{
    Mono l, r;
    Stereo() = default;
    explicit Stereo (size_t n) : l (n, 0.0f), r (n, 0.0f) {}
    size_t size() const { return l.size(); }
    void addMono (const Mono& m, float g = 1.0f) { for (size_t i = 0; i < size() && i < m.size(); ++i) { l[i] += m[i] * g; r[i] += m[i] * g; } }
    void add (const Stereo& o, float g = 1.0f) { for (size_t i = 0; i < size() && i < o.size(); ++i) { l[i] += o.l[i] * g; r[i] += o.r[i] * g; } }
    void scale (float g) { for (auto& v : l) v *= g; for (auto& v : r) v *= g; }
};

inline float dbToGain (float db) { return std::pow (10.0f, db / 20.0f); }

//==============================================================================
// RBJ biquad, Web Audio flavour (bandpass = constant 0 dB peak gain).
struct Biquad
{
    enum Type { lowpass, highpass, bandpass, notch, peaking };
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void set (Type t, double freq, double q, double gainDb = 0.0, double sr = kEngineRate)
    {
        freq = juce::jlimit (10.0, sr * 0.49, freq);
        q = juce::jmax (0.0001, q);
        const double w = juce::MathConstants<double>::twoPi * freq / sr, cw = std::cos (w), sw = std::sin (w);
        const double alpha = sw / (2.0 * q), A = std::pow (10.0, gainDb / 40.0);
        double B0, B1, B2, A0, A1, A2;
        switch (t)
        {
            case lowpass:  B0 = (1 - cw) / 2; B1 = 1 - cw; B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case highpass: B0 = (1 + cw) / 2; B1 = -(1 + cw); B2 = B0; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case bandpass: B0 = alpha; B1 = 0; B2 = -alpha; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            case notch:    B0 = 1; B1 = -2 * cw; B2 = 1; A0 = 1 + alpha; A1 = -2 * cw; A2 = 1 - alpha; break;
            default:       B0 = 1 + alpha * A; B1 = -2 * cw; B2 = 1 - alpha * A; A0 = 1 + alpha / A; A1 = -2 * cw; A2 = 1 - alpha / A; break;
        }
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    inline float process (float x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }
    void run (Mono& m) { for (auto& v : m) v = process (v); }
};

inline void filter (Mono& m, Biquad::Type t, double f, double q = 0.707)
{
    Biquad b; b.set (t, f, q); b.run (m);
}
inline void filter (Stereo& s, Biquad::Type t, double f, double q = 0.707)
{
    filter (s.l, t, f, q); filter (s.r, t, f, q);
}

//==============================================================================
// Distortion curves. Input is clamped to [-1, 1] like a Web Audio WaveShaper, drive happens inside.
enum class DistMode { tanh_ = 0, hardClip, fold, sineFold, rectify, tube, crush };
inline const juce::StringArray& distModeNames()
{
    static const juce::StringArray n { "TANH", "HARD CLIP", "FOLD", "SINE FOLD", "RECTIFY", "TUBE", "CRUSH" };
    return n;
}

inline float distCurve (DistMode mode, float x, float gain, float asym, int levels)
{
    x = juce::jlimit (-1.0f, 1.0f, x);
    const float a = x * gain + asym * 0.6f;
    switch (mode)
    {
        case DistMode::hardClip: return juce::jlimit (-1.0f, 1.0f, a);
        case DistMode::fold:     { float t = (a + 1.0f) / 4.0f; t -= std::floor (t); return 1.0f - 4.0f * std::abs (t - 0.5f); }
        case DistMode::sineFold: return std::sin (a * juce::MathConstants<float>::halfPi);
        case DistMode::rectify:  return 2.0f * std::tanh (std::abs (a)) - 1.0f;
        case DistMode::tube:     return a >= 0 ? 1.0f - std::exp (-a) : -0.6f * (1.0f - std::exp (a / 0.6f));
        case DistMode::crush:    return std::round (std::tanh (a) * (float) levels) / (float) levels;
        default:                 return std::tanh (a);
    }
}

// body shaper of the prototype: blend of tanh and sine fold
inline float bodyCurve (float x, float gain, float fold, float asym)
{
    x = juce::jlimit (-1.0f, 1.0f, x);
    const float a = x * gain + asym * 0.4f;
    return (1.0f - fold) * std::tanh (a) + fold * std::sin (a * 1.6f);
}

// 4x oversampled static waveshaper on a mono buffer
inline void shapeOversampled (Mono& m, const std::function<float (float)>& fn)
{
    if (m.empty()) return;
    juce::dsp::Oversampling<float> os (1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
    const int block = 512;
    os.initProcessing ((size_t) block);
    for (size_t start = 0; start < m.size(); start += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, m.size() - start);
        float* ch[1] = { m.data() + start };
        juce::dsp::AudioBlock<float> b (ch, 1, (size_t) n);
        auto up = os.processSamplesUp (b);
        auto* d = up.getChannelPointer (0);
        for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = fn (d[i]);
        os.processSamplesDown (b);
    }
}
inline void shapeOversampled (Stereo& s, const std::function<float (float)>& fn)
{
    shapeOversampled (s.l, fn); shapeOversampled (s.r, fn);
}

//==============================================================================
// One-shot FFT convolution (whole signal at once). Output has the signal's length.
inline Mono convolve (const Mono& x, const Mono& h)
{
    if (x.empty() || h.empty()) return Mono (x.size(), 0.0f);
    const size_t need = x.size() + h.size();
    int order = 1; while ((size_t) (1 << order) < need) ++order;
    const size_t N = (size_t) 1 << order;
    juce::dsp::FFT fft (order);
    std::vector<float> A (2 * N, 0.0f), B (2 * N, 0.0f);
    std::copy (x.begin(), x.end(), A.begin());
    std::copy (h.begin(), h.end(), B.begin());
    fft.performRealOnlyForwardTransform (A.data());
    fft.performRealOnlyForwardTransform (B.data());
    for (size_t k = 0; k <= N / 2; ++k)
    {
        const float ar = A[2 * k], ai = A[2 * k + 1], br = B[2 * k], bi = B[2 * k + 1];
        A[2 * k] = ar * br - ai * bi;
        A[2 * k + 1] = ar * bi + ai * br;
    }
    fft.performRealOnlyInverseTransform (A.data());
    return Mono (A.begin(), A.begin() + (long) x.size());
}

// Impulse response (1 or 2 channels) + Web Audio "normalize" scale.
struct IR
{
    Mono l, r; // r empty = mono IR
    bool stereo() const { return ! r.empty(); }
    size_t size() const { return l.size(); }

    float normalizeScale() const
    {
        double p = 0; size_t n = 0;
        for (auto v : l) { p += (double) v * v; ++n; }
        for (auto v : r) { p += (double) v * v; ++n; }
        if (n == 0) return 1.0f;
        double power = std::sqrt (p / (double) n);
        power = std::max (power, 0.000125);
        double scale = 1.0 / power;
        scale *= 0.00125;                 // Web Audio gain calibration (-58 dB)
        scale *= 44100.0 / kEngineRate;    // calibration sample rate
        return (float) scale;
    }
};

inline Stereo convolve (const Stereo& x, const IR& ir, bool normalize)
{
    Stereo out;
    out.l = convolve (x.l, ir.l);
    out.r = convolve (x.r, ir.stereo() ? ir.r : ir.l);
    if (normalize) out.scale (ir.normalizeScale());
    return out;
}

//==============================================================================
// Linear-interpolated resample of a buffer by ratio (ratio > 1 = higher pitch / shorter).
inline Mono resample (const Mono& in, double ratio)
{
    if (std::abs (ratio - 1.0) < 1e-3 || in.empty()) return in;
    const size_t n = std::max<size_t> (32, (size_t) ((double) in.size() / ratio));
    Mono out (n);
    for (size_t i = 0; i < n; ++i)
    {
        const double x = (double) i * ratio; const size_t j = (size_t) x; const float f = (float) (x - (double) j);
        const float a = j < in.size() ? in[j] : 0.0f, b = j + 1 < in.size() ? in[j + 1] : 0.0f;
        out[i] = a + (b - a) * f;
    }
    return out;
}
inline IR resample (const IR& ir, double ratio)
{
    IR o; o.l = resample (ir.l, ratio); if (ir.stereo()) o.r = resample (ir.r, ratio); return o;
}

inline float readLinear (const Mono& m, double pos)
{
    if (pos < 0) return 0.0f;
    const size_t j = (size_t) pos; if (j + 1 >= m.size()) return j < m.size() ? m[j] : 0.0f;
    const float f = (float) (pos - (double) j);
    return m[j] + (m[j + 1] - m[j]) * f;
}

//==============================================================================
// Feed-forward compressor with soft knee and the Web Audio style auto makeup.
struct Compressor
{
    float threshold = -24, ratio = 4, knee = 6, attack = 0.003f, release = 0.08f;

    void run (Mono& m) const
    {
        const float aA = std::exp (-1.0f / (attack * (float) kEngineRate));
        const float aR = std::exp (-1.0f / (release * (float) kEngineRate));
        auto curveDb = [this] (float in)
        {
            const float over = in - threshold;
            if (2 * over < -knee) return in;
            if (2 * std::abs (over) <= knee) return in + (1 / ratio - 1) * (over + knee / 2) * (over + knee / 2) / (2 * knee);
            return threshold + over / ratio;
        };
        const float makeup = dbToGain (-(curveDb (0.0f)) * 0.6f);
        float env = 0;
        for (auto& v : m)
        {
            const float lvl = std::abs (v);
            env = lvl > env ? aA * env + (1 - aA) * lvl : aR * env + (1 - aR) * lvl;
            const float inDb = juce::Decibels::gainToDecibels (env, -120.0f);
            const float gDb = curveDb (inDb) - inDb;
            v *= dbToGain (gDb) * makeup;
        }
    }
};

// OTT-style 3-band compressor (120 Hz / 2.5 kHz), parallel blend by depth.
inline void ott (Mono& m, float depth, float time, float up, float down)
{
    if (depth <= 0.0f) return;
    Mono lo = m, mid = m, hi = m;
    filter (lo, Biquad::lowpass, 120);
    filter (mid, Biquad::highpass, 120); filter (mid, Biquad::lowpass, 2500);
    filter (hi, Biquad::highpass, 2500);
    Compressor c;
    c.threshold = -6 - 54 * depth * (0.4f + 0.6f * down);
    c.ratio = 1 + 19 * depth * down;
    c.attack = 0.0005f + 0.06f * time * time;
    c.release = 0.01f + 0.6f * time;
    c.knee = 4;
    const float g = 1 + depth * up * 7;
    c.run (lo); c.run (mid); c.run (hi);
    for (size_t i = 0; i < m.size(); ++i)
        m[i] = m[i] * (1 - depth) + (lo[i] + mid[i] + hi[i]) * g * depth;
}
inline void ott (Stereo& s, float depth, float time, float up, float down)
{
    ott (s.l, depth, time, up, down); ott (s.r, depth, time, up, down);
}

//==============================================================================
// Envelope helpers (Web Audio setTargetAtTime / ramps).
// Attack 0 -> level in 1 ms, then exponential decay with time constant tau starting at t0.
inline float adEnv (double t, float level, double tau, double t0 = 0.002)
{
    if (t < 0.001) return level * (float) (t / 0.001);
    if (t < t0) return level;
    return level * (float) std::exp (-(t - t0) / std::max (1e-5, tau));
}
// exponential ramp v0 -> v1 over T seconds, then hold v1
inline double expRamp (double t, double v0, double v1, double T)
{
    if (t >= T || T <= 0) return v1;
    return v0 * std::pow (v1 / v0, t / T);
}
// square chop 55% duty, returns 1/0; rate < 0.5 = always on
inline float chop (double t, double rate)
{
    if (rate < 0.5) return 1.0f;
    const double per = 1.0 / rate; const double ph = std::fmod (t, per);
    return ph < per * 0.55 ? 1.0f : 0.0f;
}

//==============================================================================
// Serum-style phaser: chain of 1st-order allpasses swept by an LFO, with feedback; out = dry/2 + wet/2 at full mix.
inline void phaser (Stereo& s, double rate, int poles, float depth, float depth2, double freq, float feedback, float phaseDeg, float mix)
{
    if (mix <= 0.0f) return;
    for (int ch = 0; ch < 2; ++ch)
    {
        Mono& m = ch == 0 ? s.l : s.r;
        std::vector<double> z ((size_t) poles, 0.0);
        double fbSample = 0;
        const double ph0 = ch == 0 ? 0.0 : phaseDeg / 360.0;
        for (size_t i = 0; i < m.size(); ++i)
        {
            const double t = (double) i / kEngineRate;
            const double lfo = std::sin (juce::MathConstants<double>::twoPi * (rate * t + ph0));
            const double fc = juce::jlimit (20.0, 20000.0, freq * std::pow (2.0, depth * 5.0 * lfo));
            double y = (double) m[i] + fbSample * feedback;
            for (int k = 0; k < poles; ++k)
            {
                const double fk = std::min (20000.0, fc * (1.0 + depth2 * 3.0 * k)); // DEPTH 2 spreads the notches
                const double tn = std::tan (juce::MathConstants<double>::pi * fk / kEngineRate), a = (tn - 1) / (tn + 1);
                const double out = a * y + z[(size_t) k];
                z[(size_t) k] = y - a * out;
                y = out;
            }
            fbSample = y;
            m[i] = (float) (m[i] * (1.0 - 0.5 * mix) + y * 0.5 * mix);
        }
    }
}

} // namespace gun
