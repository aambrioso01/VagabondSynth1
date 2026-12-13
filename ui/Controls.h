/*
    Reusable Smoked glass controls, each bound to a parameter in the processor's state.
*/
#pragma once

#include <JuceHeader.h>
#include "Theme.h"

//==============================================================================
/** A small square-ish button showing an icon or a short text. Selected = filled with the accent. */
class Chip : public juce::Button
{
public:
    Chip (const juce::String& name, juce::Colour accent, juce::Path icon = {});

    void setSelected (bool shouldBeSelected);
    bool isSelected() const noexcept { return selected; }

    void paintButton (juce::Graphics&, bool isHighlighted, bool isDown) override;

private:
    juce::Colour accent;
    juce::Path icon;
    bool selected = false;
};

//==============================================================================
/** A grid of Chips that picks one option of a choice parameter. */
class ChoiceGroup : public juce::Component
{
public:
    ChoiceGroup (juce::RangedAudioParameter&, const juce::StringArray& labels, juce::Colour accent,
                 int columns, int gap, const juce::Array<juce::Path>& icons = {});

    int getSelectedIndex() const noexcept { return selectedIndex; }
    std::function<void()> onChange;

    void resized() override;

private:
    void showSelected (int index);

    juce::OwnedArray<Chip> chips;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    int columns, gap, selectedIndex = -1;
};

//==============================================================================
/** A rotary knob with a label above and a value readout below. */
class Knob : public juce::Component
{
public:
    using Formatter = std::function<juce::String (double)>;

    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label,
          juce::Colour accent, Formatter format);

    void paint (juce::Graphics&) override;
    void resized() override;

    juce::Slider slider;

    static constexpr int preferredWidth = 70, preferredHeight = 96;

private:
    juce::String label;
    juce::Colour accent;
    Formatter format;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
/** A vertical fader with a value readout and a short label underneath. */
class Fader : public juce::Component
{
public:
    Fader (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& shortLabel,
           juce::Colour accent, Knob::Formatter format);

    void paint (juce::Graphics&) override;
    void resized() override;

    juce::Slider slider;
    std::function<void()> onChange;

private:
    juce::String label;
    juce::Colour accent;
    Knob::Formatter format;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
/** The on-screen keyboard, drawn to match the theme. */
class SynthKeyboard : public juce::MidiKeyboardComponent
{
public:
    SynthKeyboard (juce::MidiKeyboardState&);

    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour textColour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour noteFillColour) override;
    juce::String getWhiteNoteText (int note) override;
};

//==============================================================================
namespace vg::format
{
    juce::String percent (double v);
    juce::String hertz (double v);
    juce::String twoDecimals (double v);
    juce::String milliseconds (double v);
}
