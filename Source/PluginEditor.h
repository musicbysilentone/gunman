// GUNMAN – editor. Everything is laid out on a fixed 1240 x 1150 canvas and scaled to the window.
#pragma once
#include "PluginProcessor.h"
#include <BinaryData.h>

namespace ui
{
// ---- palette
// muted palette: clearly separated surfaces, desaturated reds, high-contrast text
const juce::Colour bg { 0xff0e0c0d }, panel { 0xff1b1618 }, inset { 0xff121011 }, line { 0xff3e3133 }, line2 { 0xff57464a },
                   ink { 0xfff4ece8 }, dim { 0xffc9bbb6 }, red { 0xffa8353c }, hot { 0xffd0646a }, ledOff { 0xff3a2c2f };

struct Fonts
{
    juce::Typeface::Ptr gothic, serif, mono;
    Fonts()
    {
        gothic = juce::Typeface::createSystemTypefaceFor (BinaryData::pirataone_PirataOneRegular_ttf, BinaryData::pirataone_PirataOneRegular_ttfSize);
        serif  = juce::Typeface::createSystemTypefaceFor (BinaryData::cinzel_Cinzel_ttf, BinaryData::cinzel_Cinzel_ttfSize);
        mono   = juce::Typeface::createSystemTypefaceFor (BinaryData::jetbrainsmono_JetBrainsMono_ttf, BinaryData::jetbrainsmono_JetBrainsMono_ttfSize);
    }
    static Fonts& get() { static Fonts f; return f; }
    static juce::Font g (float h) { return juce::Font (juce::FontOptions (get().gothic).withHeight (h)); }
    static juce::Font s (float h, bool = true) { return juce::Font (juce::FontOptions (get().serif).withHeight (h + 0.5f)).boldened(); }
    static juce::Font m (float h) { return juce::Font (juce::FontOptions (get().mono).withHeight (h + 0.5f)).boldened(); }
};

class LAF : public juce::LookAndFeel_V4
{
public:
    LAF()
    {
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff100d0e));
        setColour (juce::ComboBox::outlineColourId, line2);
        setColour (juce::ComboBox::textColourId, ink);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff140a0c));
        setColour (juce::PopupMenu::textColourId, ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a0d12));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::headerTextColourId, hot);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff211b1d));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4a2327));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xffc9b8b2));
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return Fonts::m (11); }
    juce::Font getPopupMenuFont() override { return Fonts::m (13); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return Fonts::m (juce::jmin (11.0f, h * 0.45f)); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        g.setColour (on ? juce::Colour (0xff4a2327) : findColour (juce::TextButton::buttonColourId));
        g.fillRect (r);
        g.setColour (on ? hot : (over || down ? hot.withAlpha (0.6f) : line2));
        g.drawRect (r, 1.0f);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float sz = (float) juce::jmin (w, h), cx = x + w * 0.5f, cy = y + h * 0.5f, rad = sz * 0.5f - 3;
        const auto col = s.findColour (juce::Slider::rotarySliderFillColourId);
        juce::Path track; track.addCentredArc (cx, cy, rad, rad, 0, a0, a1, true);
        g.setColour (juce::Colour (0xff342a2c)); g.strokePath (track, juce::PathStrokeType (3.5f));
        juce::Path val; val.addCentredArc (cx, cy, rad, rad, 0, a0, a0 + pos * (a1 - a0), true);
        g.setColour (col); g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float ir = rad * 0.7f;
        g.setColour (juce::Colour (0xff272022)); g.fillEllipse (cx - ir, cy - ir, ir * 2, ir * 2);
        g.setColour (line2); g.drawEllipse (cx - ir, cy - ir, ir * 2, ir * 2, 1.0f);
        const float ang = a0 + pos * (a1 - a0);
        juce::Path ptr; ptr.addRoundedRectangle (-1.0f, -ir + 1, 2.0f, ir * 0.55f, 1.0f);
        g.setColour (juce::Colour (0xfff1e4de)); g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (cx, cy));
    }
};

//==============================================================================
// Rotary knob with label and live value text.
class Knob : public juce::Component
{
public:
    Knob (GunmanProcessor& p, const juce::String& id, juce::Colour col = red) : param (p.apvts.getParameter (id))
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setColour (juce::Slider::rotarySliderFillColourId, col);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        slider.setMouseDragSensitivity (180);
        slider.setVelocityModeParameters (1.0, 1, 0.0, true, juce::ModifierKeys::shiftModifier);
        slider.onValueChange = [this] { repaint(); };
        slider.setTitle (param->getName (32));
        addAndMakeVisible (slider);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, slider);
        label = param->getName (32);
        if (auto* f = dynamic_cast<juce::AudioParameterFloat*> (param)) label = f->getName (32);
    }
    void resized() override { auto r = getLocalBounds(); slider.setBounds (r.removeFromTop (r.getHeight() - 26).withSizeKeepingCentre (44, 44)); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().removeFromBottom (26);
        g.setColour (dim); g.setFont (Fonts::s (9.5f)); g.drawText (shortLabel(), r.removeFromTop (12), juce::Justification::centred, true);
        g.setColour (ink); g.setFont (Fonts::m (10.5f)); g.drawText (param->getCurrentValueAsText(), r, juce::Justification::centred);
    }
private:
    juce::String shortLabel() const { return label; }
    juce::RangedAudioParameter* param;
    juce::Slider slider;
    juce::String label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// LED on/off toggle bound to a bool parameter.
class Led : public juce::ToggleButton
{
public:
    Led (GunmanProcessor& p, const juce::String& id, const juce::String& title)
    {
        setTitle (title); setTooltip (title);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, id, *this);
    }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff211b1d)); g.fillRect (r);
        g.setColour (over ? hot.withAlpha (0.6f) : line2); g.drawRect (r);
        auto c = r.withSizeKeepingCentre (10, 10);
        if (getToggleState()) { g.setColour (hot.withAlpha (0.3f)); g.fillEllipse (c.expanded (3)); }
        g.setColour (getToggleState() ? hot : ledOff); g.fillEllipse (c);
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// Text toggle (M / S / KEY-TRACK) bound to a bool parameter.
class TextToggle : public juce::TextButton
{
public:
    TextToggle (GunmanProcessor& p, const juce::String& id, const juce::String& caption) : juce::TextButton (caption)
    {
        setClickingTogglesState (true);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, id, *this);
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

// Row of buttons acting as one choice parameter.
class Segmented : public juce::Component
{
public:
    std::function<void (int)> onClickIndex; // optional hook (e.g. USER opens a file chooser)
    Segmented (GunmanProcessor& p, const juce::String& id) : param (dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id)))
    {
        for (int i = 0; i < param->choices.size(); ++i)
        {
            auto* b = buttons.add (new juce::TextButton (param->choices[i]));
            b->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); if (onClickIndex) onClickIndex (i); };
            addAndMakeVisible (b);
        }
        attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (juce::roundToInt (v) == i, juce::dontSendNotification); });
        attachment->sendInitialUpdate();
    }
    void resized() override
    {
        auto r = getLocalBounds(); const int w = r.getWidth() / juce::jmax (1, buttons.size());
        for (int i = 0; i < buttons.size(); ++i) buttons[i]->setBounds (i == buttons.size() - 1 ? r : r.removeFromLeft (w).withTrimmedRight (2));
    }
private:
    juce::AudioParameterChoice* param;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

// Combo bound to a choice parameter.
class ChoiceBox : public juce::ComboBox
{
public:
    ChoiceBox (GunmanProcessor& p, const juce::String& id)
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (id));
        addItemList (c->choices, 1);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, id, *this);
    }
private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

// ◀ [library combo] ▶  bound to a library selection key.
class SamplePicker : public juce::Component
{
public:
    SamplePicker (GunmanProcessor& p, juce::String keyIn, juce::String typeIn, bool arrowsIn = true)
        : proc (p), key (std::move (keyIn)), type (std::move (typeIn)), arrows (arrowsIn)
    {
        prev.setButtonText (juce::String::fromUTF8 ("\xe2\x97\x80")); next.setButtonText (juce::String::fromUTF8 ("\xe2\x96\xb6"));
        prev.setTooltip ("Previous sample"); next.setTooltip ("Next sample");
        prev.onClick = [this] { proc.stepLibrarySample (key, type, -1); refresh(); };
        next.onClick = [this] { proc.stepLibrarySample (key, type, +1); refresh(); };
        box.onChange = [this] { const int i = box.getSelectedId() - 1; if (i >= 0 && i < (int) items.size() && ! updating) proc.setLibrarySample (key, items[(size_t) i].rel); };
        if (arrows) { addAndMakeVisible (prev); addAndMakeVisible (next); }
        addAndMakeVisible (box);
        rebuild();
    }
    void rebuild()
    {
        updating = true;
        box.clear (juce::dontSendNotification);
        items.clear();
        juce::StringArray types; types.add (type);
        int id = 1;
        for (auto& t : types)
        {
            juce::String lastCat;
            for (auto& e : proc.library.list (t))
            {
                const auto heading = e.category;
                if (heading != lastCat) { box.addSectionHeading (heading); lastCat = heading; }
                box.addItem (e.name, id++); items.push_back (e);
            }
        }
        if (items.empty()) box.setTextWhenNothingSelected ("library not found");
        updating = false;
        refresh();
    }
    void refresh()
    {
        updating = true;
        if (key == "inLib" && proc.hasUserInput())
        {
            box.setSelectedId (0, juce::dontSendNotification);
            box.setText (proc.getInputName(), juce::dontSendNotification);
            updating = false; return;
        }
        const auto cur = proc.getString (key);
        int sel = 0;
        for (int i = 0; i < (int) items.size(); ++i) if (items[(size_t) i].rel == cur) { sel = i + 1; break; }
        if (box.getSelectedId() != sel) box.setSelectedId (sel, juce::dontSendNotification);
        updating = false;
    }
    void resized() override
    {
        auto r = getLocalBounds();
        if (arrows) { prev.setBounds (r.removeFromLeft (22)); next.setBounds (r.removeFromRight (22)); r.reduce (2, 0); }
        box.setBounds (r);
    }
private:
    GunmanProcessor& proc;
    juce::String key, type; bool arrows, updating = false;
    juce::TextButton prev, next;
    juce::ComboBox box;
    std::vector<gun::LibEntry> items;
};

// Waveform display.
class Wave : public juce::Component
{
public:
    explicit Wave (juce::Colour c) : col (c) {}
    void setData (const gun::Mono* m) { peaks.clear(); if (m && ! m->empty()) { const int w = 400; peaks.resize (w); const size_t step = std::max<size_t> (1, m->size() / w);
        for (int x = 0; x < w; ++x) { float pk = 0; for (size_t i = (size_t) x * step; i < (size_t) (x + 1) * step && i < m->size(); ++i) pk = std::max (pk, std::abs ((*m)[i])); peaks[(size_t) x] = pk; } } repaint(); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff100d0e)); g.fillRect (r); g.setColour (line); g.drawRect (r);
        if (peaks.empty()) { g.setColour (dim); g.setFont (Fonts::m (11)); g.drawText (emptyText, r, juce::Justification::centred); return; }
        g.setColour (col);
        const float w = (r.getWidth() - 8) / (float) peaks.size(), mid = r.getCentreY(), hh = r.getHeight() * 0.45f;
        for (size_t i = 0; i < peaks.size(); ++i) { const float y = std::max (0.5f, peaks[i] * hh); g.fillRect (r.getX() + 4 + (float) i * w, mid - y, std::max (1.0f, w), y * 2); }
    }
    juce::String emptyText { "rendering..." };
private:
    juce::Colour col; std::vector<float> peaks;
};

// Drag a freshly rendered WAV straight into the DAW.
class DragOut : public juce::Component
{
public:
    explicit DragOut (GunmanProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); setTitle ("Drag the gun into your DAW"); }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (juce::Colour (0xff211b1d)); g.fillRect (r);
        g.setColour (isMouseOver() ? hot : line2); g.drawRect (r);
        g.setColour (ink); g.setFont (Fonts::m (10.5f));
        g.drawText (juce::String::fromUTF8 ("DRAG \xe2\x87\xa2 DAW"), r, juce::Justification::centred);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6) return;
        dragging = true;
        auto f = proc.exportToTemp();
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
        else dragging = false;
    }
private:
    GunmanProcessor& proc; bool dragging = false;
};
} // namespace ui

//==============================================================================
class GunmanContent;

class GunmanEditor : public juce::AudioProcessorEditor
{
public:
    explicit GunmanEditor (GunmanProcessor&);
    ~GunmanEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (ui::bg); }
    void setScale (float s);
    static constexpr int baseW = 1240, baseH = 1290;
private:
    ui::LAF laf;
    std::unique_ptr<GunmanContent> content;
    juce::ComponentBoundsConstrainer constrainer;
    juce::TooltipWindow tooltips { this, 600 };
};
