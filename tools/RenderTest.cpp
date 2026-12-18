// Headless test: renders guns with default settings (and a few variations) to WAV files.
// usage: GunmanRenderTest <libraryDir> <outDir>
#include "../Source/GunEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>

static void writeWav (const gun::Stereo& s, const juce::File& f)
{
    juce::AudioBuffer<float> b (2, (int) s.size());
    std::copy (s.l.begin(), s.l.end(), b.getWritePointer (0));
    std::copy (s.r.begin(), s.r.end(), b.getWritePointer (1));
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), gun::kEngineRate, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 3) { std::cerr << "usage: GunmanRenderTest <libraryDir> <outDir>\n"; return 2; }
    gun::Library lib; lib.setRoot (juce::File (argv[1]));
    juce::File out (argv[2]); out.createDirectory();
    std::cout << "library entries: " << lib.list ({}).size() << "\n";

    auto p = gun::Snapshot::defaults();
    gun::Sources s;
    s.input = lib.get ("Noise/Grit/grit_circularsaw_01.wav");
    s.transient = lib.get ("Transients/Anvil/anvil_forge_01.wav");
    s.noise = lib.get ("Noise/Grit/grit_fizz_synth_01.wav");
    s.cvIr = lib.get ("IR/Metal/ir_steel_pipe_01.wav");
    s.rvIr = lib.get ("IR/Spaces/ir_bunker_01.wav");
    s.sfCvIr = lib.get ("IR/Organic/ir_throat_tube_01.wav");
    if (! s.input) { std::cerr << "input sample missing\n"; return 1; }

    int fails = 0;
    auto run = [&] (const char* name, gun::Snapshot q, int note)
    {
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto g = gun::renderGun (q, s, note);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
        float pk = 0; double rms = 0; bool finite = true;
        for (size_t i = 0; i < g.size(); ++i) { pk = std::max ({ pk, std::abs (g.l[i]), std::abs (g.r[i]) }); rms += g.l[i] * g.l[i]; finite &= std::isfinite (g.l[i]) && std::isfinite (g.r[i]); }
        rms = std::sqrt (rms / (double) g.size());
        const bool ok = finite && pk > 0.5f && pk < 1.0f && rms > 0.01;
        fails += ok ? 0 : 1;
        std::cout << (ok ? "OK   " : "FAIL ") << name << " note " << note << "  len " << g.size() / gun::kEngineRate << " s  peak " << pk << "  rms " << rms << "  " << (int) ms << " ms\n";
        writeWav (g, out.getChildFile (juce::String (name) + "_" + juce::String (note) + ".wav"));
    };
    run ("default", p, 30); run ("default", p, 37); run ("default", p, 42);
    auto all = p; for (auto id : { "on_sfFm", "on_sfDs", "on_sfOt", "on_sfCv", "on_sfFl", "on_rg" }) all.v[id] = 1; all.v["gtChop"] = 16; all.v["fadeIn"] = 20;
    run ("all_fx", all, 30);
    auto dry = p; for (auto& b : gun::boolDefs()) if (juce::String (b.id).startsWith ("on_")) dry.v[b.id] = 0;
    run ("dry", dry, 30);
    for (int m = 0; m < 7; ++m) { auto q = p; q.v["dAmode"] = (float) m; q.v["dBmode"] = (float) ((m + 3) % 7); run (("dist" + juce::String (m)).toRawUTF8(), q, 30); }
    auto syn = p; syn.v["trSrc"] = 1; syn.v["nzSrc"] = 0; run ("synth_src", syn, 30);
    std::cout << (fails ? "FAILED: " + std::to_string (fails) : std::string ("ALL OK")) << "\n";
    return fails ? 1 : 0;
}
