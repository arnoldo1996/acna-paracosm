#pragma once

#include "Core/EngineBase.h"
#include "Core/VoiceSettings.h"
#include "DSP/Smoothing.h"
#include "DSP/Svf.h"

namespace acna
{
/** FRACTURE: two-operator FM with feedback, phase offset and wavefolding. */
class FractureEngine final : public EngineBase
{
public:
    void prepare (double sampleRate, int maximumBlockSize) override;
    void reset() override;
    void noteOn (int midiNote, float velocity) override;
    void noteOff() override;
    void render (float* left, float* right, int numSamples) override;
    void renderWithInput (float* left, float* right, const float* input, int numSamples);
    const char* getName() const override { return "FRACTURE"; }

    void setSettings (const VoiceSettings& settings);
    void setPitch (float midiNote) noexcept;
    void setInputGain (float gain) noexcept { inputGain = gain; }
    void setAudioInput (const float* l, const float* r) noexcept { audioInL = l; audioInR = r; }
    void setPhaseModInput (const float* mod, float depth) noexcept { phaseMod = mod; phaseDepth = depth; }
    void setExternalAudioAvailable (bool available) noexcept { externalAudio = available; }

    float getCurrentNote() const noexcept { return currentNote; }

private:
    double sampleRate = 48000.0;
    int maxBlock = 512;

    float currentNote = 60.0f;
    float targetNote = 60.0f;
    float velocity = 1.0f;
    float glideTime = 0.03f;

    float ratio = 2.0f;
    float index = 2.5f;
    float feedback = 0.12f;
    float fold = 0.15f;
    float cutoff = 6000.0f;
    float resonance = 0.8f;
    float level = 0.35f;
    float pitchOffset = 0.0f;
    float inputGain = 0.0f;

    bool externalAudio = false;
    const float* audioInL = nullptr;
    const float* audioInR = nullptr;
    const float* phaseMod = nullptr;
    float phaseDepth = 0.0f;

    float carrierPhase = 0.0f;
    float modulatorPhase = 0.0f;
    float lastModL = 0.0f;
    float lastModR = 0.0f;

    SmoothedValue indexSm, feedbackSm, foldSm, cutoffSm, levelSm;
    Svf filterL, filterR;
};
} // namespace acna
