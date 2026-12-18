// Instantiates the processor + editor directly and writes PNG snapshots of the GUI (dev tool).
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    {
        std::unique_ptr<GunmanProcessor> p (dynamic_cast<GunmanProcessor*> (createPluginFilter()));
        p->setPlayConfigDetails (0, 2, 48000, 512); p->prepareToPlay (48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setSize (GunmanEditor::baseW, GunmanEditor::baseH);
        for (int i = 0; i < 60; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File out (argc > 1 ? argv[1] : "ui.png"); out.deleteFile();
        juce::FileOutputStream os (out); juce::PNGImageFormat().writeImageToStream (img, os);
        std::cout << "ui snapshot " << img.getWidth() << "x" << img.getHeight() << "\n";
        ed.reset();
    }
    return 0;
}
