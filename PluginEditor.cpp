#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SynthFrameworkAudioProcessorEditor::SynthFrameworkAudioProcessorEditor (SynthFrameworkAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), oscGui(p), envGui(p), filterGui(p), oscGui2(p), envGui2(p), filterGui2(p),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize (800, 570);
    
    //images
    image_background1_png = ImageCache::getFromMemory(pngBinaries::background1_png, pngBinaries::background1_pngSize);

    addAndMakeVisible(&oscGui);
    addAndMakeVisible(&envGui);
    addAndMakeVisible(&filterGui);

    addAndMakeVisible(&oscGui2);
    addAndMakeVisible(&envGui2);
    addAndMakeVisible(&filterGui2);

    keyboard.setAvailableRange (24, 108);
    keyboard.setLowestVisibleKey (48);
    keyboard.setKeyWidth (24.0f);
    keyboard.setOctaveForMiddleC (4);
    setKeyboardOctave (keyboardOctave);
    addAndMakeVisible (keyboard);

    // Keep the computer keyboard routed to the piano: no other control steals focus when clicked.
    std::function<void (Component&)> disableFocus = [&] (Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (child == &keyboard)
                continue;

            child->setWantsKeyboardFocus (false);
            child->setMouseClickGrabsKeyboardFocus (false);
            disableFocus (*child);
        }
    };
    disableFocus (*this);

    // Grab focus once the editor is on screen so typing plays notes straight away.
    Component::SafePointer<MidiKeyboardComponent> safeKeyboard (&keyboard);
    MessageManager::callAsync ([safeKeyboard]
    {
        if (safeKeyboard != nullptr && safeKeyboard->isShowing())
            safeKeyboard->grabKeyboardFocus();
    });
}

void SynthFrameworkAudioProcessorEditor::setKeyboardOctave (int octave)
{
    keyboardOctave = jlimit (2, 8, octave);
    processor.keyboardState.allNotesOff (0);   // avoid stuck notes when the mapping moves
    keyboard.setKeyPressBaseOctave (keyboardOctave);
    keyboard.setLowestVisibleKey (jlimit (24, 108 - 30, keyboardOctave * 12 - 12));
    repaint();
}

bool SynthFrameworkAudioProcessorEditor::keyPressed (const KeyPress& key)
{
    // Note keys are handled by the keyboard component; unmapped keys arrive here.
    const auto c = CharacterFunctions::toLowerCase (key.getTextCharacter());

    if (c == 'z') { setKeyboardOctave (keyboardOctave - 1); return true; }
    if (c == 'x') { setKeyboardOctave (keyboardOctave + 1); return true; }

    return false;
}

SynthFrameworkAudioProcessorEditor::~SynthFrameworkAudioProcessorEditor()
{
}

//==============================================================================
void SynthFrameworkAudioProcessorEditor::paint (Graphics& g)
{
    g.drawImage(image_background1_png, 0, 0, 800, 570, 0, 0, 801, 571);

    g.setColour (Colours::white);
    g.setFont (FontOptions (13.0f));
    g.drawText ("Play with your keyboard: A W S E D F T G Y H U J K O L P ;     Z / X = octave down / up     (C"
                    + String (keyboardOctave - 1) + ")",
                keyboard.getBounds().translated (0, -22).withHeight (20),
                Justification::centredLeft);
}

void SynthFrameworkAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    
    Rectangle<int> area = getLocalBounds();
    Rectangle<int> synth = area.removeFromTop(area.getHeight() / 3);

    const int componentWidth = 200;
    const int componentHeight = 200;
    
    oscGui.setBounds(synth.removeFromLeft(componentWidth).removeFromTop(componentHeight));
    filterGui.setBounds(synth.removeFromLeft(componentWidth).removeFromTop(componentHeight));
    envGui.setBounds(synth.removeFromLeft(componentWidth).removeFromTop(componentHeight));

    oscGui2.setBounds(area.removeFromLeft(componentWidth).removeFromTop(componentHeight));
    filterGui2.setBounds(area.removeFromLeft(componentWidth).removeFromTop(componentHeight));
    envGui2.setBounds(area.removeFromLeft(componentWidth).removeFromTop(componentHeight));

    keyboard.setBounds (getLocalBounds().removeFromBottom (110).reduced (10, 10));
}