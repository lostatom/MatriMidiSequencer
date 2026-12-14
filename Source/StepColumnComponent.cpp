#include "StepColumnComponent.h"
#include <algorithm>
#include <cmath>

namespace mds
{

StepColumnComponent::StepColumnComponent(int stepIndex, juce::AudioProcessorValueTreeState& apvts)
    : stepIdx(stepIndex), apvtsRef(apvts)
{
    ModularLookAndFeel::styleEditableReadout(noteLabel, Palette::silkscreen, 10.5f);
    addAndMakeVisible(noteLabel);

    modSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    modSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    modSlider.setColour(juce::Slider::trackColourId, Palette::cyanLed);
    modSlider.onDoubleClickEdit = [this] { modLabel.showEditor(); };
    addAndMakeVisible(modSlider);

    ModularLookAndFeel::styleEditableReadout(modLabel, Palette::cyanLed.withAlpha(0.95f), 10.0f);
    addAndMakeVisible(modLabel);

    noteLabel.onCommitText = [this](const juce::String& entered)
    {
        if (const auto parsed = parsePitchInput(entered, cachedRoot, cachedOctave))
        {
            const float cv = midiNoteToPitchCV(*parsed, cachedRoot, cachedOctave, cachedScale, cachedRange);
            if (auto* param = apvtsRef.getParameter(MyDreamSequencerProcessor::stepParamId(stepIdx, "pitch")))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost(param->convertTo0to1(cv));
                param->endChangeGesture();
            }
        }
        const float pitchVal = apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(stepIdx, "pitch"))->load();
        const int midiNote = quantizePitchCV(pitchVal, cachedRoot, cachedOctave, cachedScale, cachedRange, 0);
        noteLabel.setText(midiNoteToName(midiNote), juce::dontSendNotification);
    };

    modLabel.onCommitText = [this](const juce::String& entered)
    {
        const juce::String trimmed = entered.trim();
        if (trimmed.isNotEmpty())
        {
            const std::string s = trimmed.toStdString();
            char* endPtr = nullptr;
            const double val = std::strtod(s.c_str(), &endPtr);
            if (endPtr != s.c_str() && *endPtr == '\0')
            {
                const float clamped = static_cast<float>(std::clamp(static_cast<int>(std::round(val)), 0, 127));
                if (auto* param = apvtsRef.getParameter(MyDreamSequencerProcessor::stepParamId(stepIdx, "mod")))
                {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(param->convertTo0to1(clamped));
                    param->endChangeGesture();
                }
            }
        }
        const int modVal = static_cast<int>(std::round(modSlider.getValue()));
        modLabel.setText(juce::String(modVal), juce::dontSendNotification);
    };

    auto setupBtn = [this](juce::ToggleButton& b, juce::Colour tickCol)
    {
        b.setColour(juce::ToggleButton::tickColourId, tickCol);
        addAndMakeVisible(b);
    };

    setupBtn(gateButton, Palette::amber);
    setupBtn(slideButton, Palette::cyanLed);
    setupBtn(accentButton, Palette::redLed);
    setupBtn(skipButton, Palette::silkscreenDim);

    modAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "mod"), modSlider);
    gateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "gate"), gateButton);
    slideAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "slide"), slideButton);
    accentAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "accent"), accentButton);
    skipAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "skip"), skipButton);
}

void StepColumnComponent::setActive(bool active)
{
    if (isActiveStep != active)
    {
        isActiveStep = active;
        repaint();
    }
}

void StepColumnComponent::updateReadouts(int rootNote, int octave, ScaleType scale, int pitchRange)
{
    cachedRoot = rootNote;
    cachedOctave = octave;
    cachedScale = scale;
    cachedRange = pitchRange;

    if (!noteLabel.isBeingEdited())
    {
        const float pitchVal = apvtsRef.getRawParameterValue(MyDreamSequencerProcessor::stepParamId(stepIdx, "pitch"))->load();
        const int midiNote = quantizePitchCV(pitchVal, rootNote, octave, scale, pitchRange, 0);
        noteLabel.setText(midiNoteToName(midiNote), juce::dontSendNotification);
    }

    if (!modLabel.isBeingEdited())
    {
        const int modVal = static_cast<int>(std::round(modSlider.getValue()));
        modLabel.setText(juce::String(modVal), juce::dontSendNotification);
    }

    const bool skipped = skipButton.getToggleState();
    if (isSkipped != skipped)
    {
        isSkipped = skipped;
        repaint();
    }
}

void StepColumnComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    const bool isBeatStart = (stepIdx % 4 == 0);
    const juce::Colour bg = isActiveStep
                                ? Palette::redLed.withAlpha(0.12f)
                                : (isBeatStart ? juce::Colour(0xFF1D2128) : Palette::panelBg);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(isActiveStep ? Palette::amber.withAlpha(0.85f) : Palette::panelBorder);
    g.drawRoundedRectangle(bounds, 3.0f, isActiveStep ? 1.2f : 0.8f);

    if (isSkipped)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(bounds, 3.0f);
    }
}

void StepColumnComponent::resized()
{
    const int w = getWidth();
    noteLabel.setBounds(3, 4, w - 6, 20);
    modSlider.setBounds(3, 28, w - 6, 20);
    modLabel.setBounds(3, 50, w - 6, 18);

    const int halfW = (w - 8) / 2;
    gateButton.setBounds(3, 73, halfW, 19);
    slideButton.setBounds(5 + halfW, 73, w - (8 + halfW), 19);
    accentButton.setBounds(3, 95, halfW, 19);
    skipButton.setBounds(5 + halfW, 95, w - (8 + halfW), 19);
}

} // namespace mds
