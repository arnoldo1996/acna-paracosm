#include "MSEG.h"

#include <algorithm>
#include <cmath>

namespace acna
{
void Mseg::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    reset();
}

void Mseg::reset() noexcept
{
    phase = 0.0f;
    value = points[0];
}

void Mseg::setPoints (const float* newPoints, int count) noexcept
{
    if (newPoints == nullptr || count <= 0)
        return;

    for (int i = 0; i < kNumPoints; ++i)
    {
        const float pos = (float) i * (float) (count - 1) / (float) (kNumPoints - 1);
        const int i0 = std::min ((int) pos, count - 1);
        const int i1 = std::min (i0 + 1, count - 1);
        const float frac = pos - (float) i0;
        points[i] = newPoints[i0] + (newPoints[i1] - newPoints[i0]) * frac;
    }
}

float Mseg::evaluate (float p) const noexcept
{
    p -= std::floor (p);
    const float pos = p * (float) (kNumPoints - 1);
    const int i0 = std::min ((int) pos, kNumPoints - 1);
    const int i1 = std::min (i0 + 1, kNumPoints - 1);
    const float frac = pos - (float) i0;
    return points[i0] + (points[i1] - points[i0]) * frac;
}

float Mseg::render (int numSamples) noexcept
{
    phase += rateHz * (float) numSamples / (float) sampleRate;
    phase -= std::floor (phase);
    value = evaluate (phase);
    return value * depth;
}
} // namespace acna
