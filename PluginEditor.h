#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "ui/VagabondLookAndFeel.h"
#include "ui/Panels.h"

//==============================================================================
/** Everything on screen, laid out at the design size of 900 x 600. The editor scales it. */
class MainView : public juce::Component
{
public:
    static constexpr int designWidth = 900, designHeight = 600;

    explicit MainView (SynthFrameworkAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

    void showOctave (int octaveForAKey);

    SynthKeyboard keyboard;
    Chip octaveDown { "-", vg::colours::layer1 }, octaveUp { "+", vg::colours::layer1 };

private:
    LayerPanel layer1, layer2;
    EnvelopePanel envelope;

    juce::String octaveName;
    juce::Rectangle<int> headerArea, octaveArea, octaveLabelArea, keyboardPanel, keyboardHint;
};

//==============================================================================
class SynthFrameworkAudioProcessorEditor  : public AudioProcessorEditor
{
public:
    SynthFrameworkAudioProcessorEditor (SynthFrameworkAudioProcessor&);
    ~SynthFrameworkAudioProcessorEditor() override;

    //==============================================================================
    void paint (Graphics&) override;
    void resized() override;
    bool keyPressed (const KeyPress&) override;

private:
    void setKeyboardOctave (int octave);

    SynthFrameworkAudioProcessor& processor;

    VagabondLookAndFeel lookAndFeel;
    MainView view;

    // Playable with the mouse or the computer keyboard (A W S E D F T G Y H U J K O L P ;)
    int keyboardOctave = 5;   // A key = MIDI note 60 (middle C)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthFrameworkAudioProcessorEditor)
};
