#pragma once

#include "Regenesis/Harvest.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
struct DissectSettings
{
    float mix = 0.0f;
    float sliceMs = 120.0f;
    float stretch = 1.0f;
    int order = 0; // Forward, Reverse, PingPong, Random
};

/**
    DISSECT: temporal slicing, reordering and time-stretch playback of
    HARVEST material. Slice edges are faded to avoid clicks.
*/
class Dissect
{
public:
    void prepare (double sampleRate);
    void reset();

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                  const Harvest& harvest, const DissectSettings& settings);

private:
    void beginNextSlice (const Harvest& harvest, const DissectSettings& settings, bool initial);

    double sampleRate = 48000.0;
    int sliceLength = 0;
    int sliceDuration = 0;
    int sliceCount = 0;
    int currentSlice = -1;
    int age = 0;
    int lastCapturedLength = 0;
    float lastSliceMs = -1.0f;
    float lastStretch = -1.0f;
    double readPosition = 0.0;
    double readIncrement = 1.0;
    int fadeLength = 64;
    int pingDirection = 1;
    unsigned int rngState = 0x51ed270bu;
};
} // namespace acna
