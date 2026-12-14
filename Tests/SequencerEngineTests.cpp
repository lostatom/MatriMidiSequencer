#include "Scales.h"
#include "SequencerEngine.h"
#include <cstdlib>
#include <iostream>
#include <vector>

using namespace mds;

#define CHECK(cond)                                                                                   \
    do                                                                                                \
    {                                                                                                 \
        if (!(cond))                                                                                  \
        {                                                                                             \
            std::cerr << "CHECK FAILED: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n";  \
            std::exit(1);                                                                             \
        }                                                                                             \
    } while (false)

static void testScaleQuantization()
{
    // C3 = 60, Major scale, 1 octave
    CHECK(quantizePitchCV(0.0f, 0, 0, ScaleType::Major, 1, 0) == 60);
    CHECK(quantizePitchCV(1.0f, 0, 0, ScaleType::Major, 1, 0) == 72);

    // Clamping 0..127
    CHECK(quantizePitchCV(1.0f, 11, 2, ScaleType::Chromatic, 3, 24) == 127);
    CHECK(quantizePitchCV(0.0f, 0, -2, ScaleType::Chromatic, 1, -48) == 0);

    // Logic Pro standard note names (C3 = 60)
    CHECK(midiNoteToName(60) == "C3");
    CHECK(midiNoteToName(48) == "C2");
    CHECK(midiNoteToName(69) == "A3");
    CHECK(midiNoteToName(0) == "C-2");
    CHECK(midiNoteToName(127) == "G8");
    std::cout << "[PASS] testScaleQuantization\n";
}

static void testStepTraversalAndSkip()
{
    SequencerEngine engine;
    engine.prepare(44100.0);

    SequencerParams params;
    params.run = true;
    params.syncMode = SyncMode::Free;
    params.tempo = 120.0;
    params.rate = ClockRate::Sixteenth; // 5512.5 samples per step at 44.1kHz
    params.direction = DirectionMode::Forward;
    params.startStep = 2;
    params.endStep = 5;
    params.steps[2].skip = true; // skip step 3 (0-based index 2)

    HostTransportInfo transport;
    SequencerTelemetry tel;
    std::vector<int> visited;

    for (int i = 0; i < 4; ++i)
    {
        juce::MidiBuffer midi;
        engine.process(i == 0 ? 5512 : 5513, transport, params, midi, tel);
        visited.push_back(tel.currentStep);
    }

    // Should visit 1 (step 2), 3 (step 4), 4 (step 5), 1 (step 2)
    CHECK((visited == std::vector<int>{ 1, 3, 4, 1 }));

    // All steps skipped safety
    for (int i = 0; i < 16; ++i)
        params.steps[static_cast<size_t>(i)].skip = true;

    juce::MidiBuffer midi;
    engine.process(5513, transport, params, midi, tel);
    std::cout << "[PASS] testStepTraversalAndSkip\n";
}

static void testHostSyncAndGateOff()
{
    SequencerEngine engine;
    engine.prepare(44100.0);

    SequencerParams params;
    params.run = true;
    params.syncMode = SyncMode::Host;
    params.rate = ClockRate::Sixteenth;
    params.gateLength = 0.5; // 2756 samples at 120 BPM

    HostTransportInfo transport;
    transport.isPlaying = true;
    transport.bpm = 120.0;
    transport.hasPpqPosition = true;
    transport.ppqPosition = 0.0;

    SequencerTelemetry tel;
    juce::MidiBuffer midi;
    engine.process(2756, transport, params, midi, tel);

    int noteOnCount = 0;
    for (const auto m : midi)
        if (m.getMessage().isNoteOn()) ++noteOnCount;
    CHECK(noteOnCount == 1);

    transport.ppqPosition += (2756.0 / 44100.0) * 2.0; // advance PPQ at 120 BPM
    juce::MidiBuffer midi2;
    engine.process(2760, transport, params, midi2, tel);

    int noteOffCount = 0;
    for (const auto m : midi2)
        if (m.getMessage().isNoteOff()) ++noteOffCount;
    CHECK(noteOffCount == 1); // gate-off emitted before next step
    std::cout << "[PASS] testHostSyncAndGateOff\n";
}

static void testSlideLegatoAndCC65()
{
    SequencerEngine engine;
    engine.prepare(44100.0);

    SequencerParams params;
    params.run = true;
    params.syncMode = SyncMode::Free;
    params.tempo = 120.0;
    params.rate = ClockRate::Sixteenth;
    params.glideCC = true;
    params.steps[0].pitch = 0.0f;
    params.steps[0].slide = true;
    params.steps[1].pitch = 0.5f;
    params.steps[1].slide = false;

    HostTransportInfo transport;
    SequencerTelemetry tel;

    // Step 0: NoteOn + CC65=127, no NoteOff
    juce::MidiBuffer midi0;
    engine.process(5512, transport, params, midi0, tel);
    bool hasNoteOff0 = false;
    bool hasCC65On = false;
    for (const auto m : midi0)
    {
        if (m.getMessage().isNoteOff()) hasNoteOff0 = true;
        if (m.getMessage().isController() && m.getMessage().getControllerNumber() == 65 && m.getMessage().getControllerValue() == 127)
            hasCC65On = true;
    }
    CHECK(!hasNoteOff0);
    CHECK(hasCC65On);

    // Step 1: New NoteOn + previous NoteOff + CC65=0
    juce::MidiBuffer midi1;
    engine.process(5513, transport, params, midi1, tel);
    bool hasNoteOn1 = false;
    bool hasNoteOff1 = false;
    bool hasCC65Off = false;
    for (const auto m : midi1)
    {
        if (m.getMessage().isNoteOn()) hasNoteOn1 = true;
        if (m.getMessage().isNoteOff()) hasNoteOff1 = true;
        if (m.getMessage().isController() && m.getMessage().getControllerNumber() == 65 && m.getMessage().getControllerValue() == 0)
            hasCC65Off = true;
    }
    CHECK(hasNoteOn1 && hasNoteOff1 && hasCC65Off);
    std::cout << "[PASS] testSlideLegatoAndCC65\n";
}

static void testStopAndPanicNoteOff()
{
    SequencerEngine engine;
    engine.prepare(44100.0);

    SequencerParams params;
    params.run = true;
    params.syncMode = SyncMode::Free;
    params.steps[0].slide = true; // hold note

    HostTransportInfo transport;
    SequencerTelemetry tel;
    juce::MidiBuffer midi;
    engine.process(512, transport, params, midi, tel);
    CHECK(tel.gateHigh);

    params.run = false;
    juce::MidiBuffer stopMidi;
    engine.process(512, transport, params, stopMidi, tel);
    bool gotNoteOff = false;
    for (const auto m : stopMidi)
        if (m.getMessage().isNoteOff())
            gotNoteOff = true;
    CHECK(gotNoteOff);
    CHECK(!tel.gateHigh);

    // Panic
    params.run = true;
    engine.requestPanic();
    juce::MidiBuffer panicMidi;
    engine.process(64, transport, params, panicMidi, tel);
    bool gotAllNotesOff = false;
    for (const auto m : panicMidi)
        if (m.getMessage().isAllNotesOff())
            gotAllNotesOff = true;
    CHECK(gotAllNotesOff);
    std::cout << "[PASS] testStopAndPanicNoteOff\n";
}

static void testMidiInTransposeAndGate()
{
    SequencerEngine engine;
    engine.prepare(44100.0);

    SequencerParams params;
    params.run = true;
    params.syncMode = SyncMode::Free;
    params.midiInMode = MidiInMode::GateAndTranspose;
    params.scale = ScaleType::Chromatic;
    params.octave = 0;
    params.rootNote = 0;

    HostTransportInfo transport;
    SequencerTelemetry tel;

    // No key held -> no NoteOn
    juce::MidiBuffer emptyMidi;
    engine.process(512, transport, params, emptyMidi, tel);
    CHECK(!tel.gateHigh);

    // Hold D3 (62) -> +2 semitones transpose and gate allowed
    juce::MidiBuffer inMidi;
    inMidi.addEvent(juce::MidiMessage::noteOn(1, 62, static_cast<juce::uint8>(100)), 0);
    engine.process(512, transport, params, inMidi, tel);
    CHECK(tel.transposeOffset == 2);
    CHECK(tel.lastNote == 62);
    std::cout << "[PASS] testMidiInTransposeAndGate\n";
}

static void testPitchInputParsingAndInverseQuantize()
{
    // Note names (Logic Pro C3 = 60)
    CHECK(parsePitchInput("C3", 0, 0) == 60);
    CHECK(parsePitchInput("C2", 0, -1) == 48);
    CHECK(parsePitchInput("f#2", 0, 0) == 54);
    CHECK(parsePitchInput("G", 0, -1) == 55); // defaults to octave 3 + (-1) = 2 -> G2
    CHECK(parsePitchInput("Bb3", 0, 0) == 70);
    CHECK(parsePitchInput("C-2", 0, 0) == 0);
    CHECK(parsePitchInput("G8", 0, 0) == 127);

    // Korean 2-beolsik fallback
    CHECK(parsePitchInput(juce::String::charToString(0x3147) + "3", 0, 0) == 62); // ㅇ3 -> D3

    // Raw MIDI numbers
    CHECK(parsePitchInput("60", 0, 0) == 60);
    CHECK(parsePitchInput("0", 0, 0) == 0);
    CHECK(parsePitchInput("127", 0, 0) == 127);
    CHECK(parsePitchInput("200", 0, 0) == 127);

    // Relative offsets
    CHECK(parsePitchInput("+7", 0, 0) == 67);
    CHECK(parsePitchInput("-5", 0, 0) == 55);

    // Invalid strings
    CHECK(!parsePitchInput("", 0, 0).has_value());
    CHECK(!parsePitchInput("xyz", 0, 0).has_value());
    CHECK(!parsePitchInput("H3", 0, 0).has_value());

    // Round-trip quantize(midiNoteToPitchCV(note)) == note for in-scale notes
    for (int note : { 60, 62, 64, 65, 67, 69, 71, 72 })
    {
        const float cv = midiNoteToPitchCV(note, 0, 0, ScaleType::Major, 1);
        CHECK(quantizePitchCV(cv, 0, 0, ScaleType::Major, 1, 0) == note);
    }

    for (int note : { 48, 50, 51, 53, 55, 56, 58, 60, 62, 63, 65, 67, 68, 70, 72 })
    {
        const float cv = midiNoteToPitchCV(note, 0, -1, ScaleType::NaturalMinor, 2);
        CHECK(quantizePitchCV(cv, 0, -1, ScaleType::NaturalMinor, 2, 0) == note);
    }

    const float cvChrom = midiNoteToPitchCV(66, 0, 0, ScaleType::Chromatic, 1);
    CHECK(quantizePitchCV(cvChrom, 0, 0, ScaleType::Chromatic, 1, 0) == 66);

    std::cout << "[PASS] testPitchInputParsingAndInverseQuantize\n";
}

int main()
{
    testScaleQuantization();
    testStepTraversalAndSkip();
    testHostSyncAndGateOff();
    testSlideLegatoAndCC65();
    testStopAndPanicNoteOff();
    testMidiInTransposeAndGate();
    testPitchInputParsingAndInverseQuantize();
    std::cout << "ALL SEQUENCER ENGINE TESTS PASSED\n";
    return 0;
}
