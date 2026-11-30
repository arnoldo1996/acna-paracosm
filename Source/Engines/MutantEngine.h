#pragma once

#include "Core/EngineBase.h"
#include "Core/VoiceSettings.h"
#include "DSP/Smoothing.h"
#include "DSP/Svf.h"

namespace acna
{
/** MUTANT: detuned analogue-style oscillator stack with sync, ring and drive. */
class MutantEngine final : public EngineBase
{
public:
    static constexpr int kMaxStack = 5;

    void prepare (double sampleRate, int maximumBlockSize) override;
    void reset() override;
    void noteOn (int midiNote, float velocity) override;
    void noteOff() override;
    void render (float* left, float* right, int numSamples) override;
    const char* getName() const override { return "MUTANT"; }

    void setSettings (const VoiceSettings& settings);
    void setPitch (float midiNote) noexcept;
    void setAudioInput (const float* l, const float* r) noexcept { audioInL = l; audioInR = r; }

private:
    void renderChannel (float* out, int numSamples, bool rightChannel);
    float wave (float phase, float inc) const noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512;

    float currentNote = 60.0f;
    float targetNote = 60.0f;
    float velocity = 1.0f;
    float glideTime = 0.03f;

    float detuneCents = 12.0f;
    float cutoff = 2500.0f;
    float resonance = 1.2f;
    float level = 0.0f;
    float pitchOffset = 0.0f;
    float sync = 0.0f;
    float ring = 0.1f;
    float drive = 0.15f;
    int stack = 3;
    int waveShape = 0;
    const float* audioInL = nullptr;
    const float* audioInR = nullptr;

    float phaseL[kMaxStack] {};
    float phaseR[kMaxStack] {};

    SmoothedValue levelSm, cutoffSm, detuneSm, ringSm, syncSm;
    Svf filterL, filterR;
};
} // namespace acna
