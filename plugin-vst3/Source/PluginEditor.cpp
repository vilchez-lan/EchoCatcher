#include "PluginEditor.h"
#include <cmath>

// ============================================================================
// WaveformSliceView
// ============================================================================
WaveformSliceView::WaveformSliceView (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf)
    : processor (p), lookAndFeel (laf)
{
    setOpaque (false);
    refreshFromProcessor();
}

juce::Rectangle<float> WaveformSliceView::getWavePlotBounds() const noexcept
{
    return getLocalBounds().toFloat().reduced (14.0f, 26.0f).withTrimmedTop (10.0f);
}

float WaveformSliceView::xToNormalized (float x) const noexcept
{
    const auto plot = getWavePlotBounds();
    if (plot.getWidth() <= 1.0f)
        return 0.0f;
    return juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());
}

float WaveformSliceView::normalizedToX (float norm) const noexcept
{
    const auto plot = getWavePlotBounds();
    return plot.getX() + juce::jlimit (0.0f, 1.0f, norm) * plot.getWidth();
}

void WaveformSliceView::setFileDragOver (bool isOver)
{
    if (fileDragOver != isOver)
    {
        fileDragOver = isOver;
        repaint();
    }
}

void WaveformSliceView::refreshFromProcessor()
{
    cachedPeaks = processor.getWaveformPeaks (220);
    repaint();
}

void WaveformSliceView::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bounds, 18.0f, fileDragOver, fileDragOver, 0.54f, theme);

    const auto plot = getWavePlotBounds();
    g.setColour (theme.deepReadable.withAlpha (theme.isLight ? 0.58f : 0.72f));
    g.fillRoundedRectangle (plot.expanded (6.0f, 4.0f), 10.0f);
    if (theme.isLight)
    {
        g.setColour (theme.crystalText.withAlpha (0.14f));
        g.drawRoundedRectangle (plot.expanded (6.0f, 4.0f), 10.0f, 1.0f);
    }

    g.setColour (theme.waveAccent.withAlpha (0.22f));
    g.drawHorizontalLine (static_cast<int> (plot.getCentreY()), plot.getX(), plot.getRight());

    const auto& apvts = processor.getAPVTS();
    const float inNorm  = apvts.getRawParameterValue (EchoParamIDs::inPoint)->load();
    const float outNorm = juce::jmax (inNorm + 0.01f, apvts.getRawParameterValue (EchoParamIDs::outPoint)->load());

    const float inX  = normalizedToX (inNorm);
    const float outX = normalizedToX (outNorm);

    const juce::Rectangle<float> selectedRect (inX, plot.getY(), outX - inX, plot.getHeight());
    g.setColour (theme.activeControl.withAlpha (theme.isLight ? 0.14f : 0.12f));
    g.fillRect (selectedRect);

    if (! processor.hasSourceAudio())
    {
        g.setColour (theme.crystalText.withAlpha (0.86f));
        g.setFont (LiquidGlassTypography::makeFont (15, true));
        g.drawText (fileDragOver ? "DROP .WAV OR .AIFF SAMPLE HERE"
                                 : "DRAG .WAV / .AIFF FROM FL STUDIO OR PRESS REC / CAPTURE",
                    plot, juce::Justification::centred);
    }
    else
    {
        const int numBins = static_cast<int> (cachedPeaks.size());
        const float binW = plot.getWidth() / static_cast<float> (juce::jmax (1, numBins));
        const float midY = plot.getCentreY();
        const float halfH = plot.getHeight() * 0.45f;

        for (int i = 0; i < numBins; ++i)
        {
            const float normX = (static_cast<float> (i) + 0.5f) / static_cast<float> (numBins);
            const bool inside = (normX >= inNorm && normX <= outNorm);
            const float amp = juce::jmax (0.04f, cachedPeaks[static_cast<size_t> (i)]);
            const float barH = amp * halfH;
            const float barX = plot.getX() + static_cast<float> (i) * binW;

            g.setColour (inside ? theme.waveAccent
                                : theme.waveAccent.withAlpha (0.28f));
            g.fillRoundedRectangle (barX, midY - barH, juce::jmax (1.5f, binW - 1.2f), barH * 2.0f, 1.0f);

            if (inside && amp > 0.25f)
            {
                g.setColour (theme.activeLime.withAlpha (theme.isLight ? 0.34f : 0.42f));
                g.fillRoundedRectangle (barX, midY - barH * 0.45f, juce::jmax (1.5f, binW - 1.2f), barH * 0.9f, 1.0f);
            }
        }

        if (processor.isAuditioning())
        {
            const float pNorm = processor.getAuditionPlayheadNormalized();
            const float playX = inX + pNorm * (outX - inX);
            g.setColour (theme.crystalText);
            g.drawLine (playX, plot.getY(), playX, plot.getBottom(), 2.0f);
        }
    }

    const float fadeVisualPx = juce::jmin (14.0f, (outX - inX) * 0.20f);
    if (fadeVisualPx > 2.0f)
    {
        juce::Path fadeInPath;
        fadeInPath.startNewSubPath (inX, plot.getBottom());
        fadeInPath.lineTo (inX + fadeVisualPx, plot.getY());
        fadeInPath.lineTo (inX, plot.getY());
        fadeInPath.closeSubPath();
        g.setColour (theme.deepReadable.withAlpha (theme.isLight ? 0.45f : 0.62f));
        g.fillPath (fadeInPath);

        juce::Path fadeOutPath;
        fadeOutPath.startNewSubPath (outX, plot.getBottom());
        fadeOutPath.lineTo (outX - fadeVisualPx, plot.getY());
        fadeOutPath.lineTo (outX, plot.getY());
        fadeOutPath.closeSubPath();
        g.fillPath (fadeOutPath);
    }

    auto drawMarker = [&] (float mx, const juce::String& tag, juce::Colour col, bool active)
    {
        g.setColour (col.withAlpha (active ? 1.0f : 0.92f));
        g.drawLine (mx, plot.getY() - 2.0f, mx, plot.getBottom() + 2.0f, active ? 2.6f : 2.0f);

        const juce::Rectangle<float> pill (mx - 18.0f, plot.getY() - 20.0f, 36.0f, 17.0f);
        LiquidGlassRenderer::drawLiquidGlassCapsule (g, pill, 8.5f, true, active, 0.68f, theme);
        g.setColour (theme.crystalText);
        g.setFont (LiquidGlassTypography::makeFont (10, true));
        g.drawText (tag, pill, juce::Justification::centred);
    };

    drawMarker (inX,  "IN",  theme.activeControl,
                activeDrag == DragTarget::InMarker || hoverTarget == DragTarget::InMarker);
    drawMarker (outX, "OUT", theme.activeLime,
                activeDrag == DragTarget::OutMarker || hoverTarget == DragTarget::OutMarker);

    g.setColour (theme.crystalText.withAlpha (0.94f));
    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.drawText (processor.getSourceLabel(),
                juce::Rectangle<float> (bounds.getX() + 16.0f, bounds.getY() + 6.0f, bounds.getWidth() * 0.55f, 18.0f),
                juce::Justification::centredLeft);

    const double totalSec = processor.getSourceDurationSeconds();
    const double sliceMs  = totalSec * static_cast<double> (outNorm - inNorm) * 1000.0;
    const juce::String infoText = totalSec > 0.0
        ? ("SLICE: " + juce::String (sliceMs, 0) + " ms  |  5ms MICRO-FADE")
        : "READY FOR CAPTURE";

    g.setColour (theme.isLight ? theme.crystalText.withAlpha (0.76f) : theme.glassSpecular.withAlpha (0.92f));
    g.setFont (LiquidGlassTypography::makeFont (11, true));
    g.drawText (infoText,
                juce::Rectangle<float> (bounds.getX() + bounds.getWidth() * 0.45f, bounds.getY() + 6.0f,
                                        bounds.getWidth() * 0.55f - 16.0f, 18.0f),
                juce::Justification::centredRight);
}

void WaveformSliceView::mouseMove (const juce::MouseEvent& e)
{
    const auto& apvts = processor.getAPVTS();
    const float inX  = normalizedToX (apvts.getRawParameterValue (EchoParamIDs::inPoint)->load());
    const float outX = normalizedToX (apvts.getRawParameterValue (EchoParamIDs::outPoint)->load());
    const float mx   = static_cast<float> (e.x);

    const float distIn  = std::abs (mx - inX);
    const float distOut = std::abs (mx - outX);

    DragTarget nextHover = DragTarget::None;
    if (distIn <= 14.0f || distOut <= 14.0f)
        nextHover = (distIn <= distOut) ? DragTarget::InMarker : DragTarget::OutMarker;

    if (nextHover != hoverTarget)
    {
        hoverTarget = nextHover;
        setMouseCursor (hoverTarget != DragTarget::None ? juce::MouseCursor::LeftRightResizeCursor
                                                        : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void WaveformSliceView::mouseDown (const juce::MouseEvent& e)
{
    const auto& apvts = processor.getAPVTS();
    const float inX  = normalizedToX (apvts.getRawParameterValue (EchoParamIDs::inPoint)->load());
    const float outX = normalizedToX (apvts.getRawParameterValue (EchoParamIDs::outPoint)->load());
    const float mx   = static_cast<float> (e.x);

    const float distIn  = std::abs (mx - inX);
    const float distOut = std::abs (mx - outX);

    activeDrag = (distIn <= distOut) ? DragTarget::InMarker : DragTarget::OutMarker;
    if (auto* param = processor.getAPVTS().getParameter (
            activeDrag == DragTarget::InMarker ? EchoParamIDs::inPoint : EchoParamIDs::outPoint))
    {
        param->beginChangeGesture();
    }
    mouseDrag (e);
}

void WaveformSliceView::mouseDrag (const juce::MouseEvent& e)
{
    if (activeDrag == DragTarget::None)
        return;

    auto& apvts = processor.getAPVTS();
    const float posNorm = xToNormalized (static_cast<float> (e.x));

    if (activeDrag == DragTarget::InMarker)
    {
        const float outVal = apvts.getRawParameterValue (EchoParamIDs::outPoint)->load();
        const float clamped = juce::jlimit (0.0f, juce::jmax (0.0f, outVal - 0.02f), posNorm);
        if (auto* p = apvts.getParameter (EchoParamIDs::inPoint))
            p->setValueNotifyingHost (p->convertTo0to1 (clamped));
    }
    else
    {
        const float inVal = apvts.getRawParameterValue (EchoParamIDs::inPoint)->load();
        const float clamped = juce::jlimit (juce::jmin (1.0f, inVal + 0.02f), 1.0f, posNorm);
        if (auto* p = apvts.getParameter (EchoParamIDs::outPoint))
            p->setValueNotifyingHost (p->convertTo0to1 (clamped));
    }

    repaint();
}

void WaveformSliceView::mouseUp (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    if (activeDrag != DragTarget::None)
    {
        if (auto* param = processor.getAPVTS().getParameter (
                activeDrag == DragTarget::InMarker ? EchoParamIDs::inPoint : EchoParamIDs::outPoint))
        {
            param->endChangeGesture();
        }
        activeDrag = DragTarget::None;
        repaint();
    }
}

// ============================================================================
// BezierEchoCurveView
// ============================================================================
BezierEchoCurveView::BezierEchoCurveView (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf)
    : processor (p), lookAndFeel (laf)
{
    setOpaque (false);
}

juce::Rectangle<float> BezierEchoCurveView::getPlotBounds() const noexcept
{
    return getLocalBounds().toFloat().reduced (18.0f, 16.0f).withTrimmedTop (18.0f);
}

juce::Point<float> BezierEchoCurveView::normToPlot (float nx, float ny) const noexcept
{
    const auto plot = getPlotBounds();
    return {
        plot.getX() + juce::jlimit (0.0f, 1.0f, nx) * plot.getWidth(),
        plot.getBottom() - juce::jlimit (0.0f, 1.0f, ny) * plot.getHeight()
    };
}

juce::Point<float> BezierEchoCurveView::plotToNorm (juce::Point<float> pt) const noexcept
{
    const auto plot = getPlotBounds();
    const float nx = (pt.x - plot.getX()) / juce::jmax (1.0f, plot.getWidth());
    const float ny = (plot.getBottom() - pt.y) / juce::jmax (1.0f, plot.getHeight());
    return { juce::jlimit (0.04f, 0.96f, nx), juce::jlimit (0.0f, 1.0f, ny) };
}

void BezierEchoCurveView::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bounds, 18.0f, false, false, 0.46f, theme);

    g.setColour (theme.crystalText);
    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.drawText ("BEZIER 8-TAP ECHO DECAY",
                juce::Rectangle<float> (bounds.getX() + 16.0f, bounds.getY() + 7.0f, 220.0f, 18.0f),
                juce::Justification::centredLeft);

    g.setColour (theme.isLight ? theme.crystalText.withAlpha (0.72f) : theme.glassSpecular.withAlpha (0.86f));
    g.setFont (LiquidGlassTypography::makeFont (11, false));
    g.drawText ("DRAG NODES TO SCULPT TAIL",
                juce::Rectangle<float> (bounds.getRight() - 185.0f, bounds.getY() + 7.0f, 170.0f, 18.0f),
                juce::Justification::centredRight);

    const auto plot = getPlotBounds();
    g.setColour (theme.deepReadable.withAlpha (theme.isLight ? 0.56f : 0.68f));
    g.fillRoundedRectangle (plot.expanded (6.0f, 4.0f), 10.0f);
    if (theme.isLight)
    {
        g.setColour (theme.crystalText.withAlpha (0.14f));
        g.drawRoundedRectangle (plot.expanded (6.0f, 4.0f), 10.0f, 1.0f);
    }

    g.setColour ((theme.isLight ? theme.crystalText : theme.waveAccent).withAlpha (theme.isLight ? 0.12f : 0.18f));
    for (int r = 1; r <= 3; ++r)
    {
        const float y = plot.getY() + plot.getHeight() * (static_cast<float> (r) / 4.0f);
        g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());
    }

    const auto& apvts = processor.getAPVTS();
    const float c1x = apvts.getRawParameterValue (EchoParamIDs::bezierC1X)->load();
    const float c1y = apvts.getRawParameterValue (EchoParamIDs::bezierC1Y)->load();
    const float c2x = apvts.getRawParameterValue (EchoParamIDs::bezierC2X)->load();
    const float c2y = apvts.getRawParameterValue (EchoParamIDs::bezierC2Y)->load();
    const float fb  = apvts.getRawParameterValue (EchoParamIDs::feedback)->load() * 0.01f;

    const auto gains = processor.getTapGainsSnapshot();
    const float barSpacing = plot.getWidth() / static_cast<float> (EchoCatcherAudioProcessor::kNumTaps);
    const float barWidth   = juce::jmin (22.0f, barSpacing * 0.44f);

    for (int i = 0; i < EchoCatcherAudioProcessor::kNumTaps; ++i)
    {
        const float normX = static_cast<float> (i) / static_cast<float> (EchoCatcherAudioProcessor::kNumTaps - 1);
        const float tapH  = gains[static_cast<size_t> (i)] * fb * plot.getHeight();
        const float cx    = plot.getX() + normX * (plot.getWidth() - barWidth) + barWidth * 0.5f;

        const juce::Rectangle<float> barRect (cx - barWidth * 0.5f, plot.getBottom() - tapH, barWidth, tapH);
        if (tapH > 2.0f)
        {
            juce::ColourGradient barGrad (theme.activeLime.withAlpha (0.84f), barRect.getTopLeft(),
                                          theme.waveAccent.withAlpha (0.34f), barRect.getBottomLeft(), false);
            g.setGradientFill (barGrad);
            g.fillRoundedRectangle (barRect, 4.0f);

            g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (0.85f));
            g.fillRoundedRectangle (barRect.getX(), barRect.getY(), barWidth, 2.5f, 1.2f);
        }

        g.setColour (theme.crystalText.withAlpha (0.74f));
        g.setFont (LiquidGlassTypography::makeFont (10, true));
        g.drawText (juce::String (i + 1),
                    static_cast<int> (cx - 8.0f), static_cast<int> (plot.getBottom() - 14.0f),
                    16, 13, juce::Justification::centred);
    }

    const auto p0 = normToPlot (0.0f, 1.0f);
    const auto p1 = normToPlot (c1x, c1y);
    const auto p2 = normToPlot (c2x, c2y);
    const auto p3 = normToPlot (1.0f, 0.04f);

    juce::Path curve;
    curve.startNewSubPath (p0);
    curve.cubicTo (p1, p2, p3);

    g.setColour (theme.activeControl.withAlpha (theme.isLight ? 0.28f : 0.36f));
    g.strokePath (curve, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::ColourGradient curveGrad (theme.activeLime, p0, theme.waveAccent, p3, false);
    g.setGradientFill (curveGrad);
    g.strokePath (curve, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (0.34f));
    g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.2f);
    g.drawLine (p3.x, p3.y, p2.x, p2.y, 1.2f);

    auto drawNode = [&] (juce::Point<float> pt, bool active)
    {
        const float r = active ? 8.5f : 7.0f;
        const juce::Rectangle<float> nodeBounds (pt.x - r, pt.y - r, r * 2.0f, r * 2.0f);
        LiquidGlassRenderer::drawLiquidGlassCapsule (g, nodeBounds, r, true, active, 0.72f, theme);
        g.setColour (active ? theme.crystalText : (theme.isLight ? theme.crystalText : theme.glassSpecular));
        g.fillEllipse (pt.x - 2.5f, pt.y - 2.5f, 5.0f, 5.0f);
    };

    drawNode (p1, activeHandle == HandleTarget::C1 || hoverHandle == HandleTarget::C1);
    drawNode (p2, activeHandle == HandleTarget::C2 || hoverHandle == HandleTarget::C2);
}

void BezierEchoCurveView::mouseMove (const juce::MouseEvent& e)
{
    const auto& apvts = processor.getAPVTS();
    const auto p1 = normToPlot (apvts.getRawParameterValue (EchoParamIDs::bezierC1X)->load(),
                                apvts.getRawParameterValue (EchoParamIDs::bezierC1Y)->load());
    const auto p2 = normToPlot (apvts.getRawParameterValue (EchoParamIDs::bezierC2X)->load(),
                                apvts.getRawParameterValue (EchoParamIDs::bezierC2Y)->load());

    const auto mp = e.position;
    const float d1 = mp.getDistanceFrom (p1);
    const float d2 = mp.getDistanceFrom (p2);

    HandleTarget nextHover = HandleTarget::None;
    if (d1 <= 15.0f || d2 <= 15.0f)
        nextHover = (d1 <= d2) ? HandleTarget::C1 : HandleTarget::C2;

    if (nextHover != hoverHandle)
    {
        hoverHandle = nextHover;
        setMouseCursor (hoverHandle != HandleTarget::None ? juce::MouseCursor::DraggingHandCursor
                                                          : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void BezierEchoCurveView::mouseDown (const juce::MouseEvent& e)
{
    const auto& apvts = processor.getAPVTS();
    const auto p1 = normToPlot (apvts.getRawParameterValue (EchoParamIDs::bezierC1X)->load(),
                                apvts.getRawParameterValue (EchoParamIDs::bezierC1Y)->load());
    const auto p2 = normToPlot (apvts.getRawParameterValue (EchoParamIDs::bezierC2X)->load(),
                                apvts.getRawParameterValue (EchoParamIDs::bezierC2Y)->load());

    const float d1 = e.position.getDistanceFrom (p1);
    const float d2 = e.position.getDistanceFrom (p2);

    activeHandle = (d1 <= d2) ? HandleTarget::C1 : HandleTarget::C2;
    if (activeHandle == HandleTarget::C1)
    {
        if (auto* px = processor.getAPVTS().getParameter (EchoParamIDs::bezierC1X)) px->beginChangeGesture();
        if (auto* py = processor.getAPVTS().getParameter (EchoParamIDs::bezierC1Y)) py->beginChangeGesture();
    }
    else
    {
        if (auto* px = processor.getAPVTS().getParameter (EchoParamIDs::bezierC2X)) px->beginChangeGesture();
        if (auto* py = processor.getAPVTS().getParameter (EchoParamIDs::bezierC2Y)) py->beginChangeGesture();
    }
    mouseDrag (e);
}

void BezierEchoCurveView::mouseDrag (const juce::MouseEvent& e)
{
    if (activeHandle == HandleTarget::None)
        return;

    const auto norm = plotToNorm (e.position);
    auto& apvts = processor.getAPVTS();

    if (activeHandle == HandleTarget::C1)
    {
        if (auto* px = apvts.getParameter (EchoParamIDs::bezierC1X))
            px->setValueNotifyingHost (px->convertTo0to1 (norm.x));
        if (auto* py = apvts.getParameter (EchoParamIDs::bezierC1Y))
            py->setValueNotifyingHost (py->convertTo0to1 (norm.y));
    }
    else
    {
        if (auto* px = apvts.getParameter (EchoParamIDs::bezierC2X))
            px->setValueNotifyingHost (px->convertTo0to1 (norm.x));
        if (auto* py = apvts.getParameter (EchoParamIDs::bezierC2Y))
            py->setValueNotifyingHost (py->convertTo0to1 (norm.y));
    }

    repaint();
}

void BezierEchoCurveView::mouseUp (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    if (activeHandle == HandleTarget::C1)
    {
        if (auto* px = processor.getAPVTS().getParameter (EchoParamIDs::bezierC1X)) px->endChangeGesture();
        if (auto* py = processor.getAPVTS().getParameter (EchoParamIDs::bezierC1Y)) py->endChangeGesture();
    }
    else if (activeHandle == HandleTarget::C2)
    {
        if (auto* px = processor.getAPVTS().getParameter (EchoParamIDs::bezierC2X)) px->endChangeGesture();
        if (auto* py = processor.getAPVTS().getParameter (EchoParamIDs::bezierC2Y)) py->endChangeGesture();
    }
    activeHandle = HandleTarget::None;
    repaint();
}

// ============================================================================
// DragToTrackCapsule
// ============================================================================
DragToTrackCapsule::DragToTrackCapsule (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf)
    : processor (p), lookAndFeel (laf)
{
    setOpaque (false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void DragToTrackCapsule::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    const bool ready = processor.hasSourceAudio();

    LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                 bounds,
                                                 bounds.getHeight() * 0.5f,
                                                 ready,
                                                 hovered || pressed,
                                                 ready ? 0.56f : 0.36f,
                                                 theme);

    const float iconSize = 26.0f;
    const juce::Rectangle<float> iconBox (bounds.getX() + 24.0f,
                                          bounds.getCentreY() - iconSize * 0.5f,
                                          iconSize, iconSize);
    g.setColour (ready ? (theme.isLight ? theme.crystalText : theme.glassSpecular)
                       : theme.crystalText.withAlpha (0.45f));
    g.drawRoundedRectangle (iconBox, 7.0f, 1.5f);

    const float cx = iconBox.getCentreX();
    const float cy = iconBox.getCentreY();
    g.drawLine (cx - 5.0f, cy + 3.0f, cx + 5.0f, cy - 4.0f, 1.8f);
    g.drawLine (cx - 1.0f, cy - 4.0f, cx + 5.0f, cy - 4.0f, 1.8f);
    g.drawLine (cx + 5.0f, cy - 4.0f, cx + 5.0f, cy + 2.0f, 1.8f);

    const auto textArea = bounds.withTrimmedLeft (62.0f).withTrimmedRight (20.0f);
    g.setColour (ready ? theme.crystalText : theme.crystalText.withAlpha (0.55f));
    g.setFont (LiquidGlassTypography::makeFont (16, true));
    g.drawText ("DRAG TO TRACK",
                textArea.withTrimmedBottom (18.0f),
                juce::Justification::centredLeft);

    const juce::String sub = statusHint.isNotEmpty()
        ? statusHint
        : (ready ? "HOLD & DRAG .WAV STRAIGHT TO FL STUDIO PLAYLIST"
                 : "CAPTURE OR DROP AUDIO FIRST");

    g.setColour (ready ? (theme.isLight ? theme.crystalText.withAlpha (0.76f) : theme.glassSpecular)
                       : theme.crystalText.withAlpha (0.50f));
    g.setFont (LiquidGlassTypography::makeFont (11, false));
    g.drawText (sub,
                textArea.withTrimmedTop (22.0f),
                juce::Justification::centredLeft);
}

void DragToTrackCapsule::mouseEnter (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    hovered = true;
    repaint();
}

void DragToTrackCapsule::mouseExit (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    hovered = false;
    pressed = false;
    repaint();
}

void DragToTrackCapsule::mouseDown (const juce::MouseEvent& e)
{
    pressed = true;
    dragTriggered = false;
    downPos = e.getPosition();

    if (! processor.hasSourceAudio())
        statusHint = "LOAD .WAV / .AIFF OR RECORD AUDIO FIRST";
    else
        statusHint = "DRAG NOW ONTO FL STUDIO PLAYLIST...";

    repaint();
}

void DragToTrackCapsule::mouseDrag (const juce::MouseEvent& e)
{
    if (dragTriggered || ! processor.hasSourceAudio())
        return;

    if (e.getPosition().getDistanceFrom (downPos) >= 4)
    {
        dragTriggered = true;
        const auto wavFile = processor.renderSliceAndEchoesToTempWav();

        if (wavFile.existsAsFile())
        {
            statusHint = "EXPORTED: " + wavFile.getFileName();
            repaint();

            juce::DragAndDropContainer::performExternalDragDropOfFiles (
                juce::StringArray { wavFile.getFullPathName() },
                false,
                this);
        }
        else
        {
            statusHint = "EXPORT ERROR - CHECK AUDIO SLICE";
            repaint();
        }
    }
}

void DragToTrackCapsule::mouseUp (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    pressed = false;
    dragTriggered = false;
    statusHint.clear();
    repaint();
}

// ============================================================================
// PresetSaveOverlay
// ============================================================================
PresetSaveOverlay::PresetSaveOverlay (const LiquidGlassLookAndFeel& laf,
                                      std::function<void (const juce::String&)> onConfirm,
                                      std::function<void ()> onCancel)
    : lookAndFeel (laf),
      confirmCallback (std::move (onConfirm)),
      cancelCallback (std::move (onCancel))
{
    setOpaque (false);

    nameEditor.setMultiLine (false);
    nameEditor.setReturnKeyStartsNewLine (false);
    nameEditor.setFont (LiquidGlassTypography::makeFont (13, true));
    nameEditor.onReturnKey = [this]
    {
        if (confirmCallback)
            confirmCallback (nameEditor.getText());
    };
    nameEditor.onEscapeKey = [this]
    {
        if (cancelCallback)
            cancelCallback();
    };
    addAndMakeVisible (nameEditor);

    confirmBtn.onClick = [this]
    {
        if (confirmCallback)
            confirmCallback (nameEditor.getText());
    };
    confirmBtn.setToggleState (true, juce::dontSendNotification);
    addAndMakeVisible (confirmBtn);

    cancelBtn.onClick = [this]
    {
        if (cancelCallback)
            cancelCallback();
    };
    addAndMakeVisible (cancelBtn);
}

void PresetSaveOverlay::openWithDefaultName (const juce::String& defaultName)
{
    const auto& theme = lookAndFeel.getTheme();
    nameEditor.setColour (juce::TextEditor::backgroundColourId,
                          theme.isLight ? juce::Colours::white.withAlpha (0.88f)
                                        : theme.deepReadable.withAlpha (0.88f));
    nameEditor.setColour (juce::TextEditor::textColourId,           theme.crystalText);
    nameEditor.setColour (juce::TextEditor::outlineColourId,
                          theme.isLight ? theme.crystalText.withAlpha (0.35f)
                                        : theme.glassSpecular.withAlpha (0.65f));
    nameEditor.setColour (juce::TextEditor::focusedOutlineColourId, theme.activeLime);
    nameEditor.applyColourToAllText (theme.crystalText);

    nameEditor.setText (defaultName, false);
    setVisible (true);
    toFront (true);
    nameEditor.grabKeyboardFocus();
    nameEditor.selectAll();
}

void PresetSaveOverlay::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bounds, 16.0f, true, true, 0.80f, theme);

    g.setColour (theme.crystalText);
    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.drawText ("SAVE USER PRESET (.XML)",
                juce::Rectangle<float> (16.0f, 10.0f, bounds.getWidth() - 32.0f, 18.0f),
                juce::Justification::centredLeft);
}

void PresetSaveOverlay::resized()
{
    nameEditor.setBounds (16, 34, getWidth() - 32, 30);
    confirmBtn.setBounds (16, 72, 128, 30);
    cancelBtn.setBounds  (getWidth() - 120, 72, 104, 30);
}

// ============================================================================
// ThemePickerOverlay (5 Liquid Glass Palettes + juce::ColourSelector)
// ============================================================================
ThemePickerOverlay::ThemePickerOverlay (const LiquidGlassLookAndFeel& laf,
                                        std::function<void (int)> onSelectPresetTheme,
                                        std::function<void (juce::Colour)> onSelectCustomColour,
                                        std::function<void ()> onClose)
    : lookAndFeel (laf),
      colourSelector (juce::ColourSelector::showColourAtTop
                      | juce::ColourSelector::showSliders
                      | juce::ColourSelector::showColourspace),
      presetThemeCallback (std::move (onSelectPresetTheme)),
      customColourCallback (std::move (onSelectCustomColour)),
      closeCallback (std::move (onClose))
{
    setOpaque (false);

    const auto& themes = DynamicGlassTheme::getBuiltinThemes();
    for (int i = 0; i < 5; ++i)
    {
        auto& btn = themeButtons[static_cast<size_t> (i)];
        btn.setButtonText (themes[static_cast<size_t> (i)].name);
        btn.setClickingTogglesState (false);
        btn.onClick = [this, i]
        {
            if (presetThemeCallback)
                presetThemeCallback (i);
        };
        addAndMakeVisible (btn);
    }

    closeBtn.onClick = [this]
    {
        if (closeCallback)
            closeCallback();
    };
    addAndMakeVisible (closeBtn);

    colourSelector.addChangeListener (this);
    addAndMakeVisible (colourSelector);
}

ThemePickerOverlay::~ThemePickerOverlay()
{
    colourSelector.removeChangeListener (this);
}

void ThemePickerOverlay::syncWithTheme (int activeIdx, juce::Colour currentBase, bool updateSelector)
{
    for (int i = 0; i < 5; ++i)
        themeButtons[static_cast<size_t> (i)].setToggleState (i == activeIdx, juce::dontSendNotification);

    if (updateSelector)
    {
        suppressColourCallback = true;
        colourSelector.setCurrentColour (currentBase, juce::dontSendNotification);
        suppressColourCallback = false;
    }
    repaint();
}

void ThemePickerOverlay::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (suppressColourCallback || source != &colourSelector)
        return;

    if (customColourCallback)
        customColourCallback (colourSelector.getCurrentColour());
}

void ThemePickerOverlay::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bounds, 18.0f, false, true, 0.88f, theme);

    g.setColour (theme.crystalText);
    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.drawText ("LIQUID GLASS THEME & CUSTOM COLOR",
                juce::Rectangle<float> (16.0f, 10.0f, bounds.getWidth() - 96.0f, 20.0f),
                juce::Justification::centredLeft);
}

void ThemePickerOverlay::resized()
{
    closeBtn.setBounds (getWidth() - 78, 9, 64, 24);

    // 5 paletas Liquid Glass distribuidas en 2 filas arriba del ColourSelector
    const int pad = 14;
    const int gap = 8;
    const int btnW3 = (getWidth() - pad * 2 - gap * 2) / 3;
    const int btnW2 = (getWidth() - pad * 2 - gap) / 2;

    themeButtons[0].setBounds (pad,                         40, btnW3, 28);
    themeButtons[1].setBounds (pad + btnW3 + gap,           40, btnW3, 28);
    themeButtons[2].setBounds (pad + (btnW3 + gap) * 2,     40, btnW3, 28);
    themeButtons[3].setBounds (pad,                         74, btnW2, 28);
    themeButtons[4].setBounds (pad + btnW2 + gap,           74, btnW2, 28);

    colourSelector.setBounds (pad, 110, getWidth() - pad * 2, getHeight() - 122);
}

// ============================================================================
// ThemeSwatchButton
// ============================================================================
void EchoCatcherAudioProcessorEditor::ThemeSwatchButton::paintButton (juce::Graphics& g,
                                                                      bool shouldDrawButtonAsHighlighted,
                                                                      bool shouldDrawButtonAsDown)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto bounds = getLocalBounds().toFloat().reduced (1.5f);
    const bool isOn = getToggleState();
    const bool highlight = shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown;

    LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                 bounds,
                                                 bounds.getHeight() * 0.5f,
                                                 isOn,
                                                 highlight,
                                                 isOn ? 0.54f : 0.42f,
                                                 theme);

    // Indicador de color del tema activo dentro de la capsula
    const juce::Rectangle<float> dot (bounds.getX() + 10.0f, bounds.getCentreY() - 5.5f, 11.0f, 11.0f);
    g.setColour (theme.activeLime);
    g.fillEllipse (dot);
    g.setColour (theme.crystalText.withAlpha (0.90f));
    g.drawEllipse (dot, 1.2f);

    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.setColour (theme.crystalText);
    g.drawText ("THEME",
                bounds.withTrimmedLeft (22.0f).withTrimmedRight (6.0f),
                juce::Justification::centred);
}

// ============================================================================
// EchoCatcherAudioProcessorEditor::ScaledCanvas
// ============================================================================
void EchoCatcherAudioProcessorEditor::ScaledCanvas::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto area = getLocalBounds().toFloat();

    // Base dinamica Liquid Glass sin artefactos negros en el wrapper HWND de FL Studio
    juce::ColourGradient bgGrad (theme.deepBase, area.getTopLeft(),
                                 theme.deepReadable, area.getBottomRight(), false);
    bgGrad.addColour (0.48, theme.deepBase.interpolatedWith (theme.deepReadable, 0.52f));
    g.setGradientFill (bgGrad);
    g.fillRect (area);

    const float orbAlphaLeft  = theme.isLight ? 0.12f : (theme.luminance < 0.14f ? 0.09f : 0.22f);
    const float orbAlphaRight = theme.isLight ? 0.10f : (theme.luminance < 0.14f ? 0.07f : 0.16f);

    juce::ColourGradient orbLeft (theme.waveAccent.withAlpha (orbAlphaLeft), 140.0f, 110.0f,
                                  theme.waveAccent.withAlpha (0.0f), 420.0f, 340.0f, true);
    g.setGradientFill (orbLeft);
    g.fillEllipse (-40.0f, -60.0f, 520.0f, 440.0f);

    juce::ColourGradient orbRight (theme.activeControl.withAlpha (orbAlphaRight), 820.0f, 480.0f,
                                   theme.activeControl.withAlpha (0.0f), 520.0f, 220.0f, true);
    g.setGradientFill (orbRight);
    g.fillEllipse (480.0f, 220.0f, 520.0f, 440.0f);

    g.setColour ((theme.isLight ? theme.crystalText : theme.glassSpecular).withAlpha (theme.isLight ? 0.22f : 0.34f));
    g.drawRoundedRectangle (area.reduced (0.75f), 11.5f, 1.5f);

    // Emblema circular Liquid Glass (38x38 px) con 3 ondas paralelas centradas
    const juce::Rectangle<float> emblemBounds (24.0f, 19.0f, 38.0f, 38.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g,
                                                 emblemBounds,
                                                 emblemBounds.getWidth() * 0.5f,
                                                 true,
                                                 false,
                                                 0.52f,
                                                 theme);

    const float ecx = emblemBounds.getCentreX();
    const float ecy = emblemBounds.getCentreY();
    juce::Path waveIcon;
    for (int w = -1; w <= 1; ++w)
    {
        const float wy = ecy + static_cast<float> (w) * 5.0f;
        waveIcon.startNewSubPath (ecx - 10.0f, wy);
        waveIcon.cubicTo (ecx - 6.5f, wy - 3.2f, ecx - 3.5f, wy - 3.2f, ecx, wy);
        waveIcon.cubicTo (ecx + 3.5f, wy + 3.2f, ecx + 6.5f, wy + 3.2f, ecx + 10.0f, wy);
    }
    g.setColour (theme.crystalText.withAlpha (0.96f));
    g.strokePath (waveIcon, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (theme.crystalText);
    g.setFont (LiquidGlassTypography::makeFont (20, true));
    g.drawText ("ECHO CATCHER", 70, 17, 162, 23, juce::Justification::centredLeft);

    g.setColour (theme.isLight ? theme.activeControl : theme.activeLime.withAlpha (0.94f));
    g.setFont (LiquidGlassTypography::makeFont (10, true));
    g.drawText ("v1.2 PRO  -  LIQUID GLASS", 71, 41, 162, 14, juce::Justification::centredLeft);

    const juce::Rectangle<float> bpmPill (236.0f, 21.0f, 74.0f, 34.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bpmPill, 17.0f, false, false, 0.38f, theme);
    g.setColour (theme.isLight ? theme.crystalText : theme.glassSpecular);
    g.setFont (LiquidGlassTypography::makeFont (11, true));
    g.drawText (juce::String (processor.getHostBpm(), 1) + " BPM", bpmPill, juce::Justification::centred);

    const juce::Rectangle<float> syncCard (500.0f, 280.0f, 436.0f, 175.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, syncCard, 18.0f, false, false, 0.44f, theme);

    g.setColour (theme.crystalText);
    g.setFont (LiquidGlassTypography::makeFont (12, true));
    g.drawText ("RHYTHMIC SYNC DIVISION", 516, 288, 220, 18, juce::Justification::centredLeft);

    const juce::Rectangle<float> bottomDock (24.0f, 470.0f, 912.0f, 128.0f);
    LiquidGlassRenderer::drawLiquidGlassCapsule (g, bottomDock, 22.0f, false, false, 0.40f, theme);
}

// ============================================================================
// EchoCatcherAudioProcessorEditor
// ============================================================================
EchoCatcherAudioProcessorEditor::EchoCatcherAudioProcessorEditor (EchoCatcherAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      canvas (p, lookAndFeel),
      resizer (this, &constrainer),
      themeButton (lookAndFeel),
      saveOverlay (
          lookAndFeel,
          [this] (const juce::String& name)
          {
              if (audioProcessor.saveUserPreset (name))
                  rebuildPresetMenu (audioProcessor.getActivePresetName());
              saveOverlay.setVisible (false);
          },
          [this]
          {
              saveOverlay.setVisible (false);
          }),
      themeOverlay (
          lookAndFeel,
          [this] (int presetIdx)
          {
              const auto& builtin = DynamicGlassTheme::getBuiltinThemes()[static_cast<size_t> (presetIdx)];
              applyDynamicTheme (presetIdx, builtin.deepBase, builtin.activeLime, builtin.name);
          },
          [this] (juce::Colour customCol)
          {
              const float lum = customCol.getPerceivedBrightness();
              const juce::Colour base = customCol;
              juce::Colour accent;

              if (customCol.getSaturation() < 0.08f)
              {
                  accent = (lum < 0.55f) ? juce::Colour { 0xff94A3B8 }
                                         : juce::Colour { 0xff334155 };
              }
              else
              {
                  accent = (lum < 0.55f)
                      ? customCol.withBrightness (juce::jmax (0.76f, customCol.getBrightness()))
                                 .withSaturation (juce::jmin (0.94f, customCol.getSaturation() + 0.08f))
                      : customCol.withBrightness (juce::jlimit (0.40f, 0.68f, customCol.getBrightness() * 0.72f))
                                 .withSaturation (juce::jmax (0.58f, customCol.getSaturation()));
              }

              applyDynamicTheme (-1, base, accent, "Custom");
          },
          [this]
          {
              themeOverlay.setVisible (false);
              themeButton.setToggleState (false, juce::dontSendNotification);
          }),
      waveformView (p, lookAndFeel),
      bezierView (p, lookAndFeel),
      dragToTrackButton (p, lookAndFeel)
{
    setOpaque (false);
    setLookAndFeel (&lookAndFeel);

    // Restaurar tema guardado del proyecto
    const int savedThemeIdx = audioProcessor.getThemeIndex();
    if (savedThemeIdx >= 0 && savedThemeIdx < 5)
    {
        const auto& builtin = DynamicGlassTheme::getBuiltinThemes()[static_cast<size_t> (savedThemeIdx)];
        lookAndFeel.applyTheme (builtin);
    }
    else
    {
        lookAndFeel.applyTheme (DynamicGlassTheme::fromBaseAndAccent (
            audioProcessor.getCustomThemeBase(),
            audioProcessor.getCustomThemeAccent(),
            "Custom"));
    }

    canvas.setOpaque (false);
    addAndMakeVisible (canvas);
    canvas.setBounds (0, 0, kBaseWidth, kBaseHeight);

    presetCombo.setJustificationType (juce::Justification::centredLeft);
    presetCombo.onChange = [this] { handlePresetSelection(); };
    canvas.addAndMakeVisible (presetCombo);

    savePresetButton.setClickingTogglesState (false);
    savePresetButton.onClick = [this]
    {
        themeOverlay.setVisible (false);
        themeButton.setToggleState (false, juce::dontSendNotification);
        saveOverlay.openWithDefaultName ("My Echo Throw");
    };
    canvas.addAndMakeVisible (savePresetButton);

    themeButton.setClickingTogglesState (false);
    themeButton.onClick = [this]
    {
        saveOverlay.setVisible (false);
        const bool nextOpen = ! themeOverlay.isVisible();
        themeOverlay.setVisible (nextOpen);
        themeButton.setToggleState (nextOpen, juce::dontSendNotification);
        if (nextOpen)
        {
            const auto initialSelectorCol = (audioProcessor.getThemeIndex() >= 0)
                ? lookAndFeel.getTheme().deepBase
                : audioProcessor.getCustomThemeBase();
            themeOverlay.syncWithTheme (audioProcessor.getThemeIndex(), initialSelectorCol, true);
            themeOverlay.toFront (true);
        }
    };
    canvas.addAndMakeVisible (themeButton);

    recButton.setClickingTogglesState (false);
    recButton.onClick = [this]
    {
        if (audioProcessor.isCapturing())
            audioProcessor.stopCapture();
        else
            audioProcessor.startCapture();

        recButton.setToggleState (audioProcessor.isCapturing(), juce::dontSendNotification);
        recButton.setButtonText (audioProcessor.isCapturing() ? "STOP CAPTURE" : "REC / CAPTURE");
        waveformView.refreshFromProcessor();
    };
    canvas.addAndMakeVisible (recButton);

    auditionButton.setClickingTogglesState (false);
    auditionButton.onClick = [this]
    {
        if (audioProcessor.isAuditioning())
            audioProcessor.stopAudition();
        else
            audioProcessor.triggerAudition();
    };
    canvas.addAndMakeVisible (auditionButton);

    bypassButton.setClickingTogglesState (true);
    canvas.addAndMakeVisible (bypassButton);

    canvas.addAndMakeVisible (waveformView);
    canvas.addAndMakeVisible (bezierView);

    auto setupDivButton = [this] (juce::TextButton& btn, int divIndex)
    {
        btn.setClickingTogglesState (false);
        btn.onClick = [this, divIndex]
        {
            if (auto* param = audioProcessor.getAPVTS().getParameter (EchoParamIDs::division))
                param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (divIndex)));
            updateDivisionButtonsUI();
        };
        canvas.addAndMakeVisible (btn);
    };

    setupDivButton (divHalfBtn,      0);
    setupDivButton (divQuarterBtn,   1);
    setupDivButton (divEighthBtn,    2);
    setupDivButton (divSixteenthBtn, 3);

    dottedBtn.setClickingTogglesState (true);
    canvas.addAndMakeVisible (dottedBtn);

    canvas.addAndMakeVisible (dragToTrackButton);

    configureKnob (feedbackSlider, feedbackLabel, "FEEDBACK");
    configureKnob (filterSlider,   filterLabel,   "FILTER");
    configureKnob (spreadSlider,   spreadLabel,   "SPREAD");
    configureKnob (dryWetSlider,   dryWetLabel,   "DRY / WET");

    feedbackSlider.setDoubleClickReturnValue (true, 48.0);
    filterSlider.setDoubleClickReturnValue   (true, 6400.0);
    spreadSlider.setDoubleClickReturnValue   (true, 45.0);
    dryWetSlider.setDoubleClickReturnValue   (true, 38.0);

    auto& apvts = audioProcessor.getAPVTS();
    feedbackAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, EchoParamIDs::feedback, feedbackSlider);
    filterAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, EchoParamIDs::filter,   filterSlider);
    spreadAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, EchoParamIDs::spread,   spreadSlider);
    dryWetAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, EchoParamIDs::dryWet,   dryWetSlider);
    dottedAttach   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, EchoParamIDs::dotted,   dottedBtn);
    bypassAttach   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, EchoParamIDs::bypass,   bypassButton);

    feedbackSlider.onValueChange = [this] { bezierView.repaint(); };

    saveOverlay.setVisible (false);
    canvas.addChildComponent (saveOverlay);

    themeOverlay.setVisible (false);
    canvas.addChildComponent (themeOverlay);

    rebuildPresetMenu (audioProcessor.getActivePresetName());

    // Enlace explicito de constrainer para FL Studio (evita espacio vacio inferior al arrastrar borde)
    constrainer.setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));
    constrainer.setSizeLimits (640, 413, 1920, 1240);
    setResizeLimits (640, 413, 1920, 1240);
    setConstrainer (&constrainer);
    setResizable (true, false);
    addAndMakeVisible (resizer);

    setSize (kBaseWidth, kBaseHeight);
    updateDivisionButtonsUI();
    startTimerHz (60);
}

EchoCatcherAudioProcessorEditor::~EchoCatcherAudioProcessorEditor()
{
    stopTimer();
    setConstrainer (nullptr);
    setLookAndFeel (nullptr);
}

void EchoCatcherAudioProcessorEditor::applyDynamicTheme (int themeIdx,
                                                          juce::Colour baseCol,
                                                          juce::Colour accentCol,
                                                          const juce::String& name)
{
    if (themeIdx >= 0 && themeIdx < 5)
        lookAndFeel.applyTheme (DynamicGlassTheme::getBuiltinThemes()[static_cast<size_t> (themeIdx)]);
    else
        lookAndFeel.applyTheme (DynamicGlassTheme::fromBaseAndAccent (baseCol, accentCol, name));

    audioProcessor.setThemeState (themeIdx, baseCol, accentCol);

    const auto& activeTheme = lookAndFeel.getTheme();
    feedbackLabel.setColour (juce::Label::textColourId, activeTheme.crystalText);
    filterLabel.setColour   (juce::Label::textColourId, activeTheme.crystalText);
    spreadLabel.setColour   (juce::Label::textColourId, activeTheme.crystalText);
    dryWetLabel.setColour   (juce::Label::textColourId, activeTheme.crystalText);

    themeOverlay.syncWithTheme (themeIdx, activeTheme.deepBase, themeIdx >= 0);
    sendLookAndFeelChange();
    repaint();
    canvas.repaint();
}

void EchoCatcherAudioProcessorEditor::configureKnob (juce::Slider& slider,
                                                    juce::Label& titleLabel,
                                                    const juce::String& title)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 20);
    slider.setDoubleClickReturnValue (true, 50.0);
    canvas.addAndMakeVisible (slider);

    titleLabel.setText (title, juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setFont (LiquidGlassTypography::makeFont (12, true));
    titleLabel.setColour (juce::Label::textColourId, lookAndFeel.getTheme().crystalText);
    canvas.addAndMakeVisible (titleLabel);
}

void EchoCatcherAudioProcessorEditor::updateDivisionButtonsUI()
{
    const int divIdx = static_cast<int> (std::round (
        audioProcessor.getAPVTS().getRawParameterValue (EchoParamIDs::division)->load()));

    divHalfBtn.setToggleState      (divIdx == 0, juce::dontSendNotification);
    divQuarterBtn.setToggleState   (divIdx == 1, juce::dontSendNotification);
    divEighthBtn.setToggleState    (divIdx == 2, juce::dontSendNotification);
    divSixteenthBtn.setToggleState (divIdx == 3, juce::dontSendNotification);
}

void EchoCatcherAudioProcessorEditor::rebuildPresetMenu (const juce::String& selectName)
{
    presetCombo.clear (juce::dontSendNotification);

    presetCombo.addSectionHeading ("FACTORY PRESETS");
    const auto& factory = EchoCatcherAudioProcessor::getFactoryPresets();
    int idToSelect = 0;

    for (int i = 0; i < EchoCatcherAudioProcessor::kNumFactoryPresets; ++i)
    {
        const int itemId = i + 1;
        const juce::String name (factory[static_cast<size_t> (i)].name);
        presetCombo.addItem (name, itemId);
        if (selectName == name)
            idToSelect = itemId;
    }

    userPresetFiles = audioProcessor.getUserPresetFiles();
    if (! userPresetFiles.empty())
    {
        presetCombo.addSeparator();
        presetCombo.addSectionHeading ("USER PRESETS");
        for (size_t i = 0; i < userPresetFiles.size(); ++i)
        {
            const int itemId = 100 + static_cast<int> (i);
            const auto name = userPresetFiles[i].getFileNameWithoutExtension();
            presetCombo.addItem (name, itemId);
            if (selectName == name)
                idToSelect = itemId;
        }
    }

    if (idToSelect > 0)
        presetCombo.setSelectedId (idToSelect, juce::dontSendNotification);
    else if (selectName.isNotEmpty())
        presetCombo.setText (selectName, juce::dontSendNotification);
}

void EchoCatcherAudioProcessorEditor::handlePresetSelection()
{
    const int selectedId = presetCombo.getSelectedId();
    if (selectedId >= 1 && selectedId <= EchoCatcherAudioProcessor::kNumFactoryPresets)
    {
        audioProcessor.applyFactoryPreset (selectedId - 1);
        updateDivisionButtonsUI();
        bezierView.repaint();
    }
    else if (selectedId >= 100)
    {
        const size_t userIdx = static_cast<size_t> (selectedId - 100);
        if (userIdx < userPresetFiles.size())
        {
            audioProcessor.loadUserPreset (userPresetFiles[userIdx]);
            updateDivisionButtonsUI();
            bezierView.repaint();
        }
    }
}

void EchoCatcherAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    const auto& theme = lookAndFeel.getTheme();
    const auto area = getLocalBounds().toFloat();
    juce::ColourGradient bgGrad (theme.deepBase, area.getTopLeft(),
                                 theme.deepReadable, area.getBottomRight(), false);
    g.setGradientFill (bgGrad);
    g.fillAll();
}

void EchoCatcherAudioProcessorEditor::resized()
{
    const double targetAspect = static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight);
    const int curW = getWidth();
    const int curH = getHeight();

    if (! isEnforcingAspect && curW > 0 && curH > 0)
    {
        const int expectedWFromH = juce::jlimit (640, 1920, static_cast<int> (std::round (static_cast<double> (curH) * targetAspect)));
        const int expectedHFromW = juce::jlimit (413, 1240, static_cast<int> (std::round (static_cast<double> (curW) / targetAspect)));

        if (std::abs (curW - expectedWFromH) > 2)
        {
            isEnforcingAspect = true;
            const bool heightChangedMore = std::abs (curH - prevHeight) >= std::abs (curW - prevWidth);
            if (heightChangedMore)
                setSize (expectedWFromH, juce::jlimit (413, 1240, curH));
            else
                setSize (juce::jlimit (640, 1920, curW), expectedHFromW);
            isEnforcingAspect = false;
            return;
        }
    }

    prevWidth  = getWidth();
    prevHeight = getHeight();

    const float sx = static_cast<float> (prevWidth)  / static_cast<float> (kBaseWidth);
    const float sy = static_cast<float> (prevHeight) / static_cast<float> (kBaseHeight);
    const float scale = juce::jmin (sx, sy);

    const float offsetX = (static_cast<float> (prevWidth)  - static_cast<float> (kBaseWidth)  * scale) * 0.5f;
    const float offsetY = (static_cast<float> (prevHeight) - static_cast<float> (kBaseHeight) * scale) * 0.5f;

    canvas.setBounds (0, 0, kBaseWidth, kBaseHeight);
    canvas.setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));

    // Cabecera superior con Emblema + Presets + SAVE + THEME + REC/CAPTURE + PLAY PREVIEW + BYPASS
    presetCombo.setBounds      (316, 21, 126, 34);
    savePresetButton.setBounds (448, 21, 52,  34);
    themeButton.setBounds      (506, 21, 86,  34);
    recButton.setBounds        (598, 21, 112, 34);
    auditionButton.setBounds   (716, 21, 112, 34);
    bypassButton.setBounds     (834, 21, 102, 34);

    saveOverlay.setBounds  (316, 62, 272, 114);
    themeOverlay.setBounds (402, 62, 368, 326);

    waveformView.setBounds   (24,  78, 912, 186);
    bezierView.setBounds     (24, 280, 460, 175);

    divHalfBtn.setBounds      (516, 314, 72, 34);
    divQuarterBtn.setBounds   (596, 314, 72, 34);
    divEighthBtn.setBounds    (676, 314, 72, 34);
    divSixteenthBtn.setBounds (756, 314, 72, 34);
    dottedBtn.setBounds       (836, 314, 84, 34);

    dragToTrackButton.setBounds (516, 364, 404, 74);

    const int knobW = 136;
    const int knobH = 92;
    const int knobY = 496;
    const int startX = 76;
    const int stepX  = 224;

    auto placeKnob = [&] (juce::Slider& s, juce::Label& lbl, int index)
    {
        const int kx = startX + index * stepX;
        lbl.setBounds (kx, 476, knobW, 18);
        s.setBounds   (kx, knobY, knobW, knobH);
    };

    placeKnob (feedbackSlider, feedbackLabel, 0);
    placeKnob (filterSlider,   filterLabel,   1);
    placeKnob (spreadSlider,   spreadLabel,   2);
    placeKnob (dryWetSlider,   dryWetLabel,   3);

    resizer.setBounds (prevWidth - 18, prevHeight - 18, 18, 18);
    resizer.toFront (false);
}

void EchoCatcherAudioProcessorEditor::setScaleFactor (float newScale)
{
    AudioProcessorEditor::setScaleFactor (newScale);
}

bool EchoCatcherAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& path : files)
    {
        const juce::File f (path);
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff")
            return true;
    }
    return false;
}

void EchoCatcherAudioProcessorEditor::fileDragEnter (const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused (files, x, y);
    waveformView.setFileDragOver (true);
}

void EchoCatcherAudioProcessorEditor::fileDragExit (const juce::StringArray& files)
{
    juce::ignoreUnused (files);
    waveformView.setFileDragOver (false);
}

void EchoCatcherAudioProcessorEditor::filesDropped (const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused (x, y);
    waveformView.setFileDragOver (false);

    for (const auto& path : files)
    {
        const juce::File f (path);
        const auto ext = f.getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff")
        {
            if (audioProcessor.loadAudioFile (f))
            {
                waveformView.refreshFromProcessor();
                dragToTrackButton.repaint();
                break;
            }
        }
    }
}

void EchoCatcherAudioProcessorEditor::timerCallback()
{
    const bool capturedNew = audioProcessor.pollCapturedAudio();
    const bool recNow = audioProcessor.isCapturing();
    const bool audNow = audioProcessor.isAuditioning();

    if (capturedNew)
    {
        waveformView.refreshFromProcessor();
        dragToTrackButton.repaint();
    }

    if (recButton.getToggleState() != recNow)
    {
        recButton.setToggleState (recNow, juce::dontSendNotification);
        recButton.setButtonText (recNow ? "STOP CAPTURE" : "REC / CAPTURE");
        waveformView.refreshFromProcessor();
        dragToTrackButton.repaint();
    }

    if (auditionButton.getToggleState() != audNow)
    {
        auditionButton.setToggleState (audNow, juce::dontSendNotification);
        auditionButton.setButtonText (audNow ? "STOP PREVIEW" : "PLAY PREVIEW");
        waveformView.repaint();
    }

    if (audNow || recNow)
        waveformView.repaint();

    updateDivisionButtonsUI();

    const bool bypassed = audioProcessor.getAPVTS().getRawParameterValue (EchoParamIDs::bypass)->load() > 0.5f;
    if (feedbackSlider.isEnabled() == bypassed)
    {
        feedbackSlider.setEnabled (! bypassed);
        filterSlider.setEnabled   (! bypassed);
        spreadSlider.setEnabled   (! bypassed);
        dryWetSlider.setEnabled   (! bypassed);
    }

    const double bpmNow = audioProcessor.getHostBpm();
    if (std::abs (bpmNow - lastDisplayedBpm) > 0.05)
    {
        lastDisplayedBpm = bpmNow;
        canvas.repaint (234, 19, 78, 38);
    }
}
