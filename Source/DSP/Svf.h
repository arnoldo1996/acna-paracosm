#pragma once

#include <cmath>

namespace acna
{
/** Topology-preserving-transform state variable filter (Zavalishin). */
class Svf
{
public:
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
        reset();
        updateCoefficients();
    }

    void reset() noexcept
    {
        ic1eq = ic2eq = 0.0f;
    }

    void setCutoff (float hz) noexcept
    {
        cutoff = hz;
        updateCoefficients();
    }

    void setResonance (float q) noexcept
    {
        resonance = q;
        updateCoefficients();
    }

    void set (float hz, float q) noexcept
    {
        cutoff = hz;
        resonance = q;
        updateCoefficients();
    }

    float processLowPass (float x) noexcept
    {
        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return v2;
    }

    float processBandPass (float x) noexcept
    {
        const float v3 = x - ic2eq;
        const float v1 = a1 * ic1eq + a2 * v3;
        const float v2 = ic2eq + a2 * ic1eq + a3 * v3;
        ic1eq = 2.0f * v1 - ic1eq;
        ic2eq = 2.0f * v2 - ic2eq;
        return v1;
    }

    void sanitise() noexcept
    {
        if (! std::isfinite (ic1eq) || ! std::isfinite (ic2eq))
            ic1eq = ic2eq = 0.0f;
    }

private:
    void updateCoefficients() noexcept
    {
        const float sr = (float) sampleRate;
        const float fc = cutoff < 20.0f ? 20.0f : (cutoff > sr * 0.45f ? sr * 0.45f : cutoff);
        const float q = resonance < 0.1f ? 0.1f : (resonance > 20.0f ? 20.0f : resonance);
        const float g = std::tan (3.14159265358979f * fc / sr);
        const float k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    double sampleRate = 48000.0;
    float cutoff = 20000.0f;
    float resonance = 0.707f;
    float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    float ic1eq = 0.0f, ic2eq = 0.0f;
};
} // namespace acna
