#include "ParameterLayout.h"
#include "ParameterIDs.h"

#include <vector>

namespace acna
{
namespace
{
using APVTS = juce::AudioProcessorValueTreeState;

void addFloat (std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params,
               const char* id, const char* name, float def, float min, float max,
               float step = 0.001f, float skew = 1.0f, const char* label = "")
{
    juce::NormalisableRange<float> range (min, max, step, skew);
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes().withLabel (label)));
}

void addInt (std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params,
             const char* id, const char* name, int def, int min, int max)
{
    params.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { id, 1 }, name, min, max, def));
}

void addChoice (std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params,
                const char* id, const char* name, juce::StringArray choices, int def)
{
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { id, 1 }, name, std::move (choices), def));
}

void addBool (std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params,
              const char* id, const char* name, bool def)
{
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { id, 1 }, name, def));
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.reserve (80);

    addChoice (params, param::voiceMode, "Voice Mode", { "Poly", "Mono", "Legato" }, 0);
    addFloat (params, param::glideTime, "Voice Glide", 0.03f, 0.0f, 1.0f, 0.001f, 0.5f, "s");
    addFloat (params, param::ampAttack, "Amp Attack", 0.005f, 0.001f, 5.0f, 0.001f, 0.35f, "s");
    addFloat (params, param::ampDecay, "Amp Decay", 0.35f, 0.01f, 5.0f, 0.001f, 0.4f, "s");
    addFloat (params, param::ampSustain, "Amp Sustain", 0.8f, 0.0f, 1.0f, 0.001f, 1.0f);
    addFloat (params, param::ampRelease, "Amp Release", 0.3f, 0.01f, 8.0f, 0.001f, 0.35f, "s");

    addFloat (params, param::abyssFrame, "Table Position", 0.3f, 0.0f, 1.0f);
    addFloat (params, param::abyssFold, "Fold", 0.12f, 0.0f, 1.0f);
    addFloat (params, param::abyssDetune, "Detune", 9.0f, 0.0f, 50.0f, 0.01f, 1.0f, "ct");
    addFloat (params, param::abyssCutoff, "Cutoff", 9000.0f, 30.0f, 20000.0f, 1.0f, 0.25f, "Hz");
    addFloat (params, param::abyssRes, "Resonance", 0.9f, 0.2f, 8.0f, 0.01f, 0.5f);
    addFloat (params, param::abyssPitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addFloat (params, param::abyssLevel, "Level", 0.65f, 0.0f, 1.0f);
    addChoice (params, param::abyssSource, "Table Source", { "Factory", "Captured" }, 0);

    addFloat (params, param::fractureRatio, "FM Ratio", 2.0f, 0.25f, 8.0f, 0.001f, 0.5f);
    addFloat (params, param::fractureIndex, "FM Index", 2.5f, 0.0f, 10.0f, 0.001f, 0.5f);
    addFloat (params, param::fractureFeedback, "FM Feedback", 0.12f, 0.0f, 0.95f);
    addFloat (params, param::fractureFold, "Fold", 0.15f, 0.0f, 1.0f);
    addFloat (params, param::fractureCutoff, "Cutoff", 6000.0f, 100.0f, 18000.0f, 1.0f, 0.3f, "Hz");
    addFloat (params, param::fractureRes, "Resonance", 0.8f, 0.2f, 8.0f, 0.01f, 0.5f);
    addFloat (params, param::fracturePitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addFloat (params, param::fractureLevel, "Level", 0.35f, 0.0f, 1.0f);

    addFloat (params, param::mutantLevel, "Level", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::mutantDetune, "Detune", 12.0f, 0.0f, 50.0f, 0.01f, 1.0f, "ct");
    addInt (params, param::mutantStack, "Stack", 3, 1, 5);
    addFloat (params, param::mutantSync, "Sync", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::mutantRing, "Ring", 0.1f, 0.0f, 1.0f);
    addChoice (params, param::mutantWave, "Wave", { "Saw", "Square", "Triangle" }, 0);
    addFloat (params, param::mutantCutoff, "Cutoff", 2500.0f, 40.0f, 18000.0f, 1.0f, 0.3f, "Hz");
    addFloat (params, param::mutantRes, "Resonance", 1.2f, 0.2f, 8.0f, 0.01f, 0.5f);
    addFloat (params, param::mutantPitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addFloat (params, param::mutantDrive, "Drive", 0.15f, 0.0f, 1.0f);

    addFloat (params, param::parasiteLevel, "Level", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::parasiteFeedback, "Feedback", 0.8f, 0.0f, 0.95f);
    addFloat (params, param::parasiteRatio, "Ratio", 1.5f, 0.5f, 4.0f, 0.001f, 0.6f);
    addFloat (params, param::parasiteCutoff, "Cutoff", 3000.0f, 100.0f, 12000.0f, 1.0f, 0.4f, "Hz");
    addFloat (params, param::parasiteSelfMod, "Self Mod", 0.15f, 0.0f, 1.0f);
    addFloat (params, param::parasitePitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");

    addFloat (params, param::voidLevel, "Level", 0.0f, 0.0f, 1.0f);
    addInt (params, param::voidBits, "Bits", 8, 1, 16);
    addInt (params, param::voidDownsample, "Downsample", 4, 1, 64);
    addFloat (params, param::voidNoise, "Noise", 0.5f, 0.0f, 1.0f);
    addFloat (params, param::voidCutoff, "Cutoff", 8000.0f, 100.0f, 18000.0f, 1.0f, 0.35f, "Hz");
    addFloat (params, param::voidPitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addChoice (params, param::voidAlgorithm, "Algorithm", { "Noise", "Digital Saw", "XOR Pulse" }, 0);

    addChoice (params, param::subWave, "Wave", { "Sine", "Triangle", "Rounded", "Harmonic", "Reese", "Impact" }, 0);
    addInt (params, param::subOctave, "Octave", -1, -2, 1);
    addFloat (params, param::subLevel, "Level", 0.55f, 0.0f, 1.0f);
    addFloat (params, param::subPitchOffset, "Pitch Offset", 0.0f, -12.0f, 12.0f, 0.01f, 1.0f, "st");
    addFloat (params, param::subGlide, "Glide", 0.04f, 0.0f, 0.5f, 0.001f, 0.5f, "s");
    addFloat (params, param::subDrive, "Drive", 0.1f, 0.0f, 1.0f);
    addFloat (params, param::subBendRange, "Bend Range", 2.0f, 0.0f, 24.0f, 0.01f, 1.0f, "st");
    addBool (params, param::subFollowPitch, "Follow Pitch", true);
    addBool (params, param::subFollowGate, "Follow Gate", true);
    addBool (params, param::subFollowBend, "Follow Bend", true);
    addBool (params, param::subPhaseReset, "Phase Reset", true);
    addBool (params, param::subMono, "Mono Output", true);
    addFloat (params, param::subAttack, "Attack", 0.004f, 0.001f, 2.0f, 0.001f, 0.4f, "s");
    addFloat (params, param::subDecay, "Decay", 0.5f, 0.01f, 4.0f, 0.001f, 0.4f, "s");
    addFloat (params, param::subSustain, "Sustain", 0.9f, 0.0f, 1.0f);
    addFloat (params, param::subRelease, "Release", 0.25f, 0.01f, 5.0f, 0.001f, 0.35f, "s");

    const juce::StringArray modDestinations {
        "None", "Table", "Filter", "FM Index", "Fold", "Sub Pitch", "Drive",
        "Mutant Level", "Mutant Cutoff", "Parasite Feedback", "Void Cutoff"
    };

    addChoice (params, param::lfoShape, "LFO Shape", { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0);
    addFloat (params, param::lfoRate, "LFO Rate", 0.7f, 0.01f, 40.0f, 0.001f, 0.3f, "Hz");
    addFloat (params, param::lfoDepth, "LFO Depth", 0.15f, 0.0f, 1.0f);
    addChoice (params, param::lfoDest, "LFO Destination", modDestinations, 0);

    addFloat (params, param::msegRate, "MSEG Rate", 0.25f, 0.01f, 20.0f, 0.001f, 0.4f, "Hz");
    addFloat (params, param::msegDepth, "MSEG Depth", 0.0f, 0.0f, 1.0f);
    addChoice (params, param::msegDest, "MSEG Destination", modDestinations, 0);

    addFloat (params, param::randomRate, "Random Rate", 6.0f, 0.1f, 30.0f, 0.01f, 0.4f, "Hz");
    addFloat (params, param::randomDepth, "Random Depth", 0.0f, 0.0f, 1.0f);
    addChoice (params, param::randomDest, "Random Destination", modDestinations, 0);
    addFloat (params, param::randomSmooth, "Random Smooth", 0.2f, 0.0f, 1.0f);

    addFloat (params, param::routeAbyssToFracture, "ABYSS > FRACTURE", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::routeFractureToAbyss, "FRACTURE > ABYSS FM", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::routeFeedback, "Feedback", 0.0f, 0.0f, 0.9f);

    addChoice (params, param::harvestSource, "Capture Source", { "Engine", "Bus", "Master" }, 0);
    addFloat (params, param::harvestSeconds, "Capture Length", 4.0f, 0.5f, 8.0f, 0.01f, 0.7f, "s");
    addFloat (params, param::dissectMix, "DISSECT Mix", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::dissectSliceMs, "Slice", 120.0f, 10.0f, 500.0f, 0.1f, 0.6f, "ms");
    addFloat (params, param::dissectStretch, "Stretch", 1.0f, 0.25f, 2.0f, 0.001f, 0.8f);
    addChoice (params, param::dissectOrder, "Slice Order", { "Forward", "Reverse", "Ping-Pong", "Random" }, 0);
    addFloat (params, param::shardMix, "SHARD Mix", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::shardPosition, "Position", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::shardSize, "Grain Size", 80.0f, 5.0f, 500.0f, 0.1f, 0.5f, "ms");
    addFloat (params, param::shardDensity, "Density", 20.0f, 1.0f, 100.0f, 0.1f, 0.6f, "/s");
    addFloat (params, param::shardScatter, "Scatter", 0.15f, 0.0f, 1.0f);
    addFloat (params, param::shardPitch, "Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addBool (params, param::shardReverse, "Reverse", false);
    addBool (params, param::phantomFreeze, "Freeze", false);
    addFloat (params, param::phantomMix, "PHANTOM Mix", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::reconstructPitch, "Detect Pitch", 55.0f, 20.0f, 500.0f, 0.1f, 0.5f, "Hz");
    addFloat (params, param::rebirthMix, "REBIRTH Mix", 0.0f, 0.0f, 1.0f);
    addFloat (params, param::rebirthPitch, "REBIRTH Pitch", 0.0f, -24.0f, 24.0f, 0.01f, 1.0f, "st");
    addBool (params, param::rebirthReverse, "REBIRTH Reverse", false);
    addFloat (params, param::rebirthSeconds, "REBIRTH Length", 4.0f, 0.5f, 8.0f, 0.01f, 0.7f, "s");

    addFloat (params, param::drive, "Drive", 0.12f, 0.0f, 1.0f);
    addChoice (params, param::oversampling, "Oversampling", { "Off", "2x", "4x" }, 0);
    addFloat (params, param::compThreshold, "Comp Threshold", -18.0f, -40.0f, 0.0f, 0.1f, 1.0f, "dB");
    addFloat (params, param::compRatio, "Comp Ratio", 3.0f, 1.0f, 20.0f, 0.01f, 0.5f, ":1");
    addFloat (params, param::outputGain, "Output", 0.0f, -24.0f, 12.0f, 0.01f, 1.0f, "dB");
    addFloat (params, param::stereoWidth, "Width", 1.0f, 0.0f, 2.0f);
    addBool (params, param::limiterOn, "Limiter", true);

    addFloat (params, param::dnaMutate, "Mutation Amount", 0.25f, 0.0f, 1.0f);

    return { params.begin(), params.end() };
}
} // namespace acna
