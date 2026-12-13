#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
MainView::MainView (SynthFrameworkAudioProcessor& p)
    : keyboard (p.keyboardState),
      layer1 (p.state, 0),
      layer2 (p.state, 1),
      envelope (p.state)
{
    keyboard.setOctaveForMiddleC (4);

    octaveDown.setTitle ("Octave down (Z)");
    octaveUp.setTitle ("Octave up (X)");

    for (auto* c : std::initializer_list<Component*> { &layer1, &layer2, &envelope, &keyboard, &octaveDown, &octaveUp })
        addAndMakeVisible (c);
}

void MainView::showOctave (int octaveForAKey)
{
    octaveName = "OCT C" + String (octaveForAKey - 1);
    repaint (octaveLabelArea);
}

void MainView::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (18);
    r.removeFromBottom (20);
    r.reduce (22, 0);

    headerArea = r.removeFromTop (38);
    r.removeFromTop (12);

    octaveArea = headerArea.withLeft (headerArea.getRight() - 142).withSizeKeepingCentre (142, 34);
    {
        auto o = octaveArea.reduced (3);
        octaveDown.setBounds (o.removeFromLeft (30));
        octaveUp.setBounds (o.removeFromRight (30));
        octaveLabelArea = o;
    }

    auto main = r.removeFromTop (320);
    r.removeFromTop (12);

    envelope.setBounds (main.removeFromRight (276));
    main.removeFromRight (12);
    layer1.setBounds (main.removeFromTop ((main.getHeight() - 12) / 2));
    main.removeFromTop (12);
    layer2.setBounds (main);

    keyboardPanel = r;
    auto k = r.reduced (8);
    keyboardHint = k.removeFromTop (12).reduced (4, 0);
    k.removeFromTop (6);
    keyboard.setBounds (k);
    keyboard.setKeyWidth ((float) k.getWidth() / 30.0f);
}

void MainView::paint (Graphics& g)
{
    vg::drawBackground (g, getLocalBounds().toFloat());

    // ---- header: logo tile, wordmark, tag
    auto h = headerArea;
    auto tile = h.removeFromLeft (38).toFloat();
    h.removeFromLeft (12);

    DropShadow (Colour (0x593c0014), 16, { 0, 6 }).drawForRectangle (g, tile.toNearestInt());
    g.setGradientFill (ColourGradient (Colour (0xff2a0d19), tile.getTopLeft(), Colour (0xff12050b), tile.getBottomRight(), false));
    g.fillRoundedRectangle (tile, 11.0f);
    g.setColour (vg::colours::highlight);
    g.drawRoundedRectangle (tile.reduced (0.5f), 11.0f, 1.0f);
    g.setColour (vg::colours::layer1);
    g.fillPath (vg::logoPath (Rectangle<float> (20.0f, 22.0f).withCentre (tile.getCentre())));

    g.setColour (vg::colours::ink);
    g.setFont (vg::labelFont (21.0f, 0.06f));
    const String wordmark ("VAGABOND SYNTH");
    const int wordWidth = GlyphArrangement::getStringWidthInt (g.getCurrentFont(), wordmark) + 4;
    g.drawText (wordmark, h.removeFromLeft (wordWidth), Justification::centredLeft, false);
    h.removeFromLeft (10);

    auto tag = h.removeFromLeft (70).withSizeKeepingCentre (70, 20).toFloat();
    g.setColour (vg::colours::ink.withAlpha (0.85f));
    g.fillRoundedRectangle (tag, 6.0f);
    g.setColour (Colour (0xffff8aae));
    g.setFont (vg::valueFont (11.0f));
    g.drawText ("OSC2x", tag, Justification::centred, false);

    // ---- octave stepper
    vg::drawSmokePanel (g, octaveArea.toFloat(), 11.0f);
    g.setColour (Colour (0xffff8aae));
    g.setFont (vg::valueFont (12.0f));
    g.drawText (octaveName, octaveLabelArea, Justification::centred, false);

    // ---- keyboard panel
    vg::drawSmokePanel (g, keyboardPanel.toFloat());
    g.setColour (vg::colours::muted);
    g.setFont (vg::valueFont (10.0f));
    g.drawText ("KEYS  A W S E D F T G Y H U J K O L P ;", keyboardHint, Justification::centredLeft, false);
    g.drawText ("Z / X  OCTAVE", keyboardHint, Justification::centredRight, false);
}

//==============================================================================
SynthFrameworkAudioProcessorEditor::SynthFrameworkAudioProcessorEditor (SynthFrameworkAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), view (p)
{
    view.setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (view);

    view.octaveDown.onClick = [this] { setKeyboardOctave (keyboardOctave - 1); };
    view.octaveUp.onClick   = [this] { setKeyboardOctave (keyboardOctave + 1); };

    // Scales the whole design; the aspect ratio stays fixed.
    setResizable (true, true);
    setResizeLimits (MainView::designWidth * 3 / 4, MainView::designHeight * 3 / 4,
                     MainView::designWidth * 2,     MainView::designHeight * 2);
    getConstrainer()->setFixedAspectRatio ((double) MainView::designWidth / MainView::designHeight);
    setSize (MainView::designWidth, MainView::designHeight);
    setKeyboardOctave (keyboardOctave);   // after setSize: the visible key range depends on the keyboard's width

    // Keep the computer keyboard routed to the piano: no other control steals focus when clicked.
    std::function<void (Component&)> disableFocus = [&] (Component& parent)
    {
        for (auto* child : parent.getChildren())
        {
            if (child == &view.keyboard)
                continue;

            child->setWantsKeyboardFocus (false);
            child->setMouseClickGrabsKeyboardFocus (false);
            disableFocus (*child);
        }
    };
    disableFocus (*this);

    // Grab focus once the editor is on screen so typing plays notes straight away.
    Component::SafePointer<MidiKeyboardComponent> safeKeyboard (&view.keyboard);
    MessageManager::callAsync ([safeKeyboard]
    {
        if (safeKeyboard != nullptr && safeKeyboard->isShowing())
            safeKeyboard->grabKeyboardFocus();
    });
}

SynthFrameworkAudioProcessorEditor::~SynthFrameworkAudioProcessorEditor()
{
    view.setLookAndFeel (nullptr);
}

void SynthFrameworkAudioProcessorEditor::setKeyboardOctave (int octave)
{
    keyboardOctave = jlimit (2, 8, octave);
    processor.keyboardState.allNotesOff (0);   // avoid stuck notes when the mapping moves
    view.keyboard.setKeyPressBaseOctave (keyboardOctave);
    // Show 30 white keys starting one octave below the A key's note. With the scroll buttons hidden
    // the keyboard can't scroll, so the visible window is set as its range instead.
    const int lowest = jlimit (12, 72, keyboardOctave * 12 - 12);
    view.keyboard.setAvailableRange (lowest, lowest + 50);
    view.showOctave (keyboardOctave);
}

bool SynthFrameworkAudioProcessorEditor::keyPressed (const KeyPress& key)
{
    // Note keys are handled by the keyboard component; unmapped keys arrive here.
    const auto c = CharacterFunctions::toLowerCase (key.getTextCharacter());

    if (c == 'z') { setKeyboardOctave (keyboardOctave - 1); return true; }
    if (c == 'x') { setKeyboardOctave (keyboardOctave + 1); return true; }

    return false;
}

//==============================================================================
void SynthFrameworkAudioProcessorEditor::paint (Graphics& g)
{
    vg::drawBackground (g, getLocalBounds().toFloat());
}

void SynthFrameworkAudioProcessorEditor::resized()
{
    view.setBounds (0, 0, MainView::designWidth, MainView::designHeight);
    view.setTransform (AffineTransform::scale ((float) getWidth() / (float) MainView::designWidth));
}
