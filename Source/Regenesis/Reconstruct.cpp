#include "Reconstruct.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace acna
{
namespace
{
float rmsOfWindow (const float* data, int start, int window) noexcept
{
    float sum = 0.0f;
    for (int i = 0; i < window; ++i)
    {
        const float v = data[start + i];
        sum += v * v;
    }
    return std::sqrt (sum / (float) window);
}

int wrapIndex (int index, int length) noexcept
{
    if (length <= 0)
        return 0;
    index %= length;
    return index < 0 ? index + length : index;
}
} // namespace

float Reconstruct::estimateFrequency (const float* mono, int numSamples, double sampleRate,
                                      float targetHz, float* confidenceOut)
{
    if (confidenceOut != nullptr)
        *confidenceOut = 0.0f;

    if (mono == nullptr || numSamples < 256 || sampleRate <= 0.0)
        return targetHz;

    const int window = std::min (4096, numSamples / 2);
    if (window < 128)
        return targetHz;

    // Pick the strongest region.
    int bestStart = 0;
    float bestRms = -1.0f;
    for (int start = 0; start + window < numSamples; start += std::max (256, window / 4))
    {
        const float rms = rmsOfWindow (mono, bestStart, window);
        if (rms > bestRms)
        {
            bestRms = rms;
            bestStart = start;
        }
    }

    if (bestRms < 1.0e-6f)
        return targetHz;

    targetHz = std::clamp (targetHz, 20.0f, (float) sampleRate / 40.0f);
    float bestLag = (float) sampleRate / targetHz;
    const float minLag = std::max (16.0f, (float) sampleRate / (targetHz * 1.35f));
    const float maxLag = std::min ((float) (window / 2), (float) sampleRate / (targetHz / 1.35f));

    float bestCorrelation = -2.0f;
    float bestRefinedLag = bestLag;

    for (float lag = minLag; lag <= maxLag; lag += 0.25f)
    {
        const int base = (int) lag;
        float dot = 0.0f, energyA = 0.0f, energyB = 0.0f;

        for (int i = 0; i + base + 2 < window; ++i)
        {
            const float a = mono[bestStart + i];
            const float b = mono[bestStart + i + base];
            dot += a * b;
            energyA += a * a;
            energyB += b * b;
        }

        const float denom = std::sqrt (energyA * energyB);
        if (denom < 1.0e-9f)
            continue;

        const float correlation = dot / denom;
        if (correlation > bestCorrelation)
        {
            bestCorrelation = correlation;
            bestRefinedLag = lag;
        }
    }

    if (confidenceOut != nullptr)
        *confidenceOut = std::max (0.0f, bestCorrelation);

    if (bestCorrelation < 0.15f)
        return targetHz;

    return (float) sampleRate / std::max (1.0f, bestRefinedLag);
}

ReconstructResult Reconstruct::extract (const float* left, const float* right, int numSamples,
                                        double sampleRate, float targetHz, int numFrames)
{
    ReconstructResult result;
    numFrames = std::clamp (numFrames, 1, 16);

    if (left == nullptr || numSamples < 512 || sampleRate <= 0.0)
        return result;

    std::vector<float> mono ((size_t) numSamples, 0.0f);
    for (int i = 0; i < numSamples; ++i)
    {
        const float r = right != nullptr ? right[i] : left[i];
        mono[(size_t) i] = 0.5f * (left[i] + r);
    }

    float confidence = 0.0f;
    const float detected = estimateFrequency (mono.data(), numSamples, sampleRate, targetHz, &confidence);
    result.detectedHz = detected;
    result.confidence = confidence;

    if (! std::isfinite (detected) || detected <= 0.0f)
        return result;

    const float period = (float) sampleRate / detected;
    if (period < 8.0f || period >= (float) numSamples * 0.5f)
        return result;

    // Start at the strongest region, roughly one period in.
    int bestStart = 0;
    {
        const int window = std::min (4096, numSamples / 2);
        float bestRms = -1.0f;
        for (int start = 0; start + window < numSamples; start += std::max (256, window / 4))
        {
            const float rms = rmsOfWindow (mono.data(), start, window);
            if (rms > bestRms)
            {
                bestRms = rms;
                bestStart = start;
            }
        }
    }

    std::vector<std::vector<float>> frames ((size_t) numFrames, std::vector<float> (Wavetable::kSize, 0.0f));

    for (int f = 0; f < numFrames; ++f)
    {
        const int cycleStart = wrapIndex (bestStart + (int) ((float) f * period), numSamples);
        auto& frame = frames[(size_t) f];

        for (int i = 0; i < Wavetable::kSize; ++i)
        {
            const float phase = (float) i / (float) Wavetable::kSize;
            const float pos = (float) cycleStart + phase * period;
            const int i0 = wrapIndex ((int) pos, numSamples);
            const int i1 = wrapIndex (i0 + 1, numSamples);
            const float frac = pos - std::floor (pos);
            frame[(size_t) i] = mono[(size_t) i0] + (mono[(size_t) i1] - mono[(size_t) i0]) * frac;
        }

        float mean = 0.0f;
        for (float v : frame)
            mean += v;
        mean /= (float) frame.size();

        float peak = 0.0f;
        for (auto& v : frame)
        {
            v -= mean;
            peak = std::max (peak, std::abs (v));
        }

        if (peak > 1.0e-6f)
        {
            const float gain = 0.95f / peak;
            for (auto& v : frame)
                v *= gain;
        }

        for (int i = 0; i < 8; ++i)
        {
            const float t = (float) i / 8.0f;
            frame[(size_t) i] = frame[(size_t) i] * t + frame[(size_t) (Wavetable::kSize - 8 + i)] * (1.0f - t);
        }
    }

    result.table.setFrames (std::move (frames));
    result.ok = result.table.isValid() && confidence > 0.1f;
    return result;
}
} // namespace acna
