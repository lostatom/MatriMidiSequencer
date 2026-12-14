#pragma once

#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>

namespace mds
{

enum class ScaleType : int
{
    Chromatic = 0,
    Major,
    NaturalMinor,
    PentatonicMajor,
    PentatonicMinor,
    Dorian,
    Phrygian,
    Mixolydian,
    HarmonicMinor,
    Hirajoshi,
    WholeTone,
    Blues,
    NumScales
};

inline juce::StringArray getScaleNames()
{
    return {
        "Chromatic",
        "Major",
        "Natural Minor",
        "Pentatonic Maj",
        "Pentatonic Min",
        "Dorian",
        "Phrygian",
        "Mixolydian",
        "Harmonic Min",
        "Hirajoshi",
        "Whole Tone",
        "Blues"
    };
}

inline juce::StringArray getRootNoteNames()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

inline const std::vector<int>& getScaleIntervals(ScaleType scale)
{
    static const std::vector<int> chromatic      { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
    static const std::vector<int> major          { 0, 2, 4, 5, 7, 9, 11 };
    static const std::vector<int> naturalMinor   { 0, 2, 3, 5, 7, 8, 10 };
    static const std::vector<int> pentMajor      { 0, 2, 4, 7, 9 };
    static const std::vector<int> pentMinor      { 0, 3, 5, 7, 10 };
    static const std::vector<int> dorian         { 0, 2, 3, 5, 7, 9, 10 };
    static const std::vector<int> phrygian       { 0, 1, 3, 5, 7, 8, 10 };
    static const std::vector<int> mixolydian     { 0, 2, 4, 5, 7, 9, 10 };
    static const std::vector<int> harmonicMinor  { 0, 2, 3, 5, 7, 8, 11 };
    static const std::vector<int> hirajoshi      { 0, 2, 3, 7, 8 };
    static const std::vector<int> wholeTone      { 0, 2, 4, 6, 8, 10 };
    static const std::vector<int> blues          { 0, 3, 5, 6, 7, 10 };

    switch (scale)
    {
        case ScaleType::Chromatic:       return chromatic;
        case ScaleType::Major:           return major;
        case ScaleType::NaturalMinor:    return naturalMinor;
        case ScaleType::PentatonicMajor: return pentMajor;
        case ScaleType::PentatonicMinor: return pentMinor;
        case ScaleType::Dorian:          return dorian;
        case ScaleType::Phrygian:        return phrygian;
        case ScaleType::Mixolydian:      return mixolydian;
        case ScaleType::HarmonicMinor:   return harmonicMinor;
        case ScaleType::Hirajoshi:       return hirajoshi;
        case ScaleType::WholeTone:       return wholeTone;
        case ScaleType::Blues:           return blues;
        default:                         return chromatic;
    }
}

/**
 * Quantizes a continuous 0..1 Pitch CV value into a MIDI note (0..127).
 * Base octave 0 corresponds to C3 (MIDI 60).
 */
inline int quantizePitchCV(float norm01,
                           int rootNote,
                           int octaveOffset,
                           ScaleType scale,
                           int octaveRange,
                           int transposeSemitones = 0)
{
    const float clampedNorm = std::clamp(norm01, 0.0f, 1.0f);
    const int clampedRoot = std::clamp(rootNote, 0, 11);
    const int clampedOctaves = std::clamp(octaveRange, 1, 3);
    const auto& intervals = getScaleIntervals(scale);

    const int notesPerOctave = static_cast<int>(intervals.size());
    const int totalSteps = notesPerOctave * clampedOctaves; // inclusive top root: totalSteps + 1 degrees
    const int degreeIndex = std::clamp(static_cast<int>(std::round(clampedNorm * static_cast<float>(totalSteps))),
                                       0, totalSteps);

    const int oct = degreeIndex / notesPerOctave;
    const int idx = degreeIndex % notesPerOctave;
    const int baseMidi = 60 + clampedRoot + (octaveOffset * 12);
    const int midiNote = baseMidi + (oct * 12) + intervals[static_cast<size_t>(idx)] + transposeSemitones;

    return std::clamp(midiNote, 0, 127);
}

inline juce::String midiNoteToName(int midiNote)
{
    static constexpr const char* kNames[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    const int clamped = std::clamp(midiNote, 0, 127);
    const int octave = (clamped / 12) - 2;
    return juce::String(kNames[clamped % 12]) + juce::String(octave);
}

inline std::optional<int> parsePitchInput(const juce::String& text, int rootNote, int octaveOffset)
{
    const juce::String trimmed = text.trim();
    if (trimmed.isEmpty())
        return std::nullopt;

    const int baseMidi = 60 + std::clamp(rootNote, 0, 11) + (octaveOffset * 12);

    // Relative semitone offset: +7, -2
    if (trimmed.startsWithChar('+') || trimmed.startsWithChar('-'))
    {
        const juce::String rest = trimmed.substring(1);
        if (rest.isNotEmpty() && rest.containsOnly("0123456789"))
        {
            const int offset = trimmed.getIntValue();
            return std::clamp(baseMidi + offset, 0, 127);
        }
        return std::nullopt;
    }

    // Raw MIDI note number: 60, 48, 72
    if (trimmed.containsOnly("0123456789"))
    {
        return std::clamp(trimmed.getIntValue(), 0, 127);
    }

    // Musical note name: A-G (or Korean 2-beolsik fallback), optional #/b, optional signed octave (-2..8)
    const juce::juce_wchar letter = juce::CharacterFunctions::toUpperCase(trimmed[0]);
    int pitchClass = -1;
    switch (letter)
    {
        case 'C': case 0x314A: pitchClass = 0; break;  // ㅊ
        case 'D': case 0x3147: pitchClass = 2; break;  // ㅇ
        case 'E': case 0x3137: pitchClass = 4; break;  // ㄷ
        case 'F': case 0x3139: pitchClass = 5; break;  // ㄹ
        case 'G': case 0x314E: pitchClass = 7; break;  // ㅎ
        case 'A': case 0x3141: pitchClass = 9; break;  // ㅁ
        case 'B': case 0x3160: pitchClass = 11; break; // ㅠ
        default: return std::nullopt;
    }

    int pos = 1;
    if (pos < trimmed.length())
    {
        const juce::juce_wchar acc = trimmed[pos];
        if (acc == '#')
        {
            ++pitchClass;
            ++pos;
        }
        else if (acc == 'b' || acc == 'B')
        {
            --pitchClass;
            ++pos;
        }
    }

    int octave = 3 + octaveOffset;
    if (pos < trimmed.length())
    {
        const juce::String octStr = trimmed.substring(pos);
        const juce::String digits = (octStr.startsWithChar('-') || octStr.startsWithChar('+'))
                                        ? octStr.substring(1)
                                        : octStr;
        if (digits.isEmpty() || !digits.containsOnly("0123456789"))
            return std::nullopt;
        octave = octStr.getIntValue();
    }

    const int midiNote = (octave + 2) * 12 + pitchClass;
    return std::clamp(midiNote, 0, 127);
}

inline float midiNoteToPitchCV(int targetMidiNote,
                               int rootNote,
                               int octaveOffset,
                               ScaleType scale,
                               int octaveRange)
{
    const int clampedRoot = std::clamp(rootNote, 0, 11);
    const int clampedOctaves = std::clamp(octaveRange, 1, 3);
    const auto& intervals = getScaleIntervals(scale);

    const int notesPerOctave = static_cast<int>(intervals.size());
    const int totalSteps = notesPerOctave * clampedOctaves;
    const int baseMidi = 60 + clampedRoot + (octaveOffset * 12);

    int bestD = 0;
    int bestDist = 9999;
    for (int d = 0; d <= totalSteps; ++d)
    {
        const int oct = d / notesPerOctave;
        const int idx = d % notesPerOctave;
        const int degreeMidi = std::clamp(baseMidi + (oct * 12) + intervals[static_cast<size_t>(idx)], 0, 127);
        const int dist = std::abs(degreeMidi - targetMidiNote);
        if (dist < bestDist)
        {
            bestDist = dist;
            bestD = d;
        }
    }

    return (totalSteps > 0) ? (static_cast<float>(bestD) / static_cast<float>(totalSteps)) : 0.0f;
}

} // namespace mds
