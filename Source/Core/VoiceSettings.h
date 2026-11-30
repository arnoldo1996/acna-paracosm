#pragma once

#include "DSP/Wavetable.h"

namespace acna
{
/** Everything a Voice needs for one block, already shaped by modulation. */
struct VoiceSettings
{
    // ABYSS
    float abyssFrame = 0.3f;
    float abyssFold = 0.12f;
    float abyssDetune = 9.0f;
    float abyssCutoff = 9000.0f;
    float abyssRes = 0.9f;
    float abyssPitch = 0.0f;
    float abyssLevel = 0.65f;
    bool useCapturedTable = false;

    // FRACTURE
    float fractureRatio = 2.0f;
    float fractureIndex = 2.5f;
    float fractureFeedback = 0.12f;
    float fractureFold = 0.15f;
    float fractureCutoff = 6000.0f;
    float fractureRes = 0.8f;
    float fracturePitch = 0.0f;
    float fractureLevel = 0.35f;

    // MUTANT
    float mutantLevel = 0.0f;
    float mutantDetune = 12.0f;
    float mutantCutoff = 2500.0f;
    float mutantRes = 1.2f;
    float mutantPitch = 0.0f;
    float mutantDrive = 0.15f;
    float mutantSync = 0.0f;
    float mutantRing = 0.1f;
    int mutantStack = 3;
    int mutantWave = 0;

    // PARASITE
    float parasiteLevel = 0.0f;
    float parasiteFeedback = 0.8f;
    float parasiteRatio = 1.5f;
    float parasiteCutoff = 3000.0f;
    float parasiteSelfMod = 0.15f;
    float parasitePitch = 0.0f;

    // VOID
    float voidLevel = 0.0f;
    float voidBits = 8.0f;
    float voidDownsample = 4.0f;
    float voidNoise = 0.5f;
    float voidCutoff = 8000.0f;
    float voidPitch = 0.0f;
    int voidAlgorithm = 0;

    // Shared amplitude envelope
    float ampAttack = 0.005f;
    float ampDecay = 0.35f;
    float ampSustain = 0.8f;
    float ampRelease = 0.3f;

    // Voice pitch glide
    float glideTime = 0.03f;

    // SUBCORE
    int subWave = 0;
    int subOctave = -1;
    float subLevel = 0.55f;
    float subPitchOffset = 0.0f;
    float subGlide = 0.04f;
    float subDrive = 0.1f;
    float subBendRange = 2.0f;
    bool subFollowPitch = true;
    bool subFollowGate = true;
    bool subFollowBend = true;
    bool subPhaseReset = true;
    bool subMono = true;
    float subAttack = 0.004f;
    float subDecay = 0.5f;
    float subSustain = 0.9f;
    float subRelease = 0.25f;

    // Matrix (Phase 0 constrained subset)
    float abyssToFracture = 0.0f;
    float fractureToAbyssFm = 0.0f;
    float routeFeedback = 0.0f;

    const Wavetable* factoryTable = nullptr;
    const Wavetable* capturedTable = nullptr;

    const Wavetable* getActiveTable() const noexcept
    {
        if (useCapturedTable && capturedTable != nullptr && capturedTable->isValid())
            return capturedTable;
        return factoryTable;
    }
};
} // namespace acna
