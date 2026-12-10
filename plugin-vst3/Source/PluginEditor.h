#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "LiquidGlassLookAndFeel.h"

class WaveformSliceView final : public juce::Component
{
public:
    WaveformSliceView (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;

    void setFileDragOver (bool isOver);
    void refreshFromProcessor();

private:
    enum class DragTarget { None, InMarker, OutMarker };

    juce::Rectangle<float> getWavePlotBounds() const noexcept;
    float xToNormalized (float x) const noexcept;
    float normalizedToX (float norm) const noexcept;

    EchoCatcherAudioProcessor& processor;
    const LiquidGlassLookAndFeel& lookAndFeel;
    std::vector<float> cachedPeaks;
    DragTarget activeDrag = DragTarget::None;
    DragTarget hoverTarget = DragTarget::None;
    bool fileDragOver = false;
};

class BezierEchoCurveView final : public juce::Component
{
public:
    BezierEchoCurveView (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;

private:
    enum class HandleTarget { None, C1, C2 };

    juce::Rectangle<float> getPlotBounds() const noexcept;
    juce::Point<float> normToPlot (float nx, float ny) const noexcept;
    juce::Point<float> plotToNorm (juce::Point<float> pt) const noexcept;

    EchoCatcherAudioProcessor& processor;
    const LiquidGlassLookAndFeel& lookAndFeel;
    HandleTarget activeHandle = HandleTarget::None;
    HandleTarget hoverHandle  = HandleTarget::None;
};

class DragToTrackCapsule final : public juce::Component
{
public:
    DragToTrackCapsule (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf);

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    EchoCatcherAudioProcessor& processor;
    const LiquidGlassLookAndFeel& lookAndFeel;
    bool hovered = false;
    bool pressed = false;
    bool dragTriggered = false;
    juce::String statusHint;
    juce::Point<int> downPos;
};

class PresetSaveOverlay final : public juce::Component
{
public:
    PresetSaveOverlay (const LiquidGlassLookAndFeel& laf,
                       std::function<void (const juce::String&)> onConfirm,
                       std::function<void ()> onCancel);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void openWithDefaultName (const juce::String& defaultName);

private:
    const LiquidGlassLookAndFeel& lookAndFeel;
    juce::TextEditor nameEditor;
    juce::TextButton confirmBtn { "SAVE XML" };
    juce::TextButton cancelBtn  { "CANCEL" };
    std::function<void (const juce::String&)> confirmCallback;
    std::function<void ()> cancelCallback;
};

class ThemePickerOverlay final : public juce::Component,
                                 private juce::ChangeListener
{
public:
    ThemePickerOverlay (const LiquidGlassLookAndFeel& laf,
                        std::function<void (int)> onSelectPresetTheme,
                        std::function<void (juce::Colour)> onSelectCustomColour,
                        std::function<void ()> onClose);
    ~ThemePickerOverlay() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void syncWithTheme (int activeIdx, juce::Colour currentBase, bool updateSelector = true);

private:
    void changeListenerCallback (juce::ChangeBroadcaster* source) override;

    const LiquidGlassLookAndFeel& lookAndFeel;
    std::array<juce::TextButton, 5> themeButtons;
    juce::TextButton closeBtn { "DONE" };
    juce::ColourSelector colourSelector;

    std::function<void (int)> presetThemeCallback;
    std::function<void (juce::Colour)> customColourCallback;
    std::function<void ()> closeCallback;
    bool suppressColourCallback = false;
};

class EchoCatcherAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                              public juce::FileDragAndDropTarget,
                                              public juce::DragAndDropContainer,
                                              private juce::Timer
{
public:
    static constexpr int kBaseWidth  = 960;
    static constexpr int kBaseHeight = 620;

    explicit EchoCatcherAudioProcessorEditor (EchoCatcherAudioProcessor& p);
    ~EchoCatcherAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void setScaleFactor (float newScale) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    void timerCallback() override;
    void configureKnob (juce::Slider& slider, juce::Label& titleLabel, const juce::String& title);
    void updateDivisionButtonsUI();
    void rebuildPresetMenu (const juce::String& selectName = {});
    void handlePresetSelection();
    void applyDynamicTheme (int themeIdx, juce::Colour baseCol, juce::Colour accentCol, const juce::String& name);

    EchoCatcherAudioProcessor& audioProcessor;
    LiquidGlassLookAndFeel lookAndFeel;

    class ScaledCanvas final : public juce::Component
    {
    public:
        ScaledCanvas (EchoCatcherAudioProcessor& p, const LiquidGlassLookAndFeel& laf)
            : processor (p), lookAndFeel (laf) {}
        void paint (juce::Graphics& g) override;
    private:
        EchoCatcherAudioProcessor& processor;
        const LiquidGlassLookAndFeel& lookAndFeel;
    };

    class ThemeSwatchButton final : public juce::TextButton
    {
    public:
        explicit ThemeSwatchButton (const LiquidGlassLookAndFeel& laf)
            : juce::TextButton ("THEME"), lookAndFeel (laf) {}
        void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    private:
        const LiquidGlassLookAndFeel& lookAndFeel;
    };

    ScaledCanvas canvas;
    juce::ComponentBoundsConstrainer constrainer;
    juce::ResizableCornerComponent resizer;
    bool isEnforcingAspect = false;
    int prevWidth  = kBaseWidth;
    int prevHeight = kBaseHeight;

    // Header Controls (Presets + Theme + Capture + Play Preview + Bypass)
    juce::ComboBox presetCombo;
    juce::TextButton savePresetButton { "SAVE" };
    ThemeSwatchButton themeButton;
    juce::TextButton recButton        { "REC / CAPTURE" };
    juce::TextButton auditionButton   { "PLAY PREVIEW" };
    juce::TextButton bypassButton     { "BYPASS" };

    std::vector<juce::File> userPresetFiles;
    PresetSaveOverlay saveOverlay;
    ThemePickerOverlay themeOverlay;

    WaveformSliceView waveformView;
    BezierEchoCurveView bezierView;

    juce::TextButton divHalfBtn      { "1/2" };
    juce::TextButton divQuarterBtn   { "1/4" };
    juce::TextButton divEighthBtn    { "1/8" };
    juce::TextButton divSixteenthBtn { "1/16" };
    juce::TextButton dottedBtn       { "DOTTED" };

    DragToTrackCapsule dragToTrackButton;

    juce::Slider feedbackSlider;
    juce::Slider filterSlider;
    juce::Slider spreadSlider;
    juce::Slider dryWetSlider;

    juce::Label feedbackLabel;
    juce::Label filterLabel;
    juce::Label spreadLabel;
    juce::Label dryWetLabel;

    double lastDisplayedBpm = -1.0;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> feedbackAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> spreadAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryWetAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> dottedAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoCatcherAudioProcessorEditor)
};
