/*
    Smoked glass theme: colours, fonts and shared drawing helpers.
    Reference: design/README.md (Round 3) and the "Control states and tokens" board.
*/
#pragma once

#include <JuceHeader.h>
#include <VagabondFonts.h>

namespace vg
{
    namespace colours
    {
        inline const juce::Colour ink        { 0xff17080f };
        inline const juce::Colour smoke      { 0x941e0611 };   // rgba(30,6,17,.58)
        inline const juce::Colour hairline   { 0x29ffffff };   // white 16%
        inline const juce::Colour highlight  { 0x1fffffff };   // white 12%, panel top edge
        inline const juce::Colour track      { 0x21ffffff };   // white 13%
        inline const juce::Colour tick       { 0x4dffffff };   // white 30%
        inline const juce::Colour text       { 0xfffbe7ee };
        inline const juce::Colour muted      { 0xffd9afc0 };
        inline const juce::Colour layer1     { 0xffff4f87 };
        inline const juce::Colour layer2     { 0xffff9e6b };
        inline const juce::Colour cap        { 0xffffe9ef };
        inline const juce::Colour knobBody   { 0xff1e0710 };
        inline const juce::Colour chipOff    { 0x12ffffff };   // white 7%
        inline const juce::Colour chipHover  { 0x1fffffff };
        inline const juce::Colour chipText   { 0xfff5d3df };
        inline const juce::Colour display    { 0x730a0206 };   // envelope screen
        inline const juce::Colour keyTop     { 0xfffff6f8 };
        inline const juce::Colour keyBottom  { 0xfff3dce4 };
        inline const juce::Colour keyLabel   { 0xff8a4a62 };
    }

    /** The embedded typefaces (Archivo SemiExpanded and JetBrains Mono), loaded once and shared.
        VagabondLookAndFeel holds one so they stay loaded while an editor is open. */
    struct EmbeddedFonts
    {
        EmbeddedFonts()
            : archivoBold      (load (VagabondFonts::ArchivoSemiExpandedBold_ttf,      VagabondFonts::ArchivoSemiExpandedBold_ttfSize)),
              archivoExtraBold (load (VagabondFonts::ArchivoSemiExpandedExtraBold_ttf, VagabondFonts::ArchivoSemiExpandedExtraBold_ttfSize)),
              monoBold         (load (VagabondFonts::JetBrainsMonoBold_ttf,            VagabondFonts::JetBrainsMonoBold_ttfSize))
        {}

        juce::Typeface::Ptr archivoBold, archivoExtraBold, monoBold;

    private:
        static juce::Typeface::Ptr load (const char* data, int size)
        {
            return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
        }
    };

    inline juce::Font fontFrom (juce::Typeface::Ptr typeface, float height, float tracking = 0.0f)
    {
        return juce::Font (juce::FontOptions (typeface).withHeight (height).withKerningFactor (tracking));
    }

    /** Wide, tracked caps for labels such as VOLUME or ENVELOPE. */
    inline juce::Font labelFont (float height, float tracking = 0.14f)
    {
        juce::SharedResourcePointer<EmbeddedFonts> fonts;
        return fontFrom (fonts->archivoBold, height, tracking);
    }

    /** Heavier Archivo for the wordmark. */
    inline juce::Font wordmarkFont (float height, float tracking = 0.06f)
    {
        juce::SharedResourcePointer<EmbeddedFonts> fonts;
        return fontFrom (fonts->archivoExtraBold, height, tracking);
    }

    /** Monospaced numbers for value readouts. */
    inline juce::Font valueFont (float height)
    {
        juce::SharedResourcePointer<EmbeddedFonts> fonts;
        return fontFrom (fonts->monoBold, height);
    }

    /** The pixel V on a 9 x 10 grid, scaled to fit the given area. */
    inline juce::Path logoPath (juce::Rectangle<float> area)
    {
        juce::Path p;
        p.startNewSubPath (0, 0);
        const float pts[][2] = { {2,0},{2,5},{3,5},{3,7},{4,7},{4,8},{5,8},{5,7},{6,7},{6,5},{7,5},{7,0},{9,0},
                                 {9,5},{8,5},{8,7},{7,7},{7,8},{6,8},{6,10},{3,10},{3,8},{2,8},{2,7},{1,7},{1,5},{0,5} };
        for (auto& pt : pts)
            p.lineTo (pt[0], pt[1]);
        p.closeSubPath();
        p.applyTransform (p.getTransformToScaleToFit (area, true));
        return p;
    }

    /** The pink-to-red background gradient from the original background1.png. */
    inline void drawBackground (juce::Graphics& g, juce::Rectangle<float> area)
    {
        juce::ColourGradient grad (juce::Colour (0xfff8a7c3), area.getTopLeft(),
                                   juce::Colour (0xffe5262e), area.getTopLeft().translated (area.getWidth() * 1.25f, area.getHeight() * 0.9f),
                                   true);
        grad.addColour (0.32, juce::Colour (0xfff2678f));
        grad.addColour (0.62, juce::Colour (0xffec3468));
        g.setGradientFill (grad);
        g.fillRect (area);
    }

    /** A translucent dark glass panel with a soft drop shadow and a lit top edge. */
    inline void drawSmokePanel (juce::Graphics& g, juce::Rectangle<float> r, float radius = 18.0f)
    {
        juce::Path shape;
        shape.addRoundedRectangle (r, radius);

        juce::DropShadow (juce::Colour (0x473c0014), 30, { 0, 12 }).drawForPath (g, shape);

        g.setColour (colours::smoke);
        g.fillPath (shape);

        g.setColour (colours::hairline);
        g.strokePath (shape, juce::PathStrokeType (1.0f));

        // lit top edge
        g.saveState();
        g.reduceClipRegion (r.withHeight (radius).toNearestInt());
        g.setColour (colours::highlight);
        juce::Path inner;
        inner.addRoundedRectangle (r.reduced (1.0f), radius - 1.0f);
        g.strokePath (inner, juce::PathStrokeType (1.0f));
        g.restoreState();
    }

    /** Small all-caps label in the muted colour. */
    inline void drawLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area,
                           juce::Justification just = juce::Justification::centred,
                           juce::Colour colour = colours::muted, float height = 10.0f)
    {
        g.setColour (colour);
        g.setFont (labelFont (height));
        g.drawText (text, area, just, false);
    }
}
