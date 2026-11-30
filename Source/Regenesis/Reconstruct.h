#pragma once

#include "DSP/Wavetable.h"

namespace acna
{
struct ReconstructResult
{
    Wavetable table;
    float detectedHz = 0.0f;
    float confidence = 0.0f;
    bool ok = false;
};

/**
    RECONSTRUCT: turns captured material into a playable multi-frame wavetable
    by locating a periodic region and extracting successive cycles.
*/
class Reconstruct
{
public:
    static ReconstructResult extract (const float* left, const float* right, int numSamples,
                                      double sampleRate, float targetHz, int numFrames);

    static float estimateFrequency (const float* mono, int numSamples, double sampleRate,
                                    float targetHz, float* confidenceOut = nullptr);
};
} // namespace acna
