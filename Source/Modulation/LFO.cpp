#include "LFO.h"

#include <cmath>

namespace acna
{
namespace
{
constexpr float kTwoPi = 6.28318530717958647692f;

float nextRandom (unsigned int& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float) (state & 0x00ffffffu) / 8388607.5f - 1.0f;
}
} // namespace

void Lfo::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    reset();
}

void Lfo::reset() noexcept
{
    phase = 0.0f;
    value = 0.0f;
    rngState = 0x9e3779b9u;
    seeded = false;
}

float Lfo::evaluate (float p) noexcept
{
    switch (shape)
    {
        case Triangle:
            return 1.0f - 4.0f * std::abs (p - 0.5f);

        case Saw:
            return 2.0f * p - 1.0f;

        case Square:
            return p < 0.5f ? 1.0f : -1.0f;

        case SampleAndHold:
            return heldRandom;

        case Sine:
        default:
            return std::sin (kTwoPi * p);
    }
}

float Lfo::peek() const noexcept
{
    return value * depth;
}

float Lfo::render (int numSamples) noexcept
{
    const float increment = rateHz * (float) numSamples / (float) sampleRate;
    const float previousPhase = phase;
    phase += increment;

    if (phase >= 1.0f)
    {
        phase -= std::floor (phase);
        if (! seeded)
        {
            heldRandom = nextRandom (rngState);
            seeded = true;
        }
        else
        {
            heldRandom = nextRandom (rngState);
        }
    }
    else if (! seeded)
    {
        heldRandom = nextRandom (rngState);
        seeded = true;
    }

    value = evaluate (phase);
    (void) previousPhase;
    return value * depth;
}
} // namespace acna
