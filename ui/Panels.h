/*
    The two main sections of the editor: one panel per synth layer, and the shared envelope.
*/
#pragma once

#include <JuceHeader.h>
#include "Controls.h"

//==============================================================================
/** Wave, volume, filter type, cutoff and resonance for one layer. */
class LayerPanel : public juce::Component
{
public:
    /** layerIndex 0 = Layer 1 (parameter ids without suffix), 1 = Layer 2 (suffix "2"). */
    LayerPanel (juce::AudioProcessorValueTreeState&, int layerIndex);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    int index;
    juce::Colour accent;

    ChoiceGroup wave, filterType;
    Knob volume, cutoff, resonance;

    juce::Rectangle<int> stripArea, waveHeader, filterHeader;
    int dividerX = 0;
};

//==============================================================================
/** The ADSR shared by both layers: a curve display over four faders. */
class EnvelopePanel : public juce::Component
{
public:
    explicit EnvelopePanel (juce::AudioProcessorValueTreeState&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    float normalised (const juce::String& paramId) const;

    juce::AudioProcessorValueTreeState& state;
    Fader attack, decay, sustain, release;
    juce::Rectangle<int> header, display;
};
