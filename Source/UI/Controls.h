#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "UI/ParacosmLookAndFeel.h"

namespace acna
{
class ACNAAudioProcessor;

struct ParamSpec
{
    const char* id;
    const char* label;
};

/** Framed panel with a small-caps title. */
class Panel : public juce::Component
{
public:
    explicit Panel (juce::String title, juce::String subtitle = {});
    void paint (juce::Graphics&) override;
    juce::Rectangle<int> getContentArea() const;
    void setAccentColour (juce::Colour c) { accentColour = c; }

private:
    juce::String titleText;
    juce::String subtitleText;
    juce::Colour accentColour = ParacosmLookAndFeel::accent;
};

class ParamKnob : public juce::Component
{
public:
    ParamKnob (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
               const juce::String& displayName);
    void resized() override;

private:
    juce::Label name;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class ParamChoice : public juce::Component
{
public:
    ParamChoice (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                 const juce::String& displayName);
    void resized() override;

private:
    juce::Label name;
    juce::ComboBox combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class ParamToggle : public juce::Component
{
public:
    ParamToggle (juce::AudioProcessorValueTreeState& apvts, const juce::String& paramId,
                 const juce::String& displayName);
    void resized() override;

private:
    juce::ToggleButton toggle;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

/** Simple grid of knobs, four per row by default. */
class KnobGrid : public juce::Component
{
public:
    KnobGrid (juce::AudioProcessorValueTreeState& apvts, std::vector<ParamSpec> specs,
              int columns = 4, int maximumCellHeight = 120);
    void resized() override;

private:
    juce::OwnedArray<ParamKnob> knobs;
    int numColumns = 4;
    int maxCellHeight = 120;
};

/** Live oscilloscope fed by the processor's lock-free scope ring. */
class ScopeDisplay : public juce::Component, private juce::Timer
{
public:
    explicit ScopeDisplay (ACNAAudioProcessor& processor);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    ACNAAudioProcessor& proc;
};

/** Capture progress / material-length bar for REGENESIS. */
class CaptureMeter : public juce::Component, private juce::Timer
{
public:
    explicit CaptureMeter (ACNAAudioProcessor& processor);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }
    ACNAAudioProcessor& proc;
};

std::unique_ptr<juce::Label> makeInfoLabel (const juce::String& text, float height,
                                            juce::Colour colour = ParacosmLookAndFeel::textDim,
                                            bool bold = false);
std::unique_ptr<juce::TextButton> makeActionButton (const juce::String& text);
} // namespace acna
