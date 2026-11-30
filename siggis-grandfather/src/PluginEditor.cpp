#include "PluginEditor.h"

namespace
{
using theme::area::env;
using theme::area::filter;
using theme::area::lfo;
using theme::area::mixer;
using theme::area::output;
using theme::area::seq;
using theme::area::util;
using theme::area::vco1;
using theme::area::vco2;

constexpr float big = 54.0f, huge = 80.0f, medium = 48.0f, small = 30.0f, tiny = 22.0f;
const juce::StringArray waveLabels { "TRI", "SAW", "RAMP", "PULSE" };
const juce::StringArray octLabels { "32'", "16'", "8'", "4'", "2'" };
const juce::StringArray offOn { "OFF", "ON" };

juce::Point<int> at (juce::Rectangle<int> a, int dx, int dy) { return { a.getX() + dx, a.getY() + dy }; }
juce::Rectangle<int> rel (juce::Rectangle<int> a, int dx, int dy, int w, int h) { return { a.getX() + dx, a.getY() + dy, w, h }; }
} // namespace

// ============================================================================ PanelContent
PanelContent::PanelContent (SiggisGrandfatherProcessor& p) : presetBar (p), processor (p)
{
    using S = Knob::Style;
    setSize (theme::baseWidth, theme::baseHeight);
    background.setBounds (getLocalBounds());
    addAndMakeVisible (background);

    // ---------------- VCO 1
    lever (pid::osc1_wave, "WAVE", waveLabels, rel (vco1, 14, 24, 96, 100));
    lever (pid::osc1_oct, "OCTAVE", octLabels, rel (vco1, 114, 24, 90, 112));
    knob (pid::osc1_fine, "FINE", S::Knurled, small, at (vco1, 52, 182)).setBipolar (true);
    knob (pid::osc1_pw, "PW", S::Knurled, small, at (vco1, 158, 182));
    knob (pid::glide, "GLIDE", S::Bakelite, big, at (vco1, 105, 292));

    // ---------------- VCO 2
    lever (pid::osc2_wave, "WAVE", waveLabels, rel (vco2, 12, 24, 92, 100));
    lever (pid::osc2_oct, "OCTAVE", octLabels, rel (vco2, 98, 24, 84, 112));
    lever (pid::osc_sync, "SYNC", offOn, rel (vco2, 178, 24, 60, 64));
    knob (pid::osc2_semi, "SEMI", S::Knurled, small, at (vco2, 44, 182)).setBipolar (true);
    knob (pid::osc2_fine, "FINE", S::Knurled, small, at (vco2, 120, 182)).setBipolar (true);
    knob (pid::osc2_pw, "PW", S::Knurled, small, at (vco2, 196, 182));
    knob (pid::mod_pitch, "PITCH MOD", S::Bakelite, medium, at (vco2, 120, 292));

    // ---------------- Mixer
    knob (pid::mix_osc1, "OSC 1", S::Bakelite, medium, at (mixer, 65, 78));
    knob (pid::mix_osc2, "OSC 2", S::Bakelite, medium, at (mixer, 65, 184));
    knob (pid::mix_noise, "NOISE", S::Bakelite, medium, at (mixer, 65, 290));

    // ---------------- Filter
    knob (pid::vcf_cutoff, "CUTOFF", S::Bakelite, huge, at (filter, 140, 92));
    knob (pid::vcf_res, "RESONANCE", S::Bakelite, big, at (filter, 60, 204));
    knob (pid::vcf_env, "ENV AMT", S::Bakelite, big, at (filter, 220, 204)).setBipolar (true);
    knob (pid::vcf_keytrack, "KEYTRACK", S::Knurled, small, at (filter, 50, 304));
    knob (pid::vcf_lfo, "LFO AMT", S::Knurled, small, at (filter, 140, 304));
    knob (pid::hpf_cutoff, "HIGHPASS", S::Knurled, small, at (filter, 230, 304));

    // ---------------- VCA / Output
    background.addEngraving (rel (output, 12, 18, 80, 12), "VCA");
    background.addEngraving (rel (output, 150, 18, 86, 12), "SPRING");
    background.addEngraving (rel (output, 310, 18, 80, 12), "OUT");
    knob (pid::vca_env, "ENV > VCA", S::Knurled, small, at (output, 60, 92));
    knob (pid::drive, "DRIVE", S::Bakelite, big, at (output, 60, 230));
    knob (pid::rev_mix, "MIX", S::Bakelite, big, at (output, 193, 100));
    knob (pid::rev_decay, "DECAY", S::Knurled, small, at (output, 160, 230));
    knob (pid::rev_tone, "TONE", S::Knurled, small, at (output, 228, 230));
    knob (pid::volume, "VOLUME", S::Bakelite, big, at (output, 350, 100));
    lever (pid::oversampling, "OVERSAMPLE", { "1X", "2X", "4X" }, rel (output, 310, 196, 88, 80));

    // ---------------- Envelope
    knob (pid::env_attack, "ATTACK", S::Bakelite, big, at (env, 42, 86));
    knob (pid::env_decay, "DECAY", S::Bakelite, big, at (env, 110, 86));
    knob (pid::env_sustain, "SUSTAIN", S::Bakelite, big, at (env, 178, 86));
    knob (pid::env_release, "RELEASE", S::Bakelite, big, at (env, 246, 86));
    lever (pid::env_retrig, "RETRIG", offOn, rel (env, 20, 176, 70, 64));
    background.addEngraving (rel (env, 120, 196, 60, 12), "GATE");
    gateLed.setBounds (rel (env, 180, 192, 20, 20));
    addAndMakeVisible (gateLed);

    // ---------------- LFO
    lever (pid::lfo_wave, "WAVE", { "TRI", "SQUARE", "SAW", "RAMP", "S&H" }, rel (lfo, 12, 24, 96, 120));
    knob (pid::lfo_rate, "RATE", S::Bakelite, big, at (lfo, 168, 86));
    lfoLed.setBounds (rel (lfo, 236, 28, 20, 20));
    addAndMakeVisible (lfoLed);
    lever (pid::lfo_sync, "HOST SYNC", offOn, rel (lfo, 20, 176, 80, 64));
    knob (pid::lfo_div, "DIVISION", S::Knurled, small, at (lfo, 168, 214)).setShowValueAlways (true);

    // ---------------- Arp / Sequencer
    knob (pid::arp_mode, "MODE", S::Knurled, small, at (seq, 52, 62)).setShowValueAlways (true);
    knob (pid::arp_rate, "RATE", S::Knurled, small, at (seq, 132, 62)).setShowValueAlways (true);
    knob (pid::arp_oct, "OCTAVES", S::Knurled, small, at (seq, 212, 62)).setShowValueAlways (true);
    knob (pid::arp_gate, "GATE", S::Knurled, small, at (seq, 292, 62));
    knob (pid::seq_length, "LENGTH", S::Knurled, small, at (seq, 372, 62)).setShowValueAlways (true);
    knob (pid::seq_swing, "SWING", S::Knurled, small, at (seq, 452, 62));
    background.addEngraving (rel (seq, 8, 128, 60, 12), "PITCH");
    for (int i = 0; i < pid::numSteps; ++i)
    {
        const int cx = 33 + i * 30;
        knob (pid::seqStep (i), juce::String (i + 1), S::Knurled, tiny, at (seq, cx, 168), true).setBipolar (true);
        auto gate = std::make_unique<LedButton> (p, pid::seqGate (i), juce::String());
        gate->setBounds (rel (seq, cx - 11, 216, 22, 14));
        gateButtons[(size_t) i] = gate.get();
        addAndMakeVisible (*gate);
        controls.push_back (std::move (gate));
    }
    background.addEngraving (rel (seq, 8, 236, 60, 12), "GATE");

    // ---------------- Utilities
    knob (pid::util_atten, "ATTENUATE", S::Bakelite, medium, at (util, 134, 110)).setBipolar (true);

    // ---------------- Kopfleiste
    presetBar.setBounds (820, 19, 600, 28);
    addAndMakeVisible (presetBar);

    // ---------------- Patchbay (zuletzt: Kabelebene liegt ueber allem)
    patchbay = std::make_unique<Patchbay> (p, *this);
}

Knob& PanelContent::knob (const juce::String& id, const juce::String& label, Knob::Style s, float d,
                          juce::Point<int> centre, bool compact)
{
    auto k = std::make_unique<Knob> (processor, id, label, s, d);
    auto b = Knob::boundsFor (centre, d);
    if (compact)
        b = b.withSizeKeepingCentre (int (d) + 8, b.getHeight());
    k->setBounds (b);
    auto& ref = *k;
    addAndMakeVisible (ref);
    controls.push_back (std::move (k));
    return ref;
}

LeverSwitch& PanelContent::lever (const juce::String& id, const juce::String& label, juce::StringArray positions,
                                  juce::Rectangle<int> bounds)
{
    auto l = std::make_unique<LeverSwitch> (processor, id, label, std::move (positions));
    l->setBounds (bounds);
    auto& ref = *l;
    addAndMakeVisible (ref);
    controls.push_back (std::move (l));
    return ref;
}

void PanelContent::updateIndicators()
{
    gateLed.setLevel (processor.uiGate.load() ? 1.0f : processor.uiEnvValue.load() * 0.6f);
    lfoLed.setLevel (0.5f + 0.5f * processor.uiLfoValue.load());

    patchbay->refreshIfChanged();

    // Presetwechsel mit Blende wird verzoegert angewendet: Namen nachziehen
    if (const auto name = processor.getPresetName(); name != shownPresetName)
    {
        shownPresetName = name;
        presetBar.repaint();
    }

    const int step = processor.uiSeqStep.load();
    for (int i = 0; i < pid::numSteps; ++i)
        gateButtons[(size_t) i]->setHighlight (i == step);

    // Nach MIDI-Learn alle Bedienelemente einmal neu zeichnen (Kupfer-Markierung entfernen/setzen)
    const int learn = processor.getMidiLearnTarget();
    if (learn != lastLearnTarget)
    {
        lastLearnTarget = learn;
        for (auto& c : controls) c->repaint();
    }
}

// ============================================================================ Editor
SiggisGrandfatherEditor::SiggisGrandfatherEditor (SiggisGrandfatherProcessor& p)
    : AudioProcessorEditor (p), processor (p), content (p)
{
    addAndMakeVisible (content);

    const float w = (float) theme::baseWidth, h = (float) theme::baseHeight;
    setResizable (true, true);
    setResizeLimits ((int) w, (int) h, (int) (w * 2.0f), (int) (h * 2.0f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (w / h);

    content.presetBar.onScaleChosen = [this, w, h] (float s)
    {
        processor.setUiScale (s);
        setSize (juce::roundToInt (w * s), juce::roundToInt (h * s));
    };

    const float s = juce::jlimit (1.0f, 2.0f, processor.getUiScale());
    setSize (juce::roundToInt (w * s), juce::roundToInt (h * s));
    startTimerHz (30);
}

SiggisGrandfatherEditor::~SiggisGrandfatherEditor()
{
    stopTimer();
}

void SiggisGrandfatherEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::panelDark);
}

void SiggisGrandfatherEditor::resized()
{
    const float s = (float) getWidth() / (float) theme::baseWidth;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, theme::baseWidth, theme::baseHeight);
    processor.setUiScale (s);
}

void SiggisGrandfatherEditor::parentHierarchyChanged()
{
    // Diagnose-Schalter fuer CI ohne GPU: SG_SOFTWARE_RENDERER=1 erzwingt den Software-Renderer
    if (juce::SystemStats::getEnvironmentVariable ("SG_SOFTWARE_RENDERER", {}) != "1")
        return;
    if (auto* peer = getPeer())
    {
        const auto engines = peer->getAvailableRenderingEngines();
        std::fprintf (stderr, "[SiggisGrandfather] Renderer: %s (aktiv: %d) -> erzwinge 0\n",
                      engines.joinIntoString (", ").toRawUTF8(), peer->getCurrentRenderingEngine());
        if (! engines.isEmpty())
            peer->setCurrentRenderingEngine (0);
    }
}

void SiggisGrandfatherEditor::timerCallback()
{
    processor.syncLatency();
    content.updateIndicators();
}

juce::Image SiggisGrandfatherEditor::renderSnapshot (float scale)
{
    content.updateIndicators();
    return content.createComponentSnapshot (content.getLocalBounds(), true, scale);
}
