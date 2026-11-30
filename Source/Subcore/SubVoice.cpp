#include "SubVoice.h"

#include <cmath>

namespace acna
{
namespace
{
constexpr float kTwoPi = 6.28318530717958647692f;

inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float saw (float phase, float inc) noexcept
{
    return 2.0f * phase - 1.0f - polyBlep (phase, inc);
}

inline float midiToHz (float note) noexcept
{
    return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f);
}
} // namespace

void SubVoice::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
    envelope.prepare (sampleRate);
    reeseFilter.prepare (sampleRate);
    reset();
}

void SubVoice::reset()
{
    currentNote = targetNote = baseNote;
    phase1 = phase2 = phase3 = 0.0f;
    impactTime = 0.0f;
    dcX1 = dcY1 = dcX1R = dcY1R = 0.0f;
    envelope.reset();
    reeseFilter.reset();
}

void SubVoice::setOctave (int newOctave) noexcept
{
    octave = newOctave;
    const float pitch = (followPitch ? baseNote : 60.0f) + 12.0f * (float) octave + pitchOffset;
    targetNote = pitch;
}

void SubVoice::setPitchOffset (float semitones) noexcept
{
    pitchOffset = semitones;
    const float pitch = (followPitch ? baseNote : 60.0f) + 12.0f * (float) octave + pitchOffset;
    targetNote = pitch;
}

void SubVoice::setFollow (bool pitch, bool gate, bool bend) noexcept
{
    followPitch = pitch;
    followGate = gate;
    followBend = bend;

    if (! followPitch)
        targetNote = 60.0f + 12.0f * (float) octave + pitchOffset;
}

void SubVoice::setEnvelope (float a, float d, float s, float r) noexcept
{
    envelope.setParameters (a, d, s, r);
}

void SubVoice::noteOn (int midiNote, float newVelocity, bool glideFromCurrent)
{
    baseNote = (float) midiNote;
    velocity = newVelocity;

    if (followPitch)
        targetNote = baseNote + 12.0f * (float) octave + pitchOffset;

    if (! glideFromCurrent || glideSeconds <= 0.0001f)
        currentNote = targetNote;

    impactTime = 0.0f;
    if (phaseReset)
    {
        phase1 = 0.0f;
        phase2 = 0.25f;
        phase3 = 0.0f;
        dcX1 = dcY1 = dcX1R = dcY1R = 0.0f;
    }

    envelope.noteOn();
}

void SubVoice::noteOff()
{
    if (followGate)
        envelope.noteOff();
}

void SubVoice::allNotesOff()
{
    envelope.noteOff();
}

float SubVoice::processDrive (float x) const noexcept
{
    const float amount = 1.0f + drive * 6.0f;
    const float norm = std::tanh (amount);
    return norm > 1.0e-6f ? std::tanh (x * amount) / norm : x;
}

float SubVoice::renderWave (float p, double& phaseIncRef)
{
    switch (waveform)
    {
        case 0: // Sine
            return std::sin (kTwoPi * p);

        case 1: // Triangle
            return 1.0f - 4.0f * std::abs (p - 0.5f);

        case 2: // Rounded
            return std::tanh (1.8f * std::sin (kTwoPi * p));

        case 3: // Harmonic
            return (std::sin (kTwoPi * p) + 0.32f * std::sin (2.0f * kTwoPi * p)
                    + 0.16f * std::sin (3.0f * kTwoPi * p))
                   * 0.675f;

        case 4: // Reese
        {
            const float inc = (float) phaseIncRef;
            const float a = saw (p, inc);
            const float b = saw (phase2, inc * 1.0016f);
            return reeseFilter.processLowPass (0.5f * (a + b));
        }

        case 5: // Impact
        {
            const float drop = 12.0f * std::exp (-impactTime / 0.055f);
            const float inc = (float) phaseIncRef * std::pow (2.0f, drop / 12.0f);
            phaseIncRef = inc;
            return std::sin (kTwoPi * p);
        }

        default:
            return std::sin (kTwoPi * p);
    }
}

void SubVoice::render (float* mono, int numSamples)
{
    render (mono, mono, numSamples, false);
}

void SubVoice::render (float* left, float* right, int numSamples, bool stereo)
{
    if (numSamples <= 0 || left == nullptr)
        return;

    const bool dual = stereo && right != nullptr && right != left;
    if (right == nullptr)
        right = left;

    const float glideCoeff = glideSeconds <= 0.0001f
                                 ? 1.0f
                                 : 1.0f - std::exp (-1.0f / (glideSeconds * (float) sampleRate));

    const float effectiveTarget = targetNote + (followBend ? bendNorm * bendRange : 0.0f);

    double phaseInc = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        currentNote += (effectiveTarget - currentNote) * glideCoeff;
        if (! std::isfinite (currentNote))
            currentNote = effectiveTarget;

        if ((i & 7) == 0)
        {
            const float hz = midiToHz (currentNote);
            phaseInc = (double) std::min (20000.0f, std::max (0.01f, hz)) / sampleRate;
            reeseFilter.set (std::min (800.0f, hz * 4.0f), 0.8f);
        }

        double incL = phaseInc;
        double incR = dual ? phaseInc * 1.002 : phaseInc;

        float sL = renderWave (phase1, incL);
        float sR = dual ? renderWave (phase3, incR) : sL;

        impactTime += 1.0f / (float) sampleRate;

        // One-pole DC blocker per channel.
        const float dcL = sL - dcX1 + 0.9985f * dcY1;
        dcX1 = sL;
        dcY1 = dcL;
        sL = dcL;

        if (dual)
        {
            const float dcR = sR - dcX1R + 0.9985f * dcY1R;
            dcX1R = sR;
            dcY1R = dcR;
            sR = dcR;
        }

        const float env = envelope.next() * velocity;
        sL = std::tanh (processDrive (sL) * env * 1.1f);
        if (dual)
            sR = std::tanh (processDrive (sR) * env * 1.1f);
        else
            sR = sL;

        if (! std::isfinite (sL) || ! std::isfinite (sR))
        {
            sL = sR = 0.0f;
            envelope.reset();
        }

        left[i] = sL;
        right[i] = sR;

        phase1 += (float) incL;
        phase2 += (float) phaseInc * 1.0016f;
        if (dual)
            phase3 += (float) incR;
        else
            phase3 = phase1;

        if (phase1 >= 1.0f) phase1 -= 1.0f;
        if (phase2 >= 1.0f) phase2 -= 1.0f;
        if (phase3 >= 1.0f) phase3 -= 1.0f;
    }
}
} // namespace acna
