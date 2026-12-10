#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include <cmath>

struct DynamicGlassTheme
{
    juce::String name;
    juce::Colour deepBase;
    juce::Colour deepReadable;
    juce::Colour waveAccent;
    juce::Colour activeControl;
    juce::Colour activeLime;
    juce::Colour glassSpecular;
    juce::Colour crystalText;

    static DynamicGlassTheme fromBaseAndAccent (juce::Colour base,
                                                  juce::Colour accent,
                                                  const juce::String& themeName = "Custom")
    {
        DynamicGlassTheme t;
        t.name          = themeName;
        t.deepBase      = base;
        t.deepReadable  = base.darker (0.58f).withMultipliedSaturation (1.05f);
        t.activeLime    = accent;
        t.waveAccent    = base.interpolatedWith (accent, 0.48f).brighter (0.28f);
        t.activeControl = t.waveAccent.interpolatedWith (accent, 0.60f);
        t.glassSpecular = accent.interpolatedWith (juce::Colours::white, 0.54f);
        t.crystalText   = accent.interpolatedWith (juce::Colours::white, 0.90f);
        return t;
    }

    static const std::array<DynamicGlassTheme, 5>& getBuiltinThemes()
    {
        static const std::array<DynamicGlassTheme, 5> themes {{
            {
                "Ocean Breeze",
                juce::Colour { 0xff0B6D6E },
                juce::Colour { 0xff063B3C },
                juce::Colour { 0xff24A9B8 },
                juce::Colour { 0xff63C48E },
                juce::Colour { 0xffA7D76F },
                juce::Colour { 0xffDDE88E },
                juce::Colour { 0xffF3FBF7 }
            },
            {
                "Neon Emerald",
                juce::Colour { 0xff074F3B },
                juce::Colour { 0xff03291E },
                juce::Colour { 0xff10B981 },
                juce::Colour { 0xff34D399 },
                juce::Colour { 0xff86EFAC },
                juce::Colour { 0xffD1FAE5 },
                juce::Colour { 0xffF0FDF4 }
            },
            {
                "Solar Amber",
                juce::Colour { 0xff6B340B },
                juce::Colour { 0xff361804 },
                juce::Colour { 0xffE07A16 },
                juce::Colour { 0xffF59E0B },
                juce::Colour { 0xffFCD34D },
                juce::Colour { 0xffFEF08A },
                juce::Colour { 0xffFFFBEB }
            },
            {
                "Cyber Violet",
                juce::Colour { 0xff3B1768 },
                juce::Colour { 0xff1D0A38 },
                juce::Colour { 0xff8B5CF6 },
                juce::Colour { 0xffC084FC },
                juce::Colour { 0xffF472B6 },
                juce::Colour { 0xffFBCFE8 },
                juce::Colour { 0xffFAF5FF }
            },
            {
                "Pure Frost",
                juce::Colour { 0xff1D3A4E },
                juce::Colour { 0xff0D1F2C },
                juce::Colour { 0xff5EA8E6 },
                juce::Colour { 0xff93C5FD },
                juce::Colour { 0xffBAE6FD },
                juce::Colour { 0xffE2E8F0 },
                juce::Colour { 0xffF8FAFC }
            }
        }};
        return themes;
    }
};

namespace LiquidGlassRenderer
{
    inline void drawLiquidGlassCapsule (juce::Graphics& g,
                                        juce::Rectangle<float> bounds,
                                        float cornerRadius,
                                        bool isActive,
                                        bool isHighlighted,
                                        float tintOpacity,
                                        const DynamicGlassTheme& theme)
    {
        if (bounds.isEmpty())
            return;

        const float radius = juce::jmin (cornerRadius, bounds.getWidth() * 0.5f, bounds.getHeight() * 0.5f);

        // Sombra suave de profundidad
        juce::Path outerPath;
        outerPath.addRoundedRectangle (bounds, radius);
        juce::DropShadow shadow (theme.deepReadable.withAlpha (0.55f), 10, { 0, 4 });
        shadow.drawForPath (g, outerPath);

        // Cuerpo de vidrio translucido con tinte dinamico
        const juce::Colour topFill = isActive
            ? theme.activeControl.withAlpha (juce::jmin (0.74f, tintOpacity + 0.18f))
            : theme.waveAccent.withAlpha (juce::jmin (0.44f, tintOpacity * 0.68f));
        const juce::Colour midFill = isActive
            ? theme.deepBase.withAlpha (juce::jmin (0.78f, tintOpacity + 0.22f))
            : theme.deepBase.withAlpha (tintOpacity);
        const juce::Colour botFill = theme.deepReadable.withAlpha (juce::jmin (0.88f, tintOpacity + 0.34f));

        juce::ColourGradient bodyGrad (topFill, bounds.getTopLeft(),
                                       botFill, bounds.getBottomLeft(), false);
        bodyGrad.addColour (0.38, midFill);
        g.setGradientFill (bodyGrad);
        g.fillRoundedRectangle (bounds, radius);

        // Reflejo liquido superior (menisco)
        auto sheenBounds = bounds.reduced (2.5f, 2.0f);
        sheenBounds.setHeight (juce::jmax (4.0f, sheenBounds.getHeight() * 0.44f));
        const float sheenRadius = juce::jmax (2.0f, radius - 2.0f);

        juce::ColourGradient sheenGrad (
            theme.crystalText.withAlpha (isHighlighted ? 0.32f : (isActive ? 0.26f : 0.17f)),
            sheenBounds.getTopLeft(),
            theme.waveAccent.withAlpha (0.0f),
            sheenBounds.getBottomLeft(),
            false);
        g.setGradientFill (sheenGrad);
        g.fillRoundedRectangle (sheenBounds, sheenRadius);

        // Borde especular interno de 1.5 px
        auto innerRim = bounds.reduced (0.75f);
        const float rimRadius = juce::jmax (2.0f, radius - 0.75f);

        const juce::Colour rimTop = isHighlighted
            ? theme.crystalText.withAlpha (0.96f)
            : (isActive ? theme.crystalText.withAlpha (0.90f) : theme.glassSpecular.withAlpha (0.68f));
        const juce::Colour rimMid = isActive
            ? theme.glassSpecular.withAlpha (0.76f)
            : theme.waveAccent.withAlpha (0.50f);
        const juce::Colour rimBot = isActive
            ? theme.activeLime.withAlpha (0.58f)
            : theme.crystalText.withAlpha (0.26f);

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
        applyTheme (DynamicGlassTheme::getBuiltinThemes()[0]);
    }

    void applyTheme (const DynamicGlassTheme& newTheme)
    {
        theme = newTheme;
        setColour (juce::Slider::textBoxTextColourId,             theme.crystalText);
        setColour (juce::Slider::textBoxBackgroundColourId,       theme.deepReadable.withAlpha (0.58f));
        setColour (juce::Slider::textBoxOutlineColourId,          theme.glassSpecular.withAlpha (0.48f));
        setColour (juce::Label::textColourId,                     theme.crystalText);
        setColour (juce::ComboBox::textColourId,                  theme.crystalText);
        setColour (juce::ComboBox::arrowColourId,                 theme.glassSpecular);
        setColour (juce::PopupMenu::backgroundColourId,           theme.deepReadable);
        setColour (juce::PopupMenu::textColourId,                 theme.crystalText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme.activeControl.withAlpha (0.45f));
        setColour (juce::PopupMenu::highlightedTextColourId,       theme.crystalText);
        setColour (juce::ColourSelector::backgroundColourId,      juce::Colours::transparentBlack);
        setColour (juce::ColourSelector::labelTextColourId,       theme.crystalText);
    }

    const DynamicGlassTheme& getTheme() const noexcept { return theme; }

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
        g.setColour (theme.deepReadable.withAlpha (0.82f * alphaMul));
        g.strokePath (bgTrack, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float valueAngle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        if (sliderPosProportional > 0.002f)
        {
            juce::Path activeArc;
            activeArc.addCentredArc (centre.x, centre.y, trackRadius, trackRadius,
                                     0.0f, rotaryStartAngle, valueAngle, true);
            juce::ColourGradient arcGrad (theme.waveAccent.withAlpha (alphaMul),
                                          dialArea.getBottomLeft(),
                                          theme.activeLime.withAlpha (alphaMul),
                                          dialArea.getTopRight(),
                                          false);
            arcGrad.addColour (0.55, theme.activeControl.withAlpha (alphaMul));
            g.setGradientFill (arcGrad);
            g.strokePath (activeArc, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const auto coreDial = dialArea.reduced (9.5f);
        LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                     coreDial,
                                                     coreDial.getWidth() * 0.5f,
                                                     hovered && enabled,
                                                     hovered && enabled,
                                                     enabled ? 0.50f : 0.28f,
                                                     theme);

        const auto innerCenter = coreDial.getCentre();
        const float coreRadius = coreDial.getWidth() * 0.5f;

        const float thumbDist = coreRadius - 7.5f;
        const juce::Point<float> thumbPos (
            innerCenter.x + thumbDist * std::sin (valueAngle),
            innerCenter.y - thumbDist * std::cos (valueAngle));

        const juce::Point<float> lineStart (
            innerCenter.x + (coreRadius * 0.25f) * std::sin (valueAngle),
            innerCenter.y - (coreRadius * 0.25f) * std::cos (valueAngle));

        g.setColour (theme.crystalText.withAlpha (0.95f * alphaMul));
        g.drawLine (lineStart.x, lineStart.y, thumbPos.x, thumbPos.y, 2.2f);

        g.setColour (theme.glassSpecular.withAlpha (alphaMul));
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

        LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                     bounds,
                                                     bounds.getHeight() * 0.5f,
                                                     isOn,
                                                     highlight,
                                                     isOn ? 0.54f : 0.38f,
                                                     theme);

        if (shouldDrawButtonAsDown)
        {
            g.setColour (theme.crystalText.withAlpha (0.16f));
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
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.setColour (isOn ? theme.crystalText : theme.crystalText.withAlpha (0.92f));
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

        LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                     bounds,
                                                     bounds.getHeight() * 0.5f,
                                                     false,
                                                     highlight,
                                                     0.42f,
                                                     theme);

        const float arrowX = static_cast<float> (width) - 16.0f;
        const float arrowY = static_cast<float> (height) * 0.5f - 2.0f;
        juce::Path arrow;
        arrow.startNewSubPath (arrowX - 4.0f, arrowY);
        arrow.lineTo (arrowX, arrowY + 4.5f);
        arrow.lineTo (arrowX + 4.0f, arrowY);
        g.setColour (theme.glassSpecular.withAlpha (0.92f));
        g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (12, 2, box.getWidth() - 30, box.getHeight() - 4);
        label.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        label.setColour (juce::Label::textColourId, theme.crystalText);
    }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        g.setColour (theme.deepReadable.withAlpha (0.96f));
        g.fillRoundedRectangle (bounds, 10.0f);
        g.setColour (theme.glassSpecular.withAlpha (0.68f));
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
            g.setColour (theme.waveAccent.withAlpha (0.28f));
            g.fillRect (area.reduced (10, 0).withHeight (1).withCentre (area.getCentre()));
            return;
        }

        auto r = area.reduced (4, 2).toFloat();
        if (isHighlighted && isActive)
        {
            g.setColour (theme.activeControl.withAlpha (0.38f));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (theme.glassSpecular.withAlpha (0.75f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }

        g.setFont (juce::Font (juce::FontOptions (12.0f, isActive ? juce::Font::bold : juce::Font::plain)));
        g.setColour (isActive ? (isTicked ? theme.activeLime : theme.crystalText)
                              : theme.glassSpecular.withAlpha (0.65f));
        g.drawText ((isTicked ? ">  " : "   ") + text, r.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
    }

private:
    DynamicGlassTheme theme;
};
