#pragma once

#include <algorithm>
#include <cmath>

namespace acna
{
/**
    Small ADSR envelope with a linear attack and exponential-feeling decay and
    release. Deliberately allocation-free and deterministic for tests.
*/
class AdsrEnvelope
{
public:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : 48000.0;
        calculateCoefficients();
        reset();
    }

    void setParameters (float attackSeconds, float decaySeconds, float sustainLevel, float releaseSeconds) noexcept
    {
        attack = attackSeconds;
        decay = decaySeconds;
        sustain = sustainLevel;
        release = releaseSeconds;
        calculateCoefficients();
    }

    void reset() noexcept
    {
        stage = Stage::Idle;
        level = 0.0f;
        releaseStart = 0.0f;
    }

    void noteOn() noexcept
    {
        stage = Stage::Attack;
        // Keep the current level when retriggering so fast trills do not click.
        if (level < 0.0f || level > 1.0f)
            level = 0.0f;
    }

    void noteOff() noexcept
    {
        if (stage != Stage::Idle)
        {
            stage = Stage::Release;
            releaseStart = level;
        }
    }

    bool isActive() const noexcept { return stage != Stage::Idle; }
    float getLevel() const noexcept { return level; }
    Stage getStage() const noexcept { return stage; }

    float next() noexcept
    {
        switch (stage)
        {
            case Stage::Idle:
                return 0.0f;

            case Stage::Attack:
                level += attackInc;
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::Decay;
                }
                break;

            case Stage::Decay:
                level += (sustain - level) * decayCoeff;
                if (std::abs (level - sustain) < 0.0005f)
                {
                    level = sustain;
                    stage = Stage::Sustain;
                }
                break;

            case Stage::Sustain:
                level = sustain;
                break;

            case Stage::Release:
                level += (0.0f - level) * releaseCoeff;
                if (level < 0.0001f)
                {
                    level = 0.0f;
                    stage = Stage::Idle;
                }
                break;
        }

        return level;
    }

private:
    void calculateCoefficients() noexcept
    {
        const float sr = (float) sampleRate;
        attackInc = 1.0f / std::max (1.0f, attack * sr);
        decayCoeff = 1.0f - std::exp (-1.0f / std::max (1.0f, decay * sr * 0.35f));
        releaseCoeff = 1.0f - std::exp (-1.0f / std::max (1.0f, release * sr * 0.35f));
    }

    double sampleRate = 48000.0;
    float attack = 0.005f, decay = 0.4f, sustain = 0.8f, release = 0.3f;
    float attackInc = 0.001f, decayCoeff = 0.01f, releaseCoeff = 0.01f;
    float level = 0.0f, releaseStart = 0.0f;
    Stage stage = Stage::Idle;
};
} // namespace acna
