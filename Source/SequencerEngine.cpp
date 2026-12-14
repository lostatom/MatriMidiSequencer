#include "SequencerEngine.h"
#include <algorithm>
#include <cmath>

namespace mds
{

double SequencerEngine::getStepBeats(ClockRate rate)
{
    switch (rate)
    {
        case ClockRate::Quarter:          return 1.0;
        case ClockRate::Eighth:           return 0.5;
        case ClockRate::EighthTriplet:    return 1.0 / 3.0;
        case ClockRate::Sixteenth:        return 0.25;
        case ClockRate::SixteenthTriplet: return 1.0 / 6.0;
        case ClockRate::ThirtySecond:     return 0.125;
        case ClockRate::DottedEighth:     return 0.75;
        default:                          return 0.25;
    }
}

void SequencerEngine::prepare(double newSampleRate)
{
    sampleRate = (newSampleRate > 0.0) ? newSampleRate : 44100.0;
    reset();
}

void SequencerEngine::reset()
{
    freeSampleCounter = 0.0;
    freeStepCounter = 0;
    freeFirstStepPending = true;

    lastHostStepIndex = -1;
    lastHostPpq = 0.0;
    wasHostPlaying = false;

    currentStepIndex = 0;
    pendulumDirection = 1;
    hasTriggeredOnce = false;

    activeNote = -1;
    activeChannel = 1;
    activeSlide = false;
    glideCCActive = false;
    samplesUntilNoteOff = -1;

    clockPulseSamplesRemaining = 0;
    pendingStepReset = false;
    pendingPanic = false;
}

void SequencerEngine::requestStepReset()
{
    pendingStepReset = true;
}

void SequencerEngine::requestPanic()
{
    pendingPanic = true;
}

uint32_t SequencerEngine::nextRandom()
{
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
}

void SequencerEngine::stopActiveNote(int sampleOffset, juce::MidiBuffer& outgoing)
{
    if (activeNote >= 0)
    {
        outgoing.addEvent(juce::MidiMessage::noteOff(activeChannel, activeNote), sampleOffset);
        activeNote = -1;
    }
    if (glideCCActive)
    {
        outgoing.addEvent(juce::MidiMessage::controllerEvent(activeChannel, 65, 0), sampleOffset);
        glideCCActive = false;
    }
    activeSlide = false;
    samplesUntilNoteOff = -1;
}

int SequencerEngine::findFirstValidStep(int lo, int hi, bool reverse, const SequencerParams& params) const
{
    if (!reverse)
    {
        for (int s = lo; s <= hi; ++s)
            if (!params.steps[static_cast<size_t>(s)].skip)
                return s;
    }
    else
    {
        for (int s = hi; s >= lo; --s)
            if (!params.steps[static_cast<size_t>(s)].skip)
                return s;
    }
    return -1;
}

int SequencerEngine::advanceStepIndex(const SequencerParams& params)
{
    const int lo = std::clamp(std::min(params.startStep, params.endStep) - 1, 0, 15);
    const int hi = std::clamp(std::max(params.startStep, params.endStep) - 1, 0, 15);
    const int span = hi - lo + 1;

    // Check if all steps in range are skipped
    bool anyValid = false;
    for (int s = lo; s <= hi; ++s)
    {
        if (!params.steps[static_cast<size_t>(s)].skip)
        {
            anyValid = true;
            break;
        }
    }
    if (!anyValid)
        return -1;

    if (!hasTriggeredOnce)
    {
        hasTriggeredOnce = true;
        const bool startRev = (params.direction == DirectionMode::Reverse);
        if (startRev)
            pendulumDirection = -1;
        else
            pendulumDirection = 1;
        return findFirstValidStep(lo, hi, startRev, params);
    }

    int candidate = std::clamp(currentStepIndex, lo, hi);

    for (int attempt = 0; attempt < 16; ++attempt)
    {
        switch (params.direction)
        {
            case DirectionMode::Forward:
            {
                candidate = (candidate >= hi) ? lo : (candidate + 1);
                break;
            }
            case DirectionMode::Reverse:
            {
                candidate = (candidate <= lo) ? hi : (candidate - 1);
                break;
            }
            case DirectionMode::Pendulum:
            {
                if (span <= 1)
                {
                    candidate = lo;
                }
                else
                {
                    int next = candidate + pendulumDirection;
                    if (next > hi)
                    {
                        pendulumDirection = -1;
                        next = hi - 1;
                    }
                    else if (next < lo)
                    {
                        pendulumDirection = 1;
                        next = lo + 1;
                    }
                    candidate = std::clamp(next, lo, hi);
                }
                break;
            }
            case DirectionMode::Random:
            {
                candidate = lo + static_cast<int>(nextRandom() % static_cast<uint32_t>(span));
                break;
            }
            case DirectionMode::Drunk:
            {
                const int r = static_cast<int>(nextRandom() % 3u) - 1; // -1, 0, +1
                candidate = std::clamp(candidate + r, lo, hi);
                break;
            }
            default:
                candidate = (candidate >= hi) ? lo : (candidate + 1);
                break;
        }

        if (!params.steps[static_cast<size_t>(candidate)].skip)
            return candidate;
    }

    return findFirstValidStep(lo, hi, false, params);
}

void SequencerEngine::processIncomingMidi(const juce::MidiBuffer& incoming,
                                          const SequencerParams& params,
                                          juce::MidiBuffer& outgoing)
{
    for (const auto metadata : incoming)
    {
        const auto msg = metadata.getMessage();
        const int samplePos = metadata.samplePosition;

        if (params.midiInMode == MidiInMode::Thru)
        {
            outgoing.addEvent(msg, samplePos);
            continue;
        }

        if (params.midiInMode == MidiInMode::Ignore)
            continue;

        if (msg.isNoteOn())
        {
            transposeSemitones = msg.getNoteNumber() - 60;
            ++heldKeysCount;
        }
        else if (msg.isNoteOff())
        {
            heldKeysCount = std::max(0, heldKeysCount - 1);
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            heldKeysCount = 0;
        }
    }
}

void SequencerEngine::triggerStepAtSample(int sampleOffset,
                                          int stepIndex,
                                          double stepDurationSamples,
                                          const SequencerParams& params,
                                          juce::MidiBuffer& outgoing)
{
    if (stepIndex < 0 || stepIndex >= 16)
    {
        stopActiveNote(sampleOffset, outgoing);
        return;
    }

    currentStepIndex = stepIndex;
    clockPulseSamplesRemaining = static_cast<int>(sampleRate * 0.035);

    const auto& step = params.steps[static_cast<size_t>(stepIndex)];
    const int channel = std::clamp(params.midiChannel, 1, 16);

    if (!step.gate)
    {
        stopActiveNote(sampleOffset, outgoing);
        return;
    }

    const int note = quantizePitchCV(step.pitch,
                                     params.rootNote,
                                     params.octave,
                                     params.scale,
                                     params.pitchRange,
                                     (params.midiInMode == MidiInMode::Transpose || params.midiInMode == MidiInMode::GateAndTranspose)
                                         ? transposeSemitones
                                         : 0);

    const int modVal = std::clamp(static_cast<int>(std::round(step.mod)), 0, 127);

    int velocity = 96;
    if (params.rowBTarget == RowBTarget::Velocity || params.rowBTarget == RowBTarget::VelocityAndCC74)
        velocity = std::clamp(modVal, 1, 127);

    if (step.accent)
        velocity = std::clamp(velocity + 28, 1, 127);

    // Send CC before Note-On if Row B targets a CC
    int ccNum = -1;
    switch (params.rowBTarget)
    {
        case RowBTarget::CC74_Cutoff:     ccNum = 74; break;
        case RowBTarget::CC1_ModWheel:    ccNum = 1;  break;
        case RowBTarget::CC71_Resonance:  ccNum = 71; break;
        case RowBTarget::CC11_Expression: ccNum = 11; break;
        case RowBTarget::VelocityAndCC74: ccNum = 74; break;
        default: break;
    }
    if (ccNum >= 0)
    {
        outgoing.addEvent(juce::MidiMessage::controllerEvent(channel, ccNum, modVal), sampleOffset);
        lastTriggeredCC = modVal;
    }

    // Handle Glide CC 65
    if (params.glideCC)
    {
        if (step.slide && !glideCCActive)
        {
            outgoing.addEvent(juce::MidiMessage::controllerEvent(channel, 65, 127), sampleOffset);
            glideCCActive = true;
        }
        else if (!step.slide && glideCCActive)
        {
            outgoing.addEvent(juce::MidiMessage::controllerEvent(channel, 65, 0), sampleOffset);
            glideCCActive = false;
        }
    }
    else if (glideCCActive)
    {
        outgoing.addEvent(juce::MidiMessage::controllerEvent(activeChannel, 65, 0), sampleOffset);
        glideCCActive = false;
    }

    // Legato / Note-On / Note-Off ordering
    const int prevNote = activeNote;
    const int prevChannel = activeChannel;

    if (prevNote >= 0)
    {
        if (prevNote == note && prevChannel == channel)
        {
            // Same pitch held from previous slide: re-trigger cleanly
            outgoing.addEvent(juce::MidiMessage::noteOff(prevChannel, prevNote), sampleOffset);
            outgoing.addEvent(juce::MidiMessage::noteOn(channel, note, static_cast<juce::uint8>(velocity)), sampleOffset);
        }
        else
        {
            // Legato overlap: new Note-On first, then previous Note-Off
            outgoing.addEvent(juce::MidiMessage::noteOn(channel, note, static_cast<juce::uint8>(velocity)), sampleOffset);
            outgoing.addEvent(juce::MidiMessage::noteOff(prevChannel, prevNote), sampleOffset);
        }
    }
    else
    {
        outgoing.addEvent(juce::MidiMessage::noteOn(channel, note, static_cast<juce::uint8>(velocity)), sampleOffset);
    }

    activeNote = note;
    activeChannel = channel;
    activeSlide = step.slide;

    if (step.slide)
    {
        // Hold across step boundary
        samplesUntilNoteOff = -1;
    }
    else
    {
        const double gateFrac = std::clamp(params.gateLength, 0.05, 0.98);
        samplesUntilNoteOff = std::max<int64_t>(1, static_cast<int64_t>(std::round(stepDurationSamples * gateFrac)));
    }

    lastTriggeredNote = note;
    lastTriggeredVel = velocity;
}

void SequencerEngine::process(int numSamples,
                              const HostTransportInfo& transport,
                              const SequencerParams& params,
                              juce::MidiBuffer& midiMessages,
                              SequencerTelemetry& telemetry)
{
    juce::MidiBuffer incomingCopy;
    incomingCopy.swapWith(midiMessages);

    processIncomingMidi(incomingCopy, params, midiMessages);

    if (pendingPanic)
    {
        stopActiveNote(0, midiMessages);
        for (int ch = 1; ch <= 16; ++ch)
            midiMessages.addEvent(juce::MidiMessage::allNotesOff(ch), 0);
        pendingPanic = false;
    }

    if (pendingStepReset)
    {
        stopActiveNote(0, midiMessages);
        hasTriggeredOnce = false;
        freeSampleCounter = 0.0;
        freeStepCounter = 0;
        freeFirstStepPending = true;
        lastHostStepIndex = -1;
        pendingStepReset = false;
    }

    const bool gateAllowed = (params.midiInMode != MidiInMode::GateAndTranspose) || (heldKeysCount > 0);
    if (!gateAllowed && wasGateAllowed)
        stopActiveNote(0, midiMessages);
    wasGateAllowed = gateAllowed;

    const double effectiveBpm = (params.syncMode == SyncMode::Host && transport.bpm > 0.0)
                                    ? std::clamp(transport.bpm, 20.0, 400.0)
                                    : std::clamp(params.tempo, 30.0, 300.0);

    const double stepBeats = getStepBeats(params.rate);
    const double baseStepSamples = (60.0 / effectiveBpm) * stepBeats * sampleRate;

    const bool shouldPlay = params.run && gateAllowed &&
                            (params.syncMode == SyncMode::Free || transport.isPlaying);

    if (!shouldPlay)
    {
        if (wasRunning || wasHostPlaying)
            stopActiveNote(0, midiMessages);

        wasRunning = false;
        wasHostPlaying = transport.isPlaying;
        clockPulseSamplesRemaining = std::max(0, clockPulseSamplesRemaining - numSamples);

        telemetry.currentStep = currentStepIndex;
        telemetry.gateHigh = (activeNote >= 0);
        telemetry.clockPulse = (clockPulseSamplesRemaining > 0);
        telemetry.lastNote = lastTriggeredNote;
        telemetry.lastVelocity = lastTriggeredVel;
        telemetry.lastCC = lastTriggeredCC;
        telemetry.effectiveBpm = effectiveBpm;
        telemetry.transposeOffset = transposeSemitones;
        telemetry.hostPlaying = transport.isPlaying;
        return;
    }

    // Handle active note-off countdown if it falls within this block
    if (samplesUntilNoteOff >= 0 && samplesUntilNoteOff < numSamples)
    {
        stopActiveNote(static_cast<int>(samplesUntilNoteOff), midiMessages);
    }
    else if (samplesUntilNoteOff >= numSamples)
    {
        samplesUntilNoteOff -= numSamples;
    }

    if (params.syncMode == SyncMode::Host && transport.hasPpqPosition)
    {
        if (!wasHostPlaying || transport.ppqPosition < lastHostPpq - 0.05)
        {
            // Transport started or looped backward
            stopActiveNote(0, midiMessages);
            lastHostStepIndex = -1;
            if (!wasHostPlaying)
                hasTriggeredOnce = false;
        }

        const double ppqPerSample = (effectiveBpm / 60.0) / sampleRate;
        const double swingOffsetBeats = (std::clamp(params.swing, 0.50, 0.75) - 0.50) * 2.0 * stepBeats * 0.5;

        const double startPpq = transport.ppqPosition;
        const double endPpq = startPpq + (ppqPerSample * static_cast<double>(numSamples));

        const int64_t firstCandidate = static_cast<int64_t>(std::floor(startPpq / stepBeats)) - 1;
        const int64_t lastCandidate = static_cast<int64_t>(std::ceil(endPpq / stepBeats)) + 1;

        for (int64_t idx = std::max<int64_t>(0, firstCandidate); idx <= lastCandidate; ++idx)
        {
            if (idx <= lastHostStepIndex)
                continue;

            const double oddDelay = ((idx % 2) == 1) ? swingOffsetBeats : 0.0;
            const double stepPpq = static_cast<double>(idx) * stepBeats + oddDelay;

            if (stepPpq >= startPpq && stepPpq < endPpq)
            {
                const int sampleOffset = std::clamp(
                    static_cast<int>(std::llround((stepPpq - startPpq) / ppqPerSample)),
                    0,
                    std::max(0, numSamples - 1));

                const int nextStep = advanceStepIndex(params);
                triggerStepAtSample(sampleOffset, nextStep, baseStepSamples, params, midiMessages);
                lastHostStepIndex = idx;
            }
        }

        lastHostPpq = startPpq;
    }
    else
    {
        // Free-run internal clock
        const double swingRatio = std::clamp(params.swing, 0.50, 0.75);
        int sampleCursor = 0;

        if (freeFirstStepPending)
        {
            freeFirstStepPending = false;
            const int nextStep = advanceStepIndex(params);
            triggerStepAtSample(0, nextStep, baseStepSamples, params, midiMessages);
            freeSampleCounter = 0.0;
        }

        while (sampleCursor < numSamples)
        {
            const double currentStepDuration = ((freeStepCounter % 2) == 0)
                                                   ? (baseStepSamples * 2.0 * swingRatio)
                                                   : (baseStepSamples * 2.0 * (1.0 - swingRatio));

            const double samplesRemainingInStep = currentStepDuration - freeSampleCounter;
            const int samplesAvailable = numSamples - sampleCursor;

            if (samplesRemainingInStep <= static_cast<double>(samplesAvailable))
            {
                const int stepSampleOffset = sampleCursor + std::max(0, static_cast<int>(std::floor(samplesRemainingInStep)));
                const int clampedOffset = std::clamp(stepSampleOffset, 0, std::max(0, numSamples - 1));

                ++freeStepCounter;
                freeSampleCounter = 0.0;
                const int nextStep = advanceStepIndex(params);
                triggerStepAtSample(clampedOffset, nextStep, baseStepSamples, params, midiMessages);

                sampleCursor = clampedOffset + 1;
            }
            else
            {
                freeSampleCounter += static_cast<double>(samplesAvailable);
                sampleCursor = numSamples;
            }
        }
    }

    wasRunning = true;
    wasHostPlaying = transport.isPlaying;
    clockPulseSamplesRemaining = std::max(0, clockPulseSamplesRemaining - numSamples);

    telemetry.currentStep = currentStepIndex;
    telemetry.gateHigh = (activeNote >= 0);
    telemetry.clockPulse = (clockPulseSamplesRemaining > 0);
    telemetry.lastNote = lastTriggeredNote;
    telemetry.lastVelocity = lastTriggeredVel;
    telemetry.lastCC = lastTriggeredCC;
    telemetry.effectiveBpm = effectiveBpm;
    telemetry.transposeOffset = transposeSemitones;
    telemetry.hostPlaying = transport.isPlaying;
}

} // namespace mds
