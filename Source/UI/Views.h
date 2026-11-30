#pragma once

#include "Plugin/PluginProcessor.h"
#include "UI/Controls.h"

namespace acna
{
class RoutingGraphDisplay final : public juce::Component, private juce::Timer
{
public:
    explicit RoutingGraphDisplay (ACNAAudioProcessor& processor);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }
    ACNAAudioProcessor& proc;
};

class CosmosView final : public juce::Component, private juce::Timer
{
public:
    explicit CosmosView (ACNAAudioProcessor& processor);
    void resized() override;
    void timerCallback() override;

private:
    ACNAAudioProcessor& proc;
    Panel motionPanel { "GENESIS / MOTION", "ABYSS CORE" };
    Panel scopePanel { "COSMOS / SIGNAL", "LIVE OUTPUT" };
    Panel performancePanel { "PERFORMANCE", "MUTATION + VOICE" };
    Panel outputPanel { "OUTPUT / DNA", "MASTER" };

    ScopeDisplay scope;
    KnobGrid motionKnobs;
    KnobGrid performanceKnobs;
    KnobGrid outputKnobs;
    ParamChoice voiceMode;
    ParamChoice oversamplingChoice;
    juce::TextButton mutateButton { "MUTATE PATCH" };
    juce::TextButton dnaButton { "GENERATE DNA" };
    std::unique_ptr<juce::Label> statusLabel;
    std::unique_ptr<juce::Label> dnaLabel;
};

/** One engine page used by the Engines tab's internal tab bar. */
class EnginePage final : public juce::Component
{
public:
    EnginePage (juce::String title, juce::String subtitle,
                juce::AudioProcessorValueTreeState& apvts,
                std::vector<ParamSpec> knobs,
                int columns,
                juce::Colour accent,
                std::vector<ParamSpec> choices = {});

    void resized() override;

private:
    Panel panel;
    KnobGrid grid;
    juce::OwnedArray<ParamChoice> choiceBoxes;
};

class EnginesView final : public juce::Component
{
public:
    explicit EnginesView (ACNAAudioProcessor& processor);
    void resized() override;

private:
    ACNAAudioProcessor& proc;
    juce::TabbedComponent tabs { juce::TabbedButtonBar::TabsAtTop };
    juce::OwnedArray<EnginePage> pages;
};

/** One engine page used by the Engines tab's internal tab bar. */
/** One engine page used by the Engines tab's internal tab bar. */
class RoutingEditor final : public juce::Component, private juce::Timer
{
public:
    explicit RoutingEditor (ACNAAudioProcessor& processor);
    void resized() override;

private:
    void timerCallback() override;
    void refreshConnections();
    void addRoute();
    void removeRoute();

    ACNAAudioProcessor& proc;
    juce::ComboBox sourceBox, destinationBox, kindBox, connectionsBox;
    juce::Slider gainSlider;
    juce::Label delayLabel;
    juce::Slider delaySlider;
    juce::TextButton addButton { "ADD ROUTE" };
    juce::TextButton removeButton { "REMOVE" };
    juce::TextButton resetButton { "RESET" };
    juce::Label statusLabel;
    juce::String lastSignature;
};

class MatrixView final : public juce::Component, private juce::Timer
{
public:
    explicit MatrixView (ACNAAudioProcessor& processor);
    void resized() override;
    void timerCallback() override;

private:
    ACNAAudioProcessor& proc;
    Panel graphPanel { "PARACOSM MATRIX", "EDITABLE ROUTING GRAPH" };
    Panel routingPanel { "PATCH ROUTING", "ADD / REMOVE" };
    Panel crossModPanel { "CROSS-MOD / RULES", "SAFETY" };
    RoutingGraphDisplay graph;
    RoutingEditor routingEditor;
    KnobGrid routeKnobs;
    std::unique_ptr<juce::Label> graphStatus;
    std::unique_ptr<juce::Label> notes;
};

class RegenesisView final : public juce::Component, private juce::Timer
{
public:
    explicit RegenesisView (ACNAAudioProcessor& processor);
    void resized() override;
    void timerCallback() override;

private:
    ACNAAudioProcessor& proc;
    Panel harvestPanel { "HARVEST", "CAPTURE" };
    Panel dissectPanel { "DISSECT", "TEMPORAL" };
    Panel shardPanel { "SHARD", "GRANULAR" };
    Panel phantomPanel { "PHANTOM / RECONSTRUCT", "SPECTRAL" };
    Panel rebirthPanel { "REBIRTH", "GENERATIONS" };
    Panel statusPanel { "RECURSIVE LOOP", "MATERIAL STATE" };

    ParamChoice harvestSource;
    ParamChoice dissectOrder;
    KnobGrid harvestKnobs;
    KnobGrid dissectKnobs;
    KnobGrid shardKnobs;
    KnobGrid phantomKnobs;
    KnobGrid rebirthKnobs;
    ParamToggle reverseToggle;
    ParamToggle freezeToggle;
    ParamToggle rebirthReverseToggle;
    juce::TextButton captureButton { "CAPTURE" };
    juce::TextButton reconstructButton { "RECONSTRUCT > TABLE" };
    juce::TextButton rebirthButton { "REBIRTH CAPTURE" };
    juce::TextButton rebirthPrev { "<" };
    juce::TextButton rebirthNext { ">" };
    CaptureMeter captureMeter;
    std::unique_ptr<juce::Label> statusLabel;
    std::unique_ptr<juce::Label> materialLabel;
    std::unique_ptr<juce::Label> loopLabel;
    std::unique_ptr<juce::Label> rebirthLabel;
};

class MutationView final : public juce::Component
{
public:
    explicit MutationView (ACNAAudioProcessor& processor);
    void resized() override;

private:
    ACNAAudioProcessor& proc;
    Panel lfoPanel { "LFO", "PERIODIC" };
    Panel msegPanel { "MSEG", "CONTOUR" };
    Panel randomPanel { "RANDOM", "SAMPLE + HOLD" };
    Panel envPanel { "AMPLITUDE / VOICE", "ENVELOPE" };

    ParamChoice lfoShape, lfoDest;
    ParamChoice msegDest;
    ParamChoice randomDest;
    ParamChoice voiceMode;
    KnobGrid lfoKnobs;
    KnobGrid msegKnobs;
    KnobGrid randomKnobs;
    KnobGrid envKnobs;
};

class SubcoreView final : public juce::Component
{
public:
    explicit SubcoreView (ACNAAudioProcessor& processor);
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    ACNAAudioProcessor& proc;
    Panel voicePanel { "SUBCORE", "LOW-FREQUENCY SYSTEM" };
    Panel envPanel { "SUB ENVELOPE", "INDEPENDENT" };
    Panel followPanel { "FOLLOW SOURCE", "PITCH AUTHORITY" };

    ParamChoice waveChoice;
    KnobGrid voiceKnobs;
    KnobGrid envKnobs;
    ParamToggle monoToggle;
    ParamToggle phaseToggle;
    ParamToggle followPitchToggle;
    ParamToggle followGateToggle;
    ParamToggle followBendToggle;
    std::unique_ptr<juce::Label> authorityLabel;
};

class DnaView final : public juce::Component, private juce::Timer
{
public:
    explicit DnaView (ACNAAudioProcessor& processor);
    void resized() override;
    void paint (juce::Graphics&) override;
    void timerCallback() override;

private:
    ACNAAudioProcessor& proc;
    Panel identityPanel { "SONIC DNA", "PATCH IDENTITY" };
    Panel mutationPanel { "MUTATION / GENERATION", "CONTROLLED RANDOMISATION" };
    KnobGrid mutationKnobs;
    juce::TextButton mutateButton { "MUTATE PATCH" };
    juce::TextButton dnaButton { "GENERATE DNA" };
    juce::TextButton captureButton { "RECONSTRUCT > TABLE" };
    juce::ComboBox donorBox;
    juce::Slider blendSlider;
    juce::TextButton crossbreedButton { "CROSSBREED" };
    juce::TextButton savePatchButton { "SAVE PATCH" };
    juce::TextButton loadPatchButton { "LOAD PATCH" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<juce::Label> patchLabel;
    std::unique_ptr<juce::Label> codeLabel;
    std::unique_ptr<juce::Label> materialLabel;
    std::unique_ptr<juce::Label> statusLabel;
    std::unique_ptr<juce::Label> graphLabel;
    std::unique_ptr<juce::Label> explanation;
};
} // namespace acna
