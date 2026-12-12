#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Oscillator.h"
#include "Oscillator2.h"
#include "Envelope.h"
#include "Filter.h"
#include "Filter2.h"
#include "resources/pngBinaries.h"

//==============================================================================
/**
*/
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

    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    SynthFrameworkAudioProcessor& processor;

    Oscillator oscGui;
    Envelope envGui;
    Filter filterGui;

    Oscillator2 oscGui2;
    Envelope envGui2;
    Filter2 filterGui2;

    // Playable with the mouse or the computer keyboard (A W S E D F T G Y H U J K O L P ;)
    MidiKeyboardComponent keyboard;
    int keyboardOctave = 5;   // A key = MIDI note 60 (middle C)

    // images
    Image image_background1_png;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynthFrameworkAudioProcessorEditor)
};
