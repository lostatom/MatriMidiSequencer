#pragma once

#include "Scales.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cstdint>

namespace mds
{

enum class SyncMode : int
{
    Host = 0,
    Free = 1
};

enum class ClockRate : int
{
    Quarter = 0,      // 1/4   (1.000 beat)
    Eighth,           // 1/8   (0.500 beat)
    EighthTriplet,    // 1/8T  (0.3333 beat)
    Sixteenth,        // 1/16  (0.250 beat)
    SixteenthTriplet, // 1/16T (0.1667 beat)
    ThirtySecond,     // 1/32  (0.125 beat)
    DottedEighth,     // 1/8D  (0.750 beat)
    NumRates
};

enum class DirectionMode : int
{
    Forward = 0,
    Reverse,
    Pendulum,
    Random,
    Drunk,
    NumDirections
};

enum class RowBTarget : int
{
    Velocity = 0,
    CC74_Cutoff,
    CC1_ModWheel,
    CC71_Resonance,
    CC11_Expression,
    VelocityAndCC74,
    NumTargets
};

enum class MidiInMode : int
{
    Transpose = 0,
    GateAndTranspose,
    Thru,
    Ignore,
    NumModes
};

struct StepParams
{
    float pitch = 0.0f;   // 0..1
    float mod = 96.0f;    // 0..127
    bool gate = true;
    bool slide = false;
    bool accent = false;
    bool skip = false;
};

struct SequencerParams
{
    bool run = true;
    SyncMode syncMode = SyncMode::Host;
    double tempo = 120.0;
    ClockRate rate = ClockRate::Sixteenth;
    double swing = 0.50; // 0.50..0.75
    DirectionMode direction = DirectionMode::Forward;
    int startStep = 1;   // 1..16
    int endStep = 16;    // 1..16
    double gateLength = 0.55; // 0.05..0.98

    int rootNote = 0;    // 0..11
    int octave = 0;      // -2..+2
    ScaleType scale = ScaleType::NaturalMinor;
    int pitchRange = 2;  // 1..3 octaves

    RowBTarget rowBTarget = RowBTarget::VelocityAndCC74;
    int midiChannel = 1; // 1..16
    MidiInMode midiInMode = MidiInMode::Transpose;
    bool glideCC = false;

    std::array<StepParams, 16> steps {};
};

struct HostTransportInfo
{
    bool isPlaying = false;
    double bpm = 120.0;
    double ppqPosition = 0.0;
    bool hasPpqPosition = false;
};

struct SequencerTelemetry
{
    int currentStep = 0;        // 0..15
    bool gateHigh = false;
    bool clockPulse = false;
    int lastNote = 60;
    int lastVelocity = 0;
    int lastCC = 0;
    double effectiveBpm = 120.0;
    int transposeOffset = 0;
    bool hostPlaying = false;
};

class SequencerEngine
{
public:
    SequencerEngine() = default;

    void prepare(double newSampleRate);
    void reset();
    void requestStepReset();
    void requestPanic();

    void process(int numSamples,
                 const HostTransportInfo& transport,
                 const SequencerParams& params,
                 juce::MidiBuffer& midiMessages,
                 SequencerTelemetry& telemetry);

    static double getStepBeats(ClockRate rate);

private:
    void processIncomingMidi(const juce::MidiBuffer& incoming,
                             const SequencerParams& params,
                             juce::MidiBuffer& outgoing);

    void triggerStepAtSample(int sampleOffset,
                             int stepIndex,
                             double stepDurationSamples,
                             const SequencerParams& params,
                             juce::MidiBuffer& outgoing);

    void stopActiveNote(int sampleOffset, juce::MidiBuffer& outgoing);
    int advanceStepIndex(const SequencerParams& params);
    int findFirstValidStep(int lo, int hi, bool reverse, const SequencerParams& params) const;
    uint32_t nextRandom();

    double sampleRate = 44100.0;

    // Free-run clock state
    double freeSampleCounter = 0.0;
    int64_t freeStepCounter = 0;
    bool freeFirstStepPending = true;

    // Host-sync clock state
    int64_t lastHostStepIndex = -1;
    double lastHostPpq = 0.0;
    bool wasHostPlaying = false;
    bool wasRunning = false;

    // Step traversal state
    int currentStepIndex = 0;
    int pendulumDirection = 1; // +1 or -1
    bool hasTriggeredOnce = false;
    uint32_t rngState = 0x13579BDFu;

    // Active note / gate state
    int activeNote = -1;
    int activeChannel = 1;
    bool activeSlide = false;
    bool glideCCActive = false;
    int64_t samplesUntilNoteOff = -1;

    // Incoming MIDI state
    int transposeSemitones = 0;
    int heldKeysCount = 0;
    bool wasGateAllowed = true;

    // Telemetry state
    int lastTriggeredNote = 60;
    int lastTriggeredVel = 96;
    int lastTriggeredCC = 64;
    int clockPulseSamplesRemaining = 0;

    // Pending one-shot flags
    bool pendingStepReset = false;
    bool pendingPanic = false;
};

} // namespace mds
