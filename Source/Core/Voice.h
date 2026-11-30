#pragma once

#include "Core/EngineBase.h"
#include "Core/PitchBus.h"
#include "Core/RoutingTable.h"
#include "Core/VoiceSettings.h"
#include "DSP/Envelope.h"
#include "Engines/AbyssEngine.h"
#include "Engines/FractureEngine.h"
#include "Engines/MutantEngine.h"
#include "Engines/ParasiteEngine.h"
#include "Engines/VoidEngine.h"
#include "Subcore/SubVoice.h"

#include <juce_audio_basics/juce_audio_basics.h>

namespace acna
{
/**
    One polyphonic voice: ABYSS + FRACTURE + an independent SUBCORE instance.

    Pitch is always read from the central PitchBus slot, never inferred from
    the rendered audio.
*/
class Voice
{
public:
    void prepare (double sampleRate, int maximumBlockSize, int slotIndex, PitchBus* bus);
    void reset();

    void start (int midiNote, float velocity, bool legato, const VoiceSettings& settings);
    void release();
    void releaseSub();
    void kill();

    void render (juce::AudioBuffer<float>& output, int startSample, int numSamples,
                 const VoiceSettings& settings, const RoutingTable& routing, bool includeSub);

    bool isActive() const noexcept;
    bool isGateOpen() const noexcept { return gate; }
    int getNote() const noexcept { return note; }
    int getSlotIndex() const noexcept { return slot; }
    juce::uint64 getStartOrder() const noexcept { return startOrder; }
    void setStartOrder (juce::uint64 order) noexcept { startOrder = order; }
    float getEnvelopeLevel() const noexcept { return ampEnvelope.getLevel(); }

private:
    AbyssEngine abyss;
    FractureEngine fracture;
    MutantEngine mutant;
    ParasiteEngine parasite;
    VoidEngine voidEngine;
    SubVoice sub;
    AdsrEnvelope ampEnvelope;

    juce::AudioBuffer<float> abyssBuffer;
    juce::AudioBuffer<float> fractureBuffer;
    juce::AudioBuffer<float> mutantBuffer;
    juce::AudioBuffer<float> parasiteBuffer;
    juce::AudioBuffer<float> voidBuffer;
    juce::AudioBuffer<float> routedBuffer;
    juce::AudioBuffer<float> modBuffer;
    juce::AudioBuffer<float> fmFractureBuffer;
    juce::AudioBuffer<float> subBuffer;

    juce::AudioBuffer<float> prevAbyss;
    juce::AudioBuffer<float> prevFracture;
    juce::AudioBuffer<float> prevMutant;
    juce::AudioBuffer<float> prevParasite;
    juce::AudioBuffer<float> prevVoid;
    juce::AudioBuffer<float> prevSub;

    struct History
    {
        std::array<juce::AudioBuffer<float>, 4> blocks;

        void prepare (int numSamples)
        {
            for (auto& block : blocks)
            {
                block.setSize (2, juce::jmax (1, numSamples), false, false, true);
                block.clear();
            }
        }

        void clear()
        {
            for (auto& block : blocks)
                if (block.getNumSamples() > 0)
                    block.clear();
        }

        void push (const juce::AudioBuffer<float>& source, int numSamples)
        {
            for (int i = 3; i > 0; --i)
            {
                blocks[(size_t) i].copyFrom (0, 0, blocks[(size_t) i - 1], 0, 0, numSamples);
                blocks[(size_t) i].copyFrom (1, 0, blocks[(size_t) i - 1], 1, 0, numSamples);
            }

            blocks[0].copyFrom (0, 0, source, 0, 0, numSamples);
            blocks[0].copyFrom (1, 0, source, 1, 0, numSamples);
        }

        const juce::AudioBuffer<float>& at (int delayBlocks) const
        {
            return blocks[(size_t) juce::jlimit (1, 4, delayBlocks) - 1];
        }
    };

    History abyssHistory;
    History fractureHistory;
    History mutantHistory;
    History parasiteHistory;
    History voidHistory;
    History subHistory;

    juce::AudioBuffer<float> inAbyss;
    juce::AudioBuffer<float> inFracture;
    juce::AudioBuffer<float> inMutant;
    juce::AudioBuffer<float> inParasite;
    juce::AudioBuffer<float> inVoid;

    PitchBus* pitchBus = nullptr;
    double sampleRate = 44100.0;
    int slot = 0;
    int note = 60;
    float velocity = 1.0f;
    float currentMidiNote = 60.0f;
    bool gate = false;
    juce::uint64 startOrder = 0;

    int lastSubWave = -999;
    int lastSubOctave = -999;
    bool lastSubFollowPitch = true;
    bool lastSubFollowGate = true;
    bool lastSubFollowBend = true;
    float lastSubPitchOffset = -999.0f;
};
} // namespace acna
