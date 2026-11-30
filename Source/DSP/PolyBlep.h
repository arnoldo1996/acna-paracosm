#pragma once

#include <cmath>

namespace acna
{
/** PolyBLEP helpers shared by the oscillator-based engines. */
inline float polyBlep (float t, float dt) noexcept
{
    if (dt <= 0.0f)
        return 0.0f;

    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float sawWave (float phase, float inc) noexcept
{
    return 2.0f * phase - 1.0f - polyBlep (phase, inc);
}

inline float squareWave (float phase, float inc) noexcept
{
    float value = phase < 0.5f ? 1.0f : -1.0f;
    value += polyBlep (phase, inc);
    value -= polyBlep (std::fmod (phase + 0.5f, 1.0f), inc);
    return value;
}

inline float triangleWave (float phase) noexcept
{
    return 1.0f - 4.0f * std::abs (phase - 0.5f);
}

inline float midiNoteToHz (float note) noexcept
{
    return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
}
} // namespace acna
