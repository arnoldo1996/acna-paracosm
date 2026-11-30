#include "VoidEngine.h"
#include "DSP/PolyBlep.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void VoidEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = maximumBlockSize;

    levelSm.setTimeConstant (0.012f, sampleRate);
    cutoffSm.setTimeConstant (0.02f, sampleRate);

    filterL.prepare (sampleRate);
    filterR.prepare (sampleRate);
    reset();
}

void VoidEngine::reset()
{
    phaseL = phaseR = 0.0f;
    holdCounter = 0;
    heldL = heldR = 0.0f;
    currentNote = targetNote;
    levelSm.snap (level);
    cutoffSm.snap (cutoff);
    rngState = 0x6d2b79f5u;
    filterL.reset();
    filterR.reset();
}

void VoidEngine::noteOn (int midiNote, float newVelocity)
{
    targetNote = (float) midiNote;
    velocity = newVelocity;
    if (glideTime <= 0.0001f)
        currentNote = targetNote;

    phaseL = 0.0f;
    phaseR = 0.13f;
    holdCounter = 0;
    heldL = heldR = 0.0f;
    rngState = 0x6d2b79f5u ^ (unsigned int) (midiNote * 2246822519u);
    filterL.reset();
    filterR.reset();
}

void VoidEngine::noteOff()
{
}

void VoidEngine::setPitch (float midiNote) noexcept
{
    targetNote = midiNote;
}

void VoidEngine::setSettings (const VoiceSettings& s)
{
    levelSm.setTarget (s.voidLevel);
    cutoffSm.setTarget (s.voidCutoff);

    bitDepth = std::clamp (s.voidBits, 1.0f, 16.0f);
    downsample = std::clamp (s.voidDownsample, 1.0f, 64.0f);
    noiseAmount = std::clamp (s.voidNoise, 0.0f, 1.0f);
    pitchOffset = s.voidPitch;
    algorithm = s.voidAlgorithm;
    glideTime = s.glideTime;
}

float VoidEngine::nextNoise() noexcept
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return (float) (rngState & 0x00ffffffu) / 8388607.5f - 1.0f;
}

void VoidEngine::render (float* left, float* right, int numSamples)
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

    const float hz = midiNoteToHz (currentNote + pitchOffset);
    const float inc = std::clamp (hz / (float) sampleRate, 0.0001f, 0.45f);
    const int holdSamples = std::clamp ((int) std::round (downsample), 1, 64);
    const float quantLevels = std::pow (2.0f, std::clamp (bitDepth, 1.0f, 16.0f) - 1.0f);

    for (int i = 0; i < numSamples; ++i)
    {
        const float gain = levelSm.next();
        const float fc = cutoffSm.next();

        if ((i & 15) == 0)
        {
            filterL.set (fc, 0.8f);
            filterR.set (fc, 0.8f);
        }

        if (holdCounter <= 0)
        {
            holdCounter = holdSamples;

            const float noiseL = nextNoise();
            const float noiseR = nextNoise();

            auto generate = [&] (float phase, float n) {
                switch (algorithm)
                {
                    case 1: // Digital saw
                        return sawWave (phase, inc) * 0.8f + n * noiseAmount * 0.35f;

                    case 2: // XOR pulse
                    {
                        const unsigned int bits = (unsigned int) (phase * 65536.0f)
                                                  ^ (unsigned int) (std::abs (n) * 1048576.0f);
                        const float pulse = (bits & 0x10000u) ? 1.0f : -1.0f;
                        return pulse * 0.75f + n * noiseAmount * 0.25f;
                    }

                    case 0: // Noise
                    default:
                        return n * (0.25f + noiseAmount * 0.75f);
                }
            };

            heldL = generate (phaseL, noiseL);
            heldR = generate (phaseR, noiseR);
        }

        const float qL = std::round (heldL * quantLevels) / quantLevels;
        const float qR = std::round (heldR * quantLevels) / quantLevels;

        float sL = filterL.processLowPass (qL) + (audioInL != nullptr ? audioInL[i] : 0.0f);
        float sR = filterR.processLowPass (qR) + (audioInR != nullptr ? audioInR[i] : 0.0f);
        filterL.sanitise();
        filterR.sanitise();

        sL = std::tanh (sL * 1.1f);
        sR = std::tanh (sR * 1.1f);

        left[i] += sL * gain * velocity;
        right[i] += sR * gain * velocity;

        phaseL += inc;
        phaseR += inc;
        if (phaseL >= 1.0f) phaseL -= 1.0f;
        if (phaseR >= 1.0f) phaseR -= 1.0f;
        --holdCounter;
    }
}
} // namespace acna
