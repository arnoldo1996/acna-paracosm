#include "ParasiteEngine.h"
#include "DSP/PolyBlep.h"

#include <algorithm>
#include <cmath>

namespace acna
{
namespace
{
float nextNoise (unsigned int& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float) (state & 0x00ffffffu) / 8388607.5f - 1.0f;
}

float readDelay (const float* data, int length, float position) noexcept
{
    const int i0 = (int) position & (length - 1);
    const int i1 = (i0 + 1) & (length - 1);
    const float frac = position - std::floor (position);
    return data[i0] + (data[i1] - data[i0]) * frac;
}
} // namespace

void ParasiteEngine::prepare (double newSampleRate, int maximumBlockSize)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maxBlock = maximumBlockSize;

    delayLines.setSize (kLines, kMaxDelay, false, false, true);
    delayLines.clear();

    levelSm.setTimeConstant (0.015f, sampleRate);
    feedbackSm.setTimeConstant (0.03f, sampleRate);
    cutoffSm.setTimeConstant (0.02f, sampleRate);

    filterL.prepare (sampleRate);
    filterR.prepare (sampleRate);
    reset();
}

void ParasiteEngine::reset()
{
    delayLines.clear();
    for (int i = 0; i < kLines; ++i)
    {
        writePos[i] = 0.0f;
        dampState[i] = 0.0f;
        previousRead[i] = 0.0f;
    }

    exciterPhase = 0.0f;
    filterL.reset();
    filterR.reset();
    currentNote = targetNote;
    levelSm.snap (level);
    feedbackSm.snap (feedback);
    cutoffSm.snap (cutoff);
    rngState = 0x9e3779b9u;
}

void ParasiteEngine::noteOn (int midiNote, float newVelocity)
{
    targetNote = (float) midiNote;
    velocity = newVelocity;
    if (glideTime <= 0.0001f)
        currentNote = targetNote;

    exciterPhase = 0.0f;
    rngState = 0x9e3779b9u ^ (unsigned int) (midiNote * 2654435761u);

    for (int i = 0; i < kLines; ++i)
    {
        dampState[i] = 0.0f;
        previousRead[i] = 0.0f;
    }

    filterL.reset();
    filterR.reset();
}

void ParasiteEngine::noteOff()
{
}

void ParasiteEngine::setPitch (float midiNote) noexcept
{
    targetNote = midiNote;
}

void ParasiteEngine::setSettings (const VoiceSettings& s)
{
    levelSm.setTarget (s.parasiteLevel);
    feedbackSm.setTarget (s.parasiteFeedback);
    cutoffSm.setTarget (s.parasiteCutoff);

    ratio = s.parasiteRatio;
    selfMod = s.parasiteSelfMod;
    pitchOffset = s.parasitePitch;
    glideTime = s.glideTime;
}

float ParasiteEngine::processLine (int line, float exciter, float delayTime, float fb) noexcept
{
    float* buffer = delayLines.getWritePointer (line);
    const float delay = juce::jlimit (8.0f, (float) kMaxDelay - 8.0f,
                                     delayTime + previousRead[line] * selfMod * 2.0f);

    float read = writePos[line] - delay;
    if (read < 0.0f)
        read += (float) kMaxDelay;

    float y = readDelay (buffer, kMaxDelay, read);
    dampState[line] += (y - dampState[line]) * 0.35f;
    y = dampState[line];
    previousRead[line] = y;

    buffer[(int) writePos[line] & (kMaxDelay - 1)] = std::tanh (exciter + y * fb);

    writePos[line] += 1.0f;
    if (writePos[line] >= (float) kMaxDelay)
        writePos[line] -= (float) kMaxDelay;

    return y;
}

void ParasiteEngine::render (float* left, float* right, int numSamples)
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
    const float baseDelay = juce::jlimit (8.0f, (float) kMaxDelay - 16.0f,
                                          (float) sampleRate / juce::jmax (20.0f, hz));
    const float inc = juce::jlimit (0.0001f, 0.45f, hz / (float) sampleRate);
    const float ratioB = juce::jlimit (0.5f, 4.0f, ratio);

    float peak = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        const float fb = feedbackSm.next() * 0.95f;
        const float gain = levelSm.next();
        const float fc = cutoffSm.next();

        if ((i & 15) == 0)
        {
            filterL.set (fc, 0.9f);
            filterR.set (fc, 0.9f);
        }

        exciterPhase += inc;
        if (exciterPhase >= 1.0f)
            exciterPhase -= 1.0f;

        const float exciter = sawWave (exciterPhase, inc) * 0.22f
                              + nextNoise (rngState) * 0.035f
                              + (audioInL != nullptr ? audioInL[i] * 0.7f : 0.0f);

        const float y0 = processLine (0, exciter, baseDelay, fb);
        const float y1 = processLine (1, exciter, baseDelay / ratioB, fb);
        const float y2 = processLine (2, exciter, baseDelay * 1.001f, fb);
        const float y3 = processLine (3, exciter, baseDelay / ratioB * 1.002f, fb);

        float wetL = (y0 + y1) * 0.5f;
        float wetR = (y2 + y3) * 0.5f;

        wetL = filterL.processLowPass (wetL);
        wetR = filterR.processLowPass (wetR);
        filterL.sanitise();
        filterR.sanitise();

        wetL = std::tanh (wetL * 1.15f);
        wetR = std::tanh (wetR * 1.15f);

        left[i] += wetL * gain * velocity;
        right[i] += wetR * gain * velocity;
        peak = juce::jmax (peak, juce::jmax (std::abs (wetL), std::abs (wetR)));
    }

    if (peak > 8.0f)
        reset();
}
} // namespace acna
