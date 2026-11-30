#include "RandomMod.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void RandomMod::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    reset();
}

void RandomMod::reset (unsigned int newSeed) noexcept
{
    seed = newSeed == 0 ? 0x51ed270bu : newSeed;
    state = seed;
    phase = 0.0f;
    target = nextRandom();
    smoothed = target;
    smoothCoeff = 0.2f;
}

void RandomMod::setSmoothing (float amount) noexcept
{
    smoothing = std::clamp (amount, 0.0f, 1.0f);
    smoothCoeff = 0.005f + 0.495f * smoothing;
}

float RandomMod::nextRandom() noexcept
{
    unsigned int x = state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    state = x;
    return (float) (x & 0x00ffffffu) / 8388607.5f - 1.0f;
}

float RandomMod::render (int numSamples) noexcept
{
    phase += rateHz * (float) numSamples / (float) sampleRate;
    if (phase >= 1.0f)
    {
        phase -= std::floor (phase);
        target = nextRandom();
    }

    smoothed += (target - smoothed) * smoothCoeff;
    return smoothed * depth;
}
} // namespace acna
