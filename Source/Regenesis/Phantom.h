#pragma once

#include <array>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <memory>
#include <vector>

namespace acna
{
/**
    PHANTOM (Phase 0): spectral freeze by additive resynthesis.

    A short FFT analysis frame is reduced to its strongest partials when the
    freeze is engaged. The partials are then resynthesised continuously, so
    the frozen material is genuinely spectral rather than a looped buffer.
    The effect is a wet send: the dry signal is never delayed.
*/
class Phantom
{
public:
    void prepare (double sampleRate);
    void reset();

    void process (juce::AudioBuffer<float>& buffer, int startSample, int numSamples,
                  bool freeze, float mix);

    int getNumPartials() const noexcept { return numPartials; }
    bool isFrozenSounding() const noexcept { return fade > 0.001f; }

private:
    static constexpr int kFftOrder = 11;
    static constexpr int kFftSize = 1 << kFftOrder;
    static constexpr int kMaxPartials = 48;

    struct Partial
    {
        float frequency = 0.0f;
        float amplitude = 0.0f;
        float phase = 0.0f;
        float phaseIncrement = 0.0f;
        float drift = 0.0f;
    };

    void analyseFrame();

    double sampleRate = 48000.0;
    std::unique_ptr<juce::dsp::FFT> fft;
    std::vector<float> window;
    std::vector<float> analysis;
    std::array<float, kFftSize * 2> fftData {};
    std::array<Partial, kMaxPartials> partials {};
    int numPartials = 0;
    int analysisFill = 0;
    float fade = 0.0f;
    unsigned int rngState = 0x6d2b79f5u;
};
} // namespace acna
