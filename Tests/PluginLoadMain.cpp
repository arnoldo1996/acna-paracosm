#include <cmath>
#include <iostream>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

namespace
{
bool allFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (! std::isfinite (buffer.getSample (ch, i)))
                return false;
    return true;
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI init;

    const auto exeDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    const auto bundle = exeDir.getChildFile ("ACNA PARACOSM.vst3");

    if (! bundle.exists())
    {
        std::cout << "FAIL: VST3 bundle not found at " << bundle.getFullPathName() << std::endl;
        return 1;
    }

    juce::AudioPluginFormatManager formats;
    formats.addDefaultFormats();

    juce::OwnedArray<juce::PluginDescription> descriptions;
    juce::KnownPluginList known;

    for (auto* format : formats.getFormats())
        known.scanAndAddFile (bundle.getFullPathName(), false, descriptions, *format);

    if (descriptions.isEmpty())
    {
        std::cout << "FAIL: no plugin descriptions discovered for " << bundle.getFullPathName() << std::endl;
        return 1;
    }

    std::cout << "Discovered: " << descriptions[0]->name << " / " << descriptions[0]->pluginFormatName << std::endl;

    juce::String error;
    auto instance = formats.createPluginInstance (*descriptions[0], 44100.0, 512, error);

    if (instance == nullptr)
    {
        std::cout << "FAIL: could not instantiate plugin: " << error << std::endl;
        return 1;
    }

    instance->prepareToPlay (44100.0, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 40, 0.9f), 0);
    buffer.clear();
    instance->processBlock (buffer, midi);

    const bool rendered = allFinite (buffer);
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peak = juce::jmax (peak, std::abs (buffer.getSample (ch, i)));

    juce::MemoryBlock state;
    instance->getStateInformation (state);

    if (state.getSize() == 0)
    {
        std::cout << "FAIL: empty plugin state" << std::endl;
        return 1;
    }

    instance->setStateInformation (state.getData(), (int) state.getSize());
    instance->releaseResources();

    std::cout << "Rendered finite=" << (rendered ? "yes" : "no") << " peak=" << peak
              << " stateBytes=" << state.getSize() << std::endl;

    if (! rendered || peak <= 0.0001f)
    {
        std::cout << "FAIL: plugin did not render audio" << std::endl;
        return 1;
    }

    std::cout << "PARACOSM VST3 load: PASS" << std::endl;
    return 0;
}
