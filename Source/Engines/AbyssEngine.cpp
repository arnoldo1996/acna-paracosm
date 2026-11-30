#include "AbyssEngine.h"

#include <cmath>

namespace acna
{
namespace
{
inline float midiToHz (float note) noexcept
{
    return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
}
} // namespace

void AbyssEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = maximumBlockSize;

    frameSm.setTimeConstant (0.012f, sampleRate);
    foldSm.setTimeConstant (0.012f, sampleRate);
    cutoffSm.setTimeConstant (0.02f, sampleRate);
    levelSm.setTimeConstant (0.02f, sampleRate);

    filterL.prepare (sampleRate);
    filterR.prepare (sampleRate);
    reset();
}

void AbyssEngine::reset()
{
    phaseL = phaseR = 0.0f;
    filterL.reset();
    filterR.reset();
    currentNote = targetNote;
    frameSm.snap (frame);
    foldSm.snap (fold);
    cutoffSm.snap (cutoff);
    levelSm.snap (level);
}

void AbyssEngine::noteOn (int midiNote, float newVelocity)
{
    targetNote = (float) midiNote;
    velocity = newVelocity;
    if (glideTime <= 0.0001f)
        currentNote = targetNote;
    phaseL = phaseR = 0.0f;
    filterL.reset();
    filterR.reset();
}

void AbyssEngine::noteOff()
{
    // Amplitude envelope lives in Voice; ABYSS keeps ringing until it closes.
}

void AbyssEngine::setPitch (float midiNote) noexcept
{
    targetNote = midiNote;
}

void AbyssEngine::setSettings (const VoiceSettings& s)
{
    frameSm.setTarget (s.abyssFrame);
    foldSm.setTarget (s.abyssFold);
    cutoffSm.setTarget (s.abyssCutoff);
    levelSm.setTarget (s.abyssLevel);

    detuneCents = s.abyssDetune;
    resonance = s.abyssRes;
    pitchOffset = s.abyssPitch;
    glideTime = s.glideTime;
    factoryTable = s.factoryTable;
    capturedTable = s.capturedTable;
    useCaptured = s.useCapturedTable;

    if (factoryTable == nullptr)
        factoryTable = s.factoryTable;
}

void AbyssEngine::render (float* left, float* right, int numSamples)
{
    renderWithPhaseMod (left, right, nullptr, numSamples);
}

void AbyssEngine::renderWithPhaseMod (float* left, float* right, const float* phaseMod, int numSamples)
{
    const Wavetable* table = (useCaptured && capturedTable != nullptr && capturedTable->isValid()) ? capturedTable : factoryTable;
    if (table == nullptr || ! table->isValid() || numSamples <= 0)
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

    const float freq = midiToHz (note);
    const float incL = std::min (0.49f, freq / (float) sampleRate);
    const float incR = std::min (0.49f, (freq * std::pow (2.0f, detuneCents / 1200.0f)) / (float) sampleRate);

    if (detuneCents <= 0.001f)
        phaseR = phaseL;

    for (int i = 0; i < numSamples; ++i)
    {
        const float framePos = frameSm.next();
        const float foldAmt = foldSm.next();
        const float gain = levelSm.next();

        if ((i & 15) == 0)
        {
            const float fc = cutoffSm.current;
            filterL.set (fc, resonance);
            filterR.set (fc, resonance);
        }

        float sL = table->sample (framePos, phaseL + (phaseMod != nullptr ? phaseMod[i] * phaseModDepth : 0.0f));
        float sR = table->sample (std::min (1.0f, framePos + 0.012f),
                                  phaseR + (phaseMod != nullptr ? phaseMod[i] * phaseModDepth * 1.003f : 0.0f));

        if (audioInL != nullptr) sL += audioInL[i];
        if (audioInR != nullptr) sR += audioInR[i];

        sL = wavefold (sL, foldAmt);
        sR = wavefold (sR, foldAmt);

        sL = filterL.processLowPass (sL);
        sR = filterR.processLowPass (sR);
        filterL.sanitise();
        filterR.sanitise();

        const float v = gain * velocity;
        left[i] += sL * v;
        right[i] += sR * v;

        phaseL += incL;
        phaseR += incR;
        if (phaseL >= 1.0f) phaseL -= 1.0f;
        if (phaseR >= 1.0f) phaseR -= 1.0f;
    }
}
} // namespace acna
