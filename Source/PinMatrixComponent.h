#pragma once

#include "ModularLookAndFeel.h"
#include "PluginProcessor.h"
#include "Scales.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace mds
{

class PinMatrixComponent : public juce::Component
{
public:
    static constexpr int kRulerWidth = 68;
    static constexpr int kLedRailHeight = 32;

    explicit PinMatrixComponent(juce::AudioProcessorValueTreeState& apvts);
    ~PinMatrixComponent() override = default;

    void setDisplayState(int activeStep,
                         int rootNote,
                         int octave,
                         ScaleType scale,
                         int pitchRange,
                         int startStep,
                         int endStep);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

private:
    enum class DragMode
    {
        None = 0,
        Paint,
        Erase
    };

    int getTotalSteps() const;
    bool hitTestCell(juce::Point<int> pos, int& outCol, int& outDegree) const;
    void setStepParam(int col, const char* suffix, float value);
    void cyclePinMode(int col);

    juce::AudioProcessorValueTreeState& apvtsRef;

    int activeStepIdx = 0;
    int cachedRoot = 0;
    int cachedOctave = -1;
    ScaleType cachedScale = ScaleType::NaturalMinor;
    int cachedRange = 2;
    int cachedStartStep = 1;
    int cachedEndStep = 16;

    int hoverCol = -1;
    int hoverDegree = -1;
    DragMode dragMode = DragMode::None;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PinMatrixComponent)
};

} // namespace mds
