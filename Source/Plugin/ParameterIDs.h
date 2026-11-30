#pragma once

namespace acna::param
{
// Global / voice
inline constexpr const char* voiceMode = "voiceMode";
inline constexpr const char* glideTime = "glideTime";
inline constexpr const char* ampAttack = "ampAttack";
inline constexpr const char* ampDecay = "ampDecay";
inline constexpr const char* ampSustain = "ampSustain";
inline constexpr const char* ampRelease = "ampRelease";

// ABYSS
inline constexpr const char* abyssFrame = "abyssFrame";
inline constexpr const char* abyssFold = "abyssFold";
inline constexpr const char* abyssDetune = "abyssDetune";
inline constexpr const char* abyssCutoff = "abyssCutoff";
inline constexpr const char* abyssRes = "abyssRes";
inline constexpr const char* abyssPitch = "abyssPitch";
inline constexpr const char* abyssLevel = "abyssLevel";
inline constexpr const char* abyssSource = "abyssSource";

// FRACTURE
inline constexpr const char* fractureRatio = "fractureRatio";
inline constexpr const char* fractureIndex = "fractureIndex";
inline constexpr const char* fractureFeedback = "fractureFeedback";
inline constexpr const char* fractureFold = "fractureFold";
inline constexpr const char* fractureCutoff = "fractureCutoff";
inline constexpr const char* fractureRes = "fractureRes";
inline constexpr const char* fracturePitch = "fracturePitch";
inline constexpr const char* fractureLevel = "fractureLevel";

// MUTANT
inline constexpr const char* mutantLevel = "mutantLevel";
inline constexpr const char* mutantDetune = "mutantDetune";
inline constexpr const char* mutantStack = "mutantStack";
inline constexpr const char* mutantSync = "mutantSync";
inline constexpr const char* mutantRing = "mutantRing";
inline constexpr const char* mutantWave = "mutantWave";
inline constexpr const char* mutantCutoff = "mutantCutoff";
inline constexpr const char* mutantRes = "mutantRes";
inline constexpr const char* mutantPitch = "mutantPitch";
inline constexpr const char* mutantDrive = "mutantDrive";

// PARASITE
inline constexpr const char* parasiteLevel = "parasiteLevel";
inline constexpr const char* parasiteFeedback = "parasiteFeedback";
inline constexpr const char* parasiteRatio = "parasiteRatio";
inline constexpr const char* parasiteCutoff = "parasiteCutoff";
inline constexpr const char* parasiteSelfMod = "parasiteSelfMod";
inline constexpr const char* parasitePitch = "parasitePitch";

// VOID
inline constexpr const char* voidLevel = "voidLevel";
inline constexpr const char* voidBits = "voidBits";
inline constexpr const char* voidDownsample = "voidDownsample";
inline constexpr const char* voidNoise = "voidNoise";
inline constexpr const char* voidCutoff = "voidCutoff";
inline constexpr const char* voidPitch = "voidPitch";
inline constexpr const char* voidAlgorithm = "voidAlgorithm";

// SUBCORE
inline constexpr const char* subWave = "subWave";
inline constexpr const char* subOctave = "subOctave";
inline constexpr const char* subLevel = "subLevel";
inline constexpr const char* subPitchOffset = "subPitchOffset";
inline constexpr const char* subGlide = "subGlide";
inline constexpr const char* subDrive = "subDrive";
inline constexpr const char* subBendRange = "subBendRange";
inline constexpr const char* subFollowPitch = "subFollowPitch";
inline constexpr const char* subFollowGate = "subFollowGate";
inline constexpr const char* subFollowBend = "subFollowBend";
inline constexpr const char* subPhaseReset = "subPhaseReset";
inline constexpr const char* subMono = "subMono";
inline constexpr const char* subAttack = "subAttack";
inline constexpr const char* subDecay = "subDecay";
inline constexpr const char* subSustain = "subSustain";
inline constexpr const char* subRelease = "subRelease";

// MUTATION
inline constexpr const char* lfoShape = "lfoShape";
inline constexpr const char* lfoRate = "lfoRate";
inline constexpr const char* lfoDepth = "lfoDepth";
inline constexpr const char* lfoDest = "lfoDest";
inline constexpr const char* msegRate = "msegRate";
inline constexpr const char* msegDepth = "msegDepth";
inline constexpr const char* msegDest = "msegDest";
inline constexpr const char* randomRate = "randomRate";
inline constexpr const char* randomDepth = "randomDepth";
inline constexpr const char* randomDest = "randomDest";
inline constexpr const char* randomSmooth = "randomSmooth";

// MATRIX (Phase 0 constrained subset)
inline constexpr const char* routeAbyssToFracture = "routeAbyssToFracture";
inline constexpr const char* routeFractureToAbyss = "routeFractureToAbyss";
inline constexpr const char* routeFeedback = "routeFeedback";

// REGENESIS
inline constexpr const char* harvestSource = "harvestSource";
inline constexpr const char* harvestSeconds = "harvestSeconds";
inline constexpr const char* dissectMix = "dissectMix";
inline constexpr const char* dissectSliceMs = "dissectSliceMs";
inline constexpr const char* dissectStretch = "dissectStretch";
inline constexpr const char* dissectOrder = "dissectOrder";
inline constexpr const char* shardMix = "shardMix";
inline constexpr const char* shardPosition = "shardPosition";
inline constexpr const char* shardSize = "shardSize";
inline constexpr const char* shardDensity = "shardDensity";
inline constexpr const char* shardScatter = "shardScatter";
inline constexpr const char* shardPitch = "shardPitch";
inline constexpr const char* shardReverse = "shardReverse";
inline constexpr const char* phantomFreeze = "phantomFreeze";
inline constexpr const char* phantomMix = "phantomMix";
inline constexpr const char* reconstructPitch = "reconstructPitch";
inline constexpr const char* rebirthMix = "rebirthMix";
inline constexpr const char* rebirthPitch = "rebirthPitch";
inline constexpr const char* rebirthReverse = "rebirthReverse";
inline constexpr const char* rebirthSeconds = "rebirthSeconds";

// FX / output
inline constexpr const char* drive = "drive";
inline constexpr const char* oversampling = "oversampling";
inline constexpr const char* compThreshold = "compThreshold";
inline constexpr const char* compRatio = "compRatio";
inline constexpr const char* outputGain = "outputGain";
inline constexpr const char* stereoWidth = "stereoWidth";
inline constexpr const char* limiterOn = "limiterOn";

// DNA
inline constexpr const char* dnaMutate = "dnaMutate";
} // namespace acna::param
