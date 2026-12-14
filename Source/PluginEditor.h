#pragma once

#include "ModularLookAndFeel.h"
#include "PinMatrixComponent.h"
#include "PluginProcessor.h"
#include "StepColumnComponent.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <memory>

class MyDreamSequencerEditor : public juce::AudioProcessorEditor,
                               private juce::Timer
{
public:
    explicit MyDreamSequencerEditor(MyDreamSequencerProcessor&);
    ~MyDreamSequencerEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(mds::DoubleClickEditableSlider& s, juce::Label& l, mds::EditableReadoutLabel& valLabel,
                   const juce::String& text, juce::Colour accent);
    void setupCombo(juce::ComboBox& c, juce::Label& l, const juce::String& text);
    void updatePatternBankButtons();

    MyDreamSequencerProcessor& processor;
    mds::ModularLookAndFeel lookAndFeel;

    // 1. CLOCK module
    juce::ToggleButton runButton { "RUN" };
    juce::TextButton resetButton { "RESET" };
    juce::ComboBox syncBox;
    juce::Label syncLabel;
    mds::DoubleClickEditableSlider tempoKnob;
    juce::Label tempoLabel;
    mds::EditableReadoutLabel tempoValLabel;
    juce::ComboBox rateBox;
    juce::Label rateLabel;
    mds::DoubleClickEditableSlider swingKnob;
    juce::Label swingLabel;
    mds::EditableReadoutLabel swingValLabel;

    // 2. SEQUENCE module
    juce::ComboBox directionBox;
    juce::Label directionLabel;
    mds::DoubleClickEditableSlider startStepKnob;
    juce::Label startStepLabel;
    mds::EditableReadoutLabel startStepValLabel;
    mds::DoubleClickEditableSlider endStepKnob;
    juce::Label endStepLabel;
    mds::EditableReadoutLabel endStepValLabel;
    mds::DoubleClickEditableSlider gateLenKnob;
    juce::Label gateLenLabel;
    mds::EditableReadoutLabel gateLenValLabel;

    // 3. QUANTIZER module
    juce::ComboBox rootBox;
    juce::Label rootLabel;
    mds::DoubleClickEditableSlider octaveKnob;
    juce::Label octaveLabel;
    mds::EditableReadoutLabel octaveValLabel;
    juce::ComboBox scaleBox;
    juce::Label scaleLabel;
    juce::ComboBox rangeBox;
    juce::Label rangeLabel;

    // 4. MOD & MIDI module
    juce::ComboBox rowBTargetBox;
    juce::Label rowBTargetLabel;
    mds::DoubleClickEditableSlider midiChKnob;
    juce::Label midiChLabel;
    mds::EditableReadoutLabel midiChValLabel;
    juce::ComboBox midiInBox;
    juce::Label midiInLabel;
    juce::ToggleButton glideCCButton { "GLIDE CC" };

    // Pattern Bank Strip
    std::array<juce::TextButton, MyDreamSequencerProcessor::kNumPatterns> patternButtons;
    juce::TextButton savePatBtn { "SAVE" };
    juce::TextButton copyPatBtn { "COPY" };
    juce::TextButton pastePatBtn { "PASTE" };
    juce::TextButton clearPatBtn { "CLR" };
    juce::Label presetLabel;

    // Center Ghielmetti Pin-Matrix
    mds::PinMatrixComponent pinMatrix;

    // 16 Step Columns (compact sub-strips)
    std::array<std::unique_ptr<mds::StepColumnComponent>, 16> stepColumns;

    // Bottom Utility Bar
    juce::ComboBox presetBox;
    juce::TextButton rndPitchBtn { "RND P" };
    juce::TextButton rndGateBtn { "RND G" };
    juce::TextButton mutateBtn { "MUT" };
    juce::TextButton shiftLeftBtn { "<<" };
    juce::TextButton shiftRightBtn { ">>" };
    juce::TextButton panicBtn { "PANIC" };

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> runAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> syncAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rateAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> swingAtt;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> dirAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> startAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> endAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gateLenAtt;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rootAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> octaveAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rangeAtt;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rowBAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midiChAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> midiInAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> glideCCAtt;

    // Cached telemetry for painting
    int uiCurrentStep = 0;
    bool uiGateHigh = false;
    bool uiClockPulse = false;
    int uiLastNote = 60;
    int uiLastVel = 96;
    int uiLastCC = 64;
    double uiEffectiveBpm = 120.0;
    int uiTranspose = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MyDreamSequencerEditor)
};
