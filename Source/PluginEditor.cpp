#include "PluginEditor.h"

MyDreamSequencerEditor::MyDreamSequencerEditor(MyDreamSequencerProcessor& p)
    : AudioProcessorEditor(&p), processor(p), pinMatrix(p.getAPVTS())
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

    // Center Ghielmetti Pin-Matrix
    addAndMakeVisible(pinMatrix);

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

    setSize(1180, 760);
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
    const int startStep = static_cast<int>(apvts.getRawParameterValue("startStep")->load());
    const int endStep = static_cast<int>(apvts.getRawParameterValue("endStep")->load());

    pinMatrix.setDisplayState(uiCurrentStep, root, oct, scale, range, startStep, endStep);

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

    // Walnut wood side cheeks
    mds::ModularLookAndFeel::drawWoodCheek(g, { 0.0f, 0.0f, 16.0f, static_cast<float>(getHeight()) }, true);
    mds::ModularLookAndFeel::drawWoodCheek(g, { static_cast<float>(getWidth()) - 16.0f, 0.0f, 16.0f, static_cast<float>(getHeight()) }, false);

    // Top metallic nameplate
    g.setColour(mds::Palette::railMetal.withAlpha(0.18f));
    g.fillRect(16, 0, getWidth() - 32, 24);
    g.setColour(mds::Palette::panelBorder);
    g.drawLine(16.0f, 24.0f, static_cast<float>(getWidth() - 16), 24.0f, 1.0f);

    g.setColour(mds::Palette::amber);
    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.drawText("GEISS  //  MATRISEQUENCER 250", 26, 2, 320, 20, juce::Justification::centredLeft);

    g.setColour(mds::Palette::silkscreen);
    g.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    g.drawText("16-STEP ANALOG PIN-MATRIX MIDI SEQUENCER",
               340, 2, getWidth() - 680, 20, juce::Justification::centred);

    g.setColour(mds::Palette::silkscreenDim);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("EQUINOXE EDITION", getWidth() - 226, 2, 200, 20, juce::Justification::centredRight);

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

    const int topY = 28;
    const int topH = 134;
    drawModuleFrame({ 24,  topY, 320, topH }, "CLOCK");
    drawModuleFrame({ 352, topY, 270, topH }, "SEQUENCE");
    drawModuleFrame({ 630, topY, 258, topH }, "QUANTIZER");
    drawModuleFrame({ 896, topY, 260, topH }, "MOD & MIDI");

    // Pattern Bank Strip (y = 168..202)
    g.setColour(mds::Palette::panelBg);
    g.fillRoundedRectangle(24.0f, 168.0f, static_cast<float>(getWidth() - 48), 34.0f, 4.0f);
    g.setColour(mds::Palette::panelBorder);
    g.drawRoundedRectangle(24.0f, 168.0f, static_cast<float>(getWidth() - 48), 34.0f, 4.0f, 1.0f);
    g.setColour(mds::Palette::amber);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("PATTERN BANK", 34, 168, 96, 34, juce::Justification::centredLeft);

    // Pin color legend dots
    const struct { const char* name; juce::Colour col; int x; } pinLegend[4] = {
        { "NOTE", mds::Palette::pinIvory, 738 },
        { "ACC",  mds::Palette::pinRed,   788 },
        { "SLD",  mds::Palette::pinCyan,  832 },
        { "A+S",  mds::Palette::pinGold,  876 }
    };
    for (const auto& item : pinLegend)
    {
        mds::ModularLookAndFeel::drawGhielmettiPin(g, { static_cast<float>(item.x), 185.0f }, 4.5f, item.col, false);
        g.setColour(mds::Palette::silkscreenDim);
        g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
        g.drawText(item.name, item.x + 7, 177, 34, 16, juce::Justification::centredLeft);
    }

    // Left Row Legend Strip for compact sub-strips (y = 556..674)
    const int stripY = 556;
    const int stripH = 118;
    g.setColour(mds::Palette::panelBg.withAlpha(0.75f));
    g.fillRoundedRectangle(24.0f, static_cast<float>(stripY), 64.0f, static_cast<float>(stripH), 4.0f);
    g.setColour(mds::Palette::panelBorder);
    g.drawRoundedRectangle(24.0f, static_cast<float>(stripY), 64.0f, static_cast<float>(stripH), 4.0f, 1.0f);

    auto drawRowLabel = [&g](int y, int h, const juce::String& text, juce::Colour col)
    {
        g.setColour(col);
        g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
        g.drawText(text, 26, y, 60, h, juce::Justification::centred);
    };

    drawRowLabel(stripY + 4,  20, "NOTE",    mds::Palette::amber);
    drawRowLabel(stripY + 28, 40, "VEL /\nCC", mds::Palette::cyanLed);
    drawRowLabel(stripY + 73, 19, "GT / SL", mds::Palette::silkscreen);
    drawRowLabel(stripY + 95, 19, "AC / SK", mds::Palette::silkscreenDim);

    // Bottom Patch Bay & OLED
    const int botY = 680;
    const int botH = 64;
    juce::ignoreUnused(botH);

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
            juce::Rectangle<float>(26.0f + static_cast<float>(i) * 54.0f, static_cast<float>(botY + 3), 50.0f, 58.0f),
            jackNames[i], jackCols[i], jackStates[i]);
    }

    // OLED Telemetry Display
    const juce::Rectangle<float> oledRect(306.0f, static_cast<float>(botY + 5), 318.0f, 54.0f);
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
    // 1. CLOCK (24, 28, 320, 134)
    runButton.setBounds(32, 50, 62, 30);
    resetButton.setBounds(32, 86, 62, 24);
    syncLabel.setBounds(32, 114, 62, 12);
    syncBox.setBounds(32, 128, 62, 22);

    tempoLabel.setBounds(102, 48, 68, 13);
    tempoKnob.setBounds(106, 62, 60, 60);
    tempoValLabel.setBounds(102, 128, 68, 22);

    rateLabel.setBounds(178, 48, 72, 13);
    rateBox.setBounds(178, 64, 72, 24);

    swingLabel.setBounds(258, 48, 68, 13);
    swingKnob.setBounds(262, 62, 60, 60);
    swingValLabel.setBounds(258, 128, 68, 22);

    // 2. SEQUENCE (352, 28, 270, 134)
    directionLabel.setBounds(360, 48, 68, 13);
    directionBox.setBounds(360, 64, 68, 24);

    startStepLabel.setBounds(434, 48, 54, 13);
    startStepKnob.setBounds(435, 63, 52, 52);
    startStepValLabel.setBounds(434, 128, 54, 22);

    endStepLabel.setBounds(494, 48, 54, 13);
    endStepKnob.setBounds(495, 63, 52, 52);
    endStepValLabel.setBounds(494, 128, 54, 22);

    gateLenLabel.setBounds(554, 48, 58, 13);
    gateLenKnob.setBounds(557, 63, 52, 52);
    gateLenValLabel.setBounds(554, 128, 58, 22);

    // 3. QUANTIZER (630, 28, 258, 134)
    rootLabel.setBounds(638, 48, 58, 13);
    rootBox.setBounds(638, 64, 58, 24);

    octaveLabel.setBounds(702, 48, 54, 13);
    octaveKnob.setBounds(703, 63, 52, 52);
    octaveValLabel.setBounds(702, 128, 54, 22);

    scaleLabel.setBounds(762, 48, 116, 13);
    scaleBox.setBounds(762, 64, 116, 24);

    rangeLabel.setBounds(762, 106, 116, 13);
    rangeBox.setBounds(762, 122, 116, 24);

    // 4. MOD & MIDI (896, 28, 260, 134)
    rowBTargetLabel.setBounds(904, 48, 108, 13);
    rowBTargetBox.setBounds(904, 64, 108, 24);

    midiInLabel.setBounds(904, 106, 108, 13);
    midiInBox.setBounds(904, 122, 108, 24);

    midiChLabel.setBounds(1018, 48, 54, 13);
    midiChKnob.setBounds(1019, 63, 52, 52);
    midiChValLabel.setBounds(1018, 128, 54, 22);

    glideCCButton.setBounds(1078, 64, 68, 30);

    // Pattern Bank Strip (y = 168..202)
    int px = 134;
    for (int i = 0; i < MyDreamSequencerProcessor::kNumPatterns; ++i)
    {
        patternButtons[static_cast<size_t>(i)].setBounds(px, 172, 40, 26);
        px += 44;
    }
    px += 8;
    savePatBtn.setBounds(px, 172, 48, 26);
    copyPatBtn.setBounds(px + 52, 172, 48, 26);
    pastePatBtn.setBounds(px + 104, 172, 50, 26);
    clearPatBtn.setBounds(px + 158, 172, 44, 26);

    presetLabel.setBounds(918, 172, 52, 26);
    presetBox.setBounds(974, 172, 174, 26);

    // Center Ghielmetti Pin-Matrix (x = 24..1156, y = 208..552)
    pinMatrix.setBounds(24, 208, 1132, 344);

    // 16 Compact Step Sub-Strips aligned pixel-for-pixel with PinMatrixComponent columns
    const float gridX = 24.0f + static_cast<float>(mds::PinMatrixComponent::kRulerWidth);
    const float gridW = 1132.0f - static_cast<float>(mds::PinMatrixComponent::kRulerWidth);
    const float colW = gridW / 16.0f;
    const int stripY = 556;
    const int stripH = 118;

    for (int i = 0; i < 16; ++i)
    {
        const int x0 = static_cast<int>(std::round(gridX + static_cast<float>(i) * colW));
        const int x1 = static_cast<int>(std::round(gridX + static_cast<float>(i + 1) * colW));
        stepColumns[static_cast<size_t>(i)]->setBounds(x0, stripY, x1 - x0, stripH);
    }

    // Bottom Utility Bar (y = 680)
    const int botY = 692;
    rndPitchBtn.setBounds(636, botY, 74, 28);
    rndGateBtn.setBounds(716, botY, 74, 28);
    mutateBtn.setBounds(796, botY, 66, 28);
    shiftLeftBtn.setBounds(868, botY, 56, 28);
    shiftRightBtn.setBounds(930, botY, 56, 28);
    panicBtn.setBounds(996, botY, 152, 28);
}
