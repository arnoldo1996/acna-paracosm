#include "StateManager.h"

#include <juce_cryptography/juce_cryptography.h>

namespace acna
{
juce::ValueTree StateManager::createPatchState (juce::AudioProcessorValueTreeState& apvts,
                                                const juce::String& patchName)
{
    auto state = apvts.copyState();
    if (! state.isValid())
        state = juce::ValueTree (juce::Identifier (kStateType));

    const auto code = computeDnaCode (state);
    state.setProperty ("formatVersion", kFormatVersion, nullptr);
    state.setProperty ("patchName", patchName.isNotEmpty() ? patchName : juce::String ("INIT / PARACOSM"), nullptr);
    state.setProperty ("dnaCode", code, nullptr);
    state.setProperty ("dnaSchema", 1, nullptr);
    return state;
}

bool StateManager::applyPatchState (const juce::ValueTree& state,
                                    juce::AudioProcessorValueTreeState& apvts)
{
    if (! state.isValid() || ! state.hasType (apvts.state.getType()))
        return false;

    auto copy = state.createCopy();
    apvts.replaceState (copy);
    return true;
}

juce::String StateManager::computeDnaCode (const juce::ValueTree& parameterState)
{
    auto copy = parameterState.createCopy();
    copy.removeProperty ("dnaCode", nullptr);
    copy.removeProperty ("dnaName", nullptr);

    const auto xml = copy.toXmlString();
    const juce::MD5 md5 (xml.toRawUTF8(), (size_t) xml.getNumBytesAsUTF8());
    const auto hex = md5.toHexString().toUpperCase();

    return "ACNA-" + hex.substring (0, 4) + "-" + hex.substring (4, 8) + "-" + hex.substring (8, 12);
}

juce::String StateManager::generateDnaName (const juce::ValueTree& parameterState)
{
    return "PARACOSM / " + computeDnaCode (parameterState).substring (5);
}
} // namespace acna
