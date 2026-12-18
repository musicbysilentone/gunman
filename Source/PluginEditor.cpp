#include "PluginEditor.h"

using namespace ui;

namespace
{
const char* noteName (int n)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static juce::String s; s = juce::String (names[n % 12]) + juce::String (n / 12 - 1);
    return s.toRawUTF8();
}
} // namespace

//==============================================================================
class GunmanContent : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit GunmanContent (GunmanProcessor& p, GunmanEditor& ed) : proc (p), editor (ed), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        // ---- header
        for (auto* b : { &libBtn, &diceBtn, &resetBtn }) addAndMakeVisible (b);
        libBtn.setButtonText ("LIBRARY"); diceBtn.setButtonText ("ROLL DICE"); resetBtn.setButtonText ("RESET");
        libBtn.setTooltip ("Choose the GUNMAN library folder");
        libBtn.onClick = [this] { chooseLibrary(); };
        diceBtn.onClick = [this] { proc.randomize(); refreshPickers(); };
        resetBtn.onClick = [this] { proc.resetAll(); refreshPickers(); };
        for (int n = 24; n <= 59; ++n) rootBox.addItem (noteName (n), n);
        rootBox.onChange = [this] { if (auto* prm = proc.apvts.getParameter ("root")) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) rootBox.getSelectedId())); };
        rootBox.setTooltip ("Root note: the pitch your settings are made at (export note)");
        addAndMakeVisible (rootBox);
        sizeBox.addItemList ({ "50%", "75%", "100%", "125%", "150%" }, 1);
        sizeBox.setSelectedId (3, juce::dontSendNotification);
        sizeBox.onChange = [this] { static const float s[] = { .5f, .75f, 1.f, 1.25f, 1.5f }; editor.setScale (s[sizeBox.getSelectedId() - 1]); };
        sizeBox.setTooltip ("Window size");
        addAndMakeVisible (sizeBox);

        // ---- victim
        addAndMakeVisible (inWave); inWave.emptyText = "no sample";
        loadBtn.setButtonText ("LOAD / DROP ANY SOUND"); loadBtn.onClick = [this] { chooseUser (GunmanProcessor::Slot::input); };
        addAndMakeVisible (loadBtn);
        addPicker (inPick, "inLib", "");
        addKnobs (victimKnobs, { "inStart", "inTune", "inGain" });

        // ---- layers
        layerToggles (0, "tr"); layerToggles (1, "nz"); layerToggles (2, "bd"); layerToggles (3, "sb");
        segTr = std::make_unique<Segmented> (proc, "trSrc"); segNz = std::make_unique<Segmented> (proc, "nzSrc");
        segTr->onClickIndex = [this] (int i) { if (i == 3) chooseUser (GunmanProcessor::Slot::transient); };
        segNz->onClickIndex = [this] (int i) { if (i == 3) chooseUser (GunmanProcessor::Slot::noise); };
        addAndMakeVisible (*segTr); addAndMakeVisible (*segNz);
        addPicker (trPick, "trLib", "transient");
        addPicker (nzPick, "nzLib", "noise");
        addPicker (bdPick, "inLib", "");
        addKnobs (layerKnobs[0], { "trLevel", "trTone", "trPitch", "trDecay" }, juce::Colour (0xffff4a52));
        addKnobs (layerKnobs[1], { "nzLevel", "nzColor", "nzWidth", "nzDecay", "nzGate" }, juce::Colour (0xffc9b8b2));
        addKnobs (layerKnobs[2], { "bdLevel", "bdDrive", "bdFold", "bdWidth" }, juce::Colour (0xffff3b45));
        addKnobs (layerKnobs[3], { "sbLevel", "sbPunch", "sbDecay", "sbXover" }, juce::Colour (0xffe2747a));

        // ---- weapon
        addAndMakeVisible (outWave);
        addKnobs (weaponKnobs, { "caliber", "recoil", "carnage", "length", "fadeIn", "fadeOut" });
        exportBtn.setButtonText ("EXPORT WAV");
        exportBtn.setColour (juce::TextButton::buttonColourId, red);
        exportBtn.setColour (juce::TextButton::textColourOffId, bg);
        exportBtn.onClick = [this] { exportWav(); };
        addAndMakeVisible (exportBtn);
        addAndMakeVisible (dragOut);

        // ---- the torture (sample fx) and the ritual (chain)
        addCard (torture, 1, "FM MOD", "on_sfFm", { "sfFmRatio", "sfFmDepth", "sfFmMix" }, "sfFmShape", "", false, 3);
        addCard (torture, 2, "DISTORTION", "on_sfDs", { "sfDsDrive", "sfDsAsym", "sfDsMix" }, "sfDsMode", "", false, 3);
        addCard (torture, 3, "OTT", "on_sfOt", { "sfOtDepth", "sfOtTime" }, "", "", false, 2);
        addCard (torture, 4, "CONVOLVER", "on_sfCv", { "sfCvMix" }, "", "sfCvIr", false, 2);
        addCard (torture, 5, "FILTER", "on_sfFl", { "sfFlFreq", "sfFlRes", "sfFlEnv" }, "sfFlType", "", false, 3);

        addCard (ritual, 1, "PITCH ENV", "on_pe", { "peAmt", "peTime" }, "", "", false, 2);
        addCard (ritual, 2, "COMB", "on_cb", { "cbFb", "cbMix", "cbOct" }, "", "", false, 3);
        addCard (ritual, 3, "DISTORTION A", "on_dA", { "dAdrive", "dAasym", "dAtone", "dAmix" }, "dAmode", "", false, 4);
        addCard (ritual, 4, "DISTORTION B", "on_dB", { "dBdrive", "dBasym", "dBtone", "dBmix" }, "dBmode", "", false, 4);
        addCard (ritual, 5, "CONVOLVER", "on_cv", { "cvMix" }, "", "cvIr", true, 3);
        addCard (ritual, 6, "OTT", "on_ott", { "ottDepth", "ottTime", "ottUp", "ottDown" }, "", "", false, 4);
        addCard (ritual, 7, "FORMANT", "on_fm", { "fmMix", "fmTime" }, "fmVowel", "", false, 2);
        addCard (ritual, 8, "RING MOD", "on_rg", { "rgFreq", "rgMix" }, "", "", false, 2);
        addCard (ritual, 9, "GATE", "on_gt", { "gtChop" }, "", "", false, 2);
        addCard (ritual, 10, "REVERB", "on_rv", { "rvMix" }, "", "rvIr", false, 2);
        addCard (ritual, 11, "CLIPPER", "on_cl", { "clDrive" }, "", "", false, 2);

        // ---- trigger
        modeSeg = std::make_unique<Segmented> (proc, "mode"); addAndMakeVisible (*modeSeg);
        octDn.setButtonText ("-"); octUp.setButtonText ("+");
        octDn.onClick = [this] { setOctave (octave - 1); }; octUp.onClick = [this] { setOctave (octave + 1); };
        addAndMakeVisible (octDn); addAndMakeVisible (octUp);
        keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe6d9d3));
        keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff140a0c));
        keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, bg);
        keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, hot.withAlpha (0.25f));
        keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, hot);
        keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
        keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, line);
        keyboard.setScrollButtonsVisible (false);
        keyboard.setOctaveForMiddleC (4);
        addAndMakeVisible (keyboard);
        setOctave (1);

        startTimerHz (12);
    }

    //==========================================================================
    void paint (juce::Graphics& g) override
    {
        g.fillAll (bg);
        // header
        g.setColour (juce::Colour (0xff0e0809)); g.fillRect (0, 0, getWidth(), 64);
        g.setColour (line); g.drawHorizontalLine (64, 0, (float) getWidth());
        juce::Path cross; cross.addRectangle (30, 12, 3, 40); cross.addRectangle (21, 22, 21, 3);
        g.setColour (red); g.fillPath (cross);
        g.setFont (Fonts::g (48)); g.drawText ("GUNMAN", 50, 4, 260, 50, juce::Justification::centredLeft);
        g.setColour (dim); g.setFont (Fonts::s (9.5f)); g.drawText ("TEAROUT GUN FORGE  /  v1.0", 52, 46, 260, 14, juce::Justification::centredLeft);
        g.setFont (Fonts::m (11));
        g.drawText ("ROOT", 640, 20, 40, 24, juce::Justification::centredRight);
        if (! proc.library.isValid())
        {
            g.setColour (hot);
            g.drawText ("Library not found - click LIBRARY and pick the GUNMAN Library folder", 300, 20, 330, 24, juce::Justification::centred, true);
        }

        drawPanel (g, { 10, 74, 250, 370 }, "The Victim", "INPUT");
        drawPanel (g, { 270, 74, 690, 370 }, "Anatomy of the Gun", "4 LAYERS");
        drawPanel (g, { 970, 74, 260, 370 }, "The Weapon", "OUTPUT");
        drawPanel (g, { 10, 454, 1220, 180 }, "The Torture", "SAMPLE FX  /  BODY ONLY, BEFORE DRIVE");
        drawPanel (g, { 10, 644, 1220, 350 }, "The Ritual", "FX CHAIN  /  BODY + TRANSIENT + NOISE");
        drawPanel (g, { 10, 1004, 1220, 138 }, "The Trigger", "");

        // victim sample name
        g.setColour (dim); g.setFont (Fonts::m (10.5f));
        g.drawText (proc.getInputName(), 20, 236, 230, 16, juce::Justification::centredLeft, true);

        // layer columns
        static const char* nums[] = { "I", "II", "III", "IV" };
        static const char* names[] = { "TRANSIENT", "NOISE", "BODY", "SUB" };
        static const juce::uint32 cols[] = { 0xffff4a52, 0xffc9b8b2, 0xffff3b45, 0xffe2747a };
        for (int i = 0; i < 4; ++i)
        {
            auto c = layerRect (i);
            g.setColour (inset); g.fillRect (c);
            g.setColour (juce::Colour (0xff2e1013)); g.drawRect (c);
            g.setColour (juce::Colour (cols[i])); g.fillRect (c.removeFromTop (3));
            g.setFont (Fonts::g (22)); g.drawText (nums[i], c.getX() + 8, c.getY() + 2, 60, 22, juce::Justification::centredLeft);
            g.setColour (ink); g.setFont (Fonts::s (12, true)); g.drawText (names[i], c.getX() + 8, c.getY() + 22, 100, 16, juce::Justification::centredLeft);
            if (i >= 2)
            {
                auto tag = juce::Rectangle<int> (c.getX() + 8, c.getY() + 44, c.getWidth() - 16, 24);
                g.setColour (line2); g.drawRect (tag);
                g.setColour (dim); g.setFont (Fonts::m (10));
                g.drawText (i == 2 ? "FROM YOUR SAMPLE" : "SINE / KEY-TRACKED", tag, juce::Justification::centred);
            }
        }
        for (auto* set : { &torture, &ritual })
            for (auto* c : *set)
            {
                g.setColour (inset); g.fillRect (c->bounds);
                g.setColour (c->led->getToggleState() ? line2 : juce::Colour (0xff2a1215)); g.drawRect (c->bounds);
                g.setColour (dim); g.setFont (Fonts::m (10)); g.drawText (juce::String (c->num).paddedLeft ('0', 2), c->bounds.getX() + 8, c->bounds.getY() + 6, 22, 18, juce::Justification::centredLeft);
                g.setColour (ink); g.setFont (Fonts::s (11.5f, true)); g.drawText (c->name, c->bounds.getX() + 30, c->bounds.getY() + 6, c->bounds.getWidth() - 80, 18, juce::Justification::centredLeft, true);
            }
        g.setColour (dim); g.setFont (Fonts::m (10.5f));
        g.drawText ("PC keys A-K  /  octave " + juce::String (octave), 20, 1110, 220, 26, juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        // header
        sizeBox.setBounds (1150, 18, 70, 28);
        resetBtn.setBounds (1066, 18, 76, 28);
        diceBtn.setBounds (966, 18, 92, 28);
        libBtn.setBounds (866, 18, 92, 28);
        rootBox.setBounds (686, 18, 72, 28);

        // victim
        inWave.setBounds (20, 112, 230, 80);
        loadBtn.setBounds (20, 198, 230, 32);
        inPick->setBounds (20, 256, 230, 26);
        layoutKnobRow (victimKnobs, { 20, 296, 230, 74 });

        // layers
        for (int i = 0; i < 4; ++i)
        {
            auto c = layerRect (i);
            muteBtns[i]->setBounds (c.getRight() - 62, c.getY() + 10, 26, 24);
            soloBtns[i]->setBounds (c.getRight() - 32, c.getY() + 10, 26, 24);
            auto k = juce::Rectangle<int> (c.getX() + 4, c.getY() + 106, c.getWidth() - 8, c.getHeight() - 110);
            layoutKnobGrid (layerKnobs[i], k, 2, 70);
        }
        auto c0 = layerRect (0), c1 = layerRect (1), c2 = layerRect (2);
        segTr->setBounds (c0.getX() + 8, c0.getY() + 44, c0.getWidth() - 16, 24);
        segNz->setBounds (c1.getX() + 8, c1.getY() + 44, c1.getWidth() - 16, 24);
        trPick->setBounds (c0.getX() + 8, c0.getY() + 74, c0.getWidth() - 16, 26);
        nzPick->setBounds (c1.getX() + 8, c1.getY() + 74, c1.getWidth() - 16, 26);
        bdPick->setBounds (c2.getX() + 8, c2.getY() + 74, c2.getWidth() - 16, 26);

        // weapon
        outWave.setBounds (980, 112, 240, 72);
        layoutKnobGrid (weaponKnobs, { 980, 190, 240, 144 }, 3, 72);
        exportBtn.setBounds (980, 340, 240, 46);
        dragOut.setBounds (980, 392, 240, 34);

        // cards
        layoutCards (torture, { 20, 488, 1200, 136 }, { { 0, 1, 2, 3, 4 } });
        layoutCards (ritual, { 20, 678, 1200, 306 }, { { 0, 1, 2, 3 }, { 4, 5, 6, 7, 8, 9, 10 } });

        // trigger
        modeSeg->setBounds (20, 1044, 210, 26);
        octDn.setBounds (20, 1078, 44, 28); octUp.setBounds (186, 1078, 44, 28);
        keyboard.setBounds (240, 1014, 980, 118);
        keyboard.setKeyWidth (980.0f / 35.0f);
    }

    // ---- file drop: transient / noise columns load USER samples, anywhere else = the victim
    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (auto& f : files) if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;ogg")) return true;
        return false;
    }
    void filesDropped (const juce::StringArray& files, int x, int y) override
    {
        const juce::File f (files[0]);
        auto slot = layerRect (0).contains (x, y) ? GunmanProcessor::Slot::transient
                  : layerRect (1).contains (x, y) ? GunmanProcessor::Slot::noise : GunmanProcessor::Slot::input;
        proc.loadUserFile (slot, f);
        repaint();
    }

private:
    struct Card
    {
        int num = 0; juce::String name; int slots = 2;
        std::unique_ptr<Led> led; std::unique_ptr<juce::Component> extra; std::unique_ptr<TextToggle> key;
        juce::OwnedArray<Knob> knobs; juce::Rectangle<int> bounds;
    };

    static juce::Rectangle<int> layerRect (int i) { return { 280 + i * 170, 112, 164, 322 }; }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, const juce::String& sub)
    {
        g.setColour (panel); g.fillRect (r);
        g.setColour (line); g.drawRect (r);
        g.setColour (ink); g.setFont (Fonts::g (24)); g.drawText (title, r.getX() + 12, r.getY() + 4, 400, 28, juce::Justification::centredLeft);
        g.setColour (dim); g.setFont (Fonts::s (9.5f)); g.drawText (sub, r.getRight() - 412, r.getY() + 8, 400, 20, juce::Justification::centredRight);
    }
    void addKnobs (juce::OwnedArray<Knob>& arr, std::initializer_list<const char*> ids, juce::Colour col = red)
    {
        for (auto id : ids) addAndMakeVisible (arr.add (new Knob (proc, id, col)));
    }
    void addPicker (std::unique_ptr<SamplePicker>& p, const char* key, const char* type)
    {
        p = std::make_unique<SamplePicker> (proc, key, type); addAndMakeVisible (*p); pickers.push_back (p.get());
    }
    void layerToggles (int i, const juce::String& l)
    {
        muteBtns[i] = std::make_unique<TextToggle> (proc, "mute_" + l, "M"); soloBtns[i] = std::make_unique<TextToggle> (proc, "solo_" + l, "S");
        muteBtns[i]->setTooltip ("Mute"); soloBtns[i]->setTooltip ("Solo");
        addAndMakeVisible (*muteBtns[i]); addAndMakeVisible (*soloBtns[i]);
    }
    void addCard (juce::OwnedArray<Card>& set, int num, const char* name, const char* onId, std::initializer_list<const char*> knobIds,
                  const char* choiceId, const char* irKey, bool keyTrack, int slots)
    {
        auto* c = set.add (new Card());
        c->num = num; c->name = name; c->slots = slots;
        c->led = std::make_unique<Led> (proc, onId, juce::String (name) + " on/off");
        c->led->onStateChange = [this] { repaint(); };
        addAndMakeVisible (*c->led);
        if (*choiceId) c->extra = std::make_unique<ChoiceBox> (proc, choiceId);
        if (*irKey) { auto sp = std::make_unique<SamplePicker> (proc, irKey, "ir", false); pickers.push_back (sp.get()); c->extra = std::move (sp); }
        if (c->extra) addAndMakeVisible (*c->extra);
        if (keyTrack) { c->key = std::make_unique<TextToggle> (proc, "cvKey", "KEY-TRACK"); addAndMakeVisible (*c->key); }
        for (auto id : knobIds) addAndMakeVisible (c->knobs.add (new Knob (proc, id)));
    }
    void layoutKnobRow (juce::OwnedArray<Knob>& arr, juce::Rectangle<int> r)
    {
        const int w = r.getWidth() / juce::jmax (1, arr.size());
        for (auto* k : arr) k->setBounds (r.removeFromLeft (w));
    }
    void layoutKnobGrid (juce::OwnedArray<Knob>& arr, juce::Rectangle<int> r, int cols, int rowH)
    {
        const int w = r.getWidth() / cols;
        for (int i = 0; i < arr.size(); ++i) arr[i]->setBounds (r.getX() + (i % cols) * w, r.getY() + (i / cols) * rowH, w, rowH);
    }
    void layoutCards (juce::OwnedArray<Card>& set, juce::Rectangle<int> area, std::vector<std::vector<int>> rows)
    {
        const int gap = 8, rowH = (area.getHeight() - gap * ((int) rows.size() - 1)) / (int) rows.size();
        int y = area.getY();
        for (auto& row : rows)
        {
            int slots = 0; for (int i : row) slots += set[i]->slots;
            const float unit = (float) (area.getWidth() - gap * ((int) row.size() - 1)) / (float) slots;
            float x = (float) area.getX();
            for (int i : row)
            {
                auto* c = set[i];
                const int w = juce::roundToInt (unit * (float) c->slots);
                c->bounds = { juce::roundToInt (x), y, w, rowH };
                x += (float) w + (float) gap;
                auto r = c->bounds.reduced (6);
                c->led->setBounds (r.getRight() - 38, r.getY(), 38, 22);
                r.removeFromTop (26);
                if (c->extra || c->key)
                {
                    auto line = r.removeFromTop (24);
                    if (c->key) c->key->setBounds (line.removeFromRight (82).withTrimmedLeft (4));
                    if (c->extra) c->extra->setBounds (line);
                    r.removeFromTop (4);
                }
                const int kw = juce::jmin (66, r.getWidth() / juce::jmax (1, c->knobs.size()));
                for (int k = 0; k < c->knobs.size(); ++k) c->knobs[k]->setBounds (r.getX() + k * kw, r.getY(), kw, juce::jmin (74, r.getHeight()));
            }
            y += rowH + gap;
        }
    }

    void setOctave (int o)
    {
        octave = juce::jlimit (0, 6, o);
        keyboard.setKeyPressBaseOctave (octave + 1);
        const int lo = juce::jmax (0, 12 * octave);          // octave 1 shows C0..B4 (C1 = MIDI 24)
        keyboard.setAvailableRange (lo, juce::jmin (127, lo + 59));
        repaint();
    }

    void refreshPickers() { for (auto* p : pickers) p->refresh(); repaint(); }

    void chooseUser (GunmanProcessor::Slot slot)
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose a sound", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, slot] (const juce::FileChooser& fc) { auto f = fc.getResult(); if (f.existsAsFile()) proc.loadUserFile (slot, f); repaint(); });
    }
    void chooseLibrary()
    {
        chooser = std::make_unique<juce::FileChooser> ("Choose the GUNMAN Library folder", proc.getLibraryRoot());
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto d = fc.getResult();
                                  if (! d.isDirectory()) return;
                                  proc.setLibraryRoot (d);
                                  for (auto* p : pickers) p->rebuild();
                                  repaint();
                              });
    }
    void exportWav()
    {
        const int root = (int) proc.apvts.getRawParameterValue ("root")->load();
        auto start = juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile (juce::String ("GUNMAN_") + juce::String (noteName (root)).replace ("#", "s") + ".wav");
        chooser = std::make_unique<juce::FileChooser> ("Export gun as WAV", start, "*.wav");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& fc)
                              {
                                  auto f = fc.getResult();
                                  if (f == juce::File()) return;
                                  if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav");
                                  if (! proc.exportWav (f))
                                      juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "GUNMAN", "Export failed: " + f.getFullPathName());
                              });
    }

    void timerCallback() override
    {
        if (auto pv = proc.getPreview(); pv != shownPreview) { shownPreview = pv; outWave.setData (pv ? &pv->l : nullptr); }
        if (auto in = proc.getInputAudio(); in != shownInput) { shownInput = in; auto m = in ? in->mono() : gun::Mono(); inWave.setData (in ? &m : nullptr); repaint (20, 230, 230, 24); }
        const int root = (int) proc.apvts.getRawParameterValue ("root")->load();
        if (rootBox.getSelectedId() != root) rootBox.setSelectedId (root, juce::dontSendNotification);
        if (++tick % 6 == 0) for (auto* p : pickers) p->refresh();
        if (! focusGrabbed && isShowing()) { keyboard.grabKeyboardFocus(); focusGrabbed = true; }
    }

    GunmanProcessor& proc;
    GunmanEditor& editor;
    juce::TextButton libBtn, diceBtn, resetBtn, loadBtn, exportBtn, octDn, octUp;
    juce::ComboBox rootBox, sizeBox;
    Wave inWave { juce::Colour (0xff8a7a76) }, outWave { red };
    DragOut dragOut { proc };
    std::unique_ptr<SamplePicker> inPick, trPick, nzPick, bdPick;
    std::vector<SamplePicker*> pickers;
    std::unique_ptr<Segmented> segTr, segNz, modeSeg;
    std::unique_ptr<TextToggle> muteBtns[4], soloBtns[4];
    juce::OwnedArray<Knob> victimKnobs, weaponKnobs, layerKnobs[4];
    juce::OwnedArray<Card> torture, ritual;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    std::shared_ptr<const gun::Stereo> shownPreview;
    gun::AudioPtr shownInput;
    int octave = 1, tick = 0;
    bool focusGrabbed = false;
};

//==============================================================================
GunmanEditor::GunmanEditor (GunmanProcessor& p) : AudioProcessorEditor (p)
{
    setLookAndFeel (&laf);
    content = std::make_unique<GunmanContent> (p, *this);
    content->setBounds (0, 0, baseW, baseH);
    addAndMakeVisible (*content);
    constrainer.setFixedAspectRatio ((double) baseW / baseH);
    constrainer.setSizeLimits (baseW / 2, baseH / 2, baseW * 3 / 2, baseH * 3 / 2);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (juce::roundToInt (baseW * 0.75f), juce::roundToInt (baseH * 0.75f));
}

GunmanEditor::~GunmanEditor() { setLookAndFeel (nullptr); }

void GunmanEditor::setScale (float s) { setSize (juce::roundToInt (baseW * s), juce::roundToInt (baseH * s)); }

void GunmanEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    content->setTransform (juce::AffineTransform::scale (s));
}
