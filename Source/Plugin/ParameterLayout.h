#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace acna
{
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

inline float getFloat (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    if (auto* p = apvts.getRawParameterValue (id))
        return p->load();
    return 0.0f;
}

inline int getChoice (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return (int) getFloat (apvts, id);
}

inline bool getBool (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return getFloat (apvts, id) > 0.5f;
}

inline int getInt (juce::AudioProcessorValueTreeState& apvts, const char* id)
{
    return juce::roundToInt (getFloat (apvts, id));
}
} // namespace acna
