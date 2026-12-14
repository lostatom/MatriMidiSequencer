#include "PluginEditor.h"

MyDreamSequencerEditor::MyDreamSequencerEditor(MyDreamSequencerProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);

    auto& apvts = processor.getAPVTS();

    // 1. CLOCK
    runButton.setColour(juce::ToggleButton::tickColourId, mds::Palette::greenLed);
    addAndMakeVisible(runButton);
    runAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "run", runButton);

    resetButton.onClick = [this] { processor.triggerReset(); };
    addAndMakeVisible(resetButton);

    syncBox.addItemList({ "Host", "Free" }, 1);
    setupCombo(syncBox, syncLabel, "SYNC");
    syncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "syncMode", syncBox);

    setupKnob(tempoKnob, tempoLabel, tempoValLabel, "TEMPO", mds::Palette::amber);
    tempoAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "tempo", tempoKnob);

    rateBox.addItemList({ "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/8D" }, 1);
    setupCombo(rateBox, rateLabel, "RATE");
    rateAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rate", rateBox);

    setupKnob(swingKnob, swingLabel, swingValLabel, "SWING", mds::Palette::amber);
    swingAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "swing", swingKnob);

    // 2. SEQUENCE
    directionBox.addItemList({ "FWD", "REV", "PEND", "RAND", "DRUNK" }, 1);
    setupCombo(directionBox, directionLabel, "DIR");
    dirAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "direction", directionBox);

    setupKnob(startStepKnob, startStepLabel, startStepValLabel, "START", mds::Palette::cyanLed);
    startAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "startStep", startStepKnob);

    setupKnob(endStepKnob, endStepLabel, endStepValLabel, "END", mds::Palette::cyanLed);
    endAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "endStep", endStepKnob);

    setupKnob(gateLenKnob, gateLenLabel, gateLenValLabel, "GATE LEN", mds::Palette::amber);
    gateLenAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "gateLength", gateLenKnob);

    // 3. QUANTIZER
    rootBox.addItemList(mds::getRootNoteNames(), 1);
    setupCombo(rootBox, rootLabel, "ROOT");
    rootAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rootNote", rootBox);

    setupKnob(octaveKnob, octaveLabel, octaveValLabel, "OCTAVE", mds::Palette::amber);
    octaveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "octave", octaveKnob);

    scaleBox.addItemList(mds::getScaleNames(), 1);
    setupCombo(scaleBox, scaleLabel, "SCALE");
    scaleAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "scale", scaleBox);

    rangeBox.addItemList({ "1 Oct", "2 Oct", "3 Oct" }, 1);
    setupCombo(rangeBox, rangeLabel, "RANGE");
    rangeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "pitchRange", rangeBox);

    // 4. MOD & MIDI
    rowBTargetBox.addItemList({ "Velocity", "CC 74 Cutoff", "CC 1 Mod", "CC 71 Reso", "CC 11 Expr", "Vel + CC 74" }, 1);
    setupCombo(rowBTargetBox, rowBTargetLabel, "ROW B");
    rowBAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "rowBTarget", rowBTargetBox);

    setupKnob(midiChKnob, midiChLabel, midiChValLabel, "MIDI CH", mds::Palette::cyanLed);
    midiChAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "midiChannel", midiChKnob);

    auto parseStrictDouble = [](const juce::String& text, const juce::String& suffixToStrip, double& out) -> bool
    {
        juce::String t = text.trim();
        if (suffixToStrip.isNotEmpty() && t.endsWithIgnoreCase(suffixToStrip))
            t = t.dropLastCharacters(suffixToStrip.length()).trim();
        if (t.isEmpty())
            return false;
        const std::string s = t.toStdString();
        char* endPtr = nullptr;
        const double v = std::strtod(s.c_str(), &endPtr);
        if (endPtr == s.c_str() || *endPtr != '\0')
            return false;
        out = v;
        return true;
    };

    auto commitParam = [&apvts](const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter(id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(value));
            param->endChangeGesture();
        }
    };

    tempoValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, "bpm", v))
            commitParam("tempo", static_cast<float>(std::clamp(v, 30.0, 300.0)));
        tempoValLabel.setText(juce::String(tempoKnob.getValue(), 1), juce::dontSendNotification);
    };

    swingValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, "%", v))
        {
            if (v > 1.0)
                v /= 100.0;
            commitParam("swing", static_cast<float>(std::clamp(v, 0.50, 0.75)));
        }
        swingValLabel.setText(juce::String(static_cast<int>(std::round(swingKnob.getValue() * 100.0))) + "%",
                              juce::dontSendNotification);
    };

    startStepValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, {}, v))
            commitParam("startStep", static_cast<float>(std::clamp(static_cast<int>(std::round(v)), 1, 16)));
        startStepValLabel.setText(juce::String(static_cast<int>(std::round(startStepKnob.getValue()))),
                                  juce::dontSendNotification);
    };

    endStepValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, {}, v))
            commitParam("endStep", static_cast<float>(std::clamp(static_cast<int>(std::round(v)), 1, 16)));
        endStepValLabel.setText(juce::String(static_cast<int>(std::round(endStepKnob.getValue()))),
                                juce::dontSendNotification);
    };

    gateLenValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, "%", v))
        {
            if (v > 1.0)
                v /= 100.0;
            commitParam("gateLength", static_cast<float>(std::clamp(v, 0.05, 0.98)));
        }
        gateLenValLabel.setText(juce::String(static_cast<int>(std::round(gateLenKnob.getValue() * 100.0))) + "%",
                                juce::dontSendNotification);
    };

    octaveValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, {}, v))
            commitParam("octave", static_cast<float>(std::clamp(static_cast<int>(std::round(v)), -2, 2)));
        const int oct = static_cast<int>(std::round(octaveKnob.getValue()));
        octaveValLabel.setText((oct > 0 ? "+" : "") + juce::String(oct), juce::dontSendNotification);
    };

    midiChValLabel.onCommitText = [this, parseStrictDouble, commitParam](const juce::String& text)
    {
        double v = 0.0;
        if (parseStrictDouble(text, {}, v))
            commitParam("midiChannel", static_cast<float>(std::clamp(static_cast<int>(std::round(v)), 1, 16)));
        midiChValLabel.setText(juce::String(static_cast<int>(std::round(midiChKnob.getValue()))),
                               juce::dontSendNotification);
    };

    midiInBox.addItemList({ "Transpose", "Gate+Trans", "Thru", "Ignore" }, 1);
    setupCombo(midiInBox, midiInLabel, "MIDI IN");
    midiInAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "midiInMode", midiInBox);

    glideCCButton.setColour(juce::ToggleButton::tickColourId, mds::Palette::cyanLed);
    addAndMakeVisible(glideCCButton);
    glideCCAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "glideCC", glideCCButton);

    // Pattern Bank Strip
    for (int i = 0; i < MyDreamSequencerProcessor::kNumPatterns; ++i)
    {
        auto& btn = patternButtons[static_cast<size_t>(i)];
        btn.setButtonText("P" + juce::String(i + 1));
        btn.onClick = [this, i]
        {
            processor.selectPattern(i);
            updatePatternBankButtons();
        };
        addAndMakeVisible(btn);
    }

    savePatBtn.onClick = [this]
    {
        processor.saveCurrentPattern();
        updatePatternBankButtons();
    };
    copyPatBtn.onClick = [this]
    {
        processor.copyCurrentPattern();
        updatePatternBankButtons();
    };
    pastePatBtn.onClick = [this]
    {
        processor.pasteToCurrentPattern();
        updatePatternBankButtons();
    };
    clearPatBtn.onClick = [this]
    {
        processor.clearCurrentPattern();
        updatePatternBankButtons();
    };

    addAndMakeVisible(savePatBtn);
    addAndMakeVisible(copyPatBtn);
    addAndMakeVisible(pastePatBtn);
    addAndMakeVisible(clearPatBtn);

    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centredRight);
    presetLabel.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    presetLabel.setColour(juce::Label::textColourId, mds::Palette::silkscreenDim);
    addAndMakeVisible(presetLabel);

    // 16 Step Columns
    for (int i = 0; i < 16; ++i)
    {
        stepColumns[static_cast<size_t>(i)] = std::make_unique<mds::StepColumnComponent>(i, apvts);
        addAndMakeVisible(*stepColumns[static_cast<size_t>(i)]);
    }

    // Bottom Bar
    const auto& presets = mds::getFactoryPresets();
    for (size_t i = 0; i < presets.size(); ++i)
        presetBox.addItem(presets[i].name, static_cast<int>(i) + 1);
    presetBox.setSelectedId(1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            processor.applyPreset(idx);
    };
    addAndMakeVisible(presetBox);

    rndPitchBtn.onClick = [this] { processor.randomizePitch(); };
    rndGateBtn.onClick = [this] { processor.randomizeGates(); };
    mutateBtn.onClick = [this] { processor.mutatePattern(); };
    shiftLeftBtn.onClick = [this] { processor.shiftPattern(-1); };
    shiftRightBtn.onClick = [this] { processor.shiftPattern(1); };
    panicBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF5A1E1E));
    panicBtn.onClick = [this] { processor.triggerPanic(); };

    addAndMakeVisible(rndPitchBtn);
    addAndMakeVisible(rndGateBtn);
    addAndMakeVisible(mutateBtn);
    addAndMakeVisible(shiftLeftBtn);
    addAndMakeVisible(shiftRightBtn);
    addAndMakeVisible(panicBtn);

    setSize(1140, 696);
    updatePatternBankButtons();
    startTimerHz(30);
    timerCallback();
}

MyDreamSequencerEditor::~MyDreamSequencerEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void MyDreamSequencerEditor::setupKnob(mds::DoubleClickEditableSlider& s,
                                       juce::Label& l,
                                       mds::EditableReadoutLabel& valLabel,
                                       const juce::String& text,
                                       juce::Colour accent)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    s.onDoubleClickEdit = [&valLabel] { valLabel.showEditor(); };
    addAndMakeVisible(s);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    l.setColour(juce::Label::textColourId, mds::Palette::silkscreenDim);
    addAndMakeVisible(l);

    mds::ModularLookAndFeel::styleEditableReadout(valLabel, accent, 10.5f);
    addAndMakeVisible(valLabel);
}

void MyDreamSequencerEditor::setupCombo(juce::ComboBox& c, juce::Label& l, const juce::String& text)
{
    addAndMakeVisible(c);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centredLeft);
    l.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    l.setColour(juce::Label::textColourId, mds::Palette::silkscreenDim);
    addAndMakeVisible(l);
}

void MyDreamSequencerEditor::timerCallback()
{
    const auto& t = processor.getTelemetry();
    uiCurrentStep = t.currentStep.load(std::memory_order_relaxed);
    uiGateHigh = t.gateHigh.load(std::memory_order_relaxed);
    uiClockPulse = t.clockPulse.load(std::memory_order_relaxed);
    uiLastNote = t.lastNote.load(std::memory_order_relaxed);
    uiLastVel = t.lastVelocity.load(std::memory_order_relaxed);
    uiLastCC = t.lastCC.load(std::memory_order_relaxed);
    uiEffectiveBpm = t.effectiveBpm.load(std::memory_order_relaxed);
    uiTranspose = t.transposeOffset.load(std::memory_order_relaxed);

    auto& apvts = processor.getAPVTS();
    const int root = static_cast<int>(apvts.getRawParameterValue("rootNote")->load());
    const int oct = static_cast<int>(apvts.getRawParameterValue("octave")->load());
    const auto scale = static_cast<mds::ScaleType>(static_cast<int>(apvts.getRawParameterValue("scale")->load()));
    const int range = static_cast<int>(apvts.getRawParameterValue("pitchRange")->load()) + 1;

    for (int i = 0; i < 16; ++i)
    {
        stepColumns[static_cast<size_t>(i)]->setActive(i == uiCurrentStep);
        stepColumns[static_cast<size_t>(i)]->updateReadouts(root, oct, scale, range);
    }

    if (!tempoValLabel.isBeingEdited())
        tempoValLabel.setText(juce::String(tempoKnob.getValue(), 1), juce::dontSendNotification);
    if (!swingValLabel.isBeingEdited())
        swingValLabel.setText(juce::String(static_cast<int>(std::round(swingKnob.getValue() * 100.0))) + "%",
                              juce::dontSendNotification);
    if (!startStepValLabel.isBeingEdited())
        startStepValLabel.setText(juce::String(static_cast<int>(std::round(startStepKnob.getValue()))),
                                  juce::dontSendNotification);
    if (!endStepValLabel.isBeingEdited())
        endStepValLabel.setText(juce::String(static_cast<int>(std::round(endStepKnob.getValue()))),
                                juce::dontSendNotification);
    if (!gateLenValLabel.isBeingEdited())
        gateLenValLabel.setText(juce::String(static_cast<int>(std::round(gateLenKnob.getValue() * 100.0))) + "%",
                                juce::dontSendNotification);
    if (!octaveValLabel.isBeingEdited())
    {
        const int o = static_cast<int>(std::round(octaveKnob.getValue()));
        octaveValLabel.setText((o > 0 ? "+" : "") + juce::String(o), juce::dontSendNotification);
    }
    if (!midiChValLabel.isBeingEdited())
        midiChValLabel.setText(juce::String(static_cast<int>(std::round(midiChKnob.getValue()))),
                               juce::dontSendNotification);

    updatePatternBankButtons();
    repaint(0, getHeight() - 88, getWidth(), 88);
}

void MyDreamSequencerEditor::updatePatternBankButtons()
{
    const int active = processor.getCurrentPatternIndex();
    for (int i = 0; i < MyDreamSequencerProcessor::kNumPatterns; ++i)
    {
        auto& btn = patternButtons[static_cast<size_t>(i)];
        const bool isActive = (i == active);
        const bool isPopulated = processor.isPatternPopulated(i);

        if (isActive)
        {
            btn.setColour(juce::TextButton::buttonColourId, mds::Palette::amber.withAlpha(0.85f));
            btn.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF121519));
        }
        else if (isPopulated)
        {
            btn.setColour(juce::TextButton::buttonColourId, mds::Palette::amber.withAlpha(0.22f));
            btn.setColour(juce::TextButton::textColourOffId, mds::Palette::silkscreen);
        }
        else
        {
            btn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF22262D));
            btn.setColour(juce::TextButton::textColourOffId, mds::Palette::silkscreenDim);
        }
    }
    pastePatBtn.setEnabled(processor.hasClipboard());
}

void MyDreamSequencerEditor::paint(juce::Graphics& g)
{
    g.fillAll(mds::Palette::faceplate);

    // Top & bottom Eurorack silver rails
    g.setColour(mds::Palette::railMetal.withAlpha(0.22f));
    g.fillRect(0, 0, getWidth(), 18);
    g.fillRect(0, getHeight() - 14, getWidth(), 14);

    // 4 corner rack screws
    mds::ModularLookAndFeel::drawRackScrew(g, { 16.0f, 9.0f }, 5.5f);
    mds::ModularLookAndFeel::drawRackScrew(g, { static_cast<float>(getWidth()) - 16.0f, 9.0f }, 5.5f);
    mds::ModularLookAndFeel::drawRackScrew(g, { 16.0f, static_cast<float>(getHeight()) - 7.0f }, 5.0f);
    mds::ModularLookAndFeel::drawRackScrew(g, { static_cast<float>(getWidth()) - 16.0f, static_cast<float>(getHeight()) - 7.0f }, 5.0f);

    // Module title silkscreen
    g.setColour(mds::Palette::silkscreen);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    g.drawText("MDS-16  //  MY DREAM SEQUENCER  //  16-STEP ANALOG MIDI SEQUENCER",
               40, 2, getWidth() - 80, 16, juce::Justification::centred);

    // 4 Master Sub-Module Frames
    auto drawModuleFrame = [&g](juce::Rectangle<int> r, const juce::String& title)
    {
        g.setColour(mds::Palette::panelBg);
        g.fillRoundedRectangle(r.toFloat(), 5.0f);
        g.setColour(mds::Palette::panelBorder);
        g.drawRoundedRectangle(r.toFloat(), 5.0f, 1.0f);

        g.setColour(mds::Palette::amber);
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(title, r.getX() + 10, r.getY() + 4, r.getWidth() - 20, 16, juce::Justification::centredLeft);
    };

    const int topY = 24;
    const int topH = 136;
    drawModuleFrame({ 16,  topY, 316, topH }, "CLOCK");
    drawModuleFrame({ 340, topY, 266, topH }, "SEQUENCE");
    drawModuleFrame({ 614, topY, 252, topH }, "QUANTIZER");
    drawModuleFrame({ 874, topY, 250, topH }, "MOD & MIDI");

    // Pattern Bank Strip (y = 166..202)
    g.setColour(mds::Palette::panelBg);
    g.fillRoundedRectangle(16.0f, 166.0f, static_cast<float>(getWidth() - 32), 36.0f, 4.0f);
    g.setColour(mds::Palette::panelBorder);
    g.drawRoundedRectangle(16.0f, 166.0f, static_cast<float>(getWidth() - 32), 36.0f, 4.0f, 1.0f);
    g.setColour(mds::Palette::amber);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("PATTERN BANK", 26, 166, 96, 36, juce::Justification::centredLeft);

    // Left Row Legend Strip
    const int bayY = 208;
    const int bayH = 392;
    g.setColour(mds::Palette::panelBg.withAlpha(0.7f));
    g.fillRoundedRectangle(16.0f, static_cast<float>(bayY), 68.0f, static_cast<float>(bayH), 4.0f);
    g.setColour(mds::Palette::panelBorder);
    g.drawRoundedRectangle(16.0f, static_cast<float>(bayY), 68.0f, static_cast<float>(bayH), 4.0f, 1.0f);

    auto drawRowLabel = [&g](int y, int h, const juce::String& text, juce::Colour col)
    {
        g.setColour(col);
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(text, 18, y, 64, h, juce::Justification::centred);
    };

    drawRowLabel(bayY + 4,   34, "STEP",   mds::Palette::silkscreen);
    drawRowLabel(bayY + 40,  84, "PITCH\nCV", mds::Palette::amber);
    drawRowLabel(bayY + 132, 78, "VEL /\nCC", mds::Palette::cyanLed);
    drawRowLabel(bayY + 222, 34, "GATE",   mds::Palette::amber);
    drawRowLabel(bayY + 264, 34, "SLIDE",  mds::Palette::cyanLed);
    drawRowLabel(bayY + 306, 34, "ACC",    mds::Palette::redLed);
    drawRowLabel(bayY + 348, 34, "SKIP",   mds::Palette::silkscreenDim);

    // Bottom Patch Bay & OLED
    const int botY = 608;
    const int botH = 68;

    // 5 Patch Jacks
    const char* jackNames[5] = { "CLK", "GATE", "CV A", "CV B", "MIDI" };
    const juce::Colour jackCols[5] = {
        mds::Palette::amber, mds::Palette::greenLed, mds::Palette::amber,
        mds::Palette::cyanLed, mds::Palette::redLed
    };
    const bool jackStates[5] = { uiClockPulse, uiGateHigh, uiGateHigh, uiGateHigh, uiClockPulse || uiGateHigh };

    for (int i = 0; i < 5; ++i)
    {
        mds::ModularLookAndFeel::drawPatchJack(
            g,
            juce::Rectangle<float>(18.0f + static_cast<float>(i) * 54.0f, static_cast<float>(botY + 4), 50.0f, 58.0f),
            jackNames[i], jackCols[i], jackStates[i]);
    }

    // OLED Telemetry Display
    const juce::Rectangle<float> oledRect(298.0f, static_cast<float>(botY + 6), 310.0f, 54.0f);
    g.setColour(mds::Palette::oledBg);
    g.fillRoundedRectangle(oledRect, 4.0f);
    g.setColour(mds::Palette::panelBorder);
    g.drawRoundedRectangle(oledRect, 4.0f, 1.2f);

    g.setColour(mds::Palette::oledText);
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    const juce::String line1 = "NOTE: " + mds::midiNoteToName(uiLastNote)
                             + "   VEL: " + juce::String(uiLastVel)
                             + "   CC: " + juce::String(uiLastCC);
    const juce::String line2 = "PAT: P" + juce::String(processor.getCurrentPatternIndex() + 1)
                             + "  STEP: " + juce::String(uiCurrentStep + 1).paddedLeft('0', 2) + "/16"
                             + "  BPM: " + juce::String(uiEffectiveBpm, 1)
                             + "  TR: " + (uiTranspose >= 0 ? "+" : "") + juce::String(uiTranspose);

    g.drawText(line1, oledRect.reduced(10, 6).removeFromTop(20).toNearestInt(), juce::Justification::centredLeft);
    g.setColour(mds::Palette::oledText.withAlpha(0.82f));
    g.drawText(line2, oledRect.reduced(10, 6).removeFromBottom(20).toNearestInt(), juce::Justification::centredLeft);
}

void MyDreamSequencerEditor::resized()
{
    // 1. CLOCK (16, 24, 316, 136)
    runButton.setBounds(24, 48, 62, 30);
    resetButton.setBounds(24, 84, 62, 24);
    syncLabel.setBounds(24, 112, 62, 12);
    syncBox.setBounds(24, 126, 62, 22);

    tempoLabel.setBounds(94, 46, 68, 13);
    tempoKnob.setBounds(98, 60, 60, 60);
    tempoValLabel.setBounds(94, 126, 68, 22);

    rateLabel.setBounds(170, 46, 72, 13);
    rateBox.setBounds(170, 62, 72, 24);

    swingLabel.setBounds(250, 46, 68, 13);
    swingKnob.setBounds(254, 60, 60, 60);
    swingValLabel.setBounds(250, 126, 68, 22);

    // 2. SEQUENCE (340, 24, 266, 136)
    directionLabel.setBounds(348, 46, 68, 13);
    directionBox.setBounds(348, 62, 68, 24);

    startStepLabel.setBounds(422, 46, 54, 13);
    startStepKnob.setBounds(423, 61, 52, 52);
    startStepValLabel.setBounds(422, 126, 54, 22);

    endStepLabel.setBounds(482, 46, 54, 13);
    endStepKnob.setBounds(483, 61, 52, 52);
    endStepValLabel.setBounds(482, 126, 54, 22);

    gateLenLabel.setBounds(542, 46, 56, 13);
    gateLenKnob.setBounds(544, 61, 52, 52);
    gateLenValLabel.setBounds(542, 126, 56, 22);

    // 3. QUANTIZER (614, 24, 252, 136)
    rootLabel.setBounds(622, 46, 58, 13);
    rootBox.setBounds(622, 62, 58, 24);

    octaveLabel.setBounds(686, 46, 54, 13);
    octaveKnob.setBounds(687, 61, 52, 52);
    octaveValLabel.setBounds(686, 126, 54, 22);

    scaleLabel.setBounds(746, 46, 112, 13);
    scaleBox.setBounds(746, 62, 112, 24);

    rangeLabel.setBounds(746, 104, 112, 13);
    rangeBox.setBounds(746, 120, 112, 24);

    // 4. MOD & MIDI (874, 24, 250, 136)
    rowBTargetLabel.setBounds(882, 46, 104, 13);
    rowBTargetBox.setBounds(882, 62, 104, 24);

    midiInLabel.setBounds(882, 104, 104, 13);
    midiInBox.setBounds(882, 120, 104, 24);

    midiChLabel.setBounds(992, 46, 54, 13);
    midiChKnob.setBounds(993, 61, 52, 52);
    midiChValLabel.setBounds(992, 126, 54, 22);

    glideCCButton.setBounds(1052, 62, 64, 30);

    // Pattern Bank Strip (y = 166..202)
    int px = 128;
    for (int i = 0; i < MyDreamSequencerProcessor::kNumPatterns; ++i)
    {
        patternButtons[static_cast<size_t>(i)].setBounds(px, 171, 42, 26);
        px += 46;
    }
    px += 10;
    savePatBtn.setBounds(px, 171, 52, 26);
    copyPatBtn.setBounds(px + 56, 171, 52, 26);
    pastePatBtn.setBounds(px + 112, 171, 54, 26);
    clearPatBtn.setBounds(px + 170, 171, 46, 26);

    presetLabel.setBounds(870, 171, 58, 26);
    presetBox.setBounds(934, 171, 182, 26);

    // 16 Step Columns (x = 90..1124, width = 1034, ~64px each)
    const int startX = 90;
    const int colW = 64;
    const int bayY = 208;
    const int bayH = 392;
    for (int i = 0; i < 16; ++i)
    {
        const int groupGap = (i / 4) * 3;
        stepColumns[static_cast<size_t>(i)]->setBounds(startX + i * colW + groupGap, bayY, colW - 2, bayH);
    }

    // Bottom Utility Bar (y = 608)
    const int botY = 620;
    rndPitchBtn.setBounds(624, botY, 72, 28);
    rndGateBtn.setBounds(702, botY, 72, 28);
    mutateBtn.setBounds(780, botY, 64, 28);
    shiftLeftBtn.setBounds(850, botY, 54, 28);
    shiftRightBtn.setBounds(910, botY, 54, 28);
    panicBtn.setBounds(974, botY, 146, 28);
}
