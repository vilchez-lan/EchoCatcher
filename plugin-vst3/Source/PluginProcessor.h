#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

namespace EchoParamIDs
{
    inline constexpr const char* division  = "division";
    inline constexpr const char* dotted    = "dotted";
    inline constexpr const char* feedback  = "feedback";
    inline constexpr const char* filter    = "filter";
    inline constexpr const char* spread    = "spread";
    inline constexpr const char* dryWet    = "dryWet";
    inline constexpr const char* bypass    = "bypass";
    inline constexpr const char* inPoint   = "inPoint";
    inline constexpr const char* outPoint  = "outPoint";
    inline constexpr const char* bezierC1X = "bezierC1X";
    inline constexpr const char* bezierC1Y = "bezierC1Y";
    inline constexpr const char* bezierC2X = "bezierC2X";
    inline constexpr const char* bezierC2Y = "bezierC2Y";
}

struct EchoFactoryPreset
{
    const char* name;
    int divisionIdx;
    bool dotted;
    float feedback;
    float filterHz;
    float spread;
    float dryWet;
    float c1x;
    float c1y;
    float c2x;
    float c2y;
};

class EchoCatcherAudioProcessor final : public juce::AudioProcessor,
                                        private juce::AudioProcessorValueTreeState::Listener
{
public:
    static constexpr int kNumTaps = 8;
    static constexpr int kNumFactoryPresets = 5;
    static constexpr double kMaxCaptureSeconds = 10.0;
    static constexpr double kMaxDelaySeconds   = 16.0;
    static constexpr int kRecordFifoFrames     = 131072;

    EchoCatcherAudioProcessor();
    ~EchoCatcherAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }

    // --- Capture & Sample Management ---
    void startCapture();
    void stopCapture();
    bool isCapturing() const noexcept { return capturing.load (std::memory_order_relaxed); }

    bool pollCapturedAudio();
    bool loadAudioFile (const juce::File& file);

    void triggerAudition();
    void stopAudition();
    bool isAuditioning() const noexcept { return auditionPlaying.load (std::memory_order_relaxed); }
    float getAuditionPlayheadNormalized() const noexcept { return auditionPlayheadNorm.load (std::memory_order_relaxed); }

    bool hasSourceAudio() const noexcept;
    juce::String getSourceLabel() const;
    double getSourceSampleRate() const noexcept;
    double getSourceDurationSeconds() const noexcept;
    std::vector<float> getWaveformPeaks (int numBins) const;

    double getHostBpm() const noexcept { return hostBpm.load (std::memory_order_relaxed); }

    static float evaluateBezierAtX (float targetX, float c1x, float c1y, float c2x, float c2y) noexcept;
    std::array<float, kNumTaps> getTapGainsSnapshot() const noexcept;

    // --- Factory & User Presets (.xml in UserApplicationDataDirectory/EchoCatcher/Presets) ---
    static const std::array<EchoFactoryPreset, kNumFactoryPresets>& getFactoryPresets() noexcept;
    static juce::File getUserPresetsDirectory();
    std::vector<juce::File> getUserPresetFiles() const;
    void applyFactoryPreset (int index);
    bool saveUserPreset (const juce::String& presetName);
    bool loadUserPreset (const juce::File& presetFile);
    juce::String getActivePresetName() const { return activePresetName; }

    // --- Liquid Glass Theme State ---
    void setThemeState (int themeIdx, juce::Colour baseCol, juce::Colour accentCol) noexcept
    {
        activeThemeIndex.store (themeIdx, std::memory_order_relaxed);
        customBaseArgb.store (baseCol.getARGB(), std::memory_order_relaxed);
        customAccentArgb.store (accentCol.getARGB(), std::memory_order_relaxed);
    }
    int getThemeIndex() const noexcept { return activeThemeIndex.load (std::memory_order_relaxed); }
    juce::Colour getCustomThemeBase() const noexcept { return juce::Colour (customBaseArgb.load (std::memory_order_relaxed)); }
    juce::Colour getCustomThemeAccent() const noexcept { return juce::Colour (customAccentArgb.load (std::memory_order_relaxed)); }

    // --- Offline WAV render for DRAG TO TRACK ---
    juce::File renderSliceAndEchoesToTempWav();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    void recomputeCachedTapGains() noexcept;

    void commitMessageBufferToAudioSource();
    double getStepSecondsForCurrentSync (double bpm) const noexcept;
    static void applyFiveMsMicroFades (juce::AudioBuffer<float>& buffer, double sampleRate) noexcept;
    static juce::AudioBuffer<float> resampleBuffer (const juce::AudioBuffer<float>& src,
                                                    double srcRate,
                                                    double dstRate);

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float>* divisionParam  = nullptr;
    std::atomic<float>* dottedParam    = nullptr;
    std::atomic<float>* feedbackParam  = nullptr;
    std::atomic<float>* filterParam    = nullptr;
    std::atomic<float>* spreadParam    = nullptr;
    std::atomic<float>* dryWetParam    = nullptr;
    std::atomic<float>* bypassParam    = nullptr;
    std::atomic<float>* inPointParam   = nullptr;
    std::atomic<float>* outPointParam  = nullptr;
    std::atomic<float>* c1xParam       = nullptr;
    std::atomic<float>* c1yParam       = nullptr;
    std::atomic<float>* c2xParam       = nullptr;
    std::atomic<float>* c2yParam       = nullptr;

    // Precomputed Bezier tap gains updated strictly on parameter change (zero per-sample math in processBlock)
    std::array<std::atomic<float>, kNumTaps> cachedTapGains;

    double currentSampleRate = 44100.0;
    std::atomic<double> hostBpm { 120.0 };

    juce::AudioBuffer<float> delayBuffer;
    int delayBufferLength = 1;
    int delayWritePos     = 0;

    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, kNumTaps> tapDelaySmoothers;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassWetSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> feedbackSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> dryWetSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> spreadSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> filterCutoffSmoother;

    // Vocal Sidechain Ducking & Feedback Bus Tone Filters
    float duckEnvelope = 0.0f;
    float duckAttackCoeff  = 0.0f;
    float duckReleaseCoeff = 0.0f;
    float fbStateL = 0.0f;
    float fbStateR = 0.0f;
    juce::dsp::StateVariableTPTFilter<float> wetLowPass;
    juce::dsp::StateVariableTPTFilter<float> wetHighPass;

    // Lock-free recording FIFO (Audio Thread -> Message Thread)
    std::atomic<bool> capturing { false };
    juce::AbstractFifo recordFifo { kRecordFifoFrames };
    juce::AudioBuffer<float> recordRingBuffer;

    mutable juce::CriticalSection uiSourceLock;
    juce::AudioBuffer<float> masterSourceBuffer;
    double masterSourceSampleRate = 44100.0;
    juce::String sourceName { "DROP .WAV / .AIFF OR HIT REC" };

    juce::AudioBuffer<float> captureAccumBuffer;
    int captureAccumFrames = 0;

    // 100% Lock-Free Wait-Free Double-Buffered Audition Playback
    std::array<juce::AudioBuffer<float>, 2> auditionSlots;
    std::array<int, 2> auditionSlotLengths { 0, 0 };
    std::atomic<int> publishedAuditionSlot { 0 };
    std::atomic<int> audioReadingSlot { -1 };
    int auditionReadPos = 0;
    std::atomic<bool> auditionPlaying { false };
    std::atomic<bool> auditionResetRequested { false };
    std::atomic<float> auditionPlayheadNorm { 0.0f };

    juce::String activePresetName { "Trap Clean 1/4" };
    std::atomic<int> activeThemeIndex { 0 };
    std::atomic<juce::uint32> customBaseArgb { 0xff0B6D6E };
    std::atomic<juce::uint32> customAccentArgb { 0xffA7D76F };
    std::atomic<int> exportCounter { 1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EchoCatcherAudioProcessor)
};
