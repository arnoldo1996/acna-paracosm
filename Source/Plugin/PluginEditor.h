#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/ParacosmLookAndFeel.h"
#include "UI/Views.h"

#include <memory>

namespace acna
{
class ACNAAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ACNAAudioProcessorEditor (ACNAAudioProcessor&);
    ~ACNAAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    class HeaderBar;
    class PresetBar;

    void timerCallback() override;

    ACNAAudioProcessor& proc;
    ParacosmLookAndFeel lookAndFeel;
    std::unique_ptr<HeaderBar> header;
    std::unique_ptr<PresetBar> presetBar;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };

    std::unique_ptr<CosmosView> cosmosView;
    std::unique_ptr<EnginesView> enginesView;
    std::unique_ptr<MatrixView> matrixView;
    std::unique_ptr<RegenesisView> regenesisView;
    std::unique_ptr<MutationView> mutationView;
    std::unique_ptr<SubcoreView> subcoreView;
    std::unique_ptr<DnaView> dnaView;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ACNAAudioProcessorEditor)
};
} // namespace acna
