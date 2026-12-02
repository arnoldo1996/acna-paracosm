#pragma once

#include <cmath>

namespace acna
{
/** Cheap one-pole parameter smoother. */
struct SmoothedValue
{
    float current = 0.0f;
    float target = 0.0f;
    float coeff = 1.0f;

    void setTimeConstant (float seconds, double sampleRate) noexcept
    {
        if (seconds <= 0.0f || sampleRate <= 0.0)
            coeff = 1.0f;
        else
            coeff = 1.0f - std::exp (-1.0f / (seconds * (float) sampleRate));

        // Match ACNA DSP LAB: never let the coefficient reach zero, which would
        // freeze the smoother, and never exceed 1 (instant response).
        coeff = coeff < 1.0e-6f ? 1.0e-6f : (coeff > 1.0f ? 1.0f : coeff);
    }

    void setTarget (float v) noexcept { target = v; }
    void snap (float v) noexcept { current = target = v; }
    float next() noexcept
    {
        current += (target - current) * coeff;
        if (std::abs (target - current) < 1.0e-7f)
            current = target;
        return current;
    }
};

inline float clampf (float v, float lo, float hi) noexcept
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/** Sine wave folder with a controllable drive. Bounded to roughly [-1, 1]. */
inline float wavefold (float x, float amount) noexcept
{
    const float drive = 1.0f + 7.0f * clampf (amount, 0.0f, 1.0f);
    const float y = std::sin (clampf (x * drive, -12.0f, 12.0f) * 1.5707963f);
    return clampf (y, -1.0f, 1.0f);
}

/** Integer hash -> deterministic pseudo-random float in [-1, 1]. */
inline float hashToBipolar (unsigned int x) noexcept
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return (float) (x & 0x00ffffffu) / 8388607.5f - 1.0f;
}
} // namespace acna
