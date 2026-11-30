#include "PluginEditor.h"

namespace
{
using theme::area::bands;
using theme::area::carrier;
using theme::area::lfo;
using theme::area::modulator;
using theme::area::output;

constexpr float big = 54.0f, medium = 46.0f, small = 30.0f;
const juce::StringArray offOn { "OFF", "ON" };

juce::Point<int> at (juce::Rectangle<int> a, int dx, int dy) { return { a.getX() + dx, a.getY() + dy }; }
juce::Rectangle<int> rel (juce::Rectangle<int> a, int dx, int dy, int w, int h) { return { a.getX() + dx, a.getY() + dy, w, h }; }
} // namespace

// ============================================================================ PanelContent
PanelContent::PanelContent (VougeoderProcessor& p) : presetBar (p), processor (p)
{
    using S = Knob::Style;
    setSize (theme::baseWidth, theme::baseHeight);
    background.setBounds (getLocalBounds());
    addAndMakeVisible (background);

    // ---------------- Modulator (Eingang, z. B. Gesang ueber den Sidechain)
    knob (pid::mod_gain, "INPUT", S::Bakelite, big, at (modulator, 70, 86)).setBipolar (true);
    knob (pid::gate, "GATE", S::Bakelite, big, at (modulator, 180, 86));
    knob (pid::sibilance, "SIBILANCE", S::Bakelite, medium, at (modulator, 70, 192));
    knob (pid::mod_direct, "DIRECT", S::Bakelite, medium, at (modulator, 180, 192));
    // Quelle: AUTO = interne Sprechstimme/Drone, bis echtes Signal kommt
    lever (pid::mod_source, "SOURCE", { "AUTO", "SIDECHAIN", "INTERNAL" }, rel (modulator, 12, 256, 118, 80));
    background.addEngraving (rel (modulator, 140, 270, 62, 12), "SIGNAL");
    modLed.setBounds (rel (modulator, 206, 266, 20, 20));
    addAndMakeVisible (modLed);
    background.addEngraving (rel (modulator, 140, 302, 62, 12), "VOICE");
    voiceLed.setBounds (rel (modulator, 206, 298, 20, 20));
    addAndMakeVisible (voiceLed);

    // ---------------- Modulation (LFO, Sweep)
    lever (pid::lfo_wave, "WAVE", { "TRI", "SQUARE", "SAW", "RAMP", "S&H" }, rel (lfo, 12, 24, 96, 120));
    knob (pid::lfo_rate, "RATE", S::Bakelite, big, at (lfo, 180, 78));
    lfoLed.setBounds (rel (lfo, 222, 24, 20, 20));
    addAndMakeVisible (lfoLed);
    lever (pid::lfo_sync, "HOST SYNC", offOn, rel (lfo, 14, 150, 80, 64));
    knob (pid::lfo_div, "DIVISION", S::Knurled, small, at (lfo, 180, 172)).setShowValueAlways (true);
    knob (pid::lfo_shift, "> SHIFT", S::Knurled, small, at (lfo, 45, 262));
    knob (pid::sweep, "SWEEP", S::Knurled, small, at (lfo, 125, 262));
    knob (pid::sweep_width, "WIDTH", S::Knurled, small, at (lfo, 205, 262));

    // ---------------- Spektrum: Modus, Baender, Resonanz, Shift, Huellkurvenfolger, 10 Bandregler
    lever (pid::mode, "MODE", { "VOCODER", "FILTERBANK" }, rel (bands, 12, 24, 110, 64));
    lever (pid::bands, "BANDS", { "10", "16", "20" }, rel (bands, 128, 24, 70, 80));
    lever (pid::hold, "HOLD", offOn, rel (bands, 204, 24, 64, 64));
    knob (pid::resonance, "RESONANCE", S::Bakelite, big, at (bands, 330, 74));
    knob (pid::shift, "SHIFT", S::Bakelite, big, at (bands, 440, 74)).setBipolar (true);
    knob (pid::env_attack, "ATTACK", S::Knurled, small, at (bands, 548, 74));
    knob (pid::env_release, "RELEASE", S::Knurled, small, at (bands, 618, 74));
    knob (pid::spread, "SPREAD", S::Knurled, small, at (bands, 700, 74));
    for (int i = 0; i < pid::numBandControls; ++i)
    {
        auto f = std::make_unique<Fader> (p, pid::band (i), juce::String (i + 1));
        const int cx = bands.getX() + theme::bandsLayout::centreX (i);
        f->setBounds (cx - 32, bands.getY() + theme::bandsLayout::faderTop, 64, theme::bandsLayout::faderHeight);
        faders[(size_t) i] = f.get();
        addAndMakeVisible (*f);
        controls.push_back (std::move (f));
    }

    // ---------------- Traeger
    lever (pid::car_source, "SOURCE", { "INT", "EXT" }, rel (carrier, 12, 24, 76, 64));
    lever (pid::car_wave, "WAVE", { "SAW", "PULSE", "SAW+PULSE" }, rel (carrier, 94, 24, 120, 80));
    lever (pid::car_mono, "MONO", offOn, rel (carrier, 236, 24, 70, 64));
    knob (pid::car_pw, "PW", S::Knurled, small, at (carrier, 50, 150));
    knob (pid::car_detune, "DETUNE", S::Knurled, small, at (carrier, 125, 150));
    knob (pid::car_bmix, "OSC B", S::Knurled, small, at (carrier, 200, 150));
    knob (pid::car_noise, "NOISE", S::Knurled, small, at (carrier, 275, 150));
    knob (pid::car_oct, "OCTAVE", S::Knurled, small, at (carrier, 50, 244)).setShowValueAlways (true);
    knob (pid::car_glide, "GLIDE", S::Knurled, small, at (carrier, 125, 244));
    lever (pid::drone, "DRONE", offOn, rel (carrier, 170, 222, 64, 64));
    knob (pid::drone_note, "NOTE", S::Knurled, small, at (carrier, 275, 244)).setShowValueAlways (true);
    background.addEngraving (rel (carrier, 10, 316, 120, 12), "ENVELOPE");
    knob (pid::car_attack, "ATTACK", S::Knurled, small, at (carrier, 50, 364));
    knob (pid::car_decay, "DECAY", S::Knurled, small, at (carrier, 125, 364));
    knob (pid::car_sustain, "SUSTAIN", S::Knurled, small, at (carrier, 200, 364));
    knob (pid::car_release, "RELEASE", S::Knurled, small, at (carrier, 275, 364));
    background.addEngraving (rel (carrier, 104, 482, 80, 12), "PLAYING");
    carrierLed.setBounds (rel (carrier, 186, 478, 20, 20));
    addAndMakeVisible (carrierLed);

    // ---------------- Ausgang
    knob (pid::car_direct, "CARRIER", S::Bakelite, medium, at (output, 46, 84));
    knob (pid::drive, "DRIVE", S::Bakelite, medium, at (output, 126, 84));
    knob (pid::volume, "VOLUME", S::Bakelite, big, at (output, 236, 92));

    // ---------------- Kopfleiste
    presetBar.setBounds (820, 19, 600, 28);
    addAndMakeVisible (presetBar);

    // ---------------- Patchbay (zuletzt: Kabelebene liegt ueber allem)
    patchbay = std::make_unique<Patchbay> (p, *this);
}

Knob& PanelContent::knob (const juce::String& id, const juce::String& label, Knob::Style s, float d, juce::Point<int> centre)
{
    auto k = std::make_unique<Knob> (processor, id, label, s, d);
    k->setBounds (Knob::boundsFor (centre, d));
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
    // Bandanzeige: bei 16/20 Baendern auf die 10 Regler abgebildet (Maximum der Gruppe)
    const int n = juce::jlimit (1, sw::FilterBank::maxBands, processor.uiBandCount.load());
    std::array<float, pid::numBandControls> meters {};
    for (int i = 0; i < n; ++i)
    {
        const int k = n > 1 ? juce::roundToInt (float (i) * float (pid::numBandControls - 1) / float (n - 1)) : 0;
        meters[(size_t) k] = std::max (meters[(size_t) k], processor.uiBandEnv[(size_t) i].load());
    }
    for (int k = 0; k < pid::numBandControls; ++k)
        faders[(size_t) k]->setMeter (std::sqrt (juce::jlimit (0.0f, 1.0f, meters[(size_t) k] * 2.0f))); // ~dB-artig

    modLed.setLevel (std::sqrt (juce::jlimit (0.0f, 1.0f, processor.uiModLevel.load() * 3.0f)));
    lfoLed.setLevel (0.5f + 0.5f * processor.uiLfo.load());
    carrierLed.setLevel (processor.uiCarrierActive.load() ? 1.0f : 0.0f);
    voiceLed.setLevel (processor.uiInternalVoice.load() ? 1.0f : 0.0f);

    patchbay->refreshIfChanged();

    if (const auto name = processor.getPresetName(); name != shownPresetName)
    {
        shownPresetName = name;
        presetBar.repaint();
    }

    const int learn = processor.getMidiLearnTarget();
    if (learn != lastLearnTarget)
    {
        lastLearnTarget = learn;
        for (auto& c : controls) c->repaint();
    }
}

// ============================================================================ Editor
VougeoderEditor::VougeoderEditor (VougeoderProcessor& p)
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

VougeoderEditor::~VougeoderEditor() { stopTimer(); }

void VougeoderEditor::paint (juce::Graphics& g) { g.fillAll (theme::panelDark); }

void VougeoderEditor::resized()
{
    const float s = (float) getWidth() / (float) theme::baseWidth;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, theme::baseWidth, theme::baseHeight);
    processor.setUiScale (s);
}

void VougeoderEditor::timerCallback() { content.updateIndicators(); }

juce::Image VougeoderEditor::renderSnapshot (float scale)
{
    content.updateIndicators();
    return content.createComponentSnapshot (content.getLocalBounds(), true, scale);
}

// ============================================================================ Plugin-Einstieg
juce::AudioProcessorEditor* VougeoderProcessor::createEditor()
{
    return new VougeoderEditor (*this);
}

#ifndef SW_FX_VARIANT
 #define SW_FX_VARIANT 0
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VougeoderProcessor (SW_FX_VARIANT != 0);
}
