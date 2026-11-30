#include "MutantEngine.h"
#include "DSP/PolyBlep.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void MutantEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = maximumBlockSize;

    levelSm.setTimeConstant (0.015f, sampleRate);
    cutoffSm.setTimeConstant (0.02f, sampleRate);
    detuneSm.setTimeConstant (0.02f, sampleRate);
    ringSm.setTimeConstant (0.02f, sampleRate);
    syncSm.setTimeConstant (0.01f, sampleRate);

    filterL.prepare (sampleRate);
    filterR.prepare (sampleRate);
    reset();
}

void MutantEngine::reset()
{
    for (int i = 0; i < kMaxStack; ++i)
    {
        phaseL[i] = (float) i / (float) kMaxStack;
        phaseR[i] = phaseL[i] + 0.001f * (float) i;
        if (phaseR[i] >= 1.0f)
            phaseR[i] -= 1.0f;
    }

    filterL.reset();
    filterR.reset();
    currentNote = targetNote;
    levelSm.snap (level);
    cutoffSm.snap (cutoff);
    detuneSm.snap (detuneCents);
    ringSm.snap (ring);
    syncSm.snap (sync);
}

void MutantEngine::noteOn (int midiNote, float newVelocity)
{
    targetNote = (float) midiNote;
    velocity = newVelocity;
    if (glideTime <= 0.0001f)
        currentNote = targetNote;

    for (int i = 0; i < kMaxStack; ++i)
    {
        phaseL[i] = (float) i / (float) kMaxStack;
        phaseR[i] = phaseL[i] + 0.0015f * (float) i;
    }

    filterL.reset();
    filterR.reset();
}

void MutantEngine::noteOff()
{
}

void MutantEngine::setPitch (float midiNote) noexcept
{
    targetNote = midiNote;
}

void MutantEngine::setSettings (const VoiceSettings& s)
{
    levelSm.setTarget (s.mutantLevel);
    cutoffSm.setTarget (s.mutantCutoff);
    detuneSm.setTarget (s.mutantDetune);
    ringSm.setTarget (s.mutantRing);
    syncSm.setTarget (s.mutantSync);

    resonance = s.mutantRes;
    pitchOffset = s.mutantPitch;
    glideTime = s.glideTime;
    stack = std::clamp (s.mutantStack, 1, kMaxStack);
    waveShape = s.mutantWave;
    drive = s.mutantDrive;
    detuneCents = s.mutantDetune;
}

float MutantEngine::wave (float phase, float inc) const noexcept
{
    switch (waveShape)
    {
        case 1: return squareWave (phase, inc);
        case 2: return triangleWave (phase);
        case 0:
        default: return sawWave (phase, inc);
    }
}

void MutantEngine::render (float* left, float* right, int numSamples)
{
    if (numSamples <= 0)
        return;

    if (levelSm.target <= 0.0001f && levelSm.current <= 0.0001f)
        return;

    const float blockCoeff = glideTime <= 0.0001f
                                 ? 1.0f
                                 : 1.0f - std::exp (-(float) numSamples / (glideTime * (float) sampleRate));
    currentNote += (targetNote - currentNote) * blockCoeff;
    if (! std::isfinite (currentNote))
        currentNote = targetNote;

    const float baseHz = midiNoteToHz (currentNote + pitchOffset);
    const float baseInc = std::min (0.45f, baseHz / (float) sampleRate);
    const int voices = stack;

    float incL[kMaxStack] {};
    float incR[kMaxStack] {};
    for (int v = 0; v < voices; ++v)
    {
        const float spread = voices > 1
                                 ? ((float) v - (float) (voices - 1) * 0.5f) / (float) (voices - 1)
                                 : 0.0f;
        const float centsL = detuneCents * spread;
        const float centsR = detuneCents * spread * 1.003f;
        incL[v] = std::min (0.45f, baseInc * std::pow (2.0f, centsL / 1200.0f));
        incR[v] = std::min (0.45f, baseInc * std::pow (2.0f, centsR / 1200.0f));
    }

    float wL[kMaxStack] {};
    float wR[kMaxStack] {};

    for (int i = 0; i < numSamples; ++i)
    {
        const float syncAmount = syncSm.next();
        const float ringAmount = ringSm.next();
        const float gain = levelSm.next();
        const float fc = cutoffSm.next();

        if ((i & 15) == 0)
        {
            filterL.set (fc, resonance);
            filterR.set (fc, resonance);
        }

        bool masterWrapL = false;
        bool masterWrapR = false;

        for (int v = 0; v < voices; ++v)
        {
            phaseL[v] += incL[v];
            phaseR[v] += incR[v];

            const bool wrapL = phaseL[v] >= 1.0f;
            const bool wrapR = phaseR[v] >= 1.0f;
            if (wrapL) phaseL[v] -= 1.0f;
            if (wrapR) phaseR[v] -= 1.0f;

            if (v == 0)
            {
                masterWrapL = wrapL;
                masterWrapR = wrapR;
            }
            else if (syncAmount > 0.0f)
            {
                // Hard sync: reset slaved oscillators when oscillator 0 wraps.
                if (masterWrapL) phaseL[v] *= (1.0f - syncAmount);
                if (masterWrapR) phaseR[v] *= (1.0f - syncAmount);
            }

            wL[v] = wave (phaseL[v], incL[v]);
            wR[v] = wave (phaseR[v], incR[v]);
        }

        float mixedL = 0.0f;
        float mixedR = 0.0f;
        for (int v = 0; v < voices; ++v)
        {
            mixedL += wL[v];
            mixedR += wR[v];
        }

        const float norm = 1.0f / std::sqrt ((float) voices);
        mixedL *= norm;
        mixedR *= norm;

        if (voices > 1)
        {
            mixedL += (wL[0] * wL[1]) * ringAmount * 0.8f;
            mixedR += (wR[0] * wR[1]) * ringAmount * 0.8f;
        }

        if (audioInL != nullptr) mixedL += audioInL[i];
        if (audioInR != nullptr) mixedR += audioInR[i];

        const float driveAmount = drive;
        mixedL = std::tanh (mixedL * (1.0f + driveAmount * 5.0f)) / (1.0f + driveAmount * 1.5f);
        mixedR = std::tanh (mixedR * (1.0f + driveAmount * 5.0f)) / (1.0f + driveAmount * 1.5f);

        mixedL = filterL.processLowPass (mixedL);
        mixedR = filterR.processLowPass (mixedR);
        filterL.sanitise();
        filterR.sanitise();

        const float v = gain * velocity;
        left[i] += mixedL * v;
        right[i] += mixedR * v;
    }
}
} // namespace acna
