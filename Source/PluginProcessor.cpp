#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

juce::String MyDreamSequencerProcessor::stepParamId(int stepIndex, const char* suffix)
{
    return "step_" + juce::String(stepIndex + 1).paddedLeft('0', 2) + "_" + suffix;
}

juce::AudioProcessorValueTreeState::ParameterLayout MyDreamSequencerProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("run", 1), "Run", true));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("syncMode", 1), "Sync Mode", juce::StringArray { "Host", "Free" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("tempo", 1), "Tempo",
        juce::NormalisableRange<float>(30.0f, 300.0f, 0.1f), 120.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("rate", 1), "Clock Rate",
        juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/8D" }, 3));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("swing", 1), "Swing",
        juce::NormalisableRange<float>(0.50f, 0.75f, 0.01f), 0.50f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("direction", 1), "Direction",
        juce::StringArray { "FWD", "REV", "PEND", "RAND", "DRUNK" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("startStep", 1), "Start Step", 1, 16, 1));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("endStep", 1), "End Step", 1, 16, 16));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gateLength", 1), "Gate Length",
        juce::NormalisableRange<float>(0.05f, 0.98f, 0.01f), 0.55f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("rootNote", 1), "Root Note", mds::getRootNoteNames(), 0));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("octave", 1), "Octave", -2, 2, -1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("scale", 1), "Scale", mds::getScaleNames(),
        static_cast<int>(mds::ScaleType::NaturalMinor)));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("pitchRange", 1), "Pitch Range",
        juce::StringArray { "1 Oct", "2 Oct", "3 Oct" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("rowBTarget", 1), "Row B Target",
        juce::StringArray { "Velocity", "CC 74 Cutoff", "CC 1 Mod", "CC 71 Reso", "CC 11 Expr", "Vel + CC 74" }, 5));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("midiChannel", 1), "MIDI Channel", 1, 16, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("midiInMode", 1), "MIDI In Mode",
        juce::StringArray { "Transpose", "Gate+Trans", "Thru", "Ignore" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("glideCC", 1), "Glide CC 65", false));

    params.push_back(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID("activePattern", 1), "Active Pattern", 1, kNumPatterns, 1));

    for (int i = 0; i < 16; ++i)
    {
        const juce::String label = "Step " + juce::String(i + 1);
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(stepParamId(i, "pitch"), 1), label + " Pitch",
            juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(stepParamId(i, "mod"), 1), label + " Mod",
            juce::NormalisableRange<float>(0.0f, 127.0f, 1.0f), 96.0f));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(stepParamId(i, "gate"), 1), label + " Gate", true));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(stepParamId(i, "slide"), 1), label + " Slide", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(stepParamId(i, "accent"), 1), label + " Accent", false));

        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(stepParamId(i, "skip"), 1), label + " Skip", false));
    }

    return { params.begin(), params.end() };
}

MyDreamSequencerProcessor::MyDreamSequencerProcessor()
    : AudioProcessor(BusesProperties()),
      apvts(*this, nullptr, "MDS16_STATE", createParameterLayout())
{
    cacheParameterPointers();

    const auto& presets = mds::getFactoryPresets();
    patternBank[0] = presetToSlot(presets[0], true); // Berlin School 16
    for (int i = 1; i < kNumPatterns; ++i)
        patternBank[static_cast<size_t>(i)] = presetToSlot(presets[7], false); // Init Pulse, unpopulated

    currentPatternIndex.store(0, std::memory_order_relaxed);
    loadPatternIntoAPVTS(patternBank[0]);

    apvts.addParameterListener("activePattern", this);
}

MyDreamSequencerProcessor::~MyDreamSequencerProcessor()
{
    apvts.removeParameterListener("activePattern", this);
    cancelPendingUpdate();
}

void MyDreamSequencerProcessor::cacheParameterPointers()
{
    pRun = apvts.getRawParameterValue("run");
    pSyncMode = apvts.getRawParameterValue("syncMode");
    pTempo = apvts.getRawParameterValue("tempo");
    pRate = apvts.getRawParameterValue("rate");
    pSwing = apvts.getRawParameterValue("swing");
    pDirection = apvts.getRawParameterValue("direction");
    pStartStep = apvts.getRawParameterValue("startStep");
    pEndStep = apvts.getRawParameterValue("endStep");
    pGateLength = apvts.getRawParameterValue("gateLength");
    pRootNote = apvts.getRawParameterValue("rootNote");
    pOctave = apvts.getRawParameterValue("octave");
    pScale = apvts.getRawParameterValue("scale");
    pPitchRange = apvts.getRawParameterValue("pitchRange");
    pRowBTarget = apvts.getRawParameterValue("rowBTarget");
    pMidiChannel = apvts.getRawParameterValue("midiChannel");
    pMidiInMode = apvts.getRawParameterValue("midiInMode");
    pGlideCC = apvts.getRawParameterValue("glideCC");

    for (int i = 0; i < 16; ++i)
    {
        pSteps[static_cast<size_t>(i)].pitch = apvts.getRawParameterValue(stepParamId(i, "pitch"));
        pSteps[static_cast<size_t>(i)].mod = apvts.getRawParameterValue(stepParamId(i, "mod"));
        pSteps[static_cast<size_t>(i)].gate = apvts.getRawParameterValue(stepParamId(i, "gate"));
        pSteps[static_cast<size_t>(i)].slide = apvts.getRawParameterValue(stepParamId(i, "slide"));
        pSteps[static_cast<size_t>(i)].accent = apvts.getRawParameterValue(stepParamId(i, "accent"));
        pSteps[static_cast<size_t>(i)].skip = apvts.getRawParameterValue(stepParamId(i, "skip"));
    }
}

bool MyDreamSequencerProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    juce::ignoreUnused(layouts);
    return true;
}

void MyDreamSequencerProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
}

void MyDreamSequencerProcessor::releaseResources()
{
}

mds::SequencerParams MyDreamSequencerProcessor::readParams() const
{
    mds::SequencerParams p;
    p.run = (pRun->load() >= 0.5f);
    p.syncMode = static_cast<mds::SyncMode>(static_cast<int>(pSyncMode->load()));
    p.tempo = static_cast<double>(pTempo->load());
    p.rate = static_cast<mds::ClockRate>(static_cast<int>(pRate->load()));
    p.swing = static_cast<double>(pSwing->load());
    p.direction = static_cast<mds::DirectionMode>(static_cast<int>(pDirection->load()));
    p.startStep = static_cast<int>(pStartStep->load());
    p.endStep = static_cast<int>(pEndStep->load());
    p.gateLength = static_cast<double>(pGateLength->load());

    p.rootNote = static_cast<int>(pRootNote->load());
    p.octave = static_cast<int>(pOctave->load());
    p.scale = static_cast<mds::ScaleType>(static_cast<int>(pScale->load()));
    p.pitchRange = static_cast<int>(pPitchRange->load()) + 1;

    p.rowBTarget = static_cast<mds::RowBTarget>(static_cast<int>(pRowBTarget->load()));
    p.midiChannel = static_cast<int>(pMidiChannel->load());
    p.midiInMode = static_cast<mds::MidiInMode>(static_cast<int>(pMidiInMode->load()));
    p.glideCC = (pGlideCC->load() >= 0.5f);

    for (size_t i = 0; i < 16; ++i)
    {
        p.steps[i].pitch = pSteps[i].pitch->load();
        p.steps[i].mod = pSteps[i].mod->load();
        p.steps[i].gate = (pSteps[i].gate->load() >= 0.5f);
        p.steps[i].slide = (pSteps[i].slide->load() >= 0.5f);
        p.steps[i].accent = (pSteps[i].accent->load() >= 0.5f);
        p.steps[i].skip = (pSteps[i].skip->load() >= 0.5f);
    }

    return p;
}

void MyDreamSequencerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    mds::HostTransportInfo transport;
    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            transport.isPlaying = pos->getIsPlaying();
            if (auto bpm = pos->getBpm())
                transport.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition())
            {
                transport.ppqPosition = *ppq;
                transport.hasPpqPosition = true;
            }
        }
    }

    const auto params = readParams();
    mds::SequencerTelemetry t;
    engine.process(buffer.getNumSamples(), transport, params, midiMessages, t);

    telemetry.currentStep.store(t.currentStep, std::memory_order_relaxed);
    telemetry.gateHigh.store(t.gateHigh, std::memory_order_relaxed);
    telemetry.clockPulse.store(t.clockPulse, std::memory_order_relaxed);
    telemetry.lastNote.store(t.lastNote, std::memory_order_relaxed);
    telemetry.lastVelocity.store(t.lastVelocity, std::memory_order_relaxed);
    telemetry.lastCC.store(t.lastCC, std::memory_order_relaxed);
    telemetry.effectiveBpm.store(t.effectiveBpm, std::memory_order_relaxed);
    telemetry.transposeOffset.store(t.transposeOffset, std::memory_order_relaxed);
    telemetry.hostPlaying.store(t.hostPlaying, std::memory_order_relaxed);
}

void MyDreamSequencerProcessor::applyPreset(int presetIndex)
{
    const auto& presets = mds::getFactoryPresets();
    const int idx = std::clamp(presetIndex, 0, static_cast<int>(presets.size()) - 1);
    const auto slot = presetToSlot(presets[static_cast<size_t>(idx)], true);
    const int cur = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);
    patternBank[static_cast<size_t>(cur)] = slot;
    loadPatternIntoAPVTS(slot);
}

MyDreamSequencerProcessor::PatternSlot MyDreamSequencerProcessor::presetToSlot(const mds::SequencerPreset& preset, bool populated)
{
    PatternSlot slot;
    slot.populated = populated;
    slot.rateIndex = preset.rateIndex;
    slot.swing = preset.swing;
    slot.direction = preset.direction;
    slot.startStep = preset.startStep;
    slot.endStep = preset.endStep;
    slot.gateLength = preset.gateLength;
    slot.rootNote = preset.rootNote;
    slot.octave = preset.octave;
    slot.scaleIndex = preset.scaleIndex;
    slot.pitchRange = preset.pitchRange;
    slot.rowBTarget = preset.rowBTarget;
    slot.steps = preset.steps;
    return slot;
}

MyDreamSequencerProcessor::PatternSlot MyDreamSequencerProcessor::captureLivePattern() const
{
    PatternSlot slot;
    slot.populated = true;
    slot.rateIndex = static_cast<int>(pRate->load());
    slot.swing = pSwing->load();
    slot.direction = static_cast<int>(pDirection->load());
    slot.startStep = static_cast<int>(pStartStep->load());
    slot.endStep = static_cast<int>(pEndStep->load());
    slot.gateLength = pGateLength->load();
    slot.rootNote = static_cast<int>(pRootNote->load());
    slot.octave = static_cast<int>(pOctave->load());
    slot.scaleIndex = static_cast<int>(pScale->load());
    slot.pitchRange = static_cast<int>(pPitchRange->load());
    slot.rowBTarget = static_cast<int>(pRowBTarget->load());

    for (size_t i = 0; i < 16; ++i)
    {
        slot.steps[i].pitch = pSteps[i].pitch->load();
        slot.steps[i].mod = pSteps[i].mod->load();
        slot.steps[i].gate = (pSteps[i].gate->load() >= 0.5f);
        slot.steps[i].slide = (pSteps[i].slide->load() >= 0.5f);
        slot.steps[i].accent = (pSteps[i].accent->load() >= 0.5f);
        slot.steps[i].skip = (pSteps[i].skip->load() >= 0.5f);
    }
    return slot;
}

void MyDreamSequencerProcessor::loadPatternIntoAPVTS(const PatternSlot& slot)
{
    const juce::ScopedValueSetter<bool> guard(isApplyingPattern, true);

    auto setNorm = [this](const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(value));
    };

    setNorm("rate", static_cast<float>(slot.rateIndex));
    setNorm("swing", slot.swing);
    setNorm("direction", static_cast<float>(slot.direction));
    setNorm("startStep", static_cast<float>(slot.startStep));
    setNorm("endStep", static_cast<float>(slot.endStep));
    setNorm("gateLength", slot.gateLength);
    setNorm("rootNote", static_cast<float>(slot.rootNote));
    setNorm("octave", static_cast<float>(slot.octave));
    setNorm("scale", static_cast<float>(slot.scaleIndex));
    setNorm("pitchRange", static_cast<float>(slot.pitchRange));
    setNorm("rowBTarget", static_cast<float>(slot.rowBTarget));

    for (int i = 0; i < 16; ++i)
    {
        const auto& s = slot.steps[static_cast<size_t>(i)];
        setNorm(stepParamId(i, "pitch"), s.pitch);
        setNorm(stepParamId(i, "mod"), s.mod);
        setNorm(stepParamId(i, "gate"), s.gate ? 1.0f : 0.0f);
        setNorm(stepParamId(i, "slide"), s.slide ? 1.0f : 0.0f);
        setNorm(stepParamId(i, "accent"), s.accent ? 1.0f : 0.0f);
        setNorm(stepParamId(i, "skip"), s.skip ? 1.0f : 0.0f);
    }
}

bool MyDreamSequencerProcessor::isPatternPopulated(int slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= kNumPatterns)
        return false;
    return patternBank[static_cast<size_t>(slotIndex)].populated;
}

void MyDreamSequencerProcessor::selectPattern(int slotIndex)
{
    const int target = std::clamp(slotIndex, 0, kNumPatterns - 1);
    const int prev = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);

    if (target != prev)
    {
        patternBank[static_cast<size_t>(prev)] = captureLivePattern();
        currentPatternIndex.store(target, std::memory_order_relaxed);

        if (!patternBank[static_cast<size_t>(target)].populated)
        {
            patternBank[static_cast<size_t>(target)] = presetToSlot(mds::getFactoryPresets()[7], true);
        }

        loadPatternIntoAPVTS(patternBank[static_cast<size_t>(target)]);
    }

    if (auto* param = apvts.getParameter("activePattern"))
    {
        const float targetNorm = param->convertTo0to1(static_cast<float>(target + 1));
        if (std::abs(param->getValue() - targetNorm) > 0.001f)
        {
            const juce::ScopedValueSetter<bool> guard(isApplyingPattern, true);
            param->setValueNotifyingHost(targetNorm);
        }
    }
}

void MyDreamSequencerProcessor::saveCurrentPattern()
{
    const int cur = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);
    patternBank[static_cast<size_t>(cur)] = captureLivePattern();
}

void MyDreamSequencerProcessor::copyCurrentPattern()
{
    clipboardPattern = captureLivePattern();
    hasClipboardPattern = true;
}

void MyDreamSequencerProcessor::pasteToCurrentPattern()
{
    if (!hasClipboardPattern)
        return;
    const int cur = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);
    patternBank[static_cast<size_t>(cur)] = clipboardPattern;
    patternBank[static_cast<size_t>(cur)].populated = true;
    loadPatternIntoAPVTS(patternBank[static_cast<size_t>(cur)]);
}

void MyDreamSequencerProcessor::clearCurrentPattern()
{
    const int cur = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);
    patternBank[static_cast<size_t>(cur)] = presetToSlot(mds::getFactoryPresets()[7], true);
    loadPatternIntoAPVTS(patternBank[static_cast<size_t>(cur)]);
}

void MyDreamSequencerProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (isApplyingPattern || parameterID != "activePattern")
        return;

    const int target = std::clamp(static_cast<int>(std::round(newValue)) - 1, 0, kNumPatterns - 1);
    if (target != currentPatternIndex.load(std::memory_order_relaxed))
    {
        pendingAutomatedSlot.store(target, std::memory_order_relaxed);
        triggerAsyncUpdate();
    }
}

void MyDreamSequencerProcessor::handleAsyncUpdate()
{
    selectPattern(pendingAutomatedSlot.load(std::memory_order_relaxed));
}

void MyDreamSequencerProcessor::randomizePitch()
{
    auto& rng = juce::Random::getSystemRandom();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* param = apvts.getParameter(stepParamId(i, "pitch")))
            param->setValueNotifyingHost(rng.nextFloat());
    }
}

void MyDreamSequencerProcessor::randomizeGates()
{
    auto& rng = juce::Random::getSystemRandom();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* gate = apvts.getParameter(stepParamId(i, "gate")))
            gate->setValueNotifyingHost(rng.nextFloat() < 0.72f ? 1.0f : 0.0f);
        if (auto* acc = apvts.getParameter(stepParamId(i, "accent")))
            acc->setValueNotifyingHost(rng.nextFloat() < 0.22f ? 1.0f : 0.0f);
        if (auto* slide = apvts.getParameter(stepParamId(i, "slide")))
            slide->setValueNotifyingHost(rng.nextFloat() < 0.16f ? 1.0f : 0.0f);
    }
}

void MyDreamSequencerProcessor::mutatePattern()
{
    auto& rng = juce::Random::getSystemRandom();
    for (int i = 0; i < 16; ++i)
    {
        if (auto* pitch = apvts.getParameter(stepParamId(i, "pitch")))
        {
            const float cur = pitch->getValue();
            const float delta = (rng.nextFloat() - 0.5f) * 0.22f;
            pitch->setValueNotifyingHost(std::clamp(cur + delta, 0.0f, 1.0f));
        }
        if (auto* mod = apvts.getParameter(stepParamId(i, "mod")))
        {
            const float cur = mod->getValue();
            const float delta = (rng.nextFloat() - 0.5f) * 0.25f;
            mod->setValueNotifyingHost(std::clamp(cur + delta, 0.0f, 1.0f));
        }
    }
}

void MyDreamSequencerProcessor::shiftPattern(int delta)
{
    struct Snapshot { float p, m, g, s, a, k; };
    std::array<Snapshot, 16> copy {};

    for (int i = 0; i < 16; ++i)
    {
        copy[static_cast<size_t>(i)] = {
            pSteps[static_cast<size_t>(i)].pitch->load(),
            pSteps[static_cast<size_t>(i)].mod->load(),
            pSteps[static_cast<size_t>(i)].gate->load(),
            pSteps[static_cast<size_t>(i)].slide->load(),
            pSteps[static_cast<size_t>(i)].accent->load(),
            pSteps[static_cast<size_t>(i)].skip->load()
        };
    }

    auto setNorm = [this](const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(value));
    };

    for (int i = 0; i < 16; ++i)
    {
        const int src = ((i - delta) % 16 + 16) % 16;
        const auto& s = copy[static_cast<size_t>(src)];
        setNorm(stepParamId(i, "pitch"), s.p);
        setNorm(stepParamId(i, "mod"), s.m);
        setNorm(stepParamId(i, "gate"), s.g);
        setNorm(stepParamId(i, "slide"), s.s);
        setNorm(stepParamId(i, "accent"), s.a);
        setNorm(stepParamId(i, "skip"), s.k);
    }
}

void MyDreamSequencerProcessor::triggerReset()
{
    engine.requestStepReset();
}

void MyDreamSequencerProcessor::triggerPanic()
{
    engine.requestPanic();
}

void MyDreamSequencerProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const int cur = std::clamp(currentPatternIndex.load(std::memory_order_relaxed), 0, kNumPatterns - 1);
    patternBank[static_cast<size_t>(cur)] = captureLivePattern();

    juce::XmlElement bundle("MDS16_BUNDLE");
    bundle.setAttribute("activePattern", cur);

    auto state = apvts.copyState();
    if (auto stateXml = state.createXml())
        bundle.addChildElement(stateXml.release());

    auto* bankXml = bundle.createNewChildElement("PATTERN_BANK");
    for (int i = 0; i < kNumPatterns; ++i)
    {
        const auto& slot = patternBank[static_cast<size_t>(i)];
        auto* slotXml = bankXml->createNewChildElement("SLOT");
        slotXml->setAttribute("index", i);
        slotXml->setAttribute("populated", slot.populated ? 1 : 0);
        slotXml->setAttribute("rate", slot.rateIndex);
        slotXml->setAttribute("swing", static_cast<double>(slot.swing));
        slotXml->setAttribute("direction", slot.direction);
        slotXml->setAttribute("startStep", slot.startStep);
        slotXml->setAttribute("endStep", slot.endStep);
        slotXml->setAttribute("gateLength", static_cast<double>(slot.gateLength));
        slotXml->setAttribute("rootNote", slot.rootNote);
        slotXml->setAttribute("octave", slot.octave);
        slotXml->setAttribute("scale", slot.scaleIndex);
        slotXml->setAttribute("pitchRange", slot.pitchRange);
        slotXml->setAttribute("rowBTarget", slot.rowBTarget);

        for (int s = 0; s < 16; ++s)
        {
            const auto& st = slot.steps[static_cast<size_t>(s)];
            auto* stepXml = slotXml->createNewChildElement("STEP");
            stepXml->setAttribute("i", s);
            stepXml->setAttribute("pitch", static_cast<double>(st.pitch));
            stepXml->setAttribute("mod", static_cast<double>(st.mod));
            stepXml->setAttribute("gate", st.gate ? 1 : 0);
            stepXml->setAttribute("slide", st.slide ? 1 : 0);
            stepXml->setAttribute("accent", st.accent ? 1 : 0);
            stepXml->setAttribute("skip", st.skip ? 1 : 0);
        }
    }

    copyXmlToBinary(bundle, destData);
}

void MyDreamSequencerProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr)
        return;

    if (xml->hasTagName("MDS16_BUNDLE"))
    {
        const juce::ScopedValueSetter<bool> guard(isApplyingPattern, true);

        if (auto* stateXml = xml->getChildByName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*stateXml));

        if (auto* bankXml = xml->getChildByName("PATTERN_BANK"))
        {
            for (auto* slotXml : bankXml->getChildWithTagNameIterator("SLOT"))
            {
                const int idx = slotXml->getIntAttribute("index", -1);
                if (idx < 0 || idx >= kNumPatterns)
                    continue;

                auto& slot = patternBank[static_cast<size_t>(idx)];
                slot.populated = (slotXml->getIntAttribute("populated", 0) != 0);
                slot.rateIndex = slotXml->getIntAttribute("rate", 3);
                slot.swing = static_cast<float>(slotXml->getDoubleAttribute("swing", 0.50));
                slot.direction = slotXml->getIntAttribute("direction", 0);
                slot.startStep = slotXml->getIntAttribute("startStep", 1);
                slot.endStep = slotXml->getIntAttribute("endStep", 16);
                slot.gateLength = static_cast<float>(slotXml->getDoubleAttribute("gateLength", 0.55));
                slot.rootNote = slotXml->getIntAttribute("rootNote", 0);
                slot.octave = slotXml->getIntAttribute("octave", -1);
                slot.scaleIndex = slotXml->getIntAttribute("scale", static_cast<int>(mds::ScaleType::NaturalMinor));
                slot.pitchRange = slotXml->getIntAttribute("pitchRange", 1);
                slot.rowBTarget = slotXml->getIntAttribute("rowBTarget", 5);

                for (auto* stepXml : slotXml->getChildWithTagNameIterator("STEP"))
                {
                    const int s = stepXml->getIntAttribute("i", -1);
                    if (s < 0 || s >= 16)
                        continue;
                    auto& st = slot.steps[static_cast<size_t>(s)];
                    st.pitch = static_cast<float>(stepXml->getDoubleAttribute("pitch", 0.0));
                    st.mod = static_cast<float>(stepXml->getDoubleAttribute("mod", 96.0));
                    st.gate = (stepXml->getIntAttribute("gate", 1) != 0);
                    st.slide = (stepXml->getIntAttribute("slide", 0) != 0);
                    st.accent = (stepXml->getIntAttribute("accent", 0) != 0);
                    st.skip = (stepXml->getIntAttribute("skip", 0) != 0);
                }
            }
        }

        const int active = std::clamp(xml->getIntAttribute("activePattern", 0), 0, kNumPatterns - 1);
        currentPatternIndex.store(active, std::memory_order_relaxed);
    }
    else if (xml->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        patternBank[0] = captureLivePattern();
        currentPatternIndex.store(0, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* MyDreamSequencerProcessor::createEditor()
{
    return new MyDreamSequencerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MyDreamSequencerProcessor();
}
