#include "Phantom.h"

#include <algorithm>
#include <cmath>

namespace acna
{
namespace
{
constexpr float kTwoPi = 6.28318530717958647692f;

float nextBipolar (unsigned int& state) noexcept
{
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (float) (state & 0x00ffffffu) / 8388607.5f - 1.0f;
}
} // namespace

void Phantom::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    fft = std::make_unique<juce::dsp::FFT> (kFftOrder);
    window.resize ((size_t) kFftSize);
    analysis.assign ((size_t) kFftSize, 0.0f);
    fftData.fill (0.0f);

    for (int i = 0; i < kFftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (kTwoPi * (float) i / (float) (kFftSize - 1));

    reset();
}

void Phantom::reset()
{
    partials.fill (Partial {});
    numPartials = 0;
    analysisFill = 0;
    fade = 0.0f;
    analysis.assign ((size_t) kFftSize, 0.0f);
    fftData.fill (0.0f);
    rngState = 0x6d2b79f5u;
}

void Phantom::analyseFrame()
{
    if (! fft)
        return;

    for (int i = 0; i < kFftSize; ++i)
        fftData[(size_t) i] = analysis[(size_t) i] * window[(size_t) i];

    std::fill (fftData.begin() + kFftSize, fftData.end(), 0.0f);

    fft->performFrequencyOnlyForwardTransform (fftData.data(), true);

    constexpr int numBins = kFftSize / 2;
    float maxMagnitude = 0.0f;
    for (int bin = 1; bin < numBins; ++bin)
        maxMagnitude = std::max (maxMagnitude, fftData[(size_t) bin]);

    if (maxMagnitude < 1.0e-5f)
    {
        numPartials = 0;
        return;
    }

    const float threshold = maxMagnitude * 0.012f;
    std::array<Partial, kMaxPartials> found {};
    int count = 0;
    float smallest = maxMagnitude;

    for (int bin = 2; bin < numBins - 1; ++bin)
    {
        const float mag = fftData[(size_t) bin];
        if (mag < threshold)
            continue;
        if (mag <= fftData[(size_t) bin - 1] || mag < fftData[(size_t) bin + 1])
            continue;

        Partial p;
        p.frequency = (float) bin * (float) sampleRate / (float) kFftSize;
        p.amplitude = mag / ((float) kFftSize * 0.5f);
        p.phase = nextBipolar (rngState) * 3.14159265f;
        p.drift = 1.0f + nextBipolar (rngState) * 0.0009f;
        p.phaseIncrement = kTwoPi * p.frequency / (float) sampleRate;

        if (count < kMaxPartials)
        {
            found[(size_t) count++] = p;
            if (count == kMaxPartials)
            {
                smallest = maxMagnitude;
                for (int i = 0; i < count; ++i)
                    smallest = std::min (smallest, found[(size_t) i].amplitude);
            }
        }
        else if (p.amplitude > smallest)
        {
            int weakest = 0;
            for (int i = 1; i < count; ++i)
                if (found[(size_t) i].amplitude < found[(size_t) weakest].amplitude)
                    weakest = i;

            found[(size_t) weakest] = p;
            smallest = maxMagnitude;
            for (int i = 0; i < count; ++i)
                smallest = std::min (smallest, found[(size_t) i].amplitude);
        }
    }

    if (count <= 0)
    {
        numPartials = 0;
        return;
    }

    // Scale so a dense frozen spectrum stays roughly at unity before mixing.
    const float scale = 0.85f / std::sqrt ((float) count);
    partials = found;
    numPartials = count;
    for (int i = 0; i < numPartials; ++i)
        partials[(size_t) i].amplitude *= scale;
}

void Phantom::process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                       bool freeze, float mix)
{
    if (numSamples <= 0)
        return;

    const int channels = juce::jmin (2, buffer.getNumChannels());
    if (channels <= 0)
        return;

    auto* left = buffer.getWritePointer (0, startSample);
    auto* right = channels > 1 ? buffer.getWritePointer (1, startSample) : left;

    // Analysis pass reads the dry signal before any wet is added.
    for (int i = 0; i < numSamples; ++i)
    {
        const float mono = channels > 1 ? 0.5f * (left[i] + right[i]) : left[i];
        analysis[(size_t) analysisFill++] = mono;

        if (analysisFill >= kFftSize)
        {
            if (! freeze)
                analyseFrame();
            analysisFill = 0;
        }
    }

    const float target = freeze ? 1.0f : 0.0f;
    if (std::abs (target - fade) < 1.0e-4f && fade <= 1.0e-4f)
        return;
    if (numPartials <= 0 || mix <= 0.0001f)
    {
        fade += (target - fade) * 0.02f;
        return;
    }

    const float fadeCoeff = 1.0f - std::exp (-1.0f / (0.035f * (float) sampleRate));

    for (int i = 0; i < numSamples; ++i)
    {
        fade += (target - fade) * fadeCoeff;

        float sumL = 0.0f;
        float sumR = 0.0f;

        for (int p = 0; p < numPartials; ++p)
        {
            auto& partial = partials[(size_t) p];
            const float s = std::sin (partial.phase) * partial.amplitude;
            sumL += s;
            sumR += std::sin (partial.phase + (float) p * 0.11f) * partial.amplitude;

            partial.phase += partial.phaseIncrement * partial.drift;
            if (partial.phase > kTwoPi)
                partial.phase -= kTwoPi;
        }

        const float wet = std::tanh (sumL * 1.25f) * fade * mix;
        const float wetR = std::tanh (sumR * 1.25f) * fade * mix;
        left[i] += wet;
        if (right != left)
            right[i] += wetR;
    }
}
} // namespace acna
