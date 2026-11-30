#include "SynthEngine.h"

namespace sg
{
namespace
{
enum AudioIdx { aOsc1 = 0, aOsc2, aNoise, aMix };
}

void SynthEngine::prepare (double sr, int maximumBlockSize)
{
    sampleRate = sr;
    using OS = juce::dsp::Oversampling<float>;
    os2x = std::make_unique<OS> (1, 1, OS::filterHalfBandPolyphaseIIR, true, false);
    os4x = std::make_unique<OS> (1, 2, OS::filterHalfBandPolyphaseIIR, true, false);
    os2x->initProcessing ((size_t) std::max (maximumBlockSize, maxSubBlock));
    os4x->initProcessing ((size_t) std::max (maximumBlockSize, maxSubBlock));

    env.prepare (sr);
    lfo.prepare (sr);
    dcBlocker.prepare (sr);
    reverb.prepare (sr);

    for (auto* s : { &resSm, &mix1Sm, &mix2Sm, &mixNSm, &vcaAmtSm, &volumeSm, &envAmtSm, &lfoAmtSm, &keytrackSm,
                     &pw1Sm, &pw2Sm, &pitchDepthSm, &attenSm, &driveSm, &revMixSm })
        s->prepare (sr, 0.02f);
    cutoffLog2.prepare (sr, 0.008f);
    hpLog2.prepare (sr, 0.02f);

    reset();
}

void SynthEngine::reset()
{
    osc1.reset (0.0f);
    osc2.reset (0.37f);
    ladder.reset();
    highpass.reset();
    env.reset();
    lfo.reset();
    dcBlocker.reset();
    reverb.reset();
    if (os2x) os2x->reset();
    if (os4x) os4x->reset();

    snapSmoothers();

    numHeld = 0;
    attValue = multValue = lastLfo = 0.0f;
    lastAudio.fill (0.0f);
    osIndex = pendingOsIndex = params.oversamplingIndex;
}

void SynthEngine::snapSmoothers() noexcept
{
    cutoffLog2.reset (std::log2 (std::clamp (params.cutoff, 20.0f, 20000.0f)));
    hpLog2.reset (std::log2 (std::clamp (params.hpCutoff, 5.0f, 5000.0f)));
    resSm.reset (params.resonance);
    mix1Sm.reset (params.mixOsc1);
    mix2Sm.reset (params.mixOsc2);
    mixNSm.reset (params.mixNoise);
    vcaAmtSm.reset (params.vcaEnvAmount);
    volumeSm.reset (juce::Decibels::decibelsToGain (params.volumeDb, -80.0f));
    envAmtSm.reset (params.filterEnvAmount);
    lfoAmtSm.reset (params.filterLfoAmount);
    keytrackSm.reset (params.keytrack);
    pw1Sm.reset (params.osc1Pw);
    pw2Sm.reset (params.osc2Pw);
    pitchDepthSm.reset (params.modPitch * params.modPitch * 4.0f);
    attenSm.reset (params.attenuator);
    driveSm.reset (params.drive);
    revMixSm.reset (params.reverbMix);
    driveStage.setAmount (params.drive);
}

void SynthEngine::snapToParams() noexcept
{
    // Nach einem Presetwechsel (Ausgang stumm): Hallfahne des alten Presets loeschen und Glaetter
    // direkt auf die neuen Werte setzen. Filterzustaende, Huellkurve, Noten und Oszillatorphasen
    // bleiben: ein geloeschter Filterzustand erzeugte beim Einblenden einen hochfrequenten Einschwinger.
    reverb.reset();
    snapSmoothers();
}

void SynthEngine::setParams (const EngineParams& p) noexcept
{
    params = p;
    cutoffLog2.setTarget (std::log2 (std::clamp (p.cutoff, 20.0f, 20000.0f)));
    hpLog2.setTarget (std::log2 (std::clamp (p.hpCutoff, 5.0f, 5000.0f)));
    resSm.setTarget (std::clamp (p.resonance, 0.0f, 1.0f));
    mix1Sm.setTarget (p.mixOsc1);
    mix2Sm.setTarget (p.mixOsc2);
    mixNSm.setTarget (p.mixNoise);
    vcaAmtSm.setTarget (p.vcaEnvAmount);
    volumeSm.setTarget (juce::Decibels::decibelsToGain (p.volumeDb, -80.0f));
    envAmtSm.setTarget (p.filterEnvAmount);
    lfoAmtSm.setTarget (p.filterLfoAmount);
    keytrackSm.setTarget (p.keytrack);
    pw1Sm.setTarget (p.osc1Pw);
    pw2Sm.setTarget (p.osc2Pw);
    pitchDepthSm.setTarget (p.modPitch * p.modPitch * 4.0f);
    attenSm.setTarget (p.attenuator);
    driveSm.setTarget (p.drive);
    revMixSm.setTarget (p.reverbMix);
    reverb.setParameters (p.reverbDecay, p.reverbTone);

    osc1.setWave (Oscillator::Wave (std::clamp (p.osc1Wave, 0, 3)));
    osc2.setWave (Oscillator::Wave (std::clamp (p.osc2Wave, 0, 3)));
    lfo.setWave (Lfo::Wave (std::clamp (p.lfoWave, 0, 4)));

    // Glide als Zeitkonstante: ~ 'glide' Sekunden bis ~95 % des Intervalls
    glideCoef = p.glide <= 0.0005f ? 1.0f
                                   : 1.0f - std::exp (-3.0f / (p.glide * float (sampleRate)));

    pendingOsIndex = std::clamp (p.oversamplingIndex, 0, 2);
    env.setParameters (params.attack, params.decay, params.sustain, params.release);
}

void SynthEngine::noteOn (int note, float vel) noexcept
{
    // Note ggf. aus dem Stapel entfernen und oben neu ablegen (Last-Note-Prioritaet)
    int w = 0;
    for (int i = 0; i < numHeld; ++i)
        if (heldNotes[(size_t) i] != note)
            heldNotes[(size_t) w++] = heldNotes[(size_t) i];
    numHeld = w;

    const bool legato = numHeld > 0;
    if (numHeld == (int) heldNotes.size())
    {
        std::move (heldNotes.begin() + 1, heldNotes.end(), heldNotes.begin());
        --numHeld;
    }
    heldNotes[(size_t) numHeld++] = note;

    targetPitch = float (note);
    if (! hasPlayed)
    {
        currentPitch = targetPitch;
        hasPlayed = true;
    }
    velocity = std::clamp (vel, 0.0f, 1.0f);
    env.gateOn (! legato || params.retrigger);
}

void SynthEngine::noteOff (int note) noexcept
{
    int w = 0;
    for (int i = 0; i < numHeld; ++i)
        if (heldNotes[(size_t) i] != note)
            heldNotes[(size_t) w++] = heldNotes[(size_t) i];
    numHeld = w;

    if (numHeld == 0)
        env.gateOff();
    else
        targetPitch = float (heldNotes[(size_t) numHeld - 1]);
}

void SynthEngine::allNotesOff() noexcept
{
    numHeld = 0;
    env.gateOff();
}

int SynthEngine::getLatencySamples() const noexcept
{
    if (osIndex == 1 && os2x) return (int) std::lround (os2x->getLatencyInSamples());
    if (osIndex == 2 && os4x) return (int) std::lround (os4x->getLatencyInSamples());
    return 0;
}

juce::dsp::Oversampling<float>* SynthEngine::activeOversampler() noexcept
{
    if (osIndex == 1) return os2x.get();
    if (osIndex == 2) return os4x.get();
    return nullptr;
}

// ============================================================================ Modulationsmatrix
void SynthEngine::resolveRouting() noexcept
{
    for (int d = 0; d < numDst; ++d)
        route[(size_t) d] = patch != nullptr ? patch->effectiveSource (Dst (d)) : normalledSource[(size_t) d];

    // Audio-Rate-Pfad, sobald ein Steuer-Eingang (alles ausser VCF IN) von einer Audioquelle kommt,
    // oder VCF IN ueber ATT/MULT gespeist wird.
    audioRateMod = false;
    audioMask = 0;
    auto markGroup = [this] (Dst d, unsigned g) { if (isAudioRate (route[(size_t) d])) audioMask |= g; };
    markGroup (Dst::Osc1Pitch, gPitch1);
    markGroup (Dst::Osc2Pitch, gPitch2);
    markGroup (Dst::Osc1Pw, gPw);
    markGroup (Dst::Osc2Pw, gPw);
    markGroup (Dst::VcfMod1, gFilter);
    markGroup (Dst::VcfMod2, gFilter);
    markGroup (Dst::VcfRes, gFilter);
    markGroup (Dst::VcaCv, gVca);
    for (int d = 0; d < numDst; ++d)
    {
        const int s = route[(size_t) d];
        if (d == int (Dst::VcfIn))
        {
            if (s == int (Src::AttOut) || s == int (Src::Mult1) || s == int (Src::Mult2))
                audioRateMod = audioRateMod || isAudioRate (s);
            continue;
        }
        if (d == int (Dst::AttIn) || d == int (Dst::MultIn))
            continue; // zaehlt nur, wenn der Utility-Ausgang irgendwo verwendet wird (unten erfasst)
        audioRateMod = audioRateMod || isAudioRate (s);
    }
}

bool SynthEngine::isAudioRate (int src, int depth) const noexcept
{
    if (src < 0 || depth > 3) return false;
    switch (Src (src))
    {
        case Src::Osc1: case Src::Osc2: case Src::Noise: case Src::Mix: return true;
        case Src::AttOut: return isAudioRate (route[(size_t) Dst::AttIn], depth + 1);
        case Src::Mult1: case Src::Mult2: return isAudioRate (route[(size_t) Dst::MultIn], depth + 1);
        default: return false;
    }
}

float SynthEngine::sourceValue (int src, const Frame& f, const float* audio) const noexcept
{
    switch (src)
    {
        case int (Src::Osc1):   return audio[aOsc1];
        case int (Src::Osc2):   return audio[aOsc2];
        case int (Src::Noise):  return audio[aNoise];
        case int (Src::Mix):    return audio[aMix];
        case int (Src::Lfo):    return f.lfo;
        case int (Src::Env):    return f.env;
        case int (Src::Kb):     return f.kb;
        case int (Src::Vel):    return f.vel;
        case int (Src::Gate):   return f.gate;
        case int (Src::AttOut): return attValue;
        case int (Src::Mult1):
        case int (Src::Mult2):  return multValue;
        default:                return 0.0f;
    }
}

void SynthEngine::computeControls (const Frame& f, const float* audio, float invFsOs, float fsOs, Controls& c,
                                   unsigned mask) noexcept
{
    auto in = [&] (Dst d) { return sourceValue (route[(size_t) d], f, audio); };

    // Utilities zuerst (Rueckkopplungen sehen den vorigen Wert)
    attValue = in (Dst::AttIn) * f.atten;
    multValue = in (Dst::MultIn);

    if (mask & gPitch1)
    {
        const float p1 = f.pitch + 12.0f * float (params.osc1Octave) + params.osc1Fine * 0.01f
                       + 12.0f * f.pitchDepth * in (Dst::Osc1Pitch);
        c.inc1 = midiToHz (std::clamp (p1, -24.0f, 150.0f)) * invFsOs;
    }
    if (mask & gPitch2)
    {
        const float p2 = f.pitch + 12.0f * float (params.osc2Octave) + params.osc2Semi + params.osc2Fine * 0.01f
                       + 12.0f * f.pitchDepth * in (Dst::Osc2Pitch);
        c.inc2 = midiToHz (std::clamp (p2, -24.0f, 150.0f)) * invFsOs;
    }
    if (mask & gPw)
    {
        c.pw1 = f.pw1 + 0.45f * in (Dst::Osc1Pw);
        c.pw2 = f.pw2 + 0.45f * in (Dst::Osc2Pw);
    }
    if (mask & gFilter)
    {
        const float cutoffOct = f.cutoffOct + 7.0f * f.envAmt * in (Dst::VcfMod1) + 4.0f * f.lfoAmt * in (Dst::VcfMod2);
        c.ladder = LadderFilter::makeCoeffs (prewarp (std::exp2 (std::clamp (cutoffOct, 3.0f, 15.0f)), fsOs),
                                             std::clamp (f.res + 0.5f * in (Dst::VcfRes), 0.0f, 1.0f) * 4.2f);
    }
    if (mask & gVca)
        c.vca = std::clamp ((1.0f - f.vcaAmt) + f.vcaAmt * in (Dst::VcaCv), 0.0f, 1.5f);
}

// ============================================================================ Rendering
void SynthEngine::render (float* outL, float* outR, int numSamples) noexcept
{
    if (pendingOsIndex != osIndex)
    {
        osIndex = pendingOsIndex;
        ladder.reset();
        highpass.reset();
        if (auto* o = activeOversampler()) o->reset();
    }
    resolveRouting();

    for (int pos = 0; pos < numSamples; pos += maxSubBlock)
        renderSubBlock (outL + pos, outR != nullptr ? outR + pos : nullptr, std::min (maxSubBlock, numSamples - pos));
}

void SynthEngine::renderSubBlock (float* outL, float* outR, int n) noexcept
{
    const int factor = 1 << osIndex;
    const float fs = float (sampleRate);
    const float fsOs = fs * float (factor);
    const float invFsOs = 1.0f / fsOs;
    const bool gateOpen = numHeld > 0;

    // ---------- Stufe A: Basisrate (Tonhoehe, ADSR, LFO, langsame Modulation) ----------
    for (int i = 0; i < n; ++i)
    {
        auto& f = frames[(size_t) i];
        currentPitch += glideCoef * (targetPitch - currentPitch);

        f.env = env.process();
        f.kb = (currentPitch - 60.0f) * (1.0f / 48.0f);
        f.vel = velocity;
        f.gate = gateOpen ? 1.0f : 0.0f;

        // LFO-Rate-Eingang: +-4 Oktaven; Quelle mit Stand des vorigen Samples
        f.lfo = lastLfo;
        const float rateMod = sourceValue (route[(size_t) Dst::LfoRate], f, lastAudio.data());
        f.lfo = lastLfo = lfo.process (params.lfoRate * std::exp2 (4.0f * std::clamp (rateMod, -1.0f, 1.0f)));

        f.pitch = currentPitch + pitchBend;
        f.cutoffOct = cutoffLog2.next() + keytrackSm.next() * (currentPitch - 60.0f) * (1.0f / 12.0f);
        f.res = resSm.next();
        f.vcaAmt = vcaAmtSm.next();
        f.pw1 = pw1Sm.next();
        f.pw2 = pw2Sm.next();
        f.m1 = mix1Sm.next();
        f.m2 = mix2Sm.next();
        f.mn = mixNSm.next();
        f.envAmt = envAmtSm.next();
        f.lfoAmt = lfoAmtSm.next();
        f.pitchDepth = pitchDepthSm.next();
        f.atten = attenSm.next();
        const float gHp = prewarp (std::exp2 (hpLog2.next()), fsOs);
        f.GHp = gHp / (1.0f + gHp);

        // Basisrate: alle Steuerwerte; bei Audio-Rate-Patches werden spaeter nur die betroffenen Gruppen neu gerechnet
        computeControls (f, lastAudio.data(), invFsOs, fsOs, controls[(size_t) i], gAll);
        driveSm.next();
    }
    driveStage.setAmount (driveSm.current()); // Drive pro Sub-Block (<= 1.3 ms) nachgefuehrt

    // ---------- Stufe B: VCOs + Filter + VCA auf der Oversampling-Rate ----------
    // Die VCOs laufen mit im Oversampling: Aliasing oberhalb der Basis-Nyquist-Frequenz
    // wird vom Downsampling-Filter entfernt. Bei Audio-Rate-Patches wird die Matrix pro
    // OS-Sample ausgewertet (echte FM/AM), sonst einmal pro Basis-Sample.
    const int vcfInSrc = route[(size_t) Dst::VcfIn];
    auto voiceSample = [&] (size_t i) noexcept
    {
        const auto& f = frames[i];
        Controls c = controls[i];
        if (audioRateMod)
            computeControls (f, lastAudio.data(), invFsOs, fsOs, c, audioMask);

        osc1.setIncrement (c.inc1);
        osc2.setIncrement (c.inc2);
        osc1.setPulseWidth (c.pw1);
        osc2.setPulseWidth (c.pw2);
        float sync2;
        const float o2 = osc2.process (sync2);
        const float o1 = osc1.processSynced (params.sync ? sync2 : -1.0f);
        const float nz = noise.next();
        const float mix = o1 * f.m1 + o2 * f.m2 + nz * f.mn;
        lastAudio = { o1, o2, nz, mix };

        const float filterIn = vcfInSrc == int (Src::Mix) ? mix : sourceValue (vcfInSrc, f, lastAudio.data());
        float y = ladder.process (filterIn, c.ladder);
        y = highpass.processG (y, f.GHp);
        return driveStage.process (y * c.vca); // Drive nach dem VCA, im Oversampling
    };

    float* data = outBuf.data();
    juce::dsp::AudioBlock<float> baseBlock (&data, 1, (size_t) n);

    if (auto* osProc = activeOversampler())
    {
        // processSamplesUp liefert den internen OS-Puffer; dessen Inhalt wird komplett ueberschrieben.
        std::fill (outBuf.begin(), outBuf.begin() + n, 0.0f);
        auto up = osProc->processSamplesUp (baseBlock);
        float* u = up.getChannelPointer (0);
        for (int j = 0; j < n * factor; ++j)
            u[j] = voiceSample ((size_t) (j / factor));
        osProc->processSamplesDown (baseBlock);
    }
    else
    {
        for (int i = 0; i < n; ++i)
            outBuf[(size_t) i] = voiceSample ((size_t) i);
    }

    // ---------- Stufe C: DC-Blocker, Federhall (stereo), Lautstaerke ----------
    for (int i = 0; i < n; ++i)
    {
        const float dry = dcBlocker.process (outBuf[(size_t) i]);
        float wetL, wetR;
        reverb.process (dry, wetL, wetR);
        const float mix = revMixSm.next();
        const float vol = volumeSm.next();
        const float dryGain = 1.0f - 0.5f * mix;
        outL[i] = killDenormal ((dry * dryGain + wetL * mix) * vol);
        if (outR != nullptr)
            outR[i] = killDenormal ((dry * dryGain + wetR * mix) * vol);
    }
}
} // namespace sg
