#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "sliders/dirtyLookAndFeel1.h"

//==============================================================================
/*
*/
class Filter    : public Component
{
public:
    Filter(SynthFrameworkAudioProcessor&);
    ~Filter() override;

    void paint (Graphics&) override;
    void resized() override;

private:

    Slider filterCutoff;
    Slider filterRes;
    
    ComboBox filterMenu;
    
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> filterTypeVal;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> filterVal;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> resVal;

    //instance of look and feel with custom png: knob1
    DirtyLookAndFeel1 filterLookAndFeel;

    // This reference is provided as a quick way for your editor to
    // access the processor object that created it.
    SynthFrameworkAudioProcessor& processor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Filter)
};
