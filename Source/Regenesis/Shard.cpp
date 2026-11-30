#include "Shard.h"

#include <algorithm>
#include <cmath>

namespace acna
{
namespace
{
constexpr double kTwoPi = 6.28318530717958647692;

float nextRandomBipolar (unsigned int& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float) (state & 0x00ffffffu) / 8388607.5f - 1.0f;
}
} // namespace

void Shard::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    reset();
}

void Shard::reset()
{
    for (auto& g : grains)
        g = Grain {};
    spawnAccumulator = 0.0;
}

void Shard::spawnGrain (const Harvest& harvest, const ShardSettings& settings, float grainLengthSamples)
{
    const int captured = harvest.getCapturedLength();
    if (captured <= 2)
        return;

    for (auto& g : grains)
    {
        if (g.active)
            continue;

        const double base = (double) settings.position * (double) captured;
        const double scatterRange = (double) settings.scatter * (double) captured * 0.3;
        const double offset = (double) nextRandomBipolar (rngState) * scatterRange;

        double pos = std::fmod (base + offset, (double) captured);
        if (pos < 0.0)
            pos += (double) captured;

        g.active = true;
        g.position = pos;
        g.age = 0;
        g.length = juce::jmax (16, (int) grainLengthSamples);
        g.pan = nextRandomBipolar (rngState) * settings.scatter;
        g.gain = 0.65f + 0.35f * std::abs (nextRandomBipolar (rngState));

        const double ratio = std::pow (2.0, settings.pitchSemitones / 12.0);
        g.increment = ratio * (settings.reverse ? -1.0 : 1.0);
        return;
    }
}

void Shard::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                     const Harvest& harvest, const ShardSettings& settings)
{
    if (numSamples <= 0 || settings.mix <= 0.0001f || ! harvest.hasMaterial())
        return;

    const int captured = harvest.getCapturedLength();
    const float grainLength = juce::jlimit (16.0f, (float) captured,
                                            settings.sizeMs * 0.001f * (float) sampleRate);

    // Bounded grain spawning.
    spawnAccumulator += (double) settings.density * (double) numSamples / sampleRate;
    const int maxSpawns = 8;
    int spawned = 0;
    while (spawnAccumulator >= 1.0 && spawned < maxSpawns)
    {
        spawnGrain (harvest, settings, grainLength);
        spawnAccumulator -= 1.0;
        ++spawned;
    }
    if (spawnAccumulator > 8.0)
        spawnAccumulator = 8.0;

    auto* left = buffer.getWritePointer (0, startSample);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, startSample) : left;
    const float mix = settings.mix;

    for (int i = 0; i < numSamples; ++i)
    {
        float outL = 0.0f;
        float outR = 0.0f;

        for (auto& g : grains)
        {
            if (! g.active)
                continue;

            const float window = 0.5f - 0.5f * (float) std::cos (kTwoPi * (double) g.age / (double) g.length);
            const float sL = harvest.readSample (0, g.position);
            const float sR = harvest.readSample (1, g.position);
            const float w = window * g.gain;

            outL += sL * w * (0.5f + 0.5f * g.pan);
            outR += sR * w * (0.5f - 0.5f * g.pan);

            g.position += g.increment;
            ++g.age;

            if (g.age >= g.length)
                g.active = false;
        }

        left[i] += outL * mix;
        if (right != left)
            right[i] += outR * mix;
    }
}
} // namespace acna
