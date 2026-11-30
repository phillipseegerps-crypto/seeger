#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
const juce::Identifier presetProp ("presetName"), patchId ("PATCH"), cableId ("CABLE"),
    dstProp ("dst"), srcProp ("src"), colourProp ("colour"), learnId ("MIDILEARN"), mapId ("MAP"),
    ccProp ("cc"), paramProp ("param");
} // namespace

juce::AudioProcessor::BusesProperties VougeoderProcessor::makeBuses (bool fx)
{
    // Haupteingang: beim Effekt der Traeger (Spur, auf der das Plugin sitzt), beim Instrument
    // standardmaessig aus. Zweiter Eingang = Sidechain (Modulator, z. B. Gesang).
    return juce::AudioProcessor::BusesProperties()
        .withInput ("Input", juce::AudioChannelSet::stereo(), fx)
        .withInput ("Sidechain", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
}

VougeoderProcessor::VougeoderProcessor (bool fxVariant)
    : AudioProcessor (makeBuses (fxVariant)),
      apvts (*this, nullptr, "Vougeoder", swparams::createLayout (fxVariant)),
      fx (fxVariant)
{
    auto get = [this] (const juce::String& id)
    {
        auto* v = apvts.getRawParameterValue (id);
        jassert (v != nullptr);
        return v;
    };
    using namespace pid;
    p.mode = get (mode); p.bands = get (bands); p.res = get (resonance); p.shift = get (shift);
    p.att = get (env_attack); p.rel = get (env_release); p.hold = get (hold); p.spread = get (spread);
    p.sib = get (sibilance); p.modGain = get (mod_gain); p.gate = get (gate); p.src = get (car_source);
    p.wave = get (car_wave); p.pw = get (car_pw); p.oct = get (car_oct); p.detune = get (car_detune);
    p.bmix = get (car_bmix); p.noise = get (car_noise); p.mono = get (car_mono); p.glide = get (car_glide);
    p.cA = get (car_attack); p.cD = get (car_decay); p.cS = get (car_sustain); p.cR = get (car_release);
    p.drone = get (drone); p.droneNote = get (drone_note); p.modDirect = get (mod_direct); p.carDirect = get (car_direct);
    p.lfoWave = get (lfo_wave); p.lfoRate = get (lfo_rate); p.lfoSync = get (lfo_sync); p.lfoDiv = get (lfo_div);
    p.lfoShift = get (lfo_shift); p.sweep = get (sweep); p.sweepWidth = get (sweep_width); p.drive = get (drive);
    p.volume = get (volume);
    p.modSource = get (mod_source);
    for (int i = 0; i < numBandControls; ++i)
        p.band[(size_t) i] = get (band (i));
    for (auto& e : uiBandEnv) e.store (0.0f);
    apvts.state.setProperty (presetProp, "Init", nullptr);
    getPatchTree();
    engine.setPatch (&patch);
    for (auto& c : ccMap) c.store (-1);
    for (auto* prm : getParameters())
        paramList.add (dynamic_cast<juce::RangedAudioParameter*> (prm));
}

VougeoderProcessor::~VougeoderProcessor() { cancelPendingUpdate(); }

// ============================================================================ Audio
void VougeoderProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto n = (size_t) juce::jmax (samplesPerBlock, 8192); // Reserve, falls der Host groessere Bloecke schickt
    modScratch.assign (n, 0.0f);
    carScratch.assign (n, 0.0f);
    talkScratch.assign (n, 0.0f);
    talk.prepare (sampleRate);
    previewRmsCoef = float (1.0 - std::exp (-1.0 / (0.4 * sampleRate)));   // RMS ueber ~400 ms
    previewGainCoef = float (1.0 - std::exp (-1.0 / (0.15 * sampleRate))); // Verstaerkung gleitet ~150 ms
    engine.prepare (sampleRate, samplesPerBlock);
    updateEngineParams();
    engine.reset();
    droneNotePlaying = -1;
    presetFadeStep = float (1.0 / (0.005 * sampleRate));
    presetFadeGain = presetSwitch.load() == switchIdle ? 1.0f : 0.0f;
    prepared.store (true);
}

bool VougeoderProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    for (int i = 0; i < layouts.inputBuses.size(); ++i)
    {
        const auto in = layouts.getChannelSet (true, i);
        if (! in.isDisabled() && in != juce::AudioChannelSet::stereo() && in != juce::AudioChannelSet::mono())
            return false;
    }
    return true;
}

void VougeoderProcessor::updateEngineParams() noexcept
{
    sw::EngineParams e;
    e.mode = int (p.mode->load());
    e.bands = swparams::bandCounts[juce::jlimit (0, 2, int (p.bands->load()))];
    e.resonance = p.res->load();
    e.shift = p.shift->load();
    e.attack = p.att->load();
    e.release = p.rel->load();
    e.hold = p.hold->load() > 0.5f;
    for (int i = 0; i < pid::numBandControls; ++i)
        e.bandLevel[(size_t) i] = p.band[(size_t) i]->load();
    e.spread = p.spread->load();
    e.sibilance = p.sib->load();
    e.modGainDb = p.modGain->load();
    e.gateDb = p.gate->load();
    e.carrierSource = forceInternalCarrier ? 0 : int (p.src->load());
    e.carrier.wave = int (p.wave->load());
    e.carrier.pulseWidth = p.pw->load();
    e.carrier.octave = int (p.oct->load());
    e.carrier.detuneCents = p.detune->load();
    e.carrier.oscBMix = p.bmix->load();
    e.carrier.noise = p.noise->load();
    e.carrier.mono = p.mono->load() > 0.5f;
    e.carrier.glideS = p.glide->load();
    e.carrier.attack = p.cA->load();
    e.carrier.decay = p.cD->load();
    e.carrier.sustain = p.cS->load();
    e.carrier.release = p.cR->load();
    e.modDirect = p.modDirect->load();
    e.carrierDirect = p.carDirect->load();
    e.lfoWave = int (p.lfoWave->load());
    e.lfoRate = p.lfoRate->load();
    e.lfoToShift = p.lfoShift->load();
    e.sweep = p.sweep->load();
    e.sweepWidth = p.sweepWidth->load();
    e.drive = p.drive->load();
    e.volumeDb = p.volume->load();
    engine.setParams (e);
}

void VougeoderProcessor::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
        engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        engine.setPitchBend ((float (m.getPitchWheelValue()) - 8192.0f) / 8192.0f * 2.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        engine.allNotesOff();
        droneNotePlaying = -1; // Drone wird im naechsten Block neu angeschlagen
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (const int target = learnTarget.load(); target >= 0)
        {
            for (auto& c : ccMap) // ein CC steuert genau einen Parameter
                if (c.load() == target) c.store (-1);
            ccMap[(size_t) cc].store (target);
            learnTarget.store (-1);
        }
        if (auto* prm = paramList[ccMap[(size_t) cc].load()])
            prm->setValueNotifyingHost (float (m.getControllerValue()) / 127.0f);
    }
}

int VougeoderProcessor::getLearnedCc (int parameterIndex) const noexcept
{
    for (size_t cc = 0; cc < ccMap.size(); ++cc)
        if (ccMap[cc].load() == parameterIndex) return (int) cc;
    return -1;
}

void VougeoderProcessor::clearMidiLearn (int parameterIndex) noexcept
{
    for (auto& c : ccMap)
        if (c.load() == parameterIndex) c.store (-1);
}

void VougeoderProcessor::renderChunk (const float* mod, const float* car, float* l, float* r, int n) noexcept
{
    engine.render (mod, car, l, r, n);
}

void VougeoderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    lastProcessMs.store (juce::Time::getMillisecondCounter());
    const int numSamples = buffer.getNumSamples();

    // Eingaenge zu Mono summieren, bevor der Ausgang (gleicher Puffer) ueberschrieben wird.
    auto sumToMono = [numSamples] (const juce::AudioBuffer<float>& b, std::vector<float>& dst) -> const float*
    {
        if (b.getNumChannels() == 0 || (int) dst.size() < numSamples) return nullptr;
        const float scale = 1.0f / float (b.getNumChannels());
        for (int i = 0; i < numSamples; ++i)
        {
            float s = 0.0f;
            for (int ch = 0; ch < b.getNumChannels(); ++ch) s += b.getReadPointer (ch)[i];
            dst[(size_t) i] = s * scale;
        }
        return dst.data();
    };
    const float* mod = nullptr;
    const float* car = nullptr;
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
        mod = sumToMono (getBusBuffer (buffer, true, 1), modScratch);
    if (getBus (true, 0)->isEnabled())
    {
        // Instrument ohne Sidechain: Haupteingang (falls der Host ihn liefert) ist der Modulator
        if (fx || mod != nullptr) car = sumToMono (getBusBuffer (buffer, true, 0), carScratch);
        else mod = sumToMono (getBusBuffer (buffer, true, 0), modScratch);
    }

    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* head = getPlayHead())
        if (const auto pos = head->getPosition())
        {
            if (const auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 400.0, *b);
            if (const auto q = pos->getPpqPosition()) { ppq = *q; playing = pos->getIsPlaying(); }
        }

    // ---- Vorschau-Pfad: echtes Signal erkennen (ca. -50 dBFS) und dann dauerhaft dabei bleiben
    auto hasSignal = [numSamples] (const float* x)
    {
        if (x == nullptr) return false;
        for (int i = 0; i < numSamples; ++i)
            if (std::abs (x[i]) > 0.003f) return true;
        return false;
    };
    sidechainSeen = sidechainSeen || hasSignal (mod);
    trackAudioSeen = trackAudioSeen || (fx && hasSignal (car));
    if (! fx)
        for (const auto meta : midi)
            if (meta.getMessage().isNoteOn()) { midiSeen = true; break; }

    const int modSource = int (p.modSource->load()); // 0 Auto, 1 Sidechain, 2 Intern
    const bool internalVoice = modSource == 2 || (modSource == 0 && ! sidechainSeen);
    // Auto-Traeger: Instrument bis zur ersten Note als Drone, FX bis zum ersten Ton auf der Spur
    const bool autoCarrier = modSource == 0 && (fx ? ! trackAudioSeen : ! midiSeen);
    forceInternalCarrier = fx && autoCarrier;
    if (internalVoice && (int) talkScratch.size() >= numSamples)
    {
        talk.setTempo (bpm);
        for (int i = 0; i < numSamples; ++i) talkScratch[(size_t) i] = talk.process();
        mod = talkScratch.data();
    }

    updateEngineParams();
    int expected = switchApplied;
    if (presetSwitch.compare_exchange_strong (expected, switchIdle))
        engine.snapToParams();

    // LFO-Sync am Songtempo
    if (p.lfoSync->load() > 0.5f)
    {
        const int div = juce::jlimit (0, (int) std::size (swparams::lfoDivBeats) - 1, int (p.lfoDiv->load()));
        const double beats = swparams::lfoDivBeats[div];
        engine.setLfoRate (float (bpm / 60.0 / beats));
        if (playing) engine.setLfoPhase (float (std::fmod (ppq / beats, 1.0)));
    }
    else
        engine.setLfoRate (-1.0f);

    // Drone: Traeger klingt ohne MIDI auf einer festen Note
    const bool droneOn = p.drone->load() > 0.5f || autoCarrier;
    const int droneNote = int (p.droneNote->load());
    if (droneOn && droneNotePlaying != droneNote)
    {
        if (droneNotePlaying >= 0) engine.noteOff (droneNotePlaying);
        engine.noteOn (droneNote, 1.0f);
        droneNotePlaying = droneNote;
    }
    else if (! droneOn && droneNotePlaying >= 0)
    {
        engine.noteOff (droneNotePlaying);
        droneNotePlaying = -1;
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    int pos = 0;
    auto renderTo = [&] (int to)
    {
        if (to > pos)
            renderChunk (mod ? mod + pos : nullptr, car ? car + pos : nullptr, outL + pos, outR ? outR + pos : nullptr, to - pos);
        pos = to;
    };
    if (! fx)
        for (const auto meta : midi)
        {
            renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
            handleMidi (meta.getMessage());
        }
    renderTo (numSamples);

    processOutputStage (outL, outR, numSamples, internalVoice);
    applyPresetFade (outL, outR, numSamples);
    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
    midi.clear();

    const int n = engine.getBandCount();
    uiBandCount.store (n);
    for (int i = 0; i < n; ++i) uiBandEnv[(size_t) i].store (engine.getBandEnvelope (i));
    uiModLevel.store (engine.getModulatorLevel());
    uiLfo.store (engine.getLfoValue());
    uiCarrierActive.store (engine.isCarrierActive());
    uiInternalVoice.store (internalVoice);
    uiAutoCarrier.store (autoCarrier);
}

// ============================================================================ Ausgangsstufe
void VougeoderProcessor::processOutputStage (float* l, float* r, int n, bool preview) noexcept
{
    constexpr float target = 0.12f;             // ~ -18 dBFS RMS fuer die Vorschau
    constexpr float minGain = 0.125f, maxGain = 8.0f; // +-18 dB
    constexpr float knee = 0.89f;               // -1 dBFS: darueber weich begrenzen
    auto softLimit = [] (float x)
    {
        const float a = std::abs (x);
        if (a <= knee) return x;
        const float over = (a - knee) / (1.0f - knee);
        return std::copysign (knee + (1.0f - knee) * sw::fastTanh (over), x);
    };
    // Schneller Pfad (Normalbetrieb): kein Pegelangleich aktiv -> nur Spitzen pruefen
    if (! preview && std::abs (previewGain - 1.0f) < 1.0e-4f)
    {
        previewGain = 1.0f;
        previewRms = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            if (std::abs (l[i]) > knee) l[i] = softLimit (l[i]);
            if (r != nullptr && std::abs (r[i]) > knee) r[i] = softLimit (r[i]);
        }
        return;
    }
    for (int i = 0; i < n; ++i)
    {
        // Lauterer Kanal statt Mono-Summe: gespreizte Baender (L/R dekorreliert, oft ungleich laut)
        // wuerden sich in der Summe ausloeschen bzw. den Pegel unterschaetzen
        const float power = r != nullptr ? std::max (l[i] * l[i], r[i] * r[i]) : l[i] * l[i];
        previewRms += previewRmsCoef * (power - previewRms);
        const float wanted = preview && previewRms > 1.0e-8f
                                 ? std::clamp (target / std::sqrt (previewRms), minGain, maxGain)
                                 : 1.0f;
        previewGain += previewGainCoef * (wanted - previewGain);
        l[i] = softLimit (l[i] * previewGain);
        if (r != nullptr) r[i] = softLimit (r[i] * previewGain);
    }
    previewRms = sw::killDenormal (previewRms);
}

// ============================================================================ Presetwechsel mit Blende
void VougeoderProcessor::applyPresetFade (float* l, float* r, int numSamples) noexcept
{
    const int state = presetSwitch.load();
    if (state == switchIdle && presetFadeGain >= 1.0f)
        return;
    const bool fadeOut = state != switchIdle;
    for (int i = 0; i < numSamples; ++i)
    {
        presetFadeGain = fadeOut ? std::max (0.0f, presetFadeGain - presetFadeStep)
                                 : std::min (1.0f, presetFadeGain + presetFadeStep);
        const float g = 0.5f - 0.5f * std::cos (sw::pi * presetFadeGain); // Raised-Cosine
        l[i] *= g;
        if (r != nullptr) r[i] *= g;
    }
    int expected = switchFadingOut;
    if (presetFadeGain <= 0.0f && presetSwitch.compare_exchange_strong (expected, switchMuted))
        triggerAsyncUpdate();
}

bool VougeoderProcessor::isAudioRunning() const noexcept
{
    return prepared.load() && juce::Time::getMillisecondCounter() - lastProcessMs.load() < 250;
}

void VougeoderProcessor::requestPresetChange (std::function<void()> apply)
{
    if (! isAudioRunning())
    {
        pendingPresetApply = nullptr;
        apply();
        return;
    }
    pendingPresetApply = std::move (apply);
    int expected = switchIdle;
    if (! presetSwitch.compare_exchange_strong (expected, switchFadingOut))
    {
        expected = switchApplied;
        presetSwitch.compare_exchange_strong (expected, switchFadingOut);
    }
}

void VougeoderProcessor::handleAsyncUpdate()
{
    if (presetSwitch.load() != switchMuted)
        return;
    if (auto apply = std::move (pendingPresetApply))
    {
        pendingPresetApply = nullptr;
        apply();
    }
    presetSwitch.store (switchApplied);
}

void VougeoderProcessor::requestFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index;
    requestPresetChange ([this, index] { loadFactoryPreset (index); });
}

bool VougeoderProcessor::requestUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    requestPresetChange ([this, file] { loadUserPreset (file); });
    return true;
}

// ============================================================================ Patchbay
juce::ValueTree VougeoderProcessor::getPatchTree()
{
    auto tree = apvts.state.getChildWithName (patchId);
    if (! tree.isValid())
    {
        tree = juce::ValueTree (patchId);
        apvts.state.appendChild (tree, nullptr);
    }
    return tree;
}

void VougeoderProcessor::syncPatchFromState()
{
    patch.clear();
    for (const auto& c : getPatchTree())
    {
        const int d = c.getProperty (dstProp, -1), s = c.getProperty (srcProp, -1);
        if (d >= 0 && d < sw::numDst && s >= 0 && s < sw::numSrc)
            patch.connect (sw::Dst (d), sw::Src (s));
    }
}

void VougeoderProcessor::connectCable (sw::Dst dst, sw::Src src, juce::uint32 colour)
{
    disconnectCable (dst);
    juce::ValueTree cable (cableId);
    cable.setProperty (dstProp, int (dst), nullptr);
    cable.setProperty (srcProp, int (src), nullptr);
    cable.setProperty (colourProp, juce::String::toHexString ((juce::int64) colour), nullptr);
    getPatchTree().appendChild (cable, nullptr);
    patch.connect (dst, src);
}

void VougeoderProcessor::disconnectCable (sw::Dst dst)
{
    auto tree = getPatchTree();
    for (int i = tree.getNumChildren(); --i >= 0;)
        if ((int) tree.getChild (i).getProperty (dstProp, -1) == int (dst))
            tree.removeChild (i, nullptr);
    patch.disconnect (dst);
}

juce::uint32 VougeoderProcessor::getCableColour (sw::Dst dst) const
{
    for (const auto& c : apvts.state.getChildWithName (patchId))
        if ((int) c.getProperty (dstProp, -1) == int (dst))
            return (juce::uint32) c.getProperty (colourProp).toString().getHexValue64();
    return swpresets::cableColours[0];
}

void VougeoderProcessor::setCableColour (sw::Dst dst, juce::uint32 colour)
{
    for (auto c : getPatchTree())
        if ((int) c.getProperty (dstProp, -1) == int (dst))
            c.setProperty (colourProp, juce::String::toHexString ((juce::int64) colour), nullptr);
}

// ============================================================================ Presets
int VougeoderProcessor::getNumPrograms() { return (int) swpresets::factoryPresets().size(); }

const juce::String VougeoderProcessor::getProgramName (int index)
{
    const auto& all = swpresets::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) all.size()) ? all[(size_t) index].name : juce::String();
}

void VougeoderProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        loadFactoryPreset (index);
}

void VougeoderProcessor::loadFactoryPreset (int index)
{
    const auto& preset = swpresets::factoryPresets()[(size_t) index];
    currentProgram = index;
    swpresets::applyToParameters (preset, apvts);
    if (fx) // Effekt: Traeger standardmaessig die eigene Spur, ausser das Preset will den internen
    {
        bool sourceSet = false;
        for (const auto& [id, v] : preset.values)
            sourceSet |= juce::String (id) == pid::car_source;
        if (! sourceSet)
            if (auto* src = apvts.getParameter (pid::car_source)) src->setValueNotifyingHost (1.0f);
    }
    getPatchTree().removeAllChildren (nullptr);
    patch.clear();
    for (const auto& c : preset.cables)
        connectCable (c.dst, c.src, c.colour);
    apvts.state.setProperty (presetProp, preset.name, nullptr);
}

juce::String VougeoderProcessor::getPresetName() const
{
    return apvts.state.getProperty (presetProp, "Init").toString();
}

juce::File VougeoderProcessor::getUserPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Vougeoder").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool VougeoderProcessor::saveUserPreset (const juce::File& file)
{
    apvts.state.setProperty (presetProp, file.getFileNameWithoutExtension(), nullptr);
    if (auto xml = apvts.copyState().createXml())
        return xml->writeTo (file);
    return false;
}

bool VougeoderProcessor::loadUserPreset (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            forceParametersFromState();
            apvts.state.setProperty (presetProp, file.getFileNameWithoutExtension(), nullptr);
            syncPatchFromState();
            return true;
        }
    return false;
}

// ============================================================================ State
void VougeoderProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName (learnId), nullptr);
    juce::ValueTree learn (learnId);
    for (size_t cc = 0; cc < ccMap.size(); ++cc)
        if (auto* prm = paramList[ccMap[cc].load()])
        {
            juce::ValueTree m (mapId);
            m.setProperty (ccProp, (int) cc, nullptr);
            m.setProperty (paramProp, prm->getParameterID(), nullptr);
            learn.appendChild (m, nullptr);
        }
    state.appendChild (learn, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void VougeoderProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;
    auto tree = juce::ValueTree::fromXml (*xml);
    for (auto& c : ccMap) c.store (-1);
    for (const auto& m : tree.getChildWithName (learnId))
    {
        const int cc = m.getProperty (ccProp, -1);
        const auto id = m.getProperty (paramProp).toString();
        for (int i = 0; i < paramList.size(); ++i)
            if (paramList[i] != nullptr && paramList[i]->getParameterID() == id && juce::isPositiveAndBelow (cc, 128))
                ccMap[(size_t) cc].store (i);
    }
    tree.removeChild (tree.getChildWithName (learnId), nullptr);
    apvts.replaceState (tree);
    forceParametersFromState();
    syncPatchFromState();
}

void VougeoderProcessor::forceParametersFromState()
{
    // replaceState() aktualisiert einen Parameter nur, wenn sich dessen Klartextwert aendert.
    // Bools/Choices koennen normalisierte Zwischenwerte tragen; daher jeden Parameter explizit setzen.
    for (auto* param : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param))
        {
            const float target = r->convertTo0to1 (apvts.getRawParameterValue (r->getParameterID())->load());
            if (std::abs (r->getValue() - target) > 1.0e-6f)
                r->setValueNotifyingHost (target);
        }
}
