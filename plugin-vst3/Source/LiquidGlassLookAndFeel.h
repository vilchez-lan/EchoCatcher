#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <array>
#include <cmath>

namespace LiquidGlassTypography
{
    inline const juce::String& getPrimaryFontFamily()
    {
        static const juce::String family = [] () -> juce::String
        {
            const auto available = juce::Font::findAllTypefaceNames();
            for (const char* candidate : { "Segoe UI Variable",
                                           "Segoe UI Variable Display",
                                           "Segoe UI Variable Text",
                                           "Bahnschrift",
                                           "Roboto",
                                           "Segoe UI" })
            {
                if (available.contains (candidate, true))
                    return candidate;
            }
            return juce::Font::getDefaultSansSerifFontName();
        }();
        return family;
    }

    inline juce::Font makeFont (int pixelHeight, bool bold = false)
    {
        return juce::Font (
            juce::FontOptions (static_cast<float> (pixelHeight),
                               bold ? juce::Font::bold : juce::Font::plain)
                .withName (getPrimaryFontFamily())
                .withFallbacks ({ "Bahnschrift", "Roboto", "Segoe UI" })
                .withKerningFactor (0.03f));
    }
}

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
    float luminance = 0.35f;
    bool isLight = false;

    static DynamicGlassTheme fromBaseAndAccent (juce::Colour base,
                                                  juce::Colour accent,
                                                  const juce::String& themeName = "Custom")
    {
        DynamicGlassTheme t;
        t.name      = themeName;
        t.deepBase  = base;
        t.luminance = base.getPerceivedBrightness();
        t.isLight   = (t.luminance >= 0.55f);

        const bool neutralBase = (base.getSaturation() < 0.08f);

        if (t.isLight)
        {
            t.deepReadable = base.darker (0.12f);
            t.crystalText  = juce::Colour { 0xff0F172A };

            if (neutralBase)
            {
                t.activeLime    = juce::Colour { 0xff334155 };
                t.waveAccent    = juce::Colour { 0xff475569 };
                t.activeControl = juce::Colour { 0xff1E293B };
            }
            else
            {
                t.activeLime    = accent;
                t.waveAccent    = accent.withBrightness (juce::jlimit (0.36f, 0.64f, accent.getBrightness() * 0.78f));
                t.activeControl = t.waveAccent.interpolatedWith (accent, 0.50f);
            }

            t.glassSpecular = t.crystalText.interpolatedWith (t.activeControl, 0.38f);
        }
        else
        {
            t.deepReadable = base.darker (t.luminance < 0.14f ? 0.32f : 0.52f);
            t.crystalText  = juce::Colour { 0xffF8FAFC };

            if (neutralBase && t.luminance < 0.22f)
            {
                t.activeLime    = accent;
                t.waveAccent    = juce::Colour { 0xff64748B };
                t.activeControl = juce::Colour { 0xff94A3B8 };
            }
            else
            {
                t.activeLime    = accent;
                t.waveAccent    = base.interpolatedWith (accent, 0.50f).brighter (0.24f);
                t.activeControl = t.waveAccent.interpolatedWith (accent, 0.60f);
            }

            t.glassSpecular = t.activeLime.interpolatedWith (juce::Colour { 0xffF8FAFC }, 0.58f);
        }

        return t;
    }

    static DynamicGlassTheme makeBuiltin (const juce::String& themeName,
                                          juce::Colour deepBaseCol,
                                          juce::Colour deepReadableCol,
                                          juce::Colour waveAccentCol,
                                          juce::Colour activeControlCol,
                                          juce::Colour activeLimeCol,
                                          juce::Colour glassSpecularCol)
    {
        const float lum = deepBaseCol.getPerceivedBrightness();
        const bool light = (lum >= 0.55f);
        return {
            themeName,
            deepBaseCol,
            deepReadableCol,
            waveAccentCol,
            activeControlCol,
            activeLimeCol,
            glassSpecularCol,
            light ? juce::Colour { 0xff0F172A } : juce::Colour { 0xffF8FAFC },
            lum,
            light
        };
    }

    static const std::array<DynamicGlassTheme, 5>& getBuiltinThemes()
    {
        static const std::array<DynamicGlassTheme, 5> themes {{
            makeBuiltin (
                "Ocean Breeze",
                juce::Colour { 0xff0B6D6E },
                juce::Colour { 0xff063B3C },
                juce::Colour { 0xff24A9B8 },
                juce::Colour { 0xff63C48E },
                juce::Colour { 0xffA7D76F },
                juce::Colour { 0xffDDE88E }
            ),
            makeBuiltin (
                "Neon Emerald",
                juce::Colour { 0xff074F3B },
                juce::Colour { 0xff03291E },
                juce::Colour { 0xff10B981 },
                juce::Colour { 0xff34D399 },
                juce::Colour { 0xff86EFAC },
                juce::Colour { 0xffD1FAE5 }
            ),
            makeBuiltin (
                "Solar Amber",
                juce::Colour { 0xff6B340B },
                juce::Colour { 0xff361804 },
                juce::Colour { 0xffE07A16 },
                juce::Colour { 0xffF59E0B },
                juce::Colour { 0xffFCD34D },
                juce::Colour { 0xffFEF08A }
            ),
            makeBuiltin (
                "Cyber Violet",
                juce::Colour { 0xff3B1768 },
                juce::Colour { 0xff1D0A38 },
                juce::Colour { 0xff8B5CF6 },
                juce::Colour { 0xffC084FC },
                juce::Colour { 0xffF472B6 },
                juce::Colour { 0xffFBCFE8 }
            ),
            makeBuiltin (
                "Pure Frost",
                juce::Colour { 0xff1D3A4E },
                juce::Colour { 0xff0D1F2C },
                juce::Colour { 0xff5EA8E6 },
                juce::Colour { 0xff93C5FD },
                juce::Colour { 0xffBAE6FD },
                juce::Colour { 0xffE2E8F0 }
            )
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
        const float luminance = theme.deepBase.getPerceivedBrightness();
        const bool lightTheme = (luminance >= 0.55f);

        // Sombra suave de profundidad adaptada a fondos oscuros o claros
        juce::Path outerPath;
        outerPath.addRoundedRectangle (bounds, radius);
        const juce::Colour shadowCol = lightTheme
            ? theme.crystalText.withAlpha (0.14f)
            : juce::Colours::black.withAlpha (juce::jlimit (0.38f, 0.65f, 0.52f - luminance * 0.15f));
        juce::DropShadow shadow (shadowCol, lightTheme ? 8 : 10, { 0, lightTheme ? 3 : 4 });
        shadow.drawForPath (g, outerPath);

        if (lightTheme)
        {
            const float lightAlpha = juce::jlimit (0.58f, 0.92f, tintOpacity + 0.24f);
            const juce::Colour topFill = isActive
                ? theme.activeControl.withAlpha (0.28f)
                : juce::Colours::white.withAlpha (lightAlpha);
            const juce::Colour midFill = isActive
                ? theme.waveAccent.withAlpha (0.18f)
                : theme.deepBase.withAlpha (lightAlpha * 0.90f);
            const juce::Colour botFill = isActive
                ? theme.deepReadable.withAlpha (0.86f)
                : theme.deepReadable.withAlpha (juce::jmin (0.92f, lightAlpha + 0.08f));

            juce::ColourGradient bodyGrad (topFill, bounds.getTopLeft(),
                                           botFill, bounds.getBottomLeft(), false);
            bodyGrad.addColour (0.40, midFill);
            g.setGradientFill (bodyGrad);
            g.fillRoundedRectangle (bounds, radius);

            auto sheenBounds = bounds.reduced (2.5f, 2.0f);
            sheenBounds.setHeight (juce::jmax (4.0f, sheenBounds.getHeight() * 0.44f));
            const float sheenRadius = juce::jmax (2.0f, radius - 2.0f);

            juce::ColourGradient sheenGrad (
                juce::Colours::white.withAlpha (isHighlighted ? 0.68f : 0.46f),
                sheenBounds.getTopLeft(),
                juce::Colours::white.withAlpha (0.0f),
                sheenBounds.getBottomLeft(),
                false);
            g.setGradientFill (sheenGrad);
            g.fillRoundedRectangle (sheenBounds, sheenRadius);

            auto innerRim = bounds.reduced (0.75f);
            const float rimRadius = juce::jmax (2.0f, radius - 0.75f);

            const juce::Colour rimTop = isHighlighted
                ? theme.crystalText.withAlpha (0.62f)
                : (isActive ? theme.activeControl.withAlpha (0.78f) : theme.crystalText.withAlpha (0.28f));
            const juce::Colour rimMid = isActive
                ? theme.waveAccent.withAlpha (0.58f)
                : theme.crystalText.withAlpha (0.18f);
            const juce::Colour rimBot = isActive
                ? theme.crystalText.withAlpha (0.46f)
                : theme.crystalText.withAlpha (0.24f);

            juce::ColourGradient rimGrad (rimTop, innerRim.getTopLeft(),
                                          rimBot, innerRim.getBottomRight(), false);
            rimGrad.addColour (0.45, rimMid);
            g.setGradientFill (rimGrad);
            g.drawRoundedRectangle (innerRim, rimRadius, 1.5f);
        }
        else
        {
            // Oscuros reales (#08090C) sin lavar ni aclarar a la fuerza
            const float darkScale = juce::jlimit (0.18f, 1.0f, luminance * 2.4f);
            const float darkAlpha = juce::jlimit (0.46f, 0.90f, tintOpacity + (1.0f - luminance) * 0.24f);

            const juce::Colour inactiveTop = theme.deepBase.interpolatedWith (theme.waveAccent, 0.34f * darkScale);
            const juce::Colour activeTop   = theme.deepBase.interpolatedWith (theme.activeControl, 0.56f);

            const juce::Colour topFill = isActive
                ? activeTop.withAlpha (juce::jmin (0.86f, darkAlpha + 0.08f))
                : inactiveTop.withAlpha (juce::jmin (0.78f, darkAlpha * 0.85f));
            const juce::Colour midFill = theme.deepBase.withAlpha (darkAlpha);
            const juce::Colour botFill = theme.deepReadable.withAlpha (juce::jmin (0.94f, darkAlpha + 0.14f));

            juce::ColourGradient bodyGrad (topFill, bounds.getTopLeft(),
                                           botFill, bounds.getBottomLeft(), false);
            bodyGrad.addColour (0.38, midFill);
            g.setGradientFill (bodyGrad);
            g.fillRoundedRectangle (bounds, radius);

            // Reflejo liquido superior (menisco) suavizado en negros profundos
            auto sheenBounds = bounds.reduced (2.5f, 2.0f);
            sheenBounds.setHeight (juce::jmax (4.0f, sheenBounds.getHeight() * 0.44f));
            const float sheenRadius = juce::jmax (2.0f, radius - 2.0f);
            const float sheenAlpha = (isHighlighted ? 0.24f : (isActive ? 0.18f : 0.11f))
                                   * juce::jlimit (0.55f, 1.0f, 0.55f + luminance);

            juce::ColourGradient sheenGrad (
                theme.crystalText.withAlpha (sheenAlpha),
                sheenBounds.getTopLeft(),
                theme.deepBase.withAlpha (0.0f),
                sheenBounds.getBottomLeft(),
                false);
            g.setGradientFill (sheenGrad);
            g.fillRoundedRectangle (sheenBounds, sheenRadius);

            // Borde especular interno de 1.5 px
            auto innerRim = bounds.reduced (0.75f);
            const float rimRadius = juce::jmax (2.0f, radius - 0.75f);

            const juce::Colour rimTop = isHighlighted
                ? theme.crystalText.withAlpha (0.92f)
                : (isActive ? theme.crystalText.withAlpha (0.82f) : theme.glassSpecular.withAlpha (0.56f));
            const juce::Colour rimMid = isActive
                ? theme.glassSpecular.withAlpha (0.72f)
                : theme.waveAccent.withAlpha (0.42f);
            const juce::Colour rimBot = isActive
                ? theme.activeLime.withAlpha (0.56f)
                : theme.crystalText.withAlpha (0.20f);

            juce::ColourGradient rimGrad (rimTop, innerRim.getTopLeft(),
                                          rimBot, innerRim.getBottomRight(), false);
            rimGrad.addColour (0.45, rimMid);
            g.setGradientFill (rimGrad);
            g.drawRoundedRectangle (innerRim, rimRadius, 1.5f);
        }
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
        setColour (juce::Slider::textBoxBackgroundColourId,
                   theme.isLight ? juce::Colours::white.withAlpha (0.68f)
                                 : theme.deepReadable.withAlpha (0.72f));
        setColour (juce::Slider::textBoxOutlineColourId,
                   theme.isLight ? theme.crystalText.withAlpha (0.28f)
                                 : theme.glassSpecular.withAlpha (0.46f));
        setColour (juce::Slider::textBoxHighlightColourId,        theme.activeControl.withAlpha (0.35f));
        setColour (juce::Label::textColourId,                     theme.crystalText);
        setColour (juce::TextEditor::textColourId,                theme.crystalText);
        setColour (juce::TextEditor::backgroundColourId,
                   theme.isLight ? juce::Colours::white.withAlpha (0.85f)
                                 : theme.deepReadable.withAlpha (0.88f));
        setColour (juce::TextEditor::outlineColourId,
                   theme.isLight ? theme.crystalText.withAlpha (0.35f)
                                 : theme.glassSpecular.withAlpha (0.55f));
        setColour (juce::ComboBox::textColourId,                  theme.crystalText);
        setColour (juce::ComboBox::arrowColourId,
                   theme.isLight ? theme.crystalText.withAlpha (0.85f)
                                 : theme.glassSpecular);
        setColour (juce::PopupMenu::backgroundColourId,
                   theme.isLight ? theme.deepBase.interpolatedWith (juce::Colours::white, 0.25f)
                                 : theme.deepReadable);
        setColour (juce::PopupMenu::textColourId,                 theme.crystalText);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, theme.activeControl.withAlpha (theme.isLight ? 0.22f : 0.42f));
        setColour (juce::PopupMenu::highlightedTextColourId,       theme.crystalText);
        setColour (juce::ColourSelector::backgroundColourId,      juce::Colours::transparentBlack);
        setColour (juce::ColourSelector::labelTextColourId,       theme.crystalText);
    }

    const DynamicGlassTheme& getTheme() const noexcept { return theme; }

    juce::Font getTextButtonFont (juce::TextButton&, int) override
    {
        return LiquidGlassTypography::makeFont (12, true);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return LiquidGlassTypography::makeFont (12, true);
    }

    juce::Font getLabelFont (juce::Label&) override
    {
        return LiquidGlassTypography::makeFont (12, true);
    }

    juce::Font getPopupMenuFont() override
    {
        return LiquidGlassTypography::makeFont (12, false);
    }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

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

        const juce::Colour trackBgCol = theme.isLight
            ? theme.crystalText.withAlpha (0.18f * alphaMul)
            : (theme.luminance < 0.14f
                   ? theme.crystalText.withAlpha (0.14f * alphaMul)
                   : theme.deepReadable.withAlpha (0.84f * alphaMul));
        g.setColour (trackBgCol);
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
                                                     enabled ? 0.54f : 0.30f,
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

        g.setColour (theme.crystalText.withAlpha (0.96f * alphaMul));
        g.drawLine (lineStart.x, lineStart.y, thumbPos.x, thumbPos.y, 2.2f);

        g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (alphaMul));
        g.fillEllipse (thumbPos.x - 2.6f, thumbPos.y - 2.6f, 5.2f, 5.2f);
    }

    void drawButtonBackground (juce::Graphics& g,
                               juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        juce::ignoreUnused (backgroundColour);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        const auto bounds = button.getLocalBounds().toFloat().reduced (1.5f);
        const bool isOn = button.getToggleState();
        const bool highlight = shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown;

        LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                     bounds,
                                                     bounds.getHeight() * 0.5f,
                                                     isOn,
                                                     highlight,
                                                     isOn ? 0.56f : 0.42f,
                                                     theme);

        if (shouldDrawButtonAsDown)
        {
            g.setColour ((theme.isLight ? theme.crystalText : juce::Colours::white).withAlpha (0.14f));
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
        g.setFont (LiquidGlassTypography::makeFont (12, true));
        g.setColour (isOn ? theme.crystalText : theme.crystalText.withAlpha (0.94f));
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
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (1.5f);
        const bool highlight = box.isMouseOver() || isButtonDown;

        LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                     bounds,
                                                     bounds.getHeight() * 0.5f,
                                                     false,
                                                     highlight,
                                                     0.44f,
                                                     theme);

        const float arrowX = static_cast<float> (width) - 16.0f;
        const float arrowY = static_cast<float> (height) * 0.5f - 2.0f;
        juce::Path arrow;
        arrow.startNewSubPath (arrowX - 4.0f, arrowY);
        arrow.lineTo (arrowX, arrowY + 4.5f);
        arrow.lineTo (arrowX + 4.0f, arrowY);
        g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (0.90f));
        g.strokePath (arrow, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (12, 2, box.getWidth() - 30, box.getHeight() - 4);
        label.setFont (LiquidGlassTypography::makeFont (12, true));
        label.setColour (juce::Label::textColourId, theme.crystalText);
    }

    void drawPopupMenuBackground (juce::Graphics& g, int width, int height) override
    {
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        const juce::Colour bgCol = theme.isLight
            ? theme.deepBase.interpolatedWith (juce::Colours::white, 0.30f).withAlpha (0.97f)
            : theme.deepReadable.withAlpha (0.96f);
        g.setColour (bgCol);
        g.fillRoundedRectangle (bounds, 10.0f);

        g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (theme.isLight ? 0.28f : 0.68f));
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
            g.setColour ((theme.isLight ? theme.crystalText : theme.waveAccent).withAlpha (0.24f));
            g.fillRect (area.reduced (10, 0).withHeight (1).withCentre (area.getCentre()));
            return;
        }

        auto r = area.reduced (4, 2).toFloat();
        if (isHighlighted && isActive)
        {
            g.setColour (theme.activeControl.withAlpha (theme.isLight ? 0.20f : 0.36f));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (0.48f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }

        g.setFont (LiquidGlassTypography::makeFont (12, isActive));
        g.setColour (isActive ? (isTicked ? (theme.isLight ? theme.activeControl : theme.activeLime) : theme.crystalText)
                              : theme.crystalText.withAlpha (0.55f));
        g.drawText ((isTicked ? ">  " : "   ") + text, r.reduced (6.0f, 0.0f), juce::Justification::centredLeft, true);
    }

private:
    DynamicGlassTheme theme;
};
