#pragma once

#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace acna
{
/**
    HARVEST: preallocated circular capture buffer.

    All memory is reserved in prepare(). beginCapture() and pushBlock() are
    audio-thread safe: no allocation, no locks, no file I/O.
*/
class Harvest
{
public:
    void prepare (double sampleRate, double maximumSeconds = 8.0);
    void reset();

    void beginCapture (int source, double seconds);
    void pushBlock (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples);

    bool isCapturing() const noexcept { return capturing.load (std::memory_order_acquire); }
    float getProgress() const noexcept;
    int getCapturedLength() const noexcept { return capturedLength.load (std::memory_order_acquire); }
    int getMaximumLength() const noexcept { return maximumLength; }
    double getSampleRate() const noexcept { return sampleRate; }
    int getSource() const noexcept { return captureSource.load (std::memory_order_relaxed); }
    bool hasMaterial() const noexcept { return getCapturedLength() > 1; }

    float readSample (int channel, double position) const noexcept;

    /** Message-thread helper: copies the captured material out of the RT buffer. */
    void copyTo (std::vector<float>& left, std::vector<float>& right, int& length) const;

    /** Message-thread helper: replaces the captured material, resampling if needed. */
    void loadMaterial (const std::vector<float>& left, const std::vector<float>& right,
                       double sourceSampleRate);

    /** Message-thread helper: deterministic content hash for DNA metadata. */
    juce::uint64 computeContentHash() const;

private:
    juce::AudioBuffer<float> storage;
    double sampleRate = 48000.0;
    int maximumLength = 0;
    std::atomic<int> targetLength { 0 };
    std::atomic<int> writePosition { 0 };
    std::atomic<int> capturedLength { 0 };
    std::atomic<bool> capturing { false };
    std::atomic<int> captureSource { 0 };
};
} // namespace acna
