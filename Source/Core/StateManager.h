#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace acna
{
/** Versioned patch-state helpers around APVTS + PARACOSM metadata. */
class StateManager
{
public:
    static constexpr const char* kStateType = "PARACOSM_STATE";
    static constexpr const char* kFormatVersion = "1.0";

    static juce::ValueTree createPatchState (juce::AudioProcessorValueTreeState& apvts,
                                             const juce::String& patchName);

    static bool applyPatchState (const juce::ValueTree& state,
                                 juce::AudioProcessorValueTreeState& apvts);

    /** Stable short code derived from the parameter tree only. */
    static juce::String computeDnaCode (const juce::ValueTree& parameterState);

    static juce::String generateDnaName (const juce::ValueTree& parameterState);
};
} // namespace acna
