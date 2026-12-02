#include "PluginEditor.h"

#include "AcnaBrandTheme.h"

#include "AcnaBrand.h"

namespace acna
{
class ACNAAudioProcessorEditor::HeaderBar final : public juce::Component
{
public:
    explicit HeaderBar (ACNAAudioProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        auto bounds = getLocalBounds();

        juce::ColourGradient wash (ParacosmLookAndFeel::cyan.withAlpha (0.10f),
                                   0.0f, 0.0f,
                                   ParacosmLookAndFeel::violet.withAlpha (0.05f),
                                   (float) getWidth() * 0.75f, 0.0f, false);
        g.setGradientFill (wash);
        g.fillRect (bounds);

        g.setColour (ParacosmLookAndFeel::line.withAlpha (0.75f));
        g.drawHorizontalLine (bounds.getBottom() - 1, 0.0f, (float) getWidth());

        auto logo = bounds.reduced (20, 6).removeFromLeft (360);

        g.setColour (ParacosmLookAndFeel::cyan);
        acna::brand::drawLockup (g, logo.removeFromTop (14).toFloat(),
                                 ParacosmLookAndFeel::cyan, ParacosmLookAndFeel::violet, true);

        g.setColour (ParacosmLookAndFeel::text);
        g.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
        g.drawText ("PARACOSM", logo.removeFromTop (32), juce::Justification::centredLeft, false);

        g.setColour (ParacosmLookAndFeel::textDim);
        g.setFont (juce::Font (juce::FontOptions (8.5f)));
        g.drawText ("HYBRID SYNTHESIS ENVIRONMENT", logo.removeFromTop (12),
                    juce::Justification::centredLeft, false);

        auto right = bounds.reduced (20, 8).removeFromRight (560);

        g.setColour (ParacosmLookAndFeel::textDim);
        g.setFont (juce::Font (juce::FontOptions (8.5f)));
        g.drawText ("VOICES " + juce::String (proc.getActiveVoiceCount()) + " / 8"
                        + "   Â·   CPU " + juce::String (juce::roundToInt (proc.getCpuLoad() * 100.0f)) + "%",
                    right.removeFromTop (15), juce::Justification::centredRight, false);

        g.drawText (juce::String (juce::roundToInt (proc.getCurrentSampleRate())) + " Hz  Â·  VST3  Â·  PHASE 0",
                    right.removeFromTop (13), juce::Justification::centredRight, false);

        g.setColour (ParacosmLookAndFeel::cyan);
        g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        g.drawText (proc.getDnaCode(), right.removeFromTop (18), juce::Justification::centredRight, false);

        auto meter = juce::Rectangle<float> ((float) getWidth() - 18.0f, 10.0f, 3.0f, (float) getHeight() - 20.0f);
        g.setColour (ParacosmLookAndFeel::line.withAlpha (0.7f));
        g.fillRoundedRectangle (meter, 1.5f);
        const float level = juce::jlimit (0.0f, 1.0f, proc.getMeterLevel (0));
        auto filled = meter.removeFromBottom (meter.getHeight() * level);

        juce::ColourGradient meterGradient (ParacosmLookAndFeel::magenta, filled.getX(), filled.getY(),
                                            ParacosmLookAndFeel::cyan, filled.getX(), filled.getBottom(), false);
        g.setGradientFill (meterGradient);
        g.fillRoundedRectangle (filled, 1.5f);
    }

private:
    ACNAAudioProcessor& proc;
};

class ACNAAudioProcessorEditor::PresetBar final : public juce::Component, private juce::Timer
{
public:
    explicit PresetBar (ACNAAudioProcessor& p) : proc (p)
    {
        label.setText ("PRESET", juce::dontSendNotification);
        label.setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
        label.setColour (juce::Label::textColourId, ParacosmLookAndFeel::textDim);
        addAndMakeVisible (label);

        for (int i = 0; i < proc.getNumPresets(); ++i)
            combo.addItem (proc.getPresetName (i), i + 1);

        combo.setSelectedItemIndex (0, juce::dontSendNotification);
        combo.onChange = [this] {
            const int index = combo.getSelectedItemIndex();
            if (index >= 0)
                proc.applyPreset (index);
        };
        addAndMakeVisible (combo);

        prev.setButtonText ("<");
        next.setButtonText (">");
        prev.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        addAndMakeVisible (prev);
        addAndMakeVisible (next);

        undoButton.setButtonText ("UNDO");
        redoButton.setButtonText ("REDO");
        undoButton.onClick = [this] { proc.undoEdit(); };
        redoButton.onClick = [this] { proc.redoEdit(); };
        addAndMakeVisible (undoButton);
        addAndMakeVisible (redoButton);

        startTimerHz (4);
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (ParacosmLookAndFeel::panelDeep.withAlpha (0.6f));
        g.fillRect (getLocalBounds());
        g.setColour (ParacosmLookAndFeel::line);
        g.drawHorizontalLine (getHeight() - 1, 0.0f, (float) getWidth());
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced (16, 3);
        label.setBounds (area.removeFromLeft (54));
        area.removeFromLeft (6);
        prev.setBounds (area.removeFromLeft (26));
        next.setBounds (area.removeFromLeft (26));
        area.removeFromLeft (6);
        combo.setBounds (area.removeFromLeft (juce::jmin (300, area.getWidth())));

        auto right = area.removeFromRight (150);
        undoButton.setBounds (right.removeFromLeft (70));
        right.removeFromLeft (6);
        redoButton.setBounds (right.removeFromLeft (70));
    }

private:
    void step (int delta)
    {
        const int current = proc.getCurrentPresetIndex();
        const int count = proc.getNumPresets();
        const int nextIndex = juce::jlimit (0, count - 1, (current < 0 ? 0 : current) + delta);
        proc.applyPreset (nextIndex);
        combo.setSelectedItemIndex (nextIndex, juce::dontSendNotification);
    }

    void timerCallback() override
    {
        const int index = proc.getCurrentPresetIndex();
        if (index < 0)
        {
            if (combo.getSelectedItemIndex() >= 0)
                combo.setText ("CUSTOM / " + proc.getPatchName(), juce::dontSendNotification);
            return;
        }

        if (combo.getSelectedItemIndex() != index)
            combo.setSelectedItemIndex (index, juce::dontSendNotification);
    }

    ACNAAudioProcessor& proc;
    juce::Label label;
    juce::ComboBox combo;
    juce::TextButton prev, next;
    juce::TextButton undoButton, redoButton;
};

ACNAAudioProcessorEditor::ACNAAudioProcessorEditor (ACNAAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lookAndFeel);

    header = std::make_unique<HeaderBar> (proc);
    presetBar = std::make_unique<PresetBar> (proc);

    cosmosView = std::make_unique<CosmosView> (proc);
    enginesView = std::make_unique<EnginesView> (proc);
    matrixView = std::make_unique<MatrixView> (proc);
    regenesisView = std::make_unique<RegenesisView> (proc);
    mutationView = std::make_unique<MutationView> (proc);
    subcoreView = std::make_unique<SubcoreView> (proc);
    dnaView = std::make_unique<DnaView> (proc);

    tabs.setTabBarDepth (32);
    tabs.setComponentID ("mainTabs");
    tabs.setOutline (0);
    tabs.setColour (juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    tabs.addTab ("COSMOS", ParacosmLookAndFeel::background, cosmosView.get(), false);
    tabs.addTab ("ENGINES", ParacosmLookAndFeel::background, enginesView.get(), false);
    tabs.addTab ("MATRIX", ParacosmLookAndFeel::background, matrixView.get(), false);
    tabs.addTab ("REGENESIS", ParacosmLookAndFeel::background, regenesisView.get(), false);
    tabs.addTab ("MUTATION", ParacosmLookAndFeel::background, mutationView.get(), false);
    tabs.addTab ("SUBCORE", ParacosmLookAndFeel::background, subcoreView.get(), false);
    tabs.addTab ("DNA", ParacosmLookAndFeel::background, dnaView.get(), false);
    tabs.setCurrentTabIndex (0);
    addAndMakeVisible (tabs);

    addAndMakeVisible (*header);
    addAndMakeVisible (*presetBar);

    setResizable (true, true);
    setResizeLimits (1040, 700, 1800, 1200);
    setSize (1200, 800);
    startTimerHz (15);
}

ACNAAudioProcessorEditor::~ACNAAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ACNAAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (ParacosmLookAndFeel::background);

    const auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient base (juce::Colour (0xff0d1120), bounds.getCentreX(), bounds.getY(),
                               juce::Colour (0xff05060a), bounds.getCentreX(), bounds.getBottom(), false);
    g.setGradientFill (base);
    g.fillRect (bounds);

    auto glow = [&] (juce::Point<float> centre, float radius, juce::Colour colour, float alpha) {
        juce::ColourGradient radial (colour.withAlpha (alpha), centre.x, centre.y,
                                     juce::Colours::transparentBlack, centre.x + radius, centre.y, true);
        g.setGradientFill (radial);
        g.fillEllipse (juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre));
    };

    glow ({ bounds.getWidth() * 0.18f, bounds.getHeight() * 0.12f }, 420.0f,
          ParacosmLookAndFeel::cyan, 0.06f);
    glow ({ bounds.getWidth() * 0.88f, bounds.getHeight() * 0.80f }, 500.0f,
          ParacosmLookAndFeel::violet, 0.07f);
    glow ({ bounds.getWidth() * 0.55f, bounds.getHeight() * 0.35f }, 300.0f,
          ParacosmLookAndFeel::magenta, 0.025f);

    g.setColour (juce::Colours::white.withAlpha (0.018f));
    for (int i = 1; i < 6; ++i)
    {
        const float y = bounds.getHeight() * (float) i / 6.0f;
        g.drawHorizontalLine ((int) y, 0.0f, bounds.getWidth());
    }
}

void ACNAAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    if (header != nullptr)
        header->setBounds (area.removeFromTop (66));
    if (presetBar != nullptr)
        presetBar->setBounds (area.removeFromTop (30));
    tabs.setBounds (area);
}

void ACNAAudioProcessorEditor::timerCallback()
{
    header->repaint();
}

bool ACNAAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        ParacosmLookAndFeel::refreshBrandPalette();
        lookAndFeel.refreshColours();
        sendLookAndFeelChange();
        repaint();
        return true;
    }
    if (key.getModifiers().isCommandDown() && key.getKeyCode() == 'Z')
    {
        if (key.getModifiers().isShiftDown())
            proc.redoEdit();
        else
            proc.undoEdit();
        return true;
    }

    return false;
}
} // namespace acna

