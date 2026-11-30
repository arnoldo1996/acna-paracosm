#pragma once

#include "Core/EngineBase.h"
#include "Core/VoiceSettings.h"
#include "DSP/Smoothing.h"
#include "DSP/Svf.h"

namespace acna
{
/** ABYSS: morphing wavetable / spectral engine. */
class AbyssEngine final : public EngineBase
{
public:
    void prepare (double sampleRate, int maximumBlockSize) override;
    void reset() override;
    void noteOn (int midiNote, float velocity) override;
    void noteOff() override;
    void render (float* left, float* right, int numSamples) override;
    void renderWithPhaseMod (float* left, float* right, const float* phaseMod, int numSamples);
    const char* getName() const override { return "ABYSS"; }

    void setSettings (const VoiceSettings& settings);
    void setPitch (float midiNote) noexcept;
    void setPhaseModDepth (float depth) noexcept { phaseModDepth = depth; }
    void setAudioInput (const float* l, const float* r) noexcept { audioInL = l; audioInR = r; }

    float getCurrentNote() const noexcept { return currentNote; }

private:
    double sampleRate = 48000.0;
    int maxBlock = 512;
    float currentNote = 60.0f;
    float targetNote = 60.0f;
    float velocity = 1.0f;

    float frame = 0.3f;
    float fold = 0.12f;
    float detuneCents = 9.0f;
    float cutoff = 9000.0f;
    float resonance = 0.9f;
    float level = 0.65f;
    float pitchOffset = 0.0f;
    float glideTime = 0.03f;
    float phaseModDepth = 0.0f;

    const Wavetable* factoryTable = nullptr;
    const Wavetable* capturedTable = nullptr;
    bool useCaptured = false;
    const float* audioInL = nullptr;
    const float* audioInR = nullptr;

    float phaseL = 0.0f;
    float phaseR = 0.0f;

    SmoothedValue frameSm, foldSm, cutoffSm, levelSm;
    Svf filterL, filterR;
};
} // namespace acna
