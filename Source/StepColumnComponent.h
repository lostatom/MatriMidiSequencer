#pragma once

#include "ModularLookAndFeel.h"
#include "PluginProcessor.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace mds
{

class StepColumnComponent : public juce::Component
{
public:
    StepColumnComponent(int stepIndex, juce::AudioProcessorValueTreeState& apvts);
    ~StepColumnComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setActive(bool active);
    void updateReadouts(int rootNote, int octave, ScaleType scale, int pitchRange);

private:
    int stepIdx;
    juce::AudioProcessorValueTreeState& apvtsRef;
    bool isActiveStep = false;
    bool isSkipped = false;

    int cachedRoot = 0;
    int cachedOctave = 0;
    ScaleType cachedScale = ScaleType::NaturalMinor;
    int cachedRange = 2;

    DoubleClickEditableSlider pitchKnob;
    DoubleClickEditableSlider modKnob;

    EditableReadoutLabel noteLabel;
    EditableReadoutLabel modLabel;

    juce::ToggleButton gateButton { "GATE" };
    juce::ToggleButton slideButton { "SLD" };
    juce::ToggleButton accentButton { "ACC" };
    juce::ToggleButton skipButton { "SKIP" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> modAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> gateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> slideAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> accentAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> skipAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepColumnComponent)
};

} // namespace mds
