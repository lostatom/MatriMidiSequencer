#pragma once

#include "Presets.h"
#include "SequencerEngine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

class MyDreamSequencerProcessor : public juce::AudioProcessor,
                                    private juce::AudioProcessorValueTreeState::Listener,
                                    private juce::AsyncUpdater
{
public:
    static constexpr int kNumPatterns = 8;

    struct PatternSlot
    {
        bool populated = false;
        int rateIndex = 3;
        float swing = 0.50f;
        int direction = 0;
        int startStep = 1;
        int endStep = 16;
        float gateLength = 0.55f;
        int rootNote = 0;
        int octave = -1;
        int scaleIndex = static_cast<int>(mds::ScaleType::NaturalMinor);
        int pitchRange = 1;
        int rowBTarget = 5;
        std::array<mds::StepPresetData, 16> steps {};
    };

    MyDreamSequencerProcessor();
    ~MyDreamSequencerProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return true; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const { return apvts; }

    // Performance & pattern actions (called from message thread)
    void applyPreset(int presetIndex);
    void randomizePitch();
    void randomizeGates();
    void mutatePattern();
    void shiftPattern(int delta);
    void triggerReset();
    void triggerPanic();

    // Multi-Pattern Bank (P1..P8)
    int getCurrentPatternIndex() const { return currentPatternIndex.load(std::memory_order_relaxed); }
    bool isPatternPopulated(int slotIndex) const;
    bool hasClipboard() const { return hasClipboardPattern; }
    void selectPattern(int slotIndex);
    void saveCurrentPattern();
    void copyCurrentPattern();
    void pasteToCurrentPattern();
    void clearCurrentPattern();

    struct TelemetrySnapshot
    {
        std::atomic<int> currentStep { 0 };
        std::atomic<bool> gateHigh { false };
        std::atomic<bool> clockPulse { false };
        std::atomic<int> lastNote { 60 };
        std::atomic<int> lastVelocity { 96 };
        std::atomic<int> lastCC { 64 };
        std::atomic<double> effectiveBpm { 120.0 };
        std::atomic<int> transposeOffset { 0 };
        std::atomic<bool> hostPlaying { false };
    };

    const TelemetrySnapshot& getTelemetry() const { return telemetry; }

    static juce::String stepParamId(int stepIndex, const char* suffix);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void cacheParameterPointers();
    mds::SequencerParams readParams() const;

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void handleAsyncUpdate() override;
    PatternSlot captureLivePattern() const;
    void loadPatternIntoAPVTS(const PatternSlot& slot);
    static PatternSlot presetToSlot(const mds::SequencerPreset& preset, bool populated);

    juce::AudioProcessorValueTreeState apvts;
    mds::SequencerEngine engine;
    TelemetrySnapshot telemetry;

    std::array<PatternSlot, kNumPatterns> patternBank {};
    PatternSlot clipboardPattern {};
    bool hasClipboardPattern = false;
    std::atomic<int> currentPatternIndex { 0 };
    std::atomic<int> pendingAutomatedSlot { 0 };
    bool isApplyingPattern = false;

    // Cached raw parameter pointers
    std::atomic<float>* pRun = nullptr;
    std::atomic<float>* pSyncMode = nullptr;
    std::atomic<float>* pTempo = nullptr;
    std::atomic<float>* pRate = nullptr;
    std::atomic<float>* pSwing = nullptr;
    std::atomic<float>* pDirection = nullptr;
    std::atomic<float>* pStartStep = nullptr;
    std::atomic<float>* pEndStep = nullptr;
    std::atomic<float>* pGateLength = nullptr;

    std::atomic<float>* pRootNote = nullptr;
    std::atomic<float>* pOctave = nullptr;
    std::atomic<float>* pScale = nullptr;
    std::atomic<float>* pPitchRange = nullptr;

    std::atomic<float>* pRowBTarget = nullptr;
    std::atomic<float>* pMidiChannel = nullptr;
    std::atomic<float>* pMidiInMode = nullptr;
    std::atomic<float>* pGlideCC = nullptr;

    struct StepParamPtrs
    {
        std::atomic<float>* pitch = nullptr;
        std::atomic<float>* mod = nullptr;
        std::atomic<float>* gate = nullptr;
        std::atomic<float>* slide = nullptr;
        std::atomic<float>* accent = nullptr;
        std::atomic<float>* skip = nullptr;
    };
    std::array<StepParamPtrs, 16> pSteps {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MyDreamSequencerProcessor)
};
