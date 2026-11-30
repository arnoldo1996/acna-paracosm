#pragma once

#include "Core/EngineBase.h"
#include "Core/VoiceSettings.h"
#include "DSP/Smoothing.h"
#include "DSP/Svf.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
/**
    PARASITE: a small feedback/resonator network.

    Two tuned comb delay lines per channel are excited by a saw and noise,
    then damped and soft-limited. Feedback is bounded and the delay lengths
    are clamped, so self-oscillation stays controlled.
*/
class ParasiteEngine final : public EngineBase
{
public:
    void prepare (double sampleRate, int maximumBlockSize) override;
    void reset() override;
    void noteOn (int midiNote, float velocity) override;
    void noteOff() override;
    void render (float* left, float* right, int numSamples) override;
    const char* getName() const override { return "PARASITE"; }

    void setSettings (const VoiceSettings& settings);
    void setPitch (float midiNote) noexcept;
    void setAudioInput (const float* l, const float* r) noexcept { audioInL = l; audioInR = r; }

private:
    static constexpr int kLines = 4;
    static constexpr int kMaxDelay = 8192;

    float processLine (int line, float exciter, float delayTime, float fb) noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512;

    float currentNote = 60.0f;
    float targetNote = 60.0f;
    float velocity = 1.0f;
    float glideTime = 0.03f;

    float feedback = 0.8f;
    float ratio = 1.5f;
    float cutoff = 3000.0f;
    float selfMod = 0.15f;
    float level = 0.0f;
    float pitchOffset = 0.0f;
    const float* audioInL = nullptr;
    const float* audioInR = nullptr;

    float exciterPhase = 0.0f;
    float writePos[kLines] {};
    float dampState[kLines] {};
    float previousRead[kLines] {};
    juce::AudioBuffer<float> delayLines;
    SmoothedValue levelSm, feedbackSm, cutoffSm;
    Svf filterL, filterR;
    unsigned int rngState = 0x9e3779b9u;
};
} // namespace acna
