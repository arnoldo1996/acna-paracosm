#pragma once

#include <vector>

namespace acna
{
/**
    Multi-frame wavetable with linear interpolation in both time (frames)
    and phase. Frames are stored as fixed-size power-of-two tables with one
    guard sample so that lookups never need a wrap branch on the hot path.

    Instances are plain value objects; publishing a new table to the audio
    thread is handled by the owner (see Reconstruct / PluginProcessor) using
    two slots and an atomic index.
*/
class Wavetable
{
public:
    static constexpr int kSize = 2048;

    Wavetable() = default;

    /** Builds the factory table: 16 spectrally morphing frames. */
    static Wavetable createFactory (int numFrames = 16);

    /** Replaces the contents. Input frames are resampled/truncated to kSize. */
    void setFrames (std::vector<std::vector<float>> frames);

    bool isValid() const noexcept { return numFrames > 0 && (int) data.size() >= numFrames * (kSize + 1); }
    int getNumFrames() const noexcept { return numFrames; }
    int getSize() const noexcept { return kSize; }

    /** framePosition 0..1, phase 0..1 (wrapped). Returns [-1, 1] nominally. */
    float sample (float framePosition, float phase) const noexcept;

    const float* getFrameData (int frame) const noexcept;

private:
    static float sampleFrame (const float* frame, float phase) noexcept;

    std::vector<float> data;
    int numFrames = 0;
};
} // namespace acna
