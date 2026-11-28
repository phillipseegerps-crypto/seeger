#include "SynthEngine.h"

namespace sg
{
void SynthEngine::prepare (double sr, int maximumBlockSize)
{
    sampleRate = sr;
    using OS = juce::dsp::Oversampling<float>;
    os2x = std::make_unique<OS> (1, 1, OS::filterHalfBandPolyphaseIIR, true, false);
    os4x = std::make_unique<OS> (1, 2, OS::filterHalfBandPolyphaseIIR, true, false);
    os2x->initProcessing ((size_t) std::max (maximumBlockSize, maxSubBlock));
    os4x->initProcessing ((size_t) std::max (maximumBlockSize, maxSubBlock));

    env.prepare (sr);
    dcBlocker.prepare (sr);

    for (auto* s : { &resSm, &mix1Sm, &mix2Sm, &mixNSm, &vcaAmtSm, &volumeSm, &envAmtSm, &keytrackSm, &pw1Sm, &pw2Sm })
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
    dcBlocker.reset();
    if (os2x) os2x->reset();
    if (os4x) os4x->reset();

    cutoffLog2.reset (std::log2 (params.cutoff));
    hpLog2.reset (std::log2 (params.hpCutoff));
    resSm.reset (params.resonance);
    mix1Sm.reset (params.mixOsc1);
    mix2Sm.reset (params.mixOsc2);
    mixNSm.reset (params.mixNoise);
    vcaAmtSm.reset (params.vcaEnvAmount);
    volumeSm.reset (juce::Decibels::decibelsToGain (params.volumeDb));
    envAmtSm.reset (params.filterEnvAmount);
    keytrackSm.reset (params.keytrack);
    pw1Sm.reset (params.osc1Pw);
    pw2Sm.reset (params.osc2Pw);

    numHeld = 0;
    osIndex = pendingOsIndex = params.oversamplingIndex;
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
    keytrackSm.setTarget (p.keytrack);
    pw1Sm.setTarget (p.osc1Pw);
    pw2Sm.setTarget (p.osc2Pw);

    osc1.setWave (Oscillator::Wave (std::clamp (p.osc1Wave, 0, 3)));
    osc2.setWave (Oscillator::Wave (std::clamp (p.osc2Wave, 0, 3)));

    // Glide als Zeitkonstante: ~ 'glide' Sekunden bis ~95 % des Intervalls
    glideCoef = p.glide <= 0.0005f ? 1.0f
                                   : 1.0f - std::exp (-3.0f / (p.glide * float (sampleRate)));

    pendingOsIndex = std::clamp (p.oversamplingIndex, 0, 2);
    updateEnvelope();
}

void SynthEngine::updateEnvelope() noexcept
{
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

void SynthEngine::render (float* out, int numSamples) noexcept
{
    if (pendingOsIndex != osIndex)
    {
        osIndex = pendingOsIndex;
        ladder.reset();
        highpass.reset();
        if (auto* o = activeOversampler()) o->reset();
    }

    for (int pos = 0; pos < numSamples; pos += maxSubBlock)
        renderSubBlock (out + pos, std::min (maxSubBlock, numSamples - pos));
}

void SynthEngine::renderSubBlock (float* out, int n) noexcept
{
    const int factor = 1 << osIndex;
    const float fs = float (sampleRate);
    const float fsOs = fs * float (factor);

    const float invFsOs = 1.0f / fsOs;

    // ---------- Stufe A: Basisrate (Tonhoehe, ADSR, Modulation) ----------
    for (int i = 0; i < n; ++i)
    {
        currentPitch += glideCoef * (targetPitch - currentPitch);

        const float basePitch = currentPitch + pitchBend;
        const float p1 = basePitch + 12.0f * float (params.osc1Octave) + params.osc1Fine * 0.01f;
        const float p2 = basePitch + 12.0f * float (params.osc2Octave) + params.osc2Semi + params.osc2Fine * 0.01f;

        inc1Buf[(size_t) i] = midiToHz (p1) * invFsOs;
        inc2Buf[(size_t) i] = midiToHz (p2) * invFsOs;
        pw1Buf[(size_t) i]  = pw1Sm.next();
        pw2Buf[(size_t) i]  = pw2Sm.next();
        m1Buf[(size_t) i]   = mix1Sm.next();
        m2Buf[(size_t) i]   = mix2Sm.next();
        mnBuf[(size_t) i]   = mixNSm.next();

        const float e = env.process();
        const float cutoffOct = cutoffLog2.next()
                              + keytrackSm.next() * (currentPitch - 60.0f) * (1.0f / 12.0f)
                              + envAmtSm.next() * e * 7.0f;
        const float fc = std::exp2 (std::clamp (cutoffOct, 3.0f, 15.0f));

        const float vcaAmt = vcaAmtSm.next();
        gBuf[(size_t) i]   = prewarp (fc, fsOs);
        kBuf[(size_t) i]   = resSm.next() * 4.2f;
        gHpBuf[(size_t) i] = prewarp (std::exp2 (hpLog2.next()), fsOs);
        vcaBuf[(size_t) i] = (1.0f - vcaAmt) + vcaAmt * e;
    }

    // ---------- Stufe B: VCOs + Filter + VCA auf der Oversampling-Rate ----------
    // Die VCOs laufen mit im Oversampling: Aliasing oberhalb der Basis-Nyquist-Frequenz
    // wird vom Downsampling-Filter entfernt.
    auto voiceSample = [&] (size_t i) noexcept
    {
        osc1.setIncrement (inc1Buf[i]);
        osc2.setIncrement (inc2Buf[i]);
        osc1.setPulseWidth (pw1Buf[i]);
        osc2.setPulseWidth (pw2Buf[i]);
        float sync2;
        const float o2 = osc2.process (sync2);
        const float o1 = osc1.processSynced (params.sync ? sync2 : -1.0f);
        const float mix = o1 * m1Buf[i] + o2 * m2Buf[i] + noise.next() * mnBuf[i];
        float y = ladder.process (mix, gBuf[i], kBuf[i]);
        y = highpass.process (y, gHpBuf[i]);
        return y * vcaBuf[i];
    };

    float* data = mixBuf.data();
    juce::dsp::AudioBlock<float> baseBlock (&data, 1, (size_t) n);

    if (auto* osProc = activeOversampler())
    {
        // processSamplesUp liefert den internen OS-Puffer; dessen Inhalt wird komplett ueberschrieben.
        std::fill (mixBuf.begin(), mixBuf.begin() + n, 0.0f);
        auto up = osProc->processSamplesUp (baseBlock);
        float* u = up.getChannelPointer (0);
        for (int j = 0; j < n * factor; ++j)
            u[j] = voiceSample ((size_t) (j / factor));
        osProc->processSamplesDown (baseBlock);
    }
    else
    {
        for (int i = 0; i < n; ++i)
            mixBuf[(size_t) i] = voiceSample ((size_t) i);
    }

    // ---------- Stufe C: Ausgang ----------
    for (int i = 0; i < n; ++i)
        out[i] = killDenormal (dcBlocker.process (mixBuf[(size_t) i]) * volumeSm.next());
}
} // namespace sg
