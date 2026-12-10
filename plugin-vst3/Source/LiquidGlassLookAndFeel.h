#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace OceanBreeze
{
    inline const juce::Colour kDeepBase       { 0xff0B6D6E }; // Ocean Depths
    inline const juce::Colour kDeepReadable   { 0xff063B3C }; // Ocean Depths (Readable)
    inline const juce::Colour kWaveAccent     { 0xff24A9B8 }; // Aqua Current
    inline const juce::Colour kActiveControl  { 0xff63C48E }; // Verdant Breeze
    inline const juce::Colour kActiveLime     { 0xffA7D76F }; // Lime Radiance
    inline const juce::Colour kGlassSpecular  { 0xffDDE88E }; // Sunlit Glow
    inline const juce::Colour kCrystalText    { 0xffF3FBF7 }; // Luminous Mist

    inline void drawLiquidGlassCapsule (juce::Graphics& g,
                                        juce::Rectangle<float> bounds,
                                        float cornerRadius,
                                        bool isActive,
                                        bool isHighlighted = false,
                                        float tintOpacity = 0.42f)
    {
        if (bounds.isEmpty())
            return;

        const float radius = juce::jmin (cornerRadius, bounds.getWidth() * 0.5f, bounds.getHeight() * 0.5f);

        juce::Path outerPath;
        outerPath.addRoundedRectangle (bounds, radius);
        juce::DropShadow shadow (kDeepReadable.withAlpha (0.62f), 10, { 0, 4 });
        shadow.drawForPath (g, outerPath);

        const juce::Colour topFill = isActive
            ? kActiveControl.withAlpha (tintOpacity + 0.16f)
            : kDeepBase.withAlpha (tintOpacity);
        const juce::Colour botFill = isActive
            ? kDeepBase.withAlpha (tintOpacity + 0.18f)
            : kDeepReadable.withAlpha (tintOpacity + 0.28f);

        juce::ColourGradient bodyGrad (topFill, bounds.getTopLeft(),
                                       botFill, bounds.getBottomLeft(), false);
        g.setGradientFill (bodyGrad);
        g.fillRoundedRectangle (bounds, radius);

        auto sheenBounds = bounds.reduced (3.0f, 2.5f);
        sheenBounds.setHeight (juce::jmax (4.0f, sheenBounds.getHeight() * 0.44f));
        const float sheenRadius = juce::jmax (2.0f, radius - 2.5f);

        juce::ColourGradient sheenGrad (
            (isHighlighted ? kCrystalText : kGlassSpecular).withAlpha (isActive ? 0.24f : 0.13f),
            sheenBounds.getTopLeft(),
            kWaveAccent.withAlpha (0.0f),
            sheenBounds.getBottomLeft(),
            false);
        g.setGradientFill (sheenGrad);
        g.fillRoundedRectangle (sheenBounds, sheenRadius);

        auto innerRim = bounds.reduced (0.75f);
        const float rimRadius = juce::jmax (2.0f, radius - 0.75f);

        const juce::Colour rimTop = isHighlighted
            ? kCrystalText.withAlpha (0.85f)
            : (isActive ? kGlassSpecular.withAlpha (0.82f) : kGlassSpecular.withAlpha (0.48f));
        const juce::Colour rimMid = isActive
            ? kActiveLime.withAlpha (0.55f)
            : kWaveAccent.withAlpha (0.38f);
        const juce::Colour rimBot = kCrystalText.withAlpha (isActive ? 0.35f : 0.16f);

        juce::ColourGradient rimGrad (rimTop, innerRim.getTopLeft(),
                                      rimBot, innerRim.getBottomRight(), false);
        rimGrad.addColour (0.45, rimMid);
        g.setGradientFill (rimGrad);
        g.drawRoundedRectangle (innerRim, rimRadius, 1.5f);
    }
}

class LiquidGlassLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LiquidGlassLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId,       OceanBreeze::kCrystalText);
        setColour (juce::Slider::textBoxBackgroundColourId, OceanBreeze::kDeepReadable.withAlpha (0.55f));
        setColour (juce::Slider::textBoxOutlineColourId,    OceanBreeze::kWaveAccent.withAlpha (0.45f));
        setColour (juce::Label::textColourId,               OceanBreeze::kCrystalText);
    }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float> (static_cast<float> (x),
                                                    static_cast<float> (y),
                                                    static_cast<float> (width),
                                                    static_cast<float> (height)).reduced (4.0f);

        const float diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto dialArea  = juce::Rectangle<float> (diameter, diameter).withCentre (bounds.getCentre());
        const auto centre    = dialArea.getCentre();
        const float radius   = diameter * 0.5f;
        const bool enabled   = slider.isEnabled();
        const bool hovered   = slider.isMouseOverOrDragging();
        const float alphaMul = enabled ? 1.0f : 0.45f;

        const float trackRadius = radius - 3.0f;
        juce::Path bgTrack;
        bgTrack.addCentredArc (centre.x, centre.y, trackRadius, trackRadius,
                               0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (OceanBreeze::kDeepReadable.withAlpha (0.85f * alphaMul));
        g.strokePath (bgTrack, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float valueAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (sliderPosProportional > 0.002f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius,
                                     0.0f, rotaryStartAngle, valueAngle, true);
            juce::ColourGradient arcGrad (OceanBreeze::kWaveAccent.withAlpha (alphaMul),
                                          dialArea.getBottomLeft(),
                                          OceanBreeze::kActiveLime.withAlpha (alphaMul),
                                          dialArea.getTopRight(),
                                          false);
            arcGrad.addColour (0.55, OceanBreeze::kActiveControl.withAlpha (alphaMul));
            g.setGradientFill (arcGrad);
            g.strokePath (activeArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const auto coreDial = dialArea.reduced (9.5f);
        OceanBreeze::drawLiquidGlassCapsule (g,
                                             coreDial,
                                             coreDial.getWidth() * 0.5f,
                                             hovered && enabled,
                                             hovered && enabled,
                                             enabled ? 0.55f : 0.30f);

        const auto innerCenter = coreDial.getCentre();
        const float coreRadius = coreDial.getWidth() * 0.5f;

        const float thumbDist = coreRadius - 7.5f;
        const juce::Point<float> thumbPos (
            innerCenter.x + thumbDist * std::sin (valueAngle),
            innerCenter.y - thumbDist * std::cos (valueAngle));

        const juce::Point<float> lineStart (
            innerCenter.x + (coreRadius * 0.25f) * std::sin (valueAngle),
            innerCenter.y - (coreRadius * 0.25f) * std::cos (valueAngle));

        g.setColour (OceanBreeze::kCrystalText.withAlpha (0.95f * alphaMul));
        g.drawLine (lineStart.x, lineStart.y, thumbPos.x, thumbPos.y, 2.2f);

        g.setColour (OceanBreeze::kGlassSpecular.withAlpha (alphaMul));
        g.fillEllipse (thumbPos.x - 2.6f, thumbPos.y - 2.6f, 5.2f, 5.2f);
    }

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        juce::ignoreUnused (backgroundColour);

        const auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);
        const bool isOn = button.getToggleState();
        const bool highlight = shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown;

        OceanBreeze::drawLiquidGlassCapsule (g,
                                             bounds,
                                             bounds.getHeight() * 0.5f,
                                             isOn,
                                             highlight,
                                             isOn ? 0.56f : 0.40f);

        if (shouldDrawButtonAsDown)
        {
            g.setColour (OceanBreeze::kCrystalText.withAlpha (0.14f));
            g.fillRoundedRectangle (bounds, bounds.getHeight() * 0.5f);
        }
    }

    void drawButtonText (juce::Graphics& g,
                         juce::TextButton& button,
                         bool shouldDrawButtonAsHighlighted,
                         bool shouldDrawButtonAsDown) override
    {
        juce::ignoreUnused (shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

        const bool isOn = button.getToggleState();
        g.setFont (juce::Font (juce::FontOptions (12.5f, juce::Font::bold)));
        g.setColour (isOn ? OceanBreeze::kCrystalText : OceanBreeze::kCrystalText.withAlpha (0.88f));
        g.drawFittedText (button.getButtonText(),
                          button.getLocalBounds().reduced (8, 2),
                          juce::Justification::centred,
                          1);
    }
};
