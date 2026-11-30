#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
const juce::Identifier patchId ("PATCH"), cableId ("CABLE"), learnId ("MIDILEARN"), mapId ("MAP");
const juce::Identifier dstProp ("dst"), srcProp ("src"), colourProp ("colour"), ccProp ("cc"),
    paramProp ("param"), presetProp ("presetName");
} // namespace

SiggisGrandfatherProcessor::SiggisGrandfatherProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SiggisGrandfather", sgparams::createLayout())
{
    ParamPtrs g;
    using namespace pid;
    pOsc1Wave = g.get (apvts, osc1_wave); pOsc1Oct = g.get (apvts, osc1_oct); pOsc1Fine = g.get (apvts, osc1_fine);
    pOsc1Pw = g.get (apvts, osc1_pw); pOsc2Wave = g.get (apvts, osc2_wave); pOsc2Oct = g.get (apvts, osc2_oct);
    pOsc2Semi = g.get (apvts, osc2_semi); pOsc2Fine = g.get (apvts, osc2_fine); pOsc2Pw = g.get (apvts, osc2_pw);
    pSync = g.get (apvts, osc_sync); pGlide = g.get (apvts, glide); pModPitch = g.get (apvts, mod_pitch);
    pMix1 = g.get (apvts, mix_osc1); pMix2 = g.get (apvts, mix_osc2); pMixN = g.get (apvts, mix_noise);
    pCutoff = g.get (apvts, vcf_cutoff); pRes = g.get (apvts, vcf_res); pKeytrack = g.get (apvts, vcf_keytrack);
    pVcfEnv = g.get (apvts, vcf_env); pVcfLfo = g.get (apvts, vcf_lfo); pHp = g.get (apvts, hpf_cutoff);
    pA = g.get (apvts, env_attack); pD = g.get (apvts, env_decay); pS = g.get (apvts, env_sustain);
    pR = g.get (apvts, env_release); pRetrig = g.get (apvts, env_retrig); pVcaEnv = g.get (apvts, vca_env);
    pLfoWave = g.get (apvts, lfo_wave); pLfoRate = g.get (apvts, lfo_rate); pLfoSync = g.get (apvts, lfo_sync);
    pLfoDiv = g.get (apvts, lfo_div); pAtten = g.get (apvts, util_atten); pDrive = g.get (apvts, drive);
    pVolume = g.get (apvts, volume); pOs = g.get (apvts, oversampling); pRevMix = g.get (apvts, rev_mix);
    pRevDecay = g.get (apvts, rev_decay); pRevTone = g.get (apvts, rev_tone); pArpMode = g.get (apvts, arp_mode);
    pArpRate = g.get (apvts, arp_rate); pArpOct = g.get (apvts, arp_oct); pArpGate = g.get (apvts, arp_gate);
    pSeqLen = g.get (apvts, seq_length); pSwing = g.get (apvts, seq_swing);
    for (int i = 0; i < numSteps; ++i)
    {
        pSeqStep[(size_t) i] = g.get (apvts, seqStep (i));
        pSeqGate[(size_t) i] = g.get (apvts, seqGate (i));
    }

    for (auto& c : ccMap) c.store (-1);
    for (auto* p : getParameters())
        paramList.add (dynamic_cast<juce::RangedAudioParameter*> (p));

    getPatchTree();
    engine.setPatch (&patch);
    // Bewusst kein juce::Timer im Processor: ein laufender Timer-Thread im Plugin fuehrte unter
    // Windows beim Prozessende ohne sauberes Entladen zu Exit-Code 1 (pluginval out-of-process).
}

SiggisGrandfatherProcessor::~SiggisGrandfatherProcessor() { cancelPendingUpdate(); }

// ============================================================================ Audio
void SiggisGrandfatherProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    sequencer.prepare (sampleRate);
    sequencedMidi.ensureSize (8192);
    updateEngineParams();
    engine.reset();
    lastLatency = engine.getLatencySamples();
    engineLatency.store (lastLatency);
    setLatencySamples (lastLatency);

    presetFadeStep = float (1.0 / (0.005 * sampleRate)); // 5 ms Blende
    presetFadeGain = presetSwitch.load() == switchIdle ? 1.0f : 0.0f;
    prepared.store (true);
}

bool SiggisGrandfatherProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void SiggisGrandfatherProcessor::updateEngineParams() noexcept
{
    sg::EngineParams p;
    p.osc1Wave = int (pOsc1Wave->load());
    p.osc2Wave = int (pOsc2Wave->load());
    p.osc1Octave = int (pOsc1Oct->load()) - 2;
    p.osc2Octave = int (pOsc2Oct->load()) - 2;
    p.osc2Semi = pOsc2Semi->load();
    p.osc1Fine = pOsc1Fine->load();
    p.osc2Fine = pOsc2Fine->load();
    p.osc1Pw = pOsc1Pw->load();
    p.osc2Pw = pOsc2Pw->load();
    p.sync = pSync->load() > 0.5f;
    p.glide = pGlide->load();
    p.mixOsc1 = pMix1->load();
    p.mixOsc2 = pMix2->load();
    p.mixNoise = pMixN->load();
    p.cutoff = pCutoff->load();
    p.resonance = pRes->load();
    p.keytrack = pKeytrack->load();
    p.filterEnvAmount = pVcfEnv->load();
    p.hpCutoff = pHp->load();
    p.attack = pA->load();
    p.decay = pD->load();
    p.sustain = pS->load();
    p.release = pR->load();
    p.retrigger = pRetrig->load() > 0.5f;
    p.vcaEnvAmount = pVcaEnv->load();
    p.volumeDb = pVolume->load();
    p.oversamplingIndex = int (pOs->load());
    p.modPitch = pModPitch->load();
    p.filterLfoAmount = pVcfLfo->load();
    p.lfoWave = int (pLfoWave->load());
    p.lfoRate = pLfoRate->load();
    p.attenuator = pAtten->load();
    p.drive = pDrive->load();
    p.reverbMix = pRevMix->load();
    p.reverbDecay = pRevDecay->load();
    p.reverbTone = pRevTone->load();
    engine.setParams (p);
}

void SiggisGrandfatherProcessor::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
        engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        engine.setPitchBend ((float (m.getPitchWheelValue()) - 8192.0f) / 8192.0f * 2.0f);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        engine.allNotesOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        const int target = learnTarget.load();
        if (target >= 0)
        {
            // Ein CC steuert genau einen Parameter: alte Zuordnung des Ziels loesen
            for (auto& c : ccMap)
                if (c.load() == target) c.store (-1);
            ccMap[(size_t) cc].store (target);
            learnTarget.store (-1);
        }
        const int mapped = ccMap[(size_t) cc].load();
        // JUCE reicht Parameteraenderungen aus dem Audio-Thread echtzeitfaehig an den Host weiter
        if (auto* p = paramList[mapped])
            p->setValueNotifyingHost (float (m.getControllerValue()) / 127.0f);
    }
}

sg::Sequencer::Transport SiggisGrandfatherProcessor::readTransport() const noexcept
{
    sg::Sequencer::Transport t;
    if (auto* head = getPlayHead())
    {
        if (const auto pos = head->getPosition())
        {
            if (const auto bpm = pos->getBpm())
                t.bpm = juce::jlimit (20.0, 400.0, *bpm);
            if (const auto ppq = pos->getPpqPosition())
            {
                t.ppqAtStart = *ppq;
                t.playing = pos->getIsPlaying();
            }
        }
    }
    return t;
}

void SiggisGrandfatherProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    lastProcessMs.store (juce::Time::getMillisecondCounter());
    updateEngineParams();

    // Neues Preset wurde im stummen Zustand angewendet: Zustaende auf die neuen Werte setzen,
    // danach blendet applyPresetFade wieder ein.
    int expected = switchApplied;
    if (presetSwitch.compare_exchange_strong (expected, switchIdle))
        engine.snapToParams();

    const int numSamples = buffer.getNumSamples();
    const auto transport = readTransport();

    // LFO-Host-Sync: Rate aus dem Tempo, Phase an der Songposition ausrichten
    if (pLfoSync->load() > 0.5f)
    {
        const int div = juce::jlimit (0, (int) std::size (sgparams::lfoDivBeats) - 1, int (pLfoDiv->load()));
        const double beats = sgparams::lfoDivBeats[div];
        engine.setLfoRate (float (transport.bpm / 60.0 / beats));
        if (transport.playing)
            engine.setLfoPhase (float (std::fmod (transport.ppqAtStart / beats, 1.0)));
    }

    // Arp/Sequencer formt den MIDI-Strom um (sample-genau)
    sg::Sequencer::Settings s;
    s.mode = sg::Sequencer::Mode (juce::jlimit (0, 5, int (pArpMode->load())));
    s.stepBeats = sgparams::arpRateBeats[juce::jlimit (0, (int) std::size (sgparams::arpRateBeats) - 1, int (pArpRate->load()))];
    s.octaves = int (pArpOct->load());
    s.gate = pArpGate->load();
    s.length = int (pSeqLen->load());
    s.swing = pSwing->load();
    for (int i = 0; i < pid::numSteps; ++i)
    {
        s.pitch[(size_t) i] = int (pSeqStep[(size_t) i]->load());
        s.gates[(size_t) i] = pSeqGate[(size_t) i]->load() > 0.5f;
    }
    sequencer.setSettings (s);
    sequencer.process (midi, sequencedMidi, numSamples, transport);

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    auto renderTo = [&] (int from, int to)
    {
        engine.render (outL + from, outR != nullptr ? outR + from : nullptr, to - from);
    };
    int pos = 0;

    for (const auto meta : sequencedMidi)
    {
        const int eventPos = juce::jlimit (0, numSamples, meta.samplePosition);
        if (eventPos > pos)
        {
            renderTo (pos, eventPos);
            pos = eventPos;
        }
        handleMidi (meta.getMessage());
    }
    if (pos < numSamples)
        renderTo (pos, numSamples);

    applyPresetFade (outL, outR, numSamples);

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    midi.clear();
    uiSeqStep.store (sequencer.getCurrentStep());
    uiGate.store (engine.isGateOpen());
    uiLfoValue.store (engine.getLfoValue());
    uiEnvValue.store (engine.getEnvValue());

    engineLatency.store (engine.getLatencySamples());
}

void SiggisGrandfatherProcessor::applyPresetFade (float* l, float* r, int numSamples) noexcept
{
    const int state = presetSwitch.load();
    if (state == switchIdle && presetFadeGain >= 1.0f)
        return;

    const bool fadeOut = state != switchIdle; // FadingOut/Muted/Applied: Richtung stumm
    for (int i = 0; i < numSamples; ++i)
    {
        presetFadeGain = fadeOut ? std::max (0.0f, presetFadeGain - presetFadeStep)
                                 : std::min (1.0f, presetFadeGain + presetFadeStep);
        const float g = 0.5f - 0.5f * std::cos (sg::pi * presetFadeGain); // Raised-Cosine: Steigung 0 an beiden Enden
        l[i] *= g;
        if (r != nullptr) r[i] *= g;
    }

    int expected = switchFadingOut;
    if (presetFadeGain <= 0.0f && presetSwitch.compare_exchange_strong (expected, switchMuted))
        triggerAsyncUpdate();
}

bool SiggisGrandfatherProcessor::isAudioRunning() const noexcept
{
    return prepared.load() && juce::Time::getMillisecondCounter() - lastProcessMs.load() < 250;
}

void SiggisGrandfatherProcessor::requestPresetChange (std::function<void()> apply)
{
    if (! isAudioRunning())
    {
        pendingPresetApply = nullptr;
        apply();
        // Eine angefangene Blende loest sich beim naechsten Block selbst (Muted -> Async -> Applied).
        return;
    }
    pendingPresetApply = std::move (apply);
    int expected = switchIdle;
    if (! presetSwitch.compare_exchange_strong (expected, switchFadingOut))
    {
        expected = switchApplied; // vorheriges Preset noch nicht eingeblendet: erneut ausblenden
        presetSwitch.compare_exchange_strong (expected, switchFadingOut);
    }
}

void SiggisGrandfatherProcessor::handleAsyncUpdate()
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

void SiggisGrandfatherProcessor::requestFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, getNumPrograms()))
        return;
    currentProgram = index; // Anzeige folgt sofort, Klang nach der Blende
    requestPresetChange ([this, index] { loadFactoryPreset (index); });
}

bool SiggisGrandfatherProcessor::requestUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    requestPresetChange ([this, file] { loadUserPreset (file); });
    return true;
}

// ============================================================================ Latenz (Message-Thread)
void SiggisGrandfatherProcessor::syncLatency()
{
    const int latency = engineLatency.load();
    if (latency != lastLatency)
    {
        lastLatency = latency;
        setLatencySamples (latency);
    }
}

int SiggisGrandfatherProcessor::getLearnedCc (int parameterIndex) const noexcept
{
    for (size_t cc = 0; cc < ccMap.size(); ++cc)
        if (ccMap[cc].load() == parameterIndex)
            return (int) cc;
    return -1;
}

void SiggisGrandfatherProcessor::clearMidiLearn (int parameterIndex) noexcept
{
    for (auto& c : ccMap)
        if (c.load() == parameterIndex) c.store (-1);
}

// ============================================================================ Patchbay
juce::ValueTree SiggisGrandfatherProcessor::getPatchTree()
{
    auto tree = apvts.state.getChildWithName (patchId);
    if (! tree.isValid())
    {
        tree = juce::ValueTree (patchId);
        apvts.state.appendChild (tree, nullptr);
    }
    return tree;
}

void SiggisGrandfatherProcessor::syncPatchFromState()
{
    patch.clear();
    auto tree = getPatchTree();
    for (const auto& c : tree)
    {
        const int d = c.getProperty (dstProp, -1);
        const int s = c.getProperty (srcProp, -1);
        if (d >= 0 && d < sg::numDst && s >= 0 && s < sg::numSrc)
            patch.connect (sg::Dst (d), sg::Src (s));
    }
}

void SiggisGrandfatherProcessor::connectCable (sg::Dst dst, sg::Src src, juce::uint32 colour)
{
    disconnectCable (dst);
    juce::ValueTree cable (cableId);
    cable.setProperty (dstProp, int (dst), nullptr);
    cable.setProperty (srcProp, int (src), nullptr);
    cable.setProperty (colourProp, juce::String::toHexString ((juce::int64) colour), nullptr);
    getPatchTree().appendChild (cable, nullptr);
    patch.connect (dst, src);
}

void SiggisGrandfatherProcessor::disconnectCable (sg::Dst dst)
{
    auto tree = getPatchTree();
    for (int i = tree.getNumChildren(); --i >= 0;)
        if ((int) tree.getChild (i).getProperty (dstProp, -1) == int (dst))
            tree.removeChild (i, nullptr);
    patch.disconnect (dst);
}

juce::uint32 SiggisGrandfatherProcessor::getCableColour (sg::Dst dst) const
{
    for (const auto& c : apvts.state.getChildWithName (patchId))
        if ((int) c.getProperty (dstProp, -1) == int (dst))
            return (juce::uint32) c.getProperty (colourProp).toString().getHexValue64();
    return sgpresets::cableColours[0];
}

void SiggisGrandfatherProcessor::setCableColour (sg::Dst dst, juce::uint32 colour)
{
    for (auto c : getPatchTree())
        if ((int) c.getProperty (dstProp, -1) == int (dst))
            c.setProperty (colourProp, juce::String::toHexString ((juce::int64) colour), nullptr);
}

// ============================================================================ Presets
int SiggisGrandfatherProcessor::getNumPrograms()
{
    return (int) sgpresets::factoryPresets().size();
}

const juce::String SiggisGrandfatherProcessor::getProgramName (int index)
{
    const auto& all = sgpresets::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) all.size()) ? all[(size_t) index].name : juce::String();
}

void SiggisGrandfatherProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        loadFactoryPreset (index);
}

void SiggisGrandfatherProcessor::loadFactoryPreset (int index)
{
    const auto& preset = sgpresets::factoryPresets()[(size_t) index];
    currentProgram = index;
    sgpresets::applyToParameters (preset, apvts);

    getPatchTree().removeAllChildren (nullptr);
    patch.clear();
    for (const auto& c : preset.cables)
        connectCable (c.dst, c.src, c.colour);

    apvts.state.setProperty (presetProp, preset.name, nullptr);
}

juce::String SiggisGrandfatherProcessor::getPresetName() const
{
    return apvts.state.getProperty (presetProp, "Init").toString();
}

juce::File SiggisGrandfatherProcessor::getUserPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Siggis Grandfather").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool SiggisGrandfatherProcessor::saveUserPreset (const juce::File& file)
{
    apvts.state.setProperty (presetProp, file.getFileNameWithoutExtension(), nullptr);
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        return xml->writeTo (file);
    return false;
}

bool SiggisGrandfatherProcessor::loadUserPreset (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            forceParametersFromState();
            apvts.state.setProperty (presetProp, file.getFileNameWithoutExtension(), nullptr);
            syncPatchFromState();
            return true;
        }
    }
    return false;
}

// ============================================================================ State
void SiggisGrandfatherProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName (learnId), nullptr);
    juce::ValueTree learn (learnId);
    for (size_t cc = 0; cc < ccMap.size(); ++cc)
    {
        const int idx = ccMap[cc].load();
        if (auto* p = paramList[idx])
        {
            juce::ValueTree m (mapId);
            m.setProperty (ccProp, (int) cc, nullptr);
            m.setProperty (paramProp, p->getParameterID(), nullptr);
            learn.appendChild (m, nullptr);
        }
    }
    state.appendChild (learn, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SiggisGrandfatherProcessor::setStateInformation (const void* data, int sizeInBytes)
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

void SiggisGrandfatherProcessor::forceParametersFromState()
{
    // replaceState() aktualisiert einen Parameter nur, wenn sich dessen Klartextwert aendert.
    // Bools/Choices koennen aber normalisierte Zwischenwerte tragen (z.B. 0.24 -> plain 0);
    // dann bliebe der alte Wert stehen. Deshalb hier jeden Parameter explizit setzen.
    for (auto* p : paramList)
    {
        if (p == nullptr) continue;
        const float target = p->convertTo0to1 (apvts.getRawParameterValue (p->getParameterID())->load());
        if (std::abs (p->getValue() - target) > 1.0e-6f)
            p->setValueNotifyingHost (target);
    }
}

juce::AudioProcessorEditor* SiggisGrandfatherProcessor::createEditor()
{
    return new SiggisGrandfatherEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SiggisGrandfatherProcessor();
}
