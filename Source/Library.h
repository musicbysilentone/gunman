// GUNMAN – sample library: scans <root>/{Transients,Noise,IR}/<Category>/*.wav and loads files at 48 kHz.
#pragma once
#include "DSP.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>
#include <mutex>
#include <memory>

namespace gun
{
struct LibEntry
{
    juce::String rel;      // "Transients/Anvil/anvil_forge_01.wav" (always '/')
    juce::String type;     // transient | noise | ir
    juce::String category; // folder name
    juce::String name;     // display name
};

// Decoded audio at the engine rate; channel 1 empty when mono.
struct Audio
{
    Mono l, r;
    double seconds() const { return (double) l.size() / kEngineRate; }
    Mono mono() const
    {
        if (r.empty()) return l;
        Mono m (l.size());
        for (size_t i = 0; i < l.size(); ++i) m[i] = 0.5f * (l[i] + r[i]);
        return m;
    }
    IR asIR() const { IR ir; ir.l = l; ir.r = r; return ir; }
};
using AudioPtr = std::shared_ptr<const Audio>;

class Library
{
public:
    Library() { formats.registerBasicFormats(); }

    static juce::File defaultRoot()
    {
       #if JUCE_WINDOWS
        return juce::File ("C:\\Users\\Public\\Documents\\GUNMAN\\Library");
       #elif JUCE_MAC
        return juce::File ("/Users/Shared/GUNMAN/Library");
       #else
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("GUNMAN/Library");
       #endif
    }

    void setRoot (const juce::File& dir)
    {
        std::lock_guard<std::mutex> g (lock);
        root = dir; entries.clear(); cache.clear();
        static const std::pair<const char*, const char*> kinds[] = { { "Body", "body" }, { "Transients", "transient" }, { "Noise", "noise" }, { "IR", "ir" } };
        for (auto& [folder, type] : kinds)
        {
            auto base = dir.getChildFile (folder);
            if (! base.isDirectory()) continue;
            auto cats = base.findChildFiles (juce::File::findDirectories, false);
            cats.sort();
            for (auto& c : cats)
            {
                auto files = c.findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac");
                files.sort();
                for (auto& f : files)
                    entries.push_back ({ juce::String (folder) + "/" + c.getFileName() + "/" + f.getFileName(), type, c.getFileName(), prettyName (f) });
            }
        }
    }

    juce::File getRoot() const { return root; }
    bool isValid() const { std::lock_guard<std::mutex> g (lock); return ! entries.empty(); }

    std::vector<LibEntry> list (const juce::String& type) const
    {
        std::lock_guard<std::mutex> g (lock);
        std::vector<LibEntry> out;
        for (auto& e : entries) if (type.isEmpty() || e.type == type) out.push_back (e);
        return out;
    }

    // Load a library file by relative path (cached).
    AudioPtr get (const juce::String& rel)
    {
        {
            std::lock_guard<std::mutex> g (lock);
            auto it = cache.find (rel);
            if (it != cache.end()) return it->second;
        }
        auto a = loadFile (root.getChildFile (rel.replaceCharacter ('/', juce::File::getSeparatorChar())));
        std::lock_guard<std::mutex> g (lock);
        if (a) cache[rel] = a;
        return a;
    }

    AudioPtr loadFile (const juce::File& f)
    {
        std::unique_ptr<juce::AudioFormatReader> rd (formats.createReaderFor (f));
        if (rd == nullptr || rd->lengthInSamples <= 0) return nullptr;
        const int len = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (rd->sampleRate * 30)); // cap 30 s
        const int nch = (int) juce::jmin (2u, rd->numChannels);
        juce::AudioBuffer<float> buf (nch, len);
        rd->read (&buf, 0, len, 0, true, nch > 1);
        auto a = std::make_shared<Audio>();
        const double ratio = rd->sampleRate / kEngineRate;
        auto conv = [&] (int ch)
        {
            Mono src (buf.getReadPointer (ch), buf.getReadPointer (ch) + len);
            return std::abs (ratio - 1.0) < 1e-6 ? src : resample (src, ratio);
        };
        a->l = conv (0);
        if (nch > 1) a->r = conv (1);
        return a;
    }

    static juce::String prettyName (const juce::File& f)
    {
        auto s = f.getFileNameWithoutExtension().replaceCharacter ('_', ' ');
        juce::StringArray w; w.addTokens (s, " ", "");
        for (auto& t : w) t = t.substring (0, 1).toUpperCase() + t.substring (1);
        if (w.size() > 1 && (w[0] == "Ir" || w[0] == "Body")) w.remove (0);
        return w.joinIntoString (" ");
    }

private:
    mutable std::mutex lock;
    juce::File root;
    std::vector<LibEntry> entries;
    std::map<juce::String, AudioPtr> cache;
    juce::AudioFormatManager formats;
};
} // namespace gun
