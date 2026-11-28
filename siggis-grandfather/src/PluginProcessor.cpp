#include "PluginProcessor.h"
#include "PluginEditor.h"

SiggisGrandfatherProcessor::SiggisGrandfatherProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void SiggisGrandfatherProcessor::prepareToPlay (double, int) {}

bool SiggisGrandfatherProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void SiggisGrandfatherProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();
    buffer.clear(); // Phase 1: Stille. DSP-Kern folgt in Phase 2.
}

juce::AudioProcessorEditor* SiggisGrandfatherProcessor::createEditor()
{
    return new SiggisGrandfatherEditor (*this);
}

void SiggisGrandfatherProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("SiggisGrandfather");
    state.setProperty ("version", JucePlugin_VersionString, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SiggisGrandfatherProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (getXmlFromBinary (data, sizeInBytes));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SiggisGrandfatherProcessor();
}
