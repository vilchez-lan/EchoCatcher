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
                                        float tintOpacity = 0.36f)
    {
        if (bounds.isEmpty())
            return;

        const float radius = juce::jmin (cornerRadius, bounds.getWidth() * 0.5f, bounds.getHeight() * 0.5f);

        // Sombra suave de profundidad sin artefactos opacos
        juce::Path outerPath;
        outerPath.addRoundedRectangle (bounds, radius);
        juce::DropShadow shadow (kDeepReadable.withAlpha (0.52f), 10, { 0, 4 });
        shadow.drawForPath (g, outerPath);

        // Capa de cristal translúcido con contraste controlado para Windows / FL Studio
        const juce::Colour topFill = isActive
            ? kActiveControl.withAlpha (juce::jmin (0.72f, tintOpacity + 0.18f))
            : kWaveAccent.withAlpha (juce::jmin (0.42f, tintOpacity * 0.65f));
        const juce::Colour midFill = isActive
            ? kDeepBase.withAlpha (juce::jmin (0.76f, tintOpacity + 0.22f))
            : kDeepBase.withAlpha (tintOpacity);
        const juce::Colour botFill = kDeepReadable.withAlpha (juce::jmin (0.86f, tintOpacity + 0.34f));

        juce::ColourGradient bodyGrad (topFill, bounds.getTopLeft(),
                                       botFill, bounds.getBottomLeft(), false);
        bodyGrad.addColour (0.38, midFill);
        g.setGradientFill (bodyGrad);
        g.fillRoundedRectangle (bounds, radius);

        // Brillo especular interno superior (menisco de vidrio)
        auto sheenBounds = bounds.reduced (2.5f, 2.0f);
        sheenBounds.setHeight (juce::jmax (4.0f, sheenBounds.getHeight() * 0.42f));
        const float sheenRadius = juce::jmax (2.0f, radius - 2.0f);

        juce::ColourGradient sheenGrad (
            kCrystalText.withAlpha (isHighlighted ? 0.30f : (isActive ? 0.24f : 0.16f)),
            sheenBounds.getTopLeft(),
            kWaveAccent.withAlpha (0.0f),
            sheenBounds.getBottomLeft(),
            false);
        g.setGradientFill (sheenGrad);
        g.fillRoundedRectangle (sheenBounds, sheenRadius);

        // Borde especular interno de 1.5 px (#DDE88E / #F3FBF7)
        auto innerRim = bounds.reduced (0.75f);
        const float rimRadius = juce::jmax (2.0f, radius - 0.75f);

        const juce::Colour rimTop = isHighlighted
            ? kCrystalText.withAlpha (0.95f)
            : (isActive ? kCrystalText.withAlpha (0.88f) : kGlassSpecular.withAlpha (0.64f));
        const juce::Colour rimMid = isActive
            ? kGlassSpecular.withAlpha (0.72f)
            : kWaveAccent.withAlpha (0.46f);
        const juce::Colour rimBot = isActive
            ? kActiveLime.withAlpha (0.55f)
            : kCrystalText.withAlpha (0.24f);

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
        setColour (juce::Slider::textBoxBackgroundColourId, OceanBreeze::kDeepReadable.withAlpha (0.58f));
        setColour (juce::Slider::textBoxOutlineColourId,    OceanBreeze::kGlassSpecular.withAlpha (0.45f));
        setColour (juce::Label::textColourId,               OceanBreeze::kCrystalText);
        setColour (juce::ComboBox::textColourId,            OceanBreeze::kCrystalText);
        setColour (juce::ComboBox::arrowColourId,           OceanBreeze::kGlassSpecular);
        setColour (juce::PopupMenu::backgroundColourId,     OceanBreeze::kDeepReadable);
        setColour (juce::PopupMenu::textColourId,           OceanBreeze::kCrystalText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, OceanBreeze::kActiveControl.withAlpha (0.45f));
        setColour (juce::PopupMenu::highlightedTextColourId,       OceanBreeze::kCrystalText);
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
        g.setColour (OceanBreeze::kDeepReadable.withAlpha (0.82f * alphaMul));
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
                                             enabled ? 0.50f : 0.28f);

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
                                             isOn ? 0.52f : 0.36f);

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
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.setColour (isOn ? OceanBreeze::kCrystalText : OceanBreeze::kCrystalText.withAlpha (0.90f));
        g.drawFittedText (button.getButtonText(),
                          button.getLocalBounds().reduced (8, 2),
                          juce::Justification::centred,
                          1);
    }

    void drawComboBox (juce::Graphics& g,
                       int width, int height,
                       bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox& box) override
    {
        juce::ignoreUnused (buttonX, buttonY, buttonW, buttonH);
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (1.5f);
        const bool highlight = box.isMouseOver() || isButtonDown;

        OceanBreeze::drawLiquidGlassCapsule (g,
                                             bounds,
                                             bounds.getHeight() * 0.5f,
                                             false,
                                             highlight,
                                             0.42f);

        // Flecha cristalina derecha
        const float arrowX = static_cast<float> (width) - 18.0f;
        const float arrowY = static_cast<float> (height) * 0.5f - 2.0f;
        juce::Path arrow;
        arrow.startNewSubPath (arrowX - 4.0f, arrowY);
        arrow.lineTo (arrowX, arrowY + 4.5f);
        arrow.lineTo (arrowX + 4.0f, arrowY);
        g.setColour (OceanBreeze::kGlassSpecular.withAlpha (0.92f));
        g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (12, 2, box.getWidth() - 32, box.getHeight() - 4);
        label.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        label.setColour (juce::Label::textColourId, OceanBreeze::kCrystalText);
    }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        g.setColour (OceanBreeze::kDeepReadable.withAlpha (0.96f));
        g.fillRoundedRectangle (bounds, 10.0f);
        g.setColour (OceanBreeze::kGlassSpecular.withAlpha (0.65f));
        g.drawRoundedRectangle (bounds.reduced (0.75f), 9.5f, 1.5f);
    }

    void drawPopupMenuItem (juce::Graphics& g,
                            const juce::Rectangle<int>& area,
                            bool isSeparator,
                            bool isActive,
                            bool isHighlighted,
                            bool isTicked,
                            bool hasSubMenu,
                            const juce::String& text,
                            const juce::String& shortcutKeyText,
                            const juce::Drawable* icon,
                            const juce::Colour* textColour) override
    {
        juce::ignoreUnused (hasSubMenu, shortcutKeyText, icon, textColour);

        if (isSeparator)
        {
            g.setColour (OceanBreeze::kWaveAccent.withAlpha (0.28f));
            g.fillRect (area.reduced (10, 0).withHeight (1).withCentre (area.getCentre()));
            return;
        }

        auto r = area.reduced (4, 2).toFloat();
        if (isHighlighted && isActive)
        {
            g.setColour (OceanBreeze::kActiveControl.withAlpha (0.36f));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (OceanBreeze::kGlassSpecular.withAlpha (0.75f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }

        g.setFont (juce::Font (juce::FontOptions (12.0f, isActive ? juce::Font::bold : juce::Font::plain)));
        g.setColour (isActive ? (isTicked ? OceanBreeze::kActiveLime : OceanBreeze::kCrystalText)
                              : OceanBreeze::kGlassSpecular.withAlpha (0.65f));
        g.drawText ((isTicked ? ">  " : "   ") + text, r.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
    }
};
