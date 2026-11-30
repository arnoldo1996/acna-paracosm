#pragma once

#include "Regenesis/Harvest.h"

#include <array>
#include <atomic>
#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
/**
    REBIRTH: resampling and generation layer.

    Captures the processed output into an inactive generation slot, then loops
    that generation as a playable layer. Two slots allow a new capture to be
    written while the previous generation is still playing. Generation audio
    is not serialised into presets.
*/
class Rebirth
{
public:
    void prepare (double sampleRate);
    void reset();

    void beginCapture (double seconds);
    void pushBlock (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void previousGeneration();
    void nextGeneration();

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                  float mix, float pitchSemitones, bool reverse);

    bool isCapturing() const;
    float getProgress() const;
    bool hasMaterial() const;
    int getCapturedLength() const;
    int getGeneration() const;
    int getActiveSlot() const;
    void copyActiveTo (std::vector<float>& left, std::vector<float>& right, int& length) const;
    void loadGeneration (const std::vector<float>& left, const std::vector<float>& right,
                         double sourceSampleRate);

private:
    static constexpr int kSlots = 4;
    static constexpr double kMaxSeconds = 8.0;

    std::array<Harvest, kSlots> slots;
    std::atomic<int> activeSlot { 0 };
    std::atomic<int> generation { 0 };
    std::atomic<int> captureSlot { 1 };
    int lastSeenGeneration = 0;
    double playPosition = 0.0;
    double sampleRate = 48000.0;
    float smoothedMix = 0.0f;
};
} // namespace acna
