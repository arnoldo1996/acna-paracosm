#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace acna
{
class ParacosmLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ParacosmLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    void drawTabButton (juce::TabBarButton&, juce::Graphics&, bool isMouseOver, bool isMouseDown) override;

    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    static const juce::Colour background;
    static const juce::Colour panel;
    static const juce::Colour panelDeep;
    static const juce::Colour line;
    static const juce::Colour accent;
    static const juce::Colour accentDim;
    static const juce::Colour cyan;
    static const juce::Colour violet;
    static const juce::Colour magenta;
    static const juce::Colour lime;
    static const juce::Colour amber;
    static const juce::Colour text;
    static const juce::Colour textDim;
    static const juce::Colour warning;
};
} // namespace acna
