#include "Wavetable.h"
#include "Smoothing.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace acna
{
namespace
{
constexpr float kTwoPi = 6.28318530717958647692f;

float frameSample (const std::vector<float>& frame, int size, float phase) noexcept
{
    phase -= std::floor (phase);
    const float pos = phase * (float) size;
    const int i0 = (int) pos & (size - 1);
    const float frac = pos - std::floor (pos);
    const float a = frame[(size_t) i0];
    const float b = frame[(size_t) (i0 + 1)];
    return a + (b - a) * frac;
}
} // namespace

float Wavetable::sampleFrame (const float* frame, float phase) noexcept
{
    if (! std::isfinite (phase))
        phase = 0.0f;
    phase -= std::floor (phase);
    const float pos = phase * (float) kSize;
    const int i0 = (int) pos & (kSize - 1);
    const float frac = pos - std::floor (pos);
    const float a = frame[i0];
    const float b = frame[i0 + 1];
    return a + (b - a) * frac;
}

Wavetable Wavetable::createFactory (int numFrames)
{
    numFrames = std::clamp (numFrames, 2, 32);

    Wavetable table;
    std::vector<std::vector<float>> frames ((size_t) numFrames, std::vector<float> (kSize + 1, 0.0f));

    constexpr int numHarmonics = 64;

    for (int f = 0; f < numFrames; ++f)
    {
        const float t = numFrames > 1 ? (float) f / (float) (numFrames - 1) : 0.0f;
        auto& frame = frames[(size_t) f];

        // A shifting formant over a saw-like harmonic series. Brighter and
        // more formant-heavy towards the end of the table.
        const float formantCentre = 2.0f + 22.0f * t;
        const float formantWidth = 2.9f + 5.0f * t;
        const float tilt = 1.15f - 0.55f * t;

        for (int h = 1; h <= numHarmonics; ++h)
        {
            const float hf = (float) h;
            const float saw = 1.0f / std::pow (hf, tilt);
            const float d = (hf - formantCentre) / formantWidth;
            const float formant = std::exp (-0.5f * d * d);
            const float amp = saw * (0.18f + 1.65f * formant);

            // Deterministic phase scatter keeps the table dense and avoids a
            // single huge transient when morphing quickly.
            const float phase = kTwoPi * hashToBipolar ((unsigned int) (h * 2654435761u + f * 40503u));

            for (int i = 0; i < kSize; ++i)
            {
                const float p = (float) i / (float) kSize;
                frame[(size_t) i] += amp * std::sin (kTwoPi * hf * p + phase);
            }
        }

        // Remove DC and normalise each frame.
        float mean = 0.0f;
        for (int i = 0; i < kSize; ++i)
            mean += frame[(size_t) i];
        mean /= (float) kSize;

        float peak = 0.0f;
        for (int i = 0; i < kSize; ++i)
        {
            frame[(size_t) i] -= mean;
            peak = std::max (peak, std::abs (frame[(size_t) i]));
        }

        if (peak > 1.0e-6f)
        {
            const float gain = 0.98f / peak;
            for (int i = 0; i < kSize; ++i)
                frame[(size_t) i] *= gain;
        }

        frame[(size_t) kSize] = frame[0];
    }

    table.setFrames (std::move (frames));
    return table;
}

void Wavetable::setFrames (std::vector<std::vector<float>> frames)
{
    numFrames = (int) frames.size();
    data.assign ((size_t) numFrames * (size_t) (kSize + 1), 0.0f);

    for (int f = 0; f < numFrames; ++f)
    {
        const auto& src = frames[(size_t) f];
        float* dst = data.data() + (size_t) f * (kSize + 1);

        if (! src.empty())
        {
            for (int i = 0; i < kSize; ++i)
            {
                const float pos = (float) i * (float) src.size() / (float) kSize;
                const int j0 = (int) pos % (int) src.size();
                const int j1 = (j0 + 1) % (int) src.size();
                const float frac = pos - std::floor (pos);
                dst[i] = src[(size_t) j0] + (src[(size_t) j1] - src[(size_t) j0]) * frac;
            }
            dst[kSize] = dst[0];
        }
    }
}

float Wavetable::sample (float framePosition, float phase) const noexcept
{
    if (numFrames <= 0 || data.empty())
        return 0.0f;

    if (! std::isfinite (framePosition))
        framePosition = 0.0f;
    if (! std::isfinite (phase))
        phase = 0.0f;

    framePosition = framePosition < 0.0f ? 0.0f : (framePosition > 1.0f ? 1.0f : framePosition);
    const float framePos = framePosition * (float) (numFrames - 1);
    const int f0 = std::min ((int) framePos, numFrames - 1);
    const int f1 = std::min (f0 + 1, numFrames - 1);
    const float frameFrac = framePos - (float) f0;

    const float* a = data.data() + (size_t) f0 * (kSize + 1);
    const float* b = data.data() + (size_t) f1 * (kSize + 1);

    const float s0 = sampleFrame (a, phase);
    if (f0 == f1 || frameFrac <= 0.0f)
        return s0;

    const float s1 = sampleFrame (b, phase);
    return s0 + (s1 - s0) * frameFrac;
}

const float* Wavetable::getFrameData (int frame) const noexcept
{
    if (frame < 0 || frame >= numFrames || data.empty())
        return nullptr;
    return data.data() + (size_t) frame * (kSize + 1);
}
} // namespace acna
