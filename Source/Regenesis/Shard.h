#pragma once

#include "Regenesis/Harvest.h"

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
struct ShardSettings
{
    float mix = 0.0f;
    float position = 0.0f;
    float sizeMs = 80.0f;
    float density = 20.0f;
    float scatter = 0.15f;
    float pitchSemitones = 0.0f;
    bool reverse = false;
};

/** SHARD: bounded granular playback of HARVEST material. */
class Shard
{
public:
    void prepare (double sampleRate);
    void reset();

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                  const Harvest& harvest, const ShardSettings& settings);

private:
    struct Grain
    {
        bool active = false;
        double position = 0.0;
        double increment = 1.0;
        int age = 0;
        int length = 1;
        float pan = 0.0f;
        float gain = 1.0f;
    };

    static constexpr int kMaxGrains = 64;

    void spawnGrain (const Harvest& harvest, const ShardSettings& settings, float grainLengthSamples);

    double sampleRate = 48000.0;
    double spawnAccumulator = 0.0;
    std::array<Grain, kMaxGrains> grains;
    unsigned int rngState = 0x2545f491u;
};
} // namespace acna
