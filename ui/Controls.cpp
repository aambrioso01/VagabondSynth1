#include "Controls.h"

using namespace juce;

//==============================================================================
Chip::Chip (const String& name, Colour accentColour, Path iconPath)
    : Button (name), accent (accentColour), icon (std::move (iconPath))
{
    setMouseCursor (MouseCursor::PointingHandCursor);
    setTitle (name);
}

void Chip::setSelected (bool shouldBeSelected)
{
    if (selected != shouldBeSelected)
    {
        selected = shouldBeSelected;
        repaint();
    }
}

void Chip::paintButton (Graphics& g, bool isHighlighted, bool isDown)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const auto radius = jmin (8.0f, r.getHeight() * 0.3f);

    Colour fill, border, content;

    if (selected)
    {
        fill = border = accent;
        content = vg::colours::ink;
    }
    else
    {
        fill    = isHighlighted ? vg::colours::chipHover : vg::colours::chipOff;
        border  = isHighlighted ? Colour (0x66ffffff) : vg::colours::hairline;
        content = isHighlighted ? Colours::white : vg::colours::chipText;
    }

    if (isDown && ! selected)
        fill = fill.brighter (0.2f);

    if (selected)
        DropShadow (Colour (0x40000000), 8, { 0, 3 }).drawForRectangle (g, r.toNearestInt());

    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (border);
    g.drawRoundedRectangle (r, radius, 1.0f);

    g.setColour (content);

    if (! icon.isEmpty())
    {
        auto iconArea = Rectangle<float> (20.0f, 17.0f).withCentre (r.getCentre());
        auto p = icon;
        p.applyTransform (AffineTransform::scale (iconArea.getWidth() / 16.0f, iconArea.getHeight() / 14.0f)
                              .translated (iconArea.getX(), iconArea.getY()));
        g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    else
    {
        g.setFont (vg::valueFont (12.0f));
        g.drawText (getName(), getLocalBounds(), Justification::centred, false);
    }
}

//==============================================================================
ChoiceGroup::ChoiceGroup (RangedAudioParameter& param, const StringArray& labels, Colour accent,
                          int numColumns, int gapBetween, const Array<Path>& icons)
    : columns (numColumns), gap (gapBetween)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* chip = chips.add (new Chip (labels[i], accent, i < icons.size() ? icons[i] : Path()));
        chip->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (chip);
    }

    attachment = std::make_unique<ParameterAttachment> (param, [this] (float v) { showSelected (roundToInt (v)); });
    attachment->sendInitialUpdate();
}

void ChoiceGroup::showSelected (int index)
{
    selectedIndex = index;

    for (int i = 0; i < chips.size(); ++i)
        chips[i]->setSelected (i == index);

    if (onChange)
        onChange();
}

void ChoiceGroup::resized()
{
    const int rows = (chips.size() + columns - 1) / columns;
    const int w = (getWidth()  - gap * (columns - 1)) / columns;
    const int h = (getHeight() - gap * (rows - 1)) / rows;

    for (int i = 0; i < chips.size(); ++i)
        chips[i]->setBounds ((i % columns) * (w + gap), (i / columns) * (h + gap), w, h);
}

//==============================================================================
static void setUpSlider (Slider& slider, Colour accent, AudioProcessorValueTreeState& state, const String& paramId)
{
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.getProperties().set ("accent", (int64) accent.getARGB());
    slider.setRepaintsOnMouseActivity (true);
    slider.setMouseCursor (MouseCursor::UpDownResizeCursor);

    if (auto* p = state.getParameter (paramId))
        slider.setTitle (p->getName (64));
}

static void setDoubleClickToDefault (Slider& slider, AudioProcessorValueTreeState& state, const String& paramId)
{
    if (auto* p = state.getParameter (paramId))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

static void drawValuePill (Graphics& g, Rectangle<int> area, const String& text, bool active, Colour accent)
{
    g.setFont (vg::valueFont (11.0f));

    if (active)
    {
        const auto w = jmin (area.getWidth(), GlyphArrangement::getStringWidthInt (g.getCurrentFont(), text) + 12);
        g.setColour (accent);
        g.fillRoundedRectangle (area.withSizeKeepingCentre (w, area.getHeight()).toFloat(), 6.0f);
    }

    g.setColour (active ? vg::colours::ink : vg::colours::text);
    g.drawText (text, area, Justification::centred, false);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& labelText,
            Colour accentColour, Formatter formatter)
    : label (labelText), accent (accentColour), format (std::move (formatter))
{
    setUpSlider (slider, accent, state, paramId);
    slider.setSliderStyle (Slider::RotaryVerticalDrag);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (160);
    slider.onValueChange = [this] { repaint(); };
    slider.onDragStart   = [this] { repaint(); };
    slider.onDragEnd     = [this] { repaint(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    setDoubleClickToDefault (slider, state, paramId);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedTop (16).withHeight (62).withSizeKeepingCentre (62, 62));
}

void Knob::paint (Graphics& g)
{
    vg::drawLabel (g, label, getLocalBounds().withHeight (13));
    drawValuePill (g, getLocalBounds().withTrimmedTop (80).withHeight (16), format (slider.getValue()),
                   slider.isMouseButtonDown(), accent);
}

//==============================================================================
Fader::Fader (AudioProcessorValueTreeState& state, const String& paramId, const String& shortLabel,
              Colour accentColour, Knob::Formatter formatter)
    : label (shortLabel), accent (accentColour), format (std::move (formatter))
{
    setUpSlider (slider, accent, state, paramId);
    slider.setSliderStyle (Slider::LinearVertical);
    slider.setSliderSnapsToMousePosition (false);
    slider.onValueChange = [this] { repaint(); if (onChange) onChange(); };
    slider.onDragStart   = [this] { repaint(); };
    slider.onDragEnd     = [this] { repaint(); };
    addAndMakeVisible (slider);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
    setDoubleClickToDefault (slider, state, paramId);
}

void Fader::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (13 + 6 + 16 + 6);
    slider.setBounds (r.withSizeKeepingCentre (30, r.getHeight()));
}

void Fader::paint (Graphics& g)
{
    auto r = getLocalBounds();
    vg::drawLabel (g, label, r.removeFromBottom (13));
    r.removeFromBottom (6);
    drawValuePill (g, r.removeFromBottom (16).expanded (6, 0), format (slider.getValue()),
                   slider.isMouseButtonDown(), accent);
}

//==============================================================================
SynthKeyboard::SynthKeyboard (MidiKeyboardState& s)
    : MidiKeyboardComponent (s, MidiKeyboardComponent::horizontalKeyboard)
{
    setScrollButtonsVisible (false);
    setOpaque (false);
    setBlackNoteLengthProportion (0.6f);
    setBlackNoteWidthProportion (0.6f);

    // The base class paints a background behind the keys; keep it see-through so the panel shows.
    for (int id : { (int) whiteNoteColourId, (int) shadowColourId, (int) keySeparatorLineColourId, (int) upDownButtonBackgroundColourId })
        setColour (id, juce::Colours::transparentBlack);
}

String SynthKeyboard::getWhiteNoteText (int note)
{
    return note % 12 == 0 ? MidiMessage::getMidiNoteName (note, true, true, getOctaveForMiddleC()) : String();
}

void SynthKeyboard::drawWhiteNote (int note, Graphics& g, Rectangle<float> area,
                                   bool isDown, bool isOver, Colour, Colour)
{
    auto r = area.reduced (1.0f, 0.0f);

    Path key;
    key.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 5.0f, 5.0f, false, false, true, true);

    if (isDown)
        g.setGradientFill (ColourGradient::vertical (Colour (0xffff8aae), r.getY() + r.getHeight() * 0.55f,
                                                     vg::colours::layer1, r.getBottom()));
    else
        g.setGradientFill (ColourGradient::vertical (isOver ? Colours::white : vg::colours::keyTop, r.getY() + r.getHeight() * 0.7f,
                                                     vg::colours::keyBottom, r.getBottom()));
    g.fillPath (key);

    if (isDown)
    {
        g.setColour (Colour (0x59780028));
        g.fillRect (r.withHeight (2.0f));
    }

    const auto text = getWhiteNoteText (note);
    if (text.isNotEmpty())
    {
        g.setColour (isDown ? vg::colours::ink : vg::colours::keyLabel);
        g.setFont (vg::valueFont (9.0f));
        g.drawText (text, r.removeFromBottom (18.0f), Justification::centred, false);
    }
}

void SynthKeyboard::drawBlackNote (int, Graphics& g, Rectangle<float> area, bool isDown, bool isOver, Colour)
{
    Path key;
    key.addRoundedRectangle (area.getX(), area.getY(), area.getWidth(), area.getHeight(), 4.0f, 4.0f, false, false, true, true);

    if (isDown)
        g.setGradientFill (ColourGradient::vertical (vg::colours::layer1, area.getY(), Colour (0xffb0244f), area.getBottom()));
    else
        g.setGradientFill (ColourGradient::vertical (isOver ? Colour (0xff4a1d30) : Colour (0xff3a1726), area.getY(),
                                                     vg::colours::ink, area.getY() + area.getHeight() * 0.3f));
    g.fillPath (key);

    g.setColour (Colours::black);
    g.strokePath (key, PathStrokeType (1.0f));
}

//==============================================================================
namespace vg::format
{
    String percent (double v)     { return String (roundToInt (v * 100.0)) + "%"; }
    String twoDecimals (double v) { return String (v, 2); }

    String hertz (double v)
    {
        if (v >= 1000.0)
            return String (v / 1000.0, v >= 10000.0 ? 1 : 2) + " kHz";
        return String (roundToInt (v)) + " Hz";
    }

    String milliseconds (double v)
    {
        if (v >= 1000.0) return String (v / 1000.0, 2) + " s";
        if (v < 10.0)    return String (v, 1) + " ms";
        return String (roundToInt (v)) + " ms";
    }
}
