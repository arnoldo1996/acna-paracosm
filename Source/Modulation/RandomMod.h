#pragma once

namespace acna
{
/** Smooth sample-and-hold random modulation. */
class RandomMod
{
public:
    void prepare (double sampleRate);
    void reset (unsigned int newSeed = 0x51ed270bu) noexcept;

    void setRate (float hz) noexcept { rateHz = hz; }
    void setDepth (float amount) noexcept { depth = amount; }
    void setSmoothing (float amount) noexcept;

    float render (int numSamples) noexcept;
    float peek() const noexcept { return smoothed * depth; }
    unsigned int getSeed() const noexcept { return seed; }

private:
    float nextRandom() noexcept;

    double sampleRate = 48000.0;
    float rateHz = 6.0f;
    float depth = 0.0f;
    float smoothing = 0.2f;
    float smoothCoeff = 0.2f;
    float target = 0.0f;
    float smoothed = 0.0f;
    float phase = 0.0f;
    unsigned int state = 0x51ed270bu;
    unsigned int seed = 0x51ed270bu;
};
} // namespace acna
