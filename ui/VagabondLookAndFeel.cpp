#include "VagabondLookAndFeel.h"
#include "Theme.h"

using namespace juce;

VagabondLookAndFeel::VagabondLookAndFeel()
{
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
}

Colour VagabondLookAndFeel::accentOf (const Component& c)
{
    const auto v = c.getProperties()["accent"];
    return v.isVoid() ? vg::colours::layer1 : Colour ((uint32) (int64) v);
}

static Point<float> onCircle (Point<float> centre, float radius, float angle)
{
    return { centre.x + radius * std::sin (angle), centre.y - radius * std::cos (angle) };
}

void VagabondLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float startAngle, float endAngle, Slider& slider)
{
    // Designed on a 62 px square; everything scales from that.
    const auto size   = (float) jmin (width, height);
    const auto s      = size / 62.0f;
    const auto centre = Rectangle<float> ((float) x, (float) y, (float) width, (float) height).getCentre();
    const auto angle  = startAngle + sliderPos * (endAngle - startAngle);
    const auto accent = accentOf (slider);
    const bool dragging = slider.isMouseButtonDown();

    // range ticks
    g.setColour (vg::colours::tick);
    for (int i = 0; i <= 10; ++i)
    {
        const auto a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        g.drawLine (Line<float> (onCircle (centre, 29.5f * s, a), onCircle (centre, 26.0f * s, a)), 1.5f * s);
    }

    const auto arcR = 23.0f * s;
    Path trackArc;
    trackArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (vg::colours::track);
    g.strokePath (trackArc, PathStrokeType (3.5f * s));

    if (sliderPos > 0.001f)
    {
        Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);

        if (dragging)
        {
            g.setColour (accent.withAlpha (0.28f));
            g.strokePath (valueArc, PathStrokeType (10.0f * s, PathStrokeType::curved, PathStrokeType::rounded));
        }

        g.setColour (accent);
        g.strokePath (valueArc, PathStrokeType (3.5f * s, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // body
    const auto bodyR = 17.0f * s;
    const auto body  = Rectangle<float> (bodyR * 2, bodyR * 2).withCentre (centre);
    g.setColour (vg::colours::knobBody);
    g.fillEllipse (body);
    g.setColour (slider.isMouseOverOrDragging() ? Colour (0x66ffffff) : vg::colours::hairline);
    g.drawEllipse (body, 1.5f * s);

    // pointer
    g.setColour (vg::colours::cap);
    Path pointer;
    pointer.startNewSubPath (onCircle (centre, 8.0f * s, angle));
    pointer.lineTo (onCircle (centre, 15.0f * s, angle));
    g.strokePath (pointer, PathStrokeType (3.0f * s, PathStrokeType::curved, PathStrokeType::rounded));
}

void VagabondLookAndFeel::drawLinearSlider (Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float minSliderPos, float maxSliderPos,
                                            Slider::SliderStyle style, Slider& slider)
{
    if (style != Slider::LinearVertical)
    {
        LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
        return;
    }

    const auto accent   = accentOf (slider);
    const bool dragging = slider.isMouseButtonDown();
    const auto cx       = (float) x + (float) width * 0.5f;
    const auto top      = (float) y - 7.0f;
    const auto bottom   = (float) (y + height) + 7.0f;

    auto trackArea = Rectangle<float> (cx - 3.0f, top, 6.0f, bottom - top);
    g.setColour (vg::colours::track);
    g.fillRoundedRectangle (trackArea, 3.0f);

    g.setColour (accent);
    g.fillRoundedRectangle (trackArea.withTop (jmin (sliderPos, bottom)), 3.0f);

    auto capArea = Rectangle<float> (28.0f, 14.0f).withCentre ({ cx, sliderPos });

    if (dragging)
    {
        g.setColour (accent.withAlpha (0.35f));
        g.fillRoundedRectangle (capArea.expanded (4.0f), 7.0f);
    }
    else
    {
        DropShadow (Colour (0x80000000), 6, { 0, 3 }).drawForRectangle (g, capArea.toNearestInt());
    }

    g.setColour (dragging ? accent : vg::colours::cap);
    g.fillRoundedRectangle (capArea, 4.0f);

    g.setColour (vg::colours::ink);
    g.fillRect (Rectangle<float> (16.0f, 2.0f).withCentre (capArea.getCentre()));
}
