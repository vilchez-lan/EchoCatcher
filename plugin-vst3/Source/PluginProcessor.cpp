#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>
#include <algorithm>
#include <thread>

EchoCatcherAudioProcessor::EchoCatcherAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "EchoCatcherState", createParameterLayout())
{
    setLatencySamples (0);

    divisionParam  = apvts.getRawParameterValue (EchoParamIDs::division);
    dottedParam    = apvts.getRawParameterValue (EchoParamIDs::dotted);
    feedbackParam  = apvts.getRawParameterValue (EchoParamIDs::feedback);
    filterParam    = apvts.getRawParameterValue (EchoParamIDs::filter);
    spreadParam    = apvts.getRawParameterValue (EchoParamIDs::spread);
    dryWetParam    = apvts.getRawParameterValue (EchoParamIDs::dryWet);
    bypassParam    = apvts.getRawParameterValue (EchoParamIDs::bypass);
    inPointParam   = apvts.getRawParameterValue (EchoParamIDs::inPoint);
    outPointParam  = apvts.getRawParameterValue (EchoParamIDs::outPoint);
    c1xParam       = apvts.getRawParameterValue (EchoParamIDs::bezierC1X);
    c1yParam       = apvts.getRawParameterValue (EchoParamIDs::bezierC1Y);
    c2xParam       = apvts.getRawParameterValue (EchoParamIDs::bezierC2X);
    c2yParam       = apvts.getRawParameterValue (EchoParamIDs::bezierC2Y);

    apvts.addParameterListener (EchoParamIDs::bezierC1X, this);
    apvts.addParameterListener (EchoParamIDs::bezierC1Y, this);
    apvts.addParameterListener (EchoParamIDs::bezierC2X, this);
    apvts.addParameterListener (EchoParamIDs::bezierC2Y, this);

    recomputeCachedTapGains();

    recordRingBuffer.setSize (2, kRecordFifoFrames);
    recordRingBuffer.clear();
}

EchoCatcherAudioProcessor::~EchoCatcherAudioProcessor()
{
    apvts.removeParameterListener (EchoParamIDs::bezierC1X, this);
    apvts.removeParameterListener (EchoParamIDs::bezierC1Y, this);
    apvts.removeParameterListener (EchoParamIDs::bezierC2X, this);
    apvts.removeParameterListener (EchoParamIDs::bezierC2Y, this);
}

juce::AudioProcessorValueTreeState::ParameterLayout EchoCatcherAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { EchoParamIDs::division, 1 },
        "Division",
        juce::StringArray { "1/2", "1/4", "1/8", "1/16" },
        1));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { EchoParamIDs::dotted, 1 },
        "Dotted",
        false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::feedback, 1 },
        "Feedback",
        juce::NormalisableRange<float> (0.0f, 95.0f, 0.1f),
        48.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    auto filterRange = juce::NormalisableRange<float> (200.0f, 18000.0f, 1.0f);
    filterRange.setSkewForCentre (2600.0f);
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::filter, 1 },
        "Filter",
        filterRange,
        6400.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::spread, 1 },
        "Spread",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::dryWet, 1 },
        "Dry / Wet",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
        38.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { EchoParamIDs::bypass, 1 },
        "Bypass",
        false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::inPoint, 1 },
        "In Marker",
        juce::NormalisableRange<float> (0.0f, 0.98f, 0.0005f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::outPoint, 1 },
        "Out Marker",
        juce::NormalisableRange<float> (0.02f, 1.0f, 0.0005f),
        1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::bezierC1X, 1 },
        "Bezier C1 X",
        juce::NormalisableRange<float> (0.04f, 0.96f, 0.001f),
        0.22f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::bezierC1Y, 1 },
        "Bezier C1 Y",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.80f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::bezierC2X, 1 },
        "Bezier C2 X",
        juce::NormalisableRange<float> (0.04f, 0.96f, 0.001f),
        0.68f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { EchoParamIDs::bezierC2Y, 1 },
        "Bezier C2 Y",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.18f));

    return { params.begin(), params.end() };
}

void EchoCatcherAudioProcessor::parameterChanged (const juce::String& parameterID, float newValue)
{
    juce::ignoreUnused (parameterID, newValue);
    recomputeCachedTapGains();
}

void EchoCatcherAudioProcessor::recomputeCachedTapGains() noexcept
{
    const float c1x = c1xParam->load (std::memory_order_relaxed);
    const float c1y = c1yParam->load (std::memory_order_relaxed);
    const float c2x = c2xParam->load (std::memory_order_relaxed);
    const float c2y = c2yParam->load (std::memory_order_relaxed);

    for (int i = 0; i < kNumTaps; ++i)
    {
        const float normX = static_cast<float> (i) / static_cast<float> (kNumTaps - 1);
        const float gain  = evaluateBezierAtX (normX, c1x, c1y, c2x, c2y);
        cachedTapGains[static_cast<size_t> (i)].store (gain, std::memory_order_release);
    }
}

const juce::String EchoCatcherAudioProcessor::getName() const { return JucePlugin_Name; }
bool EchoCatcherAudioProcessor::acceptsMidi() const { return false; }
bool EchoCatcherAudioProcessor::producesMidi() const { return false; }
bool EchoCatcherAudioProcessor::isMidiEffect() const { return false; }
double EchoCatcherAudioProcessor::getTailLengthSeconds() const { return 8.0; }

int EchoCatcherAudioProcessor::getNumPrograms() { return kNumFactoryPresets; }
int EchoCatcherAudioProcessor::getCurrentProgram() { return 0; }
void EchoCatcherAudioProcessor::setCurrentProgram (int index)
{
    if (index >= 0 && index < kNumFactoryPresets)
        applyFactoryPreset (index);
}
const juce::String EchoCatcherAudioProcessor::getProgramName (int index)
{
    const auto& presets = getFactoryPresets();
    if (index >= 0 && index < kNumFactoryPresets)
        return presets[static_cast<size_t> (index)].name;
    return {};
}
void EchoCatcherAudioProcessor::changeProgramName (int index, const juce::String& newName) { juce::ignoreUnused (index, newName); }

bool EchoCatcherAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    return true;
}

void EchoCatcherAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    setLatencySamples (0);
    currentSampleRate = sampleRate > 1000.0 ? sampleRate : 44100.0;

    delayBufferLength = static_cast<int> (std::ceil (currentSampleRate * kMaxDelaySeconds)) + 64;
    delayBuffer.setSize (2, delayBufferLength);
    delayBuffer.clear();
    delayWritePos = 0;

    fbStateL = 0.0f;
    fbStateR = 0.0f;
    duckEnvelope = 0.0f;
    duckAttackCoeff  = std::exp (-1.0f / (0.004f * static_cast<float> (currentSampleRate)));
    duckReleaseCoeff = std::exp (-1.0f / (0.220f * static_cast<float> (currentSampleRate)));

    const double bpm = hostBpm.load (std::memory_order_relaxed);
    const double stepSamples = getStepSecondsForCurrentSync (bpm) * currentSampleRate;

    for (int tap = 0; tap < kNumTaps; ++tap)
    {
        tapDelaySmoothers[static_cast<size_t> (tap)].reset (currentSampleRate, 0.025);
        const float initialDelay = juce::jlimit (1.0f,
                                                 static_cast<float> (delayBufferLength - 4),
                                                 static_cast<float> (stepSamples * static_cast<double> (tap + 1)));
        tapDelaySmoothers[static_cast<size_t> (tap)].setCurrentAndTargetValue (initialDelay);
    }

    bypassWetSmoother.reset (currentSampleRate, 0.010);
    bypassWetSmoother.setCurrentAndTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);

    feedbackSmoother.reset (currentSampleRate, 0.015);
    feedbackSmoother.setCurrentAndTargetValue (feedbackParam->load() * 0.01f);

    dryWetSmoother.reset (currentSampleRate, 0.015);
    dryWetSmoother.setCurrentAndTargetValue (dryWetParam->load() * 0.01f);

    spreadSmoother.reset (currentSampleRate, 0.015);
    spreadSmoother.setCurrentAndTargetValue (spreadParam->load() * 0.01f);

    filterCutoffSmoother.reset (currentSampleRate, 0.015);
    filterCutoffSmoother.setCurrentAndTargetValue (filterParam->load());

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = currentSampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (juce::jmax (1, samplesPerBlock));
    spec.numChannels      = 2;

    wetLowPass.prepare (spec);
    wetLowPass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    wetLowPass.setResonance (0.707f);
    wetLowPass.setCutoffFrequency (filterParam->load());
    wetLowPass.reset();

    wetHighPass.prepare (spec);
    wetHighPass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    wetHighPass.setResonance (0.707f);
    wetHighPass.setCutoffFrequency (140.0f);
    wetHighPass.reset();

    recordFifo.reset();
    recordRingBuffer.clear();
}

void EchoCatcherAudioProcessor::releaseResources()
{
    wetLowPass.reset();
    wetHighPass.reset();
}

double EchoCatcherAudioProcessor::getStepSecondsForCurrentSync (double bpm) const noexcept
{
    const double safeBpm = juce::jlimit (30.0, 300.0, bpm);
    const int divIdx = static_cast<int> (std::round (divisionParam->load (std::memory_order_relaxed)));
    const bool isDotted = dottedParam->load (std::memory_order_relaxed) > 0.5f;

    double beats = 1.0;
    switch (divIdx)
    {
        case 0: beats = 2.0;  break;
        case 1: beats = 1.0;  break;
        case 2: beats = 0.5;  break;
        case 3: beats = 0.25; break;
        default: beats = 1.0; break;
    }

    if (isDotted)
        beats *= 1.5;

    return (60.0 / safeBpm) * beats;
}

float EchoCatcherAudioProcessor::evaluateBezierAtX (float targetX, float c1x, float c1y, float c2x, float c2y) noexcept
{
    const float x = juce::jlimit (0.0f, 1.0f, targetX);
    const float p0y = 1.0f;
    const float p3y = 0.04f;

    float lo = 0.0f;
    float hi = 1.0f;
    float u = x;

    for (int iter = 0; iter < 14; ++iter)
    {
        u = 0.5f * (lo + hi);
        const float inv = 1.0f - u;
        const float bx = 3.0f * inv * inv * u * c1x
                       + 3.0f * inv * u * u * c2x
                       + u * u * u;
        if (bx < x)
            lo = u;
        else
            hi = u;
    }

    const float inv = 1.0f - u;
    const float by = inv * inv * inv * p0y
                   + 3.0f * inv * inv * u * c1y
                   + 3.0f * inv * u * u * c2y
                   + u * u * u * p3y;

    return juce::jlimit (0.0f, 1.0f, by);
}

std::array<float, EchoCatcherAudioProcessor::kNumTaps> EchoCatcherAudioProcessor::getTapGainsSnapshot() const noexcept
{
    std::array<float, kNumTaps> gains {};
    for (int i = 0; i < kNumTaps; ++i)
        gains[static_cast<size_t> (i)] = cachedTapGains[static_cast<size_t> (i)].load (std::memory_order_acquire);
    return gains;
}

void EchoCatcherAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0)
        return;

    double bpm = hostBpm.load (std::memory_order_relaxed);
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto hostTempo = pos->getBpm())
            {
                if (*hostTempo > 20.0 && *hostTempo < 400.0)
                {
                    bpm = *hostTempo;
                    hostBpm.store (bpm, std::memory_order_relaxed);
                }
            }
        }
    }

    if (capturing.load (std::memory_order_relaxed))
    {
        const auto writeHandle = recordFifo.write (numSamples);
        const float* inL = buffer.getReadPointer (0);
        const float* inR = buffer.getReadPointer (numChannels > 1 ? 1 : 0);

        if (writeHandle.blockSize1 > 0)
        {
            recordRingBuffer.copyFrom (0, writeHandle.startIndex1, inL, writeHandle.blockSize1);
            recordRingBuffer.copyFrom (1, writeHandle.startIndex1, inR, writeHandle.blockSize1);
        }
        if (writeHandle.blockSize2 > 0)
        {
            recordRingBuffer.copyFrom (0, writeHandle.startIndex2, inL + writeHandle.blockSize1, writeHandle.blockSize2);
            recordRingBuffer.copyFrom (1, writeHandle.startIndex2, inR + writeHandle.blockSize1, writeHandle.blockSize2);
        }
    }

    const bool isBypassed = bypassParam->load (std::memory_order_relaxed) > 0.5f;
    bypassWetSmoother.setTargetValue (isBypassed ? 0.0f : 1.0f);
    feedbackSmoother.setTargetValue (feedbackParam->load (std::memory_order_relaxed) * 0.01f);
    dryWetSmoother.setTargetValue (dryWetParam->load (std::memory_order_relaxed) * 0.01f);
    spreadSmoother.setTargetValue (spreadParam->load (std::memory_order_relaxed) * 0.01f);
    filterCutoffSmoother.setTargetValue (filterParam->load (std::memory_order_relaxed));

    const double stepSamples = getStepSecondsForCurrentSync (bpm) * currentSampleRate;
    const float maxDelayAllowed = static_cast<float> (delayBufferLength - 4);
    for (int tap = 0; tap < kNumTaps; ++tap)
    {
        const float targetDelay = juce::jlimit (1.0f,
                                                maxDelayAllowed,
                                                static_cast<float> (stepSamples * static_cast<double> (tap + 1)));
        tapDelaySmoothers[static_cast<size_t> (tap)].setTargetValue (targetDelay);
    }

    // Load precomputed Bezier tap gains (zero Bezier math in audio thread)
    std::array<float, kNumTaps> tapGains {};
    for (int tap = 0; tap < kNumTaps; ++tap)
        tapGains[static_cast<size_t> (tap)] = cachedTapGains[static_cast<size_t> (tap)].load (std::memory_order_relaxed);

    // 100% Lock-Free & Wait-Free Audition Double-Buffer Read
    if (auditionResetRequested.exchange (false, std::memory_order_acquire))
        auditionReadPos = 0;

    bool auditionActiveThisBlock = auditionPlaying.load (std::memory_order_acquire);
    const float* audL = nullptr;
    const float* audR = nullptr;
    int audLen = 0;

    if (auditionActiveThisBlock)
    {
        const int slot = publishedAuditionSlot.load (std::memory_order_acquire);
        audioReadingSlot.store (slot, std::memory_order_release);
        audLen = auditionSlotLengths[static_cast<size_t> (slot)];
        const auto& slotBuf = auditionSlots[static_cast<size_t> (slot)];
        if (audLen > 0 && slotBuf.getNumChannels() >= 2 && slotBuf.getNumSamples() >= audLen)
        {
            audL = slotBuf.getReadPointer (0);
            audR = slotBuf.getReadPointer (1);
        }
        else
        {
            auditionActiveThisBlock = false;
            auditionPlaying.store (false, std::memory_order_release);
        }
    }

    float* outL = buffer.getWritePointer (0);
    float* outR = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    float* delayL = delayBuffer.getWritePointer (0);
    float* delayR = delayBuffer.getWritePointer (1);

    constexpr float kPiOver2 = 1.57079632679f;

    for (int s = 0; s < numSamples; ++s)
    {
        float inL = outL[s];
        float inR = outR != nullptr ? outR[s] : inL;

        if (auditionActiveThisBlock)
        {
            if (auditionReadPos < audLen)
            {
                inL += audL[auditionReadPos];
                inR += audR[auditionReadPos];
                ++auditionReadPos;
                auditionPlayheadNorm.store (static_cast<float> (auditionReadPos) / static_cast<float> (audLen),
                                            std::memory_order_relaxed);
            }
            else
            {
                auditionActiveThisBlock = false;
                auditionPlaying.store (false, std::memory_order_release);
                auditionPlayheadNorm.store (0.0f, std::memory_order_relaxed);
            }
        }

        const float fb     = feedbackSmoother.getNextValue();
        const float mix    = dryWetSmoother.getNextValue();
        const float spread = spreadSmoother.getNextValue();
        const float cutoff = filterCutoffSmoother.getNextValue();
        const float active = bypassWetSmoother.getNextValue();

        // Sidechain Vocal Envelope Follower para Ducking automatico
        const float inputEnv = 0.5f * (std::abs (inL) + std::abs (inR));
        duckEnvelope = (inputEnv > duckEnvelope)
            ? (duckAttackCoeff * duckEnvelope + (1.0f - duckAttackCoeff) * inputEnv)
            : (duckReleaseCoeff * duckEnvelope + (1.0f - duckReleaseCoeff) * inputEnv);
        const float duckExcess = juce::jmax (0.0f, duckEnvelope - 0.02f);
        const float duckGain   = juce::jlimit (0.24f, 1.0f, 1.0f / (1.0f + duckExcess * 16.0f));

        // Escribir entrada vocal + retorno calido acotado del bus de feedback
        delayL[delayWritePos] = inL + fbStateL * (0.16f * fb);
        delayR[delayWritePos] = inR + fbStateR * (0.16f * fb);

        wetLowPass.setCutoffFrequency (cutoff);

        float wetSumL = 0.0f;
        float wetSumR = 0.0f;

        for (int tap = 0; tap < kNumTaps; ++tap)
        {
            const float delaySamples = tapDelaySmoothers[static_cast<size_t> (tap)].getNextValue();
            float readPos = static_cast<float> (delayWritePos) - delaySamples;
            while (readPos < 0.0f)
                readPos += static_cast<float> (delayBufferLength);

            const int idx0 = static_cast<int> (readPos);
            const int idx1 = (idx0 + 1) % delayBufferLength;
            const float frac = readPos - static_cast<float> (idx0);

            const float sampleL = delayL[idx0] + frac * (delayL[idx1] - delayL[idx0]);
            const float sampleR = delayR[idx0] + frac * (delayR[idx1] - delayR[idx0]);
            const float monoTap = 0.5f * (sampleL + sampleR);

            const float sign = (tap % 2 == 0) ? -1.0f : 1.0f;
            const float pan  = 0.5f + 0.5f * sign * spread;
            const float angle = pan * kPiOver2;
            const float panGainL = std::cos (angle) * 1.4142135f;
            const float panGainR = std::sin (angle) * 1.4142135f;

            const float tapL = sampleL * (1.0f - spread) + monoTap * panGainL * spread;
            const float tapR = sampleR * (1.0f - spread) + monoTap * panGainR * spread;

            const float tapWeight = tapGains[static_cast<size_t> (tap)] * fb;
            wetSumL += tapL * tapWeight;
            wetSumR += tapR * tapWeight;
        }

        // HPF ~140 Hz -> Saturacion armonica suave (tanh) -> LPF -> Sidechain Ducking
        const float cleanWetL = wetHighPass.processSample (0, wetSumL);
        const float cleanWetR = wetHighPass.processSample (1, wetSumR);

        const float warmWetL = std::tanh (cleanWetL * 1.35f) * 0.85f;
        const float warmWetR = std::tanh (cleanWetR * 1.35f) * 0.85f;

        const float toneWetL = wetLowPass.processSample (0, warmWetL);
        const float toneWetR = wetLowPass.processSample (1, warmWetR);

        fbStateL = toneWetL;
        fbStateR = toneWetR;

        const float duckedWetL = toneWetL * duckGain;
        const float duckedWetR = toneWetR * duckGain;

        const float processedL = inL * (1.0f - mix) + duckedWetL * mix;
        const float processedR = inR * (1.0f - mix) + duckedWetR * mix;

        const float finalL = inL * (1.0f - active) + processedL * active;
        const float finalR = inR * (1.0f - active) + processedR * active;

        if (outR != nullptr)
        {
            outL[s] = finalL;
            outR[s] = finalR;
        }
        else
        {
            outL[s] = 0.5f * (finalL + finalR);
        }

        delayWritePos = (delayWritePos + 1) % delayBufferLength;
    }

    audioReadingSlot.store (-1, std::memory_order_release);
}

void EchoCatcherAudioProcessor::startCapture()
{
    stopAudition();
    recordFifo.reset();
    recordRingBuffer.clear();

    const int maxFrames = static_cast<int> (std::ceil (currentSampleRate * kMaxCaptureSeconds));
    captureAccumBuffer.setSize (2, maxFrames);
    captureAccumBuffer.clear();
    captureAccumFrames = 0;

    capturing.store (true, std::memory_order_release);
}

void EchoCatcherAudioProcessor::stopCapture()
{
    if (! capturing.load (std::memory_order_acquire))
        return;

    capturing.store (false, std::memory_order_release);
    pollCapturedAudio();

    if (captureAccumFrames > 64)
    {
        const juce::ScopedLock lock (uiSourceLock);
        masterSourceBuffer.setSize (2, captureAccumFrames);
        masterSourceBuffer.copyFrom (0, 0, captureAccumBuffer, 0, 0, captureAccumFrames);
        masterSourceBuffer.copyFrom (1, 0, captureAccumBuffer, 1, 0, captureAccumFrames);
        masterSourceSampleRate = currentSampleRate;
        sourceName = "LIVE CAPTURE (" + juce::String (static_cast<double> (captureAccumFrames) / masterSourceSampleRate, 2) + " s)";
    }

    commitMessageBufferToAudioSource();
}

bool EchoCatcherAudioProcessor::pollCapturedAudio()
{
    if (! capturing.load (std::memory_order_acquire))
        return false;

    const int ready = recordFifo.getNumReady();
    if (ready <= 0)
        return false;

    const auto readHandle = recordFifo.read (ready);
    const int maxFrames = captureAccumBuffer.getNumSamples();
    bool updated = false;

    auto appendChunk = [&] (int startIdx, int count)
    {
        if (count <= 0 || captureAccumFrames >= maxFrames)
            return;

        const int toCopy = juce::jmin (count, maxFrames - captureAccumFrames);
        captureAccumBuffer.copyFrom (0, captureAccumFrames, recordRingBuffer, 0, startIdx, toCopy);
        captureAccumBuffer.copyFrom (1, captureAccumFrames, recordRingBuffer, 1, startIdx, toCopy);
        captureAccumFrames += toCopy;
        updated = true;
    };

    appendChunk (readHandle.startIndex1, readHandle.blockSize1);
    appendChunk (readHandle.startIndex2, readHandle.blockSize2);

    if (updated)
    {
        const juce::ScopedLock lock (uiSourceLock);
        masterSourceBuffer.setSize (2, captureAccumFrames, false, false, true);
        masterSourceBuffer.copyFrom (0, 0, captureAccumBuffer, 0, 0, captureAccumFrames);
        masterSourceBuffer.copyFrom (1, 0, captureAccumBuffer, 1, 0, captureAccumFrames);
        masterSourceSampleRate = currentSampleRate;
        sourceName = "CAPTURING LIVE...";
    }

    if (captureAccumFrames >= maxFrames)
        stopCapture();

    return updated;
}

bool EchoCatcherAudioProcessor::loadAudioFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    stopCapture();
    stopAudition();

    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const juce::int64 maxAllowed = static_cast<juce::int64> (reader->sampleRate * 30.0);
    const int numSamples = static_cast<int> (juce::jmin (reader->lengthInSamples, maxAllowed));

    juce::AudioBuffer<float> loaded (2, numSamples);
    loaded.clear();

    if (reader->numChannels == 1)
    {
        reader->read (&loaded, 0, numSamples, 0, true, false);
        loaded.copyFrom (1, 0, loaded, 0, 0, numSamples);
    }
    else
    {
        reader->read (&loaded, 0, numSamples, 0, true, true);
    }

    {
        const juce::ScopedLock lock (uiSourceLock);
        masterSourceBuffer = std::move (loaded);
        masterSourceSampleRate = reader->sampleRate > 1000.0 ? reader->sampleRate : 44100.0;
        sourceName = file.getFileName();
    }

    if (auto* inP = apvts.getParameter (EchoParamIDs::inPoint))
        inP->setValueNotifyingHost (0.0f);
    if (auto* outP = apvts.getParameter (EchoParamIDs::outPoint))
        outP->setValueNotifyingHost (1.0f);

    commitMessageBufferToAudioSource();
    return true;
}

void EchoCatcherAudioProcessor::applyFiveMsMicroFades (juce::AudioBuffer<float>& buffer, double sampleRate) noexcept
{
    const int totalSamples = buffer.getNumSamples();
    if (totalSamples < 4)
        return;

    const int fadeSamples = juce::jmin (totalSamples / 2, static_cast<int> (std::round (0.005 * sampleRate)));
    if (fadeSamples <= 0)
        return;

    constexpr float kPi = 3.14159265359f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        for (int i = 0; i < fadeSamples; ++i)
        {
            const float fadeInGain = 0.5f * (1.0f - std::cos (kPi * static_cast<float> (i) / static_cast<float> (fadeSamples)));
            data[i] *= fadeInGain;

            const int tailIdx = totalSamples - 1 - i;
            data[tailIdx] *= fadeInGain;
        }
    }
}

juce::AudioBuffer<float> EchoCatcherAudioProcessor::resampleBuffer (const juce::AudioBuffer<float>& src,
                                                                    double srcRate,
                                                                    double dstRate)
{
    const int srcFrames = src.getNumSamples();
    if (srcFrames <= 0 || std::abs (srcRate - dstRate) < 1.0)
        return src;

    const double ratio = srcRate / dstRate;
    const int dstFrames = juce::jmax (1, static_cast<int> (std::ceil (static_cast<double> (srcFrames) / ratio)));
    juce::AudioBuffer<float> dst (2, dstFrames);

    for (int ch = 0; ch < 2; ++ch)
    {
        juce::LagrangeInterpolator resampler;
        resampler.reset();
        resampler.process (ratio,
                           src.getReadPointer (ch),
                           dst.getWritePointer (ch),
                           dstFrames);
    }

    return dst;
}

void EchoCatcherAudioProcessor::commitMessageBufferToAudioSource()
{
    juce::AudioBuffer<float> sliceCopy;
    double srcRate = 44100.0;

    {
        const juce::ScopedLock lock (uiSourceLock);
        if (masterSourceBuffer.getNumSamples() <= 0)
            return;

        srcRate = masterSourceSampleRate;
        const int total = masterSourceBuffer.getNumSamples();
        const float inNorm  = juce::jlimit (0.0f, 0.98f, inPointParam->load (std::memory_order_relaxed));
        const float outNorm = juce::jlimit (inNorm + 0.01f, 1.0f, outPointParam->load (std::memory_order_relaxed));

        const int startSample = juce::jlimit (0, total - 1, static_cast<int> (inNorm * static_cast<float> (total)));
        const int endSample   = juce::jlimit (startSample + 1, total, static_cast<int> (outNorm * static_cast<float> (total)));
        const int sliceLen    = endSample - startSample;

        sliceCopy.setSize (2, sliceLen);
        sliceCopy.copyFrom (0, 0, masterSourceBuffer, 0, startSample, sliceLen);
        sliceCopy.copyFrom (1, 0, masterSourceBuffer, 1, startSample, sliceLen);
    }

    auto resampled = resampleBuffer (sliceCopy, srcRate, currentSampleRate);
    applyFiveMsMicroFades (resampled, currentSampleRate);
    const int newLen = resampled.getNumSamples();

    const int currentPub = publishedAuditionSlot.load (std::memory_order_acquire);
    const int targetSlot = 1 - currentPub;

    while (audioReadingSlot.load (std::memory_order_acquire) == targetSlot)
        std::this_thread::yield();

    auditionSlots[static_cast<size_t> (targetSlot)] = std::move (resampled);
    auditionSlotLengths[static_cast<size_t> (targetSlot)] = newLen;
    publishedAuditionSlot.store (targetSlot, std::memory_order_release);
}

void EchoCatcherAudioProcessor::triggerAudition()
{
    if (! hasSourceAudio())
        return;

    commitMessageBufferToAudioSource();
    auditionResetRequested.store (true, std::memory_order_release);
    auditionPlayheadNorm.store (0.0f, std::memory_order_relaxed);
    auditionPlaying.store (true, std::memory_order_release);
}

void EchoCatcherAudioProcessor::stopAudition()
{
    auditionPlaying.store (false, std::memory_order_release);
    auditionPlayheadNorm.store (0.0f, std::memory_order_relaxed);
}

bool EchoCatcherAudioProcessor::hasSourceAudio() const noexcept
{
    const juce::ScopedLock lock (uiSourceLock);
    return masterSourceBuffer.getNumSamples() > 0;
}

juce::String EchoCatcherAudioProcessor::getSourceLabel() const
{
    const juce::ScopedLock lock (uiSourceLock);
    return sourceName;
}

double EchoCatcherAudioProcessor::getSourceSampleRate() const noexcept
{
    const juce::ScopedLock lock (uiSourceLock);
    return masterSourceSampleRate;
}

double EchoCatcherAudioProcessor::getSourceDurationSeconds() const noexcept
{
    const juce::ScopedLock lock (uiSourceLock);
    if (masterSourceBuffer.getNumSamples() <= 0 || masterSourceSampleRate <= 0.0)
        return 0.0;
    return static_cast<double> (masterSourceBuffer.getNumSamples()) / masterSourceSampleRate;
}

std::vector<float> EchoCatcherAudioProcessor::getWaveformPeaks (int numBins) const
{
    std::vector<float> peaks (static_cast<size_t> (juce::jmax (1, numBins)), 0.0f);
    const juce::ScopedLock lock (uiSourceLock);

    const int totalSamples = masterSourceBuffer.getNumSamples();
    if (totalSamples <= 0 || numBins <= 0)
        return peaks;

    const float* ch0 = masterSourceBuffer.getReadPointer (0);
    const float* ch1 = masterSourceBuffer.getNumChannels() > 1 ? masterSourceBuffer.getReadPointer (1) : ch0;

    for (int b = 0; b < numBins; ++b)
    {
        const int start = static_cast<int> ((static_cast<juce::int64> (b) * totalSamples) / numBins);
        const int end   = juce::jmax (start + 1, static_cast<int> ((static_cast<juce::int64> (b + 1) * totalSamples) / numBins));
        float maxAmp = 0.0f;
        for (int i = start; i < end; ++i)
        {
            const float v = 0.5f * (std::abs (ch0[i]) + std::abs (ch1[i]));
            if (v > maxAmp)
                maxAmp = v;
        }
        peaks[static_cast<size_t> (b)] = juce::jlimit (0.0f, 1.0f, maxAmp);
    }

    return peaks;
}

// ============================================================================
// Factory & User Presets
// ============================================================================
const std::array<EchoFactoryPreset, EchoCatcherAudioProcessor::kNumFactoryPresets>& EchoCatcherAudioProcessor::getFactoryPresets() noexcept
{
    static const std::array<EchoFactoryPreset, kNumFactoryPresets> presets {{
        { "Trap Clean 1/4",    1, false, 48.0f, 6400.0f, 45.0f, 38.0f, 0.22f, 0.80f, 0.68f, 0.18f },
        { "R&B Silky Tail",    1, false, 68.0f, 3100.0f, 72.0f, 46.0f, 0.32f, 0.86f, 0.76f, 0.34f },
        { "Slapback 1/8 Dot",  2, true,  38.0f, 4800.0f, 35.0f, 42.0f, 0.15f, 0.65f, 0.50f, 0.08f },
        { "Wide Ping-Pong",    2, false, 64.0f, 8200.0f, 98.0f, 50.0f, 0.28f, 0.88f, 0.74f, 0.30f },
        { "Lo-Fi Filtered",    0, false, 58.0f, 1450.0f, 55.0f, 52.0f, 0.26f, 0.74f, 0.66f, 0.24f }
    }};
    return presets;
}

juce::File EchoCatcherAudioProcessor::getUserPresetsDirectory()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("EchoCatcher")
                   .getChildFile ("Presets");
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

std::vector<juce::File> EchoCatcherAudioProcessor::getUserPresetFiles() const
{
    auto dir = getUserPresetsDirectory();
    juce::Array<juce::File> found;
    dir.findChildFiles (found, juce::File::findFiles, false, "*.xml");

    std::vector<juce::File> result;
    result.reserve (static_cast<size_t> (found.size()));
    for (const auto& f : found)
        result.push_back (f);

    std::sort (result.begin(), result.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileNameWithoutExtension().compareIgnoreCase (b.getFileNameWithoutExtension()) < 0;
    });
    return result;
}

void EchoCatcherAudioProcessor::applyFactoryPreset (int index)
{
    if (index < 0 || index >= kNumFactoryPresets)
        return;

    const auto& p = getFactoryPresets()[static_cast<size_t> (index)];
    auto setParam = [this] (const char* id, float rawVal)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (rawVal));
    };

    setParam (EchoParamIDs::division,  static_cast<float> (p.divisionIdx));
    setParam (EchoParamIDs::dotted,    p.dotted ? 1.0f : 0.0f);
    setParam (EchoParamIDs::feedback,  p.feedback);
    setParam (EchoParamIDs::filter,    p.filterHz);
    setParam (EchoParamIDs::spread,    p.spread);
    setParam (EchoParamIDs::dryWet,    p.dryWet);
    setParam (EchoParamIDs::bypass,    0.0f);
    setParam (EchoParamIDs::bezierC1X, p.c1x);
    setParam (EchoParamIDs::bezierC1Y, p.c1y);
    setParam (EchoParamIDs::bezierC2X, p.c2x);
    setParam (EchoParamIDs::bezierC2Y, p.c2y);

    recomputeCachedTapGains();
    activePresetName = p.name;
}

bool EchoCatcherAudioProcessor::saveUserPreset (const juce::String& presetName)
{
    const auto sanitized = juce::File::createLegalFileName (presetName.trim());
    if (sanitized.isEmpty())
        return false;

    auto dir = getUserPresetsDirectory();
    auto file = dir.getChildFile (sanitized + ".xml");

    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml == nullptr)
        return false;

    if (! xml->writeTo (file))
        return false;

    activePresetName = sanitized;
    return true;
}

bool EchoCatcherAudioProcessor::loadUserPreset (const juce::File& presetFile)
{
    if (! presetFile.existsAsFile())
        return false;

    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (presetFile));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    // Preservar los marcadores IN/OUT del recorte vocal actual del usuario
    const float prevIn  = inPointParam->load (std::memory_order_relaxed);
    const float prevOut = outPointParam->load (std::memory_order_relaxed);

    apvts.replaceState (juce::ValueTree::fromXml (*xml));

    if (auto* inP = apvts.getParameter (EchoParamIDs::inPoint))
        inP->setValueNotifyingHost (inP->convertTo0to1 (prevIn));
    if (auto* outP = apvts.getParameter (EchoParamIDs::outPoint))
        outP->setValueNotifyingHost (outP->convertTo0to1 (prevOut));

    recomputeCachedTapGains();
    activePresetName = presetFile.getFileNameWithoutExtension();
    return true;
}

// ============================================================================
// Offline WAV Render (140 Hz HPF + Warm tanh + LPF + Vocal Sidechain Ducking)
// ============================================================================
juce::File EchoCatcherAudioProcessor::renderSliceAndEchoesToTempWav()
{
    juce::AudioBuffer<float> sliceBuffer;
    double renderRate = currentSampleRate > 1000.0 ? currentSampleRate : 44100.0;

    {
        const juce::ScopedLock lock (uiSourceLock);
        const int total = masterSourceBuffer.getNumSamples();
        if (total <= 0)
            return {};

        const float inNorm  = juce::jlimit (0.0f, 0.98f, inPointParam->load (std::memory_order_relaxed));
        const float outNorm = juce::jlimit (inNorm + 0.01f, 1.0f, outPointParam->load (std::memory_order_relaxed));

        const int startSample = juce::jlimit (0, total - 1, static_cast<int> (inNorm * static_cast<float> (total)));
        const int endSample   = juce::jlimit (startSample + 1, total, static_cast<int> (outNorm * static_cast<float> (total)));
        const int sliceLen    = endSample - startSample;

        juce::AudioBuffer<float> rawSlice (2, sliceLen);
        rawSlice.copyFrom (0, 0, masterSourceBuffer, 0, startSample, sliceLen);
        rawSlice.copyFrom (1, 0, masterSourceBuffer, 1, startSample, sliceLen);

        sliceBuffer = resampleBuffer (rawSlice, masterSourceSampleRate, renderRate);
    }

    applyFiveMsMicroFades (sliceBuffer, renderRate);

    const int sliceFrames = sliceBuffer.getNumSamples();
    const double bpm = hostBpm.load (std::memory_order_relaxed);
    const double stepSamplesDouble = getStepSecondsForCurrentSync (bpm) * renderRate;
    const int maxTapOffset = static_cast<int> (std::ceil (stepSamplesDouble * static_cast<double> (kNumTaps)));
    const int tailSafety   = static_cast<int> (std::round (renderRate * 0.25));
    const int totalRenderFrames = sliceFrames + maxTapOffset + tailSafety;

    juce::AudioBuffer<float> rendered (2, totalRenderFrames);
    rendered.clear();

    const bool isBypassed = bypassParam->load (std::memory_order_relaxed) > 0.5f;
    const float fb     = feedbackParam->load (std::memory_order_relaxed) * 0.01f;
    const float mix    = isBypassed ? 0.0f : (dryWetParam->load (std::memory_order_relaxed) * 0.01f);
    const float spread = spreadParam->load (std::memory_order_relaxed) * 0.01f;
    const float cutoff = filterParam->load (std::memory_order_relaxed);
    const auto tapGains = getTapGainsSnapshot();

    juce::AudioBuffer<float> wetBus (2, totalRenderFrames);
    wetBus.clear();

    const float* srcL = sliceBuffer.getReadPointer (0);
    const float* srcR = sliceBuffer.getReadPointer (1);
    float* wetL = wetBus.getWritePointer (0);
    float* wetR = wetBus.getWritePointer (1);

    constexpr float kPiOver2 = 1.57079632679f;

    for (int tap = 0; tap < kNumTaps; ++tap)
    {
        const int offset = static_cast<int> (std::round (stepSamplesDouble * static_cast<double> (tap + 1)));
        const float sign = (tap % 2 == 0) ? -1.0f : 1.0f;
        const float pan  = 0.5f + 0.5f * sign * spread;
        const float angle = pan * kPiOver2;
        const float panGainL = std::cos (angle) * 1.4142135f;
        const float panGainR = std::sin (angle) * 1.4142135f;
        const float tapWeight = tapGains[static_cast<size_t> (tap)] * fb;

        for (int i = 0; i < sliceFrames; ++i)
        {
            const int dstIdx = i + offset;
            if (dstIdx >= totalRenderFrames)
                break;

            const float sL = srcL[i];
            const float sR = srcR[i];
            const float mono = 0.5f * (sL + sR);

            const float tapL = sL * (1.0f - spread) + mono * panGainL * spread;
            const float tapR = sR * (1.0f - spread) + mono * panGainR * spread;

            wetL[dstIdx] += tapL * tapWeight;
            wetR[dstIdx] += tapR * tapWeight;
        }
    }

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = renderRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (totalRenderFrames);
    spec.numChannels      = 2;

    juce::dsp::StateVariableTPTFilter<float> offlineLpf;
    juce::dsp::StateVariableTPTFilter<float> offlineHpf;
    offlineLpf.prepare (spec);
    offlineLpf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    offlineLpf.setResonance (0.707f);
    offlineLpf.setCutoffFrequency (cutoff);

    offlineHpf.prepare (spec);
    offlineHpf.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    offlineHpf.setResonance (0.707f);
    offlineHpf.setCutoffFrequency (140.0f);

    const float offAttack  = std::exp (-1.0f / (0.004f * static_cast<float> (renderRate)));
    const float offRelease = std::exp (-1.0f / (0.220f * static_cast<float> (renderRate)));
    float offDuckEnv = 0.0f;

    float* outL = rendered.getWritePointer (0);
    float* outR = rendered.getWritePointer (1);

    for (int i = 0; i < totalRenderFrames; ++i)
    {
        const float dryL = (i < sliceFrames) ? srcL[i] : 0.0f;
        const float dryR = (i < sliceFrames) ? srcR[i] : 0.0f;

        const float inputEnv = 0.5f * (std::abs (dryL) + std::abs (dryR));
        offDuckEnv = (inputEnv > offDuckEnv)
            ? (offAttack * offDuckEnv + (1.0f - offAttack) * inputEnv)
            : (offRelease * offDuckEnv + (1.0f - offRelease) * inputEnv);
        const float duckExcess = juce::jmax (0.0f, offDuckEnv - 0.02f);
        const float duckGain   = juce::jlimit (0.24f, 1.0f, 1.0f / (1.0f + duckExcess * 16.0f));

        const float cleanWetL = offlineHpf.processSample (0, wetL[i]);
        const float cleanWetR = offlineHpf.processSample (1, wetR[i]);

        const float warmWetL = std::tanh (cleanWetL * 1.35f) * 0.85f;
        const float warmWetR = std::tanh (cleanWetR * 1.35f) * 0.85f;

        const float filtWetL = offlineLpf.processSample (0, warmWetL) * duckGain;
        const float filtWetR = offlineLpf.processSample (1, warmWetR) * duckGain;

        outL[i] = juce::jlimit (-0.99f, 0.99f, dryL * (1.0f - mix) + filtWetL * mix);
        outR[i] = juce::jlimit (-0.99f, 0.99f, dryR * (1.0f - mix) + filtWetR * mix);
    }

    auto exportDir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("EchoCatcher_Exports");
    exportDir.createDirectory();

    const int index = exportCounter.fetch_add (1, std::memory_order_relaxed);
    auto outFile = exportDir.getChildFile ("EchoCatcher_Throw_" + juce::String (index).paddedLeft ('0', 3) + ".wav");
    if (outFile.existsAsFile())
        outFile.deleteFile();

    juce::WavAudioFormat wavFormat;
    std::unique_ptr<juce::FileOutputStream> fileStream (outFile.createOutputStream());
    if (fileStream == nullptr)
        return {};

    std::unique_ptr<juce::AudioFormatWriter> writer (
        wavFormat.createWriterFor (fileStream.get(), renderRate, 2, 24, {}, 0));

    if (writer == nullptr)
        return {};

    fileStream.release();
    writer->writeFromAudioSampleBuffer (rendered, 0, totalRenderFrames);
    writer.reset();

    return outFile;
}

juce::AudioProcessorEditor* EchoCatcherAudioProcessor::createEditor()
{
    return new EchoCatcherAudioProcessorEditor (*this);
}

bool EchoCatcherAudioProcessor::hasEditor() const { return true; }

void EchoCatcherAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
    {
        xml->setAttribute ("themeIndex",  activeThemeIndex.load (std::memory_order_relaxed));
        xml->setAttribute ("themeBase",   getCustomThemeBase().toString());
        xml->setAttribute ("themeAccent", getCustomThemeAccent().toString());
        copyXmlToBinary (*xml, destData);
    }
}

void EchoCatcherAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        if (xmlState->hasAttribute ("themeIndex"))
        {
            activeThemeIndex.store (xmlState->getIntAttribute ("themeIndex", 0), std::memory_order_relaxed);
            customBaseArgb.store (juce::Colour::fromString (xmlState->getStringAttribute ("themeBase", "ff0b6d6e")).getARGB(),
                                  std::memory_order_relaxed);
            customAccentArgb.store (juce::Colour::fromString (xmlState->getStringAttribute ("themeAccent", "ffa7d76f")).getARGB(),
                                    std::memory_order_relaxed);
        }

        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
        recomputeCachedTapGains();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EchoCatcherAudioProcessor();
}
