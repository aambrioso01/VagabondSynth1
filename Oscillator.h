#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "sliders/dirtyLookAndFeel1.h"

class Oscillator : public Component, private ComboBox::Listener
{
public:

    Oscillator(SynthFrameworkAudioProcessor&);
    ~Oscillator() override;

    void paint(Graphics&) override;
    void resized() override;

    void comboBoxChanged(ComboBox*) override;

private:
    ComboBox oscMenu;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> waveSelection;
    
    /*
    // default slider
    Slider midiVolume;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> volVal;
    */
    /*
    TextButton harmonButton;
    Label harmonLabel;
    */
    
    // custom slider JARVIS
    Slider midiVolume;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> volVal;
  
    //instance of look and feel with custom png: knob1
    DirtyLookAndFeel1 oscLookAndFeel;
    
    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    SynthFrameworkAudioProcessor& processor;

};