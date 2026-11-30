// Kontroll-Plugin fuer die CI: minimales JUCE-Instrument ohne Siggis-Grandfather-Code.
// Dient nur dazu, Umgebungsprobleme (JUCE/pluginval/Windows-Runner) von Plugin-Fehlern zu trennen.
#include <juce_audio_processors/juce_audio_processors.h>

class ControlProcessor final : public juce::AudioProcessor
{
public:
    ControlProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "Control", { std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "gain", 1 }, "Gain", 0.0f, 1.0f, 0.5f) })
    {}
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override { b.clear(); m.clear(); }
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return new juce::GenericAudioProcessorEditor (*this); }
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SgControl"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& d) override { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
    void setStateInformation (const void* data, int size) override
    {
        if (auto x = getXmlFromBinary (data, size)) apvts.replaceState (juce::ValueTree::fromXml (*x));
    }
    juce::AudioProcessorValueTreeState apvts;
};

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ControlProcessor(); }
