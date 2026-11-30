#pragma once

#include "Core/EngineBase.h"
#include "Core/VoiceSettings.h"
#include "DSP/Smoothing.h"
#include "DSP/Svf.h"

namespace acna
{
/**
    VOID: digital/procedural source.

    Deterministic noise, quantisation, sample-rate reduction and bitwise
    pulse generation. Aliasing and digital artefacts are intentional; the
    output is still filtered and soft-limited for safety.
*/
class VoidEngine final : public EngineBase
{
public:
    void prepare (double sampleRate, int maximumBlockSize) override;
    void reset() override;
    void noteOn (int midiNote, float velocity) override;
    void noteOff() override;
    void render (float* left, float* right, int numSamples) override;
    const char* getName() const override { return "VOID"; }

    void setSettings (const VoiceSettings& settings);
    void setPitch (float midiNote) noexcept;
    void setAudioInput (const float* l, const float* r) noexcept { audioInL = l; audioInR = r; }

private:
    float nextNoise() noexcept;

    double sampleRate = 48000.0;
    int maxBlock = 512;

    float currentNote = 60.0f;
    float targetNote = 60.0f;
    float velocity = 1.0f;
    float glideTime = 0.03f;

    float level = 0.0f;
    float bitDepth = 8.0f;
    float downsample = 4.0f;
    float noiseAmount = 0.5f;
    float cutoff = 8000.0f;
    float pitchOffset = 0.0f;
    int algorithm = 0;
    const float* audioInL = nullptr;
    const float* audioInR = nullptr;

    float phaseL = 0.0f;
    float phaseR = 0.0f;
    int holdCounter = 0;
    float heldL = 0.0f;
    float heldR = 0.0f;

    unsigned int rngState = 0x6d2b79f5u;
    Svf filterL, filterR;
    SmoothedValue levelSm, cutoffSm;
};
} // namespace acna
