// GUNMAN – the gun renderer. Renders one complete gun for one MIDI note, offline, at 48 kHz.
// Signal flow (see docs):  Transient + Noise + Body(sample -> Torture -> drive -> comb) + Sub
//                          -> Ritual chain -> fades -> reverb -> clipper -> normalize
#pragma once
#include "DSP.h"
#include "Library.h"
#include "Params.h"
#include <array>

namespace gun
{
struct Sources
{
    AudioPtr input;            // the victim (body)
    AudioPtr transient, noise; // resolved LIB or USER buffers (nullptr if not available)
    AudioPtr cvIr, rvIr, sfCvIr;
};

namespace detail
{
    inline const Mono& synthTransient()
    {
        static const Mono b = [] {
            juce::Random r (666); Mono m ((size_t) (0.04 * kEngineRate));
            for (size_t i = 0; i < m.size(); ++i) m[i] = (i == 0 ? 1.0f : 0.0f) + (r.nextFloat() * 2 - 1) * std::exp (-(float) i / 90.0f) * 0.8f;
            return m; }();
        return b;
    }
    inline const Mono& synthNoise()
    {
        static const Mono b = [] {
            juce::Random r (13); Mono m ((size_t) (2 * kEngineRate));
            for (auto& v : m) v = r.nextFloat() * 2 - 1;
            return m; }();
        return b;
    }
    inline Mono slice (const Mono& b, double from, double dur)
    {
        if (b.empty()) return {};
        const size_t s = std::min (b.size() - 1, (size_t) (from * kEngineRate));
        const size_t n = std::max<size_t> (1, std::min (b.size() - s, (size_t) (dur * kEngineRate)));
        Mono o (n);
        for (size_t i = 0; i < n; ++i) o[i] = b[s + i] * (i + 200 > n ? (float) (n - i) / 200.0f : 1.0f);
        return o;
    }
    inline Mono combIR (double f, double fb)
    {
        const size_t n = (size_t) (0.4 * kEngineRate);
        Mono d (n, 0.0f);
        const double per = kEngineRate / std::max (20.0, f);
        double a = 1, e = 0;
        for (double t = 0; t < (double) n - 1 && a > 1e-4; t += per)
        {
            const size_t i = (size_t) t; const double fr = t - (double) i;
            d[i] += (float) (a * (1 - fr)); d[i + 1] += (float) (a * fr); e += a * a; a *= fb;
        }
        const float s = (float) (1.0 / std::sqrt (e));
        for (auto& v : d) v *= s;
        return d;
    }
    inline int crushLevels (float driveDb) { return std::max (3, juce::roundToInt (40.0f / (1.0f + driveDb / 5.0f))); }

    inline float shapeOsc (int shape, double ph)
    {
        ph -= std::floor (ph);
        switch (shape)
        {
            case 1: return (float) (ph < 0.25 ? 4 * ph : ph < 0.75 ? 2 - 4 * ph : 4 * ph - 4); // triangle
            case 2: return (float) (2 * ph - 1);                                              // saw
            case 3: return ph < 0.5 ? 1.0f : -1.0f;                                           // square
            default: return (float) std::sin (juce::MathConstants<double>::twoPi * ph);       // sine
        }
    }

    inline const std::array<std::array<float, 3>, 5>& formantTable()
    {
        static const std::array<std::array<float, 3>, 5> t { { { 640, 1190, 2390 },   // ʌ
                                                               { 730, 1090, 2440 },   // a
                                                               { 270, 2290, 3010 },   // i
                                                               { 300, 870, 2240 },    // u
                                                               { 570, 840, 2410 } } };// o
        return t;
    }
    // vowel choice index -> (from, to) indices in formantTable
    inline std::pair<int, int> vowelPair (int choice)
    {
        static const std::pair<int, int> p[] = { { 0, 2 }, { 1, 4 }, { 2, 3 }, { 4, 1 }, { 3, 1 } };
        return p[juce::jlimit (0, 4, choice)];
    }

    // time-varying biquad: freq(t) evaluated every 16 samples
    template <typename FreqFn>
    inline void sweptFilter (Mono& m, Biquad::Type type, FreqFn freqAt, double q, double gainDb = 0)
    {
        Biquad b;
        for (size_t i = 0; i < m.size(); ++i)
        {
            if ((i & 15) == 0) { const double z1 = b.z1, z2 = b.z2; b.set (type, freqAt ((double) i / kEngineRate), q, gainDb); b.z1 = z1; b.z2 = z2; }
            m[i] = b.process (m[i]);
        }
    }
} // namespace detail

//==============================================================================
// The Torture: effects applied to the victim sample only (before body drive).
inline void sampleFx (Mono& x, const Snapshot& p, const Sources& s, double f0, double ratio)
{
    using namespace detail;
    const size_t N = x.size();
    if (p.on ("on_sfFm"))
    {
        const double base = 0.008, depth = p["sfFmDepth"] * 0.0045, freq = std::min (18000.0, f0 * p["sfFmRatio"]);
        const float mix = p["sfFmMix"]; const int shape = p.ch ("sfFmShape");
        Mono out (N);
        for (size_t i = 0; i < N; ++i)
        {
            const double t = (double) i / kEngineRate;
            const float dry = readLinear (x, (double) i - base * kEngineRate);
            const float wet = readLinear (x, (double) i - (base + depth * shapeOsc (shape, freq * t)) * kEngineRate);
            out[i] = dry * (1 - mix) + wet * mix;
        }
        x.swap (out);
    }
    if (p.on ("on_sfDs"))
    {
        const auto mode = (DistMode) p.ch ("sfDsMode"); const float d = p["sfDsDrive"], g = dbToGain (d), asym = p["sfDsAsym"], mix = p["sfDsMix"];
        const int lv = crushLevels (d);
        Mono wet = x;
        shapeOversampled (wet, [=] (float v) { return distCurve (mode, v, g, asym, lv); });
        filter (wet, Biquad::highpass, 30);
        for (size_t i = 0; i < N; ++i) x[i] = x[i] * (1 - mix) + wet[i] * 0.8f * mix;
    }
    if (p.on ("on_sfOt")) ott (x, p["sfOtDepth"], p["sfOtTime"], 0.7f, 0.8f);
    if (p.on ("on_sfCv") && s.sfCvIr)
    {
        IR ir = resample (s.sfCvIr->asIR(), ratio);
        IR mono; mono.l = ir.l;
        if (ir.stereo()) for (size_t i = 0; i < mono.l.size(); ++i) mono.l[i] = 0.5f * (ir.l[i] + ir.r[i]);
        Mono src = x; filter (src, Biquad::highpass, 210); filter (src, Biquad::highpass, 210);
        Mono wet = convolve (src, mono.l);
        filter (wet, Biquad::highpass, 210);
        const float sc = mono.normalizeScale(), m = p["sfCvMix"];
        for (size_t i = 0; i < N; ++i) x[i] = x[i] * (1 - m * 0.3f) + wet[i] * sc * m * 1.6f;
    }
    if (p.on ("on_sfFl"))
    {
        static const Biquad::Type types[] = { Biquad::lowpass, Biquad::bandpass, Biquad::highpass, Biquad::notch, Biquad::peaking };
        const auto type = types[juce::jlimit (0, 4, p.ch ("sfFlType"))];
        const double f = std::min (18000.0, p["sfFlFreq"] * ratio), f1 = juce::jlimit (20.0, 18000.0, f * std::pow (2.0, (double) p["sfFlEnv"]));
        sweptFilter (x, type, [=] (double t) { return expRamp (t, f1, f, 0.15); }, p["sfFlRes"], type == Biquad::peaking ? 15.0 : 0.0);
    }
}

//==============================================================================
inline Stereo renderGun (const Snapshot& p, const Sources& s, int note, const std::function<bool()>& cancelled = {})
{
   #define GUN_CANCEL_POINT if (cancelled && cancelled()) return {};
    using namespace detail;
    const int root = p.ch ("root");
    const double semis = note - root + p["caliber"], ratio = std::pow (2.0, semis / 12.0);
    const double f0 = 440.0 * std::pow (2.0, (note + p["caliber"] - 69.0) / 12.0);
    const double len = p["length"], tail = p.on ("on_rv") ? 0.3 : 0.02;
    const size_t N = (size_t) std::ceil ((len + tail) * kEngineRate);
    const float carn = 0.5f + p["carnage"], rec = p["recoil"] * 2.0f;
    const bool anySolo = p.on ("solo_tr") || p.on ("solo_nz") || p.on ("solo_bd") || p.on ("solo_sb");
    auto audible = [&] (const char* l) { return anySolo ? p.on ((juce::String ("solo_") + l).toRawUTF8()) : ! p.on ((juce::String ("mute_") + l).toRawUTF8()); };
    const Mono input = s.input ? s.input->mono() : Mono();
    auto T = [] (size_t i) { return (double) i / kEngineRate; };

    Stereo pre (N);
    Mono sub (N, 0.0f);

    // ---- I transient
    if (audible ("tr"))
    {
        const int src = p.ch ("trSrc");
        Mono b = src == 1 ? synthTransient() : src == 0 ? slice (input, p["inStart"] / 1000.0, 0.06) : (s.transient ? s.transient->mono() : Mono());
        if (! b.empty())
        {
            Mono x (N, 0.0f);
            const double R0 = std::pow (2.0, p["trPitch"] / 12.0), Tr = std::max (0.005, p["trDecay"] / 2000.0);
            double pos = 0;
            for (size_t i = 0; i < N && pos < (double) b.size(); ++i) { x[i] = readLinear (b, pos); pos += expRamp (T (i), R0, 1.0, Tr); }
            filter (x, Biquad::highpass, p["trTone"]);
            const float lvl = p["trLevel"] * std::min (1.6f, 0.4f + rec * 0.6f);
            const double tau = (p["trDecay"] / 1000.0 * 2.0) / 3.0;
            for (size_t i = 0; i < N; ++i) x[i] *= adEnv (T (i), lvl, tau);
            pre.addMono (x);
        }
    }
    // ---- II noise
    if (audible ("nz"))
    {
        const int src = p.ch ("nzSrc");
        Mono b = src == 1 ? synthNoise() : src == 0 ? input : (s.noise ? s.noise->mono() : Mono());
        if (! b.empty())
        {
            Mono x (N);
            size_t off = src == 0 ? std::min (b.size() - 1, (size_t) (p["inStart"] / 1000.0 * kEngineRate)) : 0;
            for (size_t i = 0; i < N; ++i) x[i] = b[(off + i) % b.size()];
            filter (x, Biquad::bandpass, p["nzColor"], p["nzWidth"]);
            const double tau = (p["nzDecay"] / 1000.0) / 3.0;
            for (size_t i = 0; i < N; ++i) x[i] *= adEnv (T (i), p["nzLevel"], tau) * chop (T (i), p["nzGate"]);
            pre.addMono (x);
        }
    }
    GUN_CANCEL_POINT
    // ---- III body (re-tuned with the note)
    if (audible ("bd") && ! input.empty())
    {
        Mono x (N, 0.0f);
        const double base = ratio * std::pow (2.0, p["inTune"] / 12.0);
        const double startPeak = base * std::pow (2.0, p["peAmt"] * std::min (2.0f, rec) / 12.0), peT = p["peTime"] / 1000.0;
        double pos = std::min ((double) input.size() - 1, p["inStart"] / 1000.0 * kEngineRate);
        const bool pe = p.on ("on_pe");
        const float g = dbToGain (p["inGain"]);
        size_t end = 0;
        for (size_t i = 0; i < N && pos < (double) input.size(); ++i, end = i)
        {
            x[i] = readLinear (input, pos) * g;
            pos += pe ? expRamp (T (i), startPeak, base, peT) : base;
        }
        // victim fade in / fade out (linear); the fade-out ends where the sample or the gun ends
        end = std::min (end, (size_t) (len * kEngineRate));
        const size_t fi = std::min (end, (size_t) (p["inFadeIn"] / 1000.0 * kEngineRate)), fo = std::min (end - fi, (size_t) (p["inFadeOut"] / 1000.0 * kEngineRate));
        for (size_t i = 0; i < fi; ++i) x[i] *= (float) i / (float) fi;
        for (size_t i = 0; i < fo; ++i) x[end - 1 - i] *= (float) i / (float) fo;
        for (size_t i = end; i < N; ++i) x[i] = 0.0f;
        sampleFx (x, p, s, f0, ratio);
        GUN_CANCEL_POINT
        const float dg = dbToGain (p["bdDrive"] * carn), fold = p["bdFold"];
        shapeOversampled (x, [=] (float v) { return bodyCurve (v, dg, fold, 0.0f); });
        if (p.on ("on_cb"))
        {
            const Mono wet = convolve (x, combIR (f0 * std::pow (2.0, p["cbOct"] / 12.0), p["cbFb"]));
            const float m = p["cbMix"];
            for (size_t i = 0; i < N; ++i) x[i] = x[i] * (1 - m * 0.8f) + wet[i] * m * 1.4f;
        }
        filter (x, Biquad::highpass, p["sbXover"] * 0.9);
        const size_t dl = (size_t) std::round (p["bdWidth"] * 0.018 * kEngineRate);
        const float lvl = p["bdLevel"];
        for (size_t i = 0; i < N; ++i) { pre.l[i] += x[i] * lvl; pre.r[i] += (i >= dl ? x[i - dl] : 0.0f) * lvl; }
    }
    // ---- IV sub: sine -> tube saturation -> compressor, then a linear pluck fade over the sub LENGTH
    if (audible ("sb"))
    {
        double ph = 0;
        const double fStart = f0 * std::pow (2.0, p["sbPunch"] / 12.0);
        for (size_t i = 0; i < N; ++i)
        {
            const double t = T (i);
            sub[i] = (float) std::sin (juce::MathConstants<double>::twoPi * ph) * (t < 0.003 ? (float) (t / 0.003) : 1.0f);
            ph += expRamp (t, fStart, f0, 0.035) / kEngineRate;
        }
        const float sd = p["sbDrive"], sg = dbToGain (sd);
        shapeOversampled (sub, [=] (float v) { return distCurve (DistMode::tube, v * 0.9f, sg, 0.0f, 3); });
        filter (sub, Biquad::highpass, 20);
        Compressor c; c.threshold = -4 - 26 * p["sbComp"]; c.ratio = 1 + 9 * p["sbComp"]; c.attack = 0.001f; c.release = 0.06f; c.knee = 3;
        c.run (sub);
        filter (sub, Biquad::lowpass, std::max (400.0, p["sbXover"] * 7.0)); // keep the tube grit, drop the fizz
        float pk = 0; for (auto v : sub) pk = std::max (pk, std::abs (v));
        if (pk > 1e-6f) for (auto& v : sub) v *= p["sbLevel"] / pk;
        // pluck: full level at the start, linear fade to silence at the sub LENGTH (after the compressor so it stays linear)
        const size_t sl = std::max<size_t> (1, (size_t) (p["sbLength"] / 1000.0 * kEngineRate));
        for (size_t i = 0; i < N; ++i) sub[i] *= i < sl ? 1.0f - (float) i / (float) sl : 0.0f;
    }
    GUN_CANCEL_POINT

    // ===== The Ritual =====
    Stereo& x = pre;
    for (const char* st : { "dA", "dB" })
    {
        const juce::String k (st);
        if (! p.on (("on_" + k).toRawUTF8())) continue;
        const auto mode = (DistMode) p.ch ((k + "mode").toRawUTF8());
        const float dDb = p[(k + "drive").toRawUTF8()] * carn, g = dbToGain (dDb), asym = p[(k + "asym").toRawUTF8()], mix = p[(k + "mix").toRawUTF8()];
        const int lv = crushLevels (dDb);
        Stereo wet = x;
        shapeOversampled (wet, [=] (float v) { return distCurve (mode, v, g, asym, lv); });
        filter (wet, Biquad::highpass, 30);
        filter (wet, Biquad::lowpass, p[(k + "tone").toRawUTF8()]);
        for (size_t i = 0; i < N; ++i) { x.l[i] = wet.l[i] * mix * 0.8f + x.l[i] * (1 - mix); x.r[i] = wet.r[i] * mix * 0.8f + x.r[i] * (1 - mix); }
        GUN_CANCEL_POINT
    }
    if (p.on ("on_cv") && s.cvIr)
    {
        IR ir = s.cvIr->asIR(); if (p.on ("cvKey")) ir = resample (ir, ratio);
        Stereo src = x; filter (src, Biquad::highpass, 210); filter (src, Biquad::highpass, 210); // convolve only >= 210 Hz
        Stereo wet = convolve (src, ir, true);
        filter (wet, Biquad::highpass, 210);
        const float m = p["cvMix"];
        x.scale (1 - m * 0.3f); x.add (wet, m * 1.6f);
        GUN_CANCEL_POINT
    }
    if (p.on ("on_ott")) ott (x, std::min (1.0f, p["ottDepth"] * carn), p["ottTime"], p["ottUp"], p["ottDown"]);
    GUN_CANCEL_POINT
    if (p.on ("on_fm"))
    {
        const auto [va, vb] = vowelPair (p.ch ("fmVowel"));
        const auto& F = formantTable();
        const double sr = std::sqrt (ratio), sweep = p["fmTime"] / 1000.0;
        const float gains[] = { 1.0f * 3, 0.7f * 3, 0.45f * 3 }, m = p["fmMix"];
        Stereo wet (N);
        for (int k = 0; k < 3; ++k)
        {
            const double fa = std::min (15000.0, F[(size_t) va][(size_t) k] * sr), fb = std::min (15000.0, F[(size_t) vb][(size_t) k] * sr);
            auto fAt = [=] (double t) { return t >= sweep ? fb : fa + (fb - fa) * t / sweep; };
            Mono l = x.l, r = x.r;
            sweptFilter (l, Biquad::bandpass, fAt, 6 + k * 2); sweptFilter (r, Biquad::bandpass, fAt, 6 + k * 2);
            for (size_t i = 0; i < N; ++i) { wet.l[i] += l[i] * gains[k]; wet.r[i] += r[i] * gains[k]; }
        }
        x.scale (1 - m); x.add (wet, m);
    }
    if (p.on ("on_rg"))
    {
        const double f = p["rgFreq"]; const float m = p["rgMix"];
        for (size_t i = 0; i < N; ++i)
        {
            const float o = (float) std::sin (juce::MathConstants<double>::twoPi * f * T (i));
            x.l[i] = x.l[i] * (1 - m) + x.l[i] * o * m; x.r[i] = x.r[i] * (1 - m) + x.r[i] * o * m;
        }
    }
    if (p.on ("on_gt") && p["gtChop"] >= 0.5f)
        for (size_t i = 0; i < N; ++i) { const float c = chop (T (i), p["gtChop"]); x.l[i] *= c; x.r[i] *= c; }

    // fades + length, linear (gun and sub end exactly at LENGTH)
    {
        const double fi = std::min (p["fadeIn"] / 1000.0, len * 0.9), fo = std::min (p["fadeOut"] / 1000.0, len - fi), foStart = std::max (fi, len - fo);
        for (size_t i = 0; i < N; ++i)
        {
            const double t = T (i);
            double e = fi > 0 && t < fi ? t / fi : 1.0;
            if (t >= len) e = 0; else if (t > foStart) e *= (len - t) / std::max (1e-6, len - foStart);
            x.l[i] *= (float) e; x.r[i] *= (float) e; sub[i] *= (float) e;
        }
    }
    // reverb on the gun only (never the sub), highpassed so it cannot leave a low tail
    if (p.on ("on_rv") && s.rvIr)
    {
        Stereo src = x; filter (src, Biquad::highpass, 210);
        Stereo wet = convolve (src, s.rvIr->asIR(), true);
        filter (wet, Biquad::highpass, 210);
        x.add (wet, p["rvMix"]);
        GUN_CANCEL_POINT
    }
    // MASH: sub + gun through one tube stage and OTT together -> the crunchy texture
    x.addMono (sub);
    if (const float mash = p["mash"]; mash > 0.0f)
    {
        Stereo wet = x;
        const float g = dbToGain (4.0f + 20.0f * mash);
        shapeOversampled (wet, [=] (float v) { return distCurve (DistMode::tube, v, g, 0.1f, 3); });
        filter (wet, Biquad::highpass, 20);
        ott (wet, 0.35f + 0.5f * mash, 0.2f, 0.6f, 0.7f);
        float pkx = 0, pkw = 0;
        for (size_t i = 0; i < N; ++i) { pkx = std::max (pkx, std::abs (x.l[i])); pkw = std::max (pkw, std::abs (wet.l[i])); }
        const float match = pkw > 1e-6f ? pkx / pkw : 1.0f;
        x.scale (1 - mash * 0.7f); x.add (wet, mash * 0.7f * match);
        GUN_CANCEL_POINT
    }
    if (p.on ("on_ph"))
    {
        static const int poleCounts[] = { 2, 4, 6, 8, 12 };
        phaser (x, p["phRate"], poleCounts[juce::jlimit (0, 4, p.ch ("phPoles"))], p["phDepth"], p["phDepth2"], p["phFreq"], p["phFeedback"], p["phPhase"], p["phMix"]);
    }
    if (p.on ("on_cl"))
    {
        const float g = dbToGain (p["clDrive"]);
        for (size_t i = 0; i < N; ++i) { x.l[i] = juce::jlimit (-1.0f, 1.0f, x.l[i] * g); x.r[i] = juce::jlimit (-1.0f, 1.0f, x.r[i] * g); }
    }
    // hard stop of any tail: linear fade to silence over the short tail after LENGTH
    {
        const size_t a0 = (size_t) (len * kEngineRate);
        for (size_t i = a0; i < N; ++i) { const float k = 1.0f - (float) (i - a0) / (float) std::max<size_t> (1, N - a0); x.l[i] *= k; x.r[i] *= k; }
    }
    float pk = 0;
    for (size_t i = 0; i < N; ++i) pk = std::max ({ pk, std::abs (x.l[i]), std::abs (x.r[i]) });
    if (pk > 1e-6f) x.scale (0.966f / pk);
    return x;
   #undef GUN_CANCEL_POINT
}
} // namespace gun
