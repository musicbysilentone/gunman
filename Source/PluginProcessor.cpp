#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
const char* kDefaults[][2] = {
    { "inLib", "Body/Marimba/body_marimba_05.wav" },
    { "trLib", "Transients/Anvil/anvil_forge_01.wav" },
    { "nzLib", "Noise/Grit/grit_fizz_synth_01.wav" },
    { "cvIr", "IR/Metal/ir_steel_pipe_01.wav" },
    { "rvIr", "IR/Spaces/ir_bunker_01.wav" },
    { "sfCvIr", "IR/Organic/ir_throat_tube_01.wav" },
};

juce::PropertiesFile::Options settingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "GUNMAN";
    o.filenameSuffix = ".settings";
    o.folderName = "GUNMAN";
    o.osxLibrarySubFolder = "Application Support";
    return o;
}
} // namespace

GunmanProcessor::GunmanProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GUNMAN", gun::createLayout()),
      juce::Thread ("GUNMAN renderer")
{
    for (auto& d : kDefaults) apvts.state.setProperty (d[0], d[1], nullptr);
    syncSelections();
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            apvts.addParameterListener (r->getParameterID(), this);

    settings = std::make_unique<juce::PropertiesFile> (settingsOptions());
    library.setRoot (juce::File (settings->getValue ("libraryPath", gun::Library::defaultRoot().getFullPathName())));
    startThread (juce::Thread::Priority::normal);
}

GunmanProcessor::~GunmanProcessor()
{
    signalThreadShouldExit();
    wake.signal();
    stopThread (4000);
}

void GunmanProcessor::prepareToPlay (double sr, int)
{
    hostRate = sr;
    for (auto& v : voices) v = {};
}

juce::AudioProcessorEditor* GunmanProcessor::createEditor() { return new GunmanEditor (*this); }

//==============================================================================
void GunmanProcessor::invalidate()
{
    ++version;
    wake.signal();
}

gun::Sources GunmanProcessor::resolveSources()
{
    gun::Sources s;
    gun::AudioPtr ui, ut, un;
    { std::lock_guard<std::mutex> g (userLock); ui = userIn; ut = userTr; un = userNz; }
    std::map<juce::String, juce::String> selCopy;
    { std::lock_guard<std::mutex> g (userLock); selCopy = sel; }
    auto lib = [&] (const char* key) -> gun::AudioPtr { auto r = selCopy[key]; return r.isEmpty() ? nullptr : library.get (r); };
    s.input = ui ? ui : lib ("inLib");
    const int trSrc = (int) apvts.getRawParameterValue ("trSrc")->load(), nzSrc = (int) apvts.getRawParameterValue ("nzSrc")->load();
    s.transient = trSrc == 3 ? ut : lib ("trLib");
    s.noise = nzSrc == 3 ? un : lib ("nzLib");
    s.cvIr = lib ("cvIr"); s.rvIr = lib ("rvIr"); s.sfCvIr = lib ("sfCvIr");
    return s;
}

void GunmanProcessor::run()
{
    while (! threadShouldExit())
    {
        const auto v = version.load();
        const auto snap = gun::Snapshot::take (apvts);
        const int root = snap.ch ("root");
        gun::Sources src;
        bool haveSources = false;

        auto needs = [&] (int n) { const juce::SpinLock::ScopedLockType l (cacheLock); return cache[(size_t) n].ver != v; };
        auto anyWanted = [this] { for (auto& w : wanted) if (w.load()) return true; return false; };
        auto renderNote = [&] (int n, bool background = false)
        {
            if (n < 0 || n > 127 || ! needs (n)) return;
            if (! haveSources) { src = resolveSources(); haveSources = true; }
            // stop at once when settings change, or (for background work) when a played note is waiting
            auto cancelled = [&] { return threadShouldExit() || version.load() != v || (background && anyWanted()); };
            auto out = gun::renderGun (snap, src, n, cancelled);
            if (out.size() == 0 || version.load() != v) return;
            auto buf = std::make_shared<const gun::Stereo> (std::move (out));
            const juce::SpinLock::ScopedLockType l (cacheLock);
            cache[(size_t) n] = { buf, v };
        };

        // 1) notes that are being played right now, 2) the root (GUI preview), 3) neighbours
        bool idle = true;
        for (int n = 0; n < 128 && version.load() == v && ! threadShouldExit(); ++n)
            if (wanted[(size_t) n].exchange (false)) { renderNote (n); idle = false; }
        if (version.load() == v && ! anyWanted()) renderNote (root, true);
        for (int k = 1; k <= 24 && version.load() == v && ! threadShouldExit(); ++k)
            for (int n : { root + k, root - k })
            {
                if (anyWanted()) { idle = false; k = 99; break; } // a played note jumps the queue
                if (n >= 0 && n < 128 && needs (n)) { idle = false; renderNote (n, true); }
            }
        if (idle && version.load() == v) wake.wait (200);
    }
}

//==============================================================================
void GunmanProcessor::startVoice (int note, float vel)
{
    const bool poly = apvts.getRawParameterValue ("mode")->load() > 0.5f;
    if (! poly)
        for (auto& v : voices) if (v.active || v.pending) { v.fadeStep = 1.0f / (float) (0.005 * hostRate); v.pending = false; }

    Voice* slot = nullptr;
    for (auto& v : voices) if (! v.active && ! v.pending) { slot = &v; break; }
    if (slot == nullptr) // steal the oldest-ish voice
        slot = &voices[0];
    *slot = {};
    slot->note = note; slot->gain = vel; slot->pending = true;
    wanted[(size_t) note].store (true);
    wake.signal();
}

void GunmanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    buffer.clear();

    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isNoteOn()) startVoice (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.fadeStep = 1.0f / (float) (0.01 * hostRate);
    }

    // pending voices pick up their buffer as soon as the renderer has it
    const auto ver = version.load();
    {
        const juce::SpinLock::ScopedTryLockType l (cacheLock);
        if (l.isLocked())
            for (auto& v : voices)
                if (v.pending)
                {
                    const auto& c = cache[(size_t) v.note];
                    // only ever the current version - an old render would play the previous sample/settings
                    if (c.buf && c.ver == ver)
                    { v.buf = c.buf; v.pending = false; v.active = true; v.pos = 0; }
                    else { ++v.pendingBlocks; wanted[(size_t) v.note].store (true); }
                }
    }

    const double step = gun::kEngineRate / hostRate;
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const auto& b = *v.buf;
        for (int i = 0; i < n; ++i)
        {
            if (v.pos >= (double) b.size() - 1 || v.fade <= 0) { v.active = false; break; }
            const float g = v.gain * v.fade;
            L[i] += gun::readLinear (b.l, v.pos) * g;
            if (R) R[i] += gun::readLinear (b.r, v.pos) * g;
            v.pos += step;
            if (v.fadeStep > 0) v.fade -= v.fadeStep;
        }
    }
    for (auto& v : voices) if (v.pending && v.fadeStep > 0) v.pending = false;
}

//==============================================================================
void GunmanProcessor::setLibrarySample (const juce::String& key, const juce::String& rel)
{
    apvts.state.setProperty (key, rel, nullptr);
    syncSelections();
    if (key == "inLib") { std::lock_guard<std::mutex> g (userLock); userIn = nullptr; userInName.clear(); apvts.state.setProperty ("userIn", "", nullptr); }
    if (key == "trLib") if (auto* p = apvts.getParameter ("trSrc")) p->setValueNotifyingHost (p->convertTo0to1 (2));
    if (key == "nzLib") if (auto* p = apvts.getParameter ("nzSrc")) p->setValueNotifyingHost (p->convertTo0to1 (2));
    invalidate();
}

void GunmanProcessor::stepLibrarySample (const juce::String& key, const juce::String& type, int delta)
{
    if (key == "inLib" && hasUserInput())
    {
        // user sample: step through the audio files in the same folder on disk
        const juce::File cur (getString ("userIn"));
        auto files = cur.getParentDirectory().findChildFiles (juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg");
        files.sort();
        if (files.isEmpty()) return;
        int idx = juce::jmax (0, files.indexOf (cur));
        idx = (idx + delta + files.size()) % files.size();
        loadUserFile (Slot::input, files[idx]);
        return;
    }
    auto list = library.list (type);
    if (list.empty()) return;
    const auto cur = getString (key);
    int idx = 0;
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].rel == cur) { idx = i; break; }
    idx = (idx + delta + (int) list.size()) % (int) list.size();
    setLibrarySample (key, list[(size_t) idx].rel);
}

bool GunmanProcessor::loadUserFile (Slot slot, const juce::File& f)
{
    auto a = library.loadFile (f);
    if (! a) return false;
    {
        std::lock_guard<std::mutex> g (userLock);
        if (slot == Slot::input) { userIn = a; userInName = f.getFileName(); }
        else if (slot == Slot::transient) userTr = a;
        else userNz = a;
    }
    apvts.state.setProperty (slot == Slot::input ? "userIn" : slot == Slot::transient ? "userTr" : "userNz", f.getFullPathName(), nullptr);
    if (slot != Slot::input)
        if (auto* p = apvts.getParameter (slot == Slot::transient ? "trSrc" : "nzSrc")) p->setValueNotifyingHost (p->convertTo0to1 (3));
    invalidate();
    return true;
}

juce::String GunmanProcessor::getInputName() const
{
    std::lock_guard<std::mutex> g (userLock);
    if (userIn) return userInName;
    return gun::Library::prettyName (juce::File::getCurrentWorkingDirectory().getChildFile (getString ("inLib").fromLastOccurrenceOf ("/", false, false)));
}

gun::AudioPtr GunmanProcessor::getInputAudio() const
{
    { std::lock_guard<std::mutex> g (userLock); if (userIn) return userIn; }
    auto r = getString ("inLib");
    return r.isEmpty() ? nullptr : const_cast<gun::Library&> (library).get (r);
}

std::shared_ptr<const gun::Stereo> GunmanProcessor::getPreview() const
{
    const int root = (int) apvts.getRawParameterValue ("root")->load();
    const juce::SpinLock::ScopedLockType l (cacheLock);
    return cache[(size_t) root].buf;
}

void GunmanProcessor::setLibraryRoot (const juce::File& dir)
{
    library.setRoot (dir);
    settings->setValue ("libraryPath", dir.getFullPathName());
    settings->saveIfNeeded();
    invalidate();
}

bool GunmanProcessor::exportWav (const juce::File& f)
{
    const auto snap = gun::Snapshot::take (apvts);
    const auto g = gun::renderGun (snap, resolveSources(), snap.ch ("root"));
    juce::AudioBuffer<float> b (2, (int) g.size());
    std::copy (g.l.begin(), g.l.end(), b.getWritePointer (0));
    std::copy (g.r.begin(), g.r.end(), b.getWritePointer (1));
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), gun::kEngineRate, 2, 24, {}, 0));
    return w != nullptr && w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

juce::File GunmanProcessor::exportToTemp()
{
    static const char* names[] = { "C", "Cs", "D", "Ds", "E", "F", "Fs", "G", "Gs", "A", "As", "B" };
    const int root = (int) apvts.getRawParameterValue ("root")->load();
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("GUNMAN");
    dir.createDirectory();
    auto f = dir.getChildFile ("GUNMAN_" + juce::String (names[root % 12]) + juce::String (root / 12 - 1) + "_" + juce::String (juce::Time::currentTimeMillis() % 100000) + ".wav");
    return exportWav (f) ? f : juce::File();
}

void GunmanProcessor::randomize()
{
    juce::Random r;
    for (auto id : { "trTone", "trPitch", "trDecay", "nzColor", "nzWidth", "nzDecay", "bdDrive", "bdFold", "sbPunch", "peAmt", "peTime",
                     "cbFb", "cbMix", "dAdrive", "dAasym", "dAtone", "dBdrive", "cvMix", "ottDepth", "ottTime", "fmMix", "fmTime" })
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (0.15f + 0.75f * r.nextFloat());
    if (auto* p = apvts.getParameter ("cbOct")) { static const int o[] = { 0, 7, 12, 19, 24 }; p->setValueNotifyingHost (p->convertTo0to1 ((float) o[r.nextInt (5)])); }
    for (auto id : { "dAmode", "dBmode", "fmVowel" }) if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (r.nextFloat());
    auto pick = [&] (const char* type) { auto l = library.list (type); return l.empty() ? juce::String() : l[(size_t) r.nextInt ((int) l.size())].rel; };
    auto t = pick ("transient"), n = pick ("noise"), i = pick ("ir");
    if (t.isNotEmpty()) setLibrarySample ("trLib", t);
    if (n.isNotEmpty() && r.nextBool()) setLibrarySample ("nzLib", n);
    if (i.isNotEmpty()) setLibrarySample ("cvIr", i);
}

void GunmanProcessor::resetAll()
{
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) r->setValueNotifyingHost (r->getDefaultValue());
    for (auto& d : kDefaults) apvts.state.setProperty (d[0], d[1], nullptr);
    syncSelections();
    { std::lock_guard<std::mutex> g (userLock); userIn = userTr = userNz = nullptr; userInName.clear(); }
    for (auto k : { "userIn", "userTr", "userNz" }) apvts.state.setProperty (k, "", nullptr);
    invalidate();
}

//==============================================================================
void GunmanProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void GunmanProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            for (auto& d : kDefaults) if (! apvts.state.hasProperty (d[0])) apvts.state.setProperty (d[0], d[1], nullptr);
            syncSelections();
            loadUserFromState();
            invalidate();
        }
}

void GunmanProcessor::loadUserFromState()
{
    auto load = [this] (const char* key) -> gun::AudioPtr
    {
        auto path = getString (key);
        return path.isEmpty() ? nullptr : library.loadFile (juce::File (path));
    };
    auto a = load ("userIn"), b = load ("userTr"), c = load ("userNz");
    std::lock_guard<std::mutex> g (userLock);
    userIn = a; userTr = b; userNz = c;
    userInName = a ? juce::File (getString ("userIn")).getFileName() : juce::String();
}

bool GunmanProcessor::hasUserInput() const { std::lock_guard<std::mutex> g (userLock); return userIn != nullptr; }

//==============================================================================
juce::StringArray GunmanProcessor::getFactoryPresetNames() const
{
    juce::StringArray n; for (auto& f : gun::factoryPresets()) n.add (f.name); return n;
}

juce::File GunmanProcessor::getUserPresetDir() const
{
    auto d = library.getRoot().getChildFile ("Presets").getChildFile ("User");
    if (! library.getRoot().isDirectory()) d = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("GUNMAN Presets");
    d.createDirectory();
    return d;
}

juce::Array<juce::File> GunmanProcessor::getUserPresets() const
{
    auto f = getUserPresetDir().findChildFiles (juce::File::findFiles, false, "*.gunman");
    f.sort(); return f;
}

void GunmanProcessor::loadFactoryPreset (int index)
{
    const auto& all = gun::factoryPresets();
    if (index < 0 || index >= (int) all.size()) return;
    resetAll();
    const auto& fp = all[(size_t) index];
    for (auto& [id, v] : fp.values)
        if (auto* prm = apvts.getParameter (id)) prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    for (auto& [key, rel] : fp.samples) apvts.state.setProperty (key, rel, nullptr);
    syncSelections();
    presetName = fp.name;
    invalidate();
}

bool GunmanProcessor::saveUserPreset (const juce::File& f)
{
    auto st = apvts.copyState();
    st.setProperty ("presetName", f.getFileNameWithoutExtension(), nullptr);
    auto xml = st.createXml();
    if (! xml || ! xml->writeTo (f)) return false;
    presetName = f.getFileNameWithoutExtension();
    return true;
}

bool GunmanProcessor::loadUserPreset (const juce::File& f)
{
    auto xml = juce::XmlDocument::parse (f);
    if (! xml || ! xml->hasTagName (apvts.state.getType())) return false;
    juce::MemoryBlock mb; copyXmlToBinary (*xml, mb);
    setStateInformation (mb.getData(), (int) mb.getSize());
    presetName = f.getFileNameWithoutExtension();
    return true;
}

void GunmanProcessor::syncSelections()
{
    std::lock_guard<std::mutex> g (userLock);
    for (auto& d : kDefaults) sel[d[0]] = apvts.state.getProperty (d[0]).toString();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GunmanProcessor(); }
