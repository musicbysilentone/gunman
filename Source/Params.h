// GUNMAN – parameter table. One source of truth for automation, GUI and docs.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>
#include <string>

namespace gun
{
enum class Unit { pct, hz, ms, st, db, sec, ratio, q, oct, rate, deg, lfo };

struct FloatDef
{
    const char* id; const char* label; float min, max, def; bool log; Unit unit;
};

// clang-format off
inline const std::vector<FloatDef>& floatDefs()
{
    static const std::vector<FloatDef> d {
        // The Victim (input sample)
        { "inStart", "START", 0, 400, 0, false, Unit::ms }, { "inTune", "TUNE", -24, 24, 0, false, Unit::st }, { "inGain", "GAIN", -12, 12, 0, false, Unit::db },
        { "inFadeIn", "FADE IN", 0, 500, 0, false, Unit::ms }, { "inFadeOut", "FADE OUT", 0, 1000, 40, false, Unit::ms },
        // I Transient
        { "trLevel", "LEVEL", 0, 1, .7f, false, Unit::pct }, { "trTone", "TONE", 100, 9000, 1800, true, Unit::hz },
        { "trPitch", "PITCH", 0, 48, 24, false, Unit::st }, { "trDecay", "DECAY", 5, 400, 60, true, Unit::ms },
        // II Noise
        { "nzLevel", "LEVEL", 0, 1, .3f, false, Unit::pct }, { "nzColor", "COLOR", 200, 14000, 3500, true, Unit::hz },
        { "nzWidth", "WIDTH", .3f, 8, 1, false, Unit::q }, { "nzDecay", "DECAY", 20, 1500, 160, true, Unit::ms }, { "nzGate", "GATE", 0, 64, 0, false, Unit::rate },
        // III Body
        { "bdLevel", "LEVEL", 0, 1, .85f, false, Unit::pct }, { "bdDrive", "DRIVE", 0, 48, 8, false, Unit::db },
        { "bdFold", "FOLD", 0, 1, .1f, false, Unit::pct }, { "bdWidth", "WIDTH", 0, 1, .3f, false, Unit::pct },
        // IV Sub
        { "sbLevel", "LEVEL", 0, 1, .7f, false, Unit::pct }, { "sbPunch", "PUNCH", 0, 24, 7, false, Unit::st },
        { "sbDrive", "TUBE", 0, 36, 14, false, Unit::db }, { "sbComp", "COMP", 0, 1, .6f, false, Unit::pct }, { "sbLength", "LENGTH", 20, 2000, 250, true, Unit::ms }, { "sbXover", "X-OVER", 40, 300, 110, false, Unit::hz },
        // The Weapon (macros + output)
        { "caliber", "CALIBER", -12, 12, 0, false, Unit::st }, { "recoil", "RECOIL", 0, 1, .5f, false, Unit::pct },
        { "carnage", "CARNAGE", 0, 1, .4f, false, Unit::pct }, { "length", "LENGTH", .1f, 2, .8f, false, Unit::sec },
        { "fadeIn", "FADE IN", 0, 250, 0, false, Unit::ms }, { "fadeOut", "FADE OUT", 1, 800, 12, true, Unit::ms },
        // The Torture (sample FX)
        { "sfFmRatio", "RATIO", .25f, 8, 1, true, Unit::ratio }, { "sfFmDepth", "DEPTH", 0, 1, .35f, false, Unit::pct }, { "sfFmMix", "MIX", 0, 1, .7f, false, Unit::pct },
        { "sfDsDrive", "DRIVE", 0, 48, 18, false, Unit::db }, { "sfDsAsym", "ASYM", 0, 1, .2f, false, Unit::pct }, { "sfDsMix", "MIX", 0, 1, .8f, false, Unit::pct },
        { "sfOtDepth", "DEPTH", 0, 1, .6f, false, Unit::pct }, { "sfOtTime", "TIME", 0, 1, .3f, false, Unit::pct },
        { "sfCvMix", "MIX", 0, 1, .5f, false, Unit::pct },
        { "sfFlFreq", "FREQ", 60, 18000, 1800, true, Unit::hz }, { "sfFlRes", "RES", .5f, 20, 3, true, Unit::q }, { "sfFlEnv", "ENV", -4, 4, 2, false, Unit::oct },
        // The Ritual (chain)
        { "peAmt", "AMOUNT", 0, 48, 24, false, Unit::st }, { "peTime", "TIME", 5, 250, 45, true, Unit::ms },
        { "cbFb", "FEEDBACK", 0, .97f, .7f, false, Unit::pct }, { "cbMix", "MIX", 0, 1, .4f, false, Unit::pct }, { "cbOct", "TUNE", -12, 24, 0, false, Unit::st },
        { "dAdrive", "DRIVE", 0, 48, 10, false, Unit::db }, { "dAasym", "ASYM", 0, 1, .15f, false, Unit::pct }, { "dAtone", "TONE", 600, 20000, 8000, true, Unit::hz }, { "dAmix", "MIX", 0, 1, .7f, false, Unit::pct },
        { "dBdrive", "DRIVE", 0, 48, 8, false, Unit::db }, { "dBasym", "ASYM", 0, 1, .1f, false, Unit::pct }, { "dBtone", "TONE", 600, 20000, 12000, true, Unit::hz }, { "dBmix", "MIX", 0, 1, .85f, false, Unit::pct },
        { "cvMix", "MIX", 0, 1, .55f, false, Unit::pct },
        { "ottDepth", "DEPTH", 0, 1, .6f, false, Unit::pct }, { "ottTime", "TIME", 0, 1, .3f, false, Unit::pct }, { "ottUp", "UPWARD", 0, 1, .7f, false, Unit::pct }, { "ottDown", "DOWNWARD", 0, 1, .8f, false, Unit::pct },
        { "fmMix", "MIX", 0, 1, .45f, false, Unit::pct }, { "fmTime", "SWEEP", 20, 800, 220, true, Unit::ms },
        { "rgFreq", "FREQ", 10, 2000, 37, true, Unit::hz }, { "rgMix", "MIX", 0, 1, .4f, false, Unit::pct },
        { "gtChop", "CHOP", 0, 64, 0, false, Unit::rate },
        { "rvMix", "MIX", 0, 1, .12f, false, Unit::pct },
        { "clDrive", "DRIVE", 0, 24, 4, false, Unit::db },
        // Master: MASH (sub + gun glued through tube + OTT) and the output phaser
        { "mash", "MASH", 0, 1, .6f, false, Unit::pct },
        { "phRate", "RATE", .01f, 20, .2f, true, Unit::lfo }, { "phDepth", "DEPTH", 0, 1, .1f, false, Unit::pct }, { "phDepth2", "DEPTH 2", 0, 1, .1f, false, Unit::pct },
        { "phFreq", "FREQ", 20, 18000, 80, true, Unit::hz }, { "phFeedback", "FEEDBACK", 0, .95f, .1f, false, Unit::pct },
        { "phPhase", "PHASE", 0, 360, 180, false, Unit::deg }, { "phMix", "MIX", 0, 1, 1, false, Unit::pct },
    };
    return d;
}

struct ChoiceDef { const char* id; const char* label; juce::StringArray items; int def; };
inline const std::vector<ChoiceDef>& choiceDefs()
{
    static const std::vector<ChoiceDef> d {
        { "trSrc", "TRANSIENT SOURCE", { "INPUT", "SYNTH", "LIB", "USER" }, 2 },
        { "nzSrc", "NOISE SOURCE", { "INPUT", "SYNTH", "LIB", "USER" }, 1 },
        { "sfFmShape", "FM SHAPE", { "SINE", "TRIANGLE", "SAW", "SQUARE" }, 0 },
        { "sfDsMode", "SAMPLE DIST MODE", { "TANH", "HARD CLIP", "FOLD", "SINE FOLD", "RECTIFY", "TUBE", "CRUSH" }, 5 },
        { "sfFlType", "FILTER TYPE", { "LOW PASS", "BAND PASS", "HIGH PASS", "NOTCH", "PEAK" }, 1 },
        { "dAmode", "DIST A MODE", { "TANH", "HARD CLIP", "FOLD", "SINE FOLD", "RECTIFY", "TUBE", "CRUSH" }, 0 },
        { "dBmode", "DIST B MODE", { "TANH", "HARD CLIP", "FOLD", "SINE FOLD", "RECTIFY", "TUBE", "CRUSH" }, 5 },
        { "phPoles", "PHASER POLES", { "2", "4", "6", "8", "12" }, 1 },
        { "fmVowel", "FORMANT VOWEL", { "UH > I", "A > O", "I > U", "O > A", "U > A" }, 0 },
        { "mode", "VOICE MODE", { "MONO", "POLY" }, 0 },
    };
    return d;
}

struct BoolDef { const char* id; const char* label; bool def; };
inline const std::vector<BoolDef>& boolDefs()
{
    static const std::vector<BoolDef> d {
        { "on_sfFm", "FM MOD ON", false }, { "on_sfDs", "SAMPLE DIST ON", false }, { "on_sfOt", "SAMPLE OTT ON", false },
        { "on_sfCv", "SAMPLE CONV ON", false }, { "on_sfFl", "SAMPLE FILTER ON", false },
        { "on_pe", "PITCH ENV ON", true }, { "on_cb", "COMB ON", true }, { "on_dA", "DIST A ON", true }, { "on_dB", "DIST B ON", false },
        { "on_cv", "CONVOLVER ON", true }, { "on_ott", "OTT ON", true }, { "on_fm", "FORMANT ON", false }, { "on_ph", "PHASER ON", true }, { "on_rg", "RING MOD ON", false },
        { "on_gt", "GATE ON", true }, { "on_rv", "REVERB ON", true }, { "on_cl", "CLIPPER ON", true },
        { "cvKey", "CONV KEY-TRACK", true },
        { "mute_tr", "MUTE TRANSIENT", false }, { "mute_nz", "MUTE NOISE", false }, { "mute_bd", "MUTE BODY", false }, { "mute_sb", "MUTE SUB", false },
        { "solo_tr", "SOLO TRANSIENT", false }, { "solo_nz", "SOLO NOISE", false }, { "solo_bd", "SOLO BODY", false }, { "solo_sb", "SOLO SUB", false },
    };
    return d;
}
// clang-format on

inline juce::String formatValue (Unit u, float v)
{
    switch (u)
    {
        case Unit::pct:   return juce::String (juce::roundToInt (v * 100)) + "%";
        case Unit::hz:    return v >= 1000 ? juce::String (v / 1000, 1) + "k" : juce::String (juce::roundToInt (v)) + " Hz";
        case Unit::ms:    return juce::String (juce::roundToInt (v)) + " ms";
        case Unit::st:    return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) + " st";
        case Unit::db:    return (v > 0 ? "+" : "") + juce::String (v, 1) + " dB";
        case Unit::sec:   return juce::String (v, 2) + " s";
        case Unit::ratio: return juce::String (v, 2) + "x";
        case Unit::q:     return "Q " + juce::String (v, 1);
        case Unit::oct:   return (v > 0 ? "+" : "") + juce::String (v, 1) + " oct";
        case Unit::rate:  return v < 0.5f ? juce::String ("off") : juce::String (juce::roundToInt (v)) + " Hz";
        case Unit::lfo:   return juce::String (v, v < 1 ? 2 : 1) + " Hz";
        case Unit::deg:   return juce::String (juce::roundToInt (v)) + juce::String::fromUTF8 ("\xc2\xb0");
    }
    return juce::String (v);
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& f : floatDefs())
    {
        juce::NormalisableRange<float> r (f.min, f.max);
        if (f.log) r = juce::NormalisableRange<float> (f.min, f.max,
                         [] (float a, float b, float t) { return a * std::pow (b / a, t); },
                         [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); });
        const auto unit = f.unit;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { f.id, 1 }, f.label, r, f.def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([unit] (float v, int) { return formatValue (unit, v); })));
    }
    for (auto& c : choiceDefs())
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { c.id, 1 }, c.label, c.items, c.def));
    for (auto& b : boolDefs())
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { b.id, 1 }, b.label, b.def));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "root", 1 }, "ROOT NOTE", 24, 59, 30));
    return layout;
}

// Plain snapshot of every parameter, taken once per render (thread-safe reads of atomics).
struct Snapshot
{
    std::map<std::string, float> v;
    float operator[] (const char* id) const { auto it = v.find (id); jassert (it != v.end()); return it != v.end() ? it->second : 0.0f; }
    bool on (const char* id) const { return (*this)[id] > 0.5f; }
    int  ch (const char* id) const { return juce::roundToInt ((*this)[id]); }

    static Snapshot defaults()
    {
        Snapshot out;
        for (auto& f : floatDefs()) out.v[f.id] = f.def;
        for (auto& c : choiceDefs()) out.v[c.id] = (float) c.def;
        for (auto& b : boolDefs()) out.v[b.id] = b.def ? 1.0f : 0.0f;
        out.v["root"] = 30;
        return out;
    }

    static Snapshot take (juce::AudioProcessorValueTreeState& s)
    {
        Snapshot out;
        for (auto* p : s.processor.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
                out.v[r->getParameterID().toStdString()] = r->convertFrom0to1 (r->getValue());
        return out;
    }
};
} // namespace gun
