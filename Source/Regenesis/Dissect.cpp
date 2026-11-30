#include "Dissect.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void Dissect::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    reset();
}

void Dissect::reset()
{
    sliceLength = 0;
    sliceDuration = 0;
    sliceCount = 0;
    currentSlice = -1;
    age = 0;
    lastCapturedLength = 0;
    lastSliceMs = -1.0f;
    lastStretch = -1.0f;
    readPosition = 0.0;
    readIncrement = 1.0;
    pingDirection = 1;
    rngState = 0x51ed270bu;
}

void Dissect::beginNextSlice (const Harvest& harvest, const DissectSettings& settings, bool initial)
{
    const int captured = harvest.getCapturedLength();
    if (captured <= 1 || sliceLength <= 0)
        return;

    int next = currentSlice;

    if (initial || currentSlice < 0)
    {
        next = settings.order == 1 ? sliceCount - 1 : 0;
    }
    else
    {
        switch (settings.order)
        {
            case 1: // Reverse
                next = (currentSlice - 1 + sliceCount) % sliceCount;
                break;

            case 2: // Ping-pong
                next = currentSlice + pingDirection;
                if (next >= sliceCount)
                {
                    next = sliceCount - 2;
                    pingDirection = -1;
                }
                else if (next < 0)
                {
                    next = 1;
                    pingDirection = 1;
                }
                next = std::clamp (next, 0, sliceCount - 1);
                break;

            case 3: // Random
                rngState ^= rngState << 13;
                rngState ^= rngState >> 17;
                rngState ^= rngState << 5;
                next = (int) (rngState % (unsigned int) sliceCount);
                break;

            case 0:
            default:
                next = (currentSlice + 1) % sliceCount;
                break;
        }
    }

    currentSlice = std::clamp (next, 0, sliceCount - 1);
    age = 0;
    sliceDuration = juce::jmax (32, (int) std::round ((float) sliceLength * settings.stretch));
    readIncrement = (double) sliceLength / (double) sliceDuration;
    fadeLength = juce::jlimit (16, juce::jmax (16, sliceDuration / 2), (int) (sampleRate * 0.004));

    if (settings.order == 1)
        readPosition = (double) (currentSlice + 1) * (double) sliceLength - 1.0;
    else if (settings.order == 2 && pingDirection < 0)
        readPosition = (double) (currentSlice + 1) * (double) sliceLength - 1.0;
    else
        readPosition = (double) currentSlice * (double) sliceLength;

    if (settings.order == 1 || (settings.order == 2 && pingDirection < 0))
        readIncrement = -readIncrement;
}

void Dissect::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                       const Harvest& harvest, const DissectSettings& settings)
{
    if (numSamples <= 0 || settings.mix <= 0.0001f)
        return;

    const int captured = harvest.getCapturedLength();
    if (captured <= 2)
        return;

    const float requestedSlice = juce::jlimit (10.0f, 500.0f, settings.sliceMs);
    const float stretch = juce::jlimit (0.25f, 2.0f, settings.stretch);
    const int requestedLength = juce::jlimit (32, captured,
                                              (int) std::round (requestedSlice * 0.001f * (float) sampleRate));

    if (captured != lastCapturedLength || requestedSlice != lastSliceMs || stretch != lastStretch)
    {
        lastCapturedLength = captured;
        lastSliceMs = requestedSlice;
        lastStretch = stretch;
        sliceLength = requestedLength;
        sliceCount = juce::jmax (1, captured / juce::jmax (1, sliceLength));
        currentSlice = -1;
        age = 0;
        pingDirection = 1;
        beginNextSlice (harvest, settings, true);
    }

    if (sliceLength <= 0 || sliceCount <= 0)
        return;

    auto* left = buffer.getWritePointer (0, startSample);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, startSample) : left;
    const float mix = settings.mix;

    for (int i = 0; i < numSamples; ++i)
    {
        if (currentSlice < 0 || age >= sliceDuration)
        {
            const bool wasInitial = currentSlice < 0;
            beginNextSlice (harvest, settings, wasInitial);
        }

        if (currentSlice < 0)
            break;

        const float fadeIn = fadeLength > 0 ? (float) age / (float) fadeLength : 1.0f;
        const float fadeOut = fadeLength > 0 ? (float) (sliceDuration - age) / (float) fadeLength : 1.0f;
        const float window = juce::jlimit (0.0f, 1.0f, juce::jmin (fadeIn, fadeOut));

        const float sL = harvest.readSample (0, readPosition);
        const float sR = harvest.readSample (1, readPosition);

        left[i] += sL * window * mix;
        if (right != left)
            right[i] += sR * window * mix;

        readPosition += readIncrement;
        ++age;

        const int capturedNow = harvest.getCapturedLength();
        if (readPosition < 0.0)
            readPosition += (double) capturedNow;
        else if (readPosition >= (double) capturedNow)
            readPosition -= (double) capturedNow;
    }
}
} // namespace acna
