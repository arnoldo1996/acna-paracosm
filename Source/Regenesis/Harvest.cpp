#include "Harvest.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace acna
{
void Harvest::prepare (double newSampleRate, double maximumSeconds)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    maximumLength = juce::jmax (64, (int) std::ceil (maximumSeconds * sampleRate));
    storage.setSize (2, maximumLength, false, false, true);
    storage.clear();
    reset();
}

void Harvest::reset()
{
    capturing.store (false, std::memory_order_release);
    capturedLength.store (0, std::memory_order_release);
    writePosition.store (0, std::memory_order_relaxed);
    targetLength.store (0, std::memory_order_relaxed);
}

void Harvest::beginCapture (int source, double seconds)
{
    const int requested = (int) std::ceil (juce::jlimit (0.05, (double) maximumLength / sampleRate, seconds) * sampleRate);
    targetLength.store (juce::jlimit (64, maximumLength, requested), std::memory_order_relaxed);
    writePosition.store (0, std::memory_order_relaxed);
    captureSource.store (source, std::memory_order_relaxed);
    capturedLength.store (0, std::memory_order_release);
    capturing.store (true, std::memory_order_release);
}

void Harvest::pushBlock (const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
{
    if (! capturing.load (std::memory_order_acquire) || storage.getNumSamples() == 0)
        return;

    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (channels <= 0)
        return;

    const auto* srcL = buffer.getReadPointer (0, startSample);
    const auto* srcR = channels > 1 ? buffer.getReadPointer (1, startSample) : srcL;
    auto* dstL = storage.getWritePointer (0);
    auto* dstR = storage.getWritePointer (1);

    int write = writePosition.load (std::memory_order_relaxed);
    const int target = targetLength.load (std::memory_order_relaxed);
    int remaining = juce::jmin (numSamples, target - write);
    if (remaining <= 0)
    {
        capturing.store (false, std::memory_order_release);
        return;
    }

    for (int i = 0; i < remaining; ++i)
    {
        dstL[write] = srcL[i];
        dstR[write] = srcR[i];
        ++write;
    }

    writePosition.store (write, std::memory_order_release);
    capturedLength.store (write, std::memory_order_release);

    if (write >= target)
        capturing.store (false, std::memory_order_release);
}

float Harvest::getProgress() const noexcept
{
    const int target = targetLength.load (std::memory_order_relaxed);
    if (target <= 0)
        return 0.0f;
    return juce::jlimit (0.0f, 1.0f, (float) writePosition.load (std::memory_order_acquire) / (float) target);
}

float Harvest::readSample (int channel, double position) const noexcept
{
    const int length = capturedLength.load (std::memory_order_acquire);
    if (length <= 1 || storage.getNumSamples() == 0 || ! std::isfinite (position))
        return 0.0f;

    if (position < 0.0 || position >= (double) length)
        position = std::fmod (position, (double) length);
    if (position < 0.0)
        position += (double) length;

    const int i0 = (int) position;
    const int i1 = (i0 + 1) % length;
    const float frac = (float) (position - (double) i0);

    const int ch = juce::jlimit (0, 1, channel);
    const auto* data = storage.getReadPointer (ch);
    return data[i0] + (data[i1] - data[i0]) * frac;
}

void Harvest::copyTo (std::vector<float>& left, std::vector<float>& right, int& length) const
{
    length = capturedLength.load (std::memory_order_acquire);
    left.assign ((size_t) juce::jmax (0, length), 0.0f);
    right.assign ((size_t) juce::jmax (0, length), 0.0f);

    if (length <= 0 || storage.getNumSamples() == 0)
        return;

    const auto* l = storage.getReadPointer (0);
    const auto* r = storage.getReadPointer (1);
    std::copy (l, l + length, left.begin());
    std::copy (r, r + length, right.begin());
}

void Harvest::loadMaterial (const std::vector<float>& left, const std::vector<float>& right,
                            double sourceSampleRate)
{
    capturing.store (false, std::memory_order_release);

    const int sourceLength = (int) juce::jmin (left.size(), right.size());
    if (sourceLength <= 1 || storage.getNumSamples() == 0)
    {
        reset();
        return;
    }

    const double sourceRate = sourceSampleRate > 0.0 ? sourceSampleRate : sampleRate;
    const int target = juce::jlimit (2, maximumLength,
                                     (int) std::round ((double) sourceLength * sampleRate / sourceRate));

    auto* dstL = storage.getWritePointer (0);
    auto* dstR = storage.getWritePointer (1);

    for (int i = 0; i < target; ++i)
    {
        const double position = (double) i * sourceRate / sampleRate;
        const int i0 = juce::jlimit (0, sourceLength - 1, (int) position);
        const int i1 = juce::jmin (sourceLength - 1, i0 + 1);
        const float frac = (float) (position - std::floor (position));

        dstL[i] = left[(size_t) i0] + (left[(size_t) i1] - left[(size_t) i0]) * frac;
        dstR[i] = right[(size_t) i0] + (right[(size_t) i1] - right[(size_t) i0]) * frac;
    }

    targetLength.store (target, std::memory_order_relaxed);
    writePosition.store (target, std::memory_order_relaxed);
    capturedLength.store (target, std::memory_order_release);
}

juce::uint64 Harvest::computeContentHash() const
{
    juce::uint64 hash = 1469598103934665603ull;
    const int length = capturedLength.load (std::memory_order_acquire);
    const auto* l = storage.getReadPointer (0);
    const auto* r = storage.getReadPointer (1);

    for (int i = 0; i < length; i += 8)
    {
        const float values[2] = { l[i], r[i] };
        for (float v : values)
        {
            juce::uint32 bits = 0;
            std::memcpy (&bits, &v, sizeof (bits));
            hash ^= (juce::uint64) bits;
            hash *= 1099511628211ull;
        }
    }

    return hash;
}
} // namespace acna
