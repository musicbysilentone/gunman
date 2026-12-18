// Loads the built GUNMAN.vst3 like a DAW would, plays MIDI notes and snapshots the editor.
// usage: GunmanHostTest <path/to/GUNMAN.vst3> <libraryDir> <snapshot.png>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 4) { std::cerr << "usage\n"; return 2; }
    juce::VST3PluginFormat fmt;
    juce::OwnedArray<juce::PluginDescription> descs;
    fmt.findAllTypesForFile (descs, argv[1]);
    if (descs.isEmpty()) { std::cerr << "no plugin found\n"; return 1; }
    std::cout << "found: " << descs[0]->name << " by " << descs[0]->manufacturerName << " instrument=" << descs[0]->isInstrument << "\n";
    juce::String err;
    auto inst = fmt.createInstanceFromDescription (*descs[0], 48000.0, 512, err);
    if (! inst) { std::cerr << "load failed: " << err << "\n"; return 1; }
    std::cout << "parameters: " << inst->getParameters().size() << "\n";
    inst->setPlayConfigDetails (0, 2, 48000.0, 512);
    inst->prepareToPlay (48000.0, 512);

    int fails = 0;
    for (int note : { 30, 42, 30 })
    {
        juce::AudioBuffer<float> buf (2, 512);
        double firstSound = -1; float peak = 0;
        for (int blk = 0; blk < 300; ++blk)
        {
            juce::MidiBuffer midi;
            if (blk == 0) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 110), 0);
            buf.clear();
            inst->processBlock (buf, midi);
            const float m = buf.getMagnitude (0, 512);
            if (m > 1e-4f && firstSound < 0) firstSound = blk * 512 / 48.0;
            peak = std::max (peak, m);
            if (firstSound < 0) juce::Thread::sleep (1); // let the renderer work as real time would
        }
        const bool ok = firstSound >= 0 && peak > 0.3f && peak < 1.01f;
        fails += ok ? 0 : 1;
        std::cout << (ok ? "OK   " : "FAIL ") << "note " << note << ": sound after " << firstSound << " ms (block clock), peak " << peak << "\n";
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
    if (ed)
    {
        std::cout << "editor " << ed->getWidth() << "x" << ed->getHeight() << "\n";
        for (int i = 0; i < 40; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil (50); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out (argv[3]); out.deleteFile();
        juce::FileOutputStream os (out); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        std::cout << "snapshot written\n";
    }
    ed.reset();
    inst->releaseResources();
    inst.reset();
    std::cout << (fails ? "FAILED" : "ALL OK") << "\n";
    return fails ? 1 : 0;
}
