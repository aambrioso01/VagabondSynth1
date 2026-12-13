#include "Panels.h"

using namespace juce;

namespace
{
    String suffix (int index) { return index == 0 ? String() : String (index + 1); }

    RangedAudioParameter& param (AudioProcessorValueTreeState& state, const String& id)
    {
        auto* p = state.getParameter (id);
        jassert (p != nullptr);
        return *p;
    }

    // Waveform icons on a 16 x 14 grid, in the order of the "wavetype" choices.
    Array<Path> waveIcons()
    {
        const char* svg[] = {
            "M1 7 C3.5 -1 5.5 -1 8 7 S12.5 15 15 7",                        // Sine
            "M1 12 L8 2 V12 L15 2 V12",                                       // Saw
            "M1 12 V2 H8 V12 H15 V2",                                         // Square
            "M1 7 C2.5 0 3.5 0 4.5 7 S6.5 14 8 7 V2 H11.5 V12 H15 V7",       // Sine & Square
            "M1 7 C2.5 0 3.5 0 4.5 7 S6.5 14 8 7 V12 L15 2 V12",             // Sine & Saw
            "M1 12 L7 2 V12 H8 V2 H11.5 V12 H15 V2"                          // Saw & Square
        };

        Array<Path> icons;
        for (auto* s : svg)
            icons.add (Drawable::parseSVGPath (s));
        return icons;
    }

    const StringArray displayWaveNames { "SINE", "SAW", "SQUARE", "SINE+SQ", "SINE+SAW", "SAW+SQ" };
}

//==============================================================================
LayerPanel::LayerPanel (AudioProcessorValueTreeState& state, int layerIndex)
    : index (layerIndex),
      accent (layerIndex == 0 ? vg::colours::layer1 : vg::colours::layer2),
      wave (param (state, "wavetype" + suffix (layerIndex)),
            { "Sine", "Saw", "Square", "Sine and Square", "Sine and Saw", "Saw and Square" }, accent, 3, 5, waveIcons()),
      filterType (param (state, "filterType" + suffix (layerIndex)), { "LP", "HP", "BP" }, accent, 1, 5),
      volume    (state, "volume"       + suffix (layerIndex), "VOLUME", accent, vg::format::percent),
      cutoff    (state, "filterCutoff" + suffix (layerIndex), "CUTOFF", accent, vg::format::hertz),
      resonance (state, "filterRes"    + suffix (layerIndex), "RES",    accent, vg::format::twoDecimals)
{
    wave.onChange = [this] { repaint (waveHeader); };

    for (auto* c : std::initializer_list<Component*> { &wave, &filterType, &volume, &cutoff, &resonance })
        addAndMakeVisible (c);
}

void LayerPanel::resized()
{
    auto r = getLocalBounds();
    r.removeFromLeft (12);
    r.removeFromRight (18);
    r.reduce (0, 12);

    constexpr int gap = 16;
    auto take = [&] (int w) { auto a = r.removeFromLeft (w); r.removeFromLeft (gap); return a; };
    auto centred = [] (Rectangle<int> a, int h) { return a.withSizeKeepingCentre (a.getWidth(), h); };

    stripArea = take (24);

    auto waveArea = centred (take (138), 13 + 7 + 77);
    waveHeader = waveArea.removeFromTop (13);
    waveArea.removeFromTop (7);
    wave.setBounds (waveArea);

    volume.setBounds (centred (take (Knob::preferredWidth), Knob::preferredHeight));

    dividerX = r.getX();
    take (1);

    auto filterArea = centred (take (44), 13 + 5 + 3 * 24 + 2 * 5);
    filterHeader = filterArea.removeFromTop (13);
    filterArea.removeFromTop (5);
    filterType.setBounds (filterArea);

    cutoff.setBounds    (centred (take (Knob::preferredWidth), Knob::preferredHeight));
    resonance.setBounds (centred (take (Knob::preferredWidth), Knob::preferredHeight));
}

void LayerPanel::paint (Graphics& g)
{
    vg::drawSmokePanel (g, getLocalBounds().toFloat().reduced (0.5f));

    // coloured layer strip with vertical name
    g.setColour (accent);
    g.fillRoundedRectangle (stripArea.toFloat(), 9.0f);
    {
        Graphics::ScopedSaveState save (g);
        const auto c = stripArea.getCentre().toFloat();
        g.addTransform (AffineTransform::rotation (-MathConstants<float>::halfPi, c.x, c.y));
        vg::drawLabel (g, "LAYER " + String (index + 1),
                       Rectangle<int> (stripArea.getHeight(), stripArea.getWidth()).withCentre (stripArea.getCentre()),
                       Justification::centred, vg::colours::ink, 11.0f);
    }

    vg::drawLabel (g, "WAVE", waveHeader, Justification::centredLeft);
    g.setColour (accent);
    g.setFont (vg::valueFont (10.0f));
    g.drawText (displayWaveNames[jmax (0, wave.getSelectedIndex())], waveHeader, Justification::centredRight, false);

    vg::drawLabel (g, "FILTER", filterHeader.withWidth (60), Justification::centredLeft);   // wider than its buttons

    g.setColour (vg::colours::track);
    g.fillRect (dividerX, 12, 1, getHeight() - 24);
}

//==============================================================================
EnvelopePanel::EnvelopePanel (AudioProcessorValueTreeState& s)
    : state (s),
      attack  (s, "attack",  "A", vg::colours::layer1, vg::format::milliseconds),
      decay   (s, "decay",   "D", vg::colours::layer1, vg::format::milliseconds),
      sustain (s, "sustain", "S", vg::colours::layer1, vg::format::percent),
      release (s, "release", "R", vg::colours::layer1, vg::format::milliseconds)
{
    for (auto* f : { &attack, &decay, &sustain, &release })
    {
        f->onChange = [this] { repaint (display); };
        addAndMakeVisible (f);
    }
}

float EnvelopePanel::normalised (const String& paramId) const
{
    if (auto* p = state.getParameter (paramId))
        return p->getValue();
    return 0.0f;
}

void EnvelopePanel::resized()
{
    auto r = getLocalBounds().reduced (16, 14);
    header = r.removeFromTop (15);
    r.removeFromTop (10);
    display = r.removeFromTop (80);
    r.removeFromTop (12);
    r.reduce (2, 0);

    const int faderWidth = 56;
    const int spacing = (r.getWidth() - 4 * faderWidth) / 3;
    for (auto* f : { &attack, &decay, &sustain, &release })
    {
        f->setBounds (r.removeFromLeft (faderWidth));
        r.removeFromLeft (spacing);
    }
}

void EnvelopePanel::paint (Graphics& g)
{
    vg::drawSmokePanel (g, getLocalBounds().toFloat().reduced (0.5f));

    g.setColour (vg::colours::text);
    g.setFont (vg::labelFont (12.0f));
    g.drawText ("ENVELOPE", header, Justification::centredLeft, false);
    g.setColour (vg::colours::muted);
    g.setFont (vg::valueFont (10.0f));
    g.drawText ("L1 + L2", header, Justification::centredRight, false);

    auto screen = display.toFloat();
    g.setColour (vg::colours::display);
    g.fillRoundedRectangle (screen, 10.0f);
    g.setColour (vg::colours::track);
    g.drawRoundedRectangle (screen.reduced (0.5f), 10.0f, 1.0f);

    // Curve laid out on a 268 x 90 grid, then fitted into the screen.
    const auto a = normalised ("attack"), d = normalised ("decay"), s = normalised ("sustain"), rl = normalised ("release");
    const float ax = 6 + a * 60, dx = ax + 12 + d * 60, sx = dx + 56, rx = sx + 12 + rl * 60, sy = 84 - s * 76;

    Path curve;
    curve.startNewSubPath (6, 84);
    curve.lineTo (ax, 8);
    curve.quadraticTo (ax + 6, sy, dx, sy);
    curve.lineTo (sx, sy);
    curve.quadraticTo (sx + 6, 84, rx, 84);

    const auto inner = screen.reduced (12.0f, 6.0f);
    const auto toScreen = AffineTransform::scale (inner.getWidth() / 268.0f, inner.getHeight() / 90.0f)
                              .translated (inner.getX(), inner.getY());
    curve.applyTransform (toScreen);

    auto fill = curve;
    fill.closeSubPath();
    g.setColour (vg::colours::layer1.withAlpha (0.18f));
    g.fillPath (fill);

    g.setColour (vg::colours::layer1);
    g.strokePath (curve, PathStrokeType (2.5f, PathStrokeType::curved, PathStrokeType::rounded));
}
