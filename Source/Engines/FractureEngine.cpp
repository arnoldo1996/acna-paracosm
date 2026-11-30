#include "FractureEngine.h"

#include <cmath>

namespace acna
{
namespace
{
constexpr float kTwoPi = 6.28318530717958647692f;

inline float midiToHz (float note) noexcept
{
    return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
}
} // namespace

void FractureEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = maximumBlockSize;

    indexSm.setTimeConstant (0.015f, sampleRate);
    feedbackSm.setTimeConstant (0.015f, sampleRate);
    foldSm.setTimeConstant (0.015f, sampleRate);
    cutoffSm.setTimeConstant (0.02f, sampleRate);
    levelSm.setTimeConstant (0.02f, sampleRate);

    filterL.prepare (sampleRate);
    filterR.prepare (sampleRate);
    reset();
}

void FractureEngine::reset()
{
    carrierPhase = modulatorPhase = 0.0f;
    lastModL = lastModR = 0.0f;
    filterL.reset();
    filterR.reset();
    currentNote = targetNote;
    indexSm.snap (index);
    feedbackSm.snap (feedback);
    foldSm.snap (fold);
    cutoffSm.snap (cutoff);
    levelSm.snap (level);
}

void FractureEngine::noteOn (int midiNote, float newVelocity)
{
    targetNote = (float) midiNote;
    velocity = newVelocity;
    if (glideTime <= 0.0001f)
        currentNote = targetNote;
    carrierPhase = modulatorPhase = 0.0f;
    lastModL = lastModR = 0.0f;
    filterL.reset();
    filterR.reset();
}

void FractureEngine::noteOff()
{
}

void FractureEngine::setPitch (float midiNote) noexcept
{
    targetNote = midiNote;
}

void FractureEngine::setSettings (const VoiceSettings& s)
{
    indexSm.setTarget (s.fractureIndex);
    feedbackSm.setTarget (s.fractureFeedback);
    foldSm.setTarget (s.fractureFold);
    cutoffSm.setTarget (s.fractureCutoff);
    levelSm.setTarget (s.fractureLevel);

    ratio = s.fractureRatio;
    resonance = s.fractureRes;
    pitchOffset = s.fracturePitch;
    glideTime = s.glideTime;
}

void FractureEngine::render (float* left, float* right, int numSamples)
{
    renderWithInput (left, right, nullptr, numSamples);
}

void FractureEngine::renderWithInput (float* left, float* right, const float* input, int numSamples)
{
    if (numSamples <= 0)
        return;

    const float blockCoeff = glideTime <= 0.0001f
                                 ? 1.0f
                                 : 1.0f - std::exp (-(float) numSamples / (glideTime * (float) sampleRate));
    currentNote += (targetNote - currentNote) * blockCoeff;

    const float note = currentNote + pitchOffset;
    if (! std::isfinite (note))
    {
        currentNote = targetNote;
        return;
    }

    const float baseHz = midiToHz (note);
    const float carInc = std::min (0.49f, baseHz / (float) sampleRate);
    const float modInc = std::min (0.49f, (baseHz * ratio) / (float) sampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
        const float idx = indexSm.next();
        const float fb = feedbackSm.next();
        const float foldAmt = foldSm.next();
        const float gain = levelSm.next();

        if ((i & 15) == 0)
        {
            const float fc = cutoffSm.current;
            filterL.set (fc, resonance);
            filterR.set (fc, resonance);
        }

        // Slightly different feedback state per channel produces a wide,
        // unstable-feeling texture without breaking determinism.
        const float modL = std::sin (kTwoPi * modulatorPhase + fb * lastModL);
        const float modR = std::sin (kTwoPi * modulatorPhase + fb * lastModR * 1.003f);
        lastModL = modL;
        lastModR = modR;

        float carL = std::sin (kTwoPi * (carrierPhase + (phaseMod != nullptr ? phaseMod[i] * phaseDepth : 0.0f)) + idx * modL);
        float carR = std::sin (kTwoPi * (carrierPhase + (phaseMod != nullptr ? phaseMod[i] * phaseDepth * 1.003f : 0.0f)) + idx * modR);

        carL = wavefold (carL + 0.18f * modL + (input != nullptr ? input[i] * inputGain : 0.0f)
                             + (audioInL != nullptr ? audioInL[i] : 0.0f), foldAmt);
        carR = wavefold (carR + 0.18f * modR + (input != nullptr ? input[i] * inputGain : 0.0f)
                             + (audioInR != nullptr ? audioInR[i] : 0.0f), foldAmt);

        carL = filterL.processLowPass (carL);
        carR = filterR.processLowPass (carR);
        filterL.sanitise();
        filterR.sanitise();

        const float v = gain * velocity;
        left[i] += carL * v;
        right[i] += carR * v;

        carrierPhase += carInc;
        modulatorPhase += modInc;
        if (carrierPhase >= 1.0f) carrierPhase -= 1.0f;
        if (modulatorPhase >= 1.0f) modulatorPhase -= 1.0f;
    }
}
} // namespace acna
