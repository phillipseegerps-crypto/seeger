#include "PluginEditor.h"

juce::AudioProcessorEditor* StimmwerkProcessor::createEditor()
{
    return new StimmwerkEditor (*this);
}

#ifndef SW_FX_VARIANT
 #define SW_FX_VARIANT 0
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StimmwerkProcessor (SW_FX_VARIANT != 0);
}
