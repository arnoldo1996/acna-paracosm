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

    static juce::Colour background;
    static juce::Colour panel;
    static juce::Colour panelDeep;
    static juce::Colour line;
    static juce::Colour accent;
    static juce::Colour accentDim;
    static juce::Colour cyan;
    static juce::Colour violet;
    static juce::Colour magenta;
    static juce::Colour lime;
    static juce::Colour amber;
    static juce::Colour text;
    static juce::Colour textDim;
    static juce::Colour warning;

    /** Re-read the Brand System surface palette. */
    static void refreshBrandPalette();

    /** Re-apply the cached JUCE colour IDs after a theme change. */
    void refreshColours();
};
} // namespace acna
