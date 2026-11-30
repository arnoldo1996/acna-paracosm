#include "Controls.h"
#include "Plugin/PluginProcessor.h"

namespace acna
{
Panel::Panel (juce::String title, juce::String subtitle)
    : titleText (std::move (title)), subtitleText (std::move (subtitle))
{
    setInterceptsMouseClicks (false, true);
}

void Panel::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);

    juce::ColourGradient fill (ParacosmLookAndFeel::panel, bounds.getX(), bounds.getY(),
                               ParacosmLookAndFeel::panelDeep, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (bounds, 8.0f);

    g.setColour (ParacosmLookAndFeel::line.withAlpha (0.8f));
    g.drawRoundedRectangle (bounds, 8.0f, 1.0f);

    // Modern accent rail along the top edge.
    g.setColour (accentColour.withAlpha (0.7f));
    g.fillRoundedRectangle (juce::Rectangle<float> (bounds.getX() + 14.0f, bounds.getY() + 1.0f,
                                                     bounds.getWidth() - 28.0f, 1.6f),
                            0.8f);

    g.setColour (accentColour);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ bounds.getX() + 18.0f,
                                                                    bounds.getY() + 18.0f }));

    g.setColour (ParacosmLookAndFeel::text);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText (titleText.toUpperCase(),
                getLocalBounds().reduced (26, 0).withHeight (30).withTrimmedTop (7),
                juce::Justification::centredLeft, true);

    if (subtitleText.isNotEmpty())
    {
        g.setColour (ParacosmLookAndFeel::textDim.withAlpha (0.9f));
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
        g.drawText (subtitleText, getLocalBounds().reduced (18, 0).withHeight (30).withTrimmedTop (7),
                    juce::Justification::centredRight, true);
    }
}

juce::Rectangle<int> Panel::getContentArea() const
{
    return getLocalBounds().reduced (12).withTrimmedTop (26);
}

ParamKnob::ParamKnob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                      const juce::String& displayName)
{
    name.setText (displayName.toUpperCase(), juce::dontSendNotification);
    name.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    name.setColour (juce::Label::textColourId, ParacosmLookAndFeel::textDim);
    name.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (name);

    slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 13);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                juce::MathConstants<float>::pi * 2.75f, true);
    slider.setColour (juce::Slider::textBoxTextColourId, ParacosmLookAndFeel::accentDim);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setDoubleClickReturnValue (false, 0.0);
    addAndMakeVisible (slider);

    if (auto* parameter = apvts.getParameter (paramId))
    {
        slider.textFromValueFunction = [parameter] (double value) {
            return parameter->getText ((float) value, 8);
        };
        slider.valueFromTextFunction = [parameter] (const juce::String& text) {
            return (double) parameter->getValueForText (text);
        };
    }

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void ParamKnob::resized()
{
    auto area = getLocalBounds();
    name.setBounds (area.removeFromTop (14));
    slider.setBounds (area);
}

ParamChoice::ParamChoice (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                          const juce::String& displayName)
{
    name.setText (displayName.toUpperCase(), juce::dontSendNotification);
    name.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    name.setColour (juce::Label::textColourId, ParacosmLookAndFeel::textDim);
    name.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (name);

    combo.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (combo);

    if (auto* parameter = apvts.getParameter (paramId))
    {
        auto items = parameter->getAllValueStrings();

        // Non-choice discrete parameters (e.g. AudioParameterInt) do not
        // provide value strings. Build a sensible list from their steps.
        if (items.isEmpty())
        {
            const int steps = parameter->getNumSteps();
            if (steps > 1 && steps <= 64)
            {
                for (int i = 0; i < steps; ++i)
                {
                    const float norm = (float) i / (float) (steps - 1);
                    items.add (parameter->getText (norm, 12));
                }
            }
        }

        if (! items.isEmpty())
            combo.addItemList (items, 1);
    }

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramId, combo);
}

void ParamChoice::resized()
{
    auto area = getLocalBounds();
    name.setBounds (area.removeFromTop (14));
    combo.setBounds (area.reduced (0, 1));
}

ParamToggle::ParamToggle (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                          const juce::String& displayName)
{
    toggle.setButtonText (displayName);
    addAndMakeVisible (toggle);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, toggle);
}

void ParamToggle::resized()
{
    toggle.setBounds (getLocalBounds());
}

KnobGrid::KnobGrid (juce::AudioProcessorValueTreeState& apvts, std::vector<ParamSpec> specs,
                    int columns, int maximumCellHeight)
    : numColumns (juce::jmax (1, columns)), maxCellHeight (juce::jmax (72, maximumCellHeight))
{
    for (const auto& spec : specs)
    {
        auto* knob = new ParamKnob (apvts, spec.id, spec.label);
        addAndMakeVisible (knob);
        knobs.add (knob);
    }
}

void KnobGrid::resized()
{
    const int count = knobs.size();
    if (count <= 0)
        return;

    const int columns = juce::jmin (numColumns, count);
    const int rows = (count + columns - 1) / columns;
    const int cellWidth = getWidth() / columns;
    const int cellHeight = juce::jmin (maxCellHeight, getHeight() / juce::jmax (1, rows));
    const int top = juce::jmax (0, (getHeight() - rows * cellHeight) / 2);

    for (int i = 0; i < count; ++i)
    {
        const int row = i / columns;
        const int column = i % columns;
        knobs[i]->setBounds (column * cellWidth, top + row * cellHeight, cellWidth, cellHeight);
    }
}

ScopeDisplay::ScopeDisplay (ACNAAudioProcessor& processor)
    : proc (processor)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}void ScopeDisplay::timerCallback()
{
    repaint();
}

void ScopeDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    g.setColour (ParacosmLookAndFeel::panelDeep);
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (ParacosmLookAndFeel::line.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 5.0f, 1.0f);

    g.setColour (ParacosmLookAndFeel::line.withAlpha (0.28f));
    for (int i = 1; i < 4; ++i)
    {
        const float y = bounds.getY() + bounds.getHeight() * (float) i / 4.0f;
        g.drawHorizontalLine ((int) y, bounds.getX() + 4.0f, bounds.getRight() - 4.0f);
    }
    for (int i = 1; i < 8; ++i)
    {
        const float x = bounds.getX() + bounds.getWidth() * (float) i / 8.0f;
        g.drawVerticalLine ((int) x, bounds.getY() + 4.0f, bounds.getBottom() - 4.0f);
    }

    const int write = proc.getScopeWriteIndex();
    juce::Path path;
    const float midY = bounds.getCentreY();
    const float amp = bounds.getHeight() * 0.42f;

    for (int i = 0; i < kScopeSize; ++i)
    {
        const int index = (write + i) % kScopeSize;
        const float sample = juce::jlimit (-1.0f, 1.0f, proc.getScopeSample (index));
        const float x = bounds.getX() + bounds.getWidth() * (float) i / (float) (kScopeSize - 1);
        const float y = midY - sample * amp;

        if (i == 0)
            path.startNewSubPath (x, y);
        else
            path.lineTo (x, y);
    }

    if (! path.isEmpty())
    {
        auto fillPath = path;
        fillPath.lineTo (bounds.getRight(), bounds.getBottom());
        fillPath.lineTo (bounds.getX(), bounds.getBottom());
        fillPath.closeSubPath();

        juce::ColourGradient fill (ParacosmLookAndFeel::cyan.withAlpha (0.22f),
                                   bounds.getCentreX(), midY,
                                   juce::Colours::transparentBlack,
                                   bounds.getCentreX(), bounds.getBottom(), false);
        g.setGradientFill (fill);
        g.fillPath (fillPath);
    }

    g.setColour (ParacosmLookAndFeel::cyan.withAlpha (0.16f));
    g.strokePath (path, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ParacosmLookAndFeel::cyan);
    g.strokePath (path, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

std::unique_ptr<juce::Label> makeInfoLabel (const juce::String& text, float height, juce::Colour colour, bool bold)
{
    auto label = std::make_unique<juce::Label>();
    label->setText (text, juce::dontSendNotification);
    label->setFont (juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain)));
    label->setColour (juce::Label::textColourId, colour);
    label->setJustificationType (juce::Justification::centredLeft);
    return label;
}

CaptureMeter::CaptureMeter (ACNAAudioProcessor& processor)
    : proc (processor)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (12);
}

void CaptureMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    auto bar = bounds.removeFromBottom (5.0f);
    bounds.removeFromBottom (4.0f);

    const bool capturing = proc.isCapturing();
    const bool hasMaterial = proc.hasCapturedMaterial();
    const float progress = capturing ? proc.getCaptureProgress()
                                     : (hasMaterial ? juce::jlimit (0.0f, 1.0f,
                                                          (float) proc.getCapturedLength()
                                                              / (float) juce::jmax (1, (int) (proc.getCurrentSampleRate() * 8.0)))
                                                    : 0.0f);

    juce::String text = "NO MATERIAL";
    if (capturing)
        text = "CAPTURING " + juce::String (juce::roundToInt (progress * 100.0f)) + "%";
    else if (hasMaterial)
        text = "MATERIAL " + juce::String ((double) proc.getCapturedLength() / proc.getCurrentSampleRate(), 2) + " s";

    g.setColour (capturing ? ParacosmLookAndFeel::accent : ParacosmLookAndFeel::textDim);
    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.drawText (text, bounds, juce::Justification::centredRight, false);

    g.setColour (ParacosmLookAndFeel::line);
    g.fillRoundedRectangle (bar, 2.0f);
    if (progress > 0.0f)
    {
        g.setColour (capturing ? ParacosmLookAndFeel::accent : ParacosmLookAndFeel::accentDim);
        g.fillRoundedRectangle (bar.withWidth (bar.getWidth() * progress), 2.0f);
    }
}

std::unique_ptr<juce::TextButton> makeActionButton (const juce::String& text)
{
    auto button = std::make_unique<juce::TextButton> (text);
    button->setColour (juce::TextButton::buttonColourId, ParacosmLookAndFeel::panelDeep);
    return button;
}
} // namespace acna
