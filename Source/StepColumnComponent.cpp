#include "StepColumnComponent.h"

namespace mds
{

StepColumnComponent::StepColumnComponent(int stepIndex, juce::AudioProcessorValueTreeState& apvts)
    : stepIdx(stepIndex), apvtsRef(apvts)
{
    auto setupKnob = [this](juce::Slider& s, bool cream, juce::Colour fillCol)
    {
        s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        s.getProperties().set("creamKnob", cream);
        s.setColour(juce::Slider::rotarySliderFillColourId, fillCol);
        addAndMakeVisible(s);
    };

    setupKnob(pitchKnob, true, Palette::amber);
    setupKnob(modKnob, false, Palette::cyanLed);

    ModularLookAndFeel::styleEditableReadout(noteLabel, Palette::silkscreen, 11.0f);
    addAndMakeVisible(noteLabel);

    ModularLookAndFeel::styleEditableReadout(modLabel, Palette::cyanLed.withAlpha(0.95f), 10.5f);
    addAndMakeVisible(modLabel);

    pitchKnob.onDoubleClickEdit = [this] { noteLabel.showEditor(); };
    modKnob.onDoubleClickEdit = [this] { modLabel.showEditor(); };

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
        const int midiNote = quantizePitchCV(static_cast<float>(pitchKnob.getValue()),
                                             cachedRoot, cachedOctave, cachedScale, cachedRange, 0);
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
        const int modVal = static_cast<int>(std::round(modKnob.getValue()));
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

    pitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "pitch"), pitchKnob);
    modAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        apvts, MyDreamSequencerProcessor::stepParamId(stepIdx, "mod"), modKnob);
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
        const int midiNote = quantizePitchCV(static_cast<float>(pitchKnob.getValue()),
                                             rootNote, octave, scale, pitchRange, 0);
        noteLabel.setText(midiNoteToName(midiNote), juce::dontSendNotification);
    }

    if (!modLabel.isBeingEdited())
    {
        const int modVal = static_cast<int>(std::round(modKnob.getValue()));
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
    auto bounds = getLocalBounds().toFloat().reduced(1.5f);

    const bool isBeatStart = (stepIdx % 4 == 0);
    const juce::Colour bg = isActiveStep
                                ? Palette::amber.withAlpha(0.10f)
                                : (isBeatStart ? juce::Colour(0xFF21262D) : Palette::panelBg);

    g.setColour(bg);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(isActiveStep ? Palette::amber.withAlpha(0.85f) : Palette::panelBorder);
    g.drawRoundedRectangle(bounds, 4.0f, isActiveStep ? 1.4f : 1.0f);

    // Step number + big vintage LED
    auto topArea = bounds.removeFromTop(34.0f);
    const float ledSize = 11.0f;
    ModularLookAndFeel::drawLed(g,
                                juce::Rectangle<float>(topArea.getCentreX() - ledSize * 0.5f,
                                                       topArea.getY() + 4.0f,
                                                       ledSize, ledSize),
                                Palette::redLed,
                                isActiveStep);

    g.setColour(isActiveStep ? Palette::amber : (isBeatStart ? Palette::silkscreen : Palette::silkscreenDim));
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText(juce::String(stepIdx + 1).paddedLeft('0', 2),
               topArea.withTrimmedTop(16.0f).toNearestInt(),
               juce::Justification::centred);

    if (isSkipped)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillRoundedRectangle(bounds, 4.0f);
    }
}

void StepColumnComponent::resized()
{
    const int w = getWidth();
    pitchKnob.setBounds(3, 40, w - 6, 62);
    noteLabel.setBounds(4, 104, w - 8, 20);
    modKnob.setBounds(3, 132, w - 6, 56);
    modLabel.setBounds(4, 190, w - 8, 20);

    gateButton.setBounds(3, 222, w - 6, 34);
    slideButton.setBounds(3, 264, w - 6, 34);
    accentButton.setBounds(3, 306, w - 6, 34);
    skipButton.setBounds(3, 348, w - 6, 34);
}

} // namespace mds
