#pragma once

namespace acna
{
/** Multi-segment modulation source. Phase 0 ships a fixed 16-point contour. */
class Mseg
{
public:
    static constexpr int kNumPoints = 16;

    void prepare (double sampleRate);
    void reset() noexcept;

    void setRate (float hz) noexcept { rateHz = hz; }
    void setDepth (float amount) noexcept { depth = amount; }
    void setPoints (const float* points, int count) noexcept;

    /** Bipolar output in [-1, 1] scaled by depth. */
    float render (int numSamples) noexcept;
    float peek() const noexcept { return value * depth; }

private:
    float evaluate (float p) const noexcept;

    double sampleRate = 48000.0;
    float phase = 0.0f;
    float rateHz = 0.25f;
    float depth = 0.0f;
    float value = 0.0f;
    float points[kNumPoints] { 0.0f, 0.55f, 1.0f, 0.7f, 0.1f, -0.5f, -0.85f, -0.4f,
                               0.15f, 0.8f, 0.5f, -0.2f, -0.7f, -0.35f, 0.1f, 0.0f };
};
} // namespace acna
