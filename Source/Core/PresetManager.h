#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

namespace acna
{
/** Factory preset bank with a small, curated set of Phase 0 patches. */
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& apvts);

    int getNumPresets() const noexcept;
    juce::String getPresetName (int index) const;
    int getCurrentIndex() const noexcept { return currentIndex; }
    void markCustom() noexcept { currentIndex = -1; }

    /** Message-thread only. Resets every parameter to its default, then applies
        the preset's overrides. */
    void applyPreset (int index);

    /** Blends compatible timbre/envelope/modulation parameters towards a donor
        preset while leaving routing, voice mode and output safety untouched. */
    void crossbreed (int donorIndex, float blend);

private:
    struct Entry
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    static const std::vector<Entry>& getEntries();

    juce::AudioProcessorValueTreeState& apvts;
    int currentIndex = 0;
};
} // namespace acna
