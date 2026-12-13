/*
    Draws the knobs and faders in code (no image strips).
    A slider's accent colour comes from its "accent" property, set by Knob and Fader.
*/
#pragma once

#include <JuceHeader.h>
#include "Theme.h"

class VagabondLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VagabondLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

    int getSliderThumbRadius (juce::Slider&) override { return 7; }

    static juce::Colour accentOf (const juce::Component&);

private:
    juce::SharedResourcePointer<vg::EmbeddedFonts> fonts;   // keeps the embedded fonts loaded
};
