#pragma once

namespace acna
{
/** Global low-frequency oscillator, evaluated once per block. */
class Lfo
{
public:
    enum Shape { Sine = 0, Triangle, Saw, Square, SampleAndHold };

    void prepare (double sampleRate);
    void reset() noexcept;

    void setShape (int newShape) noexcept { shape = newShape; }
    void setRate (float hz) noexcept { rateHz = hz; }
    void setDepth (float amount) noexcept { depth = amount; }

    /** Advances by numSamples and returns the current bipolar value * depth. */
    float render (int numSamples) noexcept;
    float getRawValue() const noexcept { return value; }
    float peek() const noexcept;

private:
    float evaluate (float p) noexcept;

    double sampleRate = 48000.0;
    float phase = 0.0f;
    float rateHz = 0.7f;
    float depth = 0.2f;
    float value = 0.0f;
    float heldRandom = 0.0f;
    int shape = Sine;
    unsigned int rngState = 0x9e3779b9u;
    bool seeded = false;
};
} // namespace acna
