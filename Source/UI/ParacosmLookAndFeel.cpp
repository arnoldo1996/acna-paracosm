#include "ParacosmLookAndFeel.h"

#include "AcnaBrandTheme.h"

namespace acna
{
juce::Colour ParacosmLookAndFeel::background { 0xff07080d };
juce::Colour ParacosmLookAndFeel::panel { 0xff121520 };
juce::Colour ParacosmLookAndFeel::panelDeep { 0xff0a0c13 };
juce::Colour ParacosmLookAndFeel::line { 0xff262c3d };
juce::Colour ParacosmLookAndFeel::cyan { 0xff4ce7ff };
juce::Colour ParacosmLookAndFeel::violet { 0xff8b5cff };
juce::Colour ParacosmLookAndFeel::magenta { 0xffff54d4 };
juce::Colour ParacosmLookAndFeel::lime { 0xffc9ff5e };
juce::Colour ParacosmLookAndFeel::amber { 0xffffb75c };
juce::Colour ParacosmLookAndFeel::accent { 0xff4ce7ff };
juce::Colour ParacosmLookAndFeel::accentDim { 0xff2c8b9d };
juce::Colour ParacosmLookAndFeel::text { 0xffeef1fb };
juce::Colour ParacosmLookAndFeel::textDim { 0xff7d879f };
juce::Colour ParacosmLookAndFeel::warning { 0xffff5f7d };

void ParacosmLookAndFeel::refreshBrandPalette()
{
    const auto& p = acna::brandtheme::palette();
    background = p.background;
    panel = p.surface;
    panelDeep = p.backgroundAlt;
    line = p.border;
    text = p.text;
    textDim = p.textMuted;
    accent = p.accent;
    accentDim = p.accentDim;
    warning = p.danger;
    cyan = p.secondary;
    violet = p.secondarySoft;
    magenta = p.secondaryDim;
    lime = p.success;
    amber = p.warning;
}

struct ParacosmBrandThemeInit
{
    ParacosmBrandThemeInit()
    {
        acna::brandtheme::initProduct (acna::brandtheme::Product::Paracosm);
        ParacosmLookAndFeel::refreshBrandPalette();
        acna::brandtheme::addListener ([] { ParacosmLookAndFeel::refreshBrandPalette(); });
    }
} paracosmBrandThemeInit;

ParacosmLookAndFeel::ParacosmLookAndFeel()
{
    refreshColours();
}

void ParacosmLookAndFeel::refreshColours()
{
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Label::textColourId, text);
    setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::rotarySliderFillColourId, cyan);
    setColour (juce::Slider::rotarySliderOutlineColourId, line);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::backgroundColourId, panelDeep);
    setColour (juce::ComboBox::outlineColourId, line);
    setColour (juce::ComboBox::arrowColourId, cyan);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cyan.withAlpha (0.18f));
    setColour (juce::PopupMenu::highlightedTextColourId, text);
    setColour (juce::TextButton::buttonColourId, panelDeep);
    setColour (juce::TextButton::buttonOnColourId, cyan);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, background);
    setColour (juce::ToggleButton::textColourId, text);
    setColour (juce::ToggleButton::tickColourId, cyan);
    setColour (juce::ToggleButton::tickDisabledColourId, textDim);
    setColour (juce::TabbedComponent::backgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedComponent::outlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedButtonBar::tabOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TabbedButtonBar::tabTextColourId, textDim);
    setColour (juce::TabbedButtonBar::frontTextColourId, text);
    setColour (juce::TextEditor::backgroundColourId, panelDeep);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, line);
}

void ParacosmLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
    const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto circle = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
    const float radius = diameter * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float lineWidth = juce::jmax (1.8f, diameter * 0.055f);

    // Recessed metal/glass centre.
    juce::ColourGradient centreFill (panel.brighter (0.10f), circle.getCentreX(), circle.getY(),
                                     panelDeep, circle.getCentreX(), circle.getBottom(), false);
    g.setGradientFill (centreFill);
    g.fillEllipse (circle);
    g.setColour (line.withAlpha (0.9f));
    g.drawEllipse (circle.reduced (1.0f), 1.0f);

    juce::Path backgroundArc;
    backgroundArc.addCentredArc (circle.getCentreX(), circle.getCentreY(),
                                 radius - lineWidth, radius - lineWidth, 0.0f,
                                 rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (line.withAlpha (0.55f));
    g.strokePath (backgroundArc, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc (circle.getCentreX(), circle.getCentreY(),
                            radius - lineWidth, radius - lineWidth, 0.0f,
                            rotaryStartAngle, angle, true);

    juce::ColourGradient arcGradient (cyan, circle.getX(), circle.getY(),
                                      violet, circle.getRight(), circle.getBottom(), false);
    auto glow = arcGradient;
    glow.multiplyOpacity (0.20f);
    g.setGradientFill (glow);
    g.strokePath (valueArc, juce::PathStrokeType (lineWidth * 2.8f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    g.setGradientFill (arcGradient);
    g.strokePath (valueArc, juce::PathStrokeType (lineWidth, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    juce::Path pointer;
    const float pointerLength = radius * 0.56f;
    const float pointerThickness = juce::jmax (1.6f, diameter * 0.032f);
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius * 0.70f, pointerThickness,
                                 pointerLength, pointerThickness * 0.5f);
    pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (circle.getCentreX(),
                                                                               circle.getCentreY()));
    g.setColour (text);
    g.fillPath (pointer);

    juce::ColourGradient dot (juce::Colours::white, circle.getCentreX(), circle.getCentreY(),
                              cyan, circle.getCentreX() + diameter * 0.05f, circle.getCentreY(), true);
    g.setGradientFill (dot);
    g.fillEllipse (juce::Rectangle<float> (diameter * 0.07f, diameter * 0.07f)
                       .withCentre (circle.getCentre()));
}

void ParacosmLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool, bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();

    if (on)
    {
        juce::ColourGradient grad (cyan.withAlpha (0.85f), bounds.getX(), bounds.getY(),
                                   violet.withAlpha (0.85f), bounds.getRight(), bounds.getBottom(), false);
        g.setGradientFill (grad);
    }
    else
    {
        g.setColour (backgroundColour);
    }

    g.fillRoundedRectangle (bounds, 5.0f);

    if (! on)
    {
        if (button.isMouseOver (true))
        {
            g.setColour (cyan.withAlpha (0.08f));
            g.fillRoundedRectangle (bounds, 5.0f);
        }
        g.setColour (button.isMouseButtonDown() ? cyan.withAlpha (0.7f) : line);
        g.drawRoundedRectangle (bounds, 5.0f, 1.0f);
    }
}

void ParacosmLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                            bool, bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();

    g.setColour (on ? cyan.withAlpha (0.10f) : panelDeep);
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (on ? cyan.withAlpha (0.65f) : line);
    g.drawRoundedRectangle (bounds, 5.0f, on ? 1.2f : 1.0f);

    const auto light = juce::Rectangle<float> (12.0f, 12.0f)
                           .withCentre ({ bounds.getX() + 13.0f, bounds.getCentreY() });

    if (on)
    {
        g.setColour (cyan.withAlpha (0.18f));
        g.fillEllipse (light.expanded (3.0f));
    }

    g.setColour (on ? cyan : textDim);
    g.fillEllipse (light);
    g.setColour (on ? text : textDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f)));
    g.drawText (button.getButtonText(), bounds.withTrimmedLeft (26.0f),
                juce::Justification::centredLeft, true);
}

void ParacosmLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                        int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    juce::ColourGradient fill (panelDeep.brighter (0.05f), bounds.getX(), bounds.getY(),
                               panelDeep, bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (fill);
    g.fillRoundedRectangle (bounds, 5.0f);
    g.setColour (box.hasKeyboardFocus (true) ? cyan.withAlpha (0.8f) : line);
    g.drawRoundedRectangle (bounds, 5.0f, 1.0f);

    juce::Path arrow;
    const float cx = (float) width - 14.0f;
    const float cy = (float) height * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (cyan);
    g.fillPath (arrow);
}

void ParacosmLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (9, 1, box.getWidth() - 28, box.getHeight() - 2);
    label.setFont (juce::Font (juce::FontOptions (11.0f)));
}

void ParacosmLookAndFeel::drawTabButton (juce::TabBarButton& button, juce::Graphics& g,
                                         bool isMouseOver, bool isMouseDown)
{
    const auto bounds = button.getLocalBounds().toFloat();
    const bool front = button.isFrontTab();

    if (front)
    {
        g.setColour (cyan.withAlpha (0.07f));
        g.fillRoundedRectangle (bounds.reduced (2.0f, 2.0f), 5.0f);
    }
    else if (isMouseOver || isMouseDown)
    {
        g.setColour (juce::Colours::white.withAlpha (0.03f));
        g.fillRoundedRectangle (bounds.reduced (2.0f, 2.0f), 5.0f);
    }

    g.setColour (front ? text : textDim);
    g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    g.drawText (button.getButtonText().toUpperCase(), bounds.reduced (6.0f, 0.0f),
                juce::Justification::centred, true);

    if (front)
    {
        g.setColour (cyan);
        g.fillRoundedRectangle (juce::Rectangle<float> (bounds.getX() + 10.0f,
                                                         bounds.getBottom() - 2.0f,
                                                         bounds.getWidth() - 20.0f, 2.0f),
                                1.0f);
    }
}

juce::Font ParacosmLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (11.0f));
}

juce::Font ParacosmLookAndFeel::getTextButtonFont (juce::TextButton&, int)
{
    return juce::Font (juce::FontOptions (10.5f, juce::Font::bold));
}
} // namespace acna

