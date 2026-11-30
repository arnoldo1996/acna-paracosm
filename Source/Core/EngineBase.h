#pragma once

namespace acna
{
/** Interface shared by every GENESIS engine. */
class EngineBase
{
public:
    virtual ~EngineBase() = default;

    virtual void prepare (double sampleRate, int maximumBlockSize) = 0;
    virtual void reset() = 0;
    virtual void noteOn (int midiNote, float velocity) = 0;
    virtual void noteOff() = 0;

    /** Adds this engine's stereo output into the supplied channel pointers. */
    virtual void render (float* left, float* right, int numSamples) = 0;

    virtual const char* getName() const = 0;
};
} // namespace acna
