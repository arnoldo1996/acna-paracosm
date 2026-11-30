#include "PresetManager.h"
#include "Plugin/ParameterIDs.h"

namespace acna
{
PresetManager::PresetManager (juce::AudioProcessorValueTreeState& state)
    : apvts (state)
{
}

const std::vector<PresetManager::Entry>& PresetManager::getEntries()
{
    static const std::vector<Entry> entries {
        { "INIT / PARACOSM", {} },
        { "ABYSS REESE", {
              { param::abyssFrame, 0.12f }, { param::abyssFold, 0.06f },
              { param::abyssCutoff, 1800.0f }, { param::abyssLevel, 0.72f },
              { param::mutantLevel, 0.45f }, { param::mutantDetune, 22.0f },
              { param::mutantStack, 4.0f }, { param::mutantCutoff, 1600.0f },
              { param::mutantRing, 0.05f }, { param::mutantDrive, 0.25f },
              { param::subLevel, 0.62f }, { param::subOctave, -1.0f },
              { param::drive, 0.2f }, { param::ampRelease, 0.4f } } },
        { "NEURO FRACTURE", {
              { param::abyssLevel, 0.3f }, { param::abyssFrame, 0.62f },
              { param::fractureLevel, 0.62f }, { param::fractureRatio, 3.5f },
              { param::fractureIndex, 5.0f }, { param::fractureFeedback, 0.32f },
              { param::fractureFold, 0.42f }, { param::fractureCutoff, 8000.0f },
              { param::mutantLevel, 0.35f }, { param::mutantDetune, 30.0f },
              { param::mutantSync, 0.5f }, { param::subLevel, 0.5f },
              { param::drive, 0.32f } } },
        { "PARASITE TEXTURE", {
              { param::parasiteLevel, 0.55f }, { param::parasiteFeedback, 0.9f },
              { param::parasiteRatio, 2.6f }, { param::parasiteCutoff, 2200.0f },
              { param::parasiteSelfMod, 0.5f }, { param::shardMix, 0.3f },
              { param::shardDensity, 30.0f }, { param::phantomMix, 0.22f },
              { param::subLevel, 0.3f }, { param::abyssLevel, 0.35f } } },
        { "VOID SIGNAL", {
              { param::voidLevel, 0.55f }, { param::voidBits, 5.0f },
              { param::voidDownsample, 12.0f }, { param::voidNoise, 0.8f },
              { param::voidAlgorithm, 2.0f }, { param::voidCutoff, 5000.0f },
              { param::drive, 0.3f }, { param::subLevel, 0.25f },
              { param::abyssLevel, 0.2f }, { param::fractureLevel, 0.15f } } },
        { "SUB IMPACT", {
              { param::subWave, 5.0f }, { param::subOctave, -1.0f },
              { param::subLevel, 0.82f }, { param::subAttack, 0.001f },
              { param::subDecay, 0.25f }, { param::subSustain, 0.4f },
              { param::subRelease, 0.2f }, { param::ampAttack, 0.002f },
              { param::ampDecay, 0.2f }, { param::ampSustain, 0.4f },
              { param::ampRelease, 0.2f }, { param::abyssLevel, 0.25f },
              { param::abyssFrame, 0.15f }, { param::fractureLevel, 0.15f } } },
        { "SPECTRAL FREEZE", {
              { param::phantomFreeze, 1.0f }, { param::phantomMix, 0.5f },
              { param::abyssFrame, 0.7f }, { param::abyssCutoff, 12000.0f },
              { param::shardMix, 0.18f }, { param::subLevel, 0.3f },
              { param::reconstructPitch, 55.0f } } },
        { "DUB ROLLER", {
              { param::mutantLevel, 0.5f }, { param::mutantDetune, 8.0f },
              { param::mutantStack, 3.0f }, { param::mutantCutoff, 1200.0f },
              { param::fractureLevel, 0.25f }, { param::subLevel, 0.65f },
              { param::ampAttack, 0.004f }, { param::ampDecay, 0.4f },
              { param::ampSustain, 0.8f }, { param::ampRelease, 0.3f } } },
    };

    return entries;
}

int PresetManager::getNumPresets() const noexcept
{
    return (int) getEntries().size();
}

juce::String PresetManager::getPresetName (int index) const
{
    const auto& entries = getEntries();
    if (index < 0 || index >= (int) entries.size())
        return {};
    return entries[(size_t) index].name;
}

void PresetManager::applyPreset (int index)
{
    const auto& entries = getEntries();
    if (index < 0 || index >= (int) entries.size())
        return;

    for (auto* parameter : apvts.processor.getParameters())
        if (parameter != nullptr)
            parameter->setValueNotifyingHost (parameter->getDefaultValue());

    for (const auto& pair : entries[(size_t) index].values)
    {
        if (auto* parameter = apvts.getParameter (pair.first))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (pair.second));
    }

    currentIndex = index;
}

void PresetManager::crossbreed (int donorIndex, float blend)
{
    const auto& entries = getEntries();
    if (donorIndex < 0 || donorIndex >= (int) entries.size())
        return;

    static const char* blendable[] = {
        param::abyssFrame, param::abyssFold, param::abyssDetune, param::abyssCutoff,
        param::abyssRes, param::abyssPitch, param::abyssLevel,
        param::fractureRatio, param::fractureIndex, param::fractureFeedback,
        param::fractureFold, param::fractureCutoff, param::fractureRes,
        param::fracturePitch, param::fractureLevel,
        param::mutantLevel, param::mutantDetune, param::mutantStack, param::mutantSync,
        param::mutantRing, param::mutantWave, param::mutantCutoff, param::mutantRes,
        param::mutantPitch, param::mutantDrive,
        param::parasiteLevel, param::parasiteFeedback, param::parasiteRatio,
        param::parasiteCutoff, param::parasiteSelfMod, param::parasitePitch,
        param::voidLevel, param::voidBits, param::voidDownsample, param::voidNoise,
        param::voidCutoff, param::voidPitch, param::voidAlgorithm,
        param::subWave, param::subOctave, param::subLevel, param::subPitchOffset,
        param::subGlide, param::subDrive, param::subBendRange, param::subAttack,
        param::subDecay, param::subSustain, param::subRelease,
        param::ampAttack, param::ampDecay, param::ampSustain, param::ampRelease,
        param::glideTime, param::lfoShape, param::lfoRate, param::lfoDepth,
        param::msegRate, param::msegDepth, param::randomRate, param::randomDepth,
        param::randomSmooth, param::drive, param::compThreshold, param::compRatio,
        param::stereoWidth
    };

    const float amount = juce::jlimit (0.0f, 1.0f, blend);
    const auto& donor = entries[(size_t) donorIndex];

    for (const auto* id : blendable)
    {
        auto* parameter = apvts.getParameter (id);
        if (parameter == nullptr)
            continue;

        float donorNorm = parameter->getDefaultValue();
        for (const auto& pair : donor.values)
            if (juce::String (pair.first) == id)
                donorNorm = parameter->convertTo0to1 (pair.second);

        const float current = parameter->getValue();
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f,
                                                        current + (donorNorm - current) * amount));
    }

    currentIndex = -1;
}
} // namespace acna
