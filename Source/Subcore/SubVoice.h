#pragma once

#include "DSP/Envelope.h"
#include "DSP/Svf.h"

namespace acna
{
/**
    SUBCORE monophonic sub oscillator.

    It receives pitch from the central PitchBus (via Voice) and runs an
    independent amplitude envelope. It is intentionally not a low-passed copy
    of the upper signal.
*/
class SubVoice
{
public:
    void prepare (double sampleRate);
    void reset();

    void noteOn (int midiNote, float velocity, bool glideFromCurrent);
    void noteOff();
    void allNotesOff();

    void setWaveform (int waveIndex) noexcept { waveform = waveIndex; }
    void setOctave (int newOctave) noexcept;
    void setPitchOffset (float semitones) noexcept;
    void setGlideSeconds (float seconds) noexcept { glideSeconds = seconds; }
    void setDrive (float amount) noexcept { drive = amount; }
    void setBendRange (float semitones) noexcept { bendRange = semitones; }
    void setFollow (bool pitch, bool gate, bool bend) noexcept;
    void setPhaseReset (bool shouldReset) noexcept { phaseReset = shouldReset; }
    void setEnvelope (float a, float d, float s, float r) noexcept;

    void setBendNormalised (float bend) noexcept { bendNorm = bend; }
    void setTargetNote (float midiNote) noexcept { targetNote = midiNote; }

    /** Writes numSamples of mono sub-bass into mono[]. */
    void render (float* mono, int numSamples);
    void render (float* left, float* right, int numSamples, bool stereo);

    bool isActive() const noexcept { return envelope.isActive(); }
    float getCurrentNote() const noexcept { return currentNote; }
    float getTargetNote() const noexcept { return targetNote; }
    float getEnvelopeLevel() const noexcept { return envelope.getLevel(); }

private:
    float renderWave (float phase, double& phaseIncRef);
    float processDrive (float x) const noexcept;

    double sampleRate = 48000.0;
    int waveform = 0;
    int octave = -1;

    float velocity = 1.0f;
    float pitchOffset = 0.0f;
    float glideSeconds = 0.04f;
    float drive = 0.1f;
    float bendRange = 2.0f;
    float bendNorm = 0.0f;

    bool followPitch = true;
    bool followGate = true;
    bool followBend = true;
    bool phaseReset = true;

    float currentNote = 48.0f;
    float targetNote = 48.0f;
    float baseNote = 48.0f;

    float phase1 = 0.0f;
    float phase2 = 0.0f;
    float phase3 = 0.0f;
    float impactTime = 0.0f;
    float dcX1 = 0.0f, dcY1 = 0.0f;
    float dcX1R = 0.0f, dcY1R = 0.0f;

    AdsrEnvelope envelope;
    Svf reeseFilter;
};
} // namespace acna
