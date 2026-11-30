#include "Rebirth.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void Rebirth::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    for (auto& slot : slots)
        slot.prepare (sampleRate, kMaxSeconds);

    reset();
}

void Rebirth::reset()
{
    for (auto& slot : slots)
        slot.reset();

    activeSlot.store (0, std::memory_order_relaxed);
    generation.store (0, std::memory_order_relaxed);
    captureSlot.store (1, std::memory_order_relaxed);
    lastSeenGeneration = 0;
    playPosition = 0.0;
    smoothedMix = 0.0f;
}

void Rebirth::beginCapture (double seconds)
{
    const int active = activeSlot.load (std::memory_order_acquire);
    const int slot = (active + 1) % kSlots;
    captureSlot.store (slot, std::memory_order_release);
    slots[(size_t) slot].beginCapture (0, juce::jlimit (0.25, kMaxSeconds, seconds));
}

void Rebirth::previousGeneration()
{
    const int current = activeSlot.load (std::memory_order_acquire);
    for (int offset = 1; offset < kSlots; ++offset)
    {
        const int candidate = (current - offset + kSlots) % kSlots;
        if (slots[(size_t) candidate].hasMaterial())
        {
            activeSlot.store (candidate, std::memory_order_release);
            return;
        }
    }
}

void Rebirth::nextGeneration()
{
    const int current = activeSlot.load (std::memory_order_acquire);
    for (int offset = 1; offset < kSlots; ++offset)
    {
        const int candidate = (current + offset) % kSlots;
        if (slots[(size_t) candidate].hasMaterial())
        {
            activeSlot.store (candidate, std::memory_order_release);
            return;
        }
    }
}

void Rebirth::pushBlock (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    auto& slot = slots[(size_t) captureSlot.load (std::memory_order_acquire)];
    if (! slot.isCapturing())
        return;

    slot.pushBlock (buffer, startSample, numSamples);

    if (! slot.isCapturing() && slot.hasMaterial())
    {
        activeSlot.store (captureSlot.load (std::memory_order_acquire), std::memory_order_release);
        generation.fetch_add (1, std::memory_order_release);
    }
}

void Rebirth::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                       float mix, float pitchSemitones, bool reverse)
{
    if (numSamples <= 0)
        return;

    const int gen = generation.load (std::memory_order_acquire);
    if (gen != lastSeenGeneration)
    {
        lastSeenGeneration = gen;
        playPosition = 0.0;
    }

    const auto& slot = slots[(size_t) activeSlot.load (std::memory_order_acquire)];
    const int length = slot.getCapturedLength();
    const bool audible = hasMaterial() && mix > 0.0001f;

    const float target = audible ? juce::jlimit (0.0f, 1.0f, mix) : 0.0f;
    const float coeff = 1.0f - std::exp (-1.0f / (0.02f * (float) sampleRate));

    if (! audible && smoothedMix <= 0.0001f)
    {
        smoothedMix = 0.0f;
        return;
    }

    if (length <= 1)
        return;

    const double ratio = std::pow (2.0, (double) pitchSemitones / 12.0);
    const double increment = ratio * (reverse ? -1.0 : 1.0);

    auto* left = buffer.getWritePointer (0, startSample);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, startSample) : left;
    const float targetMix = target;

    for (int i = 0; i < numSamples; ++i)
    {
        smoothedMix += (targetMix - smoothedMix) * coeff;

        const float sL = slot.readSample (0, playPosition);
        const float sR = slot.readSample (1, playPosition);

        left[i] += sL * smoothedMix;
        if (right != left)
            right[i] += sR * smoothedMix;

        playPosition += increment;
        if (playPosition >= (double) length)
            playPosition -= (double) length;
        else if (playPosition < 0.0)
            playPosition += (double) length;
    }
}

bool Rebirth::isCapturing() const
{
    return slots[(size_t) captureSlot.load (std::memory_order_acquire)].isCapturing();
}

float Rebirth::getProgress() const
{
    return slots[(size_t) captureSlot.load (std::memory_order_acquire)].getProgress();
}

bool Rebirth::hasMaterial() const
{
    return slots[(size_t) activeSlot.load (std::memory_order_acquire)].hasMaterial();
}

int Rebirth::getCapturedLength() const
{
    return slots[(size_t) activeSlot.load (std::memory_order_acquire)].getCapturedLength();
}

int Rebirth::getGeneration() const
{
    return generation.load (std::memory_order_acquire);
}

int Rebirth::getActiveSlot() const
{
    return activeSlot.load (std::memory_order_acquire);
}

void Rebirth::copyActiveTo (std::vector<float>& left, std::vector<float>& right, int& length) const
{
    slots[(size_t) activeSlot.load (std::memory_order_acquire)].copyTo (left, right, length);
}

void Rebirth::loadGeneration (const std::vector<float>& left, const std::vector<float>& right,
                              double sourceSampleRate)
{
    const int slot = (activeSlot.load (std::memory_order_acquire) + 1) % kSlots;
    slots[(size_t) slot].loadMaterial (left, right, sourceSampleRate);
    if (slots[(size_t) slot].hasMaterial())
    {
        activeSlot.store (slot, std::memory_order_release);
        generation.fetch_add (1, std::memory_order_release);
    }
}
} // namespace acna
