// GUNMAN – audio processor: parameters, background renderer with per-note cache, MIDI voices, state.
#pragma once
#include "GunEngine.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include <map>

class GunmanProcessor : public juce::AudioProcessor,
                        private juce::AudioProcessorValueTreeState::Listener,
                        private juce::Thread
{
public:
    GunmanProcessor();
    ~GunmanProcessor() override;

    // ---- AudioProcessor
    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GUNMAN"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- used by the editor
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    gun::Library library;

    enum class Slot { input, transient, noise };
    static const char* keyFor (Slot s) { return s == Slot::input ? "inLib" : s == Slot::transient ? "trLib" : "nzLib"; }

    juce::String getString (const juce::String& key) const { return apvts.state.getProperty (key).toString(); }
    void setLibrarySample (const juce::String& key, const juce::String& rel);   // inLib, trLib, nzLib, cvIr, rvIr, sfCvIr
    void stepLibrarySample (const juce::String& key, const juce::String& type, int delta);
    bool loadUserFile (Slot slot, const juce::File& f);
    juce::String getInputName() const;
    gun::AudioPtr getInputAudio() const;
    std::shared_ptr<const gun::Stereo> getPreview() const;   // current render of the root note (may be null)
    std::uint64_t getVersion() const { return version.load(); }
    juce::File getLibraryRoot() const { return library.getRoot(); }
    void setLibraryRoot (const juce::File& dir);
    bool exportWav (const juce::File& f);
    juce::File exportToTemp();
    void randomize();
    void resetAll();
    bool hasUserInput() const;

    // presets
    juce::StringArray getFactoryPresetNames() const;
    void loadFactoryPreset (int index);
    juce::File getUserPresetDir() const;
    juce::Array<juce::File> getUserPresets() const;
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String presetName { "Hollow Point" };

private:
    void parameterChanged (const juce::String&, float) override { invalidate(); }
    void invalidate();
    void run() override;
    gun::Sources resolveSources();
    void loadUserFromState();
    void startVoice (int note, float vel);

    double hostRate = 44100.0;
    std::atomic<std::uint64_t> version { 1 };

    struct CacheSlot { std::shared_ptr<const gun::Stereo> buf; std::uint64_t ver = 0; };
    std::array<CacheSlot, 128> cache;
    mutable juce::SpinLock cacheLock;
    std::array<std::atomic<bool>, 128> wanted {};
    juce::WaitableEvent wake;

    mutable std::mutex userLock;
    gun::AudioPtr userIn, userTr, userNz;
    juce::String userInName;
    std::map<juce::String, juce::String> sel; // copy of library selections for the render thread (guarded by userLock)
    void syncSelections();

    struct Voice
    {
        std::shared_ptr<const gun::Stereo> buf;
        double pos = 0; float gain = 1, fade = 1, fadeStep = 0; int note = -1; bool active = false, pending = false; int pendingBlocks = 0;
    };
    std::array<Voice, 8> voices;
    std::unique_ptr<juce::PropertiesFile> settings;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GunmanProcessor)
};
